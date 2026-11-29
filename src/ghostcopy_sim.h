// v3.62 EN362 (staging/v362_feedback/w8_enemies/PLAN.md; the user's v3.61 Issue 7: "I noticed that story victims like
// Cynthia's in the building world have copies that do not randomize I think. At least not at first."): the pure part of
// the copies of ghost originals drawing their own types. Included by rzmon.inc (after rzmon_sim.h); native test:
// test/ghostcopy_sim_test.c (test/build_ghostcopy_test.cmd).
//
// The log (22:02:45, room 5:4, Enemies All Worlds, Enemy Copies x4): "9 of 12 copies made" and the Randomizer's copies line
// "6 made ... 5 drawn by the seed": the three copies of Cynthia's ghost FFFF0002 (0C v0: 1E001009 / 0A / 0B) were made as
// 0C v0. v3.58 RZ358's copy plan (rzmon.inc RmCopyPlan) draws only for the copies of SOURCE placements (rzmon_sim.h
// RmIsSource: the six monster types); a ghost placement (the victims 0B / 0C v1 / 0D v1, the story ghosts 0C v0 / 0D v0 /
// 0E / 0F) is never a source (the original must stay itself), so its copies kept its type. And a room whose only
// placements are ghosts had no plan at all (RmBeforeScriptC returns before it when the room has no source).
// v3.62: each copy k = 1..3 of a ghost original that Enemy Copies makes draws its own type by the same pool and seed
// (rzmon_sim.h RmCopyDraw, salted by its room and object number and k: never the source copies' draws); the original is
// never touched. The draw is planned before the room's script (its files loaded then), kept for the world visit in a
// small ledger (a late copy made beside the victim in another room, or a copy rebuilt where it followed you, is that same
// type), and a pinned copy keeps the type it was pinned as.
#ifndef GHOSTCOPY_SIM_H
#define GHOSTCOPY_SIM_H
#include <string.h>
#include "rzmon_sim.h"

// a ghost original whose copies draw: a victim or a story ghost (the copy rules of enemies_sim.h decide whether it has any)
static int GcOriginalDraws(int type, int variant) { return EnmIsVictim(type, variant) || EnmIsStoryGhost(type, variant); }
// the slot a ghost placement draws by (RmCopyKey reads its room and object number only; its stock words make a descriptor)
static RmSlot GcSlot(int room, int n, int type, int variant, unsigned mw)
{
    RmSlot s;
    memset(&s, 0, sizeof s);
    s.room = (unsigned short)room, s.n = (unsigned short)n;
    s.type = (unsigned char)type, s.variant = (unsigned char)variant, s.mw = mw;
    return s;
}
// copy k of ghost placement n of `room`: the target index it is made as (-1 = none: its original's type). A key of its
// own: RmCopyKey salted once more, so a ghost placement never draws what a source of the same number would
#define GC_SALT 0x47435033u  // "GCP3"
static int GcDraw(const RmPlanIn *in, int room, int n, int k)
{
    const unsigned pool = RmPool(in) & RM_COPY_TARGETS;
    const int cnt = RmBitCount(pool);
    RmSlot s;
    if (!in || !cnt || k < 1 || k > RM_COPY_K || room <= 0 || n < 0) return -1;
    s = GcSlot(room, n, 0, 0, 0);
    return RmNthBit(pool, (int)(RzHash4(RmCopyKey(in, &s, k), GC_SALT, (unsigned)n, (unsigned)room) % (unsigned)cnt));
}

// ---------------------------------------------------------------- the ledger (this world visit)
// what each ghost placement's copy k was made as at its own room's plan (type 0 = its original's); emptied at a stage
// change and a world reset. 64 entries: a world places at most a few dozen ghosts (the stock scripts: 14 in one stage)
#define GC_LEDGER_N 64
typedef struct { unsigned char used, stage, half, room, n, type[RM_COPY_K], variant[RM_COPY_K], files[RM_COPY_K]; } GcEntry;
typedef struct { GcEntry e[GC_LEDGER_N]; int stage, full; } GcLedger;
static void GcLedgerClear(GcLedger *l, int stage)
{
    memset(l, 0, sizeof *l);
    l->stage = stage;
}
static GcEntry *GcLedgerFind(GcLedger *l, int stage, int half, int room, int n)
{
    int i;
    for (i = 0; i < GC_LEDGER_N; ++i) {
        GcEntry *e = &l->e[i];
        if (e->used && e->stage == stage && e->half == (half & 1) && e->room == room && e->n == n) return e;
    }
    return 0;
}
// the entry of (stage, half, room, n), made empty when new; NULL = the ledger is full (that placement's copies keep their
// original's type away from its room; logged by the caller)
static GcEntry *GcLedgerPut(GcLedger *l, int stage, int half, int room, int n)
{
    GcEntry *e = GcLedgerFind(l, stage, half, room, n);
    int i;
    if (e) return e;
    for (i = 0; i < GC_LEDGER_N; ++i)
        if (!l->e[i].used) {
            e = &l->e[i];
            memset(e, 0, sizeof *e);
            e->used = 1, e->stage = (unsigned char)stage, e->half = (unsigned char)(half & 1);
            e->room = (unsigned char)room, e->n = (unsigned char)n;
            return e;
        }
    l->full = 1;
    return 0;
}
// copy k's drawn type away from its room (a late copy, a rebuilt follower): 1 = *type / *variant (drawn, not kept for files)
static int GcLedgerType(const GcLedger *l, int stage, int half, int room, int n, int k, int *type, int *variant)
{
    int i;
    if (k < 1 || k > RM_COPY_K) return 0;
    for (i = 0; i < GC_LEDGER_N; ++i) {
        const GcEntry *e = &l->e[i];
        if (!e->used || e->stage != stage || e->half != (half & 1) || e->room != room || e->n != n) continue;
        if (!e->type[k - 1]) return 0;
        *type = e->type[k - 1], *variant = e->variant[k - 1];
        return 1;
    }
    return 0;
}
// a ghost placement's descriptor made as (type, variant): the type's row and the mode word of its own stock words (desc
// +0x24; another type: spawn mode 0, upright, the variant). 1 = done (a copy target that is not its own type and variant)
static int GcFixDesc(unsigned char *desc, int stockType, int type, int variant, const unsigned *row)
{
    unsigned mw;
    RmSlot s;
    const int t = RmTargetIndex(type, variant);
    if (!desc || !row || t < 0 || !(RM_COPY_TARGETS >> t & 1u) || !EnmGhostType(stockType)) return 0;
    memcpy(&mw, desc + 0x24, 4);
    s = GcSlot(0, 0, stockType, (int)(mw >> 8 & 0xFu), mw);
    if (type == stockType && variant == (int)s.variant) return 0;
    RmFixDescTo(desc, &s, type, variant, row);
    return 1;
}
#endif
