"""dof_fog_preview386.py - v3.86 LT: dof_fog_preview3841.py with the game's REAL light grid (see "v3.86 LT" below).
- light_grid = 0x433550's weight and 0x433910's bytes per lamp (near sum range 1200, far sum range 4000), grid_passes = 0x433C70's two
  passes; the old stand-in (gaussian, hard split at 1200, always drawn dimmed) could not show that the dimming never ran in the game.
- modes: v3850 = what v3.84.0 .. v3.85.0 really drew (the fog's curve, the grid undimmed, Scatter flat); v3841 = what v3.84.1 meant
  (the two sums dimmed, Scatter from undimmed cells, its old caps); v386 = each lamp x T^2 at its own depth, Scatter from those cells
  with the fog's albedo and the new caps (all read from src/foglit_sim.h).
- hair z is ON by default (the game: the transparent list writes depth for every texel with alpha >= 1, staging/v3841in/NOTES_CORE.md
  section 1); with --hairz 0 her head is gone in thick fog, which is this tool's old stand-in, not the mod.
- v3.86 BL: --blooms DIR: Bloom over White / Grey / Black fog, before | after post_sim.h's PpFogGuard (every bloom still here has it).
- --bloom low|medium|high|ultra puts post_sim.h's Bloom on top (the blur is one gaussian). --lights DIR writes the v3.86 sheets.

dof_fog_preview3841.py - v3.84.1 PREV2: an offline fog preview that tries to REPRODUCE the user's three v3.84.0 faults
(A: dark clear disc, B: Item Shine stars over the fog, C: hard player cut-out) and shows the v3.84.1 plan's model beside them.

A MODEL, not a game capture. Run:  py -3.10 tools/dof_fog_preview3841.py --all       (numpy + Pillow; py -3.12 here has none)
Single still:  --mode v3840|v3841|off --scene S1|S2|S3 --fog High --density High --style Complex [--cam p25] [--veil 0.25]
               [--hairz 0|1] [--sil 0|1] [--filter none|nv|mono|thermal|spirit] --out file.png

What it is:
- a software renderer with a real per-pixel view depth (ray casting, numpy, 960 x 540): a room (tiled floor, walls, pipes,
  pillars, a far staircase, two doors, ceiling), lamps with simple diffuse shading, and the game's light grid as 17 x 12 screen
  points carrying two glow sums (near 1200 / far 4000 range), bilinear over the screen, ADDED after the fog (as 0x4EFBDC);
- a jointed body (capsules / ellipsoids: shoes, tapered calves, thighs, hips, torso, shoulders, arms, hands, neck, face) about
  330 high, each part with its own depth, and a HAIR part (cap round the back of the head + a fall to the shoulders) blended
  over the scene with depth write switchable (default OFF: INV_FOG2 C's favoured reading);
- the fog as real slice planes: every slice blends where the scene depth is beyond it (ZFUNC GREATER, reversed depth), each
  blend rounded to 8 bits (so banding shows if it exists);
- v3840 = today's logic: FogPlanM masked ramp (tables parsed from src/fog_sim.h), FogCplxTop + span^0.5 for Complex, the stencil
  mark as screen box (FogMaskCorners / FogMaskBottom) x depth band (FogMaskBand), FogSliceTest (slices nearer than the band's
  back skip her mark), uniform FogGridDim(aTop), Scatter's FogLitColour, Item Shine stars added AFTER the fog, blind to it;
- v3841 = the BUILT curve (sbCORE src\\fog_sim.h FogCurveMake / FogCurveAt / FogCurveInv / FogCurvePlan, tables parsed from it):
  flat veil across [pw - F, pw + B], slices at equal steps of the stacked alpha (32 .. 36), no mask, grid near sum x (1 - a(pw)),
  far sum x (1 - a(pw + B + 2L)), Scatter capped (foglit_sim.h), Item Shine stars x (1 - a) x (1 - 0.6 top). --port-dump FILE writes
  the numbers the port check compares with the C code. Camera 'dNNN' = camera fixed, her view depth NNN (dolly strip).
"""
import argparse
import math
import os
import re
import sys

import numpy as np
from PIL import Image, ImageDraw, ImageFilter, ImageFont

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
SRC_DIR = os.environ.get('SH4_FOG_SRC') or os.path.join(ROOT, 'src')  # v3.89 FA: it reads and draws v3.86 .. v3.88's fog: give it such a tree's src
SRC = open(os.path.join(SRC_DIR, 'fog_sim.h'), encoding='utf-8').read()
SRC_LIT = open(os.path.join(SRC_DIR, 'foglit_sim.h'), encoding='utf-8').read()
SRC_SPR = open(os.path.join(SRC_DIR, 'fogsprite_sim.h'), encoding='utf-8').read()
W, H = 960, 540
FOV_Y = 0.9  # radians per screen height (fog_sim.h FOG_CPLX_FOV: SH4's view about 50 degrees)


def arr(src, name):
    m = re.search(r'%s\[[A-Za-z0-9_]*\]\s*=\s*\{([^}]*)\}' % re.escape(name), src)
    if not m:
        raise SystemExit('no array ' + name)
    return [float(t.strip().rstrip('fu')) for t in m.group(1).split(',') if t.strip()]


def hexarr(src, name):
    m = re.search(r'%s\[[A-Za-z0-9_]*\]\s*=\s*\{([^}]*)\}' % re.escape(name), src)
    if not m:
        raise SystemExit('no array ' + name)
    return [int(t.strip().rstrip('u'), 0) for t in m.group(1).split(',') if t.strip()]


def define(src, name):
    m = re.search(r'#define\s+%s\s+(-?[0-9.]+)f?' % name, src)
    if not m:
        raise SystemExit('no define ' + name)
    return float(m.group(1))


# ---------------------------------------------------------------- v3.84.0: read from src/fog_sim.h, src/foglit_sim.h
LEVELS = ['Off', 'Low', 'Medium', 'High', 'Ultra', 'Thick']
DENS = ['Low', 'Medium', 'High', 'VeryHigh', 'Closest']  # the game's names; PLAN_3841's L table calls them Lowest .. Closest
DENS_ALIAS = {'lowest': 0, 'low': 0, 'medium': 1, 'high': 2, 'veryhigh': 3, 'very high': 3, 'vhigh': 3, 'closest': 4}
MAXA, START, SPAN, TOPM = arr(SRC, 'kFogMaxA'), arr(SRC, 'kFogStart'), arr(SRC, 'kFogSpan'), arr(SRC, 'kFogTopM')
ULTRA_K, THICK_K = define(SRC, 'FOG_ULTRA_K'), define(SRC, 'FOG_THICK_K')
M_MIN_W, M_SPAN_MIN = define(SRC, 'FOG_M_MIN_W'), define(SRC, 'FOG_M_SPAN_MIN')
M_HALF, M_TOP, M_ANKLE, M_BOT_MAX = define(SRC, 'FOG_M_HALF'), define(SRC, 'FOG_M_TOP'), define(SRC, 'FOG_M_ANKLE'), define(SRC, 'FOG_M_BOT_MAX')
M_CHEST, M_FRONT, M_BACK, M_KEEP = define(SRC, 'FOG_M_CHEST'), define(SRC, 'FOG_M_FRONT'), define(SRC, 'FOG_M_BACK'), define(SRC, 'FOG_M_KEEP_K')
N_SL, N_SL_M = int(define(SRC, 'FOG_SLICES')), int(define(SRC, 'FOG_SLICES_M'))
C_SPAN_P, C_NLO, C_GAIN, C_CAP = define(SRC, 'FOG_CPLX_SPAN_P'), define(SRC, 'FOG_CPLX_NLO'), define(SRC, 'FOG_CPLX_GAIN'), define(SRC, 'FOG_CPLX_THICK_CAP')
GR_FLOOR, GR_ABOVE, GR_FALL = arr(SRC, 'kFogGrFloorK'), arr(SRC, 'kFogGrAboveK'), arr(SRC, 'kFogGrFallH')
GR_B8MAX = int(define(SRC, 'FOG_GR_B8_MAX'))
SPEC_K, CPLX_SPEC_K = arr(SRC, 'kFogSpecK'), arr(SRC, 'kFogCplxSpecK')
SPEC_RGB, COL_RGB = hexarr(SRC, 'kFogSpecRgb'), hexarr(SRC, 'kFogColRgb')
COL_NAMES = ['World', 'Grey', 'White', 'Black', 'Brown', 'Green', 'Blue', 'Red']
WORLD_SUBWAY = int(re.search(r'case 2: return (0x[0-9A-Fa-f]+)u', SRC).group(1), 16)  # FogWorldRgb stage 2 (Subway)
WORLD_STAGE = {n: int(re.search(r'case %d: return (0x[0-9A-Fa-f]+)u' % n, SRC).group(1), 16) for n in range(2, 8)}  # v3.86 BW
WORLD_NAME = {2: 'Subway', 3: 'Forest', 4: 'Water Prison', 5: 'Building', 6: 'Apartment', 7: 'Hospital'}
LIT_K, LIT_SPEC = arr(SRC_LIT, 'kFogLitK'), arr(SRC_LIT, 'kFogLitSpecK')
LIT_WN, LIT_WF, LIT_GAIN = define(SRC_LIT, 'FOG_LIT_W_NEAR'), define(SRC_LIT, 'FOG_LIT_W_FAR'), define(SRC_LIT, 'FOG_LIT_GAIN')
GRID_KN, GRID_KF = define(SRC_LIT, 'FOG_GRID_K_NEAR'), define(SRC_LIT, 'FOG_GRID_K_FAR')
SPECS = ['none', 'nv', 'thermal', 'spirit', 'ir']  # FOGX_*; 'mono' = Night Mono (same fog as NV, grey grade)

# ---------------------------------------------------------------- v3.84.1: the BUILT curve (sbCORE\src\fog_sim.h, parsed at run time)
CRV_N, CRV_N_MAX = int(define(SRC, 'FOG_CRV_N')), int(define(SRC, 'FOG_SLICES_MAX'))
CRV_STEP, CRV_STEP_CAP = define(SRC, 'FOG_CRV_STEP'), define(SRC, 'FOG_CRV_STEP_CAP')
CRV_N_HALF, CRV_STEP_CAP_HALF = int(define(SRC, 'FOG_CRV_N_HALF')), define(SRC, 'FOG_CRV_STEP_CAP_HALF')   # fix round 1 R2
ANC_MIN, ANC_MAX = define(SRC, 'FOG_ANC_MIN'), define(SRC, 'FOG_ANC_MAX')                                  # fix round 1 R1
SHINE_MUTE, SPR_SKIP, SPR_MINSIZE = define(SRC_SPR, 'FOG_SHINE_MUTE'), define(SRC_SPR, 'FOG_SPR_SKIP'), define(SRC_SPR, 'FOG_SPR_MINSIZE')
CRV_VEIL_MAX = define(SRC, 'FOG_CRV_VEIL_MAX')
CAP_ON = True   # False draws the round-2 curve (no vCap rise), only for the round 2 | round 3 comparison still
CAP_W0, CAP_SPAN, CAP_TOPK = define(SRC, 'FOG_CAP_W0'), define(SRC, 'FOG_CAP_SPAN'), define(SRC, 'FOG_CAP_TOPK')   # fix round 1c (FOG_CAP_RATE 0.25 / s not modelled)
VEIL_K, CRV_L = arr(SRC, 'kFogVeilK'), arr(SRC, 'kFogCrvL')
CRV_SLOPE, CRV_NEAR_P, CRV_CLOSE = define(SRC, 'FOG_CRV_SLOPE_MAX'), define(SRC, 'FOG_CRV_NEAR_P'), define(SRC, 'FOG_CRV_CLOSE')
CRV_F0, CRV_B0, CRV_H, CRV_FAR_E = define(SRC, 'FOG_CRV_F0'), define(SRC, 'FOG_CRV_B0'), define(SRC, 'FOG_CRV_H'), define(SRC, 'FOG_CRV_FAR_E')
LIT_CAP, LIT_SPEC_CAP = arr(SRC_LIT, 'kFogLitCap'), arr(SRC_LIT, 'kFogLitSpecCap')
V41_LIT_CAP = [0.0, 0.60, 0.85]                 # v3.84.1's caps (mode v3841)
LIT_ALB0, LIT_ALB1, LIT_TOP = define(SRC_LIT, 'FOG_LIT_ALB0'), define(SRC_LIT, 'FOG_LIT_ALB1'), define(SRC_LIT, 'FOG_LIT_TOP')   # v3.86 LT
LAMP_LEN_K = define(SRC_LIT, 'FOG_LAMP_LEN_K')
SRC_POST = open(os.path.join(SRC_DIR, 'post_sim.h'), encoding='utf-8').read()
BLOOM = dict(zip(('off', 'low', 'medium', 'high', 'ultra'), [tuple(float(x.strip(' f')) for x in t.split(',')) for t in re.findall(
    r'\{ ([0-9.f, ]+) \}', re.search(r'kPpBloom\[PPB_N\] = \{(.*?)\n\};', SRC_POST, re.S).group(1))]))
