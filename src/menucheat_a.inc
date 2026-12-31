// menucheat_a.inc: v3.91 CHA: five more cheats for the floating menu: Hold to Fire, Hit Each Other, Enemy Size, Defeat All, Game Cam Distance.
// Included right after menucheat.inc (its helpers and rules: neutral = the game's own bytes, all or none, a foreign byte = the row is grey, a fault =
// everything here back to normal and off for the session). Rules, stubs, table: menucheat_a_sim.h. Everything runs on the game thread.
// Rows: McaGet / McaSet / McaWhy (MCA_*), McaActWhy / McaActAsk / McaAct (MCAQ_DEFEAT), the shapes of menu_fwd.h.
#define MCA_READY_HELD 0x10A1A50
static volatile float g_mcaCam = 1.0f;
static const DWORD g_mcaFireBack = 0x52FB02;
static void __cdecl McaFire(void);
#include "menucheat_a_sim.h"

static const McSpec kMcaSpec[MCA_N] = { { "HoldToFire", 0, 1, 0, 1 }, { "HitEachOther", 0, 1, 0, 1 }, { "EnemySize", 50, 200, 100, 1 }, { "GameCamDistance", 30, 400, 100, 1 } };
static const char *const kMcaName[MCAP_N] = { "hold to fire", "enemies hit each other", "the game cameras' distance" };
static float g_mcaV[MCA_N] = { 0, 0, 100, 100 };
static unsigned char g_mcaPend[MCA_N], g_mcaListed[MCAP_ALL], g_mcaSaid[MCAP_N];
static int g_mcaReady, g_mcaBoss;
static volatile int g_mcaFault;
static LONG g_mcaLog;
#define MCA_LOG(...) do { if (LogQuota(&g_mcaLog, 60)) Log(__VA_ARGS__); } while (0)

// ---------------------------------------------------------------- the patches
static int McaWr(unsigned long va, const unsigned char *b, int n)  // as McWr, with this table's own list
{
    int i;
    for (i = 0; i < MCAP_ALL && g_mcaP[i].va != va; ++i) {}
    if (i < MCAP_ALL && !g_mcaListed[i]) {
        if (!Poke(va, b, n)) return 0;
        g_mcaListed[i] = 1;
    } else {
        RateWrite(va, b, n);
    }
    return !memcmp((const void *)(ULONG_PTR)va, b, (size_t)n);
}
static int McaState(int s) { return McPatchState(&g_mcaP[kMcaSet[s][0]], kMcaSet[s][1], McRd); }
static int McaOn(int s, int on)
{
    const int st = McaState(s);
    if (st == (on ? MCP_OURS : MCP_STOCK)) return 1;
    if (!McPatchSwitch(&g_mcaP[kMcaSet[s][0]], kMcaSet[s][1], on, McRd, McaWr)) {
        MCA_LOG("menu: %s: %08lX %s: %s", kMcaName[s], g_mcaP[kMcaSet[s][0]].va, st == MCP_FOREIGN ? "holds other bytes (another mod?)" : "could not be written",
                on ? "stays off" : "left as it is");
        return 0;
    }
    if (!g_mcaSaid[s]) {
        g_mcaSaid[s] = 1;
        LogV("menu: %s: in at %08lX (%d site(s)); the game's bytes come back when it is turned off", kMcaName[s], g_mcaP[kMcaSet[s][0]].va, kMcaSet[s][1]);
    }
    return 1;
}

// ---------------------------------------------------------------- the enemy list (head 0xFCEFC0, the next one at work +0x2C): every pointer looked at first
#include "playas_me.h"  // v3.102.0 PLAYAS
typedef struct { BYTE *task, *work; float *hp; int type, variant, state, mode, modeOk; } McaBeing;
#define MCA_LIST 300
static McaBeing g_mcaB[MCA_LIST];
static int McaList(void)
{
    BYTE *t = *(BYTE *volatile *)0xFCEFC0;
    int n = 0, guard;
    for (guard = 0; guard < MCA_LIST && t; ++guard) {
        McaBeing *b = &g_mcaB[n];
        const BYTE *pr;
        if (!TaskSlotOk(t)) {
            MCA_LOG("menu: the enemy list holds %p, no task: read up to there", t);
            break;
        }
        b->work = *(BYTE **)(t + 0x408);
        if (!McPtr(b->work)) break;
        b->task = t;
        b->type = *(const int *)(b->work + 0x20), b->variant = *(const int *)(b->work + 0x40), b->state = *(const int *)(b->work + 0x3C);
        b->hp = *(float **)(b->work + 0x34);
        if (!McPtr(b->hp)) b->hp = NULL;
        pr = *(const BYTE *const *)(t + 0x41C);
        b->modeOk = McPtr(pr), b->mode = b->modeOk ? *(const int *)(pr + 0x40) : 0;
        t = *(BYTE **)(b->work + 0x2C);
        ++n;
    }
    return n;
}
static int McaBossHere(int n)
{
    const int stage = MC_I(0xFD5A90);
    int i;
    if (stage == 9 || (stage == 11 && MC_I(0xFD5A94) == 7)) return 1;
    for (i = 0; i < n; ++i)
        if (g_mcaB[i].type == 0x10 || McaWallBoss(g_mcaB[i].type, g_mcaB[i].mode, g_mcaB[i].modeOk)) return 1;
    return 0;
}

