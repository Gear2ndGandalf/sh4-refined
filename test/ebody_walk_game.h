// v3.94.0 WALK: a stand-in for the game under src\ebody_walk.inc: the player block, her animation set, the general table and
// the bank's clips at the game's own addresses (the exe's image starts at 0x400000 and holds g_game, so they are plain
// memory), and the calls 0x52E740 / 0x52E770 / 0x52E7A0 / 0x55BB40 / 0x5736D0 / 0x52E980 as jumps to functions here that
// behave as the game's (state changes, blend nodes, playback) and write down every call. Test files only.
#ifndef EBODY_WALK_GAME_H
#define EBODY_WALK_GAME_H
static unsigned char g_game[0x1800000];
#define GM_P ((BYTE *)0x10A0F20)
#define GM_PN 0x500
#define GM_SET ((BYTE *)0x1300000)      // the animation set, its nodes and controllers
#define GM_SETN 0x800
#define GM_NODE(i) (GM_SET + 0x200 + (i) * 0x100)  // 0 one clip, 1 a walk / run blend, 2 a clip with a leg layer
#define GM_ANIM(i) (GM_SET + 0x600 + (i) * 0x40)   // controllers: 0 the clip, 1 blend A, 2 blend B, 3 the layer
#define GM_ROW ((BYTE *)0x694C08)
#define GM_ROWN (0x60 * 16)
#define GM_CLIPS ((BYTE *)0x1310000)    // 0x20 bytes a slot
#define GM_MODEL ((BYTE *)0x1320000)    // the body model: +8 the offset of the rest matrices
#define GM_FPS (*(int *)0x5D5248)
#define GM_I(p, o) (*(int *)((BYTE *)(p) + (o)))
#define GM_F(p, o) (*(float *)((BYTE *)(p) + (o)))
#define GM_PTR(p, o) (*(BYTE **)((BYTE *)(p) + (o)))

