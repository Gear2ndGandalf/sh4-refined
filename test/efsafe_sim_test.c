// v3.61 EF361: native test of src\efsafe_sim.h (test\build_efsafe_test.cmd). QA 17: the state of the 18:02:55 crash (two
// ghosts that followed the player into room 5:5, a Quick Load of that room, their files let go) is played through a small
// model of the room's files: v3.60's rule lets them in without files (the crash), v3.61's never does. Issue 10: the 1804
// log's two downed ghosts as the game's arrival placeholders, the verdicts and FollowDownWait.
#include <stdio.h>
#include <math.h>
#include "../src/efsafe_sim.h"

static int g_fail, g_n;
#define CHECK(c, ...) do { ++g_n; if (!(c)) { ++g_fail; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)
#define NEAR(a, b) (fabs((double)(a) - (double)(b)) < 1e-3)

// ---------------------------------------------------------------- a model of one room's files (enemies.inc)
// listed[type]: the room's own list (stage tables); extra[type]: read by Refined into this room (EnmEnsureFiles: g_enmExtra,
// let go at every room load); serial: the door serial (+1 at every room load, a Quick Load of the same room too)
typedef struct { int stage, room, serial, extraN; int listed[0x13], extra[0x13]; int arenaOk; EfMemo memo; int made, boneless; } World;
static int Resident(const World *w, int type) { return w->listed[type] || w->extra[type]; }  // EnmLoadedHere
static int Ensure(World *w, int type, int *kb)  // EnmEnsureFiles: 1 = resident (kb > 0: read now)
{
    *kb = 0;
    if (Resident(w, type)) return 1;
    if (!w->arenaOk) return 0;
    w->extra[type] = 1, ++w->extraN, *kb = type == 0x0C ? 1366 : 1788;
    return 1;
}
static void RoomLoad(World *w, int stage, int room)  // EnmWrap: a new room build (the extras are let go)
{
    int i;
    w->stage = stage, w->room = room, ++w->serial, w->extraN = 0;
    for (i = 0; i < 0x13; ++i) w->extra[i] = 0;
}
static int FilesOk(World *w, int type)  // enemies.inc EfFilesOkHere
{
    int ok = EfMemoGet(&w->memo, w->serial, w->stage, w->room, w->extraN, type, 0);
    if (ok < 0) ok = Resident(w, type), EfMemoPut(&w->memo, type, 0, ok);
    return ok;
}
// the game makes a ghost the gate let in: without its files its model has no data (0x45D6C0 then reads [0 + 0x60])
static void Admit(World *w, int type, int v361)
{
    if (v361 && EfAdmitFiles(FilesOk(w, type)) != EF_ADMIT_YES) return;
    ++w->made;
    if (!Resident(w, type)) ++w->boneless;
}

static void TestCrashState(void)
{
    // the 1714 log: 18:02:20 door 23 from 5:4 to 5:5 reads 0C (1366 KB) and 0D (1788 KB) for FFFF0002 / FFFF0009; 18:02:51
    // Quick Save in 5:5 ("2 ghost(s) let into this room"); 18:02:53 Quick Load of slot 1: room 5:5 again; 18:02:55 the
    // restore lets both in again ("2 ghost(s) let in"), 0D is made at 55.4 with no model data: the crash
    int pass, kb, v;
    for (pass = 0; pass < 2; ++pass) {
        const int v361 = pass == 1;
        World w = { 0 };
        w.arenaOk = 1, w.memo.serial = -1;
        RoomLoad(&w, 5, 5);
        CHECK(Ensure(&w, 0x0C, &kb) && kb == 1366 && Ensure(&w, 0x0D, &kb) && kb == 1788, "the door reads both types into 5:5");
        Admit(&w, 0x0C, v361), Admit(&w, 0x0D, v361);
        CHECK(w.made == 2 && w.boneless == 0, "at the door both come in with their files (pass %d)", pass);
        RoomLoad(&w, 5, 5);  // the Quick Load: the same room built again, the extras let go
        CHECK(!Resident(&w, 0x0C) && !Resident(&w, 0x0D), "after the load room 5:5 has no 0C / 0D files (its list lacks them)");
        if (v361) {  // EfRestoreAtLoad: each tag first gets its files (EfTagFilesAtLoad)
            int ok = Ensure(&w, 0x0C, &kb);
            v = EfTagFilesVerdict(ok, kb);
            CHECK(v == EF_TAGF_LOADED && EfTagKeeps(v), "0C's files are read at the restore: the tag is kept");
            ok = Ensure(&w, 0x0D, &kb);
            v = EfTagFilesVerdict(ok, kb);
            CHECK(v == EF_TAGF_LOADED && EfTagKeeps(v), "0D's too");
        }
        Admit(&w, 0x0C, v361), Admit(&w, 0x0D, v361);
        if (!v361)
            CHECK(w.made == 4 && w.boneless == 2, "v3.60 reproduced: both made without their files (the crash state)");
        else
            CHECK(w.made == 4 && w.boneless == 0, "v3.61: both made, with their files (followers keep their places)");
    }
}

