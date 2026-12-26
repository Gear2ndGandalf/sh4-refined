# -*- coding: utf-8 -*-
"""audit_keys.py (audit pass 1, unit S1). READ-ONLY on the project; writes only into staging/plan_2026-12/audit/pass1/.

Every ini key the dll READS (GetPrivateProfileInt/String A/W, IniInt, IniStr; literal section and key) against every key
documented (the template table kIniKeys, the README) or shown as an Options row (layout data) or listed as a preset key.

Usage: py -3 -B audit_keys.py [--layout DIR]     (DIR holds layout_data.py; default: the v3.74 sandbox copy, see LAYOUT_DEFAULT)
Outputs (pass1/): keys.tsv (one row per key), keys_disagree.tsv (one row per disagreement), keys_sites.tsv (every read site),
                  keys_dynamic.tsv (reads whose section or key is not a literal: the scripts cannot see those keys).
"""
import functools
import os, re, sys, glob, collections

sys.dont_write_bytecode = True
HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.normpath(os.path.join(HERE, '..', '..', '..', '..'))   # ...\SH4Refined
if os.path.isfile(os.path.join(HERE, '..', 'src', 'sh4windowmod.c')):   # v3.75 B2-02: run from a sandbox (tools\ beside src\): its own root
    ROOT = os.path.normpath(os.path.join(HERE, '..'))
SRC = os.path.join(ROOT, 'src')
OUT = os.path.join(ROOT, 'staging', 'plan_2026-12', 'audit', 'pass1')
README = os.path.join(ROOT, 'README.md')
# The layout data the brief names (staging/options_layout/tools) is the v3.62-era file: 22 pages / 160 rows. The v3.74.0 layout
# (45 pages / 316 rows) is the sandbox copy the last build used. audit_rows.py reports both.
LAYOUT_DEFAULT = os.path.join(ROOT, 'staging', 'v374', 'rev374', 'staging', 'options_layout', 'tools')
LAYOUT_BRIEF = os.path.join(ROOT, 'staging', 'options_layout', 'tools')
if os.path.isfile(os.path.join(LAYOUT_BRIEF, 'layout_data.py')) and not os.path.isfile(os.path.join(LAYOUT_DEFAULT, 'layout_data.py')):
    LAYOUT_DEFAULT = LAYOUT_BRIEF   # v3.75 D: a tree that carries its own layout data (the layout data of record) uses it
SKIP_FILES = {'glyphs_data.h', 'ol_words.h'}

READ_FUNCS = {'GetPrivateProfileIntA', 'GetPrivateProfileIntW', 'GetPrivateProfileStringA', 'GetPrivateProfileStringW',
              'IniInt', 'IniStr', 'IniFlag', 'IniNum'}   # v3.75 D: IniFlag / IniNum (inival_sim.h readers) take (section, key, default, ...) like GetPrivateProfileIntA
WRITE_FUNCS = {'WritePrivateProfileStringA', 'WritePrivateProfileStringW'}
SECTION_FUNCS = {'GetPrivateProfileSectionA', 'GetPrivateProfileSectionNamesA', 'WritePrivateProfileSectionA'}
ALL_FUNCS = READ_FUNCS | WRITE_FUNCS | SECTION_FUNCS


def rd(path):
    with open(path, 'rb') as f:
        return f.read().decode('utf-8', 'replace')


@functools.lru_cache(maxsize=None)   # v3.86: the same files were stripped once per key
def strip_comments(t):
    """Blank // and /* */ comments, keep strings and every offset (so line numbers stay)."""
    out = list(t)
    i, n = 0, len(t)
    while i < n:
        c = t[i]
        if c == '"' or c == "'":
            q = c
            i += 1
            while i < n and t[i] != q:
                if t[i] == '\\':
                    i += 1
                if t[i] == '\n':
                    break
                i += 1
            i += 1
        elif c == '/' and i + 1 < n and t[i + 1] == '/':
            while i < n and t[i] != '\n':
                out[i] = ' '
                i += 1
        elif c == '/' and i + 1 < n and t[i + 1] == '*':
            j = t.find('*/', i + 2)
            j = n if j < 0 else j + 2
            for k in range(i, j):
                if t[k] != '\n':
                    out[k] = ' '
            i = j
        else:
            i += 1
    return ''.join(out)


def split_args(t, p):
    """t[p] is just after '('. Return (list of raw arg strings, index after ')') or (None, p)."""
    args, depth, cur, i, n = [], 1, [], p, len(t)
    while i < n:
        c = t[i]
        if c == '"' or c == "'":
            q = c
            j = i + 1
            while j < n and t[j] != q:
                if t[j] == '\\':
                    j += 1
                j += 1
            cur.append(t[i:j + 1])
            i = j + 1
            continue
        if c in '([{':
            depth += 1
        elif c in ')]}':
            depth -= 1
            if depth == 0:
                args.append(''.join(cur).strip())
                return args, i + 1
        elif c == ',' and depth == 1:
            args.append(''.join(cur).strip())
            cur = []
            i += 1
            continue
        cur.append(c)
        i += 1
    return None, p


