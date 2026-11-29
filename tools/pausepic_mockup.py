r"""v3.62 DS362: the preview sheet of the pause picture's shape (py -3.10: PIL), from the formulas src/pausepic_sim.h uses
(PpicSameShape, PpicFillUV, PpicDecide; mirrored below and checked against the native test's numbers).

The picture is schematic (no game art): a room with a door, a round wall clock (a circle shows any stretch) and a figure,
as the frozen pause picture taken at one shape. Each row: the picture as taken; v3.61 (the game draws it over the whole
new back buffer: stretched); v3.62 (drawn again in its own shape, centred and cropped to fill the screen). Rows: the
user's case 16:9 -> 32:9 (21:21:47), 32:9 -> 16:9, 4:3 -> 21:9, and 16:9 -> 1920x1080 (the same shape: the game's draw).

Usage: py -3.10 tools/pausepic_mockup.py [out folder]   (default: ..\..\mockups beside the sandbox)
"""
import os
import sys

from PIL import Image, ImageDraw

HERE = os.path.dirname(os.path.abspath(__file__))
OUT = sys.argv[1] if len(sys.argv) > 1 else os.path.join(os.path.dirname(os.path.dirname(HERE)), 'mockups')
TOL = 0.005  # PPIC_SHAPE_TOL


def same_shape(w0, h0, w1, h1):  # PpicSameShape
    if w0 <= 0 or h0 <= 0 or w1 <= 0 or h1 <= 0:
        return True
    a, b = w0 * h1, w1 * h0
    return abs(a - b) <= TOL * b


def fill_uv(w, h, pw, ph):  # PpicFillUV (screenfx.inc FxDrawPic)
    a, b = w / h, pw / ph
    u0, v0, u1, v1 = 0.0, 0.0, 1.0, 1.0
    if b > a:
        u0 = 0.5 - 0.5 * a / b
        u1 = 1.0 - u0
    else:
        v0 = 0.5 - 0.5 * b / a
        v1 = 1.0 - v0
    return u0, v0, u1, v1


# the native test's numbers (test/pausepic_test.c)
assert fill_uv(5120, 1440, 2560, 1440) == (0.0, 0.25, 1.0, 0.75)
assert fill_uv(2560, 1440, 5120, 1440) == (0.25, 0.0, 0.75, 1.0)
assert same_shape(2560, 1440, 1920, 1080) and not same_shape(2560, 1440, 5120, 1440)


def scene(w, h):
    """the frozen picture at w x h pixels (scaled down): drawn in its own shape, so the clock is round."""
    im = Image.new('RGB', (w, h), (38, 34, 30))
    d = ImageDraw.Draw(im)
    s = h / 100.0
    d.rectangle([0, int(70 * s), w, h], fill=(60, 50, 42))  # floor
    cx = w / 2
    for k in range(-12, 13):  # floor boards, from the middle
        x = cx + k * 14 * s
        d.line([(x, 70 * s), (cx + k * 30 * s, h)], fill=(48, 40, 34), width=1)
    d.rectangle([cx - 9 * s, 22 * s, cx + 9 * s, 70 * s], fill=(80, 58, 40), outline=(20, 16, 12))  # the door
    d.ellipse([cx + 16 * s, 18 * s, cx + 30 * s, 32 * s], fill=(200, 196, 180), outline=(30, 30, 30), width=2)  # the clock
    d.line([(cx + 23 * s, 25 * s), (cx + 23 * s, 20 * s)], fill=(20, 20, 20), width=2)
    d.line([(cx + 23 * s, 25 * s), (cx + 27 * s, 25 * s)], fill=(20, 20, 20), width=2)
    d.ellipse([cx - 26 * s, 44 * s, cx - 20 * s, 50 * s], fill=(170, 150, 130))  # the figure's head
    d.rectangle([cx - 27 * s, 50 * s, cx - 19 * s, 78 * s], fill=(90, 80, 100))
    for edge in range(0, w, max(1, int(w / 8))):  # the picture's own width marks (where its edges are)
        d.line([(edge, 0), (edge, 4 * s)], fill=(120, 120, 120))
    return im


def shown(pic, w, h, mode):
    """the picture shown in a w x h back buffer: 'stock' = over the whole of it (0x55A8C0), 'fill' = v3.62."""
    if mode == 'stock' or same_shape(pic.width, pic.height, w, h):
        return pic.resize((w, h), Image.BILINEAR)
    u0, v0, u1, v1 = fill_uv(w, h, pic.width, pic.height)
    box = (int(round(u0 * pic.width)), int(round(v0 * pic.height)), int(round(u1 * pic.width)), int(round(v1 * pic.height)))
    return pic.crop(box).resize((w, h), Image.BILINEAR)


def main():
    os.makedirs(OUT, exist_ok=True)
    H = 90  # every panel this tall; widths by shape
    cases = [((16, 9), (32, 9), "16:9 picture, then 32:9 (the user's 21:21:47)"), ((32, 9), (16, 9), '32:9 picture, then 16:9'),
             ((4, 3), (21, 9), '4:3 picture, then 21:9 (2560x1080 class)'), ((16, 9), (16, 9), '16:9 picture, 16:9 at another size')]
    rows = []
    for (pa, pb), (sa, sb), title in cases:
        pic = scene(int(H * 4 * pa / pb), H * 4)
        sw, sh = int(H * sa / sb), H
        a = pic.resize((int(H * pa / pb), H), Image.BILINEAR)
        b = shown(pic, sw, sh, 'stock')
        c = shown(pic, sw, sh, 'fill')
        rows.append((title, a, b, c, same_shape(pic.width, pic.height, sw, sh)))
    colw = [max(r[1].width for r in rows), max(r[2].width for r in rows), max(r[3].width for r in rows)]
    pad, top = 14, 22
    W = pad + sum(colw) + 3 * pad
    Ht = top + len(rows) * (H + 30) + pad
    sheet = Image.new('RGB', (W, Ht), (16, 16, 18))
    d = ImageDraw.Draw(sheet)
    heads = ['the picture as taken', 'v3.61: the game stretches it', 'v3.62: its own shape, filling']
    x = pad
    for k in range(3):
        d.text((x, 6), heads[k], fill=(220, 220, 220))
        x += colw[k] + pad
    y = top
    for title, a, b, c, same in rows:
        d.text((pad, y), title + ('  (same shape: the game\'s own draw, nothing changes)' if same else ''), fill=(200, 190, 140))
        x = pad
        for k, im in enumerate((a, b, c)):
            sheet.paste(im, (x, y + 12))
            x += colw[k] + pad
        y += H + 30
    p = os.path.join(OUT, 'ds362_pause_picture.png')
    sheet.save(p)
    print('wrote', p)


if __name__ == '__main__':
    main()
