# -*- coding: utf-8 -*-
"""audit_rows.py (audit pass 1, unit S1). READ-ONLY on the project; writes only into staging/plan_2026-12/audit/pass1/.

One row per Options row (layout data) with: page, label, value names, ini section / key, the template default, the default the
dll uses when the key is absent, the README "Settings" line, presence in src/preset_keys.txt, the help text; and the
disagreements. The layout data must be the one the dll was generated from: src/ol_words.h is generated from it (tools/gen_ol_words.py),
so the script measures how much of each candidate layout_data.py the dll's word table contains and says which one it used.

Usage: py -3 -B audit_rows.py [--layout DIR] [--gate]
--gate (v3.75 D, the release gate): writes nothing; exit 1 and one line per Options row whose default, word list or key disagrees
between the dll's table (kIniKeys, code defaults, ol_words.h, preset words), the ini template and the README Settings section;
exit 0 and a one-line summary otherwise.
Outputs (pass1/): rows.tsv, rows_disagree.tsv, rows_layout_check.tsv
"""
import os, re, sys, collections

sys.dont_write_bytecode = True
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import audit_keys as AK

OUT, SRC = AK.OUT, AK.SRC


HERS_PAGES = ('player', 'peileen')  # v3.97.0 JOIN: the pages that hold rows of Playable Eileen (peopt.inc)
HERS = set(l.rstrip('\r\n').split('\t')[2] for l in open(os.path.join(os.path.dirname(os.path.abspath(__file__)), 'words_eileen.txt'), encoding='utf-8') if l[0] != '#' and l.count('\t') == 2)


def olw_strings():
    t = AK.rd(os.path.join(SRC, 'ol_words.h'))
    return set(m.group(1) for m in re.finditer(r'^#define\s+OLW_\w+\s+"((?:[^"\\]|\\.)*)"', t, re.M))


def layout_coverage(L, words):
    """(rows, texts, texts found in ol_words.h) for a layout namespace."""
    n = f = 0
    miss = []
    for p in L['PAGES']:
        for r in p['rows']:
            for t in [r['name'], r['desc']] + [x for v in r['values'] for x in (v['label'], v['desc'])]:
                if not t:
                    continue
                n += 1
                if t in words:
                    f += 1
                else:
                    miss.append((p['id'], r['name'], t))
    return n, f, miss


def same_default(dw, td):
    """The row's default value (its ini word, else its label) against the template default. A label ('Windowed', 'Default') cannot be
    compared with a numeric template default: only the ini words can, so that pair is not judged."""
    a = AK.norm(re.sub(r'\s*%$', '', str(dw)).replace(' ', ''))
    t0 = re.sub(r'\s*%$', '', str(td)).replace(' ', '')  # v3.86 U6: the ini word may carry the % too ([HUD] Size=100 %)
    t = AK.norm(t0)
    if a == t:
        return True
    # v3.80 (GAPS G13): the skip is for a template default that WAS a number; norm() also turns the words Off / No into 0,
    # and a number-for-a-word comparison there hid a real disagreement.
    return bool(re.fullmatch(r'-?[\d.]+', t0)) and not re.fullmatch(r'-?[\d.]+', a)


def on_alias(r, word):
    """A row whose ini field says '(On = Companion)' writes Companion for its On value."""
    m = re.search(r'\(On = (\w+)\)', r.get('ini') or '')
    return m.group(1) if m and AK.norm(word) == '1' else word


def default_word(r):
    for v in r['values']:
        if v['default']:
            return on_alias(r, v['ini'] or v['label'])
    return None


GATE_KINDS = {'row-default-differs-from-template', 'row-default-differs-from-code-default', 'value-list-differs-from-preset-words',
              'row-key-never-read', 'row-key-written-never-read', 'row-key-not-in-readme',
              'row-key-no-help-text', 'text-not-in-ol_words.h', 'duplicate-value-label', 'row-two-default-values'}


def run_gate(B, D, nrows):
    """Row disagreements of the GATE_KINDS, plus: a README Settings default that differs from the template default."""
    bad = ['%s: page %s row %r %s: %s' % (d[0], d[1], d[2], d[3], d[4]) for d in D if d[0] in GATE_KINDS]
    for (kind, sect, key, where, detail) in AK.disagreements(B):
        if kind == 'readme-default-differs-from-template':
            bad.append('%s: [%s] %s %s: %s' % (kind, sect, key, where, detail))
    for line in bad:
        print(line)
    if bad:
        print('audit_rows --gate: FAIL, %d disagreement(s) over %d rows' % (len(bad), nrows))
        return 1
    print('audit_rows --gate: ok, %d rows: defaults, word lists and keys agree between the dll table, the ini template and the README Settings' % nrows)
    return 0


