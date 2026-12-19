"""v3.81 E2: stills of the night visions' own glow (post_sim.h Vg*) under Night Vision, Night Mono and Infrared Vision.

    py -3.10 -I tools\\vglow_mockup.py OUT_DIR

The bloom chain is tools\\post_mockup.py's (PpMakePlan's draws, 8-bit targets) run on the UNFILTERED picture with the
vision look (kVgBase: th, gain, up), the glow composited after an approximate vision shader as kPsVgComp computes it:
s = sat(g k (1 + VG_BOOST m)), glow = s x tint x VG_CAP, screen-blended. m = the steady eased mean (the adapt pair
settled), here the luma mean of the half-size level (the game averages the 1/16 level: close, not equal). The vision
shaders are approximations (Night Vision: luma + its 3-tap bloom x 1.62 x green + floor; Night Mono: TONE; Infrared Vision:
tools\\filter_mockup.py infrared, i.e. kPsIrFilm exactly); no overlays (vignette, grain, scanline), no fog.
Sources: filter_mockup's (the user's F7 Subway picture, a live Room 302 capture, the generated room), the generated
room's dark copy, and a bright stand-in for the Water Prison's outside / Room 302's daylit windows (the generated room
lifted toward daylight: no capture of either place is in the staging folders).
"""
import os
import sys

import numpy as np
from PIL import Image, ImageDraw

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import post_mockup as pm  # noqa: E402
import filter_mockup as fm  # noqa: E402

# post_sim.h kVgBase / VG_* (keep in step): th, gain, k, up, tint
VG = {'Night Vision': (0.44, 4.0, 1.2, 0.92, (0.30, 1.00, 0.40)),
      'Night Mono': (0.44, 4.0, 1.0, 0.92, (1.00, 1.00, 1.00)),
      'Infrared Vision': (0.40, 4.0, 1.6, 0.94, (0.94, 1.00, 1.04))}
VG_BOOST, VG_CAP, VG_K_CAP = 1.8, 0.85, 2.2
LUMA = np.array([0.299, 0.587, 0.114])
sat = lambda x: np.clip(x, 0.0, 1.0)


def fit(a):
    im = Image.fromarray((sat(a) * 255 + 0.5).astype(np.uint8)).resize((pm.W, pm.H), Image.LANCZOS)
    return np.asarray(im).astype(np.float64) / 255.0


def vision(img, name):
    L = (img @ LUMA)[..., None]
    if name == 'Night Vision':
        return sat((L + 0.7 * sat(L - 0.45)) * 1.62 * np.array(VG[name][4]) + 0.02)
    if name == 'Night Mono':
        return sat(1.06 * (L * 1.27 - 0.5) + 0.52) * np.ones(3)
    return fm.infrared(img, 1.0)


def glow(img, name, bloom_k=0.0):
    th, gain, k, up, tint = VG[name]
    k = min(k + bloom_k, VG_K_CAP)
    pm.BLOOM['_vg'] = (th, gain, 1.0, up)
    _, l1 = pm.bloom(img, '_vg')
    g = pm.mean4(l1, pm.W, pm.H, pm.COMP_TAP / l1.shape[1], pm.COMP_TAP / l1.shape[0])
    m = float((l1 @ LUMA).mean())
    s = sat((g @ LUMA) * k * (1.0 + VG_BOOST * m))[..., None]
    gl = s * np.array(tint) * VG_CAP
    base = vision(img, name)
    return sat(base + gl - base * gl), m


def main():
    out = sys.argv[1] if len(sys.argv) > 1 else os.path.join(fm.STAGING, 'v381', 'vglow_stills')
    os.makedirs(out, exist_ok=True)
    src = [(n, fit(a)) for n, a in fm.sources()]
    gen = pm.scene().astype(np.float64)
    src.append(('generated room, dark copy', fit(pm.dark_room(gen) if hasattr(pm, 'dark_room') else gen * 0.5)))
    src.append(('bright place stand-in (Water Prison outside / daylit windows)', fit(sat(gen * 0.6 + 0.42))))
    tw = 400
    th = int(round(pm.H * tw / pm.W))
    for i, (sname, img) in enumerate(src):
        tiles = [('the game', img, None)]
        for v in VG:
            a, m = glow(img, v)
            tiles.append(('%s (Bloom Off) m %.2f' % (v, m), a, m))
        a, m = glow(img, 'Night Vision', 1.6)
        tiles.append(('Night Vision + Bloom Ultra (k capped 2.2)', a, m))
        im = Image.new('RGB', (len(tiles) * (tw + 8) + 8, th + 56), (24, 24, 24))
        d = ImageDraw.Draw(im)
        d.text((8, 6), 'v3.81 vision glow - %s' % sname, fill=(230, 230, 230))
        for j, (lab, a, _) in enumerate(tiles):
            x = 8 + j * (tw + 8)
            im.paste(Image.fromarray((sat(a) * 255 + 0.5).astype(np.uint8)).resize((tw, th), Image.LANCZOS), (x, 26))
            d.text((x, 30 + th), lab, fill=(220, 220, 220))
        p = os.path.join(out, 'vglow_%d.png' % i)
        im.save(p)
        white = max(float((sat(t[1]) >= 0.999).all(axis=-1).mean()) for t in tiles[1:])
        print('%s: %s (most fully white pixels in a vision tile: %.4f)' % (p, sname, white))


if __name__ == '__main__':
    main()
