"""invbody_extract.py: v3.90 BODY: the shipped code of Invisible Body for test\\invbody_test.c.

Writes out\\invbody_code.h from src\\menucheat.inc (the slots .. before Brightness / Contrast, McTickC's line, McApply's
line), src\\screenfx.inc (ThermDrawFi, the hook half at 0x52AEB5, and GvCollect, Spirit Vision's list) and src\\echo.inc (EchoPassOne), so the test runs the
shipped functions, not a copy. It also takes a tree from before v3.90 (the test then fails: that is its proof).
usage: python -I invbody_extract.py <src folder> <output file>
"""
import os, re, sys


def one(pat, s, what):
    m = re.findall(pat, s, re.S | re.M)
    if len(m) != 1:
        raise SystemExit('%s: found %d times' % (what, len(m)))
    return m[0] + '\n'


src, out = sys.argv[1], sys.argv[2]
rd = lambda n: open(os.path.join(src, n), encoding='latin-1', newline='').read().replace('\r\n', '\n')
mc, fx, ec = rd('menucheat.inc'), rd('screenfx.inc'), rd('echo.inc')
o = '// made by invbody_extract.py: do not edit\n'
hdr = os.path.join(src, 'invbody_sim.h')
if os.path.exists(hdr):
    o += '#define INV_NEW 1\n' + rd('invbody_sim.h')
o += one(r'^static (?:struct \{[^}\n]*\}|InvSlot) g_mcInv\[2\];.*?(?=^static struct \{ int on, was; \} g_mcPic\[2\];)', mc, 'the slots')
o += 'static void TickLine(void)\n{\n' + one(r'^    [^\n]*(?:McInvisible\(1\)|McInvTick\(\));[^\n]*$', mc[mc.index('static void McTickC(void)'):], "McTickC's line") + '}\n'
o += 'static int ApplyLine(int id, int on)\n{\n    switch (id) {\n' + one(r'^    case MC_INVISIBLE: if[^\n]*$', mc, "McApply's line") + '    }\n    return 1;\n}\n'
o += one(r'^static int __cdecl ThermDrawFi\(const BYTE \*task, BYTE \*model\)\n\{.*?^\}$', fx, 'ThermDrawFi')
gv = one(r'^static void GvCollect\(const BYTE \*task, BYTE \*model\)\n\{.*?^\}$', fx, 'GvCollect')
co = (('CoWhich(task)', '-1'),) if 'CoWhich(task)' in gv else (  # v3.100.1 SPIRIT: (an older tree compares the pointers)
    ('*(const BYTE *const volatile *)0xFCE6B4', 'NULL'), ('*(const BYTE *const volatile *)0xFD5A50', 'NULL'))
for a, b in (('*(BYTE *const volatile *)(0x10A0F20 + 0x1B0)', 'g_body'),) + co:  # the test's own player, no companion
    if gv.count(a) != 1:
        raise SystemExit('GvCollect: %s is there %d times' % (a, gv.count(a)))
    gv = gv.replace(a, b)
o += gv
o += one(r'^static int EchoPassOne\(int i, int pass, int noWep\)\n\{.*?^\}$', ec, 'EchoPassOne')
open(out, 'w', newline='\n').write(o)
