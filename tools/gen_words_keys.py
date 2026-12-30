r"""v3.95.0 KEYS (PLAN_WORDS W1): the frozen keys of every text a pack may translate, beside gen_ol_words.py.

Reads   src\ol_words.h (every Options / pause text); words_trace.py's list of every other text that can reach the screen;
        tools\words_eileen.txt, the words of Playable Eileen's settings (v3.97.0);
        tools\words_sinks.txt by hand: what the calls without a text are, and what the marks of each pattern stand for.
        A new call or pattern nobody named stops the build.
Records tools\words_keys.txt    KEY <tab> names <tab> English   (the live keys; a key keeps its place)
        tools\words_frozen.txt  every key ever born, one a line (never shrinks: the second witness)
        tools\words_retired.txt by hand: "retired KEY <why>", "renamed OLD NEW", "reworded KEY<tab>new English"
Writes  src\ol_keys.inc (the dll's table), refined_words_template.txt (for authors)
Rule    a key is born from its first name and never changes. It follows its English text (a moved or renamed row keeps it),
        else its OLW_ name (a reworded row keeps it). A key that finds neither stops the build: add a "retired" line.
Usage   py -3 tools\gen_words_keys.py           record new / moved / reworded texts and write the outputs
        py -3 tools\gen_words_keys.py --check   the gate: nothing is written; exit 1 unless every file on disk is what a run gives
        --init (first run only: no key list yet)    --root DIR (another tree; the mutation tests)
Run it after gen_ol_words.py.
"""
import os, re, sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from words_trace import MENU, Trace  # noqa: E402

VERSION = '3.95'
LIMIT = {'L': 18, 'V': 13, 'D': 52, 'T': 28, 'S': 52, 'N': 52}  # best length (gen_ol_words.py MAX; N = a notice)
NOT_WORDS = {'OLW_ABOUT_TESTERS'}  # people's names
ABOUT = 'OLW_GAMEPLAY_ABOUT_D'
VERDICTS = ('name', 'number', 'game', 'looked', 'hidden', 'menu')  # tools\words_sinks.txt explains them
SPEC = re.compile(r'%%|%[-+#0]*\d*(?:\.\d+)?(?:hh|h|ll|l)?[diouxXeEfgGcsp]')


PLACES = {'chances_sim.h': 'Randomizer > Chances', 'chances.inc': 'Randomizer > Chances', 'cheats_sim.h': 'Cheats (a line of a pack\'s cheat file)',
          'camera.inc': 'Camera', 'difficulty.inc': 'Gameplay > Difficulty', 'discard.inc': 'Items', 'extramenu.inc': 'Pause menu',
          'hudbars.inc': 'HUD > Health Bars', 'packrows.inc': 'Interface > Custom content', 'randomizer.inc': 'Randomizer',
          'room302.inc': 'Room 302', 'subtitles.inc': 'Interface > Subtitles', 'preview.inc': 'Options, preview', 'pvlive.inc': 'Options, preview',
          'mapprompt.inc': 'Map', 'quicksave.inc': 'Quick save', 'teleport.inc': 'Cheats', 'menulive.inc': 'Options'}
PLACES.update({f: 'Editor in the game' for f in ('editor.inc', 'edpanel_sim.h', 'edlist_sim.h', 'edchange_sim.h', 'ednew_sim.h', 'newthings_sim.h', 'edsave_sim.h', 'edsave.inc', 'edplay.inc', 'ednames_table.inc')})
def place(x):  # where a text shows, for people: a source file or a version tag is no place
    x = re.sub(r'^(R\d+|v3\.[\d.]+)(?= |$)', 'Options, several pages', x)
    m = re.match(r'(\w+\.(?:inc|h|c))\b', x)
    if m:
        f = m.group(1)
        x = (PLACES.get(f) or ('Cheats' if f.startswith('menucheat') else 'Options')) + x[len(f):]
    return x


def has_word(s):
    return re.search(r'[A-Za-z]{2}', SPEC.sub(' ', s)) is not None


