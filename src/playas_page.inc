// playas_page.inc: v3.102.0 PLAYAS (v3.92 PASB had a tab of its own): the part "Play As" at the end of the page Enemies of the floating menu, only there
// while PaThere() is 1, and the shoulder camera's factors for a played being (camera.inc PaPCam). Contract with the core: playas_fwd.h. Pure half:
// playas_page_sim.h. Included after playas.inc, before menurows.inc (which puts these rows behind its own) and menu.inc. Tests: test\playas_page_test.c.
//   * The list is built by PaPBuild alone, and only there PaHereBuild runs: a row's number in PaHereAt is right for as long as the row stands.
//   * While the page is open, PaPStale looks whenever a state changes and once a second; menu.inc MhRebuild then builds it again. The chosen row, a
//     dragged bar and a question follow their being (PaPIdOf), never a line number: a question about a being that is gone is taken back.
//   * No ini key: Strength and the two wishes last for the session. Henry <-> Eileen is Play As on the page Eileen (perows.inc).
#include "playas_page_sim.h"
#define PPG_ROWS 280  // (menu_sim.h MF_MAXROWS 320, with the rows of Enemies before them)
enum { PPA_HERE = 200, PPA_KIND, PPA_BACK, PPA_HENRY, PPA_CANCEL, PPA_SAVE, PPA_NOBODY, PPA_EMPTY, PPA_CAN, PPA_WISH, PPA_STRIKE, PPA_MOVE };
#define PPA(a, i) ((a) << 16 | (i))
static MfRow g_papRow[PPG_ROWS];
static char g_papLabel[PPG_ROWS][44], g_papHelp[PPG_ROWS][PPG_LINE + 1];
static unsigned g_papId[PPG_ROWS];               // who a row is about, across builds; never 0
static int g_papN;
static unsigned g_papSig;                       // what the page was built from
static DWORD g_papLook;                         // when it was last compared
static volatile LONG g_papQ;
#define PPG_LOG(...) do { if (LogQuota(&g_papQ, 100)) Log(__VA_ARGS__); } while (0)

// ---------------------------------------------------------------- the rows' functions
static float PaPGet(int arg) { return PaGet(arg & 0xFFFF); }
static void PaPSet(int arg, float v, int save) { (void)save, PaSet(arg & 0xFFFF, v); }  // (for the session)
static const char *PaPWhy(int arg)
{
    const int a = arg >> 16, i = arg & 0xFFFF;
    if (!PaThere()) return PaWhy(PAA_BACK, 0);
    switch (a) {
    case PPA_HERE: case PPA_KIND: return PaWhy(a == PPA_HERE ? PAA_TAKE_HERE : PAA_TAKE_KIND, i);
    case PPA_BACK: case PPA_HENRY: return PaWhy(a == PPA_BACK ? PAA_BACK : PAA_HENRY, 0);
    case PPA_CANCEL: return PaWhy(PAA_BACK, 0);
    case PPA_SAVE: return PaSaveWhy() ? PaSaveWhy() : kPaMoment;
    case PPA_NOBODY: return "Nobody here can be played.";
    case PPA_EMPTY: return PaWhy(PAA_TAKE_KIND, 0);
    }
    return NULL;
}

