// ================================================================ v3.114.0 SIX: more than five events in one tick
// The request pass 0x4F7370 (once a tick) collects the events that want to start in a list of five on its stack. Its first loop stops at five,
// its second one adds every further request without a look at the length: the sixth pair {number, class} lies on the return address, and the
// game jumps to address 5 and is gone. The queue itself has no limit for triggers. Met by a jump between worlds before the intro is over (six
// hauntings of Room 302 are due together then), so by Travel, the editor and packs. [code: GOG v7; seen by SH4 Unreal's Session 9, KB 482]
// The list is the topmost thing in the frame, so a larger frame is a longer list and no other offset changes:
//   0x4F7370  sub esp, 38h  ->  78h     thirteen places
//   0x4F73B2  add esp, 38h  ->  78h     the two ways out
//   0x4F7539  add esp, 38h  ->  78h
//   0x4F74BC  call 0x4D0D00 (the number of requests, the second loop's end)  ->  our stub: 0 once thirteen are in, so the loop ends there
// What does not fit any more is not started in this tick; the queue is cleared as always and a trigger asks again in the next.
// Six to thirteen start in the order the queue has them, as the game means to. With five or fewer nothing is different.
// earm.inc's places in the same function (0x4F7452, 0x4F745B) and Playable Eileen's own there do not use the frame.
// Hidden [Fixes] EventListGuard=0: as v3.113.0. Test: test\sixreq_test.c runs the game's own code.
#define SIX_ROOM 13

static int g_sixIn;                       // all four places are written
static volatile DWORD g_sixMost;          // game thread: the longest list so far
static volatile DWORD g_sixFull;          // ... ticks in which the list was full
static const DWORD g_sixCount = 0x4D0D00;

static __declspec(naked) void hkSixCount(void)  // call from 0x4F74BC; ebx = how many are in, esi = the next number (1 and up)
{
    __asm {
        cmp ebx, dword ptr [g_sixMost]
        jbe known
        mov dword ptr [g_sixMost], ebx
    known:
        cmp ebx, SIX_ROOM
        jae full
        jmp dword ptr [g_sixCount]
    full:
        inc dword ptr [g_sixFull]
        xor eax, eax
        ret
    }
}

static void SixInstall(void)  // Init
{
    static const Site kSite[] = {
        { 0x4F7370, { 0x83, 0xEC, 0x38, 0xA1, 0x34, 0x1C, 0x0A, 0x01, 0x56, 0x33, 0xF6, 0x57 }, 12 },
        { 0x4F73B0, { 0x5F, 0x5E, 0x83, 0xC4, 0x38, 0xE9 }, 6 },
        { 0x4F73ED, { 0x89, 0x74, 0xDC, 0x1C, 0x89, 0x44, 0xDC, 0x20, 0x43 }, 9 },
        { 0x4F7498, { 0 }, 45, "71a85e1a199df499993767ef8f5b09c7" },   // the second loop
        { 0x4F74C5, { 0 }, 60, "a280d607c83c03ce3141e44c2db660f5" },   // the reads of the third
        { 0x4F7536, { 0x5B, 0x5F, 0x5E, 0x83, 0xC4, 0x38, 0xE9 }, 7 },
    };
    static const BYTE kRoom = 0x38 + (SIX_ROOM - 5) * 8;
    static const DWORD kAt[3] = { 0x4F7372, 0x4F73B4, 0x4F753B };
    static const BYTE kStock = 0x38;
    DWORD old, prot;
    int i, ok = 1;
    if (!GetPrivateProfileIntA("Fixes", "EventListGuard", 1, g_iniPath)) {
        Log("events in one tick: guard off ([Fixes] EventListGuard=0): the game's own code");
        return;
    }
    for (i = 0; i < (int)(sizeof kSite / sizeof kSite[0]); ++i)
        if (!SiteOk(&kSite[i])) {
            Log("events in one tick: guard NOT in: %08lX is not the GOG v7 code (another mod?): nothing written", kSite[i].va);
            return;
        }
    // the whole function is made writable first: from here on no single write can fail for want of it, so no frame of two sizes can stay
    if (!VirtualProtect((void *)0x4F7370, 0x1D0, PAGE_EXECUTE_READWRITE, &old)) {
        LogAnomaly("install", "events in one tick: the guard could not be written (the code is locked): as in the stock game");
        return;
    }
    for (i = 0; i < 3 && ok; ++i) ok = Poke(kAt[i], &kRoom, 1);
    if (ok) ok = PokeBranch(0x4F74BC, 0xE8, hkSixCount, 5);
    if (!ok) {  // all or none: a frame of two sizes would not come back
        for (i = 0; i < 3; ++i)
            if (*(const BYTE *)kAt[i] != kStock) Poke(kAt[i], &kStock, 1);
    }
    VirtualProtect((void *)0x4F7370, 0x1D0, old, &prot);
    if (!ok) {
        LogAnomaly("install", "events in one tick: the guard could not be written: as in the stock game");
        return;
    }
    g_sixIn = 1;
    Log("events in one tick: guard in (004F7370): room for %d events that start together, the game's own list ends at five and overwrites "
        "its way back; hidden [Fixes] EventListGuard=0 turns it off", SIX_ROOM);
}
// FrameEndC (game thread): one line when it first acted
static void SixFrameTick(void)
{
    static BYTE s_said;
    if (s_said || g_sixMost <= 5) return;
    s_said = 1;
    Log("events in one tick: first time: %lu together, the game's own list would have run over", g_sixMost);
}
static void SixSessionLine(void)  // loghealth.inc LhSessionEndC
{
    if (g_sixIn && g_sixMost > 5) Log("events in one tick session: at most %lu together, the longer list was full in %lu tick(s)", g_sixMost, g_sixFull);
}
