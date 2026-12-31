"""v3.113.0 NEW THINGS: takes the real places of src\\enemies.inc that call or leave out a pack's new enemies into test\\out\\newthings_slice.inc,
for test\\newthings_host_test.c, and looks at the one-line calls in the other modules."""
import os
HERE = os.path.dirname(os.path.abspath(__file__))
def src(n): return open(os.path.join(HERE, '..', 'src', n), encoding='utf-8').read().replace('\r\n', '\n')
def fn(s, head):
    assert s.count(head) == 1, head
    i = s.index(head); return s[i:s.index('\n}\n', i) + 3]
def line(s, part):
    l = [x for x in s.split('\n') if part in x]
    assert len(l) == 1, (part, len(l))
    return l[0] + '\n'
en = src('enemies.inc')
f = fn(en, 'static void EnmCopyRecordGone(const BYTE *r)\n')
out = [f[:f.index('    // v3.31 EN331')] + '    ++g_kept;\n}\n', fn(en, 'static int EnmPurgeCopyRecords(void)'), fn(en, 'static void EnmDeadScan(void)\n')]
# Follow: the walk's head, up to where it knows a copy
f = fn(en, 'static void EnmTakePursuers(const float *pp)\n{')
a, b = f.index('    while ((t = ENM_NEXT(t))'), f.index('        copy = EnmIsCopyId(id);')
out.append('static void SlFollowSees(void)\n{\n    const BYTE *t = NULL;\n    int n = 0, guard = 0;\n' + f[a:b].replace('unsigned id, mw;', 'unsigned id;').replace('int type, variant, gkind, copy, why, cls, pur, how, fresh = 0;', 'int type;')
           .replace('float d2, dy, ago = 0.0f;', '').replace('int lost = 0;', '').replace('const float *q = (const float *)w;', '') + '        FollowSees(id, type);\n    }\n}\n')
# Enemies Return
f = fn(en, 'static void EnmReviveRoom(int room, int dogsOnly)\n')
a = f.index('    copies = EnmRingRemoveRoom('); b = f.index('    if (keptAway)\n', a)
assert f.index('if (dogsOnly)') < a
out.append('static void EnmReviveRoom(int room, int dogsOnly)\n{\n    const int stage = ENM_STAGE, half = ENM_HALF() ? 1 : 0;\n    int copies;\n    if (dogsOnly) return;\n' + f[a:b] + '    (void)copies;\n}\n')
f = fn(en, 'static void ErWorldPass(int entryRoom)\n')
a, b = f.index('    if (stage < 2 || stage > 8) return;\n'), f.index('    for (room = 1;')
out.append('static void ErWorldPass(int entryRoom)\n{\n    const int stage = ENM_STAGE;\n    (void)entryRoom;\n' + f[a:b] + '}\n')
# the room load, whole
f = fn(en, 'static void __cdecl EnmWrap(int room)\n')
g = '((void(__cdecl *)(int))0x52CA00)(room);'
assert f.count(g) == 1
out.append(f.replace(g, 'GScript(room);'))
# the bone pool
out.append('static int SlPoolReset(void)\n{\n' + line(fn(en, 'static int __cdecl EnmPoolAtReset(int count)\n'), 'const int on = ') + '        return on;\n}\n')
out.append('static int SlPoolRoom(int num)\n{\n' + line(fn(en, 'static void __cdecl EnmBoneReset(void)\n'), 'const int want = EnmPoolGrowAt(') + '        return want;\n}\n')
out.append(fn(en, 'static void __cdecl EnmSaveRecord(BYTE *task, int type)\n').replace('((void(__cdecl *)(BYTE *, int))0x4638E0)(task, type);', 'GSaved(task);'))
# the Randomizer: what counts as here
rm = src('rzmon.inc'); f = fn(rm, 'static void RmFillIn(RmPlanIn *in, int stage, int half, int room, int mode, unsigned deadM, unsigned killedM)\n')
a = f.index('    for (i = 0; i < RM_TARGET_N; ++i)\n        if (EnmLoadedHere('); b = f.index('    in->freeBones', a)
out.append('static unsigned SlResident(void)\n{\n    struct { unsigned resident; } x = { 0 }, *in = &x;\n    int i;\n' + f[a:b] + '    return x.resident;\n}\n')
# v3.121.0 NAMED: the guards of Cynthia, Jasper and Richard, the real ones
out += [fn(rm, 'static unsigned RmGuardFlags(int stage, int room)\n'), fn(rm, 'static unsigned RmLiveTargets(void)\n'), fn(rm, 'static void RmRoomFacts(int room, unsigned *types, unsigned *placed, int *boss)'),
        fn(rm, 'static int RmStoryGuard(int type, int look, int stage, int room, int after)\n')]
