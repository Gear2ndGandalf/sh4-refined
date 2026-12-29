// pecheats_test.c: v3.102.0 PEC: the cheats beside Playable Eileen, the SHIPPED code (pecheats_extract.py) against the clean exe laid out at its own
// addresses: Player Size's place in front of her bone build at 0x55C794 (she is On, she is Off, she is not there, a stranger is there), and the
// hits of her submachine gun in hkOhk at 0x44F605. Nothing of the game runs but the two call sites themselves.
#include <windows.h>
#include <math.h>
#include <stdio.h>
#include <stdarg.h>
#include "../src/menucheat_sim.h"
static int g_n, g_bad;
static char g_last[512], g_anom[512];
#define CK(c) (++g_n, (c) ? 0 : (++g_bad, printf("FAIL line %d: %s   [%s] [%s]\n", __LINE__, #c, g_last, g_anom)))
// ---- what the code takes from the rest of Refined
#define MC_I(a) (*(volatile int *)(a))
#define MC_F(a) (*(volatile float *)(a))
#define MC_BODY (*(BYTE *volatile *)0x10A10D0)
#define MC_WEAP (*(BYTE *volatile *)0x10A1260)
enum { MC_SIZE = 7 };
enum { HY_HOST_WAIT, HY_HOST_NATIVE };
static const char kMcOther[] = "Used by another mod", kMcNow[] = "Not right now";
static volatile float g_mcSize = 1.0f;
static int g_mcFault, g_r3Decided, g_hyNative, g_hyNativeTried, g_hyHost = HY_HOST_NATIVE, g_natCalls;
static LONG g_mcQLog;
static HMODULE g_r3Pe;
static const BYTE *g_shfDrawT;
typedef struct { DWORD va; BYTE stock[32]; int len; const char *md5; } Site;
static int SiteOk(const Site *s) { return !memcmp((const void *)(ULONG_PTR)s->va, s->stock, s->len); }
static int g_pokes, g_pokeFail;
static int PokeBranch(DWORD va, BYTE op, const void *to, int len)
{
    BYTE b[5];
    if (g_pokeFail || len != 5) return 0;
    b[0] = op, *(DWORD *)(b + 1) = (DWORD)(ULONG_PTR)to - (va + 5);
    memcpy((void *)(ULONG_PTR)va, b, 5), FlushInstructionCache(GetCurrentProcess(), (void *)(ULONG_PTR)va, 5);
    ++g_pokes;
    return 1;
}
static int McPtr(const void *p) { return (ULONG_PTR)p >= 0x10000; }
static int LogQuota(LONG *q, int n) { return ++*q <= n; }
static void Log(const char *f, ...) { va_list v; va_start(v, f); vsprintf_s(g_last, sizeof g_last, f, v); va_end(v); }
static void LogAnomaly(const char *w, const char *f, ...) { va_list v; (void)w; va_start(v, f); vsprintf_s(g_anom, sizeof g_anom, f, v); va_end(v); }
static int TaskSlotOk(const void *p) { const DWORD d = (DWORD)(ULONG_PTR)p - 0x11B6020; return d < 0x430 * 300 && d % 0x430 == 0; }
static BYTE g_dll[0x1000];  // Playable Eileen's dll: her gate thunks lie in here
static void CamModRange(HMODULE m, DWORD *lo, DWORD *hi) { *lo = (DWORD)(ULONG_PTR)m, *hi = *lo + sizeof g_dll; }
static int HyNativeInstall(const char *when) { (void)when; ++g_natCalls; return 0; }
static DWORD g_ohkBack;
static int g_hits;
static const void *g_hitTask, *g_hitHp, *g_hitAtk;
static DWORD g_hitDmg;
static DWORD __cdecl PcHitDamage(BYTE *task, const float *hp, DWORD d, const void *atk) { ++g_hits, g_hitTask = task, g_hitHp = hp, g_hitDmg = d, g_hitAtk = atk; return 0x7777u; }
#include "out/pecheats_code.h"

