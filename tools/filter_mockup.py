"""v3.80 E2 / E3: stills of Red Remains, Infrared Film, Rust and Memo Sketch at Filter Strength Low / High / Ultra.

    py -3.10 -I tools\\filter_mockup.py OUT_DIR

The constants are read from src\\fxlook_sim.h (RR_*, IRV_* / kIrTint), and the maths is the shaders' (kPsRedRem, kPsIrFilm):
per pixel, float, the same clamps (_sat) as the ps.1.1 tokens, on the 8-bit picture; Low / Medium = the plain picture laid
back at 1 - k (preview.inc PvFsMix, k 0.35 / 0.65), Ultra = the constants built with k 1.35 (FxRrConsts / FxIrConsts).
Not modelled: the GPU's register precision (ps.1.1 may run at 8..12-bit fixed point on old hardware; through GOG's
wrapper it is float), the bloom / lens that may run after the filter, the HUD (drawn after the filter in the game, filtered
here when the source picture has one), Old Film-style overlays (neither filter has any).
Sources: the user's F7 preview picture (Subway), a live Room 302 capture, and tools\\post_mockup.py's generated room.
"""
import os
import re
import struct
import sys

import numpy as np
from PIL import Image, ImageDraw

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
STAGING = os.path.normpath(os.path.join(ROOT, '..', '..'))  # staging\ (sbE is staging\v380\sbE)
LUMA = np.array([0.299, 0.587, 0.114])
K = {'Low': 0.35, 'Medium': 0.65, 'High': 1.0, 'Ultra': 1.35}


def consts():
    s = open(os.path.join(ROOT, 'src', 'fxlook_sim.h'), encoding='utf-8').read()
    f = lambda n: float(re.search(r'#define %s\s+([-0-9.]+)f' % n, s).group(1))
    tint = re.findall(r'([-0-9.]+)f', s.split('kIrTint[3]')[1].split(';')[0])[:3]
    ir = {'w': np.array([f('IRV_WR'), f('IRV_WG'), f('IRV_WB')]), 'lift': f('IRV_LIFT'), 'boost': f('IRV_BOOST'),
          'hi': f('IRV_HI'), 'tint': np.array([float(x) for x in tint])}  # v3.81 E2: Infrared Vision (was kIrM)
    return (f('RR_WG'), f('RR_WB'), f('RR_GAIN'), ir)  # v3.81 E4: one scalar gain (folded into the grey)


WG, WB, GAIN, IRM = consts()
sat = lambda x: np.clip(x, 0.0, 1.0)


RR_PULSE = 0.0  # v3.81 E4: the heartbeat's pulse in the still (main() draws a calm and a beat sheet)


def red_remains(t0, k):  # FxRrConsts (+ FxRrBeat) + kPsRedRem (v3.81 E4: lifted soft mask, red ghost, heartbeat)
    p = RR_PULSE
    c1 = np.array([1.0, -WG, -WB])
    b = min(hdef('RR_SAT', SRC) * k, 1.0)
    glow = min(hdef('RR_GLOW', SRC) * k, 1.0)
    glow = min(glow * (1 + hdef('RR_BEAT_GLOW', SRC) * p), 1.0)
    b = min(b * (1 + hdef('RR_BEAT_SAT', SRC) * p), 1.0)
    H = t0.shape[0]
    g = hdef('RR_GHOST_PX', SRC) * H / 720.0
    t1 = tap(t0, g, 0.5 * g)
    w = sat(2.0 * sat(4.0 * (t0 @ c1))) * 2.0 * b
    L = (t0 @ LUMA) * (1.0 + GAIN * k)
    r = L[..., None] + w[..., None] * (t0 - L[..., None])
    r[..., 0] += w * t1[..., 0] * glow
    return sat(r)


def infrared(t0, k):  # FxIrConsts + kPsIrFilm (v3.81 E2: Infrared Vision; the overlays and the glow not drawn here)
    Y = (t0 @ IRM['w'])[..., None]
    lift = np.clip(IRM['lift'] * k * IRM['tint'], -1, 1)
    boost = np.clip(IRM['boost'] * k * IRM['tint'], -1, 1)
    h = sat(3.0 * (Y - IRM['hi']))
    return sat(Y + lift * (Y - Y * Y) + boost * h)


