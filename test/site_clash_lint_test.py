"""site_clash_lint_test.py - v3.86 LT: tools/site_clash_lint.py on small sources of its own, then on src\\ (no clash).
  python test/site_clash_lint_test.py"""
import os
import shutil
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, '..', 'tools'))
import site_clash_lint as L

FAILS = []
A = 'static void OneInstall(void)\n{\n    static const Site k = { 0x4EFBDC, { 0xE8, 0x1F }, 5 };\n    if (SiteOk(&k)) PokeBranch(0x4EFBDC, 0xE8, hkOne, 5);\n}\n'
CASES = [  # (what, second file, clashes)
    ('its own check and write', '', 0),
    ('another function checks it for the stock bytes', 'static void TwoInstall(void)\n{\n    static const Site kCall = { 0x4EFBDA, { 0xE8 }, 4 };\n    SiteOk(&kCall);\n}\n', 1),
    ('the byte after it', 'static void TwoInstall(void)\n{\n    static const Site kCall = { 0x4EFBE1, { 0xE8 }, 4 };\n    SiteOk(&kCall);\n}\n', 0),
    ('a write through a #define over it', '#define TH_VA 0x4EFBDDu\nstatic void TwoInstall(void)\n{\n    Poke(TH_VA, &x, 4);\n}\n', 1),
    ('a file table, used by another function', 'static const Site kT[] = { { 0x4EFBDC, { 0xE8 }, 5 } };\nstatic void TwoInstall(void)\n{\n    SiteOk(&kT[0]);\n}\n', 1),
    ('an address list', 'static void TwoInstall(void)\n{\n    static const DWORD va[] = { 0x401000, 0x4EFBDC };\n    PokeBranch(va[i], 0xE8, hk, 5);\n}\n', 1),
    ('a comment', '// static const Site kCall = { 0x4EFBDC, { 0xE8 }, 4 };\n', 0),
]


def check(ok, what):
    if not ok:
        FAILS.append(what)
        print('FAIL', what)


def main():
    d = os.path.join(HERE, 'out', 'site_clash')
    shutil.rmtree(d, ignore_errors=True)
    os.makedirs(d)
    for what, two, want in CASES:
        open(os.path.join(d, 'a.inc'), 'w').write(A)
        open(os.path.join(d, 'b.inc'), 'w').write(two)
        got = {frozenset(s['own'] | w['own']) for _, s, w in L.Lint(d).clashes()}
        check(len(got) == want, '%s: %d, want %d' % (what, len(got), want))
    # an allow line without its proof is a clash again: the fog's acceptance of our Thermal Vision hook taken out
    src = os.path.join(HERE, '..', 'src')
    lint = L.Lint(src)
    fog = next(k for k in L.ALLOW if k[2] == 'FogGridInstall')
    check(lint.proven(fog), 'the fog accepts the Thermal Vision hook')
    f, a, b = lint.fnames['FogGridInstall']
    f.s = f.s[:a] + f.s[a:b].replace('hkThGrid', 'hkNobody') + f.s[b:]
    check(not lint.proven(fog), 'without the acceptance: no proof')
    check(L.main(['--src', src]) == 0, 'src: no clash')
    shutil.rmtree(d, ignore_errors=True)
    print('site_clash_lint_test: %d failure(s)' % len(FAILS))
    return 1 if FAILS else 0


if __name__ == '__main__':
    sys.exit(main())
