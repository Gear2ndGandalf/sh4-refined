#!/usr/bin/env python3
"""hdpics_pack.py - v4.8.0 HDPIC: packs the HD pictures (maps, memos, menu backgrounds, item icons) for src/hdpics.inc.

  py -3.10 tools\\hdpics_pack.py --in FOLDER --out FOLDER [--jobs 4] [--dither 0..1] [--only KEY,KEY] [--orig GAME\\data]

FOLDER (in):  <key>.png  the finished picture, already art_w*scale x rows*scale, RGB (opaque) or RGBA (see-through: map lines, icons)
              list.tsv   one line a picture, tabs: key name kind scale art_w centre_x0 centre_w rows orig_w orig_h   (a "format" line, the
                         header line and # comments may be there)
FOLDER (out): <key>.dds  DXT1, or DXT5 when some texel is not solid; levels down to 4 texels, made in linear light, colour weighted by alpha
              manifest.tsv   "format<TAB>1", the header, the lines of list.tsv
One line a picture: key, name, size, format, levels, MB, PSNR of the file read back (see-through: of the colour over black and over white,
the worse), the largest error of a 64-pixel tile's mean (banding), seconds. A picture that does not fit its line stops the run.

key    the first 16 hex digits of the MD5 of the game's own level 0 (texpack_core.h TpKeyOf).
Shapes wide: art_w 1366, centre_x0 427, rows 448; plain: art_w = orig_w, centre_x0 0, rows = orig_h. kind: map, memo, menu, icon.
Alpha  as in the game's own sheet: the same picture, larger (the game multiplies and blends it as before).
Memos and menus: the Scrap Book draws them without looking at the alpha, so the colour under clear texels is part of the picture (the wall behind
       "cordmz", the floor beside "rinjin"): it is kept as the PNG has it, and not weighted by the alpha in the smaller levels.
--dither  noise of that share of a 5:6:5 step before the blocks are made: against bands in dark, smooth pictures (try 0.5).
--orig    the game's data folder (read only): every key is looked up there; refused: a key the game has not, another size, and a picture
          whose transparency is not the original's (many memos, the map sheets and the title's logo are see-through: an RGB picture
          of them would be drawn solid); for memos and menus also one whose colour, clear texels too, is not the original's. The map paper's alpha is 0 everywhere and not used: it comes as RGB.
Needs Python 3.10 with numpy and Pillow. Runs at low priority, --jobs pictures side by side (a wide picture needs about 1 GB).
"""
import argparse, ctypes, multiprocessing, os, re, struct, sys, time
import numpy as np
from PIL import Image
Image.MAX_IMAGE_PIXELS = None

KINDS = ('map', 'memo', 'menu', 'icon')
COLOUR_MEAN, COLOUR_MAX = 2, 12
OWN_COLOUR = ('memo', 'menu')  # drawn without their alpha somewhere: the colour under clear texels shows
HEADER = 'key\tname\tkind\tscale\tart_w\tcentre_x0\tcentre_w\trows\torig_w\torig_h'
NUM = HEADER.split('\t')[3:]
CHUNK = 32768  # blocks at a time


# ---------------------------------------------------------------- the list
def read_list(path):
    rows, seen = [], set()
    for i, line in enumerate(open(path, encoding='utf-8-sig').read().splitlines(), 1):
        if not line.strip() or line[0] == '#' or line.startswith('format\t') or line.startswith('key\t'):
            continue
        p = line.split('\t')
        why = None
        if len(p) < 10:
            why = '%d fields, not 10' % len(p)
        elif not re.fullmatch('[0-9a-fA-F]{16}', p[0]):
            why = 'the key is not 16 hex digits'
        elif p[0].lower() in seen:
            why = 'the key is there twice'
        elif not p[1] or len(p[1]) > 31 or not p[1].isascii() or not p[1].isprintable() or '%' in p[1]:
            why = 'the name is not 1 to 31 plain letters'
        elif p[2] not in KINDS:
            why = 'the kind is not one of ' + ', '.join(KINDS)
        elif not all(re.fullmatch('[0-9]{1,5}', x) for x in p[3:10]):
            why = 'a number is missing or is none'
        else:
            r = dict(zip(NUM, map(int, p[3:10])), key=p[0].lower(), name=p[1], kind=p[2])
            if not 2 <= r['scale'] <= 8:
                why = 'scale is not 2 to 8'
            elif r['centre_w'] != r['orig_w'] or r['centre_x0'] + r['centre_w'] > r['art_w']:
                why = 'the centre does not fit'
            elif not 1 <= r['rows'] <= r['orig_h']:
                why = 'rows is out of range'
            elif max(r['art_w'], r['rows']) * r['scale'] > 8192 or r['art_w'] * r['scale'] % 4 or r['rows'] * r['scale'] % 4:
                why = 'the size is past 8192 or not in whole blocks of 4'
        if why:
            sys.exit('%s line %d: %s' % (path, i, why))
        seen.add(r['key'])
        rows.append(r)
    return rows


