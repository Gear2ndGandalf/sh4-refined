"""v3.106.0 CHP: the 21 enemy pictures of the Chances pages -> SH4Refined\\data\\enemy_pics.dat (read by src\\chpics.inc, checked by src\\chpics_sim.h).
    make_enemy_pics.py <folder with <key>.png> <enemy_pics.dat> [check.png]
The pictures: 512 x 512 RGBA, clear ground, one for each key of kWtEnemies (src\\weights_sim.h; the order there is the order here). Needs numpy and PIL.
The file (little endian): "SH4EPIC1", u32 pictures, u32 sizes (2), u32 side of size 0 (384), u32 side of size 1 (192), u32 'DXT5', u32 the file's whole length,
u32 CRC-32 of the table, 28 bytes of zero (64 bytes in all); the table, 48 bytes a picture: key (16 bytes, zero ended), then for each size u32 offset, u32 bytes,
u32 CRC-32, then 8 bytes of zero; then the pictures: DXT5 blocks, straight alpha.
Why 384 and 192: the picture's box is 170 pixels high at 1080 lines, 227 at 1440 and 340 at 2160, so 256 would be blown up at 4K. Prints the error of what was written."""
import os, re, struct, sys, zlib
sys.dont_write_bytecode = True
import numpy as np
from PIL import Image
H = os.path.dirname(os.path.abspath(__file__)); SIDES = (384, 192)


def keys():
    t = open(os.path.join(H, '..', 'src', 'weights_sim.h'), encoding='latin1').read(); t = t[t.index('kWtEnemies[WT_N_ENEMIES] = {'):]
    k = re.findall(r'^    \{ "(\w+)", WTEG_', t[:t.index('\n};')], re.M); assert len(k) == 21 and len(set(k)) == 21 and max(map(len, k)) < 16, k; return k


def shrink(a, n):
    """premultiplied, so that the clear ground's colour does not come into the edge; back to straight alpha, the clear texels take the colour beside them"""
    im = a.astype(np.float32) / 255; al = im[..., 3:]; p = np.concatenate([im[..., :3] * al, al], 2)
    p = np.stack([np.asarray(Image.fromarray(p[..., c], 'F').resize((n, n), Image.LANCZOS)) for c in range(4)], 2); al = p[..., 3:].clip(0, 1)
    rgb = np.where(al > 1 / 512, p[..., :3] / np.maximum(al, 1 / 512), 0).clip(0, 1); know = al[..., 0] > 1 / 512
    for _ in range(8):                                                      # eight texels of colour round the figure
        s = np.zeros_like(rgb); c = np.zeros(know.shape, np.float32)
        for dy, dx in ((0, 1), (0, -1), (1, 0), (-1, 0)): m = np.roll(know, (dy, dx), (0, 1)); s += np.roll(rgb, (dy, dx), (0, 1)) * m[..., None]; c += m
        new = ~know & (c > 0); rgb[new] = s[new] / c[new][:, None]; know = know | new
    return np.concatenate([rgb, al], 2) * 255


def to565(c): return (np.rint(c[:, 0] / 255 * 31).astype(np.uint32) << 11) | (np.rint(c[:, 1] / 255 * 63).astype(np.uint32) << 5) | np.rint(c[:, 2] / 255 * 31).astype(np.uint32)
def of565(v): r, g, b = v >> 11 & 31, v >> 5 & 63, v & 31; return np.stack([r << 3 | r >> 2, g << 2 | g >> 4, b << 3 | b >> 2], 1).astype(np.float32)