PP_FOG_PALE = define(SRC_POST, 'PP_FOG_PALE')  # v3.86 BL
CRV_MODES = ('v3841', 'v3850', 'v386')          # the modes that draw v3.84.1's curve
V41_VEIL_MAX = CRV_VEIL_MAX                     # --veil overrides it (the built value 0.25)
V41_GRID_FAR_L = 2.0                            # FogGridFactors: the far sum x (1 - a(pw + B + 2 L)) (the 2 is in the code, not a #define)
V41_PW_FALLBACK = define(SRC, 'FOG_PW_FALLBACK')
V41_SIL_BACK = 40.0                             # SIL (not built): slices with w > pw + this skip her silhouette
V41_STAR_MIN, V41_STAR_SKIP = SPR_MINSIZE, SPR_SKIP   # Item Shine: x (1 - a) x (1 - FOG_SHINE_MUTE top) (0.53), size >= 35 %, skipped below 0.03

# ---------------------------------------------------------------- stand-in numbers (not from the code)
GRID_LEVEL_MAX = 2.5 # lamp intensity -> the grid colour's boost (the rooms' p90; the data: median 1.0, max 3.75)
A_FAR, A_NEAR = 2 * 0x10 / 255, 2 * 0x36 / 255  # 0x433C70: pass 0 (far sum) blends at 0x10 x 2, pass 1 (near sum) adds at 0x36 x 2
HAIR_A = 0.9         # the hair's blend alpha


def lk(level):
    return ULTRA_K if level == 4 else THICK_K if level == 5 else 1.0


def rgb(u):
    return np.array([(u >> 16) & 255, (u >> 8) & 255, u & 255], float) / 255.0


def norm(v):
    v = np.asarray(v, float)
    return v / np.linalg.norm(v)


# ---------------------------------------------------------------- camera
class Cam:
    def __init__(self, name, pos, fwd):
        self.name = name
        self.pos = np.asarray(pos, float)
        self.fwd = norm(fwd)
        self.right = norm(np.cross([0.0, 1.0, 0.0], self.fwd))
        self.up = np.cross(self.fwd, self.right)
        self.th = math.tan(FOV_Y / 2)
        self.asp = W / H
        xn = (np.arange(W) + 0.5) / W * 2 - 1
        yn = 1 - (np.arange(H) + 0.5) / H * 2
        self.xs = (xn * self.th * self.asp)[None, :].repeat(H, 0)
        self.ys = (yn * self.th)[:, None].repeat(W, 1)
        d = self.fwd[None, None, :] + self.xs[..., None] * self.right + self.ys[..., None] * self.up
        self.dz = 1.0 / np.linalg.norm(d, axis=2)  # view depth per unit of ray length
        self.D = (d * self.dz[..., None]).reshape(-1, 3)
        self.pitch = math.asin(max(-1.0, min(1.0, -self.fwd[1])))

    def project(self, p):
        v = np.asarray(p, float) - self.pos
        z = v @ self.fwd
        sx = (v @ self.right) / z / (self.th * self.asp)
        sy = (v @ self.up) / z / self.th
        return (sx + 1) / 2 * W, (1 - sy) / 2 * H, z


CHEST = np.array([0.0, M_CHEST, 0.0])


def dolly_off(name):
    """'dNNN': her offset (world z) so that her view depth is NNN with the camera fixed (the level camera)"""
    if re.fullmatch(r'd\d+', name):
        return np.array([0.0, 0.0, (float(name[1:]) - 650.0) / math.cos(math.radians(6))])
    return np.zeros(3)


def make_cam(name):
    pit = {'level': 6, 'p25': 25, 'p45': 45, 'close': 8, 'front': 6}.get(name, 6)
    dist = 380.0 if name == 'close' else 650.0
    p = math.radians(pit)
    sgn = -1.0 if name == 'front' else 1.0
    fwd = np.array([0.0, -math.sin(p), sgn * math.cos(p)])
    return Cam(name, CHEST - fwd * dist, fwd)


# ---------------------------------------------------------------- ray / shape intersections (O: one point, D: N x 3 unit)
INF = np.inf


def hit_plane(O, D, n, d):
    n = np.asarray(n, float)
    den = D @ n
    with np.errstate(divide='ignore', invalid='ignore'):
        t = (d - O @ n) / den
    t[~(t > 1e-3)] = INF
    return t, np.broadcast_to(n, D.shape)


def hit_box(O, D, lo, hi):
    lo, hi = np.asarray(lo, float), np.asarray(hi, float)
    with np.errstate(divide='ignore', invalid='ignore'):
        inv = 1.0 / np.where(np.abs(D) < 1e-12, 1e-12, D)
    t1, t2 = (lo - O) * inv, (hi - O) * inv
    tmin, tmax = np.minimum(t1, t2), np.maximum(t1, t2)
    tn, tf = tmin.max(1), tmax.min(1)
    t = np.where((tf >= tn) & (tn > 1e-3), tn, INF)
    ax = tmin.argmax(1)
    nrm = np.zeros_like(D)
    nrm[np.arange(len(D)), ax] = -np.sign(D[np.arange(len(D)), ax])
    return t, nrm


def hit_ell(O, D, c, r, clip=None, cull=False):
    c, r = np.asarray(c, float), np.asarray(r, float)
    oc, dn = (O - c) / r, D / r
    a = (dn * dn).sum(1)
    b = dn @ oc
    cc = oc @ oc - 1
    h = b * b - a * cc
    ok = h >= 0
    sq = np.sqrt(np.where(ok, h, 0))
    t0, t1 = (-b - sq) / a, (-b + sq) / a
    if clip is None:
        t = np.where(ok & (t0 > 1e-3), t0, INF)
    else:
        p0, p1 = O + D * t0[:, None], O + D * t1[:, None]
        v0, v1 = ok & (t0 > 1e-3) & clip(p0 - c), ok & (t1 > 1e-3) & clip(p1 - c)
        t = np.where(v0, t0, INF if cull else np.where(v1, t1, INF))  # cull: no inner (back-facing) surface
    p = O + D * np.where(np.isfinite(t), t, 0)[:, None]
    nrm = (p - c) / (r * r)
    nrm /= np.linalg.norm(nrm, axis=1, keepdims=True) + 1e-12
    return t, nrm


def hit_sphere(O, D, c, r):
    oc = O - c
    b = D @ oc
    h = b * b - (oc @ oc - r * r)
    t = -b - np.sqrt(np.where(h >= 0, h, 0))
    return np.where((h >= 0) & (t > 1e-3), t, INF)


def hit_cap(O, D, a, b, r):
    a, b = np.asarray(a, float), np.asarray(b, float)
    ba, oa = b - a, O - a
    baba, baoa, oaoa = ba @ ba, ba @ oa, oa @ oa
    bard, rdoa = D @ ba, D @ oa
    A = baba - bard * bard
    B = baba * rdoa - baoa * bard
    C = baba * oaoa - baoa * baoa - r * r * baba
    h = B * B - A * C
    with np.errstate(divide='ignore', invalid='ignore'):
        t = (-B - np.sqrt(np.where(h >= 0, h, 0))) / A
    y = baoa + t * bard
    tc = np.where((h >= 0) & (np.abs(A) > 1e-9) & (y > 0) & (y < baba) & (t > 1e-3), t, INF)
    t = np.minimum(tc, np.minimum(hit_sphere(O, D, a, r), hit_sphere(O, D, b, r)))
    p = O + D * np.where(np.isfinite(t), t, 0)[:, None]
    hh = np.clip(((p - a) @ ba) / baba, 0, 1)
    nrm = (p - (a + ba * hh[:, None])) / r
    nrm /= np.linalg.norm(nrm, axis=1, keepdims=True) + 1e-12
    return t, nrm


# ---------------------------------------------------------------- the room and the body (world units, y up, her feet at 0)
def room_prims():
    P = []
    P += [('plane', ((0, 1, 0), 0.0), 'floor'), ('plane', ((0, -1, 0), -700.0), 'ceil'),
          ('plane', ((1, 0, 0), -900.0), 'wall'), ('plane', ((-1, 0, 0), -900.0), 'wall'),
          ('plane', ((0, 0, -1), -3800.0), 'wall'), ('plane', ((0, 0, 1), -2200.0), 'wall')]
    for z in (350.0, 1350.0, 2350.0):
        for x in (-560.0, 560.0):
            P.append(('box', ((x - 40, 0, z - 40), (x + 40, 700, z + 40)), 'pillar'))
    for i in range(14):
        P.append(('box', ((-220, 0, 2960 + 60 * i), (220, 32 * (i + 1), 3800)), 'stair'))
    P += [('box', ((-260, 0, 2900), (-220, 470, 3800)), 'pillar'), ('box', ((220, 0, 2900), (260, 470, 3800)), 'pillar'),
          ('box', ((-75, 448, 3786), (75, 660, 3800)), 'door'), ('box', ((884, 0, 1600), (900, 235, 1770)), 'door'),
          ('cap', ((-875, 470, -2150), (-875, 470, 3750), 26.0), 'pipe'), ('cap', ((875, 400, -2150), (875, 400, 3750), 20.0), 'pipe'),
          ('cap', ((-875, 330, -2150), (-875, 330, 3750), 14.0), 'pipe')]
    return P


# INFERRED stand-in: her head mesh is face in front + hair behind (no opaque scalp under the hair), backface culled. With
# FACE_CLIP = None the whole skull is opaque and writes depth under the hair (then hair z off cannot fog her head)
FACE_CLIP, HEAD_CULL = (lambda q: q[:, 2] > 2.0), True
SKIN, DRESS, SHOE, HAIRC = (0.60, 0.44, 0.36), (0.13, 0.08, 0.09), (0.07, 0.06, 0.06), (0.32, 0.16, 0.09)


def _shift(kind, args, off):
    if not off.any():
        return args
    a = list(args)
    if kind == 'ell':
        a[0] = tuple(np.add(a[0], off))
    elif kind == 'cap':
        a[0], a[1] = tuple(np.add(a[0], off)), tuple(np.add(a[1], off))
    return tuple(a)


def body_prims():
    """her parts (facing +z, her back to the level camera); 'heat' = the thermal value of the part"""
    P = []
    for s in (-1.0, 1.0):
        P += [('ell', ((s * 11, 7, 8), (7.5, 8, 17)), 'shoe', SHOE),
              ('cap', ((s * 11, 6, -4), (s * 11, 15, -3), 4.0), 'shoe', SHOE),          # the heel
              ('cap', ((s * 12, 13, -2), (s * 12, 32, -1), 4.3), 'leg', SKIN),          # ankle (the taper)
              ('cap', ((s * 12, 32, -1), (s * 13, 56, 0), 6.5), 'leg', SKIN),           # lower calf
              ('cap', ((s * 13, 52, 0), (s * 14, 90, 0), 10.0), 'leg', SKIN),           # calf
              ('cap', ((s * 14, 90, 0), (s * 17, 158, 0), 15.0), 'leg', SKIN),          # thigh
              ('cap', ((s * 36, 258, 0), (s * 41, 200, -1), 7.5), 'arm', SKIN),         # upper arm
              ('cap', ((s * 41, 200, -1), (s * 43, 142, 3), 6.0), 'arm', SKIN),         # forearm
              ('ell', ((s * 43, 130, 4), (4.5, 10, 4)), 'arm', SKIN)]                   # hand
    P += [('ell', ((0, 168, 0), (33, 32, 21)), 'torso', DRESS),                        # hips / skirt
          ('ell', ((0, 218, 0), (29, 50, 17)), 'torso', DRESS),                        # torso
          ('cap', ((-30, 262, 0), (30, 262, 0), 9.0), 'torso', SKIN),                  # shoulders
          ('cap', ((0, 262, 0), (0, 286, 1), 7.0), 'neck', SKIN),
          ('ell', ((0, 303, 3), (18, 25, 21), FACE_CLIP, HEAD_CULL), 'head', SKIN)]   # the face (opaque): the front shell only
    return P


