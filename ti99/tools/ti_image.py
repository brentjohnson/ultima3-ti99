"""Image conversion to the TMS9918A bitmap (Graphics II) format.

Every horizontal run of 8 pixels may only use two colours.  Pattern bytes
hold the foreground bits; colour bytes hold (fg << 4) | bg.
"""
import os
import numpy as np
from PIL import Image, ImageEnhance

# TMS9918A palette (index 0 = transparent, rendered as black here)
PALETTE = np.array([
    (0, 0, 0), (0, 0, 0), (33, 200, 66), (94, 220, 120),
    (84, 85, 237), (125, 118, 252), (212, 82, 77), (66, 235, 245),
    (252, 85, 84), (255, 121, 120), (212, 193, 84), (230, 206, 128),
    (33, 176, 59), (201, 91, 186), (204, 204, 204), (255, 255, 255)], dtype=float)
COLORS = list(range(1, 16))
PAIRS = [(a, b) for i, a in enumerate(COLORS) for b in COLORS[i:]]


def _best_pair(seg):
    """seg: (8,3) float array.  Returns (fg, bg, bits, chosen colours)."""
    best = None
    d = ((seg[:, None, :] - PALETTE[None, 1:, :]) ** 2).sum(axis=2)   # (8,15)
    for a, b in PAIRS:
        da = d[:, a - 1]
        db = d[:, b - 1]
        err = np.minimum(da, db).sum()
        if best is None or err < best[0]:
            best = (err, a, b, da <= db)
    _, a, b, use_a = best
    return a, b, use_a