# ---------------------------------------------------------------- v3.80 E3: Otherworld Rust, Memo Sketch
def hdef(name, txt):
    return float(re.search(r'#define %s\s+([-0-9.]+)f' % name, txt).group(1))


SRC = open(os.path.join(ROOT, 'src', 'fxlook_sim.h'), encoding='utf-8').read()
SFX = open(os.path.join(ROOT, 'src', 'screenfx.inc'), encoding='utf-8').read()
RU_TILES = hdef('RU_TILES', SRC)  # v3.81 E4: the pits' tiles (RU_REACH / RU_GAIN and the stain are gone)
MS_TILES, MS_WASH, MS_PAPER_MAX = hdef('MS_TILES', SRC), hdef('MS_WASH', SRC), hdef('MS_PAPER_MAX', SRC)
MS_INK = np.array([hdef('MS_INK_R', SRC), hdef('MS_INK_G', SRC), hdef('MS_INK_B', SRC)])
GV = {n: hdef(n, SFX) for n in ('GV_LIFT', 'GV_EDGE_PX', 'GV_GRADE_PX', 'GV_MIX', 'GV_THRESH')}
U32 = np.uint32


def fl_hash(a):  # fxlook_sim.h FlHash (uint32 wrap-around)
    a = np.asarray(a, dtype=U32)
    with np.errstate(over='ignore'):
        a = a ^ (a >> U32(16))
        a = a * U32(0x7FEB352D)
        a = a ^ (a >> U32(15))
        a = a * U32(0x846CA68B)
        a = a ^ (a >> U32(16))
    return a


def fl_rnd(a):
    return (fl_hash(a) & U32(0xFFFFFF)).astype(np.float32) / np.float32(16777216.0)


def fl_smooth(e0, e1, x):
    t = np.clip((x - np.float32(e0)) / np.float32(e1 - e0), 0, 1).astype(np.float32)
    return t * t * (np.float32(3) - np.float32(2) * t)


def fl_pnoise(u, v, px, py, seed):  # periodic value noise (FlPNoise)
    x, y = u * np.float32(px), v * np.float32(py)
    ix, iy = x.astype(np.int64), y.astype(np.int64)
    fx, fy = (x - ix).astype(np.float32), (y - iy).astype(np.float32)
    sx, sy = fx * fx * (3 - 2 * fx), fy * fy * (3 - 2 * fy)
    with np.errstate(over='ignore'):
        x0 = (ix % px).astype(U32) * U32(73856093)
        x1 = ((ix + 1) % px).astype(U32) * U32(73856093)
        y0 = (iy % py).astype(U32) * U32(19349663)
        y1 = ((iy + 1) % py).astype(U32) * U32(19349663)
    sd = U32(seed)
    a, b, c, d = fl_rnd(sd ^ x0 ^ y0), fl_rnd(sd ^ x1 ^ y0), fl_rnd(sd ^ x0 ^ y1), fl_rnd(sd ^ x1 ^ y1)
    top, bot = a + (b - a) * sx, c + (d - c) * sx
    return (top + (bot - top) * sy).astype(np.float32)


def grid():
    y, x = np.mgrid[0:256, 0:256]
    return x, y, ((x + 0.5) / 256.0).astype(np.float32), ((y + 0.5) / 256.0).astype(np.float32)


def q8tex(a):  # FlByte: the texel as the card stores it
    return np.floor(np.clip(a, 0, 1) * 255.0 + 0.5) / 255.0


