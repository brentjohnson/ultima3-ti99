#!/usr/bin/env python3
"""One-time import of the original Mac sources into ti99/src/game.

Performs the mechanical part of the port:
  * Pascal string literals "\\p..." become length-prefixed C strings
  * Mac includes are replaced by "u3.h"
  * CFSTR string-array names become STR_ constants
  * PlaySoundFile(CFSTR("x"), ..) becomes PlaySfx(SFX_X)
  * preference look-ups become PREF_ constants
The rest of the port is done by hand on the imported copies.
"""
import os
import re
import sys

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..', '..'))
SRC = os.path.join(ROOT, 'Sources')


def c_string_len(body):
    n = 0
    i = 0
    while i < len(body):
        if body[i] == '\\':
            i += 1
            c = body[i]
            if c in '01234567':
                j = i
                while j < len(body) and j < i + 3 and body[j] in '01234567':
                    j += 1
                i = j
            elif c == 'x':
                i += 1
                while i < len(body) and body[i] in '0123456789abcdefABCDEF':
                    i += 1
            else:
                i += 1
            n += 1
        else:
            n += 1
            i += 1
    return n


def fix_pascal(text):
    def rep(m):
        body = m.group(1)
        n = c_string_len(body)
        # use an octal escape that cannot merge with a following digit
        return '"\\%03o" "%s"' % (n, body)
    return re.sub(r'"\\p((?:[^"\\]|\\.)*)"', rep, text)


def transform(text):
    text = text.replace('#import', '#include')
    text = re.sub(r'#include\s*[<"][^>"]*[>"]\s*\n', '', text)
    text = re.sub(r'PlaySoundFile\(CFSTR\("(\w+)"\)\s*,[^)]*\)',
                  lambda m: 'PlaySfx(SFX_%s)' % m.group(1).upper(), text)
    text = re.sub(r'CFPreferencesGetApp(?:Boolean|Integer)Value\((U3Pref\w+)\s*,[^;]*?NULL\)',
                  lambda m: 'PREF_%s' % m.group(1)[6:].upper(), text)
    text = re.sub(r'CFSTR\("(\w+)"\)', lambda m: 'STR_%s' % m.group(1).upper(), text)
    text = re.sub(r'GetLocalizedPascalString\(("[^"]*")\)', r'\1', text)
    text = fix_pascal(text)
    return '#include "u3.h"\n' + text


def main():
    out = sys.argv[1]
    os.makedirs(out, exist_ok=True)
    for src, dst in [('UltimaMain.c', 'u3main.c'), ('UltimaMisc.c', 'u3misc.c'),
                     ('UltimaSpellCombat.c', 'u3spell.c'), ('UltimaDngn.c', 'u3dngn.c'),
                     ('UltimaText.c', 'u3text.c'), ('UltimaAutocombat.c', 'u3auto.c'),
                     ('UltimaGraphics.c', 'u3gfx.c'), ('UltimaNew.c', 'u3new.c'),
                     ('UltimaMacIF.c', 'u3macif.c')]:
        with open(os.path.join(SRC, src), encoding='mac_roman') as f:
            t = f.read()
        p = os.path.join(out, dst)
        if os.path.exists(p):
            print('skip existing', p)
            continue
        with open(p, 'w') as f:
            f.write(transform(t))
        print('wrote', p)


if __name__ == '__main__':
    main()