def convert(im, dither=True, strength=1.0):
    """Convert an RGB PIL image (width multiple of 8) into per-row data.

    Returns (bits, fgbg) where bits[y][x//8] is the pattern byte and
    fgbg[y][x//8] the colour byte, laid out by pixel row."""
    a = np.asarray(im.convert('RGB'), dtype=float).copy()
    h, w, _ = a.shape
    pat = np.zeros((h, w // 8), dtype=np.uint8)
    col = np.zeros((h, w // 8), dtype=np.uint8)
    for y in range(h):
        for sx in range(0, w, 8):
            seg = np.clip(a[y, sx:sx + 8], 0, 255)
            ca, cb, use_a = _best_pair(seg)
            byte = 0
            for i in range(8):
                c = ca if use_a[i] else cb
                if c == ca and ca != cb:
                    byte |= 0x80 >> i
                if dither:
                    err = (seg[i] - PALETTE[c]) * strength
                    x = sx + i
                    if x + 1 < w:
                        a[y, x + 1] += err * 7 / 16
                    if y + 1 < h:
                        if x > 0:
                            a[y + 1, x - 1] += err * 3 / 16
                        a[y + 1, x] += err * 5 / 16
                        if x + 1 < w:
                            a[y + 1, x + 1] += err * 1 / 16
            if ca == cb:
                byte = 0
            pat[y, sx // 8] = byte
            col[y, sx // 8] = (ca << 4) | cb
    return pat, col


def to_cells(pat, col, cells_w, cells_h):
    """Re-order row data into VDP cell order: for each cell row, each cell's
    8 bytes, left to right."""
    p = bytearray()
    c = bytearray()
    for cy in range(cells_h):
        for cx in range(cells_w):
            for r in range(8):
                p.append(int(pat[cy * 8 + r, cx]))
                c.append(int(col[cy * 8 + r, cx]))
    return bytes(p), bytes(c)


def _canonical_rows(pat, col):
    """Give the rows of a tile one colour pair in one order where they can.

    The water, lava and other animated tiles are redrawn by writing pattern
    bytes and then colour bytes.  If one row is stored as blue-on-black and
    the next as black-on-blue, the moment between the two writes shows
    solid blue bars.  With the same pair and order in every row, a scroll
    only changes patterns.  Pixels look exactly the same as before."""
    h, w = pat.shape
    rows = [(y, x) for y in range(h) for x in range(w)]
    pairs = {}
    count = {}
    for y, x in rows:
        fg, bg = col[y, x] >> 4, col[y, x] & 15
        on = bin(int(pat[y, x])).count('1')
        count[fg] = count.get(fg, 0) + on
        count[bg] = count.get(bg, 0) + 8 - on
        if fg != bg:
            k = (min(fg, bg), max(fg, bg))
            pairs[k] = pairs.get(k, 0) + 1
    if not pairs:
        return pat, col
    a, b = max(pairs, key=pairs.get)
    # the rarer colour is the foreground, so empty rows have pattern 0
    fg, bg = (a, b) if count.get(a, 0) <= count.get(b, 0) else (b, a)
    pat, col = pat.copy(), col.copy()
    for y, x in rows:
        f, g = col[y, x] >> 4, col[y, x] & 15
        p = int(pat[y, x])
        if f == g:                              # one colour across the row
            if f == fg:
                p = 0xFF
            elif f == bg:
                p = 0
            else:
                continue
        elif (f, g) == (bg, fg):
            p ^= 0xFF
        elif (f, g) != (fg, bg):
            continue
        pat[y, x] = p
        col[y, x] = (fg << 4) | bg
    return pat, col


def convert_tile16(tile):
    """16x16 tile -> 128 bytes: patterns TL,TR,BL,BR then colours in the same order."""
    pat, col = _canonical_rows(*convert(tile, dither=False))
    p = bytearray()
    c = bytearray()
    for cy in range(2):
        for cx in range(2):
            for r in range(8):
                p.append(int(pat[cy * 8 + r, cx]))
                c.append(int(col[cy * 8 + r, cx]))
    return bytes(p) + bytes(c)


def _fit(im, w, h, bg=(0, 0, 0)):
    im = im.convert('RGB')
    s = min(w / im.size[0], h / im.size[1])
    nw, nh = max(1, int(im.size[0] * s)), max(1, int(im.size[1] * s))
    im = im.resize((nw, nh), Image.LANCZOS)
    out = Image.new('RGB', (w, h), bg)
    out.paste(im, ((w - nw) // 2, (h - nh) // 2))
    return out


def _exodus_labels(path, w, h):
    """Redraw the shaded 3D EXODUS artwork as flat TI colours: green faces,
    a light yellow rim and a red extrusion.  Converting the shading directly
    leaves speckles and colour clash; flat regions convert cleanly."""
    hsv = np.asarray(Image.open(path).convert('HSV')).astype(int)
    hue, val = hsv[..., 0], hsv[..., 2]
    lit = val > 40
    cls = np.ones(hue.shape, int)                       # black
    cls[lit & (hue >= 55) & (hue < 115)] = 2            # face: medium green
    cls[lit & (hue >= 20) & (hue < 55)] = 11            # rim: light yellow
    red = lit & (hue < 20)
    cls[red] = 6                                        # extrusion: dark red
    cls[red & (val >= 170)] = 8                         # its lit parts
    # Shrink by area coverage; the thin rim gets extra weight to stay whole
    weights = {1: 1.0, 2: 1.0, 11: 1.3, 6: 1.0, 8: 0.8}
    keys = list(weights)
    cov = [np.asarray(Image.fromarray(((cls == c) * 255).astype(np.uint8))
                      .resize((w, h), Image.BOX), float) * weights[c] for c in keys]
    lab = np.array(keys)[np.stack(cov).argmax(0)]
    # Clean up: lava specks of yellow inside the red, and black crack or
    # lava specks inside green or red areas
    pad = np.pad(lab, 1, constant_values=1)
    for y in range(h):
        for x in range(w):
            nb = pad[y:y + 3, x:x + 3]
            redn = ((nb == 6) | (nb == 8)).sum()
            if lab[y, x] == 11 and not (nb == 2).any() and redn >= 3:
                lab[y, x] = 6
            elif lab[y, x] == 1 and (nb == 2).sum() >= 5:
                lab[y, x] = 2
            elif lab[y, x] == 1 and redn >= 5:
                lab[y, x] = 6
    return lab


def convert_indexed(idx):
    """Convert an image already in palette indices.  Each 8-pixel span only
    takes colours that appear in it, so no in-between colour shows up where
    three colours meet; green and black are kept before rim or red."""
    h, w = idx.shape
    wt = np.ones(16)
    wt[1], wt[2] = 1.2, 1.5
    pat = np.zeros((h, w // 8), dtype=np.uint8)
    col = np.zeros((h, w // 8), dtype=np.uint8)
    for y in range(h):
        for sx in range(0, w, 8):
            seg = idx[y, sx:sx + 8]
            cs = sorted(set(seg.tolist()))
            if len(cs) == 1:
                pat[y, sx // 8] = 0
                col[y, sx // 8] = (cs[0] << 4) | cs[0]
                continue
            best = None
            for i, a in enumerate(cs):
                for b in cs[i + 1:]:
                    da = ((PALETTE[seg] - PALETTE[a]) ** 2).sum(1) * wt[seg]
                    db = ((PALETTE[seg] - PALETTE[b]) ** 2).sum(1) * wt[seg]
                    err = np.minimum(da, db).sum()
                    if best is None or err < best[0]:
                        best = (err, a, b, da <= db)
            _, a, b, use_a = best
            byte = 0
            for i in range(8):
                if use_a[i]:
                    byte |= 0x80 >> i
            pat[y, sx // 8] = byte
            col[y, sx // 8] = (a << 4) | b
    return pat, col


def title_screen(root):
    """Full screen title: EXODUS across the top (rows 0-9, also used alone
    as the menu header) and the Ultima III logo below it (rows 10-15)."""
    img = os.path.join(root, 'Images')
    top = np.ones((80, 256), int)
    # 240x68 placed 5 pixels in gives the least colour clash at span edges
    top[6:74, 5:245] = _exodus_labels(os.path.join(img, 'Exodus.png'), 240, 68)
    tpat, tcol = convert_indexed(top)
    canvas = Image.new('RGB', (256, 112), (0, 0, 0))
    logo = _fit(Image.open(os.path.join(img, 'UltimaLogo.png')), 208, 44)
    canvas.paste(logo, (24, 2))
    bpat, bcol = convert(canvas, dither=False)
    return to_cells(np.vstack([tpat, bpat]), np.vstack([tcol, bcol]), 32, 24)


AREA_IMAGES = [('shrine', 'Shrine.jpg'), ('fountain', 'Fountain.jpg'),
               ('timelord', 'TimeLord.jpg'), ('rod', 'Rod.jpg')]


def area_images(root):
    out = []
    for name, fn in AREA_IMAGES:
        im = _fit(Image.open(os.path.join(root, 'Images', fn)), 176, 176)
        im = ImageEnhance.Color(ImageEnhance.Contrast(im).enhance(1.3)).enhance(1.4)
        pat, col = convert(im, strength=0.55)
        out.append((name, to_cells(pat, col, 22, 22)))
    return out


def preview(pat_cells, col_cells, cells_w, cells_h, path):
    """Render converted data back into a PNG for checking."""
    im = Image.new('RGB', (cells_w * 8, cells_h * 8))
    px = im.load()
    i = 0
    for cy in range(cells_h):
        for cx in range(cells_w):
            for r in range(8):
                b = pat_cells[i]
                c = col_cells[i]
                fg, bg = c >> 4, c & 15
                for k in range(8):
                    cc = fg if b & (0x80 >> k) else bg
                    px[cx * 8 + k, cy * 8 + r] = tuple(int(v) for v in PALETTE[cc])
                i += 1
    im.save(path)
