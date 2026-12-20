"""dof_fog_preview384.py - v3.84 PREV: stills of the v3.84.0 fog plan (a MODEL of the plan, NOT game captures).

Run through the older script:  py -3.10 tools/dof_fog_preview.py --v384 [--out DIR]   (needs numpy + Pillow; the py -3.12 here has none).
Default out: <staging>/v384/stills when run in a staging sandbox.

What is ported (the tables are READ from the headers, the functions ported line for line):
  fog_sim.h   FogStartM / FogTopM (the masked, closer start and the shorter ramp: kFogTopM, FOG_M_*), FogPlanM, FogCplxTop (Complex
              adds density), FogSliceTest + FogHoleW (the hole depth), FogGroundK / FogGroundA (Ground Fog), FogMaskBand (her depth
              band), FogMaskBottom + FOG_M_HALF / TOP / ANKLE / BOT_MAX (her box, v3.84 FIX1 F9), FogSlicesN (24 slices masked at
              High / Ultra / Thick, else 16: the level range and the counts are PARSED from the header), kFogDbgHue (24 hues),
              FogGroundPhaseOk (no Ground Fog in a cut-scene)
  foglit_sim.h FogLitColour / FogLitK / FogGridDim (the lit fog from a SYNTHETIC lamp grid; the dimming of the game's own glow)
  fogwisp_sim.h the constants (count, alpha, size, volume, fades, face rule, coverage cap) -> a static sprite overlay, soft discs;
              WspSprOk + WSP_NOMASK_K (no her mark: no wisp nearer than her depth x 1.1), WspFrameOn (no wisps in a cut-scene)
What is NOT modelled: the game's real art, the real lamp grid (a gaussian lamp model, vertex resolution 17 x 12), the real wisp
texture (billows with holes; here a soft disc), wisp drift / life (one frozen moment), In Cutscenes' pushed start (a cut-scene still
only drops the wisps and the Ground Fog factor), the depth probe, the GPU ladder (the half slice counts), the box's perspective
(taken at her depth: a rectangle), Henry's / Eileen's different widths (one stand-in body), the real special-filter looks (the older script's rough stand-ins), 8-bit stencil limits.
"""
import math
import os
import re
import sys

import numpy as np
from PIL import Image, ImageDraw

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import dof_fog_preview as P  # noqa: E402  (the v3.80 .. v3.81 ports: plan, colours, noise, filters)

W, H = P.W, P.H
F = 0.9 * W
SRC_LIT = open(os.path.join(P.ROOT, 'src', 'foglit_sim.h'), encoding='utf-8').read()
SRC_WSP = open(os.path.join(P.ROOT, 'src', 'fogwisp_sim.h'), encoding='utf-8').read()


def arr(src, name):
    m = re.search(r'%s\[[A-Za-z0-9_]*\]\s*=\s*\{([^}]*)\}' % re.escape(name), src)
    if not m:
        raise SystemExit('no array ' + name)
    return [float(t.strip().rstrip('fu')) for t in m.group(1).split(',') if t.strip()]


def define(src, name):
    m = re.search(r'#define\s+%s\s+(-?[0-9.]+)f?' % name, src)
    if not m:
        raise SystemExit('no define ' + name)
    return float(m.group(1))


# ---- constants, read from the headers
TOPM = arr(P.SRC, 'kFogTopM')
M_MIN_W, M_SPAN_MIN = define(P.SRC, 'FOG_M_MIN_W'), define(P.SRC, 'FOG_M_SPAN_MIN')
M_HALF, M_TOP = define(P.SRC, 'FOG_M_HALF'), define(P.SRC, 'FOG_M_TOP')
M_ANKLE, M_BOT_MAX, M_CHEST = define(P.SRC, 'FOG_M_ANKLE'), define(P.SRC, 'FOG_M_BOT_MAX'), define(P.SRC, 'FOG_M_CHEST')
# v3.84 FIX1 F10: slice counts (FogSlicesN): masked High..Thick -> FOG_SLICES_M, everything else FOG_SLICES; parsed, not copied
N_SL, N_SL_M = int(define(P.SRC, 'FOG_SLICES')), int(define(P.SRC, 'FOG_SLICES_M'))
_m = re.search(r'level >= (\d) /\*FOG_HIGH\*/ && level <= (\d) /\*FOG_THICK\*/', P.SRC)
if not _m:
    raise SystemExit('FogSlicesN level range not found')
