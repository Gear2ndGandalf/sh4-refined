// ================================================================ v3.94.0 CORE: Eileen's first-person body in Room 302, the table and the host
// The user, 2026-12-27: "Start now on showing Eileen's own body when you look down in Room 302." Playable Eileen keeps its sites and, while
// she is played, calls SH4R_Room302Eileen (winmm.def @203, DATA) from them, as it calls SH4R_Room302Body for Henry. Nothing here patches the
// game. Contract: FPBODY_CONTRACT.md (its sections are named below). One body record serves both people (hbody.inc g_hy, g_hy.who): build, end,
// show / hide, near plane and the draw callbacks are Henry's code; here is what is hers: who draws her, the table, a tick's input (g_eb), her
// pose (a port of Playable Eileen v1.41.0's FpPose). Eye, feel and head fold: ebody_cam.inc; walk and held arms: ebody_walk.inc; rows: ebody_rows.inc.
// Without bit 8 in SH4PE_Room302Yield.yield (every Playable Eileen up to v1.41) no line below calls the game or writes to it.

// ---------------------------------------------------------------- the contract (3.1, 3.2, 3.3)
#define EB_TABLE_MAGIC 0x42453352u  // 'R3EB' in memory
#define EB_PE_MAGIC 0x45503352u     // 'R3PE'
#define EB_VARIANT_MAGIC 0x56504853u  // 'SHPV'
typedef int(__cdecl *EbEyeFn)(float *xyz);
typedef struct {                  // the first 52 bytes are laid out as Henry's table (HyTable)
    unsigned magic, version, size;
    HyStageListFn stageList;      // +12 after Playable Eileen made her bank resident (stage 1)
    HyVoidFn afterUpdate;         // +16 every Room 302 tick while she is played
    HyVoidFn destroy;             // +20 Room 302's player destroy, before 0x535DD0
    HyBuildMatsFn buildMats;      // +24 after its springs, before its arm
    HyCamPushFn camPush;          // +28 1 = push *out
    HyReleaseFn release;          // +32 1 = the switch Off, 2 = another bank, 3 = Room 302 gone: forget
    volatile float eyeY, eyeSub, bobMul;  // +36 as Henry's
    unsigned reserved;            // +48
    volatile long wanted;         // +52 1 = Show Body: her bank is loaded with Room 302
    volatile long built;          // +56 0 = no body, else another number for every build
    volatile long shown;          // +60 built and not hidden in the last afterUpdate
    volatile float feel;          // +64 Camera Feel 0 .. 2
    EbEyeFn eye;                  // +68 0x500A29: 1 = xyz replaced
} EbTable;
typedef char EbTableSize[sizeof(EbTable) == 72 && offsetof(EbTable, stageList) == 12 && offsetof(EbTable, release) == 32 &&
                         offsetof(EbTable, eyeY) == 36 && offsetof(EbTable, bobMul) == 44 && offsetof(EbTable, wanted) == 52 &&
                         offsetof(EbTable, built) == 56 && offsetof(EbTable, shown) == 60 && offsetof(EbTable, feel) == 64 &&
                         offsetof(EbTable, eye) == 68 ? 1 : -1];
typedef struct {                  // SH4PE_Room302Eileen (dsound.dll, DATA), written before each afterUpdate
    unsigned magic, version, size;
    volatile long inOk;           // +12 inF / inS are of this tick
    volatile float inF, inS;      // +16
    volatile long collapse;       // +24
    volatile float drop;          // +28
    unsigned reserved[2];
} EbPeState;
typedef char EbPeStateSize[sizeof(EbPeState) == 40 && offsetof(EbPeState, inOk) == 12 && offsetof(EbPeState, collapse) == 24 &&
                           offsetof(EbPeState, drop) == 28 ? 1 : -1];
typedef struct {                  // SH4PE_Variant (dsound.dll, DATA): only what is read here
    unsigned magic, version;
    long skip[9];
    volatile long cur[3];         // +0x2C injured 0 / 1; outfit 0 Casual, 1 Dress, 2 Nurse; 0 Bloody, 1 Clean, -1 one file for both
} EbPeVariant;
typedef char EbPeVariantCur[offsetof(EbPeVariant, cur) == 0x2C ? 1 : -1];

