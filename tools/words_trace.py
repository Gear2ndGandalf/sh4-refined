r"""v3.95.0 TEXTS: which English can reach the screen? Used by gen_words_keys.py; every text it finds gets a key.

Every call that puts game text on screen (SINKS, and any function of ours that hands its own parameter on to one) is followed
back from its argument to the strings: tables, variables, sprintf_s / strcpy_s into a buffer, return values, fields. What ends
in no string (a device's name, a number made elsewhere ...) must stand in tools\words_sinks.txt with a verdict; an unknown
one stops the build with its file, line and expression.
It reads tokens, not C: it follows assignments wherever they stand, so it may find a text too many, and says so when it is lost."""
import copy, os, re

# function: the argument with the text. All that write the game's text bytes, the notices, the floating menu's drawing
SINKS = {'QsSay': 0, 'MfSay': 0, 'Ol4Add': 0, 'Encode': 2, 'LkEncode': 2, 'DcAskBytes': 2, 'RzMsgBytes': 2, 'MpCompose': 3,
         'HstText': 7, 'HstTextFit': 7, 'MfFit': 7}
MENU = ('HstText', 'HstTextFit', 'MfFit')
COPY = {'strcpy_s': (0, 2), 'strncpy_s': (0, 2), 'strcat_s': (0, 2), 'strncat_s': (0, 2), 'strcpy': (0, 1), 'strcat': (0, 1), 'strncpy': (0, 1),
        'lstrcpynA': (0, 1), 'lstrcpyA': (0, 1), 'memcpy': (0, 1), 'memmove': (0, 1), 'DyAscii': (1, 0), 'LkCopy': (0, 2)}  # function: (to, from)
FORMAT = {'sprintf_s': 2, '_snprintf_s': 3, 'sprintf': 1, '_snprintf': 2, 'snprintf': 2, 'wsprintfA': 1, 'GrPrintf': 2}
SAME = {'WdWord': 0, 'WdHstWord': 0, 'WdText': 1}  # the text goes through
READERS = set('strlen strcmp _stricmp _strnicmp strncmp strchr strrchr strstr strpbrk strspn strcspn memcmp memset sizeof atoi atof strtol strtoul '
              'Log LogV LogAnomaly CuStrICmp free OlSame'.split())
WORDY = set('if while for switch return else do case goto break continue sizeof'.split())
TOKEN = re.compile(r'//[^\n]*|/\*.*?\*/|"(?:\\.|[^"\\\n])*"|\'(?:\\.|[^\'\\\n])*\'|[A-Za-z_]\w*|\.?\d[\w.]*|->|<<=|>>=|[<>=!+\-*/|&^%]=|\+\+|--|<<|>>|&&|\|\||\\\r?\n|\n|[^\s]', re.S)
IDENT = re.compile(r'[A-Za-z_]\w*$')
SPEC = re.compile(r'%%|%[-+#0]*(?:\*|\d+)?(?:\.(?:\*|\d+))?(?:hh|h|ll|l|z|I64)?[diouxXeEfgGcsp]')
OPEN, CLOSE = {'(': ')', '[': ']', '{': '}'}, set(')]}')


def unc(s):
    return re.sub(r'\\(.)', lambda m: {'n': '\n', 't': '\t'}.get(m.group(1), m.group(1)), s)


