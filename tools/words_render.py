r"""v3.95.0 FIT: pictures of every Options page, the pause list and the Extra Menu with translated menu words.

usage: py -3.10 tools\words_render.py [--words REFINED.TXT] [--pages id,id,...] [--out DIR] [--name NAME] [--font SHEET.sh4font]
       py -3 -I tools\words_render.py --spec OUT.txt      only the pages as the test reads them (no Pillow needed)
  --words  a pack's text\refined.txt (default: the fake language of test\make_fake_words.py); "-" = English
  --out    default staging\scratch_FIT beside the tree if it exists, else test\out\words_render

The pages, rows, values and lines come from staging\options_layout\tools\layout_data.py, the pause menu's from src\extramenu.inc and
src\camera.inc. Where everything stands, how wide it is and what is cut is asked of the C code: test\out\words_fit_test.exe --cli
(test\build_words_fit_test.cmd builds it). This file only draws. The game's data\fontdata_kr.bin is read at run time (letter widths; Konami
data, never copied); the letters are drawn from Refined's own fonts\*.sh4font.
Out: sheets\NAME_NN.png (6 pages each), NAME_fit.tsv (page, row, what, shown, whole text, px drawn, px whole).
"""
import importlib.util, os, re, subprocess, sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
KR = os.environ.get('SH4_FONTDATA_KR', 'fontdata_kr.bin')
KIND = {'value': 'v', 'combo': 'v', 'bar': 'b', 'folder': 'f', 'screen': 'f', 'action': 'a', 'back': 'p', 'exit': 'p', 'dynamic': 'v'}


def kind_of(r):  # v3.97.0 OPTIONS: a dynamic row that opens a page is drawn as a folder (Player > Eileen)
    return 'f' if r['kind'] == 'dynamic' and r['opens'] else KIND[r['kind']]


def load(name, path):
    s = importlib.util.spec_from_file_location(name, path)
    m = importlib.util.module_from_spec(s)
    s.loader.exec_module(m)
    return m


def src(name):
    return open(os.path.join(ROOT, 'src', name), encoding='latin-1').read()


def macros():
    return {k: v.replace('\\"', '"') for k, v in re.findall(r'^#define (OLW_\w+)\s+"((?:[^"\\]|\\.)*)"', src('ol_words.h'), re.M)}


def c_list(block, mac):  # the strings and OLW_ names of a C array, comments off
    block = re.sub(r'//[^\n]*|/\*.*?\*/', '', block, flags=re.S)
    return [a if a or not b else mac[b] for a, b in re.findall(r'"((?:[^"\\]|\\.)*)"|\b(OLW_\w+)', block)]


def array(text, name):
    return re.search(name + r'\s*\[[^\]]*\](?:\[[^\]]*\])?\s*=\s*\{(.*?)\};', text, re.S).group(1)


