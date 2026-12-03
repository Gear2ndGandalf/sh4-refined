// ================================================================ v3.62 MN362: wide menus (ambient sides)
// The user (USER_FEEDBACK_v361, improvement 6): "fix all the menus in the game for widescreen and ultra wide just like we
// are trying to accomplish for cutscenes". Plan, inventory and mock-ups: staging/v362_feedback/w2_menus/PLAN.md and
// mw362_menus_*.png (tools/mw362_mockup.py, from menuwide_sim.h's numbers). Pure rules: menuwide_sim.h (test
// test/menuwide_sim_test.c).
//
// 1. [Window] MenuSides = Ambient (default) / Black (1 / 0 read too). Every full-screen picture that MenuPillars gives
//    black sides (SpriteFill's SPR_PILLARS: memos and letters, the Scrap Book, the item box, the map, puzzle close-ups,
//    Game Over, the results, the opening pictures, the in-game save screen; and the title's Load Game screen, flush
//    0x570584) gets an ambient edge on top of the black: the picture's outer band, mirrored at its edge, stretched over
//    the side and darkened toward the screen edge. A sprite picture is drawn again through the game's own sprite draw
//    (the 565840 trampoline: the game binds its texture and palette) as two strips with the native constants; a
//    batch picture is drawn again through the flush trampoline with a strip batch written over the batch and put back.
//    The black stays underneath, so a strip that is refused (rotated, mirrored, too narrow) leaves v3.61's look.
// 2. [Window] MenuBackdrop = Sides (default) / Stretch (hidden; 1 / 0 read too). The title / Options / Button Config
//    backdrop (the wobbling grid 0x552FA0, flush return 0x553286, in Menus43's world-site list since v1.4) was drawn
//    with the native constants, so its 4:3 picture stretched S times (2.37 x at 32:9). Sides: the picture stays 4:3 in
//    the middle with MenuSides' sides beside it (Black: the same strips at brightness 0, so the grid's own alpha fades
//    them with the picture). Needs MenuPillars=1; a grid drawn into an off-screen target keeps the native set.
// No exe byte is patched here: everything runs inside Menus43's hooks (565840, 564210). Each refusal and each new
// (picture, size) is logged once (bounded), a fault turns the feature off for the start (LogAnomaly).
// v3.63 WS363 (USER_FEEDBACK_v362 QA 3 / QA 6; staging/aspect_research/REPORT.md 0.1 and stage 1, the user's decision of
// 2026-11-29; staging/v363_feedback/w4_wide/PLAN.md):
// - the fix: a batch (the title / Options / Button Config grid, the Load Game screen) is measured in canvas units before
//   the flush adds its GS offset (menuwide_sim.h MwBatchCentre): both strips now land beside the picture (v3.62: no left
//   strip, the right one drawn off the screen, so the paused scene or the title's black showed beside the 4:3 picture);
// - MenuSides defaults to Black (the strips at brightness 0 for the grid, MenuPillars' black elsewhere); v3.62's
//   Ambient look is only the hidden value MenuSides=Ambient; v3.62's own Ambient default moves to Black once
//   (MwSidesMigrate, marker [Window] WideSidesV=363), for CutsceneSides too.
// v3.63 WA363 (staging/aspect_research/REPORT.md stage 2d, the user's approval of 2026-11-29; staging/v363_feedback/
// w7_wideart/PLAN.md): MenuSides = WideArt (the new default): a picture with Wide Art in the pack (<game>\SH4Refined\
// widescreen\) is drawn as one wider picture (wideart.inc, included at the end of this file); a picture without it keeps
// Black's sides above. v3.62's Ambient default moves to WideArt once (MwSidesMigrate; CutsceneSides to Black, as WS363).
// v3.70.1 P3 (staging/options_layout/v3701/WIDESCREEN_WORDS.md "Menus"; the user, 2026-12-03): [Window] MenuSides =
// FullWidth, the new value and the new default (new installs, a missing key; a stored value is kept). The title /
// Options / Button Config backdrop (the wobbling grid, flush return 0x553286: pure art, the Options rows, the title's
// words and every text are drawn by other batches and sprites, 4:3 as before) is drawn ONCE, enlarged to the full
// width, top and bottom cut (MwGridFull: its vertices scaled about the canvas centre by menuwide_sim.h MwFullScale for
// this one flush, then put back; no strips, no Wide Art). The 4:3 clip is armed after it for the rest of the frame
// (WartFullArm: the Options page slide stays inside the 4:3 box, as beside Wide Art), never for the grid's own layers.
// Every other picture keeps Wide Art (memos and letters, the Scrap Book, the item box, the map, puzzle close-ups, Game
// Over, the results, the opening pictures, the save / Load Game screens: their text, list rows, labels or marks lie on
// the picture or are placed against it, so enlarging it would cut or misplace them): MwFullFallback logs it once per
// picture. A grid that is refused (not one centred full-canvas picture) falls back to Wide Art too, logged once.
#include "menuwide_sim.h"

