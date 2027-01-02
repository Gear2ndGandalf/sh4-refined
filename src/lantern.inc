// ================================================================ v3.91 LANT: the lantern (Effects > Environment > Lantern, [ScreenEffects] Lantern)
// A small flickering light before her (v3.95.1 FRONT; it was at her hip) while the Darkness is drawn. The rules: lantern_sim.h (test\lantern_sim_test.c); this file: her place and
// build, the wall test, the shadow's three call sites, the row's hooks (test\lantern_test.c runs the game's own code with them).
// In a cutscene (v3.91.2 LANT2): the same, before the figure that plays the player (LanLookScene).
// LanFrame() fills g_drkCarry once a picture; the rooms' shader (dark.inc) and the figures (dark_body.inc) read it.
//
// The shadow. The game throws one shadow per figure, away from one light of its shadow list, in ModelDrawShadow 0x55C860 (ebx = the figure's model):
//   0x55C8A3 `E8 18 68 FC FF` -> 5230C0 (the options): with Realtime Shadow Off it goes home here. For her and the weapon in hand it is given a
//            copy that says On; the option itself is never written.
//   0x55C9DF `E8 1C 0B 00 00` -> 55D500 (picks the light, hands it over by 424A20, the length by 4249D0). For her and the weapon: the lantern and
//            1.2 x its reach. The length is put back before the next figure and before the picture's composite (the game leaves it as it is).
//   0x55F666 `E8 55 3A FC FF` -> 5230C0 in the composite 0x55F660: the same copy, only in a picture where she drew a shadow with the switch Off.
// How dark: shadows.inc (its composite hook) asks LanShade.
// In Pitch Black the rooms' lamps are out: any other figure in the lantern's reach throws its shadow from the lantern too, one further away none.
// The sites stand while Darkness is on and the lantern is lit or the step is Pitch Black; else the game's bytes. [ScreenEffects] LanternShadow=0: never.
#include "lantern_sim.h"
static int LpaOwed(void), LpaFigure(const BYTE *model, int hers, const float *at);  // v3.92 L6: lantern_pass.inc
static void LpaApply(void);
static int g_lpaOn;

static volatile LONG g_lanStep;             // LAN_*
static volatile LONG g_lanRange = LAN_RANGE_SHORT, g_lanBright = LAN_BRIGHT_DEF;  // v4.7.0 BARS: the places on the two bars
static int g_lanShadow = 1, g_lanFlick = 100;  // hidden: LanternShadow, LanternFlicker
static LanSt g_lan;
static LanIn g_lanIn;
static int g_lanFault, g_lanShIn, g_lanShOff;  // off for the session: the light; which sites are ours (bits); the shadow is off for this session
static volatile LONG g_lanQ;
static struct { LONG frame, forced; float reach; int said; } g_lanS = { -1, -1 };  // forced: the picture in which she drew with Realtime Shadow Off
static __declspec(align(16)) float g_lanSeg[8], g_lanPlane[4];
static __declspec(align(16)) BYTE g_lanLight[0x50];  // the game's light record: colour +0, place +20, type +30 (3: a place), full to +34, dark from +38
static BYTE g_lanCfg[0x40];                 // the options as the shadow code reads them (only +19)
static int g_lanLenOwn;                     // the shadow's length is ours now ...
static float g_lanLen;                      // ... and was this

static const Site kLanSite[3] = {
    { 0x55C8A3, { 0xE8, 0x18, 0x68, 0xFC, 0xFF, 0x8A, 0x48, 0x19, 0x84, 0xC9, 0x0F, 0x85, 0xD0, 0x00, 0x00, 0x00 }, 16 },
    { 0x55C9DF, { 0xE8, 0x1C, 0x0B, 0x00, 0x00, 0x56, 0xE8, 0x96, 0x84, 0xEC, 0xFF, 0x83, 0xC4, 0x08 }, 14 },
    { 0x55F666, { 0xE8, 0x55, 0x3A, 0xFC, 0xFF, 0x8A, 0x48, 0x19, 0x84, 0xC9, 0x0F, 0x85, 0xE1, 0x00, 0x00, 0x00 }, 16 } };
static const Site kLanUse[] = {  // what they stand on
    { 0x55C86A, { 0x8B, 0x5D, 0x08, 0x56, 0x57, 0x33, 0xFF, 0x85, 0xDB }, 9 },                    // ebx = the model
    { 0x5230C0, { 0xB8, 0xD0, 0x1A, 0x09, 0x01, 0xC3 }, 6 },                                      // the options
    { 0x55D500, { 0x51, 0x56, 0x33, 0xF6, 0xE8, 0xC7, 0xFB, 0xFF, 0xFF }, 9 },                    // the game's choice
    { 0x424A20, { 0x55, 0x8B, 0xEC, 0x8B, 0x45, 0x08, 0xA3, 0x50, 0xA8, 0xF2, 0x00 }, 11 },       // the light
    { 0x4249D0, { 0x8B, 0x44, 0x24, 0x04, 0xA3, 0x6C, 0xA8, 0xF2, 0x00, 0xC3 }, 10 } };           // the length
static const Site kLanRay = { 0x561CD0, { 0x55, 0x8B, 0xEC, 0x83, 0xE4, 0xF0, 0x83, 0xEC, 0x24, 0x53, 0x56, 0x57 }, 12 };  // the wall test
static int g_lanRay = -1;
static int g_lanBad, g_lanRayBad;             // v3.91.1: faults so far (one bad read is no reason to go out for the session)
static volatile LONG g_lanBadQ;
#define LAN_BAD_MAX 10
// v3.91.2 LANT2: a cutscene. Its figures are models of their own (list 1077460, how many 10774A8, made while the screen is black), the player's own is not
// drawn. Henry is 12C, or 13D (the model of play); Playable Eileen puts her body into the same two. A scene without them has no lantern.
// The room is drawn BEFORE the game works the figure's bones out for the picture, so we ask for them ourselves: else the light would hang at the
// place of the shot before for one picture after every cut
static const BYTE *g_lanFig;                  // the figure that carries it in this picture's scene; NULL: play, or none
static __declspec(align(16)) float g_lanPose[128][16];
static const Site kLanPose = { 0x418440, { 0x8B, 0x44, 0x24, 0x04, 0x85, 0xC0, 0x74, 0x34, 0x53, 0x8B, 0x58, 0x14, 0x56, 0x8B, 0x74, 0x24 }, 16 };  // (skeleton, out): one matrix a bone
static int g_lanPoseOk = -1;
static volatile LONG g_lanSceneQ;

