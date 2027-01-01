"""site_clash_lint.py - v3.86 LT: finds two of the mod's own hooks at one place of the exe (static; reads src\\ only).

Why: v3.84.0's fog.inc checked the light grid's call 004EFBDC for the game's stock bytes, but screenfx.inc's Thermal Vision hook had
already replaced that call, so the check refused in every session and the lamp dimming and Scatter never ran. Nothing looked for it.

  python tools/site_clash_lint.py [--src DIR] [--ranges LIST.json] [--all]
exit 0: every overlap is on ALLOW (with its reason). exit 1: a new one, or an ALLOW line that matches nothing.

What it reads: every stock table entry ({ va, { bytes }, len } and its cousins) and every write (Poke, PokeBranch, GpBranch, ...,
with the address as a number, a #define or a table's .va). A clash = a stock range of one function that overlaps a write of ANOTHER
function. The same function checking and then writing its own place is what every hook does and is not listed.
--ranges: SH4WM_Patches read from a dump ([[va, len], ...]): lists the writes this reading does not know (its blind spots).
"""
import argparse
import json
import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
TEXT_LO, TEXT_HI = 0x401000, 0x5B7000   # the exe's code (the cheat table's and ListPatch's bound)
# (first address, last address of the check, one of the two functions): (why both may touch the place,
#   {function: a pattern its body must hold for the reason to be true}); a proof that is gone = a clash again
EMOUR = r'if \(EmOurPatch\(kFns\[i\]\.va, kFns\[i\]\.len\)\) continue;'
ALLOW = {
    (0x402E0C, 0x402E16, 'DofInstall'): ('ShadowsInstall runs first and checks the stock call; DofInstall chains the call it finds there',
                                         {'DofInstall': r'next = DofCallTarget\(0x402E0D\)', 'Init': r'ShadowsInstall\(\);.*DofInstall\(\);'}),
    (0x403169, 0x403172, 'ApplyFrameRate'): ('ApplyFrameRate checks once at the start; the rate is written there only with its hooks in',
                                             {'FrgEffWrite': r'if \(g_rateHooks\) RateWrite\(0x40316F'}),
    (0x405760, 0x405768, 'SaveBanksInstall'): ('only called, not patched: our own hook there is accepted before the stock check',
                                               {'SaveBanksInstall': EMOUR}),
    (0x42490E, 0x424919, 'SpotHook'): ('v4.1.0: See Through Walls only looks here and takes the painted spots\' two stubs, which call the game\'s drawer first',
                                       {'StwOuterStock': r'g_stwOuter\[k\] && p\[0\] == 0xE8', 'SpotHook': r'g_stwOuter\[0\] = SpotTo\(0\), g_stwOuter\[1\] = SpotTo\(1\);.*PokeBranch'}),
    (0x4EFBD3, 0x4EFBE5, 'FogGridInstall'): ('v3.86: FogGridInstall accepts the call to hkThGrid (ThGridInstall runs first, at Init)',
                                             {'FogGridInstall': r'FogCallIs\(\w+, [^;]*hkThGrid\)'}),
    (0x4EFC56, 0x4EFC5A, 'WsInstall'): ('WsInstall takes the game\'s call or the call to CinemaBars (ApplyMenus43 runs first)',
                                        {'WsInstall': r'tgt == \(DWORD\)\(ULONG_PTR\)CinemaBars'}),
    (0x4F0A55, 0x4F0A63, 'EnemiesInstall'): ('EnemiesInstall runs first and writes 4F0A5A only; IkPoolInstall then checks and writes 4F0A5F only',
                                             {'Init': r'EnemiesInstall\(\);.*PoolsInstall\(\);'}),
    (0x52DCC6, 0x52DF78, 'R3InstallLook'): ('one feature: R3LookSiteState asks whose bytes are there, R3InstallLook writes them',
                                            {'R3LookSiteState': r'kR3LookSites'}),
    (0x55C794, 0x55C798, 'McSizeHook'): ('v3.102.0: never both: HyNativeInstall only without Playable Eileen, McSizeHook (it chains her call) only with her',
                                         {'HyNativeInstall': r'if \(g_hyNativeTried \|\| g_r3Pe\) return 0;', 'McSizeHook': r'if \(!g_r3Pe \|\| g_mcSizeBad\) return 0;'}),
    (0x564210, 0x564214, 'SaveBanksInstall'): ('only called, not patched: our own hook there is accepted before the stock check',
                                               {'SaveBanksInstall': EMOUR}),
    (0x565CB0, 0x565CB7, 'ExtraInstall'): ('only called, not patched: our own hook there is accepted before the stock check',
                                           {'ExtraInstall': r'EmOurPatch\(kFns\[i\]\.va, kFns\[i\]\.len\)'}),
}
WRITERS = {  # name: (index of the address argument, index of the length argument or None, length when None)
    'Poke': (0, 2, 0), 'PokeBranch': (0, 3, 5), 'PokeJne': (0, None, 6), 'FogBranch': (0, None, 5), 'PpPoke4': (0, None, 4),
    'TpPoke4': (0, None, 4), 'InvPoke': (0, 2, 0), 'GpBranch': (1, 4, 5), 'CamBranch': (1, 4, 5), 'CoBranch': (1, 3, 5),
    'GpData': (1, 3, 4), 'SndCall': (1, 4, 5), 'SndOperand': (1, 3, 5), 'InlineHook': (0, 1, 5), 'RateWrite': (0, 2, 0),
}
ARRAY_WRITERS = ('FxPatchGroup', 'WsPokeAll')   # they take a DWORD array of addresses
# table types whose rows are written by their own installers (through a pointer this reading does not follow)
WRITE_TYPES = ('RateTail', 'RateRaw', 'CompHook', 'ExeFix', 'InvSite', 'GpPatch', 'CamPatch', 'CoPatch', 'SndPatch', 'CoSite', 'SndBgSite', 'SnRollRow')
WRITE_TABLES = ('kRateImm8',)
NUM = re.compile(r'^\(?(?:\(DWORD\))?\s*(0x[0-9A-Fa-f]+|\d+)[uUlL]*\)?$')


