// ================================================================ v3.62 HY362: Henry's first-person body in Room 302
// The user (2026-11-28): "I would like Henry's body to work with Refined Mod since not everyone will have Playable
// Eileen installed." Playable Eileen keeps Eileen's body; SH4 Refined draws Henry's. Plan, sites, risks and the live
// checklist: staging\v362_feedback\w12_henry\PLAN.md. Pure parts: hbody_sim.h (test\hbody_sim_test.c). Included by
// room302.inc (its probe g_r3Pe / g_r3Yield, its page OP_R302, its tick R3Tick).
//
// One body core, two hosts (hbody_sim.h HyDecideHost):
//   PE      Playable Eileen v1.26+ keeps every site and, while it is Off (Henry), calls the table SH4R_Room302Body
//           (winmm.def @201, DATA) from them: stageList (0x4F34A6, after it made the vanilla bank resident), afterUpdate
//           (0x52E098), destroy (0x52D530), buildMats (0x55C794), camPush (0x4FFBB3), release(1 / 2 / 3); it copies eyeY /
//           eyeSub / bobMul into its eye / bob operands after each afterUpdate. SH4R_Room302 offers bit R3_HBODY (4).
//   NATIVE  no Playable Eileen: SH4 Refined patches the same sites itself (kHyNative: byte-checked against the stock
//           exe, all or none with rollback, listed in SH4WM_Patches; put in at the start when [Room302] HenryBody=1, else
//           at the first switch to On) and loads the vanilla henry01 with Room 302's stage list (the bank the worlds
//           load; FileRequestAsync, the arena checked first).
//   An older Playable Eileen (no SH4PE_Room302Yield v2) holds the sites: the rows are grey ("Needs Playable Eileen 1.26
//   or later."). The user's game had v1.25.0 until 2026-11-28 22:33; v1.26.0 (md5 9f60595a) is installed now.
// The body (a port of Playable Eileen's FpBuild / FpPose / FpWalk / FpTeardown / FpCollapseHead / FpLate with Henry's
// own measured numbers, hbody_sim.h): a draw task with a draw-list entry (kind 1) whose model is the player's model object
// P+0xC0 bound to henry01's body 170 / textures 171 / shadow 172, an animation channel (idle); each Room 302 tick the root
// goes under the drawn camera minus the head pivot, idle or the walk 1 + run 4 mix by the ground speed at his strides;
// the eye turns about a neck pivot (camPush adds the pivot to the camera handed to the next frame); the head folds in the
// bone build (buildMats, only inside our own draw: the pre-draw callback opens it, the post-draw unfolds); hidden in
// cut-scenes, events and scene cameras; the near plane set while it shows and put back only if still ours. Every end of
// a body (destroy, release 1 / 2 / 3, lost, bank change, row Off, stage left, a fault) frees only what is still ours
// (hbody_sim.h HyEndPlan). The bank is never read through the file slot 0x13D1BF0: with Playable Eileen the table is
// SH4PE_Room302Yield.henryBank (+ bankSerial), the entries come from the resolver 0x5736D0 (which it answers).
// v3.63 HB363 (the user's QA 1, 2026-11-29: his body flickered / vanished while walking and Room 302 flickered with it):
// the "a scene camera" test compared the drawn camera with the newest push, but the drawn camera is the push of the frame
// before (hbody_sim.h HyPushRing): it hid him (and put the near plane back to 50) on every frame the eye moved more than
// 1 unit. Proof and checklist: staging\v363_feedback\w3_henry\PLAN.md.

#include "hbody_sim.h"
#include "ebody_env.h"  // v3.94.0 CORE: Eileen's body, who is who (her parts: ebody.inc)
static int Ol4Add(const char *s);  // layout.inc: the layout's text pool (the Options words go through it)

// ---------------------------------------------------------------- game calls (cdecl; SH4Decomp names)
typedef void *(__cdecl *HyFnPV)(void);
typedef void *(__cdecl *HyFnPU)(unsigned);
typedef int(__cdecl *HyFnIU)(unsigned);
typedef int(__cdecl *HyFnII)(int);
typedef int(__cdecl *HyFnIP)(void *);
typedef int(__cdecl *HyFnIPP)(void *, void *);
typedef int(__cdecl *HyFnIPPP)(void *, void *, void *);
typedef int(__cdecl *HyFnIPI)(void *, int);
typedef int(__cdecl *HyFnIPII)(void *, int, int);
typedef int(__cdecl *HyFnIPIIF)(void *, int, int, float);
typedef int(__cdecl *HyFnIPF)(void *, float);
typedef int(__cdecl *HyFnIPPF)(void *, const void *, float);
typedef float(__cdecl *HyFnF)(void);
typedef int(__cdecl *HyFnIF)(float);
typedef int(__cdecl *HyFnIC)(const float *);
#define HY_P ((BYTE *)(ULONG_PTR)0x10A0F20)        // the player block
#define HY_OBJ (HY_P + 0xC0)                        // its embedded model object ([P+0x1B0] in Room 302)
#define HY_VIEW ((const float *)(ULONG_PTR)0x10834D0)  // Room 302's view (rows right, down, forward, eye; y down)
#define HY_DRAWN ((const float *)(ULONG_PTR)0xFD5AC0)  // the drawn camera (gGame.drawCamera)
#define HY_RENDER ((const float *)(ULONG_PTR)0x12E3E30)  // the render camera (DrawCameraSetWorldMatrix's copy)
#define HY_STAGE (*(volatile const DWORD *)(ULONG_PTR)0xFD5A90)
#define HY_VARIANT (*(volatile const int *)(ULONG_PTR)0xFD5AB0)  // v3.88 J: gGame.roomVariant, the loaded version of the room
#define HY_FLAGS ((const unsigned char *)(ULONG_PTR)0x13D80A0)   // v3.88 J: gStoryFlags
#define HY_KEY_BANK 0xF000F20Au  // henry01.bin (file 0x20A); entries 0xF0nnF20A
#define HY_KEY_BODY 0xF0AAF20Au  // entry 170: the body model
#define HY_KEY_TEX 0xF0ABF20Au   // 171: its textures
#define HY_KEY_SHD 0xF0ACF20Au   // 172: its shadow model
#define HY_TASK_NOP 0x401000u    // a `ret`: the update of our draw task (Playable Eileen's FpBuild does the same)
static void *HyResolve(unsigned key) { return ((HyFnPU)0x5736D0)(key); }  // FileLookupResident (PE answers it with its pack)

// ---------------------------------------------------------------- state
static void __cdecl HyCbStageList(int stage);
static void __cdecl HyCbAfterUpdate(void);
static void __cdecl HyCbDestroy(void);
static void __cdecl HyCbBuildMats(BYTE *obj, float *mats);
static int __cdecl HyCbCamPush(const float *m, float *out);
static void __cdecl HyCbRelease(int why);
HyTable SH4R_Room302Body = { HY_TABLE_MAGIC, HY_TABLE_VERSION, sizeof(HyTable), HyCbStageList, HyCbAfterUpdate, HyCbDestroy,
                             HyCbBuildMats, HyCbCamPush, HyCbRelease, HY_STOCK_EYEY, HY_STOCK_EYESUB, HY_STOCK_BOBMUL, 0 };
static volatile LONG g_hyHost = HY_HOST_WAIT;
static int g_hyHostSaid = -1;              // the host last logged
static int g_hyIdx[HYK_N] = { 1, 1, 3, 0, 2, 3, 0 };  // v3.100.0 HENRY: + his hand, Off
static int g_hySnap[HYK_N];
static int g_hySaid[HYK_N];                // an ini value off the rows was logged
static int g_hyNative;                     // the native sites are in
static int g_hyNativeTried;                // ... were tried (a failure is not tried again)
static int g_hyFault;                      // fail-closed: a fault turned the body off for the session
static void (*g_hyArmTick)(void), (*g_hyArmEnd)(int go), (*g_hyArmDraw)(const BYTE *mdl, float *mats);  // v3.100.0 HENRY: his reaching hand (earm.inc sets them when the four sites are ours, else NULL)
static int g_hyTicking;                    // v3.100.0 HENRY: inside his afterUpdate: a body that ends there lets a waiting door go in this frame
static int g_hyHandNo;                     // v3.100.0 HENRY: his hand cannot be in this session (earm.inc EaHisLook): its row is grey
static HyNear g_hyNear;
static struct {
    int built;
    int who;                               // v3.94.0 CORE: HY_WHO_*: whose body this is (one record: both use the player's model object)
    BYTE *task, *entry, *chan;
    DWORD chanWork;
    const BYTE *mdl;                       // the body model (entry 170) it was built from
    const void *bank;                      // PE: henryBank at the build; NATIVE: the model pointer (the resolver's answer)
    long serial;                           // PE: bankSerial at the build
    unsigned bones;
    int hidden, why;                       // the draw state and its reason (HYH_*)
    int still;                             // ticks without travel
    float speed, w, wEase, mEase, push;  // the run-mix weight (and eased), how much he walks (eased 0 .. 1)
    int back;
    float camX, camZ;                      // the drawn eye x / z the pose was placed under (the draw shifts by the difference)
    float pos[4], quat[4];
    int inDraw;                            // our pre-draw ran and the post-draw not yet: the bone build is ours
    float *folded;                         // the matrices folded in this draw (the post-draw puts them back)
    unsigned foldedN;
    float saved[HY_FOLD_N][16];
    float bodyYaw, fx, fz, vx, vz;         // v3.94.0 CORE: hers: the body's yaw (it trails a turn), its facing, the view's own facing
    int yawOk;
    float baseX, baseZ;                    // ... the player's point she was placed behind (the draw shifts by the difference)
    HyPushRing pushes;                     // v3.63 HB363: the eyes of the last cameras camPush handed on (was the newest only)
    int pushed;
} g_hy;
static struct {                            // the visit's counts (the visit line)
    int in;
    DWORD t0, builds, shownTicks, hiddenTicks, walkTicks, folds, shifts, waits;
    float pushMax;
    DWORD camAge[HY_PUSH_N + 1];           // v3.63 HB363: the drawn camera was the push 0 (newest) .. 3 back; [HY_PUSH_N] none of ours
    DWORD nearSets;                        // v3.63 HB363: DrawCameraSetNear calls of ours (a steady body: one at the show, one at the end)
} g_hyV;
static int g_hyJoseph, g_hyJosephSaid;     // v3.88 J: this tick is the opening nightmare (hbody_sim.h HyJoseph); the log said so
static int g_hyWaitSaid;                   // the visit logged why no body was built
// v3.94.0 CORE: one core for two people. g_hyWho = whose call is running (each callback says it), g_hy.who = whose body is built,
// g_hyVWho = whose visit is counted. Henry's quotas are his own, so her lines never use up his.
static int g_hyWho = HY_WHO_HENRY, g_hyVWho = HY_WHO_HENRY;
static const char *const kHyName[2] = { "henry's body", "eileen's body" };
static volatile LONG g_hyLogBuild[2], g_hyLogShow[2], g_hyLogEnd[2], g_hyLogFault[2], g_hyLogVisit[2], g_hyLogStage, g_hyLogRel[2],
    g_hyLogJoseph[2];  // v3.94.0 CORE: [2]: who

