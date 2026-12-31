// v3.47 RG347: native test of src\regen_sim.h (test\build_regen_test.cmd): Refined's own Regeneration: the ini texts,
// Playable Eileen's seed, the rates at any max HP and frame rate (30 .. 180 fps), the RegenDelay wait after a loss, the
// aura / Room 302 / busy / pause / door rules, full HP, who heals and the row's mode, Life Steal's heal route, the log runs.
#include <stdio.h>
#include <math.h>
#include "../src/regen_sim.h"

static int g_fail, g_n;
#define CHECK(c, ...) do { ++g_n; if (!(c)) { ++g_fail; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

static RgIn In(float hp, float mx, int level, int rate)
{
    RgIn in;
    memset(&in, 0, sizeof in);
    in.hp = hp;
    in.mx = mx;
    in.room = 0x00030001u;
    in.dt = RgDt(rate);
    in.perSec = RgPerSec(level, mx);
    in.delay = 10.0f;
    return in;
}
// runs the regen for `secs` game seconds at `rate` fps from hp (healing applied as the game would: capped at max)
static float Run(RgState *s, float hp, float mx, int level, int rate, double secs, int *lastState)
{
    const int n = (int)(secs * rate + 0.5);
    int i, st = RGS_OFF;
    float lost;
    for (i = 0; i < n; ++i) {
        RgIn in = In(hp, mx, level, rate);
        const float add = RgStep(s, &in, &st, &lost);
        hp = hp + add > mx ? mx : hp + add;
        RgNoteHp(s, hp);
    }
    if (lastState) *lastState = st;
    return hp;
}

static void TestParse(void)
{
    int k;
    CHECK(RgParseLevel("Off", &k) == 0 && k, "Off");
    CHECK(RgParseLevel("x1", &k) == 1 && k && RgParseLevel("X1.25", &k) == 2 && k && RgParseLevel("x2", &k) == 3 && k, "x1 / X1.25 / x2");
    CHECK(RgParseLevel("on", &k) == 1 && k, "On reads as x1");
    CHECK(RgParseLevel("x3", &k) == 0 && !k, "x3 is unknown: Off");
    CHECK(RgParseLevel("x1.2", &k) == 0 && !k && RgParseLevel("", &k) == 0 && !k && RgParseLevel(NULL, &k) == 0 && !k,
          "a prefix, empty, NULL: Off (unknown)");
    CHECK(RgParseLevel("Custom", &k) == 0 && !k, "the v3.46 row's Custom is not a Refined value");
    CHECK(RgClampDelay(5) == 10 && RgClampDelay(10) == 10 && RgClampDelay(45) == 45 && RgClampDelay(500) == 120 &&
          RgClampDelay(-3) == 10, "RegenDelay 10..120");
}

static void TestSeed(void)
{
    CHECK(RgLevelFromPe("1", "15") == 1 && RgLevelFromPe("1", "18.75") == 2 && RgLevelFromPe("1", "30") == 3, "PE's rates seed x1 / x1.25 / x2");
    CHECK(RgLevelFromPe("0", "15") == 0 && RgLevelFromPe("1", "0") == 0, "PE's Regen 0 or rate 0 seeds Off");
    CHECK(RgLevelFromPe("1", "20") == -1 && RgLevelFromPe("1", "50") == -1, "another rate: no seed");
    CHECK(RgLevelFromPe(NULL, NULL) == 1, "missing keys: PE's defaults 1 / 15 = x1");
    CHECK(RgLevelFromPe("1", "15.004") == 1 && RgLevelFromPe("1", "15.02") == -1, "rates compared within 0.01");
}

