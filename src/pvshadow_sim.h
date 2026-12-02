// ================================================================ v3.62 PV362: shadows drawn on a still preview picture (pure)
// staging/v362_feedback/w4_preview/PLAN.md; test\pvshadow_sim_test.c. Included by preview.inc (after dof.inc: dofpic_sim.h).
//
// USER_FEEDBACK_v361 QA 14 / Issue 1 ("Shadows should still be able to work in the stock preview regardless of if they were
// off when using F7"; "Effects > Shadows still does not show shadows in our stock preview"): a still picture (the stock
// picture, yours, PreviewImage) holds the game's real-time shadows only if the game drew them in the frame it was taken
// in (the user's 17:33 picture: Shadows were Off). Now the picture's heat layer (F7 keeps it since v3.59: each hot body's
// silhouette over black, the picture's own size) gives each body's silhouette and its feet, and the preview casts a
// shadow from it onto the floor:
// 1. PvsdBuild: the bodies (dofpic_sim.h DfpBlobs: 8-connected groups of 8 x 8 cells); a caster is a body at least
//    PVSD_MIN_H of the picture's height tall (Thermal's footprints are flat on the floor: no shadow). Each of its texels
//    at height hs above its foot line (the body's lowest row) lands at hs x PVSD_LEN above that line and hs x PVSD_LEAN to
//    the side: a light above and behind the camera, a little to its right, so the shadow falls away from the camera and to
//    the left, where it shows beside the legs (straight behind them it would hide). The casters' own texels are taken out
//    (a body stands in front of its shadow). The result is a coverage map (0 / 255), hard-edged as the game's stencil mask.
// 2. The game draws it as its own mask: preview.inc lays the map into a mask target in the frame's darkness colour and
//    hands it to shadows.inc's composite (Stock: the two stock copies at the Darkness; Soft: the blur chain and ShCompose),
//    so the page follows Edge and Darkness live, exactly as play's shadows do.
// 3. PvsdTagWrite / PvsdTagRead: F7 (and the first-pause capture) record in the picture's DDS header whether the game drew
//    its real-time shadows in that frame (pvcold_sim.h PvShotShadows): "PVSH" + the state at bytes 40..47
//    (dwReserved1[2..3], after v3.59's "PV59" + stamp; every DDS reader ignores them). A picture that has them gets no
//    second, drawn one. A picture without the record (taken before v3.62: the shipped 17:33 set) is treated as having none.
// 4. PvsdWhy: drawn, or why not (the log's reason).
// 5. PvDofPrevOn (QA 16, "the effect is visible when switching to cut-scene only"): the Effects preview's depth of field
//    follows the setting: Always everywhere; Off nowhere; Cut-scenes nowhere since v3.64 DP364 (v3.62 kept it on the Depth
//    of Field page as a demonstration; the hidden [ScreenEffects] DofCutDemo=1 brings that back).
#ifndef PVSHADOW_SIM_H
#define PVSHADOW_SIM_H
#include <string.h>
#include "pvlayer_sim.h"  // PvlRd32 / PvlWr32
#include "pvcold_sim.h"   // PVSS_* (F7's frame and the game's real-time shadows)
#include "dofpic_sim.h"   // DfpBlobs, DfpBlob, DFP_CELL, DfpWorkInts, DFP_BLOBS_MAX; dof_sim.h's DOF_* modes

// ---------------------------------------------------------------- 1. the shape
#define PVSD_LEN 0.15f        // the shadow's run up the picture, in caster heights (the floor is foreshortened: it falls away)
#define PVSD_LEAN (-0.35f)    // its run sideways, in caster heights (negative: to the left)
#define PVSD_MIN_H 0.08f      // a caster is at least this share of the picture's height tall (footprints: none)
#define PVSD_MIN_CELLS 4      // ... and covers at least this many cells (as dofpic_sim.h's subject: DFP_SUBJ_MIN)
#define PVSD_DARK_DEF 0x32000000u  // the darkness colour when play has shown none yet (stage 1's: 0x55F660's table; v3.40's card)

typedef struct {
    int blobs, casters;       // bodies found; those that cast a shadow
    int lit;                  // shadow texels (after the casters' own are taken out)
    int x0, y0, x1, y1;       // the shadow's bounds (x1 / y1 past the last; all 0 when none)
    int footY, bodyH;         // the tallest caster's foot row and height (texels; -1 / 0: none)
} PvsdInfo;

