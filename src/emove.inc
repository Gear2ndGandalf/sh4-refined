// v3.98.0 MOVE: bit 32 (R3_EMOVE): the movement of the played Eileen in Room 302. Playable Eileen v1.45.0 leaves the call at 0x52DF2C (of 0x52D710)
// stock when SH4R_Room302 offers the bit, and rests its own PadAnalog; here is the same movement: the left stick at any angle and push, a step that
// grows and ends softly, no step while she lies. Pure part: emove_sim.h. With Henry played, in an event or outside Room 302 the call is the stock one.
// Without Playable Eileen, or with one that does not give the bit, nothing is patched. room302.inc calls EvDecide before `decided` = 1.
#include "emove_sim.h"

static const Site kEvSite = { 0x52DF2C, { 0xE8, 0xDF, 0xF7, 0xFF, 0xFF }, 5 };  // call 0x52D710
static volatile LONG g_evOwn = R3_OWN_NONE, g_evFault;
static int(__cdecl *g_evPeOn)(void);        // SH4PE_Enabled()
static float g_evWalk = 1.0f;               // EmvWalk
static EmvEase g_evEase;
static EmvOut g_evOut;
static long g_evBody;                       // the body the eased step belongs to (SH4R_Room302Eileen.built)
static volatile LONG g_evPadLogs;

static LONG EvTaken(void) { return g_evOwn == R3_OWN_REFINED ? (LONG)R3_EMOVE : 0; }
static void EvFaulted(const char *where)
{
    InterlockedExchange(&g_evFault, 1);
    memset(&g_evOut, 0, sizeof g_evOut), g_ebMove.inOk = 0;
    LogAnomaly("room 302", "eileen's movement faulted (%s): the game's own movement for this session", where);
}
static void __cdecl EvBefore(float *fl)     // game thread, right before 0x52D710
{
    memset(&g_evOut, 0, sizeof g_evOut);
    if (g_evFault) return;
    __try {
        const EbTable *const t = &SH4R_Room302Eileen;
        EmvIn in;
        float now[20];
        if (!fl || HY_STAGE != 1 || *(volatile const int *)(HY_P + 0x410) == 1 || (g_evPeOn && !g_evPeOn())) return;
        if (t->built != g_evBody) memset(&g_evEase, 0, sizeof g_evEase), g_evBody = t->built;  // another body, or none: she starts at rest
        in.lying = g_ebPe && g_ebPe->collapse != 0;
        in.body = t->built != 0;
        in.feel = t->feel, in.walk = g_evWalk;
        in.fps = *(volatile const int *)0x5D5248;
        in.pad = EyVal(EYK_PAD) != 0.0f && g_omCapSeen != 0 && GetTickCount() - g_omCapTick <= EMV_PAD_MS;
        in.rawX = g_omCapX, in.rawY = g_omCapY;
        in.strafe = *(volatile const BYTE *)0x1091AE7 != 0;
        memcpy(now, fl, sizeof now);
        if (!EmvBefore(&g_evEase, &in, now, &g_evOut)) return;
        fl[0] = now[0], fl[3] = now[3], fl[19] = now[19];
        g_ebMove.inOk = g_evOut.inOk, g_ebMove.inF = g_evOut.inF, g_ebMove.inS = g_evOut.inS;
        if (g_evOut.pad && LogQuota(&g_evPadLogs, 3))
            Log("eileen's movement: the left stick (raw %ld, %ld): ahead %.2f, aside %.2f%s", in.rawX, in.rawY, g_evOut.f, g_evOut.s,
                in.strafe ? "" : " (X turns: controls option)");
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        EvFaulted("before the move");
    }
}
static void __cdecl EvAfter(float *fl)      // ... and right after it: the block as the game (or the stick) filled it
{
    if (!g_evOut.restore) return;
    __try {
        EmvAfter(&g_evOut, fl);
        g_evOut.restore = 0;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        EvFaulted("after the move");
    }
}
static const DWORD g_evMoveFn = 0x52D710;
static __declspec(naked) void EvMoveStub(void)  // 0x52DF2C: [esp + 4] = the flags block, edi = the caller's output (0x52D710 writes through it)
{
    __asm {
        pushad
        push dword ptr [esp + 0x24]
        call EvBefore
        add esp, 4
        popad
        push dword ptr [esp + 4]
        call dword ptr [g_evMoveFn]
        add esp, 4
        pushad
        push dword ptr [esp + 0x24]
        call EvAfter
        add esp, 4
        popad
        ret
    }
}

