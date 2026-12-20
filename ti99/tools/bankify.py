#!/usr/bin/env python3
"""Bank packer / linker driver for the TI-99/4A cartridge build.

The C code is compiled to assembly (gcc -S).  This tool:
  1. splits every banked .s file into one section per function, moves all
     read-only data (string literals, const tables) into RAM (.data) so that
     any bank can read it, and makes static functions global under a unique
     name;
  2. assembles once to learn each function's size, then packs the functions
     into 8 KiB banks;
  3. rewrites every reference to a function that lives in a different bank
     (and every address-taken function) to go through a RAM trampoline stub
     "__tb_<name>", and generates those stubs;
  4. writes a linker script, links, and assembles the final ROM image
     together with the data banks produced by gen_assets.py.

usage: bankify.py <workdir> <first_code_bank> <databanks.bin> <out.bin>
                  --res <resident .s/.asm ...> --banked <banked .s ...>
                  --boot <boot.asm> --lib <libgcc.a>
"""
import os
import re
import subprocess
import sys

BIN = os.path.join(os.environ.get('TOOLS') or
                   os.path.expanduser('~/projects/ti99-toolchain/install'), 'bin', '')
AS = BIN + 'tms9900-as'
LD = BIN + 'tms9900-ld'
OBJCOPY = BIN + 'tms9900-objcopy'
OBJDUMP = BIN + 'tms9900-objdump'
NM = BIN + 'tms9900-nm'
BANK_SIZE = 0x2000

IDENT = re.compile(r'[A-Za-z_][A-Za-z0-9_$.]*')
LOCAL_LABEL = re.compile(r'^L\d+$')
LIT_LABEL = re.compile(r'^LC\d+$')


def run(cmd):
    r = subprocess.run(cmd, capture_output=True, text=True)
    if r.returncode != 0:
        sys.stderr.write(' '.join(cmd) + '\n' + r.stdout + r.stderr)
        sys.exit(1)
    return r.stdout


class Chunk:
    def __init__(self, kind, name):
        self.kind = kind        # 'func' or 'data'
        self.name = name
        self.lines = []
        self.size = 0
        self.bank = None


class AsmFile:
    """A gcc generated assembly file split into chunks."""

    def __init__(self, path, resident):
        self.path = path
        self.base = re.sub(r'\W', '_', os.path.splitext(os.path.basename(path))[0])
        self.resident = resident
        self.chunks = []        # pseg chunks in order
        self.dseg = []          # (line) dseg lines
        self.cseg = []
        self.deflines = []
        self.parse()

    def parse(self):
        seg = 'pseg'
        pending = []
        cur = None
        defs = set()
        lines = open(self.path).read().split('\n')
        for ln in lines:
            s = ln.strip()
            m = re.match(r'def\s+(.*)$', s)
            if m:
                for n in m.group(1).split(','):
                    defs.add(n.strip())
        objects = set(re.findall(r'\.type\s+([A-Za-z_][\w$.]*),\s*@object', '\n'.join(lines)))
        sized_funcs = set()
        for m in re.finditer(r'\.size\s+([A-Za-z_][\w$.]*),\s*\.-', '\n'.join(lines)):
            if m.group(1) not in objects:
                sized_funcs.add(m.group(1))
        self.funcs = sized_funcs
        self.statics = {f for f in sized_funcs if f not in defs}
        for ln in lines:
            s = ln.strip()
            if not s:
                continue
            if s in ('pseg', 'dseg', 'cseg'):
                seg = s
                continue
            if re.match(r'ref\s', s):
                continue
            if re.match(r'def\s', s):
                self.deflines.append(ln)
                continue
            if seg == 'dseg':
                self.dseg.append(ln)
                continue
            if seg == 'cseg':
                self.cseg.append(ln)
                continue
            # pseg
            is_label = ln and not ln[0].isspace() and not s.startswith(';') and not s.startswith('#')
            label = s.split()[0].rstrip(':') if is_label else None
            if cur is not None and cur.kind == 'func':
                cur.lines.append(ln)
                if re.match(r'\.size\s+%s\s*,' % re.escape(cur.name), s):
                    cur = None
                continue
            if is_label and not LOCAL_LABEL.match(label):
                if label in sized_funcs:
                    cur = Chunk('func', label)
                else:
                    cur = Chunk('data', label)
                cur.lines = pending + [ln]
                pending = []
                self.chunks.append(cur)
                continue
            if re.match(r'(def\s|\.type\s|\.size\s)', s):
                if cur is not None and cur.kind == 'data' and not s.startswith('.size'):
                    cur = None
                if cur is not None and cur.kind == 'data':
                    cur.lines.append(ln)
                else:
                    pending.append(ln)
                continue
            if cur is not None:
                cur.lines.append(ln)
            else:
                pending.append(ln)
        # leftovers (e.g. trailing even) are dropped

    def mangle(self, name):
        if name in self.statics:
            return '__s_%s_%s' % (self.base, name)
        return name


