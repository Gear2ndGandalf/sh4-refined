# v4.7.0 HDBAR: contact sheets of test\out\stockbar_dump.exe's tiles. Usage: py -3.10 tools\stockbar_sheets.py <in.bin> <out folder>
import os, struct, sys
from PIL import Image, ImageDraw, ImageFont
d = open(sys.argv[1], 'rb').read(); out = sys.argv[2]; at = 0; sheets = {}
while at < len(d):
    s, n = d[at:at + 24].split(b'\0')[0].decode(), d[at + 24:at + 64].split(b'\0')[0].decode(); w, h = struct.unpack_from('<ii', d, at + 64); at += 72
    sheets.setdefault(s, []).append((n, Image.frombytes('RGB', (w, h), d[at:at + w * h * 3]))); at += w * h * 3
F = ImageFont.truetype('C:/Windows/Fonts/segoeui.ttf', 15)
COLS = {'colours': 3, 'rows': 2}
for s, t in sheets.items():
    cols = COLS.get(s, 1 if s.startswith('size') else 2); w = max(i.width for _, i in t) + 10; rows = [t[i:i + cols] for i in range(0, len(t), cols)]
    hs = [max(i.height for _, i in r) + 26 for r in rows]; im = Image.new('RGB', (w * cols + 10, sum(hs) + 10), (52, 52, 56)); dr = ImageDraw.Draw(im); y = 6
    for r, h in zip(rows, hs):
        for c, (n, i) in enumerate(r): dr.text((10 + c * w, y), n, font=F, fill=(230, 230, 230)); im.paste(i, (10 + c * w, y + 20))
        y += h
    im.save(os.path.join(out, s + '.png')); print(s, im.size)
