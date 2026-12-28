"""stalecomp_extract.py: v3.100.1 SPIRIT: the shipped code that asks "is this task a companion" for test\\stalecomp_test.c.

Writes out\\stalecomp_code.h from src\\collision.inc (CoCompanionAt, CoWhich), src\\screenfx.inc (ThermClassify, GvCollect, TpPos),
src\\spiritfire.inc (SfReadHp), src\\depthfix.inc (DfxStill, DfxCollect's two pointers) and src\\fadein.inc (the head of FiSee). It
also takes a tree from before v3.100.1 (no CoWhich: the test then fails, that is its proof).
usage: python -I stalecomp_extract.py <src folder> <output file>
"""
import os, re, sys


def one(pat, s, what):
    m = re.findall(pat, s, re.S | re.M)
    if len(m) != 1:
        raise SystemExit('%s: found %d times' % (what, len(m)))
    return m[0] + '\n'


def fn(head, s):
    return one(r'^' + re.escape(head) + r'[^\n]*\n\{.*?^\}$', s, head)


src, out = sys.argv[1], sys.argv[2]
rd = lambda n: open(os.path.join(src, n), encoding='latin-1', newline='').read().replace('\r\n', '\n')
co, fx, sf, df, fi = [rd(n) for n in ('collision.inc', 'screenfx.inc', 'spiritfire.inc', 'depthfix.inc', 'fadein.inc')]
o = '// made by stalecomp_extract.py: do not edit\n'
o += fn('static BYTE *CoCompanionAt(int w)', co)
if 'static int CoWhich(' in co:
    o += fn('static int CoWhich(const void *task)', co)
o += fn('static int ThermClassify(const BYTE *t, int note, int *kind, int *type_)', fx)
o += fn('static void GvCollect(const BYTE *task, BYTE *model)', fx)
o += fn('static int TpPos(int k, float p[3])', fx)
o += fn('static void SfReadHp(const SvSoul *s, SfFire *F, SfIn *in)', sf)
o += 'static int DfxKindNow(const BYTE *task, BYTE *model)\n{\n    BYTE *her = NULL, *wep = NULL, *eil, *cyn;\n'
o += one(r'^    eil = [^\n]*\n    cyn = [^\n]*\n    kind = DfxKind\([^\n]*$', df, "DfxCollect's pointers").replace('kind = ', 'return ') + '}\n'
o += fn('static int DfxStill(const DfxEnt *e)', df)
head = one(r'^static FiEnt \*FiSee\(const BYTE \*task, int \*pd, float \*own\)\n\{.*?^    type = [^\n]*\n    if \(type < 1[^\n]*$', fi, "FiSee's head")
o += head.replace('FiSee', 'FiSeeHead') + '    (void)w, (void)rec, (void)model, (void)fn, (void)id, (void)k, (void)hidden;\n    return &g_fiAny;\n}\n'
open(out, 'w', newline='\n').write(o)
