"""v3.62 HB362: the mock-up of an enemy bar behind the player's body (USER_FEEDBACK_v361 issue 6).

The bar is src/hbdraw_sim.h's own triangles (test/out/hbdraw_dump.exe, through hudbars_mockup.v360_run), rasterised over a
procedural corridor passed through ft359_preview's model of each filter, with two figures: Eileen near the camera and a
monster behind her. A small depth model gives every pixel a view depth (the far wall, the floor by its row, each figure's
silhouette); the marks follow src/bodymask.inc exactly: inside her screen box, the pixels whose depth is nearer than her
threshold (her centre + BM_BACK) get her bit; the bar asks src/bodymask_sim.h's rule (BmBarMask, its constants read from the
header) and is drawn only where no bit of its mask is set (the stencil test EQUAL 0). Columns:
  v3.61 (the bar over her) | v3.62 (hidden where she stands in front of it) | v3.62, the monster in front of her (drawn) |
  how: her box (outline) and the marked pixels (red)
Rows: the stock look and the four special filters' looks (the bar's own look under each, as the dll draws it).
Run: py -3.10 tools/hb362_bodies_mockup.py [outdir]   (default: the workstream folder, two levels up)
"""
import os
import re
import sys

import numpy as np
from PIL import Image, ImageDraw

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import hudbars_mockup as hm  # noqa: E402  (Raster, backdrop, v360_run, v360_paint, v360_spec, v360_font)
import ft359_preview as fp   # noqa: E402  (filtered)

OUT = os.path.normpath(sys.argv[1] if len(sys.argv) > 1 else os.path.join(HERE, '..', '..'))
HDR = os.path.join(HERE, '..', 'src', 'bodymask_sim.h')


def consts():
    txt = open(HDR, encoding='utf-8').read()
    c = {}
    for k in ('BM_BACK', 'BM_OWN_FRONT', 'BM_OWN_FRONT_BOSS', 'BM_HALF', 'BM_TOP', 'BM_FOOT', 'BM_PAD'):
        c[k] = float(re.search(r'#define %s\s+([\d.]+)f' % k, txt).group(1))
    return c


C = consts()


def bar_mask(w_bar, w_mid, w_thr, boss=False, placed=True, k=1.0):
    """bodymask_sim.h BmBarMask for one body (1 = the bar is tested against her bit)"""
    front = (C['BM_OWN_FRONT_BOSS'] if boss else C['BM_OWN_FRONT']) * k
    return placed and w_bar > 0 and w_mid > 0 and w_bar >= w_thr and w_mid - front >= w_thr


def fig_mask(w, h, x, fy, ht):
    """the silhouettes' shape (hudbars_mockup.silhouettes / ft359_preview.filtered: a head and a body), as a bool array"""
    m = Image.new('L', (w, h), 0)
    d = ImageDraw.Draw(m)
    wd = ht * 0.22
    d.ellipse([x - wd * 0.28, fy - ht, x + wd * 0.28, fy - ht * 0.84], fill=255)
    d.polygon([(x - wd * 0.55, fy - ht * 0.82), (x + wd * 0.55, fy - ht * 0.82), (x + wd * 0.42, fy - ht * 0.42),
               (x + wd * 0.30, fy), (x + wd * 0.08, fy), (x, fy - ht * 0.40), (x - wd * 0.08, fy), (x - wd * 0.30, fy),
               (x - wd * 0.42, fy - ht * 0.42)], fill=255)
    return np.asarray(m) > 127


def scene(look, figs, w, h):
    """the picture (figures painted far to near) and its depth: figs = [(x, feet y, height, view depth), ...]"""
    plain = hm.backdrop(w, h).astype(np.float32)
    depth = np.full((h, w), 4000.0, np.float32)  # the far wall
    # the floor: its depth by row, through the figures' feet (nearest at the bottom)
    (x0, y0, _, d0), (x1, y1, _, d1) = sorted(figs, key=lambda f: f[1])[:2]
    rows = np.arange(h, dtype=np.float32)
    inv = 1.0 / d0 + (rows - y0) * (1.0 / d1 - 1.0 / d0) / (y1 - y0)  # perspective: 1 / depth is linear down the screen
    wf = np.where(inv > 1e-5, 1.0 / np.maximum(inv, 1e-5), 4000.0)
    horizon = int(h * 0.46)
    depth[horizon:, :] = np.minimum(depth[horizon:, :], wf[horizon:, None])
    img = Image.fromarray((plain.clip(0, 1) * 255 + 0.5).astype(np.uint8))
    for x, fy, ht, dd in sorted(figs, key=lambda f: -f[3]):  # far to near
        img = hm.silhouettes(img, [('human', x, fy, ht)])
        m = fig_mask(w, h, x, fy, ht)
        depth = np.where(m, np.minimum(depth, dd - 20.0), depth)  # (its front surface, 20 nearer than its centre)
    pic = np.asarray(img, np.float32) / 255.0
    pic = fp.filtered(pic, look, 1.0, [('human', f[0], f[1], f[2]) for f in figs], w, h)
    return pic, depth


