// playas_standin.c: v3.92 PASA: a small stand-in for the Play As block, written for the tests: it borrows and gives back the same game words by the
// contract (SPEC_PLAYAS_DECOMPILE.md, interface 1) and faults where the test tells it to. Nothing of the real block is in it.
// make_playas_standin.py links it at a fixed base and turns it into a playas.dat. No Windows, no C library.
typedef unsigned long DWORD;
typedef unsigned short WORD;
typedef unsigned char BYTE;
int _fltused = 1;  // (no C library)
#define EXP __declspec(dllexport)
#define I(a) (*(volatile int *)(a))
#define P(a) (*(BYTE *volatile *)(a))
// a function that leaves for a game address by a distance: E9 <address>, then a mark the script looks for (it makes the distance)
#define GAME(name, b0, b1, b2) __declspec(naked) static void __cdecl name(void) { __asm { __asm _emit 0xE9 __asm _emit b0 __asm _emit b1 __asm _emit b2 __asm _emit 0 \
    __asm _emit 0x44 __asm _emit 0x49 __asm _emit 0x53 __asm _emit 0x54 __asm _emit 0x1A __asm _emit 0x2B __asm _emit 0x3C __asm _emit 0x4D } }
GAME(GameNote, 0xA0, 0x84, 0x4F)   // 0x4F84A0
GAME(GameList, 0x60, 0xE7, 0x45)   // 0x45E760

EXP volatile int play[0x48];                          // 0x120 bytes
EXP BYTE gPadButtons[56] = { 0, 0x39, 0, 0, 2, 0x2D };
EXP volatile int gPadCells[13];
EXP volatile int gFade[16] = { 0, 0, 0, 0, 0, 16 };   // here: the test's switches and counts
enum { C_FRAMES, C_UPDATES, C_INPUTS, C_HOOKS, C_ABORTS, C_STEPS, C_STEP, C_FAULT, C_FAULTSTEPS, C_HOLD, C_LASTWHY, C_IDLES, C_GONES, C_NOTAKE };  // C_FAULT: 1 PlayFrame, 2 the being's update, 3 a game function below it, 4 a hook, 5 PlayIdle, 6 the update, numbers left on the FPU, 7 RideInput before and 8 after its pointer was called, 9 it calls it twice, 10 never
EXP volatile int gPartyWeapon[1], gPartyCurse[1], gPartyLift[1];
EXP DWORD(__cdecl *gInput)(void) = (DWORD(__cdecl *)(void))0x52F260;
static DWORD g_was;                                   // the being's own update
static void Crash(void) { *(volatile int *)4 = 1; }