static BYTE g_arena[0x1400000];  // (linked at 0x10000: the block covers the game's addresses)
static int Setup(const char *path)
{
    FILE *f = fopen(path, "rb");
    long n;
    BYTE *file;
    IMAGE_NT_HEADERS32 *h;
    IMAGE_SECTION_HEADER *s;
    DWORD old;
    int i;
    if (!f) return 0;
    fseek(f, 0, SEEK_END), n = ftell(f), fseek(f, 0, SEEK_SET);
    file = malloc(n);
    if (fread(file, 1, n, f) != (size_t)n) return 0;
    fclose(f);
    h = (IMAGE_NT_HEADERS32 *)(file + ((IMAGE_DOS_HEADER *)file)->e_lfanew);
    if ((ULONG_PTR)g_arena > 0x400000 || (ULONG_PTR)g_arena + sizeof g_arena < 0x400000 + h->OptionalHeader.SizeOfImage) return 0;
    if (!VirtualProtect((void *)0x400000, h->OptionalHeader.SizeOfImage, PAGE_EXECUTE_READWRITE, &old)) return 0;
    VirtualProtect(g_dll, sizeof g_dll, PAGE_EXECUTE_READWRITE, &old);
    s = IMAGE_FIRST_SECTION(h);
    for (i = 0; i < h->FileHeader.NumberOfSections; ++i)
        memcpy((BYTE *)0x400000 + s[i].VirtualAddress, file + s[i].PointerToRawData, min(s[i].SizeOfRawData, h->OptionalHeader.SizeOfImage - s[i].VirtualAddress));
    return 1;
}
static void Jmp(DWORD at, const void *to) { *(BYTE *)(ULONG_PTR)at = 0xE9, *(DWORD *)(ULONG_PTR)(at + 1) = (DWORD)(ULONG_PTR)to - at - 5; }

// ---- the game's bone build and hers: every call makes the bones anew from the skeleton; hers then moves the hair (the last bone)
#define BONES 5
typedef struct { BYTE b[0x140]; } Obj;
static Obj g_body, g_wep, g_other;
static float g_m[4][16 * (BONES + 2)];
static int g_order, g_builtAt, g_hersAt;
static void __cdecl Build(void *skel, float *m)
{
    int i, j;
    g_builtAt = ++g_order;
    for (i = 0; i < *(int *)((BYTE *)skel + 0x14); ++i)
        for (j = 0; j < 16; ++j) m[16 * i + j] = j % 5 == 0 ? 1.0f : j == 13 ? -100.0f * i : j == 12 ? 100.0f : 0.0f;
}
static void __cdecl HersOn(void *skel, float *m) { Build(skel, m); g_hersAt = ++g_order; if (m == g_m[0]) m[16 * (BONES - 1) + 12] += 7.0f; }
static void __cdecl HersOff(void *skel, float *m) { Build(skel, m); g_hersAt = ++g_order; }
static void Mk(Obj *o, int i)
{
    memset(o, 0, sizeof *o);
    *(int *)(o->b + 0x70 + 0x14) = BONES;
    *(void **)(o->b + 0xE0) = o->b + 0x70, *(float **)(o->b + 0xC0) = g_m[i];
    *(float *)(o->b + 0x10) = 100.0f, *(float *)(o->b + 0x14) = 0.0f, *(float *)(o->b + 0x18) = 0.0f;
}
static BYTE *g_drawObj;
static __declspec(naked) void DrawSite(void)  // the game's own bytes 0x55C782 .. 0x55C79B, a ret stands behind them
{
    __asm {
        push ebx
        push esi
        push edi
        mov ebx, g_drawObj
        mov eax, 55C782h
        call eax
        pop edi
        pop esi
        pop ebx
        ret
    }
}
static void Draw(Obj *o) { g_drawObj = o->b; DrawSite(); }
static BYTE g_stock[5];
static void Pe(int there, int on)  // her dll there (her call at the site goes to a thunk in it), and which of her two builds it leads to
{
    memcpy((void *)0x55C794, g_stock, 5);
    g_mcSizeNext = 0, g_mcSizeBad = 0, g_mcSize = 1.0f, g_r3Decided = 0, g_pokes = 0, g_natCalls = 0, g_last[0] = g_anom[0] = 0;
    g_r3Pe = there ? (HMODULE)g_dll : NULL;
    if (there) *(BYTE *)0x55C794 = 0xE8, *(DWORD *)0x55C795 = (DWORD)(ULONG_PTR)(g_dll + 0x40) - 0x55C799;
    Jmp((DWORD)(ULONG_PTR)(g_dll + 0x40), on ? HersOn : HersOff);
}
#define Y(i, b) g_m[i][16 * (b) + 13]
#define SX(i, b) g_m[i][16 * (b)]

// ---- a hit at 0x44F605: edi = the attack object, [esp+1Ch] the damage, [esp+20h] the HP block, [ebp+8] the victim
static DWORD g_recs[32], g_seenEcx, g_seenEdi;
static __declspec(naked) void Back(void)  // 0x44F60D: the attack object is on the stack for the call behind it
{
    __asm {
        mov g_seenEcx, ecx
        mov g_seenEdi, edi
        add esp, 4
        ret
    }
}
static __declspec(naked) void __cdecl Hit(void *victim, void *atk, DWORD dmg, void *hp)
{
    __asm {
        push ebp
        mov ebp, esp
        push esi
        push edi
        mov esi, offset g_recs
        mov edi, [ebp + 0Ch]
        push dword ptr [ebp + 14h]
        push dword ptr [ebp + 10h]
        push 0
        push 0
        push 0
        push 0
        push 0
        push 0
        call hkOhk
        add esp, 32
        pop edi
        pop esi
        pop ebp
        ret
    }
}

