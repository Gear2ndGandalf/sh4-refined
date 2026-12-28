// ================================================================ v3.100.1 PARK: the kept-file guard
// The game keeps the files of the last place at the top of its memory block. When the next place's are kept too (0x5520A0), the
// older ones are copied down (memmove) over files that are not needed any more, and only AFTER the copy the list of the Direct3D
// objects (0x417330, once each for index buffers, textures and vertex buffers) releases the objects whose holder (the variable
// with the pointer) lay in the place just overwritten, and writes 0 into each holder (0x4173C3): 4 zero bytes per object into the
// file that lies there NOW. Taken back into use later, it has holes: points of a model at the middle of the world (black spikes
// and bars), broken room geometry or picture records. The stock game does it with Henry too. [code: GOG v7, md5 15a85581;
// measured by Playable Eileen's Session 49: 973 to 1191 zeros in one chain of scenes]
//   0x4173BE  `mov eax,[esi] / mov ecx,[eax+10h] / mov dword ptr [ecx],0` (11 bytes), right after the Release. esi = the list's
//             cursor, node +0Ch = the object just released, +10h = its holder. Repair: the 0 only while the holder still names that
//             object. The node is erased right after in both cases (0x4173D3), so the list never releases the object again.
//             eax and ecx leave as in the game's code; edx is loaded anew at 0x4173C9; no flag is read before the next compare.
// The file's own objects: its nodes are re-addressed before the test, its copied holders still name them, so they become 0 as before.
// No log, lock or allocation in the hook. Hidden [Fixes] KeptFileGuard=0: as v3.100.0.
// Included after gumguard.inc (RmPeHook). Test: test\keptfile_test.c runs the game's own code.
#include "keptfile_sim.h"

static int g_kfgDecision = KFD_OFF;                 // KFD_*
static volatile DWORD g_kfgCleared, g_kfgKept;      // game thread: holders set to 0 as in the stock game; writes left out
static volatile DWORD g_kfgAt;                      // where the last one left out was
static const DWORD g_kfgGoOn = 0x4173C9;

static __declspec(naked) void hkKfgHolder(void)  // jmp from 0x4173BE
{
    __asm {
        mov eax, dword ptr [esi]
        mov ecx, dword ptr [eax + 10h]
        mov edx, dword ptr [eax + 0Ch]
        cmp dword ptr [ecx], edx
        jne kept
        mov dword ptr [ecx], 0
        inc dword ptr [g_kfgCleared]
        jmp dword ptr [g_kfgGoOn]
    kept:
        inc dword ptr [g_kfgKept]
        mov dword ptr [g_kfgAt], ecx
        jmp dword ptr [g_kfgGoOn]
    }
}

static void KfgInstall(void)  // Init
{
    static const Site kStock = { 0x417330, { 0 }, 212, "6b5f57a2323f197cbaf3e4b9dff83980" };  // the whole function
    const int on = GetPrivateProfileIntA("Fixes", "KeptFileGuard", 1, g_iniPath) != 0;
    int kind = KFK_OTHER;
    __try {
        if (RmPeHook(0x4173BE)) kind = KFK_HERS;
        else if (!on || SiteOk(&kStock)) kind = KFK_STOCK;  // (off: nothing is written, no byte check to count)
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        kind = KFK_OTHER;
    }
    g_kfgDecision = KfgDecide(kind, on);
    switch (g_kfgDecision) {
    case KFD_OURS:
        if (PokeBranch(0x4173BE, 0xE9, hkKfgHolder, 11))
            Log("kept files: guard in (004173BE): a file the game keeps in memory is no longer damaged when it is moved over an older "
                "one; hidden [Fixes] KeptFileGuard=0 turns it off");
        else {
            g_kfgDecision = KFD_FOREIGN;
            LogAnomaly("install", "kept files: 004173BE could not be written: as in the stock game");
        }
        break;
    case KFD_HERS:
        Log("kept files: Playable Eileen's own guard is in (004173BE): Refined leaves the place alone");
        break;
    case KFD_FOREIGN:
        Log("kept files: guard NOT in: 00417330 is not the GOG v7 code (004173BE %02X %02X; another mod?): nothing written",
            *(const BYTE *)0x4173BE, *(const BYTE *)0x4173BF);
        break;
    default:
        Log("kept files: guard off ([Fixes] KeptFileGuard=0): the game's own code");
    }
}
// FrameEndC (game thread): one line when it first acted
static void KfgFrameTick(void)
{
    static BYTE s_said;
    if (s_said || !g_kfgKept) return;
    s_said = 1;
    Log("kept files: first repair: %lu write(s) into a kept file left out (last at %08lX), %lu made as in the stock game",
        g_kfgKept, g_kfgAt, g_kfgCleared);
}
static void KfgSessionLine(void)  // loghealth.inc LhSessionEndC
{
    if (g_kfgDecision != KFD_OURS || !g_kfgKept) return;
    Log("kept files session: %lu write(s) into kept files left out, %lu made as in the stock game", g_kfgKept, g_kfgCleared);
}
