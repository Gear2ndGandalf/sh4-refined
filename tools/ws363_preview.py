"""v3.63 FT363: preview sheet of the cut-scene feet fix (py -3.10: numpy, PIL). The matrices come from the native test
(test/out/ws363_test.exe --dump: the game's skinned / rigid / shadow matrices built as the decompilation builds them, at
2560x1440 with the game's bars, v3.62 = the stock 0x41D240, v3.63 = WsCullShift's copy of the shift). A schematic scene
(no game art): a floor, a back wall, a figure standing on the floor with its shadow, drawn per pixel through each draw
path's own matrix with the game's depth rule (reversed depth, GREATEREQUAL).

Panels: vanilla 4:3 with the game's bars (the reference), No Bars v3.62 (rooms / shadow unshifted, the body shifted: its
feet under the floor), No Bars v3.63 (all shifted alike); a 1:1 detail of the feet under each No Bars panel.

Usage: py -3.10 tools/ws363_preview.py [out folder]   (default: the folder above the sandbox)
"""
import json
import os
import subprocess
import sys

import numpy as np
from PIL import Image, ImageDraw

HERE = os.path.dirname(os.path.abspath(__file__))
SANDBOX = os.path.dirname(HERE)
OUT = sys.argv[1] if len(sys.argv) > 1 else os.path.dirname(SANDBOX)
EXE = os.path.join(SANDBOX, 'test', 'out', 'ws363_test.exe')

EYE = 700.0     # the camera's height over the floor (view y is down: the floor at y = +EYE)
FIG_Z = 5200.0  # the figure's distance
FIG_H = 1700.0  # its height


def matrices():
    d = json.loads(subprocess.run([EXE, '--dump'], capture_output=True, text=True, check=True).stdout)
    for k in ('skin', 'rigid_v362', 'shadow_v362', 'rigid_v363', 'shadow_v363', 'vanilla43'):
        d[k] = np.array(d[k], dtype=np.float64).reshape(4, 4)
    return d


class Raster:
    def __init__(self, w, h, win=None):
        """a w x h screen; win = (x0, y0, cw, ch): only that window of it is drawn"""
        x0, y0, cw, ch = win or (0, 0, w, h)
        self.w, self.h = cw, ch
        self.col = np.zeros((ch, cw, 3), np.float64)
        self.col[:] = (0.05, 0.05, 0.07)
        self.dep = np.full((ch, cw), -1.0)
        ys, xs = np.mgrid[y0:y0 + ch, x0:x0 + cw]
        self.u = (xs + 0.5) / w * 2.0 - 1.0           # NDC x
        self.v = 1.0 - (ys + 0.5) / h * 2.0           # NDC y (up)

    def plane(self, M, n, d, inside, colour, write=True, blend=None):
        """the plane n . p = d (view space) through matrix M; inside(p) -> mask; colour(p) -> rgb"""
        c0, c1, c2, c3 = M[:, 0], M[:, 1], M[:, 2], M[:, 3]
        u, v = self.u[..., None], self.v[..., None]
        r0 = c0[None, None, :] - u * c3[None, None, :]   # (c0 - u c3) . (p, 1) = 0
        r1 = c1[None, None, :] - v * c3[None, None, :]
        A = np.stack([r0[..., :3], r1[..., :3], np.broadcast_to(np.array(n, float), r0[..., :3].shape)], axis=-2)
        b = np.stack([-r0[..., 3], -r1[..., 3], np.full(r0.shape[:2], float(d))], axis=-1)
        det = np.linalg.det(A)
        ok = np.abs(det) > 1e-9
        A[~ok] = np.eye(3)
        p = np.linalg.solve(A, b[..., None])[..., 0]
        hom = np.concatenate([p, np.ones(p.shape[:2] + (1,))], axis=-1)
        w = hom @ c3
        z = (hom @ c2) / np.where(w == 0, 1, w)
        m = ok & (w > 1.0) & inside(p) & (z >= self.dep) & (z <= 1.0)
        if blend is not None:
            self.col[m] *= blend
            return
        self.col[m] = colour(p)[m]
        if write:
            self.dep[m] = z[m]

    def box(self, M, lo, hi, colour):
        lo, hi = np.array(lo, float), np.array(hi, float)
        for ax in range(3):
            for side in (lo[ax], hi[ax]):
                n = [0.0, 0.0, 0.0]
                n[ax] = 1.0
                o = [k for k in range(3) if k != ax]

                def inside(p, o=o):
                    return ((p[..., o[0]] >= lo[o[0]]) & (p[..., o[0]] <= hi[o[0]]) &
                            (p[..., o[1]] >= lo[o[1]]) & (p[..., o[1]] <= hi[o[1]]))
                shade = 0.75 + 0.25 * (ax == 2) - 0.15 * (ax == 0)
                self.plane(M, n, side, inside, lambda p, s=shade: np.broadcast_to(np.array(colour) * s, p.shape))

    def image(self):
        return Image.fromarray((np.clip(self.col, 0, 1) * 255).astype(np.uint8))


def floor_col(p):
    x, z = p[..., 0], p[..., 2]
    chk = ((np.floor(x / 250.0) + np.floor(z / 250.0)) % 2 == 0)
    base = np.where(chk, 0.42, 0.34)[..., None] * np.array([1.0, 0.98, 0.9])
    fog = np.clip(1.0 - z / 20000.0, 0.35, 1.0)[..., None]
    return base * fog


def wall_col(p):
    y = p[..., 1]
    stripe = ((np.floor(y / 120.0)) % 2 == 0)
    return np.where(stripe, 0.30, 0.24)[..., None] * np.array([0.9, 0.8, 0.75])


