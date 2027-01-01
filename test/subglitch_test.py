"""v4.0.0: cuts the glyph part of src\\subtitles.inc out for subglitch_test.c (the real source, not a copy of it)."""
import os, re
H = os.path.dirname(os.path.abspath(__file__))
s = open(os.path.join(H, '..', 'src', 'subtitles.inc'), encoding='latin1', newline='').read().replace('\r\n', '\n')
def cut(a, b='\n}\n'):
    assert s.count(a) >= 1, a
    i = s.rindex(a) if a.startswith('static int __cdecl') else s.index(a)
    return s[i:s.index(b, i) + len(b)]
o = [cut('typedef struct { int n0, n1; float ax', '\n                 int fx'), ]
i = s.index('typedef struct { int n0, n1; float ax'); o = [s[i:s.index('} SubRange;', i) + 11] + '\n']
i = s.index('enum { SFX_NONE'); o.append(s[i:s.index(';', i) + 1] + '\n')
i = s.index('typedef struct { float dx, dy, a, xs'); o.append(s[i:s.index('} SubAnimT;', i) + 11] + '\n')
o.append(cut('static float SubHash('))
i = s.index('static float SubSat('); o.append(s[i:s.index('\n', i) + 1])
o += [cut('static DWORD SubAlpha('), cut('static DWORD SubTint('), cut('static void SubAnimQuad('), '#define SUB_SLICES 4\n', cut('static DWORD SubLerpC(')]
assert '#define SUB_SLICES 4\n' in s
o += ['#include "subglitch_stub.h"\n', cut('static int SubSlices('), cut('static int __cdecl SubShadowC('), cut('static int __cdecl SubGlyphC(')]
t = '\n'.join(o); assert t.count('*(volatile int *)0x1261BF4') == 1
t = t.replace('*(volatile int *)0x1261BF4', 'g_count')  # (the game's count of letters: a number of the test)
os.makedirs(os.path.join(H, 'out'), exist_ok=True)
open(os.path.join(H, 'out', 'subglitch_cut.h'), 'w', encoding='latin1', newline='\n').write(t)