def rust_tex():  # FxRuStain / FxRuTexel -> 256 x 256 x 3 (C = d hue / 2)
    x, y, u, v = grid()
    n = 0.5 * fl_pnoise(u, v, 4, 4, 0x52A1) + 0.3 * fl_pnoise(u, v, 8, 8, 0x52A2) + 0.2 * fl_pnoise(u, v, 16, 16, 0x52A3)
    pit, tone = fl_pnoise(u, v, 64, 64, 0x52A4), fl_pnoise(u, v, 8, 8, 0x52A5)
    blotch = fl_smooth(0.56, 0.80, n) * (0.70 + 0.30 * pit)
    band = fl_smooth(0.64, 0.86, fl_pnoise(u, v, 48, 3, 0x52A6))
    run = fl_smooth(0.35, 0.70, fl_pnoise(u, v, 4, 8, 0x52A7))
    streak = band * run * (0.75 + 0.25 * pit)
    spot = np.zeros_like(u)
    for s in range(7):
        cx, cy = float(fl_rnd(0x5B00 + s * 3)), float(fl_rnd(0x5B01 + s * 3))
        r = 0.012 + 0.022 * float(fl_rnd(0x5B02 + s * 3))
        dx, dy = u - cx, v - cy
        dx = dx - np.trunc(dx + np.where(dx < 0, -0.5, 0.5))
        dy = dy - np.trunc(dy + np.where(dy < 0, -0.5, 0.5))
        dd = np.sqrt(dx * dx + dy * dy) * (0.85 + 0.30 * pit)
        spot = np.maximum(spot, 1.0 - fl_smooth(0.55 * r, r, dd))
    d = np.maximum(np.maximum(0.85 * blotch, 0.55 * streak), 0.90 * spot)
    sh = np.clip(np.where(d > 0, 0.90 * spot / np.maximum(d, 1e-9), 0.0), 0, 1)
    hg = (0.36 + 0.20 * tone) * (1 - sh) + 0.10 * sh
    hb = (0.14 + 0.10 * tone) * (1 - sh) + 0.08 * sh
    return q8tex(np.stack([0.5 * d, 0.5 * d * hg, 0.5 * d * hb], -1))


def paper_tex():  # FxMsPaper / FxMsTexel
    x, y, u, v = grid()
    blot = fl_smooth(0.55, 0.85, 0.6 * fl_pnoise(u, v, 4, 4, 0x3A01) + 0.4 * fl_pnoise(u, v, 8, 8, 0x3A02))
    fib = fl_smooth(0.70, 0.95, fl_pnoise(u, v, 16, 96, 0x3A03)) * fl_smooth(0.4, 0.8, fl_pnoise(u, v, 8, 8, 0x3A04))
    grain = fl_rnd((y * 4099 + x * 7 + 0x3A05).astype(U32))
    g = 1.0 - 0.05 * blot - 0.06 * fib + 0.03 * (grain - 0.5)
    m = MS_PAPER_MAX
    return q8tex(np.stack([m * 0.985 * g, m * 0.90 * g * (1 - 0.05 * blot), m * 0.74 * g * (1 - 0.10 * blot)], -1))


def vig_tex():  # screenfx.inc FxTexel FXX_VIG: FxGrey(1 - smooth(0.45, 1.414, r)), 256 x 256
    x, y, _, _ = grid()
    uu, vv = (x + 0.5) / 128.0 - 1.0, (y + 0.5) / 128.0 - 1.0
    g = 1.0 - fl_smooth(0.45, 1.41421356, np.sqrt(uu * uu + vv * vv))
    return q8tex(np.repeat(np.clip(g * 0.5, 0, 1)[..., None], 3, -1))


def bilinear(tex, tx, ty, wrap):  # LINEAR sampling at texel coordinates (texel centres at i + 0.5)
    h, w = tex.shape[:2]
    fx, fy = tx - 0.5, ty - 0.5
    x0, y0 = np.floor(fx).astype(np.int64), np.floor(fy).astype(np.int64)
    ax, ay = (fx - x0)[..., None], (fy - y0)[..., None]
    if wrap:
        X0, X1, Y0, Y1 = x0 % w, (x0 + 1) % w, y0 % h, (y0 + 1) % h
    else:
        X0, X1, Y0, Y1 = np.clip(x0, 0, w - 1), np.clip(x0 + 1, 0, w - 1), np.clip(y0, 0, h - 1), np.clip(y0 + 1, 0, h - 1)
    t = tex[Y0, X0] * (1 - ax) + tex[Y0, X1] * ax
    b = tex[Y1, X0] * (1 - ax) + tex[Y1, X1] * ax
    return t * (1 - ay) + b * ay


def screen_tex(tex, H, W, su, sv, wrap):  # a stage whose coordinates run 0..su across, 0..sv down
    y, x = np.mgrid[0:H, 0:W]
    th, tw = tex.shape[:2]
    return bilinear(tex, (x + 0.5) / W * su * tw, (y + 0.5) / H * sv * th, wrap)


def tap(img, dx, dy):  # the frame copy at an offset in pixels (LINEAR, CLAMP)
    H, W = img.shape[:2]
    y, x = np.mgrid[0:H, 0:W]
    return bilinear(img, x + 0.5 + dx, y + 0.5 + dy, False)


