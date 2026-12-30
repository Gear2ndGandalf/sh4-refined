"""mf_readers_check.py: v3.87 M2: the gate for the floating menu's living picture (src\\menulive.inc).

    python mf_readers_check.py [src folder]          exit 0 = every reader is known
    python mf_readers_check.py [src folder] --list   prints the readers as they are now

While the menu's living picture is up the world stands, but the drawing parts are shown other words: phase [0xFD5C20] 0 (true: 2) in
the windows A and B, "the world runs" [0xFD5C34] 1 in window B, the sub-mode [0x107BF54] 0 round the light grid. So every place that
reads one of these words, or the photo's state [0x12E3E2C], needs a decision: may it believe it is play? This list holds them all.
A new or changed reader fails here until it has a line. Verdicts:
    window  the draw half: it is served by a window and draws as in play. It must not age, count, save, sound or move anything
    pause   the tick half, the frame's end, an Options page or the game's own menus: it sees the true words, as in every pause
    asks    it asks MfPhase / MfLive / MfStands (menu_fwd.h) as well, so a lifetime or a log stands with the world
    menu    the floating menu's own files
Readers through another name are found when the name is one of MACROS; a new #define of these words counts as a reader (function "-").
"""
import os, re, sys

WORDS = 'FD5C20|FD5C30|FD5C34|107BF54|12E3E2C'
MACROS = 'EM_SUB|EM_CAPTURE|EM_PHASE|DC_SUB|DC_PHASE|ML_PHASE|ML_WORLD|ML_SUB|ML_PHOTO'
OWN = ('menulive.inc', 'menu.inc', 'menucheat.inc', 'menurows.inc')  # verdict "menu": any number of readers
READERS = """
afterimage.inc AiTickC 1 asks MfStands: the trail is not thrown away
afterimage.inc AiDrawFrame 1 window the trail; its age is the tick's clock, which stands
afterimage.inc AiPostDraw 1 window the trail; its age is the tick's clock, which stands
bindguard.inc BgForceTick 2 pause tick
bodymask.inc BmMarkFrame 1 asks MfLive: the HUD byte is closed, the bars stay
collision.inc CoGameplay 1 pause tick
lantern_pass.inc LpaFrame 1 window v3.92 L6: the rooms and 4EF760 are both among the nine draw steps: one phase for the picture; nothing ages
lantern.inc LanFrame 1 window v3.91 LANT: the flame stands (no clock, place or wall test); only the row's own fade and reach act at once
lantern.inc LanNoShadow 1 window v3.95.1 VANISH: a log line in play only (1: a cutscene has none); in a pause she stands still, nothing new to say
dark_body.inc DrbPlace 1 window v3.93.1: a scene's figure is lit where its bones are; under the menu's living picture it reads play and takes the game's own place
dark.inc DrkEase 1 window v3.101.1 SCENE: phase 2 keeps what stands behind the menu (DsSceneNow): a scene at its limit, play as dark as chosen
dark.inc DrkFrame 1 window a log line only
dark_sky.inc DskWhy 1 window v3.91.3 SKY: whether the pause's photo lies there; nothing ages
dark_sky.inc DskFirst 1 window a log line only
dark.inc DrkGateNow 2 window v3.91 DARK: the rooms, dark as in play; a changed step shows at once (its half second runs on the real clock, nothing of the world ages)
deathpresence.inc DpTickC 1 asks MfStands (before its read): the last tick's fog stands
deathpresence.inc DpAvoidShape 1 pause hooks of enemy ticks: they do not run
deathpresence.inc DpBackOffC 1 pause hooks of enemy ticks: they do not run
deathpresence_draw.inc DpDrawFrame 1 window the fog (its clock asks: DpClock)
discard.inc - 2 pause tick; its own overlay is not up with the menu
discard.inc DcTick 4 pause tick; its own overlay is not up with the menu
dof.inc DofFrame 2 window depth of field: a changed setting shows at once
dof.inc DofMode 1 pause an Options page
drops.inc DropTickC 4 pause tick
edplay.inc EdyTickC 1 pause v3.111.0 EDITOR E5: tick: her place is given back once play runs
echo.inc EchoTickC 1 pause tick
echo.inc EchoDrawFrame 1 window the Echo double; its age is the tick's clock
echo.inc RfWarmFrame 1 window the effects made ready at a room's first frame; served long ago
eileenoutfit.inc eo_check 1 pause tick
eileenoutfit.inc eo_service 1 pause tick
enemies.inc EnmTickC 3 pause tick
extramenu.inc - 3 pause tick / the pause menu's own pages
extramenu.inc EmInBridge 1 pause tick / the pause menu's own pages
extramenu.inc EmSubBusy 1 pause tick / the pause menu's own pages
extramenu.inc em_qs_wait 1 pause tick / the pause menu's own pages
extramenu.inc EmBridgeOpen 4 pause tick / the pause menu's own pages
extramenu.inc EmPauseOk 3 pause tick / the pause menu's own pages
extramenu.inc EmToPause 3 pause tick / the pause menu's own pages
extramenu.inc EmBridgeBack 3 pause tick / the pause menu's own pages
extramenu.inc QlPauseStart 6 pause tick / the pause menu's own pages
extramenu.inc EmSilentLeave 1 pause tick / the pause menu's own pages
extramenu.inc ql_step 3 pause tick / the pause menu's own pages
extramenu.inc QlSoundTick 4 pause tick / the pause menu's own pages
extramenu.inc ch_run 1 pause tick / the pause menu's own pages
extramenu.inc la_do_restart 1 pause tick / the pause menu's own pages
extramenu.inc pm_reopen 1 pause tick / the pause menu's own pages
extramenu.inc pm_ret_check 2 pause tick / the pause menu's own pages
extramenu.inc pm_eo_lr 1 pause tick / the pause menu's own pages
extramenu.inc pm_cam_lr 1 pause tick / the pause menu's own pages
extramenu.inc EmTick 1 pause tick / the pause menu's own pages
fadein.inc FiFirst 1 window Fade In's draws (their clock asks: FiClockTick)
fadein.inc FiWaitNow 1 window Fade In's draws (their clock asks: FiClockTick)
fadein.inc FiDrawC 1 window Fade In's draws (their clock asks: FiClockTick)
fadein.inc FiDrawFrame 1 window Fade In's draws (their clock asks: FiClockTick)
fadein.inc FiTick 1 pause tick: the hold stands
fadein.inc FiPass2Draw 1 window Fade In's draws (their clock asks: FiClockTick)
fog.inc FogFloorStep 1 window v3.91 STAIRS: only a cut-scene matters to it (1), a pause reads as play; the fog's change to another floor runs on the real clock, nothing of the world ages
fog.inc FogFrame 3 window the distance fog: a changed setting shows at once; v3.102.0 SC302: the third read is Room 302's first-person rule, which holds what it decided while an overlay stands (phase 2) and reads as play (no fog there) in the living picture
graph.inc GraphDraw 1 pause the Options page at the frame's end
chpics.inc - 1 pause the Options page at the frame's end: the pictures beside the rows (v3.106.0)
chpwin.inc ChpwDraw 1 pause v3.106.0 CHP: the Options page at the frame's end, as the graph
hbody.inc HyShowHide 1 pause Room 302's player task: a tick
hudbelt.inc HbltPhotoFilter 1 pause v3.86 U5: only under a message or Discard Broken's box, which is not up with the menu
hud.inc HudFrameC 2 asks v3.98.0 JOIN: the photo's state only for the curse ring outside our menu (HudRingOpen: under it MfLive and the ring's own word decide); v3.87 M2B: window B with MfLive: the plus stays, its clock and its hits stand (MfStands); over the menu's photo (MfOpen) it is closed as in a pause
hud.inc HudSampleC 1 pause v3.87 M2B: the sample on the Options pages; photo state 1 only
hudbelt.inc HbltGateRead 2 asks v3.87 M2B: after window B: MfLive = play, so a standing subtitle keeps the vision's colours; the sub-mode is the true one
hudbars.inc HbFrameC 2 asks MfLive: the bars stay; HbClock asks MfStands
inventory.inc InvIdle 1 pause the item bar's tick
inventory_cave.inc InvPkCave 2 pause pickups: a tick
items.inc SparkleFrameC 1 window Item Shine: a periodic flash, no lifetime
items.inc SpMarkFrame 1 window Item Shine: a periodic flash, no lifetime
lensghost.inc LnCollect 1 window the lens' ghosts
loghealth.inc LhFrameEndC 1 asks MfPhase; the read left here is the pause menu's row (sub-mode 2)
menucheat_a.inc McaNotNow 1 pause v3.91 CHA: tick (McaQueue): Defeat All waits until the scene or the door is over
menucheat_a.inc McaQueue 1 pause v3.91 CHA: tick: Defeat All waits until the menu has gone
noclip.inc NcStep 1 pause tick
obscure.inc ObHides 1 window the ghosts' see-through draw
omni.inc OmGate 1 pause the input poll
omni.inc OmGateLog 1 pause the input poll
pacediag.inc FpcPlay 2 asks MfLive: a living frame is paced as play (it runs at the frame's end)
screenfx.inc FxAfterPost 1 pause v3.102.0 FLICK: notes the phase the picture ended with, after the windows are closed: 2 behind the living picture too, where the users' frame counts go on
pausepic.inc PicFrameEnd 1 pause frame end; photo state 1 only
perfhud.inc PerfDrawC 1 pause frame end; photo state 1 only
pickup.inc PkTick 1 pause tick
playas.inc PaTickC 1 pause v3.92 PASA: tick: a scene (1) gives the played being back
post.inc PeFrameEnd 3 window v3.88 G: the pause check's log line only: the living picture counts as live frames there (wanted)
post.inc PpSceneGate 4 window the look as in play; the 4th read is unit M1's edit 9 (the menu's own overlay, behind MfOpen)
lens.inc LensGate 1 asks v3.93 LENS: the lens lies on the living picture too; LensRun asks MfStands: its clock stands
post.inc PpLensFrame 1 asks MfStands: the room's lens seconds in the log
pvlive.inc PvvPauseTick 1 asks v3.87 M2B: frame end, the true phase; MfOpen: a frame kept for the pause the menu came from goes
pvlive.inc PvvBeginC 2 asks v3.87 M2B: only a capture or F7 frame, never a living one; MfOpen: the menu's own photo keeps nothing
pvlive.inc PvvEnd 1 window v3.87 M2B: which depth of field row the frame was drawn with; read by a kept frame only (g_pvv.frame), never a living one
preview.inc PvInNow 2 window only in a capture frame (photo state 1), which a living frame never is
preview.inc PvCollect 1 window only in a capture frame (photo state 1), which a living frame never is
preview.inc PvCyn 1 window only in a capture frame (photo state 1), which a living frame never is
preview.inc PvFrameEnd 2 pause frame end: the true words, "paused" stays 1
quicksave.inc QsGuardHard 3 pause tick
quicksave.inc QsMsgUp 1 pause tick
quicksave.inc QsTick 1 pause tick
quicksave.inc QsFrame 1 window reads play; F5 / F9 are refused while the menu is up (unit M1's edit 2); no load can be running
randomizer.inc RzOwnTick 1 pause tick
rateguard.inc FrgFrameEnd 1 pause frame end
ratephase.inc CrSnapC 1 pause ticks and frame end
ratephase.inc CrStreamStepC 1 pause ticks and frame end
ratephase.inc CrFrameEnd 1 pause ticks and frame end
regen.inc RgTickC 1 pause tick: no health comes back
screenfx.inc FxNoiseLateOk 2 window the filter and the grain: a changed setting shows at once
screenfx.inc FxCutOff 1 window the filter and the grain: a changed setting shows at once
screenfx.inc FxSceneGate 4 window the filter as in play; the 4th read is unit M1's edit 8 (the menu's own overlay, behind MfOpen)
screenfx.inc FxCaptureGate 2 window needs photo state 1: never in a living frame
screenfx.inc FxUnpauseNote 2 window the photo's own passes: photo state 2 / true phase; a living frame has neither
screenfx.inc FxSceneFrame 4 window the filter and the grain: a changed setting shows at once
screenfx.inc FxPauseTex 2 window the photo's own passes: photo state 2 / true phase; a living frame has neither
screenfx.inc FxBackdropFrame 1 window the photo's own passes: photo state 2 / true phase; a living frame has neither
screenfx.inc FxCaptureClean 1 window the filter and the grain: a changed setting shows at once
screenfx.inc FxPreviewKeyFrame 1 asks MfStands / MfOpen (v3.87 M2B: over the menu's photo too): F7 saves no file and plays no sound
screenfx.inc ThermalLive 1 window the visions' bodies (their clocks ask: TpClockTick, the death fades)
screenfx.inc ThermHeatLive 1 window the visions' bodies (their clocks ask: TpClockTick, the death fades)
screenfx.inc ThermCynC 2 window the visions' bodies (their clocks ask: TpClockTick, the death fades)
screenfx.inc GvPhase0 1 window the visions' bodies (their clocks ask: TpClockTick, the death fades)
screenfx.inc GvPeep 1 window the visions' bodies (their clocks ask: TpClockTick, the death fades)
sh4windowmod.c InterpGameplay 2 pause frame end: no in-between pictures while the menu is up
sh4windowmod.c Governor 1 pause tick (unit M1's edit 20: MfKeepRate)
sh4windowmod.c hkPhase2 1 pause the game's own write of phase 2
shadows.inc ShDrawHookB 1 window the pause page's capture: photo state 1 only
shadows.inc ShMode 1 pause Options pages / frame end
shadows.inc ShFrameEnd 2 pause Options pages / frame end
shadows_fade.inc ShfPicture 1 asks queued S1: MfStands: a change of light stands with the world
shadows_fade.inc ShfFrameEnd 1 pause queued S1: frame end: the change's clock stands
shadows_fade.inc ShfShadeOn 1 pause v3.99.0 SHADOW: a floor marked as shade: a pause keeps the phase before it, so the shadow there stays as it was
spiritkey.inc SkNotLive 4 window the key's flash and drain see sub-mode 1: nothing runs, nothing is drawn over
spiritkey.inc SkForceWhy 1 window the key's flash and drain see sub-mode 1: nothing runs, nothing is drawn over
teleport.inc GtPreDraw 1 window Ghost Teleport's fade: the tick ended it at the first paused tick, as in every pause
teleport.inc GtTickC 3 pause tick
true60_final.inc T60StairsFrameEnd 1 pause frame end
veil_draw.inc VePlayOrPause 1 window the lens veil (its clock asks: VeTick)
veil_draw.inc VeEntStep 1 window the lens veil (its clock asks: VeTick)
wallboss.inc WbTickC 1 pause tick
"""

