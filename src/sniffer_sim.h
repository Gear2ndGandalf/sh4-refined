// v3.64 SN364 (staging/v364_feedback/w6_sniffer/PLAN.md; the user's v3.63.3 issue 3: "At 10:26 PM CST there is a sniffer
// stuck spinning"): the pure parts of the Sniffer Dog's rate rows and of the dog watch. Pure C (no game memory): included by
// sniffer.inc and by the native test test/sniffer_test.c (test/build_sniffer_test.cmd). GOG v7 VAs; every byte string read
// from the stock exe (SH4Decomp orig/sh4.exe, md5 15a85581); the code is SH4Decomp src/enemy/en_48bdb0.c.
//
// The cause (FrameMode 0, monsters stepping every tick: EntityGate=0). The dog's root motion is rate-correct (the tail's
// rows 0x48CFC2 / 0x48D21E: its keyframe step 1 / frames becomes 30 / N of it), but three per-tick numbers of its own were
// left at their 30 Hz values:
//   1. its "blocked" test 0x48D9C0 (states 4 and 0A, only while it runs: anims 0 / 16): moved less than 20 u (the double
//      at 0x5BAD68, `fcomp qword` at 0x48DA6D) since the last tick, fps / 4 (state 4) or fps / 8 (state 0A) ticks in a row
//      -> it gives the chase up (state 4: timer[3] = 3 s without noticing you, state 2: it stands and turns about) or ends
//      its run (state 0A). Its run (anim 16, table 0x616310) moves 64..80 u a tick at 30, 10.7..13.3 at 180 (16..20 at
//      120): at 120 and 180 every run is "blocked" after a quarter second on open ground;
//   2. its turn step 0x48D560 (SnifferDogTurnToHome, the step its callers push: state 2 1 deg 0x49241C, state 4 3..6 deg
//      0x48EED3, state 13 3 deg 0x4901B0): six times its turn rate at 180 (540 to 1080 deg/s in state 4), while it moves
//      at its 30 Hz speed;
//   3. its circling offset 0x48D3E0 (states 4 / 7 with a circling target: +-300 u at 20 u a tick running, +-250 at 4
//      otherwise, `fld` 0x48D3FA / 0x48D40A): its goal swings beside you six times as fast.
// Together: a dog after you runs a quarter second, stops, whips about at its look-around turns, runs again, and near you
// turns on the spot after a goal that swings from side to side (the user's spin).
// The fix (hidden [Window] DogRate=1): the three numbers follow the rate as the tail's rows do (x 30 / N at 60 / 120 / 180,
// the stock ones inside the entity gate's 30 Hz updates and at any other rate): (1) and (3) by repointing the operand to
// this dll's slot, (2) by the three calls going through a thunk that scales the pushed step.
#ifndef SNIFFER_SIM_H
#define SNIFFER_SIM_H
#include <float.h>
#include <math.h>
#include <string.h>

// ---------------------------------------------------------------- the rate rows
// an operand repointed to this dll's slot: `va` the instruction, its stock bytes, the stock value it reads
typedef struct {
    unsigned va;
    unsigned char orig[6];
    double v30;           // the value at 30 (a distance or a step per tick)
    int dbl;              // 1 = the instruction reads a double (qword), 0 = a float
    const char *what;
} SnRateRow;
static const SnRateRow kSnRate[] = {
    // SnifferDogBlocked 0x48D9C0: `fcomp qword ptr [0x5BAD68]` (20.0): moved less than this since the last tick
    { 0x48DA6D, { 0xDC, 0x1D, 0x68, 0xAD, 0x5B, 0x00 }, 20.0, 1, "its blocked test (moved under 20 u a tick)" },
    // SnifferDogStepCircle 0x48D3E0: `fld dword ptr [0x5B7EC0]` (20.0) running, `fld dword ptr [0x5B7D34]` (4.0) otherwise
    { 0x48D3FA, { 0xD9, 0x05, 0xC0, 0x7E, 0x5B, 0x00 }, 20.0, 0, "its circling offset's step running (20 u a tick)" },
    { 0x48D40A, { 0xD9, 0x05, 0x34, 0x7D, 0x5B, 0x00 }, 4.0, 0, "its circling offset's step walking (4 u a tick)" },
};
#define SN_NRATE ((int)(sizeof kSnRate / sizeof kSnRate[0]))
// the calls of SnifferDogTurnToHome 0x48D560 (task in eax, the step pushed: `E8 rel32`); the step they push at 30
typedef struct { unsigned va; float step30; const char *what; } SnTurnCall;
#define SN_TURN_FN 0x48D560u
static const SnTurnCall kSnTurn[] = {
    { 0x48EED3, 0.05235988f, "state 4 (the hunt): 3 deg, 6 deg within 60 u" },
    { 0x4901B0, 0.05235988f, "state 13 (the growl): 3 deg" },
    { 0x49241C, 0.017453292f, "state 2 (looking about): 1 deg" },
};
#define SN_NTURN ((int)(sizeof kSnTurn / sizeof kSnTurn[0]))
// the stock bytes of a call at va to `to`
static void SnCallBytes(unsigned va, unsigned to, unsigned char out[5])
{
    const unsigned rel = to - (va + 5u);
    out[0] = 0xE8;
    memcpy(out + 1, &rel, 4);
}
// the scale of a per-tick number at N ticks a second (30 / N at 60 / 120 / 180; any other rate: 1, the stock value, as the
// tail keeps its 30 Hz values outside its tables)
static double SnScale(int n) { return n == 60 || n == 120 || n == 180 ? 30.0 / (double)n : 1.0; }

