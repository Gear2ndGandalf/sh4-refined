// v3.100.0 HENRY: native test of Henry's own reaching hand in Room 302 (test\build_henryhand_test.cmd): his row, his numbers, the door that waits.
// The real hbody.inc, ebody.inc and earm.inc run on the stand-in game and the stand-in Playable Eileen of test\ebody_host_test.c; the hand's four sites
// hold the game's own bytes, are really patched and are called as code. The machine itself (springs, wait, her rules) is test\earm_test.c's; here:
// his arm against the measured numbers, Off = nothing written, who may have the four sites, and every way a waiting door can be interrupted.
#define HENRY_HAND
#include "ebody_host_test.c"
#include "earm_data.h"
#include "henryhand_data.h"

// ---------------------------------------------------------------- doors, a thing, the request pass
static int g_changes, g_callback = 1;
static DWORD g_exitAt, g_press;
static BYTE g_ways[0x40], g_exits[4 + 2 * 0x38], g_pairs[8];
static DWORD g_cbs[4];
static struct { BYTE o[0x430], d[0x40], node[0x10]; } g_thing;
static BYTE *g_ent[2];
static float g_arm[30][16], g_wristPlane;                    // the drawn matrices; the wrist's distance to door 3
static int __cdecl G_Change(void) { ++g_changes, g_exitAt = MD(0xFD5C3C); return 1; }
static int __cdecl G_Door(int a, int b) { (void)a, (void)b; return g_callback; }
static __declspec(naked) void G_Turned(void) { __asm { mov eax, [edi]
    ret } }
static int g_turn;
static int Turned(int v) { int r; g_turn = v; __asm { push edi
    lea edi, g_turn
    mov eax, 0x4FFF21
    call eax
    pop edi
    mov r, eax } return r; }
