"""dof_fog_preview.py - v3.80 E4: stills of the distance fog's pure plan (src/fog_sim.h) for the main session to judge.

(tools/fog_preview.py is v3.27's Death Presence preview; this is the Depth of Field fog's.)

The plan's tables (levels, densities, spans, world tints, colours, special-filter looks) are READ from src/fog_sim.h, and
its functions (FogStartW, FogMakePlan with the 8-bit layer alphas, FogAlphaAt) are ported line for line, so the stills show
what the dll draws: a stack of depth-tested flat quads, SRCALPHA / INVSRCALPHA, one colour.

The scene is a stand-in with NO game art: a dim corridor (floor tiles, wall panels, ceiling lamps) 400 wide, 300 high and
9000 deep seen from a camera at her shoulder distance, and a figure at view depth 520 (the player: never fogged).
The four special filters are rough stand-ins of screenfx.inc's looks (applied after the fog, as in the game's frame order).

Usage: py -3 tools/dof_fog_preview.py [--out DIR]   (default: <tree>/../fog_stills when run in a staging sandbox, else
       staging/v380/fog_stills). Writes fog_levels.png, fog_colours.png, fog_worlds.png, fog_special.png, fog_ramp.png;
       v3.80 E4b: fog_scatter.png (Fog Scatter), fog_banding.png (E4's vs E4b's slice spacing).
"""
import os
import re
import sys

import numpy as np
from PIL import Image, ImageDraw

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
SIM = os.path.join(ROOT, 'src', 'fog_sim.h')
W, H = 480, 270
PLAYER_W = 520.0


def default_out():
    up = os.path.dirname(ROOT)
    if os.path.basename(up).lower() == 'v380':  # a sandbox: staging/v380/sbF -> staging/v380/fog_stills
        return os.path.join(up, 'fog_stills')
    return os.path.join(ROOT, 'staging', 'v380', 'fog_stills')


# ---------------------------------------------------------------- the tables, read from fog_sim.h
SRC = open(SIM, encoding='utf-8').read()


def c_array(name):
    m = re.search(r'%s\[[A-Z_]*\]\s*=\s*\{([^}]*)\}' % re.escape(name), SRC)
    if not m:
        raise SystemExit('fog_sim.h: no array ' + name)
    out = []
    for tok in m.group(1).split(','):
        tok = tok.strip().rstrip('fu').rstrip('u')
        if not tok:
            continue
        out.append(int(tok, 16) if tok.lower().startswith('0x') else float(tok))
    return out


def c_define(name):
    m = re.search(r'#define\s+%s\s+([0-9.]+)f?' % name, SRC)
    return float(m.group(1))


MAXA = c_array('kFogMaxA')
START = c_array('kFogStart')
SPAN = c_array('kFogSpan')
COLRGB = c_array('kFogColRgb')
SPECK = c_array('kFogSpecK')
SPECRGB = c_array('kFogSpecRgb')
ULTRA_K = c_define('FOG_ULTRA_K')
PLAYER_K = c_define('FOG_PLAYER_K')
SLICES = int(c_define('FOG_SLICES'))
SCAT_TOP = c_define('FOG_SCAT_TOP')
SCATK = c_array('kFogScatK')
SCATSPECK = c_array('kFogScatSpecK')
WORLD = {}
for st, rgb in re.findall(r'case (\d+):\s*return (0x[0-9A-Fa-f]+)u;', SRC):
    WORLD[int(st)] = int(rgb, 16)
WORLD_DEF = int(re.search(r'return (0x[0-9A-Fa-f]+)u;\s*\}\s*static const unsigned kFogColRgb', SRC).group(1), 16)
LEVELS = ['Off', 'Low', 'Medium', 'High', 'Ultra']
DENS = ['Low', 'Medium', 'High']
COLS = ['World', 'Grey', 'White', 'Black', 'Brown', 'Green', 'Blue', 'Red']
WORLDS = {2: 'Subway', 3: 'Forest', 4: 'Water Prison', 5: 'Building', 6: 'Apartment', 7: 'Hospital'}


# ---------------------------------------------------------------- the plan (fog_sim.h, ported)
def ease_t(t):
    return 0.0 if t <= 0 else 1.0 if t >= 1 else t * t * (3 - 2 * t)


def start_w(level, dens, pw):
    s = START[dens] * (ULTRA_K if level == 4 else 1.0)
    if pw > 0 and pw * PLAYER_K > s:
        s = pw * PLAYER_K
    return s


