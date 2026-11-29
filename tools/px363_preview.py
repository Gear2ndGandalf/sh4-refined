"""v3.63.1 PX363: the preview sheet of the picture-edge fix (the light bottom row of the Options backdrop).

Simulates the last screen rows of the Options page at 32:9 5120x1440 (the 4:3 backdrop 1920 px wide in the middle, the
black strips beside it drawn from the same batch at brightness 0), as the flush draws them: bilinear, CLAMP, the 2D
canvas half a pixel up (v3.42), the texture a42d8d319a17db0b (512 x 512; rows 448 .. 511 white, alpha 0), with the
bottom edge's v at 448 (v3.63.0) and at 447.5 (v3.63.1, pxedge_sim.h PX_INSET), then GOG's wrapper's 2:1 fit to the
2560x1440 monitor (5120x1440 -> 2560x720). Beside it, the same rows of the user's screenshot.

Usage: py -3 tools/px363_preview.py <out.png>   (needs Pillow; reads the texture from SH4HDTextures' extract and the
user's screenshot from staging/v363_feedback; writes nothing else)
"""
import os
import sys

from PIL import Image, ImageDraw

HERE = os.path.dirname(os.path.abspath(__file__))
TEX = os.environ.get('SH4_EXTRACT_PNG', 'extract_png')  # the HD texture pack's extracted PNGs (not in this repository)
SHOT = os.path.join(HERE, '..', '..', '..', 'user_options_32x9_wideart_line_2026-11-29.webp')

W, H = 5120, 1440            # the game size (back buffer)
PIC_W = H * 4 // 3           # the 4:3 picture: 1920 px
PIC_X0 = (W - PIC_W) // 2    # 1600
T_ROWS = 448.0               # the picture's texel rows
SHIFT = 0.5                  # v3.42: the canvas half a pixel up
INSET = 0.5                  # pxedge_sim.h PX_INSET
UNDER = 40                   # what lies under the black strips (a guess: the title's own picture)
ROWS = 8                     # back-buffer rows shown


def load_tex():
    rgb = Image.open(os.path.join(TEX, 'a42d8d319a17db0b.png')).convert('RGB')
    a = Image.open(os.path.join(TEX, 'a42d8d319a17db0b.alpha.png')).convert('L')
    return rgb.load(), a.load()


def sample(rgb, al, u, v):
    """bilinear, CLAMP, texel j centred on j + 0.5, unpremultiplied (Direct3D 9)"""
    def clamp(i):
        return 0 if i < 0 else 511 if i > 511 else i
    x = u - 0.5
    y = v - 0.5
    x0 = int(x // 1)
    y0 = int(y // 1)
    fx = x - x0
    fy = y - y0
    out = [0.0, 0.0, 0.0, 0.0]
    for dy, wy in ((0, 1 - fy), (1, fy)):
        for dx, wx in ((0, 1 - fx), (1, fx)):
            w = wx * wy
            if w <= 0:
                continue
            p = rgb[clamp(x0 + dx), clamp(y0 + dy)]
            q = al[clamp(x0 + dx), clamp(y0 + dy)]
            out[0] += p[0] * w
            out[1] += p[1] * w
            out[2] += p[2] * w
            out[3] += q / 255.0 * w
    return out


def frame_rows(rgb, al, inset):
    """the last ROWS back-buffer rows, every column (list of rows of (r, g, b))"""
    y0, y1 = -SHIFT, H - SHIFT
    rows = []
    for y in range(H - ROWS, H):
        v = (y - y0) / (y1 - y0) * (T_ROWS - inset)
        row = []
        for x in range(W):
            if PIC_X0 <= x < PIC_X0 + PIC_W:
                u = (x - PIC_X0 + 0.5) / PIC_W * 512.0
                c = sample(rgb, al, u, v)
                a = c[3]
                row.append(tuple(c[k] * a for k in range(3)))  # over the title's black
            else:
                c = sample(rgb, al, 2.0, v)                     # a strip: colour 0, the edge band's alpha
                a = c[3]
                row.append(tuple(UNDER * (1 - a) for _ in range(3)))
        rows.append(row)
    return rows


def fit_half(rows):
    """GOG's wrapper, 5120x1440 -> 2560x720: each output pixel the mean of a 2 x 2 block"""
    out = []
    for r in range(0, len(rows), 2):
        a, b = rows[r], rows[r + 1]
        out.append([tuple((a[2 * i][k] + a[2 * i + 1][k] + b[2 * i][k] + b[2 * i + 1][k]) / 4 for k in range(3))
                    for i in range(len(a) // 2)])
    return out


def strip_image(rows, zoom):
    h = len(rows)
    w = len(rows[0])
    im = Image.new('RGB', (w, h))
    px = im.load()
    for y in range(h):
        for x in range(w):
            px[x, y] = tuple(int(min(255, max(0, round(c)))) for c in rows[y][x])
    return im.resize((w, h * zoom), Image.NEAREST)


def main():
    out = sys.argv[1] if len(sys.argv) > 1 else os.path.join(HERE, '..', 'px363_preview.png')
    rgb, al = load_tex()
    zoom = 16
    before = strip_image(fit_half(frame_rows(rgb, al, 0.0)), zoom)
    after = strip_image(fit_half(frame_rows(rgb, al, INSET)), zoom)
    shot = None
    if os.path.exists(SHOT):
        s = Image.open(SHOT).convert('RGB')     # 2000 x 1125 of the 2560 x 1440 desktop
        s = s.crop((0, 839, 2000, 845)).resize((2560, 6 * zoom), Image.NEAREST)
        shot = s
    pad = 34
    sheet_h = pad + before.height + pad + after.height + (pad + shot.height if shot else 0) + 8
    sheet = Image.new('RGB', (2560, sheet_h), (40, 40, 48))
    d = ImageDraw.Draw(sheet)
    y = 8
    if shot:
        d.text((8, y), "the user's screenshot (v3.63.0, 32:9 on 2560x1440), rows 839..844 of 1125, x16", fill=(230, 230, 230))
        sheet.paste(shot, (0, y + 18))
        y += 18 + shot.height + 8
    d.text((8, y), 'simulated v3.63.0: the last 4 monitor rows (bottom edge v 448 of 512: 0.344 of the white, alpha-0 row 448)',
           fill=(230, 230, 230))
    sheet.paste(before, (0, y + 18))
    y += 18 + before.height + 8
    d.text((8, y), 'simulated v3.63.1: the bottom edge half a texel in (v 447.5): the last row samples the picture only',
           fill=(230, 230, 230))
    sheet.paste(after, (0, y + 18))
    sheet = sheet.crop((0, 0, 2560, y + 18 + after.height + 8))
    sheet.save(out)
    lb = [round(sum(c[0] for c in r[800:1800]) / 1000.0, 1) for r in fit_half(frame_rows(rgb, al, 0.0))]
    la = [round(sum(c[0] for c in r[800:1800]) / 1000.0, 1) for r in fit_half(frame_rows(rgb, al, INSET))]
    print('panel rows (monitor), v3.63.0:', lb)
    print('panel rows (monitor), v3.63.1:', la)
    print('wrote', os.path.abspath(out))


if __name__ == '__main__':
    main()
