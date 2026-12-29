"""v3.105.0 PLACES: takes the real game-side code that meets a pack's places out of src\\rzmon.inc and src\\rzlooks.inc
into test\\out\\places_slice.inc, for test\\places_test.c (which has the game's memory at the game's own addresses)."""
import os, sys
HERE = os.path.dirname(os.path.abspath(__file__))
def src(n): return open(os.path.join(HERE, '..', 'src', n), encoding='utf-8').read().replace('\r\n', '\n')
def fn(s, head):
    i = s.index(head); return s[i:s.index('\n}\n', i) + 3]
mon, looks = src('rzmon.inc'), src('rzlooks.inc')
out = [fn(mon, h) for h in ('static void RmPlacesAgain(void)\n', 'static int RmPosWords(', 'static void RmSitesStock(')]
i = mon.index('    // v3.56 RE356: Spawn Site: each placement\'s site for the type it is made as'); j = mon.index('\n    }\n', i) + 7
out.append('static void SiteBlock(int stage, int half, int room, int vis, const int *idx, int m, const RmPick *pick, const RmRec *rec,\n'
           '                      const unsigned char *floorOk, const float *floorY, RmPlanIn in, float (*site)[3], unsigned char *sited)\n{\n    int k;\n'
           + mon[i:j] + '}\n')
out.append(fn(looks, 'static void RzlGhostsBeforeC('))
open(os.path.join(HERE, 'out', 'places_slice.inc'), 'w', encoding='utf-8', newline='\n').write('// made by places_slice.py\n' + ''.join(out))