def hair_prims():
    """the hair: a cap round the back and top of the head (clipped in front of her ears) and a fall to her shoulders"""
    return [('ell', ((0, 306, -1), (22, 29, 24)), lambda q: q[:, 2] < 6.0),
            ('ell', ((0, 266, -11), (21, 30, 9)), lambda q: q[:, 1] > -26.0)]


def albedo(name, p, n, base):
    N = len(p)
    if name == 'floor':
        ix, iz = np.floor(p[:, 0] / 110), np.floor(p[:, 2] / 110)
        hsh = np.modf(np.sin(ix * 12.9898 + iz * 78.233) * 43758.5453)[0]
        f = 0.82 + 0.3 * np.abs(hsh)
        fx, fz = p[:, 0] / 110 - ix, p[:, 2] / 110 - iz
        grout = (np.minimum(np.minimum(fx, 1 - fx), np.minimum(fz, 1 - fz)) < 0.035)
        return np.array([0.34, 0.37, 0.40])[None] * (f * np.where(grout, 0.5, 1.0))[:, None]
    if name == 'wall':
        u = p[:, 0] + p[:, 2]
        f = 0.85 + 0.15 * np.sin(u / 37.0) * np.sin(p[:, 1] / 53.0) + 0.1 * (np.mod(u, 320) < 8)
        return np.array([0.33, 0.31, 0.28])[None] * f[:, None]
    if name == 'stair':
        top = n[:, 1] > 0.5
        return np.where(top[:, None], np.array([0.46, 0.43, 0.39])[None], np.array([0.26, 0.24, 0.22])[None])
    col = {'ceil': (0.18, 0.18, 0.19), 'pillar': (0.40, 0.38, 0.35), 'door': (0.26, 0.15, 0.08), 'pipe': (0.32, 0.26, 0.20)}
    return np.broadcast_to(np.array(col.get(name, base if base is not None else (0.4, 0.4, 0.4)), float), (N, 3))


def shade(p, n, alb, lamps, amb):
    acc = np.full((len(p), 3), amb)
    for pos, col, inten, rad in lamps:
        v = np.asarray(pos, float) - p
        d = np.linalg.norm(v, axis=1)
        nl = np.clip((n * v).sum(1) / (d + 1e-9), 0, 1)
        acc += np.asarray(col)[None] * (inten * nl / (1 + (d / rad) ** 2))[:, None]
    return alb * acc


def irradiance(p, n, lamps):
    e = np.zeros(len(p))
    for pos, col, inten, rad in lamps:
        v = np.asarray(pos, float) - p
        d = np.linalg.norm(v, axis=1)
        e += inten * np.clip((n * v).sum(1) / (d + 1e-9), 0, 1) / (1 + (d / rad) ** 2)
    return e


def light_grid(cam, lamps, T=None):
    """the game's light grid (12 rows x 17 columns of screen points): each lamp's colour x weight into the near and the far sum, the
    bytes min(230, 80 sqrt(sum)) x (1, 0.9, 0.77). T(w): the fog's transmittance at a lamp's depth (v3.86 LT: colour x T^2)"""
    xs = np.linspace(-1, 1, 17) * cam.th * cam.asp
    ys = np.linspace(1, -1, 12) * cam.th
    d = cam.fwd[None, None] + xs[None, :, None] * cam.right + ys[:, None, None] * cam.up
    d /= np.linalg.norm(d, axis=2, keepdims=True)
    near, far = np.zeros((12, 17, 3)), np.zeros((12, 17, 3))
    for pos, col, inten, rad in lamps:
        v = np.asarray(pos, float) - cam.pos
        ln = np.linalg.norm(v)
        u = v / ln
        dot, cr = d @ u, np.linalg.norm(np.cross(np.broadcast_to(u, d.shape), d), axis=2)
        c = np.asarray(col) * min(inten, GRID_LEVEL_MAX)
        if T is not None:
            c = c * T(max(float(v @ cam.fwd), LAMP_LEN_K * ln)) ** 2
        for rng, out in ((1200.0, near), (4000.0, far)):
            a = min(1.0, rng / ln)
            att = a * a - 0.15 if rng == 1200.0 else a + 0.5
            if att <= 0:
                continue
            t = np.clip(1 - 1.5 * cr * (ln / rng + 1), 0, None)
            out += np.where((dot > 0) & (t > 0), np.minimum(t * t * att, 1), 0)[..., None] * c
    g = np.array([1.0, 0.9, 0.77])
    return np.minimum(80 * np.sqrt(near), 230) * g, np.minimum(80 * np.sqrt(far), 230) * g


def grid_passes(img, near, far):
    """0x433C70: the far bytes blended (SRCALPHA / INVSRCALPHA), the near bytes added (SRCALPHA / ONE); the 2D batch doubles colour"""
    img = img * (1 - A_FAR) + np.minimum(2 * grid_up(far), 255) / 255 * A_FAR
    return np.minimum(img + np.minimum(2 * grid_up(near), 255) / 255 * A_NEAR, 1.0)


def bloom_look(level, hold=(0.0, 0.0)):
    """v3.86 BL: post_sim.h PpFogGuard: the look (th, gain, k) under pale fog of brightness c at strength a (hold = (c, a))"""
    th, gain, k, _ = BLOOM[level]
    c, a = hold
    if a > 0 and c > th and k > 0:
        th += min(a, 1.0) * (min(c, 1.0) - th)
    return th, gain, k


def fog_hold(cfg, plan):
    """v3.86 BL: post_sim.h PpFogAmount: (c, a) of the fog drawn; a = 0 for the dark colours (World: by its stage's tint)"""
    c = float(fog_colour(cfg) @ np.array([0.299, 0.587, 0.114]))
    return c, (min(plan['top'], 1.0) if plan and c >= PP_FOG_PALE else 0.0)


def bloom_on(img, level, hold=(0.0, 0.0)):
    """post_sim.h's Bloom: B = sat((m - th) gain), blurred, frame + k B - frame k B (one gaussian for the whole down / up chain)"""
    th, gain, k = bloom_look(level, hold)
    if k <= 0:
        return img
    b = Image.fromarray((np.clip((img - th) * gain, 0, 1) * 255).astype('uint8')).filter(ImageFilter.GaussianBlur(22))
    b = np.asarray(b) / 255.0
    return np.clip(img + k * b - img * k * b, 0, 1)


def grid_up(g):
    """bilinear over the screen (the 17 x 12 vertex colours of the strips)"""
    xi, yi = np.linspace(0, 16, W), np.linspace(0, 11, H)
    x0, y0 = np.minimum(xi.astype(int), 15), np.minimum(yi.astype(int), 10)
    fx, fy = (xi - x0)[None, :, None], (yi - y0)[:, None, None]
    a = g[y0][:, x0] * (1 - fx) + g[y0][:, x0 + 1] * fx
    b = g[y0 + 1][:, x0] * (1 - fx) + g[y0 + 1][:, x0 + 1] * fx
    return a * (1 - fy) + b * fy


GEO_CACHE = {}
BULB = np.array([1.0, 0.95, 0.80])  # v3.86 BL: the colour of a lit lamp's body


def render_geo(scene, camname, hairz):
    key = (scene['name'], camname, hairz)
    if key in GEO_CACHE:
        return GEO_CACHE[key]
    cam = make_cam(camname)
    O, D = cam.pos, cam.D
    N = len(D)
    t = np.full(N, INF)
    nrm = np.zeros((N, 3))
    idx = np.full(N, -1)
    off = dolly_off(camname)
    prims = [(k, a, nm, None, False) for k, a, nm in room_prims()] + [(k, _shift(k, a, off), nm, c, True) for k, a, nm, c in body_prims()]
    for i, (kind, args, nm, c, isb) in enumerate(prims):
        if kind == 'plane':
            ti, ni = hit_plane(O, D, *args)
        elif kind == 'box':
            ti, ni = hit_box(O, D, *args)
        elif kind == 'ell':
            ti, ni = hit_ell(O, D, *args)
        else:
            ti, ni = hit_cap(O, D, *args)
        m = ti < t
        t[m], idx[m] = ti[m], i
        nrm[m] = ni[m]
    p = O + D * t[:, None]
    col = np.zeros((N, 3))
    heat = np.zeros(N)
    lamps, amb = scene['lamps'], scene['amb']
    body = np.zeros(N, bool)
    for i, (kind, args, nm, c, isb) in enumerate(prims):
        m = idx == i
        if not m.any():
            continue
        al = albedo(nm, p[m], nrm[m], c)
        col[m] = shade(p[m], nrm[m], al, lamps, amb)
        if isb:
            body[m] = True
            heat[m] = 1.0 if c == SKIN else 0.86
        else:
            heat[m] = 0.10 + 0.12 * np.clip(irradiance(p[m], nrm[m], lamps), 0, 1.5)
    for pos, rad in scene.get('bulbs', []):  # v3.86 BL: a lamp's own body (a lit shade): bright by itself, with depth
        ti = hit_sphere(O, D, np.asarray(pos, float), rad)
        m = ti < t
        t[m], col[m], heat[m] = ti[m], BULB, 0.5
        body[m] = False
    depth = t * cam.dz.reshape(-1)
    # the hair: blended over whatever is nearer than it, depth write switchable
    th = np.full(N, INF)
    hn = np.zeros((N, 3))
    for kind, args, clip in hair_prims():
        ti, ni = hit_ell(O, D, *_shift('ell', args, off), clip=clip)
        m = ti < th
        th[m] = ti[m]
        hn[m] = ni[m]
    hm = th < t
    if hm.any():
        ph = O + D[hm] * th[hm, None]
        hcol = shade(ph, hn[hm], np.broadcast_to(np.array(HAIRC), (hm.sum(), 3)), lamps, amb)
        col[hm] = col[hm] * (1 - HAIR_A) + hcol * HAIR_A
        heat[hm] = heat[hm] * (1 - HAIR_A) + 0.7 * HAIR_A
        if hairz:
            depth[hm] = th[hm] * cam.dz.reshape(-1)[hm]
    floor = np.zeros(N, bool)
    floor[idx == 0] = True
    g = dict(cam=cam, col=col.reshape(H, W, 3), heat=heat.reshape(H, W), depth=depth.reshape(H, W),
             body=body.reshape(H, W), hair=hm.reshape(H, W), her=(body | hm).reshape(H, W), floor=floor.reshape(H, W),
             pw=float((CHEST + off - cam.pos) @ cam.fwd), grid=light_grid(cam, lamps),
             hslope=(cam.D[:, 1] / cam.dz.reshape(-1)).reshape(H, W))  # world height = cam y + hslope x view depth
    GEO_CACHE[key] = g
    return g


# ---------------------------------------------------------------- the plans
def ease_inv(y):
    return 0.5 - math.sin(math.asin(1 - 2 * y) / 3)


def ramp(maxA, start, span, n):
    """fog_sim.h FogRampPlan"""
    maxA = min(maxA, 0.99)
    w = [start * span ** ease_inv((i + 0.5) / n) for i in range(n)]
    a = [maxA * (i + 1) / n for i in range(n)]
    b8, keep = [], 1.0
    for i in range(n):
        want = 1 - (1 - a[i]) / keep if keep > 1e-6 else 0
        v = int(min(255, max(0, want * 255 + 0.5)))
        b8.append(v)
        keep *= 1 - v / 255
    return dict(w=w, a=a, b8=b8, start=start, top_w=start * span)


def cplx_top(level):
    return min(MAXA[level] * C_GAIN, MAXA[level + 1] if level + 1 < len(MAXA) else C_CAP)


def plan3840(level, dens, k, cplx):
    """fog_sim.h FogPlanM with her mask (8-bit stencil, the normal case)"""
    if level <= 0 or k <= 0:
        return None
    n = N_SL_M if 3 <= level <= 5 else N_SL
    s = max(M_MIN_W, START[dens] * lk(level))
    top = max(TOPM[dens] * lk(level), s * M_SPAN_MIN)
    span = top / s
    if cplx:
        span **= C_SPAN_P
    return ramp((cplx_top(level) if cplx else MAXA[level]) * min(k, 1), s, span, n)