static void TestRates(void)
{
    static const int kRate[4] = { 30, 60, 120, 180 };
    int r, lv;
    CHECK(RgPerSec(0, 200.0f) == 0.0f && RgPerSec(4, 200.0f) == 0.0f && RgPerSec(1, 0.0f) == 0.0f, "no rate: Off, out of range, no max");
    CHECK(fabs(RgPerSec(1, 200.0f) - 0.5f) < 1e-6f && fabs(RgPerSec(3, 200.0f) - 1.0f) < 1e-6f && fabs(RgPerSec(2, 100.0f) - 0.3125f) < 1e-6f,
          "x1 = 15 %% of 200 a minute = 0.5 HP/s; x2 = 1 HP/s; x1.25 at 100 = 0.3125 HP/s");
    CHECK(fabs(RgDt(60) - 1.0f / 60.0f) < 1e-7f && fabs(RgDt(0) - 1.0f / 30.0f) < 1e-7f && fabs(RgDt(9) - 1.0f / 30.0f) < 1e-7f &&
          fabs(RgDt(241) - 1.0f / 30.0f) < 1e-7f && fabs(RgDt(180) - 1.0f / 180.0f) < 1e-7f, "dt = 1 / rate (10..240), else 1/30");
    for (lv = 1; lv < RG_LEVELS; ++lv)
        for (r = 0; r < 4; ++r) {
            RgState s;
            float hp;
            int st;
            RgReset(&s);
            hp = Run(&s, 40.0f, 200.0f, lv, kRate[r], 60.0, &st);  // one minute: + rate % of max (one tick of sampling)
            {
                const float want = 40.0f + 200.0f * kRgRatePct[lv] / 100.0f, tick = RgPerSec(lv, 200.0f) / (float)kRate[r];
                CHECK(fabs(hp - want) <= tick + 0.05f && st == RGS_HEAL, "level %d at %d fps: %.3f after a minute (want %.3f)", lv, kRate[r], hp, want);
            }
        }
    {   // the same feel at any max HP: 0 -> full takes 100 / rate minutes
        RgState s;
        int st;
        float hp;
        RgReset(&s);
        hp = Run(&s, 10.0f, 100.0f, 3, 60, 179.0, &st);
        CHECK(hp < 100.0f && hp > 99.0f && st == RGS_HEAL, "x2 at max 100: 10 -> %.2f in 179 s (full needs 180 s)", hp);
        hp = Run(&s, hp, 100.0f, 3, 60, 2.0, &st);
        CHECK(hp == 100.0f && st == RGS_FULL, "then full exactly (%.3f), state full", hp);
    }
}

static void TestDelay(void)
{
    RgState s;
    RgIn in;
    float add, lost, hp;
    int st, i;
    RgReset(&s);
    in = In(150.0f, 200.0f, 1, 60);
    RgStep(&s, &in, &st, &lost);
    CHECK(st == RGS_RESET && s.have && s.lastHp == 150.0f, "the first tick takes the sample");
    add = RgStep(&s, &in, &st, &lost);
    CHECK(st == RGS_HEAL && add > 0.0f && lost == 0.0f, "then heals (no loss before)");
    RgNoteHp(&s, 150.0f + add);
    in.hp = 120.0f;  // a hit
    add = RgStep(&s, &in, &st, &lost);
    CHECK(st == RGS_WAIT && add == 0.0f && fabs(lost - (30.0f + RgPerSec(1, 200.0f) / 60.0f)) < 0.01f, "a hit: the wait starts (lost %.2f)", lost);
    hp = 120.0f;
    for (i = 0; i < 60 * 10 - 2; ++i) {
        in.hp = hp;
        add = RgStep(&s, &in, &st, &lost);
    }
    CHECK(st == RGS_WAIT && add == 0.0f, "still waiting just before 10 s");
    for (i = 0; i < 4; ++i) {
        in.hp = hp;
        add = RgStep(&s, &in, &st, &lost);
        hp += add;
        RgNoteHp(&s, hp);
    }
    CHECK(st == RGS_HEAL && hp > 120.0f, "heals again after 10 s unhurt");
    in.hp = hp - 0.005f;  // a rounding wobble is not a hit
    RgStep(&s, &in, &st, &lost);
    CHECK(st == RGS_HEAL && lost == 0.0f, "a drop of 0.005 HP is not a hit");
    in.hp = hp - 5.0f;
    RgStep(&s, &in, &st, &lost);
    CHECK(st == RGS_WAIT && fabs(RgWaitLeft(&s, 10.0f) - 10.0) < 1e-9, "a second hit restarts the full wait (%.3f left)", RgWaitLeft(&s, 10.0f));
    {   // a rise from an item inside the wait does not end it, nor is it a loss
        const float h = hp - 5.0f;
        in.hp = h + 50.0f;
        RgStep(&s, &in, &st, &lost);
        CHECK(st == RGS_WAIT && lost == 0.0f, "an item heal inside the wait: still waiting, no loss");
    }
    {   // the wait counts while Refined does not heal (Off / PE's own): turned on later, it still waits
        RgState t;
        RgIn o = In(100.0f, 200.0f, 0, 30);
        RgReset(&t);
        RgStep(&t, &o, &st, &lost);
        o.hp = 90.0f;
        RgStep(&t, &o, &st, &lost);
        CHECK(st == RGS_OFF && lost > 9.9f, "Off: the loss is still seen");
        o.perSec = RgPerSec(1, 200.0f);
        RgStep(&t, &o, &st, &lost);
        CHECK(st == RGS_WAIT, "turned on right after: it waits out the delay");
    }
}

