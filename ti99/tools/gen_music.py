"""Convert the Mac version's QuickTime music tracks (Resources/Music/Song_*.mov)
into a compact stream for the TI-99/4A sound chip (SN76489: three square-wave
tone channels and one noise channel).

The .mov files hold QuickTime Music Architecture events: a tune header that
names each part's General MIDI instrument, then 32/64-bit note and rest events
timed in 1/600 s.  Each song is one part playing up to five notes at once
(song 8 has four brass parts and a drum kit).

Output stream, one song (read by the resident player in src/sound.c):

    header:  rate, drop       envelope: every `rate` frames a note gets one
                              step quieter, at most `drop` steps
    0x01..0x7F                wait that many 1/60 s frames
    0x80 | ch<<4 | att, lo, hi
                              note on, tone channel ch (0..2), attenuation
                              att (0 loudest .. 15 off); lo, hi are the
                              chip's two period bytes (0x80|ch<<5|n&15 and
                              n>>4)
    0xB0 | ch                 note off, channel ch
    0xB3                      drum hit (noise channel)
    0x00                      end of song

Notes are given to channels offline.  When more than three sound at once the
highest and lowest are kept (melody and bass) and an inner voice is dropped.
"""
import os
import struct

CLOCK = 3579545
TIMESCALE_PER_FRAME = 10          # 600 units/s -> 60 frames/s
LOWEST = 45                       # A2 = 110 Hz: lowest pitch the chip can make

# Envelope per song, from its instrument: plucked or struck notes fade
# quickly, strings, choir and brass hold.
ENVELOPE = {
    7: (3, 9),      # harpsichord
    12: (4, 8),     # vibraphone
}
DEFAULT_ENVELOPE = (14, 3)


def _atoms(d, off, end, out):
    while off + 8 <= end:
        sz, typ = struct.unpack('>I4s', d[off:off + 8])
        hdr = 8
        if sz == 1:
            sz = struct.unpack('>Q', d[off + 8:off + 16])[0]
            hdr = 16
        if sz == 0:
            sz = end - off
        typ = typ.decode('latin1')
        out.append((typ, off, sz))
        if typ in ('moov', 'trak', 'mdia', 'minf', 'stbl', 'edts', 'dinf'):
            _atoms(d, off + hdr, off + sz, out)
        off += sz
    return out


def _words(b):
    n = len(b) // 4
    return list(struct.unpack('>%dI' % n, b[:n * 4]))


def load_mov(path):
    """Return (timescale, tune header bytes, event bytes)."""
    d = open(path, 'rb').read()
    A = _atoms(d, 0, len(d), [])
    find = lambda t: next((o, s) for (ty, o, s) in A if ty == t)
    off, _ = find('mdhd')
    ts = struct.unpack('>I', d[off + 20:off + 24])[0]
    off, sz = find('stsd')
    desc = d[off + 16:off + sz]
    dsz = struct.unpack('>I', desc[:4])[0]
    hdr = desc[16:dsz]
    off, _ = find('stsz')
    n = struct.unpack('>I', d[off + 16:off + 20])[0]
    sizes = struct.unpack('>%dI' % n, d[off + 20:off + 20 + 4 * n])
    off, _ = find('stco')
    m = struct.unpack('>I', d[off + 12:off + 16])[0]
    chunks = struct.unpack('>%dI' % m, d[off + 16:off + 16 + 4 * m])
    assert m == n, 'expected one sample per chunk'
    data = b''.join(d[c:c + s] for c, s in zip(chunks, sizes))
    return ts, hdr, data


def parse_parts(hdr):
    """part number -> General MIDI instrument number (drum kits are > 16384)."""
    w = _words(hdr)
    i = 0
    parts = {}
    while i < len(w):
        t = w[i] >> 28
        if t == 0xF:
            part = (w[i] >> 16) & 0xFFF
            ln = w[i] & 0xFFFF
            body = w[i + 1:i + ln - 1]
            sub = (w[i + ln - 1] >> 16) & 0x3FFF
            if sub == 1:            # note request
                raw = struct.pack('>%dI' % len(body), *body)
                gm = struct.unpack('>i', raw[8 + 72:8 + 76])[0]
                parts[part] = gm
            i += ln
        elif t == 3 and ((w[i] >> 16) & 0xFF) == 0:
            break
        else:
            i += 1
    return parts


def parse_events(data):
    """Return (end time, [(time, part, pitch, velocity, duration)])."""
    w = _words(data)
    i = 0
    t = 0
    ev = []
    while i < len(w):
        x = w[i]
        if x >> 29 == 0:                        # rest: advance time
            t += x & 0xFFFFFF
            i += 1
        elif x >> 29 == 1:                      # note
            ev.append((t, (x >> 24) & 0x1F, ((x >> 18) & 0x3F) + 32, (x >> 11) & 0x7F, x & 0x7FF))
            i += 1
        elif x >> 29 == 2:                      # controller
            i += 1
        elif x >> 29 == 3:                      # marker
            if ((x >> 16) & 0xFF) == 0:         # end
                break
            i += 1
        elif x >> 28 == 9:                      # extended note
            y = w[i + 1]
            pitch = x & 0xFFFF
            if pitch > 127:
                pitch >>= 8
            ev.append((t, (x >> 16) & 0xFFF, pitch, (y >> 22) & 0x7F, y & 0x3FFFFF))
            i += 2
        elif x >> 28 in (0xA, 0xB, 0xC):
            i += 2
        elif x >> 28 == 0xF:
            i += x & 0xFFFF
        else:
            raise ValueError('unknown QuickTime music event %08x' % x)
    return t, ev