TEX = {}


def pits_tex():  # v3.81 E4: FxRuPit / FxRuTexel (grey)
    x, y, u, v = grid()
    n = 0.30 * fl_pnoise(u, v, 8, 8, 0x52B1) + 0.45 * fl_pnoise(u, v, 24, 24, 0x52B2) + 0.25 * fl_pnoise(u, v, 48, 48, 0x52B3)
    p = np.clip(0.5 + 2.0 * (n - 0.5), 0, 1)
    return q8tex(np.repeat(p[..., None], 3, -1))


def rust(t0, k):  # v3.81 E4: FxRuConsts + kPsRust over the line mask (t0 M, t1 M above, t2 the plain frame, t3 the pits)
    H, W = t0.shape[:2]
    if 'pits' not in TEX:
        TEX['pits'] = pits_tex()
    key = ('mask', id(t0), False)
    if key not in TEX:
        TEX[key] = sketch_mask(t0)
    M = TEX[key]
    Mu = tap(np.repeat(M[..., None], 3, -1), 0, -hdef('RU_RUN_PX', SRC) * H / 720.0)[..., 0]
    P = screen_tex(TEX['pits'], H, W, RU_TILES * W / H, RU_TILES, True)[..., 0]
    tint = np.array([float(x) for x in re.findall(r'([-0-9.]+)f', SRC.split('kRuTint[3]')[1].split(';')[0])[:3]])
    c1, c2, c3 = (min(0.5 * hdef(n, SRC) * k, 1.0) for n in ('RU_EDGE', 'RU_RUN', 'RU_BASE'))
    E = 2.0 * (M * c1 + Mu * c2 + c3)
    L = t0 @ LUMA
    m = sat(E * (1.0 - L) - hdef('RU_PITS', SRC) * P)[..., None]
    return sat(m * 2.0 * L[..., None] * tint + (1.0 - m) * t0)


def sketch_mask(t0, ultra=False):  # Spirit Vision's three passes (GvPass: lift, edge, grade), the grade's line colour white
    H = t0.shape[0]
    unit = H / 720.0
    lift = q8tex(t0 + 2.0 * GV['GV_LIFT'] * (t0 - t0 * t0))  # each pass lands in the 8-bit back buffer, then is copied
    d = GV['GV_EDGE_PX'] * unit * (hdef('MS_EDGE_U', SRC) if ultra else 1.0)  # v3.81 E4: Memo Ultra's own edges
    dX = tap(lift, d, 0) - tap(lift, -d, 0)
    dY = tap(lift, 0, d) - tap(lift, 0, -d)
    e = q8tex(8.0 * (dX * dX + dY * dY).sum(-1))
    e3 = np.repeat(e[..., None], 3, -1)
    r = GV['GV_GRADE_PX'] * unit
    blur = (tap(e3, -r, -0.5 * r) + tap(e3, r, -0.5 * r) + tap(e3, 0, r)) / 3.0
    m = GV['GV_MIX'] * blur + (1 - GV['GV_MIX']) * e3
    th = GV['GV_THRESH'] * (hdef('MS_THRESH_U', SRC) if ultra else 1.0)
    return q8tex(8.0 * np.maximum(m - th, 0.0))[..., 0]


