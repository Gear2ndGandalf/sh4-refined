# v3.91 GLOW: the shipped FogDraw and wisp / fleck code for test\dark_fog_test.c (argv: the output file)
import os
import re
import sys

T = os.path.dirname(os.path.abspath(__file__))


def read(*p):
    return open(os.path.join(T, *p), encoding='latin-1').read().replace('\r\n', '\n')


def cut(t, first, last):
    if t.count(first) != 1:
        sys.exit('dark_fog_slice: %d x %r' % (t.count(first), first))
    a = t.index(first)
    return t[a:t.index(last, a) + len(last)] + '\n'


draw = read('fogdraw_slice.py')
wisp = read('..', 'src', 'fogwisp.inc')
harness = read('fogdraw_test.c')
ns = {'__file__': os.path.join(T, 'fogdraw_slice.py')}
# the list of cuts is fogdraw's own, less its FogDim cut (the wisp block below holds it)
src = '\n'.join(l for l in draw.split('\n') if 'g_fogDrkK' not in l).replace('sys.argv[1]', 'os.devnull')
exec(compile(src, 'fogdraw_slice', 'exec'), ns)
# v3.91 STAIRS: its cuts (the layer's own floor, for TestStairs) are not wanted here
STAIRS = ('static FflRoom g_fogFlr;', 'static FogGroundT g_fogCrvGr;', 'static float g_fogWave[3];', 'static int g_fogGrVer = -1;')
ns['out'] = [x for x in ns['out'] if not any(s in x for s in STAIRS)]
a, z = wisp.index('static WspState g_wspSt;'), wisp.index('static void FogWispDraw(')
block = wisp[a:z] + cut(wisp, 'static void FogWispDraw(', '\n}\n')
out = '\n'.join(ns['out'][:3]) + ('#define HAS_DRK 1\n' if 'g_fogDrkK' in wisp else '') + block + '\n'.join(ns['out'][3:])
out += cut(harness, 'static void Cam(', '\n}\n') + cut(harness, 'static FogGroundT *Wave(', '\n}\n')
out = re.sub(r'(?<!\w)0x12E3ED0', 'g_proj', out)
out = re.sub(r'(?<!\w)0xF4E720', '(ULONG_PTR)g_view', out)
open(sys.argv[1], 'w', encoding='latin-1', newline='\n').write(out)