def scene(r, rigid, shadow, skin):
    # rooms (rigid path): floor, back wall
    r.plane(rigid, [0, 1, 0], EYE, lambda p: (np.abs(p[..., 0]) < 6000) & (p[..., 2] > 60) & (p[..., 2] < 12000), floor_col)
    r.plane(rigid, [0, 0, 1], 12000.0, lambda p: (np.abs(p[..., 0]) < 6000) & (p[..., 1] < EYE) & (p[..., 1] > EYE - 3500), wall_col)
    # the game's shadow (shadow path): an ellipse on the floor behind-left of the feet, darkening, no depth write
    r.plane(shadow, [0, 1, 0], EYE - 0.5,
            lambda p: (((p[..., 0] + 420.0) / 480.0) ** 2 + ((p[..., 2] - (FIG_Z + 300.0)) / 380.0) ** 2) < 1.0,
            None, write=False, blend=0.45)
    # the body (skinned path): shoes, legs, torso, head
    top = EYE - FIG_H
    for sx in (-1, 1):
        x0 = sx * 70.0
        r.box(skin, (x0 - 45, EYE - 70, FIG_Z - 120), (x0 + 45, EYE, FIG_Z + 60), (0.75, 0.15, 0.1))   # shoes (red)
        r.box(skin, (x0 - 42, EYE - 820, FIG_Z - 40), (x0 + 42, EYE - 70, FIG_Z + 40), (0.25, 0.32, 0.55))  # legs
    r.box(skin, (-150, EYE - 1420, FIG_Z - 70), (150, EYE - 800, FIG_Z + 70), (0.85, 0.85, 0.8))  # torso
    r.box(skin, (-70, top, FIG_Z - 70), (70, EYE - 1440, FIG_Z + 70), (0.8, 0.65, 0.55))         # head


def label(img, text):
    d = ImageDraw.Draw(img)
    d.rectangle([0, 0, img.width, 22], fill=(0, 0, 0))
    d.text((6, 5), text, fill=(255, 255, 255))
    return img


def main():
    m = matrices()
    W, H = 960, 540
    shots = []
    # vanilla 4:3 with the game's bars (the 4:3 frame 720 x 540, bars 51 / 68 of 448 rows)
    r = Raster(720, 540)
    scene(r, m['vanilla43'], m['vanilla43'], m['vanilla43'])  # (one camera, no shift: all paths alike)
    van = r.image()
    d = ImageDraw.Draw(van)
    t, b = round(540 * m['bar_top'] / 448.0), round(540 * m['bar_bot'] / 448.0)
    d.rectangle([0, 0, 720, t - 1], fill=(0, 0, 0))
    d.rectangle([0, 540 - b, 720, 540], fill=(0, 0, 0))
    shots.append(label(van, 'vanilla 4:3, the game\'s bars (reference)'))
    for tag, rig, sha in (('v3.62', 'rigid_v362', 'shadow_v362'), ('v3.63', 'rigid_v363', 'shadow_v363')):
        r = Raster(W, H)
        scene(r, m[rig], m[sha], m['skin'])
        shots.append(label(r.image(), 'No Bars 16:9 (2560x1440 scaled), %s: shift %+.4f %s' % (
            tag, m['shift'], 'in bodies only' if tag == 'v3.62' else 'in bodies, rooms and shadows')))
    # 1:1 detail of the feet (2560x1440 scale: 36 px offset), x3 nearest
    details = []
    for tag, rig, sha in (('v3.62', 'rigid_v362', 'shadow_v362'), ('v3.63', 'rigid_v363', 'shadow_v363')):
        # the feet's rows at 2560x1440: where the skinned shoes' soles project (x 0, y EYE, z FIG_Z)
        p = np.array([0.0, EYE, FIG_Z, 1.0]) @ m['skin']
        cy = int(round((1.0 - p[1] / p[3]) * 0.5 * 1440))
        r = Raster(2560, 1440, (1280 - 240, cy - 150, 480, 270))
        scene(r, m[rig], m[sha], m['skin'])
        crop = r.image().resize((960, 540), Image.NEAREST)
        details.append(label(crop, '%s: the feet at 2560x1440, 1:1 x2 (the shift = %.1f px)' % (tag, m['shift'] * 720.0)))
    sheet = Image.new('RGB', (720 + 960 * 2 + 40, 540 * 2 + 30), (20, 20, 20))
    sheet.paste(shots[0], (10, 10))
    sheet.paste(shots[1], (740, 10))
    sheet.paste(shots[2], (740 + 970, 10))
    sheet.paste(details[0], (740, 560))
    sheet.paste(details[1], (740 + 970, 560))
    d = ImageDraw.Draw(sheet)
    note = ['v3.63 FT363: cut-scene feet. Schematic scene (no game art); matrices from ws363_test --dump.',
            'Rooms / floor / wall: the rigid path (0x41D240 div 7). Shadow: 0x41D240 div 1.9. Figure: the skinned path',
            '(projB x flipY). v3.62: the shift only in the figure -> drawn %.1f px lower, the floor covers its shoes.' % (m['shift'] * 720.0),
            'v3.63: the same shift in all three -> the shoes on the floor; the picture is the vanilla one between the bars.',
            'Special filters: nothing new is drawn; Thermal / Spirit / Night Vision / Night Mono see the frame as drawn.']
    for i, s in enumerate(note):
        d.text((14, 570 + 18 * i), s, fill=(230, 230, 230))
    path = os.path.join(OUT, 'ft363_feet_preview.png')
    sheet.save(path)
    print('%s: %dx%d' % (path, sheet.width, sheet.height))


if __name__ == '__main__':
    main()
