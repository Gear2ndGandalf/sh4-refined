"""v3.80 E5: stills of the Otherworld Lens from its pure maths (src/post_sim.h Ln*), rendered by test\\out\\lens_sim_test.exe
`render` (the dll's 40 x 24 mesh as two triangles a cell, bilinear CLAMP sampling per channel, the FXX_VIG overlay's 8-bit
texture and 2x modulate, the breath at its middle). Build the exe first: test\\build_lens_test.cmd.

    py -3.10 -I tools\\lens_stills.py [out_dir]     (default staging\\v380\\lens_stills)

Writes per source picture: lens_centres_N.png (rows: the ghost at mid-screen, near the right edge, off screen to the right;
columns: the game, s = 0.25, 0.5, 1) and lens_filters_N.png (s = 1, the ghost left of the middle: no filter, Night Vision /
Night Mono, Thermal Vision, Spirit Vision: the lens' factors only; the filter's own colours are NOT drawn here).
"""
import os
import struct
import subprocess
import sys

import numpy as np
from PIL import Image, ImageDraw

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
STAGING = os.path.normpath(os.path.join(ROOT, '..', '..'))
EXE = os.path.join(ROOT, 'test', 'out', 'lens_sim_test.exe')
W, H = 960, 540
TW = 480


def load_dds(p):
    b = open(p, 'rb').read()
    h, w = struct.unpack('<II', b[12:20])
    return Image.fromarray(np.frombuffer(b[128:128 + w * h * 4], np.uint8).reshape(h, w, 4)[:, :, [2, 1, 0]])


def sources():
    out = []
    p = os.path.join(STAGING, 'v358_feedback', 'preview_user_F7_2026-11-26_2338.dds')
    if os.path.exists(p):
        out.append(('subway (F7 picture)', load_dds(p)))
    p = os.path.join(STAGING, 'graphics_rows', 'live', 'V_game_aa8x.png')
    if os.path.exists(p):
        out.append(('room 302 (live capture)', Image.open(p).convert('RGB')))
    return [(n, im.resize((W, H), Image.LANCZOS)) for n, im in out]


def render(scratch, src, s, pu, pv, f):
    a = os.path.join(scratch, 'in.rgb')
    b = os.path.join(scratch, 'out.rgb')
    open(a, 'wb').write(np.asarray(src, np.uint8).tobytes())
    r = subprocess.run([EXE, 'render', a, str(W), str(H), b, '%.4f' % s, '%.4f' % pu, '%.4f' % pv, str(f)],
                       capture_output=True, text=True)
    if r.returncode:
        raise SystemExit('render failed: %s %s' % (r.returncode, r.stderr))
    line = r.stdout.strip()
    im = Image.frombytes('RGB', (W, H), open(b, 'rb').read())
    return im, line


def mark(im, pu, pv):
    """a small ring where the ghost's raw point is (only if on screen), drawn on the tile copy"""
    if 0 <= pu <= 1 and 0 <= pv <= 1:
        d = ImageDraw.Draw(im)
        x, y = pu * im.width, pv * im.height
        d.ellipse([x - 5, y - 5, x + 5, y + 5], outline=(255, 255, 0))
    return im


def sheet(rows, cols, tiles, title, path):
    pad, cap = 6, 18
    im = Image.new('RGB', (pad + len(cols) * (TW + pad) + 150, 30 + len(rows) * (TW * H // W + cap + pad)), (24, 24, 24))
    d = ImageDraw.Draw(im)
    d.text((pad, 8), title, fill=(230, 230, 230))
    th = TW * H // W
    for r, rn in enumerate(rows):
        y = 30 + r * (th + cap + pad)
        d.text((pad + len(cols) * (TW + pad), y + th // 2), rn, fill=(230, 230, 230))
        for c, cn in enumerate(cols):
            x = pad + c * (TW + pad)
            im.paste(tiles[r][c].resize((TW, th), Image.LANCZOS), (x, y))
            d.text((x, y + th + 3), cn, fill=(200, 200, 200))
    im.save(path)
    print(path)


def main():
    out = sys.argv[1] if len(sys.argv) > 1 else os.path.join(STAGING, 'v380', 'lens_stills')
    os.makedirs(out, exist_ok=True)
    scratch = os.path.join(STAGING, 'v380', 'scratch_E5')
    os.makedirs(scratch, exist_ok=True)
    if not os.path.exists(EXE):
        raise SystemExit('build test\\build_lens_test.cmd first')
    log = []
    for i, (name, src) in enumerate(sources()):
        rows = [('mid-screen', 0.5, 0.5), ('near the right edge', 0.93, 0.55), ('off screen (right)', 1.15, 0.40)]
        tiles = []
        for rn, pu, pv in rows:
            t = [mark(src.copy(), pu, pv)]
            for s in (0.25, 0.5, 1.0):
                im, line = render(scratch, src, s, pu, pv, 0)
                log.append('%s, %s: %s' % (name, rn, line))
                t.append(im)
            tiles.append(t)
        sheet([r[0] for r in rows], ['the game (yellow ring: the ghost)', 's = 0.25', 's = 0.5', 's = 1'], tiles,
              'Otherworld Lens v3.80 E5 (post_sim.h maths, 40 x 24 mesh): %s' % name, os.path.join(out, 'lens_centres_%d.png' % i))
        flt = [('no filter', 0), ('Night Vision / Mono (lens factors)', 5), ('Thermal Vision (lens factors)', 7),
               ('Spirit Vision (lens factors)', 8)]
        t = [mark(src.copy(), 0.38, 0.45)]
        for fn, f in flt:
            im, line = render(scratch, src, 1.0, 0.38, 0.45, f)
            log.append('%s, %s: %s' % (name, fn, line))
            t.append(im)
        sheet(['s = 1'], ['the game'] + [f[0] for f in flt], [t],
              'Otherworld Lens under the special filters (D14), %s: the filters\' own looks are NOT drawn' % name,
              os.path.join(out, 'lens_filters_%d.png' % i))
    open(os.path.join(out, 'lens_stills.txt'), 'w').write('\n'.join(log) + '\n')
    for f in ('in.rgb', 'out.rgb'):
        p = os.path.join(scratch, f)
        if os.path.exists(p):
            os.remove(p)
    os.rmdir(scratch)


if __name__ == '__main__':
    main()
