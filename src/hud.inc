// ================================================================ v3.86 U4: the HUD host
// SH4 Refined's own health plus, charge ring, regen effect and (for Playable Eileen, "PE") the player's curse ring in play:
// who draws what, when, and what happens when something of ours fails. The rules are pure: hud_sim.h (the table is there). The
// plus is hudplus_sim.h, its look and device part hudstyle_sim.h / hudstyle.inc, the settings hudset.inc.
//
// A frame, all on the game thread:
//   HudFrame       items.inc SparkleFrame at 0x4EFBFD, after the scene filter and HbFrame: put back what a fault left, look at the
//                  table, step the plus, draw it, say in SH4R_Hud what is ours in THIS frame
//   HudStockCall   the game's HUD call 0x4F4A20 (belt, cursor, gauge), called from hkHudSparkle. After a frame in which our plus was
//                  in charge the gauge's visible word [0x108DAC4] is 0 for the length of the call and put back in __finally:
//                  the stock gauge and PE's plus both ask it first. In every other frame nothing is touched
//   HudFrameEnd    sh4windowmod.c FrameEndC, every frame from the title on: which pictures are wanted; one finished one is uploaded
// v3.87 M2B: under the floating menu (menu_fwd.h) the game has closed its HUD byte. In the living picture (window B: phase 0 and MfLive)
// the plus is drawn on, so its rows are seen changing; the world stands, so no time passes in it (HudStandStill). On the menu's HUD page it
// is shown as a sample also where the game hides its gauge. Over the menu's frozen photo it is not drawn (the page has its own sample).
// So a style that is still being made, a failed upload or draw, a lost device or a fault all lead to the stock gauge (or PE's) in the
// same frame. A fault turns our HUD off for the session. NO exe byte is patched here.
//
// For Playable Eileen: SH4R_Hud (winmm.dll, ordinal 202). In her HUD hook, which runs after HudFrame in the same frame: leave out a
// piece while `ready` is 1 and its bit is in `owns`. A bit is only there in a frame in which we really are in charge of it. When
// `frame` has stood still for 30 of her HUD frames, SH4 Refined is not drawing: draw everything. Her side is SH4PE_HudYield, with the
// bits she can leave out in `knows`; without it she is an older build and keeps her ring, belt colours and icon.
#include "hud_sim.h"

typedef struct { DWORD magic /* 'RHUD' */, version /* 1 */, size; volatile LONG ready /* 0 until our ini is read */;
                 volatile LONG owns, drawn; volatile LONG style, colour; volatile DWORD frame;
                 volatile DWORD can; } SH4R_HudExport;  // bits: HUDB_*
// v3.98.0 HUD: version 2 has `can` (+0x24, valid when ready is 1): the pieces this build draws as she does. She may give bits 2 and 4 only when version
// >= 2 and the bit is in `can`: version 1 (v3.86 .. v3.97) says owns 2 / 4 as well when they are given, but draws them differently. v1.45.0
// asks version >= 1 and size >= 0x24: nothing changes for it.
SH4R_HudExport SH4R_Hud = { 'RHUD', 2, sizeof(SH4R_HudExport), 0, 0, 0, 0, 0, 0, 0 };
typedef char HudNewIs3[HUDP_NEW == 3 && HUDB_BELT == 4 && HUDB_ICON == 8 ? 1 : -1];  // hudbelt.inc HbltSelHers, HbltCan
typedef char HudExportAt24[offsetof(SH4R_HudExport, can) == 0x24 && sizeof(SH4R_HudExport) == 0x28 ? 1 : -1];
typedef struct { DWORD magic /* 'PEHY' */, version /* 1 */, size; DWORD knows; volatile LONG yields; } SH4PE_HudYieldExport;

#define HUD_VISIBLE (*(volatile LONG *)0x108DAC4)
#define HUD_ON (*(volatile BYTE *)0x1079C30)
#define HUD_STORY (*(volatile BYTE *)0x13D815C)
static int g_hudIn, g_hudOff;               // the HUD call is hooked; a fault: off for the session
static int g_hudSilent;                     // this frame's plus was ours: HudStockCall hides the stock one
static volatile LONG g_hudHeld, g_hudKept;  // the word is 0 because of us, and its own value
static HplState g_hudSt;
static HbMeter g_hudM;                      // the player's curse ring (PE On): as hudbars.inc's rings
static HbHide g_hudHide;
static int g_hudRingHenry;                  // v4.5.0 RING: HudRingWho's
static int g_hudRingPlay;                   // v3.98.0 HUD: play had the HUD on in the last frame without our menu
static float g_hudRingT;                    // v3.98.0 HUD: the ring's heartbeat where the plus is not drawn
static HstVtx g_hudV[HST_VTX_HUD];
static HstBatch g_hudB;
static float g_hudHold;                     // HudFade's: the fade a held charge keeps
static int g_hudShut = 1, g_hudVision;      // the gates were closed since the last drawn frame; the look of the last frame of play
static int g_hudWas = -1;                   // the last ownership logged
static volatile LONG g_hudQOwn, g_hudQHeld, g_hudQLost;
static DWORD g_hudFaultCode;
static void *g_hudFaultAt;