SL_LV0, SL_LV1 = int(_m.group(1)), int(_m.group(2))
M_FRONT, M_BACK, M_KEEP = define(P.SRC, 'FOG_M_FRONT'), define(P.SRC, 'FOG_M_BACK'), define(P.SRC, 'FOG_M_KEEP_K')
C_GAIN, C_CAP = define(P.SRC, 'FOG_CPLX_GAIN'), define(P.SRC, 'FOG_CPLX_THICK_CAP')
GR_FLOOR, GR_ABOVE, GR_FALL = arr(P.SRC, 'kFogGrFloorK'), arr(P.SRC, 'kFogGrAboveK'), arr(P.SRC, 'kFogGrFallH')
GR_B8MAX = int(define(P.SRC, 'FOG_GR_B8_MAX'))
DBG_HUE = [int(t, 16) for t in re.findall(r'0x([0-9A-Fa-f]{6})u', re.search(r'kFogDbgHue\[FOG_DBG_N\]\s*=\s*\{(.*?)\};', P.SRC, re.S).group(1))]
assert len(DBG_HUE) >= N_SL_M, 'fewer debug hues than slices'
DBG_ALPHA = int(re.search(r'#define FOG_DBG_ALPHA (0x[0-9A-Fa-f]+)', P.SRC).group(1), 16)
LIT_K, LIT_SPEC = arr(SRC_LIT, 'kFogLitK'), arr(SRC_LIT, 'kFogLitSpecK')
LIT_WN, LIT_WF, LIT_GAIN = define(SRC_LIT, 'FOG_LIT_W_NEAR'), define(SRC_LIT, 'FOG_LIT_W_FAR'), define(SRC_LIT, 'FOG_LIT_GAIN')
GRID_KN, GRID_KF = define(SRC_LIT, 'FOG_GRID_K_NEAR'), define(SRC_LIT, 'FOG_GRID_K_FAR')
WSP_NOMASK_K = define(SRC_WSP, 'WSP_NOMASK_K')
WSP_COUNT = [int(v) for v in arr(SRC_WSP, 'kWspCount')]
WSP_PEAK, WSP_COVER_A = arr(SRC_WSP, 'kWspPeakA'), arr(SRC_WSP, 'kWspCoverA')
WSP_FOGLV, WSP_DEN, WSP_SPEC = arr(SRC_WSP, 'kWspFogLv'), arr(SRC_WSP, 'kWspDen'), arr(SRC_WSP, 'kWspSpecMul')
WSP_K = {n: define(SRC_WSP, n) for n in ('WSP_FAR_K', 'WSP_NEAR_K', 'WSP_WMIN_ABS', 'WSP_NEARFADE', 'WSP_FARFADE', 'WSP_RAD0', 'WSP_RAD1',
                                          'WSP_RAD_MIN', 'WSP_RAD_MAX', 'WSP_TAN_K', 'WSP_EDGE0', 'WSP_EDGE1', 'WSP_FACE0', 'WSP_FACE1', 'WSP_FACE_K')}
PW = P.PLAYER_W
ULTRA, THICK = P.ULTRA, P.THICK
CLOSEST = P.DENS.index('Closest')
BODY_H = 2.0 * M_CHEST  # her height: the header's centre above her feet (FOG_M_CHEST 165) x 2 (the old stand-in drew her 170 high)
BODY_HW = 40.0          # the stand-in body's half width = Henry's shoulders (the F9 comment: about 40; hanging arms 46)
EYE = M_CHEST           # the camera looks at her from chest height, level


def slices_n(level, mask):
    """fog_sim.h FogSlicesN (full GPU quality)"""
    return N_SL_M if mask and SL_LV0 <= level <= SL_LV1 else N_SL


def mask_bottom(eye_h, dist):
    """fog_sim.h FogMaskBottom: the box's bottom above her feet"""
    b = M_ANKLE
    f = eye_h * M_BACK / (dist + M_BACK)
    return min(max(b, f), M_BOT_MAX)


def lk(level):
    return P.ULTRA_K if level == ULTRA else P.THICK_K if level == THICK else 1.0


# ---------------------------------------------------------------- the v3.84 plan (fog_sim.h ported)
def cplx_top(level):
    if level <= 0:
        return 0.0
    cap = P.MAXA[level + 1] if level + 1 < len(P.MAXA) else C_CAP
    return min(P.MAXA[level] * C_GAIN, cap)