static int Gate(void) { return ((Fn0)0x4F745B)(); }
static int Pending(void) { return ((Fn0)0x4F72D0)(); }
static DWORD ExitRead(void) { return (DWORD)((Fn0)0x4F7452)(); }
#define DOOR ((DWORD)(ULONG_PTR)(g_exits + 4))
#define DOORX 180.0f
static void HandLook(void) { EaHisLook("test"); }
static void HandPress(void) { g_clock += 1.0 / (double)MI(0x5D5248); MD(0xFD5C3C) = MD(0x10A1914) ? 0 : g_press; g_press = 0; }
static void HandRequests(void) { if (MI(0xFD5A90) == 1 && ExitRead()) Gate(); MD(0xFD5C3C) = 0; }
static void HandDrawn(const float *m) { memcpy(g_arm, m, sizeof g_arm); g_wristPlane = DOORX - m[15 * 16 + 12]; }
static void HandMats(float *m, unsigned n)                    // his real standing pose (earm_data.h kPose[0]) under the stand-in's root; the object's own root
{
    const float c = g_rot[3] * g_rot[3] - g_rot[1] * g_rot[1], s = 2 * g_rot[1] * g_rot[3];
    unsigned b;
    int k;
    if (n == 30)
        for (b = 12; b < n; ++b)
            for (k = 0; k < 4; ++k) {
                const float *r = kPose[0].mats[b] + k * 4;
                float *o = m + b * 16 + k * 4;
                o[0] = r[0] * c + r[2] * s, o[1] = r[1], o[2] = -r[0] * s + r[2] * c;
                if (k == 3) o[0] += g_pos[0], o[1] += g_pos[1], o[2] += g_pos[2];
            }
}
static int __cdecl H_Rot(void *o, float *q) { memcpy(o, q, 16); return G_Rot(o, q); }  // (EaStand reads the object's own root)
static int __cdecl H_Pos(void *o, float *q) { memcpy((BYTE *)o + 16, q, 12); return G_Pos(o, q); }
static int __cdecl H_Fault(BYTE *p) { (void)p; RaiseException(0xE0000001, 0, 0, NULL); return 0; }
static void World(void)
{
    int i;
    float *a = (float *)(g_exits + 4);
    DWORD *body = g_bankV.body;
    for (i = 0; i < 4; ++i) memcpy((void *)(ULONG_PTR)kEaSites[i].va, kEaSites[i].stock, 5), *(BYTE *)(ULONG_PTR)(kEaSites[i].va + 5) = 0xC3;
    Jump(0x4F72F0, G_Change), Jump(0x4FFD60, G_Turned), Jump(0x4FCFA0, G_Door), Jump(0x55C330, H_Rot), Jump(0x55C360, H_Pos), Jump(0x52E980, G_Advance);
    body[4] = 0x400, body[2] = 0x800, memcpy((BYTE *)body + 0x400, kPose[0].par, 30), memcpy((BYTE *)body + 0x800 + 16 * 64, kPose[0].bind16, 64);
    memset(g_ways, 0, sizeof g_ways), *(DWORD *)g_ways = 5, *(DWORD *)(g_ways + 4) = 4, *(BYTE **)(g_ways + 8) = g_pairs, *(DWORD **)(g_ways + 0xC) = g_cbs, *(BYTE **)(g_ways + 0x10) = g_exits;
    for (i = 0; i < 4; ++i) g_pairs[2 * i] = 1, g_pairs[2 * i + 1] = (BYTE)(2 + i), g_cbs[i] = 0x4FCFA0;
    memset(g_exits, 0, sizeof g_exits), g_exits[0] = 1, a[0] = a[4] = DOORX, a[2] = 100, a[6] = 300, g_exits[4 + 0xC] = 3, g_exits[4 + 0xD] = 1;
    memset(&g_thing, 0, sizeof g_thing), *(BYTE **)(g_thing.o + 0x41C) = g_thing.d, g_thing.d[0xC] = 1, *(WORD *)(g_thing.d + 6) = 9, *(BYTE **)(g_thing.node + 4) = g_thing.o;
    a = (float *)(g_thing.d + 0x30), a[0] = 170, a[1] = -120, a[2] = 200;
    MD(0x630000) = (DWORD)(ULONG_PTR)g_ways, MD(0x13D8200) = (DWORD)(ULONG_PTR)g_thing.node, MD(0x13D7B00) = MD(0x13D7B08) = MD(0x13D7B14) = MD(0x13D7B18) = 0, MD(0xFD198C + 4) = 0;
    MD(0x10A1914) = MD(0xFD5AA0) = MD(0xFD5C3C) = 0, MD(0xFD5A94) = 1, MI(0xFD5C20) = 0;
    g_changes = 0, g_callback = 1, g_press = 0;
}
enum { NATIVE, GIVES, KEEPS, OLD };                           // no Playable Eileen; one that gives bit 16; one that keeps it; one before the hand-over
static void Session(int kind, int row)                        // a game session: her image, our install, Henry played in Room 302 in front of door 3
{
    memset(&g_eaArm, 0, sizeof g_eaArm), memset(&g_eaHold, 0, sizeof g_eaHold), memset(&g_eaModel, 0, sizeof g_eaModel);
    g_eaHold.lastExitT = -9, g_eaPending = 0, g_eaTaken = g_eaFault = g_eaSaid = g_eaHisTried = g_eaHisSaid = 0, g_eaModelOf = NULL, g_eaSpeed = 0, g_eaBody = 0, g_eaLogs = g_eaFaultLogs = 0, g_eaWho = HY_WHO_EILEEN;
    g_ebArmTick = g_hyArmTick = NULL, g_ebArmEnd = g_hyArmEnd = NULL, g_ebArmDraw = g_hyArmDraw = NULL, g_hyHandNo = g_hyTicking = 0, g_failSite = -1;
    g_alloc = 0, g_clock = 100, World(), memset((void *)POOL, 0, 64 * 0x800);
    memset((void *)0xFD5AC0, 0, 128), memset((void *)0x12E3E30, 0, 64);  // (no camera of the session before)
    g_hyNative = g_hyNativeTried = 0, g_hyWho = g_hyVWho = HY_WHO_HENRY, g_knows16 = kind == GIVES;
    if (kind == NATIVE || kind == OLD) {
        Partner(0);
        g_native = kind == NATIVE, g_hyHost = HY_HOST_WAIT, g_hyHostSaid = -1;
        if (kind == NATIVE) g_r3Pe = NULL, g_r3Yield = NULL; else g_y.version = 1, g_y.yield = 3, g_y.henryBody = 0;
        HyInstall();
    } else Partner(1);
    SH4R_Room302.offer = 31, EaInstall(1, "test");
    if (kind == NATIVE) HyDecide(1, "test");
    Bankset(&g_bankV), g_on = 0, g_hyIdx[HYK_HAND] = row;
    Room(1), g_yaw = 1.5707963f, g_pitch = 0.3f, Frames(8);
    g_allLog[0] = 0, g_changes = 0;
}
static int Quiet(void) { return !g_eaPending && !g_eaHold.kind && MD(0x10A1914) == 0 && Pending() == (int)MD(0xFD5AA0); }
static int StockSites(void) { int i, ok = 1; for (i = 0; i < 4; ++i) ok &= !memcmp((void *)(ULONG_PTR)kEaSites[i].va, kEaSites[i].stock, 5); return ok; }
static int Door(void)                                         // a press; the frames until the room change starts (0 = in the same frame), -1 = never
{
    int i, was = g_changes;
    g_press = DOOR;
    for (i = 0; i < 200; ++i) { Frame(); if (g_changes != was) return i; }
    return -1;
}