class Src:
    """one file's tokens, brackets, functions, tables"""

    def __init__(self, name, text, macros):
        self.name, self.t, self.l, self.loc = name, [], [], {}
        line, skip = 1, False
        directive = None
        for t in TOKEN.findall(text):
            if t == '\n' or (t[0] == '\\' and t.endswith('\n')):
                if t == '\n' and directive is not None:
                    self.directive(directive, macros)
                    directive = None
                line += 1
                continue
            if t.startswith('//') or t.startswith('/*'):
                line += t.count('\n')
                continue
            if directive is not None:
                directive.append(t)
            elif t == '#':
                directive = []
            else:
                self.t.append(t)
                self.l.append(line)
        self.pair()
        self.find()

    def pair(self):
        self.m, st = {}, []
        for i, t in enumerate(self.t):
            if t in OPEN:
                st.append(i)
            elif t in CLOSE and st:
                self.m[st[-1]] = i
                self.m[i] = st.pop()

    def find(self):
        self.fn = []  # (name, params, body start, body end)
        i, n = 0, len(self.t)
        while i < n:
            if self.t[i] == '(' and i and IDENT.match(self.t[i - 1]) and i in self.m:
                j = self.m[i]
                if j + 1 < n and self.t[j + 1] == '{' and j + 1 in self.m and self.t[i - 1] not in WORDY:
                    ps = [self.pname(a, b) for a, b in self.args(i)]
                    self.fn.append((self.t[i - 1], tuple(ps), j + 1, self.m[j + 1]))
                    i = self.m[j + 1] + 1
                    continue
            if self.t[i] == '{' and i in self.m:
                i = self.m[i]
            i += 1

    @staticmethod
    def directive(d, macros):
        if len(d) >= 3 and d[0] == 'define' and IDENT.match(d[1]):
            if d[2] != '(' or d[3:4] and d[3][0] == '"':
                macros.setdefault(d[1], d[2:])
            elif ')' in d:
                e = d.index(')')
                macros.setdefault(d[1] + '()', ([t for t in d[3:e] if t != ','], d[e + 1:]))

    def pname(self, a, b):
        w = [t for t in self.t[a:b]]
        if '[' in w:
            w = w[:w.index('[')]
        w = [t for t in w if IDENT.match(t)]
        return w[-1] if len(w) > 1 else ''

    def args(self, i):
        """[(start, end)] of the arguments of the bracket at i"""
        e, out, a, j = self.m[i], [], i + 1, i + 1
        while j < e:
            if self.t[j] in OPEN and j in self.m:
                j = self.m[j]
            elif self.t[j] == ',':
                out.append((a, j))
                a = j + 1
            j += 1
        if a < e:
            out.append((a, e))
        return out

    def ptype(self, f):
        j = self.m[f[2] - 1]
        return [(p, ' '.join(t for t in self.t[a:b] if IDENT.match(t) and t != p)) for p, (a, b) in zip(f[1], self.args(j)) if p]

    def locals(self, f):
        """the names declared in function f: name -> its type's words"""
        if f in self.loc:
            return self.loc[f]
        out, i = dict(self.ptype(f)), f[2]
        while i < f[3]:
            if self.t[i] in ('{', '}', ';', ')') or self.t[i - 1] == '(' and self.t[i - 2] == 'for':
                j, kind = i + (self.t[i] in '{};)'), []
                while j < f[3] and (IDENT.match(self.t[j]) and self.t[j] not in WORDY or self.t[j] == '*' or self.t[j] == '{' and 'struct' in kind):
                    if self.t[j] == '{':
                        j = self.m.get(j, j)
                    kind.append(self.t[j])
                    j += 1
                w = [t for t in kind if IDENT.match(t)]
                if len(w) > 1 and self.t[j] in ('=', ';', ',', '['):
                    out[w[-1]] = ' '.join(w[:-1])
                    while j < f[3] and self.t[j] != ';':
                        if self.t[j] in OPEN and j in self.m:
                            j = self.m[j]
                        elif self.t[j] == ',':
                            k = j + 1
                            while self.t[k] == '*':
                                k += 1
                            if IDENT.match(self.t[k]):
                                out.setdefault(self.t[k], ' '.join(w[:-1]))
                        j += 1
            i += 1
        self.loc[f] = out
        return out

    def func(self, i):
        lo, hi = 0, len(self.fn)
        while lo < hi:
            k = (lo + hi) // 2
            if self.fn[k][3] < i:
                lo = k + 1
            else:
                hi = k
        return self.fn[lo] if lo < len(self.fn) and self.fn[lo][2] <= i else None