def dxt5(a):
    """a: n x n x 4, 0 .. 255 -> (block bytes, what the card shows)"""
    n = a.shape[0]; B = a.reshape(n // 4, 4, n // 4, 4, 4).transpose(0, 2, 1, 3, 4).reshape(-1, 16, 4).astype(np.float32); N = len(B); rgb, al = B[..., :3], np.rint(B[..., 3])
    a0, a1 = al.max(1), al.min(1); lv = np.stack([a0, a1] + [((7 - i) * a0 + i * a1) / 7 for i in range(1, 7)], 1)     # eight steps between the block's most and least
    ai = np.abs(al[:, :, None] - lv[:, None, :]).argmin(2); ai[a0 == a1] = 0; A = np.take_along_axis(lv, ai, 1)
    w = B[..., 3] / 255 + 1e-3; W = w.sum(1, keepdims=True); mean = (rgb * w[..., None]).sum(1) / W; d = rgb - mean[:, None]
    cov = np.einsum('nki,nkj,nk->nij', d, d, w); v = np.linalg.eigh(cov.astype(np.float64))[1][:, :, 2].astype(np.float32); t = np.einsum('nki,ni->nk', d, v); t = np.where(w > .02, t, 0)
    e0, e1 = mean + v * t.max(1)[:, None], mean + v * t.min(1)[:, None]; best = np.full(N, np.inf, np.float32); keep = [np.zeros(N, np.uint32), np.zeros(N, np.uint32), np.zeros((N, 16), np.int64)]
    K = np.array([1, 0, 2 / 3, 1 / 3], np.float32)
    for _ in range(6):                                                      # the best of six: nearest colours, then the ends by least squares
        c0, c1 = to565(e0.clip(0, 255)), to565(e1.clip(0, 255)); s = c0 < c1; c0, c1 = np.where(s, c1, c0), np.where(s, c0, c1); p0, p1 = of565(c0), of565(c1)
        P = np.stack([p0, p1, (2 * p0 + p1) / 3, (p0 + 2 * p1) / 3], 1); D = ((rgb[:, :, None] - P[:, None]) ** 2).sum(3); ix = D.argmin(2); er = (np.take_along_axis(D, ix[..., None], 2)[..., 0] * w).sum(1)
        b = er < best; best[b] = er[b]; keep[0][b], keep[1][b], keep[2][b] = c0[b], c1[b], ix[b]
        f = K[ix]; g = 1 - f; aa, bb, ab = (w * f * f).sum(1), (w * g * g).sum(1), (w * f * g).sum(1); x, y = np.einsum('nk,nki->ni', w * f, rgb), np.einsum('nk,nki->ni', w * g, rgb); q = aa * bb - ab * ab; ok = q > 1e-6; z = np.where(ok, q, 1)[:, None]
        e0, e1 = np.where(ok[:, None], (x * bb[:, None] - y * ab[:, None]) / z, p0), np.where(ok[:, None], (y * aa[:, None] - x * ab[:, None]) / z, p1)
    c0, c1, ix = keep; o = np.zeros((N, 16), np.uint8); o[:, 0], o[:, 1] = a0, a1; bits = sum(ai[:, i].astype(np.uint64) << np.uint64(3 * i) for i in range(16)); ci = sum(ix[:, i].astype(np.uint64) << np.uint64(2 * i) for i in range(16))
    for i in range(6): o[:, 2 + i] = bits >> np.uint64(8 * i) & np.uint64(255)
    for i in range(2): o[:, 8 + i], o[:, 10 + i] = c0 >> 8 * i & 255, c1 >> 8 * i & 255
    for i in range(4): o[:, 12 + i] = ci >> np.uint64(8 * i) & np.uint64(255)
    p0, p1 = of565(c0), of565(c1); P = np.stack([p0, p1, (2 * p0 + p1) / 3, (p0 + 2 * p1) / 3], 1); C = np.take_along_axis(P, ix[..., None], 1)
    return o.tobytes(), np.concatenate([C, A[..., None]], 2).reshape(n // 4, n // 4, 4, 4, 4).transpose(0, 2, 1, 3, 4).reshape(n, n, 4)


def main(src, out, sheet=None):
    K = keys(); rows, blob, at, tiles = [], [], 64 + 48 * len(K), []
    for k in K:
        im = Image.open(os.path.join(src, k + '.png')); assert im.mode == 'RGBA' and im.size == (512, 512), (k, im.mode, im.size); a = np.asarray(im); r = struct.pack('<16s', k.encode()); e = []
        for n in SIDES:
            s = shrink(a, n); d, back = dxt5(s); assert len(d) == n * n; r += struct.pack('<3I', at, len(d), zlib.crc32(d)); blob.append(d); at += len(d)
            on = lambda q: q[..., :3] * q[..., 3:] / 255 + 20 * (1 - q[..., 3:] / 255); e.append(float(np.sqrt(((on(s) - on(back)) ** 2).mean()))); tiles.append(on(back)) if n == SIDES[1] else None
        rows.append(r + bytes(8)); print('%-12s error of a pixel on the dark window: %.2f and %.2f of 255' % (k, *e))
    tab = b''.join(rows); hd = b'SH4EPIC1' + struct.pack('<7I', len(K), len(SIDES), *SIDES, 0x35545844, at, zlib.crc32(tab)) + bytes(28); assert len(hd) == 64 and len(tab) == 48 * len(K)
    b = hd + tab + b''.join(blob); assert len(b) == at; open(out, 'wb').write(b); print('%s: %d pictures, %.2f MB, zipped %.2f MB, crc %08x' % (out, len(K), at / 1048576, len(zlib.compress(b, 9)) / 1048576, zlib.crc32(b)))
    if sheet: t = tiles + [np.zeros_like(tiles[0])] * (-len(tiles) % 7); Image.fromarray(np.concatenate([np.concatenate(t[i:i + 7], 1) for i in range(0, len(t), 7)], 0).clip(0, 255).astype(np.uint8)).save(sheet)


if __name__ == '__main__': main(*sys.argv[1:4])