// ---------------------------------------------------------------- his arm, his numbers
static void Arm(void)
{
    static const int at[5] = { 12, 13, 14, 15, 25 };
    static float m[30 * 16];
    float w0 = 0, w1 = 0, w2 = 0, lo = 99, hi = -99, slo = 99, p[3], nrm[3], eye[3] = { 0, -332, 0 }, pos[3] = { 0, 0, 0 }, near_[2];
    EaModel md;
    EaSolved s;
    EaDoor d;
    EaIn in;
    EaArm a;
    int i, j, k, n = sizeof kHis18 / sizeof kHis18[0], full = 0;
    T(EaModelMake(&md, kPose[0].par, 30, kPose[0].bind16) && kEaBody[HY_WHO_HENRY].palm == 18);
    for (i = 0; i < n; ++i) {
        const float *r = kHis18[i];
        memcpy(m, kPose[0].mats, sizeof m);
        T(EaSolve(&md, m, r + 2, r[1], r[5], r[6], r[7] != 0 ? r + 8 : NULL, kEaBody[HY_WHO_HENRY].palm, &s) == 1);
        for (j = 0; j < 5; ++j) for (k = 0; k < 3; ++k) w0 = max(w0, fabsf(m[at[j] * 16 + 12 + k] - r[12 + j * 3 + k]));
        for (j = 0; j < 3; ++j) for (k = 0; k < 3; ++k) w1 = max(w1, fabsf(m[16 * 16 + j * 4 + k] - r[27 + j * 3 + k]));
        w2 = max(w2, s.wristErr);
    }
    printf("his arm: %d measured solves, worst: joints %.5f units, hand %.6f, wrist error %.4f\n", n, w0, w1, w2);
    T(n == 50 && w0 < 0.01f && w1 < 0.001f && w2 < 0.01f);
    // doors 50 .. 90 before him, straight and up to 25 degrees aside: his bent fingers (16.6 deep on the palm side) end before the door, not in it
    for (i = 50; i <= 90; i += 10) for (j = -25; j <= 25; j += 5) {
        const float an = j / 57.29578f, nx = sinf(an), nz = cosf(an), c = (float)i;
        d.id = 1, d.at = 0, d.ax = nx * c - nz * 100, d.az = nz * c + nx * 100, d.bx = nx * c + nz * 100, d.bz = nz * c - nx * 100;
        EaDoorPoint(&kEaBody[HY_WHO_HENRY], &d, 0, 1, pos, eye, p, nrm);
        T(fabsf(p[1] + 306) < 0.001f);
        memcpy(m, kPose[0].mats, sizeof m);
        T(EaSolve(&md, m, p, 1, 0, 1, nrm, kEaBody[HY_WHO_HENRY].palm, &s));
        if (s.goalGap > 18.01f) continue;                     // (out of reach: the hand stays short)
        { const float gap = (p[0] - m[15 * 16 + 12]) * nrm[0] + (p[2] - m[15 * 16 + 14]) * nrm[2] - 16.6f; lo = min(lo, gap), hi = max(hi, gap), ++full; if (abs(j) <= 10) slo = min(slo, gap); }
    }
    printf("his finger ends stop %.2f to %.2f before the door (%d doors; up to 10 degrees aside: %.2f or more)\n", lo, hi, full, slo);
    T(full > 20 && slo > 0.1f && lo > -0.5f && hi < 1.45f);
    EaDoorPoint(&kEaBody[HY_WHO_EILEEN], &d, 0, 1, pos, eye, p, nrm), T(fabsf(p[1] + 296) < 0.001f);
    // the near test: 130 under his eye (hers 120): the same thing 330 under the eye and nothing ahead
    for (k = 0; k < 2; ++k) {
        memset(&a, 0, sizeof a), memset(&in, 0, sizeof in);
        in.bd = &kEaBody[k], in.on = 1, in.nearShare = 1, in.body = 1, in.k30 = 1, in.look = 5, in.lookPt[1] = 330, in.fz = 1, in.now = 10;
        EaTickSim(&a, &in), near_[k] = a.goal;
    }
    T(fabsf(near_[HY_WHO_HENRY] - EaSmooth(200, 260, 150)) < 1e-4f && fabsf(near_[HY_WHO_EILEEN] - EaSmooth(210, 260, 150)) < 1e-4f);
}

