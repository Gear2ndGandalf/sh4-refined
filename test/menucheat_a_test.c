// menucheat_a_test.c: v3.91 CHA: the rules, the stubs and the patch table of Hold to Fire, Hit Each Other, Enemy Size, Defeat All, Game Cam Distance.
#include <windows.h>
#include "../src/menucheat_sim.h"
static volatile float g_mcaCam = 1.0f;
static DWORD g_mcaFireBack, g_ready;
static int g_calls, g_in[6];
static void __cdecl McaFire(void);
#define MCA_READY_HELD g_ready
#include "../src/menucheat_a_sim.h"
#include "../src/echo_sim.h"
static int g_n, g_bad;
#define CK(c) (++g_n, (c) ? 0 : (++g_bad, printf("FAIL line %d: %s\n", __LINE__, #c)))
static void __cdecl McaFire(void) { ++g_calls; }

// ---- the exe image, sections at their addresses
static unsigned char *g_img;
static DWORD g_size;
static int LoadExe(const char *path)
{
    FILE *f = fopen(path, "rb");
    long n;
    unsigned char *r;
    IMAGE_NT_HEADERS32 *h;
    IMAGE_SECTION_HEADER *s;
    int i;
    if (!f) return 0;
    fseek(f, 0, SEEK_END), n = ftell(f), fseek(f, 0, SEEK_SET);
    r = malloc(n);
    if (fread(r, 1, n, f) != (size_t)n) return 0;
    fclose(f);
    h = (IMAGE_NT_HEADERS32 *)(r + ((IMAGE_DOS_HEADER *)r)->e_lfanew);
    g_size = h->OptionalHeader.SizeOfImage;
    g_img = calloc(g_size, 1);
    s = IMAGE_FIRST_SECTION(h);
    for (i = 0; i < h->FileHeader.NumberOfSections; ++i)
        memcpy(g_img + s[i].VirtualAddress, r + s[i].PointerToRawData, min(s[i].SizeOfRawData, g_size - s[i].VirtualAddress));
    free(r);
    return 1;
}
static const unsigned char *At(DWORD va) { return g_img + va - 0x400000; }
static DWORD Dw(DWORD va) { return *(const DWORD *)At(va); }
static int g_writes, g_failAt;
static int Rd(unsigned long va, unsigned char *o, int n) { memcpy(o, At(va), n); return 1; }
static int Wr(unsigned long va, const unsigned char *b, int n)
{
    if (++g_writes == g_failAt) return 0;
    memcpy(g_img + va - 0x400000, b, n);
    return 1;
}
static int Is(DWORD va, const char *hex)
{
    char *end;
    for (; *hex; hex = end, ++va)
        if (*At(va) != strtoul(hex, &end, 16)) return 0;
    return 1;
}
static int JumpInto(DWORD from, DWORD to, DWORD a, DWORD b)  // any byte of from..to that reads as a jump to a < target < b (more than the real ones: safe side)
{
    DWORD p, t;
    for (p = from; p < to; ++p) {
        const unsigned char *c = At(p);
        if (c[0] == 0xEB || (c[0] >= 0x70 && c[0] <= 0x7F)) t = p + 2 + (signed char)c[1];
        else if (c[0] == 0xE9 || c[0] == 0xE8) t = p + 5 + *(const int *)(c + 1);
        else if (c[0] == 0x0F && (c[1] & 0xF0) == 0x80) t = p + 6 + *(const int *)(c + 2);
        else continue;
        if (t > a && t < b) { printf("jump at %lX into %lX\n", p, t); return 1; }
    }
    return 0;
}

// ---- the stubs, run as the game runs them
static DWORD g_r[4];
static __declspec(naked) void FireBackHere(void) { __asm { ret } }
static __declspec(naked) void RunFire(void)
{
    __asm {
        push ebx
        push esi
        push edi
        push ebp
        mov ebx, 11h
        mov esi, 22h
        mov ebp, 44h
        mov edi, 1
        call McaFireStub
        mov g_r[0], ebx
        mov g_r[4], esi
        mov g_r[8], edi
        mov g_r[12], ebp
        pop ebp
        pop edi
        pop esi
        pop ebx
        ret
    }
}
static float g_st;
static DWORD g_eax, g_ecx;
static unsigned g_top;
static unsigned char g_rec[0x100];
static void RunCam(void)
{
    unsigned short sw0, sw1;
    __asm {
        fnstsw sw0
        lea eax, g_rec
        mov ecx, 1234h
        call McaCamStub
        fnstsw sw1
        mov g_eax, eax
        mov g_ecx, ecx
        fstp dword ptr [g_st]
    }
    g_top = (((sw0 >> 11) & 7) - ((sw1 >> 11) & 7)) & 7;
}