static void TestGates(void)
{
    RgState s;
    RgIn in;
    float add, lost;
    int st;
    double c;
    RgReset(&s);
    in = In(100.0f, 200.0f, 2, 60);
    RgStep(&s, &in, &st, &lost);
    in.aura = 1;
    add = RgStep(&s, &in, &st, &lost);
    CHECK(st == RGS_AURA && add == 0.0f, "in a ghost aura: no heal");
    in.aura = 0;
    in.r302 = 1;
    add = RgStep(&s, &in, &st, &lost);
    CHECK(st == RGS_R302 && add == 0.0f, "Room 302's own heal runs: no heal (no stacking)");
    in.r302 = 0;
    in.busy = 1;
    add = RgStep(&s, &in, &st, &lost);
    CHECK(st == RGS_BUSY && add == 0.0f, "an event / door / dying state: no heal");
    in.busy = 0;
    c = s.clock;
    in.paused = 1;
    in.hp = 50.0f;  // a scripted loss while paused
    add = RgStep(&s, &in, &st, &lost);
    CHECK(st == RGS_PAUSED && add == 0.0f && s.clock == c && s.lastHp == 100.0f, "paused: no heal, the clock and the sample stand still");
    in.paused = 0;
    add = RgStep(&s, &in, &st, &lost);
    CHECK(st == RGS_WAIT && lost > 49.9f, "after the pause the loss counts: the wait starts");
    {
        RgState d;
        RgIn z = In(0.0f, 200.0f, 1, 60);
        RgReset(&d);
        RgStep(&d, &z, &st, &lost);
        add = RgStep(&d, &z, &st, &lost);
        CHECK(st == RGS_DEAD && add == 0.0f, "no healing at 0 HP");
    }
    {   // a door / load / stall / max change restarts the sample: no loss counted across it
        RgState d;
        RgIn z = In(150.0f, 200.0f, 1, 60);
        RgReset(&d);
        RgStep(&d, &z, &st, &lost);
        z.room = 0x00030002u;
        z.hp = 80.0f;
        add = RgStep(&d, &z, &st, &lost);
        CHECK(st == RGS_RESET && add == 0.0f && lost == 0.0f && d.lastHp == 80.0f, "a new room: the sample restarts, no loss");
        add = RgStep(&d, &z, &st, &lost);
        CHECK(st == RGS_HEAL, "then it heals (no wait: nothing was lost in play)");
        z.gap = 1;
        z.hp = 40.0f;
        RgStep(&d, &z, &st, &lost);
        CHECK(st == RGS_RESET && lost == 0.0f, "a stall of the game loop (a load): restart");
        z.gap = 0;
        z.mx = 220.0f;
        RgStep(&d, &z, &st, &lost);
        CHECK(st == RGS_RESET && d.lastMax == 220.0f, "a new max HP: restart");
        z.mx = 0.0f;
        RgStep(&d, &z, &st, &lost);
        CHECK(st == RGS_RESET && !d.have, "no max HP: no sample");
        {
            volatile float zero = 0.0f;
            z.mx = 200.0f;
            z.hp = zero / zero;
            RgStep(&d, &z, &st, &lost);
            CHECK(st == RGS_RESET && !d.have, "a NaN HP: no sample");
        }
    }
    {   // a hit and the aura together: the wait is reported first; full HP is reported only when nothing else holds
        RgState d;
        RgIn z = In(200.0f, 200.0f, 1, 60);
        RgReset(&d);
        RgStep(&d, &z, &st, &lost);
        add = RgStep(&d, &z, &st, &lost);
        CHECK(st == RGS_FULL && add == 0.0f, "full HP: nothing to heal");
        z.hp = 205.0f;  // above max (another mod): no heal
        add = RgStep(&d, &z, &st, &lost);
        CHECK(st == RGS_FULL && add == 0.0f, "above max: full");
        z.hp = 199.999f;
        add = RgStep(&d, &z, &st, &lost);
        CHECK(st == RGS_WAIT, "a drop from 205 to 200 is a loss: waiting");
    }
    {   // a big dt (a hitch) is clamped
        RgState d;
        RgIn z = In(10.0f, 200.0f, 3, 60);
        RgReset(&d);
        RgStep(&d, &z, &st, &lost);
        z.dt = 5.0f;
        add = RgStep(&d, &z, &st, &lost);
        CHECK(fabs(add - RgPerSec(3, 200.0f) * RG_DT_MAX) < 1e-6f, "a 5 s tick heals at most 0.1 s worth (%.4f)", add);
        z.hp += add;
        RgNoteHp(&d, z.hp);
        z.dt = -1.0f;
        add = RgStep(&d, &z, &st, &lost);
        CHECK(add == 0.0f && lost == 0.0f, "a negative dt heals nothing");
    }
}