// ---------------------------------------------------------------- who
static const SH4PE_HudYieldExport *g_hudYield;
static int g_hudPeThere;  // dsound.dll is Playable Eileen (SH4PE_Patches)
static int g_hudPeTried;
static int HudPe(void)    // HUDP_* now. PE may load after this dll and can be switched On and Off in play: asked every time
{
    static DWORD s_next;
    if ((!g_hudYield || !g_hudPeThere) && (!g_hudPeTried || (LONG)(GetTickCount() - s_next) >= 0)) {  // once a second at most
        HMODULE ds = GetModuleHandleA("dsound.dll");
        const SH4PE_HudYieldExport *y = ds ? (const SH4PE_HudYieldExport *)(void *)GetProcAddress(ds, "SH4PE_HudYield") : NULL;
        if (y && y->magic == 'PEHY' && y->version >= 1 && y->size >= sizeof *y) g_hudYield = y;
        g_hudPeThere = ds && GetProcAddress(ds, "SH4PE_Patches") != NULL;
        g_hudPeTried = 1;
        s_next = GetTickCount() + 1000;
    }
    return HudPeKind(TpPeOn(), g_hudPeThere, g_hudYield != NULL);
}
static int HudWorks(void) { return g_hudIn && !g_hudOff && g_hstEnable && !g_hstOff; }
static int HbltIconOk(void);  // v3.98.0 HUD: hudbelt.inc: the icon as its row asks for it can be drawn
static void HbltHandReady(void *dev);
static unsigned HbltCan(void);  // HUDB_BELT / HUDB_ICON: the hooks of that piece are in, all of them
static unsigned HudOwnNow(int pe)
{
    const unsigned own = HudOwnBits(pe, g_hudYield ? g_hudYield->knows : 0, HudRowGet(HUDR_STYLE), HudWorks());
    return HudOwnCan(own, pe, SH4R_Hud.can, pe != HUDP_NEW || HbltIconOk());  // v3.98.0 HUD
}
static int HudOwns(int bit) { return (HudOwnNow(HudPe()) & (unsigned)bit) != 0; }  // hudbelt.inc (belt, icon), hudbars.inc (the ring)
static int HudPlusPlace(float *x, float *y, float *scale)  // perfhud.inc: 1 = the plus is ours, and where (as her X, Y, Scale)
{
    const HudHidden *h = HudHiddenNow();
    if (!HudOwns(HUDB_PLUS)) return 0;
    *x = h->x, *y = h->y, *scale = HudSizeMul(HudRowGet(HUDR_SIZE));
    return 1;
}
static float HudClock(LARGE_INTEGER *last)  // seconds since this clock's last call
{
    static LARGE_INTEGER f;
    LARGE_INTEGER n;
    float dt = 0.0f;
    if (!f.QuadPart && (!QueryPerformanceFrequency(&f) || !f.QuadPart)) f.QuadPart = 1;
    QueryPerformanceCounter(&n);
    if (last->QuadPart) dt = (float)((double)(n.QuadPart - last->QuadPart) / (double)f.QuadPart);
    *last = n;
    return dt;
}
static void HudPick(HstPick *p)
{
    p->style = HudRowGet(HUDR_STYLE);
    p->colMain = HudRowGet(HUDR_COLOUR), p->colLine = HudRowGet(HUDR_LINE), p->colRing = HudRowGet(HUDR_RING);
    p->opacity = HudOpacMul(HudRowGet(HUDR_OPAC)), p->bright = HudHiddenNow()->bright;
}