def ease_t(t):
    t = np.clip(t, 0.0, 1.0)
    return t * t * (3.0 - 2.0 * t)


def ease_inv_c(y):
    if not y > 0.0:
        return 0.0
    if y >= 1.0:
        return 1.0
    return 0.5 - math.sin(math.asin(1.0 - 2.0 * y) / 3.0)


def plan3841(level, dens, k, cplx, pw, pitch, thermal=False, veil_max=V41_VEIL_MAX, A=None, half=False):
    """fog_sim.h FogCurveMakeA + FogCurveBase + FogCurveAt + FogCurveInv + FogCurvePlan, line for line (fix rounds 1 / 1b).
    A = the anchor: None = settled (FogCurveMake: clamp(pw, 450, 900), no player -> 650); a number = given explicitly (the dolly
    'lagging' strip; outside 450 .. 900 -> 650 as the code). half = the GPU ladder's half level (24 slices, cap 0.0449).
    k = the eased strength x the filter's k (thermal arg is unused: Thermal's halving is its k 0.5 on top AND veil)"""
    if level <= 0 or not k > 0:
        return None
    k = min(k, 1.0)
    top0 = min(cplx_top(level) if cplx else MAXA[level], 0.99)
    s_ = min(abs(math.sin(pitch)), 1.0)
    ok = pw > 0 and pw < 1e6
    if A is None:
        A = min(max(pw if ok else V41_PW_FALLBACK, ANC_MIN), ANC_MAX)
    A = A if ANC_MIN <= A <= ANC_MAX else V41_PW_FALLBACK
    pl = ok
    pw = pw if pl else A
    F, B = CRV_F0 + CRV_H * s_, CRV_B0 + CRV_H * s_
    top = top0 * k
    v = min(top0 * VEIL_K[dens], veil_max)
    veil0 = v * k * float(ease_t((A - F) / CRV_CLOSE))
    L = max(CRV_L[dens] * lk(level), (top - veil0) / CRV_SLOPE)
    cap = pl and pw >= A
    wa = A - F

    def base(w, sh):
        w = np.asarray(w, float)
        u = w - F - B if sh else w
        with np.errstate(invalid='ignore', over='ignore'):
            near = veil0 * ease_t(u / wa) ** CRV_NEAR_P
            far = veil0 + (top - veil0) * (1.0 - np.exp(-((w - A - B) if sh else (u - wa)) / L))
        return np.where(u > 0, np.where(u < wa, near, far), 0.0)

    veil = float(base(pw - F, 0)) if (pl and not cap) else veil0
    veil = min(veil, veil0)
    if cap and CAP_ON:   # fix round 1c: FogCurveMakeA's vCap = v x (1 + smooth((pw - W0) / SPAN)), settled (the 0.25 / s rate limit is NOT modelled),
        # then FogCurveApplyCap: at most 0.9 top (never below v), at most v + SLOPE x (pw - A)
        vc = veil0 * (1.0 + float(ease_t((pw - CAP_W0) / CAP_SPAN)))
        lim = CAP_TOPK * top
        if vc > lim:
            vc = lim if lim > veil0 else veil0
        veil = min(vc, veil0 + CRV_SLOPE * (pw - A))

    def at(w):
        w = np.asarray(w, float)
        if not pl:
            return base(w, 0)
        front = np.minimum(base(w, 0), veil0)
        if cap and veil > veil0:   # 1c: the gentle rise from v at A - F to vCap at pw - F
            front = np.where(w > wa, veil0 + (veil - veil0) * ((w - wa) / (pw - A)), front)
        behind = veil + (top - veil) * (1.0 - np.exp(-(w - pw - B) / L)) if cap else base(w, 1)
        out = np.where(w >= pw - F, np.where(w <= pw + B, veil, behind), front)
        return np.where(w > 0, out, 0.0)

    def inv(y):
        sh = pl and y > veil
        if cap:   # 1c: the three branches of FogCurveInv
            if y > veil:
                r = (y - veil) / (top - veil) if top > veil else 0.0
                r = min(max(r, 0.0), 0.999999)
                return pw + B - L * math.log(1.0 - r)
            if y > veil0:
                return wa + (y - veil0) / (veil - veil0) * (pw - A)
            return wa * ease_inv_c((y / veil0) ** (1.0 / CRV_NEAR_P)) if veil0 > 0.0 else wa
        if y <= veil0 and veil0 > 0.0 and not (sh and cap):
            return wa * ease_inv_c((y / veil0) ** (1.0 / CRV_NEAR_P)) + ((F + B) if sh else 0.0)
        r = (y - veil0) / (top - veil0) if top > veil0 else 0.0
        r = min(max(r, 0.0), 0.999999)
        return ((pw if cap else A) + B if sh else wa) - L * math.log(1.0 - r)

    wfar = ((pw if cap else A) + B + CRV_FAR_E * L) if pl else (A - F + CRV_FAR_E * L)
    afar = float(at(wfar))
    if not afar > 0.002:
        return None
    n = CRV_N_HALF if half else CRV_N
    if not half:
        n = max(n, int(math.ceil(afar / CRV_STEP)))
    n = min(n, CRV_N_MAX)
    stepcap = CRV_STEP_CAP_HALF if half else CRV_STEP_CAP
    w = [inv(afar * (i + 0.5) / n) for i in range(n)]
    a = [afar * (i + 1) / n for i in range(n)]
    b8, keep = [], 1.0
    for i in range(n):
        want = 1.0 - (1.0 - a[i]) / keep if keep > 1e-6 else 0.0
        b = int(min(255.0, max(0.0, want * 255.0 + 0.5)))
        while b > 0 and keep * b / 255.0 > stepcap:
            b -= 1
        b8.append(b)
        keep *= 1.0 - b / 255.0
    return dict(w=w, a=a, b8=b8, veil=veil, veil0=veil0, top=top, L=L, pw=pw, F=F, B=B, A=A, cap=cap, afar=afar, at=at, n=n, half=half)


# ---------------------------------------------------------------- noise (Complex) and the ground factor
def _noise_tex(seed):
    r = np.random.default_rng(seed).random((256, 256))
    f = np.fft.fft2(r)
    ky, kx = np.meshgrid(np.fft.fftfreq(256), np.fft.fftfreq(256), indexing='ij')
    f *= np.exp(-(kx ** 2 + ky ** 2) / (2 * 0.018 ** 2))
    v = np.real(np.fft.ifft2(f))
    return (v - v.min()) / (v.max() - v.min())


NOISE = [_noise_tex(0x5348), _noise_tex(0x344B)]


def nsample(tex, u, v):
    u, v = u * 256, v * 256
    x0, y0 = np.floor(u).astype(int), np.floor(v).astype(int)
    fx, fy = u - x0, v - y0
    x0, y0 = x0 & 255, y0 & 255
    x1, y1 = (x0 + 1) & 255, (y0 + 1) & 255
    return (tex[y0, x0] * (1 - fx) + tex[y0, x1] * fx) * (1 - fy) + (tex[y1, x0] * (1 - fx) + tex[y1, x1] * fx) * fy


def ground_k(level, h):
    if level <= 0:
        return np.ones_like(h)
    t = np.clip(np.where(h > 0, h / GR_FALL[level], 0), 0, 1)
    e = t * t * (3 - 2 * t)
    return GR_ABOVE[level] + (GR_FLOOR[level] - GR_ABOVE[level]) * (1 - e)


def ground_a(b8, k):
    """fog_sim.h FogGroundA per pixel (b8 scalar, k array) -> 0..255"""
    v = np.floor(b8 * k + 0.5)
    raised = np.where(v > GR_B8MAX, max(b8, GR_B8MAX), v)
    return np.where(k > 1, raised, np.minimum(v, 255)).astype(float)


# ---------------------------------------------------------------- the mark (v3840): screen box x depth band
def mask3840(g):
    cam = g['cam']
    feet = np.zeros(3)
    dx, dz = feet[0] - cam.pos[0], feet[2] - cam.pos[2]
    dist = math.hypot(dx, dz)
    rx, rz = (dz / dist, -dx / dist) if dist > 1 else (1.0, 0.0)
    eyeH = cam.pos[1] - feet[1]
    bot = min(max(M_ANKLE, eyeH * M_BACK / (dist + M_BACK)), M_BOT_MAX)
    xs, ys = [], []
    for i in range(8):
        sd = M_HALF if i & 1 else -M_HALF
        c = (feet[0] + rx * sd, M_TOP if i & 4 else bot, feet[2] + rz * sd)
        x, y, _ = cam.project(c)
        xs.append(x)
        ys.append(y)
    x0, x1, y0, y1 = int(max(0, min(xs))), int(min(W, max(xs) + 1)), int(max(0, min(ys))), int(min(H, max(ys) + 1))
    box = np.zeros((H, W), bool)
    box[y0:y1, x0:x1] = True
    wc = g['pw']
    front, back = wc - M_FRONT, wc + M_BACK
    d = g['depth']
    return box & (d >= front) & (d < back), back, bot, (x0, y0, x1, y1)


# ---------------------------------------------------------------- the frame
def fog_colour(cfg):
    spec = cfg['spec']
    sidx = SPECS.index('nv' if spec == 'mono' else spec)
    if sidx:
        return rgb(SPEC_RGB[sidx])
    c = cfg['colour']
    return rgb(WORLD_STAGE[cfg.get('stage', 2)]) if c == 'World' else rgb(COL_RGB[COL_NAMES.index(c)])


def spec_k(cfg):
    spec = 'nv' if cfg['spec'] == 'mono' else cfg['spec']
    s = SPECS.index(spec)
    return CPLX_SPEC_K[s] if cfg['style'] == 'Complex' else SPEC_K[s]


def lit_fog(cfg, base, Lpx, mode):
    """foglit_sim.h FogLitColour per pixel; v3841: s = min(k x t, min(capScatter, capFilter)) (v3840: the clamp 1)"""
    spec = 'nv' if cfg['spec'] == 'mono' else cfg['spec']
    si = SPECS.index(spec)
    k = LIT_K[cfg['scatter']] * LIT_SPEC[si] * LIT_GAIN
    cap = 1.0 if mode not in CRV_MODES else min((LIT_CAP if mode == 'v386' else V41_LIT_CAP)[cfg['scatter']], LIT_SPEC_CAP[si])
    if k <= 0 or not cap > 0 or mode == 'v3850':
        return np.broadcast_to(base, Lpx.shape).copy()
    if spec == 'nv':
        y = Lpx @ np.array([0.299, 0.587, 0.114])
        t = y[..., None] * ((base / base.max()) if base.max() > 0 else np.ones(3))[None, None]
    else:
        t = Lpx
    if mode == 'v386':  # x the albedo, the soft shoulder, never past FOG_LIT_TOP
        k *= min(1.0, LIT_ALB0 + LIT_ALB1 * float(base @ np.array([0.299, 0.587, 0.114])))
        capc = np.maximum(np.minimum(cap, np.where(base < LIT_TOP, (LIT_TOP - base) / np.maximum(1 - base, 1e-6), 0)), 1e-6)
        return base + (1 - base) * capc * (1 - np.exp(-k * t / capc))
    return base + (1 - base) * np.clip(k * t, 0, cap)


