r"""v3.40 LG340: end-to-end check of the session-log rotation with a built winmm.dll (standard library only).

    python test\lr_e2e.py <winmm.dll>

Builds test\lr_e2e_loader.c as "SILENT HILL 4.exe" in test\out\lr_e2e (a scratch game folder: never the real game), seeds
it with two v3.39-style logs (SH4Refined.prev.log and SH4Refined.log), starts the loader 10 times and checks logs\:
both old logs kept under their start, each start adds the session before it, the oldest go past Keep=8, a file that
is not Refined's stays, SH4Refined.prev.log is still the session before, the log has its "log: started" line. Then
[Log] Keep=0: nothing in logs\ changes. Exit 0 when every check passed.
v3.66 PK366: the seeds are a v3.65 game folder; the first start moves them into SH4Refined\ (the ini copied, the root one
kept; the root logs\ archive into SH4Refined\logs\moved-from-root\, never pruned; the F7 set into SH4Refined\preview\;
the files the rotation leaves alone stay in the root logs\), and the rotation then works in SH4Refined\logs\.
"""
import os
import re
import shutil
import subprocess
import sys
import time

HERE = os.path.dirname(os.path.abspath(__file__))
WORK = os.path.join(HERE, 'out', 'lr_e2e')
VCVARS = r'C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat'
FAILS = []


def check(cond, msg):
    print(('ok    ' if cond else 'FAIL  ') + msg)
    if not cond:
        FAILS.append(msg)


def own(names):
    return sorted(n for n in names if re.match(r'^SH4Refined \d{4}-\d\d-\d\d \d{4} (v[\w.+-]+|unknown)( #[2-9])?\.log$', n))