static int g_mwSides = MW_SIDES_FULLWIDTH;  // v3.70.1 P3: Full Width by default (was WideArt)
static void WartFullArm(DWORD site);  // v3.70.1 P3: wideart.inc (the 4:3 clip after the enlarged backdrop)  // v3.62 MN362: [Window] MenuSides (v3.63 WS363: Black by default, was Ambient; v3.63 WA363: WideArt)
static int g_mwBack = MW_BACK_SIDES;      // v3.62 MN362: [Window] MenuBackdrop (hidden)
static int g_mwDead;                      // a fault: off for this start
static volatile LONG g_mwRefusals, g_mwFaultLogs;
typedef struct { DWORD site; int w, h; } MwSeen;
static MwSeen g_mwSeen[48];
static int g_mwSeenN;
static void WartReadIni(void);  // v3.63 WA363: wideart.inc (included at the end of this file)
static int g_mwBlackClipIni = 1;   // v3.64 WS364: [Window] BlackSidesClip (hidden; read by WartReadIni): the 4:3 clip beside black strips
static void WartBlackArm(DWORD site);  // v3.64 WS364: wideart.inc (black strips drawn: the 4:3 clip for the rest of the frame)
static int WartGridLine(DWORD site, char *note, size_t n);  // v3.66 WP366: wideart.inc (the grid's art refusal of this frame)

#define MW_SITE_LOAD 0x570584  // flush return: the title's Load Game screen (570490, snap_save.bin)
#define MW_SITE_GRID 0x553286  // flush return: the wobbling grid 0x552FA0 (title, Options, Button Config backdrops)

static const char *MwWhat(DWORD site)
{
    switch (site) {
    case 0x50A2B7: case 0x50A2F3: return "a memo / letter";
    case 0x520BF7: return "the Scrap Book (its tray)";
    case 0x520C4E: return "the Scrap Book (a memo)";
    case 0x51076C: return "the item box";
    case 0x51B416: return "the map";
    case 0x4DC7F1: case 0x4DC8AB: case 0x4DC99A: case 0x4E940A: case 0x4E951B: return "a puzzle close-up";
    case 0x50D99F: return "Game Over";
    case 0x52718A: return "the results";
    case 0x518B56: case 0x518B8F: case 0x518BCB: case 0x518C96: case 0x518CCF: case 0x518D0B: case 0x518DD3:
        return "an opening picture";
    case 0x4CCD2A: return "the save screen";
    case MW_SITE_LOAD: return "the Load Game screen";
    case MW_SITE_GRID: return "the title / Options backdrop";
    }
    return "a full-screen picture";
}

