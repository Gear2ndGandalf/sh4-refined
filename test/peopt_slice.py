r"""peopt_slice.py SRC OUT: v3.97.0 OPTIONS: the parts of layout.inc and sh4windowmod.c that test\peopt_test.c builds and runs: the live tables, OlBuildPage, the
dynamic pages, OlLayoutBuild and SubScreen, as they stand in SRC (this tree's src, or v3.96.0's for the golden dump)."""
import re, sys
src, out = sys.argv[1], sys.argv[2]
L = open(src + '/layout.inc', encoding='latin-1').read()
M = open(src + '/sh4windowmod.c', encoding='latin-1').read()
def cut(t, a, b):
    i = t.index(a)
    return t[i:t.index(b, i)]
def func(t, head):
    i = t.index(head)
    return t[i:t.index('\n}', i) + 3]
o = [cut(L, 'static DWORD g_olLive[', 'static int OlFxPage('),
     cut(L, 'static void OlMiss(', '// v3.55 OL56 (R0 R5-1): the volume bars'),
     cut(L, '// The template of each page 39 .. 42', '// ApplyAspectMenu, after every install'),
     func(L, 'static void OlLayoutBuild(void)')]
s = func(M, 'static int __cdecl SubScreen(BYTE *cfg)')
s = s.replace('((int(__cdecl *)(void *))0x552470)(', 'T552470(').replace('*(int *)(ULONG_PTR)(0x1092238 + 4 * slot)', 'g_t1092238[slot]')
s = s.replace('((int(__cdecl *)(BYTE *))0x522FE0)(cfg)', '0')
o[3] = o[3].replace('0x654CC0 + 6 * 7 * 4', '(ULONG_PTR)g_exitRec')  # Option 1's Exit record
assert '0x55' not in s and '0x1092' not in s, 'SubScreen: another address'
open(out, 'w', encoding='latin-1').write('\n'.join(o[:3]) + '\n#define PEO_SLICE_SUB 1\n' + s + '\n' + o[3])
if len(sys.argv) > 3:  # peopt.inc with the buzzer's address answered by the test
    P = open(src + '/peopt.inc', encoding='latin-1').read()
    assert P.count('((Fn1)0x56CC40)(') == 1
    open(sys.argv[3], 'w', encoding='latin-1').write(P.replace('((Fn1)0x56CC40)(', 'TBuzz('))
    t = open(out, encoding='latin-1').read()
    assert t.count('#include "peopt.inc"') == 1, 'layout.inc includes peopt.inc once'
    open(out, 'w', encoding='latin-1').write(re.sub(r'#include "peopt.inc"', '#include "%s"' % sys.argv[3].replace('\\', '/').split('/')[-1], t))
