// v3.61 EF361 (staging/v361_feedback/w5_follow/PLAN.md; the user's v3.60 QA 17 and Issue 10): the pure rules of two
// Enemies Follow fixes. Included by enemies.inc after chase_sim.h; native test: test/efsafe_sim_test.c
// (test/build_efsafe_test.cmd).
//
// 1. QA 17, the crash at 18:02:55 (exception C0000005 at 0045D6F6, a read of 00000060): a Quick Load put the save's
//    followers back in room 5:5, among them two ghosts that had followed the player in (FFFF0002 Cynthia 0C v0, FFFF0009
//    0D v1). Their tags were restored (enmfollow.inc EfRestoreAtLoad) but their files were not: room 5:5's list has no
//    0C / 0D and the files Refined had loaded for them at the door (EnmEnsureFiles) are let go at every room load, the
//    load's too. The tag let the ghost in (0x486199 EnmGhostRoom), the game made it (0x486070 -> 0x4852B0) with a model
//    whose data is NULL (the dump: task 011BCD00, type 0D, model data +0xB4 = 0, data handles +0x98 / +0x9C = 0), and
//    GhostUpdate 0x484430 -> 0x45DF80 -> 0x45D6C0 read [data + 0x60]. The fix:
//    - at the restore, a ghost tag is kept only once its files are resident (EnmEnsureFiles, the room load's own loader:
//      EF_TAGF_HERE / EF_TAGF_LOADED); without them the ghost keeps its record and pursuit, and comes at a later door;
//    - at every admission of a tagged ghost, its files must be resident in this room (EfAdmitFiles; a memo per room load,
//      EfMemo: the files change only at a room load, whose door serial the memo keys on). The backstop for any path.
// 2. Issue 10, "the ghosts around 6:26PM CST would not follow me" (the 1804 log, 18:23 - 18:28, rooms 5:4 <-> 5:5): both
//    ghosts were tagged at every door and let in ("may come into room 5"), yet "0 of 2 came in ... 2 still arriving"
//    each time (up to 68 s). Not the sense range (every door: 0 beyond it, 0 on another floor). They lay down: knocked to
//    0 HP (and pinned before): a down that ends with HP 0 rolls (1 .. 2) x 600 s (0x47C030; the hit handlers 0x47B290 /
//    0x47F6E0 roll the same for the Sword's kind of hit, and at least 30 s at HP 0). Under Relentless a
//    downed ghost pursues (pursuit_sim.h EfDownLoses), so it is tagged, and in a room it is not from the game makes its
//    arrival placeholder (0x486070, task 0x486030), which waits out the record's countdown, then grows its HP by
//    (3 << difficulty) a second to the full HP, then turns real at 5 % a tick (0x485D90). In its own room it lies down
//    again (the record's restore, 0x47E0B0). FollowDownWait (hidden, [Gameplay], seconds, default 20; 0 = the game's
//    wait) ends that wait for a tagged ghost: once its placeholder has waited that long in the room you are in, its
//    countdown is 0 and its HP full (the game then makes it real as always, at full HP: 0x4852B0's damage is 0).
#ifndef EFSAFE_SIM_H
#define EFSAFE_SIM_H

// ---------------------------------------------------------------- 1. the files
// the restore's verdict for one saved ghost tag: ensureOk = EnmEnsureFiles' answer (1 = every file resident), kb = the KB
// it read now (0 = they were resident already)
enum { EF_TAGF_HERE = 0, EF_TAGF_LOADED = 1, EF_TAGF_NONE = 2 };
static int EfTagFilesVerdict(int ensureOk, int kb) { return !ensureOk ? EF_TAGF_NONE : kb > 0 ? EF_TAGF_LOADED : EF_TAGF_HERE; }
static int EfTagKeeps(int verdict) { return verdict == EF_TAGF_HERE || verdict == EF_TAGF_LOADED; }

// a tagged ghost the other gates let in comes only with its files resident (filesOk: 1 yes, 0 no, -1 not known = no)
enum { EF_ADMIT_YES = 0, EF_ADMIT_NOFILES = 1 };
static int EfAdmitFiles(int filesOk) { return filesOk == 1 ? EF_ADMIT_YES : EF_ADMIT_NOFILES; }