static int HyRowOn(void) { return g_hyIdx[HYK_BODY] == 1; }
static int HyHostActive(void) { return g_hyHost == HY_HOST_PE || (g_hyHost == HY_HOST_NATIVE && g_hyNative); }
// v3.94.0 CORE: what differs for her (ebody.inc)
static int EbRowOn(void);                     // Show Body
static int EbHideHead(void);                  // Hide Head
static float EbNearClip(void);
static int EaHisOut(void);                    // v3.100.0 HENRY: his reaching hand is out (earm.inc)
static float EbHideDist(void);                // the camera further away than this is not at her eyes
static int EbHostActive(void);
static int g_ebFault;                         // a fault turned her body off for the session (his stays)
static void EbBuilt(void);                    // the record is filled: her parts start afresh, a new `built` number
static void EbEnded(void);                    // her body is gone: her parts at rest, the game's eye, built 0
static void EbPose(void);
static int EbOurCamera(void);                 // the drawn camera is a push of hers
static int EbFoldDraw(float *mats, int *shifted);
static void EbTick(void);
static void EbInstall(void);
static int HyOn(void) { return g_hyWho == HY_WHO_EILEEN ? EbRowOn() : HyRowOn(); }
static int HyActive(void) { return g_hyWho == HY_WHO_EILEEN ? EbHostActive() : HyHostActive(); }
static int HyFault(void) { return g_hyWho == HY_WHO_EILEEN ? g_ebFault : g_hyFault; }
// her bank, like his with Playable Eileen, is the one SH4PE_Room302Yield names
static int HyBankFromPe(int who) { return who == HY_WHO_EILEEN || g_hyHost == HY_HOST_PE; }

// ---------------------------------------------------------------- the host
static const HyPeYield2 *HyYield2(void)  // SH4PE_Room302Yield when it is version 2 (room302.inc's probe found it)
{
    return g_r3Yield && g_r3Yield->version >= 2u ? (const HyPeYield2 *)g_r3Yield : NULL;
}
static int HyNativeInstall(const char *when);
// atTick: every DllMain has run (Playable Eileen's decided is final). Logs once per new answer.
static void HyDecide(int atTick, const char *when)
{
    HyHostIn in;
    const HyPeYield2 *y2;
    int host;
    memset(&in, 0, sizeof in);
    in.peMapped = g_r3Pe != NULL;
    in.yieldExp = g_r3Yield != NULL;
    in.yieldVersion = g_r3Yield ? g_r3Yield->version : 0u;
    __try {
        y2 = HyYield2();  // (read only: Playable Eileen writes it once, in its DllMain, before decided)
        in.decided = g_r3Yield && g_r3Yield->decided;
        in.yieldMask = g_r3Yield ? (unsigned)g_r3Yield->yield : 0u;
        in.henryBody = y2 ? y2->henryBody : 0;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        in.yieldExp = 0;
    }
    in.atTick = atTick;
    in.nativeOk = !g_r3Pe && (g_hyNative || !g_hyNativeTried);  // (the install itself follows the row, below)
    host = g_hyFault ? HY_HOST_NONE : HyDecideHost(&in);
    if (host == HY_HOST_NATIVE && !g_hyNative && HyRowOn() && !HyNativeInstall(when)) host = HY_HOST_NONE;
    InterlockedExchange(&g_hyHost, host);
    if (host != g_hyHostSaid) {
        g_hyHostSaid = host;
        Log("henry's body: host %s (%s): SH4R_Room302 offers %u (bit 4 = Henry's body), SH4R_Room302Body 'R3HB' v%u size %u; "
            "Playable Eileen %s; [Room302] HenryBody %d, HenryHideHead %d, HenryEyeHeight %g, HenryBodyBack %g, HenryBodyDown %g, "
            "HenryNearClip %g", kHyHostName[host], when, SH4R_Room302.offer, SH4R_Room302Body.version, SH4R_Room302Body.size,
            !in.peMapped ? "not loaded" : !in.yieldExp ? "loaded without SH4PE_Room302Yield" : "loaded (its answer: the next line)",
            g_hyIdx[HYK_BODY], g_hyIdx[HYK_HEAD], HyVal(HYK_EYE, g_hyIdx[HYK_EYE]), HyVal(HYK_BACK, g_hyIdx[HYK_BACK]),
            HyVal(HYK_DOWN, g_hyIdx[HYK_DOWN]), HyVal(HYK_NEAR, g_hyIdx[HYK_NEAR]));
        if (in.peMapped && in.yieldExp)
            Log("henry's body: Playable Eileen v%lu.%lu's SH4PE_Room302Yield v%u: decided %d, yield %u (bit 4 %s), henryBody %ld%s",
                g_r3PeVer >> 16, g_r3PeVer & 0xFFFF, in.yieldVersion, in.decided, in.yieldMask,
                in.yieldMask & R3_HBODY ? "set: its Off Room 302 sites call SH4 Refined" : "clear", in.henryBody,
                in.yieldVersion < 2u ? " (older than 1.26: no Henry body fields; the Henry's Body rows are grey)"
                : host == HY_HOST_PE_NO ? " (it keeps the body: its [Room302] HandOver=0 or its body sites failed; see its log)"
                : host == HY_HOST_WAIT ? " (not decided yet: asked again on the first game tick)" : "");
    }
}
static void HyHostRefresh(void)  // the menu and the callbacks: a waiting answer is asked again
{
    if (g_hyHost == HY_HOST_WAIT) HyDecide(0, "asked again");
}

// ---------------------------------------------------------------- the values Playable Eileen copies (and the native eye reads)
static float HyFloorY(void) { return *(const float *)(HY_P + 0x44) + HY_FLOOR; }
static void HyValuesStock(void)
{
    SH4R_Room302Body.eyeY = HY_STOCK_EYEY, SH4R_Room302Body.eyeSub = HY_STOCK_EYESUB, SH4R_Room302Body.bobMul = HY_STOCK_BOBMUL;
}
static void HyValuesNow(void)  // afterUpdate (game thread): the row's eye height, floor-relative; the game's bob
{
    float y, s, m;
    HyEyeValues(HyRowOn() && HyHostActive() && !g_hyFault && !g_hyJoseph, HyVal(HYK_EYE, g_hyIdx[HYK_EYE]), HyFloorY(), &y, &s, &m);
    SH4R_Room302Body.eyeY = y, SH4R_Room302Body.eyeSub = s, SH4R_Room302Body.bobMul = m;
}

// ---------------------------------------------------------------- the near plane
static void HyNearSet(int show)
{
    float to;
    const float cur = ((HyFnF)0x55C050)();  // DrawCameraGetNear
    const float want = g_hy.who == HY_WHO_EILEEN ? EbNearClip() : HyNearWant(HyVal(HYK_NEAR, g_hyIdx[HYK_NEAR]), EaHisOut());  // v3.94.0 CORE
    if (show && want > 0.0f) {
        if (HyNearApply(&g_hyNear, cur, want, &to)) ((HyFnIF)0x55C010)(to), ++g_hyV.nearSets;  // DrawCameraSetNear (v3.63 HB363: counted)
    } else if (HyNearRestore(&g_hyNear, cur, &to)) {
        ((HyFnIF)0x55C010)(to), ++g_hyV.nearSets;
    }
}

