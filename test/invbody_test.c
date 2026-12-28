// invbody_test.c: v3.90 BODY: Invisible Body: neither the body nor the weapon in hand is in any picture, whatever makes or
// shows a model inside the game's step, and "off" gives back exactly the bits we took. The functions are the shipped ones
// (invbody_extract.py). The game round them is a model of 0x4EF980: our tick, the menu's step (a pause may begin or end),
// then the step list of the phase: play = events, tasks, hits, the actors' draw, the shadows; a cut-scene = events, hits, its
// own actors; a pause = hits, and with the living picture the actors' draw and the shadows.
// Playable Eileen's own weapons are the game's companion weapon task: old and new object, the companion's own beside them.
// Every world runs twice with the same events: one with Invisible Body, one that never had it (the truth to give back).
#include <windows.h>
#include <stdio.h>
#include <string.h>
static int g_n, g_bad;
#define CK(c, w) (++g_n, (c) ? 0 : (++g_bad, printf("FAIL line %d: %s: %s\n", __LINE__, w, #c)))

// ---- what the extracted code needs
enum { MC_OTHER, MC_INVISIBLE, MC_N };
enum { EP_SOLID, EP_RIM };
static float g_mcV[MC_N];
static unsigned char g_mcPend[MC_N];
static volatile int g_mcFault;
static int g_mode = 6, g_stage = 3, g_phase, g_other, g_health, g_cur;  // g_cur: [0xFCE5B0]
static BYTE *g_body, *g_weap;
static LONG g_mcQLog, g_thermHot;
static int g_anomaly;
static int *TWord(DWORD a) { return a == 0x1236D4C ? &g_mode : a == 0xFD5C20 ? &g_phase : a == 0xFD5A90 ? &g_stage : a == 0xFCE5B0 ? &g_cur : &g_other; }
#define MC_I(a) (*(volatile int *)TWord(a))
#define MC_BODY g_body
#define MC_WEAP g_weap
static int TaskSlotOk(const void *p);
static int McPtr(const void *p) { return (ULONG_PTR)p >= 0x10000; }
static int McPlay(void) { return g_mode == 6 && !g_phase; }
static int McInGame(void) { return g_mode == 6 && g_health > 0; }
static int LogQuota(volatile LONG *n, LONG max) { return InterlockedIncrement(n) <= max; }
static void LogAnomaly(const char *area, const char *fmt, ...) { (void)area, (void)fmt, ++g_anomaly; }
static int VlDraw(const BYTE *task, BYTE *model) { (void)task, (void)model; return -1; }
static int ThermDrawC(const BYTE *task, BYTE *model);
static int FiDrawC(const BYTE *task, BYTE *model) { (void)task, (void)model; return 0; }
static void FiSeenOnly(const BYTE *task) { (void)task; }
typedef struct { BYTE *body, *wep; } EchoDrawS;
static EchoDrawS g_ed[1];
static int g_echoPass;
static void *volatile g_fxDipOvr;
static void EchoOverride(void) {}
static float g_echoRimM[1][2][16], g_echoBody[1][2][16], g_echoWep[1][2][16];
static int EchoDrawOne(BYTE *m, float (*mats)[16]);
enum { SV_SOUL_PLAYER = 0x40, SV_SOUL_NPC = 0x41, GV_MAX = 4 };
typedef struct { const BYTE *task, *rec; BYTE *model, *recModel; DWORD fn; short type; BYTE kind; } GvEnt;
static GvEnt g_gv[GV_MAX];
static int g_gvN, g_souls;
static unsigned char g_svNoSoul[0x13];
static float g_soulFadeS = 1.0f, g_dfAge;
static void GvFrameBegin(void) {}
static int ThermClassify(const BYTE *task, int n, int *kind, int *type) { (void)task, (void)n, *type = 0; if (kind) *kind = 0; return 0; }
static int ThermLiving(const BYTE *task, const BYTE *model) { (void)task, (void)model; return 0; }
static void SvNpcNote(int which, DWORD fn) { (void)which, (void)fn; }
static float DfHeat(const BYTE *task, float t) { (void)task, (void)t; return 1.0f; }
static void SvSoulAdd(const BYTE *task, BYTE *model, int type, float heat, float age) { (void)task, (void)model, (void)heat, (void)age, g_souls += type == SV_SOUL_PLAYER; }
static void GvNote(int kind, int type, DWORD fn) { (void)kind, (void)type, (void)fn; }
static BYTE g_site[5] = { 0xE8 };            // the call at 0x55C794 (the bone build of a draw)
#define MC_POSE_SITE g_site
static const BYTE *g_shfDrawT, *g_shfDrawM;    // v3.99.0 SHADE2: the note ThermDrawFi leaves for the shadows (shadows_fade.inc)
#include "out/invbody_code.h"