def main():
    layout = AK.LAYOUT_DEFAULT
    if '--layout' in sys.argv:
        layout = os.path.abspath(sys.argv[sys.argv.index('--layout') + 1])
    gate = '--gate' in sys.argv
    words = olw_strings()
    check = []
    Lbrief = AK.load_layout(AK.LAYOUT_BRIEF)
    Lused = AK.load_layout(layout)
    for name, L, path in (('brief (staging/options_layout/tools)', Lbrief, AK.LAYOUT_BRIEF), ('used', Lused, layout)):
        n, f, miss = layout_coverage(L, words)
        check.append([name, path, len(L['PAGES']), sum(len(p['rows']) for p in L['PAGES']), n, f, n - f])
        if name == 'used':
            missing = miss
    if not gate:
        AK.write_tsv(os.path.join(OUT, 'rows_layout_check.tsv'),
                     ['which', 'path', 'pages', 'rows', 'texts', 'found_in_ol_words.h', 'not_found'], check)

    B = AK.build(layout)
    K, tpl, prest_h = B['K'], B['tpl'], B['prest_h']
    rtext = AK.rd(AK.README)
    rows_out, D = [], []

    def dis(kind, p, r, detail, where=''):
        D.append((kind, p['id'], r['name'], where, detail))

    for p in B['L']['PAGES']:
        for r in p['rows']:
            keys = AK.ini_keys_of(r.get('ini') or '')
            vals = r['values']
            dw = default_word(r)
            tdefs, cdefs, rmlines, pres, helps = [], [], [], [], []
            for (s, k) in keys:
                e = K.get((s.lower(), k.lower()))
                if not e:
                    continue
                if e['tpl']:
                    tdefs.append('%s=%s' % (k, e['tpl']['default']))
                    helps.append(len(e['tpl']['text']))
                cd = sorted(set(str(x['default']) for x in e['reads'] if x['default'] is not None))
                if cd:
                    cdefs.append('%s=%s' % (k, '/'.join(cd)))
                rmlines += ['%s%d' % ('S' if x['where'] == 'settings' else 'T' if x['where'] == 'table' else 'P', x['line']) for x in e['readme']][:3]
                pres.append('Y' if e['preset'] else 'N')
            rows_out.append([p['id'], r['name'], r['kind'], r['tier'], '|'.join(v['label'] for v in vals),
                             '|'.join((v['ini'] or v['label']) for v in vals), dw or '', r.get('ini') or '',
                             ';'.join('[%s]%s' % x for x in keys), ' '.join(tdefs), ' '.join(cdefs), ' '.join(rmlines),
                             ''.join(pres), r['desc'] or '', helps[0] if helps else ''])
            # ---- disagreements
            if r['kind'] in ('value', 'bar', 'combo') and not (r.get('ini') or '').strip():
                dis('row-without-key', p, r, 'a %s row with an empty ini field' % r['kind'])
            if r['kind'] in ('value', 'combo') and not r['desc']:
                dis('row-without-help', p, r, 'a %s row with no description' % r['kind'])
            if r['kind'] in ('value', 'combo') and not vals:
                dis('value-row-without-values', p, r, 'no value list')
            ini = r.get('ini') or ''
            if r['kind'] in ('value', 'combo', 'bar') and ini and not keys and not re.search(r'cfg\+0x|stock|dgVoodoo|state|live|own', ini, re.I):
                dis('row-ini-field-unparsed', p, r, 'ini field names no [Section] Key: %r' % ini[:80])
            wrow = bool(vals) and any(v['label'] == '...' for v in vals)   # a weight row: its value is typed, its key a section-read key
            if len(vals) and not wrow and not any(v['default'] for v in vals) and r['kind'] in ('value', 'combo'):
                dis('row-without-default-value', p, r, 'no value is marked default')
            if sum(1 for v in vals if v['default']) > 1:
                dis('row-two-default-values', p, r, 'two values marked default')
            labs = [v['label'] for v in vals]
            if len(set(labs)) != len(labs):
                dis('duplicate-value-label', p, r, 'values %s' % labs)
            for (s, k) in keys:
                e = K.get((s.lower(), k.lower()))
                where = '[%s] %s' % (s, k)
                if e is None or (not e['tpl'] and not e['reads'] and not e['writes']):
                    dis('row-key-never-read', p, r, 'nothing in src reads or writes it', where)
                    continue
                if not e['tpl'] and not e['reads'] and e['writes']:
                    dis('row-key-written-never-read', p, r, 'written, never read', where)
                if not AK.readme_documents(e, rtext):
                    dis('row-key-not-in-readme', p, r, 'no [Section] Key in the README' + ('' if not AK.re.search(r'(?<![A-Za-z0-9_])%s(?![A-Za-z0-9_])' % k, rtext) else ' (the bare name appears)'), where)
                if e['tpl'] and not e['tpl']['text'].strip():
                    dis('row-key-no-help-text', p, r, 'template help text empty', where)
                if not e['tpl'] and not wrow:
                    dis('row-key-not-in-template', p, r, 'not in kIniKeys: a new ini gets no line (and IniInt / IniStr cannot read it)', where)
                if not e['preset'] and e['tpl'] and r['kind'] in ('value', 'bar') and len(keys) == 1:
                    dis('row-key-not-a-preset-key', p, r, 'src/preset_keys.txt lacks it', where)
                # default: row's default value against the template default and the code default
                if dw is not None and len(keys) == 1 and e['tpl']:
                    td = AK.norm(e['tpl']['default'])
                    if not same_default(dw, e['tpl']['default']):
                        dis('row-default-differs-from-template', p, r, 'row default %r, template default %r' % (dw, e['tpl']['default']), where)
                    for x in e['reads']:
                        if x.get('inifile', 'g_iniPath') != 'g_iniPath':
                            continue   # another program's ini (Playable Eileen's): its default is not this key's
                        if x['default'] is not None and AK.norm(x['default']) not in (td, '-1', '') and x['default'] != '\x01' and x['default'] != '\\x01':
                            dis('row-default-differs-from-code-default', p, r,
                                'row default %r, template %r, code default %r at %s:%d' % (dw, e['tpl']['default'], x['default'], x['file'], x['line']), where)
                            break
                # value list against the preset words
                if len(keys) == 1:
                    ph = prest_h.get((s.lower(), k.lower()))
                    if ph and ph[0] == 'PKV_ENUM':
                        pw = set(AK.norm(w) for w in ph[2].split('|') if w)
                        rw = set(AK.norm(on_alias(r, v['ini'] or v['label'])) for v in vals)
                        if r['kind'] == 'bar':   # v4.7.0 BARS: '40 %' stands for 40% in the file
                            rw = set(w.replace(' %', '%') for w in rw if w != '...')
                        if rw - pw:   # v3.75 D: a row may show fewer words than the preset accepts, never one the preset does not
                            dis('value-list-differs-from-preset-words', p, r, 'row words %s are not preset words %s' % (sorted(rw - pw), sorted(pw)), where)
            # the dll's word table
            for t, what in [(r['name'], 'label'), (r['desc'], 'desc')] + [(x, 'value') for v in vals for x in (v['label'], v['desc'])]:
                # v3.97.0 JOIN: the values of Playable Eileen's rows come from her table at run time: they stand in tools\words_eileen.txt
                if what == 'value' and p['id'] in HERS_PAGES and r['name'] in HERS and t in HERS:
                    continue
                if what == 'value' and r['kind'] == 'bar' and re.match(r'\d+(\.\d)? (m|%)$', t or ''):
                    continue   # v4.7.0 BARS: the number of a bar is made at run time ("%s m", "%s %%")
                if t and t not in words and t != '...' and r['kind'] != 'exit':
                    dis('text-not-in-ol_words.h', p, r, '%s %r is not a string of ol_words.h' % (what, t[:70]))

    if gate:
        sys.exit(run_gate(B, D, len(rows_out)))
    AK.write_tsv(os.path.join(OUT, 'rows.tsv'),
                 ['page', 'label', 'kind', 'tier', 'value_labels', 'value_ini_words', 'default_value', 'ini_field', 'keys', 'template_defaults',
                  'code_defaults', 'readme_lines(S/T/P)', 'preset(Y/N per key)', 'row_help', 'template_help_len'], rows_out)
    AK.write_tsv(os.path.join(OUT, 'rows_disagree.tsv'), ['kind', 'page', 'row', 'where', 'detail'], D)
    cnt = collections.Counter(d[0] for d in D)
    print('layout used:', layout)
    for c in check:
        print('  %-38s pages %3d rows %3d texts %4d found in ol_words.h %4d not found %4d' % (c[0], c[2], c[3], c[4], c[5], c[6]))
    print('rows: %d, pages: %d, disagreements: %d' % (len(rows_out), len(B['L']['PAGES']), len(D)))
    for k, v in sorted(cnt.items(), key=lambda x: -x[1]):
        print('  %5d  %s' % (v, k))


if __name__ == '__main__':
    main()
