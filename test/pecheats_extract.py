"""pecheats_extract.py: v3.102.0 PEC: the shipped code of the cheats beside Playable Eileen for test\\pecheats_test.c.

Writes out\\pecheats_code.h from src\\menucheat.inc (Player Size: McSizeMats .. McSizeHook, McInvPeOf, the row's lines in McApply and McWhyC),
src\\echo.inc (EchoPeWeapon) and src\\gameplay.inc (PcHerGun, hkOhk), so the test runs the shipped functions, not a copy.
usage: python -I pecheats_extract.py <src folder> <output file>
"""
import os, re, sys


def one(pat, s, what):
    m = re.findall(pat, s, re.S | re.M)
    if len(m) != 1:
        raise SystemExit('%s: found %d times' % (what, len(m)))
    return m[0] + '\n'


src, out = sys.argv[1], sys.argv[2]
rd = lambda n: open(os.path.join(src, n), encoding='latin-1', newline='').read().replace('\r\n', '\n')
mc, gp, ec = rd('menucheat.inc'), rd('gameplay.inc'), rd('echo.inc')
o = '// made by pecheats_extract.py: do not edit\n'
o += one(r'^static BYTE \*McInvPeOf\(const BYTE \*task\);\n.*?^static int McSizeHook\(void\)[^\n]*\n\{.*?^\}$', mc, 'Player Size')
o += one(r'^static BYTE \*McInvPeOf\(const BYTE \*task\)  //.*?^\}$', mc, 'McInvPeOf')
ap, why = mc[mc.index('static int McApply(int id, float v)'):], mc[mc.index('static const char *McWhyC('):]
o += 'static int SizeApply(float v)\n{\n    const int on = v != 100.0f;\n    switch (MC_SIZE) {\n' + one(r'\A.*?(^    case MC_SIZE:\n.*?)(?=^    case MC_INVISIBLE)', ap, "McApply's lines") + '    }\n    return 0;\n}\n'
o += 'static const char *SizeWhy(void)\n{\n    switch (MC_SIZE) {\n' + one(r'\A.*?(^    case MC_SIZE:\n.*?)(?=^    case MC_INVISIBLE)', why, "McWhyC's lines") + '    }\n    return "?";\n}\n'
o += one(r'^static BYTE \*EchoPeWeapon\(void\)  //.*?^\}$', ec, 'EchoPeWeapon')
o += one(r'^#define PC_HER_ATTACK .*?^static __declspec\(naked\) void hkOhk\(void\)[^\n]*\n\{.*?^\}$', gp, 'hkOhk')
open(out, 'w', newline='\n').write(o)
