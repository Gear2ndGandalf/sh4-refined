r"""v3.97.0 ROWS: test\data\perows_table.txt (Playable Eileen's own print of SH4PE_Rows, p1450\out_text\table.txt) -> out\perows_table.h, the table of the
stand-in test\perows_dsound.c. usage: perows_table.py IN OUT [ROWS [IDS LEFT OUT]]  (v3.115.0 X2: data\perows_table_158.txt, 46 rows: p1580\out_text\table.txt)"""
import sys
heads, rows, words, gone = [], [], [], 0
def q(s): return '"' + s.replace('\\', '\\\\').replace('"', '\\"') + '"'
def f(s): return s + ('f' if '.' in s else '.0f')
for l in open(sys.argv[1], encoding='ascii').read().splitlines():
    c = l.split('|')
    if c[0] == 'head': heads.append(c[2])
    if c[0] != 'row': continue
    if len(sys.argv) > 4 and c[1] in sys.argv[4].split(','): gone += 1; continue  # v3.117.0 REGEN: a later version without these rows
    # row|id|label|help|kind|when|flags|mark|head|page|lo|hi|step|def|unit|keys|value|why|note|words
    n, w = len(rows), c[19].split(',') if c[19] else []
    if w: words.append('static const char *const kW%d[] = { %s };' % (n, ', '.join(map(q, w))))
    rows.append('    { %s, %s, %s, %s, %s, %s, %s, %s, %s, %d, 0, %s, %s, %s, %s, %s, %d, %s, %s },' % (c[1], q(c[2]), q(c[3]), c[4], c[5], c[6], c[7], c[8], c[9],
                c[15].count('/'), f(c[10]), f(c[11]), f(c[12]), f(c[13]), 'kW%d' % n if w else '0', len(w), q(c[14]) if c[14] else '0', q(c[15])))
assert len(rows) + gone == (int(sys.argv[3]) if len(sys.argv) > 3 else 57) and len(heads) == 6
open(sys.argv[2], 'w').write('\n'.join(words) + '\nstatic const char *const kHeads[] = { "", ' + ', '.join(map(q, heads)) + ' };\n#define ROWS_N %d\n' % len(rows) +
                             'static const PeRow kRows[ROWS_N] = {\n' + '\n'.join(rows) + '\n};\n')
