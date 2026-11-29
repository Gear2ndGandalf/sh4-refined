"""v3.60 FI360: a preview of Reveal Method's portal under Spirit Vision (the gate of fadein_sim.h FiSvGate), for the user.

The triangles are the C code's own: test\\out\\fadein_sim_test.exe --svdump prints one gate's triangles (the void in the
darkening blend, then the light, additive), and this script rasterises them the way screenfx.inc's batch draws them
(per-vertex colour x strength, interpolated; additive light clipped at white, the void as frame x (1 - k)) over a stand-in
of Spirit Vision's black edge world (pale-blue edge lines, drawn here, no game art). The off value (toward the camera)
is shown with a mild perspective, so the lip and the embers stand in front of the swirl.

Next to it, for comparison, v3.59's look as the user saw it (an approximation: up to ten spirit-blue ragged discs and the
drips as straight vertical ribbons, kFiPalSpirit of v3.59).

Usage (Git Bash, from the sandbox):
    py -3.10 tools/portal_spirit_preview.py test/out/fadein_sim_test.exe out_preview
Writes out_preview/portal_spirit_sheet.png (the sheet) and out_preview/portal_spirit.gif (2 s of the open gate).
"""
import math
import os
import subprocess
import sys

import numpy as np
from PIL import Image, ImageDraw, ImageFont

SS = 2  # supersampling


def gate(exe, now, age, amt, hx, hy, detail=1.0, hidden=0, seed=0xC0FFEE, filled=0):
    out = subprocess.run([exe, '--svdump', '%.4f' % now, '%.4f' % age, '%.4f' % amt, '%.2f' % hx, '%.2f' % hy,
                          '%.3f' % detail, str(hidden), '0x%X' % seed, str(filled)],  # v3.61 GX361: + filled
                         capture_output=True, text=True, check=True).stdout
    tris, cur = [], None
    for line in out.splitlines():
        w = line.split()
        if w[0] == 'T':
            cur = [int(w[1])]
            tris.append(cur)
        else:
            cur.append([float(x) for x in w])
    return tris


def raster_tri(img, pts, cols, mode):
    """pts: 3 (x, y) in pixels; cols: 3 rgb*k arrays; mode 'add' or 'dark' (cols = k as grey)."""
    h, w, _ = img.shape
    xs, ys = [p[0] for p in pts], [p[1] for p in pts]
    x0, x1 = max(int(math.floor(min(xs))), 0), min(int(math.ceil(max(xs))), w - 1)
    y0, y1 = max(int(math.floor(min(ys))), 0), min(int(math.ceil(max(ys))), h - 1)
    if x0 > x1 or y0 > y1:
        return
    (ax, ay), (bx, by), (cx, cy) = pts
    den = (by - cy) * (ax - cx) + (cx - bx) * (ay - cy)
    if abs(den) < 1e-9:
        return
    gx, gy = np.meshgrid(np.arange(x0, x1 + 1) + 0.5, np.arange(y0, y1 + 1) + 0.5)
    l0 = ((by - cy) * (gx - cx) + (cx - bx) * (gy - cy)) / den
    l1 = ((cy - ay) * (gx - cx) + (ax - cx) * (gy - cy)) / den
    l2 = 1.0 - l0 - l1
    m = (l0 >= -1e-6) & (l1 >= -1e-6) & (l2 >= -1e-6)
    if not m.any():
        return
    c = l0[..., None] * cols[0] + l1[..., None] * cols[1] + l2[..., None] * cols[2]
    sub = img[y0:y1 + 1, x0:x1 + 1]
    if mode == 'add':
        sub[m] = np.minimum(sub[m] + c[m], 1.0)
    else:
        sub[m] = sub[m] * (1.0 - np.clip(c[m], 0.0, 1.0))