// ---- the game: a model (0xF0 bytes), its makers and its writers
typedef struct { __declspec(align(16)) BYTE b[0xF0]; } Model;
#define FL(m) (*(WORD *)((m)->b + 0xE4))
#define FILEOF(m) (*(const void **)((m)->b + 0xB4))
static char g_file[8];
static float g_mats[8][16];
static void ModelCreate(Model *m, int file)  // 0x55CA00: rep stosd 0x3C, then its file, skeleton and matrices
{
    memset(m, 0, sizeof *m), FILEOF(m) = &g_file[file];
    *(void **)(m->b + 0xE0) = m->b + 0x70, *(float **)(m->b + 0xC0) = g_mats[file];
}
static void ModelFree(Model *m) { FILEOF(m) = NULL; }                                                // 0x55C2D0 -> 0x429940
static void SetBit(Model *m, int bit, int on) { if (on) FL(m) |= bit; else FL(m) &= ~bit; }          // 0x55C420 / 0x55C440
typedef struct { __declspec(align(16)) BYTE b[0x430]; } TaskRec;  // the work block (the model first) at +0, runs +0x404, work +0x408, ends with +0x428
enum { PE_TASKS = 4 };
typedef struct {
    Model body, weap, foe[2], cut;
    TaskRec pe[PE_TASKS];                   // weapon objects of companion Eileen's kind: the player's (Playable Eileen) and a companion's own
    int cur, mine, want, comp;              // [0xFCE5B0], the one Playable Eileen made (-1: none), its kind, the companion's own (-1: none)
    const void *ownHer[8], *ownComp[8];     // their owners: +0x18 = the body it hangs on
    long pepose, edrawn, eshadow;           // the player's weapon object posed; the companion's weapon in the pictures
    int phase, live, haveWeap, sub;         // sub: a pause; live: with the living picture
    int fpBuilt, fpHidden, rigid;           // the Room 302 body (hbody.inc, Playable Eileen): writes on a change only; the hidden rigid weapon
    int on;                                 // this world has the row (0 = the twin)
    long drawn, shadow, redraw;             // what of the player got into the pictures
    long pose, wpose;                       // how often the bones of the body / the weapon were built for a draw
    int dog, dogs;                          // Playable Eileen's watchdog: steps with the same pose, bodies made anew by it
} World;
static World *g_w;
static World A, B;
#define FN(t) (*(DWORD *)((t)->b + 0x404))
static int TaskSlotOk(const void *p)
{
    int i;
    for (i = 0; i < PE_TASKS; ++i)
        if (p == A.pe[i].b || p == B.pe[i].b) return 1;
    return 0;
}
static int PeKind(const BYTE *m)  // 1 = the player's weapon object, 2 = the companion's, 0 = something else
{
    int i;
    for (i = 0; i < PE_TASKS; ++i)
        if (m == g_w->pe[i].b && FN(&g_w->pe[i]) == 0x4456C0) return *(const void ***)(m + 0xF0) == g_w->ownHer ? 1 : 2;
    return 0;
}
static int PeSpawn(World *w, const void **owner, int file)  // 0x4458F0 with the first run of 0x4456C0
{
    int i;
    for (i = 0; i < PE_TASKS && FN(&w->pe[i]); ++i) {}
    if (i == PE_TASKS) return -1;
    memset(&w->pe[i], 0, sizeof w->pe[i]);
    ModelCreate((Model *)w->pe[i].b, file);
    *(const void ***)(w->pe[i].b + 0xF0) = owner, FN(&w->pe[i]) = 0x4456C0;
    *(BYTE **)(w->pe[i].b + 0x408) = w->pe[i].b, *(DWORD *)(w->pe[i].b + 0x428) = 0x443AC0;
    return i;
}
static void PeFree(World *w, int *i) { if (*i >= 0) memset(&w->pe[*i], 0, sizeof w->pe[*i]); *i = -1; }  // 0x553AA0
static int IsHers(const BYTE *m) { return m == g_w->body.b || m == g_w->weap.b || PeKind(m) == 1; }
static void __cdecl BuildMats(void *skel, float *mats)  // 0x418440 (or the hook that stands there)
{
    g_w->pose += (BYTE *)skel == g_w->body.b + 0x70 && mats == *(float **)(g_w->body.b + 0xC0);
    g_w->pepose += PeKind((BYTE *)skel - 0x70) == 1 && mats == *(float **)((BYTE *)skel - 0x70 + 0xC0);
    g_w->wpose += (BYTE *)skel == g_w->weap.b + 0x70 && mats == *(float **)(g_w->weap.b + 0xC0);
}
static void ModelDraw(BYTE *m)  // 0x55C650
{
    if (FILEOF((Model *)m) && !(FL((Model *)m) & 4)) g_w->edrawn += PeKind(m) == 2;
    if (!FILEOF((Model *)m) || (FL((Model *)m) & 4) || !IsHers(m)) return;
    ++g_w->drawn;
    BuildMats(*(void **)(m + 0xE0), *(float **)(m + 0xC0));
}
static void ModelShadow(BYTE *m)  // 0x55C860
{
    if (FILEOF((Model *)m) && !(FL((Model *)m) & 3)) g_w->shadow += IsHers(m), g_w->eshadow += PeKind(m) == 2;
}
static int ThermDrawC(const BYTE *task, BYTE *model)  // the collectors (outline, aura, Echo, heat): they look at the bit
{
    (void)task;
    if (IsHers(model) && !(FL((Model *)model) & 4)) ++g_w->redraw;
    return 1;
}
static int EchoDrawOne(BYTE *m, float (*mats)[16]) { (void)mats, ModelDraw(m); return 1; }
static void DrawActors(World *w)
{
    BYTE *list[4 + PE_TASKS];
    int i;
    list[0] = w->foe[0].b, list[1] = w->body.b, list[2] = w->haveWeap ? w->weap.b : NULL, list[3] = w->foe[1].b;
    for (i = 0; i < PE_TASKS; ++i) list[4 + i] = FN(&w->pe[i]) ? w->pe[i].b : NULL;  // (the task's address is its work block's here)
    for (i = 0; i < 4 + PE_TASKS; ++i)
        if (list[i]) {
            if (!w->on || ThermDrawFi(list[i], list[i])) ModelDraw(list[i]);
        }
    for (i = 0; i < 4 + PE_TASKS; ++i)
        if (list[i]) ModelShadow(list[i]);
}
enum { E_NONE, E_DOOR, E_WEAPON, E_UNEQUIP, E_PAUSE, E_RESUME, E_CUT, E_CUTEND, E_SCRIPT, E_RIGID, E_SWITCH, E_FP, E_LIVE, E_PEGUN, E_PEAWAY, E_COMP, E_N };
static const char *const kEv[E_N] = { "nothing", "a door", "a weapon change", "no weapon", "a pause", "the pause ends", "a cut-scene", "the cut-scene ends",
    "a script holds her", "the rigid weapon hides / shows", "the body is switched", "Room 302's own body", "the living picture",
    "a weapon of Playable Eileen's", "that weapon put away", "a companion comes or goes" };
