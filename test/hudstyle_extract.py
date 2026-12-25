"""hudstyle_extract.py: v3.86 U2: the real device-state code for test\\hudstyle_dev_test.c.

Writes out\\hudstyle_fxstate.h from src\\items_draw.inc (the Direct3D 8 types and vtable indices) and src\\screenfx.inc
(the ps.1.1 token macros, kFxRs .. FxRestore), so the test runs the shipped FxSave / FxBase / FxRestore, not a copy.
The back buffer's size (0x5D524C / 0x5D5250) is read from the test's own variables.
usage: python -I hudstyle_extract.py <src folder> <output file>
"""
import sys


def cut(s, a, b, with_b=False):
    i = s.index(a)
    j = s.index(b, i)
    if s.count(a) != 1:
        raise SystemExit('marker not unique: ' + a)
    return s[i:j + (len(b) if with_b else 0)] + '\n'


def main():
    src, out = sys.argv[1], sys.argv[2]
    items = open(src + '/items_draw.inc', encoding='latin-1').read()
    fx = open(src + '/screenfx.inc', encoding='latin-1').read()
    o = '// made by hudstyle_extract.py: do not edit\n'
    o += cut(items, 'typedef HRESULT(STDMETHODCALLTYPE *SpCreateTex_t)', 'SPV_GETPS = 89 };', True)
    o += cut(fx, 'typedef HRESULT(STDMETHODCALLTYPE *FxCreatePs_t)', 'FXV_GETPSC = 92 };', True)
    o += cut(fx, '#define PS_VER   0xFFFF0101u', '// TONE (Sepia')
    o += cut(fx, 'static const DWORD kFxRs[] = {', '// ---------------------------------------------------------------- quads')
    for a, b in (('0x5D524C', '&g_tScreenW'), ('0x5D5250', '&g_tScreenH')):
        if o.count(a) != 1:
            raise SystemExit('the back buffer address %s is there %d times' % (a, o.count(a)))
        o = o.replace(a, b)
    open(out, 'w', newline='\n').write(o)


main()