def main(argv):
    if len(argv) != 1 or not os.path.isfile(argv[0]):
        print(__doc__)
        return 2
    shutil.rmtree(WORK, ignore_errors=True)
    os.makedirs(WORK)
    exe = os.path.join(WORK, 'SILENT HILL 4.exe')
    cmd = os.path.join(WORK, 'build.cmd')
    with open(cmd, 'w') as f:
        f.write('@echo off\r\ncall "%s" >nul\r\ncd /d "%s"\r\ncl /nologo /W3 /MT "%s" /Fo"%s\\\\" /Fe"%s" /link /NOLOGO '
                '/BASE:0x01000000 /DYNAMICBASE:NO /FIXED\r\n' % (VCVARS, WORK, os.path.join(HERE, 'lr_e2e_loader.c'), WORK, exe))
    r = subprocess.run(['cmd.exe', '/c', cmd], capture_output=True, text=True)
    if r.returncode or not os.path.exists(exe):
        print(r.stdout, r.stderr)
        return 1
    shutil.copy(argv[0], os.path.join(WORK, 'winmm.dll'))
    with open(os.path.join(WORK, 'SH4Refined.ini'), 'w') as f:
        f.write('[Window]\r\nEnable=0\r\n')
    root_ini = open(os.path.join(WORK, 'SH4Refined.ini'), 'rb').read()  # v3.66 PK366
    for ext in ('.dds', '.heat', '.spirit'):  # v3.66 PK366: an F7 set (moves as a set)
        with open(os.path.join(WORK, 'SH4Refined_preview_mine' + ext), 'w') as f:
            f.write('mine' + ext)
    # two v3.39 sessions, as the user's game folder had them on 2026-11-22
    for name, first, mt in (('SH4Refined.prev.log', '07:21:43.000', (2026, 11, 22, 7, 24, 18)),
                            ('SH4Refined.log', '07:24:21.162', (2026, 11, 22, 7, 26, 5))):
        p = os.path.join(WORK, name)
        with open(p, 'w', newline='\r\n') as f:
            f.write('%s SH4 Refined v3.39.0 loading (winmm.dll proxy, game base 00400000)\nbody of %s\n' % (first, name))
        t = time.mktime(mt + (0, 0, -1))
        os.utime(p, (t, t))
    rootlogs = os.path.join(WORK, 'logs')  # v3.66 PK366: the v3.65 game folder's logs\ (the rotation's is SH4Refined\logs\)
    os.makedirs(rootlogs)
    with open(os.path.join(rootlogs, 'my notes.txt'), 'w') as f:
        f.write('not Refined\'s')
    fake = 'SH4Refined 2000-01-01 0000 v1.0.log'  # v3.40 REV340 (LG340-002): named like the oldest archive, not a log
    with open(os.path.join(rootlogs, fake), 'w') as f:
        f.write('my own notes under a name like Refined\'s')
    old = 'SH4Refined 2026-11-01 0800 v3.38.0.log'  # v3.66 PK366: an archive of the root logs\ (older than every other)
    with open(os.path.join(rootlogs, old), 'w', newline='\r\n') as f:
        f.write('08:00:00.000 SH4 Refined v3.38.0 loading (winmm.dll proxy, game base 00400000)\nan archived session\n')
    own_dir = os.path.join(WORK, 'SH4Refined')  # v3.66 PK366
    logs = os.path.join(own_dir, 'logs')
    seen = []
    for i in range(10):
        r = subprocess.run([exe], cwd=WORK, capture_output=True, text=True, timeout=60)
        check(r.returncode == 0, 'start %d: the loader ran (%s)' % (i + 1, r.stdout.strip()))
        names = [n for n in own(os.listdir(logs)) if n != fake] if os.path.isdir(logs) else []
        seen.append(names)
        txt = open(os.path.join(own_dir, 'SH4Refined.log'), encoding='utf-8', errors='replace').read()  # v3.66 PK366
        if i == 0:
            print(''.join(l + '\n' for l in txt.splitlines() if l[13:].startswith(('log: ', 'files: ', 'credits: '))))
            # v3.66 PK366: the first start in SH4Refined\ (DESIGN r2 3.3)
            check(b'Enable=0' in open(os.path.join(own_dir, 'SH4Refined.ini'), 'rb').read() and
                  open(os.path.join(WORK, 'SH4Refined.ini'), 'rb').read() == root_ini and
                  'SH4Refined.ini copied into SH4Refined\\ (checked byte for byte' in txt,
                  'v3.66: the ini copied into SH4Refined\\ (its missing keys then added there), the root one untouched')
            check(not [n for n in os.listdir(own_dir) if '.mig' in n or '.sh4r-copy-' in n or '.write_probe' in n],
                  'v3.66: no temp or probe file left')  # (fix 2 PK366-001: the ini temp is now .sh4r-copy-<pid>.tmp)
            check(os.path.exists(os.path.join(logs, 'moved-from-root', old)) and not os.path.exists(os.path.join(rootlogs, old)),
                  'v3.66: the root logs\\ archive moved to SH4Refined\\logs\\moved-from-root\\')
            check(os.path.exists(os.path.join(rootlogs, fake)) and os.path.exists(os.path.join(rootlogs, 'my notes.txt')),
                  'v3.66: files that are not Refined\'s logs stay in the root logs\\')
            check(all(os.path.exists(os.path.join(own_dir, 'preview', 'SH4Refined_preview_mine' + e)) and
                      not os.path.exists(os.path.join(WORK, 'SH4Refined_preview_mine' + e)) for e in ('.dds', '.heat', '.spirit')),
                  'v3.66: the F7 set moved into SH4Refined\\preview\\')
            check(not os.path.exists(os.path.join(WORK, 'SH4Refined.log')) and not os.path.exists(os.path.join(WORK, 'SH4Refined.prev.log')),
                  'v3.66: the root SH4Refined.log / .prev.log moved')
            check(re.search(r"files: the mod's folder SH4Refined\\: settings .*SH4Refined\\SH4Refined\.ini, log .*SH4Refined\\SH4Refined\.log", txt)
                  is not None and 'files: first start in SH4Refined\\: ' in txt and 'credits: SH4 Refined v' in txt,
                  'v3.66: the files / first start / credits lines')
            check(re.search(r'^\S+ ANOMALY: files: ', txt, re.M) is None, 'v3.66: no "ANOMALY: files:" line (the own layout)')
            check('SH4Refined 2026-11-22 0721 v3.39.0.log' in names and 'SH4Refined 2026-11-22 0724 v3.39.0.log' in names,
                  'start 1: both v3.39 logs kept under their start (%s)' % names)
            check(re.search(r'^\S+ log: started \d{4}-\d\d-\d\d \d\d:\d\d:\d\d \(local time\)$', txt, re.M) is not None,
                  'start 1: the new log has its "log: started" line')
            check(re.search(r'log: session logs: the last 8 in logs\\ .*2 copied in, 0 older deleted', txt) is not None,
                  'start 1: the rotation line says 2 copied in')
            prev = open(os.path.join(own_dir, 'SH4Refined.prev.log'), encoding='utf-8').read()  # v3.66 PK366
            check('body of SH4Refined.log' in prev, 'start 1: SH4Refined.prev.log is the session before (as up to v3.39)')
        time.sleep(61 if i in (2,) else 1.1)  # one gap of a minute: the rest share minutes (the " #2" names)
    final = seen[-1]
    check(len(final) == 8, 'after 10 starts: 8 of Refined\'s logs in logs\\ (%d: %s)' % (len(final), final))
    check('SH4Refined 2026-11-22 0721 v3.39.0.log' not in final, 'the oldest (07:21 v3.39) went past Keep=8')
    check(any(' #2.log' in n for n in final), 'two sessions in the same minute: a " #2" name')
    check(os.path.exists(os.path.join(rootlogs, 'my notes.txt')), 'a file that is not Refined\'s stays')  # v3.66 PK366: root logs\\
    txt = open(os.path.join(own_dir, 'SH4Refined.log'), encoding='utf-8', errors='replace').read()  # v3.66 PK366
    check(os.path.exists(os.path.join(rootlogs, fake)), 'v3.40 REV340: a file only named like the oldest archive stays')  # v3.66 PK366: in the root logs\\
    check(os.path.exists(os.path.join(logs, 'moved-from-root', old)), 'v3.66: the moved archive outlives 10 starts (never pruned)')
    check(all(len(seen[k]) == min(8, 2 + k) for k in range(10)), 'each start adds the session before it (%s)' %
          [len(s) for s in seen])
    # Keep=0: as up to v3.39, logs\ left as it is
    # v3.68 C LD368: a new SH4Refined.ini has a [Log] section (Level, the Log Detail row): Keep goes into it (Windows reads
    # only the first [Log]); a file without one gets the section appended as before
    ini_path = os.path.join(own_dir, 'SH4Refined.ini')  # v3.66 PK366: the one read
    with open(ini_path, 'rb') as f:
        ini = f.read()
    if b'\r\n[Log]\r\n' in ini:
        ini = ini.replace(b'\r\n[Log]\r\n', b'\r\n[Log]\r\nKeep=0\r\n', 1)
    else:
        ini += b'[Log]\r\nKeep=0\r\n'
    with open(ini_path, 'wb') as f:
        f.write(ini)
    before = sorted(os.listdir(logs))
    r = subprocess.run([exe], cwd=WORK, capture_output=True, text=True, timeout=60)
    check(sorted(os.listdir(logs)) == before, '[Log] Keep=0: logs\\ unchanged')
    txt = open(os.path.join(own_dir, 'SH4Refined.log'), encoding='utf-8', errors='replace').read()  # v3.66 PK366
    check('only SH4Refined.log and SH4Refined.prev.log' in txt and '(hidden key)' in txt, 'Keep=0: the log says so; the key is '
          'listed as a hidden key')
    print('%d failure(s)' % len(FAILS))
    return 1 if FAILS else 0


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
