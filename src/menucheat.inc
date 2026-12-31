// menucheat.inc: v3.87 M4: the functions behind the floating menu's new rows (menu_fwd.h: Mc*). Included near the end of
// sh4windowmod.c (after menu_sim.h / menulive.inc, before menurows.inc). Rules: menucheat_sim.h. Everything runs on the game thread.
// * Neutral = the game's own bytes and numbers: no patch, no write, no file. A patch goes in when its row is first turned on
//   (stock bytes compared), the stock bytes come back when it is turned off; other bytes there = the row is grey.
// * A fault in here turns every row back to neutral and the whole unit off for the session (McFaulted).
// * The save folder is only ever written by McSaveCopyOnce (a new file, never over another).
#include "menucheat_sim.h"
#include "invbody_sim.h"  // v3.90 BODY: Invisible Body

#ifndef MF_TABLES_DEFINED  // the two lists McAct's arg counts in (menurows.inc uses the same ones)
#define MF_TABLES_DEFINED
typedef struct { unsigned char id; const char *group; unsigned char ask; const char *name; } MfItem;
typedef struct { unsigned char stage, room, door, fixed; float pos[3], yaw; const char *name; } MfRoom;
static const MfItem kMfItem[] = {
#include "items_table.inc"
};
static const MfRoom kMfRoom[] = {
#include "rooms_table.inc"
};
#define MF_NITEM ((int)(sizeof kMfItem / sizeof kMfItem[0]))
#define MF_NROOM ((int)(sizeof kMfRoom / sizeof kMfRoom[0]))
static const char *const kMfWorld[12] = { "", "Room 302", "Subway World", "Forest World", "Water Prison World", "Building World",
    "Apartment World", "Hospital World", "Apartments, later", "Final Battle", "", "Spiral Stairs" };
#endif

#define MC_I(a) (*(volatile int *)(a))
#define MC_F(a) (*(volatile float *)(a))
#define MC_W(a) (*(volatile WORD *)(a))
#define MC_B(a) (*(volatile BYTE *)(a))
#define MC_BODY (*(BYTE *volatile *)0x10A10D0)    // Henry's model, his weapon's
#define MC_WEAP (*(BYTE *volatile *)0x10A1260)
static const char kMcFault[] = "Stopped after an error", kMcOther[] = "Used by another mod",
                  kMcNoGame[] = "Not in a game", kMcHere[] = "Not here", kMcNow[] = "Not right now", kMcHer[] = "Eileen is not here",
                  kMcBoss[] = "Not in a boss fight";

// ---------------------------------------------------------------- the rows' ranges and ini keys ([Menu])
typedef struct { const char *key; float lo, hi, def; int cheat; } McSpec;  // key NULL = a plain value of the game
static const McSpec kMcSpec[MC_N] = {
    { "KeepCheats", 0, 1, 0, 0 }, { "FullHealth", 50, 500, 100, 1 }, { "DamageTaken", 0, 300, 100, 1 }, { "DamageDealt", 10, 1000, 100, 1 },
    { "AttackSpeed", 25, 250, 100, 1 }, { "GameSpeed", 25, 200, 100, 1 }, { "HenrySize", 30, 300, 100, 1 }, { "Invisible", 0, 1, 0, 1 },
    { "EndlessHealing", 0, 1, 0, 1 }, { "EndlessCandles", 0, 1, 0, 1 }, { "EndlessSwords", 0, 1, 0, 1 }, { "NobodySteals", 0, 1, 0, 1 },
    { "PistolMagazine", 0, 99, 0, 1 }, { "RevolverLoad", 0, 99, 0, 1 }, { "RapidFire", 100, 900, 100, 1 },  // (magazines: 0 = the game's)
    { "StandStill", 0, 1, 0, 1 }, { "IgnoreHenry", 0, 1, 0, 1 }, { "EnemyHealth", 10, 1000, 100, 1 },
    { NULL, 0, 0, 0, 0 },  // MC_FREEZE_CAM: left out (NOTES_M4.md)
    { "NoRunZoom", 0, 1, 0, 1 }, { "Brightness", 0, 255, 0, 0 }, { "Contrast", 0, 255, 0, 0 }, { "GameFog", 0, 1, 1, 1 },
    { "NoHauntTint", 0, 1, 0, 1 }, { "EileenUnhurt", 0, 1, 0, 1 }, { "EileenUncursed", 0, 1, 0, 1 }, { "EileenFollows", 0, 1, 0, 1 },
    { NULL, 0, 0, 0, 0 }, { NULL, 0, 0, 0, 0 }, { NULL, 0, 0, 0, 0 }, { NULL, 0, 0, 0, 0 } };
static float g_mcV[MC_N];             // the values in force (or, while g_mcPend, to be applied)
static unsigned char g_mcPend[MC_N];  // read from the ini, not applied yet (the first play tick does)
static int g_mcAnyPend, g_mcLoaded, g_mcInstalled;
static volatile int g_mcFault;
static volatile float g_mcSpd = 1.0f, g_mcAtk = 1.0f, g_mcEhp = 1.0f, g_mcSize = 1.0f;
static volatile int g_mcStand, g_mcBoss, g_mcRoomTicks;  // g_mcIgnore: sh4windowmod.c, before TaskRun
static int g_mcHpOn, g_mcHpPatched;
static LONG g_mcQLog;

static int McPlay(void) { return MC_I(0x1236D4C) == 6 && !MC_I(0xFD5C20); }
static int McInGame(void) { return MC_I(0x1236D4C) == 6 && MC_F(0x10A0F28) > 0.0f && MC_I(0x10A1C34) != 0x0A; }
static int McPtr(const void *p) { return (ULONG_PTR)p >= 0x10000; }
static BYTE *McHerWork(void)  // Eileen here: her work block (made new in every room), else NULL
{
    BYTE *t;
    if (((int(__cdecl *)(void))0x449DD0)() != 1) return NULL;
    t = *(BYTE *volatile *)0xFCE6B4;
    if (!McPtr(t)) return NULL;
    t = *(BYTE **)(t + 0x408);
    return McPtr(t) ? t : NULL;
}

// ---------------------------------------------------------------- the patches
static int __cdecl McStore(BYTE *dst);
static float __cdecl McAtkTick(int state);
static void __cdecl McGroup(int group);
static void __cdecl McFogSet(DWORD zNear, DWORD aNear, DWORD zFar, DWORD aFar);
static const DWORD g_mcAtkBack = 0x52E9C8, g_mcFogBack = 0x55E3C8;
#include "menucheat_sites.h"  // the three machine-code stubs and the patch table (test\menucheat_test.c runs both)
static const char *const kMcSetName[MP_N] = { "endless healing", "endless swords", "endless candles", "nobody steals", "attack speed",
    "stand still", "no haunting tint", "the game's fog off", "no run zoom", "she is uncursed", "she follows", "enemy health", "full health's save guard",
    "pistol magazine", "revolver load", "rapid fire" };
static unsigned char g_mcListed[MCP_ALL], g_mcSetSaid[MP_N];

static int McRd(unsigned long va, unsigned char *out, int n)
{
    __try {
        memcpy(out, (const void *)(ULONG_PTR)va, (size_t)n);
        return 1;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return 0;
    }
}
static int McWr(unsigned long va, const unsigned char *b, int n)  // Poke once (it lists the site for other tools), then quietly
{
    int i;
    for (i = 0; i < MCP_ALL && g_mcP[i].va != va; ++i) {}
    if (i < MCP_ALL && !g_mcListed[i]) {
        if (!Poke(va, b, n)) return 0;
        g_mcListed[i] = 1;
    } else {
        RateWrite(va, b, n);
    }
    return !memcmp((const void *)(ULONG_PTR)va, b, (size_t)n);
}
static int McSetState(int s) { return McPatchState(&g_mcP[kMcSet[s][0]], kMcSet[s][1], McRd); }
static int McSetOn(int s, int on)
{
    const int st = McSetState(s);
    int ok;
    if (!on && st == MCP_STOCK) return 1;
    ok = McPatchSwitch(&g_mcP[kMcSet[s][0]], kMcSet[s][1], on, McRd, McWr);
    if (!ok) {
        if (LogQuota(&g_mcQLog, 20))
            Log("menu: %s: %08lX %s: %s", kMcSetName[s], g_mcP[kMcSet[s][0]].va, st == MCP_FOREIGN ? "holds other bytes (another mod?)" :
                "could not be written", on ? "stays off" : "left as it is");
    } else if (!g_mcSetSaid[s]) {
        g_mcSetSaid[s] = 1;
        LogV("menu: %s: in at %08lX (%d site(s)); the game's bytes come back when it is turned off", kMcSetName[s], g_mcP[kMcSet[s][0]].va, kMcSet[s][1]);
    }
    return ok;
}
static int McDataOn(int s, const void *b4)  // a 4-byte number of the game: ours may change from one value to the next
{
    McPatch *p = &g_mcP[kMcSet[s][0]];
    const int st = McSetState(s);
    if (st == MCP_FOREIGN) return McSetOn(s, 1);  // (refuses and says so)
    if (st == MCP_OURS) {
        if (!McWr(p->va, (const unsigned char *)b4, 4)) return 0;
        memcpy(p->on, b4, 4);
        return 1;
    }
    memcpy(p->on, b4, 4);
    return !memcmp(p->on, p->stock, 4) || McSetOn(s, 1);
}
static const char *McSetWhy(int s) { return McSetState(s) == MCP_FOREIGN ? kMcOther : NULL; }