// v3.64 FIX1 R1 (MODES_CUTSCENES_AUDIT R1): the dog's per-tick rolls `DogRand() % m == 0`, made every tick: in
// SnifferDogWantsToBark 0x48DD40 (a bark when you are behind it with your back turned, by your action: % 10 / % 15 / % 45;
// state 4 calls it within 600 u and barks only on Normal / Hard (0x48D9A0), state 13 calls it too) and state 13's % 30
// (within 300 u it ends its growl for the hunt; any difficulty). At 120 / 180 they came 4 / 6 times as often a second (and
// v3.64.0's hunt no longer drops near you). Each modulus is `mov ecx, m` (B9 imm32) before `idiv ecx`: at 60 / 120 / 180
// it is replaced by the modulus whose chance gives the same chance a second as m at 30 (one DogRand per roll as the game
// makes it: its random sequence kept). DogRand ((r & 0x7FFF) << 16 | r >> 1, one 15-bit rand) is not uniform modulo m:
// % 10 and % 15 both hit 1 in 10, % 45 1 in 30, % 30 1 in 20, and m x N / 30 can be far off (% 60 hits 1 in 40, not 1 in
// 60): so the moduli below are chosen over DogRand's 32768 values (the closest to 1 - (1 - P(m))^(30 / N); all within
// 2.6 %; sniffer_test recomputes them). Its two rolls `% (fps x 1.6)` already follow the rate (SystemGetFps 0x55AE50); the
// bark -> lunge rolls of state 14 (% 3 / % 2) are made once a bark, not a tick.
typedef struct { unsigned va; unsigned char orig[5]; int m30; int mod[3]; const char *what; } SnRollRow;
static const SnRollRow kSnRoll[] = {
    { 0x48DE3A, { 0xB9, 0x0A, 0x00, 0x00, 0x00 }, 10, { 20, 38, 58 }, "its bark roll, your action 5 (1 in 10 a tick)" },
    { 0x48DEA3, { 0xB9, 0x0F, 0x00, 0x00, 0x00 }, 15, { 30, 57, 58 }, "its bark roll, your action 3 (1 in 10 a tick: % 15)" },
    { 0x48DEE0, { 0xB9, 0x2D, 0x00, 0x00, 0x00 }, 45, { 90, 177, 267 }, "its bark roll, your action 3 / 4 (1 in 30 a tick: % 45)" },
    { 0x48FE31, { 0xB9, 0x1E, 0x00, 0x00, 0x00 }, 30, { 60, 79, 177 }, "state 13's end of the growl within 300 u (1 in 20 a tick: % 30)" },
};
#define SN_NROLL ((int)(sizeof kSnRoll / sizeof kSnRoll[0]))
// the modulus of row r at N ticks a second: its table at 60 / 120 / 180, else the stock m (as SnScale)
static int SnRollMod(const SnRollRow *r, int n) { return n == 60 ? r->mod[0] : n == 120 ? r->mod[1] : n == 180 ? r->mod[2] : r->m30; }
// DogRand of one rand() value r (0 .. 32767), as 0x48DE26 .. 0x48DE37 build it
static int SnDogRand(unsigned r) { return (int)((r & 0x7FFFu) << 16 | r >> 1); }
// the chance that DogRand % m == 0 over the 32768 values of one rand()
static double SnRollP(int m)
{
    unsigned r, hit = 0;
    for (r = 0; r < 32768u; ++r) hit += SnDogRand(r) % m == 0;
    return hit / 32768.0;
}

// ---------------------------------------------------------------- the blocked test, modelled (for the test and the plan)
// its run (anim 16, SnifferDogGetKeyTable1 -> 0x616310): {first frame, last frame, z} rows; a tick at 30 adds z / frames
typedef struct { int first, last; float z; } SnKey;
static const SnKey kSnRun[] = { { 0, 1, 144.0f }, { 2, 7, 480.0f }, { 8, 9, 144.0f }, { 10, 13, 256.0f }, { 14, 14, 72.0f } };
#define SN_NRUN ((int)(sizeof kSnRun / sizeof kSnRun[0]))
#define SN_RUN_FRAMES 15
// the run's step of a tick at N in its anim frame f (the tail's row: x 30 / N; the animation stays 30 frames a second)
static float SnRunStep(int frame, int n)
{
    int i;
    for (i = 0; i < SN_NRUN; ++i)
        if (frame >= kSnRun[i].first && frame <= kSnRun[i].last)
            return kSnRun[i].z / (float)(kSnRun[i].last - kSnRun[i].first + 1) * (float)(30.0 / (double)n);
    return 0.0f;
}
// 0x48D9C0's rule over a run of `ticks` ticks at N whose moves are `frac` of the run's steps (1 open ground, 0 a wall):
// returns the tick at which it says "blocked" (count = fps / 4 ticks in a row under the limit), 0 = never
static int SnBlockedAt(int n, double limit, double frac, int ticks)
{
    const int count = n / 4;
    int t, run = 0;
    for (t = 1; t <= ticks; ++t) {
        const int frame = (int)((double)(t - 1) * 30.0 / (double)n) % SN_RUN_FRAMES;
        const double moved = SnRunStep(frame, n) * frac;
        if (moved < limit) {
            if (++run >= count) return t;
        } else {
            run = 0;
        }
    }
    return 0;
}