static void Begin(World *w, int on)
{
    memset(w, 0, sizeof *w);
    w->on = on;
    ModelCreate(&w->foe[0], 1), ModelCreate(&w->foe[1], 2), ModelCreate(&w->cut, 3);
    SetBit(&w->foe[1], 2, 1);
    w->cur = w->mine = w->comp = -1;
    w->ownHer[6] = w->body.b, w->ownComp[6] = w->foe[0].b;
}
static void PeTick(World *w)  // Playable Eileen's tick, after the game's step: her object is made, taken back, freed or made anew
{
    if (w->mine >= 0 && !FN(&w->pe[w->mine])) w->mine = -1;                      // a door freed it
    if (w->mine >= 0 && w->cur != w->mine) {                                     // the pointer was cleared, or a companion made her own
        if (w->cur < 0) w->cur = w->mine; else PeFree(w, &w->mine);
    }
    if (w->want && w->mine < 0 && w->cur < 0) w->cur = w->mine = PeSpawn(w, w->ownHer, w->want);
    if (!w->want && w->mine >= 0) PeFree(w, &w->mine), w->cur = -1;
}
static void Tick(World *w, int ev, int file)
{
    int hide, phase;
    const long pose = w->pose;
    g_w = w, g_body = w->body.b, g_weap = w->weap.b, g_phase = w->phase;
    g_cur = w->cur >= 0 ? (int)w->pe[w->cur].b : 0;
    if (w->on) {
        if (McPlay() && McInGame()) g_mcPend[MC_INVISIBLE] = 0;  // (McTickC's own loop, above the line)
        TickLine();
    }
    if (ev == E_PAUSE && w->phase == 0) w->phase = 2, w->live = 0;            // the menu's step 0x4F8A30
    if (ev == E_RESUME && w->phase == 2) w->phase = 0, w->live = 0;
    if (ev == E_LIVE && w->phase == 2) w->live = 1;
    phase = g_phase = w->phase;                                               // the step list is chosen here
    if (ev == E_CUT && phase == 0) w->phase = 1;                              // the events' step
    if (ev == E_CUTEND && phase == 1) w->phase = 0;
    g_phase = w->phase;
    if (phase == 0) {                                                         // the tasks' step
        if (ev == E_DOOR) PeFree(w, &w->mine), PeFree(w, &w->comp), w->cur = -1;  // the room's tasks end
        if (ev == E_PEGUN) {
            const int old = w->mine;
            w->want = 4 + (file & 1);
            if (old >= 0 && !(file & 2)) PeFree(w, &w->mine), w->cur = -1;        // changed in place (0x4458F0 ends the old one) ...
            if (w->cur < 0) w->cur = w->mine = PeSpawn(w, w->ownHer, w->want);    // ... in the step itself
        }
        if (ev == E_PEAWAY) w->want = 0;
        if (ev == E_COMP) {                                                       // 0x445BD0: the pointer goes, the object stays
            if (w->comp >= 0) { if (w->cur == w->comp) w->cur = -1; PeFree(w, &w->comp); }
            else if (w->cur = -1, file & 1) w->cur = w->comp = PeSpawn(w, w->ownComp, 6);
        }
        g_cur = w->cur >= 0 ? (int)w->pe[w->cur].b : 0;
        if (ev == E_DOOR || ev == E_SWITCH || ev == E_FP) {
            ModelFree(&w->body), ModelCreate(&w->body, file);
            w->fpBuilt = ev == E_FP;
            if (w->fpBuilt) SetBit(&w->body, 4, 1), SetBit(&w->body, 2, 1), w->fpHidden = 1;
            if (w->haveWeap) ModelCreate(&w->weap, 5), w->rigid = 0;
            if (w->fpBuilt) w->haveWeap = 0;
        }
        if (ev == E_WEAPON) w->haveWeap = 1, w->rigid = 0, ModelCreate(&w->weap, 4 + (file & 1));
        if (ev == E_UNEQUIP) w->haveWeap = 0, ModelFree(&w->weap);
        if (ev == E_RIGID && w->haveWeap) w->rigid = !w->rigid, SetBit(&w->weap, 4, w->rigid), SetBit(&w->weap, 2, w->rigid);
    }
    hide = w->phase != 0 || ev == E_SCRIPT;                                       // the hits' step (0x4EF660), every list has it
    if (w->fpBuilt && hide != w->fpHidden) SetBit(&w->body, 4, hide), w->fpHidden = hide;
    if (phase == 0 && w->dog >= 30) ++w->dogs, w->dog = 0, ModelCreate(&w->body, 0);  // the pose stood still for 30 steps: a new body
    if (phase == 0 || (phase == 2 && w->live)) DrawActors(w);
    if (phase == 0) w->dog = w->pose == pose ? w->dog + 1 : 0;
    PeTick(w);
}
static void Row(World *w, int on)  // the row in the menu
{
    g_w = w, g_body = w->body.b, g_weap = w->weap.b, g_phase = w->phase;
    g_cur = w->cur >= 0 ? (int)w->pe[w->cur].b : 0;
    ApplyLine(MC_INVISIBLE, on), g_mcV[MC_INVISIBLE] = (float)on;
}
static void Clear(World *w) { w->drawn = w->shadow = w->redraw = 0; }
static int Seen(const World *w) { return (int)(w->drawn + w->shadow + w->redraw); }
static void Pair(int ev, int file) { Tick(&A, ev, file), Tick(&B, ev, file); }
static void Fresh(int warm)  // a body and a weapon in play, the row on for a while
{
    g_mcFault = 0, g_health = 100, g_mode = 6, g_stage = 3;
    memset(g_mcV, 0, sizeof g_mcV), memset(g_mcPend, 0, sizeof g_mcPend);
    Begin(&A, 1), Begin(&B, 0);
    Pair(E_DOOR, 0), Pair(E_WEAPON, 0), Pair(E_NONE, 0);
    if (!warm) return;
    Row(&A, 1);
    Pair(E_NONE, 0), Pair(E_NONE, 0);
    Clear(&A), Clear(&B);
}
static int SameWords(void)
{
    int i;
    for (i = 0; i < PE_TASKS; ++i)
        if (FN(&A.pe[i]) != FN(&B.pe[i]) || FL((Model *)A.pe[i].b) != FL((Model *)B.pe[i].b)) return 0;
    return FL(&A.body) == FL(&B.body) && (!A.haveWeap || FL(&A.weap) == FL(&B.weap)) && FL(&A.foe[0]) == FL(&B.foe[0]) &&
           FL(&A.foe[1]) == FL(&B.foe[1]) && FL(&A.cut) == FL(&B.cut);
}