// ---------------------------------------------------------------- who draws her (section 1), pure
enum { EB_PART_NONE, EB_PART_BAD, EB_PART_OK };
typedef struct {
    int peMapped;          // dsound.dll with SH4PE_Patches is in the process
    int yieldExp;          // ... with SH4PE_Room302Yield, magic 'R302'
    unsigned yieldVersion; // v2 has the bank's fields
    int decided;
    unsigned yieldMask;
    int state, variant;    // EB_PART_*: SH4PE_Room302Eileen, SH4PE_Variant
    int atTick;            // the first game tick (every DllMain has run)
} EbHostIn;
static int EbDecideHost(const EbHostIn *in)
{
    if (!in->peMapped) return EB_HOST_NO_PE;
    if (!in->yieldExp) return EB_HOST_OLD_PE;
    if (!in->decided) return !in->atTick ? EB_HOST_WAIT : in->state == EB_PART_NONE ? EB_HOST_OLD_PE : EB_HOST_PE_NO;  // (its Init never decided)
    if (in->yieldMask & R3_EBODY)  // it leaves her to us: whole or not at all
        return in->yieldVersion >= 2u && in->state == EB_PART_OK && in->variant == EB_PART_OK ? EB_HOST_US : EB_HOST_NONE;
    return in->state == EB_PART_NONE ? EB_HOST_OLD_PE : EB_HOST_PE_NO;
}
static const char *const kEbHostName[6] = { "waiting for Playable Eileen", "Playable Eileen's sites (they call SH4 Refined)",
                                            "none (this Playable Eileen draws her itself)",
                                            "none (Playable Eileen keeps her: [Room302] HandOver=0 or its sites failed)", "none (no Playable Eileen)",
                                            "none (see the lines above)" };

// ---------------------------------------------------------------- state
static void __cdecl EbCbStageList(int stage);
static void __cdecl EbCbAfterUpdate(void);
static void __cdecl EbCbDestroy(void);
static void __cdecl EbCbBuildMats(BYTE *obj, float *mats);
static int __cdecl EbCbCamPush(const float *m, float *out);
static void __cdecl EbCbRelease(int why);
static int __cdecl EbCbEye(float *xyz);
EbTable SH4R_Room302Eileen = { EB_TABLE_MAGIC, 1, sizeof(EbTable), EbCbStageList, EbCbAfterUpdate, EbCbDestroy, EbCbBuildMats, EbCbCamPush, EbCbRelease,
                               HY_STOCK_EYEY, HY_STOCK_EYESUB, HY_STOCK_BOBMUL, 0, 1, 0, 0, 1.0f, EbCbEye };
static const EbPeState *g_ebPe;
static const EbPeVariant *g_ebVar;
static int g_ebHostSaid = -1, g_ebFirst;
static long g_ebSerial;                       // the last build's number
static long g_ebLookSeen;                     // SH4R_Room302.lookTicks as last read
static DWORD g_ebStartKey;                    // the clip key g_eb.startClip was worked out for
static void (*g_ebArmTick)(void), (*g_ebArmEnd)(int go), (*g_ebArmDraw)(const BYTE *mdl, float *mats);  // v3.98.0 ARM: her reaching hand (earm.inc sets them when it is ours, else NULL)
static int g_ebTicking;                       // v3.98.0 ARM: inside her afterUpdate: a body that ends there lets a waiting door go in this frame
static int g_ebNew;                           // v3.94.0 WHOLE: the tick of a build: its input does not count yet

static void EbFaulted(const char *where);
static int EbMine(void) { return g_hy.built && g_hy.who == HY_WHO_EILEEN; }
static int EbRowOn(void) { return EyRowOn(); }
static int EbHideHead(void) { return EyVal(EYK_HEAD) != 0.0f; }
static float EbNearClip(void) { return EyVal(EYK_NEAR); }
static float EbHideDist(void)                 // Playable Eileen's FpLate: the walk's lean, the look down, Camera Ahead and a low Eye Height
{
    const float h = EyVal(EYK_EYE);
    return 96.0f + EyVal(EYK_AHEAD) + (h < 322.0f ? 0.8f * (322.0f - h) : 0.0f);
}
static int EbHostActive(void) { return g_ebHost == EB_HOST_US; }