def ident(s):
    return re.sub(r'[^A-Za-z0-9]+', '_', s).strip('_').upper()


def unc(s):  # a C literal's inside -> text
    return re.sub(r'\\(.)', lambda m: {'n': '\n', 't': '\t'}.get(m.group(1), m.group(1)), s)


def cstr(s):
    return '"' + s.replace('\\', '\\\\').replace('"', '\\"') + '"'


def read(p):
    with open(p, 'rb') as f:
        return f.read().decode('utf-8', 'replace')


NAMES = 'ednames_table.inc'  # v3.114.0 C1: the names of things: a section of their own at the end of the template


def tables(tr, root, errors):
    """v3.114.0 C1: words_sinks.txt "table <file> <name>" (a list, a text or a function: every literal in it) and
    "args <file> <function> <n>" (argument n of every call of it): texts that are looked up where they are shown, out of the trace's reach"""
    out = []

    def strings(s, a, b, f):
        i = a
        while i < b:
            v, line = '', s.l[i]
            while i < b and tr.litof(s.t[i]) is not None:
                v, i = v + tr.litof(s.t[i]), i + 1
            if v:
                out.append((v, f, line))
            i += 1

    for l in rows(os.path.join(root, 'tools', 'words_sinks.txt')):
        c = l.split('\t')
        if c[0] not in ('table', 'args'):
            continue
        s, n = tr.files.get(c[1]), len(out)
        if s is not None and c[0] == 'table':
            for name, _, a, b in s.fn:
                if name == c[2]:
                    strings(s, a, b, c[1])
            if len(out) == n:
                for i, t in enumerate(s.t):
                    if t != c[2]:
                        continue
                    j = i + 1
                    while j in s.m and s.t[j] == '[':
                        j = s.m[j] + 1
                    if j + 1 < len(s.t) and s.t[j] == '=':
                        if s.t[j + 1] == '{':
                            strings(s, j + 2, s.m[j + 1], c[1])
                        else:
                            strings(s, j + 1, s.t.index(';', j) if ',' not in s.t[j:j + 3] else j + 2, c[1])
        elif s is not None:
            for i, t in enumerate(s.t):
                if t == c[2] and s.t[i + 1] == '(' and s.func(i) and int(c[3]) < len(s.args(i + 1)):
                    a, b = s.args(i + 1)[int(c[3])]
                    v = tr.lit(s, a, b)
                    if v:
                        out.append((v, c[1], s.l[a]))
        if len(out) == n:
            errors.append('words_sinks.txt: no text found: %s' % ' / '.join(c[:3]))
    return out


def sinks(root, errors):
    """tools\\words_sinks.txt -> {(file, function, expression): verdict}, {pattern: (letters, words for the translator)}"""
    calls, marks = {}, {}
    for l in rows(os.path.join(root, 'tools', 'words_sinks.txt')):
        c = l.split('\t')
        if c[0] == 'table' and len(c) == 4 or c[0] == 'args' and len(c) == 5:
            continue  # (tables() reads them)
        if c[0] == 'marks' and len(c) == 4 and re.fullmatch('[wlx]+', c[2]):
            marks[c[1]] = (c[2], c[3])
        elif len(c) >= 4 and c[3] in VERDICTS and (c[1:3] != ['*', '*'] or c[3] == 'menu'):
            calls[tuple(c[:3])] = c[3]
        else:
            errors.append('words_sinks.txt: bad line %r' % l)
    return calls, marks


