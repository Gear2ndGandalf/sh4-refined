r"""v3.62 MN362: mock-ups of the wide menus (Improvement 6), from the numbers the code uses.

Reads MW_BAND_PERMILLE, MW_K_IN, MW_K_OUT, MW_OVERLAP_PX and MW_PAST_PX from src\menuwide_sim.h and draws each screen at
16:9 / 21:9 / 32:9 the way menuwide.inc does: the 4:3 picture in the middle (Menus43), each side an ambient edge = the
picture's outer band (MW_BAND_PERMILLE of its width) mirrored at its edge, stretched over the side, darkened linearly from
MW_K_IN / 256 beside the picture to MW_K_OUT / 256 at the screen edge (Gouraud vertex colours). "Today" columns show
v3.61: black sides, the title / Options backdrop stretched S = (w / h) / (4 / 3) times.

Pictures: the user's own screenshots (staging\v342_feedback\user_screens, v347, v360), their 4:3 middle; where there is
none, a schematic picture (marked). The text in a real screenshot is part of the picture here; in the game the band is
sampled from the picture's texture alone (no text) and the text stays 4:3.

Run: py -3.10 tools\mw362_mockup.py <outdir>   (needs numpy + PIL, as tools\aura_preview.py)
"""
import os
import re
import sys

import numpy as np
from PIL import Image, ImageDraw, ImageFont

HERE = os.path.dirname(os.path.abspath(__file__))
SRC = os.path.join(HERE, '..', 'src', 'menuwide_sim.h')
STAGING = os.environ.get('SH4R_STAGING', 'staging')  # the author's staging folder with the screenshots (not in this repository)


def consts():
    s = open(SRC, encoding='ascii').read()
    out = {}
    for k in ('MW_BAND_PERMILLE', 'MW_K_IN', 'MW_K_OUT', 'MW_OVERLAP_PX', 'MW_PAST_PX'):
        m = re.search(r'#define %s ([0-9.]+)f?' % k, s)
        out[k] = float(m.group(1))
    return out


C = consts()


def ambient(pic, out_w, black=False):
    """pic: H x W4 x 3 float (the 4:3 picture); returns H x out_w x 3, the picture centred, the sides as menuwide.inc"""
    h, w4, _ = pic.shape
    out = np.zeros((h, out_w, 3), np.float32)
    left = (out_w - w4) / 2.0
    x0p = int(round(left))
    if not black and left >= 0.5:
        band = max(2.0, w4 * C['MW_BAND_PERMILLE'] / 1000.0)
        band = min(band, w4 / 2.0)
        kin, kout = C['MW_K_IN'] / 256.0, C['MW_K_OUT'] / 256.0
        sx0, sx1 = -C['MW_PAST_PX'], left + C['MW_OVERLAP_PX']  # the left strip's span (pixels)
        xs = np.arange(0, int(np.ceil(left)) + 1)
        t = (xs + 0.5 - sx0) / (sx1 - sx0)  # 0 at the screen edge, 1 beside the picture
        for side in (0, 1):
            u = (band + 0.5) + (0.5 - (band + 0.5)) * t  # mirrored: band .. edge texel (pixels of the picture)
            if side == 1:
                u = (w4 - 0.5) - (u - 0.5)  # the right side's band, mirrored the same way
            ui = np.clip(u - 0.5, 0, w4 - 1)
            i0 = np.floor(ui).astype(int)
            i1 = np.minimum(i0 + 1, w4 - 1)
            f = (ui - i0)[None, :, None]
            col = pic[:, i0, :] * (1 - f) + pic[:, i1, :] * f
            k = (kout + (kin - kout) * t)[None, :, None]
            col = col * k
            if side == 0:
                n = min(len(xs), out_w)
                out[:, :n, :] = col[:, :n, :]
            else:
                xr = out_w - 1 - xs  # mirrored positions on the right
                ok = xr >= 0
                out[:, xr[ok], :] = col[:, ok, :]
    out[:, x0p:x0p + w4, :] = pic[:, :min(w4, out_w - x0p), :]
    return out