// ---------------------------------------------------------------- the liveness checks (Playable Eileen's FpTaskOurs ...)
static int HyTaskOurs(void)
{
    return g_hy.task && g_hy.entry && *(const DWORD *)(g_hy.task + 0x404) == HY_TASK_NOP &&
           *(BYTE *const *)(g_hy.task + 0x41C) == g_hy.entry && *(BYTE *const *)(g_hy.entry + 0x10) == g_hy.task;
}
static int HyChanOurs(void)
{
    return g_hy.chan && *(BYTE *const *)(HY_P + 0x3C0) == g_hy.chan && *(const DWORD *)(g_hy.chan + 0x404) == HY_TASK_NOP &&
           *(const DWORD *)(g_hy.chan + 0x408) == g_hy.chanWork && *(BYTE *const *)(g_hy.chan + 0x84) == HY_OBJ;
}
static int HyBodyOurs(void) { return g_hy.mdl && *(const BYTE *const *)(HY_OBJ + 0xB4) == g_hy.mdl; }
// the bank the body was built from is still the one in play
static int HyResident(void)
{
    if (HyBankFromPe(g_hy.who)) {  // v3.94.0 CORE
        const HyPeYield2 *y = HyYield2();
        return y && y->henryBank == g_hy.bank && y->bankSerial == g_hy.serial;
    }
    return HyResolve(HY_KEY_BODY) == (void *)g_hy.mdl;
}

// ---------------------------------------------------------------- the end of a body (every path)
static const char *HyEndName(int ev, int who)  // v3.94.0 CORE
{
    if (who == HY_WHO_EILEEN && ev == HYE_RELEASE1) return "release(1): the switch Off in Room 302";
    if (who == HY_WHO_EILEEN && ev == HYE_RELEASE2) return "release(2): another bank of hers in Room 302";
    return kHyEndName[ev];
}
static void HyEnd(int ev)
{
    const int who = g_hy.who;  // v3.94.0 CORE
    unsigned plan;
    int task = 0, chan = 0, body = 0, res = 0;
    if (!g_hy.built) return;
    if (ev != HYE_RELEASE3 && ev != HYE_STAGE && ev != HYE_FAULT) {
        __try {
            task = HyTaskOurs(), chan = HyChanOurs(), body = HyBodyOurs(), res = HyResident();
        } __except (EXCEPTION_EXECUTE_HANDLER) {
            task = chan = body = res = 0;  // (a read fault: touch nothing)
        }
    }
    plan = HyEndPlan(ev, task, chan, body, res);
    __try {
        if (plan & HYF_TASK) ((HyFnIP)0x52B020)(g_hy.task);   // ActorDestroy: the entry, the record, the task slot
        if (plan & HYF_CHAN) ((HyFnIP)0x55B220)(g_hy.chan);   // MotionCtrlFree
        if (plan & HYF_BODY) ((HyFnIP)0x55C2D0)(HY_OBJ);      // ModelFree
        if (plan & HYF_NEAR) HyNearSet(0);
        else if (ev == HYE_RELEASE3 || ev == HYE_STAGE) g_hyNear.ours = 0;  // v3.62 V362-004 (Codex V362-D-002): forget our near-plane claim too, without a game call, so a later body never restores this scene's old value
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        if (who == HY_WHO_EILEEN) g_ebFault = 1;  // v3.94.0 CORE
        else g_hyFault = 1;
        if (LogQuota(&g_hyLogFault[who], 3))
            LogAnomaly("room 302", "%s: the release faulted (%s): the body is off for the session", kHyName[who], HyEndName(ev, who));
    }
    if (LogQuota(&g_hyLogEnd[who], 200))
        Log("%s: released (%s): draw task %s, channel %s, body %s%s", kHyName[who], HyEndName(ev, who), plan & HYF_TASK ? "freed" : "left (gone or not ours)",
            plan & HYF_CHAN ? "freed" : "left", plan & HYF_BODY ? "freed" : "left",
            ev == HYE_RELEASE3 || ev == HYE_STAGE ? " (forgotten: nothing of the game's touched)" : !res ? " (its bank is gone: left as is)" : "");
    memset(&g_hy, 0, sizeof g_hy);  // (also the fold: a post-draw after this finds nothing)
    if (who == HY_WHO_EILEEN) EbEnded();  // v3.94.0 CORE
    else if (g_hyArmEnd) g_hyArmEnd(g_hyTicking);  // v3.100.0 HENRY: no wait outlives his body
}

// ---------------------------------------------------------------- build
static void HyWait(const char *why)
{
    ++g_hyV.waits;
    if (!g_hyWaitSaid) {
        g_hyWaitSaid = 1;
        Log("%s: not built yet this visit: %s", kHyName[g_hyWho], why);
    }
}
static void HyPose(void);
static void __cdecl HyPreDraw(void *task);
static void __cdecl HyPostDraw(void *task);
static int HyBuild(void)
{
    const HyPeYield2 *y = HyYield2();
    const void *bank = NULL;
    long serial = 0;
    BYTE *mdl, *tex, *shd, *t;
    unsigned n;
    const int hers = g_hyWho == HY_WHO_EILEEN, pe = HyBankFromPe(g_hyWho);  // v3.94.0 CORE
    if (pe) {
        if (!y || !y->henryBank) {
            HyWait(hers ? "Playable Eileen has no henry01 resident for her (SH4PE_Room302Yield.henryBank 0): it comes with the next Room 302 load"
                        : "Playable Eileen has no henry01 resident for Henry (SH4PE_Room302Yield.henryBank 0)");
            return 0;
        }
        bank = y->henryBank, serial = y->bankSerial;
    }
    // FileQueueIsIdle(no wait): a file still being read is not read yet. (v3.94.0 CORE: not asked for her, as Playable Eileen does not: it names
    // her bank only once it is read, and after an outfit change she must stand again in the same tick)
    if (!hers && !((HyFnII)0x573370)(1)) {
        HyWait("the file queue is still reading");
        return 0;
    }
    mdl = (BYTE *)HyResolve(HY_KEY_BODY), tex = (BYTE *)HyResolve(HY_KEY_TEX);
    if (!mdl || !tex || *(const DWORD *)mdl != 0xFFFF0003u) {
        HyWait(pe ? "henry01's body (entry 170) not resolved" : "henry01 is not resident (it is loaded with Room 302's "
               "stage list: enter Room 302 again, or the arena was full: see the stage-list line)");
        return 0;
    }
    n = *(const DWORD *)(mdl + 0xC);
    if (n <= HY_HEAD_BONE || n > 128) {
        HyWait("the body model has an unexpected bone count");
        return 0;
    }
    if (*(BYTE **)(HY_P + 0x1B0) != HY_OBJ) {
        HyWait("[P+0x1B0] is not the player's model object");
        return 0;
    }
    if (!(t = (BYTE *)((HyFnPV)0x553A50)())) {  // SystemTaskAlloc
        HyWait("no free task slot");
        return 0;
    }
    ((HyFnIPI)0x5538A0)(t, (int)HY_TASK_NOP);  // SystemTaskReinit (update = a ret)
    ((HyFnIPPP)0x55CA00)(HY_OBJ, mdl, tex);   // ModelCreate: the body bound to the player's model object
    if ((shd = (BYTE *)HyResolve(HY_KEY_SHD)) != NULL) ((HyFnIPP)0x55C830)(HY_OBJ, shd);  // ModelSetShadowData
    if (!((HyFnIPI)0x52B2C0)(t, 1)) {  // ActorRecordAlloc, kind 1 (0 = the list is full)
        ((HyFnIP)0x55C2D0)(HY_OBJ);
        ((HyFnIP)0x553AA0)(t);
        HyWait("the draw list is full");
        return 0;
    }
    ((HyFnIPP)0x52AD30)(t, HY_OBJ);           // ActorSetModel
    ((HyFnIPP)0x52ACB0)(t, (void *)HyPreDraw);   // ActorSetPreDraw: opens the bone build to buildMats
    ((HyFnIPP)0x52ACD0)(t, (void *)HyPostDraw);  // ActorSetPostDraw: the head back, the build closed
    ((HyFnIPI)0x55C420)(HY_OBJ, 1);           // ModelSetNoDraw (shown once the view is checked)
    ((HyFnIPI)0x55C440)(HY_OBJ, 1);           // ModelSetNoShadow (no shadow: PE's default Shadow 0)
    *(float *)(HY_P + 0x3D0) = 0.0f, *(float *)(HY_P + 0x3D4) = 0.0f;  // no stale one-shot playback or hit-stop
    ((HyFnIPI)0x52E3C0)(HY_P, 0);              // PlayerAnimInit: channel + idle -> P+0x3C0 / 0x3C4 / 0x1B8 / 0x3B8
    memset(&g_hy, 0, sizeof g_hy);
    g_hy.built = 1, g_hy.hidden = 1, g_hy.why = HYH_SCENECAM;
    g_hy.who = g_hyWho;  // v3.94.0 CORE
    g_hy.task = t, g_hy.entry = *(BYTE **)(t + 0x41C);
    g_hy.chan = *(BYTE **)(HY_P + 0x3C0);
    g_hy.chanWork = g_hy.chan ? *(const DWORD *)(g_hy.chan + 0x408) : 0;
    g_hy.mdl = mdl, g_hy.bones = n, g_hy.still = 1000;
    g_hy.bank = pe ? bank : (const void *)mdl, g_hy.serial = serial;
    if (hers) EbBuilt();  // v3.94.0 CORE
    if (!g_hy.chan || *(const int *)(HY_P + 0x3C4) < 0 || !*(void **)(HY_P + 0x1B8)) {
        HyEnd(HYE_LOST);
        HyWait("no animation channel or idle clip");
        return 0;
    }
    ((HyFnIPI)0x5309F0)(0, 0);  // PlayerSetHandGroupMask: no item (open right hand, relaxed left)
    HyPose();
    ++g_hyV.builds;
    if (LogQuota(&g_hyLogBuild[g_hyWho], 100))
        Log("%s: built (%s; bank %p serial %ld, body %p, %u bones, draw task %p entry %p, channel %p)", kHyName[g_hyWho],
            pe ? "through Playable Eileen's sites" : "SH4 Refined's own sites", g_hy.bank, g_hy.serial, mdl, n,
            t, g_hy.entry, g_hy.chan);
    return 1;
}