CALL_AT = re.compile(r'^\s*(bl|b)\s+@([A-Za-z_][\w$.]*)\s*$')


def rewrite_line(ln, fn, target_ok, inline=None):
    """Rewrite function references in one line.  fn(name)->(mangled, needs_tb)

    inline(name) gives the bank of a banked callee that a call in ROM can
    reach with the bank and address placed after the call (no RAM stub),
    or None."""
    s = ln.strip()
    if not s:
        return ln
    m = CALL_AT.match(ln) if inline else None
    if m:
        bank = inline(m.group(2))
        if bank is not None:
            name = fn(m.group(2), False)[0]
            if m.group(1) == 'bl':
                return '\tbl   @__trampc\n\tdata %s, %s' % (bank, name)
            return '\tmov  r11, r12\n\tbl   @__tramp\n\tdata %s, %s' % (bank, name)
    if re.match(r'(\.size|\.type)\s', s):
        # keep names in sync with mangling
        return IDENT.sub(lambda m: fn(m.group(0), True)[0], ln)
    if s.startswith('def'):
        return IDENT.sub(lambda m: m.group(0) if m.group(0) == 'def' else fn(m.group(0), True)[0], ln)
    is_label = not ln[0].isspace()
    head = ''
    body = ln
    if is_label:
        parts = ln.split(None, 1)
        head = fn(parts[0].rstrip(':'), True)[0]
        body = (' ' + parts[1]) if len(parts) > 1 else ''
        ln = head + body
        head, body = head, body
    # strip comment
    cpos = body.find(';')
    comment = ''
    if cpos >= 0:
        body, comment = body[:cpos], body[cpos:]
    toks = body.split(None, 1)
    if not toks:
        return head + body + comment
    op = toks[0]
    operands = toks[1] if len(toks) > 1 else ''
    direct_call = op in ('bl', 'b')

    def sub(m):
        name = m.group(0)
        mangled, tb = fn(name, False)
        if tb is None:
            return mangled
        if direct_call and target_ok(name):
            return mangled
        return '__tb_' + mangled if tb else mangled
    if op in ('data', 'li', 'bl', 'b', 'mov', 'c', 'ci', 'a', 'ai', 'blwp', 'ori', 'andi'):
        operands = IDENT.sub(sub, operands)
    lead = body[:len(body) - len(body.lstrip())]
    return head + lead + op + ((' ' + operands) if operands else '') + comment