def strip(src):
    """comments and string contents blanked, every other character where it was"""
    def blank(m):
        s = m.group(0)
        if s[0] in '"\'':
            return s[0] + re.sub(r'[^\n]', ' ', s[1:-1]) + s[-1]
        return re.sub(r'[^\n]', ' ', s)
    return re.sub(r'//[^\n]*|/\*.*?\*/|"(?:\\.|[^"\\\n])*"|\'(?:\\.|[^\'\\\n])+\'', blank, src, flags=re.S)


def close(s, i):
    """index of the bracket that closes s[i]"""
    o, c, n = s[i], {'(': ')', '{': '}'}[s[i]], 0
    for j in range(i, len(s)):
        n += (s[j] == o) - (s[j] == c)
        if n == 0:
            return j
    return len(s)


def split(s):
    out, depth, cur = [], 0, ''
    for ch in s:
        if ch in '({[':
            depth += 1
        elif ch in ')}]':
            depth -= 1
        if ch == ',' and depth == 0:
            out.append(cur.strip())
            cur = ''
        else:
            cur += ch
    if cur.strip():
        out.append(cur.strip())
    return out


class File:
    def __init__(self, path):
        self.name = os.path.basename(path)
        self.s = strip(open(path, encoding='latin-1', newline='').read().replace('\r\n', '\n'))
        self.funcs = []  # (start, end, name): a line at column 0 with a name and '(', its body's '{' .. '}' at column 0
        for m in re.finditer(r'^(?!#)[A-Za-z_][^\n;={}]*?\b([A-Za-z_]\w*)\([^;{}]*\)[^;{}()]*\n?\{', self.s, re.M):
            b = m.end() - 1
            self.funcs.append((m.start(), close(self.s, b), m.group(1)))

    def func(self, i):
        for a, b, n in self.funcs:
            if a <= i <= b:
                return n
        return '(file)'

    def line(self, i):
        return self.s.count('\n', 0, i) + 1