// ---------------------------------------------------------------- Off: not one byte
static DWORD Hash(void)                                       // the stand-in game's whole memory but the four sites
{
    const DWORD *p = (const DWORD *)(((ULONG_PTR)g_arena + 0xFFF) & ~0xFFFu), *e = (const DWORD *)(g_arena + sizeof g_arena);
    DWORD h = 2166136261u;
    BYTE keep[4][5];
    int i;
    for (i = 0; i < 4; ++i) memcpy(keep[i], (void *)(ULONG_PTR)kEaSites[i].va, 5), memset((void *)(ULONG_PTR)kEaSites[i].va, 0, 5);
    for (; p < e; ++p) h = (h ^ *p) * 16777619u;
    for (i = 0; i < 4; ++i) memcpy((void *)(ULONG_PTR)kEaSites[i].va, keep[i], 5);
    return h;
}
static int OffVisit(DWORD *h)                                 // doors, a thing, walking, a load, with his row Off
{
    int i, n = 0;
    for (i = 0; i < 3; ++i) {
        T(Door() == 0 && g_exitAt == DOOR), h[n++] = Hash();
        MD(0x13D7B08) = (DWORD)(ULONG_PTR)g_thing.o, g_ent[1] = g_thing.o, MD(0x13D7B00) = (DWORD)(ULONG_PTR)g_ent, MD(0x13D7B14) = 1;
        T(Turned(1) == 1 && Turned(0) == 0), Frames(6), h[n++] = Hash();
        MD(0x13D7B00) = MD(0x13D7B08) = MD(0x13D7B14) = 0;
        Walk(4), Frames(12), Walk(-4), Frames(12), Walk(0), Frames(3), h[n++] = Hash();
        T(Quiet() && g_eaArm.w == 0 && !g_eaArm.phase);
        if (i == 1) Leave(), Room(1), g_yaw = 1.5707963f, Frames(6), h[n++] = Hash();
    }
    Leave(), h[n++] = Hash();
    return n;
}
static void Off(void)
{
    static DWORD a[20], b[20];
    int n;
    Session(KEEPS, 0), T(StockSites() && !g_hyArmTick), n = OffVisit(a), T(StockSites() && !Said("henry's hand"));
    Session(GIVES, 0), T(!StockSites() && g_eaTaken && g_hyArmTick), T(OffVisit(b) == n && !memcmp(a, b, n * 4) && !Said("henry's hand"));  // her sites are ours, his row is Off: the same memory
    Session(NATIVE, 0), OffVisit(a), T(StockSites() && !g_hyArmTick && !g_eaTaken && !g_eaHisTried && !g_hyHandNo && !Said("henry's hand"));
    printf("Off: %d snapshots of the whole memory\n", n);
}