// 1 = the first time this (site, size) is seen (game thread only; the table is bounded: when full, nothing is new)
static int MwFirst(DWORD site)
{
    const int w = *(int *)0x5D524C, h = *(int *)0x5D5250;
    int i;
    for (i = 0; i < g_mwSeenN; ++i)
        if (g_mwSeen[i].site == site && g_mwSeen[i].w == w && g_mwSeen[i].h == h) return 0;
    if (g_mwSeenN >= (int)(sizeof g_mwSeen / sizeof g_mwSeen[0])) return 0;
    g_mwSeen[g_mwSeenN].site = site;
    g_mwSeen[g_mwSeenN].w = w;
    g_mwSeen[g_mwSeenN].h = h;
    ++g_mwSeenN;
    return 1;
}

static void MwRefuse(DWORD site, const char *why)
{
    if (MwFirst(site | 0x80000000u) && LogQuota(&g_mwRefusals, 12))
        Log("menus wide: %s (from %08lX) at %dx%d: no ambient sides (%s): black sides stay", MwWhat(site), site,
            *(int *)0x5D524C, *(int *)0x5D5250, why);
}

static void MwFault(DWORD site)
{
    g_mwDead = 1;
    if (LogQuota(&g_mwFaultLogs, 2))
        LogAnomaly("menus wide", "the ambient sides of %s (from %08lX) faulted: black sides (and the stretched backdrop) for "
                   "the rest of this start", MwWhat(site), site);
}

// Once per (picture, size), at most 48 lines a start (MwFirst's table): what was drawn
// v3.66 WP366 (WA365, MISSING_ART ask 3): the grid's line names the key Wide Art refused in this frame and why ("its art
// is loading", "not in the pack", ...), once per (site, key, size) (WartGridLine); without a refusal the line as before.
static void MwSeenLine(DWORD site, int m, float band, float width)
{
    char note[96];
    const int g = WartGridLine(site, note, sizeof note);  // v3.66 WP366
    if (g < 0) note[0] = 0;
    if (g > 0 || (g < 0 && MwFirst(site)))
        Log("menus wide: %s (from %08lX) at %dx%d: %s sides (%s), the edge band %.0f of %.0f%s", MwWhat(site), site,
            *(int *)0x5D524C, *(int *)0x5D5250, site == MW_SITE_GRID && g_mwSides != MW_SIDES_AMBIENT ? "black" : "ambient",
            m == 3 ? "left and right" : m == 1 ? "left only" : "right only", band, width, note);
}

// The screen's centre and half width (canvas units, native set) of a sprite canvas: 512 x 448 (OFS_X added inside the
// sprite draw, so its centre is 256) or 640 x 480 while [0x137F980]. 0 when the constants are implausible.
static int MwSpriteCanvas(float *cx, float *hw)
{
    const int menu = *(volatile int *)0x137F980 != 0;
    const float k = menu ? g_native.c94[0] : g_native.c2[0];  // 404D80: c2.x = sx / 256, c94.x = 1 / 320
    if (!(k > 1.0e-5f && k < 1.0f)) return 0;
    *cx = menu ? 320.0f : 256.0f;
    *hw = 1.0f / k;
    return 1;
}

