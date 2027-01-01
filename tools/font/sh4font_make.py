r"""sh4font_make.py: SH4 Refined v3.43 FN343, the HD menu font sheets.

Renders the game's glyph set (fonts 0 and 1, Latin-1 / cp1252 glyphs 0x20..0xFF) from an OFL TrueType font into the
layout the game's glyph cache uses, at 4x: every glyph keeps the stock width, kerning and cell (font 0 = 24 x 32,
font 1 = 20 x 26 layout units, baseline and cap height measured from the stock glyphs), so no text moves. Output:
fonts\<Name>.sh4font for the runtime loader (src\font.inc, [Textures] MenuFont = <Name>) and a preview PNG.

The stock font file (the user's own data\fontdata_kr.bin) is read for its METRICS only: widths, kerning, baseline,
cap height. The .sh4font holds a CRC32 of the width + kerning tables (the loader checks it against the live font), never
a stock glyph pixel. Font files are untrusted data: run with python -I.

usage: python -I sh4font_make.py --game "<your Silent Hill 4 folder>" --fonts <third_party\\fonts> --out <fonts>
       [--only Name] [--preview <dir>]
       [--cyr <src\\cyr_sim.h>]   v4.2.0 CYR: makes fonts\\<Name>.sh4cyr (the Cyrillic letters) INSTEAD of the sheets

.sh4cyr (little endian; src\cyrfont_sim.h): the 46 Cyrillic letters that borrow a one-byte code (kCyrOwnCode / kCyrOwnCp are
read from cyr_sim.h; the codes stand in the file and the loader checks them, so file and dll cannot disagree unseen):
  header 64 bytes: 'SH4C', version 1, scale 4, nfonts 2, cellW 104, cellH 136, count 46, CRC32 of all bytes behind the
  header, name[32]; then the 46 codes, padded to 48
  per font (2 times): fontIndex u32, glyphW u32, glyphH u32, metricsCrc u32 (the stock font, as above), 46 widths,
  46 kerning bytes (low nibble = left, high nibble = right), then 46 cells of 104 x 136 pixels, one behind the other,
  4-bit coverage as in the sheets.
Widths and kerning are ONE table for every family, made from EB Garamond (so a menu keeps its layout when Menu Font is
switched); another family's letter is fitted into that width, as the Latin letters are into the stock widths.

.sh4font (little endian; src\font.inc FnFileHdr / FnFontHdr):
  header 64 bytes: 'SH4F', version 1, scale 4, nfonts 2, cellW 104, cellH 136, cols 16, rows 14, name[32]
  per font (nfonts times): fontIndex u32, glyphW u32, glyphH u32, metricsCrc u32 (CRC32 of the 0xE0 widths + 0xE0
  kerning bytes of the font it was made for), have[0xE0] (1 = the sheet has the glyph), pad to 16, then the sheet:
  (cols * cellW) x (rows * cellH) pixels, 4-bit coverage, two pixels a byte (low nibble = even x), rows top down.
  Glyph i (Latin-1 character i + 0x20) sits in cell (i % 16, i / 16), drawn from the cell's top-left corner like the
  game's own decoder (TextDecodeGlyph 0x556BC0).
"""
import argparse, math, os, re, struct, sys, zlib, statistics

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from fontlib import StockFont, TrueType, flatten, raster, png_write, NGLYPH  # noqa: E402

SCALE = 4
CELL_W, CELL_H = 26 * SCALE, 34 * SCALE       # the cache page's cell (26 x 34 texels) at 4x
COLS, ROWS = 16, 14                           # 224 glyphs
VERSION = 1

# family name (the ini value) -> source files (relative to --fonts) and per-font emboldening (HD px; 0 = none).
# Cormorant Garamond's variable font defaults to its Light master: emboldened to sit near the stock weight.
FAMILIES = {
    'EBGaramond': {'title': 'EB Garamond', 'ttf': {0: r'EBGaramond\EBGaramond[wght].ttf', 1: r'EBGaramond\EBGaramond[wght].ttf'},
                   'bold': {0: 0.0, 1: 0.35}},
    'CormorantGaramond': {'title': 'Cormorant Garamond', 'ttf': {0: r'CormorantGaramond\CormorantGaramond[wght].ttf',
                                                         1: r'CormorantGaramond\CormorantGaramond[wght].ttf'},
                  'bold': {0: 0.9, 1: 0.9}},
    'CrimsonText': {'title': 'Crimson Text', 'ttf': {0: r'CrimsonText\CrimsonText-Regular.ttf', 1: r'CrimsonText\CrimsonText-Regular.ttf'},
                    'bold': {0: 0.0, 1: 0.2}},
}
# Unicode stand-ins for characters a font lacks (soft hyphen, micro sign)
SUBST = {0xAD: [0x2D], 0xB5: [0x3BC], 0x2010: [0x2D]}