ADDR = re.compile(r'0x0*(?:%s)\b|\b0(?:%s)h\b' % (WORDS, WORDS), re.I)
NAME = re.compile(r'\b(?:%s)\b' % MACROS)
HEAD = re.compile(r'\b(?!__declspec\b|naked\b|defined\b)([A-Za-z_]\w*)\s*\(')


def code_lines(text):
    """the lines without comments and with empty string literals"""
    out, block = [], False
    for l in text.replace('\r', '').split('\n'):
        r, i, q = '', 0, None
        while i < len(l):
            c = l[i]
            if block:
                if l.startswith('*/', i):
                    block = False
                    i += 1
            elif q:
                if c == '\\':
                    i += 1
                elif c == q:
                    q = None
                    r += c
            elif l.startswith('//', i):
                break
            elif l.startswith('/*', i):
                block = True
                i += 1
            else:
                if c in '"\'':
                    q = c
                r += c
            i += 1
        out.append(r)
    return out


def readers(src):
    found = {}
    for f in sorted(os.listdir(src)):
        if not f.endswith(('.inc', '.c', '.h')):
            continue
        fn = '-'
        for n, l in enumerate(code_lines(open(os.path.join(src, f), encoding='latin-1', newline='').read()), 1):
            if l and (l[0].isalpha() or l[0] == '_'):
                m = HEAD.search(l)
                fn = m.group(1) if m and ';' not in l[:m.start()] and '=' not in l[:m.start()] else '-'
            define = l.lstrip().startswith('#')
            k = len(ADDR.findall(l)) + (0 if define else len(NAME.findall(l)))
            if k:
                key = (f, '-' if define else fn)
                found.setdefault(key, [0, []])
                found[key][0] += k
                found[key][1].append(n)
    return found


