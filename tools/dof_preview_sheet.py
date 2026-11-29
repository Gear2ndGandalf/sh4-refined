"""v3.61 DF361: the Effects preview's Depth of Field on a still picture, before (v3.60's floor card) and after (the picture's
own depth from its heat layer), at every strength. Offline, from the numbers the code uses:

    py -3.10 -I tools\\dof_preview_sheet.py <picture.dds> <map.idx> [<guess.idx>] [out_dir]

<map.idx> is written by the native test from the same header the game builds with (src\\dofpic_sim.h):
    test\\out\\dofpic_sim_test.exe --dump <picture.dds> <map.idx>          (the heat layer's bodies)
    test\\out\\dofpic_sim_test.exe --dump-guess <picture.dds> <guess.idx>  (as if it had no heat layer)
It holds the band index of every texel (after) and of every row of v3.60's card (before). The strengths' slices (kDofRamp)
and the band grid are read from src\\dof_sim.h; a texel's far / near code is marked from its band index as the page marks
it (DofBandTest), and composed as dof.inc composes it: lerp(level q / 4, level q / 4 + 1, (q % 4) / 4) for a code of q
quarter levels, level L the picture shrunk 2^L times (box) and drawn back up (bilinear).
Writes dof_preview_sheet.png (rows Low .. Ultra; columns before / after [/ after without a heat layer]) and
dof_preview_maps.png (the depth maps: dark = in focus, bright = farther, blue = nearer).
"""
import os
import re
import struct
import sys

import numpy as np
from PIL import Image, ImageDraw

HERE = os.path.dirname(os.path.abspath(__file__))
SIM = os.path.join(HERE, '..', 'src', 'dof_sim.h')
STR = ('Low', 'Medium', 'High', 'Ultra')


def read_sim(path):
    text = open(path, encoding='utf-8').read()
    body = text[text.index('kDofRamp[DOFS_N][DOF_SIDES] = {'):]
    body = body[:body.index('};')]
    sides = re.findall(r'\{\s*(\d+)\s*,\s*\{([-\d,\s]+)\}\s*\}', body)
    assert len(sides) == 2 * len(STR), sides
    ramps = []
    for k in range(len(STR)):
        pair = []
        for n, g in sides[2 * k:2 * k + 2]:
            vals = [int(v) for v in g.split(',') if v.strip()]
            assert len(vals) == int(n)
            pair.append(vals)
        ramps.append(pair)
    grid = sorted({g for far, near in ramps for g in far + near})  # DofBandGrid
    return ramps, grid


RAMPS, GRID = read_sim(SIM)


def codes(idx, s):
    """(far, near) codes of band indices idx at strength s (dof_sim.h DofBandTest / DofBandEmulate)"""
    far = np.zeros(idx.shape, np.int32)
    near = np.zeros(idx.shape, np.int32)
    for c, g in enumerate(RAMPS[s][0], 1):  # far: alpha >= (u + 1) x 8 - 4, i.e. idx >= u + 1; the last one passed wins
        far[idx >= GRID.index(g) + 1] = c
    for c, g in enumerate(RAMPS[s][1], 1):  # near: alpha <= u x 8 + 4, i.e. idx <= u
        near[idx <= GRID.index(g)] = c
    return far, near


def read_dds(path):
    d = open(path, 'rb').read()
    h, w = struct.unpack_from('<II', d, 12)
    px = np.frombuffer(d, np.uint8, w * h * 4, 128).reshape(h, w, 4)
    return px[:, :, [2, 1, 0]].astype(np.float32) / 255.0


def read_idx(path):
    d = open(path, 'rb').read()
    magic, w, h, subj = struct.unpack_from('<4i', d, 0)
    assert magic == 0x49504644, path
    idx = np.frombuffer(d, np.uint8, w * h, 16).reshape(h, w).astype(np.int32)
    card = np.frombuffer(d, np.uint8, h, 16 + w * h).astype(np.int32)
    return idx, np.repeat(card[:, None], w, axis=1), subj