typedef struct { int fn, a, b; float f; DWORD row6, row13; } GmCall;  // the rows' clips as the call saw them
static GmCall g_gmLog[64];
static int g_gmN, g_gmSlots, g_gmRefuse;  // calls of this tick; entries of the bank; 1 = the game refuses a state change
static void GmNote(int fn, int a, int b, float f)
{
    GmCall *c = &g_gmLog[g_gmN < 63 ? g_gmN++ : 63];
    c->fn = fn, c->a = a, c->b = b, c->f = f, c->row6 = *(DWORD *)(GM_ROW + 6 * 16), c->row13 = *(DWORD *)(GM_ROW + 13 * 16);
}
static BYTE *GmClip(DWORD key)
{
    const int slot = (int)((key >> 16) & 0xFF);
    BYTE *c = GM_CLIPS + slot * 0x20;
    return (key & 0xFF00FFFFu) == 0xF000F20Au && slot < g_gmSlots && *(DWORD *)c ? c : NULL;
}
static void *__cdecl GmResolve(DWORD key) { GmNote(0x5736D0, (int)key, 0, 0.0f); return GmClip(key); }
static int __cdecl GmBlend(void *set, float s) { GmNote(0x55BB40, set == (void *)GM_SET, 0, s); GM_F(GM_SET, 0x10) = s; return 0; }
static void GmPut(BYTE *anim, int state) { GM_PTR(anim, 0) = GmClip(*(DWORD *)(GM_ROW + state * 16)), GM_I(anim, 0x34) = 0; }
static void GmState(int state, int var)
{
    GM_F(GM_SET, 0x10) = state == 0 && GM_I(GM_P, 0x3B8) < 7 ? 0.66f : GM_F(GM_ROW, state * 16 + 8);
    GmPut(GM_ANIM(0), state);
    if (var) GmPut(GM_ANIM(3), var);
    GM_I(GM_P, 0x3C4) = var ? 2 : 0, GM_I(GM_P, 0x3C8) = var >= 7 && var <= 10 ? var : 0;
    GM_I(GM_P, 0x3B8) = state, GM_I(GM_P, 0x3BC) = var;
    GM_PTR(GM_P, 0x1B8) = GM_PTR(GM_P, 0x1B4) = GM_ANIM(0);
}
static int __cdecl GmStateSet(int *p, int state)
{
    GmNote(0x52E740, state, p == (int *)GM_P, 0.0f);
    if (state != GM_I(GM_P, 0x3B8) && !p[0] && !g_gmRefuse) GmState(state, 0);
    return 0;
}
static int __cdecl GmStateVar(int *p, int state, int var)
{
    GmNote(0x52E770, state, var, 0.0f);
    if ((state != GM_I(GM_P, 0x3B8) || var != GM_I(GM_P, 0x3BC)) && !p[0] && !g_gmRefuse) GmState(state, var);
    return 0;
}
static int __cdecl GmStateMix(BYTE *p, int state, int var, float w)
{
    GmNote(0x52E7A0, state, var, w);
    if (state != GM_I(p, 0x3B8) || var != GM_I(p, 0x3BC)) {
        if (!(state == 1 && GM_I(p, 0x3B8) < 3)) GM_F(GM_SET, 0x10) = GM_F(GM_ROW, state * 16 + 8);
        else GM_F(GM_SET, 0x10) = 0.0f;  // a cut
        GmPut(GM_ANIM(1), state), GmPut(GM_ANIM(2), var);
        GM_I(p, 0x3B8) = state, GM_I(p, 0x3BC) = var, GM_I(p, 0x3C4) = 1, GM_I(p, 0x3C8) = 0;
        GM_PTR(p, 0x1B8) = GM_PTR(p, 0x1B4) = GM_NODE(1) + 0x48;
    }
    GM_F(GM_NODE(1), 0x48 + 0xC) = w;
    return 0;
}
static void GmRun(BYTE *anim, float speed)
{
    const short *h = (const short *)GM_PTR(anim, 0);
    int t = GM_I(anim, 0x34) + (int)(speed * 7680.0f / (float)GM_FPS), end;
    if (!h || h[2] <= 0) return;
    end = h[2] << 8;
    GM_I(anim, 0x34) = h[3] & 1 ? t % end : (t > end ? end : t);
}
static int __cdecl GmSpeedTick(BYTE *p)  // 0x52E980
{
    float s = GM_F(GM_ROW, GM_I(p, 0x3B8) * 16 + 4);
    if (GM_F(p, 0x3D0) > 0.0f) s *= GM_F(p, 0x3D0);
    GM_F(p, 0x3D0) = 0.0f;
    if (GM_I(p, 0x3C4) == 1) {
        GmRun(GM_ANIM(1), s);
        GmRun(GM_ANIM(2), s);
    } else {
        GmRun(GM_ANIM(0), s);
    }
    return 0;
}
static void GmHook(DWORD at, void *to)
{
    *(BYTE *)at = 0xE9, *(DWORD *)(at + 1) = (DWORD)to - at - 5;
}
static int GmInit(void)  // 0 = the image does not cover the game's addresses
{
    static const struct { int row, slot; float speed, blend; } kRow[] = {
        { 0, 0, 1.0f, 0.33f }, { 1, 1, 1.15f, 0.33f }, { 2, 2, 1.15f, 0.1f }, { 3, 3, 1.15f, 0.33f }, { 4, 4, 1.15f, 0.33f },
        { 5, 5, 1.15f, 0.1f }, { 6, 6, 1.15f, 0.33f }, { 7, 20, 1.0f, 0.33f }, { 8, 21, 1.0f, 0.33f }, { 9, 22, 1.0f, 0.33f },
        { 10, 23, 1.0f, 0.33f }, { 11, 25, 1.0f, 0.33f }, { 12, 27, 1.0f, 0.33f }, { 13, 26, 1.0f, 0.33f } };  // the exe's table
    DWORD old;
    int i;
    if ((DWORD)g_game > 0x52E000 || (DWORD)g_game + sizeof g_game < 0x13D9000) return 0;
    if (!VirtualProtect((void *)0x52E000, 0x46000, PAGE_EXECUTE_READWRITE, &old)) return 0;
    GmHook(0x52E740, (void *)GmStateSet), GmHook(0x52E770, (void *)GmStateVar), GmHook(0x52E7A0, (void *)GmStateMix);
    GmHook(0x55BB40, (void *)GmBlend), GmHook(0x5736D0, (void *)GmResolve), GmHook(0x52E980, (void *)GmSpeedTick);
    {   // (VirtualQuery walks a region page by page: a page of another protection after each place we ask about keeps it short)
        static const DWORD kEnd[4] = { 0x696000, 0x10A2000, 0x1301000, 0x1312000 };
        for (i = 0; i < 4; ++i) VirtualProtect((void *)kEnd[i], 0x1000, PAGE_EXECUTE_READWRITE, &old);
    }
    FlushInstructionCache(GetCurrentProcess(), (void *)0x52E000, 0x46000);
    for (i = 0; i < (int)(sizeof kRow / sizeof kRow[0]); ++i) {
        BYTE *r = GM_ROW + kRow[i].row * 16;
        *(DWORD *)r = 0xF000F20Au | ((DWORD)kRow[i].slot << 16), GM_F(r, 4) = kRow[i].speed, GM_F(r, 8) = kRow[i].blend, GM_I(r, 12) = kRow[i].row ? 1 : 0;
    }
    return 1;
}
// The banks: the clip heads (frames, loop) of Playable Eileen v1.41's own files, [2] and [3] without what their names say
enum { GMB_HEALTHY, GMB_INJURED, GMB_HEALTHY_OLD, GMB_INJURED_WIDE, GMB_BARE, GMB_N };
static void GmBank(int bank)
{
    static const short kH[][3] = { { 0, 55, 1 }, { 1, 24, 1 }, { 2, 24, 0 }, { 3, 28, 1 }, { 4, 22, 1 }, { 5, 22, 1 }, { 6, 28, 1 }, { 20, 24, 1 },
        { 21, 28, 1 }, { 22, 28, 1 }, { 23, 28, 1 }, { 25, 30, 0 }, { 26, 28, 1 }, { 27, 30, 0 }, { 223, 49, 1 } };
    static const short kI[][3] = { { 0, 55, 1 }, { 1, 24, 1 }, { 2, 24, 1 }, { 3, 51, 0 }, { 4, 16, 1 }, { 5, 16, 1 }, { 6, 45, 0 }, { 20, 60, 1 },
        { 21, 60, 1 }, { 22, 60, 1 }, { 23, 60, 1 }, { 25, 30, 0 }, { 26, 30, 0 }, { 27, 24, 1 }, { 223, 24, 1 } };
    const int inj = bank == GMB_INJURED || bank == GMB_INJURED_WIDE;
    const short (*t)[3] = inj ? kI : kH;
    int i;
    memset(GM_CLIPS, 0, 0x100 * 0x20);
    for (i = 0; i < 15; ++i) {
        BYTE *c = GM_CLIPS + t[i][0] * 0x20;
        *(DWORD *)c = 0xFF010001u, *(short *)(c + 4) = t[i][1], *(short *)(c + 6) = t[i][2];
    }
    if (bank == GMB_INJURED_WIDE) *(short *)(GM_CLIPS + 223 * 0x20 + 4) = 49;
    if (bank == GMB_BARE) *(short *)(GM_CLIPS + 3 * 0x20 + 6) = 0;  // no strafe loops: she walks for every direction
    g_gmSlots = inj ? 253 : bank == GMB_HEALTHY ? 254 : 200;        // (the old and the bare bank end before slot 223)
}
static void GmBody(void)  // the build: a fresh set, the idle clip
{
    int i;
    memset(GM_P, 0, GM_PN), memset(GM_SET, 0, GM_SETN);
    for (i = 0; i < 3; ++i) GM_PTR(GM_SET, 0x94 + i * 4) = GM_NODE(i);
    GM_I(GM_NODE(1), 0x68) = 0x20;
    GM_PTR(GM_NODE(1), 0x4C) = GM_ANIM(1), GM_PTR(GM_NODE(1), 0x50) = GM_ANIM(2);
    GM_PTR(GM_P, 0x3C0) = GM_SET;
    GM_I(GM_P, 0x3B8) = 0;
    GmState(0, 0);
}