int main(void)
{
    static const int kOne[] = { E_NONE, E_DOOR, E_WEAPON, E_SWITCH, E_SCRIPT, E_PEGUN };
    unsigned r = 12345;
    int i, k, seen, words = 0, poses = 0, comps = 0, leaks[E_N];
    memset(leaks, 0, sizeof leaks);
    *(int *)(g_site + 1) = (int)((BYTE *)BuildMats - (g_site + 5));

    // 1. every single event: not one picture with her (at 180 pictures and 30 steps a second one step is six pictures)
    for (i = 0; i < (int)(sizeof kOne / sizeof kOne[0]); ++i) {
        Fresh(1);
        Pair(kOne[i], 1);
        CK(Seen(&A) == 0, kEv[kOne[i]]);
        CK(Seen(&B) > 0, "(the twin shows her)");
        Pair(E_NONE, 0);
        Row(&A, 0);
        CK(SameWords(), kEv[kOne[i]]);
        Clear(&A), Pair(E_NONE, 0);
        CK(Seen(&A) > 0, "off: she is back in the next picture");
    }
    // 2. the rigid weapon Playable Eileen hides and shows again
    Fresh(1);
    Pair(E_RIGID, 0), Pair(E_NONE, 0), Pair(E_RIGID, 0), Pair(E_NONE, 0);
    CK(Seen(&A) == 0, "the rigid weapon shown again");
    // 3. Room 302's own body: built hidden, shown by its writer, hidden and shown round a pause, a cut-scene and a script
    Fresh(1);
    g_stage = 1;
    Pair(E_FP, 3), Pair(E_NONE, 0);
    Pair(E_SCRIPT, 0), Pair(E_NONE, 0), Pair(E_PAUSE, 0), Pair(E_NONE, 0), Pair(E_LIVE, 0), Pair(E_RESUME, 0), Pair(E_NONE, 0);
    Pair(E_CUT, 0), Pair(E_NONE, 0), Pair(E_CUTEND, 0), Pair(E_NONE, 0);
    CK(Seen(&A) == 0, "Room 302's own body");
    Row(&A, 0);
    CK(SameWords() && (FL(&A.body) & 2) && !(FL(&A.body) & 4), "Room 302's own body: its own no-shadow bit stays");
    // 4. off inside a pause: what its writer hid for the pause stays hidden
    Fresh(1);
    Pair(E_FP, 3), Pair(E_NONE, 0), Pair(E_PAUSE, 0), Pair(E_LIVE, 0);
    Row(&A, 0);
    CK(SameWords() && (FL(&A.body) & 4), "off in a pause");
    // 5. the menu's living picture: on inside the pause = gone at once; off = back at once
    Fresh(0);
    Pair(E_PAUSE, 0), Pair(E_LIVE, 0);
    Row(&A, 1), Clear(&A);
    Pair(E_NONE, 0), Pair(E_NONE, 0);
    CK(Seen(&A) == 0, "on in the living picture");
    Row(&A, 0), Pair(E_NONE, 0);
    CK(Seen(&A) > 0 && SameWords(), "off in the living picture");
    // 6. a kept row (Keep Cheats) and the first room after a load: also its first picture
    g_health = 0, g_mode = 6;
    memset(&g_mcV, 0, sizeof g_mcV);
    Begin(&A, 1), Begin(&B, 0);
    g_mcV[MC_INVISIBLE] = 1.0f, g_mcPend[MC_INVISIBLE] = 1;
    Pair(E_NONE, 0), Pair(E_DOOR, 0), Pair(E_WEAPON, 0);
    g_health = 100;
    Pair(E_NONE, 0);
    CK(Seen(&A) == 0, "the first picture after a load");
    // 7. another mode (the title, a demo): nothing is written
    Fresh(1);
    Pair(E_DOOR, 1), Row(&A, 0), Row(&A, 1);
    g_mode = 2, Pair(E_DOOR, 0), Pair(E_NONE, 0);
    CK(SameWords(), "not in play: nothing written");
    g_mode = 6;
    // 8. the Echo's weapon: its un-hiding never shows the weapon Invisible Body hides
    Fresh(1);
    g_w = &A, g_ed[0].body = A.body.b, g_ed[0].wep = A.weap.b;
    EchoPassOne(0, EP_SOLID, 0);
    CK(A.drawn == 0 && (FL(&A.weap) & 4), "an Echo that fades out: no weapon");
    Row(&A, 0), SetBit(&A.weap, 4, 1), Clear(&A);  // (a weapon her own hand hides, the row off: drawn for the double as in v3.31)
    EchoPassOne(0, EP_SOLID, 0);
    CK(A.drawn == 2 && (FL(&A.weap) & 4), "an Echo's kept weapon with the row off");

    // 8b. Spirit Vision: her soul fire (its bones are only built by a draw) only while she is drawn
    Fresh(1);
    g_w = &A, g_body = A.body.b, g_weap = A.weap.b;
    GvCollect(A.body.b, A.body.b);
    CK(g_souls == 0, "Spirit Vision: no soul fire of a hidden body");
    Row(&A, 0), GvCollect(A.body.b, A.body.b);
    CK(g_souls == 1, "Spirit Vision: her soul fire with the row off");

    // 8c. ten seconds of play: her pose is built for every picture as if she were drawn, so Playable Eileen's watchdog
    // (30 steps with the same drawn pose = a frozen body) makes no new body; the user's session of v3.89 had 30 of them
    Fresh(1);
    A.pose = A.wpose = B.pose = B.wpose = 0;
    for (i = 0; i < 300; ++i) Pair(E_NONE, 0);
    if (A.dogs) printf("  ten seconds of play: the watchdog made %d new bodies\n", A.dogs);
    CK(A.dogs == 0, "the watchdog stays quiet");
    CK(Seen(&A) == 0, "ten seconds of play");
    CK(A.pose == B.pose && A.pose == 300 && A.wpose == B.wpose && A.wpose == 300, "posed once a picture, body and weapon");
    Pair(E_RIGID, 0), A.wpose = B.wpose = 0, Pair(E_NONE, 0);
    CK(A.wpose == 0 && B.wpose == 0, "a weapon the game's side hides as well: no pose, as stock");

    // 8d. Playable Eileen's own weapon in hand: held, changed, orphaned by a companion that is made, beside the companion's own
    Fresh(1);
    Pair(E_PEGUN, 0), Pair(E_NONE, 0), Clear(&B);
    A.pepose = B.pepose = 0;
    for (i = 0; i < 30; ++i) Pair(E_NONE, 0);
    CK(A.mine >= 0 && Seen(&A) == 0, "her own weapon is hidden");
    CK(B.drawn == 90 && A.pepose == B.pepose && A.pepose == 30, "her own weapon: posed once a picture");
    Pair(E_PEGUN, 1), Pair(E_NONE, 0), Pair(E_PEGUN, 0), Pair(E_NONE, 0);
    CK(Seen(&A) == 0, "her own weapon is changed");
    Pair(E_COMP, 0);
    CK(Seen(&A) == 0, "a companion is made: the pointer is gone, the object is still drawn");
    Pair(E_NONE, 0), A.edrawn = B.edrawn = A.eshadow = B.eshadow = 0, Pair(E_COMP, 1);
    CK(Seen(&A) == 0 && A.edrawn == 1 && A.eshadow == 1, "a companion with her own weapon: hers is drawn, the player's is not");
    Pair(E_NONE, 0), Pair(E_COMP, 0), Pair(E_NONE, 0);
    Pair(E_PAUSE, 0), Pair(E_LIVE, 0), Pair(E_NONE, 0);
    CK(A.mine >= 0 && Seen(&A) == 0, "her own weapon in the living picture");
    Row(&A, 0);
    CK(SameWords() && !(FL((Model *)A.pe[A.mine].b) & 6), "her own weapon: off in a pause gives the bits back");
    Clear(&A), Clear(&B), Pair(E_NONE, 0);
    CK(Seen(&A) > 0 && A.drawn == B.drawn, "her own weapon: off: back in the next picture");
    Row(&A, 1), Pair(E_RESUME, 0), Pair(E_DOOR, 0), Pair(E_NONE, 0), Row(&A, 0);
    CK(SameWords(), "her own weapon: a door, then off");
    // the Echo's double with her own weapon, as 8
    Fresh(1);
    Pair(E_PEGUN, 0), Pair(E_NONE, 0), Clear(&A);
    g_w = &A, g_ed[0].body = A.body.b, g_ed[0].wep = A.pe[A.mine].b;
    EchoPassOne(0, EP_SOLID, 0);
    CK(A.drawn == 0, "an Echo that fades out: not her own weapon either");

    // 9. 400000 steps of anything, the row switched at any time: never seen while on, the true words whenever it is off
    Fresh(0);
    A.pose = A.wpose = B.pose = B.wpose = A.pepose = B.pepose = A.edrawn = B.edrawn = A.eshadow = B.eshadow = 0;
    for (i = 0, seen = 0; i < 400000; ++i) {
        const int was = g_mcV[MC_INVISIBLE] != 0.0f;
        int ev;
        r = r * 1664525u + 1013904223u, ev = (int)(r >> 16) % (3 * E_N);
        if (ev >= E_N) ev = E_NONE;
        k = (int)(r >> 27);
        g_stage = A.fpBuilt ? 1 : 3;
        if (k == 7) Row(&A, !was);
        Clear(&A);
        Pair(ev, (int)(r >> 9) & 3);
        if (A.pose != B.pose || A.wpose != B.wpose || A.pepose != B.pepose) ++poses, A.pose = B.pose, A.wpose = B.wpose, A.pepose = B.pepose;
        if (A.edrawn != B.edrawn || A.eshadow != B.eshadow) ++comps, A.edrawn = B.edrawn, A.eshadow = B.eshadow;
        if (g_mcV[MC_INVISIBLE] != 0.0f) {
            if (Seen(&A)) ++seen, ++leaks[ev];
        } else if (!SameWords()) {
            ++words;
            memcpy(&A.body, &B.body, sizeof A.body), memcpy(&A.weap, &B.weap, sizeof A.weap);  // (count each one once)
            for (k = 0; k < PE_TASKS; ++k) FL((Model *)A.pe[k].b) = FL((Model *)B.pe[k].b);
        }
    }
    for (i = 0; i < E_N; ++i)
        if (leaks[i]) printf("  shown while on, %d steps: %s\n", leaks[i], kEv[i]);
    CK(seen == 0, "any order: never in a picture while on");
    if (words) printf("  %d steps with other bits than the game's while off\n", words);
    CK(words == 0, "any order: off = the game's own bits");
    CK(poses == 0, "any order: posed exactly when the game would have drawn her");
    CK(comps == 0 && B.edrawn > 1000, "any order: a companion's own weapon is drawn as ever");
#ifdef INV_NEW
    // 10. without the draw's hook: as v3.89 (hidden from the tick on, never lent), and it is said once in the log
    Fresh(1);
    g_mcInvSeen = 0, g_mcInvDry = 0, g_anomaly = 0;
    g_w = &A, g_body = A.body.b, g_weap = A.weap.b, g_phase = 0, g_stage = 3;
    for (i = 0; i < 2000; ++i) {
        TickLine();
        if ((FL(&A.body) & 6) != 6 || (FL(&A.weap) & 6) != 6) break;
    }
    CK(i == 2000 && g_anomaly == 1, "no draw hook: the old way, one line");
    Fresh(1);
    Pair(E_PEGUN, 0), Pair(E_NONE, 0);
    g_mcInvSeen = 0, g_phase = 0, g_w = &A, g_body = A.body.b, g_weap = A.weap.b, g_cur = (int)A.pe[A.mine].b;
    TickLine(), TickLine();
    CK((FL((Model *)A.pe[A.mine].b) & 6) == 6, "no draw hook: her own weapon is hidden from the tick on");
    g_body = g_weap = NULL, g_cur = 0;
    TickLine(), ThermDrawFi(NULL, NULL), Row(&A, 0);
    CK(1, "no models: no fault");
    // 11. a fault while she is posed: the row goes off and every bit we took is back at once (no tick comes that would do it)
    Fresh(1);
    Pair(E_PEGUN, 0), Pair(E_NONE, 0);
    g_w = &A, g_body = A.body.b, g_weap = A.weap.b, g_phase = 0, g_cur = (int)A.pe[A.mine].b, g_anomaly = 0;
    k = (FL(&A.body) & 6) == 6 && (FL(&A.weap) & 6) == 6 && (FL((Model *)A.pe[A.mine].b) & 6) == 6;
    *(int *)(g_site + 1) = (int)((BYTE *)16 - (g_site + 5));  // a call into nowhere
    ThermDrawFi(NULL, A.body.b);
    *(int *)(g_site + 1) = (int)((BYTE *)BuildMats - (g_site + 5));
    CK(k && g_mcV[MC_INVISIBLE] == 0.0f && g_anomaly == 1, "a fault at the draw: the row is off, one line");
    CK(!(FL(&A.body) & 6) && !(FL(&A.weap) & 6) && !(FL((Model *)A.pe[A.mine].b) & 6), "a fault at the draw: body, weapon and her own weapon are back");
#endif
    printf("invbody_test: %d checks, %d failed: %s\n", g_n, g_bad, g_bad ? "FAILED" : "all passed");
    return g_bad != 0;
}