def backdrop(w, h, seed=3):
    """Spirit Vision's edge world, a stand-in: black, pale-blue edge lines of a room corner and a few objects."""
    im = Image.new('RGB', (w, h), (0, 0, 0))
    d = ImageDraw.Draw(im)
    col = (70, 120, 190)
    d.line([(0, int(h * 0.78)), (w, int(h * 0.74))], fill=col, width=2 * SS)          # the floor's edge
    d.line([(int(w * 0.18), 0), (int(w * 0.16), int(h * 0.77))], fill=col, width=2 * SS)  # a wall corner
    d.line([(int(w * 0.86), 0), (int(w * 0.88), int(h * 0.745))], fill=col, width=2 * SS)
    d.rectangle([int(w * 0.30), int(h * 0.12), int(w * 0.70), int(h * 0.76)], outline=col, width=SS)  # a door frame behind
    rng = np.random.default_rng(seed)
    for _ in range(40):  # tile lines on the floor
        x = rng.uniform(0, w)
        d.line([(x, h * 0.78), (x + rng.uniform(-80, 80) * SS, h)], fill=(40, 70, 120), width=SS)
    for _ in range(25):
        y = rng.uniform(0.05, 0.7) * h
        x = rng.uniform(0.0, 0.15) * w
        d.line([(x, y), (x + rng.uniform(10, 40) * SS, y + rng.uniform(-3, 3))], fill=(50, 90, 150), width=SS)
    return np.asarray(im, dtype=np.float32) / 255.0


def render_gate(tris, w, h, scale, cx, cy, base):
    img = base.copy()
    cam = 900.0
    for t in tris:
        kind, pts = t[0], t[1:]
        P, C = [], []
        for (u, v, off, k, r, g, b) in pts:
            s = cam / (cam - off)
            P.append((cx + u * scale * s, cy + v * scale * s))
            C.append(np.array([r * k, g * k, b * k], dtype=np.float32) if kind == 2 else np.array([k, k, k], dtype=np.float32))
        raster_tri(img, P, C, 'add' if kind == 2 else 'dark')
    return img


def render_v359(w, h, scale, cx, cy, base, hx, hy, now=12.3):
    """v3.59's spirit tar, approximated: discs (dark-blue centre, glowing ragged blue rim) for the first piece and nine
    around it, and straight vertical drips, additive (kFiPalSpirit of v3.59)."""
    img = base.copy()
    core, edge, drip = np.array([0.02, 0.05, 0.16]), np.array([0.20, 0.46, 1.00]), np.array([0.10, 0.28, 0.80])
    rng = np.random.default_rng(7)
    pieces = [(0, 0, 0.62, 0.8)] + [(math.cos(a) * 0.6, math.sin(a) * 0.62, 0.42, 0.45)
                                     for a in np.linspace(0, 2 * math.pi, 10)[:-1]]
    for (pu, pv, s, kk) in pieces:
        ox, oy, rx, ry = cx + pu * hx * scale, cy + pv * hy * scale, s * hx * scale, s * hy * scale
        ph = rng.uniform(0, 6.28)
        NR, NS = 7, 24
        rows = []
        for r in range(NR + 1):
            rn = r / NR
            k = kk * (0.96 if rn < 0.8 else 0.96 * (1 - (rn - 0.8) / 0.2))
            col = core + (edge - core) * rn ** 0.6
            row = []
            for sgm in range(NS + 1):
                th = 2 * math.pi * sgm / NS
                e = rn * (0.7 + 0.3 * (0.5 + 0.5 * math.sin(3 * th + ph) * math.cos(2 * th - ph)))
                row.append(((ox + math.cos(th) * e * rx, oy + math.sin(th) * e * ry), col * k))
            if r:
                for sgm in range(NS):
                    a, b, c, d = rows[-1][sgm], rows[-1][sgm + 1], row[sgm + 1], row[sgm]
                    raster_tri(img, [a[0], b[0], c[0]], [a[1], b[1], c[1]], 'add')
                    raster_tri(img, [a[0], c[0], d[0]], [a[1], c[1], d[1]], 'add')
            rows.append(row)
    for i in range(26):  # the drips: straight down, a bead at the tip
        u, v = rng.uniform(-0.85, 0.85) * hx, rng.uniform(-0.2, 0.7) * hy
        ln, wd = rng.uniform(40, 160), rng.uniform(3, 7)
        x0, y0 = cx + u * scale, cy + v * scale
        for m in range(8):
            t0, t1 = m / 8, (m + 1) / 8
            w0, w1 = wd * (1 - 0.65 * t0), wd * (1 - 0.65 * t1)
            p = [(x0 - w0 * scale, y0 + ln * t0 * scale), (x0 + w0 * scale, y0 + ln * t0 * scale),
                 (x0 + w1 * scale, y0 + ln * t1 * scale), (x0 - w1 * scale, y0 + ln * t1 * scale)]
            c = drip * 0.95
            raster_tri(img, [p[0], p[1], p[2]], [c, c, c], 'add')
            raster_tri(img, [p[0], p[2], p[3]], [c, c, c], 'add')
    return img