def char_of(i):
    """Glyph i of the game's font -> the Unicode character it shows (cp1252 for 0x80..0x9F, Latin-1 above)."""
    b = bytes([i + 0x20])
    try:
        return ord(b.decode('cp1252'))
    except UnicodeDecodeError:
        return None


def stock_metrics(sf):
    """Baseline row and cap height (rows) of a stock font, from 'H' and 'x'."""
    def ink_rows(c):
        g = sf.glyph(ord(c) - 0x20)
        ys = [y for y, r in enumerate(g) if any(r)]
        return min(ys), max(ys)
    ht, hb = ink_rows('H')
    return hb + 1, hb + 1 - ht      # baseline (first row below the ink), cap height


def metrics_crc(sf):
    return zlib.crc32(sf.widths + sf.kern) & 0xFFFFFFFF


def bbox(contours):
    xs = [p[0] for c in contours for p in c]
    ys = [p[1] for c in contours for p in c]
    return (min(xs), min(ys), max(xs), max(ys)) if xs else None


def draw_glyph(cont, tw, k, sx, base, gh, bold):
    """One glyph's coverage map (CELL sized rows), its ink centred in tw HD pixels; (map, 1 = it was squeezed to fit)."""
    squeezed = 0
    x0, y0, x1, y1 = bbox(cont)
    inkw = max(1e-6, x1 - x0)
    if inkw * sx > tw - 2 * bold:                # squeeze to the stock width (emboldening grows the ink)
        sx = max(1e-6, (tw - 2 * bold)) / inkw
        squeezed = 1
    ox = (tw - inkw * sx) / 2.0 - x0 * sx
    polys = flatten(cont, sx, k, ox, base * SCALE, steps=10)
    if bold > 0:
        cov = None
        offs = [(0, 0)] + [(bold * dx, bold * dy) for dx, dy in
                           ((1, 0), (-1, 0), (0, 1), (0, -1), (0.7, 0.7), (-0.7, 0.7), (0.7, -0.7), (-0.7, -0.7))]
        for dx, dy in offs:
            c = raster([[(px + dx, py + dy) for px, py in p] for p in polys], CELL_W, gh)
            if cov is None:
                cov = c
            else:
                for y in range(gh):
                    a, b = cov[y], c[y]
                    for x in range(CELL_W):
                        if b[x] > a[x]:
                            a[x] = b[x]
    else:
        cov = raster(polys, CELL_W, gh)
    cov += [[0.0] * CELL_W for _ in range(CELL_H - gh)]
    for row in cov:                               # nothing right of the 24-unit quad (+1 texel of filter room)
        for x in range(min(CELL_W, (24 + 1) * SCALE), CELL_W):
            row[x] = 0.0
    return cov, squeezed


def family_scale(tt, sf):
    """(HD px per font unit, the horizontal factor, baseline, cap rows) of a family in a stock font."""
    base, capr = stock_metrics(sf)
    cap = tt.capH or tt.upem * 0.65
    k = capr * SCALE / cap                       # HD px per font unit: cap heights match
    # global horizontal factor: the family's letters against the stock ink widths (never wider than 1.0)
    ratios = []
    for c in 'ABCDEFGHKLMNOPRSTUVWXYZabcdeghknopqsuvwxyz':
        i = ord(c) - 0x20
        g = tt.cmap.get(ord(c))
        if g is None or not sf.widths[i]:
            continue
        bb = bbox(tt.contours(g))
        if bb and bb[2] > bb[0]:
            ratios.append(sf.widths[i] * SCALE / ((bb[2] - bb[0]) * k))
    cx = min(1.0, max(0.8, statistics.median(ratios))) if ratios else 1.0
    return k, cx, base, capr