def spec():
    vb = load('valbox_check', os.path.join(HERE, 'valbox_check.py'))
    L = load('layout_data', vb.find_layout())
    out = []
    for c in vb.chances_candidates():
        out.append('C\t' + c)
    cs = src('chances_sim.h')
    names = {n: re.findall(r'"([^"]+)"', re.search(n + r'\[[^\]]*\]\s*=\s*\{(.*?)\};', cs, re.S).group(1)) for n in ('kCnEnemyName', 'kCnItemName')}
    for p in L.PAGES:
        if not p['rows']:
            continue
        out.append('P\t' + p['id'])
        for r in p['rows']:
            out.append('R\t%s\t%s' % (kind_of(r), r['name']))
            vals = [v['label'] for v in r['values']]
            if r['kind'] == 'value' and not vals:  # the Chances rows whose values the game makes
                vals = names['kCnEnemyName'] if 'Enemy' in r['name'] else names['kCnItemName'] if 'Item' in r['name'] else ['100.00 % *']
            if kind_of(r) == 'v':
                out += ['V\t' + v for v in vals or ['On']]
            out += ['D\t' + d for d in [r['desc']] + [v['desc'] for v in r['values']] if d]
    # the pause menu (extramenu.inc pm_layout / pm_draw_body / pm_cam_draw); "*" = the game's own row
    em, cam, mac = src('extramenu.inc'), src('camera.inc'), macros()
    num = lambda pat: int(re.search(pat, em).group(1), 16)
    txt = {}
    for k, s, w in re.findall(r'Encode\((pm_str_\w+), sizeof pm_str_\w+, (?:"([^"]*)"|(OLW_\w+))\)', em):
        txt[k] = s or mac[w]
    eox, step, mid, hdr = num(r'pm_eo_x = (0x\w+)'), num(r'#define PM_CAM_STEP (0x\w+)'), num(r'#define PM_CAM_MID (0x\w+)'), num(r'#define PM_CAM_HDR (0x\w+)')
    k = lambda lst, x, y, al, s: out.append('K\t%s\t%d\t%d\t%d\t%s' % (lst, x, y, al, s))
    rows = ['*Continue', txt['pm_str_pe'], txt['pm_str_cheats'], '*Options', '*Map', '*Scrapbook', '*Quit Game']
    y0 = 0xB6 - (len(rows) - 1) * 0x1C // 2
    for i, s in enumerate(rows):
        k('Pause', 256, y0 + i * 0x1C, 1, s)
    rows = [txt['pm_str_' + n] for n in ('chest', 'save', 'load', 'qsave', 'qload', 'eileen', 'camera', 'float', 'back')]
    y0 = 0xB6 - (len(rows) - 1) * 0x1C // 2
    k('Extra Menu', 256, y0 - 0x2A, 1, txt['pm_str_cheats'])
    for i, s in enumerate(rows):
        if s == txt['pm_str_eileen']:
            k('Extra Menu', eox, y0 + i * 0x1C, 2, s)
            for n in ('dress', 'nurse', 'def'):  # (one after the other at the same place: the picture draws the last)
                k('Extra Menu', eox + 10, y0 + i * 0x1C, 0, txt['pm_str_' + n])
        else:
            k('Extra Menu', 256, y0 + i * 0x1C, 1, s)
    labels, descs = c_list(array(cam, 'kCamRowLabel'), mac), c_list(array(cam, 'kCamRowDesc'), mac)
    opts = [c_list(b, mac) for b in re.findall(r'\{([^{}]*)\}', re.sub(r'//[^\n]*', '', array(cam, 'kCamOptName')))]
    n = len(labels)
    y0 = mid - (n - 1) * step // 2
    k('Camera', 256, y0 - hdr, 1, 'Camera')
    for i, s in enumerate(labels):
        if i == n - 1:
            k('Camera', 256, y0 + i * step, 1, s)
            break
        out.append('G\tCamera\t%d\t%d\t2\t%s' % (eox - 10, y0 + i * step, s))
        out += ['W\t' + v for v in opts[i] or ['1999.5', 'Custom']]
    y = y0 + (n - 1) * step + 0x22
    for s in sorted(descs, key=len):  # (all at one place; the picture draws the last, the longest)
        k('Camera', 256, y, 1, s)
    k('Camera', 256, y + 0x18, 1, txt['pm_str_camhint'])
    k('Camera', 256, y + 0x30, 1, txt['pm_str_camhint2'])
    return '\n'.join(out) + '\n'


