"""v3.81 E3: stills of Darkness (post_sim.h Dk*: kDkLook, DkPixel) at Low / High / Pitch Black, and Night Vision
lifting it (the vision glow over the undarkened frame, tools\\vglow_mockup.py).

    py -3.10 -I tools\\dark_mockup.py OUT_DIR

The pass is the shader's float model: ramp = sat(g (L - th)); f = e - s ramp; out = t0 f lerp(1, t0, p), on the frame
before Bloom (Bloom Off here). Sources: filter_mockup's pictures (the F7 Subway picture, a live Room 302 capture, the
generated room). No fog, no overlays.
"""
import os
import sys

import numpy as np
from PIL import Image, ImageDraw

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import filter_mockup as fm  # noqa: E402
import vglow_mockup as vm  # noqa: E402

# post_sim.h kDkLook (keep in step): e, s, th, g, p
DK = {'Low': (0.72, 0.20, 0.50, 2.0, 0.00),
      'High': (0.50, 0.18, 0.45, 2.0, 0.40),
      'Pitch Black': (0.35, 0.12, 0.40, 2.0, 1.00)}
LUMA = np.array([0.299, 0.587, 0.114])
sat = vm.sat


def dark(img, name, a=1.0):
    e, s, th, g, p = DK[name]
    e, s, p = 1.0 - a * (1.0 - e), a * s, a * p
    L = (img @ LUMA)[..., None]
    f = e - s * sat(g * (L - th))
    t = img * f
    return sat(p * t * img + (1.0 - p) * t)


def main():
    out = sys.argv[1] if len(sys.argv) > 1 else os.path.join(fm.STAGING, 'v381', 'dark_stills')
    os.makedirs(out, exist_ok=True)
    src = [(n, vm.fit(a)) for n, a in fm.sources()]
    tw = 400
    for i, (sname, img) in enumerate(src):
        th = int(round(img.shape[0] * tw / img.shape[1]))
        tiles = [('the game (Darkness Off)', img)]
        for v in DK:
            tiles.append(('Darkness %s' % v, dark(img, v)))
        nv, _ = vm.glow(img, 'Night Vision')
        tiles.append(('Pitch Black + Night Vision (lifted)', nv))
        im = Image.new('RGB', (len(tiles) * (tw + 8) + 8, th + 56), (24, 24, 24))
        d = ImageDraw.Draw(im)
        d.text((8, 6), 'v3.81 Darkness - %s' % sname, fill=(230, 230, 230))
        for j, (lab, a) in enumerate(tiles):
            x = 8 + j * (tw + 8)
            im.paste(Image.fromarray((sat(a) * 255 + 0.5).astype(np.uint8)).resize((tw, th), Image.LANCZOS), (x, 26))
            d.text((x, 30 + th), lab, fill=(220, 220, 220))
        p = os.path.join(out, 'dark_%d.png' % i)
        im.save(p)
        means = ', '.join('%s %.3f' % (lab, float((sat(a) @ LUMA).mean())) for lab, a in tiles)
        print('%s: %s (mean luma: %s)' % (p, sname, means))


if __name__ == '__main__':
    main()
