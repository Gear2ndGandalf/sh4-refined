r"""v3.62 SK362: the Spirit Vision key's transition, rendered from the code's own numbers (a mock-up, not the game).

The timeline, the flash's opacity by radius, its colours and the drain come from test\out\spiritkey_test.exe --dump
(src\spiritkey_sim.h itself, compiled); the ring's shimmer and the grid's extent from that header's #defines. The looks are
stand-ins drawn from a still picture and its layers (SH4 Refined's preview set: <picture>.dds, .heat, .spirit):
  - None: the picture; Spirit Vision: a dark edge world (the picture's edges, pale blue-grey on black) + the .spirit glow;
  - Thermal Vision: a cold heat palette of the picture + the .heat bodies; Night Vision: green, brighter, grain.
They only show where the flash meets each look; the game draws the real filters.
Usage: py -3.10 tools\sk362_mockup.py <picture.dds> <dump.txt> <out folder>   (needs numpy + PIL)
Writes sk362_transition.gif (None -> Spirit -> None, then Thermal -> Spirit, then Night Vision -> Spirit, 30 fps frames
at 33 ms) and sk362_sheet.png (key frames of each, with the flash's radial profile)."""
import os
import re
import struct
import sys

import numpy as np
from PIL import Image, ImageDraw

HERE = os.path.dirname(os.path.abspath(__file__))
HDR = os.path.join(os.path.dirname(HERE), 'src', 'spiritkey_sim.h')
W, H = 640, 360


def defines():
    d = {}
    for m in re.finditer(r'#define (SK_\w+)\s+([-0-9.]+)f?', open(HDR, encoding='utf-8').read()):
        d[m.group(1)] = float(m.group(2))
    return d


def read_dds(path):
    b = open(path, 'rb').read()
    h, w = struct.unpack_from('<II', b, 12)
    px = np.frombuffer(b, np.uint8, w * h * 4, 128).reshape(h, w, 4)
    rgb = px[:, :, 2::-1].astype(np.float32) / 255.0  # BGRX -> RGB
    return rgb


def read_layer(path, w, h):
    if not os.path.exists(path):
        return None
    d = open(path, 'rb').read()
    out = np.zeros((w * h, 4), np.uint8)
    at, pix = 32, 0
    while pix < w * h and at + 8 <= len(d):
        r, n = struct.unpack_from('<II', d, at)
        at += 8
        pix += r
        out[pix:pix + n] = np.frombuffer(d, np.uint8, n * 4, at).reshape(n, 4)
        at += n * 4
        pix += n
    return out.reshape(h, w, 4)[:, :, 2::-1].astype(np.float32) / 255.0


def small(a):
    im = Image.fromarray((np.clip(a, 0, 1) * 255).astype(np.uint8))
    return np.asarray(im.resize((W, H), Image.BILINEAR), np.float32) / 255.0


def looks(pic):
    base = read_dds(pic)
    h, w = base.shape[:2]
    stem = os.path.splitext(pic)[0]
    heat = read_layer(stem + '.heat', w, h)
    spirit = read_layer(stem + '.spirit', w, h)
    plain = small(base)
    lum = plain @ np.array([0.299, 0.587, 0.114], np.float32)
    gx = np.abs(np.roll(lum, -1, 1) - np.roll(lum, 1, 1))
    gy = np.abs(np.roll(lum, -1, 0) - np.roll(lum, 1, 0))
    edge = np.clip((gx + gy) * 4.0 - 0.05, 0, 1)[:, :, None]
    sv = 0.04 + edge * np.array([0.55, 0.62, 0.75], np.float32)
    if spirit is not None:
        sv = np.clip(sv + small(spirit), 0, 1)
    t = np.clip(lum * 0.6, 0, 1)[:, :, None]  # cold: deep blue -> violet
    th = np.concatenate([0.10 + 0.35 * t, 0.02 + 0.10 * t, 0.25 + 0.45 * t], 2)
    if heat is not None:
        hl = small(heat)
        lit = (hl.max(2, keepdims=True) > 0.02)
        th = np.where(lit, hl, th)
    rng = np.random.default_rng(7)
    nv = np.clip((lum[:, :, None] * 2.2 + 0.05) * np.array([0.35, 1.0, 0.35], np.float32) +
                 rng.normal(0, 0.04, (H, W, 1)).astype(np.float32), 0, 1)
    return {'plain': plain, 'spirit': sv, 'thermal': th, 'nv': nv}


def read_dump(path):
    lights, frames = {}, {0: [], 1: []}
    for line in open(path, encoding='utf-8'):
        p = line.split()
        if not p or p[0].startswith('#'):
            continue
        if p[0] == 'light':
            lights[int(p[1])] = [float(x) for x in p[2:5]]
        elif p[0] == 'frame':
            seq, f, ph, u, spirit = int(p[1]), int(p[2]), int(p[3]), float(p[4]), int(p[5])
            mix = float(p[6])
            cols = [[float(x) for x in p[7 + 3 * k:10 + 3 * k]] for k in range(5)]
            rest = [float(x) for x in p[22:]]
            frames[seq].append({'f': f, 'ph': ph, 'u': u, 'spirit': spirit, 'mix': mix, 'cols': cols, 'wash': rest[:13],
                                'ring': rest[13:26]})
    return lights, frames


