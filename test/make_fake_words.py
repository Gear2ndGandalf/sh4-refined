"""v3.95.0 KEYS: a "fake language" from src\\ol_keys.inc: every text about 30 % longer, with accents, its % marks kept.
Usage: py -3 -I make_fake_words.py OUT.txt   (UTF-8 with a BOM, CR LF)"""
import os, re, sys
here = os.path.dirname(os.path.abspath(__file__))
src = open(os.path.join(here, '..', 'src', 'ol_keys.inc'), encoding='ascii').read()
SPEC = re.compile(r'(%%|%[-+#0]*\d*(?:\.\d+)?(?:hh|h|ll|l)?[diouxXeEfgGcsp]|%)')
UP = str.maketrans('AEIOUaeiouCcNn', 'ÀÉÎÖÜàéîöüÇçÑñ')
out = ['# fake language for the tests']
rows = re.findall(r'^    \{ "(\w+)", "((?:\\.|[^"\\])*)", \'(\w)\', \d+(?:, "\w+")? \},', src, re.M)
for key, en, kind in rows:
    en = re.sub(r'\\(.)', r'\1', en).strip()
    parts = SPEC.split(en)
    tr = ''.join(p if i % 2 else p.translate(UP) for i, p in enumerate(parts))
    out.append('%s = %s %s' % (key, tr, 'ø' * max(1, len(en) * 3 // 10 - 1)))
open(sys.argv[1], 'w', encoding='utf-8-sig', newline='\r\n').write('\n'.join(out) + '\n')
print('%d fake texts' % len(rows))
