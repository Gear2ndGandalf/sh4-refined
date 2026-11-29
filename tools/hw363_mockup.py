r"""v3.63 HW363: the HUD Width mock-up sheet (py -3.10: PIL). The numbers come from tools\out\hw363_dump.exe, which prints
src\hudbox_sim.h's results (the functions the dll calls): the box's edges and every HUD piece's pixel rectangle at 21:9
(3440x1440) and 32:9 (5120x1440) for HUD Width 4:3 / 16:9 / Full. Schematic, not game art: a dark "room" behind, the 4:3
middle and the HUD box outlined, the pieces drawn as plain shapes (gauge bar, charge pie, eye, item belt, rings, Playable
Eileen's plus, the quick save note and a subtitle line, both centred).
Usage: py -3.10 tools\hw363_mockup.py [out.png]   (builds the dump first with tools\build_hw363_dump.cmd)
"""
import json
import os
import subprocess
import sys
from PIL import Image, ImageDraw, ImageFont

HERE = os.path.dirname(os.path.abspath(__file__))
OUT = sys.argv[1] if len(sys.argv) > 1 else os.path.join(HERE, 'out', 'hw363_hud_width.png')
SCALE = 0.25  # each panel at a quarter of the real size
COL = {'bg': (18, 18, 22), 'room': (40, 38, 44), 'room2': (52, 48, 56), 'a43': (110, 110, 120), 'box': (230, 190, 60),
       'gauge': (200, 200, 200), 'fill': (70, 140, 90), 'pie': (90, 150, 180), 'eye': (210, 210, 230), 'belt': (150, 120, 90),
       'ring': (170, 60, 60), 'pe': (200, 90, 140), 'small': (220, 140, 140), 'text': (235, 235, 235), 'sub': (240, 240, 160),
       'qs': (200, 200, 200)}


def dump():
    exe = os.path.join(HERE, 'out', 'hw363_dump.exe')
    subprocess.run(['cmd', '/c', os.path.join(HERE, 'build_hw363_dump.cmd')], check=True, capture_output=True)
    return json.loads(subprocess.run([exe], check=True, capture_output=True, text=True).stdout)


def font(px):
    for f in ('segoeui.ttf', 'arial.ttf'):
        try:
            return ImageFont.truetype(f, px)
        except OSError:
            pass
    return ImageFont.load_default()


def panel(size, mode, pe):
    W, H = int(size['w'] * SCALE), int(size['h'] * SCALE)
    im = Image.new('RGB', (W, H), COL['room'])
    d = ImageDraw.Draw(im)
    for i in range(0, W, 40):  # a plain "room": wall panels, so the HUD reads over something
        d.rectangle([i, 0, i + 18, H], fill=COL['room2'])
    s = lambda v: v * SCALE
    a0, a1 = mode['area43']
    d.rectangle([s(a0), 0, s(a1) - 1, H - 1], outline=COL['a43'], width=1)
    b0, b1 = mode['box']
    d.rectangle([s(b0) + 1, 1, s(b1) - 2, H - 2], outline=COL['box'], width=2)
    pcs = {p['name']: p for p in mode['pieces']}

    def r(name, colour, outline=None, ellipse=False, width=2):
        p = pcs[name]
        box = [s(p['x0']), s(p['y0']), s(p['x1']), s(p['y1'])]
        (d.ellipse if ellipse else d.rectangle)(box, fill=None if outline else colour, outline=outline, width=width)

    for i in range(10):
        r('belt%d' % i, None, outline=COL['belt'])
    r('subtitle', COL['sub'])
    r('quicksave', COL['qs'])
    if pe:  # with Playable Eileen: its plus and ring, Refined's small ring beside the ring
        r('pe_plus', None, outline=COL['pe'], width=3)
        r('pe_ring', None, outline=COL['pe'], ellipse=True, width=3)
        r('small_ring', None, outline=COL['small'], ellipse=True)
        r('eye_pe', None, outline=COL['eye'])
    else:  # the stock gauge, charge pie, eye and Refined's companion ring at its own place
        r('gauge', None, outline=COL['gauge'])
        r('gauge_fill', COL['fill'])
        r('pie', COL['pie'], ellipse=True)
        r('eye', None, outline=COL['eye'])
        r('ring', None, outline=COL['ring'], ellipse=True, width=3)
    return im


def main():
    data = dump()
    f1, f2 = font(22), font(15)
    rows = []
    for size in data['sizes']:
        for pe in (False, True):
            rows.append((size, pe))
    pw = max(int(z['w'] * SCALE) for z in data['sizes'])
    ph = max(int(z['h'] * SCALE) for z in data['sizes'])
    gap, head, left = 14, 46, 230
    sheet = Image.new('RGB', (left + 3 * (pw + gap), 60 + len(rows) * (ph + head) + 40), COL['bg'])
    d = ImageDraw.Draw(sheet)
    d.text((12, 14), 'SH4 Refined v3.63 HW363: Interface > HUD Width (4:3 / 16:9 / Full) at 21:9 and 32:9 - numbers from '
           'src\\hudbox_sim.h (tools\\hw363_dump.c); schematic, not game art', fill=COL['text'], font=f1)
    for ri, (size, pe) in enumerate(rows):
        y = 60 + ri * (ph + head)
        d.text((12, y + head), '%s  %dx%d\nS %.3f\n%s' % (size['shape'], size['w'], size['h'], size['S'],
               'with Playable Eileen\n(plus, ring, small ring)' if pe else 'stock gauge + pie,\nRefined companion ring'),
               fill=COL['text'], font=f2)
        for mi, mode in enumerate(size['modes']):
            x = left + mi * (pw + gap)
            d.text((x, y + 8), 'HUD Width %s   box B %.3f, side pieces move %.1f canvas units (%d px)' % (
                mode['mode'], mode['B'], mode['D'], round(mode['D'] * size['w'] / (512.0 * size['S']))), fill=COL['box'], font=f2)
            sheet.paste(panel(size, mode, pe), (x, y + head - 14))
    ly = sheet.height - 26
    d.text((12, ly), 'grey outline: the 4:3 middle (menus, memos, pictures stay there)   yellow: the HUD box   centred and '
           'unmoved: item belt, quick save note, subtitles', fill=COL['text'], font=f2)
    os.makedirs(os.path.dirname(OUT), exist_ok=True)
    sheet.save(OUT)
    print('wrote', OUT, sheet.size)


if __name__ == '__main__':
    main()