def compose(scene, cfg):
    """cfg: mode, level, dens, style, colour, scatter, ground, spec, cam, hairz, sil, veil -> (image H x W x 3, info)"""
    g = render_geo(scene, cfg['cam'], cfg['hairz'])
    cam, depth, pw = g['cam'], g['depth'], g['pw']
    mode, spec = cfg['mode'], cfg['spec']
    thermal = spec == 'thermal'
    img = np.repeat(g['heat'][..., None], 3, 2) if thermal else g['col'].copy()
    img = np.round(np.clip(img, 0, 1) * 255) / 255
    near, far = g['grid']
    k = spec_k(cfg)
    cplx = cfg['style'] == 'Complex'
    info = dict(pw=pw)
    plan = None
    if mode == 'v3840':
        plan = plan3840(cfg['level'], cfg['dens'], k, cplx)
    elif mode in CRV_MODES:
        plan = plan3841(cfg['level'], cfg['dens'], k, cplx, pw, cam.pitch, False, cfg['veil'], cfg.get('anchor'), cfg.get('half', False))
    info['plan'] = plan
    alpha_map = np.zeros((H, W))  # the stacked fog alpha each pixel got (for the stars / metrics)
    if plan and mode == 'v386':
        near, far = light_grid(cam, scene['lamps'], lambda w: 1 - float(plan['at'](w)))
    if plan:
        base = fog_colour(cfg)
        Lpx = np.clip((LIT_WN * grid_up(near) + LIT_WF * grid_up(far)) / 255, 0, 1)  # last frame's bytes (v386: the lamps already dimmed)
        fcol = np.repeat((base @ np.array([0.299, 0.587, 0.114])) * np.ones((H, W, 1)), 3, 2) if thermal else lit_fog(cfg, base, Lpx, mode)
        if mode == 'v3840':
            marked, backW, bot, boxr = mask3840(g)
            info.update(mask=marked, backW=backW, bot=bot, box=boxr)
        keep = np.ones((H, W))
        for i, (w, b8) in enumerate(zip(plan['w'], plan['b8'])):
            pas = depth > w
            if mode == 'v3840' and w < backW and not (w < pw * M_KEEP):
                pas &= ~marked
            if mode in CRV_MODES and cfg['sil'] and w > pw + V41_SIL_BACK:
                pas &= ~g['her']
            if cfg['ground'] > 0:
                h = cam.pos[1] + g['hslope'] * w
                a8 = ground_a(b8, ground_k(cfg['ground'], h))
            else:
                a8 = np.full((H, W), float(b8))
            a = a8 / 255
            if cplx:
                u, v = cam.xs * w / 900.0, cam.ys * w / 900.0
                n0 = nsample(NOISE[0], u + 0.37 * i, v + 0.11 * i)
                n1 = nsample(NOISE[1], 0.7 * u - 0.21 * i + 0.5, 0.7 * v + 0.29 * i)
                m = (C_NLO + (1 - C_NLO) * n0) * (C_NLO + (1 - C_NLO) * n1)  # the built strip noise (NLO .. 1 per stage), both modes
                a = np.minimum(a * m, np.maximum(a, GR_B8MAX / 255))
            a = np.where(pas, a, 0)
            img = img * (1 - a[..., None]) + fcol * a[..., None]
            img = np.round(np.clip(img, 0, 1) * 255) / 255
            keep *= 1 - a
        alpha_map = 1 - keep
        if mode == 'v3840':
            dn = dfar = 1 - plan['a'][-1] * GRID_KN
            dfar = 1 - plan['a'][-1] * GRID_KF
        else:
            dn = 1 - float(plan['at'](pw))
            dfar = 1 - float(plan['at'](pw + plan['B'] + V41_GRID_FAR_L * plan['L']))
            if mode != 'v3841':
                dn = dfar = 1.0  # v3850: the hook refused itself; v386: the cells carry it
        info.update(dimN=dn, dimF=dfar)
    else:
        dn = dfar = 1.0
        info.update(dimN=1.0, dimF=1.0)
    if not thermal:  # the light grid (0x4EFBDC) adds its glow AFTER the fog, unfogged
        img = grid_passes(img, near * dn, far * dfar)
    info['alpha'] = alpha_map
    # Item Shine (0x4EFBFD): additive four-point stars after the fog
    stars = []
    for j, sp in enumerate(scene.get('stars', [])):
        x, y, z = cam.project(sp)
        if z <= 1 or not (0 <= x < W and 0 <= y < H):
            continue
        f = 1.0
        if mode in CRV_MODES and plan:
            f = (1 - float(plan['at'](z))) * (1 - SHINE_MUTE * min(plan['top'], 1.0))
            if f < V41_STAR_SKIP:
                stars.append((x, y, z, 0.0))
                continue
        Lr = 13000.0 / z
        draw_star(img, x, y, Lr, np.array([1.0, 0.93, 0.78]) * (0.6 if thermal else 1.0), 1.25 * f, 0.35 + 0.5 * j,
                  max(f, V41_STAR_MIN) if mode in CRV_MODES else 1.0)
        stars.append((x, y, z, f))
    info['stars'] = stars
    img = np.clip(img, 0, 1)
    info['raw'] = img
    if cfg.get('bloom', 'off') != 'off' and spec == 'none':
        info['hold'] = fog_hold(cfg, plan) if cfg.get('hold', True) else (0.0, 0.0)  # v3.86 BL (hold False: the picture before it)
        img = bloom_on(img, cfg['bloom'], info['hold'])
    if spec != 'none':
        img = grade(img, spec, cfg.get('seed', 7))
    return img, info


def draw_star(img, sx, sy, Lr, col, gain, spin, shrink):
    R = int(Lr * 1.3) + 4
    x0, x1, y0, y1 = max(0, int(sx) - R), min(W, int(sx) + R + 1), max(0, int(sy) - R), min(H, int(sy) + R + 1)
    if x0 >= x1 or y0 >= y1:
        return
    yy, xx = np.mgrid[y0:y1, x0:x1]
    u, v = xx + 0.5 - sx, yy + 0.5 - sy
    cs, sn = math.cos(spin), math.sin(spin)
    ul, vl = u * cs + v * sn, -u * sn + v * cs
    L = Lr * shrink

    def ray(a, b, ln, wd):
        return np.exp(-np.abs(b) / wd) * np.clip(1 - np.abs(a) / max(ln, 1e-3), 0, 1) ** 2

    s = 1.6 * (ray(ul, vl, L, 1.0) + ray(vl, ul, L, 1.0))
    ud, vd = (ul + vl) / math.sqrt(2), (ul - vl) / math.sqrt(2)
    s += 0.6 * (ray(ud, vd, 0.4 * L, 0.8) + ray(vd, ud, 0.4 * L, 0.8))
    r = np.hypot(u, v)
    s += 1.2 * np.exp(-(r / (0.12 * Lr + 1.5)) ** 2) + 0.25 * np.exp(-(r / (0.45 * Lr)) ** 2)
    img[y0:y1, x0:x1] += s[..., None] * col[None, None] * gain


def grade(img, spec, seed):
    """rough looks of the special filters (stand-ins, not the screenfx shaders)"""
    lum = img @ np.array([0.299, 0.587, 0.114])
    rng = np.random.default_rng(seed)
    if spec in ('nv', 'mono'):
        gl = np.clip(lum * 1.45 + 0.03 + rng.normal(0, 0.035, lum.shape), 0, 1)
        return np.stack([gl * 0.25, gl, gl * 0.3], 2) if spec == 'nv' else np.stack([gl, gl, gl], 2)
    if spec == 'thermal':
        pts = [(0.0, (0.02, 0.0, 0.10)), (0.25, (0.25, 0.0, 0.55)), (0.5, (0.85, 0.08, 0.15)), (0.7, (1.0, 0.5, 0.0)),
               (0.88, (1.0, 0.92, 0.2)), (1.0, (1.0, 1.0, 1.0))]
        xs = [p[0] for p in pts]
        return np.stack([np.interp(lum, xs, [p[1][c] for p in pts]) for c in range(3)], 2)
    if spec == 'spirit':
        m = img * 0.2 + lum[..., None] * 0.8
        return np.clip((0.33 + 0.62 * m) * np.array([0.92, 0.97, 1.05]), 0, 1)
    return img


# ---------------------------------------------------------------- scenes
SCENES = {
    'S1': dict(name='S1', cam='p25', amb=0.05, colour='Black', scatter=2, ground=1,
               lamps=[((0, 560, 3250), (1.0, 0.72, 0.42), 2.6, 1000), ((140, 650, 150), (0.75, 0.80, 0.90), 0.8, 650),
                      ((-650, 380, 1600), (0.9, 0.7, 0.5), 0.5, 500)],
               runs=[('High', 'High', 'Complex'), ('Medium', 'Medium', 'Complex')]),
    'S2': dict(name='S2', cam='level', amb=0.02, colour='Black', scatter=2, ground=1,
               lamps=[((-600, 260, 650), (1.0, 0.68, 0.42), 0.9, 450)],
               stars=[(-175, 4, -240), (-215, 4, -110), (-255, 4, 200)],
               runs=[('Thick', 'Closest', 'Simple')]),
    'S3': dict(name='S3', cam='level', amb=0.05, colour='World', scatter=2, ground=1,
               lamps=[((0, 600, 1400), (1.0, 0.62, 0.30), 1.6, 900), ((0, 560, 3250), (1.0, 0.70, 0.40), 1.8, 900),
                      ((300, 520, -150), (1.0, 0.70, 0.45), 0.7, 600)],
               runs=[('Thick', 'Closest', 'Complex')]),
    # v3.86 LT: a far lamp (w 2110) and a near one; and a lit corridor (a lamp every 900 units, colour 1.0 .. 2.5)
    'L1': dict(name='L1', cam='level', amb=0.05, colour='Black', scatter=0, ground=0,
               lamps=[((-330, 470, 1500), (1.0, 0.72, 0.42), 2.0, 700), ((420, 470, 250), (1.0, 0.8, 0.55), 0.9, 600)],
               runs=[('Thick', 'High', 'Simple')]),
    'L2': dict(name='L2', cam='level', amb=0.03, colour='Black', scatter=0, ground=0,
               lamps=[((-300, 520, 100), (1.0, 0.8, 0.55), 1.0, 600), ((300, 520, 1000), (1.0, 0.8, 0.55), 1.0, 600),
                      ((-300, 520, 1900), (1.0, 0.78, 0.5), 2.0, 700), ((300, 520, 2800), (1.0, 0.75, 0.45), 2.5, 700)],
               runs=[('Thick', 'Closest', 'Complex')]),
}


def cfg_of(scene, mode, fog, dens, style, **kw):
    c = dict(mode=mode, level=LEVELS.index(fog), dens=dens if isinstance(dens, int) else DENS_ALIAS[dens.lower()], style=style,
             colour=scene['colour'], scatter=scene['scatter'], ground=scene['ground'], spec='none', cam=scene['cam'],
             hairz=1, sil=0, veil=V41_VEIL_MAX, anchor=None, half=False, bloom='off')
    c.update(kw)
    return c


def caption(cfg):
    scat = ['Off', 'Low', 'High'][cfg['scatter']]
    grd = ['Off', 'Low', 'High'][cfg['ground']]
    s = '%s | Fog %s x Density %s | %s | Colour %s | Scatter %s | Ground %s | cam %s | hair z %s' % (
        cfg['mode'], LEVELS[cfg['level']], DENS[cfg['dens']], cfg['style'], cfg['colour'], scat, grd, cfg['cam'],
        'on' if cfg['hairz'] else 'off')
    if cfg['mode'] == 'v3841':
        s += ' | sil %s | veilMax %.2f' % ('on' if cfg['sil'] else 'off', cfg['veil'])
    if cfg['spec'] != 'none':
        s += ' | filter ' + cfg['spec']
    return s


# ---------------------------------------------------------------- output
FONT = None


def font(sz):
    for f in ('C:/Windows/Fonts/arial.ttf', 'arial.ttf'):
        try:
            return ImageFont.truetype(f, sz)
        except OSError:
            pass
    return ImageFont.load_default()


def to_im(img):
    return Image.fromarray((np.clip(img, 0, 1) * 255 + 0.5).astype(np.uint8))


def panel(img, text, scale=1.0, sub=''):
    im = to_im(img)
    if scale != 1.0:
        im = im.resize((int(W * scale), int(H * scale)), Image.LANCZOS)
    fs = 13 if scale >= 0.66 else 11
    ch = fs * 2 + 10 + (fs + 4 if sub else 0)
    out = Image.new('RGB', (im.width, im.height + ch), (18, 18, 18))
    out.paste(im, (0, 0))
    d = ImageDraw.Draw(out)
    words, lines, cur = text.split(' | '), [], ''
    for wd in words:
        t = (cur + ' | ' + wd) if cur else wd
        if d.textlength(t, font=font(fs)) > im.width - 10 and cur:
            lines.append(cur)
            cur = wd
        else:
            cur = t
    lines.append(cur)
    if sub:
        lines.append(sub)
    for i, ln in enumerate(lines[:3]):
        d.text((5, im.height + 3 + i * (fs + 3)), ln, fill=(230, 230, 230) if i < 2 else (255, 200, 120), font=font(fs))
    return out