static void TestWho(void)
{
    CHECK(RgWho(1, 1, 0, 0, 0, 0, 0) == RGW_HENRY, "no PE: Refined heals Henry");
    CHECK(RgWho(1, 0, 0, 0, 0, 0, 0) == RGW_OFF, "no PE, Off: nobody");
    CHECK(RgWho(0, 1, 0, 0, 0, 0, 0) == RGW_NA, "not installed: nobody");
    CHECK(RgWho(1, 2, 1, 1, 0, 1, 0) == RGW_HENRY, "PE Off (Henry): Refined heals Henry");
    CHECK(RgWho(1, 2, 1, 1, 0, 1, 1) == RGW_EILEEN, "PE On, its regen off: Refined heals Eileen");
    CHECK(RgWho(1, 0, 1, 1, 1, 1, 1) == RGW_PE && RgWho(0, 0, 1, 1, 1, 1, 1) == RGW_PE && RgWho(0, 2, 1, 1, 1, 1, 1) == RGW_PE, "PE's regen in charge, Off or not installed: PE alone");
    CHECK(RgWho(1, 1, 1, 1, 1, 1, 1) == RGW_TOPUP && RgWho(1, 3, 1, 1, 1, 1, 1) == RGW_TOPUP, "v3.102.0 PEC: PE's regen in charge and a chosen speed: on top of hers");
    CHECK(RgWho(1, 2, 1, 0, 0, 1, 1) == RGW_LEGACY && RgWho(1, 2, 1, 0, 0, 0, 0) == RGW_LEGACY, "PE without SH4PE_RegenActive: v3.46 (PE heals)");
    CHECK(RgWho(1, 2, 1, 1, 0, 0, 0) == RGW_HENRY, "PE with RegenActive but no SH4PE_Enabled: taken as Henry");
    CHECK(RgRowMode(0, 0, 0) == RGR_OWN && RgRowMode(1, 1, 0) == RGR_OWN && RgRowMode(1, 1, 1) == RGR_PE && RgRowMode(1, 0, 0) == RGR_LEGACY &&
          RgRowMode(1, 0, 1) == RGR_LEGACY, "the row's mode in each state");
    CHECK(!RgStealViaGame(0, 0, 0) && !RgStealViaGame(1, 1, 0) && RgStealViaGame(1, 1, 1) && RgStealViaGame(1, 0, 0),
          "Life Steal: directly unless PE's guard acts (its regen in charge, or an older PE)");
}

static void TestRun(void)
{
    RgRun r;
    memset(&r, 0, sizeof r);
    CHECK(RgRunStep(&r, RGS_WAIT, 0.0f, 50.0f, 1.0) == 0 && !r.on, "no run: nothing");
    CHECK(RgRunStep(&r, RGS_HEAL, 0.5f, 50.0f, 2.0) == 1 && r.on && r.from == 50.0f && r.gained == 0.5f, "the first heal starts a run");
    CHECK(RgRunStep(&r, RGS_HEAL, 0.5f, 50.5f, 3.0) == 0 && r.gained == 1.0f, "more heals add up");
    CHECK(RgRunStep(&r, RGS_PAUSED, 0.0f, 51.0f, 3.0) == 0 && r.on, "a pause only suspends it");
    CHECK(RgRunStep(&r, RGS_HEAL, 0.5f, 51.0f, 4.0) == 0 && r.gained == 1.5f && r.at == 4.0, "and it goes on");
    CHECK(RgRunStep(&r, RGS_RESET, 0.0f, 51.5f, 4.0) == 0 && r.on, "a door or load only suspends it too");
    CHECK(RgRunStep(&r, RGS_HEAL, 0.0f, 51.5f, 4.5) == 0 && r.on, "healing goes on after the door");
    CHECK(RgRunStep(&r, RGS_FULL, 0.0f, 200.0f, 5.0) == 2 && !r.on && r.why == RGS_FULL, "full ends it");
    CHECK(RgRunStep(&r, RGS_FULL, 0.0f, 200.0f, 6.0) == 0, "only once");
    CHECK(kRgStateName[RGS_RESET] && kRgWhoName[RGW_LEGACY] && !strcmp(kRgLevelName[2], "x1.25"), "names");
}