def to_pil(img):
    im = Image.fromarray((np.clip(img, 0, 1) * 255 + 0.5).astype(np.uint8), 'RGB')
    return im.resize((im.width // SS, im.height // SS), Image.LANCZOS)


def label(im, text, sub=None):
    d = ImageDraw.Draw(im)
    try:
        f = ImageFont.truetype('segoeui.ttf', 17)
        f2 = ImageFont.truetype('segoeui.ttf', 13)
    except OSError:
        f = f2 = ImageFont.load_default()
    d.text((10, 8), text, fill=(235, 235, 235), font=f)
    if sub:
        d.text((10, 30), sub, fill=(170, 180, 200), font=f2)
    return im


def main():
    exe = sys.argv[1] if len(sys.argv) > 1 else os.path.join('test', 'out', 'fadein_sim_test.exe')
    out = sys.argv[2] if len(sys.argv) > 2 else 'out_preview'
    os.makedirs(out, exist_ok=True)
    W = H = 460 * SS
    hx, hy = 180.0, 171.0  # the user's restroom victim: a 360 x 342 u portal for a 276 u body (1.24 x)
    scale = W * 0.40 / hx
    cx, cy = W / 2, H * 0.47
    base = backdrop(W, H)
    panels = []
    panels.append(label(to_pil(render_v359(W, H, scale, cx, cy, base, hx, hy)), 'v3.59 (your screenshot): blobs and streaks',
                        'ten spirit-blue discs, the drips as vertical ribbons'))
    shots = [(0.25, 0.25, 0.45, 'v3.60: opening (0.25 s)', 'the lip and the swirl open first'),
             (2.0, 2.0, 1.0, 'v3.60: open (2 s)', 'void, spirals, falling rings, lip, wisps, embers'),
             (4.9, 4.9, 0.35, 'v3.60: closing (4.9 s)', 'it draws in to its centre and fades')]
    for (age, now_off, amt, t, sub) in shots:
        grow = min(1.0, age / 0.45)
        k = (0.35 + 0.65 * grow) * (0.6 + 0.4 * amt)
        tris = gate(exe, 40.0 + now_off, age, amt, hx * k, hy * k)
        panels.append(label(to_pil(render_gate(tris, W, H, scale, cx, cy, base)), t, sub))
    tris = gate(exe, 42.0, 2.0, 1.0, hx, hy, hidden=1)
    dim = render_gate([[x[0]] + [[p[0], p[1], p[2], p[3] * 0.45] + p[4:] for p in x[1:]] for x in tris], W, H, scale, cx, cy, base)
    panels.append(label(to_pil(dim), 'v3.60: behind a wall (hidden pass)', 'lip and swirl only, at 45 %'))
    tris = gate(exe, 42.0, 2.0, 1.0, hx, hy, detail=0.35)
    panels.append(label(to_pil(render_gate(tris, W, H, scale, cx, cy, base)), 'v3.60: thinned budget (35 %)',
                        'fewer segments, wisps and embers'))
    pw, ph = panels[0].size
    sheet = Image.new('RGB', (pw * 3, ph * 2 + 40), (18, 18, 22))
    for i, p in enumerate(panels):
        sheet.paste(p, ((i % 3) * pw, 40 + (i // 3) * ph))
    d = ImageDraw.Draw(sheet)
    try:
        f = ImageFont.truetype('segoeui.ttf', 18)
    except OSError:
        f = ImageFont.load_default()
    d.text((12, 9), 'SH4 Refined v3.60 FI360: Reveal Method\'s portal under Spirit Vision (the C code\'s own triangles; '
                    'the edge world is a stand-in). Thermal Vision keeps the dark, lifeless tar.', fill=(230, 230, 230), font=f)
    sheet.save(os.path.join(out, 'portal_spirit_sheet.png'))
    frames = []
    for i in range(24):
        tris = gate(exe, 40.0 + i / 12.0, 2.0 + i / 12.0, 1.0, hx, hy)
        frames.append(to_pil(render_gate(tris, W, H, scale, cx, cy, base)).convert('P', palette=Image.ADAPTIVE, colors=128))
    frames[0].save(os.path.join(out, 'portal_spirit.gif'), save_all=True, append_images=frames[1:], duration=83, loop=0)
    print('wrote', os.path.join(out, 'portal_spirit_sheet.png'), 'and', os.path.join(out, 'portal_spirit.gif'))


# ---------------------------------------------------------------- v3.61 GX361: the filled gate (FadeInSpiritLook 1)
# The gate's triangles are the C code's own (fadein_sim.h FiSvGateFilled through --svdump ... 1). The victims' threads are
# drawn here as fadein.inc's FiOwnStrands draws them under the filled gate, with fadein_sim.h's numbers: a pale thread
# (kFiPalSpirit.str, strength 0.92 x 0.80, a light running along it) whose light is FiSvRoot's share (FI_SVF_ROOT_K = 0.10
# at the portal end, 1 from 35 % of its length on), over a dark sleeve (2.4 x its width + 1, strength 1 - that share).
ROOT_K = 0.10  # = FI_SVF_ROOT_K


def root(s, lr):
    t = min(max(s / lr, 0.0), 1.0) if lr > 1 else 1.0
    t = t * t * (3 - 2 * t)
    return ROOT_K + (1 - ROOT_K) * t, 1 - t


def strand_tris(a, b, now, i, hw0=2.2):
    """One victim's thread a -> b (plane u, v, off): the dark sleeve's triangles (kind 1) and the light's (kind 2)."""
    n = 9
    ln = math.dist(a, b)
    lr = min(max(0.35 * ln, 20.0), 0.5 * 175.0)  # FiSvRootLen
    P = []
    for m in range(n):
        t = m / 8
        p = [a[j] + (b[j] - a[j]) * t for j in range(3)]
        p[1] += 30.0 * 4 * t * (1 - t)  # a little sag
        P.append(p)
    pale = (0.52, 0.78, 1.00)
    out = []
    for kind in (1, 2):
        rows = []
        for m in range(n):
            t = m / 8
            lt, dk = root(ln * t, lr)
            hw = (hw0 - 1.0 * t + 0.6 * math.sin(9 * t + i)) * 0.42  # (wS of kFiPalSpirit)
            if kind == 1:
                k, w, col = dk, hw * 1.6 * 2.4 + 1.6, (1, 1, 1)
            else:
                pul = 0.55
                k = lt * 0.92 * 0.80 * (1 - pul + pul * (0.5 + 0.5 * math.sin(7 * t - 5 * now + i)))
                w, col = hw * 1.6, pale
            m0, m1 = max(m - 1, 0), min(m + 1, n - 1)
            du, dv = P[m1][0] - P[m0][0], P[m1][1] - P[m0][1]
            l = math.hypot(du, dv) or 1.0
            nu, nv = -dv / l * w, du / l * w
            p = P[m]
            rows.append(([p[0] + nu, p[1] + nv, p[2], 0.0, *col], [p[0], p[1], p[2], k, *col], [p[0] - nu, p[1] - nv, p[2], 0.0, *col]))
        for m in range(1, n):
            a0, b0, c0 = rows[m - 1]
            a1, b1, c1 = rows[m]
            out += [[kind, a0, a1, b1], [kind, a0, b1, b0], [kind, b0, b1, c1], [kind, b0, c1, c0]]
    return out


def victim(img, cx, cy, scale, at, rad=26.0):
    """A stand-in for the victim's spirit glow at the threads' body end (Spirit Vision's ghost look is not drawn here)."""
    h, w, _ = img.shape
    gx, gy = np.meshgrid(np.arange(w), np.arange(h))
    s = 900.0 / (900.0 - at[2])
    x0, y0 = cx + at[0] * scale * s, cy + at[1] * scale * s
    d = ((gx - x0) / (rad * scale * s)) ** 2 + ((gy - y0) / (2.6 * rad * scale * s)) ** 2
    g = np.exp(-d * 1.5)[..., None] * np.array([0.35, 0.55, 0.85], dtype=np.float32)
    img[:] = np.minimum(img + g, 1.0)


def main_filled(exe, out):
    W = H = 460 * SS
    hx, hy = 180.0, 171.0
    scale = W * 0.40 / hx
    cx, cy = W / 2, H * 0.47
    base = backdrop(W, H)
    body = (95.0, 150.0, 140.0)  # the victim stands in front of the portal, to its right
    anchors = [(-60.0, -40.0, 0.0), (30.0, -70.0, 0.0), (80.0, 20.0, 0.0), (-20.0, 60.0, 0.0), (40.0, 90.0, 0.0)]

    def with_threads(tris, now, k=1.0):
        extra = []
        for i, a in enumerate(anchors):
            b = (body[0] + 8 * math.sin(i), body[1] - 60 + 25 * i, body[2])
            extra += strand_tris(a, b, now, i)
        extra.sort(key=lambda x: x[0])  # (every sleeve first, then the threads' light: fadein.inc's order)
        if k != 1.0:
            extra = [[t[0]] + [p[:3] + [p[3] * k] + p[4:] for p in t[1:]] for t in extra if t[0] == 2]
        return tris + extra

    panels = []
    t60 = gate(exe, 42.0, 2.0, 1.0, hx, hy)
    panels.append(label(to_pil(render_gate(t60, W, H, scale, cx, cy, base)), 'v3.60 (your v3.60 QA): the open gate',
                        'a see-through middle, a pale core, a lit ring'))
    shots = [(0.25, 0.45, 'v3.61: opening (0.25 s)', 'the dark disc grows with the portal'),
             (2.0, 1.0, 'v3.61: open (2 s), a victim held', 'filled dark disc, tendrils and threads rising out of it'),
             (4.9, 0.35, 'v3.61: closing (4.9 s)', 'it draws in and fades')]
    for (age, amt, t, sub) in shots:
        grow = min(1.0, age / 0.45)
        k = (0.35 + 0.65 * grow) * (0.6 + 0.4 * amt)
        tris = gate(exe, 40.0 + age, age, amt, hx * k, hy * k, filled=1)
        img = base.copy()
        if age == 2.0:
            victim(img, cx, cy, scale, body)
            tris = with_threads(tris, 40.0 + age)
        panels.append(label(to_pil(render_gate(tris, W, H, scale, cx, cy, img)), t, sub))
    tris = gate(exe, 42.0, 2.0, 1.0, hx, hy, hidden=1, filled=1)
    dim = render_gate([[x[0]] + [[p[0], p[1], p[2], p[3] * 0.45] + p[4:] for p in x[1:]] for x in tris], W, H, scale, cx, cy, base)
    panels.append(label(to_pil(dim), 'v3.61: behind a wall (hidden pass)', 'a faint blue sheen and the tendrils, at 45 %'))
    tris = gate(exe, 42.0, 2.0, 1.0, hx, hy, detail=0.35, filled=1)
    panels.append(label(to_pil(render_gate(tris, W, H, scale, cx, cy, base)), 'v3.61: thinned budget (35 %)',
                        'fewer segments and tendrils; still filled'))
    pw, ph = panels[0].size
    sheet = Image.new('RGB', (pw * 3, ph * 2 + 40), (18, 18, 22))
    for i, p in enumerate(panels):
        sheet.paste(p, ((i % 3) * pw, 40 + (i // 3) * ph))
    d = ImageDraw.Draw(sheet)
    try:
        f = ImageFont.truetype('segoeui.ttf', 18)
    except OSError:
        f = ImageFont.load_default()
    d.text((12, 9), 'SH4 Refined v3.61 GX361: Spirit Vision\'s portal filled (the C code\'s own triangles; the edge world and the '
                    'victim\'s glow are stand-ins). Thermal Vision keeps the dark tar.', fill=(230, 230, 230), font=f)
    sheet.save(os.path.join(out, 'portal_spirit_filled_sheet.png'))
    frames = []
    for i in range(24):
        tris = with_threads(gate(exe, 40.0 + i / 12.0, 2.0 + i / 12.0, 1.0, hx, hy, filled=1), 40.0 + i / 12.0)
        img = base.copy()
        victim(img, cx, cy, scale, body)
        frames.append(to_pil(render_gate(tris, W, H, scale, cx, cy, img)).convert('P', palette=Image.ADAPTIVE, colors=128))
    frames[0].save(os.path.join(out, 'portal_spirit_filled.gif'), save_all=True, append_images=frames[1:], duration=83, loop=0)
    print('wrote', os.path.join(out, 'portal_spirit_filled_sheet.png'), 'and', os.path.join(out, 'portal_spirit_filled.gif'))


if __name__ == '__main__':
    if len(sys.argv) > 3 and sys.argv[3] == 'filled':  # v3.61 GX361: py -3.10 tools/portal_spirit_preview.py EXE OUT filled
        main_filled(sys.argv[1], sys.argv[2])
    else:
        main()