static void TestExe(void)
{
    static unsigned char was[0x200];
    int s, i, k;
    for (i = 0; i < MCAP_ALL; ++i) CK(!memcmp(At(g_mcaP[i].va), g_mcaP[i].stock, g_mcaP[i].len));
    CK(kMcaSet[0][0] + kMcaSet[0][1] == kMcaSet[1][0] && kMcaSet[1][0] + kMcaSet[1][1] == kMcaSet[2][0] && kMcaSet[2][0] + kMcaSet[2][1] == MCAP_ALL);
    // Hold to Fire: what stands around the hook: the held / earlier / attack words, edi = 1, eax overwritten and a call right after
    CK(Is(0x52FA4A, "BF 01 00 00 00") && Is(0x52FA84, "BF 01 00 00 00 89 3D 54 1A 0A 01") && Is(0x52FA96, "89 1D 58 1A 0A 01") && Is(0x52FA6B, "89 3D 34 1A 0A 01"));
    CK(Is(0x52FB02, "EB 09") && Is(0x52FB0D, "8B 44 24 18 85 C0 75 06") && Is(0x52FB1B, "6A 00 E8"));
    CK(!JumpInto(0x52F260, 0x530600, 0x52FAFC, 0x52FB02));
    // the following cameras: the function's own test of the distance (0 or less = the eye stays)
    CK(Is(0x5029A7, "D9 54 24 14 89 44 24 0C D8 1D 64 E0 5C 00") && !JumpInto(0x502990, 0x502B90, 0x5029A1, 0x5029A7));
    // Hit Each Other: the switch of the enemies' hit receiver: 0 and 2 stay, 1 = not hit, 3 = hit; numbers from 0x2B, nothing after 0x6D
    CK(Is(0x44F5A6, "8D 43 D5 83 F8 42 77 23 0F B6 80 90 F8 44 00 FF 24 85 80 F8 44 00"));
    CK(Dw(0x44F884) == 0x44F85F && Dw(0x44F88C) == 0x44F5D1);
    for (i = 0; i <= 0x42; ++i) {
        const int id = i + 0x2B, enemy = (id >= 0x49 && id <= 0x65) || id == 0x6D;
        CK((At(0x44F890)[i] == 1) == enemy && EchoIdDropped(id, 2) == enemy);
    }
    // the game's functions we call, and the words we read
    CK(Is(0x45B980, "D9 44 24 08 8B 4C 24 04 8B 81 08 04 00 00") && Is(0x45B998, "89 50 60") && Is(0x45CC10, "8B 44 24 04 0F BF 88 14 04 00 00"));
    CK(Is(0x44DEF0, "55 8B EC 83 E4 F0 83 EC 24 8B 45 08") && Is(0x45E768, "A1 C0 EF FC 00 C3") && Is(0x45B77A, "8B 41 2C C3"));
    CK(Is(0x550D20, "56 57 8B 7C 24 0C 8B 77 04") && Is(0x44F5EE, "68 B0 E8 FC 00 E8 28 17 10 00") && Dw(0x63CFF8 + 4 * MCA_HIT_ID) == MCA_HIT_CLASS);
    CK(MCA_HIT_ID >= 2 && MCA_HIT_ID <= 0x30);  // the game counts a kill for these numbers only
    // the sets: in, out, exactly the stock bytes; a foreign byte and a failed write change nothing
    McPatchCall(&g_mcaP[0], 0xE9, 0x10001000);
    McPatchCall(&g_mcaP[4], 0xE8, 0x10002000);
    for (s = 0; s < MCAP_N; ++s) {
        const McPatch *p = &g_mcaP[kMcaSet[s][0]];
        const int n = kMcaSet[s][1];
        const DWORD base = p->va & ~0xFFu;
        memcpy(was, At(base), sizeof was);
        CK(McPatchState(p, n, Rd) == MCP_STOCK && McPatchSwitch(p, n, 1, Rd, Wr) && McPatchState(p, n, Rd) == MCP_OURS);
        CK(memcmp(was, At(base), sizeof was));
        if (s == MCAP_HITEACH)
            for (i = 0; i <= 0x42; ++i) {
                const int id = i + 0x2B, enemy = (id >= 0x49 && id <= 0x65) || id == 0x6D;
                CK(At(0x44F890)[i] == (enemy ? 3 : was[0x90 + i]));
            }
        CK(McPatchSwitch(p, n, 0, Rd, Wr) && !memcmp(was, At(base), sizeof was));
        for (k = 0; k < n; ++k) {
            unsigned char *b = g_img + p[k].va + p[k].len - 1 - 0x400000, o = *b;
            *b = 0xCC;
            memcpy(was, At(base), sizeof was);
            CK(McPatchState(p, n, Rd) == MCP_FOREIGN && !McPatchSwitch(p, n, 1, Rd, Wr) && !McPatchSwitch(p, n, 0, Rd, Wr) && !memcmp(was, At(base), sizeof was));
            *b = o;
            memcpy(was, At(base), sizeof was);
            g_writes = 0, g_failAt = k + 1;
            CK(!McPatchSwitch(p, n, 1, Rd, Wr) && !memcmp(was, At(base), sizeof was));
            g_failAt = 0;
        }
    }
}
static void TestStubs(void)
{
    float d = 750.0f;
    DWORD w = 0x43480000;
    g_mcaFireBack = (DWORD)(ULONG_PTR)FireBackHere;
    g_ready = 0, g_calls = 0;
    RunFire();
    CK(g_ready == 1 && g_calls == 1 && g_r[0] == 0x11 && g_r[1] == 0x22 && g_r[2] == 1 && g_r[3] == 0x44);
    memcpy(g_rec + 0x6C, &d, 4), memcpy(g_rec + 0x70, &w, 4);
    g_mcaCam = 1.0f;
    RunCam();
    CK(g_st == 750.0f && g_eax == w && g_ecx == 0x1234 && g_top == 1);
    g_mcaCam = 4.0f;
    RunCam();
    CK(g_st == 3000.0f && g_eax == w && g_top == 1 && !memcmp(g_rec + 0x6C, &d, 4));  // the camera's data stays
}
static void TestFire(void)
{
    McaFireS s = { 0, 0 };
    int t, shots = 0;
    // melee, Eileen's own weapons, no weapon: never touched
    for (t = 0; t < 0x40; ++t)
        if (t != 0x10 && t != 0x11) CK(McaFireStep(&s, t, 3, 1, 1, 0) == 0 && McaFireStep(&s, t, 2, 0, 1, 1) == 1);
    // held in ready and shooting: fires; raising, reload, hit: not
    CK(McaFireStep(&s, 0x10, 2, 1, 0, 0) == 1 && McaFireStep(&s, 0x10, 3, 1, 1, 0) == 1);
    CK(McaFireStep(&s, 0x10, 0x63, 1, 1, 0) == 0 && McaFireStep(&s, 0x10, 0x58, 1, 1, 0) == 0 && McaFireStep(&s, 0x11, 2, 1, 1, 0) == 1);
    CK(McaFireStep(&s, 0x11, 3, 0, 1, 1) == 0 && !s.fired);      // letting go: no shot more
    CK(McaFireStep(&s, 0x11, 2, 0, 0, 0) == 0);
    // let go while the gun was still being raised: the game's own shot stays
    CK(McaFireStep(&s, 0x10, 0x63, 1, 0, 0) == 0 && McaFireStep(&s, 0x10, 0x63, 0, 1, 1) == 1);
    // a tap = one shot
    shots += McaFireStep(&s, 0x10, 2, 1, 0, 0), shots += McaFireStep(&s, 0x10, 3, 0, 1, 1);
    CK(shots == 1);
    // empty: one click, then quiet until the button is pressed anew
    CK(McaFireStep(&s, 0x10, 2, 1, 0, 0) == 1 && McaFireStep(&s, 0x10, 0x0A, 1, 1, 0) == 0);
    for (t = 0; t < 50; ++t) CK(McaFireStep(&s, 0x10, 2, 1, 1, 0) == 0);
    CK(McaFireStep(&s, 0x10, 2, 0, 1, 1) == 0 && McaFireStep(&s, 0x10, 2, 1, 0, 0) == 1);
}
static void TestKinds(void)
{
    int t;
    for (t = 0; t < 32; ++t) {
        const int size = t == 2 || t == 3 || t == 5 || t == 6 || t == 7 || t == 8 || t == 10 || t == 11 || t == 12 || t == 17;
        CK(McaSizeKind(t, 0, 1) == size);
        CK(McaFellKind(t, 1, 0, 1) == (t == 11 || t == 12 ? MCF_LIE : t == 9 || size ? MCF_FALL : MCF_NOT));
    }
    CK(!McaSizeKind(5, 0x18, 1) && !McaSizeKind(5, 0, 0) && !McaFellKind(5, 0, 8, 1) && !McaFellKind(5, 0, 0, 0));  // the wall boss, or a kind 5 not readable
    CK(!McaFellKind(12, 0, 0, 1));                                                                            // Cynthia's ghost
    CK(!McaSizeState(0x0B) && !McaSizeState(0x10) && !McaSizeState(0x12) && McaSizeState(0x0A) && McaSizeState(1));
}
static void TestSize(void)
{
    static const float kNat[] = { 1.0f, 0.75f, 1.2f, 0.6431f };
    McaSize s;
    float to, cur, k;
    int i;
    for (i = 0; i < 4; ++i)
        for (k = 0.5f; k <= 2.0f; k += 0.01f) {
            memset(&s, 0, sizeof s);
            cur = kNat[i];
            if (McaSizeStep(&s, cur, k, &to)) cur = to;
            CK(cur == kNat[i] * k && !McaSizeStep(&s, cur, k, &to));  // once, then quiet
            if (McaSizeStep(&s, cur, 1.7f, &to)) cur = to;
            CK(cur == kNat[i] * 1.7f);                                // from its own size, never piled up
            if (McaSizeStep(&s, cur, 1.0f, &to)) cur = to;
            CK(cur == kNat[i]);                                       // exactly its own again
        }
    memset(&s, 0, sizeof s);
    CK(McaSizeStep(&s, 1.0f, 2.0f, &to) && to == 2.0f);
    CK(McaSizeStep(&s, 0.7f, 2.0f, &to) && to == 1.4f && s.natural == 0.7f);  // the game chose its size only now (kind 2), or another being in the same place
    CK(!McaSizeStep(&s, 0.0f, 2.0f, &to) && !McaSizeStep(&s, -1.0f, 2.0f, &to) && !McaSizeStep(&s, (float)HUGE_VAL, 2.0f, &to));
}
static void TestFoe(void)
{
    McaFoe f;
    unsigned long t, h = 0;
    memset(&f, 0, sizeof f), f.kind = MCF_FALL;
    CK(McaFoeStep(&f, 1, 50.0f, 1000) == MCAF_HIT && McaFoeStep(&f, 1, 50.0f, 1100) == MCAF_WAIT);
    CK(McaFoeStep(&f, 9, 0.0f, 1200) == MCAF_FELL && McaFoeStep(&f, 0x0B, 5.0f, 1200) == MCAF_FELL);
    memset(&f, 0, sizeof f), f.kind = MCF_FALL;
    for (t = 0; t < 20000; t += 16) {  // one that will not fall: six hits, then given up
        const int r = McaFoeStep(&f, 1, 50.0f, t);
        h += r == MCAF_HIT;
        if (r == MCAF_GAVEUP) break;
    }
    CK(h == MCA_TRIES && t < 3000);
    memset(&f, 0, sizeof f), f.kind = MCF_LIE;
    CK(McaFoeStep(&f, 1, 50.0f, 0) == MCAF_HIT);
    for (t = 16; t < 2900; t += 16) CK(McaFoeStep(&f, 9, 49.0f, t) == MCAF_WAIT);  // reeling: not hit again
    CK(McaFoeStep(&f, 0x0A, 49.0f, t) == MCAF_FELL);                                // lies: never hit while it lies
    CK(McaFoeStep(&f, 0x10, 49.0f, t) == MCAF_GAVEUP);
}
int main(int argc, char **argv)
{
    if (argc < 2 || !LoadExe(argv[1])) return printf("no exe\n"), 1;
    TestExe(), TestStubs(), TestFire(), TestKinds(), TestSize(), TestFoe();
    printf("menucheat_a_test: %d checks, %d failed\n", g_n, g_bad);
    return g_bad != 0;
}
