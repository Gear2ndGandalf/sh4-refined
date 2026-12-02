"""v3.66 CS366: preview sheet of the cut-scene round (py -3.10: PIL). The numbers come from the native test
(test/out/ws365_test.exe --dump: ws_sim.h's WsCutFrame / WsCutShows / WsFlashRoute / WsFlashRect, the same code the dll
runs) for a scene with the game's bars at 4:3, 16:10, 16:9, 21:9 (2560x1080) and 32:9 (5120x1440), in each Cut-scene View.

Each panel is the whole screen. A schematic 4:3 frame (no game art): sky, a back wall, a floor and a standing figure;
the rows vanilla's bars hid (0 .. 51, 380 .. 448 of the 448) are tinted; hatched grey = what lies beside the 4:3 frame
(Hor+, only Black Bars shows it); black = the pillars (No Bars at 21:9 / 32:9) or the game's bars (Black Bars). The
orange box is a memory flash as v3.66 draws it (WsFlashRect: on the frame in a crop, the width filled in Black Bars), the
dashed blue box the flash as v3.65 drew it (the 4:3 canvas box).

Usage: py -3.10 tools/cs366_preview.py [out folder]   (default: the folder above the sandbox)
"""
import json
import os
import subprocess
import sys

from PIL import Image, ImageDraw

HERE = os.path.dirname(os.path.abspath(__file__))
SANDBOX = os.path.dirname(HERE)
OUT = sys.argv[1] if len(sys.argv) > 1 else os.path.dirname(SANDBOX)
EXE = os.path.join(SANDBOX, 'test', 'out', 'ws365_test.exe')
PW = 420          # a panel's width in px (the screen scaled)
BAR_T, BAR_B = 51, 68  # the game's bars, rows of the 448 canvas (CinemaBarsInit 0x4F4FB0)


def frame_colour(fx, fy):
    """the schematic 4:3 frame at frame coordinates fx, fy in [0, 1] (y down)"""
    if 0.44 < fx < 0.56 and 0.30 < fy < 0.80:  # the figure
        head = 0.46 < fx < 0.54 and fy < 0.40
        return (200, 170, 150) if head else (60, 60, 90)
    if fy < 0.35:
        return (110, 130, 170)  # sky through a window
    if fy < 0.78:
        return (150, 120, 90) if int(fx * 8) % 2 else (135, 108, 80)  # the back wall's panels
    return (90, 80, 70)  # the floor