// ---------------------------------------------------------------- the list
static const char *PaPBackWords(const char *plain, char *out, size_t n)  // v3.104.0 PLAYASFIX (F8): "You are Henry again. Or press RB + B, or Backspace."
{
    const unsigned char *const rb = PaButtonRow(4), *const b = PaButtonRow(7), *const k = PaButtonRow(11);
    return PaPBack(plain, rb ? PaPPad(rb[0]) : NULL, b ? PaPPad(b[0]) : NULL, k ? PaPKey(k[1]) : NULL, out, n);
}
static MfRow *PaPRow(int kind, const char *label, const char *help, int act, int i, unsigned id)
{
    static const MfRow zero;
    MfRow *const r = &g_papRow[g_papN < PPG_ROWS ? g_papN : PPG_ROWS - 1];
    const int n = (int)(r - g_papRow);
    if (g_papN >= PPG_ROWS) {
        static int s_said;
        if (!s_said++) LogAnomaly("play as", "more than %d lines on the page: the rest is not shown", PPG_ROWS);
        return r;
    }
    ++g_papN;
    strncpy_s(g_papLabel[n], sizeof g_papLabel[n], label ? label : "?", _TRUNCATE);
    strncpy_s(g_papHelp[n], sizeof g_papHelp[n], help, _TRUNCATE);
    *r = zero;
    r->label = g_papLabel[n], r->help = g_papHelp[n], r->page = MFP_ENEMIES, r->kind = (unsigned char)kind, r->when = MF_NOW;
    r->hi = r->step = r->big = 1.0f, r->def = -1.0f, r->arg = PPA(act, i);
    r->why = kind == MF_HEAD ? NULL : PaPWhy;
    g_papId[n] = id ? id : (unsigned)r->arg | (kind == MF_HEAD ? 0x40000000u | (unsigned)n : 0);
    return r;
}
static void PaPCanDo(int kindIndex, char *out)  // "2 attacks, flies, walk, trot."
{
    PaKindInfo k;
    int i;
    out[0] = 0;
    if (!PaKindAt(kindIndex, &k)) return;
    PaPFlags(out, k.flags, k.attacks);  // v3.92 MAKE: how many: their names and buttons have lines of their own once you are it (PaPStrikes)
    for (i = 0; i < k.ways; ++i) PaPWay(out, PaWayName(kindIndex, i), k.flags);
    PaPEnd(out);
}
static void PaPStrikes(int kindIndex)  // v3.92 MAKE: a line for each blow, with the button the block has for it
{
    char label[44], help[PPG_LINE + 1];
    int i, row, with;
    for (i = 0; PaAttackAt(kindIndex, i, &row, &with); ++i) {
        PaPStrike(PaAttackName(kindIndex, i), PaButtonRow(row), with < 0 ? NULL : PaButtonRow(with), label, sizeof label, help, sizeof help);
        PaPRow(MF_ITEM, label, help, PPA_STRIKE, i, 0);
    }
}
static void PaPMoves(int kindIndex)  // v3.104.0 PLAYASFIX (F8): RB with another button, and what a flier does with the triggers
{
    char label[44], help[PPG_LINE + 1];
    PaKindInfo k;
    int i;
    static const struct { unsigned need; int row, key, ways; const char *name; } kM[] = { { 0, 1, 8, 2, "Another way of moving" }, { PAK_WALLS, 0, 9, 0, "Through a wall" },
        { PAK_WALLS, 2, 10, 0, "To another room" }, { PAK_FLIES, 6, 6, 0, "Rise" }, { PAK_FLIES, 5, 5, 0, "Sink" } };
    if (!PaKindAt(kindIndex, &k) || k.flags & PAK_COMPANION) return;
    for (i = 0; i < (int)(sizeof kM / sizeof kM[0]); ++i) {
        if ((k.flags & kM[i].need) != kM[i].need || k.ways < kM[i].ways) continue;
        PaPCombo(kM[i].name, kM[i].row == kM[i].key ? NULL : PaButtonRow(4), PaButtonRow(kM[i].row), PaButtonRow(kM[i].key), label, sizeof label, help, sizeof help);
        PaPRow(MF_ITEM, label, help, PPA_MOVE, i, 0);
    }
}
static void PaPTakeRow(int act, int i, int kindIndex, const char *label, unsigned id)
{
    const char *ask = PaAsk(act == PPA_HERE ? PAA_TAKE_HERE : PAA_TAKE_KIND, i);
    char can[PPG_LINE + 1];
    MfRow *r;
    PaPCanDo(kindIndex, can);
    r = PaPRow(MF_ITEM, label, ask ? ask : can, act, i, id);  // (a row that asks has its warning as its help: menu_sim.h)
    r->when = MF_ONCLOSE, r->flags = (unsigned char)(MFR_QUEUED | (ask ? MFR_ASK : 0));
}
static unsigned PaPBodyId(int i) { return ((unsigned)(ULONG_PTR)g_paBody[i].task * 31u ^ g_paBody[i].id) | 0x80000000u; }
static int PaPBeing(void) { return g_paSt == PAS_PLAY || g_paSt == PAS_STOP; }
static unsigned PaPSigNow(int look)  // everything the list is made of; look = also who stands here
{
    static unsigned s_here;
    PaHer h;
    unsigned s = 2166136261u;
    int i;
#define PPG_MIX(v) (s = (s ^ (unsigned)(v)) * 16777619u)
    PaHerRead(&h);
    if (look) {  // (the same beings in the same order: the numbers of the standing rows stay right)
        for (PaHereBuild(), i = 0; i < PaHereCount(); ++i) PPG_MIX(PaPBodyId(i)), PPG_MIX(g_paBody[i].kindIndex << 8 | g_paBody[i].look);
        s_here = s, s = 2166136261u;
    }
    PPG_MIX(s_here), PPG_MIX(PaThere()), PPG_MIX(PaKindCount()), PPG_MIX(g_paSt), PPG_MIX(g_paOwed), PPG_MIX(PaSaveWhy() != NULL), PPG_MIX(g_paGhostSaid);
    PPG_MIX(h.pe | h.api << 1 | h.on << 2), PPG_MIX((int)PaHealth()), PPG_MIX(g_paNow.kindIndex << 8 | g_paNow.look), PPG_MIX((ULONG_PTR)PaNextDoor()), PPG_MIX(PaMissed());
#undef PPG_MIX
    return s;
}
static void PaPBuild(void)
{
    const int kinds = PaKindCount(), being = PaPBeing();
    const float health = PaHealth();
    char s[80], t[PPG_LINE + 1];
    PaKindInfo k;
    PaHereInfo b;
    MfRow *r;
    int i, j;
    g_papN = 0, g_papLook = GetTickCount();
    if (!PaThere()) return;
    g_papSig = PaPSigNow(1);
    if (being && health >= 0.0f) _snprintf_s(s, sizeof s, _TRUNCATE, "Play As: %s, %.0f %%", PaYou(), health < 100.0f ? health : 100.0f);
    else _snprintf_s(s, sizeof s, _TRUNCATE, "Play As: %s", PaYou());
    PaPRow(MF_HEAD, s, "", PPA_CAN, 0, 0);
    if (PaNextDoor()) {  // v3.92 MAKE
        PaPRow(MF_HEAD, PaMissed() ? "It could not come here. Next door again." : PaComes(PaNextDoor(), kPaDoor, t, 44), "", PPA_CAN, 4, 0);  // v3.104.0 PLAYASFIX (F3)
        _snprintf_s(t, sizeof t, _TRUNCATE, "%.32s: stay as you are instead.", PaNextDoor());
        PaPRow(MF_ACTION, "Cancel", t, PPA_CANCEL, 0, 0);
    }
    if (PaWaiting()) PaPRow(MF_ACTION, "Cancel", "Eileen is busy, one moment. Cancel: all stays as it was.", PPA_CANCEL, 0, 0);
    if (being || g_paSt == PAS_COOL) {
        if (g_paOwed && !g_paStayHenry) {
            r = PaPRow(MF_ACTION, "Back to Eileen", PaPBackWords("You are Eileen again.", t, sizeof t), PPA_BACK, 0, 0);
            r->when = MF_ONCLOSE, r->flags = MFR_QUEUED;
        }
        r = PaPRow(MF_ACTION, "Back to Henry", g_paOwed && !g_paStayHenry ? "You are Henry again." : PaPBackWords("You are Henry again.", t, sizeof t), PPA_HENRY, 0, 0);
        r->when = MF_ONCLOSE, r->flags = MFR_QUEUED;
        if (being) {
            PaPCanDo(g_paNow.kindIndex, t);
            PaPRow(MF_ACTION, "What You Can Do", t, PPA_CAN, 0, 0);
            PaPStrikes(g_paNow.kindIndex);
            PaPMoves(g_paNow.kindIndex);
        }
        if (PaSaveWhy()) PaPRow(MF_ACTION, "Save", PaSaveWhy(), PPA_SAVE, 0, 0);
    }
    if (!kinds) {
        PaPRow(MF_ITEM, "No beings yet", "", PPA_EMPTY, 0, 0);
        return;
    }
    if (g_papN > 1) PaPRow(MF_HEAD, "As a being", "", PPA_CAN, 1, 0);  // (Henry: one heading is enough)
    r = PaPRow(MF_BAR, "Strength", "How hard your blows hit. 3 is normal.", PPA_WISH, PAV_STRENGTH, 0);
    r->lo = 1.0f, r->hi = 10.0f, r->def = 3.0f, r->get = PaPGet, r->set = PaPSet;
    r = PaPRow(MF_SWITCH, "Enemies Hunt You", "Off: the others leave you alone.", PPA_WISH, PAV_HUNT, 0);
    r->def = 1.0f, r->get = PaPGet, r->set = PaPSet;
    r = PaPRow(MF_SWITCH, "Can Hurt Eileen", "On: your blows can hurt the Eileen who walks with you.", PPA_WISH, PAV_HURT_HER, 0);
    r->def = 0.0f, r->get = PaPGet, r->set = PaPSet;
    if (being || g_paSt == PAS_COOL) return;  // (one at a time: the lists would be grey from end to end)
    PaPRow(MF_HEAD, "Here in this room", "", PPA_CAN, 2, 0);
    for (i = 0; PaHereAt(i, &b); ++i) {
        const float m = b.dist / 190.0f;
        _snprintf_s(s, sizeof s, _TRUNCATE, "%.32s, %.0f m", b.name ? b.name : "?", m < 1.0f ? 1.0f : m > 999.0f ? 999.0f : m);
        PaPTakeRow(PPA_HERE, i, b.kindIndex, s, PaPBodyId(i));
    }
    if (!i) PaPRow(MF_ITEM, "Nobody", "", PPA_NOBODY, 0, 0);
    PaPRow(MF_HEAD, "All beings", "", PPA_CAN, 3, 0);
    for (i = 0; i < kinds; ++i)
        for (j = 0; PaKindAt(i, &k) && j < k.looks; ++j)
            if (PaLookName(i, j)) PaPTakeRow(PPA_KIND, PA_ARG(i, j), i, PaLookName(i, j), 0);  // (an empty name = no such look)
}
static int PaPCount(void) { return PaThere() ? g_papN : 0; }
static const MfRow *PaPAt(int i)
{
    static const MfRow none = { "", "", MFP_ENEMIES, MF_HEAD, 0, 0, 0, 1, 1, 1, -1 };
    return i >= 0 && i < PaPCount() ? &g_papRow[i] : &none;
}
// ---- the chosen row across a build
static unsigned PaPIdOf(const MfRow *r) { return r >= g_papRow && r < g_papRow + g_papN ? g_papId[r - g_papRow] : 0; }  // 0 = not a row of ours
static int PaPFind(unsigned id)  // its line; gone: the first line that can be chosen
{
    int i;
    for (i = 0; id && i < g_papN; ++i)
        if (g_papId[i] == id) return i;
    for (i = 0; i < g_papN - 1 && g_papRow[i].kind == MF_HEAD; ++i) {}
    return i;
}
static int PaPStale(void)  // menu.inc, each step of the open page: 1 = build it again
{
    const DWORD now = GetTickCount();
    const int look = now - g_papLook >= 1000;
    if (look) g_papLook = now;
    return PaPSigNow(look) != g_papSig;
}