class Trace:
    def __init__(self, root, skip=('ol_keys.inc', 'ol_words.h', 'words.inc', 'words_sim.h')):
        src = os.path.join(root, 'src')
        self.macros, self.files, self.fns, self.pos = {}, {}, {}, {}
        for f in sorted(os.listdir(src)):
            if f.endswith(('.inc', '.c', '.h')) and f != 'ol_keys.inc':
                with open(os.path.join(src, f), 'rb') as fh:
                    text = fh.read().decode('utf-8', 'replace')
                s = Src(f, text, self.macros)
                if f not in skip:
                    self.files[f] = s
        h = self.words(os.path.join(src, 'ol_words.h'))
        self.olw, self.olm = h
        for f, s in self.files.items():
            for i, t in enumerate(s.t):
                if (t[0].isalpha() or t[0] == '_') and t not in WORDY:
                    self.pos.setdefault(t, []).append((s, i))
            for fn in s.fn:
                self.fns.setdefault(fn[0], []).append((s, fn))
        self.gt = {}
        self.structs = self.read_structs()
        self.out, self.loose, self.seen, self.sink = {}, {}, set(), ''
        self.ini = {a for m in self.olm.values() for a in m}

    @staticmethod
    def words(p):
        with open(p, 'rb') as f:
            h = f.read().decode('utf-8', 'replace')
        olw = {n: unc(v) for n, v in re.findall(r'^#define (OLW_\w+)\s+"((?:[^"\\]|\\.)*)"', h, re.M)}
        olm = {}
        for m, a, b in re.findall(r'\{ (OLM_\w+), "((?:[^"\\]|\\.)*)", "((?:[^"\\]|\\.)*)" \}', h):
            olm.setdefault(m, {})[unc(a).lower()] = unc(b)
        return olw, olm

    def read_structs(self):
        """struct type name -> its fields in order (only flat ones are used)"""
        out = {}
        for s in self.files.values():
            for i, t in enumerate(s.t):
                if t == 'struct' and i + 2 < len(s.t):
                    j = i + 1 if s.t[i + 1] == '{' else i + 2
                    if s.t[j] == '{' and j in s.m:
                        e = s.m[j]
                        if e + 1 < len(s.t) and IDENT.match(s.t[e + 1]):
                            out[s.t[e + 1]] = self.fields(s, j)
        return out

    @staticmethod
    def fields(s, j):
        out, k, e = [], j + 1, s.m[j]
        last = None
        while k < e:
            t = s.t[k]
            if t in OPEN and k in s.m:
                if t == '(' and s.t[k + 1] == '*':
                    last = s.t[k + 2]
                    k = s.m[s.m[k] + 1] if s.t[s.m[k] + 1] == '(' else s.m[k]
                else:
                    k = s.m[k]
            elif IDENT.match(t):
                last = t
            elif t in ',;' and last:
                out.append(last)
                last = None
            k += 1
        return out

    # ---- expressions
    def run(self, verdicts):
        self.verdicts, self.told = verdicts, {k[:2] for k in verdicts}
        """follows every call; -> {text: (file, 'text' | 'pattern')}, {(file, function, expression): (line, sink)}"""
        todo, done = list(SINKS.items()), set()
        while todo:
            name, k = todo.pop(0)
            if (name, k) in done:
                continue
            done.add((name, k))
            for s, i in self.pos.get(name, []):
                f = s.func(i)
                if not f or i + 1 >= len(s.t) or s.t[i + 1] != '(' or i + 1 not in s.m:
                    continue
                a = s.args(i + 1)
                if k >= len(a):
                    continue
                lo, hi = a[k]
                self.sink = name
                if name in MENU:  # (not followed: v3.95.0 leaves the floating menu in English)
                    self.lost(s, f, lo, hi)
                    continue
                w = self.lone(s, lo, hi)
                if w and w in f[1] and not self.assigned(s, f, w):  # the function hands its own parameter on: a sink too
                    todo.append((f[0], f[1].index(w)))
                    continue
                self.ev(s, f, lo, hi)
        shown = set(self.olw.values())
        for w in [w for w in self.out if w.lower() in self.ini and w not in shown]:
            del self.out[w]  # an ini word: OlShow puts another in its place
        return self.out, self.loose

    @staticmethod
    def lone(s, a, b):
        return s.t[a] if b - a == 1 and IDENT.match(s.t[a]) else ''

    def expr(self, s, a, b):
        e = ''
        for t in s.t[a:b]:
            e += (' ' if e and (e[-1].isalnum() or e[-1] == '_') and (t[0].isalnum() or t[0] == '_') else '') + t
        return e

    def lost(self, s, f, a, b):
        self.loose.setdefault((s.name, f[0] if f else '-', self.expr(s, a, b)), (s.l[a], self.sink))

    def add(self, text, s, i, pattern=False):
        self.out.setdefault(text, (s.name, s.l[i], pattern, self.sink))

    def lit(self, s, a, b):
        """the tokens are one string made of literals / names of literals: the string, else None"""
        out = ''
        if a >= b:
            return None
        for t in s.t[a:b]:
            v = self.litof(t)
            if v is None:
                return None
            out += v
        return out

    def litof(self, t, depth=0):
        if t[0] == '"':
            return unc(t[1:-1])
        if t in self.olw:
            return self.olw[t]
        if t in self.macros and depth < 8:
            out = ''
            for u in self.macros[t]:
                if u in '()':
                    continue
                v = self.litof(u, depth + 1)
                if v is None:
                    return None
                out += v
            return out
        return None

    def ev(self, s, f, a, b, skip=None):
        """the texts expression [a, b) can be"""
        while b - a >= 2 and s.t[a] == '(' and s.m.get(a) == b - 1:
            a, b = a + 1, b - 1
        while a < b and s.t[a] == '(' and a in s.m and s.m[a] < b - 1 and re.fullmatch(r'[\w *]*', ' '.join(s.t[a + 1:s.m[a]])) \
                and re.search(r'\b(char|BYTE|void|int|DWORD|ULONG_PTR|LPCSTR)\b', ' '.join(s.t[a + 1:s.m[a]])):
            a = s.m[a] + 1  # a cast
            while b - a >= 2 and s.t[a] == '(' and s.m.get(a) == b - 1:
                a, b = a + 1, b - 1
        if a >= b:
            return
        if (s.name, f[0] if f else '-') in self.told and (s.name, f[0] if f else '-', self.expr(s, a, b)) in self.verdicts:
            return self.lost(s, f, a, b)  # words_sinks.txt says what it is: not followed
        q = c = None
        j, depth = a, 0
        while j < b:
            t = s.t[j]
            if t in OPEN and j in s.m:
                j = s.m[j]
            elif t == '?':
                if depth == 0 and q is None:
                    q = j
                depth += 1
            elif t == ':':
                depth -= 1
                if depth == 0 and c is None:
                    c = j
            j += 1
        if q is not None and c is not None:
            self.ev(s, f, q + 1, c, skip)
            self.ev(s, f, c + 1, b, skip)
            return
        v = self.lit(s, a, b)
        if v is not None:
            if not (skip and v.lower() in skip):
                self.add(v, s, a)
            return
        t = s.t[a]
        if b - a == 1 and (t in ('NULL', 'V365_BLANK_TEXT') or t[0].isdigit() or t[0] == "'"):
            return
        # text + n, &text[n]: the text itself
        if t in '&*' and b - a > 1:
            return self.ev(s, f, a + 1, b, skip)
        if not IDENT.match(t):
            return self.lost(s, f, a, b)
        if b - a >= 3 and s.t[a + 1] == '(':
            if s.m.get(a + 1) == b - 1:
                return self.call(s, f, a, b, skip)
            return self.lost(s, f, a, b)
        # name, name[..], name->field, name[..].field
        j, field = a + 1, None
        while j < b:
            if s.t[j] == '[' and j in s.m:
                j = s.m[j] + 1
            elif s.t[j] in ('.', '->') and j + 1 < b:
                if field:
                    return self.lost(s, f, a, b)
                field = s.t[j + 1]
                j += 2
            elif s.t[j] == '+':
                b = j
            else:
                return self.lost(s, f, a, b)
        self.name(s, f, t, field, a, b, skip)

    def call(self, s, f, a, b, skip, field=None, fields=None):
        name, args = s.t[a], s.args(a + 1)
        if name in SAME:
            return self.ev(s, f, *args[SAME[name]], skip)
        if name == 'OlShow':
            table = self.olm.get(self.lone(s, *args[0]))
            if table is None:  # the map is a variable: any of them
                return self.ev(s, f, *args[1], skip=self.ini)
            for w in table.values():
                self.add(w, s, a)
            return self.ev(s, f, *args[1], skip=set(table) or skip)
        if name + '()' in self.macros:  # a macro with parameters: written out
            ps, body = self.macros[name + '()']
            vals = {p: s.t[x:y] for p, (x, y) in zip(ps, args)}
            g = copy.copy(s)
            g.t = [u for t in body for u in vals.get(t, [t])]
            g.l = [s.l[a]] * len(g.t)
            g.pair()
            g.t, g.l = ['{'] + g.t + ['}'], g.l + g.l[:1] * 2
            g.pair()
            return self.table(g, f, 0, field, fields, skip)
        if name not in self.fns:
            return self.lost(s, f, a, b)
        for g, fn in self.fns[name]:
            key = ('ret', g.name, name, tuple(sorted(skip or ())))
            if key in self.seen:
                continue
            self.seen.add(key)
            i = fn[2]
            while i < fn[3]:
                if g.t[i] == 'return' and g.t[i + 1] != ';':
                    self.ev(g, fn, i + 1, self.stop(g, i + 1, fn[3]), skip)
                i += 1

    @staticmethod
    def stop(s, i, end):
        while i < end and s.t[i] not in (';', ',') and s.t[i] not in CLOSE:
            i = s.m[i] + 1 if s.t[i] in OPEN and i in s.m else i + 1
        return i

    def assigned(self, s, f, name):
        """places in f that write into name: (kind, position)"""
        out, i = [], f[2]
        while i < f[3]:
            if s.t[i] == name and s.t[i - 1] not in ('.', '->'):
                j = i + 1
                while s.t[j] == '[' and j in s.m:
                    j = s.m[j] + 1
                if s.t[j] == '=':
                    out.append(('=', j, j != i + 1))
                else:
                    c = self.into(s, i, f)
                    if c:
                        out.append(c)
            i += 1
        return out

    def into(self, s, i, f):
        """name at i stands in a call's arguments: ('call', call position, argument number)"""
        j = i
        while j > f[2] and i - j < 60:
            j -= 1
            if s.t[j] in CLOSE and j in s.m:
                j = s.m[j]
            elif s.t[j] == '(':
                n = s.t[j - 1]
                if IDENT.match(n) and n not in WORDY and j in s.m:
                    for k, (a, b) in enumerate(s.args(j)):
                        if a <= i < b:
                            w = [t for t in s.t[a:b]]
                            return ('call', j - 1, k) if w[0] in (s.t[i], '&', '(') or b - a == 1 else None
                    return None
                if n in ('if', 'while', 'for', 'switch'):
                    return None
            elif s.t[j] in (';', '{', '}'):
                return None
        return None

    def write(self, s, f, w, skip):
        """the text written at place w; 0 = nothing was written there"""
        if w[0] == '=':
            e = self.stop(s, w[1] + 1, len(s.t))
            if s.t[w[1] + 1] == '{':
                self.table(s, f, w[1] + 1, None, None, skip)
                return 1
            if w[2] and (e - w[1] == 2 and (s.t[w[1] + 1][0] in "'0123456789")):
                return 1  # one letter of it
            self.ev(s, f, w[1] + 1, e, skip)
            return 1
        name, args = s.t[w[1]], s.args(w[1] + 1)
        if name in COPY:
            if w[2] == COPY[name][0] and len(args) > COPY[name][1]:
                self.ev(s, f, *args[COPY[name][1]], skip)
                return 1
            if w[2] == 0 and name in ('strcpy_s', 'strcat_s') and len(args) == 2:
                self.ev(s, f, *args[1], skip)
                return 1
            return 0
        if name in FORMAT:
            if w[2] or len(args) <= FORMAT[name]:
                return 0
            self.fmt(s, f, args[FORMAT[name]], args[FORMAT[name] + 1:], skip)
            return 1
        if name in READERS or name in SINKS:
            return 0
        if name not in self.fns:
            return 0
        n = 0
        for g, fn in self.fns[name]:
            if w[2] < len(fn[1]) and fn[1][w[2]]:
                key = ('out', g.name, name, w[2])
                if key in self.seen:
                    n = 1
                    continue
                self.seen.add(key)
                for x in self.assigned(g, fn, fn[1][w[2]]):
                    n |= self.write(g, fn, x, skip)
        return n

    def fmt(self, s, f, fa, rest, skip):
        keep, self.out = self.out, {}
        self.ev(s, f, *fa, skip)
        got, self.out = self.out, keep
        want = set()
        for text, (_, line, _p, _s) in got.items():
            k = 0
            for m in SPEC.finditer(text):
                if m.group() == '%%':
                    continue
                k += m.group().count('*')
                if m.group()[-1] == 's':
                    want.add(k)
                k += 1
            if re.search(r'[A-Za-z]{2}', SPEC.sub(' ', text)):
                self.out.setdefault(text, (s.name, line, k > 0, self.sink))
        for k in sorted(want):
            if k < len(rest):
                self.ev(s, f, *rest[k], skip)

    def table(self, s, f, i, field, fields, skip):
        """every text of the initializer at i (field: only that place of each row)"""
        def leaf(a, b):
            if s.t[a] == '{' and s.m.get(a) == b - 1:
                self.table(s, f, a, field, fields, skip)
            elif s.t[a] + '()' in self.macros and s.m.get(a + 1) == b - 1:
                self.call(s, f, a, b, skip, field, fields)
            elif field is None:
                self.ev(s, f, a, b, skip)
        parts = []
        for a, b in s.args(i):  # macros in a row: X(..) X(..)
            while a < b and s.t[a] + '()' in self.macros and s.t[a + 1] == '(' and s.m[a + 1] + 1 < b:
                parts.append((a, s.m[a + 1] + 1))
                a = s.m[a + 1] + 1
            if a < b:
                parts.append((a, b))
        if field is not None and fields and field in fields and parts and s.t[parts[0][0]] != '{' and s.t[parts[0][0]] + '()' not in self.macros:
            k = fields.index(field)
            if k < len(parts):
                self.ev(s, f, *parts[k], skip)
            return
        for a, b in parts:
            if s.t[a] == '[' and '=' in s.t[a:b]:  # [N] = text
                a = s.t.index('=', a, b) + 1
            if b - a == 1 and self.macros.get(s.t[a], [''])[0] in ('"',) or b - a == 1 and ',' in self.macros.get(s.t[a], ()):  # a list by name
                g = copy.copy(s)
                g.t = ['{'] + self.macros[s.t[a]] + ['}']
                g.l = [s.l[a]] * len(g.t)
                g.pair()
                self.table(g, f, 0, field, fields, skip)
                continue
            if b - a == 1 and self.macros.get(s.t[a], [''])[0] + '()' in self.macros:
                g = copy.copy(s)
                g.t = ['{'] + self.macros[s.t[a]] + ['}']
                g.l = [s.l[a]] * len(g.t)
                g.pair()
                self.table(g, f, 0, field, fields, skip)
                continue
            leaf(a, b)

    def fields_of(self, s, i):
        """the fields of the variable declared at i"""
        j = i - 1
        while j > 0 and s.t[j] in ('*', 'const', 'volatile'):
            j -= 1
        if s.t[j] == '}' and j in s.m:
            return self.fields(s, s.m[j])
        return self.structs.get(s.t[j])

    def name(self, s, f, t, field, a, b, skip):
        here = ('name', s.name, f[0] if f else '', t, field, tuple(sorted(skip or ())))
        if here in self.seen:
            return
        self.seen.add(here)
        n, own = 0, s.locals(f) if f else {}
        if field is None and t in own and not re.search(r'char|CHAR|PCSTR|PSTR', own[t]):
            return  # a number
        if f and field is None:
            for w in self.assigned(s, f, t):
                n |= self.write(s, f, w, skip)
            if t in f[1]:  # a parameter: what every caller gives
                k = f[1].index(t)
                for g, i in self.pos.get(f[0], []):
                    h = g.func(i)
                    if h and g.t[i + 1] == '(' and i + 1 in g.m and len(g.args(i + 1)) > k:
                        self.ev(g, h, *g.args(i + 1)[k], skip)
                        n = 1
        if f and field is not None:  # a table of this function
            for w in self.assigned(s, f, t):
                if w[0] == '=' and s.t[w[1] + 1] == '{':
                    j = w[1]
                    while s.t[j] != t:
                        j -= 1
                    self.table(s, f, w[1] + 1, field, self.fields_of(s, j), skip)
                    n = 1
        if field is None and t not in own and not re.search(r'char|CHAR|PCSTR|PSTR|^$|^struct', self.gtype(t)):
            return
        if not n and field is None and t not in own:  # of the file, or any other
            for g, i in self.pos.get(t, []):
                h = g.func(i)
                j = i + 1
                while j < len(g.t) and g.t[j] == '[' and j in g.m:
                    j = g.m[j] + 1
                if g.t[i - 1] in ('.', '->') or j >= len(g.t) or h and t in g.locals(h):
                    continue
                if g.t[j] == '=':
                    n |= self.write(g, h, ('=', j, j != i + 1), skip)
                elif h:
                    w = self.into(g, i, h)
                    if w:
                        n |= self.write(g, h, w, skip)
        if not n and field is not None and t not in own:  # a table of the file, or of any other
            for g, i in self.pos.get(t, []):
                j = i + 1
                while j < len(g.t) and g.t[j] == '[' and j in g.m:
                    j = g.m[j] + 1
                if not g.func(i) and j + 1 < len(g.t) and g.t[j] == '=' and g.t[j + 1] == '{':
                    self.table(g, None, j + 1, field, self.fields_of(g, i), skip)
                    n = 1
        kind = self.kind(own.get(t) or self.gtype(t)) if field is not None else None
        if not n and kind:  # every place that writes this field of this struct
            for g, i in self.pos.get(field, []):
                h = g.func(i)
                if h and g.t[i - 1] in ('.', '->'):
                    k = i - 2
                    while g.t[k] == ']' and k in g.m:
                        k = g.m[k] - 1
                    if self.kind(g.locals(h).get(g.t[k]) or self.gtype(g.t[k])) != kind:
                        continue
                    k = i + 1
                    while g.t[k] == '[' and k in g.m:
                        k = g.m[k] + 1
                    if g.t[k] == '=':
                        n |= self.write(g, h, ('=', k, k != i + 1), skip)
                    else:
                        w = self.into(g, i, h)
                        if w:
                            n |= self.write(g, h, w, skip)
            for g, i in self.pos.get(kind, []):  # and every table of it
                j = i + 1
                while j < len(g.t) and g.t[j] in ('const', '*'):
                    j += 1
                j += 1
                while j < len(g.t) and g.t[j] == '[' and j in g.m:
                    j = g.m[j] + 1
                if j + 1 < len(g.t) and g.t[j] == '=' and g.t[j + 1] == '{':
                    self.table(g, g.func(i), j + 1, field, self.structs[kind], skip)
                    n = 1
        if not n:
            self.lost(s, f, a, b)

    def kind(self, words):
        return next((w for w in words.split() if w in self.structs), None)

    def gtype(self, t):
        """the type's words of a variable of a file ('' = not found)"""
        if t not in self.gt:
            self.gt[t] = ''
            for g, i in self.pos.get(t, []):
                if g.func(i) or i == 0 or i + 1 >= len(g.t) or g.t[i + 1] not in '=[;,':
                    continue
                j, w = i - 1, []
                while j >= 0 and g.t[j] not in ';}{)' and i - j < 80:
                    if g.t[j] in ('=', ','):
                        w = []
                    elif IDENT.match(g.t[j]):
                        w.append(g.t[j])
                    j -= 1
                if j >= 0 and g.t[j] == '}' and j in g.m and g.t[g.m[j] - 1] == 'struct':
                    w = ['struct']
                if w:
                    self.gt[t] = ' '.join(w[::-1])
                    break
        return self.gt[t]
