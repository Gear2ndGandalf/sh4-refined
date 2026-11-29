"""v3.63 WA363: the Wide Art mock-up sheet, from the loader's own numbers and the converted pack file.
  py -3.10 -I tools/wa363_mockup.py PACKDIR OUT.png --data DATADIR [--shot SHOT.webp]
1. Extracts the original's level 0 (by the manifest's key, from DATADIR) next to OUT.png (wa363_original.raw).
2. Builds and runs tools/wa363_dump.c (tools/build_wa363_dump.cmd: cl over src/wideart_sim.h): the loader's check of the
   pack file (WartCheckArt) and, per screen size, the batch side quads (WartBatchSides) and the sprite plan (WartSpritePlan).
3. Draws each size at the game's resolution the way the flush does: the interface set (the 4:3 canvas in the middle),
   the picture's vertices at u + x0 in the wide texture, the side quads with their u, bilinear texel sampling; black
   where nothing is drawn. Then scales it for the sheet. Rows: 16:10, 16:9, 21:9, 32:9 (the backdrop as drawn), and
   32:9 with the Options page (the 4:3 middle of the user's 32:9 screenshot SHOT pasted over the middle, for context).
   Yellow ticks: the 4:3 picture's edges. The label gives the plan's numbers and the sprite plan's largest u difference
   from the batch draw across the screen (both paths draw the same picture)."""
import argparse, os, subprocess, sys
import numpy as np
from PIL import Image, ImageDraw
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import wideart_pack as wp  # noqa: E402

SIZES = [(1920, 1200, '16:10'), (2560, 1440, '16:9'), (3440, 1440, '21:9'), (5120, 1440, '32:9')]


def run_dump(packdir, raw):
    exe = os.path.join(HERE, 'out_wa363', 'wa363_dump.exe')
    r = subprocess.run(['cmd', '/c', os.path.join(HERE, 'build_wa363_dump.cmd')], capture_output=True, text=True)
    if r.returncode or not os.path.exists(exe):
        sys.exit('build failed:\n' + r.stdout + r.stderr)
    args = [exe, packdir, raw]
    for w, h, _ in SIZES:
        args += [str(w), str(h)]
    out = subprocess.run(args, capture_output=True, text=True, check=True).stdout
    arts, sizes = [], {}
    for line in out.splitlines():
        kv = dict(p.split('=', 1) for p in line.split(' ')[1:] if '=' in p)
        if line.startswith('art '):
            arts.append(kv)
        elif line.startswith('size '):
            sizes[(int(kv['w']), int(kv['h']))] = kv
    return arts, sizes, out


def sample(tex, u, v):
    """Bilinear, texel centres at +0.5, clamped (the game's CLAMP address mode). tex: (h, w, 4) float."""
    h, w = tex.shape[:2]
    x = np.clip(u - 0.5, 0, w - 1)
    y = np.clip(v - 0.5, 0, h - 1)
    x0 = np.floor(x).astype(int); y0 = np.floor(y).astype(int)
    x1 = np.minimum(x0 + 1, w - 1); y1 = np.minimum(y0 + 1, h - 1)
    fx = (x - x0)[None, :, None]; fy = (y - y0)[:, None, None]
    a = tex[y0][:, x0]; b = tex[y0][:, x1]; c = tex[y1][:, x0]; d = tex[y1][:, x1]
    return (a * (1 - fx) + b * fx) * (1 - fy) + (c * (1 - fx) + d * fx) * fy