// Section 1, sprites: called by SpriteDraw40 after BlackSides for an SPR_PILLARS sprite (the picture itself is drawn after).
static void MwSpriteSides(const BYTE *o, DWORD site)
{
    BYTE c[0x78], q[0x78];
    float sx, sy, x0, x1, y0, y1, cx, hw;
    int u0, u1, m, s, kIn, kOut;
    MwStrip st[2];
    const int iface = g_ifaceSet;
    if (g_mwSides != MW_SIDES_AMBIENT || g_mwDead || !g_spr40Tramp || !g_haveConsts || g_scale2d <= 1.001f || !o) return;
    if (DrawingOffscreen()) return;  // as BlackSides: only on the back buffer
    memcpy(c, o, sizeof c);  // (SpriteFill has just read it: a live game sprite)
    sx = *(const float *)(c + 0x64);
    sy = *(const float *)(c + 0x68);
    if (!(sx > 0.0f) || !(sy > 0.0f)) {
        MwRefuse(site, "mirrored or scaled to nothing");
        return;
    }
    x0 = *(const float *)(c + 0x30) - (float)*(const int *)(c + 0x6C) * sx;
    y0 = *(const float *)(c + 0x34) - (float)*(const int *)(c + 0x70) * sy;
    x1 = x0 + *(const float *)(c + 0x38) * sx;
    y1 = y0 + *(const float *)(c + 0x3C) * sy;
    u0 = *(const int *)(c + 0x40);
    u1 = *(const int *)(c + 0x48);
    if (!MwSpriteCanvas(&cx, &hw)) {
        MwRefuse(site, "the canvas constants are implausible");
        return;
    }
    m = MwStrips(cx, hw, *(int *)0x5D524C, g_scale2d, x0, x1, (float)u0, (float)u1, 0.5f, &st[0], &st[1]);
    if (!m) {
        if (u1 - u0 < MW_MIN_WIDTH) MwRefuse(site, "its texture span is mirrored or too narrow");
        return;  // (else: the picture reaches the screen edges, e.g. a zoomed map: no side to fill)
    }
    MwShade(1, &kIn, &kOut);
    __try {
        Apply2D(&g_native);
        for (s = 0; s < 2; ++s) {
            const MwStrip *t = &st[s];
            const int outL = s == 0;  // the outer (screen) edge is the strip's left on the left side
            int su0, su1;
            if (!(m & (1 << s))) continue;
            memcpy(q, c, sizeof q);
            *(float *)(q + 0x30) = t->x0;
            *(float *)(q + 0x34) = y0;
            *(float *)(q + 0x38) = t->x1 - t->x0;
            *(float *)(q + 0x3C) = y1 - y0;
            MwSpriteU(t, &su0, &su1);
            *(int *)(q + 0x40) = su0;
            *(int *)(q + 0x48) = su1;  // v0 / v1 (+0x44 / +0x4C) stay the picture's
            *(float *)(q + 0x60) = 0.0f;                     // angle
            *(float *)(q + 0x64) = *(float *)(q + 0x68) = 1.0f;  // scale
            *(int *)(q + 0x6C) = *(int *)(q + 0x70) = 0;     // pivot
            // colours TL, TR, BL, BR (+0x50..+0x5C): the picture's own, darker toward the screen edge
            *(DWORD *)(q + 0x50) = MwScale(*(const DWORD *)(c + 0x50), outL ? kOut : kIn);
            *(DWORD *)(q + 0x54) = MwScale(*(const DWORD *)(c + 0x54), outL ? kIn : kOut);
            *(DWORD *)(q + 0x58) = MwScale(*(const DWORD *)(c + 0x58), outL ? kOut : kIn);
            *(DWORD *)(q + 0x5C) = MwScale(*(const DWORD *)(c + 0x5C), outL ? kIn : kOut);
            *(DWORD *)(q + 0x08) |= 0x08;  // PRIM bit 3: Gouraud (403870 sets D3DRS_SHADEMODE 2), so the ramp shows
            g_spr40Tramp(q, 2);
        }
        Apply2D(iface ? &g_iface : &g_native);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        Apply2D(iface ? &g_iface : &g_native);
        MwFault(site);
        return;
    }
    MwSeenLine(site, m, MwBand((float)(u1 - u0)), (float)(u1 - u0));
}

// The flush's arguments (Flush in sh4windowmod.c), passed through to its trampoline unchanged but for the PRIM bits
typedef struct {
    int a0, a1, a2, a3, a4, a5, a6;
    void *tex;
    int a8, a9;
    void *tex2;
    int a11, a12, mode;
} MwFlushArgs;