// ---------------------------------------------------------------- the frame
static int HudCurseGet(HudCurseNow *o)  // v3.98.0 HUD: her export now; 0 = there is none
{
    const HudHidden *h = HudHiddenNow();
    HudCurseSrc s;
    HbPeFind();
    if (!g_hbPe) return 0;
    memset(&s, 0, sizeof s);
    s.version = g_hbPe->version, s.meter = g_hbPe->meter, s.latched = g_hbPe->latched;
    if (s.version >= 2) s.mode = g_hbPe->ringMode, s.x = g_hbPe->ringX, s.y = g_hbPe->ringY, s.r = g_hbPe->ringR;
    if (s.version >= 3) s.vanilla = g_hbPe->vanilla, s.line = g_hbPe->line;
    else HbPeIni();                                // her marks then (FitsFrom, CursedIdleFrom)
    if (s.version >= 4) s.ready = g_hbPe->floatReady;
    HudCurseRead(o, &s, g_hbPeTh, (int)g_hb[HB_K_CURSE], h->curseX, h->curseY, h->curseSize);
    return 1;
}
static int HudRingAt(float *x, float *y, float *size)  // v3.98.0 HUD: hudbars.inc: companion Eileen's small ring stands beside this one
{
    const HudHidden *h = HudHiddenNow();
    HudCurseNow c;
    *x = h->curseX, *y = h->curseY, *size = h->curseSize;
    if (!HudCurseGet(&c)) return 0;
    *x = c.x, *y = c.y, *size = c.size;
    return c.mode != 0;
}
// the player's own curse (only PE has one). v3.98.0 HUD: what her CrFrame draws, by her rules and at her place; the ring has a clock of its own, as hers
static void HudCurse(HplIn *in, float fade, int stand, int live)
{
    static LARGE_INTEGER s_clock;
    const float real = HudClock(&s_clock), dt = stand ? 0.0f : real;
    const int gap = !stand && real > 0.25f, hideOn = CFG[9] != 0;  // gap: the HUD was away for a while (a pause, an event, a load)
    HudCurseNow c;
    float v, k;
    int stage, present, begin;
    if (!HudCurseGet(&c) || !c.mode) {
        memset(&g_hudM, 0, sizeof g_hudM), memset(&g_hudHide, 0, sizeof g_hudHide);
        return;
    }
    v = c.v;
    stage = HbCurseStage(v, c.th);
    present = HudCurseShows(&c);
    begin = HudRingBegin(&g_hudRingHenry, gap, hideOn);
    if (begin == HUDG_ANEW) memset(&g_hudM, 0, sizeof g_hudM), memset(&g_hudHide, 0, sizeof g_hudHide);  // v4.5.0 RING
    HbMeterStep(&g_hudM, v, stage, present, dt);
    if (live) g_hudM.alpha = present ? 1.0f : 0.0f;  // v3.87 M2B: no time passes: Curse Meter shows at once (as hudbars.inc)
    if (begin == HUDG_SLEEP) HbHideSleep(&g_hudHide);
    k = HbHideStep(&g_hudHide, hideOn, g_hudM.woke, present && stage == 3, fade, dt);
    g_hudRingT = fmodf(g_hudRingT + (dt < 0.1f ? dt : 0.1f), 1000.0f);
    if (!(g_hudM.alpha > 0.004f) || !(k > 0.002f)) return;
    in->curseOn = 1, in->curse = v, in->curseStage = stage;
    memcpy(in->curseTh, c.th, sizeof in->curseTh);
    in->curseLine = c.line, in->curseRest = 1.0f - c.ready;
    in->hid.curseX = c.x, in->hid.curseY = c.y, in->hid.curseSize = c.size;
    in->curseA = HbMeterStrengthRest(&g_hudM, HB_REST2_A) * k, in->curseLabelA = HbLabelAlpha(&g_hudM) * k;
    in->cursePulse = g_hudM.pulse, in->cursePulseUp = g_hudM.pulseUp;
    in->curseTag = "PLAYER", in->curseName = kHbStageTag[stage];
}
static int HudPeRegen(int pe)  // 1 = Playable Eileen says a regeneration runs (else it is seen in the health itself)
{
    int there, hasA, act, hasE, en;
    if (pe != HUDP_OLD && pe != HUDP_NEW) return 0;
    RgPeState(&there, &hasA, &act, &hasE, &en);
    return hasA && act;
}
static void HudSay(int pe, unsigned own, int result)  // one line a change of ownership
{
    const int hers = (pe == HUDP_OLD || pe == HUDP_NEW) && PrwOwnPlus(), key = pe | (int)own << 4 | result << 8 | hers << 16;  // v3.115.0 X2: her v1.58.0 draws no plus: the game's own gauge then
    char plus[128];
    if (result == HUDW_CLOSED || key == g_hudWas) return;
    g_hudWas = key;
    if (!LogQuota(&g_hudQOwn, 60)) return;
    if (result == HUDW_OURS) strcpy_s(plus, sizeof plus, "SH4 Refined's");
    else sprintf_s(plus, sizeof plus, "%s (%s)", hers ? "Playable Eileen's" : "the game's gauge", kHudWhy[result]);
    Log("hud: %s: health %s, player's curse ring %s, belt colours %s, examine icon %s", kHudPeName[pe], plus,
        pe == HUDP_NONE || pe == HUDP_OFF ? "none" : (result == HUDW_OURS || result == HUDW_STOCK) && (own & HUDB_CURSE) ? "SH4 Refined's" : "Playable Eileen's",
        own & HUDB_BELT ? "SH4 Refined's" : "Playable Eileen's", own & HUDB_ICON ? "SH4 Refined's" : "Playable Eileen's");
}
// v3.87 M2B: the world stands (the floating menu is up). Health that a row has just changed is no hit and no heal: it is simply there.
static void HudStandHealth(HplState *s, float hp)
{
    if (!s->started || hp == s->lastHp) return;
    s->lastHp = s->level = s->ghost = hp, s->vel = s->wave = s->flash = s->heal = s->heat = s->ghostHold = 0.0f, s->rises = 0;
}
// ... and what eases in play stands at the strength its row asks for now (hudplus_sim.h HplStep's own targets), so a change shows at once
static void HudStandStill(HplState *s, const HplTick *k)
{
    const float hp = HplSat(k->health);
    int always, real;
    HudStandHealth(s, hp);
    if (!s->started) return;                       // (HplStep's first step starts at rest)
    always = k->regenMode == HPL_REGEN_ALWAYS, real = k->regenMode != HPL_REGEN_OFF && s->regen && hp < 0.999f;
    s->ringVis = k->chargeMode != HPL_CHARGE_OFF && (k->chargeMode == HPL_CHARGE_ALWAYS || k->charge > 0.0f || s->charge > 0.001f) ? 1.0f : 0.0f;
    s->ambient = always ? 1.0f : 0.0f, s->regenAny = always || real ? 1.0f : 0.0f;
    s->regenVis = (k->style == HSS_FLAT && (always || real)) || (k->style == HSS_GRUNGE && real) ? 1.0f : 0.0f;
}
// v3.102.0 PLAYAS: the health the plus shows: Henry's, or a played being's (his body is hidden and unhurt then)
static int HudHp(const BYTE *pl, float *hp)
{
    const float being = PaHealth();
    const int ok = HudHealth(*(const float *)(pl + 0x08), *(const float *)(pl + 0x2C), hp);
    if (ok && being >= 0.0f) *hp = being < 100.0f ? being * 0.01f : 1.0f;
    return ok;
}
// v4.7.0 HDBAR: the game's own bar, drawn by us in its place: HUD Style Stock with Health Bar HD. Not while Playable Eileen draws a plus of her own
// (she hides the gauge herself) and not for a played being (it has no gauge). Everything it shows is the game's own: the gauge's value, the piece
// that changes, its pulse, its shake and its fade
static StbFeel g_stb;
static int StbOurs(int pe)
{
    return HudRowGet(HUDR_STYLE) == HSS_STOCK && HudRowGet(HUDR_BAR) == 0 && HudWorks() && PaHealth() < 0.0f && !((pe == HUDP_OLD || pe == HUDP_NEW) && PrwOwnPlus());
}
static int StbFrame(void *dev, const BYTE *pl, int pe, float dt, float fade, int stand, int sample, int phase, float W, float H)  // 1 = drawn: the game's is hidden
{
    static LONG s_said, s_lost;
    const float max = *(volatile float *)0x108DA90, val = *(volatile float *)0x108DA94, delta = *(volatile float *)0x108DA9C;
    const int state = *(volatile int *)0x108DAA0;
    float hp = 0.0f, fsK = 1.0f;
    HstPick pick;
    HstLook look;
    HplTick tick;
    StbIn in;
    int vision;
    if (!dev || !(W >= 64.0f) || !(H >= 64.0f) || !FxOnBackBuffer(dev) || !HudHp(pl, &hp)) return 0;
    memset(&in, 0, sizeof in);
    if (!stand) {                                  // (under the floating menu no tick runs: the gauge would not follow a row that changes the health)
        if (!(max > 0.0f) || !(val > -1e6f && val < 1e6f)) return 0;
        hp = HplSat(val / max);
        if (state == 1) in.lost = HplSat(delta / max);
        if (state == 2) in.gain = HplSat(delta / max);
    }
    StbFeelTick(&tick, dt, hp, *(const float *)(pl + 0x2C), HudCharge(*(volatile float *)0x108DC64, *(volatile float *)0x108DC68, *(const float *)(pl + 0x21C)), HudPeRegen(pe));
    if (stand) HudStandStill(&g_stb.st, &tick);
    HplStep(&g_stb.st, &tick);
    StbTake(&in, &g_stb, &tick);
    in.hp = hp, in.a = sample ? 1.0f : HplSat(fade / 0.7f);
    if (*(volatile unsigned *)0x108DAC8 & 2) in.beat = StbBeat(hp, max - val < 1.0f, *(volatile int *)0x108DC60);
    StbPlace(&in, W, H, HwS(), HwShift(HwMode(), HwS()), (float)*(volatile int *)0x108DC54, (float)*(volatile int *)0x108DC58, StbSize());
    vision = HstVisionNow(&fsK);
    if (phase == 2) vision = g_hudVision;          // (the item ring: as the plus)
    g_hudVision = vision;
    StbPick(&pick);
    HstLookMake(&look, &pick, vision, fsK);
    HstBegin(&g_hudB, g_hudV, HST_VTX_HUD, W, H);
    StbDraw(&g_hudB, &look, &in);
    if (g_hudB.lost && LogQuota(&s_lost, 2)) LogAnomaly("hud", "%d triangle(s) of the health bar did not fit its buffer", g_hudB.lost);
    if (!HstDraw(dev, &g_hudB, &look)) return 0;
    if (!s_said++) Log("hud: the game's health bar is drawn in HD (%.0fx%.0f; %s, Charge Effect %s)", W, H, HudRowWord(HUDR_SCOL, in.col), HudRowWord(HUDR_SFX, in.fx));
    return 1;
}
static void HudFrameC(void)
{
    static int s_being;  // v3.102.0 PLAYAS
    static LARGE_INTEGER s_clock;
    static int s_logged;
    // v3.87 M2B: live: the menu's living picture is drawn in this frame; stand: no tick of the world runs, over the photo too
    const int phase = *(volatile int *)0xFD5C20, live = phase == 0 && MfLive(), stand = MfStands() || (MfOpen() && MfPhase() == 2);
    const int sample = live && MfFocusPage() == MFP_HUD;
    const float real = HudClock(&s_clock), dt = stand ? 0.0f : real, fade = *(volatile float *)0x653B8C, W = FxW(), H = FxH();
    const BYTE *const pl = (const BYTE *)0x10A0F20;
    const HudHidden *hid = HudHiddenNow();
    const int pe = HudPe();
    void *dev = DEV;
    HudFrameIn f;
    HstPick pick;
    HplTick tick;
    HplIn in;
    HstLook look;
    float hp = 0.0f, ch, fsK = 1.0f;
    int bar = 0, res, vision, drew = 0, on = HUD_ON || live, ring, ringOk = 1, willLive = 0;  // v3.98.0 HUD: + ring, ringOk, willLive
    // the frame the menu's photo is taken in: the byte is closed already and the living picture begins two frames later: no blink
    if (!on && phase == 0 && MfOpen() && MfLiveWhyNot() == 0) on = willLive = 1;
    f.own = HudOwnNow(pe);
    HudRingWho(&g_hudRingHenry, pe);
    f.open = HudGateOpen(on, HUD_STORY, HUD_VISIBLE != 0) || sample;
    f.target = f.cells = f.hpOk = 0;
    if (!MfOpen()) g_hudRingPlay = phase == 0 && HUD_ON;  // v3.98.0 HUD: the ring's own gates; under our menu: when it stood before
    ring = (f.own & HUDB_CURSE) && HudRingOpen(phase, on, *(volatile int *)0x12E3E2C == 1, sample || ((live || willLive) && g_hudRingPlay));
    if ((f.open || ring) && (f.own & (HUDB_PLUS | HUDB_CURSE))) {
        HudPick(&pick);
        if (pick.style <= HSS_STOCK) pick.style = HSS_GLASS;  // v3.114.0 RING: Style Stock has no look of its own for the ring
        f.cells = dev ? HstCells(dev, &pick) : 0;  // (while a new style is made: the one on screen)
        f.hpOk = HudHp(pl, &hp);  // v3.102.0 PLAYAS
        f.target = dev && W >= 64.0f && H >= 64.0f && FxOnBackBuffer(dev);
    }
    res = HudPlan(&f);
    if (stand && !f.open && HudHp(pl, &hp)) HudStandHealth(&g_hudSt, hp);
    if (f.open && (f.own & HUDB_PLUS) && f.hpOk) {  // the plus moves on also while something else is shown
        ch = HudCharge(*(volatile float *)0x108DC64, *(volatile float *)0x108DC68, *(const float *)(pl + 0x21C));
        if (PaHealth() >= 0.0f) ch = 0.0f;  // v3.102.0 PLAYAS: (no charge of Henry's)
        if ((PaHealth() >= 0.0f) != s_being) s_being = !s_being, HudStandHealth(&g_hudSt, hp);  // v3.102.0 PLAYAS: another body: no hit and no heal
        memset(&tick, 0, sizeof tick);
        tick.dt = dt, tick.health = hp, tick.maxHp = PaHealth() >= 0.0f ? 100.0f : *(const float *)(pl + 0x2C), tick.charge = ch;  // v3.102.0 PLAYAS
        tick.regenOn = HudPeRegen(pe), tick.style = pick.style, tick.chargeMode = HudRowGet(HUDR_CHARGE), tick.regenMode = HudRowGet(HUDR_REGEN);
        if (stand) HudStandStill(&g_hudSt, &tick);
        HplStep(&g_hudSt, &tick);
        if (res == HUDW_OURS) {
            // the item ring draws the HUD over the frozen picture of the play before it: that picture's look, so the two agree
            vision = HstVisionNow(&fsK);
            if (phase == 2) vision = g_hudVision;
            g_hudVision = vision;
            HstLookMake(&look, &pick, vision, fsK);
            look.cells = f.cells;
            HplRest(&in, 1.0f, 0.0f);
            HplTake(&in, &g_hudSt);
            in.hid = *hid;
            in.size = HudSizeMul(HudRowGet(HUDR_SIZE));
            in.alpha = HudFade(fade, ch, &g_hudHold);
            if (sample) in.alpha = 1.0f;           // (Hide Gauge had faded it out: its rows would change nothing one can see)
            in.squeeze = HwS(), in.shift = HwShift(HwMode(), HwS());
            in.shakeX = *(volatile int *)0x108DC54, in.shakeY = *(volatile int *)0x108DC58;
            if (ring) HudCurse(&in, fade, stand, live);
            HstBegin(&g_hudB, g_hudV, HST_VTX_HUD, W, H);
            HplDraw(&g_hudB, &look, &in);
            if (g_hudB.lost && LogQuota(&g_hudQLost, 2))
                LogAnomaly("hud", "%d triangle(s) of the HUD did not fit its buffer (style %d, look %d)", g_hudB.lost, look.style, look.vision);
            drew = HstDraw(dev, &g_hudB, &look);  // 1 also for an empty batch: faded out is in charge too
            g_hudShut = 0;
        }
    }
    if (f.open && StbOurs(pe)) bar = StbFrame(dev, pl, pe, dt, fade, stand, sample, phase, W, H);  // v4.7.0 HDBAR
    if (ring && (res == HUDW_CLOSED || res == HUDW_STOCK)) {  // v3.98.0 HUD: the gauge is hidden (story bit, its visible word), her ring is not: the ring
                                                              // alone; v3.114.0 RING: also beside the game's own gauge (Style Stock)
        ringOk = 0;
        if (f.cells && f.target) {
            HstLookMake(&look, &pick, HstVisionNow(&fsK), fsK);
            look.cells = f.cells;
            HplRest(&in, 1.0f, 0.0f);
            in.alpha = 0.0f, in.secs = g_hudRingT;   // (no plus)
            in.squeeze = HwS(), in.shift = HwShift(HwMode(), HwS());
            HudCurse(&in, fade, stand, live);
            HstBegin(&g_hudB, g_hudV, HST_VTX_HUD, W, H);
            HplDraw(&g_hudB, &look, &in);
            ringOk = HstDraw(dev, &g_hudB, &look);
        }
    }
    res = HudResult(res, drew);
    if (!ringOk) f.own &= ~(unsigned)HUDB_CURSE;   // v3.98.0 HUD: she draws hers in this frame
    if (!f.open && !MfStands()) g_hudShut = 1;     // (v3.87 M2B: the menu's one frame of photo before it lives closes nothing)
    g_hudSilent = HudSilence(res) || bar;
    if (res == HUDW_STOCK) f.own &= ~(unsigned)HUDB_PLUS;  // v3.114.0 RING: the ring stays ours
    else if (res != HUDW_OURS && res != HUDW_CLOSED) f.own &= ~(unsigned)(HUDB_PLUS | HUDB_CURSE);  // PE reads this in the same frame: she draws hers
    SH4R_Hud.owns = (LONG)f.own;
    SH4R_Hud.drawn = (LONG)(res == HUDW_OURS ? f.own : f.own & (HUDB_BELT | HUDB_ICON));
    HudSay(pe, HudOwnNow(pe), res);
    if (HudSilence(res) && !s_logged++)
        Log("hud: first frame drawn (%.0fx%.0f, style %d, look %d; health %.0f %%)", W, H, look.style, look.vision, hp * 100.0f);
}
static int HudFaultNote(EXCEPTION_POINTERS *e)
{
    g_hudFaultCode = e->ExceptionRecord->ExceptionCode, g_hudFaultAt = e->ExceptionRecord->ExceptionAddress;
    return EXCEPTION_EXECUTE_HANDLER;
}
static void HudFault(void)  // off for the session: from now on every frame is the stock way
{
    g_hudSilent = 0;
    g_hudOff = 1;
    SH4R_Hud.owns &= ~(LONG)(HUDB_PLUS | HUDB_CURSE), SH4R_Hud.drawn &= ~(LONG)(HUDB_PLUS | HUDB_CURSE);
    Log("hud: the HUD faulted (code %08lX at %p): off for this session, the game's own gauge (or Playable Eileen's) is back", g_hudFaultCode,
        g_hudFaultAt);
}
static void HudFrame(void)  // items.inc SparkleFrame, right before the game's HUD call
{
    g_hudSilent = 0;
    if (g_hudHeld && HUD_ON) {  // the last HUD call never came back through our __finally (v3.86 CR: while the game has its HUD shut, this waits)
        InterlockedExchange(&g_hudHeld, 0);
        if (!HUD_VISIBLE) HUD_VISIBLE = g_hudKept;
        if (LogQuota(&g_hudQHeld, 5)) LogAnomaly("hud", "the game's HUD call did not return: the health gauge's word is put back (%ld)", g_hudKept);
    }
    if (!g_hudIn) return;
    ++SH4R_Hud.frame;
    SH4R_Hud.style = HudRowGet(HUDR_STYLE), SH4R_Hud.colour = HudRowGet(HUDR_COLOUR);
    __try {
        HudFrameC();
    } __except (HudFaultNote(GetExceptionInformation())) {
        HudFault();
    }
}
static void __cdecl HudStockCall(void)  // items.inc hkHudSparkle: in the place of `call 0x4F4A20`
{
    void(__cdecl *const fn)(void) = (void(__cdecl *)(void))(DWORD_PTR)g_spHudFn;
    if (PaHealth() >= 0.0f && HUD_ON) {  // v3.102.0 PLAYAS: a being has no belt, and the game's gauge would show Henry: its own "no HUD" for this call
        const BYTE was = HUD_ON;
        HUD_ON = 0;
        __try {
            fn();
        } __finally {
            HUD_ON = was;
        }
        return;
    }
    if (!g_hudSilent) {
        fn();
        return;
    }
    g_hudKept = HUD_VISIBLE;
    InterlockedExchange(&g_hudHeld, 1);
    HUD_VISIBLE = 0;
    __try {
        fn();
    } __finally {
        if (!HUD_VISIBLE) HUD_VISIBLE = g_hudKept;  // (nothing in the call writes it; if something did, that stays)
        InterlockedExchange(&g_hudHeld, 0);
    }
}
static void HudFrameEnd(void)  // sh4windowmod.c FrameEndC, every frame from the title on
{
    const int style = HudRowGet(HUDR_STYLE), on = style > 0 && HudWorks();
    void *dev = DEV;
    if (!g_hudIn) return;
    if (HudPe() == HUDP_NEW && (g_hudYield->knows & HUDB_ICON)) HbltHandReady(dev);  // v3.98.0 HUD: is there a hand at all: known before Room 302
    HstWant(HSU_HUD, on, style);       // also with 0: that call lets the pictures go after a while
    if (on && dev) {
        HstPick p;
        __try {
            HudPick(&p);
            HstCells(dev, &p);         // uploads what is finished (one a frame, whoever asks), so the first HUD frame has it
        } __except (HudFaultNote(GetExceptionInformation())) {
            HudFault();
        }
    }
    if (!FxGameplay()) memset(&g_hudSt, 0, sizeof g_hudSt), memset(&g_stb, 0, sizeof g_stb), g_hudHold = 0.0f, g_hudVision = 0, g_hudShut = 1;  // a new session starts at rest
}

