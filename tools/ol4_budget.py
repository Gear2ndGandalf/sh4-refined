r"""ol4_budget.py: the Options text pool's budget (v3.81.1). layout.inc's Ol4Add pools every menu text; the layout test
counts the layout data's texts only, so the texts other units pool (chances.inc, dof.inc, fxrows.inc, hbody.inc,
difficulty.inc, monwatch.inc, ...) went uncounted and v3.81.0 overran the pool. This gate counts them from the source
(an upper bound: every distinct OLW_ name or string literal given to Ol4Add outside layout.inc, directly or through an
array named in the call) and checks test\layout_sim_test.c's OL_EXTRA covers it and OL_POOL equals layout.inc's OL4_N.
Usage: py -3 tools\ol4_budget.py [sandbox root]   exit 0 = fits."""
import glob, io, os, re, sys
root = sys.argv[1] if len(sys.argv) > 1 else os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')
src = os.path.join(root, 'src')
TOK = re.compile(r'OLW_\w+|"(?:[^"\\]|\\.)*"')
def strip(s):
    return re.sub(r'//[^\n]*', '', s)
def array_tokens(text, pos, name):
    best = None
    for m in re.finditer(r'\b' + re.escape(name) + r'\s*(?:\[[^\]]*\]\s*)+=\s*\{', text[:pos]):
        best = m
    if not best:
        return None
    i = best.end() - 1; depth = 0
    for j in range(i, len(text)):
        if text[j] == '{': depth += 1
        elif text[j] == '}':
            depth -= 1
            if depth == 0:
                return set(TOK.findall(text[i:j]))
    return None
fail = 0; extra = set(); notes = []
for p in sorted(glob.glob(os.path.join(src, '*.inc')) + glob.glob(os.path.join(src, '*.c'))):
    b = os.path.basename(p)
    if b == 'layout.inc' or '.bak' in b or re.search(r'_v\d', b):
        continue
    t = strip(io.open(p, encoding='utf-8', errors='replace').read())
    mine = set()
    for m in re.finditer(r'\bOl4Add\(', t):
        if t[max(0, m.start() - 11):m.start()] == 'static int ':
            continue
        i = m.end(); depth = 1; j = i
        while depth and j < len(t):
            depth += t[j] == '('; depth -= t[j] == ')'; j += 1
        arg = t[i:j - 1].strip()
        toks = TOK.findall(arg)
        if toks:
            mine.update(toks)
            continue
        am = re.match(r'(\w+)\s*\[', arg)
        if am:
            got = array_tokens(t, m.start(), am.group(1))
            if got is None:
                print('FAIL  %s: Ol4Add(%s): the array is not found' % (b, arg)); fail += 1
            else:
                mine.update(got)
            continue
        if re.match(r'd->(label|desc)$', arg):
            continue  # a layout row's own words: the layout test counts them
        print('FAIL  %s: Ol4Add(%s): an argument this gate cannot count (give it an OLW_ name, a literal or an array)' % (b, arg)); fail += 1
    if mine:
        notes.append('%s %d' % (b, len(mine)))
    extra |= mine
n = len(extra)
lay = io.open(os.path.join(src, 'layout.inc'), encoding='utf-8', errors='replace').read()
tst = io.open(os.path.join(root, 'test', 'layout_sim_test.c'), encoding='utf-8', errors='replace').read()
ol4n = int(re.search(r'#define OL4_N (\d+)', lay).group(1))
pool = int(re.search(r'#define OL_POOL (\d+)', tst).group(1))
em = re.search(r'#define OL_EXTRA (\d+)', tst)
ex = int(em.group(1)) if em else -1
print('pool texts outside layout.inc: %d (%s)' % (n, ', '.join(notes)))
for ok, msg in ((pool == ol4n, 'the test\'s OL_POOL %d is layout.inc\'s OL4_N %d' % (pool, ol4n)),
                (ex >= n, 'the test\'s OL_EXTRA %d covers the %d texts pooled outside layout.inc' % (ex, n))):
    print(('ok    ' if ok else 'FAIL  ') + msg); fail += not ok
sys.exit(1 if fail else 0)