// Section 1 / 2, batches: the side strips of the picture in the batch about to be flushed, drawn through the flush
// trampoline (native set) with a strip batch in slot 0, then the batch is put back as it was. kIn / kOut: 0 = black.
// 1 = drawn.
static int MwBatchSides(DWORD site, const MwFlushArgs *fa, int ambient)
{
    static float keep[12 * 7];
    DWORD hdr[2][3];
    MwExtent e;
    MwStrip st[2];
    float cx, hw, *v;
    const BYTE space = (BYTE)fa->mode;
    const int iface = g_ifaceSet;
    int b, used = -1, n = 0, m, s, i, kIn, kOut;
    DWORD colour;
    if (!g_flushTramp || !g_haveConsts || g_scale2d <= 1.001f || space > 1) return 0;
    for (b = 0; b < BATCH_SLOTS; ++b)  // one picture: exactly one slot in use, with a sane count
        if (BATCH_USED(b) && BATCH_COUNT(b)) {
            if (used >= 0) return 0;
            used = b;
            n = (int)BATCH_COUNT(b);
        }
    if (used < 0 || n < 3 || n > 4000 || BATCH_TYPE(used) > 3) return 0;
    if (!MwBatchExtent(BATCH_VERTS(used), n, 7, &e)) return 0;
    // v3.63 WS363: the centre in the batch's own units: space 0 before the flush's GS offset (256, was 2048: the strips
    // missed the screen), space 1 as before (320); menuwide_sim.h MwBatchCentre
    if (!MwBatchCentre(space, g_native.c2[0], g_native.c3[0], g_native.c94[0], g_native.c95[0], &cx, &hw)) return 0;
    m = MwStrips(cx, hw, *(int *)0x5D524C, g_scale2d, e.x0, e.x1, e.uAtX0, e.uAtX1, 0.0f, &st[0], &st[1]);
    if (!m) return 0;
    MwShade(ambient, &kIn, &kOut);
    colour = *(const DWORD *)(BATCH_VERTS(used) + 4);
    for (b = 0; b < BATCH_SLOTS; ++b) {
        hdr[b][0] = BATCH_TYPE(b);
        hdr[b][1] = BATCH_USED(b);
        hdr[b][2] = BATCH_COUNT(b);
    }
    v = (float *)(0x12F6DE0);  // slot 0's vertices (BATCH_VERTS(0), writable)
    memcpy(keep, v, sizeof keep);
    {
        const float z = BATCH_VERTS(used)[2], rhw = BATCH_VERTS(used)[3];
        int k = 0;
        for (s = 0; s < 2; ++s) {  // two triangles a strip: (x0,y0) (x1,y0) (x0,y1) / (x1,y0) (x1,y1) (x0,y1)
            static const int kRight[6] = { 0, 1, 0, 1, 1, 0 }, kBottom[6] = { 0, 0, 1, 0, 1, 1 };
            const MwStrip *t = &st[s];
            if (!(m & (1 << s))) continue;
            for (i = 0; i < 6; ++i, ++k) {
                const int r = kRight[i], outer = s == 0 ? !r : r;
                float *p = v + k * 7;
                p[0] = r ? t->x1 : t->x0;
                p[1] = kBottom[i] ? e.y1 : e.y0;
                p[2] = z;
                p[3] = rhw;
                *(DWORD *)(p + 4) = MwScale(colour, outer ? kOut : kIn);
                p[5] = r ? t->uR : t->uL;
                p[6] = kBottom[i] ? e.v1 : e.v0;
            }
        }
        *(DWORD *)0x12F6DC0 = 3;         // slot 0: a triangle list
        *(DWORD *)0x12F6DC4 = 1;         //         in use
        *(DWORD *)0x12F6DC8 = (DWORD)k;  //         6 or 12 vertices
        *(DWORD *)0x12F6DD0 = 0;         // slot 1: not in use
        *(DWORD *)0x12F6DD4 = 0;
    }
    __try {
        Apply2D(&g_native);
        g_flushTramp(fa->a0, fa->a1, fa->a2 | 0x08 /* Gouraud: the ramp */, fa->a3, fa->a4, fa->a5, fa->a6, fa->tex, fa->a8,
                     fa->a9, fa->tex2, fa->a11, fa->a12, fa->mode);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        g_mwDead = 1;
    }
    Apply2D(iface ? &g_iface : &g_native);
    memcpy(v, keep, sizeof keep);
    for (b = 0; b < BATCH_SLOTS; ++b) {
        *(DWORD *)(0x12F6DC0 + b * 12) = hdr[b][0];
        *(DWORD *)(0x12F6DC4 + b * 12) = hdr[b][1];
        *(DWORD *)(0x12F6DC8 + b * 12) = hdr[b][2];
    }
    if (g_mwDead) {
        MwFault(site);
        return 0;
    }
    MwSeenLine(site, m, MwBand(e.uAtX1 - e.uAtX0), e.uAtX1 - e.uAtX0);
    return 1;
}

