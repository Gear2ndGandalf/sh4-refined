# v3.86 PV: cuts the device code pvfog.inc stands on out of the real sources (items_draw.inc, screenfx.inc) for
# test\pvfog_test.c, so the test runs the shipped FxSave / FxBase / FxRestore. argv: the output file.
import os
import sys

SRC = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'src')


def cut(name, first, last, whole_last=True):
    t = open(os.path.join(SRC, name), encoding='latin-1').read().replace('\r\n', '\n')
    if t.count(first) != 1:
        sys.exit('pvfog_slice: %s: %d x %r' % (name, t.count(first), first))
    a = t.index(first)
    b = t.index(last, a)
    return t[a:b + len(last)] + '\n' if whole_last else t[a:b]


out = [
    cut('items_draw.inc', 'typedef HRESULT(STDMETHODCALLTYPE *SpCreateTex_t)', 'SPV_GETPS = 89 };'),
    cut('items_draw.inc', 'typedef struct { float x, y, z, rhw; DWORD c; float u, v; } SpVtx;', '\n'),
    cut('screenfx.inc', 'typedef HRESULT(STDMETHODCALLTYPE *FxPsc_t)', 'FXV_GETPSC = 92 };'),
    cut('screenfx.inc', 'static const DWORD kFxRs[] = {', 'typedef struct { float x, y, z, rhw; DWORD c; float t[4][2]; } FxVtx4;'),
    cut('screenfx.inc', 'static void FxSampler(void *dev, void *tex, int wrap, int point)', '\n}\n'),
    cut('preview.inc', 'static void PvBlend(void *dev, DWORD src, DWORD dst)', '\n}\n'),
]
import re
def fake(t):  # v3.86 PV2: the game's memory -> the test's own copy of it
    return re.sub(r'(?<![\w])0x(?:F4E7|FD5|FD6|10A0|12E)[0-9A-Fa-f]+', lambda m: 'GA(%s)' % m.group(0), t)
# v3.86 PV2: pvlive.inc whole, depth of field's index rule and Bloom's hold, on that memory
live = [fake(open(os.path.join(SRC, 'pvlive.inc'), encoding='latin-1').read().replace('\r\n', '\n').replace('#include "pvlive_sim.h"', '#include "../../src/pvlive_sim.h"'))]
live.append(cut('dof.inc', 'static void DofIdxFromDepth(', '\n}\n'))
open(os.path.join(os.path.dirname(sys.argv[1]), 'pvlive_slice.h'), 'w', encoding='latin-1', newline='\n').write('\n'.join(live))
bloom = cut('post.inc', 'static PpFogHold g_ppFogPic;', '\n}\n').replace('static void PpFogPicture(', 'static void PpFogPictureReal(')
bloom += fake(cut('post.inc', 'static void PpSkyLook(int where, PpBloomLook *out)', '\n}\n'))
open(os.path.join(os.path.dirname(sys.argv[1]), 'pvbloom_slice.h'), 'w', encoding='latin-1', newline='\n').write(bloom)
text = '\n'.join(out)
for addr, own in (('*(volatile int *)0x5D524C', 'g_sw'), ('*(volatile int *)0x5D5250', 'g_sh')):  # the game's screen size: the test's own
    if text.count(addr) != 1:
        sys.exit('pvfog_slice: %d x %s' % (text.count(addr), addr))
    text = text.replace(addr, own)
if '0x5D' in text or '0x6E' in text:
    sys.exit('pvfog_slice: a game address is left in the cut code')
open(sys.argv[1], 'w', encoding='latin-1', newline='\n').write(text)
# v3.89 FB: the look play draws and the kinds of fog's texture, as they ship
look = [cut('dof.inc', 'static FogTyBaseT *g_fogTyBase;', '\n}\n'), cut('fog.inc', 'static FogWeightT FogWeightNow(void)', '\n}\n'),
        cut('fog.inc', 'static void FogLookNow(', '\n}\n'), cut('fog.inc', 'static int FogKeyNow(void)', '\n}\n'), cut('fog.inc', 'static unsigned FogTyMean(', '\n}\n')]
open(os.path.join(os.path.dirname(sys.argv[1]), 'pvlook_slice.h'), 'w', encoding='latin-1', newline='\n').write('\n'.join(look))
