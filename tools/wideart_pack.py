"""v3.63 WA363: the Wide Art pack converter (staging/v363_feedback/w7_wideart/PACK_FORMAT.md; the loader: src/wideart.inc,
its rules: src/wideart_sim.h).

  py -3.10 tools/wideart_pack.py make KEY PICTURE OUTDIR --data DATADIR [--name NAME] [--work] [--x0 N]
  py -3.10 tools/wideart_pack.py check OUTDIR --data DATADIR
  py -3.10 tools/wideart_pack.py selftest

make   PICTURE is the wide picture in the game's texel shape: art_w x rows (RGB or RGBA), the original's 512 columns at
       x0 = (art_w - 512) // 2 (or --x0), byte-identical to the original (alpha too when the PNG has alpha): the
       research session's batch.py writes it as out/<key>.png. With --work PICTURE is the square-pixel work picture
       (any size; e.g. wide_work_2302_302.png, 2048 x 576): it is resized to ceil(ratio * 384) x 448 (LANCZOS) and the
       original pasted over its centre, exactly as batch.py's game_shape does.
       The original is found by KEY (the first 16 hex digits of the MD5 of its level 0, as [Textures] Pack keys
       textures) in DATADIR's banks (snap_*.bin first, then every *.bin); A8R8G8B8, or (v3.66 WP366) DXT1 / DXT3 /
       DXT5 up to 1024 x 1024, decoded by the loader's rules (dxt_decode = wideart_sim.h WartDxtDecode). A DXT
       picture whose centre came from another decoder (at most DXT_PASTE_TOL off per channel) gets the loader's decode
       pasted there, so the loader's exact centre check passes.
       Checks: the centre is the original (else refused); the art is wider than 512 and at most 4096; rows <= the
       original's height; the art covers the screen at 32:9 on both sides (warned when not).
       Writes OUTDIR/KEY.dds (art_w x orig_h, A8R8G8B8, one level: rows < rows from the picture with the original's
       columns in the centre; rows >= rows: the original's rows in the centre and its edge texel beside them) and adds
       or replaces KEY's line in OUTDIR/manifest.tsv (made with its "format<TAB>1" and header lines when missing).
check  Every line of OUTDIR/manifest.tsv: its file exists, parses, has the manifest's size and its centre is the
       original byte for byte (the loader's own rule, WartCheckArt; a DXT original decoded). Exit 1 when one fails.
selftest  (v3.66 WP366) The DXT golden vectors: the same blocks and bytes as test/wideart_sim_test.c.
Never write into the game folder with it: make the pack in a staging folder; the package copies it."""
import argparse, glob, hashlib, math, os, struct, sys
import numpy as np
from PIL import Image

FORMAT = 1
HEADER = 'key\tname\tart_w\tcentre_x0\tcentre_w\trows\torig_w\torig_h'
ARGB = 21


# ---------------------------------------------------------------- the original (the bank reader of texpack.py, trimmed)
def entries(d):
    if len(d) < 8:
        return []
    n = struct.unpack_from('<I', d, 0)[0]
    if not (0 < n < 5000) or 4 + 4 * n > len(d):
        return []
    offs = list(struct.unpack_from('<%dI' % n, d, 4))
    if any(o > len(d) for o in offs) or offs != sorted(offs):
        return []
    offs.append(len(d))
    return [(offs[i], offs[i + 1]) for i in range(n)]


def bank_textures(d, a, b):
    """[(w, h, fmt, level 0 bytes)] of the NN00NN00 bank d[a:b] ([] when it is not one)."""
    out = []
    if b - a < 0x20:
        return out
    n, n2 = struct.unpack_from('<HH', d, a)
    if n == 0 or n != n2 or n > 512 or a + 0x10 + 8 * n > b:
        return out
    try:
        ptr = struct.unpack_from('<%dI' % (2 * n), d, a + 0x10)
        for i in range(n):
            B = a + ptr[n + i]
            cnt, rel = struct.unpack_from('<I', d, B + 4)[0], struct.unpack_from('<I', d, B + 12)[0]
            if not (1 <= cnt <= 64) or rel == 0:
                return []
            for j in range(cnt):
                rec = B + rel + 0x70 * j
                w, h, f, lv = struct.unpack_from('<4I', d, rec + 0x20)
                if not (1 <= w <= 8192 and 1 <= h <= 8192 and 1 <= lv <= 8):
                    return []
                size0 = struct.unpack_from('<I', d, rec + 0x30)[0]
                off0 = rec + struct.unpack_from('<I', d, rec + 0x50)[0]
                if off0 + size0 > len(d):
                    return []
                out.append((w, h, f, d[off0:off0 + size0]))
    except struct.error:
        return []
    return out


