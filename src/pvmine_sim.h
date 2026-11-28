// ================================================================ v3.60 PV360: F7 makes the user's own preview picture (pure)
// staging/v360_feedback/w1_preview/PLAN.md (USER_FEEDBACK_v359 QA 2: "The F7 option is broken and does not seem to replace
// our stock image"). v3.59's F7 wrote PreviewImage (preview.dds), which Preview Stock never shows (it shows the shipped
// SH4Refined_preview_stock.dds). Now F7 saves the user's own set, SH4Refined_preview_mine.dds + .heat + .spirit, and
// "the stock picture" (Preview Stock, Live's title menu, the Shadows page's still picture) is that set while it is
// usable, else the shipped one. Pure C (no D3D, no files): included through preview_sim.h by preview.inc and by
// test/preview_sim_test.c.
//
// 1. PvmPicCheck: the user's picture by its 128-byte header and the file's size (F7 writes an uncompressed 32-bit DDS
//    with the "PV59" stamp: exactly 128 + w x h x 4 bytes).
// 2. PvStockPick: yours (usable, its texture not failed this session), else the shipped one, else none.
// 3. PvMigrate: once (the marker [ScreenEffects] PreviewMineV=360), v3.59's F7 set in PreviewImage (a stamped picture
//    with at least one layer file that fits it) becomes the user's set.
// 4. PvKeyStep: F7's shot waits (SH4Refined_preview_mine_new.*) until the key is let go (COMMIT); held PV_HOLD_MS the
//    user's set goes aside (CLEAR, back to the shipped picture) and the shot is dropped (DISCARD).
#ifndef PVMINE_SIM_H
#define PVMINE_SIM_H
#include <stddef.h>
#include "pvlayer_sim.h"

#define PV_MINE_FILE "SH4Refined_preview_mine.dds"      // the user's set (F7)
#define PV_MINE_NEW_FILE "SH4Refined_preview_mine_new.dds"  // F7's shot while the key is held
#define PV_MINE_OLD_FILE "SH4Refined_preview_mine_old.dds"  // the set moved aside by a hold (one backup)
#define PV_MINE_MARK "360"                               // [ScreenEffects] PreviewMineV: the migration ran
#define PV_HOLD_MS 2000u                                 // F7 held this long: back to the shipped picture

// ---------------------------------------------------------------- 1. the user's picture file
enum { PVMH_OK, PVMH_MISSING, PVMH_SHORT, PVMH_HEADER, PVMH_TRUNC, PVMH_READ, PVMH_N };  // (PVMH_READ: the file side, preview.inc)
static const char *const kPvmWhy[PVMH_N] = { "usable", "no file", "too short to be a picture", "not a DDS picture (header)",
                                             "cut short (not the size its header says)", "it could not be read" };
// hdr: the file's first got bytes (128 asked); size: the file's size. *w / *h / *stamp (may be NULL): from the header
static int PvmPicCheck(const unsigned char *hdr, size_t got, unsigned long long size, PvlU32 *w, PvlU32 *h, PvlU32 *stamp)
{
    PvlU32 sw = 0, sh = 0, st;
    if (w) *w = 0;
    if (h) *h = 0;
    if (stamp) *stamp = 0;
    if (!hdr || got < 128 || size < 128) return PVMH_SHORT;
    if (memcmp(hdr, "DDS ", 4) || PvlRd32(hdr + 4) != 124) return PVMH_HEADER;
    st = PvlPicStamp(hdr, got, &sw, &sh);
    if (sw < PVL_MIN_SIDE || sh < PVL_MIN_SIDE || sw > 8192u || sh > 8192u) return PVMH_HEADER;
    if (st && size != 128ull + (unsigned long long)sw * sh * 4ull) return PVMH_TRUNC;  // (ours: exactly the header + BGRX)
    if (!st && size < 128ull + (unsigned long long)sw * sh / 2ull) return PVMH_TRUNC;  // (another DDS: at least DXT1's size)
    if (w) *w = sw;
    if (h) *h = sh;
    if (stamp) *stamp = st;
    return PVMH_OK;
}