// ---------------------------------------------------------------- the host
static int EbPart(const char *name, unsigned magic, unsigned size, const void **out)  // size 0: the export has no size field
{
    const unsigned *p;
    *out = NULL;
    if (!g_r3Pe || !HasExport(g_r3Pe, name)) return EB_PART_NONE;
    p = (const unsigned *)GetProcAddress(g_r3Pe, name);
    if (!p || p[0] != magic || p[1] < 1u || (size && p[2] < size)) return EB_PART_BAD;
    *out = p;
    return EB_PART_OK;
}
static void EbWanted(void)  // what Playable Eileen reads outside a tick
{
    const float f = EyVal(EYK_FEEL);
    SH4R_Room302Eileen.wanted = EbRowOn() && !g_ebFault && (g_ebHost == EB_HOST_US || g_ebHost == EB_HOST_WAIT);
    SH4R_Room302Eileen.feel = !(f > 0.0f) ? 0.0f : f > 2.0f ? 2.0f : f;
}
static void EbDecide(int atTick, const char *when)
{
    static const char *const kPart[3] = { "missing", "not in the agreed form", "there" };
    EbHostIn in;
    int host;
    memset(&in, 0, sizeof in);
    in.atTick = atTick;
    in.peMapped = g_r3Pe != NULL;
    __try {
        in.yieldExp = g_r3Yield != NULL;
        in.yieldVersion = g_r3Yield ? g_r3Yield->version : 0u;
        in.decided = g_r3Yield && g_r3Yield->decided;
        in.yieldMask = g_r3Yield ? (unsigned)g_r3Yield->yield : 0u;
        in.state = EbPart("SH4PE_Room302Eileen", EB_PE_MAGIC, sizeof(EbPeState), (const void **)&g_ebPe);
        in.variant = EbPart("SH4PE_Variant", EB_VARIANT_MAGIC, 0, (const void **)&g_ebVar);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        in.state = in.variant = EB_PART_BAD;
    }
    host = g_ebFault ? EB_HOST_NONE : EbDecideHost(&in);
    InterlockedExchange(&g_ebHost, host);
    EbWanted();
    if (host == g_ebHostSaid) return;
    g_ebHostSaid = host;
    if (host == EB_HOST_NO_PE) return;  // (no Eileen in this game: nothing to say)
    if (host == EB_HOST_NONE && !g_ebFault)
        LogAnomaly("room 302", "eileen's body: Playable Eileen leaves her to SH4 Refined (yield %u), but SH4PE_Room302Yield is v%u, SH4PE_Room302Eileen %s, "
                   "SH4PE_Variant %s: no body of hers this session", in.yieldMask, in.yieldVersion, kPart[in.state], kPart[in.variant]);
    Log("eileen's body: host %s (%s): SH4R_Room302 offers %u (bit 8 = Eileen's body), SH4R_Room302Eileen 'R3EB' v%u size %u; Playable Eileen v%lu.%lu: "
        "decided %d, yield %u, SH4PE_Room302Eileen %s; Show Body %d, Hide Head %d, Eye Height %g, Camera Ahead %g, Camera Feel %g",
        kEbHostName[host], when, SH4R_Room302.offer, SH4R_Room302Eileen.version, SH4R_Room302Eileen.size, g_r3PeVer >> 16, g_r3PeVer & 0xFFFF,
        in.decided, in.yieldMask, kPart[in.state], EbRowOn(), EbHideHead(), EyVal(EYK_EYE), EyVal(EYK_AHEAD), EyVal(EYK_FEEL));
}
static int EbCalls(void)  // the callbacks act only when Playable Eileen left her to us
{
    if (g_ebHost == EB_HOST_WAIT) EbDecide(0, "asked again");
    return g_ebHost == EB_HOST_US && !g_ebFault;
}
static void EbInstall(void) { EbDecide(0, "at start"); }  // DllMain, after R3Probe
static void EbTick(void)  // every game tick (HyTick)
{
    __try {
        if (g_ebHost == EB_HOST_WAIT) EbDecide(1, "first game tick");
        if (!g_ebFirst) {
            g_ebFirst = 1;
            if (g_ebHost == EB_HOST_US) EyTick();  // the user's values from Playable Eileen, once, before Room 302 can load
        }
        EbWanted();
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        EbFaulted("the tick");
    }
}