// ---------------------------------------------------------------- Hold to Fire: the hook's C half (0x52FAFC, the input of the tick is being built)
static McaFireS g_mcaFire;
static volatile int g_mcaFireBad;
static void __cdecl McaFire(void)
{
    __try {
        if (g_mcaFault || g_mcaV[MCA_FIRE] == 0.0f) return;
        MC_I(0x10A1A34) = McaFireStep(&g_mcaFire, MC_I(0x10A1164), MC_I(0x10A1134), MC_I(0x10A1A54), MC_I(0x10A1A58), MC_I(0x10A1A34));
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        g_mcaV[MCA_FIRE] = 0.0f, g_mcaFireBad = 1;  // (the next tick takes the hook out and says so)
    }
}

// ---------------------------------------------------------------- Enemy Size
static McaSize g_mcaSz[MCA_LIST];
static int g_mcaSzN, g_mcaSzStage, g_mcaSzRoom;  // slots in use, packed; the room they were met in
// The game multiplies a body's shapes by the size only where it sets them; most kinds do that once, at their making. So the shapes go along here,
// by the same rule: radius (kind 2) or half sides (kind 5), in the bone's own block (+0x50) when the shape hangs on a bone.
static void McaShapes(McaSize *s, BYTE *w, int byGame, float k)
{
    const float old = s->k > 0.0f ? s->k : 1.0f;
    BYTE *mv = *(BYTE **)(w + 0x38);
    int i, j, n;
    s->k = k;
    if (!McPtr(mv)) return;
    n = mv[0x3C];
    for (i = 0; i < n && i < 6; ++i) {
        BYTE *sh = *(BYTE **)(mv + 0x24 + 4 * i), *at;
        float *f, m;
        if (!McPtr(sh) || !HpShapeInPool(sh)) continue;
        at = *(void **)(sh + 0xA8) ? sh + 0x50 : sh;
        if (sh[0xA0] == 2) f = (float *)(at + 0x10);
        else if (sh[0xA0] == 5 && at != sh) f = (float *)(at + 0x40);
        else continue;
        m = McaShapeMul(byGame, s->shape[i] == *f, k, old);
        if (!McFin(*f) || !McFin(m) || m <= 0.0f) continue;
        if (sh[0xA0] == 2 && i == *(const int *)(mv + 0x94) && m > 1.0f) *(float *)(mv + 0x7C) += *f * m - *f;  // (0x451320 notes a growth there)
        for (j = 0; j < (sh[0xA0] == 5 ? 3 : 1); ++j) f[j] *= m;
        s->shape[i] = *f;
    }
}
static void McaSizeOne(McaSize *s, McaBeing *b, float k)
{
    const float cur = *(const float *)(b->work + 0x60);
    const int byGame = s->wrote != cur;
    float to;
    if (!McaSizeStep(s, cur, k, &to)) return;
    ((void(__cdecl *)(BYTE *, float))0x45B980)(b->task, to);
    McaShapes(s, b->work, byGame, to / s->natural);
    if (to == 1.0f && McPtr(*(void **)(b->work + 0x30))) {  // at exactly 1 the game no longer touches the bones' scale: taken off here, as it does itself
        void *an = ((void *(__cdecl *)(BYTE *))0x45CC10)(b->task);
        if (McPtr(an)) ((void(__cdecl *)(void *, float))0x44DEF0)(an, 1.0f);
    }
}
static void McaSizes(int n)
{
    const float k = McPct(g_mcaV[MCA_ESIZE]);
    int i, j;
    if (MC_I(0xFD5A90) != g_mcaSzStage || MC_I(0xFD5A94) != g_mcaSzRoom) g_mcaSzN = 0, g_mcaSzStage = MC_I(0xFD5A90), g_mcaSzRoom = MC_I(0xFD5A94);  // another room: new beings, maybe in the same places
    for (j = 0; j < g_mcaSzN; ++j) g_mcaSz[j].seen = 0;
    for (i = 0; i < n; ++i) {
        McaBeing *b = &g_mcaB[i];
        const float kb = PaIsMe(b->task) ? 1.0f : k;  // v3.102.0 PLAYAS: the player has its own size
        for (j = 0; j < g_mcaSzN && (g_mcaSz[j].task != b->task || g_mcaSz[j].work != b->work || g_mcaSz[j].type != b->type); ++j) {}
        if (j == g_mcaSzN) {
            if (kb == 1.0f || j >= MCA_LIST || !McaSizeKind(b->type, b->mode, b->modeOk) || !McaSizeState(b->state)) continue;
            memset(&g_mcaSz[j], 0, sizeof g_mcaSz[j]);
            g_mcaSz[j].task = b->task, g_mcaSz[j].work = b->work, g_mcaSz[j].type = b->type;
            ++g_mcaSzN;
        }
        g_mcaSz[j].seen = 1;
        if (!McaSizeState(b->state)) continue;                  // (it gets its own size back when it leaves that state, or goes with the room)
        McaSizeOne(&g_mcaSz[j], b, kb);
        if (kb == 1.0f) g_mcaSz[j].seen = 0;                     // its own size again: forgotten
    }
    for (i = j = 0; i < g_mcaSzN; ++i)                          // gone (dead and cleared, another room): forgotten
        if (g_mcaSz[i].seen) g_mcaSz[j++] = g_mcaSz[i];
    g_mcaSzN = j;
}