// ---------------------------------------------------------------- 2. which picture is "the stock picture"
enum { PVK_NONE, PVK_SHIPPED, PVK_MINE, PVK_N };
static const char *const kPvkName[PVK_N] = { "none", "the shipped one", "yours" };
typedef struct {
    int mine;       // PVMH_* of SH4Refined_preview_mine.dds
    int mineBad;    // its texture could not be made this session (FxDdsLoad)
    int shipped;    // SH4Refined_preview_stock.dds is there
} PvStockIn;
static int PvStockPick(const PvStockIn *in)
{
    if (in->mine == PVMH_OK && !in->mineBad) return PVK_MINE;
    return in->shipped ? PVK_SHIPPED : PVK_NONE;
}

// ---------------------------------------------------------------- 3. the migration of v3.59's F7 set (once)
enum { PVMG_DONE, PVMG_WAIT, PVMG_HAVE, PVMG_NONE, PVMG_COPY, PVMG_N };
static const char *const kPvmgWhy[PVMG_N] = { "done before (PreviewMineV=360)", "SH4Refined.ini cannot be written (tried at the next start)",
                                              "you have a set of your own already", "PreviewImage is not an F7 picture with its layers",
                                              "copied" };
typedef struct {
    int marked;     // [ScreenEffects] PreviewMineV=360 is there
    int iniOk;      // the ini can be written (the marker)
    int mineAny;    // any file of the user's set (.dds / .heat / .spirit) is there
    int reserved;   // PreviewImage names one of the preview's own files (shipped, mine, new, old)
    int prevPic;    // PVMH_* of PreviewImage
    PvlU32 stamp;   // its stamp (0: none, taken before v3.59 or by the first-pause capture of v3.58)
    int heatOk, spiritOk;  // its layer files fit it (PvlCheck PVLR_OK: kind, size, this stamp, CRC, runs)
} PvMigIn;
static int PvMigrate(const PvMigIn *in)
{
    if (in->marked) return PVMG_DONE;
    if (!in->iniOk) return PVMG_WAIT;
    if (in->mineAny) return PVMG_HAVE;
    if (in->reserved || in->prevPic != PVMH_OK || !in->stamp || (!in->heatOk && !in->spiritOk)) return PVMG_NONE;
    return PVMG_COPY;
}
static int PvMigMarks(int r) { return r == PVMG_HAVE || r == PVMG_NONE || r == PVMG_COPY; }  // (COPY: only once it succeeded)

// ---------------------------------------------------------------- 4. F7: let go = save, held 2 s = the shipped picture
typedef struct {
    int held;       // the key went down in play (FxPreviewKeyFrame) and has not been seen up since
    int done;       // the hold ran out: the set went aside (until the key is let go)
    unsigned t0;    // the press (GetTickCount)
} PvKeySt;
enum { PVKA_NONE, PVKA_COMMIT, PVKA_DISCARD, PVKA_CLEAR, PVKA_N };
static void PvKeyPress(PvKeySt *s, unsigned now)
{
    s->held = 1, s->done = 0, s->t0 = now;
}
// every frame while held or a shot waits: down = the key still held with the game in front; pend = a shot waits.
// CLEAR: the caller drops a waiting shot too and moves the set aside.
static int PvKeyStep(PvKeySt *s, int down, int pend, unsigned now)
{
    if (s->held && !down) {
        const int was = s->done;
        s->held = 0, s->done = 0;
        return !pend ? PVKA_NONE : was ? PVKA_DISCARD : PVKA_COMMIT;
    }
    if (s->held) {
        if (!s->done && (unsigned)(now - s->t0) >= PV_HOLD_MS) {
            s->done = 1;
            return PVKA_CLEAR;
        }
        return pend && s->done ? PVKA_DISCARD : PVKA_NONE;
    }
    return pend ? PVKA_COMMIT : PVKA_NONE;  // (a shot taken after a quick release: in place at once)
}
#endif