// ---------------------------------------------------------------- a row is confirmed
static void PaPDenied(const MfRow *r)
{
    const char *w = (r->why ? r->why(r->arg) : NULL);
    if (w) PPG_LOG("play as: refused at the click: %s: %s", r->label, w);
}
static int PaPAct(const MfRow *r)  // 1 = accepted
{
    const int a = r->arg >> 16, i = r->arg & 0xFFFF, act = a == PPA_HERE ? PAA_TAKE_HERE : PAA_TAKE_KIND;
    const char *w = PaPWhy(r->arg);
    PaHereInfo b;
    if (w) {
        MfSay(w), PaPDenied(r);
        return 0;
    }
    switch (a) {
    case PPA_HERE: case PPA_KIND:
        if (a == PPA_HERE && !PaHereAt(i, &b)) return 0;
        if (PaAsk(act, i) && !McSaveCopyOnce()) return 0;
        if (!PaAct(act, i)) return 0;
        if (PaNextDoor()) return 1;  // v3.92 MAKE: the menu stays: the heading says it, Cancel stands under it
        break;
    case PPA_BACK: case PPA_HENRY:
        if (!PaAct(a == PPA_BACK ? PAA_BACK : PAA_HENRY, 0)) return 0;
        break;
    case PPA_CANCEL: return PaAct(PAA_BACK, 0);  // at once, the menu stays
    default:  // What You Can Do: its line as a notice
        MfSay(r->help);
        return 1;
    }
    MfCloseSoon();
    return 1;
}