// Flush, before the constant set is chosen: the wobbling grid becomes a 4:3 picture with sides (section 2). *world is
// Flush's decision (1 = native); it is cleared only when the sides were drawn, so a refusal keeps v3.61's stretch.
static void MwGridPick(DWORD site, int *world, const MwFlushArgs *fa)
{
    if (site != MW_SITE_GRID || !*world || g_mwBack != MW_BACK_SIDES || g_mwDead || !g_menuPillars || !g_haveConsts ||
        g_scale2d <= 1.001f)
        return;
    if (DrawingOffscreen()) return;  // a capture: keep the game's own picture
    if (MwBatchSides(site, fa, g_mwSides == MW_SIDES_AMBIENT)) {
        *world = 0;
        if (MwSidesClipArms(g_mwSides)) WartBlackArm(site);  // v3.64 WS364: the page slide cut at the 4:3 box, as with Wide Art
    } else if (!g_mwDead) MwRefuse(site, "the batch is not one plain picture: stretched as before");
}

// v3.70.1 P3: Menus Full Width's fallback line, once per picture (site): it keeps Wide Art (and black where it has none)
static void MwFullFallback(DWORD site, const char *why)
{
    static DWORD s_done[32];
    static int s_n;
    int i;
    if (g_mwSides != MW_SIDES_FULLWIDTH) return;
    for (i = 0; i < s_n; ++i)
        if (s_done[i] == site) return;
    if (s_n >= (int)(sizeof s_done / sizeof s_done[0])) return;
    s_done[s_n++] = site;
    Log("menus wide: Menus Full Width: %s (from %08lX) keeps Wide Art (%s)", MwWhat(site), site, why);
}
// v3.70.1 P3: why a picture keeps Wide Art under Menus Full Width (the log line's reason, by kind)
static const char *MwFullWhy(DWORD site)
{
    switch (site) {
    case 0x51B416: return "the map is the content: its rooms, labels and marks would be cut";
    case 0x50A2B7: case 0x50A2F3: case 0x520C4E: return "the memo's text lies on the paper; enlarged, lines would be cut";
    case 0x4CCD2A: case MW_SITE_LOAD: return "the save list's rows are placed against the picture";
    case 0x4DC7F1: case 0x4DC8AB: case 0x4DC99A: case 0x4E940A: case 0x4E951B: return "a close-up's parts are the puzzle";
    }
    return "its text or content lies on the picture; enlarged, it would be cut";
}
// v3.70.1 P3: Flush, before Wide Art: the title / Options / Button Config backdrop enlarged to the full width for this
// one flush (the batch's vertices scaled about the canvas centre; MwGridFullPost puts them back after the flush).
// 1 = done (*world = 0: the interface set; Flush skips Wide Art, the strips and the 4:3 clip for it).
static float g_mwFullKeep[4000 * 7];  // the vertices as the game wrote them (one slot, 4000 at most: MwBatchSides' bound)
static int g_mwFullSlot = -1, g_mwFullN;
static DWORD g_mwFullSite;
static int MwGridFull(DWORD site, int *world, const MwFlushArgs *fa)
{
    MwExtent e;
    float cx, hw, cy, k, *v;
    const BYTE space = (BYTE)fa->mode;
    int b, used = -1, n = 0, i;
    if (site != MW_SITE_GRID || g_mwSides != MW_SIDES_FULLWIDTH || !*world || g_mwBack != MW_BACK_SIDES || g_mwDead ||
        !g_menuPillars || !g_haveConsts || !(g_scale2d > 1.001f) || space > 1)
        return 0;
    if (DrawingOffscreen()) return 0;  // a capture: keep the game's own picture
    for (b = 0; b < BATCH_SLOTS; ++b)  // one picture: exactly one slot in use (as MwBatchSides)
        if (BATCH_USED(b) && BATCH_COUNT(b)) {
            if (used >= 0) return MwFullFallback(site, "the backdrop is not one plain picture here"), 0;
            used = b;
            n = (int)BATCH_COUNT(b);
        }
    if (used < 0 || n < 3 || n > 4000 || BATCH_TYPE(used) > 3) return MwFullFallback(site, "the backdrop is not one plain picture here"), 0;
    if (!MwBatchExtent(BATCH_VERTS(used), n, 7, &e) ||
        !MwBatchCentre(space, g_native.c2[0], g_native.c3[0], g_native.c94[0], g_native.c95[0], &cx, &hw))
        return MwFullFallback(site, "its size or the screen constants are not plausible"), 0;
    cy = MwCanvasCy(space);
    if (!MwFullScale(cx, cy, hw, g_scale2d, &e, &k))
        return MwFullFallback(site, "it is not one centred full-screen picture here"), 0;
    v = (float *)(0x12F6DE0 + used * 280000);  // BATCH_VERTS(used), writable
    __try {
        memcpy(g_mwFullKeep, v, (size_t)n * 7 * sizeof(float));
        for (i = 0; i < n; ++i) MwFullVertex(cx, cy, k, &v[i * 7], &v[i * 7 + 1]);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        MwFault(site);
        return 0;
    }
    g_mwFullSlot = used, g_mwFullN = n, g_mwFullSite = site;
    *world = 0;
    if (MwFirst(site | 0x10000000u))
        Log("menus wide: Menus Full Width: %s (from %08lX) at %dx%d: enlarged x %.3f about (%.0f, %.0f), the full width, "
            "%.0f %% of its height shown (top and bottom cut); text and rows stay 4:3", MwWhat(site), site,
            *(int *)0x5D524C, *(int *)0x5D5250, k, cx, cy, 100.0f * g_scale2d / k);
    return 1;
}
// v3.70.1 P3: after the flush of a backdrop MwGridFull enlarged: its vertices back as the game wrote them, then the 4:3
// clip for the rest of the frame (the Options page slide), as beside Wide Art
static void MwGridFullPost(void)
{
    if (g_mwFullSlot < 0) return;
    __try {
        memcpy((void *)(ULONG_PTR)(0x12F6DE0 + g_mwFullSlot * 280000), g_mwFullKeep, (size_t)g_mwFullN * 7 * sizeof(float));
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        g_mwDead = 1;
    }
    g_mwFullSlot = -1;
    WartFullArm(g_mwFullSite);
}

