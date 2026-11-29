"""v3.62 WS362: mock-ups of the cut-scene sides (Ambient / Black) and of the window look-out at full pan (py -3.10: PIL,
numpy), drawn from the plans src/ws_sim.h makes (tools/out/ws362_dump.exe prints them; build it with
tools/build_ws362_dump.cmd). The passes are simulated as the GPU draws them: each quad's source coordinates linear across
it, a bilinear fetch from the frame copy made before the pass, each tap blended with its 8-bit alpha over an 8-bit
target, then the shade grid (Gouraud between its vertices).

Sheets (written to the folder above the sandbox unless one is given):
  ws362_cutscene_21x9.png / ws362_cutscene_32x9.png: the user's cemetery shot (v3.61 Vanilla Frame at 16:9) as the game
      shows it at 2560x1080 / 3840x1080: v3.61 (black sides) above, v3.62 Ambient below. What lies beyond the 4:3 frame
      (Jasper in the game) is painted magenta in the simulated frame: any magenta in a side would be a leak (none).
  ws362_cutscene_16x9_nobars.png: a scene without bars at 2560x1440 (the whole 4:3 frame; the shot's middle stands in).
  ws362_window_ends.png: Room 302's window look-out (schematic frame and street, no game art) at 16:9 / 21:9 / 32:9 at
      both pan ends (yaw -1 / +1, the stock range): v3.61 (held pan) vs v3.62 (full pan, the post drawn on).
  ws362_window_post.png: the left pan end at 16:9 / 21:9 / 32:9 built from the user's 4:3 window shot (v3.41 screens):
      the screen beyond the frame filled from the post's own pixels as the game will.

Usage: py -3.10 tools/ws362_preview.py [out folder] [cut-scene shot] [window shot]
"""
import json
import os
import subprocess
import sys

import numpy as np
from PIL import Image, ImageDraw, ImageFont

HERE = os.path.dirname(os.path.abspath(__file__))
DUMP = os.path.join(HERE, 'out', 'ws362_dump.exe')
OUT = sys.argv[1] if len(sys.argv) > 1 else os.path.join(HERE, '..', '..')
STAGING = os.path.join(HERE, '..', '..', '..', '..')
SHOT = sys.argv[2] if len(sys.argv) > 2 else os.path.join(STAGING, 'v361_feedback', 'user_cutscene_correctfov_2026-11-28.jpg')
WSHOT = sys.argv[3] if len(sys.argv) > 3 else os.path.join(STAGING, 'v341_feedback', 'user_screens', '2_window_4x3.webp')
MAGENTA = np.array([255, 0, 255], np.float32)


def dump(*args):
    out = subprocess.run([DUMP] + [str(a) for a in args], capture_output=True, text=True, check=True).stdout
    return json.loads(out)


def font(size):
    for f in ('segoeui.ttf', 'arial.ttf'):
        try:
            return ImageFont.truetype(f, size)
        except OSError:
            pass
    return ImageFont.load_default()


def bilinear(img, sx, sy):
    """img[h, w, 3] float; sx / sy texel coordinates (centres at .5); clamp addressing as the game's CLAMP"""
    h, w = img.shape[:2]
    x = np.clip(sx - 0.5, 0, w - 1)
    y = np.clip(sy - 0.5, 0, h - 1)
    x0 = np.floor(x).astype(int)
    y0 = np.floor(y).astype(int)
    x1 = np.minimum(x0 + 1, w - 1)
    y1 = np.minimum(y0 + 1, h - 1)
    fx = (x - x0)[..., None]
    fy = (y - y0)[..., None]
    a = img[y0, x0] * (1 - fx) + img[y0, x1] * fx
    b = img[y1, x0] * (1 - fx) + img[y1, x1] * fx
    return a * (1 - fy) + b * fy


def draw_quads(target, copy, quads):
    """each quad [dx0, dx1, dy0, dy1, sx0, sx1, sy0, sy1, a, tap] over target (float, 8-bit values), in order"""
    for q in quads:
        dx0, dx1, dy0, dy1, sx0, sx1, sy0, sy1, a = q[:9]
        xs = np.arange(int(np.ceil(dx0 - 0.5)), int(np.ceil(dx1 - 0.5)))  # pixel centres x + 0.5 in [dx0, dx1)
        ys = np.arange(int(np.ceil(dy0 - 0.5)), int(np.ceil(dy1 - 0.5)))
        if not len(xs) or not len(ys):
            continue
        xc = xs + 0.5
        yc = ys + 0.5
        sx = sx0 + (xc - dx0) / (dx1 - dx0) * (sx1 - sx0)
        sy = sy0 + (yc - dy0) / (dy1 - dy0) * (sy1 - sy0) if dy1 > dy0 else np.full(len(ys), sy0)
        SX, SY = np.meshgrid(sx, sy)
        s = bilinear(copy, SX, SY)
        a8 = round(a * 255) / 255.0
        region = target[ys[0]:ys[-1] + 1, xs[0]:xs[-1] + 1]
        target[ys[0]:ys[-1] + 1, xs[0]:xs[-1] + 1] = np.round(region * (1 - a8) + s * a8)


