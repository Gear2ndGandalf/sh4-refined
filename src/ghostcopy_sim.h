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
// v3.65 RZ365C: drawn by RmDrawTarget (the shares q; the legacy draw = v3.64's RmNthBit(pool, key % cnt)); never one of the
// six new targets (RM_COPY_TARGETS); `in` tested before it is read (v3.64 read the pool first)
static int GcDraw(const RmPlanIn *in, int room, int n, int k)
{
    RmSlot s;
    if (!in || k < 1 || k > RM_COPY_K || room <= 0 || n < 0) return -1;
    s = GcSlot(room, n, 0, 0, 0);
    return RmDrawTarget(RmPool(in) & RM_COPY_TARGETS, in->q,
                        RzHash4(RmCopyKey(in, &s, k), GC_SALT, (unsigned)n, (unsigned)room), in->legacy);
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

// ---------------------------------------------------------------- v3.64 CP364: why a room load makes no plan (QA 20)
// The user's v3.63 QA 20 ("Story ghosts copies should be randomized if enemy randomization is on"): v3.62 - v3.63.3 never
// made one plan (no "ghost copies: room" line in any log: LOGCHECK_v362 5.2, the v3.63.3 logs of 2026-11-29). GcPlan runs
// before the room's script (rzmon.inc RmBeforeScript) and returned at once when the enemy manager was not on
// (EnemyManagerIsOn 0x463F40: gEnemyManager.mode 0xFD0BAC == 1). The manager is never on then: the room exit 0x462A20
// (from 0x52B13E) sets the mode to 2 through 0x463F30, and only the room init 0x4629A0, the first call of the script
// runner 0x52CA00 (at 0x52CA05), sets it to 1 through EnemyPersistenceInit 0x463C40. So that test is gone (EnmMakeCopies,
// after the script, keeps its own: no copies, and so no copies' types, in a room whose manager is off then). Every other
// early return is named, one line per room and reason (GC_NP_ROOM_FIRST and later) or per change (the switches).
enum {
    GC_NP_NONE,       // a plan is made
    GC_NP_INI,        // [Randomizer] GhostCopies=0
    GC_NP_FAIL,       // the Monsters faulted earlier this session
    GC_NP_COPIES,     // Enemy Copies is Off (or not in)
    GC_NP_MODE,       // Randomizer > Enemies is Off (or This Room: no world draws)
    GC_NP_WORLD,      // not a monster world (stage 2 .. 8)
    GC_NP_CT,         // the cheat table's Enemy Randomizer is on
    GC_NP_HITS,       // the stock hit-shape pool (100): no room for more enemies
    GC_NP_ROOM_FIRST,
    GC_NP_ROOM = GC_NP_ROOM_FIRST,  // no room number the plan can hold (0, or 256 and above)
    GC_NP_VISIT,      // the room's script is in neither half's scan, or its visit is not counted
    GC_NP_BOSS,       // a boss room
    GC_NP_WALK,       // its script could not be walked
    GC_NP_NOGHOST,    // no ghost placement whose copies Enemy Copies makes here (none, story rooms, Copy Story Ghosts off)
    GC_NP_N
};
static const char *const kGcNoPlanWhy[GC_NP_N] = {
    "a plan", "[Randomizer] GhostCopies=0 (hidden): their original's type, as v3.61",
    "the Randomizer's Monsters faulted earlier this session (off)", "Enemy Copies is off",
    "Randomizer > Enemies is not Same World / All Worlds", "not a monster world (stages 2 to 8)",
    "the cheat table's Enemy Randomizer is on (it retypes the placements itself)",
    "the stock hit-shape pool ([Gameplay] HitPool): the copies' new types are not drawn", "no room number the plan can hold",
    "its script is in neither half's scan, or its visit is not counted", "a boss room", "its script could not be walked",
    "no ghost placement here whose copies Enemy Copies makes (a victim or story ghost; the story rooms Andrew 4 before flag "
    "2DC and Richard 5:3 excluded)",
};
// short names (the session line)
static const char *const kGcNoPlanKey[GC_NP_N] = { "plan", "GhostCopies=0", "Monsters off", "Copies off", "Enemies mode",
                                                   "not a monster world", "cheat table", "hit shapes", "room number", "visit",
                                                   "boss room", "walk", "no ghost placement" };
// the first early return of the checks before the walk (in GcPlan's order); GC_NP_NONE = go on to the walk
static int GcNoPlanWhy(int ini, int fail, int per, int perMax, int stage, int room, int rooms, int mode, int ct, int hpTotal,
                       int hpStock)
{
    if (!ini) return GC_NP_INI;
    if (fail) return GC_NP_FAIL;
    if (per <= 0 || per > perMax) return GC_NP_COPIES;
    if (mode != RMM_WORLD && mode != RMM_ALL) return GC_NP_MODE;
    if (stage < 2 || stage > 8) return GC_NP_WORLD;
    if (room <= 0 || room >= rooms) return GC_NP_ROOM;
    if (ct) return GC_NP_CT;
    if (hpTotal <= hpStock) return GC_NP_HITS;
    return GC_NP_NONE;
}
// say it? the switches once per change (last = the last switch reason said); a room's reason once per room and world visit
// (roomSaid = the reason said last for this room, 0 = none yet). 1 = say it (the caller updates last / roomSaid)
static int GcNoPlanSay(int why, int last, int roomSaid)
{
    if (why <= GC_NP_NONE || why >= GC_NP_N) return 0;
    if (why < GC_NP_ROOM_FIRST) return why != last;
    return why != roomSaid;
}

// ---------------------------------------------------------------- v3.64 FIX1 R4: the followers keep their room for files
// MODES_CUTSCENES_AUDIT R4 (a): GcPlan reads the drawn types' files before the room's script, and the room load's
// followers read theirs after it (EnmWrap: EnmReplayWanderers, EnmReplayCopyWanderers, PcpOrphansAtLoad, all through
// EnmEnsureFiles: at most 16 extra files a room and 30 MB of the file arena kept free). The door's followers read theirs
// before GcPlan (EnmDoorPass), so they are resident already. So the plan leaves the later ones their room: a drawn type is
// loaded only when its missing files fit with the followers' still missing ones (each follower type once; a follower of
// the drawn type itself needs nothing more); else that copy keeps its original's type (logged once a room load). With no
// follower waiting the test is EnmEnsureFiles's own (as v3.64.0).
#define GC_RES_N 16
typedef struct { int type, variant, files; unsigned bytes; } GcNeed;
typedef struct { GcNeed e[GC_RES_N]; int n, overFiles; unsigned overBytes; } GcReserve;
static void GcReserveClear(GcReserve *r) { memset(r, 0, sizeof *r); }
// a follower of (type, variant) whose type misses `files` whole files (`bytes`): counted once a type
static void GcReserveAdd(GcReserve *r, int type, int variant, int files, unsigned bytes)
{
    int i;
    if (files <= 0) return;  // (resident: nothing to keep)
    for (i = 0; i < r->n; ++i)
        if (r->e[i].type == type && r->e[i].variant == variant) return;
    if (r->n >= GC_RES_N) {  // (more types than the list: counted anyway, never left out)
        r->overFiles += files, r->overBytes += bytes;
        return;
    }
    r->e[r->n].type = type, r->e[r->n].variant = variant, r->e[r->n].files = files, r->e[r->n].bytes = bytes;
    ++r->n;
}
// what the followers still need besides a drawn (type, variant) (its own followers are served by its files)
static void GcReserveSum(const GcReserve *r, int type, int variant, int *files, unsigned *bytes)
{
    int i;
    *files = r->overFiles, *bytes = r->overBytes;
    for (i = 0; i < r->n; ++i)
        if (!(r->e[i].type == type && r->e[i].variant == variant)) *files += r->e[i].files, *bytes += r->e[i].bytes;
}
enum { GC_FIT_OK, GC_FIT_FILES, GC_FIT_MEM };
// may the drawn type's m missing files (need bytes) be read now? extraN = extra files read in this room so far, max = their
// cap (16), freeB = the file arena's free bytes, keep = what stays free (30 MB); resM / resNeed = the followers' reserve
static int GcFilesFit(int extraN, int m, int resM, int max, unsigned freeB, unsigned need, unsigned resNeed, unsigned keep)
{
    const unsigned all = need + resNeed;
    if (extraN + m + resM > max) return GC_FIT_FILES;
    if (all < need || freeB < all || freeB - all < keep) return GC_FIT_MEM;
    return GC_FIT_OK;
}
#endif