// Flush, after BlackSides at a MenuPillars flush site (the Load Game screen): the ambient strips (section 1)
static void MwPillarFlushSides(DWORD site, const MwFlushArgs *fa)
{
    if (site != MW_SITE_LOAD || g_mwSides != MW_SIDES_AMBIENT || g_mwDead || !g_menuPillars) return;
    if (DrawingOffscreen()) return;  // as BlackSides: only on the back buffer
    if (!MwBatchSides(site, fa, 1) && !g_mwDead) MwRefuse(site, "the batch is not one plain picture");
}

// v3.63 WS363: once (while [Window] WideSidesV < 363): MenuSides / CutsceneSides = Ambient, the value v3.62 wrote into
// every ini as its default, become Black (the user's decision, aspect_research REPORT stage 1 / 4); then the marker.
// After it an Ambient there is a deliberate hidden choice and is kept. A failed write: no marker (tried again next start).
static void MwSidesMigrate(void)
{
    static const char *const kKeys[2] = { "MenuSides", "CutsceneSides" };
    char b[32];
    int i, known, marker, failed = 0, to;
    if (g_iniFallback) return;
    marker = GetPrivateProfileIntA("Window", "WideSidesV", 0, g_iniPath);
    if (marker >= MW_SIDES_MARKER) return;
    for (i = 0; i < 2; ++i) {
        GetPrivateProfileStringA("Window", kKeys[i], "", b, sizeof b, g_iniPath);
        if (!MwSidesMigrates(marker, MwSidesParse(b, &known)) || !known) continue;
        to = MwSidesMigrateTo(i == 0);  // v3.63 WA363: MenuSides -> WideArt (the new default), CutsceneSides -> Black
        if (WritePrivateProfileStringA("Window", kKeys[i], kMwSidesIni[to], g_iniPath))
            Log("settings: [Window] %s=%s (v3.62's default) is now %s: %s (Ambient stays a hidden value)", kKeys[i], b,  // v3.63 WA363
                kMwSidesIni[to], to == MW_SIDES_WIDEART ? "each picture's Wide Art beside it, black where it has none"
                                                        : "plain black beside a cut-scene narrower than the screen");
        else
            failed = 1, Log("settings: [Window] %s=%s could not be changed to %s (error %lu)", kKeys[i], b, kMwSidesIni[to],
                            GetLastError());
    }
    if (!failed) WritePrivateProfileStringA("Window", "WideSidesV", "363", g_iniPath);
}