LIT = re.compile(r'^(?:"(?:[^"\\]|\\.)*"\s*)+$')


def lit(s):
    if s is None or not LIT.match(s):
        return None
    return ''.join(re.findall(r'"((?:[^"\\]|\\.)*)"', s)).replace('\\\\', '\\')


def norm(v):
    """Normalise a default / value word for comparing."""
    if v is None:
        return None
    s = str(v).strip().strip('`').strip()
    if re.fullmatch(r'[-+]?\d+', s):
        return str(int(s))
    if re.fullmatch(r'[-+]?\d*\.\d+', s):
        return repr(float(s))
    s = s.lower()
    return {'off': '0', 'on': '1', 'no': '0', 'yes': '1', 'false': '0', 'true': '1'}.get(s, s)


def source_files():
    fs = []
    for ext in ('*.c', '*.inc', '*.h'):
        fs += glob.glob(os.path.join(SRC, ext))
    return sorted(f for f in fs if os.path.basename(f) not in SKIP_FILES)


def load_defines():
    d = {}
    for f in source_files():
        for m in re.finditer(r'^\s*#\s*define\s+(\w+)\s+\(?\s*(-?\d+|0x[0-9A-Fa-f]+)\s*\)?\s*(?://.*|/\*.*)?$', rd(f), re.M):
            try:
                d.setdefault(m.group(1), str(int(m.group(2), 0)))
            except ValueError:
                pass
    return d


ARRAYS = {}
PENDING = []


def collect_arrays():
    """Plain lists of string literals (static const char *kXxxKey[] = {"A","B"}): the key names a loop reads by index."""
    for f in source_files():
        t = strip_comments(rd(f))
        for m in re.finditer(r'\b(\w+)\s*\[[^\]=;]*\]\s*=\s*\{', t):
            i, depth, n = m.end(), 1, len(t)
            j = i
            while j < n and depth:
                if t[j] == '"':
                    j += 1
                    while t[j] != '"':
                        if t[j] == '\\':
                            j += 1
                        j += 1
                elif t[j] == '{':
                    depth += 1
                elif t[j] == '}':
                    depth -= 1
                j += 1
            body = t[i:j - 1]
            if '{' in body:
                continue   # 2D / struct tables: not a plain list of key names
            strs = re.findall(r'"((?:[^"\\]|\\.)*)"', body)
            if strs:
                ARRAYS.setdefault(m.group(1), [])
                ARRAYS[m.group(1)] += [x for x in strs if x not in ARRAYS[m.group(1)]]


def enclosing(t, pos):
    """Name and parameter names of the function whose body holds offset pos (a column-0 signature line)."""
    k = t.rfind('\n', 0, pos)
    while k >= 0:
        ls = k + 1
        if ls < len(t) and t[ls] not in ' \t\r\n#}/{)':
            le = t.find('\n', ls)
            sig = t[ls:le if le > 0 else len(t)]
            if sig.count('(') > sig.count(')'):   # v3.75 B2-02: a signature continued on the next lines (RzReadKeyMig): join up to its '{'
                bj = t.find('{', ls)
                if 0 < bj - ls < 400 and ';' not in t[ls:bj]:
                    sig = ' '.join(t[ls:bj].split())
            m = re.match(r'^(?:static\s+|inline\s+)*[\w\s\*]+?\b(\w+)\s*\(([^;]*)\)\s*(?:\{.*)?$', sig)
            if m:
                ps = [re.split(r'[\s\*]+', p.strip())[-1] for p in m.group(2).split(',')]
                return m.group(1), ps
        k = t.rfind('\n', 0, k)
    return None, []