def shade(target, plan):
    w, h, L, R = plan['w'], plan['h'], plan['left'], plan['right']
    gx, gy, K = plan['gx'], plan['gy'], np.array(plan['K'])  # WsAmbShade at the grid's vertices (from the dump)
    for side, P in ((0, L), (1, R)):
        if P <= 0:
            continue
        xs = np.arange(0, P) if side == 0 else np.arange(w - R, w)
        xc = xs + 0.5
        t_pix = ((L - xc) / P) if side == 0 else ((xc - (w - R)) / P)  # 0 at the join
        yc = np.arange(h) + 0.5
        yn_pix = yc / h * 2 - 1
        # Gouraud over the grid: linear between the vertex values in t and yn
        tv = np.array(gx)
        ynv = np.linspace(-1, 1, gy + 1)
        Kt = np.array([np.interp(t_pix, tv, K[j]) for j in range(gy + 1)])  # [gy+1, P]
        Kfull = np.array([np.interp(yn_pix, ynv, Kt[:, i]) for i in range(len(xs))]).T  # [h, P]
        region = target[:, xs[0]:xs[-1] + 1]
        target[:, xs[0]:xs[-1] + 1] = np.round(region * Kfull[..., None])


def frame_with_beyond(pic, w, h, left, right):
    """the simulated back buffer: the picture between the sides, magenta noise beyond (what must never show)"""
    rng = np.random.default_rng(7)
    f = np.zeros((h, w, 3), np.float32)
    f[:] = MAGENTA * (0.6 + 0.4 * rng.random((h, w, 1)))
    f[:, left:w - right] = pic
    return f


def ambient(pic, w, h, left, right):
    plan = dump('amb', w, h, left, right)
    t = frame_with_beyond(pic, w, h, left, right)
    for quads in plan['passes']:
        copy = t.copy()
        draw_quads(t, copy, quads)
    shade(t, plan)
    return t, plan


def black(pic, w, h, left, right):
    t = np.zeros((h, w, 3), np.float32)
    t[:, left:w - right] = pic
    return t


def leak(t, w, left, right):
    """the largest magenta share in a side: (r + b) / 2 - g over the side's pixels"""
    sides = [t[:, :left], t[:, w - right:]]
    m = 0.0
    for s in sides:
        if s.size:
            v = ((s[..., 0] + s[..., 2]) / 2 - s[..., 1])
            m = max(m, float(v.max()))
    return m


def load_shot():
    im = np.asarray(Image.open(SHOT).convert('RGB'), np.float32)
    # the screenshot's own black strips (the capture tool's): rows that are almost black across
    rows = np.where(im.mean(axis=(1, 2)) > 6)[0]
    im = im[rows[0]:rows[-1] + 1]
    return im