// ---- v3.102.0 PEC: beside Playable Eileen: a small model of her RegenGameFrame (SH4EileenWeapons.cpp: delta, gain, credit, wait), run behind our tick
// in every pass as the game does (0x4EF982 ours, 0x4EF987 hers), and what a heal through her wrapper (RegenHealAmt) notes
typedef struct { double clock, hurtAt; float last, credit, gain; int undone; } Hers;
typedef struct { float rate, delay; int block, r302, aura, direct; } HersCfg;  // direct: our heal past her wrapper (only to show why it is not done)
static void HersFrame(Hers *h, const HersCfg *c, float *hpp, float mx, float dt)
{
    const float gain = h->gain, delta = *hpp - h->last, perSec = mx * c->rate / 6000.0f;
    int waiting;
    float hp = *hpp;
    h->gain = 0;
    h->clock += dt;
    waiting = h->clock - h->hurtAt < (double)c->delay;
    if (delta < -0.01f) h->hurtAt = h->clock, waiting = 1, h->credit = 0;
    else if (delta > gain + 0.0005f && c->block && hp > 0) {
        const float other = delta - gain;
        if (other <= 0.02f * mx) {
            if (waiting || c->aura) hp = h->last + gain, *hpp = hp, ++h->undone;
            else h->credit = h->credit + other > perSec * 3 ? perSec * 3 : h->credit + other;
        }
    }
    if (perSec > 0 && !waiting && !c->aura && hp > 0 && !c->r302 && hp < mx) {
        float add = perSec * dt;
        const float use = h->credit < add ? h->credit : add;
        h->credit -= use, add -= use;
        if (add > 0) hp = hp + add < mx ? hp + add : mx, *hpp = hp;
    }
    h->last = hp;
}
// both side by side for `secs`; returns the health gained
static float Both(RgState *s, Hers *h, const HersCfg *c, float *hp, float mx, int level, float ourDelay, int rate, double secs)
{
    const float from = *hp;
    int i, st;
    float lost;
    for (i = 0; i < (int)(secs * rate + 0.5); ++i) {
        RgIn in = In(*hp, mx, level, rate);
        float add;
        in.delay = ourDelay, in.topUp = 1, in.aura = c->aura;
        add = RgStep(s, &in, &st, &lost);
        if (add > 0) {
            const float b = *hp;
            *hp = *hp + add > mx ? mx : *hp + add;
            if (!c->direct) h->gain += *hp - b;  // RgNoteGameHeal
            RgNoteHp(s, *hp);
        }
        HersFrame(h, c, hp, mx, in.dt);
    }
    return *hp - from;
}
static void BothStart(RgState *s, Hers *h, const HersCfg *c, float *hp, float mx, int rate, int hurt)
{
    int st;
    float lost;
    RgIn in = In(*hp, mx, 0, rate);
    memset(h, 0, sizeof *h);
    h->hurtAt = -1e9, h->last = *hp;
    RgReset(s);
    RgStep(s, &in, &st, &lost);
    if (hurt) *hp -= 10;  // a hit in the next pass
    (void)c;
}
static int Near(float a, float b, float tol) { return fabs(a - b) <= tol; }
static void TestTopUp(void)
{
    static const int kFps[] = { 30, 60, 120, 180 };
    static const float kHers[] = { 5, 15, 40 };  // her default, her cap, an old version's
    int f, b, l, r, k;
    for (f = 0; f < 4; ++f) for (b = 0; b < 2; ++b) for (l = 0; l <= 3; ++l) for (r = 0; r < 3; ++r) for (k = 0; k < 2; ++k) {
        const int fps = kFps[f];
        const float mx = k ? 200.0f : 100.0f, own = RgPerSec(l, mx) * 60, hers = mx * kHers[r] / 100, most = own > hers ? own : hers;
        HersCfg c = { 0 };
        RgState s;
        Hers h;
        float hp = mx * 0.2f, g;
        c.rate = kHers[r], c.delay = 60, c.block = b;
        // free: a minute gives the larger of the two, never the sum
        BothStart(&s, &h, &c, &hp, mx, fps, 0);
        g = Both(&s, &h, &c, &hp, mx, l, 30, fps, 60);
        CHECK(Near(g, most, most * 0.01f) && !h.undone, "free, %d fps, block %d, level %d, hers %.0f %%, max %.0f: %.3f, not %.3f", fps, b, l, kHers[r], mx, g, most);
        // after a hit: nothing for our 30 s, then the chosen speed until her 60 s are over, then the larger of the two
        hp = mx * 0.3f + 10;
        BothStart(&s, &h, &c, &hp, mx, fps, 1);
        g = Both(&s, &h, &c, &hp, mx, l, 30, fps, 29.9);
        CHECK(g == 0, "our wait: +%.4f", g);
        g = Both(&s, &h, &c, &hp, mx, l, 30, fps, 0.2);
        g = Both(&s, &h, &c, &hp, mx, l, 30, fps, 29.7);
        CHECK(Near(g, own * 29.7f / 60, own * 0.01f) && !h.undone, "between the waits, %d fps, block %d, level %d: +%.3f, not %.3f (put back %d)", fps, b, l, g, own * 29.7f / 60, h.undone);
        g = Both(&s, &h, &c, &hp, mx, l, 30, fps, 0.4);
        g = Both(&s, &h, &c, &hp, mx, l, 30, fps, 30);
        CHECK(Near(g, most / 2, most * 0.01f) && !h.undone, "after both, %d fps, block %d, level %d, hers %.0f %%: +%.3f, not %.3f", fps, b, l, kHers[r], g, most / 2);
    }
    {   // hers silent (Regen=0's rate, Room 302's second half): the chosen speed; a ghost's aura: nobody; full: stays full; ours the longer wait: hers alone till then
        HersCfg c = { 0 };
        RgState s;
        Hers h;
        float hp = 20, g;
        c.rate = 5, c.delay = 60, c.block = 1, c.r302 = 1;
        BothStart(&s, &h, &c, &hp, 100, 60, 0);
        g = Both(&s, &h, &c, &hp, 100, 1, 30, 60, 60);
        CHECK(Near(g, 15, 0.1f), "hers silent: %.3f", g);
        c.r302 = 0, c.aura = 1, hp = 20;
        BothStart(&s, &h, &c, &hp, 100, 60, 0);
        CHECK(Both(&s, &h, &c, &hp, 100, 3, 30, 60, 60) == 0, "an aura: nobody heals");
        c.aura = 0, hp = 99;
        BothStart(&s, &h, &c, &hp, 100, 60, 0);
        Both(&s, &h, &c, &hp, 100, 3, 30, 60, 60);
        CHECK(hp == 100, "full: %.4f", hp);
        c.delay = 30, hp = 40;
        BothStart(&s, &h, &c, &hp, 100, 60, 1);
        Both(&s, &h, &c, &hp, 100, 1, 60, 60, 30.5);
        g = Both(&s, &h, &c, &hp, 100, 1, 60, 60, 29);
        CHECK(Near(g, 5 * 29.0f / 60, 0.05f), "our wait the longer one: hers alone, %.3f", g);
        // a drink in between is nobody's regeneration: it stays whole and takes nothing away
        c.delay = 60, hp = 20;
        BothStart(&s, &h, &c, &hp, 100, 60, 0);
        g = Both(&s, &h, &c, &hp, 100, 1, 30, 60, 30);
        hp += 25, h.gain += 25;
        g += Both(&s, &h, &c, &hp, 100, 1, 30, 60, 30);
        CHECK(Near(g, 15, 0.1f) && Near(hp, 60, 0.1f), "a drink: %.3f, %.3f", g, hp);
        // why the way of the game's heal: past it her guard puts the rise back inside her wait
        c.direct = 1, hp = 60;
        BothStart(&s, &h, &c, &hp, 100, 60, 1);
        g = Both(&s, &h, &c, &hp, 100, 1, 30, 60, 58);
        CHECK(g < 0.01f && h.undone > 1000, "a direct rise is put back: %.3f, %d", g, h.undone);
    }
    CHECK(RgTopUp(1, 0, 100, 1) == 1 && RgTopUp(1, -5, 100, 1) == 1 && RgTopUp(1, 50, 100, 1) == 1 && RgTopUp(0.5f, 0.2f, 100, 1) == 0.3f && RgTopUp(0.1f, 0.2f, 100, 1) == 0,
          "the difference, never below 0");
}

