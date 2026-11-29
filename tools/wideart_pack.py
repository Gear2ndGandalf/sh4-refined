"""v3.63 WA363: the Wide Art pack converter (staging/v363_feedback/w7_wideart/PACK_FORMAT.md; the loader: src/wideart.inc,
its rules: src/wideart_sim.h).

  py -3.10 tools/wideart_pack.py make KEY PICTURE OUTDIR --data DATADIR [--name NAME] [--work] [--x0 N]
  py -3.10 tools/wideart_pack.py check OUTDIR --data DATADIR

make   PICTURE is the wide picture in the game's texel shape: art_w x rows (RGB or RGBA), the original's 512 columns at
       x0 = (art_w - 512) // 2 (or --x0), byte-identical to the original (alpha too when the PNG has alpha): the
       research session's batch.py writes it as out/<key>.png. With --work PICTURE is the square-pixel work picture
       (any size; e.g. wide_work_2302_302.png, 2048 x 576): it is resized to ceil(ratio * 384) x 448 (LANCZOS) and the
       original pasted over its centre, exactly as batch.py's game_shape does.
       The original is found by KEY (the first 16 hex digits of the MD5 of its level 0, as [Textures] Pack keys
       textures) in DATADIR's banks (snap_*.bin first, then every *.bin); it must be A8R8G8B8.
       Checks: the centre is the original (else refused); the art is wider than 512 and at most 4096; rows <= the
       original's height; the art covers the screen at 32:9 on both sides (warned when not).
       Writes OUTDIR/KEY.dds (art_w x orig_h, A8R8G8B8, one level: rows < rows from the picture with the original's
       columns in the centre; rows >= rows: the original's rows in the centre and its edge texel beside them) and adds
       or replaces KEY's line in OUTDIR/manifest.tsv (made with its "format<TAB>1" and header lines when missing).
check  Every line of OUTDIR/manifest.tsv: its file exists, parses, has the manifest's size and its centre is the
       original byte for byte (the loader's own rule, WaCheckArt). Exit 1 when one fails.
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
    if ofmt != ARGB:
        sys.exit('%s (%s) is not A8R8G8B8 (format %d): not supported' % (key, where, ofmt))
    orig = argb_to_rgba(l0, ow, oh)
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
    print('wrote %s: %dx%d A8R8G8B8 (%d bytes), centre at %d (the original %s %dx%d), rows %d; covers up to S %.3f (%.2f:9)%s'
          % (dds, aw, oh, os.path.getsize(dds), x0, where, ow, oh, rows, min(2 * x0, 2 * (aw - x0 - ow)) / ow + 1,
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
            if (w, h) != (aw, oh) or (o[0], o[1]) != (ow, oh) or cw != ow or not (1 <= r <= oh) or o[2] != ARGB:
                raise ValueError('size: file %dx%d, manifest %dx%d, original %dx%d' % (w, h, aw, oh, o[0], o[1]))
            if not np.array_equal(art[:, x0:x0 + ow], argb_to_rgba(o[3], ow, oh)):
                raise ValueError('its centre is not the original')
            print('ok   %s %-14s %dx%d, centre at %d (%s)' % (k, p[1], w, h, x0, o[4]))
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
    a = ap.parse_args()
    if a.cmd == 'make':
        cmd_make(a)
        return 0
    return cmd_check(a)


if __name__ == '__main__':
    sys.exit(main())
