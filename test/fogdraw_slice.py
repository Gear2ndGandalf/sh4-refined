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


out = [
    cut('items_draw.inc', 'typedef HRESULT(STDMETHODCALLTYPE *SpCreateTex_t)', 'SPV_GETPS = 89 };'),
    cut('items_draw.inc', 'typedef struct { float x, y, z, rhw; DWORD c; float u, v; } SpVtx;', '\n'),
    cut('screenfx.inc', 'typedef struct { float x, y, z, rhw; DWORD c; float t[4][2]; } FxVtx4;', '\n'),
    cut('dof.inc', 'static HRESULT DofQuadZ(', '\n}\n'),
    cut('dof.inc', 'typedef struct {\n    float yh;                            // the horizon', '} FogCplxFrameT;\n'),
    cut('dof.inc', 'static HRESULT FogCplxStrip(', '\n}\n'),
    cut('dof.inc', 'static void FogCplxStates(', '\n}\n'),
    cut('dof.inc', 'static void FogTyStates(', '\n}\n'),  # v3.89 FB
    cut('fog.inc', 'static void FogSheetMix(', '\n}\n'),
    cut('fog.inc', 'typedef struct { unsigned rgb[FOG_GRID_ROWS][FOG_GRID_COLS], base;', '\n'),
    cut('fog.inc', 'static void FogLitBuild(', '\n}\n'),
    cut('fog.inc', 'static HRESULT FogLitGrid(', '\n}\n'),
    cut('fog.inc', 'static void FogSliceStencil(', '\n}\n'),
    cut('fog.inc', 'static HRESULT FogSheetDraw(', '\n}\n'),
    cut('fog.inc', 'static void FogSheetLit(', '\n}\n'),
    cut('fog.inc', 'static HRESULT FogCplxLitGrid(', '\n}\n'),
    cut('fog.inc', 'static int FogDraw(', '\n}\n'),
]
open(sys.argv[1], 'w', encoding='latin-1', newline='\n').write(re.sub(r'(?<!\w)0x12E3ED0', 'g_proj', '\n'.join(out)))
