"""v4.8.0 HDPIC: the round trip of tools/hdpics_pack.py (test/build_hdpics_pack_test.cmd): pictures made here, packed, read back; then the C reader
(out/hdpics_sim_test.exe) reads the folder by the game's own rules."""
import os, shutil, struct, subprocess, sys
import numpy as np
from PIL import Image
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, '..', 'tools'))
import hdpics_pack as P
n = bad = 0


def T(ok, text):
    global n, bad
    n += 1
    if not ok:
        bad += 1
        print('FAIL', text)


def run(src, dst, *more):
    return subprocess.run([sys.executable, '-B', os.path.join(HERE, '..', 'tools', 'hdpics_pack.py'), '--in', src, '--out', dst, '--jobs', '2', *more], capture_output=True, text=True)


def level(path, want):
    b = open(path, 'rb').read()
    h, w = struct.unpack_from('<2I', b, 12)
    five, at = b[84:88] == b'DXT5', 128
    for l in range(want):
        at += ((w + 3) // 4) * ((h + 3) // 4) * (16 if five else 8)
        w, h = max(1, w // 2), max(1, h // 2)
    return P.decode(b[at:], w, h, five)


def main():
    root = os.path.join(HERE, 'out', 'hdpics_pack')
    shutil.rmtree(root, ignore_errors=True)
    src, dst = os.path.join(root, 'in'), os.path.join(root, 'out')
    os.makedirs(src)
    rng = np.random.default_rng(4)
    y, x = np.mgrid[0:448, 0:1368].astype(np.float32)
    dark = np.stack([18 + 14 * np.sin(x / 210) + y / 40, 14 + 10 * np.sin(x / 210) + y / 50, 12 + y / 60], 2) + rng.normal(0, 1.2, (448, 1368, 1))
    dark = np.clip(np.rint(dark), 0, 255).astype(np.uint8)
    Image.fromarray(dark).save(os.path.join(src, '00000000000000aa.png'))
    icon = np.zeros((512, 512, 4), np.uint8)  # a bright disc on clear black: nothing dark may come in at its edge
    yy, xx = np.mgrid[0:512, 0:512]
    r = np.hypot(yy - 255.5, xx - 255.5)
    icon[..., 3] = np.clip((200 - r) * 64, 0, 255)
    icon[icon[..., 3] > 0, :3] = (230, 180, 90)
    Image.fromarray(icon, 'RGBA').save(os.path.join(src, '00000000000000BB.png'))
    grid = np.where(((yy // 1 + xx // 1) & 1)[..., None] == 1, 255, 0).astype(np.uint8).repeat(3, 2)
    Image.fromarray(grid).save(os.path.join(src, '00000000000000cc.png'))
    good = ('# a comment\n00000000000000aa\tdark memo\tmemo\t2\t684\t86\t512\t224\t512\t256\n00000000000000BB\tdisc\ticon\t4\t128\t0\t128\t128\t128\t128\n'
            '00000000000000cc\tgrid\tmap\t4\t128\t0\t128\t128\t128\t128\n')
    lst = os.path.join(src, 'list.tsv')
    open(lst, 'w').write(good)
    o = run(src, dst)
    T(o.returncode == 0 and o.stdout.count('PSNR') == 3, 'the run: %s %s' % (o.stdout, o.stderr[-400:]))
    print(o.stdout, end='')
    m = open(os.path.join(dst, 'manifest.tsv'), 'rb').read()
    T(m.startswith(b'format\t1\nkey\tname\tkind') and m.count(b'\n') == 5, 'the manifest')
    f = lambda k: os.path.join(dst, k + '.dds')
    a = level(f('00000000000000aa'), 0)
    T(a.shape == (448, 1368, 3) and P.psnr(a.astype(np.float32), dark.astype(np.float32)) > 42, 'the dark picture: %.2f dB' % P.psnr(a.astype(np.float32), dark.astype(np.float32)))
    T(np.abs(a.astype(np.float32).mean((0, 1)) - dark.mean((0, 1))).max() < .25, 'its mean')
    b = level(f('00000000000000bb'), 0)
    T(np.abs(b[..., 3].astype(int) - icon[..., 3]).max() <= 26, 'the alpha: %d off' % np.abs(b[..., 3].astype(int) - icon[..., 3]).max())
    T(b[..., 3][r > 202].max() == 0 and b[..., 3][r < 194].min() == 255, 'clear stays clear, solid stays solid')
    for l in range(6):
        c = level(f('00000000000000bb'), l)
        k = c[..., 3] > 8
        T(np.abs(c[k][:, :3].astype(int) - (230, 180, 90)).max() <= 9, 'level %d: another colour at the edge: %d off' % (l, np.abs(c[k][:, :3].astype(int) - (230, 180, 90)).max()))
    T(np.abs(level(f('00000000000000cc'), 3).astype(int) - 188).max() <= 5, 'black and white mixed in linear light: %d, not 188' % level(f('00000000000000cc'), 3).mean())
    T(struct.unpack_from('<I', open(f('00000000000000aa'), 'rb').read(), 28)[0] == 8 and struct.unpack_from('<I', open(f('00000000000000bb'), 'rb').read(), 28)[0] == 8, 'levels down to 4 texels')
    exe = os.path.join(HERE, 'out', 'hdpics_sim_test.exe')
    c = subprocess.run([exe, dst], capture_output=True, text=True)
    T(c.returncode == 0 and ': 3 pictures' in c.stdout, 'the C reader: ' + c.stdout[-500:])
    o = run(src, os.path.join(root, 'dith'), '--dither', '0.5', '--only', '00000000000000aa')
    T(o.returncode == 0 and '1 pictures' in o.stdout and '2 without' in o.stdout, 'one picture, dithered: ' + o.stdout + o.stderr[-300:])
    clear = np.dstack([dark, np.zeros(dark.shape[:2], np.uint8)])
    Image.fromarray(clear, 'RGBA').save(os.path.join(src, '00000000000000ee.png'))
    open(lst, 'w').write('00000000000000ee\tpaper\tmap\t2\t684\t86\t512\t224\t512\t256\n')
    o = run(src, os.path.join(root, 'clear'))
    a = level(os.path.join(root, 'clear', '00000000000000ee.dds'), 2) if o.returncode == 0 else np.zeros((1, 1, 3))
    T('DXT1' in o.stdout and abs(float(a.mean()) - float(dark.mean())) < 1, 'an alpha of 0 everywhere is no alpha, its levels are not black: ' + o.stdout)
    half = clear.copy()  # a memo: clear beside a patch in the middle, and its colour there is part of the picture
    half[100:300, 500:800, 3] = 255
    Image.fromarray(half, 'RGBA').save(os.path.join(src, '00000000000000ff.png'))
    for kind, kept in (('memo', True), ('menu', True), ('icon', False)):
        open(lst, 'w').write('00000000000000ff\tpage\t%s\t2\t684\t86\t512\t224\t512\t256\n' % kind)
        o = run(src, os.path.join(root, kind))
        for l in (0, 2):
            a = level(os.path.join(root, kind, '00000000000000ff.dds'), l).astype(np.float32) if o.returncode == 0 else np.zeros((448 >> l, 1368 >> l, 4), np.float32)
            b = dark.reshape(448 >> l, 1 << l, 1368 >> l, 1 << l, 3).astype(np.float32).mean((1, 3))
            e = np.abs(a[..., :3] - b)[:, :400 >> l].mean()
            T('DXT5' in o.stdout and a[2, 2, 3] == 0 and a[200 >> l, 600 >> l, 3] == 255 and (e < 2.5) == kept, '%s, level %d: the colour under clear texels is %.1f off: %s' % (kind, l, e, o.stdout + o.stderr[-300:]))
    open(lst, 'w').write('00000000000000ff\tpage\tmemo\t2\t684\t86\t512\t224\t512\t256\n')
    row = P.read_list(lst)[0]
    q = dark[:, 172:1196].reshape(224, 2, 512, 2, 3).astype(np.float32).mean((1, 3))
    png = os.path.join(src, '00000000000000ff.png')
    T(P.colour_wrong(row, png, (512, 256, None, q)) is None, 'its own colours are taken')
    q2 = q.copy()
    q2[:60, :60] += 60
    T('colour' in (P.colour_wrong(row, png, (512, 256, None, q2)) or ''), 'another colour in one corner, where it is clear, is refused')
    row['kind'] = 'icon'
    T(P.colour_wrong(row, png, (512, 256, None, q2)) is None, 'icons: not asked')
    for line, why in (('00000000000000aa\tx\tmemo\t2\t680\t84\t512\t224\t512\t256\n', 'its line says'), ('00000000000000aa\tx\tbook\t2\t684\t86\t512\t224\t512\t256\n', 'kind'),
                      ('00000000000000a\tx\tmemo\t2\t684\t86\t512\t224\t512\t256\n', 'hex'), ('00000000000000dd\tx\tmemo\t2\t684\t86\t512\t224\t512\t256\n', 'no '),
                      ('00000000000000aa\tx\tmemo\t2\t684\t286\t512\t224\t512\t256\n', 'centre'), ('00000000000000aa\tx\tmemo\t2\t684\n', 'fields')):
        open(lst, 'w').write(line)
        o = run(src, os.path.join(root, 'no'))
        T(o.returncode != 0 and why in o.stdout + o.stderr and not os.path.exists(os.path.join(root, 'no', 'manifest.tsv')), 'refused (%s): %s %s' % (why, o.stdout, o.stderr[-300:]))
    shutil.rmtree(root, ignore_errors=True)
    print('%shdpics_pack_test: %d checks, %d failed' % ('FAIL: ' if bad else '', n, bad))
    return bad != 0


if __name__ == '__main__':
    sys.exit(main())
