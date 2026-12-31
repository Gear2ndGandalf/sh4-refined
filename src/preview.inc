// ================================================================ v3.56 PV356: the Effects page's preview (the game side)
// staging/v356_feedback/w6_preview/PLAN.md; the pure rules, the key shader and the title scene: preview_sim.h
// (test\preview_sim_test.c). Included after shadows.inc / dof.inc (its render-target type ShRt, the pause picture on the
// GPU ShPauseTex, the device-reset hook that also releases ours).
//
// 1. USER_FEEDBACK_v355 issue 2 ("Effects previews fail to show the heat in Thermal and the effects in Spirit Vision"):
//    the page shows the pause's clean picture; Thermal's hot bodies and Spirit Vision's ghost glow / soul fires are drawn
//    per body in the live scene, so a picture has none of them. Now, in the capture frame of every pause ([0x12E3E2C] == 1,
//    the frame whose copy becomes the pause picture):
//    - 0x52AEB5 / 0x4EE376 (ThermDrawC / ThermCynC): the bodies and the ghosts / souls are collected whatever the filter
//      (PvCollect; a live Thermal or Spirit Vision collects its own; ordinary frames cost one memory read);
//    - 0x4EFBFD (FxSceneFrame, right after FxCaptureClean kept the clean picture on the GPU): each look's own parts are
//      drawn once over a black frame (the heat redraw ThRedraw + the footprints; Spirit Vision's ghost glow, auras,
//      portals, veins and soul fires) and copied (CopyRects, no read back) to a target of ours; the clean picture is then
//      drawn back, so the frame, its pause copy and everything after are as before. One capture per pause, on the GPU.
//    - the page (0x526A53, FxBackdropFilter after FxPass(0)) and a pause frame whose filter changed in Options
//      (FxBackdropFrame after FxPass(3)) lay the layer of the filter over the filtered picture: Thermal through the luma
//      key (dst x (1 - sat(8 L)), then + the layer), Spirit Vision added. Only for this pause's own picture (its seq).
// 2. Improvement 19 ("an efficient stock preview during title menu"): with no paused scene the page draws SH4 Refined's
//    own room, a figure and a ghost (PvSceneDraw: vertex-coloured triangles, five draws, the lists built once per size),
//    instead of PreviewImage (the F7 picture, which may hold nobody). After the filter: Thermal the figure's heat and her
//    footprints (the ghost is cold: not drawn), Spirit Vision the ghost's glow through the cabinet and the figure's soul
//    fire (spiritfire_sim.h's fire, its own state, stepped only while the page is open). [ScreenEffects] PreviewScene=
//    Picture keeps PreviewImage first (as v3.55).
// Not in the previews: Death Presence, Echo and After Shock's own looks (Powers), the heat of bodies that were hidden in
// the pause frame by another effect; the title scene shows no hauntings / portals (the pause's layer does).
//
// v3.58 PV358 (staging/v358_feedback/w2_preview/PLAN.md; USER_FEEDBACK_v357, Effects Preview, Improvements, Issues):
// 1. [ScreenEffects] Preview Off / Stock / Live (default Live), a row on Effects: Off no backdrop on the Effects pages (the
//    game's own menu background; the Shadows page's split preview off too); Stock the stock picture (the file
//    SH4Refined_preview_stock.dds in the game folder: the user's F7 picture, placed by the installer, never inside the dll,
//    never written by F7) on the title menu and in a pause; Live the stock picture on the title menu, a pause's own scene
//    with its layers (v3.56). Without the file: preview.dds (Live), then SH4 Refined's own scene (one log line). v3.56's
//    hidden PreviewScene is read once and migrated to Preview=Live (the old key removed, logged). The pause's layers are
//    still kept under every value (a filter changed in Options during a pause lays them over the pause menu's picture).
// 2. [ScreenEffects] FilterStrength Low / Medium / High / Ultra (default High = v3.16 - v3.57's look, byte for byte), a row
//    on Effects (grey with Filter None): Low / Medium lay the plain frame (copied before the filter) back at 65 / 35 %;
//    Ultra scales each look's amounts x 1.35 (preview_sim.h PvFsLook); Thermal's bodies and Spirit Vision's ghosts / fires
//    stay full. v3.15's unread FilterStrength value (no marker FilterStrengthV) reads as High once.
// 3. The heat layer's bodies write their depth again (v3.56 drew them with no depth write: a body the close-camera fade
//    left without depth of its own showed its inside faces; the live Thermal has written it since v3.24).
//
// v3.59 PV359 (staging/v359_feedback/w1_preview/PLAN.md; USER_FEEDBACK_v358 QA 3 and QA 11):
// 1. F7 keeps the look layers with its picture. A press arms the next frame (its bodies and souls are collected at
//    0x52AEB5 / 0x4EE376 as in a pause's capture frame); there, at 0x4EFBFD, the clean picture is saved as before, then the
//    capture frame's own draws (PvLayersRun: each layer over black, copied, the clean frame drawn back from a GPU copy) make
//    the heat and spirit layers, which are read back, shrunk as the picture and written beside it: <picture>.heat /
//    <picture>.spirit (pvlayer_sim.h: runs of black + literal pixels, CRC, the picture's stamp from its DDS header). A
//    picture with no hot body / no soul leaves that layer out (an older file of that name is removed).
// 2. The Effects page lays the picture's own layer over a picture backdrop (the stock picture: Stock, and the title menu
//    under Live; PreviewImage) under Thermal / Spirit Vision, as it lays a pause's: loaded when asked (one layer, the
//    filter's: at most 1920 x 1080 x 4 bytes, MANAGED), released when the page closes; a file that does not fit the
//    picture (size, stamp, CRC, runs) is not used (one line). The user's stock picture of 2026-11-26 has no stamp: no layer.
// 3. The Shadows page shows a still picture alone whenever its backdrop is one (PvShStillBack: Stock anywhere; Live at the
//    title menu or in a pause whose frame drew no shadow; as the Effects page picks it): the user's screenshot showed the
//    figure's split shadow drawn over the stock picture's Eileen. The split only over a live paused game's own shadow (Live).
//
// v3.60 PV360 (staging/v360_feedback/w1_preview/PLAN.md; USER_FEEDBACK_v359 QA 2: "The F7 option is broken and does not
// seem to replace our stock image": F7 wrote preview.dds, Preview Stock shows only the shipped file). F7 = "make this my
// picture" (pure rules: pvmine_sim.h, test\preview_sim_test.c):
// 1. F7's shot (v3.59's: the picture + its stamped layers) goes to SH4Refined_preview_mine_new.dds / .heat / .spirit; when
//    the key is let go it is put in place as the user's set SH4Refined_preview_mine.* (picture first, then the layers; a
//    stamp they do not share is refused, so a half set never shows another shot's layer); held 2 s the user's set goes
//    aside to SH4Refined_preview_mine_old.* and the shot is dropped (back to the shipped picture). Notices: QsSay.
// 2. "The stock picture" (g_pvStockPath: Preview Stock, Live's title menu, the Shadows page) is the user's set while it is
//    usable (PvStockPick, checked at the start, every page opening, F7), else the shipped SH4Refined_preview_stock.dds,
//    which the game never writes. Its layers as PV359's (PvLayGet over g_pvStockPath).
// 3. Once (the marker [ScreenEffects] PreviewMineV=360): v3.59's F7 set in PreviewImage (a stamped picture with a fitting
//    layer file) is copied to the user's set (PvMineMigrate). The first-pause capture still writes PreviewImage only,
//    never one of the preview's own files (PvWriteRefused).
// 4. Effects > Preview's line says which picture Stock shows (yours / the shipped one / none; Live: yours).
//
// v3.61 PV361 (staging/v361_feedback/w1_preview/PLAN.md; USER_FEEDBACK_v360 QA 4, issues 6 and 7):
// 1. Issue 6 ("Ghost in our preview is not invisible in Thermal Vision"): a picture holds its ghosts' own pixels, and
//    Thermal's palette drew them as a cold figure (play's Thermal skips a ghost's draw: the wall behind it shows). Now a
//    cold layer (pvcold_sim.h) replaces those pixels with the background around them, drawn over the backdrop BEFORE the
//    filter (PvColdOver, from screenfx.inc FxBackdropC / FxBackdropFrame) whenever the filter is Thermal:
//    - F7 and a pause's capture copy the ghosts alone (Spirit Vision's ghost redraw over black, before the auras, veins and
//      fires) into g_pvGhost; F7 writes <picture>.cold beside its picture (the stamp of its set, as .heat / .spirit);
//    - a pause: the first Thermal frame of its page reads the picture and the ghosts back once and fills them in
//      (PvColdPause, a MANAGED texture of the shrunk picture's size, kept for that pause);
//    - your picture without a .cold uses the shipped set's file of the same shot (the stamp decides: the 17:33 set the
//      shipped picture now is).
// 2. Issue 7 ("Shadows are not showing up in our preview"): the picture is taken at 0x4EFBFD, after the game's shadow
//    composite (0x55F660 runs in the 3D phase before 0x4EFBC0), so shadows are in it whenever the game draws them. The
//    user's 17:33 shot was taken with the game's Shadows Off (the 1714 log: "Shadows Off" from 17:14:58, the shot at
//    17:33:20, "Shadows On" at 17:34:54; no composite in that room). F7 now says so: a log line per shot and the notice
//    "Preview picture saved (Shadows Off)" (pvcold_sim.h PvShotShadows).
// 3. QA 4: the user's 17:33 set is the shipped picture (the package; no code).
//
// v3.62 PV362 (staging/v362_feedback/w4_preview/PLAN.md; USER_FEEDBACK_v361 QA 14 / Issue 1, QA 16):
// 1. A still picture (the stock picture, yours, PreviewImage) gets its bodies' shadows drawn from its heat layer on the
//    Effects pages and the Shadows page, before the filter, at Effects > Shadows' Edge and Darkness (PvShadowOver; the
//    pure rules pvshadow_sim.h). None with the game's Shadows Off, and none over a picture that holds the game's own:
//    F7 / the first-pause capture record that in the picture's DDS header ("PVSH", PvShadowTag).
// 2. QA 16: Depth of Field = Cut-scenes blurs no gameplay picture on the Effects pages (dof.inc DofFxPreview,
//    pvshadow_sim.h PvDofPrevOn); v3.64 DP364: nor on Effects > Depth of Field (QA 12; hidden DofCutDemo=1: v3.62's demo).
#include "preview_sim.h"
#include "pvshadow_sim.h"  // v3.62 PV362 (also included by dof.inc: guarded)
#include "pvship_sim.h"  // v3.69.1 PS3691: where the shipped stock picture is read from (PvShipPathPick)
#include "pvlens_sim.h"  // v3.82 FX: the lens preview on the picture's victim (her .cold box, the aspect-fill map, the veil)

static int g_pvOn = 1;              // [ScreenEffects] PreviewLayers
// (v3.58 PV358: g_pvSceneOn is gone: [ScreenEffects] PreviewScene is migrated to Preview, PvInstallModes)
static int g_pvMode = PVM_DEFAULT;  // v3.58 PV358: [ScreenEffects] Preview (PVM_*)
static volatile LONG g_pvFs = PVS_DEFAULT;  // v3.58 PV358: [ScreenEffects] FilterStrength (PVS_*)
static int g_pvFsMarked;            // v3.58 PV358: the marker FilterStrengthV=358 is on disk (read at the start or written since)
static LONG g_snapPvMode = PVM_DEFAULT, g_snapPvFs = PVS_DEFAULT;  // v3.58 PV358: as Options opened
static int g_pvRows, g_pvRow0 = -1;  // v3.58 PV358: the two rows are on the Screen Effects origin page (from row g_pvRow0)
static char g_pvStockPath[MAX_PATH];  // v3.58 PV358: <game folder>\SH4Refined_preview_stock.dds
static void *g_pvStockTex, *g_pvStockDev;
static UINT g_pvStockW, g_pvStockH;
static int g_pvStockFailed;         // v3.58 PV358: no texture on this device (checked again at the next page opening)
static int g_pvStockHave = -1;      // v3.58 PV358: the file is there (-1 not checked yet)
static int g_pvStockLogged;         // v3.58 PV358: its missing / unreadable line written (once a state)
static ShRt g_pvFsRt;               // v3.58 PV358: Filter Strength's plain copy (Low / Medium; the back buffer's size and format)
static LONG g_pvFsArmed = -1;       // v3.58 PV358: the frame whose plain copy PvFsMix may lay back (once)
static int g_pvFsFails;             // v3.58 PV358: faults / failed copies (3: Low / Medium draw as High for the session)
static volatile LONG g_pvFsQ;
static int g_pvFsFloorOn = 1;       // v3.60 FQ360: [ScreenEffects] FilterStrengthFloor (hidden; 0 = v3.59: Low / Medium everywhere)
typedef char PvFqOrder[PVS_LOW == FQS_LOW && PVS_MEDIUM == FQS_MEDIUM && PVS_HIGH == FQS_HIGH && PVS_ULTRA == FQS_ULTRA &&
                       PVS_N == FQS_N ? 1 : -1];  // v3.60 FQ360: fq_sim.h's strengths are preview_sim.h's
// v3.60 FQ360 (USER_FEEDBACK_v359 issue 3: "Prevent Night Vision, Night Vision Mono, Thermal Vision, and Spirit Vision from
// using Low/Medium parameters. They should always be High or Ultra."): the strength in use under filter f (fq_sim.h
// FqFsFloor): never below High under the four special filters; the stored value stays as set (the other filters use it).
// Every draw reads it (the filter pass, its plain copy and mix, Ultra's look and constants, the bars' looks), so the
// game, the Effects page's preview and the pause capture share the floor.
static int PvFsSpecial(int f) { return f == FXF_NV || f == FXF_NVMONO || f == FXF_THERMAL || f == FXF_GHOST || f == FXF_IRFILM; }  // v3.81 E1: + Infrared Vision
// v3.83 FL (E1): the six special filters (PvFsSpecial's five plus Memo Sketch) are locked to Ultra (fq_sim.h FqFsLock): every
// reader below (the filter pass, the plain copy and mix, Ultra's looks and constants, Memo Sketch's Ultra, the bars' looks,
// the Effects page's previews) gets Ultra under them; the stored value is never written. PvFsSpecial stays the five (it also
// drives the preview fade's pop, screenfx.inc: Memo Sketch keeps its fade).
static int PvFsLocked(int f) { return PvFsSpecial(f) || f == FXF_SKETCH; }
// v3.86 PV: the filter the Options page's preview draws (pvenv_sim.h: the Environment pages show the picture plain, a special
// filter only on a row that changes its picture). Only the page asks this: play, the pause and g_fx[FX_FILTER] are untouched.
#include "pvenv_sim.h"
static BYTE g_olSrc[LP_MAX][OL_ROWS];  // (layout.inc's table, included later: the same object)
static int PvPageLp(void) { return PvEnvLp(g_lpage, g_pending, OlFxPage(g_pending)); }  // the page coming in (when it shows a preview), else the page shown
static int PvPageEnv(void) { return PvEnvPage(PvPageLp()); }
static int PvEnvCol(int f)
{
    return f == FXF_NV || f == FXF_NVMONO ? PVEF_NV : f == FXF_IRFILM ? PVEF_IR : f == FXF_THERMAL ? PVEF_THERMAL :
           f == FXF_GHOST ? PVEF_SPIRIT : PVEF_NONE;
}
static int PvPageFilter(void)
{
    const int f = (int)g_fx[FX_FILTER], lp = PvPageLp();
    int row, op, orow, arg = 0, kind;
    if (f <= 0 || f >= FX_FILTERS) return 0;
    if (!PvEnvPage(lp)) return f;
    row = lp != g_lpage ? 0 : ActiveCursor();  // (a page sliding in: its first row, the fog's on both)
    if ((unsigned)row >= OL_ROWS) return 0;
    kind = OlRowAt(lp, row, &op, &orow, &arg);
    return PvEnvShows(PvEnvRowOf(kind == OLK_VALUE ? g_olSrc[lp][row] : OLS_NONE, kind == OLK_FOLDER ? arg : -1), PvEnvCol(f), FogRowGet(0),
                      FogRowGet(0) != FTY_CUSTOM || FxrFogStyle() == FXR_STYLE_COMPLEX, FxrDark()) ? f : 0;  // v3.89 FB: a kind of fog has banks under Spirit Vision too
}
// the picture of a page just left fades out (screenfx.inc FxBackdropC): the filter it was shown with (0: none, or left plain)
static void PvFogFree(void);  // pvfog.inc
static int PvvPick(void *dev);  // v3.86 PV2: pvlive.inc: Live shows the pause's frame kept before its fog and blur ...
static void *PvvPicTex(UINT *pw, UINT *ph);  // ... this one
static void PvvTie(void);
static void PvvFree(void);
static void PvvPauseTick(int paused);
static void PvvLost(void);
static void PvvTagClear(void);
static int PvvFresh(void);
static int PvvOwnBits(void);
static int PvvCodesNow(void *dev, UINT *w, UINT *h);
static const char *PvvName(void);
static int PvvF7(void *dev, const char *path, const char *shown, UINT ow, UINT oh, DWORD stamp, char *note, size_t cap);
static void PvvTagWrite(unsigned char *hdr, int bits);
static int g_pvPageFWas;
static void PvPageSeen(void) { g_pvPageFWas = PvPageFilter(); }
static int PvLeaveFilter(void) { return g_pvPageFWas; }
static int PvFsFor(int f) { return FqFsLock((int)g_pvFs, PvFsLocked(f), g_pvFsFloorOn); }
static int PvFsNow(void) { return PvFsFor((int)g_fx[FX_FILTER]); }
// v3.80 E3: Memo Sketch reads the plain copy at every strength (its wash: MsPass's t1); every other filter: Low / Medium only
static int PvFsSketchCopy(int f) { return f == FXF_SKETCH || f == FXF_RUST; }  // v3.81 E4: + Rust (RuPass's t2)
// v3.62 SK362: spiritkey.inc: the Spirit Vision key's drain lays this plain copy back over Spirit Vision after its switch
static int SkWantsCopy(int f);     // PvFsGrab: the copy is wanted this frame
static float SkMixAlpha(float a);  // PvFsMix: the larger of Filter Strength's mix and the drain's
static int SkKeepCopy(void);       // PvFrameEnd: the copy is kept through the key's flash in
static int g_pvOffNoted = -1;       // v3.58 PV358: the page whose Preview Off line was written this opening
static int g_pvFails;               // capture faults / failed restores (PV_FAILS_OFF: the layers off for the session)
static volatile LONG g_pvCapDraws;  // v3.56 MERGE: captures that drew this session (PvCapNew: the budget / rate guard skip them)
// v3.56 MERGE (PV356 x PW356 / FR356): 1 when a capture drew since the caller's last look (its own counter, updated)
static int PvCapNew(LONG *seen)
{
    const LONG n = g_pvCapDraws;
    const int moved = n != *seen;
    *seen = n;
    return moved;
}
static int g_pvSceneFails;          // title-scene faults (1: the scene off for the session)
// g_pvColl (its own GvCollect logs nothing): screenfx.inc  // v3.58 PV358: g_pvNoZw gone (the heat layer writes depth)
static void *g_pvDev;
static ShRt g_pvHeat, g_pvSpirit;   // the layers (render targets: the back buffer's size and format)
static LONG g_pvSeq = -1;           // the pause picture (g_fxPausePicSeq) the layers belong to
static int g_pvHave;                // PVL_* drawn into them
static int g_pvBodies, g_pvPrints, g_pvGhosts, g_pvFires, g_pvAuras;  // what they hold (the page's log line)
static unsigned g_pvVram;
static DWORD g_pvPsKey;             // the key shader (0 = not made); g_pvPsKeyFailed: not again on this device
static int g_pvPsKeyFailed;
static int g_pvWasPaused, g_pvKeptLogged, g_pvPageWas, g_pvNoteKey = -1;
static int g_pvBack = -1;           // PVB_* FxBackdropC drew in g_pvBackFrame
static LONG g_pvBackFrame = -1;
static volatile LONG g_pvQCap, g_pvQWhy, g_pvQFail, g_pvQPage;  // log quotas
static int g_pvWhyLast = -1;
static PvScene g_pvScene;           // the title scene (PvSceneBuild once per size / 2D scale)
static SfWorld g_pvSfW;             // its soul fire (its own state: play's fires are not touched)
static SfSpr g_pvSfSpr[SF_SPR_MAX];
static PvTV g_pvFireV[PV_FIRE_MAX];
static SpVtx g_pvVb[PV_ROOM_MAX > PV_FIRE_MAX ? PV_ROOM_MAX : PV_FIRE_MAX];
static LONG g_pvFireFrame = -10;
#define PV_WARM_STEPS 20            // Spirit Vision's auras stepped 2 s (0.1 s steps) at a capture when it is not live
// v3.59 PV359: F7's layers and the picture layers
static volatile LONG g_pvF7Frame = -10;  // the frame an F7 press armed (its bodies are collected in it); -10 none
static int g_pvF7Armed, g_pvF7Why = PVW_OK;  // a press is waiting for that frame; why the last press could not arm (PVW_*)
static DWORD g_pvStamp;             // the stamp of the picture FxPrevWrite wrote last (its layers carry it)
static ShRt g_pvF7Clean;            // F7's clean frame on the GPU (drawn back after the layers; released at once)
static volatile LONG g_pvQF7, g_pvQLay, g_pvQSh;
typedef struct { void *tex, *dev; int pic, kind, tried; UINT w, h; PvlBox box; } PvLayTex;  // pic 0 the stock picture, 1 PreviewImage  // v3.82 FX: + box (the cold layer's lit box)
static PvLayTex g_pvLay;            // the one picture layer loaded (the page's filter's), released when the page closes
static int g_pvLayLast[2][PVLK_N];  // the last result logged (PVLR_* + 1) per picture and kind  // v3.61 PV361: PVLK_N (+ cold)
static int g_pvLayOff;              // a picture layer's draw faulted: off for the session
static LONG g_pvShDrew = -1, g_pvShSeen = -10;  // the Shadows page: the frame it drew the still picture alone; its last frame
static int g_pvShWhat = -1;
// v3.60 PV360: the user's own set (F7) and which picture "the stock picture" is (g_pvStockPath names it)
static char g_pvShipPath[MAX_PATH];     // <game folder>\SH4Refined_preview_stock.dds (the shipped one; never written)
static char g_pvMinePath[MAX_PATH];     // <game folder>\SH4Refined_preview_mine.dds (the user's set)
static char g_pvMineNewPath[MAX_PATH];  // <game folder>\SH4Refined_preview_mine_new.dds (F7's shot until the key is let go)
static char g_pvMineOldPath[MAX_PATH];  // <game folder>\SH4Refined_preview_mine_old.dds (the set a hold moved aside)
static int g_pvStockKind = -1;          // PVK_* g_pvStockPath is (-1 not chosen yet)
static int g_pvMineBad;                 // the user's picture could not be made a texture this session (the shipped one)
static int g_pvMineLast = -1;           // PVMH_* of the user's picture last seen (a change: one line)
static PvKeySt g_pvKey;                 // F7 held: let go = the shot in place, 2 s = the shipped picture
static int g_pvPend;                    // F7's shot waits in SH4Refined_preview_mine_new.*
static UINT g_pvPendW, g_pvPendH;
static volatile LONG g_pvQMine;
static int g_pvModeKey = -1;            // the PreviewKey number the Preview row's lines hold (-1 not made)
// v3.61 PV361: the cold layer (Thermal without the picture's ghosts) and F7's shadow state
static ShRt g_pvGhost;                  // the ghosts alone over black (a capture / F7 frame with ghosts; kept as the layers)
static PvLayTex g_pvColdLay;            // the picture's .cold file (its own slot: Thermal needs it with the heat layer)
static void *g_pvColdTex, *g_pvColdDev; // a pause's ghosts filled in (MANAGED A8R8G8B8, g_pvColdW x g_pvColdH)
static UINT g_pvColdW, g_pvColdH;
static LONG g_pvColdSeq = -1;           // the pause picture (g_fxPausePicSeq) it was made for, or tried for
static int g_pvColdOff;                 // a cold draw / build faulted: off for the session
static LONG g_pvColdDrew = -1;          // the frame PvColdOver drew in; g_pvColdWhat what (PVCL_*), for the page's line
static int g_pvColdWhat;
static int g_pvPendOwn;                 // v3.86 PV2: ... and its own fog (1) / depth of field (2)
static int g_pvPendShadow = PVSS_UNKNOWN;  // F7's frame and the real-time shadows (PVSS_*), for the let-go's notice
static char g_pvColdName[64];           // the cold file the page's slot loaded (yours, or the shipped set's of the same shot)
static volatile LONG g_pvQCold;
// v3.82 FX: the Otherworld Lens preview over a still picture (pvlens_sim.h; NOTES_FX C): the victim's veil on the page and
// the lens centre on her (her .cold box through the aspect-fill, mapped again only when the screen size changes)
static PvVeilSt g_pvVeil;                // reset at each page opening (PvFrameEnd): she starts unseen
static float g_pvVeilDrawn = 1.0f;       // this frame's drawn vis for Spirit Vision's glow box (1 = no veil)
static LONG g_pvVeilFrame = -1;          // the frame g_pvVeilDrawn / the box below are for
static PvlBox g_pvVeilBox;               // the cold box the glow box uses this frame (ok 0: none)
static int g_pvVeilBoxPic = -1;          // the picture (pic 0 / 1) that box belongs to
static struct { float sw, sh, u, v; int ok, x0, y0, x1, y1, pw, ph; } g_pvLnMap;  // the mapped centre and the key it was made for
static volatile LONG g_pvQLens;
static volatile int g_veFail;            // veil_draw.inc's (a tentative definition, the same object): the veil failed this session
static void PvColdRelease(void);
static void PvStockChoose(int force, const char *why);
static int PvWriteRefused(const char *path, int f7);
static void PvMineMigrate(void);
static void PvMineLeftovers(void);
static void PvShadowOver(int back);     // v3.62 PV362: a still picture's drawn shadows (PvShStillBack: the Shadows page)
static ShRt g_pvSdMask;                 // v3.62 PV362: their mask target (DEFAULT pool: released with the preview's others)
static int g_pvSdPageWas;               // v3.62 PV362: a page that shows them was open last frame
static void PvSdFree(void);