static void __cdecl BeingUpdate(void *task)
{
    ++gFade[C_UPDATES];
    if (gFade[C_FAULT] == 2) Crash();
    if (gFade[C_FAULT] == 3) GameNote();
    if (gFade[C_FAULT] == 6) {
        __asm fldz
        __asm fldz
        __asm fldz
        Crash();
    }
    (void)task;
}
static void Bits(int n, int on)
{
    BYTE *const m = P(n ? 0x10A1260 : 0x10A10D0);
    if (!m) return;
    if (on) *(volatile WORD *)(m + 0xE4) |= 6;
    else *(volatile WORD *)(m + 0xE4) &= ~6;
}
static void BeingBack(void)
{
    BYTE *const t = (BYTE *)play[1];
    if (t && *(DWORD *)(t + 0x404) == (DWORD)BeingUpdate) *(DWORD *)(t + 0x404) = g_was, *(int *)(*(BYTE **)(*(BYTE **)(t + 0x408) + 0x38) + 0x98) = 0;
}
// v3.92 MAKE: a being made for the player, by the contract: made anew behind each door, five tries, taken into the end by the other side's destroy
static int Here(void *t) { void *p = 0; while ((p = ((void *(__cdecl *)(void *))GameList)(p)) != 0) if (p == t) return 1; return 0; }
static float *Hp(void) { return *(float **)(*(BYTE **)((BYTE *)play[1] + 0x408) + 0x34); }
static void MadeEnd(void)
{
    if (play[1] && Here((void *)play[1])) { if (*Hp() > 0.0f) ((void(__cdecl *)(void *))play[0x14])((void *)play[1]); else BeingBack(); }
}
static int Coming(void)  // 1 = it is not there (yet)
{
    void *t;
    if (play[3] != I(0xFD5A90) || play[4] != I(0xFD5A94)) play[3] = I(0xFD5A90), play[4] = I(0xFD5A94), play[1] = play[2] = play[0x1F] = play[0xC] = play[0xD] = play[0xE] = play[0xF] = 0, play[0x10] = 90;
    if (play[1]) return 0;
    if (play[0x10] > 0) --play[0x10];
    Bits(0, play[0x10] > 0), Bits(1, play[0x10] > 0), play[0x28] = play[0x10] > 0 ? 6 : 0;
    if (!play[0xC] || play[0xF] || play[0xD]-- > 0) return 1;
    t = ((void *(__cdecl *)(int, int, void *, float))play[0x13])(play[8], play[9], (void *)0x10A0F60, 0.5f);
    if (t && !gFade[C_NOTAKE]) play[1] = (int)t, play[2] = *(int *)((BYTE *)t + 0x408), play[0xC] = play[0xE] = 0, *Hp() = Hp()[1] * (*(float *)&play[0x1D] > 0.0f ? *(float *)&play[0x1D] * 0.01f : 1.0f);
    else { play[0xD] = 15; if (++play[0xE] >= 5) play[0xF] = 1; }
    return 1;
}
EXP void __cdecl PlayFrame(void)
{
    ++gFade[C_FRAMES];
    if (gFade[C_FAULT] == 1) Crash();
    if (!play[0]) return;
    if (play[0xB] && !play[5]) {
        if (Coming()) return;
        if (!Here((void *)play[1]) || *Hp() <= 0.0f) {  // gone, or it fell: after 75 frames it is over
            if (Here((void *)play[1]) && ++play[0x3B] < 75) return;
            play[6] = Here((void *)play[1]) ? 7 : 3;
            if (play[6] == 7) BeingBack();
            I(0x10A0F44) = play[0x16], I(0x10A1144) = 0, Bits(0, 0), Bits(1, 0), play[0x28] = play[0x3B] = 0, play[0] = 0;
            return;
        }
    }
    if (play[5]) {  // the end as asked
        if (play[0xB]) MadeEnd(); else BeingBack();
        I(0x10A0F44) = play[0x16], I(0x10A1144) = 0, Bits(0, 0), Bits(1, 0);
        play[0x28] = 0, play[5] = 0, play[6] = 5, play[0] = 0;
        return;
    }
    if (!play[0x1F]) {
        BYTE *const t = (BYTE *)play[1];
        g_was = *(DWORD *)(t + 0x404), *(DWORD *)(t + 0x404) = (DWORD)BeingUpdate;
        *(int *)(*(BYTE **)(*(BYTE **)(t + 0x408) + 0x38) + 0x98) = 1;
        play[0x1F] = 1, play[0x28] = 6;
        if (!play[0xB]) *(float *)&play[0x1D] = 100.0f;
    }
    if (play[0xB]) *(float *)&play[0x1D] = Hp()[0] / Hp()[1] * 100.0f;
    I(0x10A0F44) = 1, I(0x10A1144) = 1, Bits(0, 1), Bits(1, 1);
}
EXP int __cdecl PlayAbort(int why)  // counts each step before it does it; after a fault the next call goes on behind it
{
    ++gFade[C_ABORTS], gFade[C_LASTWHY] = why;
    while (gFade[C_STEP] < gFade[C_STEPS]) {
        const int s = ++gFade[C_STEP];
        if ((unsigned)gFade[C_FAULTSTEPS] >> (s & 31) & 1) Crash();
        if (!play[0] && s == 1 && !play[0x1F]) break;
        switch (s) {
        case 1: if (play[0xB]) MadeEnd(); else BeingBack(); break;
        case 2: I(0x10A0F44) = play[0x16]; break;
        case 3: I(0x10A1144) = 0; break;
        case 4: Bits(0, 0); break;
        case 5: Bits(1, 0); break;
        case 6: play[0] = 0, play[6] = 8; break;
        case 7: play[0x28] = 0; break;
        case 8: play[0x1F] = 0; break;
        }
    }
    gFade[C_STEP] = 0;
    return 0;
}
EXP int __cdecl PlayIdle(void)
{
    ++gFade[C_IDLES];
    if (gFade[C_FAULT] == 5) Crash();
    return !play[0] && !gFade[C_HOLD];
}
EXP DWORD __cdecl RideInput(void)
{
    DWORD r = 0;
    ++gFade[C_INPUTS];
    if (gFade[C_FAULT] == 7) Crash();
    if (gFade[C_FAULT] != 10) r = gInput();
    if (gFade[C_FAULT] == 8) Crash();
    if (gFade[C_FAULT] == 9) r = gInput();
    return r;
}
EXP void __cdecl HookAny(void) { ++gFade[C_HOOKS]; if (gFade[C_FAULT] == 4) Crash(); }
EXP int __cdecl WallPlace(void) { GameList(); return 0; }
EXP void __cdecl SpawnAndrew(void *t) { (void)t; }
EXP void __cdecl SpawnGone(void *t) { ++gFade[C_GONES]; (void)t; }
EXP int __cdecl FilesLetGo(void) { return 1; }
EXP void __cdecl SpawnWallMan(void *t) { (void)t; }
EXP void __cdecl SpawnStool(void *t) { (void)t; }
EXP void __cdecl SpawnWheelchair(void *t) { (void)t; }
EXP void *gUnused[2] = { BeingUpdate, (void *)play };  // two more own addresses