def scan_calls(defines):
    """-> (sites, dynamic). A site: dict(fn, file, line, sect, key, default_expr, default, kind R/W/S)."""
    sites, dyn = [], []
    collect_arrays()
    pat = re.compile(r'\b(' + '|'.join(sorted(ALL_FUNCS)) + r')\s*\(')
    for f in source_files():
        raw = rd(f)
        t = strip_comments(raw)
        for m in pat.finditer(t):
            fn = m.group(1)
            line = t.count('\n', 0, m.start()) + 1
            args, _ = split_args(t, m.end())
            if not args:
                continue
            a0 = args[0]
            if re.match(r'^(const|static|void|int|char|DWORD|LPCSTR)\b', a0):   # a definition / prototype
                continue
            kind = 'R' if fn in READ_FUNCS else ('W' if fn in WRITE_FUNCS else 'S')
            sect, key = lit(a0), (lit(args[1]) if len(args) > 1 else None)
            base = os.path.basename(f)
            if kind == 'S':
                sites.append(dict(fn=fn, file=base, line=line, sect=sect, key='*', default_expr='', default=None, kind='S'))
                continue
            if sect is not None and key is None and len(args) > 1:
                am = re.fullmatch(r'(\w+)\s*\[[^\]]+\]', args[1])
                if am and am.group(1) in ARRAYS:
                    for kk in ARRAYS[am.group(1)]:
                        if kk and re.fullmatch(r'[A-Za-z]\w*', kk):
                            sites.append(dict(fn=fn, file=base, line=line, sect=sect, key=kk, default_expr='array:' + am.group(1),
                                              default=None, kind=kind))
                    continue
                if re.fullmatch(r'[A-Za-z_]\w*', args[1]):
                    fnn, params = enclosing(t, m.start())
                    if fnn and args[1] in params:
                        PENDING.append((fnn, params.index(args[1]), sect, fn, base, line, kind))
                        continue
            if sect is None or key is None:
                dyn.append(dict(fn=fn, file=base, line=line, text=re.sub(r'\s+', ' ', t[m.start():m.end() + 90]).strip()))
                continue
            dexpr, dval = '', None
            if fn.startswith('GetPrivateProfile') and kind == 'R' and len(args) > 2:
                dexpr = args[2]
                s = lit(dexpr)
                if s is not None:
                    dval = s
                elif re.fullmatch(r'-?\d+|0x[0-9A-Fa-f]+', dexpr):
                    dval = str(int(dexpr, 0))
                elif dexpr in defines:
                    dval = defines[dexpr]
            sites.append(dict(fn=fn, file=base, line=line, sect=sect, key=key, default_expr=dexpr, default=dval, kind=kind,
                              inifile=(args[-1] if fn.startswith(('GetPrivate', 'WritePrivate')) else 'g_iniPath')))
    # the weight rows (item / monster / supply weights): wtstore.inc reads whole sections (GetPrivateProfileSectionA); the key
    # names come from the X-macro table in ol_words.h: X(n, "page", "label", "desc", "Section", "Key")
    wt = rd(os.path.join(SRC, 'ol_words.h'))
    for m in re.finditer(r'^\s*X\(\s*\d+\s*,\s*"[^"]*"\s*,\s*"[^"]*"\s*,\s*"(?:[^"\\]|\\.)*"\s*,\s*"(\w+)"\s*,\s*"(\w+)"\s*\)', wt, re.M):
        sites.append(dict(fn='SectionRead', file='ol_words.h', line=wt.count('\n', 0, m.start()) + 1, sect=m.group(1), key=m.group(2),
                          default_expr='section-read(wtstore.inc:113)', default=None, kind='R'))
    # helpers that take the key as a parameter: the literal keys their callers pass
    for (fnn, pi, sect, fn, base, line, kind) in PENDING:
        found = 0
        for f in source_files():
            t = strip_comments(rd(f))
            for m in re.finditer(r'\b' + re.escape(fnn) + r'\s*\(', t):
                args, _ = split_args(t, m.end())
                if args and len(args) > pi:
                    kk = lit(args[pi])
                    if kk and re.fullmatch(r'[A-Za-z]\w*', kk):
                        sites.append(dict(fn=fn, file=os.path.basename(f), line=t.count('\n', 0, m.start()) + 1, sect=sect, key=kk,
                                          default_expr='via:' + fnn, default=None, kind=kind))
                        found += 1
        if not found:
            dyn.append(dict(fn=fn, file=base, line=line, text='(helper %s: no literal key at its callers)' % fnn))
    return sites, dyn


def wrapper_calls():
    """Calls NAME("KnownSection","Key", ...) where NAME is not one of the known ini functions: ini wrappers the scan misses."""
    secs = set(s.lower() for s, _ in template_sections())
    seen = collections.Counter()
    ex = {}
    for f in source_files():
        t = strip_comments(rd(f))
        for m in re.finditer(r'\b(\w+)\s*\(\s*"(\w+)"\s*,\s*"(\w+)"', t):
            if m.group(1) in ALL_FUNCS or m.group(2).lower() not in secs:
                continue
            seen[m.group(1)] += 1
            ex.setdefault(m.group(1), '%s:%d' % (os.path.basename(f), t.count('\n', 0, m.start()) + 1))
    return seen, ex


# ------------------------------------------------------------------ the template table (kIniSections / kIniKeys)
def _c_group_strings(body):
    """body of one {...} entry -> list of top-level comma fields, each the concatenation of its string literals."""
    fields, cur, depth, i, n = [], [], 0, 0, len(body)
    while i < n:
        c = body[i]
        if c == '"':
            j = i + 1
            while j < n and body[j] != '"':
                if body[j] == '\\':
                    j += 1
                j += 1
            cur.append(body[i:j + 1])
            i = j + 1
            continue
        if c == '{':
            depth += 1
        elif c == '}':
            depth -= 1
        elif c == ',' and depth == 0:
            fields.append(cur)
            cur = []
        i += 1
    fields.append(cur)
    return [lit(' '.join(f)) if f else '' for f in fields]


_TPL = {}


def template_text():
    if 'sc' not in _TPL:
        raw = rd(os.path.join(SRC, 'sh4windowmod.c'))
        _TPL['raw'] = raw
        _TPL['sc'] = strip_comments(raw)
    return _TPL['raw'], _TPL['sc']