// ---------------------------------------------------------------- settings (ScreenFxInstall)
// v3.58 PV358: a key as it is in the file (1 = there; "" and 0 when missing or the ini cannot be written: g_iniFallback)
static int PvIniRaw(const char *key, char *out, DWORD n)
{
    out[0] = 0;
    if (g_iniFallback) return 0;
    GetPrivateProfileStringA("ScreenEffects", key, "\x01", out, n, g_iniPath);
    if (!strcmp(out, "\x01")) {
        out[0] = 0;
        return 0;
    }
    return 1;
}
static int PvIniWrite(const char *key, const char *value)  // 1 = written (NULL removes the key)
{
    return !g_iniFallback && WritePrivateProfileStringA("ScreenEffects", key, value, g_iniPath) != 0;
}
// (v3.60 PV360: v3.58's PvStockCheck is PvStockChoose: which picture the stock one is, and whether it is there)
// v3.58 PV358: [ScreenEffects] Preview (v3.56's PreviewScene migrated once) and FilterStrength (v3.15's value: High once)
static void PvInstallModes(void)
{
    char p[32], s[32], v[32], m[16];
    const int hp = PvIniRaw("Preview", p, sizeof p), hs = PvIniRaw("PreviewScene", s, sizeof s);
    int mode, fs, how, w;
    if (g_iniFallback) {  // (the ini cannot be written: its values as read at the start, nothing migrated)
        int known;
        IniStr("ScreenEffects", "Preview", p, sizeof p);
        g_pvMode = PvParseMode(p, &known);
        InterlockedExchange(&g_pvFs, PVS_DEFAULT);
        Log("screen effects: SH4Refined.ini cannot be written: Preview %s, Filter Strength High for this start", kPvModeName[g_pvMode]);
        return;
    }
    how = PvModeIni(hp ? p : NULL, hs ? s : NULL, &mode);
    g_pvMode = mode;
    switch (how) {
    case PVI_MISSING:
        if (PvIniWrite("Preview", kPvModeName[mode])) Log("settings: [ScreenEffects] Preview was missing, added as \"%s\"", kPvModeName[mode]);
        break;
    case PVI_BAD:
        w = PvIniWrite("Preview", kPvModeName[mode]);
        Log("screen effects: [ScreenEffects] Preview=%s is not a value (Off, Stock, Live): %s (%s)", p, kPvModeName[mode],
            w ? "written" : "NOT written");
        break;
    case PVI_MIGRATE:  // v3.56's hidden key alone: Scene and Picture both mean Live now (a pause: its scene; else the picture)
        w = PvIniWrite("Preview", kPvModeName[mode]);
        if (w) PvIniWrite("PreviewScene", NULL);
        Log("screen effects: [ScreenEffects] PreviewScene=%s (v3.56, hidden) is now Preview=%s (v3.58: the Effects row Preview; %s)", s,
            kPvModeName[mode], w ? "written, the old key removed" : "NOT written: the old key is read again at the next start");
        break;
    case PVI_STALE:
        PvIniWrite("PreviewScene", NULL);
        Log("screen effects: [ScreenEffects] PreviewScene=%s (v3.56) is not read any more: Preview=%s decides (the old key removed)", s,
            kPvModeName[mode]);
        break;
    }
    PvIniRaw("FilterStrength", v, sizeof v);
    g_pvFsMarked = PvIniRaw("FilterStrengthV", m, sizeof m) && !strcmp(m, PV_FS_MARK);
    how = PvFsIni(v[0] ? v : NULL, g_pvFsMarked ? m : NULL, &fs);
    InterlockedExchange(&g_pvFs, fs);
    g_pvFsFloorOn = GetPrivateProfileIntA("ScreenEffects", "FilterStrengthFloor", 1, g_iniPath) != 0;  // v3.60 FQ360 (hidden)
    Log("screen effects: the special filters' lock %s (Filter Strength %s)", !g_pvFsFloorOn ?
        "off: the stored value for every filter ([ScreenEffects] FilterStrengthFloor=0, v3.59)" :
        "on: Night Vision, Night Mono, Thermal Vision, Spirit Vision, Infrared Vision and Memo Sketch always use Ultra; the other filters keep the value",
        kPvFsName[fs]);  // v3.60 FQ360; v3.83 FL (E1): Ultra, six filters
    if (how == PVF_MISSING || how == PVF_LEGACY || how == PVF_BAD) {  // High, then the marker (never the marker over a v3.15 value)
        const int wv = PvIniWrite("FilterStrength", kPvFsName[fs]);
        const int wm = wv && (g_pvFsMarked || PvIniWrite("FilterStrengthV", PV_FS_MARK));
        if (wm) g_pvFsMarked = 1;
        if (how == PVF_MISSING)
            Log("settings: [ScreenEffects] FilterStrength was missing, added as \"%s\"%s", kPvFsName[fs], wm ? "" : " (NOT written)");
        else if (how == PVF_BAD)
            Log("screen effects: [ScreenEffects] FilterStrength=%s is not a value (Low, Medium, High, Ultra): %s (%s)", v, kPvFsName[fs],
                wm ? "written" : "NOT written");
        else if (!_stricmp(v, kPvFsName[PVS_HIGH]))  // (High without the marker: a fresh ini's default, or a v3.15 High: the same look)
            LogV("screen effects: [ScreenEffects] FilterStrength=High: the marker FilterStrengthV=%s %s", PV_FS_MARK, wm ? "added" : "NOT written");
        else
            Log("screen effects: [ScreenEffects] FilterStrength=%s is v3.15's (unread since v3.16): now %s, the strength of v3.16 - v3.57 "
                "(%s)", v, kPvFsName[fs], wm ? "written with the marker FilterStrengthV=" PV_FS_MARK : "NOT written: read as High again at the next start");
    }
}
// v3.59 PV359: which layer files lie beside a picture (the start line; the files are checked when the page asks for them)
static const char *PvLayFiles(const char *pic)
{
    char p[MAX_PATH];
    const int h = PvlPath(pic, PVLK_HEAT, p, sizeof p) && GetFileAttributesA(p) != INVALID_FILE_ATTRIBUTES;
    const int s = PvlPath(pic, PVLK_SPIRIT, p, sizeof p) && GetFileAttributesA(p) != INVALID_FILE_ATTRIBUTES;
    return h && s ? " (with its heat and spirit layer files)" : h ? " (with its heat layer file)" : s ? " (with its spirit layer file)" :
           " (no layer files)";
}
// v3.60 PV360: <game folder>\file ("" when it does not fit)
static void PvGamePath(char *out, size_t n, const char *file)
{
    if (_snprintf_s(out, n, _TRUNCATE, "%s%s%s", g_dir, g_dir[0] && g_dir[strlen(g_dir) - 1] == '\\' ? "" : "\\", file) < 0) out[0] = 0;
}
// v3.69.1 PS3691 (pvship_sim.h): the shipped stock picture is only read: SH4Refined\preview\ (where the package and the
// installer put it) when it is there, else the game folder when it is there (an older package; a root-layout session),
// else the package's place (missing: said by PvInstall's line). Which one is logged.
static void PvShipPathPick(void)
{
    // v3.76 L1: through the path table (OWNP_PREVIEW_STOCK: data\preview\, then preview\, then the game folder), the same function
    // as every other picture (OwnPreviewFile); the root layout reads the game folder's, as before.
    char path[MAX_PATH];
    OwnFindShipFile(OWNP_PREVIEW_STOCK, PV_STOCK_FILE, path, sizeof path);  // (review: the shipped picture is under <game>\SH4Refined\ in either layout, v3.69.1 PS3691)
    strcpy_s(g_pvShipPath, sizeof g_pvShipPath, path);
    Log("screen effects: the shipped stock picture is read from %s (%s)", g_pvShipPath[0] ? g_pvShipPath : "(path too long)",
        !path[0] ? "the path is too long" : OwnIsFile(path) ? "found" : "missing: the package puts it in " OWN_DIR "\\data\\preview\\");
}
static void PvInstall(void)
{
    char mineAt[MAX_PATH];  // v3.66 PK366
    g_pvOn = IniInt("ScreenEffects", "PreviewLayers") != 0;
    // v3.66 PK366: SH4Refined\preview\ (ownfolder.inc OwnPreviewFile), the game folder while a file is only there (an older
    // package's shipped picture, an F7 set that did not move: R2C-PKG-001) and in the root layout. F7's three names follow
    // where the user's set is, so a set never splits across two folders.
    PvShipPathPick();  // v3.69.1 PS3691: SH4Refined\preview\ first, then the game folder, in either layout (was OwnPreviewFile)  // v3.58 PV358  // v3.60 PV360: the shipped one (g_pvStockPath: PvStockChoose)
    OwnPreviewFile(mineAt, sizeof mineAt, PV_MINE_FILE);
    if (g_ownLayout && !_strnicmp(mineAt, g_own, strlen(g_own))) {
        // v3.76 L1: the F7 set is in custom\preview\ (new, or nowhere yet) or in SH4Refined\preview\ (old): all three names follow the
        // set's own folder, so a set never splits; a new one is made in custom\preview\ (OwnPreviewDir)
        char *cut;
        OwnPreviewDir();
        strcpy_s(g_pvMinePath, sizeof g_pvMinePath, mineAt);
        cut = strrchr(mineAt, '\\');
        if (cut && (size_t)(cut - mineAt) + 1 + sizeof PV_MINE_OLD_FILE < sizeof mineAt) {
            cut[1] = 0;
            if (_snprintf_s(g_pvMineNewPath, sizeof g_pvMineNewPath, _TRUNCATE, "%s" PV_MINE_NEW_FILE, mineAt) < 0) g_pvMineNewPath[0] = 0;
            if (_snprintf_s(g_pvMineOldPath, sizeof g_pvMineOldPath, _TRUNCATE, "%s" PV_MINE_OLD_FILE, mineAt) < 0) g_pvMineOldPath[0] = 0;
        } else g_pvMineNewPath[0] = g_pvMineOldPath[0] = 0;
    } else {
        PvGamePath(g_pvMinePath, sizeof g_pvMinePath, PV_MINE_FILE);  // v3.60 PV360: the user's set and F7's two working names
        PvGamePath(g_pvMineNewPath, sizeof g_pvMineNewPath, PV_MINE_NEW_FILE);
        PvGamePath(g_pvMineOldPath, sizeof g_pvMineOldPath, PV_MINE_OLD_FILE);
        if (g_ownLayout) Log("screen effects: your F7 picture set is still in the game folder (it could not move into " OWN_DIR "\\"
                             OWN_PREVIEW "\\): read and written there");
    }
    if (!g_pvMinePath[0] || !g_pvMineNewPath[0] || !g_pvMineOldPath[0] || strlen(g_pvMineNewPath) + 16 >= MAX_PATH) {  // (+ ".spirit.tmp")
        g_pvMinePath[0] = g_pvMineNewPath[0] = g_pvMineOldPath[0] = 0;  // (F7 off: FxPreviewKeyFrame needs PvF7Path)
        Log("screen effects: the game folder's path is too long for %s: F7 saves no picture, Preview Stock shows the shipped one",
            PV_MINE_NEW_FILE);
    }
    PvInstallModes();  // v3.58 PV358
    PvMineLeftovers();  // v3.60 PV360: an unfinished F7 shot of the last session
    PvMineMigrate();  // v3.60 PV360: v3.59's F7 set in PreviewImage becomes the user's set (once)
    PvStockChoose(0, NULL);  // v3.60 PV360: yours, else the shipped one (was PvStockCheck)
    Log("screen effects: the Effects page's preview: Preview=%s (%s); the stock picture %s%s: %s%s; a pause keeps Thermal's heat and "
        "Spirit Vision's ghosts and soul fires for it: %s; Filter Strength %s", kPvModeName[g_pvMode],
        g_pvMode == PVM_OFF ? "no backdrop: the game's own menu background" : g_pvMode == PVM_STOCK ?
        "the stock picture on the title menu and in a pause" : "the title menu: the stock picture, else PreviewImage; a pause: its scene",
        g_pvStockPath[0] ? g_pvStockPath : "(path too long)", g_pvStockKind == PVK_MINE ? " (yours, from F7)" : "",  // v3.60 PV360
        g_pvStockHave ? "present" : "missing",
        g_pvStockHave ? PvLayFiles(g_pvStockPath) : "",  // v3.59 PV359
        g_pvOn ? "on (PreviewLayers=1)" : "off (PreviewLayers=0)", kPvFsName[(unsigned)g_pvFs < PVS_N ? (int)g_pvFs : PVS_DEFAULT]);
}
// the Filter row's PreviewKey sentence: the F7 picture is not shown on the Effects page while the scene is
// v3.58 PV358: never baked into the texts any more; PvFilterDesc adds it where F7 changes what the page shows
static int PvF7Hidden(void) { return 1; }
static int PvPreviewOff(void) { return g_pvMode == PVM_OFF; }  // v3.58 PV358
// v3.58 PV358: F7 / the first-pause capture never write the stock picture
// v3.60 PV360 (was PvIsStockPath): the preview's own files (the shipped one, the user's set, its backup) are never written
// by FxPrevWrite; F7's working name only by F7
static int PvWriteRefused(const char *path, int f7)
{
    return PvSamePath(path, g_pvShipPath) || PvSamePath(path, g_pvMinePath) || PvSamePath(path, g_pvMineOldPath) ||
           (!f7 && PvSamePath(path, g_pvMineNewPath));
}

// ---------------------------------------------------------------- render targets (DEFAULT pool, released before a reset)
static void PvRtFree(ShRt *r)
{
    const unsigned b = ShPicBytes(r->w, r->h);
    if (r->surf) ((Release_t)VT(r->surf, VT_RELEASE))(r->surf);
    if (r->tex) ((Release_t)VT(r->tex, VT_RELEASE))(r->tex);
    if (r->tex) g_pvVram = g_pvVram >= b ? g_pvVram - b : 0;
    memset(r, 0, sizeof *r);
}
static int PvRtMake(void *dev, ShRt *r, int w, int h, DWORD fmt, const char *what, int *made)
{
    HRESULT hr;
    if (r->tex && r->w == w && r->h == h && r->fmt == fmt) return 1;
    PvRtFree(r);
    hr = ((SpCreateTex_t)VT(dev, SPV_CREATETEX))(dev, (UINT)w, (UINT)h, 1, 1 /*RENDERTARGET*/, fmt, 0 /*DEFAULT*/, &r->tex);
    if (FAILED(hr) || !r->tex) {
        r->tex = NULL;
        Log("screen effects: the %s (%dx%d, format %lu) could not be made (hr %08lX): that look shows no layer this pause", what, w, h,
            fmt, (unsigned long)hr);
        return 0;
    }
    hr = ((ShTexSurf_t)VT(r->tex, 15))(r->tex, 0, &r->surf);
    if (FAILED(hr) || !r->surf) {
        r->surf = NULL;
        ((Release_t)VT(r->tex, VT_RELEASE))(r->tex);
        r->tex = NULL;
        Log("screen effects: the %s's surface could not be read (hr %08lX)", what, (unsigned long)hr);
        return 0;
    }
    r->w = w, r->h = h, r->fmt = fmt;
    g_pvVram += ShPicBytes(w, h);
    *made = 1;
    LogV("screen effects: render target made: the %s %dx%d (%.1f MB; the preview's now %.1f MB)", what, w, h, ShMb(ShPicBytes(w, h)), ShMb(g_pvVram));
    return 1;
}
static void PvFreeAll(const char *why)
{
    const unsigned had = g_pvVram;
    const int n = (g_pvHeat.tex != NULL) + (g_pvSpirit.tex != NULL) + (g_pvFsRt.tex != NULL) + (g_pvF7Clean.tex != NULL) +  // v3.58 PV358: + the plain copy  // v3.59 PV359: + F7's clean copy
                  (g_pvGhost.tex != NULL) + (g_pvSdMask.tex != NULL);  // v3.61 PV361: + the ghosts alone  // v3.62 PV362: + the drawn shadows' mask
    PvvFree();  // v3.86 PV2
    PvRtFree(&g_pvHeat);
    PvRtFree(&g_pvSpirit);
    PvRtFree(&g_pvFsRt);  // v3.58 PV358
    PvRtFree(&g_pvF7Clean);  // v3.59 PV359
    PvRtFree(&g_pvGhost);  // v3.61 PV361
    PvRtFree(&g_pvSdMask);  // v3.62 PV362
    PvColdRelease();  // v3.61 PV361: a pause's filled-in ghosts (MANAGED: it belongs to the layers it was made from)
    g_pvFsArmed = -1;
    g_pvSeq = -1, g_pvHave = 0, g_pvKeptLogged = 0;
    if (n) LogV("screen effects: the preview's layers released (%s): %d target(s), %.1f MB", why, n, ShMb(had));
}
// shadows.inc ShBeforeReset (0x402E0D, before the game's Reset): ours go too (DEFAULT pool); an older device's: guarded
static void PvBeforeReset(void)
{
    g_pvFsFails = 0;  // v3.75 E3-04: a device Reset starts the run of failed Filter Strength copies again
    __try {
        PvFreeAll(g_pvDev == DEV ? "device reset" : "device reset (targets of an older device)");
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        static int s_logged;
        if (!s_logged++) LogAnomaly("screen effects", "releasing the preview's layers before a device reset faulted: forgotten (logged once)");
        memset(&g_pvHeat, 0, sizeof g_pvHeat), memset(&g_pvSpirit, 0, sizeof g_pvSpirit), g_pvVram = 0, g_pvSeq = -1, g_pvHave = 0;
        memset(&g_pvFsRt, 0, sizeof g_pvFsRt), g_pvFsArmed = -1;  // v3.58 PV358
        memset(&g_pvF7Clean, 0, sizeof g_pvF7Clean);  // v3.59 PV359
        memset(&g_pvGhost, 0, sizeof g_pvGhost), g_pvColdTex = NULL, g_pvColdSeq = -1;  // v3.61 PV361
        memset(&g_pvSdMask, 0, sizeof g_pvSdMask);  // v3.62 PV362
        PvvLost();  // v3.86 PV2
    }
}
static void PvDevCheck(void *dev)
{
    if (dev == g_pvDev) return;
    if (g_pvDev) PvBeforeReset();  // (an older device's targets: released, guarded)
    g_pvDev = dev;
    memset(&g_pvHeat, 0, sizeof g_pvHeat), memset(&g_pvSpirit, 0, sizeof g_pvSpirit), g_pvVram = 0;
    memset(&g_pvFsRt, 0, sizeof g_pvFsRt), g_pvFsArmed = -1;  // v3.58 PV358
    memset(&g_pvF7Clean, 0, sizeof g_pvF7Clean);  // v3.59 PV359
    memset(&g_pvGhost, 0, sizeof g_pvGhost);  // v3.61 PV361 (the cold texture: PvColdRelease forgets an older device's)
    memset(&g_pvSdMask, 0, sizeof g_pvSdMask);  // v3.62 PV362 (the drawn shadows' map: PvShadowOver forgets an older device's)
    PvvLost();  // v3.86 PV2
    g_pvPsKey = 0, g_pvPsKeyFailed = 0;
}
static int PvKeyShader(void *dev)
{
    HRESULT hr;
    int at;
    const char *why;
    if (g_pvPsKey) return 1;
    if (g_pvPsKeyFailed) return 0;
    if (PsLint(kPvPsKey, 64, &at, &why)) {  // (the native test checks it; a later edit is caught here too)
        g_pvPsKeyFailed = 1;
        LogAnomaly("screen effects", "the preview's key shader uses a form not proven through GOG's translator (instruction %d: %s): "
                   "Thermal's layer is added instead", at, why);
        return 0;
    }
    hr = ((FxCreatePs_t)VT(dev, FXV_CREATEPS))(dev, kPvPsKey, &g_pvPsKey);
    if (FAILED(hr) || !g_pvPsKey) {
        g_pvPsKey = 0, g_pvPsKeyFailed = 1;
        Log("screen effects: CreatePixelShader (the preview's heat key) failed (hr %08lX): Thermal's layer is added instead", (unsigned long)hr);
        return 0;
    }
    Log("screen effects: the preview's heat key shader made (ps.1.1, handle %lu, device %p)", g_pvPsKey, dev);
    return 1;
}