def ease_inv(y):
    import math
    return 0.0 if y <= 0 else 1.0 if y >= 1 else 0.5 - math.sin(math.asin(1 - 2 * y) / 3)


def make_plan(level, dens, pw, k, n=SLICES, old=False):
    """E4b: equal steps in alpha (slice i where the smooth ramp reaches (i + 0.5) / n); old=True: E4's spacing (for comparison)"""
    if level <= 0 or k <= 0:
        return []
    k = min(k, 1.0)
    maxa = MAXA[level] * k
    s = start_w(level, dens, pw)
    if old:
        ws = [s * SPAN[dens] ** (i / (n - 1)) for i in range(n)]
        A = [maxa * ease_t((i + 1) / n) for i in range(n)]
    else:
        ws = [s * SPAN[dens] ** ease_inv((i + 0.5) / n) for i in range(n)]
        A = [maxa * (i + 1) / n for i in range(n)]
    plan, keep = [], 1.0
    for i in range(n):
        want = 1 - (1 - A[i]) / keep if keep > 1e-6 else 0.0
        b8 = min(255, max(0, int(want * 255 + 0.5)))
        plan.append((ws[i], b8, A[i]))
        keep *= 1 - b8 / 255.0
    return plan


def scat_plan(plan, scat, spec):
    """fog_sim.h FogScatPlan: the 8-bit grey d per slice (the layer adds (blur x d)^2)"""
    f = SCAT_TOP * SCATK[scat] * SCATSPECK[spec]
    out, prev = [], 0.0
    for wi, b8, a in plan:
        G = f * a
        g = G - prev if G > prev else 0.0
        out.append((wi, min(255, int(g ** 0.5 * 255 + 0.5))))
        prev = max(G, prev)
    return out