def label(img, text, sub=None):
    d = ImageDraw.Draw(img)
    f = font(max(14, img.height // 26))
    d.rectangle([0, 0, img.width, f.size + 10], fill=(18, 18, 22))
    d.text((8, 4), text, fill=(235, 235, 235), font=f)
    if sub:
        d.text((img.width // 2, 4), sub, fill=(150, 200, 150), font=f)
    return img


def cut_sheet(name, w, h, bars):
    cut = dump('cut', w, h, 1 if bars else 0)
    side = cut['pillar']
    shot = load_shot()
    pw, ph = w - 2 * side, h
    if bars:  # the shot shows rows 47 .. 384 of the 448 (16:9); the vanilla picture is rows 51 .. 380 (cut['row0'] .. ['row1'])
        r0, r1 = 47.0, 384.0
        a = (cut['row0'] - r0) / (r1 - r0) * shot.shape[0]
        b = (cut['row1'] - r0) / (r1 - r0) * shot.shape[0]
        crop = shot[int(round(a)):int(round(b))]
    else:  # a scene without bars: the whole 4:3 frame (the shot's middle stands in)
        hh = shot.shape[0]
        ww = int(round(hh * 4 / 3))
        x0 = (shot.shape[1] - ww) // 2
        crop = shot[:, x0:x0 + ww]
    pic = np.asarray(Image.fromarray(crop.astype(np.uint8)).resize((pw, ph), Image.LANCZOS), np.float32)
    old = black(pic, w, h, side, side)
    new, plan = ambient(pic, w, h, side, side)
    lk = leak(new, w, side, side)
    scale = 0.5 if w <= 2560 else 0.4
    ims = []
    for t, txt in ((old, 'v3.61 / Cut-scene Sides = Black'), (new, 'v3.62 default: Cut-scene Sides = Ambient')):
        im = Image.fromarray(np.clip(t, 0, 255).astype(np.uint8)).resize((int(w * scale), int(h * scale)), Image.LANCZOS)
        ims.append(label(im, '%s   (%dx%d, sides %d px)' % (txt, w, h, side)))
    sheet = Image.new('RGB', (ims[0].width, ims[0].height * 2 + 6), (40, 40, 46))
    sheet.paste(ims[0], (0, 0))
    sheet.paste(ims[1], (0, ims[0].height + 6))
    sheet.save(os.path.join(OUT, name))
    det = Image.fromarray(np.clip(new[:, :side + 500], 0, 255).astype(np.uint8))  # the left side and the join, 1:1
    det.save(os.path.join(OUT, name.replace('.png', '_detail.png')))
    n = sum(len(p) for p in plan['passes'])
    print('%s: %dx%d sides %d px, zoom %.3f, rows %.0f .. %.0f, %d quads in 3 passes, magenta leak %.1f' %
          (name, w, h, side, cut['zoom'], cut['row0'], cut['row1'], n, lk))
    return lk


# ---------------------------------------------------------------- the window look-out
def street(w, h, shift):
    """a schematic street (no game art): a brick-ish wall with windows, moving with the view"""
    y, x = np.mgrid[0:h, 0:w].astype(np.float32)
    xx = x + shift
    base = np.stack([70 + 25 * np.sin(xx / 37.0) * np.cos(y / 23.0), 60 + 0 * y, 55 + 0 * y], -1)
    win = ((np.mod(xx, 240) > 150) & (np.mod(xx, 240) < 210) & (np.mod(y, 200) > 60) & (np.mod(y, 200) < 150))
    base[win] = (150, 140, 110)
    sky = y < h * 0.12
    base[sky] = (90, 100, 115)
    return base


def frame_picture(k, h):
    """the 1024-unit frame picture (schematic): dark wood posts 0..60 units at both ends with a noisy grain, a middle
    mullion; alpha 0 in the glass"""
    W = int(round(1024 * k))
    rgb = np.zeros((h, W, 3), np.float32)
    al = np.zeros((h, W), np.float32)
    rng = np.random.default_rng(3)
    grain = 35 + 25 * rng.random((h, W)) + 15 * np.sin(np.arange(h)[:, None] / 9.0)
    for a, b in ((0, 60), (1024 - 60, 1024), (500, 524)):
        xa, xb = int(a * k), int(b * k)
        rgb[:, xa:xb] = grain[:, xa:xb, None] * np.array([1.0, 0.9, 0.8])
        al[:, xa:xb] = 1
    top = int(h * 0.04)
    rgb[:top] = 40
    al[:top] = 1
    return rgb, al


def look_screen(w, h, yaw, held):
    """one window view frame: street (Hor+: moves with yaw), the frame picture at its true proportions, then v3.61's
    black beyond (held) or v3.62's tiles (full pan) from the dump"""
    S = (w / h) / (4 / 3)
    yaw_used = max(-held, min(held, yaw)) if held is not None else yaw
    d = dump('look', w, h, yaw_used)
    k = d['k']
    t = street(w, h, 300 * k * yaw_used)
    pic, al = frame_picture(k, h)
    a, b = d['pic']
    x0 = int(round(a))
    xs = slice(max(0, x0), min(w, x0 + pic.shape[1]))
    ps = slice(xs.start - x0, xs.stop - x0)
    t[:, xs] = t[:, xs] * (1 - al[:, ps, None]) + pic[:, ps] * al[:, ps, None]
    if held is not None:  # v3.61: black beyond the picture (only where it does not reach)
        if a > 0:
            t[:, :int(np.ceil(a))] = 0
        if b < w:
            t[:, int(b):] = 0
        return t, d, yaw_used
    copy = t.copy()
    for tl in d['tiles']:
        dx0, dx1, sx0, sx1, k0, k1 = tl
        xs_ = np.arange(int(np.ceil(dx0 - 0.5)), int(np.ceil(dx1 - 0.5)))
        if not len(xs_):
            continue
        xc = xs_ + 0.5
        f = (xc - dx0) / (dx1 - dx0)
        sx = sx0 + f * (sx1 - sx0)
        kk = k0 + f * (k1 - k0)
        SX, SY = np.meshgrid(sx, np.arange(h) + 0.5)
        t[:, xs_[0]:xs_[-1] + 1] = np.round(bilinear(copy, SX, SY) * kk[None, :, None])
    return t, d, yaw_used


def window_sheets():
    h = 360
    rows = []
    for name, ar in (('16:9', 16 / 9), ('21:9', 21 / 9), ('32:9', 32 / 9)):
        w = int(round(h * ar))
        S = ar / (4 / 3)
        L = dump('look', w, h, 0)['L361']
        cells = []
        for yaw in (-1.0, 1.0):
            old, _, yu = look_screen(w, h, yaw, L)
            new, d, _ = look_screen(w, h, yaw, None)
            cells.append((old, 'v3.61 %s yaw %+.2f (held)' % (name, yu)))
            cells.append((new, 'v3.62 %s yaw %+.0f (full: %d | %d px drawn on)' % (name, yaw, d['covL'], d['covR'])))
        rows.append(cells)
    f = font(14)
    W = max(sum(int(c[0].shape[1]) + 8 for c in r[:2]) for r in rows)
    H = sum(2 * (h + 22) + 8 for r in rows) + 40
    sheet = Image.new('RGB', (W + 16, H), (28, 28, 34))
    d = ImageDraw.Draw(sheet)
    d.text((8, 8), 'v3.62 WS362: Room 302 window look-out, both pan ends (schematic frame and street, no game art): '
           'v3.61 held the pan, v3.62 pans the stock +-1 and draws the frame post on past its end', fill=(230, 230, 230), font=f)
    y = 36
    for r in rows:
        for line in range(2):
            x = 8
            for img, txt in (r[line], r[line + 2]):
                im = Image.fromarray(np.clip(img, 0, 255).astype(np.uint8))
                sheet.paste(im, (x, y + 18))
                d.text((x, y + 2), txt, fill=(200, 220, 200), font=f)
                x += im.width + 8
            y += h + 22
        y += 8
    sheet.save(os.path.join(OUT, 'ws362_window_ends.png'))
    print('ws362_window_ends.png: %dx%d' % sheet.size)


def window_post_sheet():
    """the left pan end built from the user's 4:3 shot (2000x1125, the 4:3 area x 250 .. 1750, yaw -1: the frame's left
    edge on the 4:3 edge): the screen left of it filled from the post's own pixels by the dump's tiles"""
    if not os.path.exists(WSHOT):
        print('no window shot: %s' % WSHOT)
        return
    shot = np.asarray(Image.open(WSHOT).convert('RGB'), np.float32)
    h, sw = shot.shape[:2]
    a43 = int(round(h * 4 / 3))
    x43 = (sw - a43) // 2
    area = shot[:, x43:x43 + a43]
    panels = []
    for name, ar in (('16:9', 16 / 9), ('21:9', 21 / 9), ('32:9', 32 / 9)):
        w = int(round(h * ar))
        d = dump('look', w, h, -1.0)
        t = np.zeros((h, w, 3), np.float32)
        ox = int(np.ceil(d['pic'][0]))  # the shot's frame edge on the first column wholly inside the picture (as the game)
        t[:, ox:ox + a43] = area
        t[:, :ox] = MAGENTA  # the street beyond the frame (must be covered)
        copy = t.copy()
        for tl in d['tiles']:
            dx0, dx1, sx0, sx1, k0, k1 = tl
            if dx0 >= ox:
                continue
            xs_ = np.arange(int(np.ceil(dx0 - 0.5)), int(np.ceil(min(dx1, ox) - 0.5)))
            if not len(xs_):
                continue
            xc = xs_ + 0.5
            f = (xc - dx0) / (dx1 - dx0)
            sx = sx0 + f * (sx1 - sx0)
            kk = k0 + f * (k1 - k0)
            SX, SY = np.meshgrid(sx, np.arange(h) + 0.5)
            t[:, xs_[0]:xs_[-1] + 1] = np.round(bilinear(copy, SX, SY) * kk[None, :, None])
        crop = t[:, :ox + a43 // 2]
        im = Image.fromarray(np.clip(crop, 0, 255).astype(np.uint8))
        im = im.resize((int(im.width * 0.42), int(im.height * 0.42)), Image.LANCZOS)
        panels.append(label(im, '%s, yaw -1: the left half (%d px drawn on)' % (name, d['covL'])))
    W = sum(p.width for p in panels) + 8 * (len(panels) + 1)
    sheet = Image.new('RGB', (W, panels[0].height + 16), (28, 28, 34))
    x = 8
    for p in panels:
        sheet.paste(p, (x, 8))
        x += p.width + 8
    sheet.save(os.path.join(OUT, 'ws362_window_post.png'))
    print('ws362_window_post.png: %dx%d' % sheet.size)


if __name__ == '__main__':
    worst = 0.0
    worst = max(worst, cut_sheet('ws362_cutscene_21x9.png', 2560, 1080, True))
    worst = max(worst, cut_sheet('ws362_cutscene_32x9.png', 3840, 1080, True))
    worst = max(worst, cut_sheet('ws362_cutscene_16x9_nobars.png', 2560, 1440, False))
    window_sheets()
    window_post_sheet()
    print('largest magenta leak into a side: %.1f (0 = none)' % worst)