def main():
    args = [a for a in sys.argv[1:] if not a.startswith('--')]
    src = args[0] if args else os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), 'src')
    known = {}
    for l in READERS.strip().split('\n'):
        f, fn, n, verdict = l.split(None, 4)[:4]
        assert verdict in ('window', 'pause', 'asks') and (f, fn) not in known, l
        known[f, fn] = int(n)
    found = readers(src)
    if '--list' in sys.argv:
        for (f, fn), (n, at) in found.items():
            print(f, fn, n, 'lines', ' '.join(map(str, at)))
        return 0
    bad = 0
    for (f, fn), (n, at) in found.items():
        if f in OWN:
            continue
        have = known.get((f, fn))
        if have != n:
            bad += 1
            print('FAIL  %s %s (lines %s): %s' % (f, fn, ' '.join(map(str, at)), 'a reader without a verdict' if have is None else
                                               '%d reads, the list says %d: check its verdict again' % (have and n, have)))
    for f, fn in known:
        if (f, fn) not in found:
            bad += 1
            print('FAIL  %s %s: listed, but it reads none of the words any more: take the line out' % (f, fn))
    print('mf_readers_check: %d places, %d reads, %d without a verdict' % (len(found), sum(v[0] for v in found.values()), bad))
    return 1 if bad else 0


if __name__ == '__main__':
    sys.exit(main())