// ---------------------------------------------------------------- who may have the four sites
static void Owners(void)
{
    int i, k;
    Session(NATIVE, 1), T(g_eaTaken && !StockSites() && !g_hyHandNo && !HyRowGrey(HYK_HAND) && !g_anom);
    Session(NATIVE, 0), T(StockSites()), g_hyIdx[HYK_HAND] = 1, Frame(), T(g_eaTaken && !StockSites() && Said("henry's hand: SH4 Refined's") && Door() > 5);  // turned On in the room
    g_hyIdx[HYK_HAND] = 0, Frame(), T(Door() == 0 && Quiet());                                    // ... and Off again: the game's own answers
    Session(NATIVE, 1), T(g_hyIdx[HYK_BODY] = 1);
    Session(NATIVE, 0), g_hyIdx[HYK_BODY] = 0, g_hyNative = 0, g_hyIdx[HYK_HAND] = 1, Frames(3), T(StockSites() && !g_eaHisTried);  // without his body's own sites: not yet
    for (k = 0; k < 4; ++k) {                                 // another mod's jump at one of the four: nothing is written, the row is grey, said once
        Session(NATIVE, 0), Jump(kEaSites[k].va, G_Change), g_hyIdx[HYK_HAND] = 1, Frames(5);
        for (i = 0; i < 4; ++i) T(i == k ? *(BYTE *)(ULONG_PTR)kEaSites[i].va == 0xE9 : !memcmp((void *)(ULONG_PTR)kEaSites[i].va, kEaSites[i].stock, 5));
        T(!g_eaTaken && !g_hyArmTick && g_hyHandNo && HyRowGrey(HYK_HAND) && !HyRowGrey(HYK_BODY) && g_anom == 1);
    }
    Session(NATIVE, 0), g_failSite = 2, g_hyIdx[HYK_HAND] = 1, Frames(5), T(StockSites() && !g_eaTaken && HyRowGrey(HYK_HAND) && g_anom == 1);
    Session(GIVES, 1), T(g_eaTaken && !HyRowGrey(HYK_HAND) && Door() > 5);
    Session(KEEPS, 1), T(StockSites() && !g_eaTaken && HyRowGrey(HYK_HAND) && !HyRowGrey(HYK_BODY) && Door() == 0 && Quiet() && !g_anom && !g_eaHisTried);
    Session(KEEPS, 0), g_hyIdx[HYK_HAND] = 1, Frames(5), T(Said("keeps the four sites"));
    Session(KEEPS, 0), Jump(0x4F72D0, G_Change), g_hyIdx[HYK_HAND] = 1, Frames(3), T(*(BYTE *)0x4F72D0 == 0xE9 && !g_anom);  // her own hand's jump stays hers
    Session(OLD, 1), T(StockSites() && !g_eaTaken && HyRowGrey(HYK_HAND) && HyRowGrey(HYK_BODY) && !g_hy.built);
}