// ---------------------------------------------------------------- 1. the capture frame
static void PvInNow(PvCapIn *in)
{
    in->on = g_pvOn;
    in->shOn = g_shOn;
    in->hooks = g_thermHooks && g_fxOn && g_spInstalled;
    in->gameplay = FxGameplay();
    in->phase = *(volatile int *)0xFD5C20;
    in->capture = *(volatile int *)0x12E3E2C;
    in->heatOk = ThHeatOk();
    in->edgesOk = GvEdgesOk();
    in->heatLive = ThermHeatLive();
    in->ghostLive = GvLive();
    in->fails = g_pvFails;
    in->f7 = g_pvF7Frame == g_fxFrame;  // v3.59 PV359: the frame an F7 press armed
}
// ThermDrawC's body rule without its hiding, its fallback look and its footprints (they belong to the live Thermal)
static void PvHeatAdd(const BYTE *task, BYTE *model)
{
    int type = 0, cls = ThermClassify(task, 0, NULL, &type);
    float heat = 1.0f;
    if (cls == 2) return;  // ghosts are cold
    if (cls == 0 && type == 0 && ThermLiving(task, model)) cls = 1;
    if (cls != 1) return;
    if (type > 0) {
        heat = DfHeat(task, g_thermCoolS);  // a dead enemy cools
        if (heat <= 0.0f) return;
    }
    ThAdd(task, model, heat * DpHeatK(task));
}
// 0x52AEB5 (ThermDrawC, first): in the capture frame only, the lists a live look does not collect itself
static void PvCollect(const BYTE *task, BYTE *model)
{
    PvCapIn in;
    int m;
    if (!g_pvOn || !model || (*(volatile int *)0x12E3E2C != 1 && g_pvF7Frame != g_fxFrame)) return;  // every other frame: this one read  // v3.59 PV359: + an F7 frame
    PvInNow(&in);
    m = PvCollectMask(&in);
    // a ghost the live Thermal hides (ThermDrawC skips its draw) is not posed / drawn in this frame: no glow redraw of it
    if ((m & PVL_SPIRIT) && !ThermHidesBody(task)) {  // v3.59 MERGE: screenfx.inc's one Thermal Vision hide rule
        g_pvColl = 1;
        GvCollect(task, model);
        g_pvColl = 0;
    }
    if (m & PVL_HEAT) PvHeatAdd(task, model);
}
// 0x4EE376 (ThermCynC, first): the trapped Cynthia (her own draw, before the registry loop)
static void PvCyn(BYTE *model)
{
    PvCapIn in;
    int m;
    if (!g_pvOn || !model || (*(volatile int *)0x12E3E2C != 1 && g_pvF7Frame != g_fxFrame)) return;  // v3.59 PV359: + an F7 frame
    PvInNow(&in);
    m = PvCollectMask(&in);
    if (m & PVL_SPIRIT) {
        GvFrameBegin();
        SvSoulAdd(NULL, model, SV_SOUL_NPC, 1.0f, -1.0f);
    }
    if (m & PVL_HEAT) ThAdd(NULL, model, 1.0f);
}
static void PvBlack(void *dev, float w, float h)  // the whole target black (a quad: no Clear), our base states
{
    FxBase(dev);
    ((SpSetDW_t)VT(dev, SPV_SETPS))(dev, 0);
    ((SpSetDW_t)VT(dev, SPV_SETVS))(dev, 0x144);
    ((SpSetTex_t)VT(dev, SPV_SETTEX))(dev, 0, NULL);
    ((SpSetTSS_t)VT(dev, SPV_SETTSS))(dev, 0, 1 /*COLOROP*/, 2 /*SELECTARG1*/);
    ((SpSetTSS_t)VT(dev, SPV_SETTSS))(dev, 0, 2 /*COLORARG1*/, 0 /*DIFFUSE*/);
    ((SpSetTSS_t)VT(dev, SPV_SETTSS))(dev, 0, 4 /*ALPHAOP*/, 2 /*SELECTARG1*/);
    ((SpSetTSS_t)VT(dev, SPV_SETTSS))(dev, 0, 5 /*ALPHAARG1*/, 0 /*DIFFUSE*/);
    FxRect(dev, 0xFF000000u, 0, 0, w, h, 0, 0, 0, 0);
}
static void PvFullVp(void *dev, const FxSaved *sv, float w, float h)
{
    Viewport8 full;
    full.x = full.y = 0, full.w = (DWORD)w, full.h = (DWORD)h, full.minZ = sv->vp.minZ, full.maxZ = sv->vp.maxZ;
    ((Viewport_t)VT(dev, FXV_SETVP))(dev, &full);
}
// the heat layer's footprints (ThHeatPass's print part; no new prints: only a live Thermal steps its walkers)
static int PvPrintsDraw(void *dev, FxSaved *sv)
{
    static const float kPrint[3] = { TP_HEAT_R, TP_HEAT_G, TP_HEAT_B };
    const Viewport8 *vp = g_thVpOk && g_thStamp == g_fxFrame ? &g_thVp : &sv->vp;
    int n, z;
    if (!SvEye(g_svEye)) return 0;
    ((Viewport_t)VT(dev, FXV_SETVP))(dev, (Viewport8 *)vp);
    sv->vpSet = 1;
    FxBase(dev);
    ((void(__cdecl *)(float *))0x55BF50)(g_gvM);
    SvNearFar();
    SvUntextured(dev);
    // v3.62 TS362 (Issue 3): the live heat pass's depth rule (screenfx.inc TpDepthBegin: the scene's depth when this frame
    // kept it), so the layer shows the same prints as the pause picture: through a fence, not through a wall (was: no depth,
    // collision alone); the play clock (TpNow, Issue 4; was SvSecs)
    z = TpDepthBegin(dev);
    g_svMul = 1.0f;
    n = TpDraw(dev, vp, TpNow(), kPrint, z, NULL);
    GvFlush(dev);
    TpDepthEnd(dev);
    return n;
}
// the spirit layer: GvPass's gameplay parts (the ghost glow, the auras, portals, veins, the soul fires), without Echo /
// Death Presence and the test probes. When Spirit Vision is live, GvPass steps the auras later in this frame: here they
// are only laid out on this frame's camera; else 2 s of them are stepped first (the particles fill in).
// v3.61 PV361: ghost (may be NULL): the ghosts alone (the redraw over black, before anything else of the layer) are copied
// from rt into it; *ghostOk 1 when copied (the cold layer's mask: pvcold_sim.h)
static void PvSpiritDraw(void *dev, FxSaved *sv, void *rt, ShRt *ghost, int *ghostOk)
{
    const Viewport8 *const oldVp = g_svVp;
    const int live = GvLive();
    const float now = SvSecs();
    float eye[3];
    int mode = 0, k, eyeOk;
    *ghostOk = 0;
    FxBase(dev);
    ((void(__cdecl *)(float *))0x55BF50)(g_gvM);
    if (g_gvStamp == g_fxFrame && g_gvN) {
        mode = GvRedraw(dev, sv, &g_pvGhosts) ? 1 : 2;
        FxBase(dev);
        if (mode == 1 && g_pvGhosts > 0 && ghost && ghost->surf && rt)  // v3.61 PV361: the ghosts alone (sprites: no mask)
            *ghostOk = SUCCEEDED(((FxCopyRects_t)VT(dev, SHV_COPYRECTS))(dev, rt, NULL, 0, ghost->surf, NULL));
    }
    ((Viewport_t)VT(dev, FXV_SETVP))(dev, &sv->vp);  // the 3D viewport (FxSave kept it)
    sv->vpSet = 1;
    SvNearFar();
    eyeOk = SvEye(eye);
    if (!eyeOk) eye[0] = eye[1] = eye[2] = 0.0f;
    memcpy(g_svEye, eye, sizeof g_svEye);
    if (live) {
        SvAuraFrame(&sv->vp, now, 0.0f, eyeOk);
    } else {
        for (k = PV_WARM_STEPS; k >= 0; --k) {
            const float t = now - 0.1f * (float)k, dt = k == PV_WARM_STEPS ? 0.0f : 0.1f;
            SvTrackStep(t, dt);
            SvAuraFrame(&sv->vp, t, dt, eyeOk);
        }
    }
    g_pvAuras = g_svSprN;
    for (k = 0; k < (GV_DEPTH ? 2 : 1); ++k) {
        SvUntextured(dev);
        SvZ(dev, GV_DEPTH ? k + 1 : 0);
        g_pvAuras += SvPortals(dev, &sv->vp, now);
        GvFlush(dev);
        SvAuraDraw(dev);
        SvVeinsDraw(dev);
        g_pvFires = SvFlames(dev, &sv->vp, now);
    }
    SvZOff(dev);
    SvUntextured(dev);
    if (mode == 2) {
        ((SpSetTSS_t)VT(dev, SPV_SETTSS))(dev, 0, 5 /*ALPHAARG1*/, 2 /*TEXTURE*/);
        g_pvGhosts = GvSprites(dev, &sv->vp, FxPulse());
    }
    g_svVp = oldVp;  // (a pointer to our stack: the live passes set their own before use)
}
// the clean pause picture back over the whole frame (point-sampled 1:1); 1 = drawn
static int PvRestore(void *dev, void *pic, float w, float h)
{
    SpVtx q[4];
    int m;
    FxBase(dev);
    ((SpSetDW_t)VT(dev, SPV_SETPS))(dev, 0);
    ((SpSetDW_t)VT(dev, SPV_SETVS))(dev, 0x144);
    ((SpSetTSS_t)VT(dev, SPV_SETTSS))(dev, 0, 1 /*COLOROP*/, 2 /*SELECTARG1*/);
    ((SpSetTSS_t)VT(dev, SPV_SETTSS))(dev, 0, 2 /*COLORARG1*/, 2 /*TEXTURE*/);
    ((SpSetTSS_t)VT(dev, SPV_SETTSS))(dev, 0, 4 /*ALPHAOP*/, 2 /*SELECTARG1*/);
    ((SpSetTSS_t)VT(dev, SPV_SETTSS))(dev, 0, 5 /*ALPHAARG1*/, 2 /*TEXTURE*/);
    FxSampler(dev, pic, 0, 1);
    for (m = 0; m < 4; ++m) {
        q[m].x = ((m & 1) ? w : 0.0f) - 0.5f, q[m].y = ((m & 2) ? h : 0.0f) - 0.5f, q[m].z = 0.0f, q[m].rhw = 1.0f;
        q[m].c = 0xFFFFFFFFu, q[m].u = (m & 1) ? 1.0f : 0.0f, q[m].v = (m & 2) ? 1.0f : 0.0f;
    }
    return SUCCEEDED(((SpDrawUP_t)VT(dev, SPV_DRAWUP))(dev, 5 /*TRIANGLESTRIP*/, 2, q, sizeof(SpVtx)));
}
static void PvWhyNote(int why)
{
    if (why == g_pvWhyLast || why == PVW_OFF || !LogQuota(&g_pvQWhy, 40)) return;
    g_pvWhyLast = why;
    LogV("screen effects: the pause's look layers not kept: %s (Thermal / Spirit Vision show their palette / edges on the "
         "Effects page from this pause)", kPvWhy[why]);
}
// 0x4EFBFD, the capture frame / an F7 frame (v3.59 PV359): the back buffer is still the clean frame. The layers of want are
// drawn over black, each copied into its target, then the clean picture is drawn back (pic, the back buffer's size). f7: pic
// is made here (a GPU copy of the back buffer into g_pvF7Clean; a pause has its own, ShPauseTex). Returns the PVL_* kept.
// v3.59 PV359: PvCapture's draw part, shared with F7 (the same draws, the same fault rules and counters)
typedef struct { int made, fault, saved, restored, copyBad; float w, h; } PvRun;
static int PvLayersRun(void *dev, void *pic, UINT pw, UINT ph, int want, int f7, PvRun *o)
{
    void *rt = NULL;
    FxSurfDesc8 d;
    FxSaved sv;
    int have = 0;
    const char *const who = f7 ? "F7's" : "the pause's";
    memset(o, 0, sizeof *o);
    __try {
        PvDevCheck(dev);
        if (!FxOnBackBuffer(dev) || FAILED(((GetSurf_t)VT(dev, VT_GETRT))(dev, &rt)) || !rt) rt = NULL;
        if (rt && (FAILED(((FxGetDesc_t)VT(rt, 8))(rt, &d)) || (d.fmt != 21 && d.fmt != 22) || d.w < 64 || d.h < 64 ||
                   (!f7 && (d.w != pw || d.h != ph)))) {
            if (!f7) PvWhyNote(PVW_NOPIC);  // (the target is not the picture's size / format: nothing to restore from 1:1)
            ((Release_t)VT(rt, VT_RELEASE))(rt);
            rt = NULL;
        }
        if (rt && f7) {  // v3.59 PV359: the clean frame kept on the GPU, to be drawn back after the layers
            pic = NULL;
            if (PvRtMake(dev, &g_pvF7Clean, (int)d.w, (int)d.h, d.fmt, "F7's clean copy", &o->made) &&
                SUCCEEDED(((FxCopyRects_t)VT(dev, SHV_COPYRECTS))(dev, rt, NULL, 0, g_pvF7Clean.surf, NULL)))
                pic = g_pvF7Clean.tex;
            if (!pic) {
                ((Release_t)VT(rt, VT_RELEASE))(rt);
                rt = NULL;
            }
        }
        if (rt) {
            o->w = (float)d.w, o->h = (float)d.h;
            if ((want & PVL_HEAT) && !PvRtMake(dev, &g_pvHeat, (int)d.w, (int)d.h, d.fmt, "pause's heat layer", &o->made)) want &= ~PVL_HEAT;
            if ((want & PVL_SPIRIT) && !PvRtMake(dev, &g_pvSpirit, (int)d.w, (int)d.h, d.fmt, "pause's spirit layer", &o->made)) want &= ~PVL_SPIRIT;
            // v3.61 PV361: the ghosts alone, only when this frame collected ghosts (else nothing to hide under Thermal) and
            // the address space has room for one more target (as the pause's kept ones)
            if ((want & PVL_SPIRIT) && g_gvStamp == g_fxFrame && g_gvN > 0 && ShKeepTargets(ShVaMarginMb()) &&
                PvRtMake(dev, &g_pvGhost, (int)d.w, (int)d.h, d.fmt, "ghosts' mask", &o->made))
                want |= PVL_GHOST;
            o->saved = want && FxSave(dev, &sv, FX_NPSC);
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        o->fault = 1;
    }
    if (!o->saved) {
        if (rt) ((Release_t)VT(rt, VT_RELEASE))(rt);
        if (o->fault && ++g_pvFails && LogQuota(&g_pvQFail, 5))
            Log("screen effects: %s look layers faulted before drawing (%d of %d before they are off)", who, g_pvFails, PV_FAILS_OFF);
        return 0;
    }
    InterlockedIncrement(&g_pvCapDraws);  // v3.56 MERGE: this frame's interval is not a play sample (budget, rate guard)
    __try {
        sv.vpSet = 1;
        if (want & PVL_HEAT) {
            PvFullVp(dev, &sv, o->w, o->h);
            PvBlack(dev, o->w, o->h);
            g_pvPrints = PvPrintsDraw(dev, &sv);
            FxBase(dev);
            // v3.58 PV358 (USER_FEEDBACK_v357: "only displaying the inside faces of her model"): the living bodies write their
            // depth here as in the live heat pass (v3.24 user item 1), so the near faces win where the close-camera fade left no
            // depth of the player's own (KB 128); v3.56 drew them without (g_pvNoZw) and showed her far, inner faces. The
            // depth written is the body's own (0.03 % nearer: the heat bias), only in this capture frame
            ThRedraw(dev, &sv, &g_pvBodies);
            if (g_pvBodies + g_pvPrints > 0) {
                if (SUCCEEDED(((FxCopyRects_t)VT(dev, SHV_COPYRECTS))(dev, rt, NULL, 0, g_pvHeat.surf, NULL))) have |= PVL_HEAT;
                else o->copyBad = 1;
            }
        }
        if (want & PVL_SPIRIT) {
            int ghostOk = 0;  // v3.61 PV361
            PvFullVp(dev, &sv, o->w, o->h);
            PvBlack(dev, o->w, o->h);
            PvSpiritDraw(dev, &sv, rt, (want & PVL_GHOST) ? &g_pvGhost : NULL, &ghostOk);  // v3.61 PV361: + the ghosts alone
            if (ghostOk) have |= PVL_GHOST;
            if (g_pvGhosts + g_pvFires + g_pvAuras > 0) {
                if (SUCCEEDED(((FxCopyRects_t)VT(dev, SHV_COPYRECTS))(dev, rt, NULL, 0, g_pvSpirit.surf, NULL))) have |= PVL_SPIRIT;
                else o->copyBad = 1;
            }
        }
    } __except (GvFaultNote(GetExceptionInformation()), EXCEPTION_EXECUTE_HANDLER) {
        o->fault = 1;
        InterlockedExchange(&g_thMode, 0);
        InterlockedExchange(&g_gvGlow, 0);
    }
    __try {  // always: the clean frame back (the pause copy at the frame's end and every pass after this one see it)
        PvFullVp(dev, &sv, o->w, o->h);
        o->restored = PvRestore(dev, pic, o->w, o->h);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        o->restored = 0;
    }
    __try {
        FxRestore(dev, &sv);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
    }
    ((Release_t)VT(rt, VT_RELEASE))(rt);
    if (!o->restored) {  // the frame may now hold a layer instead of the scene: never again this session
        g_pvFails = PV_FAILS_OFF;
        have = 0;
        LogAnomaly("screen effects", "the clean %s could not be drawn back after the look layers: this %s may show them; the layers "
                   "are off for this session", f7 ? "frame" : "pause picture", f7 ? "frame" : "pause's picture");
    } else if (o->fault || o->copyBad) {
        ++g_pvFails;
        if (LogQuota(&g_pvQFail, 5))
            Log("screen effects: %s look layers %s (%s%08lX at %p; %d of %d before they are off); the clean picture was drawn back", who,
                o->fault ? "faulted" : "could not be copied", o->fault ? "code " : "", o->fault ? g_gvFaultCode : 0UL, o->fault ? g_gvFaultAt : NULL,
                g_pvFails, PV_FAILS_OFF);
    }
    return have;
}
// 0x4EFBFD, the capture frame, right after FxCaptureClean (FxSceneFrame): the back buffer is still the clean frame
static void PvCapture(void)
{
    void *dev = DEV, *pic = NULL;
    PvCapIn in;
    PvRun o;
    UINT pw = 0, ph = 0;
    LARGE_INTEGER t0, t1, qf;
    int want, why, have;
    PvvTie();  // v3.86 PV2
    if (!g_pvOn) return;
    PvInNow(&in);
    g_pvSeq = -1, g_pvHave = 0;  // older layers never stand for this pause
    PvColdRelease();  // v3.61 PV361: an older pause's filled-in ghosts
    g_pvBodies = g_pvPrints = g_pvGhosts = g_pvFires = g_pvAuras = 0;
    if (dev) pic = ShPauseTex(dev, g_fxPausePicSeq, &pw, &ph);
    want = PvCaptureMask(&in, pic != NULL, g_thStamp == g_fxFrame && g_thN > 0, g_gvStamp == g_fxFrame && (g_gvN > 0 || g_svSoulN > 0), &why);
    if (!want) {
        PvWhyNote(why);
        return;
    }
    QueryPerformanceFrequency(&qf);
    QueryPerformanceCounter(&t0);
    have = PvLayersRun(dev, pic, pw, ph, want, 0, &o);  // v3.59 PV359: the draw part (shared with F7)
    if (!o.saved) return;
    QueryPerformanceCounter(&t1);
    g_pvHave = have;
    g_pvSeq = have ? g_fxPausePicSeq : -1;
    g_pvWhyLast = -1;
    if (have && LogQuota(&g_pvQCap, 80)) {
        const double ms = qf.QuadPart ? (double)(t1.QuadPart - t0.QuadPart) * 1000.0 / (double)qf.QuadPart : 0.0;
        LogV("screen effects: the pause's look layers kept for the Effects page: heat %s (%d bod%s, %d footprint(s)), spirit %s (%d ghost(s), "
             "%d soul fire(s), %d aura sprite(s)%s); %dx%d, %s (the preview's %.1f MB), %.2f ms", have & PVL_HEAT ? "on" : "off", g_pvBodies,
             g_pvBodies == 1 ? "y" : "ies", g_pvPrints, have & PVL_SPIRIT ? "on" : "off", g_pvGhosts, g_pvFires, g_pvAuras,
             have & PVL_GHOST ? "; the ghosts alone kept for Thermal's preview" : "", (int)o.w, (int)o.h,  // v3.61 PV361
             o.made ? "targets made" : "targets kept from an earlier pause", ShMb(g_pvVram), ms);
    }
}

// ---------------------------------------------------------------- v3.59 PV359: F7 keeps the layers with its picture
// FxPrevWrite (every picture written: F7, the first-pause capture): a fresh stamp for its DDS header; its layers carry it
static DWORD PvPicStampNext(void)
{
    LARGE_INTEGER q;
    DWORD s;
    QueryPerformanceCounter(&q);
    s = (GetTickCount() * 2654435761u) ^ q.LowPart ^ ((DWORD)GetCurrentProcessId() << 16) ^ (DWORD)q.HighPart;
    if (!s) s = 0x5EED;
    if (s == g_pvStamp) s ^= 0x00010001u;
    g_pvStamp = s;
    return s;
}
// FxPreviewKeyFrame (0x4EFBFD, a frame of play, the key just pressed): 1 = armed (the next frame collects its bodies and
// takes the picture with its layers); 0 = take the picture now, alone (no layers can be drawn: g_pvF7Why says why)
static int PvF7Arm(void)
{
    PvCapIn in;
    int why;
    PvInNow(&in);
    if (!PvF7CanLayer(&in, &why)) {
        g_pvF7Why = why;
        return 0;
    }
    g_pvF7Why = PVW_OK;
    InterlockedExchange(&g_pvF7Frame, g_fxFrame + 1);
    g_pvF7Armed = 1;
    return 1;
}
// FxPreviewKeyFrame, every frame of play: 1 = an armed press is due now (its bodies were collected in this frame)
static int PvF7Due(void)
{
    const int when = PvF7When(g_pvF7Armed, (long)g_pvF7Frame, (long)g_fxFrame);
    if (when == PVF7_NONE) return 0;
    g_pvF7Armed = 0;
    if (when == PVF7_NOW) return 1;
    InterlockedExchange(&g_pvF7Frame, -10);
    if (LogQuota(&g_pvQF7, 40))
        Log("screen effects: F7: no picture taken: the game left play before the frame after the press (press F7 again)");
    return 0;
}
// a render target of ours read back (as FxGrabClean: route 1 a system-memory copy; route 2, only after 1 failed, a
// lockable render target) and box-shrunk as the picture (FxPrevShrink). NULL: not available
static DWORD *PvReadBack(void *dev, const ShRt *r, UINT *pow, UINT *poh)
{
    void *volatile mem = NULL;
    FxLockRect8 lr;
    DWORD *volatile out = NULL;
    volatile int route = 0, locked = 0, owned = 0;
    if (!dev || !r->surf || r->w < 64 || r->h < 64) return NULL;
    __try {
        Interp_OwnBegin();  // (a read back, not a frame's draw: not recorded for the interpolated frames)
        owned = 1;
        if (SUCCEEDED(((FxImgSurf_t)VT(dev, 27))(dev, (UINT)r->w, (UINT)r->h, r->fmt, (void **)&mem)) && mem) {
            if (SUCCEEDED(((FxCopyRects_t)VT(dev, 28))(dev, r->surf, NULL, 0, mem, NULL))) route = 1;
            else ((Release_t)VT(mem, VT_RELEASE))(mem), mem = NULL;
        }
        if (!route && SUCCEEDED(((FxRtSurf_t)VT(dev, 25))(dev, (UINT)r->w, (UINT)r->h, r->fmt, 0, TRUE, (void **)&mem)) && mem) {
            if (SUCCEEDED(((FxCopyRects_t)VT(dev, 28))(dev, r->surf, NULL, 0, mem, NULL))) route = 2;
            else ((Release_t)VT(mem, VT_RELEASE))(mem), mem = NULL;
        }
        if (route && SUCCEEDED(((FxSurfLock_t)VT(mem, 9))(mem, &lr, NULL, 0x10 /*READONLY*/)) && lr.bits) locked = 1;
        Interp_OwnEnd();
        owned = 0;
        if (locked) {
            out = FxPrevShrink(lr.bits, lr.pitch, (UINT)r->w, (UINT)r->h, pow, poh);
            ((FxSurfUnlock_t)VT(mem, 10))(mem);
            locked = 0;
        }
        if (mem) ((Release_t)VT(mem, VT_RELEASE))(mem), mem = NULL;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        if (owned) Interp_OwnEnd();
        __try {
            if (locked && mem) ((FxSurfUnlock_t)VT(mem, 10))(mem);
            if (mem) ((Release_t)VT(mem, VT_RELEASE))(mem);
        } __except (EXCEPTION_EXECUTE_HANDLER) {
        }
        if (out) free(out);
        out = NULL;
    }
    return out;
}
static const char *PvBaseName(const char *p)
{
    const char *b = p;
    for (; *p; ++p)
        if (*p == '\\' || *p == '/') b = p + 1;
    return b;
}
// one layer file (temp, then renamed over the old one); 1 = written. *kb its size, *pct the share of lit pixels
static int PvLayWrite(const char *path, const DWORD *px, UINT w, UINT h, int kind, DWORD stamp, unsigned *kb, float *pct)
{
    const size_t cap = PvlMaxBytes(w, h);
    unsigned char *buf = (unsigned char *)malloc(cap);
    char tmp[MAX_PATH];
    PvlU32 lit = 0;
    size_t n;
    HANDLE fh;
    DWORD done = 0;
    int ok;
    *kb = 0, *pct = 0.0f;
    if (!buf) return 0;
    n = PvlEncode((const PvlU32 *)px, w, h, (PvlU32)kind, stamp, buf, cap, &lit);
    ok = n > 0 && sprintf_s(tmp, sizeof tmp, "%s.tmp", path) > 0;
    if (ok) {
        fh = CreateFileA(tmp, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, 0, NULL);
        ok = fh != INVALID_HANDLE_VALUE;
        if (ok) {
            ok = WriteFile(fh, buf, (DWORD)n, &done, NULL) && done == (DWORD)n;
            CloseHandle(fh);
            ok = ok && MoveFileExA(tmp, path, MOVEFILE_REPLACE_EXISTING);
            if (!ok) DeleteFileA(tmp);
        }
    }
    free(buf);
    if (ok) *kb = (unsigned)((n + 1023) / 1024), *pct = 100.0f * (float)lit / (float)(w * h);
    return ok;
}
// v3.61 PV361: a picture FxPrevWrite wrote (its 128-byte header, then w x h BGRX: pvmine_sim.h PvmPicCheck) read back as
// pixels; NULL when it is not exactly that picture (the caller frees)
static PvlU32 *PvPicPixels(const char *path, UINT w, UINT h)
{
    unsigned char hdr[128];
    PvlU32 *px = NULL, pw = 0, ph = 0;
    DWORD got = 0, lo, hi = 0;
    unsigned long long size;
    HANDLE f = CreateFileA(path, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL);
    if (f == INVALID_HANDLE_VALUE) return NULL;
    lo = GetFileSize(f, &hi);
    size = (unsigned long long)hi << 32 | lo;
    if (lo != INVALID_FILE_SIZE && ReadFile(f, hdr, sizeof hdr, &got, NULL) && PvmPicCheck(hdr, got, size, &pw, &ph, NULL) == PVMH_OK &&
        pw == w && ph == h && size == 128ull + (unsigned long long)w * h * 4ull && (px = (PvlU32 *)malloc((size_t)w * h * 4)) != NULL) {
        if (!ReadFile(f, px, w * h * 4, &got, NULL) || got != w * h * 4) free(px), px = NULL;
    }
    CloseHandle(f);
    return px;
}
// v3.61 PV361: F7's cold layer (its ghosts filled in) beside F7's picture: path, from the ghosts alone (g_pvGhost, read back
// and shrunk as the picture) and the picture just written. note: what happened, for F7's line. 1 = written
static int PvF7Cold(void *dev, const char *path, const char *shown, UINT ow, UINT oh, DWORD stamp, char *note, size_t cap)
{
    UINT lw = 0, lh = 0;
    DWORD *ghost = PvReadBack(dev, &g_pvGhost, &lw, &lh);
    PvlU32 *pic = NULL, *out = NULL;
    size_t masked = 0;
    unsigned kb = 0;
    float pct = 0.0f;
    int ok = 0;
    if (!ghost) sprintf_s(note, cap, "none (the ghosts could not be read back)");
    else if (lw != ow || lh != oh) sprintf_s(note, cap, "none (%ux%u, not the picture's %ux%u)", lw, lh, ow, oh);
    else if ((pic = PvPicPixels(g_pvMineNewPath, ow, oh)) == NULL) sprintf_s(note, cap, "none (the picture could not be read back)");
    else if ((out = (PvlU32 *)malloc((size_t)ow * oh * 4)) == NULL || !PvcMake(pic, (const PvlU32 *)ghost, (int)ow, (int)oh, out, &masked))
        sprintf_s(note, cap, "none (no memory to fill the ghosts in)");
    else if (!masked) sprintf_s(note, cap, "none (no ghost pixel in the picture)");
    else if (!(ok = PvLayWrite(path, (const DWORD *)out, ow, oh, PVLK_COLD, stamp, &kb, &pct)))
        sprintf_s(note, cap, "none (%s could not be written, error %lu)", PvBaseName(path), GetLastError());
    else
        sprintf_s(note, cap, "saved %s (%d ghost(s) filled in; %.1f %% of the picture, %u KB)", PvBaseName(shown), g_pvGhosts, pct, kb);
    if (ghost) free(ghost);
    if (pic) free(pic);
    if (out) free(out);
    return ok;
}
// FxPreviewKeyFrame, after FxPrevWrite saved F7's picture (ow x oh, its stamp g_pvStamp): its layers beside it. due 0: the
// press could not arm (or the picture was not F7's frame): no layers, an older file of the names removed
static void PvF7Layers(int due, UINT ow, UINT oh)
{
    void *dev = DEV;
    char path[2][MAX_PATH], note[2][176], shown[2][MAX_PATH];  // v3.60 PV360: + the names they get when the key is let go
    char coldPath[MAX_PATH], coldShown[MAX_PATH], coldNote[176];  // v3.61 PV361: the cold layer
    char depPath[MAX_PATH], depShown[MAX_PATH], depNote[176];  // v3.86 PV2: the frame's depth
    PvCapIn in;
    PvRun o;
    LARGE_INTEGER t0, t1, qf;
    int k, why = g_pvF7Why, want = 0, have = 0, removed = 0, margin = 0;
    const DWORD stamp = g_pvStamp;
    memset(&o, 0, sizeof o);
    InterlockedExchange(&g_pvF7Frame, -10);  // (this frame's collection is used now)
    // v3.60 PV360: beside F7's working picture SH4Refined_preview_mine_new.dds (was PreviewImage's); logged as the user's set
    if (!PvlPath(g_pvMineNewPath, PVLK_HEAT, path[0], MAX_PATH) || !PvlPath(g_pvMineNewPath, PVLK_SPIRIT, path[1], MAX_PATH) ||
        !PvlPath(g_pvMinePath, PVLK_HEAT, shown[0], MAX_PATH) || !PvlPath(g_pvMinePath, PVLK_SPIRIT, shown[1], MAX_PATH)) return;
    if (!PvlPath(g_pvMineNewPath, PVLK_COLD, coldPath, MAX_PATH) || !PvlPath(g_pvMinePath, PVLK_COLD, coldShown, MAX_PATH)) return;  // v3.61 PV361
    QueryPerformanceFrequency(&qf);
    QueryPerformanceCounter(&t0);
    g_pvBodies = g_pvPrints = g_pvGhosts = g_pvFires = g_pvAuras = 0;
    if (due && dev) {
        PvInNow(&in);
        in.f7 = 1;
        want = PvCaptureMask(&in, 1, g_thStamp == g_fxFrame && g_thN > 0, g_gvStamp == g_fxFrame && (g_gvN > 0 || g_svSoulN > 0), &why);
        margin = ShVaMarginMb();
        if (want && !ShKeepTargets(margin)) want = 0, why = -1;  // (the address space is low: no targets made for it)
        if (want) have = PvLayersRun(dev, NULL, 0, 0, want, 1, &o);
        if (want) g_pvSeq = -1, g_pvHave = 0;  // (the targets hold F7's layers now, not a pause's)
    }
    for (k = 0; k < 2; ++k) {
        const int bit = k ? PVL_SPIRIT : PVL_HEAT, kind = k ? PVLK_SPIRIT : PVLK_HEAT;
        int ok = 0;
        note[k][0] = 0;
        if (have & bit) {
            UINT lw = 0, lh = 0;
            unsigned kb = 0;
            float pct = 0.0f;
            DWORD *px = PvReadBack(dev, k ? &g_pvSpirit : &g_pvHeat, &lw, &lh);
            if (!px) sprintf_s(note[k], sizeof note[k], "none (it could not be read back)");
            else if (lw != ow || lh != oh) sprintf_s(note[k], sizeof note[k], "none (%ux%u, not the picture's %ux%u)", lw, lh, ow, oh);
            else if (!(ok = PvLayWrite(path[k], px, lw, lh, kind, stamp, &kb, &pct)))
                sprintf_s(note[k], sizeof note[k], "none (%s could not be written, error %lu)", PvBaseName(path[k]), GetLastError());
            else if (k)
                sprintf_s(note[k], sizeof note[k], "saved %s (%d ghost(s), %d soul fire(s), %d aura sprite(s); %.1f %% of the picture, %u KB)",
                          PvBaseName(shown[k]), g_pvGhosts, g_pvFires, g_pvAuras, pct, kb);  // v3.60 PV360: shown[k]
            else
                sprintf_s(note[k], sizeof note[k], "saved %s (%d bod%s, %d footprint(s); %.1f %% of the picture, %u KB)", PvBaseName(shown[k]),  // v3.60 PV360
                          g_pvBodies, g_pvBodies == 1 ? "y" : "ies", g_pvPrints, pct, kb);
            if (px) free(px);
        } else {
            sprintf_s(note[k], sizeof note[k], "none (%s)", why == -1 ? "the address space is low" : !due ? (why > 0 && why < PVW_N ?
                      kPvWhy[why] : "not armed") : want & bit ? "nothing drawn into it" : why > 0 && why < PVW_N ? kPvWhy[why] :
                      k ? "no ghost or soul in that frame" : "nothing hot in that frame");
        }
        if (!ok && DeleteFileA(path[k])) removed |= bit;  // (an older picture's layer: not this picture's any more)
    }
    {   // v3.61 PV361: the cold layer (Thermal without the picture's ghosts), from the ghosts alone of the spirit pass
        int ok = 0;
        if (have & PVL_GHOST) {
            __try {
                ok = PvF7Cold(dev, coldPath, coldShown, ow, oh, stamp, coldNote, sizeof coldNote);
            } __except (EXCEPTION_EXECUTE_HANDLER) {
                ok = 0;
                sprintf_s(coldNote, sizeof coldNote, "none (filling the ghosts in faulted)");
            }
        } else {
            sprintf_s(coldNote, sizeof coldNote, "none (%s)", have & PVL_SPIRIT ? "no ghost in that frame" : "no spirit layer");
        }
        if (!ok && DeleteFileA(coldPath)) removed |= PVL_GHOST;
    }
    depNote[0] = 0;
    if (PvlPath(g_pvMineNewPath, PVLK_DEPTH, depPath, MAX_PATH) && PvlPath(g_pvMinePath, PVLK_DEPTH, depShown, MAX_PATH)) {  // v3.86 PV2
        int ok = 0;
        __try {
            ok = PvvF7(dev, depPath, depShown, ow, oh, stamp, depNote, sizeof depNote);
        } __except (EXCEPTION_EXECUTE_HANDLER) {
            ok = 0;
            sprintf_s(depNote, sizeof depNote, "none (keeping it faulted)");
        }
        if (!ok) DeleteFileA(depPath);
        if (LogQuota(&g_pvQF7, 40)) Log("screen effects: F7's depth for %s: %s", PV_MINE_FILE, depNote);
    }
    __try {
        PvRtFree(&g_pvF7Clean);
        if (have && !ShKeepTargets(ShVaMarginMb())) PvFreeAll("F7: the address space is low");
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        memset(&g_pvF7Clean, 0, sizeof g_pvF7Clean);
    }
    QueryPerformanceCounter(&t1);
    if (LogQuota(&g_pvQF7, 40))
        Log("screen effects: F7's look layers for %s: heat %s; spirit %s; cold %s%s; %.1f ms", PV_MINE_FILE, note[0], note[1], coldNote,  // v3.60 PV360: the user's set  // v3.61 PV361: + cold
            removed ? "; the older layer file(s) of that name removed" : "",
            qf.QuadPart ? (double)(t1.QuadPart - t0.QuadPart) * 1000.0 / (double)qf.QuadPart : 0.0);
}

// ---------------------------------------------------------------- 2. the title scene
static int PvSceneReady(void)
{
    const float w = FxW(), h = FxH(), S = SH4WM_Scale2D();
    if (g_pvScene.built && g_pvScene.w == w && g_pvScene.h == h && g_pvScene.S == (S > 0.0f ? S : 1.0f)) return 1;
    if (!PvSceneBuild(&g_pvScene, w, h, S)) {
        if (!g_pvSceneFails++) Log("screen effects: the preview scene could not be laid out for %.0fx%.0f (scale %.2f): not drawn", w, h, S);
        return 0;
    }
    LogV("screen effects: the preview scene laid out for %.0fx%.0f: %d room, %d light, %d figure, %d ghost, %d cabinet vertices", w, h,
         g_pvScene.nRoom, g_pvScene.nGlow, g_pvScene.nFig, g_pvScene.nGhost, g_pvScene.nFront);
    return 1;
}
static void PvUntex(void *dev)
{
    ((SpSetDW_t)VT(dev, SPV_SETPS))(dev, 0);
    ((SpSetDW_t)VT(dev, SPV_SETVS))(dev, 0x144);
    ((SpSetTex_t)VT(dev, SPV_SETTEX))(dev, 0, NULL);
    ((SpSetTSS_t)VT(dev, SPV_SETTSS))(dev, 0, 1 /*COLOROP*/, 2 /*SELECTARG1*/);
    ((SpSetTSS_t)VT(dev, SPV_SETTSS))(dev, 0, 2 /*COLORARG1*/, 0 /*DIFFUSE*/);
    ((SpSetTSS_t)VT(dev, SPV_SETTSS))(dev, 0, 4 /*ALPHAOP*/, 2 /*SELECTARG1*/);
    ((SpSetTSS_t)VT(dev, SPV_SETTSS))(dev, 0, 5 /*ALPHAARG1*/, 0 /*DIFFUSE*/);
}
static void PvBlend(void *dev, DWORD src, DWORD dst)  // 0 = off
{
    ((SpSetRS_t)VT(dev, SPV_SETRS))(dev, 27 /*ALPHABLENDENABLE*/, src ? 1 : 0);
    if (src) {
        ((SpSetRS_t)VT(dev, SPV_SETRS))(dev, 19 /*SRCBLEND*/, src);
        ((SpSetRS_t)VT(dev, SPV_SETRS))(dev, 20 /*DESTBLEND*/, dst);
    }
}
static int PvList(void *dev, const PvV *v, int n)  // a TRIANGLELIST of the scene's vertices (pixel centres: -0.5)
{
    int i;
    if (n < 3) return 1;
    for (i = 0; i < n; ++i) {
        g_pvVb[i].x = v[i].x - 0.5f, g_pvVb[i].y = v[i].y - 0.5f, g_pvVb[i].z = 0.0f, g_pvVb[i].rhw = 1.0f;
        g_pvVb[i].c = v[i].c, g_pvVb[i].u = g_pvVb[i].v = 0.0f;
    }
    return SUCCEEDED(((SpDrawUP_t)VT(dev, SPV_DRAWUP))(dev, 4 /*TRIANGLELIST*/, (UINT)(n / 3), g_pvVb, sizeof(SpVtx)));
}
// FxBackdropC (0x526A53): the scene as the page's backdrop (the ghost not under Thermal: ghosts are cold there); 1 = drawn
static int PvSceneDraw(void *dev)
{
    FxSaved sv;
    int ok = 0;
    if (g_pvSceneFails || !PvSceneReady() || !FxSave(dev, &sv, 0)) return 0;
    __try {
        FxBase(dev);
        PvUntex(dev);
        ok = PvList(dev, g_pvScene.room, g_pvScene.nRoom);
        PvBlend(dev, 2 /*ONE*/, 2 /*ONE*/);
        ok = PvList(dev, g_pvScene.glow, g_pvScene.nGlow) && ok;
        PvBlend(dev, 0, 0);
        ok = PvList(dev, g_pvScene.fig, g_pvScene.nFig) && ok;
        if (PvPageFilter() != FXF_THERMAL) {  // v3.86 PV: the page's filter (was g_fx[FX_FILTER])
            PvBlend(dev, 5 /*SRCALPHA*/, 6 /*INVSRCALPHA*/);
            ok = PvList(dev, g_pvScene.ghost, g_pvScene.nGhost) && ok;
            PvBlend(dev, 0, 0);
        }
        ok = PvList(dev, g_pvScene.front, g_pvScene.nFront) && ok;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        ok = 0;
        g_pvSceneFails = 1;
        LogAnomaly("screen effects", "the preview scene's draw faulted: off for this session (PreviewImage / the hallway instead)");
    }
    FxRestore(dev, &sv);
    if (!ok && !g_pvSceneFails) {
        g_pvSceneFails = 1;
        Log("screen effects: the preview scene could not be drawn: off for this session (PreviewImage / the hallway instead)");
    }
    return ok;
}
// the scene's soul fire: stepped once a frame while the page shows (a fresh fire after the page was closed)
static int PvFireStep(float unit, int *nPre)
{
    SfIn in;
    int n;
    if (g_fxFrame - g_pvFireFrame > 3 || g_fxFrame < g_pvFireFrame) memset(&g_pvSfW, 0, sizeof g_pvSfW);
    g_pvFireFrame = g_fxFrame;
    PvFireIn(&in);
    n = SfFrame(&g_pvSfW, &in, 1, SvSecs(), g_pvSfSpr, SF_SPR_MAX);
    return PvFireQuads(g_pvSfSpr, n, g_pvScene.chestX, g_pvScene.chestY, g_pvScene.figH / PV_PERSON_U, unit, g_pvFireV, PV_FIRE_MAX, nPre);
}
static int PvFireDraw(void *dev)
{
    void *tex = FxTexture(dev, FXX_FLAME);
    int n, pre, b, i, ok = 1;
    if (!tex) return 0;
    n = PvFireStep(FxH() / 720.0f, &pre);
    ((SpSetDW_t)VT(dev, SPV_SETPS))(dev, 0);
    ((SpSetDW_t)VT(dev, SPV_SETVS))(dev, 0x144);
    FxSampler(dev, tex, 0, 0);
    ((SpSetTSS_t)VT(dev, SPV_SETTSS))(dev, 0, 1 /*COLOROP*/, 4 /*MODULATE*/);
    ((SpSetTSS_t)VT(dev, SPV_SETTSS))(dev, 0, 2 /*COLORARG1*/, 2 /*TEXTURE*/);
    ((SpSetTSS_t)VT(dev, SPV_SETTSS))(dev, 0, 3 /*COLORARG2*/, 0 /*DIFFUSE*/);
    ((SpSetTSS_t)VT(dev, SPV_SETTSS))(dev, 0, 4 /*ALPHAOP*/, 4 /*MODULATE*/);
    ((SpSetTSS_t)VT(dev, SPV_SETTSS))(dev, 0, 5 /*ALPHAARG1*/, 2 /*TEXTURE*/);
    ((SpSetTSS_t)VT(dev, SPV_SETTSS))(dev, 0, 6 /*ALPHAARG2*/, 0 /*DIFFUSE*/);
    for (b = 0; b < 2; ++b) {  // the smoke premultiplied (ONE / INVSRCALPHA), then the fire additive (ONE / ONE), as SvFlames
        const int i0 = b ? pre : 0, i1 = b ? n : pre;
        if (i1 - i0 < 3) continue;
        for (i = i0; i < i1; ++i) {
            SpVtx *o = &g_pvVb[i - i0];
            o->x = g_pvFireV[i].x - 0.5f, o->y = g_pvFireV[i].y - 0.5f, o->z = 0.0f, o->rhw = 1.0f;
            o->c = g_pvFireV[i].c, o->u = g_pvFireV[i].u, o->v = g_pvFireV[i].v;
        }
        PvBlend(dev, 2 /*ONE*/, b ? 2 /*ONE*/ : 6 /*INVSRCALPHA*/);
        ok = SUCCEEDED(((SpDrawUP_t)VT(dev, SPV_DRAWUP))(dev, 4 /*TRIANGLELIST*/, (UINT)((i1 - i0) / 3), g_pvVb, sizeof(SpVtx))) && ok;
    }
    return ok;
}

// ---------------------------------------------------------------- the page (and a pause frame whose filter changed)
// v3.58 PV358: the stock picture's texture (MANAGED, one per device; a missing / unreadable file is tried again at the next
// page opening, logged once a state)
static void *PvStockLoad(void *dev)
{
    int missing = 0;
    void *tex;
    UINT w = 0, h = 0;
    if (g_pvStockDev != dev) g_pvStockDev = dev, g_pvStockTex = NULL, g_pvStockFailed = 0;  // (the old one went with its device)
    if (g_pvStockTex || g_pvStockFailed || !g_pvStockPath[0]) return g_pvStockTex;
    g_pvStockFailed = 1;
    tex = FxDdsLoad(dev, g_pvStockPath, &w, &h, &missing);
    if (!tex && g_pvStockKind == PVK_MINE) {  // v3.60 PV360: your picture failed: the shipped one instead (this session if unusable)
        if (!missing) g_pvMineBad = 1;
        PvStockChoose(0, missing ? "your picture is gone" : "your picture could not be made a texture");
        g_pvStockFailed = 1;
        missing = 1;
        if (g_pvStockKind == PVK_SHIPPED && g_pvStockPath[0]) missing = 0, tex = FxDdsLoad(dev, g_pvStockPath, &w, &h, &missing);
    }
    if (!tex) {
        if (missing) g_pvStockHave = 0;
        if (g_pvStockLogged != (missing ? 1 : 2)) {
            g_pvStockLogged = missing ? 1 : 2;
            Log("screen effects: the stock picture %s is %s: Preview %s shows %s instead", g_pvStockPath, missing ? "missing" : "not usable (see above)",
                kPvModeName[g_pvMode], g_pvMode == PVM_LIVE ? "PreviewImage, else SH4 Refined's own scene" : "SH4 Refined's own scene");
        }
        return NULL;
    }
    g_pvStockTex = tex, g_pvStockW = w, g_pvStockH = h, g_pvStockFailed = 0, g_pvStockHave = 1, g_pvStockLogged = 0;
    return tex;
}
// v3.59 PV359: the picture's layer files (F7's set; the stock picture is an F7 picture promoted by the installer)
static void PvLaySlotFree(PvLayTex *s)  // v3.61 PV361: one slot (was PvLayFree's body for g_pvLay)
{
    if (s->tex && s->dev == DEV) {
        __try {
            ((Release_t)VT(s->tex, VT_RELEASE))(s->tex);
        } __except (EXCEPTION_EXECUTE_HANDLER) {
        }
    }
    memset(s, 0, sizeof *s);
}
static void PvLayFree(void)  // the page closed: the textures released (an older device's: forgotten)
{
    PvLaySlotFree(&g_pvLay);
    PvLaySlotFree(&g_pvColdLay);  // v3.61 PV361: + the cold layer's
}
// the file at path for the picture at picPath (pw x ph as loaded): checked (pvlayer_sim.h PvlCheck: header, kind, size, the
// picture's stamp, CRC, runs) and decoded into a MANAGED X8R8G8B8 texture. PVLR_*
static int PvLayLoad(void *dev, const char *picPath, const char *path, int kind, UINT pw, UINT ph, void **tex, unsigned *kb, PvlBox *box)  // v3.82 FX: + box
{
    unsigned char hdr[128], *buf;
    HANDLE f;
    DWORD sz, got = 0;
    PvlU32 stamp = 0, sw = 0, sh = 0;
    int r;
    struct { int pitch; BYTE *bits; } lr;
    *tex = NULL, *kb = 0;
    if (box) memset(box, 0, sizeof *box);  // v3.82 FX
    f = CreateFileA(path, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL);
    if (f == INVALID_HANDLE_VALUE) return PVLR_MISSING;
    sz = GetFileSize(f, NULL);
    if (sz == INVALID_FILE_SIZE || sz < PVL_HDR || (size_t)sz > PvlMaxBytes(PVL_MAX_PIX, 1) || (buf = (unsigned char *)malloc(sz)) == NULL) {
        CloseHandle(f);
        return PVLR_HEADER;  // (no layer of ours is that size)
    }
    if (!ReadFile(f, buf, sz, &got, NULL) || got != sz) got = 0;
    CloseHandle(f);
    *kb = (unsigned)((sz + 1023) / 1024);
    if (!got) {
        free(buf);
        return PVLR_READ;
    }
    f = CreateFileA(picPath, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL);  // the picture's stamp (its header)
    if (f != INVALID_HANDLE_VALUE) {
        DWORD g = 0;
        if (ReadFile(f, hdr, sizeof hdr, &g, NULL)) stamp = PvlPicStamp(hdr, g, &sw, &sh);
        CloseHandle(f);
    }
    r = PvlCheck(buf, sz, (PvlU32)kind, pw, ph, stamp);
    if (r == PVLR_OK && (sw != pw || sh != ph)) r = PVLR_SIZE;  // (the file changed since its texture was made)
    if (r == PVLR_OK) {
        void *t = NULL;
        const int cold = kind == PVLK_COLD;  // v3.61 PV361: the cold layer: A8R8G8B8, its runs transparent (the picture shows)
        r = PVLR_TEX;
        if (SUCCEEDED(((SpCreateTex_t)VT(dev, SPV_CREATETEX))(dev, pw, ph, 1, 0, cold ? 21 /*A8R8G8B8*/ : 22 /*X8R8G8B8*/, 1 /*MANAGED*/, &t)) && t) {
            if (SUCCEEDED(((SpLock_t)VT(t, 16))(t, 0, &lr, NULL, 0))) {
                r = PvlDecodeEx(buf, sz, lr.bits, lr.pitch, cold ? 0u : 0xFF000000u) ? PVLR_OK : PVLR_DATA;  // v3.61 PV361: PvlDecodeEx
                ((SpUnlock_t)VT(t, 17))(t, 0);
            }
            if (r == PVLR_OK) *tex = t;
            else ((Release_t)VT(t, VT_RELEASE))(t);
        }
        if (r == PVLR_OK && cold && box) PvlLitBox(buf, sz, box);  // v3.82 FX: her box (the lens preview), once a page opening
    }
    free(buf);
    return r;
}
// the page (PvPageDraw): the drawn picture's layer of this kind (pic 0 the stock picture, 1 PreviewImage), loaded once an
// opening (a failure is not tried again until the page opens again); NULL: none (the filter's look over the picture only)
// v3.61 PV361: the cold layer has its own slot (Thermal draws it under the filter and the heat layer over it, both in one
// frame); your picture without a file of this kind uses the shipped set's file when it carries your picture's stamp (the
// same shot: the user's 17:33 set is the shipped picture, so its .cold serves the user's own copy of it)
static void *PvLayGet(void *dev, int pic, int kind)
{
    const char *const picPath = pic ? g_fxPrevPath : g_pvStockPath;
    const UINT pw = pic ? g_fxPrevW : g_pvStockW, ph = pic ? g_fxPrevH : g_pvStockH;
    PvLayTex *const s = kind == PVLK_COLD ? &g_pvColdLay : &g_pvLay;  // v3.61 PV361
    const char *const look = kind == PVLK_HEAT ? "Thermal shows its look over the picture only" : kind == PVLK_SPIRIT ?
                             "Spirit Vision shows its look over the picture only" : "Thermal and the lens preview show the picture's ghosts";  // v3.82 FX: + the lens  // v3.61 PV361
    char path[MAX_PATH], ship[MAX_PATH];
    void *tex = NULL;
    unsigned kb = 0;
    int r, shipped = 0;
    if (g_pvLayOff || !PvlKindOk((PvlU32)kind)) return NULL;  // v3.61 PV361: PvlKindOk (+ cold)
    if (s->dev == dev && s->pic == pic && s->kind == kind && (s->tex || s->tried)) return s->tex;
    if (s->dev != dev) memset(s, 0, sizeof *s);  // (an older device's texture went with it)
    else PvLaySlotFree(s);  // (one layer at a time a slot: the filter's)
    s->dev = dev, s->pic = pic, s->kind = kind, s->tried = 1;
    if (!picPath[0] || !pw || !ph || !PvlPath(picPath, kind, path, sizeof path)) return NULL;
    r = PvLayLoad(dev, picPath, path, kind, pw, ph, &tex, &kb, &s->box);
    if (r == PVLR_MISSING && !pic && g_pvStockKind == PVK_MINE && PvlPath(g_pvShipPath, kind, ship, sizeof ship) &&
        PvLayLoad(dev, picPath, ship, kind, pw, ph, &tex, &kb, &s->box) == PVLR_OK)  // v3.61 PV361: the shipped set's, the same shot (its stamp)
        r = PVLR_OK, shipped = 1, memcpy(path, ship, sizeof path);  // (both MAX_PATH, PvlPath's)
    if (r == PVLR_OK) s->tex = tex, s->w = pw, s->h = ph;
    else memset(&s->box, 0, sizeof s->box);  // v3.82 FX: (a refused file keeps no box)
    if (r == PVLR_OK && kind == PVLK_COLD && LogQuota(&g_pvQLens, 20)) {  // v3.82 FX: the lens preview's anchor (each opening reads it again)
        static int s_last = -1;
        const int key = s->box.ok ? (int)(s->box.x0 ^ s->box.y0 << 12 ^ s->box.n << 20) | 1 : 0;
        if (key != s_last) {
            s_last = key;
            if (s->box.ok)
                Log("screen effects: the Otherworld Lens preview: the picture's ghost at x %u-%u y %u-%u (%u pixels): the lens on her, she fades with the veil",
                    s->box.x0, s->box.x1, s->box.y0, s->box.y1, s->box.n);
            else
                Log("screen effects: the Otherworld Lens preview: the cold layer has no ghost to aim at (%u pixel(s)): the fixed centre", s->box.n);
        }
    }
    if (r == PVLR_OK && kind == PVLK_COLD)  // v3.61 PV361: the page's line (a long PreviewImage name: cut)
        _snprintf_s(g_pvColdName, sizeof g_pvColdName, _TRUNCATE, "%s", PvBaseName(path));
    if (g_pvLayLast[pic][kind] != r + 1 + shipped * PVLR_N && LogQuota(&g_pvQLay, 40)) {  // (once a state: each opening reads the file again)
        g_pvLayLast[pic][kind] = r + 1 + shipped * PVLR_N;
        if (r == PVLR_MISSING)
            LogV("screen effects: the picture's %s layer %s: no file (%s)", kPvlKind[kind], path, look);
        else if (r == PVLR_OK)
            Log("screen effects: the picture's %s layer %s: used (%ux%u, %u KB)%s", kPvlKind[kind], path, pw, ph, kb,
                shipped ? " (the shipped set's: your picture is the same shot)" : "");
        else
            Log("screen effects: the picture's %s layer %s: not used: %s (%s)", kPvlKind[kind], path, kPvlWhy[r], look);
    }
    return s->tex;
}

// ---------------------------------------------------------------- v3.61 PV361: the cold layer (Thermal without the ghosts)
static void PvColdRelease(void)  // a pause's filled-in ghosts let go (an older device's: forgotten)
{
    if (g_pvColdTex && g_pvColdDev == DEV) {
        __try {
            ((Release_t)VT(g_pvColdTex, VT_RELEASE))(g_pvColdTex);
        } __except (EXCEPTION_EXECUTE_HANDLER) {
        }
    }
    g_pvColdTex = NULL, g_pvColdDev = NULL, g_pvColdW = g_pvColdH = 0, g_pvColdSeq = -1;
}
// the filled-in pixels (w x h BGRX, 0 = keep) -> a MANAGED A8R8G8B8 texture: opaque where filled, transparent elsewhere
static void *PvColdTexMake(void *dev, const PvlU32 *px, UINT w, UINT h)
{
    struct { int pitch; BYTE *bits; } lr;
    void *t = NULL;
    UINT y, x;
    if (FAILED(((SpCreateTex_t)VT(dev, SPV_CREATETEX))(dev, w, h, 1, 0, 21 /*A8R8G8B8*/, 1 /*MANAGED*/, &t)) || !t) return NULL;
    if (FAILED(((SpLock_t)VT(t, 16))(t, 0, &lr, NULL, 0))) {
        ((Release_t)VT(t, VT_RELEASE))(t);
        return NULL;
    }
    for (y = 0; y < h; ++y) {
        DWORD *row = (DWORD *)(lr.bits + (size_t)y * (size_t)lr.pitch);
        for (x = 0; x < w; ++x) {
            const PvlU32 p = px[(size_t)y * w + x];
            row[x] = p ? (p & 0x00FFFFFFu) | 0xFF000000u : 0u;
        }
    }
    ((SpUnlock_t)VT(t, 17))(t, 0);
    return t;
}
// PVCL_PAUSE: this pause's ghosts filled in, made at the first Thermal frame of its page (the pause picture and the ghosts
// alone read back once, shrunk as F7's picture: at most 1280 x 720) and kept for this pause. NULL: none (tried once a pause)
static void *PvColdPause(void *dev, UINT *pw, UINT *ph)
{
    UINT cw = 0, ch = 0, gw = 0, gh = 0;
    DWORD *pic = NULL, *ghost = NULL;
    PvlU32 *out = NULL;
    size_t masked = 0;
    const char *why = NULL;
    LARGE_INTEGER t0, t1, qf;
    if (g_pvColdDev == dev && g_pvColdSeq == g_fxPausePicSeq) {  // (made, or tried, for this pause)
        *pw = g_pvColdW, *ph = g_pvColdH;
        return g_pvColdTex;
    }
    PvColdRelease();
    g_pvColdDev = dev, g_pvColdSeq = g_fxPausePicSeq;
    QueryPerformanceFrequency(&qf);
    QueryPerformanceCounter(&t0);
    if (!ShPauseTex(dev, g_fxPausePicSeq, &cw, &ch) || (int)cw != g_pvGhost.w || (int)ch != g_pvGhost.h)
        why = "the pause picture is not the ghosts' size";
    else if ((pic = PvReadBack(dev, &g_shPause, &cw, &ch)) == NULL || (ghost = PvReadBack(dev, &g_pvGhost, &gw, &gh)) == NULL)
        why = "they could not be read back";
    else if (gw != cw || gh != ch)
        why = "the two read backs differ in size";
    else if ((out = (PvlU32 *)malloc((size_t)cw * ch * 4)) == NULL || !PvcMake((const PvlU32 *)pic, (const PvlU32 *)ghost, (int)cw, (int)ch, out, &masked))
        why = "no memory to fill them in";
    else if (!masked)
        why = "no ghost pixel in the picture";
    else if ((g_pvColdTex = PvColdTexMake(dev, out, cw, ch)) == NULL)
        why = "the texture could not be made";
    else
        g_pvColdW = cw, g_pvColdH = ch;
    QueryPerformanceCounter(&t1);
    if (LogQuota(&g_pvQCold, 40)) {
        const double ms = qf.QuadPart ? (double)(t1.QuadPart - t0.QuadPart) * 1000.0 / (double)qf.QuadPart : 0.0;
        if (why) Log("screen effects: the pause's ghosts not filled in for Thermal's preview: %s (%.1f ms)", why, ms);
        else Log("screen effects: the pause's ghosts filled in for Thermal's preview: %u pixel(s) of %ux%u (%.1f %%), %.1f ms", (unsigned)masked,
                 cw, ch, 100.0 * (double)masked / ((double)cw * ch), ms);
    }
    if (pic) free(pic);
    if (ghost) free(ghost);
    if (out) free(out);
    *pw = g_pvColdW, *ph = g_pvColdH;
    return g_pvColdTex;
}
// the cold texture over the whole frame, aspect-filled as the picture under it (FxBackdropC / FxDrawPic): its filled pixels
// replace the picture's, the rest is transparent. 1 = drawn. v3.82 FX: alpha (0..1) on the filled pixels (the lens veil)
static int PvColdDraw(void *dev, void *tex, UINT pw, UINT ph, float alpha)
{
    const DWORD c = (DWORD)(LvClamp01(alpha) * 255.0f + 0.5f) << 24 | 0x00FFFFFFu;
    FxSaved sv;
    float w, h, a, b, u0 = 0, v0 = 0, u1 = 1, v1 = 1;
    if (!FxSave(dev, &sv, 0)) return 0;
    FxBase(dev);
    w = FxW(), h = FxH(), a = w / h, b = (float)pw / (float)ph;
    if (b > a) u0 = 0.5f - 0.5f * a / b, u1 = 1.0f - u0;
    else v0 = 0.5f - 0.5f * b / a, v1 = 1.0f - v0;
    ((SpSetDW_t)VT(dev, SPV_SETPS))(dev, 0);
    ((SpSetDW_t)VT(dev, SPV_SETVS))(dev, 0x144);
    ((SpSetTSS_t)VT(dev, SPV_SETTSS))(dev, 0, 1 /*COLOROP*/, 2 /*SELECTARG1*/);
    ((SpSetTSS_t)VT(dev, SPV_SETTSS))(dev, 0, 2 /*COLORARG1*/, 2 /*TEXTURE*/);
    ((SpSetTSS_t)VT(dev, SPV_SETTSS))(dev, 0, 4 /*ALPHAOP*/, 4 /*MODULATE*/);  // v3.82 FX: texture x diffuse (was SELECTARG1)
    ((SpSetTSS_t)VT(dev, SPV_SETTSS))(dev, 0, 5 /*ALPHAARG1*/, 2 /*TEXTURE*/);
    ((SpSetTSS_t)VT(dev, SPV_SETTSS))(dev, 0, 6 /*ALPHAARG2*/, 0 /*DIFFUSE*/);
    FxSampler(dev, tex, 0, 0);
    PvBlend(dev, 5 /*SRCALPHA*/, 6 /*INVSRCALPHA*/);
    FxRect(dev, c, 0, 0, w, h, u0, v0, u1, v1);
    FxRestore(dev, &sv);
    return 1;
}
// screenfx.inc FxBackdropC (where 0: the Effects page, right after its picture; back = PVB_*) and FxBackdropFrame (where 1:
// a pause frame whose filter changed in Options, right after the clean pause picture; PVB_PAUSE): under Thermal Vision the
// picture's ghosts filled in, before the filter pass (preview_sim.h PvColdWanted)
static void PvColdOver(int where, int back)
{
    void *dev = DEV, *tex = NULL;
    UINT pw = 0, ph = 0;
    const int f = where ? FxCurLook() : PvPageFilter();  // v3.86 PV: the page's filter
    const int pic = back == PVB_STOCKPIC || back == PVB_PICTURE;
    // v3.82 FX: the lens preview (where 0, the page): the lens On and alive -> her .cold box anchors it; the veil not failed ->
    // she fades with the in-game curve along the page's distance cycle (post_sim.h LnPreviewDist)
    const int lensOn = where == 0 && !PvPageEnv() && g_ppOn && !g_ppDead && !g_ppFailed[PPE_LENS] && g_pp[PPE_LENS] == PPL_ON;
    const int veil = lensOn && !g_veFail;
    float alpha = 1.0f, drawn = 1.0f;
    int what;
    if (where == 0) {
        const float now = FxSecs();
        drawn = veil ? PvVeilStep(&g_pvVeil, now, LnPreviewDist(now)) : 1.0f;
        g_pvVeilDrawn = drawn, g_pvVeilFrame = g_fxFrame, g_pvVeilBox.ok = 0, g_pvVeilBoxPic = -1;
        if (lensOn && back == PVB_PAUSE && g_lnSnapSeq >= 0 && g_lnSnapSeq == g_fxPausePicSeq)  // Live, paused: the capture's centre
            g_pvLnU = g_lnSnapU, g_pvLnV = g_lnSnapV, g_pvLnK = g_lnSnapK, g_pvLnFrame = g_fxFrame;
    }
    if (!dev || g_pvColdOff) return;
    what = PvColdWanted(back, f == FXF_THERMAL, g_pvSeq >= 0 && g_pvSeq == g_fxPausePicSeq && (g_pvHave & PVL_GHOST) && g_pvGhost.tex);
    if (what == PVCL_NONE && lensOn && pic) what = PVCL_PIC;  // v3.82 FX: the lens needs her box (and the veil her layer)
    if (what == PVCL_PIC) alpha = PvColdAlpha(f == FXF_THERMAL, veil, drawn);  // v3.82 FX: Thermal 1; the veil 1 - vis
    if (what == PVCL_NONE) return;
    __try {
        if (what == PVCL_PIC) {
            tex = PvLayGet(dev, back == PVB_PICTURE, PVLK_COLD);
            pw = g_pvColdLay.w, ph = g_pvColdLay.h;
            if (tex && lensOn && g_pvColdLay.box.ok && pw && ph) {  // v3.82 FX: the lens on her (mapped again only at a new size / box)
                const float sw = FxW(), sh = FxH();
                const PvlBox *const b = &g_pvColdLay.box;
                if (g_pvLnMap.sw != sw || g_pvLnMap.sh != sh || g_pvLnMap.pw != (int)pw || g_pvLnMap.ph != (int)ph || g_pvLnMap.x0 != (int)b->x0 ||
                    g_pvLnMap.y0 != (int)b->y0 || g_pvLnMap.x1 != (int)b->x1 || g_pvLnMap.y1 != (int)b->y1) {
                    g_pvLnMap.sw = sw, g_pvLnMap.sh = sh, g_pvLnMap.pw = (int)pw, g_pvLnMap.ph = (int)ph;
                    g_pvLnMap.x0 = (int)b->x0, g_pvLnMap.y0 = (int)b->y0, g_pvLnMap.x1 = (int)b->x1, g_pvLnMap.y1 = (int)b->y1;
                    g_pvLnMap.ok = PvPicToScreen(b->au, b->av, (float)pw, (float)ph, sw, sh, &g_pvLnMap.u, &g_pvLnMap.v);
                }
                if (g_pvLnMap.ok) g_pvLnU = g_pvLnMap.u, g_pvLnV = g_pvLnMap.v, g_pvLnK = 1.0f, g_pvLnFrame = g_fxFrame;
                if (veil) g_pvVeilBox = *b, g_pvVeilBoxPic = back == PVB_PICTURE;  // Spirit Vision's glow box (PvPageDraw)
            }
        } else {
            tex = PvColdPause(dev, &pw, &ph);
        }
        if (tex && pw && ph && alpha >= PV_ALPHA_MIN && PvColdDraw(dev, tex, pw, ph, alpha) && (f == FXF_THERMAL || what == PVCL_PAUSE))
            g_pvColdDrew = g_fxFrame, g_pvColdWhat = what;  // v3.82 FX: the page's line names Thermal's hiding only (the veil's comes and goes)
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        g_pvColdOff = 1;
        g_pvVeilBox.ok = 0;
        PvLaySlotFree(&g_pvColdLay);
        LogAnomaly("screen effects", "the preview's cold layer (Thermal Vision / the lens preview without the picture's ghosts) faulted: off for this session");
    }
}

// ---------------------------------------------------------------- v3.60 PV360: the user's own set (F7)
// a file of a set: k 0 the picture itself, PVLK_HEAT / PVLK_SPIRIT its layers (PvlPath). 1 = fits
static int PvSetPath(const char *pic, int k, char *out, size_t n)
{
    if (!pic[0]) return 0;
    if (!k) return strcpy_s(out, n, pic) == 0;
    return PvlPath(pic, k, out, n);
}
static int PvExists(const char *p) { return p[0] && GetFileAttributesA(p) != INVALID_FILE_ATTRIBUTES; }
// a picture file by its header and size (pvmine_sim.h PvmPicCheck); PVMH_*
static int PvPicFileState(const char *path, PvlU32 *w, PvlU32 *h, PvlU32 *stamp)
{
    unsigned char hdr[128];
    DWORD got = 0, hi = 0, lo, e;
    HANDLE f;
    if (w) *w = 0;
    if (h) *h = 0;
    if (stamp) *stamp = 0;
    if (!path[0]) return PVMH_MISSING;
    f = CreateFileA(path, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, NULL, OPEN_EXISTING, 0, NULL);
    if (f == INVALID_HANDLE_VALUE) {
        e = GetLastError();
        return e == ERROR_FILE_NOT_FOUND || e == ERROR_PATH_NOT_FOUND ? PVMH_MISSING : PVMH_READ;
    }
    lo = GetFileSize(f, &hi);
    if (lo == INVALID_FILE_SIZE && GetLastError() != NO_ERROR) {
        CloseHandle(f);
        return PVMH_READ;
    }
    if (!ReadFile(f, hdr, sizeof hdr, &got, NULL)) got = 0;
    CloseHandle(f);
    return PvmPicCheck(hdr, got, (unsigned long long)hi << 32 | lo, w, h, stamp);
}
// the layer file of kind beside pic fits that picture (w x h, its stamp): PvlCheck's whole check
static int PvLayFits(const char *pic, int kind, PvlU32 w, PvlU32 h, PvlU32 stamp)
{
    char p[MAX_PATH];
    unsigned char *buf = NULL;
    HANDLE f;
    DWORD sz, got = 0;
    int r = PVLR_MISSING;
    if (!PvlPath(pic, kind, p, sizeof p)) return 0;
    f = CreateFileA(p, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL);
    if (f == INVALID_HANDLE_VALUE) return 0;
    sz = GetFileSize(f, NULL);
    if (sz != INVALID_FILE_SIZE && sz >= PVL_HDR && (size_t)sz <= PvlMaxBytes(PVL_MAX_PIX, 1)) buf = (unsigned char *)malloc(sz);
    if (buf) {
        if (ReadFile(f, buf, sz, &got, NULL) && got == sz) r = PvlCheck(buf, sz, (PvlU32)kind, w, h, stamp);
        free(buf);
    }
    CloseHandle(f);
    return r == PVLR_OK;
}
// src copied to dst (a temp file renamed over it); 1 = done
static int PvCopyTo(const char *src, const char *dst)
{
    char tmp[MAX_PATH];
    if (_snprintf_s(tmp, sizeof tmp, _TRUNCATE, "%s.tmp", dst) < 0) return 0;
    if (CopyFileA(src, tmp, FALSE) && MoveFileExA(tmp, dst, MOVEFILE_REPLACE_EXISTING)) return 1;
    DeleteFileA(tmp);
    return 0;
}
static const char *PvLayWord(int bits)  // the layer files of a set (bit 1 << PVLK_*)
{
    const int h = (bits >> PVLK_HEAT) & 1, s = (bits >> PVLK_SPIRIT) & 1;
    if ((bits >> PVLK_DEPTH) & 1) return "with its layer files, the depth included";  // v3.86 PV (step C writes one)
    if ((bits >> PVLK_COLD) & 1)  // v3.61 PV361: + the cold layer
        return h && s ? "with its heat, spirit and cold layer files" : h ? "with its heat and cold layer files" :
               s ? "with its spirit and cold layer files" : "with its cold layer file";
    return h && s ? "with its heat and spirit layer files" : h ? "with its heat layer file" : s ? "with its spirit layer file" : "no layer files";
}
// the stock texture and its layer let go (the picture changed: made again when the page asks)
static void PvStockRelease(void)
{
    if (g_pvStockTex && g_pvStockDev == DEV) {
        __try {
            ((Release_t)VT(g_pvStockTex, VT_RELEASE))(g_pvStockTex);
        } __except (EXCEPTION_EXECUTE_HANDLER) {
        }
    }
    g_pvStockTex = NULL, g_pvStockW = g_pvStockH = 0, g_pvStockFailed = 0, g_pvStockLogged = 0;
    if (!g_pvLay.pic) PvLaySlotFree(&g_pvLay);  // (the stock picture's layer: read again for the new picture)  // v3.61 PV361: a slot
    if (!g_pvColdLay.pic) PvLaySlotFree(&g_pvColdLay);  // v3.61 PV361: its cold layer too
    PvFogFree();  // v3.86 PV: its depth and fog maps too
    memset(g_pvLayLast[0], 0, sizeof g_pvLayLast[0]);
}
// which picture "the stock picture" is: yours while usable, else the shipped one (PvStockPick). force: the file changed
// (F7): its texture is made again even under the same name. why: the line when the choice changes (NULL: the start)
static void PvStockChoose(int force, const char *why)
{
    PvStockIn in;
    const char *path;
    int kind, changed;
    in.mine = PvPicFileState(g_pvMinePath, NULL, NULL, NULL);
    in.mineBad = g_pvMineBad;
    in.shipped = PvExists(g_pvShipPath);
    kind = PvStockPick(&in);
    path = kind == PVK_MINE ? g_pvMinePath : g_pvShipPath;
    changed = kind != g_pvStockKind || !PvSamePath(path, g_pvStockPath);
    if (changed || force) {
        PvStockRelease();
        strcpy_s(g_pvStockPath, sizeof g_pvStockPath, path);
    }
    if (why && changed && g_pvStockKind >= 0 && LogQuota(&g_pvQMine, 60))
        Log("screen effects: the stock picture is now %s: %s (%s)", kPvkName[kind], kind == PVK_NONE ? "no file: SH4 Refined's own scene" :
            PvBaseName(path), why);
    g_pvStockKind = kind;
    g_pvStockHave = kind != PVK_NONE;
    if (in.mine != g_pvMineLast) {  // (a change of the user's picture: one line; no set at all says nothing)
        char p[MAX_PATH];
        int orphan = 0;
        if (in.mine == PVMH_MISSING)
            orphan = (PvlPath(g_pvMinePath, PVLK_HEAT, p, sizeof p) && PvExists(p) ? 1 << PVLK_HEAT : 0) |
                     (PvlPath(g_pvMinePath, PVLK_SPIRIT, p, sizeof p) && PvExists(p) ? 1 << PVLK_SPIRIT : 0);
        if ((in.mine != PVMH_OK && in.mine != PVMH_MISSING) || orphan) {
            if (LogQuota(&g_pvQMine, 60))
                Log("screen effects: your preview picture %s is not used: %s%s: %s", PvBaseName(g_pvMinePath), kPvmWhy[in.mine],
                    orphan ? (orphan == 6 ? " (its heat and spirit layer files lie there alone)" : orphan & 2 ? " (its heat layer file lies there alone)" :
                              " (its spirit layer file lies there alone)") : "",
                    in.shipped ? "the shipped picture instead" : "SH4 Refined's own scene instead (no shipped picture either)");
        }
        g_pvMineLast = in.mine;
    }
}
// PvInstall: F7's shot of the last session that was never let go (the game closed while F7 was held, or a crash) and
// temp files of the set: removed
static void PvMineLeftovers(void)
{
    const char *const pics[3] = { g_pvMineNewPath, g_pvMinePath, g_pvMineOldPath };
    char p[MAX_PATH], t[MAX_PATH];
    int i, k, n = 0;
    for (i = 0; i < 3; ++i)
        for (k = 0; k < PVL_SET_N; ++k) {  // v3.61 PV361: PVL_SET_N (+ .cold)
            if (!PvSetPath(pics[i], k, p, sizeof p)) continue;
            if (!i && DeleteFileA(p)) ++n;
            if (_snprintf_s(t, sizeof t, _TRUNCATE, "%s.tmp", p) >= 0 && DeleteFileA(t)) ++n;
        }
    if (n) Log("screen effects: F7: %d file(s) of an unfinished shot or copy removed (%s, temp files): the game closed before it was in place",
               n, PV_MINE_NEW_FILE);
}
// PvInstall (once: the marker [ScreenEffects] PreviewMineV=360): v3.59's F7 set in PreviewImage becomes the user's set
static void PvMineMigrate(void)
{
    char m[16], src[MAX_PATH], dst[3][MAX_PATH];
    PvMigIn in;
    PvlU32 w = 0, h = 0;
    int r, k, ok = 1, copied = 0, w2;
    memset(&in, 0, sizeof in);
    if (!g_pvMinePath[0]) return;
    in.marked = PvIniRaw("PreviewMineV", m, sizeof m) && !strcmp(m, PV_MINE_MARK);
    in.iniOk = !g_iniFallback;
    for (k = 0; k < 3; ++k)
        if (PvSetPath(g_pvMinePath, k, dst[k], MAX_PATH) && PvExists(dst[k])) in.mineAny = 1;
    in.reserved = PvWriteRefused(g_fxPrevPath, 0);
    in.prevPic = PvPicFileState(g_fxPrevPath, &w, &h, &in.stamp);
    if (in.prevPic == PVMH_OK && in.stamp && !in.reserved) {
        in.heatOk = PvLayFits(g_fxPrevPath, PVLK_HEAT, w, h, in.stamp);
        in.spiritOk = PvLayFits(g_fxPrevPath, PVLK_SPIRIT, w, h, in.stamp);
    }
    r = PvMigrate(&in);
    if (r == PVMG_DONE) return;
    if (r == PVMG_WAIT) {
        Log("screen effects: your own preview set: not looked for in PreviewImage: %s", kPvmgWhy[r]);
        return;
    }
    if (r == PVMG_COPY) {  // the picture first, then its fitting layers (one stamp: a half copy never pairs wrong files)
        for (k = 0; k < 3 && ok; ++k) {
            if (k && !(k == PVLK_HEAT ? in.heatOk : in.spiritOk)) continue;
            ok = PvSetPath(g_fxPrevPath, k, src, sizeof src) && PvSetPath(g_pvMinePath, k, dst[k], MAX_PATH) && PvCopyTo(src, dst[k]);
            if (ok) copied |= 1 << k;
        }
        if (!ok) {
            const DWORD e = GetLastError();
            for (k = 0; k < 3; ++k)
                if (copied & 1 << k) DeleteFileA(dst[k]);
            Log("screen effects: your F7 picture %s could not be copied to %s (error %lu): nothing kept; tried again at the next start",
                PvBaseName(g_fxPrevPath), PV_MINE_FILE, e);
            return;
        }
    }
    w2 = PvIniWrite("PreviewMineV", PV_MINE_MARK);
    if (r == PVMG_COPY)
        Log("screen effects: your F7 picture %s (stamp %08lX, %s) is now your own preview set %s (copied once, v3.60; %s stays "
            "PreviewImage)%s", PvBaseName(g_fxPrevPath), (unsigned long)in.stamp, PvLayWord(copied), PV_MINE_FILE, PvBaseName(g_fxPrevPath),
            w2 ? "" : "; the marker PreviewMineV=" PV_MINE_MARK " could not be written (not copied again: the set is there)");
    else
        LogV("screen effects: your own preview set: nothing copied from %s: %s (the marker PreviewMineV=%s %s)",
             g_fxPrevPath[0] ? PvBaseName(g_fxPrevPath) : "PreviewImage", in.prevPic != PVMH_OK && r == PVMG_NONE ? kPvmWhy[in.prevPic] :
             kPvmgWhy[r], PV_MINE_MARK, w2 ? "written" : "NOT written");
}
// F7's shot let go: SH4Refined_preview_mine_new.* in place as the user's set (the picture first, then each layer; a layer
// the shot has not: the old one of that name removed)
static void PvMineCommit(void)
{
    char np[PVL_SET_N][MAX_PATH], mp[PVL_SET_N][MAX_PATH];  // v3.61 PV361: PVL_SET_N (+ .cold)
    int k, ok, lay = 0;
    DWORD e = 0;
    g_pvPend = 0;
    for (k = 0; k < PVL_SET_N; ++k)
        if (!PvSetPath(g_pvMineNewPath, k, np[k], MAX_PATH) || !PvSetPath(g_pvMinePath, k, mp[k], MAX_PATH)) return;
    ok = MoveFileExA(np[0], mp[0], MOVEFILE_REPLACE_EXISTING) != 0;
    if (!ok) e = GetLastError();
    for (k = 1; k < PVL_SET_N; ++k) {  // v3.61 PV361: PVL_SET_N (+ .cold)
        if (!ok) {
            DeleteFileA(np[k]);
        } else if (PvExists(np[k])) {
            if (MoveFileExA(np[k], mp[k], MOVEFILE_REPLACE_EXISTING)) lay |= 1 << k;
            else DeleteFileA(np[k]), DeleteFileA(mp[k]);  // (the old one does not fit the new picture's stamp anyway)
        } else {
            DeleteFileA(mp[k]);  // (the old shot's layer)
        }
    }
    if (!ok) {
        DeleteFileA(np[0]);
        QsSay("Preview picture not saved", 0);
        if (LogQuota(&g_pvQMine, 60))
            Log("screen effects: F7: the shot could not be put in place as %s (error %lu): your set stays as it was", PV_MINE_FILE, e);
        return;
    }
    g_pvMineBad = 0;  // (a new file: tried again)
    g_pvMineLast = -1;
    PvStockChoose(1, "F7");
    QsSay(g_pvPendOwn & 1 ? "Preview picture saved (with its fog)" : g_pvPendOwn & 2 ? "Preview picture saved (with its blur)" :  // v3.86 PV2
          g_pvPendShadow == PVSS_OFF ? "Preview picture saved (Shadows Off)" : "Preview picture saved", 1);  // v3.61 PV361 (issue 7)
    if (LogQuota(&g_pvQMine, 60))
        Log("screen effects: F7: your preview picture is in place: %s (%ux%u, %s); Preview Stock and Live's title menu show it", PV_MINE_FILE,
            g_pvPendW, g_pvPendH, PvLayWord(lay));
}
static int PvBits(int b) { int n = 0; for (; b; b &= b - 1) ++n; return n; }  // v3.61 PV361: the files of a set's bits
static void PvMineDiscard(void)  // F7's waiting shot dropped (held 2 s)
{
    char p[MAX_PATH];
    int k;
    g_pvPend = 0;
    for (k = 0; k < PVL_SET_N; ++k)  // v3.61 PV361: PVL_SET_N (+ .cold)
        if (PvSetPath(g_pvMineNewPath, k, p, sizeof p)) DeleteFileA(p);
}
// F7 held 2 s: the user's set moved aside to SH4Refined_preview_mine_old.* (one backup, one set), the shipped picture shows
static void PvMineClear(int dropped)
{
    char mp[PVL_SET_N][MAX_PATH], op[PVL_SET_N][MAX_PATH];  // v3.61 PV361: PVL_SET_N (+ .cold)
    int k, had = 0, moved = 0, failed = 0;
    for (k = 0; k < PVL_SET_N; ++k) {
        if (!PvSetPath(g_pvMinePath, k, mp[k], MAX_PATH) || !PvSetPath(g_pvMineOldPath, k, op[k], MAX_PATH)) return;
        if (PvExists(mp[k])) had |= 1 << k;
    }
    if (!(had & 1)) {  // (no picture of yours: an older backup stays as it is; layer files alone are of no use: removed)
        for (k = 1; k < PVL_SET_N; ++k)  // v3.61 PV361: PVL_SET_N (+ .cold)
            if (had & 1 << k) DeleteFileA(mp[k]);
        QsSay("No picture of yours to remove", 1);
        if (LogQuota(&g_pvQMine, 60))
            Log("screen effects: F7 held %u s: you have no preview picture of your own%s: the %s shows", PV_HOLD_MS / 1000u,
                dropped ? " (the shot just taken dropped)" : "", g_pvStockKind == PVK_SHIPPED ? "shipped picture" : "SH4 Refined's own scene");
        return;
    }
    for (k = 0; k < PVL_SET_N; ++k) {  // v3.61 PV361: PVL_SET_N (+ .cold)
        if (!(had & 1 << k)) {
            DeleteFileA(op[k]);  // (an older backup's file of this kind: not this set's)
        } else if (MoveFileExA(mp[k], op[k], MOVEFILE_REPLACE_EXISTING)) {
            moved |= 1 << k;
        } else {  // v3.60 V360-004: never delete a file whose move failed (it would be in neither set); the picture's failure stops the clear
            failed |= 1 << k;
            if (k == 0) break;  // (its layers stay beside it: the set stays whole)
        }
    }
    if (failed & 1) g_pvMineBad = 1;  // (the picture is still there: not shown this session)
    PvStockChoose(1, "F7 held");
    QsSay(g_pvStockKind == PVK_SHIPPED ? "Shipped preview picture back" : "Your preview picture removed", 1);
    if (LogQuota(&g_pvQMine, 60))
        Log("screen effects: F7 held %u s: your preview picture set moved aside to %s (%d of %d file(s)%s%s): the %s shows", PV_HOLD_MS / 1000u,
            PV_MINE_OLD_FILE, PvBits(moved), PvBits(had),  // v3.61 PV361: PvBits (+ .cold)
            failed ? "; some could not be moved or removed" : "", dropped ? "; the shot just taken dropped" : "",
            g_pvStockKind == PVK_SHIPPED ? "shipped picture" : g_pvStockKind == PVK_MINE ? "old picture (it could not be moved)" :
            "SH4 Refined's own scene (no shipped picture)");
}
// screenfx.inc FxPreviewKeyFrame: F7's working picture ("" = F7 saves nothing)
static const char *PvF7Path(void) { return g_pvMineNewPath; }
static void PvF7Pressed(void) { PvKeyPress(&g_pvKey, GetTickCount()); }  // the press (play): the hold starts
// v3.62 PV362: the game's real-time shadows in this frame (PVSS_*): F7 / the first-pause capture, at the scene slot
// 0x4EFBFD, after the 3D phase's shadow composite (v3.61 PV361's PvF7Shot block, now shared)
static int PvShotShadowNow(void)
{
    int on = 1, kept = 0;
    __try {
        on = ShRealOn(), kept = ShStockShadowsHere();
    } __except (EXCEPTION_EXECUTE_HANDLER) {
    }
    return PvShotShadows(g_shOn, g_shFrameSeen == g_fxFrame, on, kept);
}
// v3.62 PV362: screenfx.inc FxPrevWrite (every picture written, at the scene slot): its record of the game's own shadows,
// "PVSH" + the state in its DDS header (bytes 40..47); the page draws none over a picture that has them
static void PvShadowTag(unsigned char *hdr)
{
    PvsdTagWrite(hdr, PvShotShadowNow());
    PvvTagWrite(hdr, PvvOwnBits());  // v3.86 PV2: "PVFG" + whether this frame's fog / depth of field is in it (bytes 48..55)
}
// FxPreviewKeyFrame, after the shot: ok = its picture written (SH4Refined_preview_mine_new.dds): its layers beside it, then
// it waits for the key to be let go (PvF7Hold)
static void PvF7Shot(int ok, int due, UINT ow, UINT oh)
{
    if (!ok) {
        InterlockedExchange(&g_pvF7Frame, -10);
        QsSay("Preview picture not saved", 0);
        if (LogQuota(&g_pvQF7, 40))
            Log("screen effects: F7: no picture saved (the frame could not be read back, or %s could not be written: see above)", PV_MINE_NEW_FILE);
        return;
    }
    PvF7Layers(due, ow, oh);
    g_pvPend = 1, g_pvPendW = ow, g_pvPendH = oh;
    {   // v3.61 PV361 (issue 7): the game's real-time shadows in this frame (the composite runs before this scene slot)
        static volatile LONG s_q;
        g_pvPendOwn = PvvOwnBits();  // v3.86 PV2
        g_pvPendShadow = PvShotShadowNow();  // v3.62 PV362: one helper (FxPrevWrite's record too)
        if (LogQuota(&s_q, 40)) Log("screen effects: F7: real-time shadows in this picture: %s", kPvssWord[g_pvPendShadow]);
    }
}
// PvFrameEnd, every frame while F7 is held or a shot waits
static void PvF7Hold(void)
{
    int down, act;
    if (!g_pvKey.held && !g_pvPend) return;
    down = g_pvKey.held && g_fxKeyVk && (GetAsyncKeyState(g_fxKeyVk) & 0x8000) != 0 && GetForegroundWindow() == g_hwnd;
    act = PvKeyStep(&g_pvKey, down, g_pvPend, GetTickCount());
    if (act == PVKA_CLEAR) {
        const int dropped = g_pvPend;
        g_pvF7Armed = 0;  // (a press still armed for its frame: dropped too)
        InterlockedExchange(&g_pvF7Frame, -10);
        if (g_pvPend) PvMineDiscard();
        PvMineClear(dropped);
    } else if (act == PVKA_DISCARD) {
        PvMineDiscard();
    } else if (act == PVKA_COMMIT) {
        PvMineCommit();
    }
}
// the backdrop's name in the page's lines (the stock picture says whose it is)
static const char *PvBackName(int back)
{
    if (back == PVB_STOCKPIC && g_pvStockKind == PVK_MINE) return "your picture (" PV_MINE_FILE ")";
    return back >= 0 && back < PVB_N ? kPvBack[back] : "?";
}
// FxBackdropC: what the page shows (PVB_*) and its picture (the pause's, the stock one or PreviewImage); each file is
// loaded only when it decides (preview_sim.h PvBackNeeds*). v3.58 PV358: by Preview (v3.56: PreviewScene, no pause)
// v3.72 PVF: by a given Preview value (PvBackPickMode): the picture fade's fade-out picks the old value's picture again
static int PvBackPickMode(void *dev, int mode, void **tex, UINT *pw, UINT *ph, int *pause)
{
    PvBackIn in;
    void *pt = NULL, *st = NULL, *it = NULL;
    int back;
    memset(&in, 0, sizeof in);
    *tex = NULL, *pw = *ph = 0, *pause = 0;
    in.mode = mode;  // v3.72 PVF (was g_pvMode)
    in.sceneOk = !g_pvSceneFails;
    // v3.91 DROW: a paused picture with the darkness in it cannot show the Darkness row's steps: its page takes the still picture instead
    // v3.119.0 DKBACK: and every page when it was taken darker than Medium without a light of her own
    if (PvBackNeedsPause(in.mode) && !PvPicNoBack(PvPageLp() == LP_FXSETUP) && (pt = FxPauseTex(dev)) != NULL) in.pausePic = 1;  // v3.22.0: the paused scene (Live)
    if (PvBackNeedsStock(in.mode, in.pausePic) && (st = PvStockLoad(dev)) != NULL) in.stockOk = 1;
    if (PvBackNeedsPicture(in.mode, in.pausePic, in.stockOk) && (it = FxPrevLoad(dev)) != NULL) in.picture = 1;
    back = PvBackdrop(&in);
    if (back == PVB_PAUSE) *tex = pt, *pw = g_fxPauseTexW, *ph = g_fxPauseTexH, *pause = 1;
    if (back == PVB_PAUSE && PvvPick(dev)) *tex = PvvPicTex(pw, ph);  // v3.86 PV2
    else if (back == PVB_STOCKPIC) *tex = st, *pw = g_pvStockW, *ph = g_pvStockH;
    else if (back == PVB_PICTURE) *tex = it, *pw = g_fxPrevW, *ph = g_fxPrevH;
    return back;
}
static int PvBackPick(void *dev, void **tex, UINT *pw, UINT *ph, int *pause) { return PvBackPickMode(dev, g_pvMode, tex, pw, ph, pause); }
static int PvModeNow(void) { return g_pvMode; }  // v3.72 PVF: screenfx.inc (the fade remembers the value its picture came from)
// v3.58 PV358: an Effects page (or Shadows) opened with Preview Off: one line an opening of that page
static void PvOffNote(int lp)
{
    static volatile LONG s_q;
    if (lp == g_pvOffNoted || !LogQuota(&s_q, 40)) return;
    g_pvOffNoted = lp;
    Log("screen effects: the Effects page's preview: off (Preview Off) over the game's own menu background (page %d)", lp);
}
// v3.59 PV359 (QA 11; the session: Live's title menu shows the stock picture too): the Shadows page (shadows.inc ShBackdrop /
// ShMode / ShPreviewDraw / ShDarkDesc). The split demonstration only over a live paused game's own shadow (Live); any
// other backdrop is a still picture, shown alone as the Effects page picks it (PvBackPick: Stock the stock picture; Live
// the pause picture, the stock picture, PreviewImage; else SH4 Refined's scene): no split line, no drawn figure.
static int PvShLive(void) { return PvShPage(g_pvMode, 1) == PVSH_SPLIT; }  // the split may show (Live; ShMode's previewOn)
static int PvShStillDrew(void) { return g_pvShDrew == g_fxFrame; }  // this frame's backdrop is the still picture alone: the text panels only
// ShBackdrop (0x526A53, the Shadows page, no paused scene's shadow to split): the still picture alone; 1 = drawn (the
// hallway is skipped)
static int PvShStillBack(void *dev)
{
    void *tex = NULL;
    UINT pw = 0, ph = 0;
    int pause = 0, back = PVB_STOCK, drawn = 0;
    __try {
        back = PvBackPick(dev, &tex, &pw, &ph, &pause);
        if (back == PVB_SCENE) drawn = PvSceneDraw(dev);
        else if (back != PVB_OFF && back != PVB_STOCK && tex && pw && ph) FxDrawPic(dev, tex, pw, ph), drawn = 1;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        drawn = 0;
    }
    if (drawn) PvShadowOver(back);  // v3.62 PV362 (QA 14 / Issue 1): a still picture's bodies' shadows at Edge / Darkness (guarded inside)
    if (!drawn) back = PVB_STOCK;
    if ((g_fxFrame - g_pvShSeen > 2 || g_fxFrame < g_pvShSeen || back != g_pvShWhat) && LogQuota(&g_pvQSh, 40))  // (once an opening)
        Log("screen effects: the Shadows page's preview: Preview %s: the still picture alone: %s (the split shadows only over a paused "
            "game, Live)", kPvModeName[(unsigned)g_pvMode < PVM_N ? g_pvMode : PVM_DEFAULT],
            PvBackName(back));  // v3.60 PV360: yours / the shipped one
    g_pvShWhat = back, g_pvShSeen = g_fxFrame;
    g_pvShDrew = drawn ? g_fxFrame : -1;
    return drawn;
}
static void PvBackNote(int back)
{
    g_pvBack = back;
    g_pvBackFrame = g_fxFrame;
}
// v3.61 DF361: dof.inc's preview depth (DofPicBand): what FxBackdropC drew this frame (DFPB_*) and, for a picture, its file
// and size (the stock picture: yours or the shipped one; PreviewImage). The paused scene has its own depth map (DOFV_SCENE)
static int PvDofBack(const char **picPath, UINT *pw, UINT *ph)
{
    const int back = g_pvBackFrame == g_fxFrame ? g_pvBack : -1;
    *picPath = NULL, *pw = *ph = 0;
    if (back == PVB_STOCKPIC) *picPath = g_pvStockPath, *pw = g_pvStockW, *ph = g_pvStockH;
    else if (back == PVB_PICTURE) *picPath = g_fxPrevPath, *pw = g_fxPrevW, *ph = g_fxPrevH;
    if (back == PVB_PAUSE && PvvFresh() && PvvCodesNow(DEV, pw, ph)) return *picPath = PvvName(), DFPB_PIC;  // v3.86 PV2: its true depth
    return back == PVB_STOCKPIC || back == PVB_PICTURE ? DFPB_PIC : back == PVB_SCENE ? DFPB_SCENE : DFPB_CARD;
}
// v3.61 DF361: the title scene's figure (its opaque triangles, screen pixels: x y pairs into xy); its vertex count
static int PvDofFigure(float *xy, int maxV)
{
    int i, n = g_pvScene.built ? g_pvScene.nFig : 0;
    if (n > maxV) n = maxV;
    n -= n % 3;
    for (i = 0; i < n; ++i) xy[2 * i] = g_pvScene.fig[i].x, xy[2 * i + 1] = g_pvScene.fig[i].y;
    return n;
}

// ================================================================ v3.62 PV362: the bodies' shadows drawn on a still picture
// USER_FEEDBACK_v361 QA 14 / Issue 1 (staging/v362_feedback/w4_preview/PLAN.md; the pure rules: pvshadow_sim.h). A still
// picture backdrop (the stock picture: yours or the shipped one; PreviewImage) gets its bodies' shadows from its heat
// layer, drawn right after the picture and its cold layer, before depth of field, bloom, the noise and the filter (the
// game's order: the shadow composite runs in the 3D phase, before every effect), on the Effects pages and the Shadows page:
// - the map (PvsdBuild: each standing body's silhouette laid on the floor from its feet, the light above and behind the
//   camera) is built on the CPU once a picture (DofPicHeatMask reads the heat layer as the page checks it) and kept as a
//   MANAGED texture while a page that shows it is open;
// - each frame it is laid into a mask target in the darkness colour (the game's mask: colour and alpha = TEXTUREFACTOR,
//   the last one play drew; stage 1's before any) and composited as play's shadows are: Stock the two stock copies at the
//   Darkness byte, Soft the blur chain and ShCompose at c1 (shadows.inc), so Edge and Darkness follow live;
// - none when the game's Shadows are Off, when the picture recorded the game's own shadows (F7 / the first-pause capture
//   write "PVSH" + the state in its DDS header: PvShadowTag), or when its heat layer holds no standing body.
// The paused scene (Live) holds the game's own shadows (or the split on the Shadows page): never drawn over.
typedef struct {
    void *tex, *dev;            // the map: MANAGED A8R8G8B8, white, alpha 255 where the shadow lies; its device
    int tried, layerOk, casters, rec;  // built for this picture; its heat layer fit; its casters; its record (PVSS_* / PVSD_NOREC)
    UINT w, h;
    DWORD stamp;
    float ms;
    char path[MAX_PATH];
    PvsdInfo info;
} PvSdT;
static PvSdT g_pvSd;
static int g_pvSdOff, g_pvSdFails;  // a fault, or 3 failed draws in a row: off for the session (g_pvSdMask: above)
static int g_pvSdWhyWas = -1;      // the reason last logged (PVSDW_*; a change: one line)
static LONG g_pvSdDrew = -1;       // the frame it drew in (the Effects page's line)
static volatile LONG g_pvQSd;
// the map released (no page shows it, another picture, an older device's: forgotten)
static void PvSdFree(void)
{
    if (g_pvSd.tex && g_pvSd.dev == DEV) {
        __try {
            ((Release_t)VT(g_pvSd.tex, VT_RELEASE))(g_pvSd.tex);
        } __except (EXCEPTION_EXECUTE_HANDLER) {
        }
    }
    memset(&g_pvSd, 0, sizeof g_pvSd);
}
// the coverage (w x h bytes) as a MANAGED A8R8G8B8 texture: white, its alpha the coverage; NULL: not made
static void *PvSdTex(void *dev, const unsigned char *cov, UINT w, UINT h)
{
    void *t = NULL;
    struct { int pitch; BYTE *bits; } lr;
    UINT x, y;
    if (FAILED(((SpCreateTex_t)VT(dev, SPV_CREATETEX))(dev, w, h, 1, 0, 21 /*A8R8G8B8*/, 1 /*MANAGED*/, &t)) || !t) return NULL;
    if (FAILED(((SpLock_t)VT(t, 16))(t, 0, &lr, NULL, 0))) {
        ((Release_t)VT(t, VT_RELEASE))(t);
        return NULL;
    }
    for (y = 0; y < h; ++y) {
        DWORD *row = (DWORD *)(lr.bits + (size_t)y * (size_t)lr.pitch);
        for (x = 0; x < w; ++x) row[x] = (DWORD)cov[(size_t)y * w + x] << 24 | 0xFFFFFFu;
    }
    ((SpUnlock_t)VT(t, 17))(t, 0);
    return t;
}
// the map for the picture at path (pw x ph, as its texture was made): its record, its heat layer, the build; one line
static void PvSdBuild(void *dev, const char *path, UINT pw, UINT ph)
{
    unsigned char hdr[128], *body = NULL, *cov = NULL;
    int *work = NULL;
    DWORD got = 0;
    PvlU32 fw = 0, fh = 0, stamp = 0;
    HANDLE f;
    LARGE_INTEGER t0, t1, qf;
    PvSdFree();
    g_pvSd.dev = dev, g_pvSd.tried = 1, g_pvSd.w = pw, g_pvSd.h = ph, g_pvSd.rec = PVSD_NOREC;
    strcpy_s(g_pvSd.path, sizeof g_pvSd.path, path);
    QueryPerformanceFrequency(&qf);
    QueryPerformanceCounter(&t0);
    f = CreateFileA(path, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL);
    if (f != INVALID_HANDLE_VALUE) {
        if (ReadFile(f, hdr, sizeof hdr, &got, NULL)) {
            stamp = PvlPicStamp(hdr, got, &fw, &fh);
            g_pvSd.rec = PvsdTagRead(hdr, got);
        }
        CloseHandle(f);
    }
    if (stamp && (fw != pw || fh != ph)) stamp = 0;  // (the file changed since its texture was made: no layer fits)
    g_pvSd.stamp = stamp;
    if (g_pvSd.rec != PVSS_DRAWN && stamp && pw >= 16 && ph >= 16 && (unsigned long long)pw * ph <= PVL_MAX_PIX) {
        body = DofPicHeatMask(path, pw, ph, stamp);  // dof.inc: the heat layer checked as the page's own (PvlCheck), as a body mask
        g_pvSd.layerOk = body != NULL;
        if (body && (cov = (unsigned char *)malloc((size_t)pw * ph)) != NULL &&
            (work = (int *)malloc(PvsdWorkInts((int)pw, (int)ph) * sizeof(int))) != NULL)
            g_pvSd.casters = PvsdBuild(body, (int)pw, (int)ph, PVSD_LEN, PVSD_LEAN, work, cov, &g_pvSd.info);
        if (g_pvSd.casters > 0 && g_pvSd.info.lit > 0) g_pvSd.tex = PvSdTex(dev, cov, pw, ph);
    }
    free(body), free(cov), free(work);
    QueryPerformanceCounter(&t1);
    g_pvSd.ms = qf.QuadPart ? (float)((double)(t1.QuadPart - t0.QuadPart) * 1000.0 / (double)qf.QuadPart) : 0.0f;
    if (LogQuota(&g_pvQSd, 40)) {
        const PvsdInfo *i = &g_pvSd.info;
        Log("screen effects: the preview's drawn shadows for %s (%ux%u): record %s; heat layer %s; %d bod%s, %d casting (the tallest "
            "%d tall, feet at row %d); shadow %d texels at %d..%d x %d..%d%s; %.1f ms", PvBaseName(path), pw, ph,
            g_pvSd.rec == PVSD_NOREC ? "none (taken before v3.62)" : kPvssWord[g_pvSd.rec], g_pvSd.rec == PVSS_DRAWN ? "not read" :
            g_pvSd.layerOk ? "used" : "none usable", i->blobs, i->blobs == 1 ? "y" : "ies", g_pvSd.casters, i->bodyH, i->footY, i->lit,
            i->x0, i->x1, i->y0, i->y1, g_pvSd.casters > 0 && i->lit > 0 && !g_pvSd.tex ? " (its texture could not be made)" : "",
            g_pvSd.ms);
    }
}
// the map into the mask target in the darkness colour tf, then composited over the back buffer at Edge / Darkness (as
// shadows.inc ShPreviewDraw's right half, over the whole width). 1 = drawn
static int PvSdDraw(void *dev, UINT pw, UINT ph, DWORD tf)
{
    void *rt = NULL, *ds = NULL;
    FxSaved sv;
    const int edge = g_shOn ? ShEdgeGet() : SH_STOCK, pct = g_shOn ? ShDarkPct() : 100;
    const int w = (int)FxW(), h = (int)FxH();
    const float a = (float)w / (float)h, b = (float)pw / (float)ph;
    float u0 = 0, v0 = 0, u1 = 1, v1 = 1;
    int ok = 0, made = 0;
    if (w < 2 * SH_RT_MIN || h < 2 * SH_RT_MIN || !FxSave(dev, &sv, 3)) return 0;
    if (b > a) u0 = 0.5f - 0.5f * a / b, u1 = 1.0f - u0;  // aspect-filled as FxBackdropC / FxDrawPic draw the picture
    else v0 = 0.5f - 0.5f * b / a, v1 = 1.0f - v0;
  // v3.75 G2-N04: a fault here was caught by PvShadowOver, past the restore and the two releases below; now they run on
  // every exit (an AddRef'd back buffer / depth surface left would fail the next device Reset)
  __try {
    if (FAILED(((GetSurf_t)VT(dev, VT_GETRT))(dev, &rt))) rt = NULL;
    if (FAILED(((GetSurf_t)VT(dev, SHV_GETDS))(dev, &ds))) ds = NULL;
    if (rt && PvRtMake(dev, &g_pvSdMask, w, h, 21 /*A8R8G8B8*/, "drawn shadows' mask", &made) && ShTarget(dev, &g_pvSdMask, ds)) {
        ((Clear_t)VT(dev, VT_CLEAR))(dev, 0, NULL, 1 /*TARGET*/, 0, 1.0f, 0);
        FxBase(dev);
        ((SpSetRS_t)VT(dev, SPV_SETRS))(dev, 168 /*COLORWRITEENABLE*/, 0xF);
        ((SpSetRS_t)VT(dev, SPV_SETRS))(dev, 27 /*ALPHABLENDENABLE*/, 0);
        ((SpSetDW_t)VT(dev, SPV_SETVS))(dev, 0x144);
        ((SpSetDW_t)VT(dev, SPV_SETPS))(dev, 0);
        ((SpSetTSS_t)VT(dev, SPV_SETTSS))(dev, 0, 1 /*COLOROP*/, 2 /*SELECTARG1*/);
        ((SpSetTSS_t)VT(dev, SPV_SETTSS))(dev, 0, 2 /*COLORARG1*/, 0 /*DIFFUSE*/);
        ((SpSetTSS_t)VT(dev, SPV_SETTSS))(dev, 0, 4 /*ALPHAOP*/, 4 /*MODULATE*/);
        ((SpSetTSS_t)VT(dev, SPV_SETTSS))(dev, 0, 5 /*ALPHAARG1*/, 2 /*TEXTURE*/);
        ((SpSetTSS_t)VT(dev, SPV_SETTSS))(dev, 0, 6 /*ALPHAARG2*/, 0 /*DIFFUSE*/);
        FxSampler(dev, g_pvSd.tex, 0, 0);  // linear: the picture's texels eased over the screen's (as the picture itself)
        FxRect(dev, tf, 0.0f, 0.0f, (float)w, (float)h, u0, v0, u1, v1);  // colour and alpha = the darkness, x the coverage
        ok = ShTargetBack(dev, rt, ds, &sv.vp);
        if (ok) {
            void *const mask = g_pvSdMask.tex;
            const ShPlan *pl = NULL;
            if (edge != SH_STOCK && !g_shFailed && (pl = ShPlanFor(edge, w, h)) != NULL && ShShaders(dev) && ShChainReady(dev, pl)) {
                int fail = SHF_NONE;
                void *low = ShRunChain(dev, mask, pl, (float)ShTfAlpha(tf) / 255.0f, ds, &fail);
                if (!ShTargetBack(dev, rt, ds, &sv.vp)) ok = 0;
                else if (low) {  // at the Darkness (c1 read back at a new value, as the Shadows page's split)
                    const int due = ShC1Key(ShTfAlpha(tf), pct) != g_shC1Key[0];
                    float got = -1.0f;
                    if (due) ShPxCheck(dev, 0, tf, pct);
                    ok = ShCompose(dev, pl, low, tf, (float)w, (float)h, -1e9f, 1e9f, 7, pct, due ? &got : NULL);
                    if (ok && due) ShC1Note(0, tf, pct, got);
                } else ok = 0;
            } else {  // Stock (or Soft off for the session): the game's two copies at the Darkness byte
                int by;
                const unsigned s8 = ShStockByte(ShTfAlpha(tf), pct, &by);
                ShComposeStock(dev, mask, (float)w, (float)h, -1e9f, 1e9f, s8, by);
            }
        }
    } else if (rt) {
        ShTargetBack(dev, rt, ds, &sv.vp);  // (ShTarget failed: the game's target and viewport stay set)
    }
  } __except (EXCEPTION_EXECUTE_HANDLER) {
    ok = 0, g_pvSdOff = 1;  // (as PvShadowOver's own handler)
    LogAnomaly("screen effects", "the preview's drawn shadows faulted: off for this session");
  }
    FxRestore(dev, &sv);
    ((Viewport_t)VT(dev, FXV_SETVP))(dev, &sv.vp);
    if (rt) ((Release_t)VT(rt, VT_RELEASE))(rt);
    if (ds) ((Release_t)VT(ds, VT_RELEASE))(ds);
    return ok;
}
// screenfx.inc FxBackdropC (the Effects pages, right after the picture and PvColdOver) and PvShStillBack (the Shadows page's
// still picture): back = the backdrop drawn (PVB_*); only a still picture with a file gets the drawn shadows
static void PvShadowOver(int back)
{
    void *dev = DEV;
    const char *path = NULL;
    UINT pw = 0, ph = 0;
    int why;
    if (!dev) return;
    if (back == PVB_STOCKPIC) path = g_pvStockPath, pw = g_pvStockW, ph = g_pvStockH;
    else if (back == PVB_PICTURE) path = g_fxPrevPath, pw = g_fxPrevW, ph = g_fxPrevH;
    if (!path || !path[0] || !pw || !ph) return;  // (the paused scene holds the game's own; SH4 Refined's scene, the hallway: none)
    BgPush(BGC_SHADOW);
    __try {
        int memOk, failed, casters;
        ShDevCheck(dev);
        PvDevCheck(dev);
        if (!g_pvSd.tried || g_pvSd.dev != dev || g_pvSd.w != pw || g_pvSd.h != ph || strcmp(g_pvSd.path, path)) {
            if (g_pvSd.dev != dev) memset(&g_pvSd, 0, sizeof g_pvSd);  // (an older device's texture went with it)
            PvSdBuild(dev, path, pw, ph);
        }
        casters = g_pvSd.info.lit > 0 ? g_pvSd.casters : 0;
        // v3.75 G2-N01: + !g_shOn: the mask target is DEFAULT pool and its only release before a Reset (PvBeforeReset) is
        // called from shadows.inc's reset hook, which is in only with g_shOn; without it the mask is never made
        failed = g_pvSdOff || !g_shOn || (casters > 0 && !g_pvSd.tex);
        memOk = g_pvSdMask.tex != NULL || ShKeepTargets(ShVaMarginMb());
        why = PvsdWhy(failed, ShRealOn(), g_pvSd.rec, g_pvSd.layerOk, casters, memOk);
        if (why == PVSDW_DRAW) {
            if (PvSdDraw(dev, pw, ph, PvsdTf(g_shLastTf))) {
                g_pvSdDrew = g_fxFrame, g_pvSdFails = 0;
            } else if (!g_pvSdOff && ++g_pvSdFails >= 3) {  // v3.75 G2-N04: + !g_pvSdOff (a fault already said so)
                g_pvSdOff = 1;
                Log("screen effects: the preview's drawn shadows could not be drawn 3 times in a row: off for this session");
            }
        }
        if (why != g_pvSdWhyWas && LogQuota(&g_pvQSd, 40))
            Log("screen effects: the preview's drawn shadows over %s: %s%s", PvBackName(back), kPvsdWhy[why], why == PVSDW_DRAW ?
                " (Effects > Shadows: Edge and Darkness as in play, live; the light above and behind the camera)" :
                why == PVSDW_FAILED && !g_shOn ? " (SH4 Refined's shadow hooks are not in: no drawn shadows without them)" : "");  // v3.75 G2-N01
        g_pvSdWhyWas = why;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        g_pvSdOff = 1;
        LogAnomaly("screen effects", "the preview's drawn shadows faulted: off for this session");
    }
    BgPop();
}
// the layer of the filter over the filtered picture (pw x ph, aspect-filled as FxDrawPic): Thermal keyed, Spirit added
// v3.82 FX: box (not NULL, ok): the added layer in up to 5 quads, her (dilated) box at inner (the lens veil's vis), the rest at 1
static int PvLayerDraw(void *dev, void *tex, UINT pw, UINT ph, int key, const PvlBox *box, float inner)
{
    FxSaved sv;
    float w, h, a, b, u0 = 0, v0 = 0, u1 = 1, v1 = 1;
    int keyed = 0;
    if (!tex || !pw || !ph || !FxSave(dev, &sv, 2)) return 0;
    FxBase(dev);
    w = FxW(), h = FxH(), a = w / h, b = (float)pw / (float)ph;
    if (b > a) u0 = 0.5f - 0.5f * a / b, u1 = 1.0f - u0;
    else v0 = 0.5f - 0.5f * b / a, v1 = 1.0f - v0;
    ((SpSetDW_t)VT(dev, SPV_SETVS))(dev, 0x144);
    FxSampler(dev, tex, 0, 0);
    if (key && PvKeyShader(dev)) {  // pass 1: the world x (1 - sat(8 L)) where the layer has a body
        float c[2][4] = { { 0.299f, 0.587f, 0.114f, 0.0f }, { 1.0f, 1.0f, 1.0f, 1.0f } };
        ((FxPsc_t)VT(dev, FXV_SETPSC))(dev, 0, c, 2);
        ((SpSetDW_t)VT(dev, SPV_SETPS))(dev, g_pvPsKey);
        PvBlend(dev, 1 /*ZERO*/, 3 /*SRCCOLOR*/);
        FxRect(dev, 0xFFFFFFFFu, 0, 0, w, h, u0, v0, u1, v1);
        keyed = 1;
    }
    ((SpSetDW_t)VT(dev, SPV_SETPS))(dev, 0);  // pass 2: + the layer
    ((SpSetTSS_t)VT(dev, SPV_SETTSS))(dev, 0, 1 /*COLOROP*/, 2 /*SELECTARG1*/);
    ((SpSetTSS_t)VT(dev, SPV_SETTSS))(dev, 0, 2 /*COLORARG1*/, 2 /*TEXTURE*/);
    PvBlend(dev, 2 /*ONE*/, 2 /*ONE*/);
    if (!key && box && box->ok && box->w == pw && box->h == ph) {  // v3.82 FX: Spirit Vision over a veiled victim (added: colour x vis = alpha)
        PvBoxQuad q[5];
        const int nq = PvBoxQuads(box, PVLB_DILATE, w, h, q);
        const DWORD g = (DWORD)(LvClamp01(inner) * 255.0f + 0.5f), cin = 0xFF000000u | g << 16 | g << 8 | g;
        int i;
        ((SpSetTSS_t)VT(dev, SPV_SETTSS))(dev, 0, 1 /*COLOROP*/, 4 /*MODULATE*/);
        ((SpSetTSS_t)VT(dev, SPV_SETTSS))(dev, 0, 3 /*COLORARG2*/, 0 /*DIFFUSE*/);
        for (i = 0; i < nq; ++i)
            if (!q[i].inner || g) FxRect(dev, q[i].inner ? cin : 0xFFFFFFFFu, q[i].x0, q[i].y0, q[i].x1, q[i].y1, q[i].u0, q[i].v0, q[i].u1, q[i].v1);
        if (!nq) FxRect(dev, 0xFFFFFFFFu, 0, 0, w, h, u0, v0, u1, v1);  // (never expected: an ok box always splits)
    } else {
        FxRect(dev, 0xFFFFFFFFu, 0, 0, w, h, u0, v0, u1, v1);
    }
    FxRestore(dev, &sv);
    return keyed || !key ? 1 : 2;
}
static int PvSceneLayer(void *dev, int heat)  // the title scene's own heat / spirit, after the filter
{
    FxSaved sv;
    int ok;
    if (!g_pvScene.built || !FxSave(dev, &sv, 0)) return 0;
    FxBase(dev);
    PvUntex(dev);
    if (heat) {
        PvBlend(dev, 5 /*SRCALPHA*/, 6 /*INVSRCALPHA*/);
        ok = PvList(dev, g_pvScene.heat, g_pvScene.nHeat);
    } else {
        PvSceneSpirit(&g_pvScene, g_gvBloodOn, FxPulse());
        PvBlend(dev, 2 /*ONE*/, 2 /*ONE*/);
        ok = PvList(dev, g_pvScene.spirit, g_pvScene.nSpirit);
        ok = PvFireDraw(dev) && ok;
    }
    FxRestore(dev, &sv);
    return ok;
}
#include "pvfog.inc"  // v3.86 PV: the Fog rows over a still picture (PvFogOver, PvFogFrameEnd)
#include "pvlive.inc"  // v3.86 PV2: Preview Live: the frame kept before its fog and blur
static void PvPageNote(int lay, int f, int how)
{
    const int fsNow = PvFsNow();  // v3.60 FQ360: the strength in use (the floor)
    const int cold = g_pvColdDrew == g_fxFrame;  // v3.61 PV361
    const int left = f == 0 && PvPageEnv() ? (int)g_fx[FX_FILTER] : 0;  // v3.86 PV: an Environment page: the filter it leaves out
    const int key = (cold ? 1 + g_pvColdWhat : 0) << 24 | (PvPageEnv() ? 1 << 23 : 0) | fsNow << 20 | lay << 16 | f << 8 | (g_pvBackFrame == g_fxFrame ? g_pvBack + 1 : 0) << 4 | how;  // v3.58 PV358: + the strength  // v3.61 PV361: + the cold layer
    char what[288];  // v3.61 PV361: + the cold layer's words (was 160)
    if (key == g_pvNoteKey || !LogQuota(&g_pvQPage, 60)) return;
    g_pvNoteKey = key;
    if (g_pvBackFrame == g_fxFrame && g_pvBack == PVB_OFF) return;  // v3.58 PV358: PvOffNote says it
    if (lay == PVP_PAUSE_HEAT)
        sprintf_s(what, sizeof what, " with the pause's heat layer (%d bod%s, %d footprint(s)%s)", g_pvBodies, g_pvBodies == 1 ? "y" : "ies",
                  g_pvPrints, how == 2 ? "; added: no key shader" : "");
    else if (lay == PVP_PAUSE_SPIRIT)
        sprintf_s(what, sizeof what, " with the pause's spirit layer (%d ghost(s), %d soul fire(s), %d aura sprite(s))", g_pvGhosts, g_pvFires, g_pvAuras);
    else if (lay == PVP_SCENE_HEAT || lay == PVP_SCENE_SPIRIT)
        sprintf_s(what, sizeof what, " with %s", kPvPage[lay]);
    else if (lay == PVP_PIC_HEAT || lay == PVP_PIC_SPIRIT) {  // v3.59 PV359: the F7 set's layer file
        char p[MAX_PATH];
        if (!PvlPath(g_pvLay.pic ? g_fxPrevPath : g_pvStockPath, lay == PVP_PIC_HEAT ? PVLK_HEAT : PVLK_SPIRIT, p, sizeof p)) p[0] = 0;
        sprintf_s(what, sizeof what, " with %s (%s)", kPvPage[lay], PvBaseName(p));
    } else
        what[0] = 0;
    if (cold) {  // v3.61 PV361: the cold layer drawn under the filter this frame (the picture's ghosts hidden); cut, never overrun
        const size_t used = strlen(what);
        _snprintf_s(what + used, sizeof what - used, _TRUNCATE, "%sits ghosts hidden (%s)", used ? ", " : " with ",
                    g_pvColdWhat == PVCL_PAUSE ? "the pause's ghosts filled in" : g_pvColdName);
    }
    if (PvPageEnv() && !f)  // v3.86 PV: the Environment pages' plain picture
        Log("screen effects: the Effects page's preview: plain (Environment%s%s%s) over %s%s", left > 0 && left < FX_FILTERS ? ": the filter " : "",
            left > 0 && left < FX_FILTERS ? kFxName[FX_FILTER][left] : "", left > 0 && left < FX_FILTERS ? " left out" : "",
            g_pvBackFrame == g_fxFrame && g_pvBack >= 0 && g_pvBack < PVB_N ? PvBackName(g_pvBack) : "the paused scene (the pause menu)", what);
    else
        Log("screen effects: the Effects page's preview: %s over %s%s%s%s", kFxName[FX_FILTER][f >= 0 && f < FX_FILTERS ? f : 0],
        g_pvBackFrame == g_fxFrame && g_pvBack >= 0 && g_pvBack < PVB_N ? PvBackName(g_pvBack) : "the paused scene (the pause menu)", what,  // v3.60 PV360: PvBackName
        how == 0 && lay != PVP_NONE ? " (the layer could not be drawn)" : "",
        f > 0 && fsNow != PVS_HIGH ? (fsNow == PVS_LOW ? " (Filter Strength Low)" : fsNow == PVS_MEDIUM ? " (Filter Strength Medium)" :
                                      " (Filter Strength Ultra)") : "");  // v3.58 PV358  // v3.60 FQ360: the strength in use
}
// where 0: the Effects page (FxBackdropFilter, after FxPass(0)); 1: a pause frame over the frozen copy whose filter was
// changed in Options (FxBackdropFrame, after FxPass(3); the clean pause picture is its backdrop)
static void PvPageDraw(int where)
{
    void *dev = DEV;
    const int f = where ? (int)g_fx[FX_FILTER] : PvPageFilter();  // v3.86 PV: the page's filter
    PvPageIn in;
    UINT pw = 0, ph = 0;
    int lay, how = 1;
    void *lt = NULL;  // v3.59 PV359: the picture's layer
    if (!dev) return;
    memset(&in, 0, sizeof in);
    in.thermal = f == FXF_THERMAL, in.spirit = f == FXF_GHOST;
    in.layersSeq = g_pvSeq, in.picSeq = g_fxPausePicSeq;
    in.haveHeat = (g_pvHave & PVL_HEAT) != 0, in.haveSpirit = (g_pvHave & PVL_SPIRIT) != 0;
    if (where) in.back = ShPauseTex(dev, g_fxPausePicSeq, &pw, &ph) ? PVB_PAUSE : PVB_STOCK;
    else in.back = g_pvBackFrame == g_fxFrame ? g_pvBack : PVB_STOCK;
    if (!where) {  // v3.59 PV359 (QA 3): the stock picture's / PreviewImage's own layer (F7's set), for Thermal / Spirit Vision
        const int k = PvPicLayerWanted(in.back, in.thermal, in.spirit);
        if (k) {
            __try {
                lt = PvLayGet(dev, in.back == PVB_PICTURE, k);
            } __except (EXCEPTION_EXECUTE_HANDLER) {
                lt = NULL, g_pvLayOff = 1;
                memset(&g_pvLay, 0, sizeof g_pvLay);
                LogAnomaly("screen effects", "loading the picture's %s layer faulted: the picture layers are off for this session", kPvlKind[k]);
            }
            in.picHeat = lt && k == PVLK_HEAT, in.picSpirit = lt && k == PVLK_SPIRIT;
        }
    }
    lay = PvPageLayer(&in);
    __try {
        if (lay == PVP_PAUSE_HEAT) how = PvLayerDraw(dev, g_pvHeat.tex, (UINT)g_pvHeat.w, (UINT)g_pvHeat.h, 1, NULL, 1.0f);
        else if (lay == PVP_PAUSE_SPIRIT) how = PvLayerDraw(dev, g_pvSpirit.tex, (UINT)g_pvSpirit.w, (UINT)g_pvSpirit.h, 0, NULL, 1.0f);
        else if (lay == PVP_SCENE_HEAT || lay == PVP_SCENE_SPIRIT) how = PvSceneLayer(dev, lay == PVP_SCENE_HEAT);
        else if (lay == PVP_PIC_HEAT || lay == PVP_PIC_SPIRIT) {  // v3.59 PV359
            // v3.82 FX: Spirit Vision over a still picture with the lens veil: her glow box at the veil's vis (her box from this frame)
            const int boxed = lay == PVP_PIC_SPIRIT && g_pvVeilFrame == g_fxFrame && g_pvVeilBox.ok && g_pvVeilBoxPic == g_pvLay.pic;
            how = PvLayerDraw(dev, lt, g_pvLay.w, g_pvLay.h, lay == PVP_PIC_HEAT, boxed ? &g_pvVeilBox : NULL, g_pvVeilDrawn);
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        how = 0;
        if (lay == PVP_SCENE_HEAT || lay == PVP_SCENE_SPIRIT) g_pvSceneFails = 1;
        else if (lay == PVP_PIC_HEAT || lay == PVP_PIC_SPIRIT) g_pvLayOff = 1, PvLayFree();  // v3.59 PV359
        else g_pvFails = PV_FAILS_OFF, g_pvSeq = -1, g_pvHave = 0;
        LogAnomaly("screen effects", "the Effects preview's %s faulted: off for this session", kPvPage[lay]);
    }
    if (!where) PvPageNote(lay, f, how);
}
// FxAfterPost (0x55AC29, every frame, after ShFrameEnd): the page's open / close, the pause's end (the targets stay for
// the next pause unless the address space runs low, as the Shadows page's)
static void PvFrameEnd(void)
{
    const int shown = g_fxOn && FxPageShown(), paused = FxGameplay() && (*(volatile int *)0xFD5C20 == 2 || *(volatile int *)0x12E3E2C != 0);
    if (shown != g_pvPageWas) {
        g_pvPageWas = shown;
        if (!shown) g_pvNoteKey = -1, g_pvFireFrame = -10;  // the next opening logs its preview again, a fresh fire
        if (!shown) PvLayFree();  // v3.59 PV359: the picture's layer goes with the page (read again at the next opening)
        if (!shown) PvvTagClear();  // v3.86 PV2
        if (!shown) DofPicFree();  // v3.61 DF361: the preview's picture depth too (dof.inc; made again at the next opening)
        if (shown) PvVeilReset(&g_pvVeil), g_pvLnMap.sw = 0.0f;  // v3.82 FX: the victim starts unseen, the lens centre mapped again
        if (shown) {
            if (!g_pvStockTex && g_pvStockHave <= 0) g_pvStockFailed = 0;  // v3.58 PV358: a file placed since: tried again (an unreadable one is not)
            PvStockChoose(0, "a page opened");  // v3.60 PV360: yours (made, removed or damaged since), else the shipped one (was PvStockCheck)
        }
    }
    PvFogFrameEnd(shown);  // v3.86 PV: the picture's depth and its fog maps go with the page (after its fade)
    PvF7Hold();  // v3.60 PV360: F7 let go: its shot in place; held 2 s: the shipped picture
    {   // v3.62 PV362: the drawn shadows' map and mask go when no page that shows them (Effects, Film Grain, Depth of Field,
        // Shadows) is open; made again at the next opening (a new F7 set is read afresh)
        const int sd = shown || (g_shMenu && ShPageShown());
        if (!sd && g_pvSdPageWas) {
            __try {
                PvSdFree();
                PvRtFree(&g_pvSdMask);
            } __except (EXCEPTION_EXECUTE_HANDLER) {
                memset(&g_pvSdMask, 0, sizeof g_pvSdMask);
            }
            g_pvSdWhyWas = -1;
        }
        g_pvSdPageWas = sd;
    }
    if (g_pvOffNoted >= 0 && g_lpage != g_pvOffNoted && g_pending != g_pvOffNoted) g_pvOffNoted = -1;  // v3.58 PV358: a page left: its Off line again next time
    if (g_pvFsRt.tex && !PvFsNeedsCopy(PvFsNow(), g_fx[FX_FILTER] > 0) && !SkKeepCopy() && !PvFsSketchCopy((int)g_fx[FX_FILTER])) {  // v3.80 E3: + Memo Sketch keeps it  // v3.62 SK362: + the key's flash in  // v3.60 FQ360: the strength in use  // v3.58 PV358: Filter Strength back to High / Ultra (or Filter None): the copy goes
        __try {
            PvRtFree(&g_pvFsRt);
            g_pvFsArmed = -1;
            LogV("screen effects: Filter Strength %s: its plain copy released (the preview's now %.1f MB)", kPvFsName[PvFsNow()], ShMb(g_pvVram));  // v3.60 FQ360
        } __except (EXCEPTION_EXECUTE_HANDLER) {
            memset(&g_pvFsRt, 0, sizeof g_pvFsRt);
        }
    }
    if (g_pvWasPaused && !paused && !shown && (g_pvHeat.tex || g_pvSpirit.tex)) {
        const int margin = ShVaMarginMb();
        if (!ShKeepTargets(margin)) {
            char why[96];
            sprintf_s(why, sizeof why, "the address space has %d MB left, under %d: made again at the next pause", margin, SH_KEEP_MARGIN_MB);
            __try {
                PvFreeAll(why);
            } __except (EXCEPTION_EXECUTE_HANDLER) {
            }
        } else if (!g_pvKeptLogged++) {
            LogV("screen effects: the pause ended: the preview's layers (%.1f MB) are kept for the next pause (the address space has %d MB left)",
                 ShMb(g_pvVram), margin);
        }
    }
    if (g_pvWasPaused && !paused && !shown && g_pvColdTex) PvColdRelease();  // v3.61 PV361: a pause's filled-in ghosts go with it
    PvvPauseTick(paused);  // v3.86 PV2: the frame kept for Live goes with its pause
    g_pvWasPaused = paused;
}

// ================================================================ v3.58 PV358: Filter Strength (the strength's draws)
// FxPass: the look of the filter at Ultra (a copy; High / Low / Medium: the table's own, so High is v3.57's byte for byte)
static int PvFsFam(int f)
{
    if (f == FXF_GHOST) return PVT_GHOST;
    switch (kFxLook[f].tech) {
    case FXT_TONE: return PVT_TONE;
    case FXT_CRT: return PVT_CRT;
    case FXT_VIVID: return PVT_VIVID;
    case FXT_NV: return PVT_NV;
    case FXT_THERMAL: return PVT_THERMAL;
    case FXT_REDREM: return PVT_REDREM;  // v3.80 E2
    case FXT_IRFILM: return PVT_IRFILM;  // v3.80 E2
    case FXT_RUST: return PVT_RUST;      // v3.80 E3
    case FXT_SKETCH: return PVT_SKETCH;  // v3.80 E3
    }
    return PVT_OTHER;  // (Vignette)
}
static int PvFsLookApply(FxLook *L, int f)
{
    PvFsLookV v;
    if (f <= 0 || f >= FX_FILTERS || PvFsFor(f) != PVS_ULTRA) return 0;  // v3.60 FQ360: the strength in use
    v.fam = PvFsFam(f);
    v.mix = L->mix, v.con = L->con, v.bri = L->bri, v.px = L->px, v.vig = L->vig, v.scan = L->scan, v.mask = L->mask;
    v.grain = L->grain, v.flicker = L->flicker;
    if (!PvFsLook(&v, PVS_ULTRA)) return 0;
    L->mix = v.mix, L->con = v.con, L->bri = v.bri, L->px = v.px, L->vig = v.vig, L->scan = v.scan, L->mask = v.mask;
    L->grain = v.grain, L->flicker = v.flicker;
    return 1;
}
static void PvFsConstsApply(int f, float c[][4])
{
    const int fam = f > 0 && f < FX_FILTERS ? PvFsFam(f) : PVT_OTHER, v = PvFsFor(f);  // v3.60 FQ360: the strength in use
    int r, k;
    if (v != PVS_ULTRA) return;
    if (fam == PVT_REDREM) { FxRrConsts(kPvFsK[PVS_ULTRA], c); return; }  // v3.80 E2: orange-reds count too, a little more lift
    if (fam == PVT_IRFILM) { FxIrConsts(kPvFsK[PVS_ULTRA], c); return; }  // v3.80 E2: the matrix x 1.35 from identity
    if (fam == PVT_RUST) { FxRuConsts(kPvFsK[PVS_ULTRA], c); return; }    // v3.81 E4: edges, run-off and the flat darks' reach x 1.35
    if (fam == PVT_SKETCH) { FxMsConsts(kPvFsK[PVS_ULTRA], c); return; }  // v3.81 E4: a lighter wash, ink x 1.15, the paper grain
    for (r = 0; r < FX_NPSC; ++r)
        if (PvFsConstK(fam, v, r))
            for (k = 0; k < 3; ++k) c[r][k] *= kPvFsK[PVS_ULTRA];
}
// FxPass, before the filter's first pass (Low / Medium only): the frame so far into our target (on the GPU, no read back)
static void PvFsGrab(void *dev, int f)
{
    void *rt = NULL;
    FxSurfDesc8 d;
    int made = 0, ok = 0;
    if (!(PvFsNeedsCopy(PvFsFor(f), f > 0) || SkWantsCopy(f) || PvFsSketchCopy(f)) || PvFsLatched(g_pvFsFails) || !dev) return;  // v3.80 E3: + Memo Sketch (every strength)  // v3.62 SK362: + the key's drain  // v3.60 FQ360: the strength in use
    if (!g_shOn) return;  // (no device-reset hook: a DEFAULT-pool target of ours would fail the game's Reset; the filter shows at High)
    __try {
        PvDevCheck(dev);
        if (SUCCEEDED(((GetSurf_t)VT(dev, VT_GETRT))(dev, &rt)) && rt) {
            if (SUCCEEDED(((FxGetDesc_t)VT(rt, 8))(rt, &d)) && (d.fmt == 21 || d.fmt == 22) && d.w >= 64 && d.h >= 64 &&
                PvRtMake(dev, &g_pvFsRt, (int)d.w, (int)d.h, d.fmt, "Filter Strength's plain copy", &made) &&
                SUCCEEDED(((FxCopyRects_t)VT(dev, SHV_COPYRECTS))(dev, rt, NULL, 0, g_pvFsRt.surf, NULL)))
                ok = 1;
            ((Release_t)VT(rt, VT_RELEASE))(rt);
            rt = NULL;  // v3.75 G2-N03: released (the handler below releases it otherwise)
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        ok = 0;
        if (rt) ((Release_t)VT(rt, VT_RELEASE))(rt);  // v3.75 G2-N03: was left AddRef'd (a back-buffer reference fails a Reset)
    }
    g_pvFsArmed = ok ? g_fxFrame : -1;
    if (!ok) {
        g_pvFsFails = PvFsFailStep(g_pvFsFails, 0);  // v3.75 E3-04: in a row (PvFsMix's good draw and a device Reset start again)
        if (LogQuota(&g_pvFsQ, 4))
            Log("screen effects: Filter Strength %s: the plain picture could not be copied (%d of 3%s): this frame shows the filter at High",
                kPvFsName[PvFsFor(f)], g_pvFsFails, g_pvFsFails >= 3 ? "; High for the rest of the session" : "");  // v3.60 FQ360
        else if (g_pvFsFails == PV_FS_LATCH)
            Log("screen effects: Filter Strength: %d plain copies failed in a row: Low / Medium draw as High until the next start", PV_FS_LATCH);
    }
}
// v3.80 E3: MsPass: this frame's plain copy (taken by PvFsGrab at FxPass's start, not yet laid back), NULL: none
static void *PvFsPlain(void) { return g_pvFsArmed == g_fxFrame ? g_pvFsRt.tex : NULL; }
// FxPass after its overlays / GvPass after its edge world (before the hot bodies, the ghosts and the fires): the plain
// picture of this frame back over the filter at 1 - k
static void PvFsMix(void *dev)
{
    FxSaved sv;
    const float a = SkMixAlpha(PvFsMixAlpha(PvFsNow()));  // v3.62 SK362: or the Spirit Vision key's drain (the larger)  // v3.60 FQ360: the strength in use (a special filter: High, no mix)
    if (g_pvFsArmed != g_fxFrame || !dev) return;
    g_pvFsArmed = -1;  // (once: a second pass in this frame takes its own copy)
    if (!(a > 0.0f) || !g_pvFsRt.tex || !FxSave(dev, &sv, 0)) return;
    __try {
        FxBase(dev);
        ((SpSetDW_t)VT(dev, SPV_SETPS))(dev, 0);
        ((SpSetDW_t)VT(dev, SPV_SETVS))(dev, 0x144);
        ((SpSetTSS_t)VT(dev, SPV_SETTSS))(dev, 0, 1 /*COLOROP*/, 2 /*SELECTARG1*/);
        ((SpSetTSS_t)VT(dev, SPV_SETTSS))(dev, 0, 2 /*COLORARG1*/, 2 /*TEXTURE*/);
        ((SpSetTSS_t)VT(dev, SPV_SETTSS))(dev, 0, 4 /*ALPHAOP*/, 2 /*SELECTARG1*/);
        ((SpSetTSS_t)VT(dev, SPV_SETTSS))(dev, 0, 5 /*ALPHAARG1*/, 0 /*DIFFUSE*/);
        FxSampler(dev, g_pvFsRt.tex, 0, 1);  // (point: the copy is the frame's own size)
        PvBlend(dev, 5 /*SRCALPHA*/, 6 /*INVSRCALPHA*/);
        FxRect(dev, (DWORD)(a * 255.0f + 0.5f) << 24 | 0x00FFFFFFu, 0, 0, FxW(), FxH(), 0, 0, 1, 1);
        g_pvFsFails = PvFsFailStep(g_pvFsFails, 1);  // v3.75 E3-04: a whole good frame (copy and mix) ends the run of failures
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        if ((g_pvFsFails = PvFsFailStep(g_pvFsFails, 0)) >= 3 && LogQuota(&g_pvFsQ, 4))
            LogAnomaly("screen effects", "Filter Strength's mix faulted: High for the rest of the session");
    }
    FxRestore(dev, &sv);
}

// ================================================================ v3.58 PV358: the two rows (Effects > Filter Strength, Preview)
// Origin rows of the Screen Effects page (sh4windowmod.c, after the DoF rows); layout.inc places them on Effects (OLS_FSTR /
// OLS_PREVIEW, by their inputs). Texts MSG_V58 + 16 .. 31 (PV358's ids); the value lines come from the plan (vlines.inc
// answers them while the getter answers the row's line); Filter Strength is grey with Filter None (look.inc LKR_FILTER).
enum { PVX_FS_L, PVX_FS_D, PVX_FS_V0, PVX_PV_L = PVX_FS_V0 + PVS_N, PVX_PV_D, PVX_PV_V0, PVX_PV_NOFILE = PVX_PV_V0 + PVM_N,
       PVX_FILTER, PVX_PV_MINE, PVX_PV_SHIP, PVX_PV_LIVEMINE, PVX_N };  // v3.60 PV360: + Stock yours / shipped, Live yours (V58 + 29 .. 31)
typedef char PvTextsFit[PVX_N <= 16 ? 1 : -1];  // PV358's V58 + 16 .. 31
static BYTE g_pvTxt[PVX_N][128];
static DWORD g_pvFsIds[PVS_N], g_pvModeIds[PVM_N];
static int g_pvFilterF = -1;  // the filter whose line + F7 sentence PVX_FILTER holds
static const BYTE *PvText(int id)
{
    const int i = id - (MSG_V58 + 16);
    static const BYTE kEmpty[4] = { 0x00, 0x80, 0xFF, 0xFF };
    return i >= 0 && i < PVX_N && g_pvTxt[i][1] == 0x80 ? g_pvTxt[i] : kEmpty;
}
// v3.60 FQ360: the floor's line, MSG_V60 + 16 .. 31 (FQ360's ids; sh4windowmod.c MsgText asks FqText)
enum { FQX_FS_LOCKED, FQX_N };  // v3.83 FL (E1): the lock's line (was FQX_FS_FLOOR, the High floor's)
typedef char FqTextsFit[FQX_N <= 16 ? 1 : -1];
static BYTE g_fqTxt[FQX_N][128];
static const BYTE *FqText(int id)
{
    const int i = id - (MSG_V60 + 16);
    static const BYTE kEmpty[4] = { 0x00, 0x80, 0xFF, 0xFF };
    return i >= 0 && i < FQX_N && g_fqTxt[i][1] == 0x80 ? g_fqTxt[i] : kEmpty;
}
static void PvTexts(void)
{
    Encode(g_fqTxt[FQX_FS_LOCKED], 128, OLW_FS_LOCKED_ULTRA);  // v3.60 FQ360; v3.83 FL (E1): the lock
    static const char *const kFs[PVS_N] = { OLW_EFFECTS_FILTER_STRENGTH_V_LOW, OLW_EFFECTS_FILTER_STRENGTH_V_MEDIUM,
                                            OLW_EFFECTS_FILTER_STRENGTH_V_HIGH, OLW_EFFECTS_FILTER_STRENGTH_V_ULTRA };
    static const char *const kMode[PVM_N] = { OLW_SETUP_PREVIEW_V_OFF, OLW_SETUP_PREVIEW_V_ON, OLW_SETUP_PREVIEW_V_LIVE };  // v3.77 ON377: the screen word is "On"; the ini word stays Stock (kPvModeName)
    typedef char PvWordsAreIni[PVS_N == 4 && PVM_N == 3 ? 1 : -1];  // (the screen words are the ini words except the middle one: it shows "On", the ini writes and reads "Stock" and also reads "On")
    int v;
    Encode(g_pvTxt[PVX_FS_L], 128, OLW_EFFECTS_FILTER_STRENGTH_L);
    Encode(g_pvTxt[PVX_FS_D], 128, OLW_EFFECTS_FILTER_STRENGTH_D);
    Encode(g_pvTxt[PVX_PV_L], 128, OLW_SETUP_PREVIEW_L);
    Encode(g_pvTxt[PVX_PV_D], 128, OLW_SETUP_PREVIEW_D);
    Encode(g_pvTxt[PVX_PV_NOFILE], 128, OLW_PV_STOCK_NOFILE);
    for (v = 0; v < PVS_N; ++v) Encode(g_pvTxt[PVX_FS_V0 + v], 128, kFs[v]), g_pvFsIds[v] = MSG_V58 + 16 + PVX_FS_V0 + v;
    for (v = 0; v < PVM_N; ++v) Encode(g_pvTxt[PVX_PV_V0 + v], 128, kMode[v]), g_pvModeIds[v] = MSG_V58 + 16 + PVX_PV_V0 + v;
    g_pvFilterF = -1;
    g_pvModeKey = -1;  // v3.60 PV360: the Preview row's own lines made again (PvModeLines)
}
// v3.60 PV360: the Preview row's lines that name the stock picture (yours / the shipped one), with the PreviewKey's number
static void PvModeLines(void)
{
    char s[128];
    const int key = g_fxKeyVk >= VK_F1 && g_fxKeyVk <= VK_F12 ? g_fxKeyVk - VK_F1 + 1 : 0;
    if (key == g_pvModeKey) return;
    g_pvModeKey = key;
    if (key) sprintf_s(s, sizeof s, OLW_PV_STOCK_MINE, key);
    else strcpy_s(s, sizeof s, OLW_PV_STOCK_MINE_NOKEY);
    Encode(g_pvTxt[PVX_PV_MINE], 128, s);
    if (key) sprintf_s(s, sizeof s, OLW_PV_STOCK_SHIPPED, key);
    else strcpy_s(s, sizeof s, OLW_PV_STOCK_SHIPPED_NOKEY);
    Encode(g_pvTxt[PVX_PV_SHIP], 128, s);
    Encode(g_pvTxt[PVX_PV_LIVEMINE], 128, OLW_PV_LIVE_MINE);
}
static void PvFsSet(int v, int save)
{
    if (v < 0 || v >= PVS_N) return;
    InterlockedExchange(&g_pvFs, v);
    if (save && !g_iniFallback) {  // the value, then the marker (a lost marker reads High at the next start: never a v3.15 value)
        static volatile LONG s_q;
        const char *fail = NULL;
        if (!PvIniWrite("FilterStrength", kPvFsName[v])) fail = "the value";
        else if (!g_pvFsMarked && !PvIniWrite("FilterStrengthV", PV_FS_MARK)) fail = "the marker FilterStrengthV (the next start reads High)";
        else g_pvFsMarked = 1;
        if (fail && LogQuota(&s_q, 5))
            Log("screen effects: [ScreenEffects] FilterStrength=%s: %s could not be written to SH4Refined.ini (error %lu): this session only",
                kPvFsName[v], fail, GetLastError());
    }
    LogV("screen effects: Filter Strength %s (Filter %s%s)", kPvFsName[v], kFxName[FX_FILTER][(unsigned)g_fx[FX_FILTER] < FX_FILTERS ? (int)g_fx[FX_FILTER] : 0],
         PvFsNow() != v ? ": in use Ultra, the special filters' lock" : "");  // v3.60 FQ360; v3.83 FL (E1)
}
static void PvModeSet(int v, int save)
{
    if (v < 0 || v >= PVM_N) return;
    g_pvMode = v;
    if (save && !g_iniFallback && !PvIniWrite("Preview", kPvModeName[v])) {
        static volatile LONG s_q;
        if (LogQuota(&s_q, 5))
            Log("screen effects: [ScreenEffects] Preview=%s could not be written to SH4Refined.ini (error %lu): this session only", kPvModeName[v],
                GetLastError());
    }
    g_pvNoteKey = -1, g_pvOffNoted = -1;  // the page logs what it shows now
    LogV("screen effects: Preview %s (the stock picture %s)", kPvModeName[v], g_pvStockHave > 0 ? (g_pvStockKind == PVK_MINE ? "present: yours" :
         "present: the shipped one") : "missing");  // v3.60 PV360: whose
}
static int __cdecl PvFsGet(void) { return PvFsNow(); }  // v3.60 FQ360: the value in use (a special filter: High or Ultra)
static int __cdecl PvModeGet(void) { return (unsigned)g_pvMode < PVM_N ? g_pvMode : PVM_DEFAULT; }
static int __cdecl PvFsIn(BYTE *cfg, int count)
{
    // v3.83 FL (E1): under a locked filter the row is inert (fq_sim.h FqFsLockPick -1): a press buzzes (GreyRowBuzz: once a
    // press; StepValue is not asked, it would play the change sound), nothing is stored; any other filter: every value
    const int locked = PvFsLocked((int)g_fx[FX_FILTER]);
    int v;
    (void)cfg;
    if (locked && g_pvFsFloorOn) return GreyRowBuzz();
    v = FqFsLockPick(StepValue(PvFsGet(), count), locked, g_pvFsFloorOn);
    if (v >= 0) PvFsSet(v, 1);
    return 0;
}
static int __cdecl PvModeIn(BYTE *cfg, int count)
{
    const int v = StepValue(PvModeGet(), count);
    (void)cfg;
    if (v >= 0) PvModeSet(v, 1);
    return 0;
}
static int __cdecl PvFsDesc(void)  // the row's line (vlines.inc: each value's own)
{   // v3.83 FL (E1): a locked filter's row shows Ultra and says it is locked (was v3.60 FQ360's High floor line)
    if (g_pvFsFloorOn && PvFsLocked((int)g_fx[FX_FILTER])) return MSG_V60 + 16 + FQX_FS_LOCKED;
    return MSG_V58 + 16 + PVX_FS_D;
}
// v3.60 PV360: Stock says which picture it shows (yours / the shipped one), Live says yours (its title menu)
static int __cdecl PvModeDesc(void)  // Stock without the file says so; else the row's line (vlines.inc: each value's own)
{
    if (g_pvMode == PVM_STOCK && g_pvStockHave == 0) return MSG_V58 + 16 + PVX_PV_NOFILE;
    if (g_pvMode == PVM_STOCK || (g_pvMode == PVM_LIVE && g_pvStockKind == PVK_MINE && g_pvStockHave > 0)) {  // v3.60 PV360
        PvModeLines();
        return MSG_V58 + 16 + (g_pvMode == PVM_LIVE ? PVX_PV_LIVEMINE : g_pvStockKind == PVK_MINE ? PVX_PV_MINE : PVX_PV_SHIP);
    }
    return MSG_V58 + 16 + PVX_PV_D;
}
static int PvBuildRows(DWORD *rows, int row0)
{
    PvTexts();
    FillRow(rows, PvFsIn, PvFsGet, g_pvFsIds, PVS_N, MSG_V58 + 16 + PVX_FS_L, PvFsDesc);
    FillRow(rows + 7, PvModeIn, PvModeGet, g_pvModeIds, PVM_N, MSG_V58 + 16 + PVX_PV_L, PvModeDesc);
    g_pvRows = 1, g_pvRow0 = row0;
    LogV("screen effects: Filter Strength and Preview are rows %d and %d of the Screen Effects page", row0, row0 + 1);
    return 2;
}
static void PvSnapshot(void) { g_snapPvMode = g_pvMode, g_snapPvFs = g_pvFs; }
static int PvChanged(void) { return g_snapOn && g_pvRows && (g_pvMode != g_snapPvMode || g_pvFs != g_snapPvFs); }
static int PvFxRowChanged(int row)  // -1 = not one of ours
{
    if (!g_pvRows || g_pvRow0 < 0 || row < g_pvRow0 || row > g_pvRow0 + 1) return -1;
    if (!g_snapOn) return 0;
    return row == g_pvRow0 ? g_pvFs != g_snapPvFs : g_pvMode != g_snapPvMode;
}
static void PvDiscard(void)  // "No" at the exit prompt: both back as Options opened (written back)
{
    if (!g_snapOn) return;
    if (g_pvFs != g_snapPvFs) PvFsSet((int)g_snapPvFs, 1);
    if (g_pvMode != g_snapPvMode) PvModeSet((int)g_snapPvMode, 1);
}
// FxDesc3 (the Filter row): its value line + " Press F7 in play for a new preview." only where F7 changes what the page
// shows (Live, outside a pause, no stock picture: PvF7Shows); 0 = the usual line (sh4windowmod.c's, no sentence)
static int PvFilterDesc(int f)
{
    static const char *const kLine[OL_FILTERS] = {  // (sh4windowmod.c's kFilterLine: the plan's value lines)
        OLW_EFFECTS_FILTER_VD_NONE, OLW_EFFECTS_FILTER_VD_CRT, OLW_EFFECTS_FILTER_VD_VIVID, OLW_EFFECTS_FILTER_VD_SEPIA,
        OLW_EFFECTS_FILTER_VD_OLD_FILM, OLW_EFFECTS_FILTER_VD_NIGHT_VISION, OLW_EFFECTS_FILTER_VD_NIGHT_MONO,
        OLW_EFFECTS_FILTER_VD_THERMAL_VISION, OLW_EFFECTS_FILTER_VD_SPIRIT_VISION, OLW_EFFECTS_FILTER_VD_VIGNETTE,  // v3.59 TV359: Thermal Vision
        OLW_EFFECTS_FILTER_VD_RED_REMAINS, OLW_EFFECTS_FILTER_VD_INFRARED_VISION, OLW_EFFECTS_FILTER_VD_RUST,
        OLW_EFFECTS_FILTER_VD_MEMO_SKETCH };  // v3.80 E2 (by filter number)
    const int back = g_fxFrame - g_pvBackFrame <= 2 && g_fxFrame >= g_pvBackFrame ? g_pvBack : -1;
    char s[128], k[48];
    if ((unsigned)f >= OL_FILTERS || g_fxKeyVk < VK_F1 || g_fxKeyVk > VK_F12 || !PvF7Shows(g_pvMode, back)) return 0;
    if (f != g_pvFilterF) {
        sprintf_s(k, sizeof k, OLW_FILTER_F7, g_fxKeyVk - VK_F1 + 1);
        sprintf_s(s, sizeof s, "%s%s", kLine[f], k);
        Encode(g_pvTxt[PVX_FILTER], 128, s);
        g_pvFilterF = f;
    }
    return MSG_V58 + 16 + PVX_FILTER;
}