def levels(img):
    h, w = img.shape[:2]
    out = [img]
    src = Image.fromarray((img * 255).astype(np.uint8))
    for L in (1, 2, 3):
        small = src.resize((max(8, w >> L), max(8, h >> L)), Image.BOX)
        if L == 3:  # (the eighth drawn back up into a quarter-size step first)
            small = small.resize((max(8, w >> 2), max(8, h >> 2)), Image.BILINEAR)
        out.append(np.asarray(small.resize((w, h), Image.BILINEAR)).astype(np.float32) / 255.0)
    return out


def compose(lv, q):
    """q quarters a texel -> lerp(level q // 4, level q // 4 + 1, q % 4 / 4)"""
    lo = np.clip(q // 4, 0, 3)
    hi = np.clip(lo + 1, 0, 3)
    t = ((q % 4) / 4.0)[..., None]
    stack = np.stack(lv)  # 4 x h x w x 3
    yy, xx = np.indices(q.shape)
    a = stack[lo, yy, xx]
    b = stack[hi, yy, xx]
    return a + (b - a) * np.where((q // 4 >= 3)[..., None], 0.0, t)


def render(img, lv, idx, s):
    far, near = codes(idx, s)
    q = np.maximum(far, near)  # a texel is on one side only (far codes beyond the focus, near codes in front)
    return compose(lv, q)


def label(im, text):
    d = ImageDraw.Draw(im)
    d.rectangle((0, 0, 8 + 7 * len(text), 18), fill=(0, 0, 0))
    d.text((5, 3), text, fill=(255, 255, 255))


def main(argv):
    if len(argv) < 3:
        print(__doc__)
        return 2
    pic, mp = argv[1], argv[2]
    guess = argv[3] if len(argv) > 3 and argv[3].endswith('.idx') else None
    out = argv[-1] if len(argv) > (4 if guess else 3) else os.path.dirname(os.path.abspath(mp))
    img = read_dds(pic)
    idx, card, subj = read_idx(mp)
    gidx = read_idx(guess)[0] if guess else None
    lv = levels(img)
    cols = [('before (v3.60: the floor card)', card), ('after (v3.61: the heat layer\'s bodies)', idx)]
    if gidx is not None:
        cols.append(('after, no heat layer (the guess)', gidx))
    tw, th = img.shape[1] // 2, img.shape[0] // 2
    sheet = Image.new('RGB', (tw * len(cols), th * len(STR)), (0, 0, 0))
    for r, s in enumerate(STR):
        for c, (name, m) in enumerate(cols):
            tile = Image.fromarray((np.clip(render(img, lv, m, r), 0, 1) * 255).astype(np.uint8)).resize((tw, th), Image.BOX)
            label(tile, '%s - %s' % (s, name))
            sheet.paste(tile, (c * tw, r * th))
    p = os.path.join(out, 'dof_preview_sheet.png')
    sheet.save(p)
    print('wrote', p)
    maps = Image.new('RGB', (tw * len(cols), th), (0, 0, 0))
    focus = len([g for g in GRID if g < 0])  # the band index of the focus (DfpIdx(0))
    for c, (name, m) in enumerate(cols):
        rgb = np.zeros(m.shape + (3,), np.float32)
        far = np.clip((m - focus) / max(1, len(GRID) - focus), 0, 1)
        near = np.clip((focus - m) / max(1, focus), 0, 1)
        rgb[..., 0] = rgb[..., 1] = far
        rgb[..., 2] = np.maximum(far, near)
        tile = Image.fromarray((rgb * 255).astype(np.uint8)).resize((tw, th), Image.BOX)
        label(tile, 'depth: ' + name)
        maps.paste(tile, (c * tw, 0))
    p = os.path.join(out, 'dof_preview_maps.png')
    maps.save(p)
    print('wrote', p)
    return 0


if __name__ == '__main__':
    sys.exit(main(sys.argv))