def main():
    args = sys.argv[1:]
    work, first_bank, databanks, outbin = args[0], int(args[1]), args[2], args[3]
    groups = {'--res': [], '--banked': [], '--boot': [], '--lib': [], '--resobj': []}
    cur = None
    for a in args[4:]:
        if a in groups:
            cur = a
        else:
            groups[cur].append(a)
    os.makedirs(work, exist_ok=True)

    files = [AsmFile(p, True) for p in groups['--res'] if p.endswith('.s')]
    files += [AsmFile(p, False) for p in groups['--banked']]
    raw_res = [p for p in groups['--res'] if not p.endswith('.s')]

    # global function table: name -> (file, chunk)
    gfuncs = {}
    for f in files:
        for c in f.chunks:
            if c.kind == 'func':
                key = f.mangle(c.name)
                if key in gfuncs:
                    sys.exit('duplicate function %s in %s' % (key, f.path))
                gfuncs[key] = (f, c)

    noinline = set()

    def emit(f, assign):
        """Produce transformed assembly text for file f."""
        out = list(f.deflines)

        def make_fn(cur_bank):
            def fn(name, decl):
                if name in f.statics:
                    mangled = f.mangle(name)
                else:
                    mangled = name
                if decl:
                    return mangled, None
                if mangled not in gfuncs:
                    return mangled, None
                tf, tc = gfuncs[mangled]
                if not assign:
                    return mangled, False
                tbank = tc.bank
                if tbank == 'R':
                    return mangled, False
                # banked target
                if cur_bank == tbank:
                    return mangled, True       # direct only for bl/b
                return mangled, True
            return fn

        def inline_for(cur_bank):
            if f.resident:
                return None

            def inl(name):
                mangled = f.mangle(name) if name in f.statics else name
                if mangled not in gfuncs or gfuncs[mangled][0].resident:
                    return None
                if not assign:
                    return '0'              # sizing pass: assume every call crosses
                tb = gfuncs[mangled][1].bank
                return None if tb == cur_bank else str(tb)
            return inl

        def target_ok_for(cur_bank):
            def ok(name):
                mangled = f.mangle(name) if name in f.statics else name
                if mangled not in gfuncs or not assign:
                    return True
                tb = gfuncs[mangled][1].bank
                return tb == 'R' or tb == cur_bank
            return ok

        for c in f.chunks:
            if c.kind == 'func':
                bank = c.bank if assign else None
                if f.resident:
                    out.append('\tpseg')
                else:
                    out.append('\t.section .tb.%s.%s,"ax"' % (f.base, f.mangle(c.name)))
                out.append('\teven')
                fn = make_fn(bank if not f.resident else 'R')
                ok = target_ok_for(bank if not f.resident else 'R')
                inl = None if (assign and f.mangle(c.name) in noinline) else inline_for(bank)
                if c.name in f.statics:
                    out.append('\tdef\t%s' % f.mangle(c.name))
                for ln in c.lines:
                    out.append(rewrite_line(ln, fn, ok, inl))
            else:
                out.append('\tdseg')
                out.append('\teven')
                fn = make_fn('D')
                ok = lambda n: False
                for ln in c.lines:
                    out.append(rewrite_line(ln, fn, ok))
        if f.dseg:
            out.append('\tdseg')
            fn = make_fn('D')
            for ln in f.dseg:
                out.append(rewrite_line(ln, fn, lambda n: False))
        if f.cseg:
            out.append('\tcseg')
            out.extend(f.cseg)
        out.append('')
        return '\n'.join(out)

    # ---- pass 1: sizes
    for f in files:
        p = os.path.join(work, f.base + '.p1.s')
        open(p, 'w').write(emit(f, False))
        o = p[:-2] + '.o'
        run([AS, p, '-o', o])
        hdr = run([OBJDUMP, '-h', o])
        sizes = {}
        for m in re.finditer(r'^\s*\d+\s+(\S+)\s+([0-9a-f]+)\s', hdr, re.M):
            sizes[m.group(1)] = int(m.group(2), 16)
        for c in f.chunks:
            if c.kind == 'func':
                if f.resident:
                    c.bank = 'R'
                else:
                    c.size = sizes['.tb.%s.%s' % (f.base, f.mangle(c.name))]
        f.dsize = sizes.get('.data', 0)

    # ---- data image size -> number of banks
    data_total = sum(f.dsize for f in files) + 2048     # slack for hand asm data
    data_banks = (data_total + BANK_SIZE - 1) // BANK_SIZE
    data_bank = first_bank
    bank = first_bank + data_banks
    used = 0
    limit = BANK_SIZE - 16
    banks = {}
    for f in files:
        if f.resident:
            continue
        for c in f.chunks:
            if c.kind != 'func':
                continue
            if c.size > limit:
                sys.exit('function %s too big (%d)' % (c.name, c.size))
            if used + c.size + (used & 1) > limit:
                bank += 1
                used = 0
            used += c.size + (c.size & 1)
            c.bank = bank
            banks.setdefault(bank, []).append('.tb.%s.%s' % (f.base, f.mangle(c.name)))
    last_bank = bank

    # ---- pass 2: rewrite and link.  Inlining a call makes it longer; if
    # that puts a short jump gcc chose out of range, that function goes
    # back to stubs for its calls and the link is tried again.
    while True:
        objs = []
        needed_tb = set()
        for f in files:
            txt = emit(f, True)
            needed_tb.update(re.findall(r'__tb_([A-Za-z_][\w$.]*)', txt))
            p = os.path.join(work, f.base + '.s')
            open(p, 'w').write(txt)
            o = p[:-2] + '.o'
            run([AS, p, '-o', o])
            objs.append(o)

        # stubs
        needed_tb.add('main')
        st = ['\tpseg', '\teven']
        for n in sorted(needed_tb):
            b = gfuncs[n][1].bank
            st.append('\tdef\t__tb_%s' % n)
            st.append('__tb_%s' % n)
            st.append('\tmov  r11, r12')
            st.append('\tbl   @__tramp')
            st.append('\tdata %d, %s' % (b, n))
        p = os.path.join(work, 'stubs.s')
        open(p, 'w').write('\n'.join(st) + '\n')
        run([AS, p, '-o', p[:-2] + '.o'])
        objs.append(p[:-2] + '.o')

        for a in raw_res + groups['--boot']:
            o = os.path.join(work, os.path.basename(a) + '.o')
            run([AS, a, '-o', o])
            if a in groups['--boot']:
                boot_obj = o
            else:
                objs.append(o)

        # ---- linker script
        ls = []
        ls.append('SECTIONS {')
        ls.append('  .boot 0x6000 : AT(0) { %s(.text) }' % boot_obj)
        ls.append('  __RES_LMA = LOADADDR(.boot) + SIZEOF(.boot);')
        ls.append('  .res 0x2000 : AT(__RES_LMA) { __RES_START = .; *(.text) *(.text.*) . = ALIGN(2); __RES_END = .; }')
        ls.append('  __DATA_BANK = %d;' % data_bank)
        ls.append('  .data 0xA000 : AT(%d) { __DATA_START = .; *(.data) *(.data.*) . = ALIGN(2); __DATA_END = .; }' % (data_bank * BANK_SIZE))
        ls.append('  .bss (NOLOAD) : { __BSS_START = .; *(.bss) *(.bss.*) *(COMMON) . = ALIGN(2); __BSS_END = .; }')
        for b in sorted(banks):
            ls.append('  .bank%d 0x6000 : AT(%d) {' % (b, b * BANK_SIZE))
            for s in banks[b]:
                ls.append('    *(%s)' % s)
            ls.append('  }')
        ls.append('  /DISCARD/ : { *(.comment) }')
        ls.append('}')
        lsp = os.path.join(work, 'link.ld')
        open(lsp, 'w').write('\n'.join(ls) + '\n')

        elf = os.path.join(work, 'u3.elf')
        r = subprocess.run([LD, '--no-check-sections', '-T', lsp, '-o', elf, '-Map',
                            os.path.join(work, 'u3.map'), boot_obj] + objs + groups['--lib'],
                           capture_output=True, text=True)
        if r.returncode == 0:
            break
        bad = set(re.findall(r'\(\.tb\.[\w$.]+?\.([\w$.]+)\+0x[0-9a-f]+\): relocation truncated', r.stderr))
        if not bad or bad <= noinline:
            sys.stderr.write(r.stdout + r.stderr)
            sys.exit(1)
        noinline |= bad

    # ---- build the ROM image
    hdr = run([OBJDUMP, '-h', elf])
    secs = {}
    for m in re.finditer(r'^\s*\d+\s+(\S+)\s+([0-9a-f]+)\s+([0-9a-f]+)\s+([0-9a-f]+)\s', hdr, re.M):
        secs[m.group(1)] = (int(m.group(2), 16), int(m.group(3), 16), int(m.group(4), 16))
    nbanks = last_bank + 1
    total = 1
    while total < nbanks:
        total *= 2
    rom = bytearray(b'\xff' * (total * BANK_SIZE))
    db = open(databanks, 'rb').read()
    rom[BANK_SIZE:BANK_SIZE + len(db)] = db
    for name, (size, vma, lma) in secs.items():
        if name in ('.bss',) or size == 0:
            continue
        if not (name in ('.boot', '.res', '.data') or name.startswith('.bank')):
            continue
        raw = os.path.join(work, 'sec' + name + '.bin')
        run([OBJCOPY, '-O', 'binary', '-j', name, elf, raw])
        data = open(raw, 'rb').read()
        if name.startswith('.bank') and len(data) > BANK_SIZE:
            sys.exit('%s overflows: %d' % (name, len(data)))
        rom[lma:lma + len(data)] = data
    res = secs['.res']
    boot = secs['.boot']
    if boot[0] + res[0] > BANK_SIZE:
        sys.exit('bank 0 overflow: boot %d + resident %d' % (boot[0], res[0]))
    if 0x2000 + res[0] > 0x4000:
        sys.exit('resident code exceeds low RAM: %d' % res[0])
    dat = secs['.data']
    bss = secs.get('.bss', (0, 0xA000 + dat[0], 0))
    open(outbin, 'wb').write(rom)
    print('banks used: %d (rom %d KiB), code banks %d..%d, data image bank %d (%d banks)'
          % (nbanks, len(rom) // 1024, first_bank + data_banks, last_bank, data_bank, data_banks))
    print('resident: %d bytes (low RAM free %d), stubs %d' % (res[0], 0x2000 - res[0], len(needed_tb)))
    print('data %d + bss %d = %d bytes high RAM (end >%04X, stack room %d)'
          % (dat[0], bss[0], dat[0] + bss[0], 0xA000 + dat[0] + bss[0], 0x10000 - (0xA000 + dat[0] + bss[0])))


if __name__ == '__main__':
    main()