def sketch(t0, k):  # FxMsConsts + kPsSketch over the mask (t0 its copy, t1 the plain frame, t2 the paper, t3 the grain)
    H, W = t0.shape[:2]
    ultra = k > 1.01  # v3.81 E4: Ultra = High stronger (lighter wash, heavier lines, ink x 1.15, grain)
    if 'paper' not in TEX:
        TEX['paper'] = paper_tex()
    key = ('mask', id(t0), ultra)
    if key not in TEX:
        TEX[key] = sketch_mask(t0, ultra)
    M = TEX[key]
    P = screen_tex(TEX['paper'], H, W, MS_TILES * W / H, MS_TILES, True)
    D = hdef('MS_WASH_U', SRC) if ultra else min(MS_WASH * k, 1.0)
    G = hdef('MS_GRAIN_U', SRC) if ultra else 0.0
    gpx = hdef('MS_GRAIN_PX', SRC) * H / 720.0  # FXX_NOISE: grey 0.5 + 1.3 gauss, a texel gpx pixels
    rng = np.random.default_rng(7)
    n = 0.5 + 1.3 * (rng.random((H // max(1, int(gpx)) + 2, W // max(1, int(gpx)) + 2, 3)).mean(-1) - 0.5)
    n = np.repeat(np.repeat(n, max(1, int(round(gpx))), 0), max(1, int(round(gpx))), 1)[:H, :W]
    s = (t0 @ (D * LUMA) + (1.0 - D) + G * (n - 0.5))[..., None]
    ink = np.minimum(MS_INK * (hdef('MS_INK_U', SRC) if ultra else k), 1.0)
    return sat(P * s - M[..., None] * ink * P * s)


def at(fn, t0, level):
    k = K[level]
    if level in ('Low', 'Medium'):
        return fn(t0, 1.0) * k + t0 * (1.0 - k)
    return fn(t0, k)


def load_dds(p):
    b = open(p, 'rb').read()
    h, w = struct.unpack('<II', b[12:20])
    return np.frombuffer(b[128:128 + w * h * 4], np.uint8).reshape(h, w, 4)[:, :, [2, 1, 0]].astype(np.float64) / 255.0


def load_png(p):
    return np.asarray(Image.open(p).convert('RGB')).astype(np.float64) / 255.0


def sources():
    out = []
    p = os.path.join(STAGING, 'v358_feedback', 'preview_user_F7_2026-11-26_2338.dds')
    if os.path.exists(p):
        out.append(('subway (F7 picture)', load_dds(p)))
    p = os.path.join(STAGING, 'graphics_rows', 'live', 'V_game_aa8x.png')
    if os.path.exists(p):
        out.append(('room 302 (live capture)', load_png(p)))
    sys.path.insert(0, HERE)
    import post_mockup  # the generated test room (lamps, a red light, wallpaper)
    out.append(('generated room (post_mockup)', post_mockup.scene().astype(np.float64)))
    return out


def q8(a):
    return Image.fromarray((sat(a) * 255.0 + 0.5).astype(np.uint8))


def sheet(name, src, fn, title, path, tw=480):
    th = int(round(src.shape[0] * tw / src.shape[1]))
    tiles = [('the game', src)] + [(lv, at(fn, src, lv)) for lv in ('Low', 'High', 'Ultra')]
    im = Image.new('RGB', (len(tiles) * (tw + 8) + 8, th + 56), (24, 24, 24))
    d = ImageDraw.Draw(im)
    d.text((8, 6), '%s - %s' % (title, name), fill=(230, 230, 230))
    for i, (lab, a) in enumerate(tiles):
        x = 8 + i * (tw + 8)
        im.paste(q8(a).resize((tw, th), Image.LANCZOS), (x, 26))
        d.text((x, 30 + th), lab, fill=(220, 220, 220))
    im.save(path)
    print(path)


def main():
    global RR_PULSE
    out = sys.argv[1] if len(sys.argv) > 1 else os.path.join(STAGING, 'v381', 'filter_stills')
    only = sys.argv[2].split(',') if len(sys.argv) > 2 else None  # v3.81 E4: e.g. "red,rust,sketch"
    os.makedirs(out, exist_ok=True)
    for i, (name, src) in enumerate(sources()):
        if not only or 'red' in only:
            RR_PULSE = 0.0
            sheet(name, src, red_remains, 'Red Remains (calm)', os.path.join(out, 'red_remains_%d.png' % i))
            RR_PULSE = 1.0  # v3.81 E4: the top of a heartbeat
            sheet(name, src, red_remains, 'Red Remains (a heartbeat)', os.path.join(out, 'red_remains_beat_%d.png' % i))
            RR_PULSE = 0.0
        if not only or 'ir' in only:
            sheet(name, src, infrared, 'Infrared Film', os.path.join(out, 'infrared_film_%d.png' % i))
        if not only or 'rust' in only:
            sheet(name, src, rust, 'Rust (Otherworld Rust)', os.path.join(out, 'rust_%d.png' % i))  # v3.80 E3; v3.81 E4
        if not only or 'sketch' in only:
            sheet(name, src, sketch, 'Memo Sketch', os.path.join(out, 'memo_sketch_%d.png' % i))


if __name__ == '__main__':
    main()