// ---------------------------------------------------------------- the dog watch (log only)
// Every normal-play tick each Sniffer Dog (type 0A, not dead, not a boss) is sampled every SN_SAMPLE s of play: its yaw
// (SnifferDog +0x44, rot.y) and its place (work +0x00). An episode: within SN_WINDOW s it turned SN_SPINTURN or more (the
// sum of its turns) while its place moved less than SN_SPINMOVE from where the window began: it spins on the spot. Its AI
// states in the window are kept (a dog going 4 -> 2 -> 4 keeps one window). Stock at 30 a dog turns 90 deg/s in its hunt
// (up to 180 within 60 u) and 30 deg/s looking about: at most 450 deg in a window, and then it moves.
#define SN_SAMPLE 0.1f
#define SN_WINDOW 2.5f
#define SN_SPINTURN 9.424778f   // 540 deg
#define SN_SPINMOVE 300.0f
#define SN_N 96                 // = the enemy list walk's guard
#define SN_TWOPI 6.2831853f
typedef struct {
    unsigned id;
    float t0, x0, z0;      // the window's start: time, place
    float ts, ys;          // the last sample: time, yaw
    float turn;            // turned in the window (radians, summed)
    unsigned states;       // AI states seen in the window (bit per state 0..31)
    int samples, episodes;
    float epTurn, epMove;  // the last episode's turn (radians) and move (u)
    unsigned epStates;
} SnE;
typedef struct {
    int serial, n, full, watched, episodes;
    SnE e[SN_N];
} SnRoom;
static void SnRoomReset(SnRoom *r, int serial)
{
    memset(r, 0, sizeof *r);
    r->serial = serial;
}
static SnE *SnFind(SnRoom *r, unsigned id)
{
    int i;
    SnE *e;
    for (i = 0; i < r->n; ++i)
        if (r->e[i].id == id) return &r->e[i];
    if (r->n >= SN_N) {
        r->full = 1;
        return 0;
    }
    e = &r->e[r->n++];
    memset(e, 0, sizeof *e);
    e->id = id, e->t0 = -1.0f;
    ++r->watched;
    return e;
}
static float SnWrap(float a)
{
    while (a > 3.14159265f) a -= SN_TWOPI;
    while (a < -3.14159265f) a += SN_TWOPI;
    return a;
}
static void SnRestart(SnE *e, float now, float yaw, float x, float z, int st)
{
    e->t0 = now, e->x0 = x, e->z0 = z, e->ts = now, e->ys = yaw, e->turn = 0.0f, e->samples = 0;
    e->states = st >= 0 && st < 32 ? 1u << st : 0u;
}
// one tick's look: 1 = a spin episode ended now (e->ep* say what), 0 = none
static int SnStep(SnE *e, float now, float yaw, float x, float z, int st)
{
    float mx, mz, move;
    if (!_finite(now) || !_finite(yaw) || !_finite(x) || !_finite(z) || yaw > 1000.0f || yaw < -1000.0f) {
        e->t0 = -1.0f;
        return 0;
    }
    if (e->t0 < 0.0f || now < e->t0 || now - e->ts > 1.0f) {  // (a new dog, the clock went back, a gap: a pause, away)
        SnRestart(e, now, yaw, x, z, st);
        return 0;
    }
    if (st >= 0 && st < 32) e->states |= 1u << st;
    if (now - e->ts < SN_SAMPLE) return 0;
    e->turn += fabsf(SnWrap(yaw - e->ys));
    e->ys = yaw, e->ts = now, ++e->samples;
    mx = x - e->x0, mz = z - e->z0;
    move = sqrtf(mx * mx + mz * mz);
    if (move >= SN_SPINMOVE) {  // it went somewhere: a new window from here
        SnRestart(e, now, yaw, x, z, st);
        return 0;
    }
    if (now - e->t0 < SN_WINDOW) return 0;
    {
        const int spin = e->turn >= SN_SPINTURN;
        if (spin) e->epTurn = e->turn, e->epMove = move, e->epStates = e->states, ++e->episodes;
        SnRestart(e, now, yaw, x, z, st);
        return spin;
    }
}
#endif
