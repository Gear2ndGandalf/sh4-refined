"""v3.61 WS361: preview sheets of the widescreen rules (py -3.10: PIL), from the numbers src/ws_sim.h uses.

Sheet 1 (ws361_cutscenes.png): a schematic cut-scene (no game art) at 16:10, 16:9, 21:9, 32:9: vanilla (the 4:3 frame with
the game's bars, pillarboxed as a 4:3 game shows on that screen), v3.60's look (Wide + Bars: Hor+, the bars) and v3.61's
Vanilla Frame (the vanilla bar-to-bar picture, as large as the screen allows: zoom, lens shift, black sides when wider; no
bars), with what Vanilla Frame shaves of the vanilla picture in red (none) and a scene without bars at 16:9. The figure
at the left ("J") stands where the user's screenshot has Jasper: beside the 4:3 frame.
Sheet 2 (ws361_window.png): Room 302's window look-out: v3.41 (4:3 with black sides), v3.40 / stock pan at +1 (the street
beyond the frame) and v3.61 (full width, the pan held to +-L) at -L, 0, +L.

Usage: py -3.10 tools/ws361_preview.py [out folder]   (default: the folder above the sandbox)
"""
import math
import os
import re
import sys

from PIL import Image, ImageDraw, ImageFont

HERE = os.path.dirname(os.path.abspath(__file__))
SIM = os.path.join(HERE, '..', 'src', 'ws_sim.h')
OUT = sys.argv[1] if len(sys.argv) > 1 else os.path.join(HERE, '..', '..')


def sim_consts():
    """the look-out constants as ws_sim.h defines them"""
    txt = open(SIM).read()
    c = {}
    for k in ('WS_PIC_W', 'WS_PIC_X0', 'WS_PIC_PAN', 'WS_MARGIN_PX'):
        m = re.search(r'#define %s \(?(-?[0-9.]+)f\)?' % k, txt)
        c[k] = float(m.group(1))
    return c


def sim_bars():
    """WS_BAR_TOP / WS_BAR_BOT / WS_CANVAS_H as ws_sim.h defines them (CinemaBarsInit 0x4F4FB0)"""
    txt = open(SIM).read()
    return [int(re.search(r'#define %s (0x[0-9A-Fa-f]+|\d+)' % k, txt).group(1), 0) for k in ('WS_BAR_TOP', 'WS_BAR_BOT', 'WS_CANVAS_H')]


C = sim_consts()
BAR_TOP, BAR_BOT, CANVAS_H = sim_bars()
ASPECT0 = 0.78125                                    # the stock camera aspect (Refined: x G)
SHAPES = [('4:3', 1024, 768), ('16:10', 1920, 1200), ('16:9', 2560, 1440), ('21:9', 2560, 1080), ('32:9', 3840, 1080)]


def shape_g(w, h):  # WsShape
    return (4.0 / 3.0) * h / w


def cut_frame(g, f, c):
    """WsCutFrame for Vanilla Frame (crop on): zoom, shift, pillar fraction; f / c as WsVanillaPicture"""
    z = g / f if f > 0 and g / f < 1.0 else 1.0
    h = g / z
    lim = max(0.0, 1.0 - h)
    c = max(-lim, min(lim, c))
    s = -c / h
    return z, s, (0.5 * (1.0 - z) if z < 0.9995 else 0.0)