class Lint:
    def __init__(self, src):
        self.files = [File(os.path.join(src, f)) for f in sorted(os.listdir(src)) if f.endswith(('.c', '.inc', '.h'))]
        self.defs = {}
        for f in self.files:
            for m in re.finditer(r'^[ \t]*#define\s+(\w+)\s+\(?(?:\(DWORD\))?\s*(0x[0-9A-Fa-f]+|\d+)[uUlL]*\)?\s*$', f.s, re.M):
                self.defs[m.group(1)] = int(m.group(2), 0)
            for m in re.finditer(r'\b(?:const\s+)?(?:DWORD|int|unsigned|unsigned long)\s+(k\w+)\s*=\s*(0x[0-9A-Fa-f]+)\s*;', f.s):
                self.defs.setdefault(m.group(1), int(m.group(2), 0))
            for m in re.finditer(r'\benum\s*\{([^{}]*)\}', f.s):
                for part in m.group(1).split(','):
                    q = re.match(r'\s*(\w+)\s*=\s*(0x[0-9A-Fa-f]+)\s*$', part)
                    if q:
                        self.defs.setdefault(q.group(1), int(q.group(2), 0))
        self.stock, self.writes, self.tables, self.unread = [], [], [], []
        self.fnames = {n: (f, a, b) for f in self.files for a, b, n in f.funcs}
        for f in self.files:
            self.read_tables(f)
        # a table outside every function belongs to the functions that name it
        names = {t['table'] for t in self.tables if t['fn'] == '(file)'}
        users = {}
        for f in self.files:
            for a, b, fn in f.funcs:
                for w in set(re.findall(r'\bk?[A-Za-z_]\w+', f.s[a:b])) & names:
                    users.setdefault(w, set()).add(fn)
        for t in self.tables:
            t['own'] = {t['fn']} if t['fn'] != '(file)' else users.get(t['table'], set()) or {'(file)'}
            if t['typ'] in WRITE_TYPES or t['table'] in WRITE_TABLES:
                self.writes.append(dict(f=t['f'], va=t['va'], n=t['n'], own=t['own'], line=t['line']))
        for f in self.files:
            self.read_writes(f)
        self.stock = [t for t in self.tables if t['stock']]

    def num(self, e):
        """a constant expression of numbers, #defines, + and -, or None"""
        total, sign = 0, 1
        for t in re.findall(r'[+-]|[^+-]+', re.sub(r'\((?:DWORD|int|BYTE|ULONG_PTR|unsigned long)\)', '', e).strip()):
            t = t.strip().strip('()').strip()
            if t in '+-':
                sign = 1 if t != '-' else -1
                continue
            m = NUM.match(t)
            v = int(m.group(1), 0) if m else self.defs.get(t)
            if v is None:
                return None
            total, sign = total + sign * v, 1
        return total

    def read_tables(self, f):
        # one initialiser that starts with an address of the exe's code: its fields, by shape
        for m in re.finditer(r'\{\s*(0x0*[0-9A-Fa-f]{6}|[A-Z][A-Z0-9_]{3,})\s*,', f.s):
            va = self.num(m.group(1))
            if va is None or not TEXT_LO <= va < TEXT_HI:
                continue
            e = close(f.s, m.start())
            parts = split(f.s[m.start() + 1:e])
            groups = [split(p[1:-1]) for p in parts if p.startswith('{')]
            nums = [self.num(p) for p in parts[1:] if not p.startswith('{')]
            nums = [n for n in nums if n is not None and 0 < n <= 64]
            want = max([len(g) for g in groups] or [5])
            if len(parts) > 2 and parts[1].startswith('{'):
                n = self.num(parts[2])            # { va, { bytes }, len ... }
            else:
                n = next((x for x in nums if x >= want), None)  # { va, len, { bytes } } and the longer rows
            if n is None or not 0 < n <= 4096:
                n = want
            head = f.s.rfind('=', 0, m.start())
            q = re.search(r'(\w+)\s*(?:\[[^\]]*\]\s*)*$', f.s[max(0, head - 90):head])
            typ = re.search(r'(\w+)\s+\w+\s*(?:\[[^\]]*\]\s*)*$', f.s[max(0, head - 90):head])
            row = dict(f=f, va=va, n=n, fn=f.func(m.start()), line=f.line(m.start()), table=q.group(1) if q else '?',
                       typ=typ.group(1) if typ else '?', stock=bool(groups))
            self.tables.append(row)

    def read_writes(self, f):
        for m in re.finditer(r'\b(%s)\s*\(' % '|'.join(WRITERS), f.s):
            fn = f.func(m.start())
            if fn in WRITERS or fn == '(file)':
                continue
            args = split(f.s[m.end():close(f.s, m.end() - 1)])
            ia, il, dl = WRITERS[m.group(1)]
            if len(args) <= ia:
                continue
            a = args[ia]
            n = self.num(args[il]) if il is not None and len(args) > il else dl
            va = self.num(a)
            if va is not None:
                if TEXT_LO <= va < TEXT_HI:
                    self.writes.append(dict(f=f, va=va, n=n or dl or 1, own={fn}, line=f.line(m.start())))
                continue
            q = re.match(r'^(\w+)\s*\[[^\]]*\]$', a)
            if q and self.array(f, fn, m.start(), q.group(1), n or 5):
                continue
            q = re.match(r'^(\w+)\s*(?:\[[^\]]*\])?\s*(?:\.|->)\s*va\s*(\+.*)?$', a)
            rows = []
            if q:
                off = self.num(q.group(2)) or 0 if q.group(2) else 0
                names = {q.group(1)}
                body = next((f.s[x:y] for x, y, k in f.funcs if x <= m.start() <= y), '')
                for z in re.finditer(r'\b%s\s*=\s*&?\s*(\w+)' % re.escape(q.group(1)), body):
                    names.add(z.group(1))
                cand = [t for t in self.tables if t['table'] in names]
                rows = [t for t in cand if t['fn'] == fn] or [t for t in cand if t['fn'] == '(file)']
                for t in rows:
                    self.writes.append(dict(f=f, va=t['va'] + off, n=n or t['n'], own={fn} | t['own'], line=f.line(m.start())))
                if not rows:  # the table is an argument: the callers' own tables
                    for g in self.files:
                        for z in re.finditer(r'\b%s\s*\(' % re.escape(fn), g.s):
                            cf = g.func(z.start())
                            if cf in (fn, '(file)'):
                                continue
                            ids = set(re.findall(r'\b[A-Za-z_]\w*', g.s[z.end():close(g.s, z.end() - 1)]))
                            for t in self.tables:
                                if t['table'] in ids and t['fn'] in (cf, '(file)'):
                                    rows.append(t)
                                    self.writes.append(dict(f=g, va=t['va'] + off, n=n or t['n'], own={cf} | t['own'], line=g.line(z.start())))
            if not rows:
                self.unread.append('%s:%d %s: %s(%s)' % (f.name, f.line(m.start()), fn, m.group(1), a))

        for m in re.finditer(r'\b\w+\[\w+\]\.va\s*=\s*(\w+)\[\w+\]\.va\b', f.s):  # ... = kDef[i].va + kDef[i].off
            fn = f.func(m.start())
            for t in [t for t in self.tables if t['table'] == m.group(1) and t['fn'] in (fn, '(file)')]:
                self.writes.append(dict(f=f, va=t['va'], n=t['n'], own={fn} | t['own'], line=f.line(m.start())))
        for m in re.finditer(r'\b\w+\[\w+\]\.va\s*=\s*(0x[0-9A-Fa-f]{6})\s*[,;]', f.s):  # w[3].va = 0x...: a list its writer walks
            self.writes.append(dict(f=f, va=int(m.group(1), 16), n=4, own={f.func(m.start())}, line=f.line(m.start())))
        for m in re.finditer(r'\b(?:%s)\s*\(' % '|'.join(ARRAY_WRITERS), f.s):
            fn = f.func(m.start())
            if fn not in ARRAY_WRITERS and fn != '(file)':
                for a in split(f.s[m.end():close(f.s, m.end() - 1)]):
                    self.array(f, fn, m.start(), a.strip('& '), 5)

    def array(self, f, fn, at, name, n):
        """DWORD name[] = { 0x..., ... }: every address in it is checked and written by fn"""
        ok = 0
        for m in re.finditer(r'\bDWORD\s+%s\s*(?:\[[^\]]*\])?\s*=\s*(\{[^{}]*\}|0x\w+)' % re.escape(name), f.s):
            if f.func(m.start()) not in (fn, '(file)'):
                continue
            for e in split(m.group(1).strip('{}')):
                va = self.num(e)
                if va and TEXT_LO <= va < TEXT_HI:
                    ok = 1
                    row = dict(f=f, va=va, n=n, own={fn}, line=f.line(m.start()), fn=fn, table=name, typ='DWORD', stock=True)
                    self.writes.append(row)
                    self.tables.append(row)
        return ok

    def proven(self, key):
        """the reason still holds: every named function's body has its pattern"""
        for fn, pat in ALLOW[key][1].items():
            f, a, b = self.fnames.get(fn, (None, 0, 0))
            if not f or not re.search(pat, f.s[a:b], re.S):
                return False
        return True

    def written(self, extra=()):
        w = [(x['va'], x['n']) for x in self.writes] + list(extra)
        return lambda va, n: any(va < b + k and b < va + n for b, k in w)

    def clashes(self, extra=()):
        """[(why, checker row, other row)]: a check over another function's write; two functions checking one written place"""
        out = []
        isw = self.written(extra)
        for s in self.stock:
            for w in self.writes:
                if s['va'] < w['va'] + w['n'] and w['va'] < s['va'] + s['n'] and not s['own'] & w['own']:
                    out.append(('writes', s, w))
        for i, s in enumerate(self.stock):
            for t in self.stock[i + 1:]:
                lo, hi = max(s['va'], t['va']), min(s['va'] + s['n'], t['va'] + t['n'])
                if lo < hi and not s['own'] & t['own'] and isw(lo, hi - lo):
                    out.append(('checks', s, t))
        return out