// ---------------------------------------------------------------- what src\hbody.inc gives ebody_walk.inc (stand-ins)
#define HY_P GM_P
#define HY_KEY_BANK 0xF000F20Au
typedef int(__cdecl *HyFnIPI)(void *, int);
typedef int(__cdecl *HyFnIPII)(void *, int, int);
typedef int(__cdecl *HyFnIPIIF)(void *, int, int, float);
typedef int(__cdecl *HyFnIPF)(void *, float);
typedef struct { BYTE *a, *b; } HyCtrls;
static void *HyResolve(unsigned key) { return ((void *(__cdecl *)(unsigned))0x5736D0)(key); }
static void HyBlend(float s) { if (*(void **)(HY_P + 0x3C0)) ((HyFnIPF)0x55BB40)(*(void **)(HY_P + 0x3C0), s); }
static struct { int still; float speed; } g_hy;
static struct { DWORD walkTicks; } g_hyV;
static int g_logs;
static char g_logLast[512];
static void Log(const char *f, ...) { va_list a; va_start(a, f); vsprintf_s(g_logLast, sizeof g_logLast, f, a); va_end(a); ++g_logs; }
static int LogQuota(volatile LONG *n, LONG max) { return InterlockedIncrement(n) <= max; }
// ... and ebody_rows.inc
enum { EYK_BODY, EYK_HEAD, EYK_EYE, EYK_AHEAD, EYK_FEEL, EYK_FOLLOW, EYK_DOWN, EYK_NEAR, EYK_PLAYBACK, EYK_SIDESTEP, EYK_N };
static float g_ey[EYK_N];
static float EyVal(int k) { return g_ey[k]; }
#include "../src/ebody_walk.inc"