def plan384(level, dens, k, cplx, mask):
    """FogPlanM: mask 0 = v3.83's plan (FogMakePlan, or Complex's v3.83 ramp x the v3.84 top); 1 = the masked closer start"""
    if level <= 0 or k <= 0:
        return []
    k = min(k, 1.0)
    n = slices_n(level, mask)
    if not mask:
        if not cplx:
            return P.make_plan(level, dens, PW, k, n)
        return P.ramp(min(cplx_top(level) * k, 0.99), P.start_w(level, dens, PW), P.SPAN[dens] ** P.CPLX_SPAN_P, n)
    s = max(M_MIN_W, P.START[dens] * lk(level))
    top = max(TOPM[dens] * lk(level), s * M_SPAN_MIN)
    span = top / s
    if cplx:
        span = span ** P.CPLX_SPAN_P
    return P.ramp(min((cplx_top(level) if cplx else P.MAXA[level]) * k, 0.99), s, span, n)


# ---------------------------------------------------------------- the stand-in scenes (view depth per pixel, holes = 1e9)
SCENES = {}
DIMS = {'corr': dict(half=200.0, ceil=220.0, far=9000.0, tile=80.0, pan=300.0),
        'room': dict(half=900.0, ceil=520.0, far=3200.0, tile=200.0, pan=600.0)}


def scene384(kind, hy=0.45, open_ceil=False, lamp=False):
    key = (kind, hy, open_ceil, lamp)
    if key in SCENES:
        return SCENES[key]
    d = DIMS[kind]
    ys, xs = np.mgrid[0:H, 0:W].astype(np.float32)
    dx, dy = (xs - W / 2) / F, (ys - H * hy) / F
    t = np.full((H, W), d['far'], np.float32)
    knd = np.zeros((H, W), np.int32)  # 0 end wall, 1 floor, 2 ceiling, 3 side wall
    with np.errstate(divide='ignore', invalid='ignore'):
        tf = np.where(dy > 0, EYE / dy, np.inf)
        tc = np.where(dy < 0, d['ceil'] / -dy, np.inf)
        tw = np.where(np.abs(dx) > 0, d['half'] / np.abs(dx), np.inf)
    for tt, kk in ((tf, 1), (tc, 2), (tw, 3)):
        m = tt < t
        t[m], knd[m] = tt[m], kk
    x, z, y = dx * t, t.copy(), -dy * t
    base = np.zeros((H, W, 3), np.float32)
    tl = d['tile']
    tile = ((np.floor(x / tl) + np.floor(z / tl)) % 2)[..., None]
    base[knd == 1] = (0.30 + 0.06 * tile[knd == 1]) * np.array([0.9, 0.85, 0.75])
    panel = ((np.floor(z / d['pan']) % 2) * 0.05 + 0.25)[..., None]
    base[knd == 3] = panel[knd == 3] * np.array([0.8, 0.82, 0.78])
    lampm = (np.abs((z % (4 * tl * 3.75)) - 2 * tl * 3.75) < tl * 0.75) & (np.abs(x) < tl * 0.6)
    base[knd == 2] = np.array([0.16, 0.16, 0.17])
    base[(knd == 2) & lampm] = np.array([1.0, 0.95, 0.8])
    base[knd == 0] = np.array([0.22, 0.2, 0.2])
    base *= (1.0 / (1 + z / 6000.0))[..., None]
    hole = np.zeros((H, W), bool)
    if open_ceil:  # no scene depth: sky / void (the hole mark)
        hole = knd == 2
        base[hole] = np.array([0.10, 0.11, 0.15])
        z[hole] = 1e9
    # her figure (the controlled body) at view depth PW, slightly right of centre: BODY_H high, BODY_HW half wide (an ellipse)
    fx = W / 2 + 0.12 * W
    hgt = BODY_H * F / PW
    foot = H * hy + EYE * F / PW
    body = ((xs - fx) / (BODY_HW * F / PW)) ** 2 + ((ys - (foot - hgt / 2)) / (hgt / 2)) ** 2 < 1
    base[body] = np.array([0.55, 0.42, 0.38])
    z[body] = PW
    # her mask (fog.inc FogMaskQuad): her screen box (+-FOG_M_HALF across the view, FogMaskBottom .. FOG_M_TOP above her feet; the
    # eye is EYE above her feet and PW away), only where the scene depth is inside her depth band
    bot = mask_bottom(EYE, PW)
    bx, top_px, bot_px = M_HALF * F / PW, M_TOP * F / PW, bot * F / PW
    box = (np.abs(xs - fx) <= bx) & (ys >= foot - top_px) & (ys <= foot - bot_px)
    maskpix = box & (z >= PW - M_FRONT) & (z <= PW + M_BACK)
    lamps = []
    if lamp:  # a visible wall lamp and a ceiling lamp, in screen space (u, v of the view), bulb depth 1500
        lamps = [(0.30, 0.40, 1.0), (0.66, 0.22, 0.8)]
        for u, v, s in lamps:
            r2 = ((xs - u * W) ** 2 + (ys - v * H) ** 2) < 7 ** 2
            base[r2] = np.array([1.0, 0.93, 0.75])
            z[r2] = 1500.0
    out = dict(base=np.clip(base, 0, 1), z=z, hole=hole, mask=maskpix, body=body, dx=dx, dy=dy, fx=fx, foot=foot, hgt=hgt,
               lamps=lamps, wall=d['far'], hy=hy)
    SCENES[key] = out
    return out