def stretched(pic, out_w):
    im = Image.fromarray(np.uint8(np.clip(pic, 0, 255)))
    return np.asarray(im.resize((out_w, pic.shape[0]), Image.BILINEAR), np.float32)


def middle43(path, h):
    im = Image.open(path).convert('RGB')
    w, hh = im.size
    w4 = int(round(hh * 4 / 3))
    x0 = (w - w4) // 2
    im = im.crop((x0, 0, x0 + w4, hh)).resize((int(round(h * 4 / 3)), h), Image.LANCZOS)
    return np.asarray(im, np.float32)


def unstretch(path, h):
    """a 16:9 shot whose picture was stretched full width: squeezed back to 4:3 (its text squeezes too)"""
    im = Image.open(path).convert('RGB').resize((int(round(h * 4 / 3)), h), Image.LANCZOS)
    return np.asarray(im, np.float32)


def schematic(h, kind, seed):
    """a stand-in 4:3 picture (no user shot of this screen): dark paper / board with a frame and a label"""
    rng = np.random.default_rng(seed)
    w = int(round(h * 4 / 3))
    yy, xx = np.mgrid[0:h, 0:w]
    base = {'gameover': (40, 6, 6), 'map': (70, 64, 52), 'itembox': (46, 40, 34), 'title': (24, 24, 28),
            'peep': (0, 0, 0)}[kind]
    noise = rng.normal(0, 1, (h // 8 + 2, w // 8 + 2)).astype(np.float32)
    noise = np.asarray(Image.fromarray(noise).resize((w, h), Image.BICUBIC))
    vig = 1.0 - 0.55 * (((xx - w / 2) / (w / 2)) ** 2 + ((yy - h / 2) / (h / 2)) ** 2)
    img = np.stack([np.clip(base[c] * (1 + 0.25 * noise) * vig, 0, 255) for c in range(3)], -1).astype(np.float32)
    im = Image.fromarray(np.uint8(img))
    d = ImageDraw.Draw(im)
    if kind == 'map':
        for i in range(9):
            x = int(w * (0.15 + 0.08 * i))
            d.rectangle([x, int(h * 0.2), x + int(w * 0.06), int(h * (0.3 + 0.05 * (i % 4)))], outline=(150, 140, 110))
        d.line([int(w * 0.1), int(h * 0.75), int(w * 0.9), int(h * 0.75)], fill=(160, 150, 120), width=2)
    if kind == 'itembox':
        d.rectangle([int(w * 0.08), int(h * 0.1), int(w * 0.92), int(h * 0.9)], outline=(120, 100, 80), width=3)
    if kind == 'title':
        d.ellipse([int(w * 0.3), int(h * 0.25), int(w * 0.7), int(h * 0.75)], outline=(90, 90, 100), width=2)
    if kind == 'peep':
        d.ellipse([int(w * 0.22), int(h * 0.06), int(w * 0.78), int(h * 0.94)], fill=(70, 66, 60))
    label = {'gameover': 'GAME OVER (schematic)', 'map': 'map (schematic)', 'itembox': 'item box (schematic)',
             'title': 'title picture (schematic)', 'peep': 'peephole (schematic)'}[kind]
    d.text((int(w * 0.5) - 4 * len(label), int(h * 0.48)), label, fill=(200, 190, 180))
    return np.asarray(im, np.float32)


ASPECTS = [('16:9', 16 / 9), ('21:9', 64 / 27), ('32:9', 32 / 9)]


def screens(h):
    u = os.path.join(STAGING, 'v342_feedback', 'user_screens')
    return [
        ('Memo / letter / Scrap Book (user 16:9 shot)', middle43(os.path.join(u, '6_memo_4x3_bars.webp'), h), 'pillars'),
        ('Save / Load list (user 16:9 shot)', middle43(os.path.join(STAGING, 'v347_feedback', 'user_screens', 'save_bank_v346.webp'), h),
         'pillars'),
        ('Options / Button Config backdrop (user 16:9 shot, squeezed back)', unstretch(os.path.join(u, '5_options_16x9.webp'), h),
         'stretch'),
        ('Title screen backdrop', schematic(h, 'title', 1), 'stretch'),
        ('Game Over / results / opening pictures', schematic(h, 'gameover', 2), 'pillars'),
        ('Map (at rest; zoomed past the edges: no strip)', schematic(h, 'map', 3), 'pillars'),
        ('Item box / puzzle close-ups', schematic(h, 'itembox', 4), 'pillars'),
        ('Peepholes / door scope (unchanged: the mask)', schematic(h, 'peep', 5), 'keep'),
    ]


def label_font(size):
    for f in ('arial.ttf', 'segoeui.ttf'):
        try:
            return ImageFont.truetype(f, size)
        except OSError:
            pass
    return ImageFont.load_default()


def sheet(outdir, h=150):
    rows = screens(h)
    cols = [('32:9 today (v3.61)', 32 / 9, 'today')] + [('%s v3.62' % n, a, 'new') for n, a in ASPECTS]
    gap, head, lab = 12, 46, 22
    widths = [int(round(h * a)) for _, a, _ in cols]
    W = sum(widths) + gap * (len(cols) + 1)
    H = head + len(rows) * (h + lab + gap) + gap
    canvas = Image.new('RGB', (W, H), (28, 28, 30))
    d = ImageDraw.Draw(canvas)
    f1, f2 = label_font(16), label_font(13)
    d.text((gap, 8), 'SH4 Refined v3.62 MN362: wide menus. Ambient sides = the picture\'s edge band (%d %%), mirrored, darkened '
           '%.2f -> %.2f; text and HUD stay 4:3. Numbers from src\\menuwide_sim.h.' % (
               C['MW_BAND_PERMILLE'] / 10, C['MW_K_IN'] / 256, C['MW_K_OUT'] / 256), fill=(230, 230, 230), font=f1)
    x = gap
    for (name, _, _), w in zip(cols, widths):
        d.text((x, 28), name, fill=(200, 200, 160), font=f2)
        x += w + gap
    y = head
    for name, pic, kind in rows:
        d.text((gap, y), name, fill=(220, 220, 220), font=f2)
        y += lab
        x = gap
        for (cname, a, when), w in zip(cols, widths):
            if kind == 'keep':
                img = ambient(pic, w, black=True)
            elif when == 'today':
                img = stretched(pic, w) if kind == 'stretch' else ambient(pic, w, black=True)
            else:
                img = ambient(pic, w)
            canvas.paste(Image.fromarray(np.uint8(np.clip(img, 0, 255))), (x, y))
            x += w + gap
        y += h + gap
    p = os.path.join(outdir, 'mw362_menus.png')
    canvas.save(p)
    return p


def detail(outdir, h=405):
    """the memo and the save list at 32:9, large: today (black) above, v3.62 below"""
    u = os.path.join(STAGING, 'v342_feedback', 'user_screens')
    out = []
    for tag, pic in (('memo', middle43(os.path.join(u, '6_memo_4x3_bars.webp'), h)),
                     ('save', middle43(os.path.join(STAGING, 'v347_feedback', 'user_screens', 'save_bank_v346.webp'), h)),
                     ('options', unstretch(os.path.join(u, '5_options_16x9.webp'), h))):
        w = int(round(h * 32 / 9))
        top = stretched(pic, w) if tag == 'options' else ambient(pic, w, black=True)
        img = np.concatenate([top, np.full((8, w, 3), 60, np.float32), ambient(pic, w)], 0)
        p = os.path.join(outdir, 'mw362_%s_32x9.png' % tag)
        Image.fromarray(np.uint8(np.clip(img, 0, 255))).save(p)
        out.append(p)
    return out


if __name__ == '__main__':
    od = sys.argv[1] if len(sys.argv) > 1 else '.'
    os.makedirs(od, exist_ok=True)
    print(sheet(od))
    for p in detail(od):
        print(p)