def template_sections():
    _, t = template_text()
    a = t.index('kIniSections[] = {')
    b = t.index('\n};', a)
    out = []
    for m in re.finditer(r'\{\s*"(\w+)"\s*,\s*"([^"]*)"', t[a:b]):
        out.append((m.group(1), m.group(2)))
    return out


def parse_template():
    """-> dict (sect.lower, key.lower) -> dict(sect, key, default, text, line)."""
    raw, t = template_text()
    a = t.index('static const KeyInfo kIniKeys[] = {')
    b = t.index('\n};', a)
    res, order = {}, []
    i = a + len('static const KeyInfo kIniKeys[] = {')
    while i < b:
        j = t.find('{', i, b)
        if j < 0:
            break
        depth, k = 0, j
        while k < b:
            if t[k] == '"':
                k += 1
                while t[k] != '"':
                    if t[k] == '\\':
                        k += 1
                    k += 1
            elif t[k] == '{':
                depth += 1
            elif t[k] == '}':
                depth -= 1
                if depth == 0:
                    break
            k += 1
        f = _c_group_strings(t[j + 1:k])
        if len(f) >= 3 and f[0] is not None and f[1] is not None:
            key = (f[0].lower(), f[1].lower())
            ent = dict(sect=f[0], key=f[1], default=f[2], text=(f[3] if len(f) > 3 and f[3] is not None else ''),
                       line=t.count('\n', 0, j) + 1)
            if key in res:
                ent['dup_of'] = res[key]['line']
            res.setdefault(key, ent)
            order.append(ent)
        i = k + 1
    return res, order


# ------------------------------------------------------------------ README
def parse_readme():
    """-> list of dict(sect, key, line, where 'settings'|'table'|'prose', default_cell, text)."""
    lines = rd(README).split('\n')
    s_start = next(i for i, l in enumerate(lines) if l.startswith('## Settings (`SH4Refined'))
    s_end = next(i for i in range(s_start + 1, len(lines)) if lines[i].startswith('## '))
    ents = []
    cur = None
    for i, l in enumerate(lines):
        if not l.startswith('|'):
            cur = None
        ins = s_start <= i < s_end
        if l.startswith('|'):
            cells = [c.strip() for c in l.strip().strip('|').split('|')]
            first = cells[0] if cells else ''
            spans = re.findall(r'`([^`]*)`', first)
            if spans and all(re.fullmatch(r'\[?\w+\]?\s*\w*', s) or s.startswith('[') for s in spans[:1]):
                for s in spans:
                    m = re.match(r'^\[(\w+)\]\s+(\w+)', s)
                    if m:
                        cur = m.group(1)
                        key = m.group(2)
                        ents.append(dict(sect=cur, key=key, line=i + 1, where='settings' if ins else 'table',
                                         default_cell=cells[1] if len(cells) > 1 else '', text=l))
                    elif re.fullmatch(r'[A-Za-z]\w*', s) and cur and ins:
                        ents.append(dict(sect=cur, key=s, line=i + 1, where='settings',
                                         default_cell=cells[1] if len(cells) > 1 else '', text=l, bare=True))
                    elif re.fullmatch(r'[A-Za-z]\w*', s) and cur and re.search(r'`\[%s\]\s+\w+`\s*(?:/|,|and)\s*`%s`' % (cur, s), first):
                        ents.append(dict(sect=cur, key=s, line=i + 1, where='table',
                                         default_cell=cells[1] if len(cells) > 1 else '', text=l))
        # prose / any-cell mentions of `[Sect] Key`
        for m in re.finditer(r'`\[(\w+)\]\s+([A-Za-z]\w*)', l):
            if not any(e['line'] == i + 1 and e['sect'].lower() == m.group(1).lower() and e['key'].lower() == m.group(2).lower()
                       for e in ents):
                ents.append(dict(sect=m.group(1), key=m.group(2), line=i + 1, where='prose', default_cell='', text=l))
    return ents


# ------------------------------------------------------------------ layout (shared with audit_rows.py)
def load_layout(path):
    p = os.path.join(path, 'layout_data.py')
    ns = {'__file__': p, '__name__': 'layout_data'}
    exec(compile(rd(p), p, 'exec'), ns)
    return ns


INI_KEY = re.compile(r'\[(\w+)\]\s+([A-Za-z]\w*)(?:\s*/\s*([A-Za-z]\w*)(?:\s*/\s*([A-Za-z]\w*))?)?(?![\w\[])')


def ini_keys_of(ini):
    """'[Window] Monitor / MonitorName / MonitorPath; cfg+0x23' -> [(Window, Monitor), ...]. Only the first '(...)' aside stripped."""
    out = []
    if not ini:
        return out
    for m in re.finditer(r'\[(\w+)\]\s+([A-Za-z]\w*)((?:\s*/\s*[A-Za-z]\w*(?!\w*\s*[\(\[]))*)', ini):
        out.append((m.group(1), m.group(2)))
        for k in re.findall(r'/\s*([A-Za-z]\w*)', m.group(3)):
            out.append((m.group(1), k))
    return out