assert 'RmRoomFacts(room, &types, &placed, &boss);' in fn(rm, 'static void RmFillIn(RmPlanIn *in, int stage, int half, int room, int mode, unsigned deadM, unsigned killedM)\n')
f = fn(en, 'static void EnmReplayCopyWanderers(int room)\n{'); assert 0 < f.index('if (NtNamedHere(e->type, e->variant))') < f.index('EnmCopyReplay(')
f = fn(en, 'static void EnmFollowArrivals(const float *pp)\n{'); assert 0 < f.index('if (NtNamedHere(f->type, f->variant))') < f.index('EnmCopyArrive(')
q, cu, main = src('quicksave.inc'), src('custom.inc'), src('sh4windowmod.c')
assert 0 < q.index('NtTick()') < q.index('DropTick()')
assert cu.index('    PlcReload(g_cuStartSync') < cu.index('    NtReload(g_cuStartSync')
at = [main.index('#include "%s"' % n) for n in ('newthings_fwd.h', 'texpack.inc', 'places.inc', 'enemies.inc', 'spawnsite.inc', 'hitpool.inc', 'rzmon.inc', 'drops.inc', 'newthings.inc', 'edplay.inc')]
assert at == sorted(at), 'the order of the modules'
# v3.120.0 GHOST: how one of ours lies under its Sword, into a save's side file and out of it (pincopy.inc)
pc = src('pincopy.inc')
out[:0] = [fn(pc, 'static void PcpRestoreAtLoad(int room)\n'), fn(pc, 'static void PcpCapture(PcpSave *s, int *miss)\n')]
# v3.122.0 ANYGHOST: the writer of one record; the flags are borrowed in two places only; the purge takes ours out before the game can make them again
f = fn(pc, 'static int PcpLiveRecord(const BYTE *t, unsigned cid, int type, BYTE *out)\n'); g = '((void(__cdecl *)(const BYTE *, int))0x4638E0)(t, type);'
assert f.count(g) == 1; out[:0] = [f.replace(g, 'GWriter(t, type);')]
nt = src('newthings.inc'); assert nt.count('ENM_CREATE(') == 1 and nt.count('NthFlagHold(') == 1 and pc.count('NthFlagHold(') == 1
f = fn(en, 'static void EnmTickC(void)\n{'); assert 0 < f.index('EnmPurgeCopyRecords();') < f.index('if (g_enmFail) return;')
f = fn(en, 'static void __cdecl EnmWrap(int room)\n'); assert f.index('EnmPurgeCopyRecords()') < f.index('if (!g_enmFail)')
w = fn(en, 'static void EnmLoadWatch(const char *when)\n') if 'static void EnmLoadWatch(const char *when)\n' in en else en[en.index('static void EnmLoadWatch('):]
assert w.index('NtKeptClear()') < w.index('g_enmLoadSeen = '), 'a load: what was kept goes once'
f = fn(en, 'static void __cdecl EnmWrap(int room)\n')
assert f.index('EdyRoomLoad(room)') < f.index('EnmLoadWatch(') < f.index('EnmPurgeCopyRecords()') < f.index('PcpRestoreAtLoad(room)') < f.index('NtAfterScript(room)')
os.makedirs(os.path.join(HERE, 'out'), exist_ok=True)
open(os.path.join(HERE, 'out', 'newthings_slice.inc'), 'w', encoding='utf-8', newline='\n').write('// made by newthings_slice.py\n' + ''.join(out))