def main(argv):
    ap = argparse.ArgumentParser()
    ap.add_argument('--src', default=os.path.join(HERE, '..', 'src'))
    ap.add_argument('--ranges')
    ap.add_argument('--all', action='store_true', help='print the allowed ones and the writes with an address it cannot read')
    a = ap.parse_args(argv)
    L = Lint(a.src)
    ranges = [tuple(x) for x in json.load(open(a.ranges))] if a.ranges else []
    bad, used, seen = 0, set(), set()
    for why, s, w in sorted(L.clashes(ranges), key=lambda c: (c[1]['va'], c[0], c[2]['va'])):
        so, wo = '/'.join(sorted(s['own'])), '/'.join(sorted(w['own']))
        t = (s['va'], frozenset((so, wo)))
        if t in seen:
            continue
        seen.add(t)
        key = next((k for k in ALLOW if k[0] <= s['va'] <= k[1] and (k[2] in s['own'] | w['own'])), None)
        used.add(key)
        if key and not L.proven(key):
            print('NO PROOF for: %s' % ALLOW[key][0])
            key = None
        bad += not key
        if key and not a.all:
            continue
        print('%s %06X..%06X %s:%d %s checks %d byte(s) | %06X %s:%d %s %s %d%s' % (
            'allowed' if key else 'CLASH', s['va'], s['va'] + s['n'] - 1, s['f'].name, s['line'], so, s['n'], w['va'], w['f'].name,
            w['line'], wo, why, w['n'], ' | ' + ALLOW[key][0] if key else ''))
    for k in ALLOW:
        if k not in used:
            bad += 1
            print('STALE allow line %s: no such overlap any more' % (k,))
    if a.ranges:
        miss = [(v, n) for v, n in ranges if not any(v < w['va'] + w['n'] and w['va'] < v + n for w in L.writes)]
        print('%d range(s) of %s are writes this reading does not know: %s' % (
            len(miss), os.path.basename(a.ranges), ' '.join('%06X+%d' % x for x in miss)))
        for v, n in miss:
            for s in L.stock:
                if s['va'] < v + n and v < s['va'] + s['n']:
                    print('  %06X+%d lies in a stock range: %s:%d %s (%06X, %d)' % (v, n, s['f'].name, s['line'], s['fn'], s['va'], s['n']))
    if a.all:
        print('\n'.join('unread: ' + u for u in L.unread))
    print('site_clash_lint: %d stock range(s), %d write(s) at a readable address, %d not readable; %d clash(es) not allowed' % (
        len(L.stock), len(L.writes), len(L.unread), bad))
    return 1 if bad else 0


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