// ---------------------------------------------------------------- the sample on Interface > HUD and HUD > Colours
// Between the labels and the values, in the present style and colours: health falls in hits, comes back as a regeneration, a charge now
// and then. No vision: the menus stay as they are.
#include "menupv_opt.inc"  // v3.88 P: HudSamplePv: the samples of Curse Meter, Style Stock and the page Health Bars
static void HudSampleC(void)
{
    static LARGE_INTEGER s_clock;
    static HplState s_st;
    static LONG s_frame = -10;
    static float s_t;
    static int s_logged;
    static PvwTurn s_turn;                         // v3.91 LOOK
    const float W = FxW(), H = FxH(), S = HwS(), sx = W / (512.0f * S), sy = H / 448.0f;
    const int a256 = GrFadeA256(*(volatile int *)0x137F98C), page = g_lpage;
    int hudRow;
    void *dev = DEV;
    float dt, side, cx, cy, hp, ch;
    HstPick pick;
    HplTick tick;
    HplIn in;
    HstLook look;
    if ((page != LP_HUD && page != LP_HUDCOL && page != LP_HEALTHBARS && (page != LP_HDPICS || HudRowGet(HUDR_STYLE) > 0)) || !HudWorks() || !dev || a256 <= 0) return;   // v3.88 P: + Health Bars; Style Stock has a sample too
    if (!(W >= 64.0f) || !(H >= 64.0f) || *(volatile int *)0x12E3E2C == 1 || !FxOnBackBuffer(dev)) return;
    if (HudSamplePv(dev, page, a256)) return;      // v3.88 P
    dt = HudClock(&s_clock);
    if (g_fxFrame - s_frame > 2 || g_fxFrame < s_frame) memset(&s_st, 0, sizeof s_st), s_t = dt = 0.0f, s_turn.on = 0;  // the page was opened
    s_frame = g_fxFrame;
    s_t += dt < 0.1f ? dt : 0.1f;
    if (s_t >= HUD_SAMPLE_S) s_t -= HUD_SAMPLE_S;
    hudRow = HstRowAt(page, ActiveCursor());       // v3.91 LOOK: as the floating menu: a row that has a moment of its own starts the round there
    if (PvwTurned(&s_turn, hudRow, HudRowGet(HudRowUi(hudRow))) && HudSampleFrom(PvwAsk(hudRow)) >= 0.0f)
        s_t = HudSampleFrom(PvwAsk(hudRow)), dt = 0.0f, memset(&s_st, 0, sizeof s_st);
    HudPick(&pick);
    HstLookMake(&look, &pick, HBT_STOCK, 1.0f);
    look.cells = HstCells(dev, &pick);
    if (!look.cells) return;                       // still being made: the page stays as it is for a moment
    HstLookMake(&look, &pick, HBT_STOCK, 1.0f);  // (HstCells may have changed the style to the one on screen)
    look.cells = 1;
    HudSampleAt(s_t, &hp, &ch);
    memset(&tick, 0, sizeof tick);
    tick.dt = dt, tick.health = hp, tick.maxHp = 100.0f, tick.charge = ch;
    tick.style = pick.style, tick.chargeMode = HudRowGet(HUDR_CHARGE), tick.regenMode = HudRowGet(HUDR_REGEN);
    HplStep(&s_st, &tick);
    HplRest(&in, 1.0f, 0.0f);
    HplTake(&in, &s_st);
    in.hid.pulse = HudHiddenNow()->pulse;
    in.alpha = (float)a256 / 256.0f;
    side = 0.5f * HudSampleSide(HudSizeMul(HudRowGet(HUDR_SIZE))) * sy;
    cx = 0.5f * W + (HUD_SAMPLE_X - 256.0f) * sx, cy = (page == LP_HDPICS ? HUD_SAMPLE_Y_HDPICS : HUD_SAMPLE_Y) * sy;
    HstBegin(&g_hudB, g_hudV, HST_VTX_HUD, W, H);
    HplSample(&g_hudB, &look, cx - side, cy - side, cx + side, cy + side, &in);
    if (HstDraw(dev, &g_hudB, &look) && !s_logged++) LogV("hud: the sample on the HUD page is drawn (%.0f px at %.0f, %.0f)", 2.0f * side, cx, cy);
}
static void __cdecl HudSampleDraw(void)  // screenfx.inc hkFxPageFrame, under the page's text
{
    static int s_off;
    if (s_off || !g_hudIn) return;
    __try {
        HudSampleC();
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        s_off = 1;
        Log("hud: the sample on the HUD page faulted: no sample for the rest of the session");
    }
}