static int PvsdRound(float v) { return v >= 0.0f ? (int)(v + 0.5f) : -(int)(0.5f - v); }
// a body (its bounds and cells) casts a shadow in a picture h texels high
static int PvsdCaster(const DfpBlob *b, int h)
{
    return b->cells >= PVSD_MIN_CELLS && (float)(b->y1 - b->y0) >= PVSD_MIN_H * (float)h;
}
// the scratch PvsdBuild needs: DfpWorkInts ints (the cell labels and the fill queue)
static size_t PvsdWorkInts(int w, int h) { return DfpWorkInts(w, h); }
// body: the heat layer's body mask (w x h, 1 = a hot texel: dofpic_sim.h DfpMaskFromHeat); len / lean: the light (above:
// PVSD_LEN / PVSD_LEAN; clamped to 0.01..1 and -1..1, so each source row lands on one row and no row is skipped); work:
// PvsdWorkInts ints; out: w x h bytes, 255 = shadow, 0 = none. Returns the casters (0: nothing drawn; out all 0).
static int PvsdBuild(const unsigned char *body, int w, int h, float len, float lean, int *work, unsigned char *out, PvsdInfo *info)
{
    static DfpBlob bl[DFP_BLOBS_MAX];
    unsigned char cast[DFP_BLOBS_MAX + 1];
    const int cw = (w + DFP_CELL - 1) / DFP_CELL;
    int *lab, *queue;
    int b, x, y, tall = -1;
    memset(info, 0, sizeof *info);
    info->footY = -1;
    if (!body || !work || !out || w < 16 || h < 16) return 0;
    memset(out, 0, (size_t)w * (size_t)h);
    if (!(len >= 0.01f)) len = 0.01f;  // (also a NaN)
    if (len > 1.0f) len = 1.0f;
    if (!(lean >= -1.0f)) lean = -1.0f;
    if (lean > 1.0f) lean = 1.0f;
    lab = work, queue = work + cw * ((h + DFP_CELL - 1) / DFP_CELL);
    info->blobs = DfpBlobs(body, w, h, lab, queue, bl);
    cast[0] = 0;
    for (b = 0; b < info->blobs; ++b) {
        cast[b + 1] = (unsigned char)PvsdCaster(&bl[b], h);
        if (!cast[b + 1]) continue;
        ++info->casters;
        if (tall < 0 || bl[b].y1 - bl[b].y0 > bl[tall].y1 - bl[tall].y0) tall = b;
    }
    if (!info->casters) return 0;
    info->footY = bl[tall].y1 - 1, info->bodyH = bl[tall].y1 - bl[tall].y0;
    for (y = 0; y < h; ++y)  // each caster texel to its place on the floor (DfpBlobs labels whole cells: one body a cell)
        for (x = 0; x < w; ++x) {
            const size_t i = (size_t)y * (size_t)w + (size_t)x;
            int l, hs, xd, yd;
            if (!body[i] || (l = lab[(y / DFP_CELL) * cw + x / DFP_CELL]) <= 0 || !cast[l]) continue;
            hs = (bl[l - 1].y1 - 1) - y;  // texels above its foot line (0 at the foot)
            yd = (bl[l - 1].y1 - 1) - PvsdRound(len * (float)hs);
            xd = x + PvsdRound(lean * (float)hs);
            if (xd < 0 || xd >= w || yd < 0 || yd >= h) continue;
            out[(size_t)yd * (size_t)w + (size_t)xd] = 255;
        }
    info->x0 = w, info->y0 = h;
    for (y = 0; y < h; ++y)  // a body stands in front of its shadow: the casters' own texels are not shadow
        for (x = 0; x < w; ++x) {
            const size_t i = (size_t)y * (size_t)w + (size_t)x;
            int l;
            if (!out[i]) continue;
            if (body[i] && (l = lab[(y / DFP_CELL) * cw + x / DFP_CELL]) > 0 && cast[l]) {
                out[i] = 0;
                continue;
            }
            ++info->lit;
            if (x < info->x0) info->x0 = x;
            if (y < info->y0) info->y0 = y;
            if (x + 1 > info->x1) info->x1 = x + 1;
            if (y + 1 > info->y1) info->y1 = y + 1;
        }
    if (!info->lit) info->x0 = info->y0 = 0;
    return info->casters;
}