def texts(root, errors):
    """[(english, kind, name, where)] in a fixed order"""
    src = os.path.join(root, 'src')
    h = read(os.path.join(src, 'ol_words.h'))
    kinds = {n: k for k, n in re.findall(r"X\('(\w)', (OLW_\w+),", h)}
    out, people = [], set()
    for name, lit, where in re.findall(r'^#define (OLW_\w+)\s+("(?:\\.|[^"\\])*")\s+/\* (.*?) \*/', h, re.M):
        if name not in kinds:
            errors.append('ol_words.h: %s has no kind in OL_WORDS_LIST' % name)
        elif name in NOT_WORDS:
            people.add(unc(lit[1:-1]))
        elif name == ABOUT:  # about_sim.h AboutBuild: the build's version in the line's place, then the names
            out.append((re.sub(r'v\d[.\d]*\d', 'v%s', unc(lit[1:-1])) + ' %s', kinds[name], name, where))
        else:
            out.append((unc(lit[1:-1]), kinds[name], name, where))
    if len(kinds) < 1000:
        errors.append('ol_words.h: only %d texts read' % len(kinds))
    calls, marks = sinks(root, errors)
    tr = Trace(root)
    listed = tables(tr, root, errors)
    found, loose = tr.run(calls)
    for s, f, line in listed:  # v3.114.0 C1
        found.setdefault(s, (f, line, any(m != "%%" for m in SPEC.findall(s)), "EdeW"))
    told = set()
    for (f, fn, e), (line, sink) in sorted(loose.items()):  # a text on its way to the screen that no string was found for
        k = next((k for k in ((f, fn, e), (f, '*', '*')) if k in calls), None)
        told.add(k)
        if not k or k[1] == '*' and sink not in MENU:
            errors.append('src\\%s:%d %s: which texts can "%s" be (it reaches %s)? Give it a line in tools\\words_sinks.txt:\n'
                          '      %s\t%s\t%s\t<%s>\t<why>' % (f, line, fn, e, sink, f, fn, e, ' | '.join(VERDICTS)))
    for k in calls:
        if k not in told:
            errors.append('words_sinks.txt: no such place any more: %s' % ' / '.join(k))
    have = {x[0] for x in out} | people | {unc(l[1:-1]) for l in re.findall(r'^#define %s\s+("(?:[^"\\]|\\.)*")' % ABOUT, h, re.M)}
    for s, (f, line, pattern, sink) in found.items():
        if s not in have:
            notice = f != NAMES and (sink in ('QsSay', 'MfSay') or s[-1:] in '.?' or len(s) > 24)
            out.append((s, 'N' if notice else 'V', 'src:' + f, f))
    for l in rows(os.path.join(root, 'tools', 'words_eileen.txt')):  # v3.97.0 ROWS: Playable Eileen's settings, drawn from her table
        c = l.split('\t')
        if len(c) != 3 or c[0] not in LIMIT:
            errors.append('words_eileen.txt: bad line %r' % l)
        elif c[2] not in {x[0] for x in out}:
            out.append((c[2], c[0], 'src:words_eileen.txt', 'Playable Eileen, ' + c[1]))
    out = [x for x in out if has_word(x[0])]
    for s in {x[0]: 1 for x in out}:
        n = len([m for m in SPEC.findall(s) if m != '%%']) if s in marks or found.get(s, (0, 0, 0))[2] else 0
        if n and len(marks.get(s, ('',))[0]) != n:
            errors.append('a pattern with %d mark(s) needs a line in tools\\words_sinks.txt: marks\t%s\t<w | l | x a mark>\t<what each stands for>' % (n, s))
    for s in marks:
        if s not in {x[0] for x in out}:
            errors.append('words_sinks.txt: no such pattern any more: %r' % s)
    return out, marks


def rows(path):
    if not os.path.isfile(path):
        return []
    return [l for l in read(path).replace('\r', '').split('\n') if l and not l.startswith('#')]