// ---------------------------------------------------------------- the record's ends
static void EbStock(void)
{
    SH4R_Room302Eileen.eyeY = HY_STOCK_EYEY, SH4R_Room302Eileen.eyeSub = HY_STOCK_EYESUB, SH4R_Room302Eileen.bobMul = HY_STOCK_BOBMUL;
}
static void EbBuilt(void)
{
    EcReset();
    EwReset();
    if (++g_ebSerial <= 0) g_ebSerial = 1;
    g_ebStartKey = 0, g_ebNew = 1;
}
static void EbEnded(void)
{
    if (g_ebArmEnd) g_ebArmEnd(g_ebTicking);  // v3.98.0 ARM: no wait outlives her body
    EcReset();
    EwReset();
    EbStock();
    SH4R_Room302Eileen.built = 0, SH4R_Room302Eileen.shown = 0;
    if (g_ebFault && g_ebHost == EB_HOST_US) InterlockedExchange(&g_ebHost, EB_HOST_NONE);  // (the end itself faulted)
}
static void EbPublish(void)  // the end of her tick: what Playable Eileen copies
{
    float y, s, m;
    HyEyeValues(HY_STAGE == 1 && EbRowOn() && EbHostActive() && !g_ebFault && !g_hyJoseph, EyVal(EYK_EYE), HyFloorY(), &y, &s, &m);
    if (EbMine()) m = EcBobMul();
    SH4R_Room302Eileen.eyeY = y, SH4R_Room302Eileen.eyeSub = s, SH4R_Room302Eileen.bobMul = m;
    SH4R_Room302Eileen.built = EbMine() ? g_ebSerial : 0;
    SH4R_Room302Eileen.shown = EbMine() && !g_hy.hidden;
    EbWanted();
}

// ---------------------------------------------------------------- a tick's input
static void EbClock(void)
{
    g_eb.fps = *(volatile const int *)0x5D5248;
    g_eb.dt = HyDt(g_eb.fps), g_eb.k30 = HyRateK(g_eb.fps);
}
static void EbInput(void)
{
    const DWORD key = *(const DWORD *)(0x694C08 + 2 * 16);  // the general table's state 2: the start of the walk
    const long look = SH4R_Room302.lookTicks;
    const float yr = SH4R_Room302.yawRate, own = *(const float *)(HY_P + 0x64);
    EbClock();
    g_eb.injured = g_ebVar->cur[0] == 1, g_eb.outfit = g_ebVar->cur[1];
    g_eb.slots = g_hy.bank ? *(const unsigned *)g_hy.bank : 0u;
    if (key != g_ebStartKey) {  // (the bank is the body's own: a new bank is a new body)
        const short *c = (const short *)HyResolve(key);
        g_eb.startClip = c && c[2] > 0 && c[3] == 0;  // frames, loop flag
        g_ebStartKey = key;
    }
    // v3.94.0 WHOLE: no input on the tick of a build, whatever inOk says (after an outfit change it is 1): as in Playable Eileen's own body, whose
    // counters start afresh there, the travel decides which way she steps
    // v3.98.0 MOVE: with bit 32 ours her inOk stays 0: the input is our own hook's (emove.inc)
    g_eb.inOk = (g_ebMove.mine ? g_ebMove.inOk : g_ebPe->inOk) == 1 && !g_ebNew, g_ebNew = 0;
    g_eb.inF = !g_eb.inOk ? 0.0f : g_ebMove.mine ? g_ebMove.inF : g_ebPe->inF;
    g_eb.inS = !g_eb.inOk ? 0.0f : g_ebMove.mine ? g_ebMove.inS : g_ebPe->inS;
    g_eb.collapse = g_ebPe->collapse, g_eb.drop = g_ebPe->drop;
    // the turn of this tick's look: ours when it ran, else the game's own (Playable Eileen's FpLookRatesYielded)
    if (look != g_ebLookSeen && HyFinite(yr)) g_eb.yawRate = yr;
    else g_eb.yawRate = HyFinite(own) ? own : 0.0f;
    g_ebLookSeen = look;
    g_eb.shown = !g_hy.hidden;
}

