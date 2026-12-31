"""v3.119.0 SND3119: cuts the parts of src\\sound.inc and src\\sndfollow.inc that set volumes and make buffers again into
out\\sndnow_cut.inc, so that test\\sndnow_test.c runs the shipped lines themselves (the whole files need the game)."""
import os, sys
H = os.path.dirname(os.path.abspath(__file__)); S = os.path.join(H, '..', 'src')
snd, fol = (open(os.path.join(S, f), encoding='latin1').read() for f in ('sound.inc', 'sndfollow.inc'))
def cut(t, a, b, last=False):
    i = t.index(a); assert t.count(a) == 1, a; j = t.index(b, i)
    return t[i:t.index('\n', j) + 1 if last else j]
out = [
    cut(snd, '#define SND_BYTE (CFG', 'static int g_sdCsOk;', True),
    cut(snd, 'static int SndModeNow(void)', 'static __declspec(naked) void hkSndVolStr(void)'),
    cut(snd, 'typedef HRESULT(__stdcall *SndSetL_t)', '// ---------------------------------------------------------------- settings'),
    cut(snd, 'typedef struct { WORD tag, ch; DWORD rate, bps;', "// a buffer as the game's Play3D (or Play2D"),
    cut(snd, 'typedef HRESULT(__stdcall *SndLock_t)', '// IDirectSoundBuffer: 2 Release, 9 GetStatus'),
    cut(snd, 'typedef HRESULT(__stdcall *SndCaps_t)', 'static int SndBgStale(void)'),
    cut(snd, 'static BYTE *SndBgAt(int i)', 'static int SndBgPut('),
    cut(fol, '#define SDF_MGR ', '// ---------------------------------------------------------------- state'),
    cut(fol, "typedef struct { signed char req, layer, music, plays;", '// one stream channel onto the new device (SndVoice'),
    cut(snd, 'static void SndMinuteNew(void)', '// the frame end: the playing sounds follow Room Reverb'),
]
open(os.path.join(H, 'out', 'sndnow_cut.inc'), 'w', newline='\n').write('\n'.join(out))