def panel(e):
    W = PW
    H = max(1, round(PW * e['h'] / e['w']))
    img = Image.new('RGB', (W, H))
    px = img.load()
    hh = e['G'] / e['zoom']
    for sy in range(H):
        ndc_y = (sy + 0.5) / H * 2.0 - 1.0
        fyn = (ndc_y - e['shift']) * hh          # 4:3 NDC of this screen row (WsCutShows)
        fy = (fyn + 1.0) * 0.5
        row = fy * 448.0
        for sx in range(W):
            ndc_x = (sx + 0.5) / W * 2.0 - 1.0
            fx = (ndc_x / e['zoom'] + 1.0) * 0.5  # the frame spans zoom of the screen width
            if not (0.0 <= fx <= 1.0 and 0.0 <= fy <= 1.0):
                px[sx, sy] = (70, 70, 70) if (sx + sy) // 4 % 2 else (95, 95, 95)  # beside / beyond the 4:3 frame
                continue
            c = frame_colour(fx, fy)
            if row < BAR_T or row > 448 - BAR_B:  # what vanilla's bars hid
                c = tuple(int(v * 0.55 + 40) for v in c)
            px[sx, sy] = c
    d = ImageDraw.Draw(img, 'RGBA')
    pil = round(e['pillar'] * W)
    if pil:
        d.rectangle([0, 0, pil - 1, H], fill=(0, 0, 0, 255))
        d.rectangle([W - pil, 0, W, H], fill=(0, 0, 0, 255))
    S = e['S']

    def canvas_box(x, y, w, h):  # canvas units -> screen px (Menus43's interface set: x 256 -+ 256 S, y 0 .. 448)
        x0 = (x - (256.0 - 256.0 * S)) / (512.0 * S) * W
        x1 = (x + w - (256.0 - 256.0 * S)) / (512.0 * S) * W
        return [x0, y / 448.0 * H, x1, (y + h) / 448.0 * H]
    fb = canvas_box(*e['flash'])
    d.rectangle(fb, outline=(255, 150, 0, 255), width=3, fill=(255, 150, 0, 40))
    ob = canvas_box(0.0, 0.0, 512.0, 448.0)
    for i in range(int(ob[0]), int(ob[2]), 10):
        d.line([i, ob[1] + 1, min(i + 5, ob[2]), ob[1] + 1], fill=(80, 160, 255, 255), width=2)
        d.line([i, ob[3] - 2, min(i + 5, ob[2]), ob[3] - 2], fill=(80, 160, 255, 255), width=2)
    for j in range(int(ob[1]), int(ob[3]), 10):
        d.line([ob[0] + 1, j, ob[0] + 1, min(j + 5, ob[3])], fill=(80, 160, 255, 255), width=2)
        d.line([ob[2] - 2, j, ob[2] - 2, min(j + 5, ob[3])], fill=(80, 160, 255, 255), width=2)
    if not e['crop'] and e['mode'] == 'Black Bars' and S > 1.001:  # the game's bars, drawn after the flash (full width)
        d.rectangle([0, 0, W, BAR_T / 448.0 * H], fill=(0, 0, 0, 255))
        d.rectangle([0, H - BAR_B / 448.0 * H, W, H], fill=(0, 0, 0, 255))
    if S <= 1.001:  # 4:3: vanilla, the bars drawn (every mode)
        d.rectangle([0, 0, W, BAR_T / 448.0 * H], fill=(0, 0, 0, 255))
        d.rectangle([0, H - BAR_B / 448.0 * H, W, H], fill=(0, 0, 0, 255))
    return img


def main():
    data = json.loads(subprocess.run([EXE, '--dump'], capture_output=True, text=True, check=True).stdout)
    shapes = []
    for e in data:
        k = (e['w'], e['h'])
        if k not in shapes:
            shapes.append(k)
    modes = ['No Bars', 'Full Width', 'Black Bars']
    pad, head = 16, 30
    rows = []
    for k in shapes:
        rows.append(max(round(PW * k[1] / k[0]), 1))
    W = pad + len(modes) * (PW + pad)
    H = head + sum(r + head for r in rows) + pad + 60
    sheet = Image.new('RGB', (W, H), (30, 30, 34))
    d = ImageDraw.Draw(sheet)
    for i, m in enumerate(modes):
        d.text((pad + i * (PW + pad), 8), 'Cut-scene View: ' + m, fill=(230, 230, 230))
    y = head
    for si, k in enumerate(shapes):
        for i, m in enumerate(modes):
            e = next(x for x in data if (x['w'], x['h']) == k and x['mode'] == m)
            x = pad + i * (PW + pad)
            d.text((x, y + 4), '%dx%d  zoom %.3f  shift %+.3f  pillars %.3f  flash x%.3f' % (
                k[0], k[1], e['zoom'], e['shift'], e['pillar'], e['flash'][2] / 512.0), fill=(200, 200, 200))
            sheet.paste(panel(e), (x, y + head - 8))
        y += rows[si] + head
    d.text((pad, y + 8), 'orange: the flash in v3.66 (WsFlashRect); dashed blue: the flash in v3.65 (the 4:3 box); tinted rows: '
           'what vanilla\'s bars hid;', fill=(220, 220, 220))
    d.text((pad, y + 24), 'hatched: beside the 4:3 frame (Hor+); black: pillars (No Bars) or the game\'s bars (Black Bars, 4:3). '
           'Numbers from test/out/ws365_test.exe --dump.', fill=(220, 220, 220))
    out = os.path.join(OUT, 'CS366_preview.png')
    sheet.save(out)
    print('wrote', out)


if __name__ == '__main__':
    main()
