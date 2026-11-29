// ================================================================ v3.63 WP363: Room 302's window look-out, Stretch Panes
// Spec: staging/v363_feedback/USER_FEEDBACK_v362.md QA 5, staging/aspect_research/REPORT.md section 2 / stage 3 and
// R0_window_columns.md (the texture columns; R0 binding over REPORT's 5-column sketch); w5_window/PLAN.md. The rules and
// the numbers are winpanes_sim.h (test\wp363_test.c).
//
// [Window] WindowViewPan = Stretch (hidden, the new default): the window frame's glass is drawn wider, only its plain
// middle widened, and its four post quads moved out with it, so at both stock pan ends one post sits at the screen's edge.
// No exe byte is patched: everything runs inside two hooks Refined already has:
//   - LookOutDraw (the v3.41 hook of 0x54CC10, the look-out's draw) arms this before the event's draw (WpArm) and
//     disarms it after (WpDisarm); only then does the flush below act;
//   - Flush (Menus43's hook of GfxFlush2dBatch 0x564210, entry `A1 D4 6D 2F 01` checked) calls WpFlush right before its
//     trampoline. EventDraw2DFrame 0x54C690 flushes the frame five times (calls checked in the stock exe):
//       0x54C892 `call 564210`, ret 0x54C897: the glass (tw_cars.bin:4:1), one quad of 6 vertices (GfxQueueRect 0x563D20)
//       0x54C99E ret 0x54C9A3: the left top post   0x54CA72 ret 0x54CA77: the left bottom post
//       0x54CB38 ret 0x54CB3D: the right top post  0x54CBEE ret 0x54CBF3: the right bottom post (4 fan vertices each,
//       0x563E00; the game empties the batch with 0x563BA0 before each block, so what is left after a flush is never read)
//     The glass batch is rewritten into 18 vertices (three quads) and flushed by the trampoline in place of the stock 6;
//     each post batch's x is moved by -E / +E.
// Guards (any failure: v3.62's Full for that frame, the post drawn on, with a log line):
//   1. armed only by LookOutDraw at state >= 3, w->unk_54 == 0 (the frame is drawn), S > 1.001, not off-screen;
//   2. the frame's texture clip (w->files[3], work + 0x50; EventDraw2DFrame reads it at 0x54C69B) is the stock one: its
//      headers 1 / 2 (0x419330: clip + offset[i]) are 256 x 256 / 256 x 128 as the game reads them (0x42AE20: the first
//      and third half-words), their Direct3D parts (0x42ABD0: clip + offset[i + base], + d3dOffset) DXT3, 7 levels, and
//      level 0's key (TpKeyOf, the texture pack's md5 key) 77401db8a348ce0c / 297390163c2652bc; checked once per clip;
//   3. each flush: the flush's texture is that clip's header, exactly one batch slot in use, of the stock type (3 list /
//      1 fan) and count, and the geometry of winpanes_sim.h WpGlassCheck / WpPostCheck;
//   4. a post is moved only when the glass of the same frame was widened; a frame with the glass widened but a post
//      refused is an anomaly: Stretch is off for the session (Full from the next frame).
// A fault inside: Stretch off for the session (LogAnomaly), Full from then on.
// Special filters: nothing new is drawn; the game's own frame quads (its textures, colours, blend) only cover a wider
// area, before the filters run, as the stock frame does: under Thermal / Spirit / Night Vision / Night Mono it looks as the
// stock frame does today, with one post at each end instead of the v3.62 tiled post.
#include "winpanes_sim.h"
#include "texpack_core.h"  // TpKeyOf (the texture pack's key: md5 of level 0 as stored); guarded, texpack.inc includes it again

#define WP_KEY_GLASS 0x77401db8a348ce0cull  // tw_cars.bin:4:1 (R0; SH4HDTextures manifest; checked from the stock bank)
#define WP_KEY_POSTS 0x297390163c2652bcull  // tw_cars.bin:4:2
#define WP_FMT_DXT3 0x33545844u

static int g_wpArmed;                 // inside LookOutDraw's event draw, Stretch wanted for this frame
static int g_wpParts, g_wpFrameParts; // WP_PART_* bits done this frame / in the last frame drawn
static float g_wpE, g_wpX0;           // this frame's extra width and the stock glass's left edge
static const char *g_wpWhy, *g_wpFrameWhy;  // the first reason this frame was not (all) stretched
static int g_wpDead;                  // a fault or a half-done frame: Full for the rest of the session
static const BYTE *g_wpClip;          // the texture clip last checked, its result and headers
static int g_wpTexOk;
static const char *g_wpTexWhy;
static const BYTE *g_wpHdr[3];
static volatile LONG g_wpQTex, g_wpQDead;