def pillar_px(w, pillar):  # WsPillarPx
    return 0 if pillar <= 0 else min(w // 2, math.ceil(pillar * w))


VAN_F = (CANVAS_H - BAR_TOP - BAR_BOT) / CANVAS_H
VAN_C = (BAR_TOP - BAR_BOT) / CANVAS_H


def look_limit(S, w):  # WsLookYawLimit
    if S <= 1.001 or w <= 0:
        return 1.0
    m = C['WS_MARGIN_PX'] * 512.0 * S / w
    l = (-C['WS_PIC_X0'] + 256.0 - 256.0 * S - m) / C['WS_PIC_PAN']
    r = (C['WS_PIC_X0'] + C['WS_PIC_W'] - 256.0 - 256.0 * S - m) / C['WS_PIC_PAN']
    return max(0.0, min(1.0, min(l, r)))


def font(sz):
    for f in ('segoeui.ttf', 'arial.ttf'):
        try:
            return ImageFont.truetype(f, sz)
        except OSError:
            pass
    return ImageFont.load_default()


F_T, F_S = font(18), font(13)


# ---------------------------------------------------------------- the schematic scene (world in tan units, x right, y up)
def scene_px(x, y):
    """colour of the world at (x, y): a brick wall, a lamp, a door, the ground, the subject, J beside the 4:3 frame"""
    # the subject (a head and shoulders, the frame's centre)
    if (x - 0.08) ** 2 + (y - 0.18) ** 2 < 0.22 ** 2:
        return (196, 160, 128)
    if abs(x - 0.08) < 0.42 and y < -0.12 and y > -0.95 and (abs(x - 0.08) < 0.42 - (y + 0.12) * -0.05):
        return (70, 80, 120) if int((y + 2) * 12) % 2 else (200, 200, 205)
    # J: beside the 4:3 frame (x -1.25: in the user's shot at 16:9, out of the 4:3 frame)
    if (x + 1.25) ** 2 + (y - 0.30) ** 2 < 0.09 ** 2:
        return (200, 170, 140)
    if abs(x + 1.25) < 0.11 and -0.75 < y < 0.21:
        return (60, 70, 90)
    # the lamp (inside the 4:3 frame) and a door
    if (x + 0.75) ** 2 + (y - 0.45) ** 2 < 0.05 ** 2:
        return (240, 220, 140)
    if -0.95 < x < -0.55 and -0.6 < y < 0.15:
        return (60, 45, 35)
    # the ground and the wall's bricks; a sky band at the top
    if y < -0.6:
        return (55, 52, 48)
    if y > 0.68:
        return (40, 46, 60)
    bx = int(math.floor(x * 12 + (0.5 if int(math.floor(y * 24)) % 2 else 0)))
    by = int(math.floor(y * 24))
    edge = (x * 12 + (0.5 if by % 2 else 0)) % 1 < 0.06 or (y * 24) % 1 < 0.08
    base = 92 + ((bx * 7 + by * 13) % 5) * 6
    return (base - 30, base - 38, base - 40) if edge else (base, base - 18, base - 24)


def render_cut(w, h, half_x, half_y, bars, cy=0.0):
    """a w x h picture of the scene: the screen spans [-half_x, half_x] x [cy - half_y, cy + half_y] (tan units, y up);
    bars = the game's bars"""
    im = Image.new('RGB', (w, h))
    px = im.load()
    for j in range(h):
        y = cy + half_y * (1 - 2 * (j + 0.5) / h)
        for i in range(w):
            x = half_x * (2 * (i + 0.5) / w - 1)
            px[i, j] = scene_px(x, y)
    if bars:
        d = ImageDraw.Draw(im)
        d.rectangle([0, 0, w, round(h * BAR_TOP / CANVAS_H)], fill=(0, 0, 0))
        d.rectangle([0, h - round(h * BAR_BOT / CANVAS_H), w, h], fill=(0, 0, 0))
    return im


def sheet_cut():
    """vanilla (4:3 + bars, pillarboxed), v3.60 (Hor+ + bars), v3.61 Vanilla Frame, per wide shape; red = shaved"""
    PH, GAP, LEFT = 140, 12, 110
    rows = []
    for name, w, h in SHAPES[1:] + [('16:9 no bars', 2560, 1440)]:
        g = shape_g(w, h)
        pw = round(PH * w / h)
        barred = name != '16:9 no bars'
        # vanilla on this screen: the 4:3 frame, its bars, black beside it
        van = Image.new('RGB', (pw, PH))
        v43 = render_cut(round(PH * 4 / 3), PH, 1.0, ASPECT0, barred)
        van.paste(v43, ((pw - v43.width) // 2, 0))
        old = render_cut(pw, PH, 1.0 / g, ASPECT0, barred)                    # v3.60: Hor+, bars
        f, c = (VAN_F, VAN_C) if barred else (1.0, 0.0)
        z, sft, pil = cut_frame(g, f, c)
        hh = g / z                                                             # the 4:3 heights the screen shows
        cy = sft * hh                                                          # the window's centre in 4:3 NDC (y down)
        new = render_cut(pw, PH, 1.0 / z, ASPECT0 * hh, False, -cy * ASPECT0)
        d = ImageDraw.Draw(new)
        pp = pillar_px(pw, pil)
        if pp:
            d.rectangle([0, 0, pp - 1, PH], fill=(0, 0, 0))
            d.rectangle([pw - pp, 0, pw, PH], fill=(0, 0, 0))
        # what the new frame shaves of the vanilla picture (4:3 NDC rows): red bands at the edge where it is cut
        y0, y1 = -hh - sft * hh, hh - sft * hh                                 # the rows on screen
        vt, vb = (-1 + 2 * BAR_TOP / CANVAS_H, 1 - 2 * BAR_BOT / CANVAS_H) if barred else (-1.0, 1.0)
        shaved = max(0.0, y0 - vt) + max(0.0, vb - y1)
        if y0 > vt + 1e-6:
            d.rectangle([0, 0, pw, 3], fill=(255, 0, 0))
        if y1 < vb - 1e-6:
            d.rectangle([0, PH - 4, pw, PH], fill=(255, 0, 0))
        rows.append((name, w, h, g, pw, van, old, new, z, sft, pp * w // pw if pw else 0, y0, y1, shaved, barred))
    colw = max(r[4] for r in rows)
    width = LEFT + 3 * (colw + GAP) + GAP + 440  # (room for the last caption)
    height = 74 + len(rows) * (PH + 44) + 50
    im = Image.new('RGB', (width, height), (24, 24, 28))
    d = ImageDraw.Draw(im)
    d.text((GAP, 8), 'v3.61 WS361: Vanilla Frame (schematic scene; J stands beside the 4:3 frame, as Jasper in the user\'s 16:9 '
                     'shot); bars %d + %d of %d rows: %.1f %% of the 4:3 height shows' % (BAR_TOP, BAR_BOT, CANVAS_H, 100 * VAN_F),
           fill=(235, 235, 235), font=F_T)
    cols = [LEFT + k * (colw + GAP) for k in range(3)]
    d.text((cols[0], 44), 'vanilla: the 4:3 frame with the game\'s bars', fill=(200, 200, 200), font=F_S)
    d.text((cols[1], 44), 'v3.60 / "Wide + Bars": wider than 4:3, bars', fill=(220, 170, 120), font=F_S)
    d.text((cols[2], 44), 'v3.61 "Vanilla Frame" (default): red = shaved', fill=(140, 210, 140), font=F_S)
    y = 70
    for name, w, h, g, pw, van, old, new, z, sft, pp, y0, y1, shaved, barred in rows:
        d.text((GAP, y + PH / 2 - 20), name, fill=(235, 235, 235), font=F_T)
        d.text((GAP, y + PH / 2 + 6), '%dx%d' % (w, h), fill=(170, 170, 170), font=F_S)
        for k, img in enumerate((van, old, new)):
            im.paste(img, (cols[k], y))
        d.text((cols[2], y + PH + 4), 'zoom %.3f, shift %+.3f, sides %d px at %dx%d: rows %.0f .. %.0f of 448 %s; shaved %.1f rows' % (
            z, sft, pillar_px(w, cut_frame(g, *((VAN_F, VAN_C) if barred else (1.0, 0.0)))[2]), w, h, 224 * (1 + y0), 224 * (1 + y1),
            '(vanilla %d .. %d)' % (BAR_TOP, CANVAS_H - BAR_BOT) if barred else '(vanilla 0 .. 448)', 224 * shaved),
            fill=(190, 190, 190), font=F_S)
        y += PH + 44
    d.text((GAP, y), 'Vanilla Frame: zoom min(1, G / f), a lens shift that centres the vanilla picture, black sides when the screen '
                     'is wider than it; play, films and Room 302\'s views keep theirs.', fill=(200, 200, 200), font=F_S)
    p = os.path.join(OUT, 'ws361_cutscenes.png')
    im.save(p)
    return p


# ---------------------------------------------------------------- the window look-out
def render_look(W, H, S, yaw, sides43):
    """a W x H screen: the street (3D, Hor+), the 1024-unit frame picture at its canvas place (Menus43 squeeze S), and
    either v3.41's black beside the 4:3 area or v3.61's black beyond the picture"""
    im = Image.new('RGB', (W, H), (0, 0, 0))
    d = ImageDraw.Draw(im)
    k = W / (512.0 * S)                                   # WsCanvasK
    def sx(x):
        return W / 2 + (x - 256.0) * k
    # the street (parallax ignored): a sky, houses, a road
    for i in range(W):
        u = (i - W / 2) / k / 512.0 + yaw * 0.6       # the scenery turns with yaw too
        hh = 0.45 + 0.12 * math.sin(u * 9.0) + 0.05 * math.sin(u * 23.0)
        d.line([(i, 0), (i, H * (1 - hh))], fill=(70, 88, 112))
        d.line([(i, H * (1 - hh)), (i, H * 0.78)], fill=(110 + int(30 * math.sin(u * 40)), 90, 80))
        d.line([(i, H * 0.78), (i, H)], fill=(60, 60, 64))
    x0 = C['WS_PIC_X0'] - C['WS_PIC_PAN'] * yaw
    x1 = x0 + C['WS_PIC_W']
    y0 = -288.5 - 288.0 * 0.0                         # pitch 0 (0x54C690: py = 1536 - 288 pitch)
    yk = H / 448.0
    def sy(y):
        return y * yk
    wall = (120, 104, 84)
    # the frame's side walls (128 units each) and the panes' cross over the opening
    d.rectangle([sx(x0), sy(y0), sx(x0 + 128), sy(y0 + 1024)], fill=wall)
    d.rectangle([sx(x1 - 128), sy(y0), sx(x1), sy(y0 + 1024)], fill=wall)
    d.rectangle([sx(x0 + 128), sy(y0), sx(x1 - 128), sy(y0 + 330)], fill=wall)
    d.rectangle([sx(x0 + 128), sy(y0 + 1024 - 300), sx(x1 - 128), sy(y0 + 1024)], fill=wall)
    mx = (x0 + x1) / 2
    d.rectangle([sx(mx - 10), sy(y0 + 330), sx(mx + 10), sy(y0 + 724)], fill=(90, 78, 62))
    d.rectangle([sx(x0 + 128), sy(y0 + 520), sx(x1 - 128), sy(y0 + 540)], fill=(90, 78, 62))
    if sides43:   # v3.41: black beside the 4:3 area (VwPillars)
        L = max(0, math.ceil((3 * W - 4 * H) / 6 + 0.5))
        d.rectangle([0, 0, L - 1, H], fill=(0, 0, 0))
        d.rectangle([W - L, 0, W, H], fill=(0, 0, 0))
    else:         # v3.61: black only beyond the picture (WsLookSides)
        a, b = sx(x0), sx(x1)
        if a > -0.5:
            d.rectangle([0, 0, math.ceil(a + 0.5) - 1, H], fill=(0, 0, 0))
        if b < W + 0.5:
            d.rectangle([W - math.ceil(W - b + 0.5), 0, W, H], fill=(0, 0, 0))
    return im


def sheet_window():
    PH, GAP, LEFT = 96, 10, 96
    rows = []
    for name, w, h in SHAPES[1:]:
        S = (w / h) / (4.0 / 3.0)
        L = look_limit(S, w)
        pw = round(PH * w / h)
        cells = [('v3.41: 4:3, black sides', render_look(pw, PH, S, 1.0, True)),
                 ('stock pan +1, no sides', render_look(pw, PH, S, 1.0, False)),
                 ('v3.61 yaw -%.2f' % L, render_look(pw, PH, S, -L, False)),
                 ('v3.61 yaw 0', render_look(pw, PH, S, 0.0, False)),
                 ('v3.61 yaw +%.2f' % L, render_look(pw, PH, S, L, False))]
        rows.append((name, w, h, S, L, pw, cells))
    colw = max(r[5] for r in rows)
    width = LEFT + 5 * (colw + GAP) + GAP
    height = 50 + len(rows) * (PH + 34) + 40
    im = Image.new('RGB', (width, height), (24, 24, 28))
    d = ImageDraw.Draw(im)
    d.text((GAP, 10), "v3.61 WS361: Room 302's window look-out (schematic frame and street): the pan held to +-L so the frame "
                      "always covers the screen", fill=(235, 235, 235), font=F_T)
    y = 50
    for name, w, h, S, L, pw, cells in rows:
        d.text((GAP, y + 20), name, fill=(235, 235, 235), font=F_T)
        d.text((GAP, y + 46), 'L = %.2f' % L, fill=(170, 210, 170), font=F_S)
        for c, (cap, img) in enumerate(cells):
            x = LEFT + c * (colw + GAP)
            im.paste(img, (x, y))
            d.text((x, y + PH + 3), cap, fill=(190, 190, 190), font=F_S)
        y += PH + 34
    d.text((GAP, y), 'The stock pan is +-1 (the frame is 1024 canvas units, twice the 4:3 canvas). At 32:9 the frame is narrower '
                     'than the screen: no horizontal pan, black beyond the frame.', fill=(200, 200, 200), font=F_S)
    p = os.path.join(OUT, 'ws361_window.png')
    im.save(p)
    return p


if __name__ == '__main__':
    print(sheet_cut())
    print(sheet_window())
    for name, w, h in SHAPES:
        S = (w / h) / (4.0 / 3.0)
        z, sft, pil = cut_frame(shape_g(w, h), VAN_F, VAN_C)
        print('%-5s %dx%d: G %.4f, Vanilla Frame zoom %.4f shift %+.4f sides %d px, look-out L %.3f' % (
            name, w, h, shape_g(w, h), z, sft, pillar_px(w, pil), look_limit(S, w)))