def preset_keys_txt():
    ks = set()
    p = os.path.join(SRC, 'preset_keys.txt')
    for l in rd(p).split('\n'):
        m = re.match(r'^\[(\w+)\]\s+(\w+)\s*$', l.strip())
        if m:
            ks.add((m.group(1).lower(), m.group(2).lower()))
    return ks


def preset_keys_h():
    """-> dict (sect.lower,key.lower) -> (rule, live, words, lo, hi)"""
    t = rd(os.path.join(SRC, 'preset_keys.h'))
    d = {}
    for m in re.finditer(r'\{\s*"(\w+)"\s*,\s*"(\w+)"\s*,\s*(PKV_\w+)\s*,\s*(PK_\w+)\s*,\s*("[^"]*"|0)\s*,\s*([-\d.]+)\s*,\s*([-\d.]+)\s*\}', t):
        d[(m.group(1).lower(), m.group(2).lower())] = (m.group(3), m.group(4), m.group(5).strip('"') if m.group(5) != '0' else '',
                                                    m.group(6), m.group(7))
    return d


# ------------------------------------------------------------------ main
def build(layout_dir):
    defines = load_defines()
    sites, dyn = scan_calls(defines)
    tpl, tpl_order = parse_template()
    readme = parse_readme()
    L = load_layout(layout_dir)
    prest = preset_keys_txt()
    prest_h = preset_keys_h()

    K = collections.OrderedDict()

    def ent(s, k):
        key = (s.lower(), k.lower())
        if key not in K:
            K[key] = dict(sect=s, key=k, tpl=None, reads=[], writes=[], readme=[], rows=[], preset=False)
        return K[key]

    for key, e in tpl.items():
        ent(e['sect'], e['key'])['tpl'] = e
    for s in sites:
        if s['kind'] == 'S' or s['sect'] is None:
            continue
        e = ent(s['sect'], s['key'])
        (e['reads'] if s['kind'] == 'R' else e['writes']).append(s)
    known = collections.defaultdict(set)   # key.lower() -> sections that read it or list it in the template
    for (sl, kl), e in K.items():
        if e['tpl'] or e['reads']:
            known[kl].add(e['sect'])
    for r in readme:
        if r.get('bare') and (r['sect'].lower(), r['key'].lower()) not in K or (r.get('bare') and not (K[(r['sect'].lower(), r['key'].lower())]['tpl'] or K[(r['sect'].lower(), r['key'].lower())]['reads'])):
            cand = known.get(r['key'].lower(), set())
            if len(cand) == 1:   # a bare key of the Settings table sits under the wrong [Section] row: take the one section that has it
                r['sect'] = next(iter(cand))
                r['resectioned'] = True
        ent(r['sect'], r['key'])['readme'].append(r)
    for p in L['PAGES']:
        for r in p['rows']:
            for (s, k) in ini_keys_of(r.get('ini') or ''):
                ent(s, k)['rows'].append('%s/%s' % (p['id'], r['name']))
    for (s, k) in prest:
        ent(s, k)['preset'] = True
    return dict(K=K, tpl=tpl, sites=sites, dyn=dyn, readme=readme, prest=prest, prest_h=prest_h, L=L, defines=defines)


def readme_default_token(cell):
    c = cell.replace('`', '').strip()
    c = re.sub(r'^\(absent\)\s*', '', c)
    if not c or c.startswith('(') or c.startswith('-'):
        return None
    m = re.match(r'^([^\s;,(]+)', c)
    return m.group(1) if m else None


def readme_default_ok(cell, tn):
    """v3.75 D: a README default cell agrees with the template default (normalised tn) when the template default is the whole cell, one
    piece of a 'a / b / c' list (a row that documents several keys), or the word before 'for a new install' ('Off (On for a new install ...)').
    A cell that says (absent) / (written by the mod) / (retired) names no default."""
    c = cell.replace('`', '').strip()
    c = re.sub(r'^\(absent\)\s*', '', c)
    if not c or c.startswith('(') or c.startswith('-'):
        return True
    pieces = [c, re.sub(r'\s*\(.*$', '', c)] + [x for x in re.split(r'\s*/\s*|;|,|\(|\)', c)]
    pieces += re.findall(r'([\w][\w +.-]*?) for a new install', c) + re.findall(r'(\S+) each', c)
    return any(norm(x.strip()) == tn for x in pieces if x.strip())