static int WpPartOf(DWORD site)  // the frame's five flush return addresses (EventDraw2DFrame 0x54C690)
{
    switch (site) {
    case 0x54C897: return WP_PART_GLASS;
    case 0x54C9A3: return WP_PART_LT;
    case 0x54CA77: return WP_PART_LB;
    case 0x54CB3D: return WP_PART_RT;
    case 0x54CBF3: return WP_PART_RB;
    }
    return -1;
}

// Guard 2 for one texture of the clip: index i (1 glass, 2 posts); NULL = it is the stock one
static const char *WpTexOne(const BYTE *clip, int i, int w, int h, unsigned __int64 key, const BYTE **hdrOut)
{
    const int base = *(const short *)clip;  // SgTexBank.base: the first index of the Direct3D records
    const DWORD offH = *(const DWORD *)(clip + 0x10 + 4 * i), offR = *(const DWORD *)(clip + 0x10 + 4 * (i + base));
    const BYTE *hdr, *rec, *d3d;
    DWORD d3dOff, lvl0Off, lvl0Size;
    if (base < 3 || base > 512 || !offH || !offR || offH > 0x1000000 || offR > 0x1000000) return "its texture bank is not the stock layout";
    hdr = clip + offH;
    if (*(const WORD *)hdr != w || *(const WORD *)(hdr + 4) != h) return "a frame texture is not the stock size";
    rec = clip + offR;
    d3dOff = *(const DWORD *)(rec + 0x0C);  // SgTexRecord.d3dOffset
    if (!d3dOff || d3dOff > 0x10000) return "a frame texture has no Direct3D part";
    d3d = rec + d3dOff;  // SgTexD3D: +0x20 width, +0x24 height, +0x28 format, +0x2C levels, +0x30 sizes, +0x50 offsets
    if (*(const DWORD *)(d3d + 0x20) != (DWORD)w || *(const DWORD *)(d3d + 0x24) != (DWORD)h ||
        *(const DWORD *)(d3d + 0x28) != WP_FMT_DXT3 || *(const DWORD *)(d3d + 0x2C) != 7)
        return "a frame texture is not the stock DXT3 picture";
    lvl0Size = *(const DWORD *)(d3d + 0x30);
    lvl0Off = *(const DWORD *)(d3d + 0x50);
    if (lvl0Size != (DWORD)(w * h) || !lvl0Off || lvl0Off > 0x1000000) return "a frame texture's level 0 is not the stock size";
    if (TpKeyOf(d3d + lvl0Off, lvl0Size) != key) return "a frame texture is not the stock picture (its key differs)";
    *hdrOut = hdr;
    return 0;
}

// Guard 2, once per clip pointer (the md5 of 96 KB once). 1 = the stock frame textures.
static int WpTexCheck(const BYTE *clip)
{
    const char *why = 0;
    const BYTE *h1 = 0, *h2 = 0;
    if (clip == g_wpClip) return g_wpTexOk;
    g_wpClip = clip;
    g_wpTexOk = 0;
    __try {
        why = WpTexOne(clip, 1, 256, 256, WP_KEY_GLASS, &h1);
        if (!why) why = WpTexOne(clip, 2, 256, 128, WP_KEY_POSTS, &h2);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        why = "its texture bank could not be read";
    }
    g_wpTexWhy = why;
    g_wpTexOk = !why;
    g_wpHdr[1] = h1;
    g_wpHdr[2] = h2;
    if (why && LogQuota(&g_wpQTex, 8))
        Log("widescreen: stretch panes: the window frame's texture clip %p is not the stock one (%s): the frame's post is "
            "drawn on instead (WindowViewPan=Full's look)", clip, why);
    return g_wpTexOk;
}

// LookOutDraw, before the event's draw (task state >= 3 checked there)
static void WpArm(const BYTE *task)
{
    const BYTE *wk;
    g_wpArmed = 0;
    g_wpParts = 0;
    g_wpWhy = 0;
    if (g_wsPan != WS_PAN_STRETCH || !g_wsLookOk || !task || !g_haveConsts || !(g_scale2d > 1.001f)) return;
    if (g_wpDead) {
        g_wpWhy = "off for this session (an earlier frame failed)";
        return;
    }
    if (!g_flushTramp) {  // Menus43's flush hook is not in (its byte check failed): nothing would rewrite the batches
        g_wpWhy = "the flush 00564210 is not hooked";
        return;
    }
    wk = *(const BYTE *const *)(task + 0x408);  // task->work_ptr: EvLookWork
    if (!wk || *(const int *)(wk + 0x54)) return;  // no frame drawn this time (unk_54 != 0)
    if (DrawingOffscreen()) {
        g_wpWhy = "drawn into an off-screen target";
        return;
    }
    if (!WpTexCheck(*(const BYTE *const *)(wk + 0x50))) {  // w->files[3], the frame's texture clip
        g_wpWhy = g_wpTexWhy;
        return;
    }
    g_wpE = WpExtra(g_scale2d);
    g_wpArmed = g_wpE > 0.0f;
}

