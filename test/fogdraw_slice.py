# v3.89 FA: cuts the fog's drawing code out of the real sources (fog.inc, dof.inc, items_draw.inc, screenfx.inc) for
# test\fogdraw_test.c, so the test runs the shipped FogDraw. argv: the output file.
import os
import re
import sys

SRC = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'src')


def cut(name, first, last):
    t = open(os.path.join(SRC, name), encoding='latin-1').read().replace('\r\n', '\n')
    if t.count(first) != 1:
        sys.exit('fogdraw_slice: %s: %d x %r' % (name, t.count(first), first))
    a = t.index(first)
    return t[a:t.index(last, a) + len(last)] + '\n'


# v3.93.1 MIST: FogFloorSeen stands before FogFloorStep (a tree without it: nothing more to cut)
SEEN = cut('fog.inc', 'static void FogFloorStep(const float feet[3])\n{', '\n}\n') if 'static void FogFloorSeen(' in open(os.path.join(SRC, 'fog.inc'), encoding='latin-1').read() else ''
out = [
    cut('fogwisp.inc', 'static float g_fogDrkK = 1.0f;', '\n}\n'),  # v3.91 GLOW
    cut('items_draw.inc', 'typedef HRESULT(STDMETHODCALLTYPE *SpCreateTex_t)', 'SPV_GETPS = 89 };'),
    cut('items_draw.inc', 'typedef struct { float x, y, z, rhw; DWORD c; float u, v; } SpVtx;', '\n'),
    cut('screenfx.inc', 'typedef struct { float x, y, z, rhw; DWORD c; float t[4][2]; } FxVtx4;', '\n'),
    cut('screenfx.inc', 'static const DWORD kFxRs[] = {', '};\n') + cut('screenfx.inc', 'static const DWORD kFxRsSet[] = {', '};\n'),  # v3.91.1 SMG
    cut('dof.inc', 'static HRESULT DofQuadZ(', '\n}\n'),
    cut('dof.inc', 'typedef struct {\n    float yh;                            // the horizon', '} FogCplxFrameT;\n'),
    cut('dof.inc', 'static HRESULT FogCplxStrip(', '\n}\n'),
    cut('dof.inc', 'static void FogCplxStates(', '\n}\n'),
    cut('dof.inc', 'static void FogTyStates(', '\n}\n'),  # v3.89 FB
    cut('fog.inc', 'static void FogSheetMix(', '\n}\n'),
    cut('fog.inc', 'typedef struct { unsigned rgb[FOG_GRID_ROWS][FOG_GRID_COLS], base;', '\n'),
    cut('fog.inc', 'static void FogLitBuild(', '\n}\n'),
    cut('fog.inc', 'static HRESULT FogLitGrid(', '\n}\n'),
    cut('fog.inc', 'static void FogDrawStates(', '\n}\n') if SEEN else '',  # v3.93.1 MIST
    cut('fog.inc', 'static void FogSliceStencil(', '\n}\n'),
    cut('fog.inc', 'static HRESULT FogSheetDraw(', '\n}\n'),
    cut('fog.inc', 'static void FogSheetLit(', '\n}\n'),
    cut('fog.inc', 'static HRESULT FogCplxLitGrid(', '\n}\n'),
    cut('fog.inc', 'static int FogDraw(', '\n}\n'),
    # v3.91 STAIRS: the layer's own floor (TestStairs); a tree without it: the layer at her feet
    '#ifdef FOGFLOOR_SIM_H\n' + cut('fog.inc', 'static FflRoom g_fogFlr;', '\n}\n') + SEEN + '#endif\n' if os.path.exists(os.path.join(SRC, 'fogfloor_sim.h')) else '',
    cut('fog.inc', 'static FogGroundT g_fogCrvGr;', '\n}\n'),
    cut('fog.inc', 'static float g_fogWave[3];', '\n}\n'),
    cut('fog.inc', 'static int g_fogGrVer = -1;', '\n}\n'),
]
text = re.sub(r'(?<!\w)0x12E3ED0', 'g_proj', '\n'.join(out))
text = re.sub(r'\)0x(F4E720|F4E760|10A0F60|FD5A90|FD5A94|12F6D70|FD6C5C|FD6C70|FD6C80|FD5C20)\b', r')Mem(0x\1)', text)
open(sys.argv[1], 'w', encoding='latin-1', newline='\n').write(text)
