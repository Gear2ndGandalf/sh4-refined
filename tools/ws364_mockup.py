r"""v3.64 WS364: mock-up of the Options page slide beside black Wide Sides (USER_FEEDBACK_v3633 issue 1).

Schematic only (no game art): the 4:3 backdrop is a plain grey box, the page's rows are light bars. From the numbers the
code uses:
- the slide: decomp OptionsPageSlide 0x526210: the page drawn at x = 512 (1 - n / 10) * -dir (canvas units), its rows'
  faint copies at +-512 dir n / 10 (OptionsDrawRowText, alpha 0x30 of 0x80); rows from x + 0x8C;
- the interface set: canvas 0 .. 512 lands on the 4:3 box, clip x = (x - 256) / 256 / S + dx, dx = -1 / w (VwAlignNdc);
- the black strips: everything of the screen outside the 4:3 box (MwBatchSides at brightness 0);
- v3.64: wideart_sim.h WartClipPlanes (the 4:3 box plus half a pixel), now also in a frame with black strips.
Left column: v3.63.3 with Wide Sides = Black (the rows show over the strips: the user's report). Right column: v3.64.

Usage: py -3.10 tools\ws364_mockup.py [out png]   (default: ws364_slide_mockup.png in the folder above the sandbox)
"""
import os
import sys

from PIL import Image, ImageDraw

SHAPES = [("16:9", 2560, 1440), ("21:9", 3440, 1440), ("32:9", 5120, 1440)]
ROW_H = 150           # the picture's height in the sheet (px)
MARGIN_PX = 0.5       # wideart_sim.h WART_CLIP_MARGIN_PX
STEP, DIR = 4, 1      # slide frame n = 4 of 10, the new page coming in from the left


def clip_box(w, s):
    """The kept clip-x range of WartClipPlanes, in screen pixels (0 .. w)."""
    dx = -1.0 / w
    m = 2.0 * MARGIN_PX / w
    xl, xr = -1.0 / s + dx - m, 1.0 / s + dx + m
    return (xl + 1.0) * w / 2.0, (xr + 1.0) * w / 2.0


def canvas_to_px(x, w, s):
    ndc = (x - 256.0) / 256.0 / s - 1.0 / w
    return (ndc + 1.0) * w / 2.0


def bars(step, direction):
    """(x0, x1, y0, y1, alpha) in canvas units of the sliding page: title, rows, and the faint copies."""
    t = step / 10.0
    sx = int(512 * (1.0 - t) * -direction)
    g = int(512 * direction * t)
    out = [(sx + 0x8C, sx + 0x8C + 150, 0x24, 0x24 + 18, 1.0)]  # the page title
    for i in range(9):
        y = 80 + 34 * i
        for off, a in ((0, 1.0), (-g, 0.375), (g, 0.375)):  # the row, its faint copies (0x30 / 0x80)
            out.append((sx + 0x8C + off, sx + 0x8C + off + 120, y, y + 14, a))
            out.append((sx + 0x8C + off + 190, sx + 0x8C + off + 290, y, y + 14, a))
    return out


def render(w, h, clipped):
    scale = ROW_H / float(h)
    W, H = int(round(w * scale)), ROW_H
    s = (w / float(h)) * 0.75
    img = Image.new("RGB", (W, H), (0, 0, 0))
    d = ImageDraw.Draw(img)
    bx0, bx1 = canvas_to_px(0.0, w, s), canvas_to_px(512.0, w, s)
    d.rectangle([bx0 * scale, 0, bx1 * scale - 1, H - 1], fill=(70, 74, 80))  # the 4:3 backdrop (placeholder)
    cl, cr = clip_box(w, s)
    for x0, x1, y0, y1, a in bars(STEP, DIR):
        p0, p1 = canvas_to_px(x0, w, s), canvas_to_px(x1, w, s)
        if clipped:
            p0, p1 = max(p0, cl), min(p1, cr)
            if p1 <= p0:
                continue
        p0, p1 = max(p0, 0.0), min(p1, float(w))
        if p1 <= p0:
            continue
        c = int(round(70 + (225 - 70) * a))
        d.rectangle([p0 * scale, y0 / 448.0 * H, p1 * scale - 1, y1 / 448.0 * H], fill=(c, c, c - 10))
    return img


def main():
    here = os.path.dirname(os.path.abspath(__file__))
    out = sys.argv[1] if len(sys.argv) > 1 else os.path.join(here, "..", "..", "ws364_slide_mockup.png")
    tiles = [(name, render(w, h, False), render(w, h, True)) for name, w, h in SHAPES]
    gap, label = 12, 22
    colw = max(t[1].size[0] for t in tiles)
    sheet = Image.new("RGB", (2 * colw + 3 * gap, label + len(tiles) * (ROW_H + label + gap) + gap), (32, 32, 36))
    d = ImageDraw.Draw(sheet)
    d.text((gap, 4), "v3.63.3, Wide Sides = Black (slide frame %d/10)" % STEP, fill=(230, 230, 230))
    d.text((2 * gap + colw, 4), "v3.64 WS364: the 4:3 clip beside black sides", fill=(230, 230, 230))
    y = label
    for name, a, b in tiles:
        d.text((gap, y + 2), name, fill=(200, 200, 200))
        d.text((2 * gap + colw, y + 2), name, fill=(200, 200, 200))
        y += label - 6
        sheet.paste(a, (gap, y))
        sheet.paste(b, (2 * gap + colw, y))
        y += ROW_H + gap + 6
    sheet.save(out)
    print("wrote", os.path.normpath(out))


if __name__ == "__main__":
    main()