// ---- v3.117.0 REGEN: Eileen's Regen: the values, who heals, and the health it gives against her own rule (HersFrame) in the same course
static RhVal Rh(const char *a, const char *b, const char *c, const char *x, const char *y, const char *z, int bad)
{
    const char *own[3], *hers[3];
    RhVal v;
    int r;
    own[0] = a, own[1] = b, own[2] = c, hers[0] = x, hers[1] = y, hers[2] = z;
    r = RhResolve(own, hers, &v);
    CHECK(r == bad, "%s %s %s: not understood %d, not %d", a ? a : "-", b ? b : "-", c ? c : "-", r, bad);
    return v;
}
#define RHV(v, o, r, d, w) CHECK((v).on == (o) && (v).rate == (r) && (v).delay == (d) && (v).own == (w), "on %d rate %g delay %g own %d", (v).on, (v).rate, (v).delay, (v).own)
static void TestSlowValues(void)
{
    RhVal v;
    v = Rh("Auto", "Auto", "Auto", NULL, NULL, NULL, 0); RHV(v, 1, 5, 60, 0);        // nothing anywhere: 1 / 5 / 60
    v = Rh(NULL, NULL, NULL, NULL, NULL, NULL, 0); RHV(v, 1, 5, 60, 0);
    v = Rh("auto", "AUTO", "Auto", "1", "7.5", "45", 0); RHV(v, 1, 7.5f, 45, 0);     // hers
    v = Rh("Auto", "Auto", "Auto", "0", "7,5", "45", 0); RHV(v, 0, 7.5f, 45, 0);     // (a decimal comma, as she reads it)
    v = Rh("Auto", "Auto", "Auto", "1", "50", "10", 0); RHV(v, 1, 15, 30, 0);        // her limits
    v = Rh("Auto", "Auto", "Auto", "1", "-3", "900", 0); RHV(v, 1, 0, 120, 0); CHECK(!RhShows(&v) && RhPerSec(&v, 100) == 0, "a rate of 0 is Off");
    v = Rh("Auto", "Auto", "Auto", "", "x", "", 0); RHV(v, 0, 0, 30, 0);             // (atof of no number, as hers)
    v = Rh("Off", "10", "90", "1", "5", "60", 0); RHV(v, 0, 10, 90, 7);              // ours
    v = Rh("On", "Auto", "Auto", "0", "8", "70", 0); RHV(v, 1, 8, 70, RHK_ON);       // each for itself
    v = Rh("Auto", "2,5", "Auto", "0", "8", "70", 0); RHV(v, 0, 2.5f, 70, RHK_RATE);
    v = Rh("0", "99", "5", "1", "8", "70", 0); RHV(v, 0, 15, 30, 7);
    v = Rh("1", "0", "500", "0", "8", "70", 0); RHV(v, 1, 0, 120, 7);
    v = Rh("maybe", "fast", "", "0", "8", "70", 7); RHV(v, 0, 8, 70, 0);             // not understood: hers, and it is said
    v = Rh("On", "5 x", "nan", "0", "8", "70", RHK_RATE | RHK_DELAY); RHV(v, 1, 8, 70, RHK_ON);
    // the row
    v = Rh("Auto", "Auto", "Auto", "1", "7", "45", 0); RhTurn(&v, 0); RHV(v, 0, 7, 45, 7); CHECK(!RhShows(&v), "Off"); RhTurn(&v, 1); RHV(v, 1, 7, 45, 7); CHECK(RhShows(&v), "On");
    v = Rh("Auto", "Auto", "Auto", "1", "0", "45", 0); CHECK(!RhShows(&v), "shows Off"); RhTurn(&v, 1); RHV(v, 1, 5, 45, 7);
    CHECK(fabs(RhPerSec(&v, 200) - 200 * 0.05f / 60) < 1e-6f && RhPerSec(&v, 0) == 0 && RhPerSec(&v, -1) == 0, "HP a second");
}
static void TestSlowWho(void)
{
    RhVal on = { 1, 5, 60, 0 }, off = { 0, 5, 60, 0 }, none = { 1, 0, 60, 0 };
    int m;
    CHECK(RhWho(1, 0, 1, 1, 0, 1, 1, 1, &on) == 1, "all of it: ours");
    // each condition alone turns it off
    CHECK(!RhWho(0, 0, 1, 1, 0, 1, 1, 1, &on), "not installed");
    for (m = 1; m < RG_LEVELS; ++m) CHECK(!RhWho(1, m, 1, 1, 0, 1, 1, 1, &on), "Regeneration %s", kRgLevelName[m]);
    CHECK(!RhWho(1, 0, 0, 1, 0, 1, 1, 1, &on), "no Playable Eileen");
    CHECK(!RhWho(1, 0, 1, 0, 0, 1, 1, 1, &on), "no SH4PE_RegenActive");
    CHECK(!RhWho(1, 0, 1, 1, 1, 1, 1, 1, &on), "her own healing is in charge");
    CHECK(!RhWho(1, 0, 1, 1, 0, 0, 1, 1, &on), "no SH4PE_Enabled");
    CHECK(!RhWho(1, 0, 1, 1, 0, 1, 0, 1, &on), "Henry is played");
    CHECK(!RhWho(1, 0, 1, 1, 0, 1, 1, 0, &on), "her table has a row 502, or is not read");
    CHECK(!RhWho(1, 0, 1, 1, 0, 1, 1, 1, &off) && !RhWho(1, 0, 1, 1, 0, 1, 1, 1, &none), "Off, a rate of 0");
}
static void TestSlowRun(void)  // ours alone and hers alone (the model above) through one course: hits, an item, an aura, Room 302, a pause, full, the end
{
    static const int kFps[] = { 30, 60, 120, 180 };
    static const float kRate[] = { 5, 0.5f, 15 }, kDelay[] = { 60, 30, 120 };
    int f, r, d, k;
    for (f = 0; f < 4; ++f) for (r = 0; r < 3; ++r) for (d = 0; d < 3; ++d) for (k = 0; k < 2; ++k) {
        const int fps = kFps[f];
        const float mx = k ? 250.0f : 100.0f, dt = RgDt(fps);
        const RhVal v = { 1, kRate[r], kDelay[d], 0 };
        HersCfg c = { 0 };
        RgState s;
        Hers h;
        RgIn in = In(mx * 0.5f, mx, 0, fps);
        float a = mx * 0.5f, b = a, lost, worst = 0, healed = 0;
        int i, st = 0, seen = 0;
        c.rate = v.rate, c.delay = v.delay;
        memset(&h, 0, sizeof h), h.hurtAt = -1e9, h.last = b;
        RgReset(&s), RgStep(&s, &in, &st, &lost);
        in.perSec = RhPerSec(&v, mx), in.delay = v.delay;
        for (i = 0; i < 600 * fps; ++i) {
            const int t = i / fps, edge = i % fps == 0;
            float add;
            if (edge && (t == 20 || t == 50 || t == 330)) a -= 0.1f * mx, b -= 0.1f * mx;  // hits
            if (edge && t == 35) a += 0.02f * mx, b += 0.02f * mx;                         // a drink inside the wait: hers waits on too
            in.r302 = t >= 200 && t < 215 ? 2 : 0, c.r302 = in.r302 != 0;                  // Room 302: neither
            in.paused = t >= 250 && t < 260;                                               // the pause: neither, and no clock runs
            in.hp = a;
            add = RgStep(&s, &in, &st, &lost);
            a = a + add > mx ? mx : a + add, healed += add, RgNoteHp(&s, a);
            seen |= 1 << st;
            CHECK(!in.r302 || (st != RGS_HEAL && add == 0), "healed in Room 302");
            if (!in.paused) HersFrame(&h, &c, &b, mx, dt);
            if (fabs(a - b) > worst) worst = (float)fabs(a - b);
        }
        CHECK(worst < 0.002f * mx && healed > 0, "%d fps, %g %%, %g s, max %g: %.4f apart at the worst (healed %.3f)", fps, v.rate, v.delay, mx, worst, healed);
        CHECK(seen & 1 << RGS_HEAL && seen & 1 << RGS_WAIT && seen & 1 << RGS_PAUSED && (v.delay > 60 || seen & 1 << RGS_NO302), "the course: %x", seen);
    }
    {   // the number itself: 5 % of max in the minute after the wait, nothing within it
        const RhVal v = { 1, 5, 60, 0 };
        RgIn in = In(150, 200, 0, 60);
        RgState s;
        int i, st;
        float hp = 150, lost, at60 = 0;
        RgReset(&s), RgStep(&s, &in, &st, &lost);
        in.perSec = RhPerSec(&v, 200), in.delay = v.delay, hp -= 50;
        for (i = 0; i < 120 * 60; ++i) { in.hp = hp; hp += RgStep(&s, &in, &st, &lost); RgNoteHp(&s, hp); if (i == 59 * 60) at60 = hp; }
        CHECK(at60 == 100 && Near(hp, 110, 0.05f), "after a hit: %.3f at 59 s, %.3f at 120 s", at60, hp);
        in.aura = 1; in.hp = hp; CHECK(RgStep(&s, &in, &st, &lost) == 0 && st == RGS_AURA, "in a ghost's aura"); in.aura = 0;
        in.busy = 1; in.hp = hp; CHECK(RgStep(&s, &in, &st, &lost) == 0 && st == RGS_BUSY, "busy"); in.busy = 0;
        in.r302 = 2; in.hp = hp; CHECK(RgStep(&s, &in, &st, &lost) == 0 && st == RGS_NO302, "Room 302"); in.r302 = 0;
        in.room = 0x00030002u; in.hp = hp; CHECK(RgStep(&s, &in, &st, &lost) == 0 && st == RGS_RESET, "a door");
        in.hp = hp; CHECK(RgStep(&s, &in, &st, &lost) > 0 && st == RGS_HEAL, "and on");
    }
}

int main(void)
{
    TestParse();
    TestSeed();
    TestRates();
    TestDelay();
    TestGates();
    TestWho();
    TestTopUp();  // v3.102.0 PEC
    TestSlowValues();  // v3.117.0 REGEN
    TestSlowWho();
    TestSlowRun();
    TestRun();
    printf("regen_sim_test: %d checks, %d failed\n", g_n, g_fail);
    return g_fail ? 1 : 0;
}
