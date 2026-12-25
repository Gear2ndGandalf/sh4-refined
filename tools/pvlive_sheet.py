"""v3.86 PV2: contact sheet of Preview Live (src\\pvlive.inc + pvfog.inc) in a drawn room with a true depth and lamps.

    py -3.10 -I tools\\pvlive_sheet.py OUT_DIR        (after test\\build_pvfog_test.cmd: it runs test\\out\\pvfog_test.exe still)

BEFORE = play's own frame, the pause's picture as it was shown until now (tools\\dof_fog_preview386.py: play's fog slices, the light grid
under them, its glow). AFTER = the page's picture out of the DLL's own code on the software device of the test. Depth of field, Darkness,
Bloom and the filters' grades are put on both by the projects' offline models (dof_preview_sheet, dark_mockup, dof_fog_preview386), in the
page's order: fog, glow, depth of field, Darkness, Bloom, filter. A MODEL, not a capture.
"""
import os
import struct
import subprocess
import sys

import numpy as np
from PIL import Image, ImageDraw

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import dof_fog_preview386 as D  # noqa: E402
import dof_preview_sheet as B  # noqa: E402
from dark_mockup import dark  # noqa: E402

EXE = os.path.join(HERE, '..', 'test', 'out', 'pvfog_test.exe')
OUT = sys.argv[1]
os.makedirs(OUT, exist_ok=True)
B.read_sim(B.SIM) if not hasattr(B, 'RAMPS') else None
W, H = D.W, D.H
SC = D.STRONG
LV = {'Off': 0, 'Low': 1, 'Medium': 2, 'High': 3, 'Ultra': 4, 'Thick': 5}
COL = {n: i for i, n in enumerate(D.COL_NAMES)}


def room(path, heat):
    g = D.render_geo(SC, SC['cam'], 1)
    cam = g['cam']
    f = np.array([1.0, -1.0, 1.0])  # the game's y points down
    ax = [cam.right * f, cam.up * f, cam.fwd * f]
    pos = cam.pos * f
    V = np.zeros((4, 4))
    for j, a in enumerate(ax):
        V[:3, j], V[3, j] = a, -(pos @ a)
    V[3, 3] = 1
    n, fa = 5.0, 50000.0
    P = np.zeros((4, 4))
    P[0, 0], P[1, 1], P[2, 2], P[2, 3], P[3, 2] = 1 / (cam.th * cam.asp), 1 / cam.th, -n / (fa - n), 1, fa * n / (fa - n)
    off = D.dolly_off(SC['cam'])
    foot, head = np.array([0, 0, 0.0]) + off, np.array([0, 2 * D.CHEST[1] * 0.75, 0.0]) + off
    fp, hp = cam.project(foot), cam.project(head)
    img = np.repeat(g['heat'][..., None], 3, 2) if heat else g['col']
    img = np.round(np.clip(img, 0, 1) * 255) / 255
    dep = np.where(np.isfinite(g['depth']), g['depth'], 0)
    with open(path, 'wb') as o:
        o.write(struct.pack('<3i', W, H, len(SC['lamps'])))
        o.write(V.astype('<f4').tobytes() + P.astype('<f4').tobytes())
        o.write(np.array([*(foot * f), g['pw'], fp[0], fp[1], hp[0], hp[1]], '<f4').tobytes())
        for p, c, i, _ in SC['lamps']:
            o.write(np.array([*(np.array(p, float) * f), 1.0, *(np.array(c) * min(i, D.GRID_LEVEL_MAX))], '<f4').tobytes())
        o.write(img.astype('<f4').tobytes() + dep.astype('<f4').tobytes())
    return g


FIL = {'none': 0, 'nv': 5, 'mono': 6, 'thermal': 7, 'spirit': 8}


def live(baked, page, spec='none', dof=0, scatter=0, style='Simple', tag=[0]):
    """baked, page: (level, density, colour)"""
    tag[0] += 1
    cx = int(style == 'Complex')
    rb = os.path.join(OUT, 'room_heat.bin' if spec == 'thermal' else 'room.bin')
    p = os.path.join(OUT, 'p%d' % tag[0])
    a = [LV[baked[0]], baked[1], COL[baked[2]], scatter, cx, LV[page[0]], page[1], COL[page[2]], scatter, cx, 0, 0, FIL[spec], dof]
    r = subprocess.run([EXE, 'still', rb, p] + [str(x) for x in a], capture_output=True, text=True)
    if r.returncode:
        sys.exit('the still failed: %s %s' % (a, r.stdout[-300:]))
    px = np.fromfile(p + '.raw', np.uint8).reshape(H, W, 4)[:, :, [2, 1, 0]].astype(np.float32) / 255
    idx = np.fromfile(p + '.idx', np.uint8).reshape(H, W).astype(np.int32) if os.path.exists(p + '.idx') else None
    for e in ('.raw', '.idx'):
        if os.path.exists(p + e):
            os.remove(p + e)
    return px, idx, r.stdout.strip().splitlines()[-1]