// ---------------------------------------------------------------- the wait, and every way it can end
static void Waits(int kind)
{
    static const int kFps[4] = { 30, 60, 120, 180 };
    int i, r;
    float rest;
    for (r = 0; r < 4; ++r) {
        Session(kind, 1), MI(0x5D5248) = kFps[r], Frames(kFps[r] * 4), rest = g_wristPlane;
        T(g_eaArm.w < 0.02f && g_hy.built && !g_hy.hidden);   // he stood there for more than 2.5 s: the hand sank again
        i = Door();
        T(i > (int)(0.28f * kFps[r]) && i <= (int)(0.45f * kFps[r]) && g_exitAt == DOOR && Quiet() && g_changes == 1);
        T(g_wristPlane > 16.6f && g_wristPlane < 18.1f && rest > 60);                    // the drawn hand is on the door in the frame in which it opens
        T(Said("it waits for his hand") && Said("the hand is out"));
        if (!r) printf("%s: the door opens %.2f s after the press, his wrist %.1f before it (at rest %.0f)\n", kind == NATIVE ? "alone" : "with Playable Eileen", i / 30.0, g_wristPlane, rest);
        Frames(2 * kFps[r]), T(g_changes == 1 && Quiet());
    }
    MI(0x5D5248) = 60;
    Session(kind, 1), g_callback = -1, T(Door() == 0 && Quiet());                         // a door that refuses: at once
    // a thing that takes the view: its event waits for the hand, half a second at most
    Session(kind, 1), MD(0x13D7B08) = (DWORD)(ULONG_PTR)g_thing.o, g_ent[1] = g_thing.o, MD(0x13D7B00) = (DWORD)(ULONG_PTR)g_ent, MD(0x13D7B14) = 1;
    for (i = 0; i < 100 && Turned(1) == 0; ++i) Frame();
    T(i > 15 && i <= 30 && MD(0x10A1914) == 0);
}
enum { E_HAND_OFF, E_BODY_OFF, E_LOAD, E_STAGE, E_HIDDEN, E_FAULT_ARM, E_FAULT_BODY, E_LOST, E_LOST_BANK, E_OUTFIT, E_SWITCH, E_GONE, E_N };
static const char *const kEnd[E_N] = { "Henry's Hand Off", "Show Body Off", "a load or a death (destroy)", "the stage left without a destroy", "a cut-scene", "a fault of the hand", "a fault of the body",
                                       "a lost body", "a bank that is gone", "another outfit (release 2)", "the switch to Eileen (release 1)", "Room 302 gone (release 3)" };