# ---------------------------------------------------------------- levels
def to_linear(x):
    return np.where(x <= 0.04045, x / 12.92, ((x + 0.055) / 1.055) ** 2.4).astype(np.float32)


def to_srgb(x):
    x = np.clip(x, 0, 1)
    return np.where(x <= 0.0031308, x * 12.92, 1.055 * np.power(x, 1 / 2.4, dtype=np.float32) - 0.055).astype(np.float32)


def half(a, axis):
    """the box filter to half the size (an odd size: each new texel takes its exact share of three)."""
    n = a.shape[axis]
    if n == 1:
        return a
    m = n // 2
    a = np.moveaxis(a, axis, 0)
    if n % 2 == 0:
        r = (a[0::2] + a[1::2]) * 0.5
    else:
        i = np.arange(m, dtype=np.float32).reshape((m,) + (1,) * (a.ndim - 1))
        r = ((m - i) * a[0:2 * m:2] + m * a[1:2 * m:2] + (i + 1) * a[2:2 * m + 1:2]) / n
    return np.moveaxis(r.astype(np.float32), 0, axis)


def spread(pre, al):
    """colour / alpha; under clear texels the colour of the nearest texels that show (so nothing dark comes in at an edge)."""
    small = [(pre, al)]
    while max(small[-1][1].shape) > 1 and small[-1][1].min() <= 1e-4:
        p, a = small[-1]
        small.append((half(half(p, 0), 1), half(half(a, 0), 1)))
    col = None
    for p, a in reversed(small):
        own = p / np.maximum(a, 1e-6)[..., None]
        if col is not None:
            h, w = a.shape
            up = col[np.minimum(np.arange(h) * col.shape[0] // max(h, 1), col.shape[0] - 1)][:, np.minimum(np.arange(w) * col.shape[1] // max(w, 1), col.shape[1] - 1)]
            own = np.where((a > 1e-4)[..., None], own, up)
        col = own
    return col.astype(np.float32)


def levels(rgba, keep=False):
    """uint8 RGB(A) -> [(rgb 0..255 float, alpha 0..255 float or None)], down to 4 texels. keep: colour and alpha each by itself (memos, menus)."""
    if keep and rgba.shape[2] == 4:
        al = rgba[..., 3].astype(np.float32) / 255
        out = []
        for c, _ in levels(rgba[..., :3]):
            out.append((c, al * 255))
            al = half(half(al, 0), 1) if min(al.shape) > 4 else al
        return out
    lin = to_linear(np.arange(256, dtype=np.float32) / 255)[rgba[..., :3]]
    al = rgba[..., 3].astype(np.float32) / 255 if rgba.shape[2] == 4 else None
    out = []
    if al is None:
        first = rgba.astype(np.float32)
    else:
        lin = lin * al[..., None]
        first = np.where((al > 1e-4)[..., None], rgba[..., :3].astype(np.float32), to_srgb(spread(lin, al)) * 255) if al.min() <= 1e-4 else rgba[..., :3].astype(np.float32)
    out.append((first, None if al is None else al * 255))
    while min(lin.shape[:2]) > 4:
        lin = half(half(lin, 0), 1)
        if al is not None:
            al = half(half(al, 0), 1)
            out.append((to_srgb(spread(lin, al)) * 255, al * 255))
        else:
            out.append((to_srgb(lin) * 255, None))
    return out


# ---------------------------------------------------------------- blocks
def blocks(a):
    """h x w (x c) -> n x 16 (x c), edges repeated to whole blocks."""
    h, w = a.shape[:2]
    c = a.shape[2:]
    a = np.pad(a, [(0, -h % 4), (0, -w % 4)] + [(0, 0)] * len(c), 'edge')
    h, w = a.shape[:2]
    return a.reshape((h // 4, 4, w // 4, 4) + c).swapaxes(1, 2).reshape((-1, 16) + c)


STEP = np.array([31, 63, 31], np.float32)
W4 = np.array([1, 0, 2 / 3, 1 / 3], np.float32)  # a block's four colours: the share of colour 0


def expand(q):
    q = q.astype(np.int32)
    return np.stack([q[:, 0] << 3 | q[:, 0] >> 2, q[:, 1] << 2 | q[:, 1] >> 4, q[:, 2] << 3 | q[:, 2] >> 2], 1).astype(np.float32)


def quant(c):
    return np.clip(np.rint(c * (STEP / 255)), 0, STEP).astype(np.float32)


def palette(q0, q1):
    a, b = expand(q0), expand(q1)
    return np.stack([a, b, np.floor((2 * a + b) / 3), np.floor((a + 2 * b) / 3)], 1)


def assign(x, xx, wt, q0, q1):
    """the nearest of the four for each texel, and the block's error: the texels' squares + the square of the mean's error (against bands)."""
    p = palette(q0, q1)
    d = xx[:, :, None] - 2 * np.matmul(x, p.transpose(0, 2, 1)) + (p * p).sum(2)[:, None, :]
    ix = d.argmin(2)
    e = (np.take_along_axis(d, ix[:, :, None], 2)[:, :, 0] * wt).sum(1)
    m = ((x - np.take_along_axis(p, ix[:, :, None], 1)) * wt[:, :, None]).sum(1)
    return ix, e + (m * m).sum(1) / 4


def colour_blocks(x, wt):
    """n x 16 x 3 (0..255), weights n x 16 -> n x 8 bytes (always the four-colour kind)."""
    n = len(x)
    xx = (x * x).sum(2)
    sw = wt.sum(1)[:, None]
    mean = (x * wt[:, :, None]).sum(1) / sw
    d = x - mean[:, None]
    cov = np.einsum('nki,nkj->nij', d * wt[:, :, None], d)
    v = cov[np.arange(n), np.einsum('nii->ni', cov).argmax(1)] + 1e-3
    for _ in range(6):
        v = np.einsum('nij,nj->ni', cov, v) + 1e-6
        v /= np.abs(v).max(1)[:, None]
    v /= np.sqrt((v * v).sum(1))[:, None]
    t = np.einsum('nki,ni->nk', d, v)
    lo, hi = t.min(1)[:, None], t.max(1)[:, None]
    best = None

    def offer(q0, q1, mask=None):
        nonlocal best
        if mask is None:
            ix, e = assign(x, xx, wt, q0, q1)
            if best is None:
                best = [q0.copy(), q1.copy(), ix, e]
                return
            b = np.flatnonzero(e < best[3] - 1e-3)
            best[0][b], best[1][b], best[2][b], best[3][b] = q0[b], q1[b], ix[b], e[b]
        elif len(mask):
            ix, e = assign(x[mask], xx[mask], wt[mask], q0, q1)
            k = e < best[3][mask] - 1e-3
            b = mask[k]
            best[0][b], best[1][b], best[2][b], best[3][b] = q0[k], q1[k], ix[k], e[k]

    offer(quant(mean + hi * v), quant(mean + lo * v))
    ins = (hi - lo) / 16
    offer(quant(mean + (hi - ins) * v), quant(mean + (lo + ins) * v))
    for _ in range(3):  # the best ends for the places chosen (least squares)
        a = W4[best[2]]
        b = 1 - a
        aa, bb, ab = (a * a * wt).sum(1), (b * b * wt).sum(1), (a * b * wt).sum(1)
        det = aa * bb - ab * ab
        ok = np.flatnonzero(det > 1e-3)
        if not len(ok):
            break
        ax, bx = np.einsum('nk,nki->ni', a[ok] * wt[ok], x[ok]), np.einsum('nk,nki->ni', b[ok] * wt[ok], x[ok])
        aa, bb, ab, det = aa[ok, None], bb[ok, None], ab[ok, None], det[ok, None]
        offer(quant((bb * ax - ab * bx) / det), quant((aa * bx - ab * ax) / det), ok)
    for r in range(2):  # one step of each channel of each end up and down, where the block is not good yet
        todo = np.flatnonzero(best[3] > 24)
        if not len(todo):
            break
        for end in (0, 1):
            for ch in (1, 0, 2):
                for s in (1, -1):
                    q = [best[0][todo].copy(), best[1][todo].copy()]
                    q[end][:, ch] = np.clip(q[end][:, ch] + s, 0, STEP[ch])
                    offer(q[0], q[1], todo)
    q0, q1, ix = best[0].astype(np.int64), best[1].astype(np.int64), best[2].astype(np.int64)
    c0, c1 = (q[:, 0] << 11 | q[:, 1] << 5 | q[:, 2] for q in (q0, q1))
    sw = c0 < c1  # colour 0 has to be the larger one (else the block has three colours and a clear one)
    c0, c1 = np.where(sw, c1, c0), np.where(sw, c0, c1)
    ix = np.where(sw[:, None], ix ^ 1, ix)
    ix[c0 == c1] = 0
    out = np.zeros(n, '<u2, <u2, <u4')
    out['f0'], out['f1'], out['f2'] = c0, c1, (ix << (2 * np.arange(16))).sum(1)
    return out.view(np.uint8).reshape(n, 8)


def alpha_palette(a0, a1):
    a0, a1 = a0.astype(np.int64), a1.astype(np.int64)
    k = np.arange(8)[None]
    eight = ((8 - k) * a0[:, None] + (k - 1) * a1[:, None]) // 7
    six = ((6 - k) * a0[:, None] + (k - 1) * a1[:, None]) // 5
    six[:, 6], six[:, 7] = 0, 255
    p = np.where((a0 > a1)[:, None], eight, six)
    p[:, 0], p[:, 1] = a0, a1
    return p.astype(np.float32)


def alpha_blocks(a):
    """n x 16 (0..255) -> n x 8 bytes."""
    n = len(a)
    a = np.rint(a)
    best = None

    def offer(a0, a1):
        nonlocal best
        a0, a1 = np.clip(np.rint(a0), 0, 255), np.clip(np.rint(a1), 0, 255)
        d = np.abs(a[:, :, None] - alpha_palette(a0, a1)[:, None, :])
        ix = d.argmin(2)
        e = (np.take_along_axis(d, ix[:, :, None], 2)[:, :, 0] ** 2).sum(1)
        if best is None:
            best = [a0, a1, ix, e]
            return
        b = e < best[3]
        for t, v in zip(best, (a0, a1, ix, e)):
            t[b] = v[b]
    lo, hi = a.min(1), a.max(1)
    offer(hi, lo)
    inner = (a > 0) & (a < 255)
    lo6 = np.where(inner, a, 255).min(1)
    hi6 = np.where(inner, a, 0).max(1)
    none = ~inner.any(1)
    lo6[none], hi6[none] = 0, 255
    offer(lo6, hi6)
    for k in (1, 2, 3):
        ins = (hi - lo) * k / 24
        offer(hi - ins, lo + ins)
        offer(hi, lo + ins)
        offer(hi - ins, lo)
    a0, a1, ix = best[0].astype(np.uint64), best[1].astype(np.uint64), best[2].astype(np.uint64)
    v = a0 | a1 << np.uint64(8) | (ix << (np.uint64(3) * np.arange(16, dtype=np.uint64) + np.uint64(16))).sum(1, dtype=np.uint64)
    return v.astype('<u8').view(np.uint8).reshape(n, 8)


def noise(h, w):
    """a tile of 64 x 64 in the order of a blue-ish pattern (Jimenez' gradient noise), -0.5 .. 0.5."""
    y, x = np.mgrid[0:h, 0:w].astype(np.float32)
    v = 52.9829189 * np.mod(0.06711056 * x + 0.00583715 * y, 1)
    return (np.mod(v, 1) - 0.5).astype(np.float32)


def encode(rgb, al, dither, keep=False):
    if dither:
        rgb = np.clip(rgb + noise(*rgb.shape[:2])[..., None] * (255 / STEP) * dither, 0, 255)
    x, out = blocks(rgb), []
    a = None if al is None else blocks(al)
    for i in range(0, len(x), CHUNK):
        if a is None:
            out.append(colour_blocks(x[i:i + CHUNK], np.ones((len(x[i:i + CHUNK]), 16), np.float32)))
        else:
            ab = a[i:i + CHUNK]
            out.append(np.hstack([alpha_blocks(ab), colour_blocks(x[i:i + CHUNK], np.ones_like(ab) if keep else ab / 255 + 1 / 64)]))
    return np.concatenate(out).tobytes()


# ---------------------------------------------------------------- the file
def dds_header(w, h, n, five, first):
    return (b'DDS ' + struct.pack('<7I44x', 124, 0xA1007, h, w, first, 0, n) + struct.pack('<2I4s5I', 32, 4, b'DXT5' if five else b'DXT1', 0, 0, 0, 0, 0)
            + struct.pack('<5I', 0x401008, 0, 0, 0, 0))


def decode(data, w, h, five):
    """level 0 of a file's bytes after the header -> h x w x 3 or 4 uint8."""
    bw, bh = (w + 3) // 4, (h + 3) // 4
    size = 16 if five else 8
    b = np.frombuffer(data, np.uint8, bw * bh * size).reshape(-1, size)
    out = np.empty((len(b), 16, 4 if five else 3), np.uint8)
    for i in range(0, len(b), CHUNK):
        k = b[i:i + CHUNK]
        c = k[:, -8:]
        c0, c1 = (c[:, j:j + 2].copy().view('<u2')[:, 0].astype(np.int32) for j in (0, 2))
        p = palette(*(np.stack([v >> 11, v >> 5 & 63, v & 31], 1) for v in (c0, c1)))
        if not five:
            three = c0 <= c1
            p[three, 2], p[three, 3] = np.floor((p[three, 0] + p[three, 1]) / 2), 0
        ix = c[:, 4:8].copy().view('<u4')[:, 0][:, None] >> (2 * np.arange(16, dtype=np.uint32)) & 3
        out[i:i + CHUNK, :, :3] = np.take_along_axis(p, ix.astype(np.int64)[:, :, None], 1)
        if five:
            v = k[:, :8].copy().view('<u8')[:, 0]
            ai = (v[:, None] >> (np.uint64(3) * np.arange(16, dtype=np.uint64) + np.uint64(16))) & np.uint64(7)
            out[i:i + CHUNK, :, 3] = np.take_along_axis(alpha_palette(k[:, 0], k[:, 1]), ai.astype(np.int64), 1)
    return out.reshape(bh, bw, 4, 4, -1).swapaxes(1, 2).reshape(bh * 4, bw * 4, -1)[:h, :w]


def psnr(a, b):
    m = float(np.mean((a - b) ** 2))
    return 99.0 if m < 1e-9 else 10 * np.log10(255 * 255 / m)


def judge(src, back, keep=False):
    """(PSNR, the largest error of a 64 x 64 tile's mean)"""
    s, b = src.astype(np.float32), back.astype(np.float32)
    if s.shape[2] == 4:
        sa, ba = s[..., 3:] / 255, b[..., 3:] / 255
        pairs = [(s[..., :3] * sa + g * (1 - sa), b[..., :3] * ba + g * (1 - ba)) for g in (0, 255)]
    else:
        pairs = [(s, b)]
    h, w = (x // 64 * 64 or x for x in s.shape[:2])
    t = lambda x: x[:h, :w].reshape(h // min(h, 64), min(h, 64), w // min(w, 64), min(w, 64), 3).mean((1, 3)) if h % 64 == 0 and w % 64 == 0 else x.mean((0, 1))
    if keep and s.shape[2] == 4:
        pairs.append((s[..., :3], b[..., :3]))  # drawn without its alpha
    return min(psnr(x, y) for x, y in pairs), max(float(np.abs(t(x - y)).max()) for x, y in pairs)


def pack(job):
    r, src, dst, dither = job
    t0 = time.time()
    im = Image.open(src)
    if im.mode not in ('RGB', 'RGBA'):
        im = im.convert('RGBA' if 'transparency' in im.info or im.mode in ('LA', 'PA') else 'RGB')
    want = (r['art_w'] * r['scale'], r['rows'] * r['scale'])
    if im.size != want:
        raise ValueError('%s is %dx%d, its line says %dx%d' % (src, *im.size, *want))
    a = np.asarray(im)
    if a.shape[2] == 4 and (a[..., 3].min() == 255 or a[..., 3].max() == 0):  # solid, or an alpha the game does not look at (the map paper's is 0 everywhere)
        a = a[..., :3]
    five, keep = a.shape[2] == 4, r['kind'] in OWN_COLOUR
    lv = levels(a, keep)
    data = [encode(c, al, dither, keep) for c, al in lv]
    with open(dst + '.tmp', 'wb') as f:
        f.write(dds_header(want[0], want[1], len(lv), five, len(data[0])))
        for d in data:
            f.write(d)
    size = os.path.getsize(dst + '.tmp')
    with open(dst + '.tmp', 'rb') as f:  # read back what is on the disk
        h = f.read(128)
        back = decode(f.read(len(data[0])), want[0], want[1], five)
    need = 128 + sum(((c.shape[1] + 3) // 4) * ((c.shape[0] + 3) // 4) * (16 if five else 8) for c, _ in lv)
    if struct.unpack_from('<2I', h, 12) != (want[1], want[0]) or size != need:
        raise ValueError('%s: the file read back is not what was written' % dst)
    p, tile = judge(a, back, keep)
    os.replace(dst + '.tmp', dst)
    return '%s  %-24s %4s %dx%d %s %2d levels %6.2f MB  PSNR %5.2f dB  tile %.2f  %5.1f s' % (
        r['key'], r['name'], r['kind'], *want, 'DXT5' if five else 'DXT1', len(lv), size / 1048576, p, tile, time.time() - t0)


def originals(data, rows):
    """{key: (w, h, alpha of its level 0, colour of it)} from the game's banks."""
    import glob, hashlib
    sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
    import wideart_pack as W
    want, got = {r['key'] for r in rows}, {}
    first = [p for n in ('snap_*', 'map_*', 'system_load', 'item_l') for p in sorted(glob.glob(os.path.join(data, n + '.bin')))]
    for p in first + [p for p in sorted(glob.glob(os.path.join(data, '*.bin'))) if p not in first]:
        if len(got) == len(want):
            break
        d = open(p, 'rb').read()
        for a, b in W.entries(d):
            for w, h, f, l0 in W.bank_textures(d, a, b):
                k = hashlib.md5(l0).hexdigest()[:16]
                if k in want and k not in got:
                    x = np.asarray(W.original_rgba((w, h, f, l0))).astype(np.float32)
                    got[k] = (w, h, x[..., 3], x[..., :3])
    return got


def alpha_wrong(r, path, o):
    """None, or how the picture's transparency differs from the original's (means over 8 x 8 texels of the centre)."""
    if o is None:
        return 'the game has no picture with this key'
    if (o[0], o[1]) != (r['orig_w'], r['orig_h']):
        return "the game's picture is %dx%d" % o[:2]
    if o[2][:r['rows']].max() == 0:
        return None  # the game draws it without looking at its alpha (the map paper)
    im = Image.open(path)
    s, x0, w, h = r['scale'], r['centre_x0'], r['orig_w'] // 8, r['rows'] // 8
    mine = np.full((h, w), 255, np.float32)
    if 'A' in im.getbands():
        mine = np.asarray(im.getchannel('A').crop((x0 * s, 0, (x0 + w * 8) * s, h * 8 * s)).resize((w, h), Image.BOX)).astype(np.float32)
    d = np.abs(mine - o[2][:h * 8, :w * 8].reshape(h, 8, w, 8).mean((1, 3)))
    if d.mean() > 6 or (d > 64).mean() > 0.02:
        return "its transparency is not the original's: %.0f of 255 off on average, %.1f %% of it far off (the original's mean %.0f, this one's %.0f)" % (
            d.mean(), (d > 64).mean() * 100, o[2][:h * 8].mean(), mine.mean())
    return None


def colour_wrong(r, path, o):
    """memos and menus: None, or how far the picture's colour is from the original's, clear texels too (means over 16 x 16 texels of the centre)."""
    if r['kind'] not in OWN_COLOUR or o is None or len(o) < 4:
        return None
    s, x0, w, h = r['scale'], r['centre_x0'], r['orig_w'] // 16, r['rows'] // 16
    im = Image.open(path)
    mine = np.dstack([np.asarray(c.crop((x0 * s, 0, (x0 + w * 16) * s, h * 16 * s)).resize((w, h), Image.BOX)).astype(np.float32)
                      for c in (im if im.mode in ('RGB', 'RGBA') else im.convert('RGBA')).split()[:3]])
    d = np.abs(mine - o[3][:h * 16, :w * 16].reshape(h, 16, w, 16, 3).mean((1, 3))).max(2)
    if d.mean() > COLOUR_MEAN or d.max() > COLOUR_MAX:
        return "its colour is not the original's (also where it is clear: the Scrap Book shows that too): %.1f of 255 off on average, %.0f at most" % (d.mean(), d.max())
    return None


def low_priority():
    if os.name == 'nt':
        k = ctypes.windll.kernel32
        k.GetCurrentProcess.restype = ctypes.c_void_p
        k.SetPriorityClass(ctypes.c_void_p(k.GetCurrentProcess()), 0x40)  # IDLE_PRIORITY_CLASS


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--in', dest='src', required=True)
    ap.add_argument('--out', dest='dst', required=True)
    ap.add_argument('--jobs', type=int, default=4)
    ap.add_argument('--dither', type=float, default=0.0)
    ap.add_argument('--only', default='')
    ap.add_argument('--orig', default='')
    a = ap.parse_args()
    if not 0 <= a.dither <= 1:
        sys.exit('--dither is 0 to 1')
    rows = read_list(os.path.join(a.src, 'list.tsv'))
    only = {k.lower() for k in a.only.split(',') if k}
    if only - {r['key'] for r in rows}:
        sys.exit('not in the list: ' + ', '.join(sorted(only - {r['key'] for r in rows})))
    jobs = []
    for r in rows:
        p = os.path.join(a.src, r['key'] + '.png')
        if only and r['key'] not in only:
            continue
        if not os.path.isfile(p):
            sys.exit('no ' + p)
        jobs.append((r, p, os.path.join(a.dst, r['key'] + '.dds'), a.dither))
    if not jobs:
        sys.exit('nothing to pack')
    low_priority()
    if a.orig:
        got = originals(a.orig, [j[0] for j in jobs])
        wrong = [(j[0], alpha_wrong(j[0], j[1], got.get(j[0]['key'])) or colour_wrong(j[0], j[1], got.get(j[0]['key']))) for j in jobs]
        for r, w in wrong:
            if w:
                print('FAIL %s (%s): %s' % (r['key'], r['name'], w))
        if any(w for _, w in wrong):
            sys.exit('%d of %d pictures do not fit the game: nothing packed' % (sum(1 for _, w in wrong if w), len(jobs)))
        print("%d pictures fit the game's: keys, sizes, transparency, colours of memos and menus" % len(jobs), flush=True)
    os.makedirs(a.dst, exist_ok=True)
    t0, bad = time.time(), 0
    with multiprocessing.Pool(max(1, min(a.jobs, len(jobs))), low_priority) as pool:
        todo = [(j, pool.apply_async(pack, (j,))) for j in jobs]
        for j, x in todo:
            try:
                print(x.get(), flush=True)
            except Exception as e:
                bad += 1
                print('FAIL %s (%s): %s' % (j[0]['key'], j[0]['name'], e), flush=True)
    if bad:
        sys.exit('%d of %d pictures failed: no manifest written' % (bad, len(jobs)))
    with open(os.path.join(a.dst, 'manifest.tsv.tmp'), 'w', encoding='ascii', newline='\n') as f:
        f.write('format\t1\n' + HEADER + '\n')
        for r in rows:
            f.write('\t'.join([r['key'], r['name'], r['kind']] + [str(r[k]) for k in NUM]) + '\n')
    os.replace(os.path.join(a.dst, 'manifest.tsv.tmp'), os.path.join(a.dst, 'manifest.tsv'))
    gone = [r['key'] for r in rows if not os.path.isfile(os.path.join(a.dst, r['key'] + '.dds'))]
    print('%d pictures in %.0f s, manifest.tsv: %d lines%s' % (len(jobs), time.time() - t0, len(rows), ', %d without their file yet' % len(gone) if gone else ''))


if __name__ == '__main__':
    multiprocessing.freeze_support()
    main()