// ---------------------------------------------------------------- 3. the picture's record (its DDS header)
#define PVSD_TAG 0x48535650u  // "PVSH" (byte 40 of the 128-byte header; the state at byte 44)
#define PVSD_NOREC (-1)       // no record (a picture taken before v3.62, or not by F7 / the first-pause capture)
static void PvsdTagWrite(unsigned char *hdr, int state)
{
    PvlWr32(hdr + 40, PVSD_TAG);
    PvlWr32(hdr + 44, (PvlU32)(state >= 0 && state < PVSS_N ? state : PVSS_UNKNOWN));
}
// the picture's header (its first n bytes): PVSS_* as recorded, or PVSD_NOREC
static int PvsdTagRead(const unsigned char *d, size_t n)
{
    PvlU32 s;
    if (!d || n < 128 || memcmp(d, "DDS ", 4) || PvlRd32(d + 4) != 124 || PvlRd32(d + 40) != PVSD_TAG) return PVSD_NOREC;
    s = PvlRd32(d + 44);
    return s < (PvlU32)PVSS_N ? (int)s : PVSD_NOREC;
}

// ---------------------------------------------------------------- 4. drawn or not
enum { PVSDW_DRAW, PVSDW_FAILED, PVSDW_OFF, PVSDW_REAL, PVSDW_NOLAYER, PVSDW_NOBODY, PVSDW_MEMORY, PVSDW_N };
static const char *const kPvsdWhy[PVSDW_N] = {
    "drawn from its heat layer",
    "none: off for this session, or its map's texture could not be made (see the lines above)",
    "none: the game's Shadows are Off (Effects > Shadows > Shadows), as in play",
    "none drawn: the picture has the game's own real-time shadows (taken with Shadows On)",
    "none: the picture has no usable heat layer (taken before v3.59, or the layer does not fit it): no body to cast one",
    "none: no standing body in the picture's heat layer",
    "none: the address space is low (no mask target made)" };
// failed: off for the session; realOn: the game's Realtime Shadow switch (cfg+0x19); recorded: the picture's PVSS_* or
// PVSD_NOREC; layerOk: its heat layer fits; casters: PvsdBuild's (0 when its shadow lies wholly off the picture); memOk: a
// mask target may be made (it exists, or the address space keeps the margin shadows.inc keeps its targets with)
static int PvsdWhy(int failed, int realOn, int recorded, int layerOk, int casters, int memOk)
{
    if (failed) return PVSDW_FAILED;
    if (!realOn) return PVSDW_OFF;
    if (recorded == PVSS_DRAWN) return PVSDW_REAL;
    if (!layerOk) return PVSDW_NOLAYER;
    if (casters <= 0) return PVSDW_NOBODY;
    if (!memOk) return PVSDW_MEMORY;
    return PVSDW_DRAW;
}
// the darkness colour to draw with: the last one play drew (its stage's, Playable Eileen's ShadowDarkness included), else
// stage 1's (a picture shown before any shadow this session)
static unsigned PvsdTf(unsigned lastTf) { return (lastTf >> 24) ? lastTf : PVSD_DARK_DEF; }

// ---------------------------------------------------------------- 5. the Effects preview's depth of field (QA 16)
// mode: [ScreenEffects] DepthOfField (DOF_OFF / DOF_CUT / DOF_ALWAYS); dofPage: the page shown is Effects > Depth of Field;
// cutDemo: hidden [ScreenEffects] DofCutDemo=1 (v3.62's rule: Cut-scenes still blurs on the Depth of Field page).
// v3.64 DP364 (USER_FEEDBACK_v3633 queue 3 = QA 12, "DoF Cut-scenes still blurs"): every one of the user's three reports
// (v3.61 20:56:22, v3.62 08:42:13, v3.63.3 22:23:27) was on the Depth of Field page itself (its Cut-scenes line, text
// 0x7563, was on screen): Cut-scenes now blurs no preview anywhere, as in play outside cut-scenes; Always everywhere.
static int PvDofPrevOn(int mode, int dofPage, int cutDemo)
{
    return mode == DOF_ALWAYS || (mode == DOF_CUT && dofPage && cutDemo);  // v3.64 DP364: + cutDemo (default 0)
}
#endif