// LookOutDraw, after the event's draw: what this frame got (WsLookDraw reads it)
static void WpDisarm(void)
{
    g_wpArmed = 0;
    g_wpFrameParts = g_wpParts;
    g_wpFrameWhy = g_wpWhy;
    if (g_wpParts && g_wpParts != WP_ALL && !g_wpDead) {  // the glass widened, a post not: never half a frame again
        g_wpDead = 1;
        if (LogQuota(&g_wpQDead, 2))
            LogAnomaly("widescreen", "stretch panes: the window frame was drawn half widened (parts %02X of %02X: %s): "
                       "WindowViewPan=Full's look for the rest of this session", g_wpParts, WP_ALL, g_wpWhy ? g_wpWhy : "?");
    }
    g_wpParts = 0;  // (a draw that skips WpArm, state < 3, then hands nothing on)
    g_wpWhy = 0;
}

// The one batch slot in use: its index, or -1 (none, both, or an implausible count)
static int WpOneSlot(void)
{
    int b, used = -1;
    for (b = 0; b < BATCH_SLOTS; ++b)
        if (BATCH_USED(b) && BATCH_COUNT(b)) {
            if (used >= 0) return -1;
            used = b;
        }
    if (used >= 0 && BATCH_COUNT(used) > 10000) return -1;
    return used;
}

static const char *WpGlass(const void *tex)
{
    float keep[WP_GLASS_N * WP_VSTRIDE], x0 = 0.0f, *v;
    const char *why;
    const int s = WpOneSlot();
    if (tex != g_wpHdr[1]) return "the glass flush has another texture";
    if (s < 0 || BATCH_TYPE(s) != 3) return "the glass batch is not one triangle list";
    if ((why = WpGlassCheck(BATCH_VERTS(s), (int)BATCH_COUNT(s), &x0)) != 0) return why;
    v = (float *)(0x12F6DE0 + s * 280000);  // the slot's vertices (BATCH_VERTS, writable; 10000 a slot)
    memcpy(keep, v, sizeof keep);
    WpGlassWrite(keep, v, x0, g_wpE);
    *(DWORD *)(0x12F6DC8 + s * 12) = WP_GLASS_OUT;  // BATCH_COUNT(s): 18 vertices, still one triangle list
    g_wpX0 = x0;
    return 0;
}

static const char *WpPost(int part, const void *tex)
{
    const char *why;
    const int s = WpOneSlot();
    if (tex != g_wpHdr[2]) return "a post flush has another texture";
    if (s < 0 || BATCH_TYPE(s) != 1) return "a post batch is not one triangle fan";
    if ((why = WpPostCheck(BATCH_VERTS(s), (int)BATCH_COUNT(s), part, g_wpX0)) != 0) return why;
    WpPostWrite((float *)(0x12F6DE0 + s * 280000), WP_POST_N, part, g_wpE);
    return 0;
}

// Flush (sh4windowmod.c), right before its trampoline: the frame's five batches while armed
static void WpFlush(DWORD site, const void *tex)
{
    const char *why = 0;
    int part;
    if (!g_wpArmed || (part = WpPartOf(site)) < 0) return;
    if (part != WP_PART_GLASS && !(g_wpParts & (1 << WP_PART_GLASS))) return;  // the glass stayed stock: so do the posts
    __try {
        why = part == WP_PART_GLASS ? WpGlass(tex) : WpPost(part, tex);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        why = "a fault while rewriting the frame's batch";
        g_wpDead = 1;
        if (LogQuota(&g_wpQDead, 2))
            LogAnomaly("widescreen", "stretch panes: a fault rewriting the window frame's batch (from %08lX): "
                       "WindowViewPan=Full's look for the rest of this session", site);
    }
    if (why) {
        if (!g_wpWhy) g_wpWhy = why;
        if (part == WP_PART_GLASS) g_wpArmed = 0;  // nothing of this frame changes
        return;
    }
    g_wpParts |= 1 << part;
}

// WsLookDraw: 1 = the last frame was drawn wholly stretched; else *why (may be NULL) says why not
static int WpFrameDone(const char **why)
{
    const int all = g_wpFrameParts == WP_ALL;
    *why = all ? 0 : g_wpFrameWhy;
    g_wpFrameParts = 0;
    g_wpFrameWhy = 0;
    return all;
}
// ================================================================ v3.63 WP363 (end)
