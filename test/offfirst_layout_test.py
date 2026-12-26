# v3.91 ORDER: every Options row's words as the layout lists them: "Off" / "None" is the first; the six turned rows in their
# order; and the value ids of the rows built in the .c files are made by place. Run by build_offfirst_test.cmd.
import os, re, sys

root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.dont_write_bytecode = True
sys.path.insert(0, os.path.join(root, 'staging', 'options_layout', 'tools'))
import layout_data  # noqa: E402

header = open(os.path.join(root, 'src', 'ol_words.h'), encoding='ascii').read()
bad, rows = [], {}
# the generated header keeps each row's words in the layout's order
for name, word, where in re.findall(r'#define OLW_(\w+?)_V_\w+\s+"([^"]*)"\s+/\* (.*?) \*/', header):
    rows.setdefault(where, []).append(word)
for where, words in rows.items():
    for w in ('Off', 'None'):
        if w in words and words.index(w) != 0:
            bad.append('%s: %s is not first: %s' % (where, w, words))
want = {'Subtitles / Edge': ['None', 'Shadow', 'Outline', 'Both'], 'Cutscene Filter': ['Off', 'On'],
        'Enemies / Pursuit': ['Forgetful', 'Normal', 'Relentless'], 'Weapon Limits': ['Off', 'Safe'],
        'HUD / Curse Meter': ['Off', 'With Curse', 'Always'], 'Camera Mode': ['Game', 'Shoulder']}
for key, order in want.items():
    hit = [(k, v) for k, v in rows.items() if k.endswith(key)]
    if not hit or any(v != order for k, v in hit):
        bad.append('%s: %s, wanted %s' % (key, hit, order))
src = lambda f: open(os.path.join(root, 'src', f), encoding='latin-1').read()
for f, text in (('sh4windowmod.c', '(r == SUB_EDGE ? OfSubEdge(v) : v)'), ('sh4windowmod.c', '(r == FX_CUT ? OfFlip(v, 2) : v)')):
    if text not in src(f):
        bad.append('%s: the value ids are not made by place: %s' % (f, text))
print('offfirst_layout_test: %d rows with words, %d bad' % (len(rows), len(bad)))
for b in bad:
    print('BAD', b)
sys.exit(1 if bad else 0)