// ---------------------------------------------------------------- Defeat All
static McaFoe g_mcaF[MCA_LIST];
static int g_mcaFN, g_mcaFell, g_mcaHits, g_mcaFStage, g_mcaFRoom;
static McQueue g_mcaQ;
static int McaTargets(int n, int take)  // how many can fall here; take = note them
{
    int i, k, c = 0;
    for (i = 0; i < n; ++i) {
        const McaBeing *b = &g_mcaB[i];
        if (PaIsMe(b->task)) continue;  // v3.102.0 PLAYAS
        k = McaFellKind(b->type, b->variant, b->mode, b->modeOk);
        if (k == MCF_NOT || !b->hp || !(b->hp[0] > 0.0f) || !(b->hp[1] > 0.0f) || b->state == 0x0B || b->state >= 0x10 || (k == MCF_LIE && b->state == 0x0A)) continue;
        if (take) {
            memset(&g_mcaF[c], 0, sizeof g_mcaF[c]);
            g_mcaF[c].task = b->task, g_mcaF[c].work = b->work, g_mcaF[c].kind = k;
        }
        ++c;
    }
    return c;
}
static int McaHit(const McaBeing *b, int kind)  // a record in the game's own list 0xFCE8B0, as the Echo's hits: past 0x44F605, so Damage Dealt, One-Hit Kill and Life Steal never see it
{
    static EcU32 s_serial;
    EchoHit h;
    BYTE *rec;
    float dx, dz, l;
    if (MC_I(0xFCE8B4) != 0x50) return 0;  // the list is not set up
    memset(&h, 0, sizeof h);
    EchoAim(b->work, h.pos);
    h.pos[3] = 1.0f;
    dx = h.pos[0] - MC_F(0x10A0F60), dz = h.pos[2] - MC_F(0x10A0F68), l = sqrtf(dx * dx + dz * dz);
    if (McFin(l) && l > 1.0f) h.dir[0] = dx / l, h.dir[2] = dz / l;
    else h.dir[0] = 1.0f;
    h.id = MCA_HIT_ID, h.cat = MCA_HIT_CLASS, h.serial = EchoSerial(&s_serial), h.push = 50.0f, h.task = b->task;
    h.dmg = kind == MCF_LIE ? 1.0f : 100000.0f;
    rec = ((BYTE *(__cdecl *)(DWORD))0x550D20)(0xFCE8B0);
    if (!rec) return 0;
    EchoRecFill(rec, &h);
    EchoHpMark((BYTE *)b->hp, h.id);  // (the kill count reads it)
    return 1;
}
static void McaDefeatTick(int n, unsigned long now)
{
    int i, j, left = 0;
    if (!g_mcaFN) return;
    if (MC_I(0xFD5A90) != g_mcaFStage || MC_I(0xFD5A94) != g_mcaFRoom) {
        MCA_LOG("menu: Defeat All ended with the room: %d of %d fell", g_mcaFell, g_mcaFN);
        g_mcaFN = 0;
        return;
    }
    for (j = 0; j < g_mcaFN; ++j) {
        McaFoe *f = &g_mcaF[j];
        const McaBeing *b;
        if (f->done) continue;
        for (i = 0; i < n && (g_mcaB[i].task != f->task || g_mcaB[i].work != f->work); ++i) {}
        if (i == n) { f->done = 1, ++g_mcaFell; continue; }     // gone from the list
        b = &g_mcaB[i];
        if (PaIsMe(b->task)) { f->done = 1; continue; }  // v3.102.0 PLAYAS: it became the player
        ++left;
        if (!DpUpdatesNow(b->task)) continue;                   // at a high rate it only looks at its hits on some ticks
        switch (McaFoeStep(f, b->state, b->hp ? b->hp[0] : 0.0f, now)) {
        case MCAF_FELL: f->done = 1, ++g_mcaFell, --left; break;
        case MCAF_GAVEUP: f->done = 1, --left; break;
        case MCAF_HIT: g_mcaHits += McaHit(b, f->kind); break;
        }
    }
    if (left) return;
    MCA_LOG("menu: Defeat All: %d of %d fell, %d hits", g_mcaFell, g_mcaFN, g_mcaHits);
    g_mcaFN = 0;
}
static const char *McaActWhyC(int act)
{
    if (act != MCAQ_DEFEAT) return kMcHere;
    if (g_mcaFault || g_mcFault) return kMcFault;
    if (!g_mcaReady) return kMcNow;
    if (!McInGame()) return kMcNoGame;
    if (g_mcV[MC_STAND] != 0.0f) return "Not while they stand still";  // (their updates do not run: no hit would be seen)
    if (g_mcaFN) return "They are falling";
    return McaTargets(McaList(), 0) ? NULL : "Nobody here to defeat";
}
static const char *McaActWhy(int act, int arg)
{
    (void)arg;
    __try {
        return McaActWhyC(act);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return kMcNow;
    }
}
static const char *McaActAsk(int act, int arg)
{
    (void)arg;
    return act == MCAQ_DEFEAT ? "Enemies here fall as your kills, not bosses or story ghosts." : NULL;
}
static int McaAct(int act, int arg, int amount)  // 1 = accepted: the row closes the menu (MfCloseSoon), it runs then
{
    const char *why = McaActWhy(act, arg);
    (void)amount;
    if (!why && (g_mcQ.act || !McqPut(&g_mcaQ, act, 0, 1, MC_I(0xFD5A90), MC_I(0xFD5A94), GetTickCount()))) why = "One thing at a time";
    if (why) {
        MfSay(why);
        MCA_LOG("menu: refused at the click: Defeat All: %s (in %d:%d)", why, MC_I(0xFD5A90), MC_I(0xFD5A94));
        return 0;
    }
    return 1;
}
static const char *McaNotNow(void)  // what must be over first; NULL = now
{
    if (MC_I(0xFD5AA0) || MC_I(0xFD5AA4)) return "the room is changing";
    if (MC_I(0xFD5BB0) || MC_I(0xFD5BB4) || MC_I(0xFD5BB8)) return "the game is ending";
    if (MC_I(0xFD5C20) || MC_I(0xFD5C28) || MC_I(0xFD5C3C) || MC_I(0x10A1914)) return "a scene or a door is busy";
    return NULL;
}
static void McaQueue(void)
{
    const unsigned long now = GetTickCount();
    const char *why;
    int open, n;
    if (!g_mcaQ.act) return;
    open = MfOpen() ? 1 : MC_I(0x107BF54) || MC_I(0x107BF58) ? 2 : 0;
    why = McaNotNow();
    switch (McqStep(&g_mcaQ, open, g_qsLoading || MC_I(0xFD5A74) || !McInGame() ? -1 : !why && McPlay(), MC_I(0xFD5A90), MC_I(0xFD5A94), now)) {
    case MCQ_WAIT: case MCQ_IDLE: return;
    case MCQ_RUN:
        n = McaTargets(McaList(), 1);
        g_mcaFN = n, g_mcaFell = g_mcaHits = 0, g_mcaFStage = MC_I(0xFD5A90), g_mcaFRoom = MC_I(0xFD5A94);
        MCA_LOG("menu: Defeat All: %d in %d:%d", n, g_mcaFStage, g_mcaFRoom);
        MfSay(n ? "Everybody falls" : "Nobody here to defeat");
        break;
    default:
        MCA_LOG("menu: dropped: Defeat All: %s", why ? why : "another room, a load, or too late");
        MfSay("Not right now");
        break;
    }
    memset(&g_mcaQ, 0, sizeof g_mcaQ);
}