// the memo of EnmLoadedHere per type / variant, for one room load (door serial, stage, room) and one count of the extra
// files Refined read into this room (enemies.inc g_enmExtraN: every EnmEnsureFiles that reads a file raises it). A new
// room load (a Quick Load of the same room included: the serial moves on at every room load) or a new file empties it.
#define EF_MEMO_N 16  // v3.63.3 GF3633: was 8 (every ghost type / variant of a stage now asks: 0B v0..3, 0C, 0D, 0E, 0F)
typedef struct { short type, variant; signed char ok; } EfMemoE;
typedef struct { int serial, stage, room, extra, n; EfMemoE e[EF_MEMO_N]; } EfMemo;
static void EfMemoReset(EfMemo *m, int serial, int stage, int room, int extra)
{
    m->serial = serial, m->stage = stage, m->room = room, m->extra = extra, m->n = 0;
}
// -1 = not known for this room load (the caller asks EnmLoadedHere, then EfMemoPut); 0 / 1 = the answer
static int EfMemoGet(EfMemo *m, int serial, int stage, int room, int extra, int type, int variant)
{
    int i;
    if (m->serial != serial || m->stage != stage || m->room != room || m->extra != extra) {
        EfMemoReset(m, serial, stage, room, extra);
        return -1;
    }
    for (i = 0; i < m->n && i < EF_MEMO_N; ++i)
        if (m->e[i].type == type && m->e[i].variant == variant) return m->e[i].ok;
    return -1;
}
static void EfMemoPut(EfMemo *m, int type, int variant, int ok)  // (full: not kept, asked again: never a wrong answer)
{
    if (m->n < 0 || m->n >= EF_MEMO_N) return;
    m->e[m->n].type = (short)type, m->e[m->n].variant = (short)variant, m->e[m->n].ok = (signed char)(ok ? 1 : 0);
    ++m->n;
}

// ---------------------------------------------------------------- 2. a tagged ghost's arrival placeholder
#define EF_DOWNWAIT_DEFAULT 20.0f  // FollowDownWait (s): a tagged ghost's placeholder waits at most this long in your room
#define EF_DOWNWAIT_MAX 600.0f
#define EF_FINITE(x) ((x) == (x) && (x) < 3.0e38f && (x) > -3.0e38f)
// the HP a placeholder grows a second (0x485D90: (3 << difficulty) x dt; gGame.difficulty 1..3, anything else reads 2)
static float EfRegenRate(int difficulty)
{
    if (difficulty < 1 || difficulty > 3) difficulty = 2;
    return (float)(3 << difficulty);
}
// the game's own wait left before the placeholder may turn real: its countdown, then its HP to the full HP
static float EfStockWait(float cd, float hp, float hpMax, int difficulty)
{
    float w = 0.0f;
    if (!EF_FINITE(cd) || !EF_FINITE(hp) || !EF_FINITE(hpMax)) return -1.0f;  // (not known)
    if (cd > 0.0f) w += cd;
    if (hp < hpMax) w += (hpMax - hp) / EfRegenRate(difficulty);
    return w;
}
// one tick's verdict on a tagged ghost's placeholder: waited = seconds it has waited in this room visit, cap = FollowDownWait
// (0 = the game's wait). EF_DN_UP: nothing holds it (the game's 5 % a tick); DOWN: its countdown runs; REGEN: its HP grows;
// LIFT: it has waited cap seconds: the countdown goes to 0 and the HP to full now. A value that is not a number: UP (untouched).
enum { EF_DN_UP = 0, EF_DN_DOWN = 1, EF_DN_REGEN = 2, EF_DN_LIFT = 3 };
static int EfDownVerdict(float cd, float hp, float hpMax, float waited, float cap)
{
    int down, weak;
    if (!EF_FINITE(cd) || !EF_FINITE(hp) || !EF_FINITE(hpMax) || !(hpMax > 0.0f)) return EF_DN_UP;
    down = cd > 0.0f, weak = hp < hpMax;
    if (!down && !weak) return EF_DN_UP;
    if (cap > 0.0f && EF_FINITE(waited) && waited >= cap) return EF_DN_LIFT;
    return down ? EF_DN_DOWN : EF_DN_REGEN;
}
// the hidden key: missing, below 0 or not a number = the default; 0 = the game's own wait; at most EF_DOWNWAIT_MAX
static float EfDownWaitIni(int present, double v)
{
    if (!present || !(v == v) || v < 0.0) return EF_DOWNWAIT_DEFAULT;
    return (float)(v > EF_DOWNWAIT_MAX ? EF_DOWNWAIT_MAX : v);
}