// ---------------------------------------------------------------- the pose (2.2, Playable Eileen's FpPose)
#define EB_BODY_TAU 0.07f      // her body trails a turn: s, at most 10 degrees, times Camera Feel
#define EB_BODY_LAG 0.1745f
#define EB_BODY_BACK 23.0f     // her root behind the player's point: 6 (head joint ahead of the root) + 17 (her eyes ahead of the joint)
static void EbPose(void)
{
    const float *cam = HY_DRAWN, feel = EyVal(EYK_FEEL);
    float p2[2], f2[2], yaw, dx, dz, d;
    const int ours = EcDrawn(cam, p2, f2);
    EbInput();
    if (ours) {
        yaw = atan2f(f2[0], f2[1]);
        if (!HyFinite(yaw) || (f2[0] == 0.0f && f2[1] == 0.0f)) yaw = *(const float *)(HY_P + 0xA4);
    } else {
        yaw = HyYaw(cam, *(const float *)(HY_P + 0xA4));
    }
    if (feel > 0.0f && g_hy.yawOk) {
        const float most = EB_BODY_LAG * (feel < 1.0f ? feel : 1.0f);
        float e = yaw - g_hy.bodyYaw;
        while (e > 3.1415927f) e -= 6.2831853f;
        while (e < -3.1415927f) e += 6.2831853f;
        e *= expf(-g_eb.dt / (EB_BODY_TAU * feel));
        e = e > most ? most : (e < -most ? -most : e);
        g_hy.bodyYaw = yaw - e;
    } else {
        g_hy.bodyYaw = yaw;
    }
    g_hy.yawOk = 1;
    g_hy.fx = sinf(g_hy.bodyYaw), g_hy.fz = cosf(g_hy.bodyYaw);
    g_hy.vx = sinf(yaw), g_hy.vz = cosf(yaw);
    // behind the player's point the drawn eye was made from, whatever the pitch; a camera that is not ours (her first tick): the point now
    g_hy.baseX = ours ? p2[0] : *(const float *)(HY_P + 0x40);
    g_hy.baseZ = ours ? p2[1] : *(const float *)(HY_P + 0x48);
    g_hy.pos[0] = g_hy.baseX - g_hy.fx * EB_BODY_BACK;
    g_hy.pos[1] = HyFloorY() + EyVal(EYK_DOWN);
    g_hy.pos[2] = g_hy.baseZ - g_hy.fz * EB_BODY_BACK;
    g_hy.pos[3] = 1.0f;
    ((HyFnIPPF)0x421B30)(g_hy.quat, (const void *)0x6112D0, g_hy.bodyYaw);  // MathQuatFromAxisAngle about (0, 1, 0)
    ((HyFnIPP)0x55C330)(HY_OBJ, g_hy.quat);  // ModelSetRotation
    ((HyFnIPP)0x55C360)(HY_OBJ, g_hy.pos);   // ModelSetPosition
    dx = *(const float *)(HY_P + 0x40) - *(const float *)(HY_P + 0x70);
    dz = *(const float *)(HY_P + 0x48) - *(const float *)(HY_P + 0x78);
    d = sqrtf(dx * dx + dz * dz);
    if (!HyFinite(d) || d > 60.0f) d = dx = dz = 0.0f;  // a teleport is no step
    g_hy.speed = 0.5f * (g_hy.speed + d);
    if (d > 0.5f) g_hy.still = 0;
    else if (g_hy.still < 1000) ++g_hy.still;
    EwTick(g_hy.fx, g_hy.fz, dx, dz, d);
    ((HyFnIP)0x52E980)(HY_P);  // PlayerAnimSpeedTick: advances the clips and builds the pose
    EcTick(g_hy.fx, g_hy.fz, dx, dz);
}
static int EbOurCamera(void)
{
    float p2[2], f2[2];
    return EcDrawn(HY_DRAWN, p2, f2) != 0;
}

// ---------------------------------------------------------------- the draw (2.0 order 5: Playable Eileen's FpCollapseHead)
static int EbFoldDraw(float *mats, int *shifted)
{
    float p2[2], f2[2], sx = 0.0f, sz = 0.0f;
    int n;  // v3.98.0 ARM
    if (EcDrawn(HY_DRAWN, p2, f2)) sx = p2[0] - g_hy.baseX, sz = p2[1] - g_hy.baseZ;  // the camera drawn is newer than the pose
    HyFoldDraw(mats, g_hy.bones, sx, sz, 0, g_hy.saved, shifted);  // (the shift only)
    EwOutArm(g_hy.mdl, mats, g_hy.bones);
    n = EbHideHead() ? EcFold(mats, g_hy.bones, g_hy.fx, g_hy.fz, g_hy.saved) : 0;
    if (g_ebArmDraw) g_ebArmDraw(g_hy.mdl, mats);  // v3.98.0 ARM: last, on the final matrices of this draw
    return n;
}
// a redraw of ours (room302.inc R3HeadFold): the matrices as her own draw left them, the head folded into a copy
static int EbRedrawFold(const float *mats, float *copy, unsigned n)
{
    float saved[HY_FOLD_N][16];
    if (n != g_hy.bones || n > R3_FOLD_MAX) return 0;
    memcpy(copy, mats, (size_t)n * 64);
    return EcFold(copy, n, g_hy.fx, g_hy.fz, saved);
}