// ---------------------------------------------------------------- the shoulder camera (camera.inc CamFrame)
// A being is smaller or larger than Henry: Distance and Height x its two factors of the kinds table, eased in and out. Without a being, and once
// the way back is done, the very same settings are handed back, not a copy.
static float g_papCam[2] = { 1.0f, 1.0f };
static float PaPUp(void)  // v3.104.0 PLAYASFIX (F5): how high above Henry's floor the being is, 0 = on it
{
    __try {
        const BYTE *const t = (const BYTE *)(ULONG_PTR)PA_I(PF_TASK), *w;
        if (!PaPBeing() || PA_I(PF_MODE) != 1 || !PA_I(PF_TAKEN) || PA_I(PF_HELD) /* in a wall, or up at the ceiling before it drops: Henry waits, the camera with him */ || g_paAway || !TaskSlotOk((BYTE *)t) || !McPtr(w = *(const BYTE *const *)(t + 0x408))) return 0.0f;
        return PaLift(g_paNow.type, *(const float *)0x10A0F64, ((const float *)w)[1], *(const float *)(w + 0x64), PA_I(PF_OVER));
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return 0.0f;
    }
}
static const CamCfg *PaPCam(const CamCfg *c, float *lift)
{
    static CamCfg s_c;
    static DWORD s_t;
    static float s_up;
    const DWORD now = GetTickCount();
    const float dt = (float)(now - s_t) * 0.001f;
    float d = 1.0f, h = 1.0f, up;
    PaKind k;
    s_t = now;
    up = g_paState ? PaPUp() : 0.0f;
    if (up != 0.0f || s_up != 0.0f) s_up = PaPEase(s_up, up, 2.0f * dt);  // (twice as quick as Distance and Height: it dives)
    *lift = s_up;
    if (PaPBeing() && PaKindGet(g_paNow.kindIndex, &k)) d = k.camDist, h = k.camHeight;
    if (d == 1.0f && h == 1.0f && g_papCam[0] == 1.0f && g_papCam[1] == 1.0f) return c;
    g_papCam[0] = PaPEase(g_papCam[0], d, dt), g_papCam[1] = PaPEase(g_papCam[1], h, dt);
    s_c = *c, s_c.dist *= g_papCam[0], s_c.height *= g_papCam[1];
    return &s_c;
}
