# v3.91 GLOW: cuts the Darkness' glow, haze, fog colour and Bloom code out of the shipped sources for test\dark_glow_test.c (argv: the
# output file); the game's addresses become the test's own memory. PpPass itself is checked as text (its Bloom lines).
import os
import re
import sys

SRC = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'src')


def read(name):
    return open(os.path.join(SRC, name), encoding='latin-1').read().replace('\r\n', '\n')


def cut(name, first, last):
    t = read(name)
    if t.count(first) != 1:
        sys.exit('dark_glow_slice: %s: %d x %r' % (name, t.count(first), first))
    a = t.index(first)
    return t[a:t.index(last, a) + len(last)] + '\n'


fog = read('fog.inc')
parts = [cut('fog.inc', 'static void __cdecl FogGridC(void)', '\n}\n'), cut('fog.inc', 'static void __cdecl hkFogGridLamp(', '\n}\n')]
for mac, first in (('HAS_OWN', 'static int FogLampOwn('), ('HAS_STOCK', 'static HRESULT __stdcall hkStockFogColor('),
                   ('HAS_INSTALL', 'static void FogStockInstall(void)')):
    if first in fog:
        parts.insert(1 if mac == 'HAS_OWN' else len(parts), '#define %s 1\n' % mac + cut('fog.inc', first, '\n}\n'))
out = '\n'.join(parts)
if 'FogDrkHooks();\n    FogCrvOff();' in fog:
    out += '#define HAS_HOOKS_EARLY 1\n'
for va, name in (('0x6122F0', 'g_recPtr'), ('0x10A5090', 'g_ownPtr'), ('0x10A5094', 'g_ownSlot'), ('0x12E4280u', 'g_slots'),
                 ('0x4337D0', 'GameLamp')):
    cast = {'g_recPtr': '&g_recPtr', 'g_ownPtr': '&g_ownPtr', 'g_ownSlot': '&g_ownSlot', 'g_slots': '(ULONG_PTR)g_slots',
            'GameLamp': 'GameLamp'}[name]
    out = out.replace(va, cast)
out = out.replace('FogGridPtrOk(', 'TestPtrOk(')
open(sys.argv[1], 'w', encoding='latin-1', newline='\n').write(out)