// ---------------------------------------------------------------- the values
static int McaApply(int id, float v)  // 1 = done, 0 = refused
{
    const int on = v != kMcaSpec[id].def;
    switch (id) {
    case MCA_FIRE: memset(&g_mcaFire, 0, sizeof g_mcaFire); return McaOn(MCAP_FIRE, on);
    case MCA_HITEACH: return McaOn(MCAP_HITEACH, on && !g_mcaBoss);
    case MCA_CAMDIST: g_mcaCam = McPct(v); return McaOn(MCAP_CAM, on);
    }
    return 1;  // MCA_ESIZE: the next play tick
}
static void McaFaulted(const char *where, unsigned long code)
{
    int i;
    if (g_mcaFault) return;
    g_mcaFault = 1, g_mcaCam = 1.0f;
    memset(&g_mcaQ, 0, sizeof g_mcaQ);
    g_mcaFN = 0;
    for (i = 0; i < MCA_N; ++i) g_mcaV[i] = kMcaSpec[i].def, g_mcaPend[i] = 0;
    for (i = 0; i < MCAP_N; ++i) {
        __try {
            McaOn(i, 0);
        } __except (EXCEPTION_EXECUTE_HANDLER) {
        }
    }
    __try {
        McaSizes(McaList());  // their own sizes back
    } __except (EXCEPTION_EXECUTE_HANDLER) {
    }
    g_mcaSzN = 0;
    LogAnomaly("menu", "%s faulted (code %08lX): Hold to Fire, Hit Each Other, Enemy Size, Defeat All and Game Cam Distance are back to normal and off for the session", where, code);
}
static const char *McaWhy(int id)
{
    static const signed char kSet[MCA_N] = { MCAP_FIRE, MCAP_HITEACH, -1, MCAP_CAM };
    if (id < 0 || id >= MCA_N) return kMcHere;
    if (g_mcaFault) return kMcFault;
    if (!g_mcaReady) return kMcNow;
    if (kSet[id] >= 0 && McaState(kSet[id]) == MCP_FOREIGN) return kMcOther;
    if (id == MCA_CAMDIST && g_cam.on) return "Only for the game's cameras.";
    if (id == MCA_HITEACH && PaMeNow()) return "Not while you play another being";  // v3.102.0 PLAYAS
    if (id == MCA_HITEACH && g_mcaBoss) return kMcBoss;
    return NULL;
}
static float McaGet(int id) { return id < 0 || id >= MCA_N ? 0.0f : g_mcaV[id]; }
static void McaWriteKey(int id)
{
    char b[24];
    if (g_iniFallback) return;
    sprintf_s(b, sizeof b, "%d", (int)g_mcaV[id]);
    if (!WritePrivateProfileStringA("Menu", kMcaSpec[id].key, b, g_iniPath))
        MCA_LOG("menu: [Menu] %s could not be saved (error %lu): it holds until the game ends", kMcaSpec[id].key, GetLastError());
}
static void McaKeep(void)  // Keep Cheats was turned on (menucheat.inc McSetC): the ini gets what is in force
{
    int i;
    for (i = 0; i < MCA_N; ++i)
        if (g_mcaV[i] != kMcaSpec[i].def || GetPrivateProfileIntA("Menu", kMcaSpec[i].key, (int)kMcaSpec[i].def, g_iniPath) != (UINT)(int)kMcaSpec[i].def) McaWriteKey(i);
}
static void McaSet(int id, float v, int save)
{
    const McSpec *s;
    if (id < 0 || id >= MCA_N || g_mcaFault) return;
    s = &kMcaSpec[id];
    v = McSnap(v, s->lo, s->hi, s->def);
    if (v != s->def && McaWhy(id)) return;
    __try {
        g_mcaPend[id] = 0;
        if (!McaApply(id, v)) v = s->def, McaApply(id, v);
        g_mcaV[id] = v;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        McaFaulted("a change", GetExceptionCode());
        return;
    }
    if (save) McaWriteKey(id);
}