# ---------------------------------------------------------------- the lit fog (foglit_sim.h) from a synthetic lamp grid
def lamp_grid(lamps):
    """17 x 12 cells of near (rgb1) / far (rgb0) light bytes, from a gaussian per lamp (0..230, the grid's byte range)"""
    near = np.zeros((12, 17, 3), np.float32)
    far = np.zeros((12, 17, 3), np.float32)
    cs = np.arange(17) / 16.0 * W
    rs = np.arange(12) / 11.0 * H
    X, Y = np.meshgrid(cs, rs)
    for u, v, s in lamps:
        d2 = (X - u * W) ** 2 + (Y - v * H) ** 2
        warm = np.array([1.0, 0.82, 0.55], np.float32)
        near += (s * 230 * np.exp(-d2 / (2 * (0.07 * W) ** 2)))[..., None] * warm
        far += (s * 150 * np.exp(-d2 / (2 * (0.20 * W) ** 2)))[..., None] * warm
    return np.minimum(near, 230).round() / 255.0, np.minimum(far, 230).round() / 255.0


def grid_up(g):
    """the 17 x 12 grid to the picture (the vertex colours' Gouraud ramp = bilinear)"""
    gx = np.linspace(0, 16, W)
    gy = np.linspace(0, 11, H)
    x0, y0 = np.minimum(gx.astype(int), 15), np.minimum(gy.astype(int), 10)
    fx, fy = (gx - x0)[None, :, None], (gy - y0)[:, None, None]
    a = g[y0][:, x0] * (1 - fx) + g[y0][:, x0 + 1] * fx
    b = g[y0 + 1][:, x0] * (1 - fx) + g[y0 + 1][:, x0 + 1] * fx
    return a * (1 - fy) + b * fy


def lit_colour(rgb, L, scat, spec):
    """FogLitColour, per pixel: base + (1 - base) x min(1, k x gain x L); NV / Mono: the light's luma in the fog's own hue"""
    k = LIT_K[scat] * LIT_SPEC[spec] * LIT_GAIN if scat > 0 else 0.0
    base = P.rgbf(rgb)
    if k <= 0:
        return None
    if spec == 1:
        yv = L @ np.array([0.299, 0.587, 0.114], np.float32)
        mx = base.max()
        t = yv[..., None] * (base / mx if mx > 0 else np.ones(3, np.float32))
    else:
        t = L
    return base + (1 - base) * np.clip(k * t, 0, 1)


# ---------------------------------------------------------------- Ground Fog (FogGroundK / FogGroundA, vectorised)
def ground_b8(b8, h, gl):
    if gl <= 0:
        return np.full_like(h, b8)
    tt = np.clip(h / GR_FALL[gl], 0, 1)
    ease = tt * tt * (3 - 2 * tt)
    kk = GR_ABOVE[gl] + (GR_FLOOR[gl] - GR_ABOVE[gl]) * (1 - ease)
    v = b8 * kk + 0.5
    up = np.minimum(v, max(b8, GR_B8MAX))
    return np.where(kk > 1.0, np.floor(up), np.minimum(np.floor(v), 255)).astype(np.float32)


NOISE = None