static void Ends(int kind)
{
    // what becomes of the pressed door: 1 = it goes in this frame, 0 = the press is forgotten (as with her: NOTES_ARM.md); never a locked player
    static const int kGoes[E_N] = { 1, 1, 0, 0, 1, 1, 1, 1, 1, 1, 0, 0 };
    int e, t, n;
    for (e = 0; e < E_N; ++e) for (t = 0; t < 2; ++t) {      // t: a thing waits instead of a door
        if (kind == NATIVE && e >= E_OUTFIT) continue;       // (Playable Eileen's calls)
        Session(kind, 1), T(g_hy.built && !g_hy.hidden && g_eaTaken);
        if (!t) g_press = DOOR, Frames(4), T(g_eaPending == 1 && MD(0x10A1914) == 1 && g_changes == 0);
        else MD(0x13D7B08) = (DWORD)(ULONG_PTR)g_thing.o, g_ent[1] = g_thing.o, MD(0x13D7B00) = (DWORD)(ULONG_PTR)g_ent, MD(0x13D7B14) = 1, Frames(2), T(Turned(1) == 0 && g_eaHold.kind == EAH_THING), Frame();
        T(g_eaArm.w > 0.05f);
        switch (e) {
        case E_HAND_OFF: g_hyIdx[HYK_HAND] = 0; break;
        case E_BODY_OFF: g_hyIdx[HYK_BODY] = 0; break;
        case E_LOAD: Leave(); break;
        case E_STAGE: MI(0xFD5A90) = 3; break;
        case E_HIDDEN: MI(0xFD5C20) = 1; break;
        case E_FAULT_ARM: MD(0x13D7B08) = 8, MD(0x13D8200) = 8; break;
        case E_FAULT_BODY: Jump(0x52E980, H_Fault); break;
        case E_LOST: *(DWORD *)(OBJ0 + 0xB4) = 0x1234; break;
        case E_LOST_BANK: if (kind == NATIVE) Bankset(NULL); else ++g_y.bankSerial; break;
        case E_OUTFIT: HisT()->release(2), Bankset(&g_bankV); break;
        case E_SWITCH: HisT()->release(1), Bankset(&g_bankE), g_on = 1; break;
        case E_GONE: HisT()->release(3); break;
        }
        if (e == E_LOAD || e == E_SWITCH || e == E_GONE) T(Quiet());                      // before the call returns
        Frame();
        if (t ? g_eaHold.kind == EAH_THING && e != E_HIDDEN : !Quiet() || g_changes != kGoes[e]) printf("%s, %s (%s): changes %d, lock %u, pending %d\n", kEnd[e], t ? "a thing" : "a door", kind == NATIVE ? "alone" : "PE", g_changes, MD(0x10A1914), (int)g_eaPending), T(!"the wait ends as planned");
        if (kGoes[e] && !t) T(g_exitAt == DOOR);
        T(MD(0x10A1914) == 0);
        if (!g_hy.built || g_hy.hidden || g_eaFault || e == E_HAND_OFF) T(Turned(1) == 1);    // nobody drives a hand: a thing's event may start
        // life goes on: back in the room (or still there) the next press opens the door, once
        Frames(3), T(Quiet() || t);
        MD(0x13D7B00) = MD(0x13D7B08) = MD(0x13D7B14) = 0, MD(0x13D8200) = (DWORD)(ULONG_PTR)g_thing.node, MI(0xFD5C20) = 0, Jump(0x52E980, G_Advance), g_hyIdx[HYK_HAND] = g_hyIdx[HYK_BODY] = 1;
        if (e == E_STAGE) Forgotten();
        if (e == E_LOST_BANK) Bankset(&g_bankV);
        if (e == E_LOAD || e == E_STAGE || e == E_GONE) { if (e == E_GONE) Forgotten(); Room(1); }
        g_yaw = 1.5707963f, g_clock += 1, g_changes = 0, Frames(8), n = Door();
        T((e == E_FAULT_ARM || e == E_FAULT_BODY ? n == 0 : n > 4 && n < 31) && Quiet() && g_changes == 1 && g_exitAt == DOOR);
        T(g_anom == (e == E_FAULT_ARM || e == E_FAULT_BODY));
    }
}
static void Switches(void)                                   // Henry <-> Eileen in the room, a door waiting each time: each with the own hand and the own name
{
    int k;
    Session(GIVES, 1);
    for (k = 0; k < 6; ++k) {
        const int hers = k & 1;
        g_allLog[0] = 0, g_press = DOOR, g_changes = 0, Frames(3);
        T(g_eaPending == 1 && g_hy.who == (hers ? HY_WHO_EILEEN : HY_WHO_HENRY) && Said(hers ? "eileen's hand: door 03 pressed" : "henry's hand: door 03 pressed"));
        T(fabsf(g_eaArm.pt[1] - (((float *)OBJ0)[5] - (hers ? 296 : 306))) < 0.01f);
        if (hers) SH4R_Room302Eileen.release(1), Bankset(&g_bankV), g_on = 0; else HisT()->release(1), Bankset(&g_bankE), g_on = 1;
        T(Quiet() && g_eaArm.w == 0), Frames(6), T(g_changes == 0 && g_hy.built && g_hy.who == (hers ? HY_WHO_HENRY : HY_WHO_EILEEN));
        g_clock += 1, T(Door() > 5 && g_changes == 1 && Quiet()), Frames(60);
    }
    Session(GIVES, 0), HisT()->release(1), Bankset(&g_bankE), g_on = 1, Frames(6), T(Door() > 5);   // his Off is not hers
    Session(GIVES, 1), HisT()->release(1), Bankset(&g_bankE), g_on = 1, g_ey[EYK_ARM] = 0, Frames(6), T(Door() == 0);  // nor hers his
    SH4R_Room302Eileen.release(1), Bankset(&g_bankV), g_on = 0, Frames(6), g_clock += 1, T(Door() > 5);
}
static void Look(void)                                       // the head folded, the arm out, the rest of the body as it was; nothing drawn while hidden
{
    static float was[30][16];
    int b, arm = 0, other = 0;
    Session(NATIVE, 1), Frames(300), memcpy(was, g_arm, sizeof was), g_press = DOOR, Frames(15);
    for (b = 0; b < 30; ++b) {
        int p = b, hops = 0;
        while (p != 12 && p != 255 && hops++ < 64) p = kPose[0].par[p];
        if (memcmp(was[b], g_arm[b], 64)) { if (p == 12) ++arm; else ++other; }
    }
    printf("the draw: %d bones of the arm moved, %d others, the head's scale %g, the wrist up by %.0f\n", arm, other, g_arm[11][0], was[15][13] - g_arm[15][13]);
    T(arm > 4 && !other && fabsf(g_arm[11][0]) < 0.01f && fabsf(g_arm[15][13] - was[15][13]) > 60);
}
static void NearPlane(int kind)                              // Near Clip Game (50) cut the hand away at a door: while it is out nothing beyond 12 is cut, then the row's own value again
{
    static const struct { int row; float rest, out; } kN[4] = { { 0, 50, 12 }, { 5, 30, 12 }, { 3, 12, 12 }, { 1, 4, 4 } };
    int k, i;
    for (k = 0; k < 4; ++k) {
        Session(kind, 1), g_hyIdx[HYK_NEAR] = kN[k].row, Frames(900);
        T(!EaHisOut() && g_near == kN[k].rest);
        g_press = DOOR, Frames(2), T(EaHisOut() && g_near == kN[k].out);
        for (i = 0; i < 60; ++i) { Frame(); if (EaHisOut()) T(g_near == kN[k].out); }
        T(g_changes == 1), Frames(900), T(!EaHisOut() && g_near == kN[k].rest);
        g_press = DOOR, Frames(3), T(g_near == kN[k].out), g_hyIdx[HYK_HAND] = 0, Frames(2), T(g_near == kN[k].rest);  // Henry's Hand Off while it is out
        g_hyIdx[HYK_HAND] = 1, g_clock += 1, g_press = DOOR, Frames(3), T(g_near == kN[k].out);
        MI(0xFD5C20) = 1, Frames(2), T(g_hy.hidden && g_near == 50);                                // a scene takes the view: the game's own
        MI(0xFD5C20) = 0, Frames(900), g_press = DOOR, Frames(3), T(g_near == kN[k].out), Leave(), T(g_near == 50);
    }
    Session(kind, 0), g_hyIdx[HYK_NEAR] = 0, g_press = DOOR;
    for (i = 0; i < 60; ++i) Frame(), T(g_near == 50 && !EaHisOut());                                // the row Off: the game's 50 stays
}
int main(void)
{
    Setup();
    memcpy(g_ey, kEy, sizeof g_ey);
    Arm(), Off(), Owners(), Waits(NATIVE), Waits(GIVES), Ends(NATIVE), Ends(GIVES), Switches(), Look(), NearPlane(NATIVE), NearPlane(GIVES);
    printf("henryhand_test: %d checks, %d failed\n", g_n, g_bad);
    return g_bad != 0;
}