static void TestNoArena(void)
{
    // the files cannot be read at the restore (the arena keeps 30 MB for the room): the tag is dropped, and the gate keeps
    // the ghost out at every admission (never made without its model)
    World w = { 0 };
    int kb, v, i;
    w.memo.serial = -1;
    RoomLoad(&w, 5, 5);
    w.arenaOk = 0;
    v = EfTagFilesVerdict(Ensure(&w, 0x0D, &kb), kb);
    CHECK(v == EF_TAGF_NONE && !EfTagKeeps(v), "no files: the tag is not kept");
    for (i = 0; i < 100; ++i) Admit(&w, 0x0D, 1);  // (the game asks every tick)
    CHECK(w.made == 0 && w.boneless == 0, "the gate never lets it in (100 ticks)");
    v = EfTagFilesVerdict(1, 0);
    CHECK(v == EF_TAGF_HERE && EfTagKeeps(v), "files already resident: kept, nothing read");
    CHECK(EfAdmitFiles(1) == EF_ADMIT_YES && EfAdmitFiles(0) == EF_ADMIT_NOFILES && EfAdmitFiles(-1) == EF_ADMIT_NOFILES,
          "admission: only with the files known resident");
}

static void TestMemo(void)
{
    World w = { 0 };
    int kb, i;
    EfMemo m;
    w.arenaOk = 1, w.memo.serial = -1;
    RoomLoad(&w, 5, 5);
    CHECK(FilesOk(&w, 0x0D) == 0, "0D not here");
    CHECK(EfMemoGet(&w.memo, w.serial, 5, 5, w.extraN, 0x0D, 0) == 0, "the memo holds the no");
    Ensure(&w, 0x0D, &kb);  // (a later loader of the same room load reads it: the wanderers' or the copies' replay)
    CHECK(FilesOk(&w, 0x0D) == 1, "a file read since: the memo is asked again (its extra count moved)");
    RoomLoad(&w, 5, 5);
    CHECK(EfMemoGet(&w.memo, w.serial, 5, 5, w.extraN, 0x0D, 0) == -1, "a Quick Load of the same room empties the memo");
    CHECK(FilesOk(&w, 0x0D) == 0, "and the answer is no again (the stale yes was the crash)");
    w.listed[0x0B] = 1;
    CHECK(FilesOk(&w, 0x0B) == 1, "a type of the room's own list");
    EfMemoReset(&m, 1, 2, 3, 0);
    for (i = 0; i < EF_MEMO_N + 1; ++i) EfMemoPut(&m, i, 0, 1);
    CHECK(m.n == EF_MEMO_N && EfMemoGet(&m, 1, 2, 3, 0, EF_MEMO_N, 0) == -1, "a full memo keeps no more (asked again)");
    CHECK(EfMemoGet(&m, 1, 2, 3, 0, 3, 0) == 1 && EfMemoGet(&m, 1, 2, 3, 0, 3, 1) == -1, "type and variant both key it");
    CHECK(EfMemoGet(&m, 1, 2, 4, 0, 3, 0) == -1 && m.n == 0, "another room empties it");
}