def find_original(key, datadir):
    """(w, h, fmt, level 0 bytes, 'file') of the texture whose key is KEY, or None."""
    names = sorted(glob.glob(os.path.join(datadir, 'snap_*.bin'))) + sorted(glob.glob(os.path.join(datadir, 'title*.bin')))
    rest = [p for p in sorted(glob.glob(os.path.join(datadir, '*.bin'))) if p not in names]
    for p in names + rest:
        d = open(p, 'rb').read()
        for a, b in entries(d):
            for w, h, f, l0 in bank_textures(d, a, b):
                if hashlib.md5(l0).hexdigest()[:16] == key:
                    return w, h, f, l0, os.path.basename(p)
    return None


def argb_to_rgba(l0, w, h):
    return np.frombuffer(l0, np.uint8, w * h * 4).reshape(h, w, 4)[:, :, [2, 1, 0, 3]].copy()


# ---------------------------------------------------------------- v3.66 WP366: DXT originals (wideart_sim.h WartDxtDecode)
# The same rules as the loader, written once in each language and held together by the golden vectors below (the C test
# test/wideart_sim_test.c checks the same bytes): 565 -> 888 by bit replication; colours 2 / 3 = (2a + b + 1) // 3,
# (a + 2b + 1) // 3; DXT1 with c0 <= c1: (a + b) // 2 and transparent black; DXT3 / DXT5 colour blocks always four
# colours; DXT3 alpha x 17; DXT5 alpha ((7 - i) a0 + i a1 + 3) // 7 (a0 > a1) or ((5 - i) a0 + i a1 + 2) // 5 with 0 / 255.
DXT1, DXT3, DXT5 = 0x31545844, 0x33545844, 0x35545844
DXT_MAX = 1024  # WART_DXT_MAX
DXT_PASTE_TOL = 4  # make: a centre decoded by another DXT decoder within this (per channel) gets the loader's decode