def disagreements(B):
    K, tpl = B['K'], B['tpl']
    D = []   # (kind, sect, key, where, detail)
    rtext = rd(README)

    def by_name(e):
        return bool(re.search(r'(?<![A-Za-z0-9_])' + re.escape(e['key']) + r'(?![A-Za-z0-9_])', rtext))

    def add(kind, e, where, detail):
        D.append((kind, e['sect'], e['key'], where, detail))

    for (sl, kl), e in K.items():
        t = e['tpl']
        rd_ = e['reads']
        rm_set = [r for r in e['readme'] if r['where'] in ('settings', 'table', 'prose')]
        has_readme = bool(rm_set)
        has_row = bool(e['rows'])
        # reads
        if rd_ and not t:
            via = [s for s in rd_ if s['fn'] in ('IniInt', 'IniStr') and not s['default_expr'].startswith(('via:', 'array:', 'section-read'))]  # via a helper: the helper may guard it
            if via:
                add('inistr-key-not-in-template', e, '%s:%d' % (via[0]['file'], via[0]['line']),
                    '%s() looks the key up in kIniKeys; a key not in the table returns 0 / empty and never appends it' % via[0]['fn'])
            if all(x.get('inifile', 'g_iniPath') != 'g_iniPath' for x in rd_) and not has_readme and not has_row:
                add('read-from-another-ini-undocumented', e, '%s:%d' % (rd_[0]['file'], rd_[0]['line']),
                    'read from %s (Playable Eileen\'s or another file), not SH4Refined.ini; no README line' % rd_[0].get('inifile'))
            elif not has_readme and not has_row and by_name(e):
                add('read-readme-by-bare-name-only', e, '%s:%d' % (rd_[0]['file'], rd_[0]['line']), 'read; README names the key only without its [Section]')
            elif not has_readme and not has_row:
                add('read-undocumented', e, '%s:%d' % (rd_[0]['file'], rd_[0]['line']), 'read, not in the template, key name nowhere in the README, no row')
            elif not has_readme:
                add('read-not-in-template-or-readme', e, '%s:%d' % (rd_[0]['file'], rd_[0]['line']), 'read; only a row names it')
            elif not t:
                pass   # hidden key documented in the README only: expected
        if t and not rd_:
            add('template-never-read', e, 'sh4windowmod.c:%d' % t['line'], 'in the template table, no literal read site (a dynamic read may exist)')
        if has_readme and not rd_ and not t:
            add('documented-never-read', e, 'README.md:%d' % rm_set[0]['line'], 'README names it (%s); no literal read site, not in the template' % rm_set[0]['where'])
        if has_row and not rd_ and not e['writes'] and not t:
            add('row-key-never-read', e, e['rows'][0], 'a row names it; nothing reads or writes it')
        if t and not has_readme and by_name(e):
            add('template-readme-by-bare-name-only', e, 'sh4windowmod.c:%d' % t['line'], 'template key; README names it only without its [Section]')
        elif t and not has_readme:
            add('template-not-in-readme', e, 'sh4windowmod.c:%d' % t['line'], 'template key; its name appears nowhere in the README')
        if t and not t['text'].strip():
            add('template-no-help-text', e, 'sh4windowmod.c:%d' % t['line'], 'empty help text')
        if t and 'dup_of' in t:
            add('template-duplicate-key', e, 'sh4windowmod.c:%d' % t['line'], 'listed twice (first at line %d)' % t['dup_of'])
        # defaults
        defs = {}
        for s in rd_:
            if s['fn'] in ('IniInt', 'IniStr'):
                continue   # their default IS the template's
            if s['default'] is not None:
                defs.setdefault(norm(s['default']), []).append('%s:%d' % (s['file'], s['line']))
            elif s['default_expr']:
                defs.setdefault('expr:' + s['default_expr'], []).append('%s:%d' % (s['file'], s['line']))
        literal = {k: v for k, v in defs.items() if not k.startswith('expr:')}
        if len(literal) > 1:
            add('two-code-defaults', e, ' '.join(v[0] for v in literal.values()),
                'read with defaults ' + ', '.join('%s (%s)' % (k, v[0]) for k, v in literal.items()))
        if t:
            tn = norm(t['default'])
            for k, v in literal.items():
                if k != tn and k not in ('', '-1'):
                    add('code-default-differs-from-template', e, v[0], 'code default %r, template default %r' % (k, t['default']))
                elif k != tn:
                    add('code-default-probe', e, v[0], 'code default %r (a probe value), template default %r' % (k, t['default']))
            # README default
            for r in e['readme']:
                if r['where'] != 'settings':
                    continue
                if not readme_default_ok(r['default_cell'], tn):
                    add('readme-default-differs-from-template', e, 'README.md:%d' % r['line'],
                        'README default %r, template default %r' % (r['default_cell'].replace('`', ''), t['default']))
        # preset
        if has_row and not e['preset'] and t:
            add('row-key-not-a-preset-key', e, e['rows'][0], 'a row shows it; src/preset_keys.txt does not list it')
        if e['preset'] and not has_row:
            add('preset-key-without-row', e, 'preset_keys.txt', 'a preset may carry it; no row of the layout names it')
        if e['preset'] and not t and not rd_:
            add('preset-key-unknown-to-dll', e, 'preset_keys.txt', 'a preset carries it; not in the template, never read')
    # preset txt vs h
    pt, ph = B['prest'], set(B['prest_h'].keys())
    for k in sorted(pt - ph):
        D.append(('preset-txt-not-in-h', k[0], k[1], 'preset_keys.txt', 'in the .txt, not in preset_keys.h'))
    for k in sorted(ph - pt):
        D.append(('preset-h-not-in-txt', k[0], k[1], 'preset_keys.h', 'in the .h, not in the .txt'))
    return D


