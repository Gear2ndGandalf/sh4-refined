"""v3.111.0 EDITOR E5: takes the real places where the game's room load, save and load call src\\edplay.inc out of src\\enemies.inc and
src\\enmfollow.inc into test\\out\\edplay_slice.inc, for test\\edplay_test.c."""
import os
HERE = os.path.dirname(os.path.abspath(__file__))
def src(n): return open(os.path.join(HERE, '..', 'src', n), encoding='utf-8').read().replace('\r\n', '\n')
def fn(s, head):
    i = s.index(head); return s[i:s.index('\n}\n', i) + 3]
def cut(s, head, upto):  # the function's beginning, up to this text
    f = fn(s, head); return f[:f.index(upto)] + '}\n'
en, fo, main = src('enemies.inc'), src('enmfollow.inc'), src('sh4windowmod.c')
out = [cut(en, 'static void __cdecl EnmWrap(int room)\n', '    TpkRoomLoad();')]
s = fn(en, 'static void __cdecl EnmSaveRecord(BYTE *task, int type)\n'); g = '((void(__cdecl *)(BYTE *, int))0x4638E0)(task, type);'
assert g in s
out.append(s.replace(g, 'GWriteRec(task);'))
out.append(cut(fo, 'static void __cdecl EfMgrSave(void *dst)\n', '    PcpMgrSave(dst);'))
out.append(cut(fo, 'static void __cdecl EfMgrLoad(void *src)\n', '    PcpMgrLoad(src);'))
d = main[main.index('} else if (reason == DLL_PROCESS_DETACH) {'):]
assert 0 < d.find('        EdyEnd();') < d.index('        PlcEnd();'), 'the dll\'s end no longer ends a trial'
assert main.index('#include "edplay_fwd.h"') < main.index('#include "places.inc"') < main.index('#include "enemies.inc"') < main.index('#include "playas.inc"') < main.index('#include "edplay.inc"')
# v3.113.0: the list in use (newthings.inc), the line in PpSave, the order in EnmWrap
nt, pp = src('newthings.inc'), src('pickpool.inc')
a, b = nt.index('static int NtOff(void)'), nt.index('static int NtWantsPool(void)')
out.append('static NthList g_ntPack, g_ntTrial, g_ntNone;\nstatic int g_ntTrialOn, g_ntOff;\n' + nt[a:b])
f = fn(pp, 'static void __cdecl PpSave(void *dst)\n')
l = [x for x in f.split('\n') if 'EdySaveTaken' in x]
assert len(l) == 1 and f.index(l[0]) < f.index('PpViews('), 'PpSave: the trial\'s bits, before all else'
out.append('static void SlPpSave(void)\n{\n' + l[0] + '\n}\n')
w = fn(en, 'static void __cdecl EnmWrap(int room)\n')
assert 0 < w.index('EdyRoomLoad(room)') < w.index('ErAtRoomLoad(') < w.index('NtBeforeScript(room, 1)') < w.index('0x52CA00)(room)') < w.index('NtAfterScript(room)')
assert main.index('#include "edplay_fwd.h"') < main.index('#include "pickpool.inc"') < main.index('#include "newthings.inc"') < main.index('#include "edplay.inc"')
open(os.path.join(HERE, 'out', 'edplay_slice.inc'), 'w', encoding='utf-8', newline='\n').write('// made by edplay_slice.py\n' + ''.join(out))