def dxt_need(fmt, w, h):
    """level 0's bytes of a DXT picture (None when the format or size is refused, as WartDxtDecode)."""
    if fmt not in (DXT1, DXT3, DXT5) or not (4 <= w <= DXT_MAX and 4 <= h <= DXT_MAX):
        return None
    return ((w + 3) // 4) * ((h + 3) // 4) * (8 if fmt == DXT1 else 16)


def _expand565(c):
    r, g, b = (c >> 11) & 31, (c >> 5) & 63, c & 31
    return np.stack([(r << 3) | (r >> 2), (g << 2) | (g >> 4), (b << 3) | (b >> 2)], -1).astype(np.int32)


def dxt_decode(fmt, l0, w, h):
    """level 0 of a DXT1 / DXT3 / DXT5 picture -> h x w x 4 RGBA (uint8). Raises ValueError as the loader refuses."""
    need = dxt_need(fmt, w, h)
    if need is None:
        raise ValueError('DXT format %08X %dx%d is not decoded (DXT1 / 3 / 5, 4 .. %d)' % (fmt, w, h, DXT_MAX))
    if len(l0) != need:
        raise ValueError('level 0 is %d bytes, not %d' % (len(l0), need))
    bw, bh = (w + 3) // 4, (h + 3) // 4
    bs = 8 if fmt == DXT1 else 16
    blk = np.frombuffer(bytes(l0), np.uint8).reshape(bh * bw, bs)
    col = blk[:, bs - 8:]
    c0 = col[:, 0].astype(np.int32) | col[:, 1].astype(np.int32) << 8
    c1 = col[:, 2].astype(np.int32) | col[:, 3].astype(np.int32) << 8
    idx = (col[:, 4].astype(np.uint32) | col[:, 5].astype(np.uint32) << 8 | col[:, 6].astype(np.uint32) << 16 |
           col[:, 7].astype(np.uint32) << 24)
    a, b = _expand565(c0), _expand565(c1)
    pal = np.zeros((len(blk), 4, 4), np.int32)
    pal[:, 0, :3], pal[:, 1, :3] = a, b
    pal[:, :, 3] = 255
    four = (c0 > c1) if fmt == DXT1 else np.ones(len(blk), bool)
    pal[:, 2, :3] = np.where(four[:, None], (2 * a + b + 1) // 3, (a + b) // 2)
    pal[:, 3, :3] = np.where(four[:, None], (a + 2 * b + 1) // 3, 0)
    pal[:, 3, 3] = np.where(four, 255, 0)
    sel = ((idx[:, None] >> (2 * np.arange(16, dtype=np.uint32))) & 3).astype(np.int64)  # texel i of 16: bits 2i
    rgba = np.take_along_axis(pal, sel[:, :, None].repeat(4, 2), 1)  # (blocks, 16, 4)
    if fmt == DXT3:
        ab = blk[:, :8]
        nib = np.stack([ab & 15, ab >> 4], -1).reshape(len(blk), 16).astype(np.int32)
        rgba[:, :, 3] = nib * 17
    elif fmt == DXT5:
        a0, a1 = blk[:, 0].astype(np.int32), blk[:, 1].astype(np.int32)
        bits = np.zeros(len(blk), np.uint64)
        for k in range(6):
            bits |= blk[:, 2 + k].astype(np.uint64) << np.uint64(8 * k)
        ai = ((bits[:, None] >> (np.uint64(3) * np.arange(16, dtype=np.uint64))) & np.uint64(7)).astype(np.int64)
        apal = np.zeros((len(blk), 8), np.int32)
        apal[:, 0], apal[:, 1] = a0, a1
        eight = a0 > a1
        for i in range(1, 7):
            apal[:, i + 1] = np.where(eight, ((7 - i) * a0 + i * a1 + 3) // 7, apal[:, i + 1])
        for i in range(1, 5):
            apal[:, i + 1] = np.where(eight, apal[:, i + 1], ((5 - i) * a0 + i * a1 + 2) // 5)
        apal[:, 6] = np.where(eight, apal[:, 6], 0)
        apal[:, 7] = np.where(eight, apal[:, 7], 255)
        rgba[:, :, 3] = np.take_along_axis(apal, ai, 1)
    img = rgba.reshape(bh, bw, 4, 4, 4).transpose(0, 2, 1, 3, 4).reshape(bh * 4, bw * 4, 4)
    return np.ascontiguousarray(img[:h, :w]).astype(np.uint8)


def original_rgba(o):
    """the original's level 0 as RGBA (A8R8G8B8 as stored, DXT decoded by the loader's rules)."""
    ow, oh, ofmt, l0 = o[0], o[1], o[2], o[3]
    if ofmt == ARGB:
        return argb_to_rgba(l0, ow, oh)
    if ofmt in (DXT1, DXT3, DXT5):
        return dxt_decode(ofmt, l0, ow, oh)
    raise ValueError('format %08X is not A8R8G8B8 or DXT1 / 3 / 5' % ofmt)


# The golden vectors (one block of each kind, both orders; texel indices 0..3 in a pattern): the same bytes and results
# are in test/wideart_sim_test.c (TestDxtGolden). Each: (fmt, block bytes, the 16 texels' BGRA as one hex string).
GOLDEN = [
    # DXT1 red / blue, c0 > c1: four colours; rows 0,1,2,3 / 3,2,1,0
    (DXT1, '00f81f00e41be41b', '0000ffff ff0000ff 5500aaff aa0055ff aa0055ff 5500aaff ff0000ff 0000ffff '
                               '0000ffff ff0000ff 5500aaff aa0055ff aa0055ff 5500aaff ff0000ff 0000ffff'),
    # DXT1 blue / red, c0 <= c1: the half colour and transparent black
    (DXT1, '1f0000f8e4e4e4e4', ' '.join(['ff0000ff 0000ffff 7f007fff 00000000'] * 4)),
    # DXT1 0x8410 / black: the bit replication (r5 16 -> 132, g6 32 -> 130) and the thirds' rounding
    (DXT1, '10840000e4e4e4e4', ' '.join(['848284ff 000000ff 585758ff 2c2b2cff'] * 4)),
    # DXT3: alpha nibbles 0..15 (x 17), the colour block blue / red always four colours
    (DXT3, '1032547698badcfe1f0000f8e4e4e4e4', 'ff000000 0000ff11 aa005522 5500aa33 ff000044 0000ff55 aa005566 5500aa77 '
                                               'ff000088 0000ff99 aa0055aa 5500aabb ff0000cc 0000ffdd aa0055ee 5500aaff'),
    # DXT5 a0 255 > a1 0: the eight-value alpha, codes 0..7 twice
    (DXT5, 'ff0088c6fa88c6fa00f81f00e4e4e4e4', '0000ffff ff000000 5500aadb aa0055b6 0000ff92 ff00006d 5500aa49 aa005524 '
                                               '0000ffff ff000000 5500aadb aa0055b6 0000ff92 ff00006d 5500aa49 aa005524'),
    # DXT5 a0 16 <= a1 240: the six-value alpha with 0 / 255; green / white (c0 < c1) still four colours
    (DXT5, '10f088c6fa88c6fae007ffff1b1b1b1b', 'aaffaa10 55ff55f0 ffffff3d 00ff006a aaffaa96 55ff55c3 ffffff00 00ff00ff '
                                               'aaffaa10 55ff55f0 ffffff3d 00ff006a aaffaa96 55ff55c3 ffffff00 00ff00ff'),
]


def golden_check():
    """the converter's self-test: each golden block decodes to the BGRA bytes the C test expects. Exit on a mismatch."""
    for fmt, blk, want in GOLDEN:
        img = dxt_decode(fmt, bytes.fromhex(blk), 4, 4)
        got = ' '.join(bytes(px[[2, 1, 0, 3]].tolist()).hex() for px in img.reshape(16, 4))
        if got != want:
            raise SystemExit('golden %08X %s:\n got  %s\n want %s' % (fmt, blk, got, want))
    return len(GOLDEN)


# ---------------------------------------------------------------- DDS (legacy header, 32-bit BGRA, one level)
def dds_bytes(rgba):
    h, w = rgba.shape[:2]
    hdr = struct.pack('<4s18I', b'DDS ', 124, 0x100F, h, w, w * 4, 0, 1, *([0] * 11))
    pf = struct.pack('<8I', 32, 0x41, 0, 32, 0xFF0000, 0xFF00, 0xFF, 0xFF000000)
    caps = struct.pack('<5I', 0x1000, 0, 0, 0, 0)
    return hdr + pf + caps + np.ascontiguousarray(rgba[:, :, [2, 1, 0, 3]]).tobytes()


def read_dds(path):
    """(w, h, rgba) of a legacy 32-bit BGRA DDS, or raises ValueError."""
    d = open(path, 'rb').read()
    if len(d) < 128 or d[:4] != b'DDS ' or struct.unpack_from('<I', d, 4)[0] != 124:
        raise ValueError('not a DDS file')
    h, w = struct.unpack_from('<2I', d, 12)
    pff, fourcc, bits, rm, gm, bm, am = struct.unpack_from('<I4s5I', d, 80)
    if pff & 4 or bits != 32 or (rm, gm, bm) != (0xFF0000, 0xFF00, 0xFF):
        raise ValueError('not 32-bit BGRA')
    if len(d) < 128 + w * h * 4:
        raise ValueError('truncated level 0')
    return w, h, np.frombuffer(d, np.uint8, w * h * 4, 128).reshape(h, w, 4)[:, :, [2, 1, 0, 3]].copy()


# ---------------------------------------------------------------- manifest
def read_manifest(path):
    rows = {}
    order = []
    if os.path.exists(path):
        fmt = None
        for line in open(path, encoding='utf-8'):
            line = line.rstrip('\r\n')
            if not line or line.startswith('#') or line.startswith('key\t'):
                continue
            if line.startswith('format\t'):
                fmt = int(line.split('\t')[1])
                continue
            if fmt != FORMAT:
                sys.exit('%s: a data line before "format\\t%d"' % (path, FORMAT))
            p = line.split('\t')
            rows[p[0].lower()] = p[:8]
            order.append(p[0].lower())
    return rows, order


def write_manifest(path, rows, order):
    with open(path, 'w', encoding='utf-8', newline='\n') as f:
        f.write('# SH4 Refined Wide Art pack (staging/v363_feedback/w7_wideart/PACK_FORMAT.md); made by tools/wideart_pack.py\n')
        f.write('format\t%d\n%s\n' % (FORMAT, HEADER))
        for k in order:
            f.write('\t'.join(str(x) for x in rows[k]) + '\n')


# ---------------------------------------------------------------- commands
def game_shape(work, orig_rgba, rows=448):
    """batch.py's game_shape: the work picture resized to the texel shape, the original pasted back exactly."""
    ratio = work.width / work.height
    gw = int(math.ceil(ratio * 384 - 1e-6))  # 512 texels = the 4:3 width at 448 rows: 32:9 -> 1365.3 -> 1366
    if (gw - 512) % 2:
        gw += 1
    g = np.asarray(work.convert('RGB').resize((gw, rows), Image.LANCZOS))
    out = np.zeros((rows, gw, 4), np.uint8)
    out[..., :3] = g
    out[..., 3] = 255
    x0 = (gw - 512) // 2
    out[:, x0:x0 + 512] = orig_rgba[:rows]
    return out


def cmd_make(a):
    key = a.key.lower()
    if len(key) != 16 or any(c not in '0123456789abcdef' for c in key):
        sys.exit('the key is not 16 hex digits')
    o = find_original(key, a.data)
    if not o:
        sys.exit('no texture with the key %s in %s' % (key, a.data))
    ow, oh, ofmt, l0, where = o
    try:
        orig = original_rgba(o)  # v3.66 WP366: DXT1 / 3 / 5 decoded by the loader's rules
    except ValueError as e:
        sys.exit('%s (%s): %s: not supported' % (key, where, e))
    dxt = ofmt != ARGB
    pic = Image.open(a.picture)
    if a.work:
        art = game_shape(pic, orig)
    else:
        art = np.asarray(pic.convert('RGBA'))
        if pic.mode not in ('RGBA', 'LA'):
            art = art.copy()
            art[..., 3] = 255
    rows, aw = art.shape[:2]
    x0 = a.x0 if a.x0 is not None else (aw - ow) // 2
    if not (ow < aw <= 4096) or x0 < 0 or x0 + ow > aw:
        sys.exit('the art is %d wide with the centre at %d: it must be wider than %d and at most 4096' % (aw, x0, ow))
    if rows > oh:
        sys.exit('the picture has %d rows, the original %d' % (rows, oh))
    centre = art[:, x0:x0 + ow]
    has_alpha = a.work or pic.mode in ('RGBA', 'LA')
    ch = 4 if has_alpha else 3
    if dxt:  # v3.66 WP366: another decoder's centre (within DXT_PASTE_TOL) is replaced by the loader's own decode
        dev = np.abs(centre[..., :ch].astype(int) - orig[:rows, :, :ch].astype(int))
        if dev.size and dev.max() <= DXT_PASTE_TOL:
            if dev.max():
                print('note: the centre was decoded by another DXT decoder (%d pixels differ by at most %d): the '
                      'loader\'s decode is pasted there' % (int(np.any(dev > 0, axis=2).sum()), int(dev.max())))
            art = art.copy()
            art[:, x0:x0 + ow, :ch] = orig[:rows, :, :ch]
            centre = art[:, x0:x0 + ow]
    diff = np.argwhere(np.any(centre[..., :ch] != orig[:rows, :, :ch], axis=2))
    if len(diff):
        y, x = diff[0]
        sys.exit('refused: the picture\'s centre (columns %d .. %d) is not the original: first difference at row %d column %d '
                 '(%d pixels differ); give the right key / --x0, or the game-shape picture' % (x0, x0 + ow - 1, y, x0 + x, len(diff)))
    out = np.zeros((oh, aw, 4), np.uint8)
    out[:rows] = art
    out[:rows, x0:x0 + ow, 3] = orig[:rows, :, 3]  # the original's alpha in the centre (an RGB picture has none)
    out[rows:, x0:x0 + ow] = orig[rows:]          # rows past the picture: the original's, its edge texel beside
    out[rows:, :x0] = orig[rows:, :1]
    out[rows:, x0 + ow:] = orig[rows:, -1:]
    assert np.array_equal(out[:, x0:x0 + ow], orig), 'the centre must be the original'
    os.makedirs(a.outdir, exist_ok=True)
    dds = os.path.join(a.outdir, key + '.dds')
    open(dds, 'wb').write(dds_bytes(out))
    man = os.path.join(a.outdir, 'manifest.tsv')
    mrows, order = read_manifest(man)
    if key not in mrows:
        order.append(key)
    mrows[key] = [key, a.name or where.replace('.bin', ''), aw, x0, ow, rows, ow, oh]
    write_manifest(man, mrows, order)
    s = aw / ow  # the widest shape it covers: S = art_w / 512 (each side (S - 1) * 256 texels)
    print('wrote %s: %dx%d A8R8G8B8 (%d bytes), centre at %d (the original %s %dx%d %s), rows %d; covers up to S %.3f (%.2f:9)%s'
          % (dds, aw, oh, os.path.getsize(dds), x0, where, ow, oh, 'A8R8G8B8' if not dxt else 'DXT%c' % (ofmt >> 24), rows, min(2 * x0, 2 * (aw - x0 - ow)) / ow + 1,
             (min(2 * x0, 2 * (aw - x0 - ow)) / ow + 1) * 12, '' if min(x0, aw - x0 - ow) >= 427 else
             '  WARNING: narrower than 32:9 (427 texels a side): black at the widest shapes'))
    print('manifest: %s (%d picture(s))' % (man, len(order)))


def cmd_check(a):
    man = os.path.join(a.outdir, 'manifest.tsv')
    rows, order = read_manifest(man)
    bad = 0
    for k in order:
        p = rows[k]
        try:
            aw, x0, cw, r, ow, oh = (int(x) for x in p[2:8])
            w, h, art = read_dds(os.path.join(a.outdir, k + '.dds'))
            o = find_original(k, a.data)
            if not o:
                raise ValueError('no original with this key in the data folder')
            if (w, h) != (aw, oh) or (o[0], o[1]) != (ow, oh) or cw != ow or not (1 <= r <= oh):
                raise ValueError('size: file %dx%d, manifest %dx%d, original %dx%d' % (w, h, aw, oh, o[0], o[1]))
            if not np.array_equal(art[:, x0:x0 + ow], original_rgba(o)):  # v3.66 WP366: DXT decoded (the loader's rule)
                raise ValueError('its centre is not the original')
            print('ok   %s %-14s %dx%d, centre at %d (%s, %s)' % (k, p[1], w, h, x0, o[4],
                                                               'A8R8G8B8' if o[2] == ARGB else 'DXT%c' % (o[2] >> 24)))
        except (OSError, ValueError) as e:
            bad += 1
            print('BAD  %s %-14s %s' % (k, p[1] if len(p) > 1 else '?', e))
    print('%d picture(s), %d bad' % (len(order), bad))
    return 1 if bad else 0


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sp = ap.add_subparsers(dest='cmd', required=True)
    m = sp.add_parser('make')
    m.add_argument('key')
    m.add_argument('picture')
    m.add_argument('outdir')
    m.add_argument('--data', required=True, help="the game's data folder (read only)")
    m.add_argument('--name')
    m.add_argument('--work', action='store_true', help='PICTURE is the square-pixel work picture')
    m.add_argument('--x0', type=int)
    c = sp.add_parser('check')
    c.add_argument('outdir')
    c.add_argument('--data', required=True)
    sp.add_parser('selftest', help='v3.66 WP366: the DXT golden vectors (the same as test/wideart_sim_test.c)')
    a = ap.parse_args()
    if a.cmd == 'selftest':
        print('selftest: %d DXT golden block(s) decode as the C loader does' % golden_check())
        return 0
    if a.cmd == 'make':
        cmd_make(a)
        return 0
    return cmd_check(a)


if __name__ == '__main__':
    sys.exit(main())