def write_tsv(path, header, rows):
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, 'w', encoding='utf-8', newline='') as f:
        f.write('\t'.join(header) + '\n')
        for r in rows:
            f.write('\t'.join(str(c).replace('\t', ' ').replace('\n', ' ') for c in r) + '\n')


def readme_documents(e, rtext):
    """v3.75 D: the README documents a key when a `[Section] Key` line names it, its name sits inside a `code span`, or it is a weight
    row (a key read from a [RandomizerItems] / [RandomizerEnemies] / [SupplyWeights] section, whose section the README documents)."""
    if e['readme']:
        return True
    if re.search(r'`[^`\n]*(?<![A-Za-z0-9_])' + re.escape(e['key']) + r'(?![A-Za-z0-9_])[^`\n]*`', rtext):
        return True
    return bool(e['reads']) and all(s['fn'] == 'SectionRead' for s in e['reads']) and ('[%s]' % e['sect']) in rtext


def menu_table_keys():
    """v3.87: [Menu] keys that src\\menucheat.inc reads and writes through its table kMcSpec (a variable key: no literal site), and Place1..5."""
    src, keys = os.path.join(os.path.dirname(README), 'src'), []
    if not os.path.exists(os.path.join(src, 'menucheat.inc')):
        return []
    for f, table in (('menucheat.inc', r'kMcSpec\[MC_N\]'), ('menucheat_a.inc', r'kMcaSpec\[MCA_N\]'), ('menucheat_b.inc', r'kMcbSpec\[MCB_N\]')):  # v3.91: two more tables
        p = os.path.join(src, f)
        m = re.search(table + r' = \{(.*?)\};', rd(p), re.S) if os.path.exists(p) else None
        keys += re.findall(r'\{ "(\w+)",', m.group(1)) if m else []
    return keys + ['Place1', 'Place5']


def _gate_extra():
    """v3.75 D: the three further gate checks (a key = [Section] Key of a literal read / write site, the template or the README).
    UNDOCUMENTED: the dll reads it; neither the README nor the ini template (kIniKeys) names it.
    DOCUMENTED-NEVER-READ: the template or a README Settings / table row names it; no literal read site reads it.
    WRITTEN-NEVER-READ: the dll writes it and nothing reads it (a template row with no read is the previous check)."""
    B = build(LAYOUT_DEFAULT)
    out = []
    rtext = rd(README)
    menu = menu_table_keys()
    for k in menu:
        if not re.search(r'`\[Menu\][^\n]*`%s`|`\[Menu\][^`\n]*\b%s`' % (k, k), rtext):
            out.append('UNDOCUMENTED: [Menu] %s read through kMcSpec (menucheat.inc), not in the README' % k)
    for (sl, kl), e in B['K'].items():
        if (sl, kl) in DYNAMIC_OK or (sl == 'menu' and kl in {k.lower() for k in menu}):
            continue
        reads, t = e['reads'], e['tpl']
        doc = [r for r in e['readme'] if r['where'] in ('settings', 'table')]
        tag = '[%s] %s' % (e['sect'], e['key'])
        foreign = bool(reads) and all(s.get('inifile', 'g_iniPath') != 'g_iniPath' for s in reads)   # another program's ini (goginput.ini, Playable Eileen's, dgVoodoo.conf): not ours to document
        if reads and not foreign and not (t or readme_documents(e, rtext)):
            s = reads[0]
            out.append('UNDOCUMENTED: %s read at %s:%d, in neither the README nor the ini template' % (tag, s['file'], s['line']))
        if not reads and (t or doc):
            out.append('DOCUMENTED-NEVER-READ: %s (%s), no read site' % (tag, 'template line %d' % t['line'] if t else 'README line %d' % doc[0]['line']))
        if not reads and e['writes'] and not t:
            s = e['writes'][0]
            out.append('WRITTEN-NEVER-READ: %s written at %s:%d, nothing reads it' % (tag, s['file'], s['line']))
    return out


DYNAMIC_OK = {   # (section.lower(), key.lower()): why the gate does not count it; add only with the reason beside the entry
    ('hud', 'scale'): 'read from Playable Eileen\'s ini through the PerfIniF helper (the [HUD] block of her ini), not from SH4Refined.ini',
    ('randomizer', 'specials'): 'retired in v3.65: the migration reads it once through a helper and removes it (a NULL write); the README says (retired)',
    ('randomizer', 'keepspecials'): 'retired in v3.65: same migration; the README names it in the Specials line',
    ('custom', 'enabled'): 'v3.74: no longer read; the README says so (v3.74 section); the writer custom.inc CuSetEnabled is called only by a row that no longer exists',
    ('custom', 'cheats'): 'v3.74: no longer read; the README says so (v3.74 section); the writer cheats.inc CheSetEnabled is called only by a row that no longer exists',
}