def render(tex, art, kv, w, h):
    s = float(kv['s']); x0 = int(art['x0'])
    L = [float(t) for t in kv['L'].split(',')]; R = [float(t) for t in kv['R'].split(',')]
    mask = int(kv['mask'])
    px = np.arange(w) + 0.5
    x = 256.0 + (px - w / 2.0) * (512.0 * s / w)  # interface set: canvas x of each pixel column
    u = np.full(w, np.nan)
    c = (x >= 0) & (x <= 512)
    u[c] = x[c] + x0  # the picture: its u (0 .. 512 at x 0 .. 512) + x0
    if mask & 1:
        m = (x >= L[0]) & (x < 0)
        u[m] = L[2] + (x[m] - L[0]) * (L[3] - L[2]) / (L[1] - L[0])
    if mask & 2:
        m = (x > 512) & (x <= R[1])
        u[m] = R[2] + (x[m] - R[0]) * (R[3] - R[2]) / (R[1] - R[0])
    v = (np.arange(h) + 0.5) * 448.0 / h
    img = np.zeros((h, w, 3), np.float32)
    ok = ~np.isnan(u)
    if ok.any():
        img[:, ok] = sample(tex, u[ok], v)[..., :3]
    # the sprite path (WartSpritePlan): over the 4:3 picture its u must be the stock sprite's u(x) (0x564F00: u0 + 0.5 at
    # x 0, u1 - 0.5 at x 512) + x0, i.e. the original drawn exactly as the game draws it
    du = 0.0
    if int(kv['sprite']) == 1:
        nx0, nx1, nu0, nu1 = float(kv['nx0']), float(kv['nx1']), int(kv['nu0']), int(kv['nu1'])
        us = (nu0 + 0.5) + (x - nx0) * ((nu1 - 0.5) - (nu0 + 0.5)) / (nx1 - nx0)
        stock = 0.5 + x * (511.0 / 512.0) + x0
        mid = c & (x >= nx0) & (x <= nx1)
        du = float(np.max(np.abs(us[mid] - stock[mid]))) if mid.any() else 0.0
    return np.clip(img, 0, 255).astype(np.uint8), du


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('packdir')
    ap.add_argument('out')
    ap.add_argument('--data', required=True)
    ap.add_argument('--shot')
    a = ap.parse_args()
    rows, order = wp.read_manifest(os.path.join(a.packdir, 'manifest.tsv'))
    key = order[0]
    o = wp.find_original(key, a.data)
    raw = os.path.join(os.path.dirname(os.path.abspath(a.out)), 'wa363_original.raw')
    open(raw, 'wb').write(o[3])
    arts, sizes, text = run_dump(os.path.abspath(a.packdir), raw)
    print(text)
    art = arts[0]
    if art['check'] != 'ok':
        sys.exit('the loader refuses the pack file: ' + art['check'])
    w, h, tex = wp.read_dds(os.path.join(a.packdir, key + '.dds'))
    texf = np.zeros((h, int(art['tex_w']), 4), np.float32)  # the texture as the loader makes it (WartPadRow)
    texf[:, :w] = tex
    texf[:, w:] = tex[:, -1:]
    RH, pad = 250, 42
    panels = []
    for W, H, lab in SIZES:
        kv = sizes[(W, H)]
        img, du = render(texf, art, kv, W, H)
        panels.append((lab, W, H, kv, img, du, False))
    if a.shot:  # 32:9 with the Options page of the user's screenshot (its 4:3 middle: x 625 .. 1375, y 281 .. 843 of 2000 x 1125)
        W, H, lab = SIZES[-1]
        img = panels[-1][4].copy()
        shot = Image.open(a.shot).convert('RGB').crop((625, 281, 1375, 843))
        cw = int(round(H * 4 / 3))
        page = np.asarray(shot.resize((cw, H), Image.LANCZOS))
        img[:, (W - cw) // 2:(W - cw) // 2 + cw] = page
        panels.append((lab + ' + the Options page', W, H, sizes[(W, H)], img, panels[-1][5], True))
    sw = max(int(round(RH * W / H)) for _, W, H, *_ in panels)
    sheet = Image.new('RGB', (sw + 20, sum(RH + pad for _ in panels) + 40), (24, 24, 28))
    d = ImageDraw.Draw(sheet)
    d.text((10, 8), 'v3.63 WA363 Wide Art, Options backdrop (snap_option, key %s): drawn from the loader\'s numbers '
           '(wideart_sim.h via tools/wa363_dump.c)\nand the pack file %s.dds; yellow ticks = the 4:3 picture' % (key, key),
           fill=(235, 235, 235))
    y = 40
    for lab, W, H, kv, img, du, page in panels:
        rw = int(round(RH * W / H))
        im = Image.fromarray(img).resize((rw, RH), Image.LANCZOS)
        L = [float(t) for t in kv['L'].split(',')]
        info = ('%s %dx%d (S %.3f): sides %s, left quad x %.1f..0 (u %.1f..%.0f), right 512..%.1f (u %.0f..%.1f)\nsprite path: '
                'over the 4:3 picture its u is the stock sprite u + x0 within %.5f texel%s' % (lab, W, H, float(kv['s']), {'3': 'both', '0': 'none'}.get(kv['mask'], kv['mask']),
                                                               L[0], L[2], L[3], float(kv['R'].split(',')[1]), float(kv['R'].split(',')[2]),
                                                               float(kv['R'].split(',')[3]), du,
                                                               '; the middle: the user\'s 32:9 shot (v3.62) for the page' if page else ''))
        d.text((10, y + 8), info, fill=(220, 220, 220))
        xo = 10 + (sw - rw) // 2
        sheet.paste(im, (xo, y + pad - 4))
        for tx in ((W - H * 4 / 3) / 2, (W + H * 4 / 3) / 2):
            X = xo + tx * rw / W
            d.line([(X, y + pad - 10), (X, y + pad - 5)], fill=(255, 200, 0), width=2)
            d.line([(X, y + pad + RH - 3), (X, y + pad + RH + 2)], fill=(255, 200, 0), width=2)
        y += RH + pad
    sheet.save(a.out)
    print('sheet', a.out, sheet.size)


if __name__ == '__main__':
    main()
