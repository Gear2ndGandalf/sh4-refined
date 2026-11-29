"""v3.61 FR361: the preview sheet of the round's three frame-rate items, drawn from the numbers the code uses.

    py -3.10 fr361_preview.py [out.png]

A. a cut-scene camera dollying 12 u a stream frame, a cut after frame 210, the pictures at 120 fps: v3.59 held the old
   shot for its last frame (the flat step = the stutter), v3.61 leads it on (cutrate_sim.h CrLeadBlock: cur + (cur - prev) x k)
   and cuts at the same moment.
B. the Typewriter: letters shown against time for three lines, v3.60 (14 a second) and v3.61 (subtype_sim.h SubTypeRate:
   the constants are read from the header): the line's time on screen and its third are marked.
C. the stairs height offset for a foot held 30 u below the tread (0x530C60: off = a x off + g x v a tick): the 30 Hz game,
   v3.60 at 180 (a = 0.9^(1/6) from fps_tail_table.h, g = 0.1) and v3.61 at 180 (g = 1 - a).
No game art: lines on a plain sheet.
"""
import os
import re
import sys

from PIL import Image, ImageDraw

HERE = os.path.dirname(os.path.abspath(__file__))
SRC = os.path.join(HERE, '..', 'src')
OUT = sys.argv[1] if len(sys.argv) > 1 else os.path.join(HERE, '..', '..', 'preview_fr361', 'fr361_sheet.png')


def header_consts(path):
    text = open(path, encoding='utf-8').read()
    return {m.group(1): float(m.group(2)) for m in re.finditer(r'#define (SUBT_\w+) ([\d.]+)f', text)}


SUBT = header_consts(os.path.join(SRC, 'subtype_sim.h'))
TAIL = open(os.path.join(SRC, 'fps_tail_table.h'), encoding='utf-8').read()
RETAIN180 = float(re.search(r'\{ 0x530CA2, .*?\{ [\d.]+f, [\d.]+f, ([\d.]+)f \}', TAIL).group(1))


def sub_type_rate(n, dur):  # subtype_sim.h SubTypeRate
    if n <= 0:
        return SUBT['SUBT_MIN_RATE']
    if not (SUBT['SUBT_DUR_MIN'] <= dur <= SUBT['SUBT_DUR_MAX']):
        dur = max(n / SUBT['SUBT_EST_PACE'], SUBT['SUBT_EST_MIN'])
    r = SUBT['SUBT_SHARE'] * n / dur
    return min(max(r, SUBT['SUBT_MIN_RATE']), SUBT['SUBT_MAX_RATE'])


W, H = 1500, 1000
img = Image.new('RGB', (W, H), (250, 250, 247))
d = ImageDraw.Draw(img)
INK, GREY, OLD, NEW, BASE = (30, 30, 30), (170, 170, 170), (200, 70, 50), (40, 110, 200), (60, 150, 80)


def panel(x0, y0, w, h, title, xr, yr, xlab, ylab):
    d.rectangle([x0, y0, x0 + w, y0 + h], outline=GREY)
    d.text((x0, y0 - 30), title, fill=INK)
    d.text((x0, y0 + h + 8), xlab, fill=INK)
    d.text((x0 - 5, y0 - 14), ylab, fill=INK)

    def tr(x, y):
        return (x0 + (x - xr[0]) / (xr[1] - xr[0]) * w, y0 + h - (y - yr[0]) / (yr[1] - yr[0]) * h)
    return tr


def poly(tr, pts, col, width=2, dots=False):
    p = [tr(x, y) for x, y in pts]
    d.line(p, fill=col, width=width)
    if dots:
        for x, y in p:
            d.ellipse([x - 2, y - 2, x + 2, y + 2], fill=col)


# ---- A: the cut
tr = panel(80, 80, 620, 330, 'A. Cut-scene camera at 120 fps, a cut after stream frame 210 (12 u a frame, then elsewhere)',
           (207, 212), (2470, 2560), 'stream frame (4 pictures each)', 'camera x (u)')
per = 4
for lead, col in ((0, OLD), (1, NEW)):
    pts = []
    for f in range(207, 212):
        for k in range(per):
            t = k / per
            if f < 210:
                x = 12 * f + 12 * t
            elif f == 210:
                x = 12 * f + (12 * t if lead else 0.0)  # v3.61: cur + (lead - cur) x t, lead = cur + (cur - prev)
            else:
                x = 2560  # the new shot (off the top: elsewhere)
            pts.append((f + t, min(x, 2560)))
    poly(tr, pts, col, dots=True)
d.text((100, 120), 'red: v3.59 holds frame 210 for 1/30 s (4 still pictures: the stutter)', fill=OLD)
d.text((100, 138), 'blue: v3.61 the old shot moves on up to the cut; the cut at the same moment', fill=NEW)

# ---- B: the Typewriter
lines = (('42 letters, 3.0 s (scene table)', 42, 3.0), ('30 letters, 9.0 s (voice list)', 30, 9.0), ('60 letters, unknown', 60, 0.0))
tr = panel(800, 80, 620, 330, 'B. Typewriter: letters shown against time (v3.60 red, v3.61 blue)', (0, 4.5), (0, 62), 'seconds', 'letters')
for i, (name, n, dur) in enumerate(lines):
    r = sub_type_rate(n, dur)
    poly(tr, [(0, 0), (n / 14.0, n), (4.5, n)], OLD)
    poly(tr, [(0, 0), (n / r, n), (4.5, n)], NEW)
    if dur:
        x, y = tr(min(dur / 3, 4.5), n)
        d.line([x, y - 8, x, y + 8], fill=INK, width=2)
    x, y = tr(n / r, n)
    d.text((x + 6, y - 16), '%s: %.0f/s, whole %.2f s (was %.2f)' % (name, r, n / r, n / 14.0), fill=INK)
d.text((820, 395), 'black tick: a third of the line\'s time on screen', fill=INK)

# ---- C: the stairs offset
tr = panel(80, 560, 1340, 340, 'C. Stairs: the drawn height offset for a foot held 30 u below the tread (y down: shown as depth)',
           (0, 1.5), (0, 180), 'seconds', 'offset (u)')
for rate, a, g, col in ((30, 0.9, 0.1, BASE), (180, RETAIN180, 0.1, OLD), (180, RETAIN180, 1 - RETAIN180, NEW)):
    off, pts = 0.0, [(0, 0)]
    for i in range(int(1.5 * rate)):
        off = a * off + g * 30.0
        pts.append(((i + 1) / rate, off))
    poly(tr, pts, col, width=3 if col is NEW else 2)
d.text((100, 600), 'green: the 30 Hz game (settles at 30 u)   red: v3.60 at 180 (0.1 kept: 172 u, 5.74 x)   '
                   'blue: v3.61 at 180 (gain 1 - 0.9^(1/6): on the green line)', fill=INK)
os.makedirs(os.path.dirname(os.path.abspath(OUT)), exist_ok=True)
img.save(OUT)
print('wrote', os.path.abspath(OUT), 'SUBT', SUBT, 'retain180', RETAIN180)