def grid_sheet(panels, cols, title=''):
    cw, chh = panels[0].width, max(p.height for p in panels)
    rows = (len(panels) + cols - 1) // cols
    th = 26 if title else 0
    out = Image.new('RGB', (cw * cols, chh * rows + th), (10, 10, 10))
    if title:
        ImageDraw.Draw(out).text((6, 5), title, fill=(255, 255, 255), font=font(15))
    for i, p in enumerate(panels):
        out.paste(p, ((i % cols) * cw, th + (i // cols) * chh))
    return out


def lum(img):
    return img @ np.array([0.299, 0.587, 0.114])


METRICS = []


def metric(s):
    METRICS.append(s)
    print(s)


def run_all(out):
    os.makedirs(out, exist_ok=True)
    S1, S2, S3 = SCENES['S1'], SCENES['S2'], SCENES['S3']
    # ---- S1: High x High and Medium x Medium Complex, camera pitched 25 down, Black fog, lit far stairs
    pans = []
    for fog, dens, style in S1['runs']:
        row = []
        for mode in ('off', 'v3840', 'v3841'):
            c = cfg_of(S1, mode, fog, dens, style)
            img, inf = compose(S1, c)
            g = render_geo(S1, c['cam'], 0)
            nearfl = g['floor'] & (g['depth'] > 250) & (g['depth'] < 800)
            farr = (g['depth'] > 2600)
            metric('S1 %s x %s %s %s: near floor (w 250..800) lum %.3f, far (w > 2600) lum %.3f, grid dim near %.2f far %.2f' % (
                fog, dens, style, mode, lum(img)[nearfl].mean(), lum(img)[farr].mean(), inf['dimN'], inf['dimF']))
            sub = 'reference: Fog Off' if mode == 'off' else ''
            row.append(panel(img, caption(c), 0.6667, sub))
        pans += row
    grid_sheet(pans, 3, 'S1 (fault A): Fog Off | v3840 (before) | v3841 (after); camera 25 deg down; top row High x High, '
               'bottom Medium x Medium, Complex').save(os.path.join(out, 'S1_before_after.png'))
    # ---- S2: Thick x Closest Simple, a dark place, three Item Shine stars on the floor
    pans = []
    for mode in ('v3840', 'v3841'):
        c = cfg_of(S2, mode, 'Thick', 'Closest', 'Simple')
        img, inf = compose(S2, c)
        for (x, y, z, f) in inf['stars']:
            metric('S2 %s: star at view depth %.0f: fog alpha there %.2f, star factor %.2f, peak lum %.2f' % (
                mode, z, float(inf['plan']['at'](z)) if mode == 'v3841' else ramp_alpha(inf['plan'], z), f,
                lum(img)[max(0, int(y) - 2):int(y) + 3, max(0, int(x) - 2):int(x) + 3].max()))
        pans.append(panel(img, caption(c)))
    grid_sheet(pans, 2, 'S2 (fault B): v3840 (before) | v3841 (after): Item Shine stars drawn additively after the fog').save(
        os.path.join(out, 'S2_before_after.png'))
    # ---- S3: Thick x Closest Complex, World (Subway) colour lit orange by Scatter, level camera from behind
    pans = []
    for mode in ('v3840', 'v3841'):
        c = cfg_of(S3, mode, 'Thick', 'Closest', 'Complex')
        img, inf = compose(S3, c)
        s3_metrics(S3, c, img, inf)
        sub = ''
        if mode == 'v3840':
            sub = 'mask box bottom %.0f above her feet; band back w %.0f; her pw %.0f' % (inf['bot'], inf['backW'], inf['pw'])
        pans.append(panel(img, caption(c), 1.0, sub))
    grid_sheet(pans, 2, 'S3 (fault C): v3840 (before) | v3841 (after), level camera behind her').save(os.path.join(out, 'S3_before_after.png'))
    # ---- S3 from the front (the head test: face opaque, hair without depth)
    pans = []
    for mode in ('v3840', 'v3841'):
        c = cfg_of(S3, mode, 'Thick', 'Closest', 'Complex', cam='front')
        img, inf = compose(S3, c)
        s3_metrics(S3, c, img, inf)
        pans.append(panel(img, caption(c)))
    grid_sheet(pans, 2, 'S3 from the front: v3840 | v3841 (hair z off, sil off)').save(os.path.join(out, 'S3_front_before_after.png'))
    # ---- S3 after: hair depth write off with sil off / on, and hair z on for reference
    pans = []
    for hz, sil in ((0, 0), (0, 1), (1, 0)):
        c = cfg_of(S3, 'v3841', 'Thick', 'Closest', 'Complex', hairz=hz, sil=sil)
        img, inf = compose(S3, c)
        s3_metrics(S3, c, img, inf)
        pans.append(panel(img, caption(c), 0.6667))
    grid_sheet(pans, 3, 'S3 after (v3841): hair z off + sil off | hair z off + sil on | hair z on (reference)').save(
        os.path.join(out, 'S3_after_hair_sil.png'))
    # ---- S3 after under the four special filters
    pans = []
    for spec in ('nv', 'mono', 'thermal', 'spirit'):
        c = cfg_of(S3, 'v3841', 'Thick', 'Closest', 'Complex', spec=spec)
        img, inf = compose(S3, c)
        pl = inf['plan']
        sub = 'k %.2f: top %.2f, veil %.3f' % (spec_k(c), pl['top'], pl['veil']) if pl else 'no fog under this filter'
        pans.append(panel(img, caption(c), 0.6667, sub))
    grid_sheet(pans, 2, 'S3 after (v3841) under Night Vision | Night Mono | Thermal | Spirit Vision (rough looks)').save(
        os.path.join(out, 'S3_after_filters.png'))
    # ---- sweep: v3841, Fog Low .. Thick x Density Low(est) .. Closest, Simple and Complex, level camera, the S3 room
    for style, fn in (('Simple', 'sweep_v3841.png'), ('Complex', 'sweep_v3841_complex.png')):
        pans = []
        for lv in range(1, 6):
            for d in range(5):
                c = cfg_of(S3, 'v3841', LEVELS[lv], d, style)
                img, inf = compose(S3, c)
                pl = inf['plan']
                g = render_geo(S3, 'level', 0)
                her = lum(img)[g['body']].mean()
                ring = ring_mask(g['her'])
                metric('sweep %s %s x %s: veil %.3f top %.2f L %.0f n %d; a(2000) %.2f; her lum %.3f vs the floor round her %.3f' % (
                    style, LEVELS[lv], DENS[d], pl['veil'], pl['top'], pl['L'], pl['n'], float(pl['at'](2000)), her, lum(img)[ring].mean()))
                pans.append(panel(img, '%s x %s' % (LEVELS[lv], DENS[d]), 0.3333))
        grid_sheet(pans, 5, 'v3841 sweep (%s): rows Fog Low .. Thick, columns Density Low(est) .. Closest; World colour, Scatter High, '
                   'Ground Low, level camera' % style).save(os.path.join(out, fn))
    # ---- banding close-up of the floor (after): High x High Simple, Grey fog, level camera, no Scatter / Ground (bare steps);
    # fix round 1 R2: also at the GPU half level (24 slices, drawn step cap 0.0449)
    pans = []
    for half in (False, True):
        for fog, dens in (('High', 'High'), ('Thick', 'Closest')):
            c = cfg_of(S3, 'v3841', fog, dens, 'Simple', colour='Grey', scatter=0, ground=0, half=half)
            img, inf = compose(S3, c)
            crop = img[300:540, 40:520]
            col = lum(img)[300:540, 160]
            steps = np.abs(np.diff(np.round(col * 255)))
            pl = inf['plan']
            st8 = np.diff([0.0] + [1 - np.prod([1 - b / 255.0 for b in pl['b8'][:j + 1]]) for j in range(pl['n'])])
            metric('banding %s %s x %s: n %d, largest drawn step (stack alpha) %.4f, floor column x=160 rows 300..540: largest 8-bit luma step %d, slice depths %s' % (
                'HALF' if half else 'full', fog, dens, pl['n'], st8.max(), steps.max(), ', '.join('%.0f' % w for w in pl['w'][::4])))
            st = np.clip((crop - crop.mean()) * 4 + 0.5, 0, 1)
            pa = to_im(crop).resize((960, 480), Image.NEAREST)
            pb = to_im(st).resize((960, 480), Image.NEAREST)
            out_im = Image.new('RGB', (960, 990), (12, 12, 12))
            out_im.paste(pa, (0, 0))
            out_im.paste(pb, (0, 500))
            ImageDraw.Draw(out_im).text((6, 482), 'above: %s, 2x; below: the same, contrast x4 round the mean' % caption(c)[:150],
                                        fill=(230, 230, 230), font=font(11))
            pans.append(out_im)
    grid_sheet(pans, 2, 'banding close-up of the floor beyond her (v3841, Simple, Grey fog, no Scatter / Ground): top row FULL level (High x High | '
               'Thick x Closest), bottom row HALF level (24 slices)').save(os.path.join(out, 'banding_floor_after.png'))
    # ---- S3 with the camera pitched 45 degrees down
    pans = []
    for mode in ('v3840', 'v3841'):
        c = cfg_of(S3, mode, 'Thick', 'Closest', 'Complex', cam='p45')
        img, inf = compose(S3, c)
        s3_metrics(S3, c, img, inf)
        pans.append(panel(img, caption(c), 0.8))
    grid_sheet(pans, 2, 'S3 camera pitched 45 deg down: v3840 | v3841 (hair z off, sil off)').save(os.path.join(out, 'S3_p45_before_after.png'))
    # ---- S3 with a far camera: her view depth 1500 (the camera fixed, she walked away)
    pans = []
    for mode in ('v3840', 'v3841'):
        c = cfg_of(S3, mode, 'Thick', 'Closest', 'Complex', cam='d1500')
        img, inf = compose(S3, c)
        s3_metrics(S3, c, img, inf)
        pans.append(panel(img, caption(c), 1.0))
    grid_sheet(pans, 2, 'S3 with a FAR camera (her view depth 1500): v3840 | v3841 (hair z off, sil off)').save(os.path.join(out, 'S3_far_pw1500.png'))
    # ---- S3 with a far camera, her view depth 2000, and the far Thick x Closest pair (Simple) at 1500 / 2000
    pans = []
    for mode in ('v3840', 'v3841'):
        c = cfg_of(S3, mode, 'Thick', 'Closest', 'Complex', cam='d2000')
        img, inf = compose(S3, c)
        s3_metrics(S3, c, img, inf)
        pans.append(panel(img, caption(c), 1.0))
    grid_sheet(pans, 2, 'S3 with a FAR camera (her view depth 2000): v3840 | v3841 (hair z off, sil off)').save(os.path.join(out, 'S3_far_pw2000.png'))
    global CAP_ON
    pans = []
    for pwd in (1500, 2000):
        for mode in ('v3840', 'v3841'):
            c = cfg_of(S3, mode, 'Thick', 'Closest', 'Simple', cam='d%d' % pwd)
            img, inf = compose(S3, c)
            s3_metrics(S3, c, img, inf)
            pans.append(panel(img, caption(c), 0.8))
    grid_sheet(pans, 2, 'far camera at Thick x Closest, Simple: before (v3840) | after (v3841); top her depth 1500, bottom 2000').save(
        os.path.join(out, 'far_Thick_Closest_before_after.png'))
    pans = []
    for pwd in (1500, 2000):
        for on in (False, True):
            CAP_ON = on
            c = cfg_of(S3, 'v3841', 'Thick', 'Closest', 'Simple', cam='d%d' % pwd)
            img, inf = compose(S3, c)
            fl = render_geo(S3, c['cam'], 0)
            bd = fl['body']
            metric('far Thick x Closest Simple pw %d %s: fog on her body %.3f (veil %.3f), a(pw-300) %.3f a(pw+B+300) %.3f a(pw+B+1000) %.3f a(3500) %.3f' % (
                pwd, 'round 3 (cap)' if on else 'round 2 (no cap)', inf['alpha'][bd].mean(), inf['plan']['veil'],
                *[float(inf['plan']['at'](x)) for x in (pwd - 300, pwd + inf['plan']['B'] + 300, pwd + inf['plan']['B'] + 1000, 3500)]))
            pans.append(panel(img, 'her depth %d, %s' % (pwd, 'round 3: vCap rise' if on else 'round 2: no cap rise'), 0.8))
    CAP_ON = True
    grid_sheet(pans, 2, 'far camera Thick x Closest Simple: round 2 (no vCap) | round 3 (vCap); top her depth 1500, bottom 2000').save(
        os.path.join(out, 'far_round2_vs_round3.png'))
    # ---- camera dolly strips: the camera fixed, her view depth 300 .. 2000; settled (A = clamp(pw)) and lagging (A stays 650)
    depths = (300, 400, 500, 650, 800, 900, 1200, 2000)
    for fog, dens in (('Thick', 'Closest'), ('High', 'High')):
        for anc in (None, 650.0):
            tag = 'settled' if anc is None else 'lagging'
            frames, infs = [], []
            for dz in depths:
                c = cfg_of(S3, 'v3841', fog, dens, 'Simple', cam='d%d' % dz, anchor=anc)
                img, inf = compose(S3, c)
                frames.append((c, img))
                infs.append(inf)
            gs = [render_geo(S3, 'd%d' % dz, 0) for dz in depths]
            anyher = np.zeros((H, W), bool)
            for g in gs:
                anyher |= g['her']
            for g in gs:
                anyher |= np.roll(g['her'], 12, 0) | np.roll(g['her'], -12, 0) | np.roll(g['her'], 12, 1) | np.roll(g['her'], -12, 1)
            g0 = gs[depths.index(650)]
            regs = {'floor 900..2500': g0['floor'] & (g0['depth'] > 900) & (g0['depth'] < 2500) & ~anyher,
                    'far >2600': (g0['depth'] > 2600) & ~anyher,
                    'near floor 250..700': g0['floor'] & (g0['depth'] > 250) & (g0['depth'] < 700) & ~anyher}
            for rn, mk in regs.items():
                lv = [float(lum(img)[mk].mean()) for c, img in frames]
                al = [float(inf['alpha'][mk].mean()) for inf in infs]
                metric('dolly %s %s x %s Simple region %s (%d px): luma per her depth %s; stacked alpha %s; largest step between neighbours %.3f luma / %.3f alpha' % (
                    tag, fog, dens, rn, int(mk.sum()), ' '.join('%.3f' % x for x in lv), ' '.join('%.3f' % x for x in al),
                    max(abs(np.diff(lv))), max(abs(np.diff(al)))))
            for dz, g, inf in zip(depths, gs, infs):
                pl = inf['plan']
                bd = g['body']
                ab = inf['alpha'][bd]
                lowb = bd & lowpart(g)
                metric('dolly %s %s x %s pw %.0f (A %.0f%s): veil on her %.3f (veil0 %.3f); stacked fog on her body mean %.3f max %.3f (max - veil %+.3f), '
                       'shoes %.3f; a(pw+B+300) %.3f a(pw+B+1000) %.3f a(2000) %.3f a(3500) %.3f; top %.2f L %.0f n %d; grid near x %.2f far x %.2f' % (
                           tag, fog, dens, inf['pw'], pl['A'], ' cap' if pl['cap'] else '', pl['veil'], pl['veil0'], ab.mean(), ab.max(),
                           ab.max() - pl['veil'], inf['alpha'][lowb].mean() if lowb.any() else -1,
                           *[float(pl['at'](x)) for x in (pl['pw'] + pl['B'] + 300, pl['pw'] + pl['B'] + 1000, 2000, 3500)], pl['top'], pl['L'], pl['n'],
                           inf['dimN'], inf['dimF']))
            pans = [panel(img, 'her depth %d | A %.0f | veil %.3f' % (dz, inf['plan']['A'], inf['plan']['veil']), 0.3333) for dz, (c, img), inf in zip(depths, frames, infs)]
            grid_sheet(pans, 4, 'dolly strip, %s (v3841, Simple, S3 room, camera fixed): her view depth %s; %s x %s; anchor A %s' % (
                tag, ', '.join(map(str, depths)), fog, dens, 'clamp(her depth, 450, 900)' if anc is None else 'fixed 650 (lag)')).save(
                os.path.join(out, 'dolly_%s_%s_%s.png' % (fog, dens, tag)))
    # ---- breathing: a(w) at fixed wall depths as her depth pw changes (camera fixed), numbers only
    for fog, dens in (('Thick', 'Closest'), ('High', 'High'), ('Medium', 'Medium')):
        for pw in (500.0, 650.0, 800.0):
            pl = plan3841(LEVELS.index(fog), DENS_ALIAS[dens.lower()], 1.0, False, pw, 0.1)
            metric('breathing %s x %s pw %.0f: a(400) %.2f a(1000) %.2f a(2000) %.2f a(3500) %.2f; grid near x %.2f far x %.2f' % (
                fog, dens, pw, *[float(pl['at'](x)) for x in (400, 1000, 2000, 3500)], 1 - float(pl['at'](pw)),
                1 - float(pl['at'](pw + 2 * pl['L']))))
    return METRICS


PORT_CASES = [(3, 2, 0, 650, 6, 1), (5, 4, 0, 650, 6, 1), (5, 4, 1, 650, 45, 1), (1, 0, 0, 650, 6, 1), (2, 1, 1, 500, 25, 1),
              (4, 3, 0, 800, 6, 1), (3, 4, 0, 380, 8, 1), (5, 2, 1, 1200, 6, 1), (4, 4, 0, 400, 45, 1), (2, 0, 0, 650, 6, 0.6),
              (5, 4, 0, 650, 6, 0.5), (3, 1, 1, 300, 25, 0.35),
              # round 2: six new (pw 300 / 1200 / 2000 at Thick x Closest and High x High), then extras: half level, explicit anchor
              (5, 4, 0, 300, 6, 1), (5, 4, 0, 1200, 6, 1), (5, 4, 0, 2000, 6, 1), (3, 2, 0, 300, 6, 1), (3, 2, 0, 1200, 6, 1), (3, 2, 0, 2000, 6, 1),
              (5, 4, 0, 650, 6, 1, 1), (3, 2, 0, 650, 6, 1, 1), (5, 4, 0, 2000, 6, 1, 1), (3, 2, 0, 300, 6, 1, 1),
              (5, 4, 0, 300, 6, 1, 0, 650), (3, 2, 0, 1200, 6, 1, 0, 650), (5, 4, 1, 2000, 25, 1),   # (..., half, A)
              # round 3 (fix round 1c): pw 1500 Simple, pw 1200 / 1500 / 2000 Complex at Thick x Closest and High x High
              (5, 4, 0, 1500, 6, 1), (3, 2, 0, 1500, 6, 1), (5, 4, 1, 1200, 25, 1), (5, 4, 1, 1500, 25, 1), (3, 2, 1, 1200, 25, 1),
              (3, 2, 1, 1500, 25, 1), (3, 2, 1, 2000, 25, 1)]
PORT_LIT = [(1, 0), (2, 0), (2, 1), (2, 4), (1, 2), (2, 3)]


def port_dump(path):
    """the combinations of scratchPREV\\cport.c in its format: slice depths and the drawn (8-bit) stacked alpha"""
    out = []
    for i, (lv, d, cp, pw, pd, k, *ex) in enumerate(PORT_CASES):
        half, anc = (ex + [0, 0])[:2] if ex else (0, 0)
        pl = plan3841(lv, d, k, bool(cp), float(pw), math.radians(pd), A=float(anc) if anc else None, half=bool(half))
        gn, gf = 1 - float(pl['at'](pl['pw'])), 1 - float(pl['at'](pl['pw'] + pl['B'] + V41_GRID_FAR_L * pl['L']))
        out.append('case %d n %d veil %.5f top %.5f L %.3f F %.3f B %.3f aFar %.5f gridN %.5f gridF %.5f' % (
            i, pl['n'], pl['veil'], pl['top'], pl['L'], pl['F'], pl['B'], pl['afar'], gn, gf))
        keep = 1.0
        for j, (w, b) in enumerate(zip(pl['w'], pl['b8'])):
            keep *= 1 - b / 255.0
            out.append('s %d %.3f %.5f' % (j, w, 1 - keep))
    for i, (sc, sp) in enumerate(PORT_LIT):
        cfg = dict(scatter=sc, spec=SPECS[sp])
        vals = []
        for base in (0x000000, 0x303030):
            o = lit_fog(cfg, rgb(base), np.full((1, 1, 3), 0.5), 'v3841')[0, 0]
            vals.append(int(math.floor(o[0] * 255 + 0.5)))
        out.append('lit %d %d %d' % (i, vals[0], vals[1]))
    open(path, 'w', newline='\n').write('\n'.join(out) + '\n')


def ramp_alpha(plan, w):
    a = 0.0
    for wi, ai in zip(plan['w'], plan['a']):
        if w > wi:
            a = ai
    return a


def ring_mask(m, r=5):
    d = m.copy()
    for _ in range(r):
        d = d | np.roll(d, 1, 0) | np.roll(d, -1, 0) | np.roll(d, 1, 1) | np.roll(d, -1, 1)
    return d & ~m


def s3_metrics(scene, c, img, inf):
    g = render_geo(scene, c['cam'], c['hairz'])
    L = lum(img)
    al = inf['alpha']
    body, hair = g['body'], g['hair'] & ~g['body']
    feet = body & (np.arange(H)[:, None] > 0) & lowpart(g)
    metric('S3 %s cam %s hairz %d sil %d: fog alpha on body %.2f, on hair-only px %.2f, on her shoes/ankles %.2f, floor ring %.2f; '
           'lum body %.3f ring %.3f' % (c['mode'], c['cam'], c['hairz'], c['sil'], al[body].mean(), al[hair].mean() if hair.any() else -1,
                                        al[feet].mean() if feet.any() else -1, al[ring_mask(g['her'])].mean(), L[body].mean(),
                                        L[ring_mask(g['her'])].mean()))


def lowpart(g):
    """her pixels below 18 units above her feet (shoes, ankles): world height from the depth"""
    cam = g['cam']
    h = cam.pos[1] + g['hslope'] * g['depth']
    return h < 18


# ---------------------------------------------------------------- v3.86 LT: the lamps and Scatter
def lamp_lum(scene, cfg, img, i=0):
    """mean luminance (0..255) of 50 x 50 pixels at lamp i, its view depth"""
    x, y, z = render_geo(scene, cfg['cam'], cfg['hairz'])['cam'].project(np.array(scene['lamps'][i][0], float))
    x, y = int(min(max(x, 26), W - 26)), int(min(max(y, 26), H - 26))
    return 255 * lum(img)[y - 25:y + 25, x - 25:x + 25].mean(), z


def lit_numbers(scene, cfg):
    img, inf = compose(scene, cfg)
    raw = inf['raw']
    clip = 100.0 * (raw.min(2) >= 250 / 255).mean()
    return img, inf, clip, 255 * lum(raw).max(), 100.0 * (img.min(2) >= 250 / 255).mean()


def run_lights(out):
    os.makedirs(out, exist_ok=True)
    L1, L2 = SCENES['L1'], SCENES['L2']
    # 1: before | what a repair of the check alone would give | now, as the user plays (Bloom High on top), Scatter Off
    pans = []
    for sc, col, fog, dens, style in ((L1, 'Black', 'High', 'High', 'Simple'), (L1, 'Black', 'Thick', 'High', 'Simple'),
                                      (L2, 'Black', 'Thick', 'Closest', 'Complex'), (L1, 'Grey', 'Thick', 'High', 'Simple'),
                                      (L1, 'White', 'Thick', 'High', 'Simple')):
        for mode in ('v3850', 'v3841', 'v386'):
            c = cfg_of(sc, mode, fog, dens, style, colour=col, bloom='high')
            img, inf, clip, mx, clipb = lit_numbers(sc, c)
            i = 0 if sc is L1 else 2
            v, z = lamp_lum(sc, c, inf['raw'], i)
            n, zn = lamp_lum(sc, c, inf['raw'], 1 if sc is L1 else 0)
            metric('lamps %s %s %s x %s %s %s: far lamp (w %.0f, T %.2f) lum %.0f, near lamp (w %.0f, T %.2f) %.0f' % (
                sc['name'], col, fog, dens, style, mode, z, 1 - float(inf['plan']['at'](z)), v, zn, 1 - float(inf['plan']['at'](zn)), n))
            pans.append(panel(img, '%s | %s %s x %s %s | Scatter Off | Bloom High' % (
                {'v3850': 'v3.85.0 (before)', 'v3841': 'only the check repaired', 'v386': 'v3.86 (each lamp by its depth)'}[mode], col, fog, dens, style),
                0.5, 'at the far lamp: %.0f of 255 before Bloom' % v))
    grid_sheet(pans, 3, 'v3.86 LT: the light grid under the fog').save(os.path.join(out, 'lights_before_after.png'))
    # 2: Scatter Off | Low | High, no Bloom, then with Bloom High
    for bl in ('off', 'high'):
        pans = []
        for col in ('Black', 'White', 'Grey'):
            for fog in ('Thick', 'High'):
                for s in (0, 1, 2):
                    c = cfg_of(L1, 'v386', fog, 'High', 'Simple', colour=col, scatter=s, bloom=bl)
                    img, inf, clip, mx, clipb = lit_numbers(L1, c)
                    far, z = lamp_lum(L1, c, inf['raw'], 0)
                    near, zn = lamp_lum(L1, c, inf['raw'], 1)
                    metric('scatter %s %s %d bloom %s: far %.0f near %.0f max %.0f, clipped %.1f %% (with Bloom %.1f %%)' % (
                        col, fog, s, bl, far, near, mx, clip, clipb))
                    pans.append(panel(img, '%s %s x High | Scatter %s | Bloom %s' % (col, fog, ['Off', 'Low', 'High'][s], bl), 0.42,
                                      'clipped %.1f %%, brightest %.0f' % (clipb, 255 * lum(img).max())))
        grid_sheet(pans, 6, 'v3.86 LT: Scatter Off | Low | High at Thick, then at High; Bloom %s' % bl).save(
            os.path.join(out, 'scatter_%s.png' % ('plain' if bl == 'off' else 'bloom_high')))
    # 3: the special visions
    pans = []
    for spec in ('nv', 'mono', 'thermal', 'spirit'):
        for mode in ('v3850', 'v386'):
            c = cfg_of(L2, mode, 'Thick', 'High', 'Complex' if spec == 'spirit' else 'Simple', spec=spec, scatter=2)
            img, inf = compose(L2, c)
            pans.append(panel(img, '%s | %s | Thick x High | Scatter High' % (mode, spec), 0.42))
    grid_sheet(pans, 4, 'v3.86 LT: the four visions, before | after (stand-in grades)').save(os.path.join(out, 'visions.png'))


# v3.86 BL: L1 with the lamps' own bodies (a lit shade of 48 units), and the same with strong lamps
NORMAL_B = dict(SCENES['L1'], name='L1b', bulbs=[(l[0], 24.0) for l in SCENES['L1']['lamps']])
STRONG = dict(SCENES['L1'], name='L3b', lamps=[((-330, 470, 1500), (1.0, 0.78, 0.5), 2.5, 700), ((300, 430, 350), (1.0, 0.85, 0.65), 2.5, 600)])
STRONG['bulbs'] = [(l[0], 24.0) for l in STRONG['lamps']]


def clips(img):
    """the share of pixels (%) with all channels >= 250, with one channel >= 250"""
    return 100.0 * (img.min(2) >= 250 / 255).mean(), 100.0 * (img.max(2) >= 250 / 255).mean()


def run_bloom(out, ground=0):
    """v3.86 BL: Bloom over pale fog, before | after, normal and strong lamps"""
    os.makedirs(out, exist_ok=True)
    raws = {}
    for name, sc in (('normal', NORMAL_B), ('strong', STRONG)):
        for fog in ('Thick', 'High'):
            pans = []
            for col in ('White', 'Grey', 'Black'):
                for bl in ('high', 'ultra'):
                    for s in (0, 2):
                        key = (name, fog, col, s)
                        if key not in raws:
                            raws[key] = compose(sc, cfg_of(sc, 'v386', fog, 'High', 'Simple', colour=col, scatter=s, ground=ground))[1]
                        inf = raws[key]
                        raw, hold = inf['raw'], fog_hold(dict(spec='none', colour=col), inf['plan'])
                        i0, i1 = bloom_on(raw, bl), bloom_on(raw, bl, hold)
                        c0, c1, g0, g1 = clips(i0), clips(i1), 255 * (lum(i0) - lum(raw)), 255 * (lum(i1) - lum(raw))
                        cam = render_geo(sc, 'level', 1)['cam']
                        px = [cam.project(np.array(l[0], float)) for l in sc['lamps']]
                        at = [g1[max(int(y) - 25, 0):int(y) + 25, max(int(x) - 25, 0):int(x) + 25].mean() for x, y, z in px]
                        far = inf['alpha'] > 0.9 * inf['alpha'].max()
                        metric('bloom %s lamps %s %s Scatter %s Bloom %s: all >= 250 %.1f -> %.1f %%, one >= 250 %.1f -> %.1f %%; the glow added: '
                               'far lamp %.0f, near lamp %.0f, thickest fog (median) %.1f -> %.1f%s' % (
                                   name, col, fog, ['Off', 'Low', 'High'][s], bl, c0[0], c1[0], c0[1], c1[1], at[0], at[1],
                                   np.median(g0[far]), np.median(g1[far]), '' if c0 != c1 or np.abs(i0 - i1).max() > 0 else ' (identical)'))
                        for img, cl, w in ((i0, c0, 'before'), (i1, c1, 'after')):
                            pans.append(panel(img, '%s | %s %s | Bloom %s | Scatter %s' % (w, col, fog, bl, ['Off', 'Low', 'High'][s]), 0.42,
                                              'all channels >= 250: %.1f %%, one: %.1f %%' % cl))
            grid_sheet(pans, 4, 'v3.86 BL: Bloom over fog, before | after, %s lamps, Fog %s' % (name, fog)).save(
                os.path.join(out, 'bloom_%s_%s.png' % (name, fog.lower())))


def run_bloom_world(out):
    """v3.86 BW: Bloom over the World colour, stage by stage, before | after (Fog Thick)"""
    os.makedirs(out, exist_ok=True)
    for name, sc in (('normal', NORMAL_B), ('strong', STRONG)):
        pans = []
        for st in (2, 3, 4, 5, 6, 7):
            for s in (0, 2):
                c = cfg_of(sc, 'v386', 'Thick', 'High', 'Simple', colour='World', scatter=s)
                c['stage'] = st
                inf = compose(sc, c)[1]
                raw, hold = inf['raw'], fog_hold(dict(spec='none', colour='World', stage=st), inf['plan'])
                for bl in ('high', 'ultra'):
                    i0, i1 = bloom_on(raw, bl), bloom_on(raw, bl, hold)
                    c0, c1 = clips(i0), clips(i1)
                    metric('bloom %s lamps World %s Thick Scatter %s Bloom %s: all >= 250 %.1f -> %.1f %%, one >= 250 %.1f -> %.1f %%%s' % (
                        name, WORLD_NAME[st], ['Off', 'Low', 'High'][s], bl, c0[0], c1[0], c0[1], c1[1], '' if np.abs(i0 - i1).max() > 0 else ' (identical)'))
                    if s == 0:
                        for img, cl, w in ((i0, c0, 'before'), (i1, c1, 'after')):
                            pans.append(panel(img, '%s | World %s | Bloom %s' % (w, WORLD_NAME[st], bl), 0.42, 'all channels >= 250: %.1f %%, one: %.1f %%' % cl))
        grid_sheet(pans, 4, 'v3.86 BW: Bloom over the World fog colour, before | after, %s lamps, Fog Thick' % name).save(os.path.join(out, 'bloom_world_%s.png' % name))


def run_head(out):
    """her head in fog: what the depth under the hair does (stock hair writes depth: hairz 1)"""
    os.makedirs(out, exist_ok=True)
    pans, sc = [], SCENES['L1']
    for hz in (0, 1):
        for col, fog in (('Black', 'Thick'), ('Grey', 'Thick')):
            c = cfg_of(sc, 'v386', fog, 'High', 'Simple', colour=col, hairz=hz)
            img, inf = compose(sc, c)
            g = render_geo(sc, 'level', hz)
            hm = g['hair']
            metric('head hairz %d %s %s: hair pixels %d, their depth %.0f .. %.0f (her pw %.0f), fog alpha on hair %.2f, on body %.2f' % (
                hz, col, fog, hm.sum(), g['depth'][hm].min(), g['depth'][hm].max(), g['pw'], inf['alpha'][hm].mean(),
                inf['alpha'][g['body'] & ~hm].mean()))
            pans.append(panel(img, '%s %s | hair writes depth: %s' % (col, fog, 'yes (the game)' if hz else 'no (the old stand-in)'), 0.5))
    grid_sheet(pans, 2, 'the head: the preview tool, not the mod').save(os.path.join(out, 'head_check.png'))


def main():
    ap = argparse.ArgumentParser(description=__doc__.split('\n')[0])
    ap.add_argument('--mode', default='v386', choices=['v3840', 'v3841', 'v3850', 'v386', 'off'])
    ap.add_argument('--bloom', default='off', choices=sorted(BLOOM))
    ap.add_argument('--colour', default=None, choices=COL_NAMES)
    ap.add_argument('--scatter', type=int, default=None)
    ap.add_argument('--lights', default=None, help='v3.86 LT: write the lamp / Scatter sheets into this folder')
    ap.add_argument('--blooms', default=None, help='v3.86 BL: write the Bloom over pale fog sheets and numbers into this folder')
    ap.add_argument('--bloomw', default=None, help='v3.86 BW: the same for the World colour, stage by stage')
    ap.add_argument('--scene', default='S3', choices=sorted(SCENES))
    ap.add_argument('--fog', default=None, choices=LEVELS)
    ap.add_argument('--density', default=None)
    ap.add_argument('--style', default=None, choices=['Simple', 'Complex'])
    ap.add_argument('--veil', type=float, default=V41_VEIL_MAX)
    ap.add_argument('--cam', default=None, help='level | p25 | p45 | close | front | dNNN (camera fixed, her view depth NNN)')
    ap.add_argument('--port-dump', default=None, help='write the 12 port-check cases (same format as scratchPREV\\cport.exe) and exit')
    ap.add_argument('--hairz', type=int, default=1)
    ap.add_argument('--sil', type=int, default=0)
    ap.add_argument('--filter', default='none', choices=['none', 'nv', 'mono', 'thermal', 'spirit'])
    ap.add_argument('--out', default=None)
    ap.add_argument('--all', action='store_true')
    a = ap.parse_args()
    if a.port_dump:
        port_dump(a.port_dump)
        print('wrote', a.port_dump)
        return
    if a.all:
        run_all(a.out or os.path.join(ROOT, 'staging', 'fogpreview'))
        return
    if a.bloomw:
        run_bloom_world(a.bloomw)
        with open(os.path.join(a.bloomw, 'world_numbers.txt'), 'w', encoding='ascii') as f:
            f.write('\n'.join(METRICS) + '\n')
        return
    if a.blooms:
        run_bloom(a.blooms)
        with open(os.path.join(a.blooms, 'bloom_numbers.txt'), 'w', encoding='ascii') as f:
            f.write('\n'.join(METRICS) + '\n')
        return
    if a.lights:
        run_lights(a.lights)
        run_head(a.lights)
        with open(os.path.join(a.lights, 'numbers.txt'), 'w', encoding='ascii') as f:
            f.write('\n'.join(METRICS) + '\n')
        return
    sc = SCENES[a.scene]
    fog, dens, style = sc['runs'][0]
    c = cfg_of(sc, a.mode, a.fog or fog, a.density or dens, a.style or style, veil=a.veil, cam=a.cam or sc['cam'],
               hairz=a.hairz, sil=a.sil, spec=a.filter, bloom=a.bloom)
    if a.colour:
        c['colour'] = a.colour
    if a.scatter is not None:
        c['scatter'] = a.scatter
    img, inf = compose(sc, c)
    out = a.out or os.path.join(ROOT, 'staging', 'fogpreview', 'single.png')
    os.makedirs(os.path.dirname(os.path.abspath(out)), exist_ok=True)
    panel(img, caption(c)).save(out)
    print('wrote', out)


if __name__ == '__main__':
    sys.exit(main())
