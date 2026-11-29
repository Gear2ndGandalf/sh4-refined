r"""v3.63 WS363: mock-up of Wide Sides after this round (USER_FEEDBACK_v362 QA 3 / QA 6, staging\aspect_research\REPORT.md
stage 1 / 4, the user's decision of 2026-11-29: plain black beside every 4:3 picture until it has Wide Art).

From the numbers the code uses: the sides of a whole-canvas picture are views_sim.h VwPillars, ceil(L + 0.5) px (the
black that MenuPillars' BlackSides clears, and the strips MwBatchSides now draws at brightness 0 beside the title /
Options / Button Config grid: menuwide_sim_test checks they meet the picture at 16:9 / 21:9 / 32:9); the 4:3 picture
is the user's own screenshot, unchanged.

Rows: the user's v3.62 shot of the pause's Options at 32:9 (the paused Room 302 scene beside the 4:3 picture: the
batch fault); then v3.63 at 21:9 (3440x1440) and 32:9 (5120x1440) for the pause's Options, the memo reader, the save
list and a cut-scene (CutsceneSides Black). The text in a shot is part of its picture here (in the game it is drawn
over the picture, 4:3 as before).

Usage: py -3.10 tools\ws363_mockup.py [out folder]   (default: the folder above the sandbox)
"""
import os
import sys

import numpy as np
from PIL import Image, ImageDraw, ImageFont

HERE = os.path.dirname(os.path.abspath(__file__))
OUT = sys.argv[1] if len(sys.argv) > 1 else os.path.join(HERE, '..', '..')
STAGING = os.environ.get('SH4R_STAGING', 'staging')  # the author's working notes (not in this repository)
SIZES = [('21:9', 3440, 1440), ('32:9', 5120, 1440)]
WIDTH = 1600


def font(size):
    for f in ('segoeui.ttf', 'arial.ttf'):
        try:
            return ImageFont.truetype(f, size)
        except OSError:
            pass
    return ImageFont.load_default()


def pillars(w, h):
    """views_sim.h VwPillars: ceil((3w - 4h + 3) / 6) on each side"""
    num = 3 * w - 4 * h
    return 0 if num <= 0 else min((num + 3 + 5) // 6, w // 2)


def trim_rows(im):
    a = np.asarray(im, np.float32).mean(axis=(1, 2))
    rows = np.where(a > 3)[0]
    return im.crop((0, int(rows[0]), im.width, int(rows[-1]) + 1))


def middle43(path, trim=False):
    im = Image.open(path).convert('RGB')
    if trim:
        im = trim_rows(im)
    w4 = int(round(im.height * 4 / 3))
    x0 = (im.width - w4) // 2
    return im.crop((x0, 0, x0 + w4, im.height))


def screen(pic, w, h):
    side = pillars(w, h)
    out = Image.new('RGB', (w, h), (0, 0, 0))
    out.paste(pic.resize((w - 2 * side, h), Image.LANCZOS), (side, 0))
    return out, side


def label(im, text):
    d = ImageDraw.Draw(im)
    f = font(18)
    d.rectangle([0, 0, im.width, 28], fill=(18, 18, 22))
    d.text((8, 4), text, fill=(235, 235, 235), font=f)
    return im


def fit(im):
    return im.resize((WIDTH, int(round(im.height * WIDTH / im.width))), Image.LANCZOS)


def main():
    u = os.path.join(STAGING, 'v342_feedback', 'user_screens')
    user = trim_rows(Image.open(os.path.join(STAGING, 'v363_feedback', 'user_options_32x9_2026-11-29.webp')).convert('RGB'))
    pics = [('Options from the pause (the user\'s 32:9 shot, its 4:3 middle)',
             middle43(os.path.join(STAGING, 'v363_feedback', 'user_options_32x9_2026-11-29.webp'), trim=True)),
            ('Memo reader', middle43(os.path.join(u, '6_memo_4x3_bars.webp'))),
            ('Save list', middle43(os.path.join(STAGING, 'v347_feedback', 'user_screens', 'save_bank_v346.webp'))),
            ('Cut-scene, no bars (CutsceneSides Black)',
             middle43(os.path.join(STAGING, 'v361_feedback', 'user_cutscene_correctfov_2026-11-28.jpg'), trim=True))]
    rows = [label(fit(user), 'v3.62 (the user, 2026-11-29): the paused Room 302 scene beside the 4:3 Options picture')]
    for name, pic in pics:
        for tag, w, h in SIZES:
            im, side = screen(pic, w, h)
            rows.append(label(fit(im), 'v3.63 %s  %s %dx%d: black sides %d | %d px (VwPillars)' % (name, tag, w, h, side, side)))
    out = Image.new('RGB', (WIDTH, sum(r.height for r in rows) + 6 * (len(rows) - 1)), (40, 40, 46))
    y = 0
    for r in rows:
        out.paste(r, (0, y))
        y += r.height + 6
    p = os.path.join(OUT, 'ws363_black_sides.png')
    out.save(p)
    print('%s: %d rows' % (p, len(rows)))


if __name__ == '__main__':
    main()