# ---------------------------------------------------------------- the wisps (fogwisp_sim.h constants; one frozen moment)
def wisps(img, S, level, dens, rgb, kfog, spec, wl, seed=384, mark=True):
    n = WSP_COUNT[wl]
    mul = WSP_SPEC[spec]
    if n <= 0 or mul <= 0 or level <= 0:
        return img, 0
    strength = kfog * WSP_FOGLV[level] * WSP_DEN[dens] * mul
    rs = np.random.RandomState(seed)
    wmin = max(WSP_K['WSP_WMIN_ABS'], WSP_K['WSP_NEAR_K'] * PW, 40.0)
    wmax = WSP_K['WSP_FAR_K'] * PW
    htx, hty = (W / 2) / F, (H / 2) / F
    ys, xs = np.mgrid[0:H, 0:W].astype(np.float32)
    col = P.rgbf(rgb)
    spr = []
    for _ in range(n):
        w = rs.uniform(wmin, wmax)
        tx, ty = rs.uniform(-1, 1) * WSP_K['WSP_TAN_K'] * htx, rs.uniform(-1, 1) * WSP_K['WSP_TAN_K'] * hty
        rad = min(max(rs.uniform(WSP_K['WSP_RAD0'], WSP_K['WSP_RAD1']) * PW, WSP_K['WSP_RAD_MIN']), WSP_K['WSP_RAD_MAX'])
        a = WSP_PEAK[wl] * strength * rs.uniform(0.7, 1.0)
        a *= min(1.0, (w - wmin) / (wmin * (WSP_K['WSP_NEARFADE'] - 1)))
        a *= 1.0 if w < WSP_K['WSP_FARFADE'] * wmax else max(0.0, (wmax - w) / (wmax * (1 - WSP_K['WSP_FARFADE'])))
        r = max(abs(tx) / htx, abs(ty) / hty)
        a *= float(np.clip(1 - (r - WSP_K['WSP_EDGE0']) / (WSP_K['WSP_EDGE1'] - WSP_K['WSP_EDGE0']), 0, 1))
        sx, sy = W / 2 + tx * F, S['hy'] * H + ty * F
        px = rad * F / w
        if w < WSP_K['WSP_FACE_K'] * PW:  # off her face: core (0.5 x half size) vs her feet-head segment, in NDC
            qx, qy = (sx - S['fx']) / (W / 2), (sy - (S['foot'] - S['hgt'] / 2)) / (H / 2)
            seg = (S['hgt'] / 2) / (H / 2)
            d = math.hypot(qx, max(0.0, abs(qy) - seg))
            a *= float(np.clip((d - WSP_K['WSP_FACE0']) / (WSP_K['WSP_FACE1'] - WSP_K['WSP_FACE0']), 0, 1))
        if not mark and not w >= PW * WSP_NOMASK_K:  # fogwisp_sim.h WspSprOk: no her mark -> none nearer than her depth x 1.1
            continue
        if a > 1e-4:
            spr.append((w, sx, sy, px, a))
    tot = sum(a * (2 * px) ** 2 / (W * H) for _, _, _, px, a in spr)
    if tot > WSP_COVER_A[wl]:  # the alpha x area cap: every alpha scales down
        sc = WSP_COVER_A[wl] / tot
        spr = [(w, sx, sy, px, a * sc) for w, sx, sy, px, a in spr]
    for w, sx, sy, px, a in sorted(spr, reverse=True):
        x0, x1 = max(0, int(sx - px)), min(W, int(sx + px) + 1)
        y0, y1 = max(0, int(sy - px)), min(H, int(sy + px) + 1)
        if x0 >= x1 or y0 >= y1:
            continue
        r2 = ((xs[y0:y1, x0:x1] - sx) ** 2 + (ys[y0:y1, x0:x1] - sy) ** 2) / (px * px)
        prof = np.clip(1 - r2, 0, 1) ** 2 * a
        prof = np.where(S['z'][y0:y1, x0:x1] > w, prof, 0.0)[..., None]  # depth test GREATER: behind a nearer wall it is cut
        img[y0:y1, x0:x1] = img[y0:y1, x0:x1] * (1 - prof) + col * prof
    return img, len(spr)