// ---------------------------------------------------------------- the light
static float LanFree(void *ctx, const float a[3], const float b[3])  // the share of the way that is free (the room's collision, as Item Shine asks it)
{
    float u, v;
    const float *const n = g_lanPlane;
    int hit;
    (void)ctx;
    if (g_lanRay < 0) {
        g_lanRay = SiteOk(&kLanRay);
        if (!g_lanRay) Log("lantern: the wall test 00561CD0 is not the game's code: the flame is not pulled back from walls");
    }
    if (!g_lanRay || !*(volatile DWORD *)0x12F6D74 || !*(volatile DWORD *)0x12F6D78) return 1.0f;  // (no collision loaded)
    memcpy(g_lanSeg, a, 12), memcpy(g_lanSeg + 4, b, 12), g_lanSeg[3] = g_lanSeg[7] = 1.0f;
    __try {  // v3.91.1: the walls of a room that is being read: the light stands free for this picture
        if (!DrkRoomStands()) return 1.0f;
        hit = ((int(__cdecl *)(const float *, float *))0x561CD0)(g_lanSeg, g_lanPlane);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        if (++g_lanRayBad >= LAN_BAD_MAX) g_lanRay = 0;
        if (LogQuota(&g_lanBadQ, 20)) Log("lantern: a fault while the walls were asked (%d of %d): %s", g_lanRayBad, LAN_BAD_MAX, g_lanRay ? "not pulled back from walls in this picture" : "not pulled back from walls for this session");
        return 1.0f;
    }
    if (!hit) return 1.0f;
    u = n[0] * a[0] + n[1] * a[1] + n[2] * a[2] + n[3], v = n[0] * b[0] + n[1] * b[1] + n[2] * b[2] + n[3];
    if ((u < 0.0f) == (v < 0.0f) || u == v) return 1.0f;
    return u / (u - v);
}
static const float *LanBones(const BYTE *m, int *n)  // her bones' matrices (16 floats each, the place in 12 .. 14); NULL: none
{
    const float *mats;
    const BYTE *sk;
    if ((ULONG_PTR)m < 0x10000 || ((ULONG_PTR)m & 15)) return NULL;
    mats = *(const float *const *)(m + 0xC0), sk = *(const BYTE *const *)(m + 0xE0);
    if (!mats || !sk) return NULL;
    *n = *(const int *)(sk + 0x14);
    return *n >= 22 && *n <= 128 ? mats : NULL;
}
static const char *g_lanWhy = "";              // v3.93.1 BODY: why nobody carries it
static const BYTE *LanFigure(void)  // v3.91.2 LANT2
{
    const int n = *(volatile int *)0x10774A8;
    const BYTE *r = NULL;
    int i;
    g_lanWhy = "the player's figure is not in this scene";
    if (*(volatile int *)0x10774B4 != 3 || n > 16) return g_lanWhy = "it does not run yet", NULL;  // (3: it runs)
    for (i = 0; i < n; ++i) {
        const BYTE *const t = *(const BYTE *const *)(ULONG_PTR)(0x1077460u + 4u * (unsigned)i), *const *const top = t ? *(const BYTE *const *const *)(t + 0x400) : NULL, *const m = top ? *top : NULL;
        const int id = m ? *(const int *)(m + 0xF0) : 0;
        if ((id == 0x12C || id == 0x13D) && *(const WORD *)(m + 0xE4) & 4) g_lanWhy = "the player's figure is there but not drawn";
        if ((id == 0x12C || (id == 0x13D && !r)) && !(*(const WORD *)(m + 0xE4) & 4)) r = m;  // (4: not drawn)
    }
    return r;
}
// v3.95.1 FRONT: the joints of the others near her as they were drawn in the picture before: before her is where people and monsters stand, and a flame
// inside one of them would put the whole room in its shadow. (dark_body.inc's calls round each figure come by here)
#define LAN_SEEN 512
static struct { LONG frame; int n; float p[LAN_SEEN][3]; } g_lanSeen = { -9 };
static void LanSeen(const BYTE *m)
{
    const float *const b = *(const float *const *)(m + 0xC0);
    const BYTE *const file = *(const BYTE *const *)(m + 0xB4);
    int i, n;
    if (g_lanSeen.frame != g_fxFrame) g_lanSeen.frame = g_fxFrame, g_lanSeen.n = 0;
    if (!g_drkCarry.on || !g_lan.have || g_lan.eye || !b || !file || (n = DsI(file + 12)) > 128) return;
    for (i = 0; i < n && g_lanSeen.n < LAN_SEEN; ++i) {
        const float *const q = b + 16 * i + 12;
        if (LanFin(q) && fabsf(q[0] - g_lan.feet[0]) < 250.0f && fabsf(q[2] - g_lan.feet[2]) < 250.0f && fabsf(q[1] - g_lan.feet[1] + g_lan.up) < 200.0f) memcpy(g_lanSeen.p[g_lanSeen.n++], q, 12);
    }
}
static BYTE *LanHer(void) { return *(BYTE *const volatile *)(0x10A0F20 + 0x1B0); }
static void LanLookScene(LanIn *in)  // v3.91.2 LANT2: where the scene's figure is, now
{
    static float s_cam[6];
    static const BYTE *s_fig;
    static int s_id = -1;
    const float *const c = (const float *)0xFD5AC0;
    const float cam[6] = { c[12], c[13], c[14], c[8], c[9], c[10] };
    const int id = *(volatile int *)0x10774B8;
    int n;
    const float *b = LanBones(g_lanFig, &n);
    if (g_lanPoseOk < 0 && !(g_lanPoseOk = SiteOk(&kLanPose))) Log("lantern: 00418440 is not the game's code: in cutscenes it follows one picture late");
    if (b && g_lanPoseOk) ((void(__cdecl *)(const void *, float *))0x418440)(*(const void *const *)(g_lanFig + 0xE0), g_lanPose[0]), b = g_lanPose[0];
    in->eye = 0, in->body = b && LanSceneBody(b, in);
    if (!in->body && g_lanFig) g_lanFig = NULL, g_lanWhy = "the bones of the player's figure cannot be read";
    in->looks = 1;  // v3.93.1 BODY
    for (n = 0; n < 3; ++n) in->look[n] = c[12 + n] + LAN_SHOT_AHEAD * c[8 + n];
    if (g_lanFig != s_fig || id != s_id || LanNewShot(s_cam, cam)) in->cut = 1;
    {   // v3.93.1 BODY: also when he comes or goes later, and why there is none
        static const char *s_why;
        const char *const why = in->body ? NULL : g_lanWhy;
        if ((id != s_id || why != s_why) && LogQuota(&g_lanSceneQ, 80)) {
            const float x = in->look[0] - in->feet[0], y = in->look[1] - in->feet[1], z = in->look[2] - in->feet[2];
            if (why) LogV("lantern: cutscene %X, step %d: nobody carries it: %s", id, *(volatile int *)0x10774B4, why);
            else LogV("lantern: cutscene %X: before the figure that plays the player (%X) at %.0f %.0f %.0f, %.0f from what the camera looks at", id, *(const int *)(g_lanFig + 0xF0),
                      in->feet[0], in->feet[1], in->feet[2], sqrtf(x * x + y * y + z * z));
        }
        s_why = why;
    }
    s_fig = g_lanFig, s_id = id, memcpy(s_cam, cam, sizeof cam);
}
static void LanLook(LanIn *in)  // where she is and how she is built, now
{
    static DWORD s_room = 0xFFFFFFFFu;
    static float s_side = -1.0f;
    const DWORD stage = *(volatile DWORD *)0xFD5A90, room = stage << 16 | (*(volatile DWORD *)0xFD5A94 & 0xFFFF);
    const BYTE *const m = LanHer();
    const float *b;
    int n;
    in->snap = room != s_room, s_room = room;
    in->eye = stage == 1 || stage == 0x0A;  // Room 302 is played through her eyes
    in->body = m != NULL, in->head = in->hips = 0.0f;
    if (in->eye) {
        const float *const cam = (const float *)0xFD5AC0;  // the camera in the world: +20 where it looks, +30 the eye
        memcpy(in->feet, cam + 12, 12), in->yaw = atan2f(cam[8], cam[10]);
    } else {
        memcpy(in->feet, (const void *)0x10A0F60, 12), in->yaw = *(const float *)(0x10A0F20 + 0xA4);
        if ((b = LanBones(m, &n)) != NULL) {
            const float *const l = b + 16 * 5 + 12, *const r = b + 16 * 2 + 12;  // the hips, left and right
            const float x = l[0] - r[0], y = l[1] - r[1], z = l[2] - r[2], across = x * cosf(in->yaw) - z * sinf(in->yaw);
            in->head = in->feet[1] - b[16 * 11 + 13], in->hips = sqrtf(x * x + y * y + z * z);
            if (in->hips > 12.0f && in->hips < 60.0f && fabsf(across) > 0.7f * in->hips) s_side = across > 0.0f ? 1.0f : -1.0f;  // (weapons are in the right hand)
        }
    }
    in->side = s_side;
}
static void LanStop(const char *what)
{
    g_lanFault = 1, g_drkCarry.on = 0;
    LogAnomaly("lantern", "a fault %s: no lantern for this session", what);
}
static void LanShApply(void);
static void LanFrame(void)  // dark.inc: once a picture, only while the darkness is drawn
{
    static float s_clock = -1.0f;
    static int s_scene;
    static LONG s_drawn;
    LanOut o;
    const float now = FxSecs();
    const int phase = *(volatile int *)0xFD5C20;
    g_lanFig = g_drkCarrier = NULL;  // v3.91.2 LANT2
    if (g_lanFault) return;
    if (phase != 2) {  // v3.102.0 FLICK: behind a menu's photo the world goes on where it stood: no time has passed for the flame, and the others are where they were
        const LONG stood = g_fxEndPhase == 2 ? g_fxFrame - s_drawn - 1 : 0;
        if (stood > 0) g_lanSeen.frame += stood, s_clock = now;
        s_drawn = g_fxFrame;
    }
    if (g_drkDayOver) g_lanIn.cut = 1, g_drkDayOver = 0;  // v3.99.0 JOIN: at once whole and at its place, as after a cut
    g_lanIn.dt = s_clock < 0.0f ? 0.0f : now - s_clock, s_clock = now;
    __try {
        g_lanIn.step = (int)g_lanStep;
        g_lanIn.want = LanReachOf((int)g_lanRange), g_lanIn.bright = LanBrightOf((int)g_lanBright);  // v4.7.0 BARS
        if (!g_lanIn.step && g_lan.on <= 0.0f) {  // v3.91.2 LANT2: + which scene it is, for a lantern that is lit in the pause of one
            if (phase != 2) s_scene = phase == 1, g_lanIn.cut = 0;
            return;
        }
        if (*(volatile int *)0xECB1B4) {  // v3.91.2 LANT2: a movie: nothing, and the place is looked for anew behind it
            memset(&g_lan, 0, sizeof g_lan), g_lanIn.cut = 1;
            return;
        }
        g_lanIn.live = phase != 2;
        if (phase != 2 && s_scene != (phase == 1)) s_scene = phase == 1, g_lanIn.cut = 1;
        if (s_scene) g_lanFig = LanFigure();
        g_lanIn.scene = s_scene, g_lanIn.flicker = (float)g_lanFlick / 100.0f;
        if (!*(volatile int *)0xFD6C78 && !s_scene) {  // v3.91.1: the next room is being read, or a look at another place: the flame stands still
            if (!g_lan.have) return;
            g_lanIn.live = 0;
        }
        if (g_lanIn.live || !g_lan.have) s_scene ? LanLookScene(&g_lanIn) : LanLook(&g_lanIn);  // v3.91.2 LANT2
        g_drkCarrier = g_lanFig;
        // v3.95.1 FRONT: in the first picture of a shot nobody knows yet where the others are; the second one sets the flame anew
        g_lanIn.who = g_lanSeen.p, g_lanIn.whoN = g_lanIn.cut == 1 || g_lanIn.snap || g_fxFrame - g_lanSeen.frame > 2 ? 0 : g_lanSeen.n;
        LanStep(&g_lan, &g_lanIn, LanFree, NULL, &o);
        if (g_lanIn.live) g_lanIn.cut = g_lanIn.cut == 1 && s_scene ? 2 : 0;
        if (!o.on) return;
        g_drkCarry.on = 1, g_drkCarry.r = o.r;
        memcpy(g_drkCarry.p, o.p, 12), memcpy(g_drkCarry.rgb, o.rgb, 12);
        g_drkCarry.her = g_lan.eye ? 0.0f : LAN_HER;  // v3.95.1 FRONT
        if (!g_lanS.said && g_lan.on >= 1.0f) {
            g_lanS.said = 1;
            LogV("lantern: %s at %.0f %.0f %.0f (%s; head bone %.0f, hips %.0f apart: %.0f to the side, %.0f up, %.0f ahead, %.0f %% of the way free%s), reach %.0f",
                 kLanName[g_lanIn.step], o.p[0], o.p[1], o.p[2], g_lan.eye ? "from the eye, Room 302" : "before her", g_lan.head, g_lan.hips, g_lan.side, g_lan.up,
                 g_lan.ahead, 100.0f * g_lan.k, g_lan.pick ? ", turned aside" : "", o.r);
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        g_drkCarry.on = 0, g_lan.have = 0;  // v3.91.1: dark for this picture; the next one looks for her place anew
        if (++g_lanBad >= LAN_BAD_MAX) LanStop("while the lantern's place was worked out, for the tenth time");
        else if (LogQuota(&g_lanBadQ, 20)) Log("lantern: a fault while its place was worked out (%d of %d): not lit in this picture", g_lanBad, LAN_BAD_MAX);
    }
}

// ---------------------------------------------------------------- her shadow
static int LanWho(const BYTE *m) { return m && (m == g_lanFig || m == LanHer() || m == *(BYTE *const volatile *)(0x10A0F20 + 0x340) || m == EchoPeWeapon()); }
static int LanDrawn(void) { return DrkPicture() && !g_lanFault && g_drkCarry.on; }
static int LanSheCasts(void)  // the lantern throws her shadow in this picture (not in a cutscene without her figure, not through her eyes)
{
    return LanDrawn() && g_lanShIn == 7 && !g_lan.eye && (!g_lanIn.scene || g_lanFig);  // v3.91.2 LANT2
}
static int LanReal(void) { return ShStockShadowsHere(); }  // the game itself draws shadows here (Realtime Shadow, its own list of rooms)
static void LanLenBack(void)
{
    if (!g_lanLenOwn) return;
    g_lanLenOwn = 0;
    ((void(__cdecl *)(float))0x4249D0)(g_lanLen);
}
static void LanHand(const float p[3], float len)  // the light and the length to the shadow code
{
    static const float one[4] = { 1, 1, 1, 1 };
    memset(g_lanLight, 0, sizeof g_lanLight);
    memcpy(g_lanLight, one, 16), memcpy(g_lanLight + 0x20, p, 12), *(float *)(g_lanLight + 0x2C) = 1.0f;
    *(int *)(g_lanLight + 0x30) = 3, *(float *)(g_lanLight + 0x34) = 100.0f, *(float *)(g_lanLight + 0x38) = g_drkCarry.r;
    if (len > LAN_SHADOW_MAX) len = LAN_SHADOW_MAX;  // v3.93.1 BODY
    if (!g_lanLenOwn) g_lanLen = *(const float *)0xF2A86C, g_lanLenOwn = 1;
    ((void(__cdecl *)(void *))0x424A20)(g_lanLight);
    ((void(__cdecl *)(float))0x4249D0)(len);
}
static int LanHeld(const BYTE *m, LanCap *c)  // v3.95.1 FRONT: what is in the hand: a rod through the model's box (a swing may pass through the flame)
{
    const BYTE *const file = m ? *(const BYTE *const *)(m + 0xB4) : NULL;
    const float *b, *q;
    float mid[3] = { 0, 0, 0 }, half[3];
    int i, k, l = 0;
    if ((ULONG_PTR)file < 0x10000 || !(b = *(const float *const *)(m + 0xC0)) || (i = DsI(file + 0x60)) <= 0) return 0;
    q = (const float *)(file + i);
    for (i = 0; i < 8; ++i) for (k = 0; k < 3; ++k) mid[k] += .125f * q[4 * i + k];
    for (k = 0; k < 3; ++k) {
        for (half[k] = 0.0f, i = 0; i < 8; ++i) if (fabsf(q[4 * i + k] - mid[k]) > half[k]) half[k] = fabsf(q[4 * i + k] - mid[k]);
        if (half[k] > half[l]) l = k;
    }
    for (k = 0; k < 3; ++k) {
        const float at = b[12 + k] + mid[0] * b[k] + mid[1] * b[4 + k] + mid[2] * b[8 + k];
        c->a[k] = at - half[l] * b[4 * l + k], c->b[k] = at + half[l] * b[4 * l + k];
    }
    c->r = half[(l + 1) % 3] > half[(l + 2) % 3] ? half[(l + 1) % 3] : half[(l + 2) % 3];
    c->r = c->r < 4.0f ? 8.0f : c->r < 16.0f ? c->r + 4.0f : 20.0f;
    return LanFin(c->a) && LanFin(c->b) && half[l] < 200.0f;
}
static void LanFlame(float p[3])  // the lantern's place, clear of her limbs as they stand in this picture
{
    static const struct { BYTE a, b; float r; } kCap[] = { { 8, 9, 40 }, { 5, 6, 30 }, { 2, 3, 30 }, { 6, 7, 28 }, { 3, 4, 28 }, { 19, 20, 22 }, { 14, 15, 22 }, { 20, 21, 20 }, { 15, 16, 20 } };
    LanCap c[sizeof kCap / sizeof kCap[0] + 2];
    int n, i, k, q = 0;
    const float *const b = LanBones(g_lanFig ? g_lanFig : LanHer(), &n);  // v3.91.2 LANT2
    memcpy(p, g_drkCarry.p, 12);
    if (!b) return;
    for (i = 0; i < (int)(sizeof kCap / sizeof kCap[0]); ++i) {
        const float *const u = b + 16 * kCap[i].a + 12, *const v = b + 16 * kCap[i].b + 12;
        if (!LanFin(u) || !LanFin(v)) continue;
        memcpy(c[q].a, u, 12), memcpy(c[q].b, v, 12), c[q].r = kCap[i].r;
        if (kCap[i].b == 21 || kCap[i].b == 16)  // the fingers go on past their bone
            for (k = 0; k < 3; ++k) c[q].b[k] += 1.5f * (c[q].b[k] - c[q].a[k]);
        ++q;
    }
    if (!g_lanFig) {  // v3.95.1 FRONT
        q += LanHeld(*(const BYTE *const volatile *)(0x10A0F20 + 0x340), &c[q]);
        q += LanHeld(EchoPeWeapon(), &c[q]);
    }
    LanClear(p, c, q, b + 16 * 8 + 12);
}
static void LanShDie(const char *what);
// v3.93.1 BODY: people are marked in the stencil as they are drawn (dark_body.inc's calls round each figure), the composite leaves them out or takes only
// the lamps' part from them. A thing drawn in front of a marked figure takes the mark away again. Nothing is marked in a picture that has no
// lantern shadow, in the light pass (it clears the stencil), or without an eight-bit stencil: there all is as it was.
static struct { LONG frame; int ok, n, open, said; DWORD was[7]; int sh, shade, need; } g_lanM = { -1 };  // ok: this picture spares; n: marks made since the last composite
// v3.99.0 SHADE2: need: this picture gets a composite; sh: ... and figures on shade floor can be marked for it; shade: how many of the marks are theirs
static int LanMarks(void) { return g_lanM.n; }
static int LanShadeMarks(void) { return g_lanM.shade; }
static int LanShadeOnly(void) { return g_lanM.shade && !g_lanM.ok; }
static int LanMarkable(void *dev);  // v3.99.0 SHADE2: (cut out of LanSpares)
static int LanSpares(void)
{
    void *const dev = DEV;
    if (!dev || g_drkCarryOut || g_lanShOff || g_lanShIn != 7 || !LanDrawn() || !LanSparing(LanSheCasts(), LanReal(), g_drkNow.pitch)) return 0;
    return LanMarkable(dev);
}
static int LanMarkable(void *dev)
{
    void *ds = NULL;
    FxSurfDesc8 z;
    DWORD on = 1;
    int i;
    if (FAILED(((SpGetRS_t)VT(dev, SPV_GETRS))(dev, 52 /*STENCILENABLE*/, &on)) || on) return 0;  // (somebody else's)
    memset(&z, 0, sizeof z);
    if (FAILED(((GetSurf_t)VT(dev, DOFVT_GETDS))(dev, &ds)) || !ds) return 0;
    if (FAILED(((FxGetDesc_t)VT(ds, 8))(ds, &z))) z.fmt = 0;
    ((Release_t)VT(ds, VT_RELEASE))(ds);
    if (DofStencil8(z.fmt) != 1) {
        if (!g_lanM.said++) Log("lantern: the depth-stencil is %s: figures cannot be left out of the lantern's shadow, and floors marked as shade have none", DofFmtName(z.fmt));
        return 0;
    }
    for (i = 0; i < 7; ++i) if (FAILED(((SpGetRS_t)VT(dev, SPV_GETRS))(dev, kShSten[i], &g_lanM.was[i]))) return 0;
    return 1;
}
static void LanMarkFrame(void)  // v3.99.0 SHADE2: + sh
{
    if (g_lanM.frame == g_fxFrame) return;
    g_lanM.frame = g_fxFrame, g_lanM.ok = LanSpares();
    g_lanM.need = LanReal() || (LanSheCasts() && !g_drkCarryOut);
    g_lanM.sh = g_lanM.ok || (g_lanM.need && g_drbIn && !g_drbFault && DEV && ShfShadeOn() && LanMarkable(DEV));
}
static void LanMarkOn(int spared)
{
    void *const dev = DEV;
    int i;
    g_lanM.open = 1;
    for (i = 0; i < 7; ++i) ((SpSetRS_t)VT(dev, SPV_SETRS))(dev, kShSten[i], i < 2 ? 1 /*KEEP*/ : i == 2 ? 3 /*REPLACE*/ : i == 3 ? 8 /*ALWAYS*/ : i == 4 ? spared ? LAN_MARK : 0 : 0xFFFFFFFFu);
    ((SpSetRS_t)VT(dev, SPV_SETRS))(dev, 52 /*STENCILENABLE*/, 1);
}
static void LanMark(int spared)  // before a figure or a thing is drawn
{
    if (*(volatile int *)0xFD5C74) return;  // (behind the picture's shadows: no more volumes)
    LanMarkFrame();
    if (!g_lanM.ok || (!spared && !g_lanM.n)) return;
    g_lanM.n += spared, LanMarkOn(spared);
}
// v3.99.0 SHADE2: a figure on floor marked as shade is drawn without the lamps' light; the shadow it keeps there (shadows_fade.inc ShfShadeDraw) must not take
// that light from it a second time. The same marks, whatever Darkness and lantern do; the rest of the way is theirs too (ShFigMask, ShFigMend, ShOnTop)
static void LanMarkShade(const BYTE *model)  // before every figure, behind LanMark
{
    int mine;
    if (*(volatile int *)0xFD5C74 || g_gvGlow || g_thMode || g_fxDipOvr) return;  // (our own redraws: as DrbBegin)
    mine = ShfShadeMine(model);
    if (!mine && (!g_lanM.shade || g_lanM.open)) return;
    LanMarkFrame();
    if (!g_lanM.sh) return;
    g_lanM.n += mine, g_lanM.shade += mine, LanMarkOn(mine);
}
static int LanShadeOk(void) { LanMarkFrame(); return g_lanM.sh || !g_lanM.need; }  // 0: nobody can be marked: no shadow on shade floor (the game's way). Without a composite (the light pass alone takes the figure down) no mark is needed
static void LanMarkEnd(void)  // behind it
{
    void *const dev = DEV;
    int i;
    if (!g_lanM.open) return;
    g_lanM.open = 0;
    ((SpSetRS_t)VT(dev, SPV_SETRS))(dev, 52, 0);
    for (i = 0; i < 7; ++i) ((SpSetRS_t)VT(dev, SPV_SETRS))(dev, kShSten[i], g_lanM.was[i]);
}
static void LanMarksOut(void *dev)  // behind the composite, or at the end of a picture that had none
{
    int i;
    if (!g_lanM.n) return;
    g_lanM.n = g_lanM.shade = 0;
    __try {
        for (i = 0; dev && i < 7; ++i) ((SpSetRS_t)VT(dev, SPV_SETRS))(dev, kShSten[i], g_lanM.was[i]);
        if (dev) ((ShfClear_t)VT(dev, SHFV_CLEAR))(dev, 0, NULL, 4 /*STENCIL*/, 0, 0.0f, 0);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
    }
}
// v3.95.1 VANISH: "her shadow was gone in some places": which place, and why. The game takes the nearest shadow lamp whose reach (1.5 x its range) holds her
// feet, else the room's light from above; rooms like 2:02 have no light from above, and between two lamps nobody throws a shadow in
// the stock game. With us the nearest lamp does (shadows_fade.inc ShfGap;
// gap: which one, NULL: none). which 0: that choice; 1: the lantern's own pass could not take her down. One line where it begins, none for the same place again
static void LanNoShadow(const BYTE *shadow, int which, int none, const ShfGapSay *gap)
{
    static struct { int none, said; DWORD room; float at[3]; } s_was[2] = { { 0, 0, 0xFFFFFFFFu }, { 0, 0, 0xFFFFFFFFu } };  // none: 1 a lamp serves, 2 nothing does
    static volatile LONG s_q;
    const DWORD room = *(volatile DWORD *)0xFD5A90 << 16 | (*(volatile DWORD *)0xFD5A94 & 0xFFFF);
    const BYTE *const her = LanHer();
    const float *const at = (const float *)0x10A0F60;
    float x, y, z;
    if (!her || shadow != her + 0xD4 || *(volatile int *)0xFD5C20 == 1) return;  // (play only)
    if (!which && DrkPicture() && g_drkNow.pitch >= 0.5f) none = 0;  // (Pitch Black: the lamps are out, that is meant)
    none = !none ? 0 : gap ? 1 : 2;
    if (none == s_was[which].none) return;
    s_was[which].none = none;
    if (!none) return;
    x = at[0] - s_was[which].at[0], y = at[1] - s_was[which].at[1], z = at[2] - s_was[which].at[2];
    if (none == s_was[which].said && room == s_was[which].room && x * x + y * y + z * z < 500.0f * 500.0f) return;
    s_was[which].said = none, s_was[which].room = room, memcpy(s_was[which].at, at, 12);
    if (!LogQuota(&s_q, 40)) return;
    if (which) LogV("shadows: room %lX:%02lX: at %.0f %.0f %.0f the player throws no shadow in the lantern's light: her figure could not be taken down", room >> 16, room & 0xFFFF, at[0], at[1], at[2]);
    else if (gap) LogV("shadows: room %lX:%02lX: at %.0f %.0f %.0f no shadow lamp reaches the player (the game's own list): the nearest one throws the shadow, at %.0f %.0f %.0f, "
                       "%.0f away, reach %.0f, turned up by %.0f degrees", room >> 16, room & 0xFFFF, at[0], at[1], at[2], gap->lamp[0], gap->lamp[1], gap->lamp[2], gap->dist, gap->reach, gap->turned);
    else LogV("shadows: room %lX:%02lX: at %.0f %.0f %.0f the player throws no shadow: no shadow lamp of the room reaches here (the game's own list)%s", room >> 16, room & 0xFFFF, at[0], at[1], at[2],
              LanSheCasts() ? "; the lantern throws one" : "");
}
static int LanTake(const BYTE *model)  // 1 = the figure's light is settled; 0 = the game's own choice
{
    const int me = PaIsMyModel(model);  // v3.102.0 PLAYAS: the being that is played stands in the flame: a shadow from there would lie over the whole room
    float p[3];
    LanLenBack();
    if (LpaOwed() && DrkPicture()) {  // v3.92 L6: the pass draws the lantern's shadows; this one is the lamps', and only where the game itself draws any
        if (!me && (LanSheCasts() || !LanWho(model))) { const int ok = LpaFigure(model, LanWho(model), DrbPlace(model)); LanNoShadow(model + 0xD4, 1, !ok, NULL); }  /* v3.95.1 VANISH */  // v3.93.1 BODY: (was 12E73A0)
        if (LanReal() && g_drkNow.pitch < 0.5f) return 0;
        ((void(__cdecl *)(void *))0x424A20)(NULL);
        return 1;
    }
    if (LanSheCasts() && LanWho(model)) {
        if (!LanTurned(g_lan.on, LanReal())) return 0;
        LanFlame(p);
        LanHand(p, 1.2f * g_drkCarry.r);
        return 1;
    }
    if (DrkPicture() && g_drkNow.pitch >= 0.5f) {  // the rooms' lamps are out
        const float *const q = DrbPlace(model);  // the figure's place, as the game has just handed it to its lights (v3.93.1 BODY: in a cutscene its bones')
        const float x = q[0] - g_drkCarry.p[0], y = q[1] - g_drkCarry.p[1], z = q[2] - g_drkCarry.p[2], d = sqrtf(x * x + y * y + z * z);
        if (LanDrawn() && !me && !LanWho(model) && d < g_drkCarry.r) LanHand(g_drkCarry.p, 1.2f * g_drkCarry.r);
        else ((void(__cdecl *)(void *))0x424A20)(NULL);
        return 1;
    }
    return 0;
}
static void __cdecl LanPick(const BYTE *model)  // 55C9DF
{
    int r = 0;
    if (!g_lanShOff) {
        __try {
            r = LanTake(model);
        } __except (EXCEPTION_EXECUTE_HANDLER) {
            r = 0;
            LanShDie("a fault while a figure's shadow light was chosen");
        }
    }
    g_shfMeant = r;  // v3.95.1 VANISH: ours, also where it is none
    if (!r) ((int(__cdecl *)(void))0x55D500)();
}
static const BYTE *__cdecl LanOpts(const BYTE *model)  // 55C8A3: her shadow with Realtime Shadow Off
{
    const BYTE *const c = ((const BYTE *(__cdecl *)(void))0x5230C0)();
    if (g_lanShOff || c[0x19]) return c;
    __try {
        if (LpaOwed() && DrkPicture() && g_lanShIn == 7 && !LanReal()) {  // v3.92 L6: on to LanTake; no composite for it
            g_lanCfg[0x19] = 1;
            return g_lanCfg;
        }
        if (LanSheCasts() && LanWho(model) && !LanReal()) {
            g_lanS.forced = g_fxFrame, g_lanCfg[0x19] = 1;
            return g_lanCfg;
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        LanShDie("a fault before a figure's shadow");
    }
    return c;
}
static const BYTE *__cdecl LanOptsAll(void)  // 55F666: the composite
{
    const BYTE *const c = ((const BYTE *(__cdecl *)(void))0x5230C0)();
    LanLenBack();
    if (g_lanM.n) {  // v3.93.1 BODY: the game's mask is made where the count is not 0: without our mark
        void *const dev = DEV;
        if (g_lanShOff || !(c[0x19] || g_lanS.forced == g_fxFrame || LanReal())) LanMarksOut(dev);  // (no composite)
        else if (dev) ((SpSetRS_t)VT(dev, SPV_SETRS))(dev, 58 /*STENCILMASK*/, LAN_MARK_COUNT);
    }
    if (g_lanShOff || c[0x19] || g_lanS.forced != g_fxFrame) return c;
    g_lanCfg[0x19] = 1;
    return g_lanCfg;
}
static int LanForced(void) { return g_lanS.forced == g_fxFrame; }  // shadows.inc: a composite with Realtime Shadow Off is ours
static __declspec(naked) void hkLanPick(void)  // was `call 55D500`; ebx = the model
{
    __asm {
        push ebx
        call LanPick
        add esp, 4
        ret
    }
}
static __declspec(naked) void hkLanOpts(void)  // was `call 5230C0`; ebx = the model
{
    __asm {
        push ebx
        call LanOpts
        add esp, 4
        ret
    }
}
// shadows.inc: how this composite is drawn. stock: the inside it would have (Shadow Darkness counted), share: Shadow Darkness 0 .. 1
static void LanShadeB(DWORD tf, float stock, float share, LanMix *m);
static void LanShade(DWORD tf, float stock, float share, LanMix *m)  // v3.99.0 SHADE2: + figures on shade floor: nothing on them, the rest as it was
{
    LanShadeB(tf, stock, share, m);
    if (g_lanM.shade) m->on = m->spare = 1, m->fig = 0.0f;
}
static void LanShadeB(DWORD tf, float stock, float share, LanMix *m)
{
    m->on = 0, m->A = stock, m->col = 1.0f, m->spare = 0, m->fig = 0.0f;
    if (g_lanShOff || !DrkPicture()) return;
    if (LanSheCasts() && !g_drkCarryOut) {  // v3.92 L6: (with the pass the mask holds the lamps' shadows only)
        const float at[3] = { g_lan.feet[0], g_lan.feet[1] - g_lan.up, g_lan.feet[2] };
        float lamp = 0.0f;
        int i;
        for (i = 0; i < g_drkF.n; ++i)
            if (!g_drkF.lamp[i].own) {
                const float q = DsPool(&g_drkF.lamp[i], at);
                lamp = q > lamp ? q : lamp;
            }
        m->on = 1, m->A = LanInside(g_lan.on, LanReal(), stock, share, LanDeep(g_drkNow.b, g_drkNow.pitch, lamp));
        m->col = 1.0f + (DrkFog() - 1.0f) * LanSmooth(g_lan.on);  // (a stage's shadow colour is its fog's: it would shine in the dark)
    }
    if (g_lanM.n && !g_drkCarryOut) m->on = m->spare = 1, m->fig = LanOnFigures(m->A, LanReal(), g_drkNow.pitch);  // v3.93.1 BODY
    if (g_drkNow.pitch > 0.0f && tf & 0xFFFFFFu) m->on = 1, m->col = m->col < 1.0f - g_drkNow.pitch ? m->col : 1.0f - g_drkNow.pitch;
}

// ---------------------------------------------------------------- the sites, in and out
static const void *LanTo_(int k) { return k == 0 ? (const void *)hkLanOpts : k == 1 ? (const void *)hkLanPick : (const void *)LanOptsAll; }
static int LanOurs(int k)
{
    const BYTE *const p = (const BYTE *)(ULONG_PTR)kLanSite[k].va;
    return p[0] == 0xE8 && *(const DWORD *)(p + 1) == (DWORD)(ULONG_PTR)LanTo_(k) - (kLanSite[k].va + 5);
}
static void LanShOut(void)  // the game's bytes back (one that cannot be written now only passes the game's choice on, and is tried again)
{
    int k;
    if (g_lanShIn) LanLenBack();
    for (k = 0; k < 3; ++k) {
        if (!(g_lanShIn & 1 << k)) continue;
        if (!LanOurs(k)) {
            g_lanShIn &= ~(1 << k), g_lanShOff = 1;
            LogAnomaly("lantern", "%08lX was changed by someone else since: left as it is, no lantern shadow for this session", kLanSite[k].va);
        } else if (Poke(kLanSite[k].va, kLanSite[k].stock, 5)) g_lanShIn &= ~(1 << k);
    }
}
static void LanShDie(const char *what)
{
    if (g_lanShOff) return;
    g_lanShOff = 1;  // (our calls only pass on from here; the bytes go back at the row's next change, not inside a figure's draw)
    g_lanLenOwn = 0, *(float *)0xF2A86C = 2000.0f;
    LogAnomaly("lantern", "%s: no lantern shadow for this session, the shadows are the game's", what);
}
static void LanShApply(void)
{
    const int want = g_lanShadow && !g_lanShOff && !g_lanFault && g_drkLevel != DS_OFF && (g_lanStep != LAN_OFF || g_drkLevel == DS_PITCH);
    int k;
    if (g_lanShIn && (!want || g_lanShIn != 7)) LanShOut();
    if (!want || g_lanShIn || g_lanShOff) return;
    for (k = 0; k < 3 && SiteOk(&kLanSite[k]); ++k) {}
    if (k == 3) for (k = 0; k < (int)(sizeof kLanUse / sizeof kLanUse[0]) && SiteOk(&kLanUse[k]); ++k) {}
    else k = -1 - k;
    if (k < (int)(sizeof kLanUse / sizeof kLanUse[0])) {
        g_lanShOff = 1;
        LogAnomaly("lantern", "the shadow code at %08lX is not the game's: nothing changed there, no lantern shadow for this session (another mod?)",
                   k < 0 ? kLanSite[-1 - k].va : kLanUse[k].va);
        return;
    }
    for (k = 0; k < 3; ++k) {
        if (PokeBranch(kLanSite[k].va, 0xE8, LanTo_(k), 5) && LanOurs(k)) {
            g_lanShIn |= 1 << k;
            continue;
        }
        if (LanOurs(k)) g_lanShIn |= 1 << k;
        LanShOut();
        g_lanShOff = 1;
        LogAnomaly("lantern", "%08lX could not be written: no lantern shadow for this session%s", kLanSite[k].va, g_lanShIn ? " (a place could not be put back yet: it passes the game's own choice on)" : "");
        return;
    }
}
static void LanRowSet(void)  // fxrows.inc: the Lantern row, Lantern Shadows (v3.112.0) or the Darkness row changed
{
    const LONG v = FxrGet(FXR_LANT);
    if (v != g_lanStep) {
        InterlockedExchange(&g_lanStep, v), g_lanS.said = 0;
        if (LogQuota(&g_lanQ, 10)) Log("lantern: %s%s", kLanName[v], v && g_drkLevel == DS_OFF ? " (it burns while Darkness is on)" : "");
    }
    if (FxrGet(FXR_LRANGE) != g_lanRange || FxrGet(FXR_LBRIGHT) != g_lanBright) {  // v4.7.0 BARS: nothing to put in: the next picture has them
        InterlockedExchange(&g_lanRange, FxrGet(FXR_LRANGE)), InterlockedExchange(&g_lanBright, FxrGet(FXR_LBRIGHT));
        if (LogQuota(&g_lanQ, 10)) Log("lantern: range %.1f m (%.0f), brightness %d %%", LanMetres((int)g_lanRange), LanReachOf((int)g_lanRange), LanPercent((int)g_lanBright));
    }
    LanShApply();
    g_lpaOn = FxrGet(FXR_LPASS);  // v3.112.0 LSH: the row Lantern Shadows ([ScreenEffects] LanternPass)
    LpaApply();  // v3.92 L6
}
static void LsReadIni(void);  // v3.95.1 SOFT: lantern_soft.inc
static void LpaReadLift(void);  // v3.102.0 NITE: lantern_pass.inc
static void LanReadIni(int atInit)  // the start, and an edit of the ini outside the game (items.inc SpIniPoll)
{
    int f = (int)GetPrivateProfileIntA("ScreenEffects", "LanternFlicker", 100, g_iniPath);
    g_lanFlick = f < 0 ? 0 : f > 100 ? 100 : f;
    g_lanShadow = GetPrivateProfileIntA("ScreenEffects", "LanternShadow", 1, g_iniPath) != 0;
    LsReadIni();  // v3.95.1 SOFT
    LpaReadLift();  // v3.102.0 NITE
    if (!atInit) FxrLanternShow();
    LanRowSet();
}
static void LanInstall(void) { LanReadIni(1); }