def blur_of(img):
    """a stand-in of depth of field's chain: down to an eighth (box), up to full (bilinear-ish)"""
    h8, w8 = H // 8, W // 8
    small = img[:h8 * 8, :w8 * 8].reshape(h8, 8, w8, 8, 3).mean(axis=(1, 3))
    pil = Image.fromarray((np.clip(small, 0, 1) * 255).astype(np.uint8)).resize((W // 4, H // 4), Image.BILINEAR)
    pil = pil.resize((W, H), Image.BILINEAR)
    return np.asarray(pil).astype(np.float32) / 255.0


def alpha_at(plan, w):
    keep = np.ones_like(w)
    for wi, b8, _a in plan:
        keep = np.where(w > wi, keep * (1 - b8 / 255.0), keep)
    return 1 - keep


def colour(col, stage, spec):
    if spec:
        return SPECRGB[spec], SPECK[spec]
    if col == 0:
        return WORLD.get(stage, WORLD_DEF), 1.0
    return COLRGB[col], 1.0


def rgbf(v):
    return np.array([(v >> 16) & 255, (v >> 8) & 255, v & 255], np.float32) / 255.0


# ---------------------------------------------------------------- the stand-in scene: a corridor, view depth per pixel
def scene():
    ys, xs = np.mgrid[0:H, 0:W].astype(np.float32)
    f = 0.9 * W
    dx, dy = (xs - W / 2) / f, (ys - H * 0.45) / f
    eye_y, half_w, ceil_y, far = 170.0, 200.0, 130.0, 9000.0  # eye 170 above the floor; walls +-200; ceiling 130 above the eye
    t = np.full((H, W), far, np.float32)
    kind = np.zeros((H, W), np.int32)  # 0 end wall, 1 floor, 2 ceiling, 3 wall
    with np.errstate(divide='ignore', invalid='ignore'):
        tf = np.where(dy > 0, eye_y / dy, np.inf)
        tc = np.where(dy < 0, ceil_y / -dy, np.inf)
        tw = np.where(np.abs(dx) > 0, half_w / np.abs(dx), np.inf)
    for tt, kk in ((tf, 1), (tc, 2), (tw, 3)):
        m = tt < t
        t[m], kind[m] = tt[m], kk
    x, z, y = dx * t, t, -dy * t
    base = np.zeros((H, W, 3), np.float32)
    tile = ((np.floor(x / 80) + np.floor(z / 80)) % 2)[..., None]
    base[kind == 1] = (0.30 + 0.06 * tile[kind == 1]) * np.array([0.9, 0.85, 0.75])
    panel = ((np.floor(z / 300) % 2) * 0.05 + 0.25)[..., None]
    base[kind == 3] = (panel[kind == 3] * np.array([0.8, 0.82, 0.78]))
    lamp = (np.abs((z % 1200) - 600) < 60) & (np.abs(x) < 50)
    base[kind == 2] = np.array([0.16, 0.16, 0.17])
    base[(kind == 2) & lamp] = np.array([1.0, 0.95, 0.8])
    base[kind == 0] = np.array([0.22, 0.2, 0.2])
    base *= (1.0 / (1 + z / 6000.0))[..., None]  # the game's own light falls off a little
    # the player: a figure at view depth PLAYER_W, standing on the floor slightly right of centre
    fx = W / 2 + 0.12 * W
    hgt = 170 * f / PLAYER_W
    foot = H * 0.45 + eye_y * f / PLAYER_W
    body = ((xs - fx) / (hgt * 0.16)) ** 2 + ((ys - (foot - hgt / 2)) / (hgt / 2)) ** 2 < 1
    base[body] = np.array([0.55, 0.42, 0.38])
    z = np.where(body, PLAYER_W, z)
    return np.clip(base, 0, 1), z.astype(np.float32), body, kind == 2


def fogged(base, z, level, dens, col, stage=3, spec=0, k=1.0, scat=0, old=False):
    rgb, sk = colour(col, stage, spec)
    plan = make_plan(level, dens, PLAYER_W, k * sk, old=old)
    a = alpha_at(plan, z)[..., None]
    img = base * (1 - a) + rgbf(rgb) * a
    if scat and plan:
        sp = scat_plan(plan, scat, spec)
        g = np.zeros_like(z)
        for wi, d8 in sp:
            g = np.where(z > wi, g + (d8 / 255.0) ** 2, g)
        img = np.clip(img + g[..., None] * blur_of(img) ** 2, 0, 1)
    return img


def special(img, spec, body, mono=False):
    """rough stand-ins of the filters drawn after the fog (screenfx.inc order)"""
    lum = img @ np.array([0.3, 0.59, 0.11], np.float32)
    if spec == 1:
        v = np.clip(lum * 2.4, 0, 1)
        return np.stack([v, v, v], -1) if mono else np.stack([v * 0.35, v, v * 0.3], -1)
    if spec == 2:
        heat = np.clip(lum * 0.9, 0, 1)
        heat = np.where(body, 0.95, heat * 0.55)
        pal = np.array([[0.02, 0.02, 0.15], [0.3, 0.0, 0.45], [0.85, 0.2, 0.1], [1.0, 0.85, 0.2], [1.0, 1.0, 0.9]], np.float32)
        x = heat * (len(pal) - 1)
        i = np.clip(x.astype(int), 0, len(pal) - 2)
        f = (x - i)[..., None]
        return pal[i] * (1 - f) + pal[i + 1] * f
    if spec == 3:
        gx = np.abs(np.diff(lum, axis=1, append=lum[:, -1:]))
        gy = np.abs(np.diff(lum, axis=0, append=lum[-1:, :]))
        e = np.clip((gx + gy) * 6, 0, 1)
        v = 0.15 + 0.5 * lum
        return np.clip(np.stack([v * 0.7, v * 0.85, v], -1) + e[..., None] * np.array([0.6, 0.8, 1.0]), 0, 1)
    return img


def to_img(a):
    return Image.fromarray((np.clip(a, 0, 1) * 255 + 0.5).astype(np.uint8))


def sheet(cells, cols, title, path):
    rows = (len(cells) + cols - 1) // cols
    pad, lab = 6, 16
    S = Image.new('RGB', (cols * (W + pad) + pad, 24 + rows * (H + lab + pad) + pad), (18, 18, 20))
    d = ImageDraw.Draw(S)
    d.text((pad, 5), title, fill=(230, 230, 230))
    for i, (label, arr) in enumerate(cells):
        x, y = pad + (i % cols) * (W + pad), 24 + (i // cols) * (H + lab + pad)
        d.text((x, y), label, fill=(200, 200, 200))
        S.paste(to_img(arr), (x, y + lab))
    S.save(path)
    print('wrote', path)


def ramp_chart(path):
    CW, CH, L, B = 900, 420, 60, 40
    S = Image.new('RGB', (CW, CH), (250, 250, 250))
    d = ImageDraw.Draw(S)
    wmax = 16000.0
    d.line([(L, CH - B), (CW - 10, CH - B)], fill=(0, 0, 0))
    d.line([(L, 10), (L, CH - B)], fill=(0, 0, 0))
    for wv in range(0, int(wmax) + 1, 2000):
        x = L + (CW - L - 10) * wv / wmax
        d.text((x - 10, CH - B + 4), str(wv), fill=(60, 60, 60))
    for a in (0.25, 0.5, 0.75, 0.9):
        y = CH - B - (CH - B - 10) * a
        d.line([(L, y), (CW - 10, y)], fill=(225, 225, 225))
        d.text((8, y - 6), '%d %%' % (a * 100), fill=(60, 60, 60))
    cols = {1: (90, 160, 90), 2: (60, 110, 200), 3: (200, 130, 40), 4: (190, 50, 50)}
    dash = {0: 1, 1: 3, 2: 6}
    ws = np.linspace(1, wmax, 900).astype(np.float32)
    for lv in range(1, 5):
        for dn in range(3):
            a = alpha_at(make_plan(lv, dn, 0.0, 1.0), ws)
            pts = [(L + (CW - L - 10) * w / wmax, CH - B - (CH - B - 10) * v) for w, v in zip(ws, a)]
            for i in range(0, len(pts) - 1):
                if (i // dash[dn]) % 2 == 0 or dn == 0:
                    d.line([pts[i], pts[i + 1]], fill=cols[lv], width=2)
    d.text((L + 10, 14), 'cumulative fog alpha by view depth (no player guard). Colour = level (Low green, Medium blue, High '
           'orange, Ultra red); line = density (solid Low, dotted Medium, dashed High)', fill=(0, 0, 0))
    S.save(path)
    print('wrote', path)


def main():
    out = default_out()
    if '--out' in sys.argv:
        out = sys.argv[sys.argv.index('--out') + 1]
    os.makedirs(out, exist_ok=True)
    base, z, body, _ = scene()
    cells = []
    for dn in range(3):
        for lv in range(5):
            cells.append(('Fog %s, Density %s (World, Forest)' % (LEVELS[lv], DENS[dn]), fogged(base, z, lv, dn, 0)))
    sheet(cells, 5, 'Fog levels x densities (stand-in corridor; the figure at view depth %.0f is never fogged)' % PLAYER_W,
          os.path.join(out, 'fog_levels.png'))
    cells = [('Fog High, Medium, Colour %s' % COLS[c], fogged(base, z, 3, 1, c)) for c in range(1, 8)]
    cells.insert(0, ('no fog', base))
    sheet(cells, 4, 'Fog Colour (High, Density Medium)', os.path.join(out, 'fog_colours.png'))
    cells = [('World: %s (stage %d)' % (WORLDS[s], s), fogged(base, z, 3, 1, 0, stage=s)) for s in sorted(WORLDS)]
    sheet(cells, 3, 'Fog Colour World: each world\'s tint (High, Density Medium)', os.path.join(out, 'fog_worlds.png'))
    cells = []
    for name, spec, mono in (('Night Vision', 1, False), ('Night Mono', 1, True), ('Thermal Vision', 2, False), ('Spirit Vision', 3, False)):
        cells.append((name + ': no fog', special(base, spec, body, mono)))
        cells.append((name + ': Fog High, Medium, Scatter High', special(fogged(base, z, 3, 1, 0, spec=spec, scat=2), spec, body, mono)))
        cells.append((name + ': Fog Ultra, High', special(fogged(base, z, 4, 2, 0, spec=spec), spec, body, mono)))
    sheet(cells, 3, 'Special filters (the filters are rough stand-ins): NV grey x0.6 (Scatter x0.5), Thermal cold near-black x0.5 '
          '(no Scatter), Spirit Vision: no fog (E4b)', os.path.join(out, 'fog_special.png'))
    cells = []
    for lv in (2, 3, 4):
        for sc in range(3):
            cells.append(('Fog %s, Density Medium, Scatter %s' % (LEVELS[lv], ['Off', 'Low', 'High'][sc]), fogged(base, z, lv, 1, 0, scat=sc)))
    sheet(cells, 3, 'Fog Scatter (E4b): depth of field\'s blur of the fogged picture, squared, added where the fog is (lamps glow; '
          'the figure gets none)', os.path.join(out, 'fog_scatter.png'))
    cells = []
    for name, old in (('E4 (smoothstep spacing)', True), ('E4b (equal steps)', False)):
        for dn in (1, 2):
            cells.append(('%s: Ultra, Density %s' % (name, DENS[dn]), fogged(base, z, 4, dn, 1, old=old)))
    sheet(cells, 2, 'Banding: E4 vs E4b, Fog Ultra, Colour Grey (16 slices; E4b: every step maxA / 16)',
          os.path.join(out, 'fog_banding.png'))
    ramp_chart(os.path.join(out, 'fog_ramp.png'))


if __name__ == '__main__':
    main()