static void TestDown(void)
{
    // the 1804 log: Cynthia (0C v0, full HP 800) and FFFF0009 (0D v1, 700) were knocked to 0 HP; a down that ends with HP 0
    // rolls (1 .. 2) x 600 s; as followers in room 5:5 the game's placeholder waits that out, then grows the HP
    const float cap = EF_DOWNWAIT_DEFAULT;
    CHECK(EfDownVerdict(900.0f, 0.0f, 800.0f, 5.0f, cap) == EF_DN_DOWN, "lying down (countdown 900 s) after 5 s");
    CHECK(EfDownVerdict(900.0f, 0.0f, 800.0f, 19.9f, cap) == EF_DN_DOWN, "still down at 19.9 s");
    CHECK(EfDownVerdict(900.0f, 0.0f, 800.0f, 20.0f, cap) == EF_DN_LIFT, "FollowDownWait 20: it gets up at 20 s");
    CHECK(EfDownVerdict(900.0f, 0.0f, 800.0f, 68.0f, 0.0f) == EF_DN_DOWN, "FollowDownWait=0: the game's wait (68 s, still down)");
    CHECK(EfDownVerdict(0.0f, 350.0f, 700.0f, 3.0f, cap) == EF_DN_REGEN, "countdown over, HP growing: getting up");
    CHECK(EfDownVerdict(0.0f, 700.0f, 700.0f, 30.0f, cap) == EF_DN_UP, "full HP: nothing holds it (the game's 5 percent a tick)");
    CHECK(EfDownVerdict(0.0f, 900.0f, 700.0f, 30.0f, cap) == EF_DN_UP, "above full: up");
    CHECK(EfDownVerdict(NAN, 0.0f, 700.0f, 30.0f, cap) == EF_DN_UP && EfDownVerdict(1.0f, NAN, 700.0f, 30.0f, cap) == EF_DN_UP,
          "a value that is not a number: left alone");
    CHECK(EfDownVerdict(5.0f, 0.0f, 0.0f, 30.0f, cap) == EF_DN_UP && EfDownVerdict(5.0f, 0.0f, NAN, 30.0f, cap) == EF_DN_UP,
          "no full HP known: left alone");
    CHECK(EfDownVerdict(5.0f, 0.0f, 700.0f, NAN, cap) == EF_DN_DOWN, "a clock that is not a number never lifts");
    CHECK(EfRegenRate(3) == 24.0f && EfRegenRate(2) == 12.0f && EfRegenRate(1) == 6.0f, "(3 << difficulty) HP a second");
    CHECK(EfRegenRate(0) == 12.0f && EfRegenRate(7) == 12.0f, "another difficulty reads 2 (0x4F7620)");
    CHECK(NEAR(EfStockWait(900.0f, 0.0f, 800.0f, 3), 900.0f + 800.0f / 24.0f), "the game's wait: 900 s + 33.3 s of HP");
    CHECK(NEAR(EfStockWait(0.0f, 0.0f, 700.0f, 3), 700.0f / 24.0f), "HP 0 of 700 at difficulty 3: 29.2 s");
    CHECK(NEAR(EfStockWait(-3.0f, 700.0f, 700.0f, 3), 0.0f), "nothing left");
    CHECK(EfStockWait(NAN, 0.0f, 700.0f, 3) < 0.0f, "not known");
    // the 1804 room visits of 5:5 (3.7, 66, 15, 68, 31, 29, 12 s): with FollowDownWait 20 the long ones see the ghosts get up
    {
        static const float visits[7] = { 3.7f, 66.0f, 15.0f, 68.0f, 31.0f, 29.0f, 12.0f };
        int i, up = 0;
        for (i = 0; i < 7; ++i) up += EfDownVerdict(800.0f, 0.0f, 800.0f, visits[i], cap) == EF_DN_LIFT;
        CHECK(up == 4, "4 of the 7 visits of 5:5 last over 20 s: the ghosts get up in them (got %d)", up);
    }
}