# ---------------------------------------------------------------- the frame
def render(S, level, dens, col=0, stage=3, spec=0, k=1.0, cplx=False, ground=0, scat=0, wl=0, mask=True, holes='far',
           glow=False, dbg=False, v383=False, cut=False):
    """holes: 'far' (v3.84: the holes fog to the far wall's depth), 'all' (v3.83: they pass every slice), 'none' (a closed room's guard)"""
    global NOISE
    if v383:
        mask, cplx, ground, scat, wl = False, False, 0, 0, 0
        holes = 'all'
    if cut:  # a cut-scene: WspFrameOn / FogGroundPhaseOk say no wisps and Ground Fog factor 1 (In Cutscenes On keeps the slices)
        ground, wl = 0, 0
    rgb, sk = P.colour(col, stage, spec)
    base, z = S['base'], S['z']
    # which special filters draw Refined fog: Simple under Spirit Vision and Memo Sketch draw none (today's rule)
    fogon = level > 0 and not (spec == 3 and not cplx)
    kk = (P.CPLX_SPECK[spec] if cplx else sk) * k
    plan = plan384(level, dens, kk, cplx, mask) if fogon else []
    img = base.copy()
    ytop = 0.0
    if plan:
        backW = PW + M_BACK
        wall = S['wall']
        holeW = {'far': wall, 'all': 1e30, 'none': 0.0}[holes]
        flat = P.rgbf(rgb)
        L = None
        litc = None
        if not dbg and not cplx and scat > 0:
            nr, fr = lamp_grid(S['lamps'])
            L = np.clip(LIT_WN * grid_up(nr) + LIT_WF * grid_up(fr), 0, 1)
            litc = lit_colour(rgb, L, scat, spec)
        if cplx and not dbg and NOISE is None:
            NOISE = P.noise_tex()
        ys, xs = np.mgrid[0:H, 0:W].astype(np.float32)
        yf = ys / H
        for i, (wi, b8, a_) in enumerate(plan):
            use_b8 = float(b8)
            if dbg:
                colr = P.rgbf(DBG_HUE[i % len(DBG_HUE)])
                a = np.where(z > wi, (DBG_ALPHA if b8 else 0) / 255.0, 0.0).astype(np.float32)
            else:
                colr = litc if litc is not None else flat
                if ground > 0:
                    h = EYE - S['dy'] * wi
                    vb = ground_b8(b8, h, ground)
                else:
                    vb = np.full((H, W), use_b8, np.float32)
                a = np.where(z > wi, vb / 255.0, 0.0).astype(np.float32)
                if cplx:
                    n = len(plan)
                    n0 = P.sample(NOISE, xs / H * P.cplx_rep(i, n, 0) + P.cplx_offset(i, n, 0, 0, 0, 0, spec)[0],
                                  yf * P.cplx_rep(i, n, 0) + P.cplx_offset(i, n, 0, 0, 0, 0, spec)[1])
                    n1 = P.sample(NOISE, xs / H * P.cplx_rep(i, n, 1) + P.cplx_offset(i, n, 1, 0, 0, 0, spec)[0],
                                  yf * P.cplx_rep(i, n, 1) + P.cplx_offset(i, n, 1, 0, 0, 0, spec)[1])
                    a = a * n0 * n1
            if mask and wi < backW and M_KEEP <= 0:
                a = np.where(S['mask'], 0.0, a)
            if wi > holeW:
                a = np.where(S['hole'], 0.0, a)
            a = a[..., None]
            img = img * (1 - a) + colr * a
        ytop = plan[-1][2]
    if spec == 4:  # Infrared Vision's black lamp
        img = img * (1 - P.alpha_at(P.ir_lamp(PW, k), np.minimum(z, 1e6))[..., None])
    nw = 0
    if wl and plan and not dbg:
        img, nw = wisps(img, S, level, dens, rgb, kk, spec, wl, mark=bool(mask))
    if glow and S['lamps']:  # the game's own lamp glow (stock: laid over the picture, unfogged), dimmed by the fog's top alpha
        nr, fr = lamp_grid(S['lamps'])
        G = np.clip(grid_up(nr) * 1.0 + grid_up(fr) * 0.6, 0, 1) * 0.9
        m = 1.0
        if plan and not v383:
            m = max(0.0, 1.0 - ytop * GRID_KN)
        img = img + (1 - img) * G * m
    return img


def special(img, spec, body, mono=False):
    return P.special(img, spec, body, mono) if spec in (1, 2, 3, 4) else img