// ---------------------------------------------------------------- the walk and the pose (each Room 302 tick)
typedef struct { BYTE *a, *b; } HyCtrls;
static int HyBlendCtrls(HyCtrls *c)  // the walk / run blend node of the current state (PE BlendCtrls)
{
    BYTE *set = *(BYTE **)(HY_P + 0x3C0), *node;
    const int idx = *(const int *)(HY_P + 0x3C4);
    if (!set || idx < 0 || idx >= 20) return 0;
    node = *(BYTE **)(set + 0x94 + idx * 4);
    if (!node || !(*(const DWORD *)(node + 0x68) & 0x20)) return 0;
    c->a = *(BYTE **)(node + 0x48 + 4), c->b = *(BYTE **)(node + 0x48 + 8);
    return c->a && c->b;
}
static void HyBlend(float s)
{
    if (*(void **)(HY_P + 0x3C0)) ((HyFnIPF)0x55BB40)(*(void **)(HY_P + 0x3C0), s);  // MotionCtrlCrossfade
}
// idle or the walk 1 + run 4 mix (Playable Eileen's FpWalk without her start clip, strafes and input: the travel decides)
static void HyWalk(float fx, float fz, float dx, float dz, float d)
{
    const int st = *(const int *)(HY_P + 0x3B8), sv = *(const int *)(HY_P + 0x3BC);
    const int fps = *(volatile const int *)0x5D5248;
    const float rk = HyRateK(fps), tab1 = *(const float *)(0x694C08 + 1 * 16 + 4);  // the general table's state-1 speed
    float sp30, speed, w, c, fwd;
    HyCtrls k;
    if (g_hy.still >= 3) {  // standing: idle
        g_hy.back = 0;
        if (st != 0) ((HyFnIPI)0x52E740)(HY_P, 0);  // PlayerStateSet (its own stop blend)
        else if (sv != 0) ((HyFnIPII)0x52E770)(HY_P, 0, 0), HyBlend(0.25f);
        return;
    }
    ++g_hyV.walkTicks;
    sp30 = g_hy.speed / rk;  // the strides are per 30 Hz tick
    speed = sp30 > 1.0f ? sp30 : 1.0f;
    w = HyMixFor(speed);
    g_hy.w = w;
    fwd = dx * fx + dz * fz;
    if (d > 0.5f) g_hy.back = fwd < -0.3f * d;
    if (st != 1) {
        ((HyFnIPIIF)0x52E7A0)(HY_P, 1, 4, w);  // PlayerStateSetBlend: from a state <= 2 it cuts: crossfade ourselves
        HyBlend(st == 0 && sv == 0 ? 0.15f : 0.25f);
    }
    if (*(const int *)(HY_P + 0x3B8) != 1) return;
    ((HyFnIPIIF)0x52E7A0)(HY_P, 1, 4, w);  // the same state and variant: only the weight
    c = HyCadence(speed, w);
    if (g_hy.back && HyBlendCtrls(&k)) {
        const short *ha = *(const short *const *)k.a;
        if (ha && ha[2] > 0 && ha[3] != 0) {  // a loop: its time runs back
            const int period = ha[2] << 8;
            int t = (*(const int *)(k.a + 0x34) - (int)(c * rk * 256.0f)) % period;
            if (t < 0) t += period;
            *(int *)(k.a + 0x34) = t;
            *(float *)(HY_P + 0x3D0) = 0.001f;
            return;
        }
    }
    *(float *)(HY_P + 0x3D0) = c / (tab1 > 0.0f && tab1 < 10.0f ? tab1 : HY_WALK_TABLE);  // read and cleared by 0x52E980
}
static void HyHisPose(void)  // v3.94.0 CORE: (was HyPose)
{
    const float *cam = HY_DRAWN;
    const float yaw = HyYaw(cam, *(const float *)(HY_P + 0xA4));
    const float fx = sinf(yaw), fz = cosf(yaw);
    const float back = HyVal(HYK_BACK, g_hyIdx[HYK_BACK]), eyeH = HyVal(HYK_EYE, g_hyIdx[HYK_EYE]);
    const float down = HyVal(HYK_DOWN, g_hyIdx[HYK_DOWN]);
    const int fps = *(volatile const int *)0x5D5248;
    float piv[3], dx, dz, d;
    g_hy.camX = cam[12], g_hy.camZ = cam[14];
    {   // the stump follows the walk, eased (0.3 s): the eye glides forward as he leans into a walk
        const float k = 1.0f - expf(-HyDt(fps) / 0.3f);
        g_hy.wEase += k * ((g_hy.still < 3 ? g_hy.w : 0.0f) - g_hy.wEase);
        g_hy.mEase += k * ((g_hy.still < 3 ? 1.0f : 0.0f) - g_hy.mEase);
    }
    HyPivot(cam + 8, back, eyeH, down, HyStump(g_hy.mEase, g_hy.wEase), piv, &g_hy.push);
    if (g_hy.push > g_hyV.pushMax) g_hyV.pushMax = g_hy.push;
    if (!g_hy.pushed) piv[0] = piv[1] = piv[2] = 0.0f;  // (the drawn camera is not one camPush handed on yet)
    g_hy.pos[0] = cam[12] - piv[0] - fx * (back + HY_NECK_REST);
    g_hy.pos[1] = *(const float *)(HY_P + 0x44) + HY_FLOOR + down;
    g_hy.pos[2] = cam[14] - piv[2] - fz * (back + HY_NECK_REST);
    g_hy.pos[3] = 1.0f;
    ((HyFnIPPF)0x421B30)(g_hy.quat, (const void *)0x6112D0, yaw);  // MathQuatFromAxisAngle about (0, 1, 0)
    ((HyFnIPP)0x55C330)(HY_OBJ, g_hy.quat);  // ModelSetRotation
    ((HyFnIPP)0x55C360)(HY_OBJ, g_hy.pos);   // ModelSetPosition
    dx = *(const float *)(HY_P + 0x40) - *(const float *)(HY_P + 0x70);  // P+0x70: the position at the tick's start
    dz = *(const float *)(HY_P + 0x48) - *(const float *)(HY_P + 0x78);
    d = sqrtf(dx * dx + dz * dz);
    if (!HyFinite(d) || d > 60.0f) d = dx = dz = 0.0f;  // a teleport is no step
    g_hy.speed = 0.5f * (g_hy.speed + d);
    if (d > 0.5f) g_hy.still = 0;
    else if (g_hy.still < 1000) ++g_hy.still;
    HyWalk(fx, fz, dx, dz, d);
    ((HyFnIP)0x52E980)(HY_P);  // PlayerAnimSpeedTick: advances the clips and builds the pose
}
static void HyPose(void)  // v3.94.0 CORE
{
    if (g_hy.who == HY_WHO_EILEEN) EbPose();
    else HyHisPose();
}
// show / hide (Playable Eileen's FpLate reasons, plus: the drawn camera is one camPush handed on; v3.63 HB363: one of the
// last few, as the drawn camera is the frame before's push)
static void HyShowHide(void)
{
    HyHideIn in;
    int why, k, age;
    const int hers = g_hy.who == HY_WHO_EILEEN;  // v3.94.0 CORE
    const float *rc = HY_RENDER, *dc = HY_DRAWN;
    memset(&in, 0, sizeof in);
    in.cutscene = *(volatile const int *)0xFD5C20 != 0;
    in.pstate = *(const int *)(HY_P + 0x214);
    in.scripted = *(const int *)(HY_P + 0x218) != 0;
    in.peep = *(volatile const int *)0xFD5BE8 != 0;  // v3.112.0 PEEP
    for (k = 0; k < 3; ++k) in.rc[k] = rc[12 + k], in.dc[k] = dc[12 + k];
    in.px = *(const float *)(HY_P + 0x40), in.pz = *(const float *)(HY_P + 0x48);
    // v3.94.0 CORE: her eye goes further ahead of her; and Playable Eileen asks no more than these reasons (hers: age for the log only)
    why = hers ? HyHideWhyFar(&in, EbHideDist()) : HyHideWhy(&in);
    // v3.63 HB363: the drawn camera is the push of the frame before (the camera task, group 4, has already pushed this
    // frame's when the player task, group 8, gets here): any of the last HY_PUSH_N pushes is ours (hbody_sim.h HyPushAge)
    age = hers ? (EbOurCamera() ? 0 : -1) : g_hy.pushed ? HyPushAge(&g_hy.pushes, dc + 12, 1.0f) : -1;
    ++g_hyV.camAge[age >= 0 ? age : HY_PUSH_N];
    if (why == HYH_SHOW && age < 0 && !hers) why = HYH_SCENECAM;  // a camera the game set itself (or none of ours yet)
    if ((why != HYH_SHOW) != g_hy.hidden || why != g_hy.why) {
        if ((why != HYH_SHOW) != g_hy.hidden) ((HyFnIPI)0x55C420)(HY_OBJ, why != HYH_SHOW);
        if (LogQuota(&g_hyLogShow[g_hy.who], 300))
            Log("%s: %s%s", kHyName[g_hy.who], why == HYH_SHOW ? "" : "hidden: ",
                why == HYH_AWAY && g_hy.who == HY_WHO_EILEEN ? "the camera away from her" : kHyHideName[why]);
        g_hy.hidden = why != HYH_SHOW, g_hy.why = why;
    }
    if (g_hy.hidden) ++g_hyV.hiddenTicks;
    else ++g_hyV.shownTicks;
    HyNearSet(!g_hy.hidden);
}