def period_bytes(ch, pitch):
    f = 440.0 * 2 ** ((pitch - 69) / 12.0)
    n = int(round(CLOCK / (32.0 * f)))
    n = max(1, min(1023, n))
    return 0x80 | (ch << 5) | (n & 15), n >> 4


def convert(path):
    ts, hdr, data = load_mov(path)
    assert ts == 600, ts
    parts = parse_parts(hdr)
    end, ev = parse_events(data)
    drums = {p for p, gm in parts.items() if gm > 16384}
    notes = [e for e in ev if e[1] not in drums]
    hits = [e for e in ev if e[1] in drums]
    shift = 0
    while notes and min(e[2] for e in notes) + shift < LOWEST:
        shift += 12
    gm = next((g for p, g in sorted(parts.items()) if p not in drums), 0)
    rate, drop = ENVELOPE.get(gm, DEFAULT_ENVELOPE)

    fr = lambda u: int(round(u / float(TIMESCALE_PER_FRAME)))
    # (frame, order, kind, ...): note-offs sort before note-ons in a frame
    todo = []
    for t, part, pitch, vel, dur in notes:
        s = fr(t)
        todo.append((s, 1, 'on', pitch + shift, vel, max(1, fr(t + dur) - s)))
    for t, part, pitch, vel, dur in hits:
        todo.append((fr(t), 2, 'drum'))
    todo.sort(key=lambda e: (e[0], e[1], -(e[3] if len(e) > 3 else 0)))

    chans = [None, None, None]          # (end frame, pitch)
    out = []                            # (frame, bytes)
    dropped = 0
    for e in todo:
        f = e[0]
        if e[2] == 'drum':
            out.append((f, bytes([0xB3])))
            continue
        _, _, _, pitch, vel, length = e
        # free channels whose note has ended (note-off written below)
        free = [c for c in range(3) if chans[c] is None or chans[c][0] <= f]
        if free:
            c = free[0]
        else:
            active = sorted(range(3), key=lambda c: chans[c][1])
            lo, mid, hi = active
            if pitch > chans[hi][1]:
                c = mid                 # new melody note: drop an inner voice
            elif pitch < chans[lo][1]:
                c = mid                 # new bass note
            else:
                dropped += 1
                continue
        att = 1 + (127 - vel) // 24
        a, b = period_bytes(c, pitch)
        out.append((f, bytes([0x80 | (c << 4) | att, a, b])))
        chans[c] = (f + length, pitch)
        out.append((f + length, ('off', c)))

    return _encode(out, rate, drop, end, dropped)


def _encode(out, rate, drop, end, dropped):
    # `out` lists each note-on followed by its ('off', channel) entry.
    # A newer note on the same channel replaces the old one, so an off is
    # written only if the note it ends is still the one sounding.
    pairs = []
    i = 0
    while i < len(out):
        f, x = out[i]
        if not isinstance(x, tuple) and x[0] != 0xB3:
            off_f, off = out[i + 1]
            pairs.append((f, x, off_f, off[1]))
            i += 2
        else:
            pairs.append((f, x, None, None))
            i += 1
    timeline = []
    for f, x, off_f, c in pairs:
        timeline.append((f, 1, x, c, off_f))
        if off_f is not None:
            timeline.append((off_f, 0, None, c, f))
    timeline.sort(key=lambda e: (e[0], e[1]))
    cur = [None, None, None]            # (start, end) of sounding note
    body = bytearray([rate, drop])
    now = 0

    def wait_to(f):
        nonlocal now
        while f - now > 0:
            n = min(127, f - now)
            body.append(n)
            now += n

    for f, kind, x, c, other in timeline:
        if kind == 1:
            wait_to(f)
            body.extend(x)
            if x[0] != 0xB3:
                cur[c] = (f, other)
        else:
            if cur[c] is not None and cur[c] == (other, f):
                wait_to(f)
                body.append(0xB0 | c)
                cur[c] = None
    wait_to(max(now, int(round(end / float(TIMESCALE_PER_FRAME)))))
    body.append(0)
    return bytes(body), dropped


SONGS = ['1', '2', '3', '4', '5', '6', '7', '8', None, 'A', 'B']   # gSong 1..11


def all_songs(root):
    """List of (song number 1..11, stream or None)."""
    res = []
    for i, name in enumerate(SONGS):
        if name is None:
            res.append((i + 1, None))
            continue
        path = os.path.join(root, 'Resources', 'Music', 'Song_%s.mov' % name)
        stream, dropped = convert(path)
        res.append((i + 1, stream))
    return res


if __name__ == '__main__':
    import sys
    root = sys.argv[1] if len(sys.argv) > 1 else os.path.join(os.path.dirname(__file__), '..', '..')
    total = 0
    for num, s in all_songs(root):
        if s is None:
            print('song %2d: none' % num)
            continue
        total += len(s)
        print('song %2d: %5d bytes' % (num, len(s)))
    print('total %d' % total)
