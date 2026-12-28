r"""v3.95.0 TEXTS: can the check of gen_words_keys.py fail? On a copy of src and tools (test\out\words_trace) one change at a time:
the check must stop and name the place; the copy as it is must pass. Usage: py -3 -I words_trace_test.py"""
import os, shutil, subprocess, sys
here = os.path.dirname(os.path.abspath(__file__))
root, tmp = os.path.dirname(here), os.path.join(here, 'out', 'words_trace')
shutil.rmtree(tmp, ignore_errors=True)
os.makedirs(os.path.join(tmp, 'tools'))
os.makedirs(os.path.join(tmp, 'src'))
for f in os.listdir(os.path.join(root, 'src')):
    if f.endswith(('.inc', '.c', '.h')):
        shutil.copyfile(os.path.join(root, 'src', f), os.path.join(tmp, 'src', f))
for f in ('words_keys.txt', 'words_frozen.txt', 'words_retired.txt', 'words_sinks.txt', 'words_eileen.txt'):
    shutil.copyfile(os.path.join(root, 'tools', f), os.path.join(tmp, 'tools', f))
shutil.copyfile(os.path.join(root, 'refined_words_template.txt'), os.path.join(tmp, 'refined_words_template.txt'))


def check():
    r = subprocess.run([sys.executable, '-I', os.path.join(root, 'tools', 'gen_words_keys.py'), '--check', '--root', tmp], capture_output=True, text=True)
    return r.returncode, r.stdout + r.stderr


ADD = '\nstatic void WtNew(int k)\n{\n    %s\n}\n'
CASES = [  # name, file, what is added (or: old, new), words the answer must hold
    ('an unknown call', 'quicksave.inc', 'QsSay(WtNewText(k), 0);', ['quicksave.inc:', 'WtNew', 'WtNewText(k)', 'QsSay']),
    ('an unknown variable in a buffer', 'chances.inc', 'char b[60]; strcpy_s(b, sizeof b, g_wtNewName); Encode(g_cnTxtLine, 60, b);', ['chances.inc:', 'g_wtNewName', 'Encode']),
    ('through a function that hands it on', 'menu.inc', 'WtNew2(WtNewText(k)); }\nstatic void WtNew2(const char *s) { MfSay(s);', ['WtNewText(k)', 'menu.inc:']),
    ('a new name in a pattern', 'regen.inc', 'char b[60]; sprintf_s(b, sizeof b, OLW_SNDDEV_NEXT, WtNewText(k)); MfSay(b);', ['WtNewText(k)', 'regen.inc:']),
    ('a new pattern without its marks', 'regen.inc', 'char b[60]; sprintf_s(b, sizeof b, "Wart %d of %d", k, k); MfSay(b);', ['Wart %d of %d', 'marks']),
    ('a new text without a run', 'regen.inc', 'MfSay(k ? "Wart grows" : "Wart falls");', ['ol_keys.inc is not what the sources give']),
    ('a new text in a table', 'regen.inc', 'static const struct { int a; const char *t; } kWt[] = { { 1, "Wart one" }, { 2, "Wart two" } }; MfSay(kWt[k].t);', ['is not what the sources give']),
    ('a new text drawn by the floating menu elsewhere', 'hud.inc', 'HstText(b, l, f, 0, 0, 1, 0, "Wart", 0, 1);', ['hud.inc:', '"Wart"']),
    ('a line of words_sinks.txt gone', '../tools/words_sinks.txt', ('sndfollow.inc\tSdvTexts\tdv->name\t', '# '), ['dv->name', 'sndfollow.inc:']),
    ('a line of words_sinks.txt for nothing', '../tools/words_sinks.txt', ('vlines.inc\tVlWrapRow\tdt\t', 'vlines.inc\tVlWrapRow\tdtx\t'), ['no such place any more']),
]
bad = 0
code, out = check()
print('the tree as it is: %s' % ('ok' if not code else 'FAIL\n' + out[:1500]))
bad += code != 0
for name, f, new, words in CASES:
    p = os.path.join(tmp, 'src', f)
    was = open(p, 'rb').read()
    if isinstance(new, tuple):
        assert was.count(new[0].encode()) == 1, new[0]
        now = was.replace(new[0].encode(), new[1].encode())
    else:
        now = was + (ADD % new).encode()
    open(p, 'wb').write(now)
    code, out = check()
    open(p, 'wb').write(was)
    ok = code and all(w in out for w in words)
    bad += not ok
    print('%s: %s' % (name, 'stopped' if ok else 'FAIL: ' + ('passed' if not code else out[:600])))
shutil.rmtree(tmp, ignore_errors=True)
print('words_trace_test: %d cases, %d failed' % (len(CASES) + 1, bad))
sys.exit(bad != 0)