// ---------------------------------------------------------------- the core (both hosts; game thread)
static void HyVisitLine(const char *why)
{
    if (g_hyVWho == HY_WHO_EILEEN) {  // v3.94.0 CORE
        if (g_hyV.in && (g_hyV.builds || g_hyV.waits) && LogQuota(&g_hyLogVisit[g_hyVWho], 60))
            Log("eileen's body: visit %lu s (%s): built %lu, shown %lu tick(s), hidden %lu, walking %lu, head folds %lu, drawn-camera shifts "
                "%lu; the drawn camera was a push of ours %lu tick(s), none of ours %lu; near-plane changes %lu",
                (GetTickCount() - g_hyV.t0) / 1000, why, g_hyV.builds, g_hyV.shownTicks, g_hyV.hiddenTicks, g_hyV.walkTicks, g_hyV.folds,
                g_hyV.shifts, g_hyV.camAge[0], g_hyV.camAge[HY_PUSH_N], g_hyV.nearSets);
    } else if (g_hyV.in && (g_hyV.builds || g_hyV.waits) && LogQuota(&g_hyLogVisit[HY_WHO_HENRY], 60))
        Log("henry's body: visit %lu s (%s): built %lu, shown %lu tick(s), hidden %lu, walking %lu, head folds %lu, drawn-camera shifts "
            "%lu, eye moved ahead by up to %.1f; the drawn camera matched our newest push %lu tick(s) (the same eye while he stands), "
            "the push before %lu, older %lu, none of ours %lu; near-plane changes %lu",  // v3.63 HB363: the camera ages, the near-plane calls
            (GetTickCount() - g_hyV.t0) / 1000, why, g_hyV.builds, g_hyV.shownTicks, g_hyV.hiddenTicks, g_hyV.walkTicks, g_hyV.folds,
            g_hyV.shifts, g_hyV.pushMax, g_hyV.camAge[0], g_hyV.camAge[1], g_hyV.camAge[2] + g_hyV.camAge[3], g_hyV.camAge[HY_PUSH_N],
            g_hyV.nearSets);
    memset(&g_hyV, 0, sizeof g_hyV);
    g_hyWaitSaid = 0;
}
// v3.88 J: the opening nightmare (the player is Joseph): no body, no eye values, no near plane; one line when it is held
// back and one when it returns (a Room 302 of Henry's, or Room 302 left)
static void HyJosephLook(int inRoom302)
{
    g_hyJoseph = inRoom302 && HyJoseph((int)HY_STAGE, HY_VARIANT, HY_FLAGS);
    if (g_hyJoseph && !g_hyJosephSaid && HyOn() && HyActive() && !HyFault()) {  // v3.94.0 CORE: one rule for both
        g_hyJosephSaid = 1;
        if (LogQuota(&g_hyLogJoseph[g_hyWho], 40))
            Log("%s: held back: the opening nightmare (Room 302 version %d): the player is Joseph, the game's own view stays", kHyName[g_hyWho], HY_VARIANT);
    } else if (!g_hyJoseph && g_hyJosephSaid) {
        g_hyJosephSaid = 0;
        if (LogQuota(&g_hyLogJoseph[g_hyWho], 40))
            Log("%s: no longer held back: %s (stage %lu, version %d)", kHyName[g_hyWho], inRoom302 ? "the opening nightmare is over" : "Room 302 left",
                HY_STAGE, HY_VARIANT);
    }
}
// (v3.88 J: also asked for in the opening nightmare: the list is read once for the stage, and Henry wakes up in the same one)
static void HyCoreStageList(int stage)  // 0x4F34A6: the stage's file list was requested (edi = stage)
{
    if (stage != 1 || HY_STAGE != 1) return;
    if (g_hy.built) HyEnd(HYE_RELEASE3);  // a Room 302 load with a body of the last visit: forget it (no destroy reached us)
    if (g_hyWho != HY_WHO_HENRY || g_hyHost != HY_HOST_NATIVE || !HyRowOn() || g_hyFault) return;  // v3.94.0 CORE: (hers is Playable Eileen's to load)
    if (((HyFnPU)0x572E00)(HY_KEY_BANK)) {  // FileCacheGetAddr (the game's lookup; native host only, no Playable Eileen)
        if (LogQuota(&g_hyLogStage, 40)) Log("henry's body: henry01 is already in the file cache at Room 302's stage list: not requested");
        return;
    }
    {
        const DWORD cur = *(const DWORD *)0x11B6004, end = *(const DWORD *)0x11B6008;  // the arena 0x552000: cursor, end
        const DWORD size = *(const DWORD *)(0x69F698 + 12 * 0x20A + 4);               // the file table's henry01 entry: its size
        const DWORD reserve = 16u << 20;  // as Playable Eileen: room for Room 302's rooms and event files
        int r;
        if (end < cur || end - cur < size + reserve) {
            if (LogQuota(&g_hyLogStage, 40))
                Log("henry's body: the arena has %lu KB free, henry01 needs %lu KB + %lu KB reserve: not requested (no body this visit)",
                    end >= cur ? (end - cur) >> 10 : 0, size >> 10, reserve >> 10);
            return;
        }
        r = ((HyFnIU)0x573470)(HY_KEY_BANK);  // FileRequestAsync: 0 queued / resident, 1 refused, 2 arena full
        if (LogQuota(&g_hyLogStage, 40))
            Log("henry's body: henry01 requested with Room 302's stage list (code %d, %lu KB of %lu KB free before)", r, size >> 10,
                (end - cur) >> 10);
    }
}
// v3.94.0 CORE: this one's tick has come (or her / his destroy). Playable Eileen releases the other's body before the switch; should one still
// stand, it goes first (both hang on the same model object).
static void HyTurn(int who)
{
    g_hyWho = who;
    if (g_hy.built && g_hy.who != who) {
        Log("%s: still built when a call for %s came: it ends first", kHyName[g_hy.who], who == HY_WHO_EILEEN ? "Eileen" : "Henry");
        HyEnd(HYE_OTHER);
        if (who == HY_WHO_EILEEN) HyValuesStock();  // (hers: EbEnded)
    }
    if (g_hyVWho != who) {
        if (g_hyV.in) HyVisitLine("the other one is played now");
        g_hyVWho = who;
    }
}
static void HyCoreAfterUpdate(void)  // 0x52E098: every Room 302 tick, after 0x532990 (and Playable Eileen's Off work)
{
    const int stage = (int)HY_STAGE;
    if (stage != 1) return;  // (stage 0x0A, the crawl, is left alone)
    if (!g_hyV.in) g_hyV.in = 1, g_hyV.t0 = GetTickCount();
    HyJosephLook(1);  // v3.88 J
    {
        HyTickIn in;
        int ev, act;
        memset(&in, 0, sizeof in);
        in.stage1 = 1, in.built = g_hy.built, in.rowOn = HyOn(), in.hostActive = HyActive(), in.fault = HyFault();  // v3.94.0 CORE
        in.joseph = g_hyJoseph;  // v3.88 J
        if (g_hy.built) in.bankSame = HyResident(), in.live = HyTaskOurs() && HyChanOurs() && HyBodyOurs();
        act = HyTickPlan(&in, &ev);
        if (g_hyWho == HY_WHO_HENRY) HyValuesNow();  // (v3.94.0 CORE: hers at the end of her tick, ebody.inc EbPublish)
        if (act == HYA_END) {
            HyEnd(ev);
            return;
        }
        if (act == HYA_BUILD && !HyBuild()) return;  // (HyBuild checks the bank, the file queue and the model object itself)
        if (act == HYA_POSE) HyPose();
        if (act == HYA_NONE) return;
    }
    HyShowHide();
}
// v3.100.0 HENRY: his tick in both hosts: the body, then what his hand reaches for (after the pose)
static void HyHisAfterUpdate(void)
{
    g_hyTicking = 1;
    HyCoreAfterUpdate();
    g_hyTicking = 0;
    if (g_hyArmTick) g_hyArmTick();
}
static void HyCoreDestroy(void)  // 0x52D530: Room 302's player task destroyed (a room exit, a load)
{
    if (g_hy.built) HyEnd(HYE_DESTROY);
    if (g_hyWho == HY_WHO_HENRY) HyValuesStock();  // (v3.94.0 CORE: hers: EbCbDestroy) the next visit starts with the game's eye / bob until the first afterUpdate
    HyVisitLine("left");
}
// 0x55C794: right after the bone build of a ModelDraw: our body, inside our own draw (the pre-draw opened it)
static void HyCoreBuildMats(BYTE *obj, float *mats)
{
    int shifted = 0, n;
    if (!g_hy.built || !g_hy.inDraw || obj != HY_OBJ || !mats || HY_STAGE != 1) return;
    if (*(const BYTE *const *)(obj + 0xB4) != g_hy.mdl || mats != *(float *const *)(obj + 0xC0)) return;
    // (a second build in one draw. v3.94.0 WHOLE: hers: 0x418440 has just written fresh matrices over the folded ones, so the first build's head
    // is only forgotten: put back it would be moved to the drawn camera twice. His stays as it was.)
    if (g_hy.folded && g_hy.who != HY_WHO_EILEEN) HyUnfold(g_hy.folded, g_hy.foldedN, g_hy.saved);
    g_hy.folded = NULL;
    if (g_hy.who == HY_WHO_EILEEN) n = EbFoldDraw(mats, &shifted);  // v3.94.0 CORE
    else
        n = HyFoldDraw(mats, g_hy.bones, HY_DRAWN[12] - g_hy.camX, HY_DRAWN[14] - g_hy.camZ, g_hyIdx[HYK_HEAD] == 1, g_hy.saved, &shifted);
    if (g_hy.who == HY_WHO_HENRY && g_hyArmDraw) g_hyArmDraw(g_hy.mdl, mats);  // v3.100.0 HENRY: last, on the final matrices of this draw
    if (shifted) ++g_hyV.shifts;
    if (n) g_hy.folded = mats, g_hy.foldedN = g_hy.bones, ++g_hyV.folds;
}
static void __cdecl HyPreDraw(void *task)  // ActorDrawModels: right before our ModelDraw
{
    if (g_hy.built && task == (void *)g_hy.task) g_hy.inDraw = 1;
}
static void __cdecl HyPostDraw(void *task)  // right after it: the head back (the shadow pass, Refined's redraws see it whole)
{
    (void)task;
    __try {
        if (g_hy.folded) HyUnfold(g_hy.folded, g_hy.foldedN, g_hy.saved);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
    }
    g_hy.folded = NULL, g_hy.inDraw = 0;
}
// 0x4FFBB3: the camera handed to the next frame. With the body built: the view's eye moved by the head pivot
static int HyCoreCamPush(const float *m, float *out)
{
    float piv[3];
    if (!g_hy.built || g_hy.who != HY_WHO_HENRY || m != HY_VIEW || HY_STAGE != 1 || !HyRowOn()) return 0;
    if (!HyPivot(m + 8, HyVal(HYK_BACK, g_hyIdx[HYK_BACK]), HyVal(HYK_EYE, g_hyIdx[HYK_EYE]), HyVal(HYK_DOWN, g_hyIdx[HYK_DOWN]),
                 HyStump(g_hy.mEase, g_hy.wEase), piv, NULL))
        return 0;
    memcpy(out, m, 64);
    out[12] += piv[0], out[13] += piv[1], out[14] += piv[2];
    HyPushAdd(&g_hy.pushes, out + 12);  // v3.63 HB363: kept with the pushes before it (HyShowHide reads the one drawn)
    g_hy.pushed = 1;
    return 1;
}
// every game tick (R3Tick): a body left in a stage that is not Room 302 (no destroy reached us): forget it
static void HyTick(void)
{
    __try {
        if (g_hyHost == HY_HOST_WAIT) HyDecide(1, "first game tick");
        if (HY_STAGE != 1) {
            if (g_hy.built) HyEnd(HYE_STAGE);
            if (g_hyV.in) HyVisitLine("not Room 302");
            if (g_hyJosephSaid || g_hyJoseph) HyJosephLook(0);  // v3.88 J
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        if (LogQuota(&g_hyLogFault[HY_WHO_HENRY], 3)) LogAnomaly("room 302", "henry's body: the tick faulted");
    }
    EbTick();  // v3.94.0 CORE
}
// a fault in a callback: hide what may still be ours, forget it, the game's values (the body is off for the session)
static void HyFaultedOf(int who, const char *where)  // v3.94.0 CORE: + who
{
    if (who == HY_WHO_EILEEN) g_ebFault = 1;
    else g_hyFault = 1;
    __try {
        if (g_hy.built && HyBodyOurs()) ((HyFnIPI)0x55C420)(HY_OBJ, 1);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
    }
    if (g_hy.built) HyEnd(HYE_FAULT);
    if (who == HY_WHO_HENRY) HyValuesStock();
    if (LogQuota(&g_hyLogFault[who], 3)) LogAnomaly("room 302", "%s: %s faulted: the body is off for the session", kHyName[who], where);
}
static void HyFaulted(const char *where)
{
    if (g_hyArmEnd) g_hyArmEnd(1);  // v3.100.0 HENRY: a door that waits goes in this frame
    g_hyTicking = 0;
    HyFaultedOf(HY_WHO_HENRY, where);
}

// v3.114.0 B1: the editor in the game (editor.inc) flies away from the eyes: the body has no head then and is moved along with the drawn camera
// (HyFoldDraw), so it is not drawn while the editor is open. The world stands meanwhile: HyShowHide does not run, g_hy.hidden stays as it was
static int g_hyAside;
static void HyStandAside(int on)
{
    if (!on == !g_hyAside) return;
    __try {
        if (on) {
            if (HY_STAGE != 1 || !g_hy.built || g_hy.hidden || !HyBodyOurs()) return;
            g_hyAside = 1;
            ((HyFnIPI)0x55C420)(HY_OBJ, 1);
        } else {
            g_hyAside = 0;
            if (HY_STAGE == 1 && g_hy.built && !g_hy.hidden && HyBodyOurs()) ((HyFnIPI)0x55C420)(HY_OBJ, 0);
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        g_hyAside = 0;
    }
}
static int HyViewTaken(void)  // v3.114.0 B1: Room 302's view is not his eyes' now: a window or hole look, the peephole, a turn to a thing (as quicksave.inc)
{
    return FovViewNow() != 0 || *(volatile const int *)0xFD5BE8 != 0 || *(volatile const int *)0x13D7B14 == 1;
}

// ---------------------------------------------------------------- the table's callbacks (Playable Eileen v1.26+, game thread)
static int HyPeCalls(void)  // the PE callbacks act only while Playable Eileen is the host
{
    HyHostRefresh();
    return g_hyHost == HY_HOST_PE && !g_hyFault;
}
static void __cdecl HyCbStageList(int stage)
{
    __try {
        g_hyWho = HY_WHO_HENRY;  // v3.94.0 CORE
        if (HyPeCalls()) HyCoreStageList(stage);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        HyFaulted("stageList");
    }
}
static void __cdecl HyCbAfterUpdate(void)
{
    __try {
        HyTurn(HY_WHO_HENRY);  // v3.94.0 CORE
        if (HyPeCalls()) HyHisAfterUpdate();  // v3.100.0 HENRY
        else HyValuesStock();
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        HyFaulted("afterUpdate");
    }
}
static void __cdecl HyCbDestroy(void)
{
    __try {
        HyTurn(HY_WHO_HENRY);  // v3.94.0 CORE
        if (g_hy.built || HyPeCalls()) HyCoreDestroy();
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        HyFaulted("destroy");
    }
}
static void __cdecl HyCbBuildMats(BYTE *obj, float *mats)
{
    __try {
        if (g_hyHost == HY_HOST_PE && g_hy.who == HY_WHO_HENRY) HyCoreBuildMats(obj, mats);  // v3.94.0 CORE: + who
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        HyFaulted("buildMats");
    }
}
static int __cdecl HyCbCamPush(const float *m, float *out)
{
    __try {
        return g_hyHost == HY_HOST_PE && !g_hyFault ? HyCoreCamPush(m, out) : 0;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        HyFaulted("camPush");
        return 0;
    }
}
static void __cdecl HyCbRelease(int why)  // the body is gone before this returns (one end per body: HyEnd forgets it)
{
    __try {
        g_hyWho = HY_WHO_HENRY;  // v3.94.0 CORE
        if (LogQuota(&g_hyLogRel[HY_WHO_HENRY], 100))
            Log("henry's body: Playable Eileen's release(%d)%s", why, g_hy.built ? "" : " (no body built: nothing to do)");
        if (g_hyArmEnd && g_hy.who == HY_WHO_HENRY) g_hyArmEnd(why == 2);  // v3.100.0 HENRY: another bank: a pressed door goes at once; the switch and a room left: the press is forgotten
        if (g_hy.built) HyEnd(why == 1 ? HYE_RELEASE1 : why == 2 ? HYE_RELEASE2 : HYE_RELEASE3);
        if (why == 1) HyValuesStock();  // she is next: the game's eye until her own
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        HyFaulted("release");
    }
}

// ---------------------------------------------------------------- the native host: SH4 Refined's own sites (no Playable Eileen)
static float g_hyOpSub = HY_STOCK_EYESUB, g_hyOpMul = HY_STOCK_BOBMUL;  // the eye / bob operands' targets (0x500A4D .. 0x500A6B)
static const DWORD g_hyStageCallee = 0x50C560, g_hyDestroyTo = 0x535DD0;
static int __cdecl HyNatAfterUpdate(void)  // 0x52E098 (was `call 0x532990`)
{
    const int r = ((Fn0)0x532990)();
    __try {
        if (g_hyHost == HY_HOST_NATIVE && !g_hyFault) HyHisAfterUpdate();  // v3.100.0 HENRY
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        HyFaulted("the Room 302 tick (native)");
    }
    return r;
}
static void __cdecl HyNatDestroyC(void)
{
    __try {
        if (g_hyHost == HY_HOST_NATIVE || g_hy.built) HyCoreDestroy();
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        HyFaulted("the destroy (native)");
    }
}
static __declspec(naked) void HyNatDestroy(void)  // 0x52D530 (was `jmp 0x535DD0`; cdecl (task) on the stack)
{
    __asm {
        pushad
        call HyNatDestroyC
        popad
        jmp dword ptr [g_hyDestroyTo]
    }
}
static void __cdecl HyNatStageListC(int stage)
{
    __try {
        if (g_hyHost == HY_HOST_NATIVE && !g_hyFault) HyCoreStageList(stage);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        HyFaulted("the stage list (native)");
    }
}
static __declspec(naked) void HyNatStageList(void)  // 0x4F34A6 (was `call 0x50C560`, no arguments; edi = the stage)
{
    __asm {
        pushad
        push edi
        call HyNatStageListC
        add esp, 4
        popad
        jmp dword ptr [g_hyStageCallee]  // returns to 0x4F34AB
    }
}
static void McSizeMats(void *skel, float *mats);  // v3.87 M4: menucheat.inc (Henry's Size; nothing at 100 %)
static int __cdecl HyNatBuildMats(void *skel, float *mats)  // 0x55C794 (was `call 0x418440`, cdecl (skel, mats))
{
    const int r = ((HyFnIPP)0x418440)(skel, mats);
    __try {
        if (g_hyHost == HY_HOST_NATIVE && g_hy.built && (BYTE *)skel == HY_OBJ + 0x70) HyCoreBuildMats(HY_OBJ, mats);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        HyFaulted("the bone build (native)");
    }
    McSizeMats(skel, mats);  // v3.87 M4
    return r;
}
static __declspec(align(16)) float g_hyPushM[16];
static int __cdecl HyNatCamPush(const float *m)  // 0x4FFBB3 (was `call 0x4F7080`, cdecl (m))
{
    int use = 0, i;
    __try {
        if (g_hyHost == HY_HOST_NATIVE && !g_hyFault && HyCoreCamPush(m, g_hyPushM) == 1) {
            use = 1;
            for (i = 0; i < 16; ++i) use &= HyFinite(g_hyPushM[i]);
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        HyFaulted("the camera push (native)");
        use = 0;
    }
    return ((HyFnIC)0x4F7080)(use ? g_hyPushM : m);
}
// 0x500A29 (was `mov dword [esp+14h], -300.0`, 8 bytes: call + 3 nops): the eye y, and the two bob paths' operands
// (g_hyOpSub / g_hyOpMul) the table's values in Room 302, else the game's constants. Integer moves only; eax and the flags
// come back as they were (the FPU stack is empty there: 0x500A27 popped it). [esp+20h] = the caller's [esp+14h].
static __declspec(naked) void HyNatEye(void)
{
    __asm {
        pushfd
        push eax
        cmp dword ptr ds:[0xFD5A90], 1
        jne hy_stock
        mov eax, SH4R_Room302Body.eyeSub
        mov g_hyOpSub, eax
        mov eax, SH4R_Room302Body.bobMul
        mov g_hyOpMul, eax
        mov eax, SH4R_Room302Body.eyeY
        jmp hy_store
    hy_stock:
        mov eax, dword ptr ds:[0x5B8064]
        mov g_hyOpSub, eax
        mov eax, dword ptr ds:[0x5B79E4]
        mov g_hyOpMul, eax
        mov eax, 0xC3960000
    hy_store:
        mov [esp + 0x20], eax
        pop eax
        popfd
        ret
    }
}
// the native sites (stock bytes from SH4Decomp orig\sh4.exe, tools\hy362_sitecheck.py)
static const Site kHyNative[10] = {
    { 0x4F34A6, { 0xE8, 0xB5, 0x90, 0x01, 0x00 }, 5 },                     // call 0x50C560 (the stage list loader 0x4F3460)
    { 0x52E098, { 0xE8, 0xF3, 0x48, 0x00, 0x00 }, 5 },                     // call 0x532990 (Room302PlayerUpdate's end)
    { 0x52D530, { 0xE9, 0x9B, 0x88, 0x00, 0x00 }, 5 },                     // jmp 0x535DD0 (Room 302's player destroy)
    { 0x55C794, { 0xE8, 0xA7, 0xBC, 0xEB, 0xFF }, 5 },                     // call 0x418440 (ModelDraw's bone build)
    { 0x4FFBB3, { 0xE8, 0xC8, 0x74, 0xFF, 0xFF }, 5 },                     // call 0x4F7080 (the camera push)
    { 0x500A29, { 0xC7, 0x44, 0x24, 0x14, 0x00, 0x00, 0x96, 0xC3 }, 8 },   // mov dword [esp+14h], -300.0
    { 0x500A4D, { 0xD8, 0x0D, 0xE4, 0x79, 0x5B, 0x00 }, 6 },               // fmul [0x5B79E4]
    { 0x500A53, { 0xD8, 0x25, 0x64, 0x80, 0x5B, 0x00 }, 6 },               // fsub [0x5B8064]
    { 0x500A65, { 0xD8, 0x0D, 0xE4, 0x79, 0x5B, 0x00 }, 6 },               // fmul [0x5B79E4]
    { 0x500A6B, { 0xD8, 0x25, 0x64, 0x80, 0x5B, 0x00 }, 6 },               // fsub [0x5B8064]
};
static int HyNativeInstall(const char *when)
{
    GpPatch set[10];
    const DWORD sub = (DWORD)(ULONG_PTR)&g_hyOpSub, mul = (DWORD)(ULONG_PTR)&g_hyOpMul;
    int i, bad = -1;
    if (g_hyNative) return 1;
    if (g_hyNativeTried || g_r3Pe) return 0;  // (once a session; never with Playable Eileen loaded: its sites)
    g_hyNativeTried = 1;
    for (i = 0; i < 10 && bad < 0; ++i)
        if (!SiteOk(&kHyNative[i])) bad = i;
    if (*(const BYTE *)0x401000 != 0xC3) bad = 99;  // the draw task's update must be a `ret`
    if (bad >= 0) {
        LogAnomaly("room 302", "henry's body: byte check failed at %08lX (another mod?): Refined's own body sites stay out, no body",
                   bad == 99 ? 0x401000ul : kHyNative[bad].va);
        return 0;
    }
    GpBranch(&set[0], 0x4F34A6, 0xE8, HyNatStageList, 5);
    GpBranch(&set[1], 0x52E098, 0xE8, HyNatAfterUpdate, 5);
    GpBranch(&set[2], 0x52D530, 0xE9, HyNatDestroy, 5);
    GpBranch(&set[3], 0x55C794, 0xE8, HyNatBuildMats, 5);
    GpBranch(&set[4], 0x4FFBB3, 0xE8, HyNatCamPush, 5);
    GpBranch(&set[5], 0x500A29, 0xE8, HyNatEye, 8);   // call + 3 nops
    GpData(&set[6], 0x500A4F, &mul, 4);                // the operands' displacements (+2 of each instruction)
    GpData(&set[7], 0x500A55, &sub, 4);
    GpData(&set[8], 0x500A67, &mul, 4);
    GpData(&set[9], 0x500A6D, &sub, 4);
    if (!GpApplyAll(set, 10, "henry's body (native sites)")) return 0;
    g_hyNative = 1;
    Log("henry's body: SH4 Refined's own sites in (%s; no Playable Eileen): 004F34A6 stage list, 0052E098 Room 302 tick, 0052D530 destroy, "
        "0055C794 bone build, 004FFBB3 camera, 00500A29 eye + the bob / eye operands 00500A4D / 00500A53 / 00500A65 / 00500A6B", when);
    return 1;
}

// ---------------------------------------------------------------- the settings ([Room302] Henry*)
static void HyIniText(int k, int i, char *out, size_t n)
{
    sprintf_s(out, n, "%g", (double)HyVal(k, i));
}
static void HyReadKey(int k, int atStart)
{
    char buf[48], *end;
    double v;
    int exact, idx;
    if (g_iniFallback) {
        g_hyIdx[k] = kHyDefault[k];
        return;
    }
    if (GetPrivateProfileStringA("Room302", kHyKey[k], "\x01", buf, sizeof buf, g_iniPath) == 1 && buf[0] == 1) {
        if (!atStart) return;  // (only the start adds a key)
        HyIniText(k, kHyDefault[k], buf, sizeof buf);
        WritePrivateProfileStringA("Room302", kHyKey[k], buf, g_iniPath);
        Log("settings: [Room302] %s was missing, added as %s", kHyKey[k], buf);
    }
    v = strtod(buf, &end);
    while (*end == ' ' || *end == '\t') ++end;
    if (end == buf || *end) {
        if (!g_hySaid[k]++) Log("henry's body: [Room302] %s=%s is not a number: the default used", kHyKey[k], buf);
        g_hyIdx[k] = kHyDefault[k];
        return;
    }
    idx = HyIndexOf(k, (float)v, &exact);
    if (!exact && !g_hySaid[k]++) {
        char t[16];
        HyIniText(k, idx, t, sizeof t);
        Log("henry's body: [Room302] %s=%s is not one of the row's values: %s used", kHyKey[k], buf, t);
    }
    g_hyIdx[k] = idx;
}
static void HyReadIni(int atStart)
{
    int k;
    for (k = 0; k < HYK_N; ++k) HyReadKey(k, atStart);
}
static void HySet(int k, int idx, const char *why)
{
    char was[16], now[16];
    if (k < 0 || k >= HYK_N || idx < 0 || idx >= kHyCount[k] || idx == g_hyIdx[k]) return;
    HyIniText(k, g_hyIdx[k], was, sizeof was);
    HyIniText(k, idx, now, sizeof now);
    g_hyIdx[k] = idx;
    if (!g_iniFallback && !WritePrivateProfileStringA("Room302", kHyKey[k], now, g_iniPath))
        Log("henry's body: [Room302] %s could not be written (error %lu): %s for this session only", kHyKey[k], GetLastError(), now);
    Log("henry's body: [Room302] %s %s -> %s (%s)", kHyKey[k], was, now, why);
    if (k == HYK_BODY && idx == 1 && g_hyHost == HY_HOST_NATIVE && !g_hyNative) HyDecide(1, "the row turned On");  // the sites now
}

// ---------------------------------------------------------------- the rows (OP_R302's records R3K_N .. R3K_N + 5; the page LP_HBODY)
static DWORD g_hyIds[HYK_N][8];
static int g_hyRowD[HYK_N], g_hyGreyOld, g_hyGreyHand, g_hyGreyNa;
static int HyRowLive(void)
{
    HyHostRefresh();
    return g_hyHost == HY_HOST_PE || g_hyHost == HY_HOST_NATIVE;
}
static int HyKeyLive(int k) { return HyRowLive() && !(k == HYK_HAND && g_hyHandNo); }  // v3.100.0 HENRY
static int HyStep(int k, int count)
{
    int v;
    (void)count;
    if (!HyKeyLive(k)) {  // grey: the buzzer on a press, nothing changes (as Room 302's grey rows)
        if (((Fn2)0x4F84A0)(0, 0x11) || (((Fn1)0x5542C0)(0) & 0x0C)) ((Fn1)0x56CC40)(0x9C44);
        return 0;
    }
    v = StepValue(g_hyIdx[k], kHyCount[k]);
    if (v >= 0) HySet(k, v, "Options");
    return 0;
}
static int HyDescOf(int k)
{
    const int h = g_hyHost;
    if (h == HY_HOST_PE || h == HY_HOST_NATIVE) return k == HYK_HAND && g_hyHandNo ? g_hyGreyNa : g_hyRowD[k];  // v3.100.0 HENRY
    return h == HY_HOST_OLD_PE || h == HY_HOST_WAIT ? g_hyGreyOld : h == HY_HOST_PE_NO ? g_hyGreyHand : g_hyGreyNa;
}
#define HY_ROW(n) \
    static int __cdecl HyIn##n(BYTE *c, int k) { (void)c; return HyStep(n, k); } \
    static int __cdecl HyGet##n(void) { return g_hyIdx[n]; } \
    static int __cdecl HyDesc##n(void) { return HyDescOf(n); }
HY_ROW(0) HY_ROW(1) HY_ROW(2) HY_ROW(3) HY_ROW(4) HY_ROW(5) HY_ROW(6)  // v3.100.0 HENRY: + 6
// R3PresRow: the seven records after Room 302's own (the layout finds them by their inputs); returns the next free row
static int HyPresRows(DWORD *t, int n)
{
    static const void *const kIn[HYK_N] = { HyIn0, HyIn1, HyIn2, HyIn3, HyIn4, HyIn5, HyIn6 };
    static const void *const kGet[HYK_N] = { HyGet0, HyGet1, HyGet2, HyGet3, HyGet4, HyGet5, HyGet6 };
    static const void *const kDesc[HYK_N] = { HyDesc0, HyDesc1, HyDesc2, HyDesc3, HyDesc4, HyDesc5, HyDesc6 };
    static const char *const kLabel[HYK_N] = { OLW_HENRYBODY_SHOW_BODY_L, OLW_HENRYBODY_HIDE_HEAD_L, OLW_HENRYBODY_EYE_HEIGHT_L,  // v3.64 OL364
                                               OLW_HENRYBODY_CAMERA_AHEAD_L, OLW_HENRYBODY_BODY_DOWN_L, OLW_HENRYBODY_NEAR_CLIP_L, OLW_HENRYBODY_HENRY_S_HAND_L /* v3.100.0 HENRY */ };
    static const char *const kDescT[HYK_N] = { OLW_HENRYBODY_SHOW_BODY_D, OLW_HENRYBODY_HIDE_HEAD_D, OLW_HENRYBODY_EYE_HEIGHT_D,  // v3.64 OL364
                                               OLW_HENRYBODY_CAMERA_AHEAD_D, OLW_HENRYBODY_BODY_DOWN_D, OLW_HENRYBODY_NEAR_CLIP_D, OLW_HENRYBODY_HENRY_S_HAND_D /* v3.100.0 HENRY */ };
    static const char *const kV[HYK_N][8] = {
        { OLW_HENRYBODY_SHOW_BODY_V_OFF, OLW_HENRYBODY_SHOW_BODY_V_ON },  // v3.64 OL364
        { OLW_HENRYBODY_HIDE_HEAD_V_OFF, OLW_HENRYBODY_HIDE_HEAD_V_ON },
        { OLW_HENRYBODY_EYE_HEIGHT_V_GAME, OLW_HENRYBODY_EYE_HEIGHT_V_312, OLW_HENRYBODY_EYE_HEIGHT_V_322, OLW_HENRYBODY_EYE_HEIGHT_V_332,
          OLW_HENRYBODY_EYE_HEIGHT_V_342, OLW_HENRYBODY_EYE_HEIGHT_V_352 },
        { OLW_HENRYBODY_CAMERA_AHEAD_V_0, OLW_HENRYBODY_CAMERA_AHEAD_V_5, OLW_HENRYBODY_CAMERA_AHEAD_V_10, OLW_HENRYBODY_CAMERA_AHEAD_V_15,
          OLW_HENRYBODY_CAMERA_AHEAD_V_20, OLW_HENRYBODY_CAMERA_AHEAD_V_30, OLW_HENRYBODY_CAMERA_AHEAD_V_40 },
        { OLW_HENRYBODY_BODY_DOWN_V_MINUS_10, OLW_HENRYBODY_BODY_DOWN_V_MINUS_5, OLW_HENRYBODY_BODY_DOWN_V_0, OLW_HENRYBODY_BODY_DOWN_V_5,
          OLW_HENRYBODY_BODY_DOWN_V_10, OLW_HENRYBODY_BODY_DOWN_V_20 },
        { OLW_HENRYBODY_NEAR_CLIP_V_GAME, OLW_HENRYBODY_NEAR_CLIP_V_4, OLW_HENRYBODY_NEAR_CLIP_V_8, OLW_HENRYBODY_NEAR_CLIP_V_12,
          OLW_HENRYBODY_NEAR_CLIP_V_20, OLW_HENRYBODY_NEAR_CLIP_V_30 },
        { OLW_HENRYBODY_HENRY_S_HAND_V_OFF, OLW_HENRYBODY_HENRY_S_HAND_V_ON } };  // v3.100.0 HENRY
    int k, i;
    g_hyGreyOld = Ol4Add(OLW_HB_NEEDS_PE), g_hyGreyHand = Ol4Add(OLW_HB_HANDOVER), g_hyGreyNa = Ol4Add(OLW_R302_NA);
    for (k = 0; k < HYK_N; ++k) {
        for (i = 0; i < kHyCount[k] && i < 8; ++i) g_hyIds[k][i] = (DWORD)Ol4Add(kV[k][i]);
        g_hyRowD[k] = Ol4Add(kDescT[k]);
        FillRow(t + 7 * n++, kIn[k], kGet[k], g_hyIds[k], kHyCount[k], Ol4Add(kLabel[k]), kDesc[k]);
    }
    return n;
}
static int HyRowGrey(int k) { return k >= 0 && k < HYK_N && !HyKeyLive(k); }
static void HySnapshot(void)
{
    int k;
    if (!g_iniFallback) HyReadIni(0);  // an ini edit since: the rows show it
    for (k = 0; k < HYK_N; ++k) g_hySnap[k] = g_hyIdx[k];
}
static int HyRowChanged(int k) { return g_snapOn && k >= 0 && k < HYK_N && g_hyIdx[k] != g_hySnap[k]; }
static int HyChanged(void)
{
    int k;
    for (k = 0; k < HYK_N; ++k)
        if (HyRowChanged(k)) return 1;
    return 0;
}
static void HyDiscard(void)
{
    int k;
    if (!g_snapOn) return;
    for (k = 0; k < HYK_N; ++k)
        if (g_hyIdx[k] != g_hySnap[k]) HySet(k, g_hySnap[k], "discarded");
}
// the head fold of Refined's own redraws (room302.inc R3HeadFold): Henry's body of ours is built and hides its head
// (v3.94.0 CORE: or hers, by her own row)
static int HyRedrawFolds(void)
{
    return g_hy.built && (g_hy.who == HY_WHO_EILEEN ? EbHideHead() : g_hyIdx[HYK_HEAD] == 1) && HY_STAGE == 1;
}

// Init (DllMain thread), from R3Install (after its probe)
static void HyInstall(void)
{
    HyReadIni(1);
    HyValuesStock();
    HyDecide(0, "at start");
    EbInstall();  // v3.94.0 CORE
}