// ---------------------------------------------------------------- the hooks' C halves
static int __cdecl McStore(BYTE *dst)  // the save image's player block (list save, Quick Save, Continue): never our maximum
{
    const int r = ((int(__cdecl *)(void *))0x533310)(dst);
    __try {
        if (g_mcHpOn) {
            float *hp = (float *)dst, *mx = (float *)(dst + 0x0C);
            *mx = 100.0f;
            if (!(*hp <= 100.0f)) *hp = 100.0f;
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {
    }
    return r;
}
static float __cdecl McAtkTick(int state)  // 0x53AD7A / 0x53ADAE (was call 0x52E380)
{
    float r = ((float(__cdecl *)(int))0x52E380)(state);
    if ((unsigned)(MC_I(0x10A1134) - 3) <= 3u && !MC_I(0x10A1140)) r *= g_mcAtk;
    return r;
}
static void __cdecl McGroup(int group)  // 0x4EF890 (was call 0x553850): the enemies' updates
{
    // not in a boss fight, not while one holds him, and a new room's enemies get their first updates (they set themselves up there)
    if (g_mcStand && !g_mcBoss && !g_mcFault && g_mcRoomTicks > 5 && !MC_I(0x10A1148)) return;
    ((void(__cdecl *)(int))0x553850)(group);
}
static DWORD g_mcFog[4];  // the arguments the game gave last
static void __cdecl McFogSet(DWORD zNear, DWORD aNear, DWORD zFar, DWORD aFar)
{
    g_mcFog[0] = zNear, g_mcFog[1] = aNear, g_mcFog[2] = zFar, g_mcFog[3] = aFar;
    ((void(__cdecl *)(DWORD, DWORD, DWORD, DWORD))McFogOrig)(0, 0, 0x3F800000, 0);  // the game's own "no fog": 0, 0, 1.0, 0
}
static int McFogApply(int gameFog)
{
    const int st = McSetState(MP_FOG);
    if (!gameFog) {
        if (st == MCP_OURS) return 1;
        if (st != MCP_STOCK) return McSetOn(MP_FOG, 1);
        g_mcFog[0] = *(volatile DWORD *)0x12E7544, g_mcFog[1] = MC_B(0x12E754C);
        g_mcFog[2] = *(volatile DWORD *)0x12E7548, g_mcFog[3] = MC_B(0x12E754D);
        if (!McSetOn(MP_FOG, 1)) return 0;
        ((void(__cdecl *)(DWORD, DWORD, DWORD, DWORD))McFogOrig)(0, 0, 0x3F800000, 0);
        return 1;
    }
    if (st != MCP_OURS) return 1;
    if (!McSetOn(MP_FOG, 0)) return 0;
    ((void(__cdecl *)(DWORD, DWORD, DWORD, DWORD))0x55E3C0)(g_mcFog[0], g_mcFog[1], g_mcFog[2], g_mcFog[3]);
    return 1;
}

// Ignore Henry: sh4windowmod.c TaskRun calls this for every task update while g_mcIgnore is set
static void __cdecl McRunTask(BYTE *task, void(__cdecl *fn)(void *))
{
    static const DWORD kPos[6] = { 0x10A0F60, 0x10A0F68, 0x10A1B70, 0x10A1B78, 0x10A1BA0, 0x10A1BA8 };
    float was[6];
    int st = 0, i, blind = 0;
    __try {
        const BYTE *w = *(BYTE *const *)(task + 0x408), *pr = *(BYTE *const *)(task + 0x41C);
        if (!g_mcFault && !MC_I(0x10A1148) && McPtr(w)) {
            const int type = *(const int *)(w + 0x20), ok = McPtr(pr);
            blind = type >= 1 && type <= 18 && (DWORD)(ULONG_PTR)fn == *(const DWORD *)(ULONG_PTR)(0x615348 + 16 * type) &&
                    McBlindKind(type, *(const int *)(w + 0x3C), ok ? *(const int *)(pr + 0x40) : 0, ok);
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        blind = 0;
    }
    if (!blind) {
        fn(task);
        return;
    }
    st = MC_I(0x10A1C34);
    for (i = 0; i < 6; ++i) was[i] = MC_F(kPos[i]);
    __try {
        MC_I(0x10A1C34) = 7;
        for (i = 0; i < 6; ++i) MC_F(kPos[i]) = was[i] + 100000.0f;
        fn(task);
    } __finally {
        for (i = 0; i < 6; ++i) MC_F(kPos[i]) = was[i];
        MC_I(0x10A1C34) = st;
    }
}

// Henry's Size: hbody.inc HyNatBuildMats, right after the game built a model's bones; v3.102.0 PEC: with Playable Eileen McSizeBuild below. The bones
// counted are the skeleton's: those the build has just made anew (more than that would grow with every draw)
static BYTE *McInvPeOf(const BYTE *task);
static void McSizeMats(void *skel, float *mats)
{
    const float k = g_mcSize;
    BYTE *b[4];
    int i, n;
    if (k == 1.0f || g_mcFault || !mats || MC_I(0xFD5A90) == 1 || MC_I(0xFD5C20) == 1) return;  // not in Room 302, not in cut-scenes
    __try {
        b[0] = MC_BODY, b[1] = MC_WEAP;
        if (!McPtr(b[0])) return;
        b[2] = McInvPeOf(g_shfDrawT), b[3] = McInvPeOf((const BYTE *)MC_I(0xFCE5B0));  // v3.102.0 PEC: Playable Eileen's own weapon in the player's hand
        for (i = 0; i < 4; ++i) {
            if (!McPtr(b[i]) || skel != *(void **)(b[i] + 0xE0) || mats != *(float **)(b[i] + 0xC0)) continue;
            n = *(const int *)((const BYTE *)skel + 0x14);
            if (n >= 1 && n <= 256) McScaleMats(mats, n, k, (const float *)(b[0] + 0x10));
            return;
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        g_mcSize = 1.0f;
        if (LogQuota(&g_mcQLog, 20)) LogAnomaly("menu", "Henry's Size faulted: off for the session");
    }
}
// v3.102.0 PEC: with Playable Eileen loaded the bone build's call 0x55C794 is hers: a gate of her own dll (On: the build, then her cutscene body, springs and
// hair; Off: the game's, in Room 302 with Henry's first-person body). Ours goes in front of whatever stands there and calls it first, so everything of
// hers is in the bones that are sized. She writes that call once, in her DllMain, and never looks at it again (On / Off changes a pointer in
// her dll). It goes in the first time the row leaves 100 % and stays; at 100 % it only passes on. No other place of hers is touched
static DWORD g_mcSizeNext;  // where the call went before ours, 0 = not in
static int g_mcSizeBad;     // some other mod's there: the row is grey
static void __cdecl McSizeBuild(void *skel, float *mats)
{
    ((void(__cdecl *)(void *, float *))(ULONG_PTR)g_mcSizeNext)(skel, mats);
    McSizeMats(skel, mats);
}
static int McSizeHook(void)  // 1 = in, 0 = refused, 2 = later (her start is not through)
{
    static const Site kAfter = { 0x55C799, { 0x83, 0xC4, 0x08 }, 3 };  // add esp, 8
    DWORD lo, hi, to;
    if (!g_r3Pe || g_mcSizeBad) return 0;
    if (g_mcSizeNext) return 1;
    if (!g_r3Decided) return 2;
    CamModRange(g_r3Pe, &lo, &hi);
    to = McCallTo((const BYTE *)0x55C794, 0x55C794);
    g_mcSizeBad = !SiteOk(&kAfter) || !McSizeNextOk(to, lo, hi);
    if (!g_mcSizeBad) {
        g_mcSizeNext = to;
        g_mcSizeBad = !PokeBranch(0x55C794, 0xE8, McSizeBuild, 5);
        if (g_mcSizeBad) g_mcSizeNext = 0;
    }
    if (g_mcSizeBad) LogAnomaly("menu", "Player Size: the bone build's call 0055C794 goes to %08lX, not to the game or Playable Eileen: the row stays off", to);
    else Log("menu: Player Size: in front of the bone build 0055C794 (it goes on to %08lX, %s)", to, to == MC_BUILD_STOCK ? "the game's" : "Playable Eileen's");
    return !g_mcSizeBad;
}

static float McSpeedFactor(void)  // menus, scenes, loading and the front end always run at the normal speed
{
    if (g_mcSpd == 1.0f || g_mcFault) return 1.0f;
    return McSpeedPlay(MC_I(0x1236D4C), MC_I(0xFD5C20), MC_I(0x1236D50), MC_I(0x1236D54), MfOpen()) ? g_mcSpd : 1.0f;
}

// ---------------------------------------------------------------- the one copy of the save file
#include "menucheat_copy.inc"  // McSaveCopyOnce (test\menucheat_copy_test.c)

// ---------------------------------------------------------------- values that are written again each tick
// v3.90 BODY: Invisible Body (invbody_sim.h: who writes the two bits, and when)
static InvSlot g_mcInv[2];           // the body, the weapon in hand
static int g_mcInvSeen, g_mcInvDry;  // McInvDraw has run in this session; ticks of play without it
// Playable Eileen's own weapons (purse, SMG, night stick, riding crop, chain) are the game's object for the weapon of companion Eileen: a task (runs 0x4456C0,
// ends with 0x443AC0) with the model first in its work block and its owner at +0xF0; the game hangs the model on the body at owner +0x18. The player's = that
// is the player's body (a companion's own weapon stays). It is known by its own task at the draw, not by [0xFCE5B0]: a companion that is made clears
// that pointer while the object is still drawn. Two: an old object beside the new one. Only read; nothing of Playable Eileen's own is asked
static struct { const BYTE *task; InvSlot s; } g_mcInvW[2];
static BYTE *McInvPeOf(const BYTE *task)  // the model of such a weapon in the player's hand, or NULL
{
    const BYTE *owner;
    BYTE *m;
    if (!task || !TaskSlotOk(task) || *(const DWORD *)(task + 0x404) != 0x4456C0 || *(const DWORD *)(task + 0x428) != 0x443AC0) return NULL;
    m = *(BYTE *const *)(task + 0x408);
    if (m < task || m + 0x140 > task + 0x400) return NULL;  // (its work block lies in the task itself)
    owner = *(const BYTE *const *)(m + 0xF0);
    return McPtr(owner) && McPtr(MC_BODY) && *(BYTE *const *)(owner + 0x18) == MC_BODY ? m : NULL;
}
static const InvSlot *McInvPeHold(const BYTE *task)  // hidden from here on; NULL = not one of these
{
    BYTE *const m = McInvPeOf(task);
    int i;
    if (!m) return NULL;
    for (i = 0; i < 2 && g_mcInvW[i].task != task; ++i) {}
    if (i == 2)
        for (i = 0; i < 2 && McInvPeOf(g_mcInvW[i].task); ++i) {}  // (a free one, or its object is gone)
    if (i == 2) return NULL;
    g_mcInvW[i].task = task;
    InvHold(&g_mcInvW[i].s, m);
    return &g_mcInvW[i].s;
}
static void McInvisible(int on)      // 1 = hidden from here on, 0 = the bits we took go back (exactly those)
{
    int i;
    if (on) McInvPeHold((const BYTE *)MC_I(0xFCE5B0));
    for (i = 0; i < 2 && !on; ++i) InvRelease(&g_mcInvW[i].s, McInvPeOf(g_mcInvW[i].task)), g_mcInvW[i].task = NULL;
    for (i = 0; i < 2; ++i) {
        BYTE *m = i ? MC_WEAP : MC_BODY;
        if (!McPtr(m)) m = NULL;
        if (on) InvHold(&g_mcInv[i], m);
        else InvRelease(&g_mcInv[i], m);
    }
}
// (a kept row needs no McApply first: g_mcPend is not asked, so the first picture after a load is right too)
static int McInvOn(void) { return g_mcV[MC_INVISIBLE] != 0.0f && !g_mcFault && MC_I(0x1236D4C) == 6; }
static int McInvHides(const BYTE *m)  // echo.inc, screenfx.inc
{
    return m && McInvOn() && (m == g_mcInv[0].m || m == g_mcInv[1].m || m == g_mcInvW[0].s.m || m == g_mcInvW[1].s.m);
}
static void McInvTick(void)          // McTick: right before the game's step
{
    if (!McInvOn()) return;
    McInvisible(!InvLend(MC_I(0xFD5C20), g_mcInvSeen));
    if (g_mcInvSeen || !McPlay() || !McInGame() || MC_I(0xFD5A90) == 1 || MC_I(0xFD5A90) == 0x0A) return;  // (Room 302, the crawl: maybe no actor)
    if (++g_mcInvDry == 600)
        LogAnomaly("menu", "Invisible Body: the actors' draw 0052AEB5 is not ours: hidden once a tick only (a new body or weapon may show for a moment)");
}
// A model that is not drawn gets no bones: only the draw (0x55C794) and the shadow (0x55C99F) build the matrices +0xC0. Playable Eileen's watchdog
// reads them: "pose has not changed for 30 ticks", and it made her body anew every few seconds (each time a picture of her, her step cut off).
// So a body we hide is posed as its draw would: by the call that stands at 0x55C794 (the game's, Refined's or Playable Eileen's; cdecl (skeleton, matrices))
#ifndef MC_POSE_SITE
#define MC_POSE_SITE ((const BYTE *)0x55C794)
#endif
static void McInvPose(BYTE *m)
{
    const BYTE *const at = MC_POSE_SITE;
    void *const skel = *(void **)(m + 0xE0);
    float *const mats = *(float **)(m + 0xC0);
    if (*at != 0xE8) {
        static LONG s_q;
        if (LogQuota(&s_q, 1)) LogAnomaly("menu", "Invisible Body: 0055C794 is no call (another mod?): the hidden body is not posed");
        return;
    }
    if (*(void **)(m + INV_FILE) && skel && mats) ((void(__cdecl *)(void *, float *))(at + 5 + *(const int *)(at + 1)))(skel, mats);
}
static void McInvDrop(void)  // after a fault in McInvDraw: what we took goes back, each slot by itself (what faulted may fault again)
{
    int i;
    for (i = 0; i < 4; ++i) {
        __try {
            if (i < 2) {
                BYTE *const m = i ? MC_WEAP : MC_BODY;
                InvRelease(&g_mcInv[i], McPtr(m) ? m : NULL);
            } else {
                InvRelease(&g_mcInvW[i - 2].s, McInvPeOf(g_mcInvW[i - 2].task)), g_mcInvW[i - 2].task = NULL;
            }
        } __except (EXCEPTION_EXECUTE_HANDLER) {
        }
    }
}
static void McInvDraw(const BYTE *task, BYTE *model)  // screenfx.inc ThermDrawFi (0x52AEB5): right before every actor's draw, so before the shadows and our redraws too
{
    const InvSlot *w;
    int i;
    if (!g_mcInvSeen) g_mcInvSeen = 1;
    if (g_mcV[MC_INVISIBLE] == 0.0f || !McInvOn()) return;
    __try {
        McInvisible(1);
        for (i = 0; i < 2; ++i)
            if (model && model == g_mcInv[i].m && (g_mcInv[i].took & 4)) McInvPose(model);  // (hidden by us alone; the game hides it too: no pose, as stock)
        w = McInvPeHold(task);
        if (w && model == w->m && (w->took & 4)) McInvPose(model);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        McInvDrop();  // (the row is off from here on, so no tick would do it)
        g_mcV[MC_INVISIBLE] = 0.0f;
        if (LogQuota(&g_mcQLog, 20)) LogAnomaly("menu", "Invisible Body faulted at the draw: off");
    }
}
static struct { int on, was; } g_mcPic[2];  // Brightness, Contrast: ours is in; the word it replaced
static void McPicture(int i, int allowed)
{
    static const DWORD kWord[2] = { 0x12E3DA0, 0x12E3D9C }, kSet[2] = { 0x55A1D0, 0x55A1A0 }, kLevel[2] = { 0x5212A0, 0x5212C0 },
                       kCfg[2] = { 0x1091AE0, 0x1091AE5 };
    const int v = (int)g_mcV[i ? MC_CONTRAST : MC_BRIGHT];
    if (v > 0 && allowed) {
        const int now = MC_I(kWord[i]);
        if (now != v) {  // first time, or the game's own screen wrote its level
            g_mcPic[i].was = now;
            ((void(__cdecl *)(int))(ULONG_PTR)kSet[i])(v);
        }
        g_mcPic[i].on = 1;
    } else if (g_mcPic[i].on) {
        const int lv = MC_B(kCfg[i]);
        g_mcPic[i].on = 0;
        if (lv >= 1 && lv <= 8) ((void(__cdecl *)(int))(ULONG_PTR)kLevel[i])(lv);
        else ((void(__cdecl *)(int))(ULONG_PTR)kSet[i])(g_mcPic[i].was);
    }
}
static void McPictures(void)
{
    const int ok = MC_I(0x1236D4C) == 6 && !g_mcFault && (!PvFsSpecial(FxCurLook()) || FxCutOff());  // Thermal, Spirit, the night visions: the game's own (v3.102.0: not in a cutscene that Cutscene Filter Off leaves without them)
    if (MC_I(0x1236D4C) == 6 && MC_I(0xFD5C20) == 2 && !MfOpen()) return;  // the game's own menus (its Options show its own levels)
    McPicture(0, ok);
    McPicture(1, ok);
}
static int McFullHealth(float v)  // the live maximum; the save image gets 100 (McStore), so nothing of it is ever saved
{
    if (v == 100.0f) {
        if (g_mcHpOn) {
            g_mcHpOn = 0;
            MC_F(0x10A0F4C) = 100.0f;
            if (MC_F(0x10A0F28) > 100.0f) MC_F(0x10A0F28) = 100.0f;
        }
        return McSetOn(MP_STORE, 0);
    }
    if (v > 100.0f && !McSaveCopyOnce()) return 0;
    if (!McSetOn(MP_STORE, 1)) return 0;
    g_mcHpOn = 1;
    MC_F(0x10A0F4C) = v;
    if (MC_F(0x10A0F28) > v) MC_F(0x10A0F28) = v;
    return 1;
}

// puts a value in force. 1 = done, 0 = refused (the row goes back to neutral), 2 = later (not decided yet)
static int McApply(int id, float v)
{
    const int on = v != kMcSpec[id].def;
    BYTE b[4];
    float f;
    switch (id) {
    case MC_FULL_HEALTH: return McFullHealth(v);
    case MC_TAKEN:
        if (on && !g_pcOn[PC_PACT]) return 0;
        PcDials(McPct(v), g_pcDialDeal);
        return 1;
    case MC_DEALT:
        if (on && !g_ohkOn) return 0;
        PcDials(g_pcDialTake, McPct(v));
        return 1;
    case MC_ATTACK: g_mcAtk = McPct(v); return McSetOn(MP_ATTACK, on);
    case MC_SPEED: g_mcSpd = McPct(v); return 1;  // the Governor's next frame end takes it
    case MC_SIZE:
        if (on) {  // v3.102.0 PEC: + Playable Eileen (was refused)
            const int in = g_r3Pe ? McSizeHook() : g_hyNative ? 1 : g_hyHost == HY_HOST_WAIT ? 2 : HyNativeInstall("Henry's Size");
            if (in != 1) return in;
        }
        g_mcSize = McPct(v);
        return 1;
    case MC_INVISIBLE: if (!on) McInvisible(0); return 1;
    case MC_E_HEALING: return McSetOn(MP_HEAL, on);
    case MC_E_CANDLES: return McSetOn(MP_CANDLE, on);  // v3.102.0 PEC: Playable Eileen has none of its two sites (was refused with her)
    case MC_E_SWORDS: return McSetOn(MP_SWORD, on);
    case MC_NO_STEAL: return McSetOn(MP_STEAL, on);
    case MC_MAG_PISTOL: case MC_MAG_REVOLVER:
        memset(b, (int)v, 4);
        return on ? McDataOn(id == MC_MAG_PISTOL ? MP_MAGP : MP_MAGR, b) : McSetOn(id == MC_MAG_PISTOL ? MP_MAGP : MP_MAGR, 0);
    case MC_RAPID:
        f = McRapid(v);
        return on ? McDataOn(MP_RAPID, &f) : McSetOn(MP_RAPID, 0);
    case MC_STAND: g_mcStand = on; return McSetOn(MP_STAND, on);
    case MC_IGNORE: return !on || g_gateHooks;  // McTick sets g_mcIgnore
    case MC_ENEMY_HP: g_mcEhp = McPct(v); return McSetOn(MP_EHP, on);
    case MC_NO_RUN_ZOOM: return McSetOn(MP_ZOOM, on);
    case MC_GAME_FOG: return McFogApply(!on);
    case MC_NO_TINT: return McSetOn(MP_TINT, on);
    case MC_HER_UNCURSED: return (!on || McSaveCopyOnce()) && McSetOn(MP_CURSE, on);
    case MC_HER_UNHURT: return !on || McSaveCopyOnce();
    case MC_HER_FOLLOWS: return McSetOn(MP_FOLLOW, on);
    }
    return 1;  // MC_KEEP, the picture's two (McPictures)
}
static void McFaulted(const char *where)
{
    int i;
    if (g_mcFault) return;
    g_mcFault = 1;  // (first: every hook half and the speed go neutral by it)
    g_mcIgnore = 0, g_mcStand = 0, g_mcSpd = g_mcAtk = g_mcEhp = g_mcSize = 1.0f;
    for (i = 0; i < MC_N; ++i) {
        if (!kMcSpec[i].key) continue;
        g_mcV[i] = kMcSpec[i].def, g_mcPend[i] = 0;
        __try {
            McApply(i, kMcSpec[i].def);
        } __except (EXCEPTION_EXECUTE_HANDLER) {
        }
    }
    __try {
        McPicture(0, 0), McPicture(1, 0);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
    }
    LogAnomaly("menu", "%s faulted: every new row of the menu is back to normal and off for the session", where);
}

// ---------------------------------------------------------------- the contract: values
static float McGetC(int id)
{
    const BYTE *w;
    switch (id) {
    case MC_MAG_PISTOL: case MC_MAG_REVOLVER:
        return g_mcV[id] > 0.0f ? g_mcV[id] : (float)((int(__cdecl *)(int))0x4F5530)(id == MC_MAG_PISTOL ? 0x10 : 0x11);
    case MC_HEALTH: return MC_F(0x10A0F28);
    case MC_HER_HEALTH: return McHerWork() ? MC_F(0x10A1348) : 0.0f;
    case MC_HER_CURSE: return (w = McHerWork()) != NULL ? *(const float *)(w + 8) * 100.0f : 0.0f;
    case MC_HER_WEAPON:
        if ((w = McHerWork()) == NULL) return 0.0f;
        return McSnap(*(const short *)(w + (w[0x314] == 1 ? 0x292 : 0x290)), 0.0f, 5.0f, 0.0f);  // (an order that waits counts)
    }
    return g_mcV[id];
}
static float McGet(int id)
{
    if (id < 0 || id >= MC_N) return 0.0f;
    __try {
        return McGetC(id);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return 0.0f;
    }
}
static float McMax(int id)
{
    const float v = id == MC_HEALTH ? MC_F(0x10A0F4C) : id == MC_HER_HEALTH ? MC_F(0x10A136C) : 0.0f;
    return id != MC_HEALTH && id != MC_HER_HEALTH ? 0.0f : McFin(v) && v >= 1.0f ? v : 100.0f;
}
static const char *McWhyC(int id)
{
    const BYTE *w;
    if (g_mcFault) return kMcFault;
    if ((id == MC_STAND || id == MC_INVISIBLE) && PaPlaying()) return "Not while you play another being";  // v3.102.0 PLAYAS: it would stand still too | the same two bits of his model
    switch (id) {
    case MC_KEEP: case MC_BRIGHT: case MC_CONTRAST: return NULL;
    case MC_FREEZE_CAM: return "Not possible";  // (the row is not offered: NOTES_M4.md)
    case MC_FULL_HEALTH: return !McInGame() ? kMcNoGame : McSetWhy(MP_STORE);
    case MC_TAKEN: return g_pcOn[PC_PACT] ? NULL : kMcOther;
    case MC_DEALT: return g_ohkOn ? NULL : kMcOther;
    case MC_ATTACK: return McSetWhy(MP_ATTACK);
    case MC_SPEED: return g_rateHooks ? NULL : kMcOther;
    case MC_SIZE:
        if (g_r3Pe ? g_mcSizeBad : !g_hyNative && g_hyNativeTried) return kMcOther;  // v3.102.0 PEC
        if (g_r3Pe ? !g_r3Decided : g_hyHost == HY_HOST_WAIT) return kMcNow;
        return MC_I(0xFD5A90) == 1 ? "Not in Room 302" : NULL;
    case MC_INVISIBLE: return McInGame() ? NULL : kMcNoGame;
    case MC_E_HEALING: return McSetWhy(MP_HEAL);
    case MC_E_CANDLES: return McSetWhy(MP_CANDLE);
    case MC_E_SWORDS: return McSetWhy(MP_SWORD);
    case MC_NO_STEAL: return McSetWhy(MP_STEAL);
    case MC_MAG_PISTOL: return McSetWhy(MP_MAGP);
    case MC_MAG_REVOLVER: return McSetWhy(MP_MAGR);
    case MC_RAPID: return McSetWhy(MP_RAPID);
    case MC_STAND: return g_mcBoss ? kMcBoss : McSetWhy(MP_STAND);
    case MC_IGNORE: return !g_gateHooks ? "Needs the frame rate hooks" : g_mcBoss ? kMcBoss : NULL;
    case MC_ENEMY_HP: return McSetWhy(MP_EHP);
    case MC_NO_RUN_ZOOM: return McSetWhy(MP_ZOOM);
    case MC_GAME_FOG: return McSetWhy(MP_FOG);
    case MC_NO_TINT: return McSetWhy(MP_TINT);
    case MC_HER_UNCURSED: return McSetWhy(MP_CURSE);
    case MC_HER_FOLLOWS: return McSetWhy(MP_FOLLOW);
    case MC_HEALTH: return McInGame() ? NULL : kMcNoGame;
    case MC_HER_UNHURT: case MC_HER_HEALTH: case MC_HER_CURSE: return McHerWork() ? NULL : kMcHer;
    case MC_HER_WEAPON:
        if (MC_I(0xFD5A90) == 9) return kMcHere;
        if ((w = McHerWork()) == NULL) return kMcHer;
        return w[0x314] == 1 || MC_I(0xFD5AA0) || MC_I(0xFD5AA4) || MC_I(0xFD5BB0) ? "She is busy" : NULL;
    }
    return kMcHere;
}
static const char *McWhy(int id)
{
    __try {
        return McWhyC(id);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return kMcNow;
    }
}

static void McWriteKey(int id)
{
    char b[24];
    if (!kMcSpec[id].key || g_iniFallback) return;
    sprintf_s(b, sizeof b, "%d", (int)g_mcV[id]);
    if (!WritePrivateProfileStringA("Menu", kMcSpec[id].key, b, g_iniPath) && LogQuota(&g_mcQLog, 20))
        Log("menu: [Menu] %s could not be saved (error %lu): it holds until the game ends", kMcSpec[id].key, GetLastError());
}
static void McPlain(int id, float v)
{
    BYTE *w;
    float mx = McMax(id), now;
    if (!McFin(v)) return;
    if (id == MC_HEALTH) {
        v = v < 1.0f ? 1.0f : v > mx ? mx : v;
        now = MC_F(0x10A0F28);
        if (v > now) PcHeal(v - now);  // (the game's own heal: its bar and Playable Eileen see it)
        else MC_F(0x10A0F28) = v;
        return;
    }
    if ((w = McHerWork()) == NULL || !McSaveCopyOnce()) return;
    if (id == MC_HER_HEALTH) {
        v = v < 1.0f ? 1.0f : v > mx ? mx : v;
        now = MC_F(0x10A1348);
        if (v > now) ((void(__cdecl *)(float))0x43EB20)(v - now);
        else MC_F(0x10A1348) = v;
    } else if (id == MC_HER_CURSE) {
        *(float *)(w + 8) = v < 0.0f ? 0.0f : v > 100.0f ? 1.0f : v / 100.0f;
    } else if (id == MC_HER_WEAPON) {
        *(short *)(w + 0x292) = (short)McSnap(v, 0.0f, 5.0f, 0.0f);  // the order, then its flag: she takes it herself when she is free
        w[0x314] = 1;
    }
}
static void McaKeep(void);  // v3.91 CHA: menucheat_a.inc: its values too
static void McSetC(int id, float v, int save)
{
    const McSpec *s = &kMcSpec[id];
    int i;
    if (!s->key) {
        if (id != MC_FREEZE_CAM && !McWhy(id)) McPlain(id, v);
        return;
    }
    v = McSnap(v, s->lo, s->hi, s->def);
    if (id == MC_BRIGHT && v > 0.0f && v < 60.0f) v = 60.0f;  // (0 = Game's; darker than that shows nothing)
    if (id == MC_CONTRAST && v > 0.0f && v < 40.0f) v = 40.0f;
    if ((id == MC_MAG_PISTOL || id == MC_MAG_REVOLVER) && v > 0.0f) {  // the game's own number for this difficulty = no patch
        const int d = ((int(__cdecl *)(void))0x4F7640)();
        if (d >= 0 && d < 4 && (int)v == g_mcP[id == MC_MAG_PISTOL ? 17 : 18].stock[d]) v = 0.0f;
    }
    if (v != s->def && McWhy(id)) return;
    g_mcPend[id] = 0;
    if (McApply(id, v) != 1) v = s->def, McApply(id, v);
    g_mcV[id] = v;
    if (id == MC_BRIGHT || id == MC_CONTRAST) McPictures();
    if (!save) return;
    McWriteKey(id);
    if (id == MC_KEEP && v == 1.0f) McaKeep();  // v3.91 CHA
    if (id == MC_KEEP && v == 1.0f)  // from now on they are kept: the ini gets what is in force
        for (i = 0; i < MC_N; ++i)
            if (kMcSpec[i].cheat && (g_mcV[i] != kMcSpec[i].def || GetPrivateProfileIntA("Menu", kMcSpec[i].key, (int)kMcSpec[i].def, g_iniPath) != (UINT)(int)kMcSpec[i].def))
                McWriteKey(i);
}
static void McSet(int id, float v, int save)
{
    if (id < 0 || id >= MC_N || g_mcFault) return;
    __try {
        McSetC(id, v, save);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        McFaulted("a change");
    }
}

// ---------------------------------------------------------------- places
static McQueue g_mcQ;  // the one waiting action
static McPlace g_mcPlace[5], g_mcBack;
static int g_mcPlaceOk[5], g_mcBackOk;
static int McRoomFind(int stage, int room)
{
    int i;
    for (i = 0; i < MF_NROOM && (kMfRoom[i].stage != stage || kMfRoom[i].room != room); ++i) {}
    return i < MF_NROOM ? i : -1;
}
static int McHerePlace(McPlace *p)  // where Henry stands: only a room of the list, only on its floor
{
    p->stage = MC_I(0xFD5A90), p->room = MC_I(0xFD5A94);
    p->x = MC_F(0x10A0F60), p->y = MC_F(0x10A0F64), p->z = MC_F(0x10A0F68), p->yaw = MC_F(0x10A0FC4);
    if (!McPlaceSane(p) || McRoomFind(p->stage, p->room) < 0) return 0;
    if (p->stage != 1) {  // (Room 302 has no falls and No Clip stands still there)
        float q[3], fl;
        q[0] = p->x, q[1] = p->y - 40.0f, q[2] = p->z;
        if (g_ncFlying || !EchoFloorY(q, &fl) || fabsf(fl - p->y) > 50.0f) return 0;
    }
    return 1;
}
static int McPlaceSave(int i)
{
    McPlace p;
    char key[12], b[128];
    if (i < 0 || i >= 5 || g_mcFault) return 0;
    __try {
        if (!McInGame() || MC_I(0xFD5AA0) || MC_I(0xFD5AA4) || MC_I(0xFD5BB0) || MC_I(0xFD5C3C) || MC_I(0x10A1148) || !McHerePlace(&p)) {
            MfSay("This place cannot be kept");
            return 0;
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        McFaulted("Remember Place");
        return 0;
    }
    if (g_mcQ.act == MQ_PLACE_GO && g_mcQ.arg == i) {  // v3.88: a journey that still waits was asked for the old place, not for this one
        Log("menu: dropped: the journey to place %d: the place was kept anew", i + 1);
        memset(&g_mcQ, 0, sizeof g_mcQ);
    }
    g_mcPlace[i] = p, g_mcPlaceOk[i] = 1;
    McPlaceText(&p, b, sizeof b);
    sprintf_s(key, sizeof key, "Place%d", i + 1);
    if (!g_iniFallback && !WritePrivateProfileStringA("Menu", key, b, g_iniPath))
        Log("menu: [Menu] %s could not be saved (error %lu): it holds until the game ends", key, GetLastError());
    return 1;
}
static const char *McPlaceName(int i)
{
    static char s_name[5][96];
    int r;
    if (i < 0 || i >= 5 || !g_mcPlaceOk[i] || (r = McRoomFind(g_mcPlace[i].stage, g_mcPlace[i].room)) < 0) return NULL;
    _snprintf_s(s_name[i], sizeof s_name[i], _TRUNCATE, "%s, %s", kMfWorld[kMfRoom[r].stage], kMfRoom[r].name);
    return s_name[i];
}

// ---------------------------------------------------------------- actions
static const char *g_mcQWhy;  // why the waiting action could not run at the last tick (log)
static McNote g_mcNote;       // v3.88 T: what the screen says about it, the journey under way, the log's quota (lines a session at Log Detail Normal)
static McTrip g_mcTrip;
static LONG g_mcALog;
static int g_mcWaitLines, g_mcBegun;
static int McFlag(int n);
#define MC_LOG(...) do { if (LogQuota(&g_mcALog, 300)) Log(__VA_ARGS__); } while (0)
static int McBeltFull(void) { return ((int(__cdecl *)(void))0x4F57B0)() != 0; }  // read only; with the Toolbelt its own two-page answer
static void McbUnitHold(int hold);        // v3.91 CHB: menucheat_b.inc (Drinks / Ampoules per Find): the list still gives one
static int McbGiveUnit(int id, int unit);  // v3.91 CHB
static const char *McGiveWhy(int arg)
{
    const InvBlock *b = INV_BLOCK;
    int id, i, n, have = 0, freeSlot;
    if (arg < 0 || arg >= MF_NITEM) return kMcHere;
    id = kMfItem[arg].id;
    if (!strcmp(kMfItem[arg].group, "Weapons") && (*(volatile DWORD *)0x13D1AA0 == 1 || *(volatile DWORD *)0x13D1AA0 == 2)) return "Not in One Weapon Mode";
    freeSlot = !McBeltFull();
    if (!freeSlot && id <= 0x0B && g_invStOn) {  // the stack the game would fill: the first one that is not full, page 1, then page 2
        n = g_invTbLive ? 20 : 10;
        for (i = 0; i < n && !have; ++i) {
            const InvEnt *e = i < 10 ? &b->e[i] : &InvP2c(b)[i - 10];
            if (e->id == id && e->count < INV_ST_MAX) have = e->count;
        }
    }
    return McStackRoom(freeSlot, g_invStOn, id >= 1 && id <= 0x0B && id != 8, have, McbGiveUnit(id, ((int(__cdecl *)(int))0x4F5530)(id)), (int)INV_ST_MAX) ? NULL
                                                                                                                                         : "Belt is full";
}
static int McCynthiaTask(void)  // v3.88 T: her own task runs (0x4ED000), or any task of hers once she has joined; not the figure that waits in 2:1
{
    const BYTE *const t = *(const BYTE *const volatile *)0xFD5A50;
    return t && TaskSlotOk(t) && (*(const volatile DWORD *)(t + 0x404) == 0x4ED000 || MC_I(0xFD5BC8));
}
static int McSameRoom(int stage, int room) { return stage == MC_I(0xFD5A90) && room == MC_I(0xFD5A94); }  // v3.88 T: only a move, nobody is made anew
static const char *McGoWhy(int stage, int room)
{
    const int second = ((int(__cdecl *)(void))0x4FC830)() != 0;
    if (McNeverRoom(stage, room) || McRoomFind(stage, room) < 0) return "This room cannot be entered";
    if (McEileenBlocks(MC_I(0xFD5BC4), stage, second)) return "Eileen cannot go there";
    if (McSameRoom(stage, room)) return NULL;
    if (McAsleep(MC_I(0xFD5A90), McFlag)) return "Not before Henry wakes up";  // v3.88 T
    return McCynthiaBlocks(MC_I(0xFD5BC8), McCynthiaTask(), MC_B(0xFCE81A), stage, room, second, McFlag) ? "Cynthia cannot go there" : NULL;  // v3.88 T
}
static const char *McActWhyC(int act, int arg)  // what does not pass by itself: the row is grey
{
    const McPlace *p;
    if (g_mcFault) return kMcFault;
    if (!McInGame()) return kMcNoGame;
    switch (act) {
    case MQ_HEAL: return MC_F(0x10A0F28) >= MC_F(0x10A0F4C) ? "Health is full" : NULL;
    case MQ_CHEST:
        if (!g_extraTick) return kMcHere;
        return pm_can_chest() ? NULL : kMcNow;
    case MQ_GIVE:
        return QsGuardHard(1, 0, 1) ? kMcHere : McGiveWhy(arg);
    case MQ_TRAVEL:
        if (arg < 0 || arg >= MF_NROOM) return kMcHere;
        if (QsGuardHard(1, 0, 1)) return "Not from here";
        if (kMfRoom[arg].stage == MC_I(0xFD5A90) && kMfRoom[arg].room == MC_I(0xFD5A94)) return "You are here";
        return McGoWhy(kMfRoom[arg].stage, kMfRoom[arg].room);
    case MQ_PLACE_GO: case MQ_BACK:
        if (act == MQ_PLACE_GO && (arg < 0 || arg >= 5 || !g_mcPlaceOk[arg])) return "Empty";
        if (act == MQ_BACK && !g_mcBackOk) return "No journey yet";
        p = act == MQ_BACK ? &g_mcBack : &g_mcPlace[arg];
        if (QsGuardHard(1, 0, 1)) return "Not from here";
        return McGoWhy(p->stage, p->room);
    }
    return kMcHere;
}
static const char *McActWhy(int act, int arg)
{
    __try {
        return McActWhyC(act, arg);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return kMcNow;
    }
}
static int McFlag(int n) { return ((volatile const BYTE *)0x13D80A0)[n >> 3] >> (n & 7) & 1; }  // v3.87 CR2: a story flag
static const char *McActAsk(int act, int arg)
{
    int stage = 0, room = 0, story;  // v3.87 CR2: by the save's story state, and no word of a copy when there is no save file
    if (act == MQ_GIVE) return arg >= 0 && arg < MF_NITEM && kMfItem[arg].ask ? McAskWords(MCK_ITEM, McSaveThere()) : NULL;
    if (act == MQ_TRAVEL && arg >= 0 && arg < MF_NROOM) stage = kMfRoom[arg].stage, room = kMfRoom[arg].room;
    else if (act == MQ_PLACE_GO && arg >= 0 && arg < 5 && g_mcPlaceOk[arg]) stage = g_mcPlace[arg].stage, room = g_mcPlace[arg].room;
    else if (act == MQ_BACK && g_mcBackOk) stage = g_mcBack.stage, room = g_mcBack.room;
    else return NULL;  // v3.88 T: (no place, no journey: grey, and nothing to ask)
    if (McSameRoom(stage, room)) return NULL;  // v3.88 T: a move inside the room does not ask (the user)
    story = McStory(stage, room, McFlag(0x46A), McFlag);
    return McAskWords(stage == 9 ? MCK_END : story == MCS_LAST ? MCK_LAST : story == MCS_EARLY ? MCK_EARLY : MCK_GO, McSaveThere());
}
static int McHeal(void)
{
    const float d = MC_F(0x10A0F4C) - MC_F(0x10A0F28);
    if (McFin(d) && d > 0.0f) PcHeal(d);
    return 1;
}
// v3.88 T: the log's name of an action
static const char *McName(int act, int arg)
{
    static char s[128];
    const McPlace *p = NULL;
    int stage = 0, room = 0, r;
    if (act == MQ_GIVE && arg >= 0 && arg < MF_NITEM) { _snprintf_s(s, sizeof s, _TRUNCATE, "the item \"%s\"", kMfItem[arg].name); return s; }
    if (act == MQ_TRAVEL && arg >= 0 && arg < MF_NROOM) stage = kMfRoom[arg].stage, room = kMfRoom[arg].room;
    else if (act == MQ_PLACE_GO && arg >= 0 && arg < 5 && g_mcPlaceOk[arg]) p = &g_mcPlace[arg];
    else if (act == MQ_BACK && g_mcBackOk) p = &g_mcBack;
    else return act == MQ_CHEST ? "the Storage Chest" : act == MQ_HEAL ? "Heal Now" : act == MQ_BACK ? "the way back" : act == MQ_PLACE_GO ? "an empty place" : "an action";
    if (p) stage = p->stage, room = p->room;
    r = McRoomFind(stage, room);
    _snprintf_s(s, sizeof s, _TRUNCATE, "the %s%s to %d:%d \"%s\"", p && McSameRoom(stage, room) ? "move" : "journey", act == MQ_BACK ? " back" : p ? " to a kept place," : "",
                stage, room, r < 0 ? "?" : kMfRoom[r].name);
    return s;
}
static void McDenied(int act, int arg, const char *why)  // v3.88 T: a press that is refused at once. why NULL = the row's own reason (menu.inc: a press on a grey row)
{
    const char *hard = NULL;
    if (act < MQ_HEAL || act > MQ_BACK) return;
    if (!why && (why = McActWhy(act, arg)) == NULL) return;
    __try {
        if (act != MQ_HEAL && !strcmp(why, "Not from here")) hard = QsGuardHard(1, 0, 1);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
    }
    MC_LOG("menu: refused at the click: %s: %s%s%s (in %d:%d)", McName(act, arg), why, hard ? ": " : "", hard ? hard : "", MC_I(0xFD5A90), MC_I(0xFD5A94));
}
static int McAct(int act, int arg, int amount)
{
    const char *why = McActWhy(act, arg);
    if (act == MQ_NONE || why) {
        if (why) MfSay(why), McDenied(act, arg, why);
        return 0;
    }
    if (act == MQ_HEAL) {
        __try {
            return McHeal();
        } __except (EXCEPTION_EXECUTE_HANDLER) {
            McFaulted("Heal Now");
            return 0;
        }
    }
    if ((act == MQ_GIVE ? kMfItem[arg].ask : act != MQ_CHEST) && !McSaveCopyOnce()) return 0;  // v3.87 CR2: the copy exists before anything is queued
    if (!McqPut(&g_mcQ, act, arg, act == MQ_GIVE ? amount : 1, MC_I(0xFD5A90), MC_I(0xFD5A94), GetTickCount())) {
        MfSay("One thing at a time");
        McDenied(act, arg, "another action waits");
        return 0;
    }
    g_mcQWhy = NULL;
    memset(&g_mcNote, 0, sizeof g_mcNote), g_mcWaitLines = g_mcBegun = 0;  // v3.88 T
    MC_LOG("menu: asked: %s x%d (in %d:%d); it runs when the menu has closed", McName(act, arg), g_mcQ.left, g_mcQ.stage, g_mcQ.room);
    return 1;
}
// every guard again, on the tick the action runs on (the menu is closed): NULL = now
static const char *McReady(int act, int arg)
{
    const char *why;
    if ((why = QsGuardHard(1, 0, 0)) != NULL || (why = QsGuardPassing()) != NULL) return why;
    if ((why = McActWhyC(act, arg)) != NULL) return why;  // v3.88 T: after the two above: they name the reason, this one only says "Not from here"
    if (!InvIdle() || InvPending()) return "the belt is busy";
    if (act == MQ_CHEST) return NULL;
    if (!McHenryFree(MC_I(0x10A1134), MC_I(0x10A1140), MC_I(0x10A1148), MC_I(0x10A12D0), MC_I(0x10A1E84))) return "You are busy now";
    if (act == MQ_GIVE) return NULL;
    if (MC_I(0xFD5C20) || MC_W(0xFD19A0) || MC_I(0xFD5AA0) || MC_I(0xFD5AA4) || MC_I(0xFD5BB0) || MC_I(0xFD5C3C) || MC_I(0x10A1C34) == 0x0A)
        return "a door or a scene is on";
    return NULL;
}
static int McGive(int arg)
{
    const MfItem *it = &kMfItem[arg];
    if (it->ask && !McSaveCopyOnce()) return 0;
    if (it->id <= 0x0B) {
        ((void(__cdecl *)(int))0x4F69A0)(it->id);  // "seen before": no big first-time picture (these pickups stay in their rooms all the same)
        ((void(__cdecl *)(int))0x516D20)(it->id);
        return 1;
    }
    if (((int(__cdecl *)(int))0x4F5900)(it->id)) {  // (no mark as found: the real one stays in its room)
        MfSay("Belt is full");
        return 0;
    }
    ((void(__cdecl *)(void))0x514A90)();  // v3.88 T: a hidden item bar shows itself (0x516D20 does it by itself): the player sees what came
    return 1;
}
static int McGo(int stage, int room, int door, const McPlace *at)  // at NULL = through the room's own entrance
{
    static __declspec(align(16)) float pos[4];
    const int here = MC_I(0xFD5A90), same = stage == here;
    McPlace back;
    const int backOk = McHerePlace(&back);
    const char *why;
    if (!McSaveCopyOnce()) return 0;
    if ((why = McGoWhy(stage, room)) != NULL) {  // v3.88 T: the last word stands right before the game is asked for the room
        MfSay(why);
        MC_LOG("menu: refused at the room change: %d:%d: %s", stage, room, why);
        return 0;
    }
    if (at) pos[0] = at->x, pos[1] = at->y, pos[2] = at->z, pos[3] = 1.0f;
    if (at && same && room == MC_I(0xFD5A94)) {  // the same room: only a move
        ((void(__cdecl *)(float *, int))0x52CDA0)(pos, 0);
        ((void(__cdecl *)(float, int))0x52CDF0)(at->yaw, 0);
        if (stage == 1) ((void(__cdecl *)(float))0x4D3790)(at->yaw);
    } else {
        ((void(__cdecl *)(void))0x449E40)();  // Eileen comes along (nothing without her)
        if (!at) {
            if (!same) {
                MC_I(0xFD5AA0) = stage;
                ((void(__cdecl *)(int))0x56BE50)(1);  // the music stops first: loud music could crash a change of world
            }
            ((void(__cdecl *)(int, int))0x4F7220)(room, door);
        } else {
            if (same) ((void(__cdecl *)(int))0x4F7180)(room);
            else {
                ((void(__cdecl *)(int))0x56BE50)(1);
                ((void(__cdecl *)(int, int))0x4F72B0)(stage, room);
            }
            ((void(__cdecl *)(float *, float))0x52CEE0)(pos, at->yaw);  // after the request, which writes the same place
        }
        ((void(__cdecl *)(void))0x52CF60)();  // v3.104.0: PlayerNoDamageOn, one frame before the game's own (0x4F0260): a death in between clears the room asked for (0x4F7370), and room 0 crashes at 0x41D68D
    }
    if (backOk) g_mcBack = back, g_mcBackOk = 1;
    if (!McSameRoom(stage, room)) {  // v3.88 T: until it has arrived
        g_mcTrip.on = 1, g_mcTrip.stage = stage, g_mcTrip.room = room, g_mcTrip.fromStage = here, g_mcTrip.fromRoom = MC_I(0xFD5A94);
        g_mcTrip.t0 = GetTickCount();
    }
    if (McSameRoom(stage, room)) MC_LOG("menu: moved inside %d:%d", stage, room);
    else MC_LOG("menu: journey from %d:%d to %d:%d (%s, door %02X; Eileen %d, Cynthia %d)", here, MC_I(0xFD5A94), stage, room, at ? "a place" : "its entrance", door & 0xFF,
           MC_I(0xFD5BC4), MC_I(0xFD5BC8));
    return 1;
}
static int McRun(int act, int arg)
{
    if (act == MQ_CHEST) {
        ch_request = 1;  // the Extra Menu's own way (extramenu.inc ch_open: its guards again)
        return 1;
    }
    if (act == MQ_GIVE) {
        int ok;
        McbUnitHold(1), ok = McGive(arg), McbUnitHold(0);  // v3.91 CHB
        return ok;
    }
    if (act == MQ_TRAVEL) {
        const MfRoom *r = &kMfRoom[arg];
        McPlace p;
        p.stage = r->stage, p.room = r->room, p.x = r->pos[0], p.y = r->pos[1], p.z = r->pos[2], p.yaw = r->yaw;
        return McGo(r->stage, r->room, r->door, r->fixed ? &p : NULL);
    }
    if (act == MQ_PLACE_GO || act == MQ_BACK) {
        const McPlace p = act == MQ_BACK ? g_mcBack : g_mcPlace[arg];
        return McGo(p.stage, p.room, 0xFF, &p);
    }
    return 0;
}
static void McTripTick(void)  // v3.88 T: did the journey arrive
{
    const int stage = MC_I(0xFD5A90), room = MC_I(0xFD5A94);
    const unsigned long now = GetTickCount();
    const float sec = (float)(now - g_mcTrip.t0) * 0.001f;
    switch (McTripStep(&g_mcTrip, stage, room, MC_I(0xFD5AA0) || MC_I(0xFD5AA4), now)) {
    case MCT_HERE: MC_LOG("menu: arrived in %d:%d after %.1f s (Eileen %d, Cynthia %d)", stage, room, sec, MC_I(0xFD5BC4), MC_I(0xFD5BC8)); break;
    case MCT_ELSEWHERE: MC_LOG("menu: the journey to %d:%d ended in %d:%d after %.1f s", g_mcTrip.stage, g_mcTrip.room, stage, room, sec); break;
    case MCT_LATE: LogAnomaly("menu", "the journey to %d:%d has not arrived after %.0f s (in %d:%d, asked for %d:%d)", g_mcTrip.stage, g_mcTrip.room, sec, stage, room,
                              MC_I(0xFD5AA0), MC_I(0xFD5AA4)); break;
    }
}
static void McDropped(const char *why, float sec)  // v3.88 T: said once, and the words that decide it in the log
{
    char line[64];
    McWhyLine(why, 1, line, sizeof line);
    MfSay(line);
    MC_LOG("menu: dropped: %s: %s, after %.1f s (bar %d / %d, toolbelt %ld / %ld, stacks %ld / %ld, Henry %d %d %d %d %d, phase %d, menu %d, door %d, scene %d, frozen %d, Cynthia %d, "
           "flags 12E %d 130 %d 14A %d 14B %d)", McName(g_mcQ.act, g_mcQ.arg), why, sec, MC_I(0x108EC8C), MC_I(0x108EC98), g_invTbSet, g_invTbLive, g_invStSet, g_invStOn,
           MC_I(0x10A1134), MC_I(0x10A1140), MC_I(0x10A1148), MC_I(0x10A12D0), MC_I(0x10A1E84), MC_I(0xFD5C20), MC_I(0x107BF54), MC_I(0xFD5C3C), MC_W(0xFD19A0), MC_I(0x10A1914),
           MC_I(0xFD5BC8), McFlag(0x12E), McFlag(0x130), McFlag(0x14A), McFlag(0x14B));
}
static void McWaits(const char *why, unsigned long now)  // v3.88 T: the reason on the screen, and each new one in the log
{
    char line[64];
    const char *say;
    if (g_mcBegun && now - g_mcQ.since < 2000) return;  // (between two pieces of one gift the item bar moves: nothing to say)
    if ((!g_mcQWhy || strcmp(why, g_mcQWhy)) && g_mcWaitLines++ < 6) MC_LOG("menu: waiting: %s: %s", McName(g_mcQ.act, g_mcQ.arg), why);
    McWhyLine(why, 0, line, sizeof line);
    if ((say = McNoteStep(&g_mcNote, line, now - g_mcQ.since, now)) != NULL) MfSay(say);
}
static void McQueueTick(void)
{
    int s, open;
    if (g_mcFault) return;
    __try {
        const unsigned long now = GetTickCount();
        const char *why;
        McTripTick();
        if (!g_mcQ.act) return;
        open = MfOpen() ? 1 : MC_I(0x107BF54) || MC_I(0x107BF58) ? 2 : 0;  // v3.88 T: 2 = the pause, the chest, a message: the clock stands
        if (g_qsLoading || MC_I(0xFD5A74) || MC_I(0x1236D4C) != 6) why = "another game is loading";  // (nothing asked for in one game runs in the next)
        else why = open == 1 ? "the menu is open" : open ? "a menu or overlay is open" : McReady(g_mcQ.act, g_mcQ.arg);
        s = McqStep(&g_mcQ, open, !why ? 1 : McWhyEnds(why) ? -1 : 0, MC_I(0xFD5A90), MC_I(0xFD5A94), now);
        if (s == MCQ_WAIT) {
            if (!open) McWaits(why, now), g_mcQWhy = why;
        } else if (s == MCQ_RUN) {
            const int act = g_mcQ.act, arg = g_mcQ.arg, said = g_mcNote.up[0] != 0;
            int ok;
            if (!g_mcBegun++) MC_LOG("menu: started: %s, %.1f s after the menu had closed", McName(act, arg), (float)(now - g_mcQ.since) * 0.001f);
            g_mcNote.up[0] = 0;
            ok = McRun(act, arg);
            if (ok && said) MfSay(act == MQ_GIVE ? "Here it is" : act == MQ_CHEST ? "The chest opens" : "On the way");  // (instead of "Waiting: ...")
            McqDone(&g_mcQ, ok, now);
        } else {
            McDropped(s == MCQ_MOVED ? "another room" : why ? why : "?", (float)(now - g_mcQ.since) * 0.001f);
            memset(&g_mcQ, 0, sizeof g_mcQ);
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        memset(&g_mcQ, 0, sizeof g_mcQ);
        McFaulted("a waiting action");
    }
}

// ---------------------------------------------------------------- start and tick
static void McLoad(void)
{
    char key[12], b[128];
    int i, keep;
    for (i = 0; i < MC_N; ++i) g_mcV[i] = kMcSpec[i].def, g_mcPend[i] = 0;
    g_mcLoaded = 1;
    if (g_iniFallback) return;
    keep = GetPrivateProfileIntA("Menu", "KeepCheats", 0, g_iniPath) == 1 && GetPrivateProfileIntA("Menu", "Enabled", 1, g_iniPath);  // v3.115.0 X2: with the menu off no cheat is kept (Invisible Body worked without a tick)
    for (i = 0; i < MC_N; ++i) {
        const McSpec *s = &kMcSpec[i];
        char *end;
        double v;
        if (!s->key || (s->cheat && !keep)) continue;
        if (!GetPrivateProfileStringA("Menu", s->key, "", b, sizeof b, g_iniPath)) continue;  // (no key is added: an ini without [Menu] stays as it is)
        v = strtod(b, &end);
        if (end == b || *end) {
            Log("menu: [Menu] %s=%s is not a number: not used", s->key, b);
            continue;
        }
        g_mcV[i] = McSnap((float)v, s->lo, s->hi, s->def);
        if (i == MC_BRIGHT && g_mcV[i] > 0.0f && g_mcV[i] < 60.0f) g_mcV[i] = 60.0f;
        if (i == MC_CONTRAST && g_mcV[i] > 0.0f && g_mcV[i] < 40.0f) g_mcV[i] = 40.0f;
        if (s->cheat && g_mcV[i] != s->def) g_mcPend[i] = 1, g_mcAnyPend = 1;
    }
    for (i = 0; i < 5; ++i) {
        sprintf_s(key, sizeof key, "Place%d", i + 1);
        if (!GetPrivateProfileStringA("Menu", key, "", b, sizeof b, g_iniPath)) continue;
        g_mcPlaceOk[i] = McPlaceParse(b, &g_mcPlace[i]) && McRoomFind(g_mcPlace[i].stage, g_mcPlace[i].room) >= 0;
        if (!g_mcPlaceOk[i]) Log("menu: [Menu] %s=%s is no place the game can load: shown as empty", key, b);
    }
}
static void McInstall(void)  // Init: nothing is written here; the bytes are only looked at (after every other install)
{
    int s, bad = 0;
    McPatchCall(&g_mcP[5], 0xE9, (DWORD)(ULONG_PTR)McAtkStart);
    McPatchCall(&g_mcP[6], 0xE8, (DWORD)(ULONG_PTR)McAtkTick);
    McPatchCall(&g_mcP[7], 0xE8, (DWORD)(ULONG_PTR)McAtkTick);
    McPatchCall(&g_mcP[8], 0xE8, (DWORD)(ULONG_PTR)McGroup);
    McPatchCall(&g_mcP[10], 0xE9, (DWORD)(ULONG_PTR)McFogSet);
    McPatchCall(&g_mcP[15], 0xE8, (DWORD)(ULONG_PTR)McEhpStub);
    McPatchCall(&g_mcP[16], 0xE8, (DWORD)(ULONG_PTR)McStore);
    for (s = 0; s < MP_N; ++s)
        if (McSetState(s) != MCP_STOCK) ++bad, Log("menu: %s: %08lX holds other bytes (another mod?): its row is grey", kMcSetName[s], g_mcP[kMcSet[s][0]].va);
    g_mcInstalled = 1;
    LogV("menu: %d of %d patch sets of the new rows can go in; none is in yet", MP_N - bad, MP_N);
}
static void McTickC(void)
{
    static int s_key;
    const int play = McPlay(), key = MC_I(0xFD5A90) << 16 | (MC_I(0xFD5A94) & 0xFFFF);
    int i;
    if (key != s_key) s_key = key, g_mcRoomTicks = 0;
    else if (play && g_mcRoomTicks < 1000) ++g_mcRoomTicks;
    if (McInGame() && (g_mcV[MC_STAND] != 0.0f || g_mcV[MC_IGNORE] != 0.0f || MfOpen())) {  // (the open menu greys the two rows by it)
        int boss = 0;
        EnmListCount(&boss);
        g_mcBoss = boss || MC_I(0xFD5A90) == 9 || key == (11 << 16 | 7);
    } else {
        g_mcBoss = 0;
    }
    if (play && McInGame()) {
        if (g_mcAnyPend) {
            g_mcAnyPend = 0;
            for (i = 0; i < MC_N; ++i)
                if (g_mcPend[i]) {
                    const int r = McApply(i, g_mcV[i]);
                    if (r == 2) { g_mcAnyPend = 1; continue; }
                    g_mcPend[i] = 0;
                    if (!r) {
                        Log("menu: [Menu] %s=%d was kept but cannot be used now: off", kMcSpec[i].key, (int)g_mcV[i]);
                        g_mcV[i] = kMcSpec[i].def;
                        McApply(i, g_mcV[i]);
                    }
                }
        }
        g_mcIgnore = g_mcV[MC_IGNORE] != 0.0f && !g_mcPend[MC_IGNORE] && !g_mcBoss;
        if (g_mcHpOn && MC_F(0x10A0F4C) != g_mcV[MC_FULL_HEALTH]) {  // a load brought 100 back
            MC_F(0x10A0F4C) = g_mcV[MC_FULL_HEALTH];
            MC_F(0x10A0F28) = McHpFit(MC_F(0x10A0F28), g_mcV[MC_FULL_HEALTH]);  // v3.87 CR2: below 100 the health came back above it
        }
        if (g_mcV[MC_HER_UNHURT] != 0.0f && !g_mcPend[MC_HER_UNHURT] && McHerWork()) {
            const float mx = McMax(MC_HER_HEALTH);
            if (MC_F(0x10A1348) < mx) MC_F(0x10A1348) = mx;
        }
    } else {
        g_mcIgnore = 0;
    }
    McInvTick();  // v3.90 BODY
    if (g_mcV[MC_BRIGHT] > 0.0f || g_mcV[MC_CONTRAST] > 0.0f || g_mcPic[0].on || g_mcPic[1].on) McPictures();
}
static void McbTick(void);  // v3.91 CHB: menucheat_b.inc (own __try and fault switch)
static void McTick(void)
{
    McbTick();  // v3.91 CHB
    if (g_mcFault || !g_mcLoaded || !g_mcInstalled) return;
    __try {
        McTickC();
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        McFaulted("the tick");
    }
}
