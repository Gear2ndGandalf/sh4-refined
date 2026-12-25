# v3.86 U3: puts the tiles of test\out\hudplus_dump.exe together to labelled PNG sheets.
# Usage: py -3.10 hudplus_render.py <dump.bin> <out dir> [only sheets with this text]
import sys, os, struct
from PIL import Image, ImageDraw

def main():
    d = open(sys.argv[1], 'rb').read(); out = sys.argv[2]; only = sys.argv[3] if len(sys.argv) > 3 else ''
    p = 0; sheets = {}
    while p < len(d):
        name, label = (d[p:p + 24].split(b'\0')[0].decode(), d[p + 24:p + 64].split(b'\0')[0].decode()); p += 64
        row, col, w, h = struct.unpack_from('<4i', d, p); p += 16
        if only in name: sheets.setdefault(name, []).append((row, col, label, Image.frombytes('RGB', (w, h), d[p:p + 3 * w * h])))
        p += 3 * w * h
    for name, tiles in sheets.items():
        k = 3 if '480' in name else 1                 # small pictures enlarged without smoothing
        cw = [max([t[3].width * k for t in tiles if t[1] == c] + [0]) + 6 for c in range(1 + max(t[1] for t in tiles))]
        rh = [max([t[3].height * k for t in tiles if t[0] == r] + [0]) + 20 for r in range(1 + max(t[0] for t in tiles))]
        im = Image.new('RGB', (sum(cw), sum(rh)), (30, 30, 34)); g = ImageDraw.Draw(im)
        for r, c, label, t in tiles:
            x, y = sum(cw[:c]), sum(rh[:r])
            im.paste(t.resize((t.width * k, t.height * k), Image.NEAREST), (x + 3, y + 17)); g.text((x + 5, y + 3), label, fill=(230, 230, 230))
        im.save(os.path.join(out, name + '.png')); print(name, im.size)
main()