// Settings (after MenuPillars is read)
static void MwReadIni(void)
{
    char b[32];
    int known;
    MwSidesMigrate();  // v3.63 WS363: before both keys are read (widescreen.inc reads CutsceneSides later, in WsInstall)
    IniStr("Window", "MenuSides", b, sizeof b);
    g_mwSides = MwSidesParse(b, &known);
    if (!known) Log("menus wide: [Window] MenuSides=%s is not FullWidth, WideArt, Black or Ambient: FullWidth", b);  // v3.70.1 P3: + FullWidth, the default  // v3.63 WS363: Black  // v3.63 WA363: WideArt
    WartReadIni();  // v3.63 WA363: [Window] WideArtFolder / WideArtClip (hidden)
    if (g_iniFallback) b[0] = 0;
    else GetPrivateProfileStringA("Window", "MenuBackdrop", "", b, sizeof b, g_iniPath);
    g_mwBack = MwBackParse(b, &known);
    if (!known) Log("menus wide: [Window] MenuBackdrop=%s is not Sides or Stretch: Sides", b);
}

// The start line (ApplyMenus43, after the flush and sprite hooks)
static void MwInstallLine(void)
{
    if (!g_menuPillars) {
        Log("menus wide: [Window] MenuPillars=0: no sides beside full-screen pictures; the title / Options backdrop stays stretched");
        return;
    }
    Log("menus wide: sides beside full-screen pictures: %s ([Window] MenuSides=%s)%s; the title / Options backdrop: %s "
        "([Window] MenuBackdrop=%s)", g_mwSides == MW_SIDES_AMBIENT ? "Ambient (the picture's edge, mirrored and darkened)"
        : g_mwSides == MW_SIDES_WIDEART ? "Wide Art (each picture's own wider art from the pack; black where it has none)"  // v3.63 WA363
        : g_mwSides == MW_SIDES_FULLWIDTH ? "Full Width (the title / Options / Button Config backdrop enlarged to the full width, "
          "top and bottom cut; every other picture keeps Wide Art: its text, list, labels or map lie on it)"  // v3.70.1 P3
        : "Black",
        kMwSidesIni[g_mwSides], g_spr40Tramp && g_flushTramp ? "" : " -- not available (sprite draw or flush not hooked)",
        g_mwBack == MW_BACK_SIDES ? "4:3 with these sides" : "stretched to the full width (v3.61)",
        g_mwBack == MW_BACK_SIDES ? "Sides" : "Stretch");
}
#include "wideart.inc"  // v3.63 WA363: Wide Art (the loader and the 4:3 clip)
// ================================================================ v3.62 MN362 (end)