// ---------------------------------------------------------------- start and tick
static void McaLoad(void)
{
    char b[64], *end;
    double v;
    int i;
    if (g_iniFallback || GetPrivateProfileIntA("Menu", "KeepCheats", 0, g_iniPath) != 1 || !GetPrivateProfileIntA("Menu", "Enabled", 1, g_iniPath)) return;  // v3.115.0 X2
    for (i = 0; i < MCA_N; ++i) {
        const McSpec *s = &kMcaSpec[i];
        if (!GetPrivateProfileStringA("Menu", s->key, "", b, sizeof b, g_iniPath)) continue;
        v = strtod(b, &end);
        if (end == b || *end) {
            Log("menu: [Menu] %s=%s is not a number: not used", s->key, b);
            continue;
        }
        g_mcaV[i] = McSnap((float)v, s->lo, s->hi, s->def);
        g_mcaPend[i] = g_mcaV[i] != s->def;
    }
}
static void McaInstall(void)  // Init: the bytes are only looked at
{
    int s;
    McPatchCall(&g_mcaP[0], 0xE9, (DWORD)(ULONG_PTR)McaFireStub);
    McPatchCall(&g_mcaP[4], 0xE8, (DWORD)(ULONG_PTR)McaCamStub);
    for (s = 0; s < MCAP_N; ++s)
        if (McaState(s) != MCP_STOCK) Log("menu: %s: %08lX holds other bytes (another mod?): its row is grey", kMcaName[s], g_mcaP[kMcaSet[s][0]].va);
    g_mcaReady = 1;
}
static void McaTickC(void)
{
    const int play = McPlay() && McInGame();
    int i, n = 0;
    if (g_mcaFireBad) {
        McaFaulted("Hold to Fire", 0);
        return;
    }
    g_mcaCam = g_cam.on || g_mcaPend[MCA_CAMDIST] ? 1.0f : McPct(g_mcaV[MCA_CAMDIST]);  // (under the shoulder camera the game's own one stays as it is)
    if (!MC_I(0x10A1A54)) g_mcaFire.fired = g_mcaFire.dry = 0;  // (let go while the hook did not run)
    if (g_mcaV[MCA_HITEACH] != 0.0f || MfOpen() || (play && (g_mcaV[MCA_ESIZE] != 100.0f || g_mcaSzN || g_mcaFN))) n = McInGame() ? McaList() : 0;
    g_mcaBoss = (g_mcaV[MCA_HITEACH] != 0.0f || MfOpen()) && McInGame() && (McaBossHere(n) || PaMeNow());  // v3.102.0 PLAYAS: also out while a being is played: the block has its own rule who hurts whom
    if (play) {
        for (i = 0; i < MCA_N; ++i) {
            if (!g_mcaPend[i]) continue;
            g_mcaPend[i] = 0;
            if (McaApply(i, g_mcaV[i])) continue;
            Log("menu: [Menu] %s=%d was kept but cannot be used now: off", kMcaSpec[i].key, (int)g_mcaV[i]);
            g_mcaV[i] = kMcaSpec[i].def;
            McaApply(i, g_mcaV[i]);
        }
        if ((g_mcaV[MCA_ESIZE] != 100.0f || g_mcaSzN) && !MC_I(0xFD5AA0) && !MC_I(0xFD5AA4)) McaSizes(n);  // (not while the room changes)
        McaDefeatTick(n, GetTickCount());
    }
    if (g_mcaV[MCA_HITEACH] != 0.0f && !g_mcaPend[MCA_HITEACH] && (McaState(MCAP_HITEACH) == MCP_OURS) == (g_mcaBoss != 0)) McaOn(MCAP_HITEACH, !g_mcaBoss);  // the bosses' own fights stay as they are
    if (g_mcaFN && !McInGame()) g_mcaFN = 0;  // death, a load
    McaQueue();
}
static void McaTick(void)
{
    if (g_mcaFault || !g_mcaReady) return;
    __try {
        McaTickC();
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        McaFaulted("the tick", GetExceptionCode());
    }
}