# ---------------------------------------------------------------- sheets
def save_png(im, path, limit=390000):
    im.save(path, optimize=True)
    if os.path.getsize(path) > limit:
        q = im.quantize(colors=160, method=Image.Quantize.MEDIANCUT, dither=Image.Dither.NONE)
        q.save(path, optimize=True)
    assert os.path.getsize(path) < 400000, path
    print('wrote', path, os.path.getsize(path) // 1024, 'KB')


def sheet(cells, cols, title, path, cw=240):
    ch = int(cw * H / W)
    rows = (len(cells) + cols - 1) // cols
    pad, lab = 5, 14
    S = Image.new('RGB', (cols * (cw + pad) + pad, 22 + rows * (ch + lab + pad) + pad), (18, 18, 20))
    d = ImageDraw.Draw(S)
    d.text((pad, 5), title, fill=(230, 230, 230))
    for i, (label, arr_) in enumerate(cells):
        x, y = pad + (i % cols) * (cw + pad), 22 + (i // cols) * (ch + lab + pad)
        d.text((x, y), label, fill=(200, 200, 200))
        im = Image.fromarray((np.clip(arr_, 0, 1) * 255 + 0.5).astype(np.uint8))
        S.paste(im.resize((cw, ch), Image.LANCZOS) if cw != W else im, (x, y + lab))
    save_png(S, path)


def main384(out):
    os.makedirs(out, exist_ok=True)
    LV = P.LEVELS
    DN = P.DENS
    CO, RM = scene384('corr'), scene384('room')
    both = (('corridor', CO), ('large room', RM))
    n = 0

    def nm(s):
        nonlocal n
        n += 1
        return os.path.join(out, '%02d_%s.png' % (n, s))

    # 1 / 2 the grid: level x density, Simple, White, her mask on, Ground / Wisps / Scatter off
    for tag, S in both:
        cells = [('%s x %s' % (LV[lv], DN[dn]), render(S, lv, dn, col=2, ground=0)) for dn in range(5) for lv in range(1, 6)]
        sheet(cells, 5, 'v3.84 plan, Simple, White, her mask on, Ground Fog / Wisps / Scatter off: %s (columns Fog level, rows Density)' % tag,
              nm('levels_x_density_' + tag.replace(' ', '_')), cw=192)
    # 3 / 4 v3.83 vs v3.84
    for tag, S in both:
        cells = []
        for lv, dn in ((1, 0), (2, 1), (3, 2), (THICK, CLOSEST)):
            cells.append(('v3.83: %s x %s' % (LV[lv], DN[dn]), render(S, lv, dn, col=2, v383=True)))
            cells.append(('v3.84: %s x %s' % (LV[lv], DN[dn]), render(S, lv, dn, col=2)))
        sheet(cells, 4, 'v3.83 plan vs v3.84 plan (White, Simple, no extras), %s' % tag, nm('v383_vs_v384_' + tag.replace(' ', '_')), cw=300)
    # 5 / 6 looking up
    for tag, kind, oc in (('corridor_closed_ceiling', 'corr', False), ('room_open_sky', 'room', True)):
        lvl, up = scene384(kind, 0.45, oc), scene384(kind, 0.80, oc)
        cells = []
        for name, S in (('level', lvl), ('looking up', up)):
            cells.append(('v3.83, %s (Thick x Closest, White)' % name, render(S, THICK, CLOSEST, col=2, v383=True)))
            cells.append(('v3.84, %s' % name, render(S, THICK, CLOSEST, col=2)))
        sheet(cells, 2, 'Looking up: v3.83 (holes pass every slice) vs v3.84 (holes fog to the far wall; %s)' % tag.replace('_', ' '),
              nm('look_up_' + tag), cw=360)
    # 7 / 8 Complex Off / On
    for tag, S in both:
        cells = []
        for cx in (False, True):
            for lv in range(1, 6):
                cells.append(('Complex %s: %s x Medium' % ('On' if cx else 'Off', LV[lv]), render(S, lv, 1, col=2, cplx=cx)))
        sheet(cells, 5, 'Complex Fog Off / On (White, Density Medium, Ground Fog Off, noise frozen at t = 0), %s' % tag,
              nm('complex_off_on_' + tag.replace(' ', '_')), cw=192)
    # 9 Ground Fog
    cells = []
    for tag, S in both:
        for gl in range(3):
            cells.append(('%s: Ground Fog %s (High x Medium)' % (tag, ['Off', 'Low', 'High'][gl]), render(S, 3, 1, col=2, ground=gl)))
    sheet(cells, 3, 'Ground Fog Off / Low / High (White, Simple)', nm('ground_fog'), cw=300)
    # scatter: stock glow, v3.83 Off, v3.84 Off, Low, High, High + Complex
    for tag, S0, kind, lv, col, cname in (('black_thick_corridor', 'corr', 'corr', THICK, 3, 'Black'), ('world_medium_room', 'room', 'room', 2, 0, 'World')):
        S = scene384(kind, lamp=True)
        dn = 1
        cells = [('Fog Off: the game\'s own lamp glow (stock)', render(S, 0, dn, glow=True)),
                 ('Scatter Off, v3.83: the glow shows through the fog', render(S, lv, dn, col=col, v383=True, glow=True)),
                 ('Scatter Off, v3.84: the glow is dimmed', render(S, lv, dn, col=col, glow=True)),
                 ('Scatter Low: the fog is lit', render(S, lv, dn, col=col, scat=1, glow=True)),
                 ('Scatter High', render(S, lv, dn, col=col, scat=2, glow=True)),
                 ('Scatter High + Complex On (banks stay flat)', render(S, lv, dn, col=col, scat=2, cplx=True, glow=True))]
        sheet(cells, 3, 'Scatter with a lamp (a synthetic 17 x 12 lamp grid; Fog %s x Medium, Colour %s)' % (LV[lv], cname),
              nm('scatter_' + tag), cw=300)
    # wisps
    for tag, S in both:
        cells = []
        for wl in range(3):
            cells.append(('Wisps %s (High x Low, Ground Low)' % ['Off', 'Low', 'High'][wl],
                          render(S, 3, 0, col=2, ground=1, wl=wl)))
        sheet(cells, 3, 'Wisps: soft discs from fogwisp_sim.h\'s constants (the real sprite is a billow texture), %s' % tag,
              nm('wisps_' + tag.replace(' ', '_')), cw=300)
    # one row for the special filters
    SL = scene384('corr', lamp=True)
    for cx in (False, True):
        cells = []
        for name, spec, mono in (('no filter', 0, False), ('Night Vision', 1, False), ('Night Mono', 1, True), ('Thermal Vision', 2, False),
                                 ('Spirit Vision', 3, False), ('Infrared Vision', 4, False)):
            im = render(SL, 2, 1, col=0, spec=spec, cplx=cx, ground=1, scat=2, wl=1, glow=False)
            cells.append(('%s%s' % (name, ' (Complex On)' if cx else ''), special(im, spec, SL['body'], mono)))
        cells.append(('Memo Sketch (no fog; grey scene)', np.repeat((SL['base'] @ np.array([0.3, 0.59, 0.11], np.float32))[..., None], 3, -1)))
        sheet(cells, 7, 'Special filters (rough stand-in looks): Fog Medium x Medium, Ground Low, Wisps Low, Scatter High with a lamp (no game glow), Complex %s'
              % ('On' if cx else 'Off'), nm('filters_complex_%s' % ('on' if cx else 'off')), cw=240)
    # FogDebug hues
    cells = []
    for tag, S in both:
        for lv, dn in ((2, 1), (THICK, CLOSEST)):
            cells.append(('%s: %s x %s' % (tag, LV[lv], DN[dn]), render(S, lv, dn, dbg=True)))
    sheet(cells, 2, 'FogDebug=1: each depth slice in its own hue (red near .. magenta far, half alpha); her figure shows none',
          nm('fogdebug_hues'), cw=360)
    # her mask: the clear patch of floor
    cells = []
    for name, mk in (('no mask (v3.83 plan), crop x3, her feet', False), ('her mask on (box + depth band), crop x3', True)):
        im = render(CO, THICK, CLOSEST, col=2, mask=mk, v383=not mk)
        fx, foot = int(CO['fx']), int(CO['foot'])
        crop = im[max(0, foot - 80):min(H, foot + 10), max(0, fx - 70):min(W, fx + 70)]
        big = np.kron(crop, np.ones((3, 3, 1), np.float32))
        pad = np.zeros((H, W, 3), np.float32)
        pad[:big.shape[0], :big.shape[1]] = big
        cells.append((name, pad))
    sheet(cells, 2, 'Her mask (v3.84 FIX1): box +-%g across the view, ankles .. %g up, depth band -%g / +%g; Thick x Closest, White, crop x3'
          % (M_HALF, M_TOP, M_FRONT, M_BACK), nm('mask_clear_patch_zoom'), cw=360)
    # wisps behind her without the mask, and a cut-scene (no wisps, no Ground Fog factor)
    cells = []
    for tag, S in both:
        cells.append(('%s: mask on' % tag, render(S, 3, 0, col=2, ground=2, wl=2)))
        cells.append(('%s: no mask (wisps > %gx her depth)' % (tag, WSP_NOMASK_K), render(S, 3, 0, col=2, ground=2, wl=2, mask=False)))
        cells.append(('%s: cut-scene' % tag, render(S, 3, 0, col=2, ground=2, wl=2, cut=True)))
    sheet(cells, 3, 'Wisps High + Ground High, Fog High x Low: her mask on / no mask this frame / cut-scene (no wisps, no Ground Fog; In Cutscenes On)', nm('wisps_nomask_cutscene'), cw=300)
    return n


if __name__ == '__main__':
    o = sys.argv[sys.argv.index('--out') + 1] if '--out' in sys.argv else os.path.join(P.ROOT, '..', 'stills')
    print(main384(o), 'files')