def her_box(x, fy, ht, w, h):
    """her screen box: BM_HALF each side and BM_TOP up, in this picture's scale (her height ~ 330 world units)"""
    s = ht / 330.0
    bx0, bx1 = x - C['BM_HALF'] * s * 1.15 - C['BM_PAD'], x + C['BM_HALF'] * s * 1.15 + C['BM_PAD']  # (the near corners: wider)
    by0, by1 = fy - C['BM_TOP'] * s - C['BM_PAD'], fy + C['BM_FOOT'] * s + C['BM_PAD']
    return max(0, int(bx0)), max(0, int(by0)), min(w, int(bx1) + 1), min(h, int(by1) + 1)


def cell(look_i, look, case, w=540, h=405, H=1080.0):
    """case: 'old' (v3.61), 'new' (v3.62), 'front' (the monster in front of her), 'how' (the marks)"""
    her = (250.0, 430.0, 400.0, 600.0)     # x, feet y, height, view depth: near the camera
    mon = (290.0, 330.0, 190.0, 1300.0)    # behind her: its bar crosses her head and shoulder
    if case == 'front':                    # she is further away, the monster near the camera: its bar crosses her body
        her = (300.0, 250.0, 150.0, 1500.0)
        mon = (250.0, 430.0, 260.0, 600.0)
    pic, depth = scene(look, [her, mon], w, h)
    base = pic.copy()
    r = hm.Raster(pic)
    bx, by = mon[0], mon[1] - mon[2] - 14.0  # the bar over the monster's head (its anchor's projection, the foot lift)
    spec = hm.v360_spec(look_i, H, 0.8, bx, by, 0.55, trail=0.68, heat=0.3, locked=1, ident=0x1E00080F)
    hm.v360_paint(r, hm.v360_run([spec])[0])
    barred = r.a
    w_thr = her[3] + C['BM_BACK']
    x0, y0, x1, y1 = her_box(her[0], her[1], her[2], w, h)
    marked = np.zeros((h, w), bool)
    marked[y0:y1, x0:x1] = depth[y0:y1, x0:x1] < w_thr
    tested = bar_mask(mon[3], mon[3], w_thr)
    if case == 'old':
        out = barred
    else:
        hide = marked if tested else np.zeros_like(marked)
        out = np.where(hide[..., None], base, barred)
    if case == 'how':
        out = out * np.where(marked[..., None], 0.55, 1.0) + np.where(marked[..., None], np.array([0.45, 0.02, 0.02]), 0.0)
    im = Image.fromarray((out.clip(0, 1) * 255 + 0.5).astype(np.uint8)).resize((w * 2, h * 2), Image.NEAREST)
    d = ImageDraw.Draw(im)
    if case == 'how':
        d.rectangle([x0 * 2, y0 * 2, x1 * 2 - 1, y1 * 2 - 1], outline=(255, 210, 60), width=2)
    f = hm.v360_font(26)
    title = {'old': 'v3.61: the bar over her', 'new': 'v3.62: hidden where she is in front',
             'front': 'v3.62: the monster in front of her: drawn', 'how': 'how: her box, the pixels nearer than her back'}[case]
    d.text((12, 10), title, fill=(255, 255, 255), font=f)
    d.text((12, 44), look, fill=(230, 220, 190), font=hm.v360_font(22))
    if case == 'front':
        d.text((12, 74), 'its bar is nearer than her: no test', fill=(200, 200, 255), font=hm.v360_font(20))
    return im


def main():
    looks = [(0, 'stock'), (1, 'Thermal Vision'), (2, 'Spirit Vision'), (3, 'Night Vision'), (4, 'Night Mono')]
    cases = ['old', 'new', 'front', 'how']
    cells = [[cell(li, nm, c) for c in cases] for li, nm in looks]
    cw, ch = cells[0][0].size
    sheet = Image.new('RGB', (cw * len(cases) + 4 * (len(cases) - 1), ch * len(looks) + 4 * (len(looks) - 1)), (40, 40, 40))
    for j, row in enumerate(cells):
        for i, im in enumerate(row):
            sheet.paste(im, (i * (cw + 4), j * (ch + 4)))
    os.makedirs(OUT, exist_ok=True)
    p = os.path.join(OUT, 'hb362_bars_behind_body_mockup.png')
    sheet.save(p)
    print('wrote', p, sheet.size, 'BM_BACK', C['BM_BACK'], 'BM_OWN_FRONT', C['BM_OWN_FRONT'])
    # the 1:1 crop (what the screen shows at 1080 lines), stock and Thermal Vision, before / after
    crop = Image.new('RGB', (540 * 2 + 4, 405 * 2 + 4), (40, 40, 40))
    for j, (li, nm) in enumerate([(0, 'stock'), (1, 'Thermal Vision')]):
        for i, c in enumerate(['old', 'new']):
            crop.paste(cell(li, nm, c).resize((540, 405), Image.LANCZOS), (i * 544, j * 409))
    p2 = os.path.join(OUT, 'hb362_bars_behind_body_1to1.png')
    crop.save(p2)
    print('wrote', p2)


if __name__ == '__main__':
    main()