// ---------------------------------------------------------------- whose it is
static int EvSiteState(void)
{
    const BYTE *const c = (const BYTE *)(ULONG_PTR)kEvSite.va;
    if (!memcmp(c, kEvSite.stock, kEvSite.len)) return R3S_STOCK;
    return c[0] == 0xE8 && kEvSite.va + 5 + *(const DWORD *)(c + 1) == (DWORD)(ULONG_PTR)EvMoveStub ? R3S_OURS : R3S_OTHER;
}
static void EvDecide(int atTick, const char *when)  // R3Decide, after the probe and before `taken` / `decided`
{
    R3OwnIn in;
    int a, own, given, walkGiven;
    if (!g_r3Pe || EvTaken()) return;       // (without Playable Eileen there is no Eileen)
    memset(&in, 0, sizeof in);
    in.peMapped = 1;
    in.yieldExp = g_r3Yield != NULL;
    in.yieldDecided = g_r3Yield && g_r3Yield->decided;
    in.yieldMask = g_r3Yield ? (unsigned)g_r3Yield->yield : 0u;
    in.peListsSite = R3PeLists(kEvSite.va, 5);
    in.sites = EvSiteState();
    in.avail = 1;
    in.atTick = atTick;
    if (!atTick && in.yieldExp && !in.yieldDecided && (in.sites != R3S_STOCK || !g_omReady)) {
        // her Init runs after ours and reads the offer then: what we could not take is not offered, and hers goes on
        SH4R_Room302.offer &= ~R3_EMOVE;
        Log("eileen's movement: not offered to Playable Eileen (%s): it stays hers", in.sites != R3S_STOCK ? "0052DF2C is not the stock call"
            : "the stick's hook 00407B15 / 00407B28 is not in");
    }
    own = R3DecideOwner(&in, R3_EMOVE, &a);
    given = in.yieldDecided && (in.yieldMask & R3_EMOVE);
    if (a && given)
        LogAnomaly("room 302", "eileen's movement: Playable Eileen gives it, but 0052DF2C is %s%s: the game's own movement this session",
                   in.sites == R3S_STOCK ? "stock" : "another module's", in.peListsSite ? " and in its patch list" : "");
    if (own == R3_OWN_REFINED && in.sites == R3S_STOCK) {
        GpPatch p;
        GpBranch(&p, kEvSite.va, 0xE8, EvMoveStub, 5);
        if (!GpApplyAll(&p, 1, "eileen's movement")) own = R3_OWN_NONE;
    }
    if (own == R3_OWN_REFINED) {
        walkGiven = (in.yieldMask & R302F_WALK) != 0;
        g_evPeOn = HasExport(g_r3Pe, "SH4PE_Enabled") ? (int(__cdecl *)(void))GetProcAddress(g_r3Pe, "SH4PE_Enabled") : NULL;
        g_evWalk = 1.0f;
        if (!walkGiven) {
            char b[48];
            GetPrivateProfileStringA("Room302", "WalkSpeed", "0.65", b, sizeof b, g_r3PeIni);
            g_evWalk = EmvWalk(0, EmvWalkParse(b));
        }
        g_ebMove.mine = 1;
        Log("eileen's movement: SH4 Refined's (%s): hook in at 0052DF2C; walk speed %s%s", when,
            walkGiven ? "in the game's own factor" : "from SH4PlayableEileen.ini", g_omReady ? "" : "; no analog stick (its hook is not in)");
    }
    InterlockedExchange(&g_evOwn, own);
}