def play(level, spec='none', scatter=0, style='Simple'):
    c = D.cfg_of(SC, 'v386', level[0], level[1], style, colour=level[2], scatter=scatter, ground=0, spec=spec)
    img, info = D.compose(SC, c)
    return info['raw'].astype(np.float32), info


def look(px, fog=None, bloom='medium', drk=None, spec='none', dof=None, idx=None):
    if idx is not None and dof is not None:
        px = B.render(px, B.levels(px), idx, dof)
    if drk:
        px = dark(px, drk)
    if spec == 'none' and bloom != 'off':
        px = D.bloom_on(px, bloom, fog or (0.0, 0.0))
    return D.grade(px, spec, 7) if spec != 'none' else px


def hold(level):
    c = D.cfg_of(SC, 'v386', level[0], level[1], 'Simple', colour=level[2], scatter=0, ground=0)
    return D.fog_hold(c, D.compose(SC, c)[1]['plan'])


room(os.path.join(OUT, 'room.bin'), 0)
g = room(os.path.join(OUT, 'room_heat.bin'), 1)
clean = D.grid_passes(np.round(np.clip(g['col'], 0, 1) * 255) / 255, *g['grid'])
HB, HW, OFF = ('High', 2, 'Black'), ('High', 2, 'White'), ('Off', 2, 'White')
T = []


def add(name, px):
    T.append((name, np.clip(px, 0, 1)))


def diff(a, b):
    d = np.abs(a - b).max(2)
    return 'mean %.4f, 99 %% %.3f, worst %.3f' % (np.abs(a - b).mean(), np.percentile(d, 99), d.max())


b, _ = play(HW)
add('BEFORE: pause in Fog High White; page says Off: the old Live', look(b, hold(HW)))
px, _, s = live(HW, OFF)
print('Off over a White High pause:', s, '| against the frame play draws with Fog Off:', diff(px, clean))
add('AFTER: the same pause, Fog Off', look(px))
px, _, s = live(HW, HB)
print('High Black over it:', s, '| against play:', diff(px, play(HB)[0]))
add('AFTER: Fog High Black', look(px))
px, _, s = live(('Off', 2, 'Black'), HW)
print('High White over a clear pause:', s, '| against play:', diff(px, play(HW)[0]))
add('AFTER: Fog High White', look(px, hold(HW)))
add('PLAY in Fog High White (the target)', look(play(HW)[0], hold(HW)))
px, _, s = live(OFF, HB, scatter=2)
print('High Black, Scatter High:', s, '| against play:', diff(px, play(HB, scatter=2)[0]))
add('AFTER: Fog High Black, Scatter High', look(px))
px, _, s = live(OFF, ('Thick', 3, 'Black'), style='Complex')
print('Thick Black Complex:', s, '| against play:', diff(px, play(('Thick', 3, 'Black'), style='Complex')[0]))
add('AFTER: Fog Thick Black, Complex', look(px))
px, idx, s = live(HB, HB, dof=3)
add('AFTER: Depth of Field High, Fog High Black', look(px, idx=idx, dof=2))
print('depth of field High:', s)
px, _, s = live(HW, OFF)
add('AFTER: Darkness Low, Fog Off', look(px, drk='Low'))
add('AFTER: Darkness Pitch Black, Fog Off', look(px, drk='Pitch Black'))
px, _, s = live(HW, HB)
add('AFTER: Darkness Pitch Black, Fog High Black', look(px, drk='Pitch Black'))
px, _, s = live(HB, HW)
add('AFTER: Darkness Low, Fog High White', look(px, hold(HW), drk='Low'))
for spec, nm, drk in (('thermal', 'Thermal', None), ('spirit', 'Spirit', 'Low'), ('nv', 'Night Vision', None), ('mono', 'Night Mono', None)):
    st = 'Complex' if spec == 'spirit' else 'Simple'
    px, _, s = live(HW, HB, spec=spec, style=st)
    print(nm, s, '| against play:', diff(px, play(HB, spec, style=st)[0]))
    add('AFTER: %s, Fog High Black, Darkness%s' % (nm, ' Low' if drk else ' set: lifted here'), look(px, drk=drk, spec=spec))
tw, th = 640, 360
im = Image.new('RGB', (4 * (tw + 8) + 8, (len(T) + 3) // 4 * (th + 28) + 8), (24, 24, 24))
dr = ImageDraw.Draw(im)
for i, (n, a) in enumerate(T):
    x, y = 8 + i % 4 * (tw + 8), 8 + i // 4 * (th + 28)
    im.paste(Image.fromarray((a * 255 + 0.5).astype(np.uint8)).resize((tw, th), Image.LANCZOS), (x, y + 20))
    dr.text((x + 2, y + 4), '%d  %s' % (i + 1, n), fill=(235, 235, 235))
im.save(os.path.join(OUT, 'sheet.png'))
for f in ('room.bin', 'room_heat.bin'):
    os.remove(os.path.join(OUT, f))
print(im.size, 'mean luma:', ', '.join('%d %.3f' % (i + 1, float((a @ D.np.array([.299, .587, .114])).mean())) for i, (n, a) in enumerate(T)))