def build(root, init):
    errors, notes = [], []
    tdir = os.path.join(root, 'tools')
    kpath, fpath, rpath = (os.path.join(tdir, n) for n in ('words_keys.txt', 'words_frozen.txt', 'words_retired.txt'))
    if not init:
        for p in (kpath, fpath):
            if not os.path.isfile(p):
                errors.append('%s is missing: restore it (--init only before the first release)' % os.path.basename(p))
        if errors:
            return errors, notes, {}

    old, seen = [], {}
    for l in rows(kpath):
        c = l.split('\t')
        if len(c) != 3:
            errors.append('words_keys.txt: bad line %r' % l)
            continue
        if c[0] in seen:
            errors.append('words_keys.txt: key %s twice' % c[0])
        seen[c[0]] = 1
        old.append({'key': c[0], 'names': c[1].split(','), 'en': unc(c[2])})
    frozen = rows(fpath)
    gone, renamed, reworded = {}, {}, {}
    for l in rows(rpath):
        w = l.split(None, 2)
        if len(w) >= 2 and w[0] == 'retired':
            gone[w[1]] = 1
        elif len(w) == 3 and w[0] == 'renamed':
            renamed[w[1]] = w[2].strip()
        elif w[0] == 'reworded' and '\t' in l:
            reworded[w[1].split('\t')[0]] = l.split('\t', 1)[1]
        else:
            errors.append('words_retired.txt: bad line %r' % l)

    cur = {}  # English -> [kinds, names, wheres], first seen first
    found, marks = texts(root, errors)
    for en, kind, name, where in found:
        e = cur.setdefault(en, [[], [], []])
        e[0].append(kind)
        if name not in e[1]:
            e[1].append(name)
            e[2].append(where)

    for k in old:  # a rename by hand keeps the line's place
        if k['key'] in renamed:
            k['key'] = renamed[k['key']]
        k['en'] = reworded.get(k['key'], k['en'])
    live, taken = [], {}
    for k in old:  # 1. by English
        if k['key'] in gone:
            errors.append('key %s is retired but still in words_keys.txt: delete its line there' % k['key']) \
                if k['en'] in cur else None
            continue
        if k['en'] in cur and k['en'] not in taken:
            taken[k['en']] = k
    for k in old:  # 2. by name: a reworded row
        if k['key'] in gone or taken.get(k['en']) is k:
            continue
        hit = [en for en, e in cur.items() if en not in taken and any(n in e[1] for n in k['names'] if n.startswith('OLW_'))]
        if hit:
            notes.append('reworded %s: %r -> %r' % (k['key'], k['en'], hit[0]))
            k['en'] = hit[0]
            taken[hit[0]] = k
        else:
            errors.append('LOST key %s (%r, %s): no text and no name of it is left. Add "retired %s <why>" to '
                          'tools\\words_retired.txt' % (k['key'], k['en'], ','.join(k['names']), k['key']))
    used = set(frozen) | set(gone) | {k['key'] for k in old}
    for k in old:
        if taken.get(k['en']) is k:
            names = cur[k['en']][1]
            if names != k['names']:
                notes.append('moved %s: %s -> %s' % (k['key'], ','.join(k['names']), ','.join(names)))
            k['names'] = names
            live.append(k)
    for en, e in cur.items():  # 3. births
        if en in taken:
            continue
        olw = [n for n in e[1] if n.startswith('OLW_')]
        if len(e[1]) == 1:
            key = olw[0][4:] if olw else 'TEXT_' + ident(SPEC.sub(' ', en) if en in marks else en)[:48].rstrip('_')
        else:
            key = 'WORD_' + ident(en)[:48].rstrip('_')
        base, n = key, 2
        while key in used:
            key, n = '%s_%d' % (base, n), n + 1
        used.add(key)
        live.append({'key': key, 'names': e[1], 'en': en})
        notes.append('new %s: %r' % (key, en))

    keys = [k['key'] for k in live]
    for key in sorted({x for x in keys if keys.count(x) > 1}):
        errors.append('key %s twice' % key)
    for key in keys:
        if not re.fullmatch(r'[A-Z0-9_]{1,63}', key):
            errors.append('key %r: only A-Z 0-9 _, 63 at most' % key)
    for key in frozen:
        if key not in keys and key not in gone and key not in renamed:
            errors.append('LOST key %s: it was born (words_frozen.txt) and is neither live nor retired / renamed' % key)
    for k in live:
        if any(ord(c) < 32 or ord(c) > 126 for c in k['en']) or len(k['en']) > 250:
            errors.append('%s: the English must be plain ASCII, one line, 250 at most' % k['key'])

    inc = ['// v3.95.0 KEYS: GENERATED by tools\\gen_words_keys.py (tools\\words_keys.txt). Do not edit. A key never changes.',
           '// { key, English, kind (L label, V value, D line, T title, S added sentence, N notice), best length, a pattern: what',
           '//   each mark is: w a menu word, l one in small letters, x anything else }',
           '#define WD_KEYS_N %d' % len(live), 'static const WdKey kWdKeys[WD_KEYS_N] = {']
    tpl = ['# SH4 Refined words %s   language =    author = ' % VERSION,
           '# Save as <your pack>\\text\\refined.txt (UTF-8). Write your text after "=". Lines left empty stay English.',
           '# "best up to N": longer texts may wrap or be cut. Marks such as %d %s %g %% must stay, in the same order.', '']
    named = lambda k: all(n == 'src:' + NAMES for n in k['names'])
    said = False
    for k in sorted(live, key=named):  # v3.114.0 C1: (a stable sort: the names of things last, else the order of the keys)
        e = cur.get(k['en'])
        if not e:
            continue
        if named(k) and not said:
            said = True
            tpl += ['', '# ---- The names of rooms and things, as the editor in the game shows them', '']
        kind = min(e[0], key=lambda x: (LIMIT[x], 'LVDTSN'.index(x)))
        best = LIMIT[kind] if len(k['en']) <= LIMIT[kind] else len(k['en'])
        mk = marks.get(k['en'])
        inc.append('    { %s, %s, \'%s\', %d%s },' % (cstr(k['key']), cstr(k['en']), kind, best, ', "%s"' % mk[0] if mk else ''))
        plain = [place(x) for x in e[2]]  # v3.95.0 MERGE: no file names in a translators' list
        where = plain[0] if len(e[2]) == 1 else '%d places, first %s' % (len(e[2]), plain[0])
        what = {'L': 'label', 'V': 'value', 'D': 'line', 'T': 'title', 'S': 'added sentence', 'N': 'notice'}[kind]
        tpl += ['# %s (%s, best up to %d): %s' % (where, what, best, k['en'].strip())] + (['#   the marks: ' + mk[1]] if mk else []) + ['%s = ' % k['key']]
    inc.append('};')

    head = '# v3.95.0 KEYS: written by tools\\gen_words_keys.py. KEY <tab> names <tab> English. A key never changes.\n'
    files = {
        kpath: head + ''.join('%s\t%s\t%s\n' % (k['key'], ','.join(k['names']), k['en'].replace('\\', '\\\\')) for k in live),
        fpath: '# v3.95.0 KEYS: every key ever born. Never delete a line.\n' +
               ''.join(k + '\n' for k in frozen + [k for k in keys if k not in set(frozen)]),
        os.path.join(root, 'src', 'ol_keys.inc'): '\n'.join(inc) + '\n',
        os.path.join(root, 'refined_words_template.txt'): '\r\n'.join(tpl) + '\r\n',
    }
    notes.append('%d keys, %d names, %d bytes of English' % (len(live), sum(len(k['names']) for k in live),
                                                          sum(len(k['en']) for k in live)))
    return errors, notes, files


def main(argv):
    check, init = '--check' in argv, '--init' in argv
    root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
    if '--root' in argv:
        root = os.path.abspath(argv[argv.index('--root') + 1])
    errors, notes, files = build(root, init)
    if check and not errors:
        for p, t in files.items():
            now = open(p, 'rb').read() if os.path.isfile(p) else None
            if now != t.encode('utf-8'):
                errors.append('%s is not what the sources give: run tools\\gen_words_keys.py' % os.path.relpath(p, root))
    for n in (notes if not check else notes[-1:] if not errors else notes[:20]):
        print(n)
    for e in errors[:40]:
        print('FAIL:', e)
    if errors:
        print('gen_words_keys: FAILED, %d problem(s), nothing written' % len(errors))
        return 1
    if not check:
        for p, t in files.items():
            with open(p, 'wb') as f:
                f.write(t.encode('utf-8'))
    print('gen_words_keys: ok')
    return 0


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