// ---------------------------------------------------------------- the table's callbacks (game thread)
static void EbFaulted(const char *where)
{
    if (g_ebArmEnd) g_ebArmEnd(1), g_ebTicking = 0;  // v3.98.0 ARM
    HyFaultedOf(HY_WHO_EILEEN, where);
    InterlockedExchange(&g_ebHost, EB_HOST_NONE);
    EbStock();
    SH4R_Room302Eileen.built = 0, SH4R_Room302Eileen.shown = 0;
    EbWanted();
}
static void __cdecl EbCbStageList(int stage)
{
    __try {
        g_hyWho = HY_WHO_EILEEN;
        if (EbCalls()) HyCoreStageList(stage);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        EbFaulted("stageList");
    }
}
static void __cdecl EbCbAfterUpdate(void)
{
    __try {
        if (!EbCalls()) {
            EbStock();
            return;
        }
        HyTurn(HY_WHO_EILEEN);
        g_ebTicking = 1;  // v3.98.0 ARM
        HyCoreAfterUpdate();
        g_ebTicking = 0;
        g_ebMove.inOk = 0;  // v3.98.0 MOVE: an input counts for one tick
        EbPublish();
        if (g_ebArmTick) g_ebArmTick();  // v3.98.0 ARM: what her hand reaches for, after the pose
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        EbFaulted("afterUpdate");
    }
}
static void __cdecl EbCbDestroy(void)
{
    __try {
        if (!EbCalls() && !EbMine()) return;
        HyTurn(HY_WHO_EILEEN);
        HyCoreDestroy();
        EbStock();
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        EbFaulted("destroy");
    }
}
static void __cdecl EbCbBuildMats(BYTE *obj, float *mats)
{
    __try {
        if (g_ebHost == EB_HOST_US && EbMine()) HyCoreBuildMats(obj, mats);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        EbFaulted("buildMats");
    }
}
static int __cdecl EbCbCamPush(const float *m, float *out)
{
    __try {
        if (!EbCalls() || !EbMine() || m != HY_VIEW || HY_STAGE != 1 || !EbRowOn()) return 0;
        return EcPush(m, out) == 1;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        EbFaulted("camPush");
        return 0;
    }
}
static int __cdecl EbCbEye(float *xyz)
{
    __try {
        float e[3];
        // (before her body stands EcEye gives her height only, as Playable Eileen does: no jump when it is built)
        if (!EbCalls() || (g_hy.built && !EbMine()) || !xyz || HY_STAGE != 1 || !EbRowOn() || HyJoseph(1, HY_VARIANT, HY_FLAGS)) return 0;
        EbClock();
        memcpy(e, xyz, sizeof e);
        if (EcEye(e) != 1 || !HyFinite(e[0]) || !HyFinite(e[1]) || !HyFinite(e[2])) return 0;
        memcpy(xyz, e, sizeof e);
        return 1;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        EbFaulted("eye");
        return 0;
    }
}
static void __cdecl EbCbRelease(int why)  // the body is gone before this returns
{
    __try {
        if (!EbCalls() && !EbMine()) return;
        g_hyWho = HY_WHO_EILEEN;
        if (LogQuota(&g_hyLogRel[HY_WHO_EILEEN], 100))
            Log("eileen's body: Playable Eileen's release(%d)%s", why, g_hy.built ? "" : " (no body built: nothing to do)");
        if (g_ebArmEnd) g_ebArmEnd(why == 2);  // v3.98.0 ARM: another outfit: a pressed door goes at once; Off and a room left: the press is forgotten
        if (g_hy.built) HyEnd(why == 1 ? HYE_RELEASE1 : why == 2 ? HYE_RELEASE2 : HYE_RELEASE3);
        EbStock();
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        EbFaulted("release");
    }
}