// ---------------------------------------------------------------- a tick as ebody.inc runs it
// f / s = her travel ahead / to her right this tick (units per 30 Hz tick), inF / inS = the stick, inOk = the input is of this
// tick; the travel is (dx, dz) with her facing yaw. The counters are those of the pose: a teleport is no step.
typedef struct { float yaw, f, s, inF, inS; int inOk; } GmIn;
static void GmEnv(const GmIn *in, int injured)
{
    g_eb.fps = GM_FPS, g_eb.dt = HyDt(GM_FPS), g_eb.k30 = HyRateK(GM_FPS);
    g_eb.injured = injured, g_eb.slots = (unsigned)g_gmSlots;
    g_eb.inOk = in->inOk, g_eb.inF = in->inF * g_eb.k30, g_eb.inS = in->inS * g_eb.k30;
}
static void GmMove(const GmIn *in)  // the player's place and the place before it
{
    const float fx = sinf(in->yaw), fz = cosf(in->yaw), k = HyRateK(GM_FPS);
    GM_F(GM_P, 0x70) = GM_F(GM_P, 0x40), GM_F(GM_P, 0x78) = GM_F(GM_P, 0x48);
    GM_F(GM_P, 0x40) += (fx * in->f + fz * in->s) * k, GM_F(GM_P, 0x48) += (fz * in->f - fx * in->s) * k;
}
static void GmOurTick(const GmIn *in)
{
    float dx = GM_F(GM_P, 0x40) - GM_F(GM_P, 0x70), dz = GM_F(GM_P, 0x48) - GM_F(GM_P, 0x78), d = sqrtf(dx * dx + dz * dz);
    if (!HyFinite(d) || d > 60.0f) d = dx = dz = 0.0f;
    g_hy.speed = 0.5f * (g_hy.speed + d);
    if (d > 0.5f) g_hy.still = 0;
    else if (g_hy.still < 1000) ++g_hy.still;
    EwTick(sinf(in->yaw), cosf(in->yaw), dx, dz, d);
}
static void GmArms(float *mats, unsigned n)  // rest matrices and a pose of n bones: turns and places from a fixed rule
{
    float *bind = (float *)(GM_MODEL + 0x40);
    unsigned b, k;
    memset(bind, 0, 64 * 40);
    GM_I(GM_MODEL, 8) = 0x40, GM_I(GM_MODEL, 0xC) = (int)n;
    for (b = 0; b < n; ++b) {
        const float a = 0.37f * (float)b, e = 0.21f * (float)b + 0.4f, ca = cosf(a), sa = sinf(a), ce = cosf(e), se = sinf(e);
        float *m = mats + b * 16;
        for (k = 0; k < 3; ++k) bind[b * 16 + 12 + k] = 7.0f * sinf(1.3f * (float)(b + 1) * (float)(k + 1));
        m[0] = ca, m[1] = sa * se, m[2] = -sa * ce, m[3] = 0.0f;
        m[4] = 0.0f, m[5] = ce, m[6] = se, m[7] = 0.0f;
        m[8] = sa, m[9] = -ca * se, m[10] = ca * ce, m[11] = 0.0f;
        m[12] = 40.0f * sinf(0.9f * (float)b), m[13] = -200.0f - 3.0f * (float)b, m[14] = 30.0f * cosf(0.7f * (float)b), m[15] = 1.0f;
    }
}
#endif
