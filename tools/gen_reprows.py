r"""v3.81 G2: the rows that repeat while Left / Right is held (src\steprep_sim.h kRepRows).

usage: py -3 tools\gen_reprows.py          write src\steprep_rows.h and print the classed lists
       py -3 tools\gen_reprows.py --check  exit 1 when src\steprep_rows.h is not what the plan would give now

A row repeats when its value words are numbers or percentages: at least 5 values, every word a number ("65", "0.5", "-10",
"10 s", "70 %", the "..." of a long list), the first one may also be a keyword (Off, Default, Game, Stock). Such a list is
ordered, so a held key walks it and stops at the ends. Named lists and toggles are not in the set: StepValue keeps their wrap.
The row's identity in C is its source (OLS_*, layout_sim.h): the generator finds it from the row's plan key (page id, name).
Reads staging\options_layout\tools\layout_data.py (the sandbox copy) and src\layout_sim.h.
"""
import importlib.util, os, re, sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
DATA = os.path.join(ROOT, 'staging', 'options_layout', 'tools', 'layout_data.py')
SIM = os.path.join(ROOT, 'src', 'layout_sim.h')
OUT = os.path.join(ROOT, 'src', 'steprep_rows.h')

MIN_VALUES = 5
KEYWORDS = {'off', 'default', 'game', 'stock'}
NUM = re.compile(r'^-?\d+(\.\d+)?( ?%| ?s)?$')


def numeric_words(labels):
    """True when every word is a number / percentage (a leading keyword allowed)."""
    body = labels[1:] if labels and labels[0].strip().lower() in KEYWORDS else labels
    if not body:
        return False
    return all(NUM.match(w.strip()) or w.strip() == '...' for w in body) and any(NUM.match(w.strip()) for w in body)


def load_plan():
    spec = importlib.util.spec_from_file_location('layout_data', DATA)
    m = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(m)
    return m.PAGES


def sources():
    """(page id, row name) -> OLS_* for every plain value row of layout_sim.h (OLV / OLV_M / OLV_S / OLR*(OLK_VALUE, ...))."""
    t = open(SIM, encoding='utf-8', errors='replace').read()
    out = {}
    for m in re.finditer(r'\bOLV(?:_[MS])?\(\s*(OLS_\w+)\s*,\s*"(\w+)"\s*,\s*"([^"]+)"\s*\)', t):
        out.setdefault((m.group(2), m.group(3)), m.group(1))
    for m in re.finditer(r'\bOLR(?:_[MS])?\(\s*OLK_VALUE\s*,\s*(OLS_\w+)\s*,\s*[^,]+,\s*[^,]+,\s*[^,]+,\s*"(\w+)"\s*,\s*"([^"]+)"\s*\)', t):
        out.setdefault((m.group(2), m.group(3)), m.group(1))
    return out


def build():
    src = sources()
    rep, wrap, missing, own = [], [], [], []
    for p in load_plan():
        for r in p['rows']:
            if r['kind'] not in ('value', 'combo') or len(r['values']) < 3:
                continue
            labels = [v['label'] for v in r['values']]
            key = (p['id'], r['name'])
            if (len(labels) >= MIN_VALUES or '...' in labels) and numeric_words(labels):
                if key in src:
                    rep.append((src[key], p['id'], r['name'], labels))
                elif '...' in labels:
                    own.append((p['id'], r['name']))  # a weight / Chances row: its own hold repeat (wtrows.inc, chances.inc)
                else:
                    missing.append(key)
            else:
                wrap.append((p['id'], r['name'], len(labels), labels))
    return rep, wrap, missing, own


def render(rep):
    seen, lines = set(), []
    for s, pid, name, labels in rep:
        if s in seen:
            continue
        seen.add(s)
        lines.append('    %s,  // %s > %s (%d: %s ... %s)' % (s, pid, name, len(labels), labels[0], labels[-1]))
    return ('// GEN by tools\\gen_reprows.py from staging\\options_layout\\tools\\layout_data.py + layout_sim.h: do not edit.\n'
            '// v3.81 G2: the rows whose words are numbers or percentages (5 or more): a held Left / Right repeats and stops at the ends.\n'
            '// Needs layout_sim.h (OLS_*) first.\n'
            '#ifndef STEPREP_ROWS_H\n#define STEPREP_ROWS_H\n'
            'static const unsigned char kRepRows[] = {\n' + '\n'.join(lines) + '\n};\n'
            '#define REP_ROWS_N ((int)(sizeof kRepRows / sizeof kRepRows[0]))\n#endif\n')


def main():
    rep, wrap, missing, own = build()
    if missing:
        print('ERROR: numeric rows with no OLV source in layout_sim.h:', missing)
        return 1
    text = render(rep)
    if '--check' in sys.argv:
        cur = open(OUT, encoding='utf-8').read() if os.path.exists(OUT) else ''
        print('steprep_rows.h ok' if cur == text else 'steprep_rows.h is stale: run tools\\gen_reprows.py')
        return 0 if cur == text else 1
    with open(OUT, 'w', encoding='utf-8', newline='\n') as f:
        f.write(text)
    print('repeat rows (%d):' % len(rep))
    for s, pid, name, labels in rep:
        print('  %-14s %s > %s: %s' % (s, pid, name, ', '.join(labels)))
    print('own repeat (weight / Chances rows, not in the set): %d' % len(own))
    print('left wrapping with 5+ values (%d):' % sum(1 for w in wrap if w[2] >= MIN_VALUES))
    for pid, name, n, labels in wrap:
        if n >= MIN_VALUES:
            print('  %s > %s (%d): %s' % (pid, name, n, ', '.join(labels)[:90]))
    return 0


if __name__ == '__main__':
    sys.exit(main())