def compose(look_img, spirit_img, plain_img, fr, look_idx, D, secs):
    yy, xx = np.mgrid[0:H, 0:W].astype(np.float32)
    cx, cy = W / 2.0, H / 2.0
    r = np.hypot(xx - cx, yy - cy) / np.hypot(cx, cy)
    ang = np.arctan2(yy - cy, xx - cx)
    rs = np.arange(13) / 10.0
    wash = np.interp(r, rs, fr['wash'])
    ring = np.interp(r, rs, fr['ring']) * (1.0 - D['SK_SHIMMER'] + D['SK_SHIMMER'] * np.sin(6.0 * ang + 9.0 * secs))
    a = 1.0 - (1.0 - wash) * (1.0 - ring)
    wc = np.array(fr['cols'][look_idx], np.float32)
    rc = wc + (1.0 - wc) * D['SK_RING_WHITE']
    tot = wash + ring
    col = np.where(tot[:, :, None] > 1e-6, (wc * wash[:, :, None] + rc * ring[:, :, None]) / np.maximum(tot, 1e-6)[:, :, None], wc)
    base = spirit_img if fr['spirit'] else look_img
    if fr['spirit'] and fr['mix'] > 0:
        base = spirit_img * (1 - fr['mix']) + plain_img * fr['mix']
    return base * (1 - a[:, :, None]) + col * a[:, :, None]


def label(img, text):
    im = Image.fromarray((np.clip(img, 0, 1) * 255).astype(np.uint8))
    d = ImageDraw.Draw(im)
    d.rectangle([0, 0, W, 18], fill=(0, 0, 0))
    d.text((6, 3), text, fill=(235, 235, 235))
    return im


def main(argv):
    if len(argv) != 4:
        print(__doc__)
        return 2
    pic, dump, out = argv[1:]
    os.makedirs(out, exist_ok=True)
    D = defines()
    L = looks(pic)
    lights, frames = read_dump(dump)
    runs = [('None', 'plain', 0), ('Thermal Vision', 'thermal', 3), ('Night Vision', 'nv', 1)]
    gif, sheet_rows = [], []
    for name, key, li in runs:
        row = []
        seqs = [0, 1] if key == 'plain' else [0]
        for seq in seqs:
            hold = [label(L['spirit'] if seq == 1 else L[key], '%s: %s' % (name if seq == 0 else 'Spirit Vision', 'before the press'))] * 6
            gif += hold
            for fr in frames[seq]:
                img = compose(L[key], L['spirit'], L['plain'], fr, li, D, fr['f'] / 30.0)
                t = fr['f'] / 30.0
                txt = '%s %s Spirit Vision  t %.2f s  %s  drain %.2f' % (name, 'into' if seq == 0 else 'out of', t,
                                                                         'rise' if fr['ph'] == 1 else 'fall' if fr['ph'] == 2 else '-', fr['mix'])
                im = label(img, txt)
                gif.append(im)
                if fr['f'] in (0, 3, 5, 8, 12, 18):
                    row.append(im)
            gif += [label(L['spirit'] if seq == 0 else L[key], 'after: %s' % ('Spirit Vision' if seq == 0 else name))] * 8
        sheet_rows.append(row)
    cols = max(len(r) for r in sheet_rows)
    sheet = Image.new('RGB', (cols * W // 2, len(sheet_rows) * H // 2 + 120), (16, 16, 20))
    for i, row in enumerate(sheet_rows):
        for j, im in enumerate(row):
            sheet.paste(im.resize((W // 2, H // 2)), (j * W // 2, i * H // 2))
    d = ImageDraw.Draw(sheet)  # the radial profile of the first frames of the flash in (the code's numbers)
    y0 = len(sheet_rows) * H // 2 + 10
    d.text((6, y0), 'flash opacity by radius (0 = middle, 1 = corner), from spiritkey_sim.h: rise frames grey, fall frames gold, ring white',
           fill=(220, 220, 220))
    for fr in frames[0]:
        pts = [(10 + k * 50, y0 + 100 - 80 * max(fr['wash'][k], fr['ring'][k])) for k in range(13)]
        d.line(pts, fill=(150, 150, 150) if fr['ph'] == 1 else (230, 190, 110), width=1)
    sheet.save(os.path.join(out, 'sk362_sheet.png'))
    gif[0].save(os.path.join(out, 'sk362_transition.gif'), save_all=True, append_images=gif[1:], duration=33, loop=0)
    print('wrote', os.path.join(out, 'sk362_sheet.png'), 'and', os.path.join(out, 'sk362_transition.gif'), '(%d frames)' % len(gif))
    return 0


if __name__ == '__main__':
    sys.exit(main(sys.argv))