// ---------------------------------------------------------------- the start
static void HudInit(void)  // sh4windowmod.c Init, after GameplayInstall (g_peIni) and SparkleInstall (the HUD call)
{
    HudImpText t;
    int v[HUDR_N], i, pe = 0, hers = 0, start;
    HudHidden h;
    if (!g_iniFallback && (g_iniCreated || !HudHiddenNow()->keysFound) && GetFileAttributesA(g_peIni) != INVALID_FILE_ATTRIBUTES) {
        for (i = 0; i < HUDI_N; ++i) GetPrivateProfileStringA(kHudImp[i].sec, kHudImp[i].key, "", t[i], sizeof t[i], g_peIni);
        pe = HudImport(t, v, &h), hers = 1;
    }
    start = HudStartWith(g_iniCreated, g_iniFallback, HudHiddenNow()->keysFound, pe, hers);
    if (start == HUDS_IMPORT && !g_iniCreated) v[HUDR_SFX] = kHudSetOld[HUDR_SFX];  // v4.7.0 HDBAR: an install that was there before: no Charge Effect
    if (start == HUDS_IMPORT) HudSetAll(v, &h, 1);
    else if (start == HUDS_STOCK || start == HUDS_NEW) {
        for (i = 0; i < HUDR_N; ++i) v[i] = start == HUDS_NEW ? kHudSetNew[i] : kHudSetOld[i];
        if (!g_iniCreated) v[HUDR_SFX] = kHudSetOld[HUDR_SFX];
        HudSetAll(v, NULL, 1);
    }
    g_hudIn = g_spInstalled;
    SH4R_Hud.can = g_hudIn ? HUDB_PLUS | HUDB_CURSE | HbltCan() : 0;  // v3.98.0 HUD
    SH4R_Hud.ready = g_hudIn;
    Log("hud: Style %s (%s / %s / %s), %s; %s; %s", HudRowWord(HUDR_STYLE, HudRowGet(HUDR_STYLE)), HudRowWord(HUDR_COLOUR, HudRowGet(HUDR_COLOUR)),
        HudRowWord(HUDR_LINE, HudRowGet(HUDR_LINE)), HudRowWord(HUDR_RING, HudRowGet(HUDR_RING)),
        start == HUDS_IMPORT ? "taken over once from Playable Eileen's settings (her file is only read)" :
        start == HUDS_NEW ? "no [HUD] keys, Playable Eileen without a HUD of her own: as in a new install" : start == HUDS_STOCK ? "no [HUD] keys and no HUD of Playable Eileen: the game's own HUD, as before" : "from SH4Refined.ini",
        kHudPeName[HudPe()], g_hudIn ? "drawn before the game's HUD call" : "the HUD call is not hooked: the game's own HUD stays");
}