def gate():
    """v3.75 B2-02 (--gate): every key the dll reads THROUGH the table (IniInt / IniStr, literal or via a helper / array)
    must be a row of kIniKeys, else the read returns 0 / "" for ever (B2-01: [Input] PadWatchThread). Writes nothing.
    Exit 1 and one line per missing key, else exit 0 with a one-line summary."""
    sites, _dyn = scan_calls(load_defines())
    tpl, _order = parse_template()
    bad = _gate_extra()
    miss = collections.OrderedDict()
    nread = set()
    for s in sites:
        if s['fn'] not in ('IniInt', 'IniStr') or s['kind'] != 'R' or s['sect'] is None or s['key'] is None:
            continue
        k = (s['sect'].lower(), s['key'].lower())
        nread.add(k)
        if k not in tpl:
            miss.setdefault(k, (s['sect'], s['key'], []))[2].append('%s:%d' % (s['file'], s['line']))
    if miss or bad:
        for (sect, key, where) in miss.values():
            print('NOT IN kIniKeys: [%s] %s  read at %s' % (sect, key, ', '.join(where[:3])))
        for line in bad:
            print(line)
        print('audit_keys --gate: FAIL, %d key(s) read through the table but not registered in it, %d other problem(s)' % (len(miss), len(bad)))
        return 1
    print('audit_keys --gate: ok, %d keys read through the table, all %d registered; none undocumented, none documented-but-unread, none written-but-unread' % (len(nread), len(nread)))
    return 0


def main():
    if '--gate' in sys.argv:
        sys.exit(gate())
    layout = LAYOUT_DEFAULT
    if '--layout' in sys.argv:
        layout = os.path.abspath(sys.argv[sys.argv.index('--layout') + 1])
    B = build(layout)
    K = B['K']
    rows = []
    for (sl, kl), e in K.items():
        t = e['tpl']
        reads = e['reads']
        files = sorted(set('%s:%d' % (s['file'], s['line']) for s in reads))
        cdefs = sorted(set(str(s['default'] if s['default'] is not None else s['default_expr'] or ('=tpl' if s['fn'] in ('IniInt', 'IniStr') else ''))
                           for s in reads))
        rm = sorted(set('%s%d' % ('S' if r['where'] == 'settings' else ('T' if r['where'] == 'table' else 'P'), r['line']) for r in e['readme']))
        rows.append([e['sect'], e['key'], 'Y' if t else '', t['default'] if t else '', ' | '.join(cdefs), len(reads), len(e['writes']),
                     ';'.join(files[:6]), ';'.join(rm[:6]), ';'.join(e['rows'][:3]), 'Y' if e['preset'] else '',
                     len(t['text']) if t else '', (t['text'][:80] if t else '')])
    write_tsv(os.path.join(OUT, 'keys.tsv'),
              ['section', 'key', 'in_template', 'template_default', 'code_defaults', 'n_reads', 'n_writes', 'read_sites', 'readme_lines(S settings,T table,P prose)',
               'rows', 'preset', 'help_len', 'help'], rows)
    D = disagreements(B)
    write_tsv(os.path.join(OUT, 'keys_disagree.tsv'), ['kind', 'section', 'key', 'where', 'detail'], D)
    write_tsv(os.path.join(OUT, 'keys_sites.tsv'), ['fn', 'kind', 'file', 'line', 'section', 'key', 'default_expr', 'default'],
              [[s['fn'], s['kind'], s['file'], s['line'], s['sect'], s['key'], s['default_expr'], s['default']] for s in B['sites']])
    write_tsv(os.path.join(OUT, 'keys_dynamic.tsv'), ['fn', 'file', 'line', 'text'], [[d['fn'], d['file'], d['line'], d['text']] for d in B['dyn']])
    cnt = collections.Counter(d[0] for d in D)
    print('layout:', layout)
    print('keys (union): %d | template keys: %d | keys with a literal read site: %d | read sites: %d | dynamic (unseen) read/write sites: %d'
          % (len(K), len(B['tpl']), sum(1 for e in K.values() if e['reads']), sum(1 for s in B['sites'] if s['kind'] == 'R'), len(B['dyn'])))
    print('disagreements: %d' % len(D))
    for k, v in sorted(cnt.items(), key=lambda x: -x[1]):
        print('  %5d  %s' % (v, k))
    wc, ex = wrapper_calls()
    print('other wrappers called with ("Section","Key",...):', dict(wc), ex)
    # per-section counts for the gate
    print('SECTION COUNTS (template / literal-read / readme-settings-table):')
    per = collections.defaultdict(lambda: [0, 0, 0])
    for (sl, kl), e in K.items():
        p = per[e['sect'].lower()]
        if e['tpl']:
            p[0] += 1
        if e['reads']:
            p[1] += 1
        if any(r['where'] == 'settings' for r in e['readme']):
            p[2] += 1
    for s in sorted(per):
        print('  %-14s %3d %3d %3d' % (s, *per[s]))


if __name__ == '__main__':
    main()
