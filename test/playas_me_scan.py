r"""playas_me_scan.py: v3.92 PASA: every walk over the game's enemy list in src\ either asks "is this one the player?" (PaIsMe, or EchoHittable, which asks)
or stands here with the reason why the played being belongs in it. A new walk makes this test fail until somebody has decided."""
import os, re, sys
SRC = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'src')
WALK = re.compile(r'(ENM_NEXT|DpNext|0x45E760\))\((t|a)\)|=\s*\*\(BYTE \*volatile \*\)0xFCEFC0')
LEFT = {  # (file, function): why the played being counts there
    ('enemies.inc', 'EnmListCount'): 'counts places of the game\'s list', ('enemies.inc', 'EnmHeadroom'): 'its bones are used all the same',
    ('enemies.inc', 'EnmClearOf'): 'no copy appears inside it', ('enemies.inc', 'EnmCopyRecOk'): 'its record is written too',
    ('enemies.inc', 'EnmLateAtLoad'): 'at a room\'s load, nobody is played', ('enemies.inc', 'EnmTwinDiag'): 'a log line', ('rzmon.inc', 'RmLiveTargets'): 'its files are in use',
    ('playas.inc', 'PaHereBuild'): 'asked while nobody is played', ('playas.inc', 'PaStillHere'): 'asked while nobody is played',
    ('deathpresence.inc', 'DpNext'): 'the step itself', ('deathpresence.inc', 'DpFailNow'): 'takes our markers away', ('deathpresence.inc', 'DpTickC'): 'takes our markers away', ('items.inc', '*'): 'it hides an item behind it like any body', ('menucheat_a.inc', 'McaList'): 'its readers ask',
    ('teleport.inc', '*'): 'places that are taken: nobody lands inside it',
}
bad = seen = asks = 0
used = set()
for f in sorted(os.listdir(SRC)):
    if not f.endswith(('.inc', '.c', '.h')) or f.endswith('.bak'):
        continue
    L = open(os.path.join(SRC, f), encoding='latin-1').read().replace('\r\n', '\n').split('\n')
    fn, start = '', 0
    for i, l in enumerate(L):
        if re.match(r'[A-Za-z].*\(', l) and not l.startswith('#') and not l.rstrip().endswith(';'):
            m = re.search(r'(\w+)\s*\([^()]*(\([^()]*\)[^()]*)*\)?', l)
            fn = m.group(1) if m else fn
            m = re.findall(r'[ *](\w+)\((?!_)', l.split('//')[0])
            fn = next((x for x in m if x not in ('__declspec', '__cdecl')), fn)
        code = l.split('//')[0]
        if l.startswith('#') or not WALK.search(code):
            continue
        seen += 1
        end = next((j for j in range(i + 1, len(L)) if L[j].startswith('}')), len(L)) if not code.rstrip().endswith('}') else i + 1
        body = '\n'.join(x.split('//')[0] for x in L[i:end])
        key = next((k for k in ((f, fn), (f, '*')) if k in LEFT), None)
        if 'PaIsMe(' in body or 'EchoHittable(' in body:
            asks += 1
        elif key:
            used.add(key)
        else:
            bad += 1
            print('BAD %s:%d %s: walks the enemy list and never asks PaIsMe' % (f, i + 1, fn))
for k in set(LEFT) - used:
    bad += 1
    print('BAD %s %s stands on the list and has no such walk' % k)
# v3.102.0 PLAYAS: what moves Henry by the player's own buttons rests while he is unseen
for f, t in (('noclip.inc', r'const int set = PaMeNow\(\) \? 0 : '), ('teleport.inc', r'const int on = [^;]*&& !PaMeNow\(\);')):
    if len(re.findall(t, open(os.path.join(SRC, f), encoding='latin-1').read())) != 1:
        bad += 1
        print('BAD %s: it would move the unseen Henry of a played being' % f)
print('%s: %d walks over the enemy list: %d ask, %d are left on purpose' % ('FAIL' if bad else 'OK', seen, asks, seen - asks - bad))
sys.exit(bad != 0)