def render_font(tt, sf, bold):
    """224 glyph coverage maps (lists of rows, CELL sized) or None where the sheet has no glyph."""
    k, cx, base, capr = family_scale(tt, sf)
    gh = sf.ch * SCALE
    out, info = [], {'k': k, 'cx': cx, 'base': base, 'cap': capr, 'squeezed': 0, 'missing': []}
    for i in range(NGLYPH):
        w = sf.widths[i]
        u = char_of(i)
        if not w or u is None:
            out.append(None)
            continue
        g = None
        for cand in [u] + SUBST.get(u, []):
            g = tt.cmap.get(cand)
            if g is not None:
                break
        if g is None:
            info['missing'].append(i + 0x20)
            out.append(None)
            continue
        cont = tt.contours(g)
        tw = w * SCALE
        if not cont:                              # a blank glyph (space, nbsp)
            out.append([[0.0] * CELL_W for _ in range(CELL_H)])
            continue
        cov, sq = draw_glyph(cont, tw, k, k * cx, base, gh, bold)
        info['squeezed'] += sq
        out.append(cov)
    return out, info


def build(name, fam, fonts_dir, kr, out_dir, preview_dir):
    secs, infos = [], []
    for e in (0, 1):
        sf = StockFont(kr, e)
        tt = TrueType(os.path.join(fonts_dir, fam['ttf'][e]))
        glyphs, info = render_font(tt, sf, fam['bold'][e])
        info['font'] = tt.name
        infos.append(info)
        W, H = COLS * CELL_W, ROWS * CELL_H
        nib = bytearray(W * H)
        have = bytearray(NGLYPH)
        for i, cov in enumerate(glyphs):
            if cov is None:
                continue
            have[i] = 1
            ox, oy = (i % COLS) * CELL_W, (i // COLS) * CELL_H
            for y in range(CELL_H):
                row = cov[y]
                base = (oy + y) * W + ox
                for x in range(CELL_W):
                    v = row[x]
                    if v > 0:
                        nib[base + x] = min(15, int(v * 15 + 0.5))
        packed = bytes((nib[j] | (nib[j + 1] << 4)) for j in range(0, len(nib), 2))
        hdr = struct.pack('<IIII', e, sf.cw, sf.ch, metrics_crc(sf)) + bytes(have)
        hdr += b'\0' * ((-len(hdr)) % 16)
        secs.append(hdr + packed)
        if preview_dir:
            png_write(os.path.join(preview_dir, '%s_font%d_sheet.png' % (name, e)), W, H,
                      bytes(min(255, v * 17) for v in nib), 1)
    nm = fam['title'].encode('ascii')[:31]
    head = b'SH4F' + struct.pack('<IIIIIII', VERSION, SCALE, 2, CELL_W, CELL_H, COLS, ROWS) + nm + b'\0' * (32 - len(nm))
    assert len(head) == 64
    path = os.path.join(out_dir, name + '.sh4font')
    with open(path, 'wb') as f:
        f.write(head)
        for s in secs:
            f.write(s)
    # the family's licence travels with the sheet (OFL 1.1: the licence accompanies every copy)
    lic = os.path.join(fonts_dir, os.path.dirname(fam['ttf'][0]), 'OFL.txt')
    with open(lic, 'rb') as f:
        txt = f.read()
    with open(os.path.join(out_dir, name + '.OFL.txt'), 'wb') as f:
        f.write(txt)
    return path, infos


# ---------------------------------------------------------------- v4.2.0 CYR: the Cyrillic letters (.sh4cyr)
CYR_FAMILIES = ('EBGaramond', 'CormorantGaramond')   # Stock, Crimson Text and Custom draw EB Garamond's
CYR_WIDTH_MAX = {0: 24, 1: 20}                       # the quads' widths
# the side bearings, in the order of kCyrOwnCp: the stock kerning nibbles of the Latin letters whose left / right side looks
# like the letter's own (Be = the left of E, the right of B)
CYR_SIDES = ('EB EF AA XX SB HH HH AH HH YY OO HH YH HH HH TB HH HB SO HO SH '
             'oo no nc aa xx so nn nn nk xn nn nn nn ss oo nn nn nn nn so nn no so no an').split()


def cyr_table(path):
    """[(code, Unicode)] in the file's order, from src\\cyr_sim.h."""
    t = open(path, encoding='ascii').read()

    def arr(name):
        m = re.search(name + r'\[CYR_OWN\]\s*=\s*\{([^}]*)\}', t)
        return [int(v, 16) for v in re.findall(r'0x([0-9A-Fa-f]+)', m.group(1))]
    c, u = arr('kCyrOwnCode'), arr('kCyrOwnCp')
    assert len(c) == len(u) == len(CYR_SIDES) == 46 and len(set(c)) == 46 and all(0x80 <= v <= 0xFF for v in c)
    return list(zip(c, u))


def cyr_metrics(tt, sf, letters, bold):
    """(widths, kerning) of the letters, from EB Garamond."""
    k, cx, base, capr = family_scale(tt, sf)
    ws, ks = bytearray(), bytearray()
    for (_, u), (l, r) in zip(letters, CYR_SIDES):
        x0, _, x1, _ = bbox(tt.contours(tt.cmap[u]))
        ws.append(min(CYR_WIDTH_MAX[sf.entry], max(3, math.ceil(((x1 - x0) * k * cx + 2 * bold) / SCALE - 0.15))))
        ks.append((sf.kern[ord(l) - 0x20] & 15) | (sf.kern[ord(r) - 0x20] & 0xF0))
    return bytes(ws), bytes(ks)


def build_cyr(name, fam, fonts_dir, kr, out_dir, letters):
    body = bytes(c for c, _ in letters) + b'\0' * 2
    info = []
    ref = FAMILIES['EBGaramond']
    for e in (0, 1):
        sf = StockFont(kr, e)
        ws, ks = cyr_metrics(TrueType(os.path.join(fonts_dir, ref['ttf'][e])), sf, letters, ref['bold'][e])
        tt = TrueType(os.path.join(fonts_dir, fam['ttf'][e]))
        k, cx, base, capr = family_scale(tt, sf)
        body += struct.pack('<IIII', e, sf.cw, sf.ch, metrics_crc(sf)) + ws + ks
        squeezed = []
        for j, (_, u) in enumerate(letters):
            cont = tt.contours(tt.cmap[u])
            x0, y0, x1, y1 = bbox(cont)
            if base * SCALE - y1 * k < 0 or base * SCALE - y0 * k > sf.ch * SCALE + 3:  # (+ 3: ef's foot, cut as the Latin p's is)
                raise ValueError('U+%04X does not fit the cell' % u)
            cov, sq = draw_glyph(cont, ws[j] * SCALE, k, k * cx, base, sf.ch * SCALE, fam['bold'][e])
            nib = [min(15, int(v * 15 + 0.5)) for row in cov for v in row]
            if not any(nib):
                raise ValueError('U+%04X is empty' % u)
            if sq:
                squeezed.append('U+%04X %.2f' % (u, ws[j] * SCALE / ((x1 - x0) * k * cx)))
            body += bytes(nib[i] | (nib[i + 1] << 4) for i in range(0, len(nib), 2))
        info.append((list(ws), squeezed))
    nm = fam['title'].encode('ascii')[:31]
    head = b'SH4C' + struct.pack('<7I', 1, SCALE, 2, CELL_W, CELL_H, len(letters), zlib.crc32(body) & 0xFFFFFFFF)
    path = os.path.join(out_dir, name + '.sh4cyr')
    with open(path, 'wb') as f:
        f.write(head + nm + b'\0' * (32 - len(nm)) + body)
    return path, info


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--game', required=True)
    ap.add_argument('--fonts', required=True)
    ap.add_argument('--out', required=True)
    ap.add_argument('--only')
    ap.add_argument('--preview')
    ap.add_argument('--cyr')
    a = ap.parse_args()
    kr = os.path.join(a.game, 'data', 'fontdata_kr.bin')
    os.makedirs(a.out, exist_ok=True)
    if a.cyr:
        letters = cyr_table(a.cyr)
        for name in CYR_FAMILIES:
            if a.only and name != a.only:
                continue
            path, info = build_cyr(name, FAMILIES[name], a.fonts, kr, a.out, letters)
            print('%s -> %s (%d bytes)' % (name, path, os.path.getsize(path)))
            for e, (ws, sq) in enumerate(info):
                print('  font %d: widths %s; squeezed %s' % (e, ' '.join(map(str, ws)), ', '.join(sq) or 'none'))
        return
    for name, fam in FAMILIES.items():
        if a.only and name != a.only:
            continue
        path, infos = build(name, fam, a.fonts, kr, a.out, a.preview)
        print('%s -> %s (%d bytes)' % (name, path, os.path.getsize(path)))
        for e, inf in enumerate(infos):
            print('  font %d from %s: %.4f px/unit, x %.3f, baseline %d, cap %d rows, %d squeezed, missing %s'
                  % (e, inf['font'], inf['k'], inf['cx'], inf['base'], inf['cap'], inf['squeezed'],
                     [hex(c) for c in inf['missing']]))


if __name__ == '__main__':
    main()