// ---------------------------------------------------------------- 3. v3.63.3 GF3633: every ghost the game's arrival brings
// A tester's crash (v3.63.2, 2026-11-29 21:07:39, the Water Prison; staging/v3633_feedback/w3_ghostfiles/PLAN.md): the
// same fault as QA 17 (0x45D6F6 mov ecx,[eax+60h], the body-box test 0x45D6C0 on a model whose data +0xB4 is NULL). The
// Randomizer (All Worlds) rolled ghost 0D v1 into room 4:0B and loaded its files for that room only; the player went
// through door 28 into 4:0x10. Enemies Follow Monsters did not tag the ghost, so Refined's hook at 0x486199
// (EnemyGhostArrivalCheck 0x486150's `call 464880`) passed the stock answer through. The stock rule
// EnemyGhostMayEnterRoom 0x464880 has no case for stage 4: it compares the zones of the two rooms (0x4C1C80, the table
// 0x617A68: rooms 11 and 16 are both zone 2) and said yes, the room timer ran out, 0x486070 made the arrival placeholder
// and then the ghost without its model. Now the hook asks the same files test as EF361 for an untagged ghost the stock
// rule lets in; without its files the answer is no (the record stays in its room; the game asks again every frame).
enum { GF_ARRIVE_STOCK = 0, GF_ARRIVE_FILES = 1, GF_ARRIVE_NOFILES = 2 };
// gateOn: [Gameplay] GhostArriveFiles (hidden, 1); stockYes: 0x464880's answer; tagged: EnmGhostTagged (its own branch
// tests the files: EfTagAdmitFiles); filesOk: EfFilesOkHere (1 yes, 0 no, -1 not known = no)
static int GfArriveVerdict(int gateOn, int stockYes, int tagged, int filesOk)
{
    if (!gateOn || !stockYes || tagged) return GF_ARRIVE_STOCK;
    return filesOk == 1 ? GF_ARRIVE_FILES : GF_ARRIVE_NOFILES;
}
// v3.82.1 fix 2 (Codex JF-A-001): as GfArriveVerdict, and flameRefuse = jflame_sim.h JfArriveRefuses for this record
// (0 for every type but Jasper 0D v0): an untagged stock yes with flameRefuse is refused even with the gate off
static int GfArriveVerdictJf(int gateOn, int stockYes, int tagged, int filesOk, int flameRefuse)
{
    if (stockYes && !tagged && flameRefuse) return GF_ARRIVE_NOFILES;
    return GfArriveVerdict(gateOn, stockYes, tagged, filesOk);
}
// the hook's answer to the game: a no for files, else the stock answer untouched
static int GfArriveAnswer(int verdict, int stockAnswer) { return verdict == GF_ARRIVE_NOFILES ? 0 : stockAnswer; }

// once per type / variant and room visit (the door serial moves at every room load): 1 = not said yet (then marked).
// A full list says nothing more this visit (never a wrong line, only a missing one).
#define GF_SAID_N 16
typedef struct { int serial, n; short type[GF_SAID_N], variant[GF_SAID_N]; } GfSaid;
static int GfSayOnce(GfSaid *s, int serial, int type, int variant)
{
    int i;
    if (s->serial != serial || s->n < 0) s->serial = serial, s->n = 0;
    for (i = 0; i < s->n && i < GF_SAID_N; ++i)
        if (s->type[i] == type && s->variant[i] == variant) return 0;
    if (s->n >= GF_SAID_N) return 0;
    s->type[s->n] = (short)type, s->variant[s->n] = (short)variant, ++s->n;
    return 1;
}
#endif