class Draw:
    """Text and arrows on the 512 x 448 canvas, drawn as the 4:3 picture (640 x 480 font units)."""
    S = 2.5  # px a font unit while drawing; halved at the end

    def __init__(self, kr, sheet):
        from PIL import Image
        sys.path.insert(0, os.path.join(HERE, 'font'))
        import fontlib, sh4font_samples
        self.Image, self.stock = Image, [fontlib.StockFont(kr, 0), fontlib.StockFont(kr, 1)]
        self.sheet, self.quad, self.cache, self.missing = sh4font_samples.read_sheet(sheet), sh4font_samples.QUAD, {}, {}
        self.imgs = {}
        for f, d in self.sheet['fonts'].items():
            b = bytearray(len(d['pix']) * 2)
            b[0::2] = bytes((x & 15) * 17 for x in d['pix'])
            b[1::2] = bytes((x >> 4) * 17 for x in d['pix'])
            self.imgs[f] = Image.frombytes('L', (d['W'], len(b) // d['W']), bytes(b))

    def glyph(self, f, i):
        if (f, i) not in self.cache:
            s, (qw, qh) = self.sheet, self.quad[f]
            k = s['scale']
            x, y = i % s['cols'] * s['cw'], i // s['cols'] * s['ch']
            g = self.imgs[f].crop((x, y, x + int(qw * k), y + int(qh * k)))
            self.cache[f, i] = g.resize((max(1, round(qw * self.S)), max(1, round(qh * self.S))), self.Image.LANCZOS)
        return self.cache[f, i]

    def new(self):
        self.im = self.Image.new('RGB', (int(640 * self.S), int(480 * self.S)), (26, 24, 26))

    def text(self, f, s, x, y, col, sp=2.5, where=''):
        for line in s.split('|'):
            for dx, c in ((2.0, (4, 4, 4)), (0.0, col)):
                pen = x * 1.25 + dx
                for ch in line:
                    i = ch.encode('cp1252', 'replace')[0] - 0x20
                    if i < 0 or i >= 0xE0:
                        continue
                    k = self.stock[f].kern[i] & 15  # (0x557660: the low nibble moves the pen before the letter, the high one after it)
                    lo = 0 if not i else k - 16 if k >= 8 else k
                    if i:
                        if not self.sheet['fonts'][f]['have'][i] or not self.stock[f].widths[i]:
                            self.missing.setdefault(ch, where)
                        self.im.paste(c, (round((pen + lo) * self.S), round((y * 480 / 448 + dx) * self.S)), self.glyph(f, i))
                    pen += self.stock[f].widths[0] + sp if not i else self.stock[f].advance(i, sp)
            y += 26 * 448 / 480

    def width(self, f, s, sp=2.5):
        return sum(self.stock[f].widths[0] + sp if ch == ' ' else self.stock[f].advance(ch.encode('cp1252', 'replace')[0] - 0x20, sp) for ch in s) / 1.25

    def tri(self, x, y, left, col=(150, 150, 150)):
        from PIL import ImageDraw
        a, b = (x + 8, x) if left else (x, x + 8)
        p = [(a, y + 6), (a, y + 24), (b, y + 15)]
        ImageDraw.Draw(self.im).polygon([(u * 1.25 * self.S, v * 480 / 448 * self.S) for u, v in p], fill=col)

    def box(self, x0, y0, x1, y1, col):
        from PIL import ImageDraw
        k, m = 1.25 * self.S, 480 / 448 * self.S
        ImageDraw.Draw(self.im).rectangle((x0 * k, y0 * m, x1 * k, y1 * m), outline=col, width=2)

    def done(self):
        return self.im.resize((800, 600), self.Image.LANCZOS)


WHITE, GREY, BLUE, DEEP, RED = (225, 225, 225), (150, 150, 150), (80, 150, 255), (40, 90, 170), (255, 110, 110)


def page_picture(d, pg, strip):
    d.new()
    where = pg['id']
    for i, x, sp, s in strip:
        d.text(1, s, x, 68, WHITE if i == pg['lp'] else (80, 80, 80), sp, where)
    d.text(0, pg['title'], 140, 36, WHITE, where=where)
    d.tri(464, 38, False)
    desc = pg.get('desc')
    for r in pg['rows']:
        y, sel = 96 + pg['pitch'] * r['i'], desc and desc[0] == r['i']
        blue = r['kind'] == 'f'
        d.text(0, r['label'], 40, y, RED if sel and not blue else DEEP if sel else BLUE if blue else WHITE, where=where)
        if r['kind'] in 'vb':
            d.tri(pg['l'], y, True)
            d.tri(pg['r'], y, False)
        if r['kind'] == 'f':
            d.tri(pg['l'] + 20, y, False, BLUE)
        if r['kind'] == 'b':
            d.box(pg['l'] + 20, y + 8, pg['l'] + 108, y + 22, GREY)
        if r['value']:
            d.text(0, r['value'], r['x'], y, RED if sel else WHITE, where=where)
    if desc:
        d.text(1, desc[4], 64, desc[1], (200, 200, 200), desc[2], where)
    return d.done()


def pause_picture(d, items):
    d.new()
    last = {}
    for it in items:
        last[it['x'], it['y'], it['align']] = it
    for (x, y, al), it in last.items():
        own = it['en'].startswith('*')
        s = it['text'].lstrip('*')
        w = d.width(0, s)
        d.text(0, s, x if al == 0 else x - w / 2 if al == 1 else x - w, y, (110, 110, 110) if own else WHITE, where='pause')
        if it.get('gt'):
            vx, gt, v = it['gt']
            d.text(0, v, vx, y, WHITE, where='pause')
            d.text(0, '<', 246, y, GREY)
            d.text(0, '>', gt, y, GREY)
    return d.done()


def main():
    a = sys.argv[1:]
    opt = lambda n, dflt: a[a.index(n) + 1] if n in a else dflt
    if '--spec' in a:
        open(opt('--spec', ''), 'w', encoding='cp1252', newline='\n').write(spec())
        return 0
    beside = os.path.join(os.path.dirname(ROOT), 'scratch_FIT')
    out = opt('--out', beside if os.path.isdir(beside) else os.path.join(ROOT, 'test', 'out', 'words_render'))
    os.makedirs(os.path.join(out, 'sheets'), exist_ok=True)
    name = opt('--name', 'fake')
    words = opt('--words', None)
    if words is None:
        words = os.path.join(out, 'fake_words.txt')
        subprocess.run(['py', '-3', '-I', os.path.join(ROOT, 'test', 'make_fake_words.py'), words], check=True, stdout=subprocess.DEVNULL)
    pages = os.path.join(out, 'pages.txt')
    open(pages, 'w', encoding='cp1252', newline='\n').write(spec())
    exe = os.path.join(ROOT, 'test', 'out', 'words_fit_test.exe')
    r = subprocess.run([exe, '--cli', pages, words, KR], stdout=subprocess.PIPE, check=True)
    strip, pgs, pause, english, count, pg = [], [], {}, [], None, None
    fit = []
    for line in r.stdout.decode('cp1252').splitlines():
        f = line.split('\t')
        t = f[0]
        if t == 'S':
            strip.append((int(f[1]), float(f[2]), float(f[3]), f[4]))
            if f[4] != f[5]:
                fit.append(('(page strip)', f[5], 'strip name cut', f[4], f[5], '', ''))
        elif t == 'P':
            pg = dict(lp=int(f[1]), id=f[2], l=int(f[3]), r=int(f[4]), rl=int(f[5]), rv=int(f[6]), pitch=int(f[7]), title=f[9], rows=[])
            pgs.append(pg)
            if f[8] == '1':
                fit.append((pg['id'], '', 'title cut', f[9], f[10], '', ''))
        elif t == 'R':
            pg['rows'].append(dict(i=int(f[1]), kind=f[2], label=f[3], en=f[7], x=int(f[8]), value=f[9]))
            if f[3] != f[4]:
                fit.append((pg['id'], f[7], 'label cut', f[3], f[4], f[5], f[6]))
            pg.setdefault('lw', []).append(float(f[6]))
        elif t == 'V':
            fit.append((pg['id'], int(f[1]), 'value cut', f[2], f[3], f[4], f[5]))
        elif t == 'X':
            fit.append((pg['id'], pg['rows'][int(f[1])]['en'], 'line shortened', f[2], f[3], '', ''))
        elif t == 'D':
            pg['desc'] = (int(f[1]), float(f[2]), float(f[3]), int(f[4]), f[5])
        elif t == 'Q':
            pg['glyphs'] = int(f[1])
        elif t == 'M':
            pause.setdefault(f[1], []).append(dict(x=int(f[2]), y=int(f[3]), align=int(f[4]), text=f[5], en=f[7]))
            if f[5] != f[6]:
                fit.append(('pause: ' + f[1], f[7], 'text cut', f[5], f[6], '', ''))
        elif t == 'N':
            fit.append(('pause: ' + 'Camera', '', 'value cut', f[1], f[2], '', ''))
        elif t == 'G':
            pause[f[1]][-1]['gt'] = (int(f[2]), int(f[4]), f[5])
        elif t == 'E':
            english.append(f[2])
        elif t == 'C':
            count = f[1:]
    for p in pgs:
        for i, x in enumerate(fit):
            if x[0] == p['id'] and x[2] == 'value cut' and isinstance(x[1], int):
                fit[i] = (x[0], p['rows'][x[1]]['en']) + x[2:]
    only = [x for x in opt('--pages', '').split(',') if x]
    d = Draw(KR, opt('--font', os.path.join(ROOT, 'fonts', 'CrimsonText.sh4font')))
    pics = [('%s   rooms %d + %d   about %d of 800 letters' % (p['id'], p['rl'], p['rv'], p['glyphs']), page_picture(d, p, strip)) for p in pgs if (p['id'] in only if only else not p['id'].startswith('free'))]
    pics += [('pause: ' + k, pause_picture(d, v)) for k, v in pause.items() if not only or 'pause:' + k in only]
    from PIL import Image, ImageDraw
    for i in range(0, len(pics), 6):
        six = pics[i:i + 6]
        im = Image.new('RGB', (1600, 622 * ((len(six) + 1) // 2)), (60, 60, 70))
        for j, (cap, q) in enumerate(six):
            im.paste(q, (800 * (j % 2), 622 * (j // 2) + 20))
            ImageDraw.Draw(im).text((800 * (j % 2) + 8, 622 * (j // 2) + 5), cap, fill=(255, 220, 120))
        im.save(os.path.join(out, 'sheets', '%s_%02d.png' % (name, i // 6 + 1)))
    letters = [w for w in english if re.search('[A-Za-z]{2}', w) and not w.startswith('*')]
    with open(os.path.join(out, name + '_fit.tsv' if name != 'fake' else 'fit.tsv'), 'w', encoding='utf-8', newline='\n') as o:
        o.write('page\trow\twhat\tshown\twhole text\tpx drawn\tpx whole\n')
        for x in fit:
            o.write('\t'.join(map(str, x)) + '\n')
        for w in letters:
            o.write('(any)\t%s\tstill English\t\t\t\t\n' % w)
        for ch, p in sorted(d.missing.items()):
            o.write('%s\t\tletter missing\t%s\t\t\t\n' % (p, ch))
        for p in pgs:
            o.write('%s\t\troom labels + values, letters queued\t%d + %d\t%d\t\t\n' % (p['id'], p['rl'], p['rv'], p['glyphs']))
    kinds = {}
    for x in fit:
        kinds[x[2]] = kinds.get(x[2], 0) + 1
    narrow = min(pgs, key=lambda p: (p['rl'], p['rv']))
    print('%s: %d pages, %d sheets; %s; still English %d; letters missing %d; least label room %s %d + %d; most letters queued %d (%s)' % (
        name, len(pics), (len(pics) + 5) // 6, ', '.join('%s %d' % k for k in sorted(kinds.items())) or 'nothing cut', len(letters), len(d.missing), narrow['id'], narrow['rl'],
        narrow['rv'], max(p['glyphs'] for p in pgs), max(pgs, key=lambda p: p['glyphs'])['id']))
    if count:
        print('words file: used %s unknown %s doubled %s empty %s broken %s letters %s marks %s too long %s' % tuple(count))
    return 0


if __name__ == '__main__':
    sys.exit(main())