// ---------------------------------------------------------------- v3.63.3 GF3633: the game's own ghost arrival
// EnemyGhostMayEnterRoom 0x464880 for stage 4 (no stage case: the zones of 0x4C1C80, table 0x617A68 before the Apartment
// world is completed; orig/sh4.exe bytes): yes when either zone is 0, or both are the same and not -1
static const signed char kZone4[44] = { 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 3, 3, 3, 3, 3, 3, 3,
                                        3, 3, 3, 0, 6, 4, 1, 5, 5, 5, 5, 5, 0, 6, 6, 4 };
static int StockMayEnter4(int from, int to)
{
    const int a = kZone4[from], b = kZone4[to];
    return a == 0 || b == 0 || (a == b && b != -1);
}
// the hook 0x486199 for one record on one tick: v3632 = v3.63.2 (an untagged record gets the stock answer)
static int Arrival(World *w, int type, int from, int tagged, int v3632)
{
    const int r = StockMayEnter4(from, w->room);
    int v;
    if (tagged) return r && EfAdmitFiles(FilesOk(w, type)) == EF_ADMIT_YES;  // (EF361's branch, simplified)
    v = GfArriveVerdict(!v3632, r, 0, r ? FilesOk(w, type) : -1);
    return GfArriveAnswer(v, r);
}
static void TestArrival(void)
{
    // the tester's log: 21:07:14 room 4:0B (11), All Worlds rolls n23 Whitestool -> ghost 0D v1, its files loaded for room
    // 11 only; 21:07:33 door 28 into 4:0x10 (16), room 16's list has 08 v1 (the follower's), not 0D; 21:07:39 the game's
    // arrival makes it without its model: 0x45D6F6
    int pass, i, made, kb;
    CHECK(StockMayEnter4(11, 16) && StockMayEnter4(11, 12) && !StockMayEnter4(11, 21) && StockMayEnter4(11, 31),
          "the stock stage-4 rule: 11 -> 16 and 11 -> 12 yes (zone 2), 11 -> 21 no (zone 3), room 31 (zone 0) yes");
    for (pass = 0; pass < 2; ++pass) {
        const int v3632 = pass == 0;
        World w = { 0 };
        w.arenaOk = 1, w.memo.serial = -1;
        RoomLoad(&w, 4, 11);
        CHECK(Ensure(&w, 0x0D, &kb) && kb > 0, "room 11's load reads the rolled 0D's files");
        CHECK(Arrival(&w, 0x0D, 11, 0, v3632) == 1, "in its own room the ghost is made (pass %d)", pass);
        RoomLoad(&w, 4, 16);
        w.listed[0x08] = 1;
        for (i = made = 0; i < 360; ++i) made += Arrival(&w, 0x0D, 11, 0, v3632);  // (6 s of ticks at 60 fps)
        if (v3632)
            CHECK(made > 0 && !Resident(&w, 0x0D), "v3.63.2 reproduced: the untagged 0D is let into room 16 without its files");
        else
            CHECK(made == 0, "v3.63.3: the untagged 0D never comes into room 16 (got %d yes)", made);
        CHECK(Arrival(&w, 0x08, 11, 0, v3632) == 1, "a ghost type whose files are here comes as before (pass %d)", pass);
        CHECK(Arrival(&w, 0x0D, 21, 0, v3632) == 0, "the stock no stays a no (pass %d)", pass);
        CHECK(Arrival(&w, 0x0D, 11, 1, v3632) == 0, "a tagged 0D: EF361's own files test keeps it out (pass %d)", pass);
        RoomLoad(&w, 4, 11);
        CHECK(Ensure(&w, 0x0D, &kb) && Arrival(&w, 0x0D, 16, 0, v3632) == 1, "back in room 11 (its files read again): it comes");
    }
    // the verdict table
    CHECK(GfArriveVerdict(1, 1, 0, 1) == GF_ARRIVE_FILES && GfArriveVerdict(1, 1, 0, 0) == GF_ARRIVE_NOFILES &&
          GfArriveVerdict(1, 1, 0, -1) == GF_ARRIVE_NOFILES, "untagged, stock yes: only with the files known resident");
    CHECK(GfArriveVerdict(1, 0, 0, 0) == GF_ARRIVE_STOCK && GfArriveVerdict(1, 1, 1, 0) == GF_ARRIVE_STOCK &&
          GfArriveVerdict(0, 1, 0, 0) == GF_ARRIVE_STOCK, "a stock no, a tagged ghost, GhostArriveFiles=0: the stock answer");
    CHECK(GfArriveAnswer(GF_ARRIVE_NOFILES, 1) == 0 && GfArriveAnswer(GF_ARRIVE_FILES, 1) == 1 &&
          GfArriveAnswer(GF_ARRIVE_STOCK, 0) == 0 && GfArriveAnswer(GF_ARRIVE_STOCK, 1) == 1, "the answer");
    // v3.82.1 fix 2 (JF-A-001): flameRefuse refuses an untagged stock yes even with the gate off; 0 = GfArriveVerdict exactly
    CHECK(GfArriveVerdictJf(0, 1, 0, -1, 1) == GF_ARRIVE_NOFILES && GfArriveVerdictJf(1, 1, 0, 1, 1) == GF_ARRIVE_NOFILES,
          "flames refused: a no, gate on or off");
    CHECK(GfArriveVerdictJf(1, 0, 0, 1, 1) == GF_ARRIVE_STOCK && GfArriveVerdictJf(0, 1, 1, 1, 1) == GF_ARRIVE_STOCK,
          "flames: a stock no / a tagged ghost keep their answer");
    {
        int g, s, t, f;
        for (g = 0; g < 2; ++g) for (s = 0; s < 2; ++s) for (t = 0; t < 2; ++t) for (f = -1; f < 2; ++f)
            CHECK(GfArriveVerdictJf(g, s, t, f, 0) == GfArriveVerdict(g, s, t, f), "no flame refusal: the old verdict (%d%d%d%d)", g, s, t, f);
    }
    {   // said once a type / variant and room visit
        GfSaid s = { -1, 0 };
        CHECK(GfSayOnce(&s, 7, 0x0D, 1) && !GfSayOnce(&s, 7, 0x0D, 1), "0D v1: said once in room visit 7");
        CHECK(GfSayOnce(&s, 7, 0x0D, 0) && GfSayOnce(&s, 7, 0x0C, 1), "another variant / type: its own line");
        CHECK(GfSayOnce(&s, 8, 0x0D, 1), "the next room visit: said again");
        for (i = 0; i < GF_SAID_N + 4; ++i) GfSayOnce(&s, 9, 0x0B, i);
        CHECK(s.n == GF_SAID_N && !GfSayOnce(&s, 9, 0x0F, 0), "a full list says nothing more (no overrun)");
    }
    {   // the memo holds every ghost type / variant of a stage (EF_MEMO_N 16)
        World w = { 0 };
        w.arenaOk = 1, w.memo.serial = -1;
        RoomLoad(&w, 5, 4);
        for (i = 0x0B; i <= 0x0F; ++i) FilesOk(&w, i);
        CHECK(w.memo.n == 5 && EF_MEMO_N >= 10, "5 ghost types memoized (room for 10 type / variant pairs)");
    }
}

static void TestIni(void)
{
    CHECK(EfDownWaitIni(0, 0.0) == EF_DOWNWAIT_DEFAULT, "missing: 20");
    CHECK(EfDownWaitIni(1, 0.0) == 0.0f, "0: the game's wait");
    CHECK(EfDownWaitIni(1, -5.0) == EF_DOWNWAIT_DEFAULT, "below 0: the default");
    CHECK(EfDownWaitIni(1, NAN) == EF_DOWNWAIT_DEFAULT, "not a number: the default");
    CHECK(EfDownWaitIni(1, 1.0e9) == EF_DOWNWAIT_MAX, "at most 600");
    CHECK(EfDownWaitIni(1, 7.5) == 7.5f, "7.5 s");
}

int main(void)
{
    TestCrashState();
    TestNoArena();
    TestMemo();
    TestDown();
    TestIni();
    TestArrival();  // v3.63.3 GF3633
    printf("efsafe_sim_test: %d checks, %d failed\n", g_n, g_fail);
    return g_fail ? 1 : 0;
}