int main(int argc, char **argv)
{
    BYTE *task = (BYTE *)0x11B6020 + 0x430 * 9, hen[0x40] = { 0 }, comp[0x40] = { 0 }, ret;
    static float hp[2] = { 80, 100 };
    int on, i;
    if (argc < 2 || !Setup(argv[1])) return printf("the exe could not be laid out at 00400000\n"), 1;
    memcpy(g_stock, (void *)0x55C794, 5);
    CK(!memcmp(g_stock, "\xE8\xA7\xBC\xEB\xFF", 5) && McCallTo(g_stock, 0x55C794) == MC_BUILD_STOCK && !memcmp((void *)0x55C799, "\x83\xC4\x08", 3));
    ret = 0xC3, memcpy((void *)0x55C79C, &ret, 1);
    Jmp(0x418440, Build);
    // the player's model at the player's own place, his weapon, a third being
    Mk(&g_body, 0), Mk(&g_wep, 1), Mk(&g_other, 2);
    MC_BODY = g_body.b, MC_WEAP = g_wep.b;
    MC_I(0xFD5A90) = 3, MC_I(0xFD5C20) = 0, MC_I(0xFCE5B0) = 0;

    for (on = 0; on < 2; ++on) {
        Pe(1, on);
        CK(SizeApply(150) == 2 && !g_pokes && SizeWhy() && !strcmp(SizeWhy(), kMcNow));             // her start is not through: later (a kept value waits as well)
        CK(*(BYTE *)0x55C794 == 0xE8 && McCallTo((BYTE *)0x55C794, 0x55C794) == (DWORD)(ULONG_PTR)(g_dll + 0x40));  // (and nothing of hers changed)
        g_r3Decided = 1;
        CK(SizeWhy() == NULL && SizeApply(100) == 1 && !g_pokes);                                  // 100 %: nothing is written
        CK(SizeApply(150) == 1 && g_pokes == 1 && !g_natCalls && strstr(g_last, "Playable Eileen's"));
        for (i = 0; i < 3; ++i) {                                                                 // every draw: hers first, sized once, never on top of the last
            Draw(&g_body);
            CK(g_hersAt > g_builtAt && SX(0, 1) == 1.5f && Y(0, 1) == -150.0f && Y(0, 4) == -600.0f);
            CK(g_m[0][16 * 4 + 12] == (on ? 110.5f : 100.0f));                                   // her hair moved with the body
        }
        Draw(&g_wep);
        CK(SX(1, 1) == 1.5f && Y(1, 2) == -300.0f);
        Draw(&g_other);
        CK(SX(2, 1) == 1.0f && Y(2, 2) == -200.0f);                                               // nobody else (a cut-scene body, a monster)
        MC_I(0xFD5A90) = 1, Draw(&g_body);
        CK(SX(0, 1) == 1.0f && SizeWhy() && !strcmp(SizeWhy(), "Not in Room 302"));               // Room 302: hers as it was
        MC_I(0xFD5A90) = 3, MC_I(0xFD5C20) = 1, Draw(&g_body);
        CK(SX(0, 1) == 1.0f);                                                                     // a cut-scene
        MC_I(0xFD5C20) = 0;
        CK(SizeApply(50) == 1 && g_pokes == 1);                                                   // one place, once
        Draw(&g_body);
        CK(SX(0, 1) == 0.5f && Y(0, 1) == -50.0f);
        Jmp((DWORD)(ULONG_PTR)(g_dll + 0x40), on ? HersOff : HersOn);                              // she is switched while it is in
        Draw(&g_body);
        CK(SX(0, 1) == 0.5f && g_hersAt > g_builtAt);
        CK(SizeApply(100) == 1);
        Draw(&g_body), Draw(&g_wep);
        CK(SX(0, 1) == 1.0f && Y(0, 1) == -100.0f && SX(1, 1) == 1.0f);
    }
    // her own weapon in the player's hand: the object of companion Eileen's weapon, its owner the player's model holder
    Pe(1, 1), g_r3Decided = 1;
    memset(task, 0, 0x430);
    *(DWORD *)(task + 0x404) = 0x4456C0, *(DWORD *)(task + 0x428) = 0x443AC0, *(BYTE **)(task + 0x408) = task + 0x10;
    *(BYTE **)(hen + 0x18) = g_body.b, *(BYTE **)(comp + 0x18) = g_other.b;
    Mk((Obj *)(task + 0x10), 3);
    *(BYTE **)(task + 0x10 + 0xF0) = hen;
    MC_I(0xFCE5B0) = (int)task;
    SizeApply(200), Draw((Obj *)(task + 0x10));
    CK(SX(3, 1) == 2.0f && Y(3, 2) == -400.0f);
    MC_I(0xFCE5B0) = 0, g_shfDrawT = task, Draw((Obj *)(task + 0x10));
    CK(SX(3, 1) == 2.0f);                                                                         // the old one is drawn while the new one is made
    g_shfDrawT = NULL, MC_I(0xFCE5B0) = (int)task, *(BYTE **)(task + 0x10 + 0xF0) = comp, Draw((Obj *)(task + 0x10));
    CK(SX(3, 1) == 1.0f);                                                                         // companion Eileen's weapon: not the player's
    // her patches are not in (an old exe check failed): the game's own call is chained
    Pe(1, 1), memcpy((void *)0x55C794, g_stock, 5), g_r3Decided = 1;
    CK(SizeApply(150) == 1 && strstr(g_last, "the game's"));
    Draw(&g_body);
    CK(SX(0, 1) == 1.5f);
    // a stranger's call, or no call: refused, nothing written, the row says so
    Pe(1, 1), *(DWORD *)0x55C795 = 0x1000, g_r3Decided = 1;
    CK(SizeApply(150) == 0 && !g_pokes && g_mcSize == 1.0f && g_anom[0] && !strcmp(SizeWhy(), kMcOther) && SizeApply(150) == 0);
    Pe(1, 1), *(BYTE *)0x55C794 = 0xE9, g_r3Decided = 1;
    CK(SizeApply(150) == 0 && !g_pokes);
    Pe(1, 1), g_r3Decided = 1, g_pokeFail = 1;
    CK(SizeApply(150) == 0 && !g_mcSizeNext);
    g_pokeFail = 0;
    // no Playable Eileen: this place is hbody.inc's, as before
    Pe(0, 0), g_r3Decided = 1;
    CK(SizeApply(150) == 0 && g_natCalls == 1 && !g_pokes);
    g_hyNative = 1;
    CK(SizeApply(150) == 1 && !g_pokes && g_mcSize == 1.5f && SizeWhy() == NULL);
    g_hyNative = 0, g_hyHost = HY_HOST_WAIT;
    CK(SizeApply(150) == 2 && !strcmp(SizeWhy(), kMcNow));
    g_hyHost = HY_HOST_NATIVE, g_hyNativeTried = 1;
    CK(!strcmp(SizeWhy(), kMcOther));

    // ---- the hits
    g_ohkBack = (DWORD)(ULONG_PTR)Back;
    CK(!memcmp((void *)0x44F605, "\x8B\x4C\x24\x1C\x57\x89\x7E\x44\x89\x4E\x2C", 11));             // the site and where it goes on
    MC_I(0xFCE5B0) = 0;
    Hit(task, (void *)0x10A4FE0, 0x1234, hp);                                                    // the player's own attack: as before
    CK(g_hits == 1 && g_hitTask == task && g_hitHp == hp && g_hitDmg == 0x1234 && g_hitAtk == (void *)0x10A4FE0 && g_seenEcx == 0x7777 && g_seenEdi == 0x10A4FE0 && g_recs[0x11] == 0x10A4FE0);
    Hit(task, (void *)0xFCE5C0, 0x1234, hp);                                                     // that object without a weapon: not the player's
    CK(g_hits == 1 && g_seenEcx == 0x1234 && g_seenEdi == 0xFCE5C0 && g_recs[0x11] == 0xFCE5C0);
    MC_I(0xFCE5B0) = (int)task;                                                                  // companion Eileen shoots: the game's numbers
    Hit(task, (void *)0xFCE5C0, 0x1234, hp);
    CK(g_hits == 1 && g_seenEcx == 0x1234);
    *(DWORD *)(hen + 0x18) = 0x10A0F20 + 0xC0, *(BYTE **)(task + 0x10 + 0xF0) = hen;             // Playable Eileen's submachine gun
    Hit(task, (void *)0xFCE5C0, 0x1234, hp);
    CK(g_hits == 2 && g_hitAtk == (void *)0xFCE5C0 && g_hitTask == task && g_hitHp == hp && g_hitDmg == 0x1234 && g_seenEcx == 0x7777 && g_seenEdi == 0xFCE5C0);
    Hit(task, (void *)0x10A5000, 0x55, hp);                                                      // a monster's
    CK(g_hits == 2 && g_seenEcx == 0x55);
    printf("pecheats_test: %d checks, %d failed\n", g_n, g_bad);
    return g_bad != 0;
}
