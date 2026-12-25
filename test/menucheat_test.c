// menucheat_test.c: v3.87 M4: the rules, the stubs and the patch table behind the floating menu's new rows.
#include <windows.h>
#include "../src/menucheat_sim.h"
static volatile float g_mcAtk = 1.0f, g_mcEhp = 1.0f;
static DWORD g_mcAtkBack, g_mcFogBack;
#include "../src/menucheat_sites.h"
typedef struct { unsigned char id; const char *group; unsigned char ask; const char *name; } It;
typedef struct { unsigned char stage, room, door, fixed; float pos[3], yaw; const char *name; } Rm;
static const It kIt[] = {
#include "../src/items_table.inc"
};
static const Rm kRm[] = {
#include "../src/rooms_table.inc"
};
#define N(a) ((int)(sizeof a / sizeof a[0]))
static int g_n, g_bad;
#define CK(c) (++g_n, (c) ? 0 : (++g_bad, printf("FAIL line %d: %s\n", __LINE__, #c)))
static float Nan(void) { unsigned u = 0x7FC00000; float f; memcpy(&f, &u, 4); return f; }
static float Inf(void) { unsigned u = 0x7F800000; float f; memcpy(&f, &u, 4); return f; }

// ---- the exe image, sections at their addresses
static unsigned char *g_img;
static DWORD g_size;
static int g_writes, g_failAt;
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
static int Rd(unsigned long va, unsigned char *o, int n)
{
    if (va < 0x400000 || va - 0x400000 + n > g_size) return 0;
    memcpy(o, g_img + va - 0x400000, n);
    return 1;
}
static int Wr(unsigned long va, const unsigned char *b, int n)
{
    if (++g_writes == g_failAt) return 0;
    memcpy(g_img + va - 0x400000, b, n);
    return 1;
}

// ---- the stubs, run as the game runs them
static float g_out, g_st0, g_ebp8;
static DWORD g_ecx, g_edx, g_eax;
static unsigned char g_pl[0x400];
static __declspec(naked) void AtkBackHere(void)  // where 0x52E9C8 is in the game: st0 = [esi+3D0h], st1 = the speed
{
    __asm {
        fstp dword ptr [g_out]
        fstp dword ptr [g_st0]
        mov eax, [ebp + 8]
        mov g_ebp8, eax
        pop esi
        pop ebp
        ret
    }
}
static __declspec(naked) void RunAtk(float v)
{
    __asm {
        push ebp
        mov ebp, esp
        push esi
        mov esi, offset g_pl
        fld dword ptr [ebp + 8]
        jmp McAtkStart2
    McAtkStart2:
        sub ebp, 0
        jmp McAtkStart
    }
}
static __declspec(naked) void Ehp(void *task, float hp, float c)  // EnemyHpInit's shape
{
    __asm {
        mov eax, [esp + 4]
        push eax
        mov eax, 12345678h
        call McEhpStub
        mov g_ecx, ecx
        mov g_edx, edx
        mov g_eax, eax
        add esp, 4
        ret
    }
}
static DWORD g_fog[2];
static __declspec(naked) void FogBackHere(void)
{
    __asm {
        mov g_fog, eax
        mov g_fog + 4, ecx
        ret
    }
}
static void SetPl(int act, int hit, int weapon, float next)
{
    memcpy(g_pl + 0x214, &act, 4), memcpy(g_pl + 0x220, &hit, 4), memcpy(g_pl + 0x244, &weapon, 4), memcpy(g_pl + 0x3D0, &next, 4);
}

static int g_stF[32], g_stN;  // v3.87 CR2: the story flags that are set
static void StSet(int n) { g_stF[g_stN++] = n; }
static int StFlag(int n) { int i; for (i = 0; i < g_stN; ++i) if (g_stF[i] == n) return 1; return 0; }
int main(int argc, char **argv)
{
    int i, j, k;
    // numbers
    CK(McSnap(Nan(), 0, 300, 100) == 100 && McSnap(Inf(), 0, 300, 100) == 100 && McSnap(-5, 0, 300, 100) == 0 && McSnap(1e9f, 0, 300, 100) == 300);
    CK(McSnap(99.6f, 0, 300, 100) == 100 && McSnap(0, 0, 300, 100) == 0);
    CK(McPct(100) == 1.0f && McPct(0) == 0.0f && McPct(300) == 3.0f);
    CK(McStepScale(166666, 1.0f) == 166666 && McStepScale(166666, 0.5f) == 333332 && McStepScale(166666, 2.0f) == 83333);
    CK(McStepScale(166666, 0.0f) == 166666 && McStepScale(166666, Nan()) == 166666 && McStepScale(166666, -1.0f) == 166666 && McStepScale(166666, Inf()) == 166666);
    CK(McStepScale(1, 2.0f) == 1 && McStepScale(0xC0000000ul, 0.25f) == 0xC0000000ul);
    CK(McSpeedPlay(6, 0, 0, 0, 0) && !McSpeedPlay(5, 0, 0, 0, 0) && !McSpeedPlay(6, 1, 0, 0, 0) && !McSpeedPlay(6, 2, 0, 0, 0) && !McSpeedPlay(6, 0, 2, 2, 0) && !McSpeedPlay(6, 0, 0, 0, 1));
    { float r = McRapid(100); CK(!memcmp(&r, "\x2D\xB2\xDD\x3E", 4)); }
    CK(McRapid(200) == 0.433f / 2 && McRapid(900) > 0.0449f && McRapid(5000) == 0.045f && McRapid(Nan()) == 0.433f && McRapid(0) == 0.433f);
    CK(McDealt(10, 1.0f, 5) == 10 && McDealt(10, 10.0f, 5) == 100 && McDealt(10, 0.1f, 2) == 1.0f && McDealt(10, 2, 1) == 10 && McDealt(10, 2, 0x12) == 10 && McDealt(10, 2, -1) == 10);
    CK(McDealt(10, 0, 5) == 10 && McDealt(10, Nan(), 5) == 10 && McDealt(10, Inf(), 5) == 10 && McDealt(3e38f, 10, 5) == 3e38f);
    CK(McStealBase(10, 100, 100) == 10 && McStealBase(10, 100, 4001) == 4001 && McStealBase(10, 10, 10) == 10);
    {   // size: about the feet, w stays, the translation of a bone at the feet does not move
        float m[32], f[3] = { 100, 50, -20 };
        for (i = 0; i < 32; ++i) m[i] = (float)(i % 16 % 5 == 0);
        m[12] = 100, m[13] = 50, m[14] = -20, m[28] = 110, m[29] = -50, m[30] = -20;
        McScaleMats(m, 2, 2.0f, f);
        CK(m[0] == 2 && m[5] == 2 && m[10] == 2 && m[15] == 1 && m[3] == 0 && m[12] == 100 && m[13] == 50 && m[14] == -20);
        CK(m[28] == 120 && m[29] == -150 && m[30] == -20 && m[31] == 1);
    }
    // guards
    CK(McHenryFree(0, 0, 0, 0, 0) && McHenryFree(2, 0, 0, 0, 0) && !McHenryFree(3, 0, 0, 0, 0) && !McHenryFree(-1, 0, 0, 0, 0) && !McHenryFree(0, 1, 0, 0, 0) &&
       !McHenryFree(0, 0, 1, 0, 0) && !McHenryFree(0, 0, 0, 1, 0) && !McHenryFree(0, 0, 0, 0, 1));
    CK(!McEileenBlocks(0, 6, 0) && McEileenBlocks(1, 6, 1) && McEileenBlocks(2, 3, 0) && !McEileenBlocks(1, 3, 1) && !McEileenBlocks(1, 7, 0) && !McEileenBlocks(1, 1, 0) && !McEileenBlocks(1, 11, 1));
    CK(McNeverRoom(1, 6) && McNeverRoom(1, 7) && McNeverRoom(2, 6) && McNeverRoom(6, 21) && McNeverRoom(8, 22) && McNeverRoom(10, 1) && McNeverRoom(9, 2) && McNeverRoom(0, 1) && McNeverRoom(12, 1) && !McNeverRoom(9, 1));
    for (i = -2; i < 24; ++i) {
        const int no = i < 1 || i > 18 || i == 1 || i == 4 || (i >= 13 && i <= 16) || i == 18;
        CK(McBlindKind(i, 0, 0, 1) == !no && !McBlindKind(i, 0x10, 0, 1) && !McBlindKind(i, 0x12, 0, 1));
    }
    CK(!McBlindKind(5, 0, 8, 1) && !McBlindKind(5, 0, 0x18, 1) && McBlindKind(5, 0, 7, 1) && !McBlindKind(5, 0, 0, 0) && McBlindKind(6, 0, 0, 0));
    CK(McStackRoom(1, 0, 0, 0, 1, 99) && !McStackRoom(0, 1, 1, 0, 10, 99) && McStackRoom(0, 1, 1, 89, 10, 99) && !McStackRoom(0, 1, 1, 90, 10, 99) && !McStackRoom(0, 0, 1, 5, 1, 99) && !McStackRoom(0, 1, 0, 5, 1, 99));
    {   // the queue
        McQueue q;
        memset(&q, 0, sizeof q);
        CK(McqStep(&q, 0, 1, 2, 3, 0) == MCQ_IDLE);
        CK(McqPut(&q, 3, 7, 3, 2, 3, 1000) && !McqPut(&q, 4, 0, 1, 2, 3, 1000) && q.arg == 7);
        CK(McqStep(&q, 1, 1, 2, 3, 90000) == MCQ_WAIT);                                         // open: waits, the 5 s do not run
        CK(McqStep(&q, 0, 0, 2, 3, 94999) == MCQ_WAIT && McqStep(&q, 0, 0, 2, 3, 95000) == MCQ_LATE);
        CK(McqStep(&q, 0, 1, 2, 4, 90001) == MCQ_MOVED && McqStep(&q, 0, 1, 3, 3, 90001) == MCQ_MOVED);
        for (k = 0; q.act && k < 9; ++k) { CK(McqStep(&q, 0, 1, 2, 3, 91000 + k) == MCQ_RUN); McqDone(&q, 1, 91000 + k); }
        CK(k == 3 && !q.act);                                                                    // three pieces, one a tick
        CK(McqPut(&q, 3, 7, 1000, 2, 3, 0) && q.left == 99);
        McqDone(&q, 0, 0);
        CK(!q.act);                                                                              // refused: the rest is dropped
        CK(McqPut(&q, 3, 7, -4, 2, 3, 0xFFFFFF00ul) && q.left == 1 && McqStep(&q, 0, 0, 2, 3, 0x100) == MCQ_WAIT);  // the clock wraps
    }
    {   // places
        static const char *const bad[] = { "", "x", "2", "2,3,1,2,3", "2,3,1,2,3,0,9", "2,3,1,2,3,0x", "2,3,1,,3,0", "2,3,nan,2,3,0", "2,3,inf,2,3,0", "2,3,1e30,2,3,0", "2.5,3,1,2,3,0",
            "10,1,1,2,3,0", "1,6,1,2,3,0", "-1,1,1,2,3,0", "2,0,1,2,3,0", "2,999,1,2,3,0", "2,3,1,2,3,1000", "99999999999,3,1,2,3,0", "2;3;1;2;3;0" };
        McPlace p, r;
        char b[128];
        memset(&p, 0x55, sizeof p);
        r = p;
        for (i = 0; i < N(bad); ++i) CK(!McPlaceParse(bad[i], &p) && !memcmp(&p, &r, sizeof p));  // refused and nothing written
        CK(!McPlaceParse(NULL, &p));
        CK(McPlaceParse(" 2, 3 ,-1.5,2,3.25 , 1.57 ", &p) && p.stage == 2 && p.room == 3 && p.x == -1.5f && p.z == 3.25f);
        McPlaceText(&p, b, sizeof b);
        CK(McPlaceParse(b, &r) && r.x == p.x && r.z == p.z && fabsf(r.yaw - p.yaw) < 1e-4f);
        McPlaceText(&p, b, 8);
        CK(strlen(b) == 7);
    }
    // the two lists
    CK(N(kIt) == 92 && N(kRm) == 212);
    for (i = 0; i < N(kIt); ++i) {
        static const unsigned char never[] = { 0, 6, 7, 0x16, 0x18, 0x1A, 0x1C, 0x1E, 0x20, 0x22, 0x24, 0x26, 0x28, 0x2A, 0x2C, 0x41, 0x44, 0x45, 0x46, 0x50, 0x58, 0x59, 0x6A, 0x71, 0x72, 0x73, 0x74, 0x75, 0x7D };
        for (j = 0; j < N(never); ++j) CK(kIt[i].id != never[j]);
        CK(kIt[i].id < 0x88);
        for (j = 0; j < i; ++j) CK(kIt[i].id != kIt[j].id);
    }
    for (i = 0; i < N(kRm); ++i) {
        CK(!McNeverRoom(kRm[i].stage, kRm[i].room) && (kRm[i].door != 0 || kRm[i].fixed));  // (door 0 places nobody; the fixed ones use no door)
        for (j = 0; j < i; ++j) CK(kRm[i].stage != kRm[j].stage || kRm[i].room != kRm[j].room);
    }
    {   // v3.87 CR2: the story behind a room, the question's words, the order of McAct
        static char s[80000];
        const char *a, *e, *p, *q;
        FILE *f = fopen("..\\src\\menucheat.inc", "rb");
        size_t n = f ? fread(s, 1, sizeof s - 1, f) : 0;
        if (f) fclose(f);
        s[n] = 0;
        #define ST(st, rm, h) McStory(st, rm, h, StFlag)
        g_stN = 0;  // a new game: nothing seen
        CK(ST(1, 1, 0) == MCS_EARLY);
        StSet(0x5DD);
        CK(ST(1, 1, 0) == MCS_READY && ST(1, 5, 0) == MCS_EARLY && ST(2, 1, 0) == MCS_EARLY && ST(6, 1, 0) == MCS_EARLY && ST(7, 1, 0) == MCS_EARLY && ST(11, 1, 0) == MCS_EARLY && ST(9, 1, 0) == MCS_READY);
        CK(ST(3, 21, 0) == MCS_LAST && ST(4, 39, 0) == MCS_LAST && ST(5, 15, 0) == MCS_LAST && ST(6, 20, 0) == MCS_LAST && ST(2, 24, 0) == MCS_EARLY);
        StSet(0x12D); StSet(0x152);  // in the Subway World, its placard found
        CK(ST(2, 1, 0) == MCS_READY && ST(2, 24, 0) == MCS_LAST && ST(2, 19, 0) == MCS_EARLY && ST(2, 25, 0) == MCS_EARLY && ST(3, 1, 0) == MCS_EARLY && ST(2, 1, 1) == MCS_EARLY);
        StSet(0x13B); CK(ST(2, 24, 0) == MCS_READY);
        StSet(0x44D); StSet(0x46A); CK(ST(6, 1, 0) == MCS_READY && ST(6, 1, 1) == MCS_EARLY && ST(6, 20, 1) == MCS_EARLY);  // the first five are over
        StSet(0x515); StSet(0x13C); CK(ST(7, 1, 1) == MCS_READY && ST(7, 1, 0) == MCS_EARLY && ST(2, 19, 1) == MCS_READY && ST(2, 24, 1) == MCS_READY && ST(3, 1, 1) == MCS_EARLY && ST(8, 1, 1) == MCS_EARLY);
        CK(ST(11, 1, 1) == MCS_READY && ST(11, 7, 1) == MCS_EARLY && ST(3, 21, 1) == MCS_LAST && ST(4, 39, 1) == MCS_EARLY);
        StSet(0x742); StSet(0x62A); StSet(0x20A); StSet(0x20B); CK(ST(11, 7, 1) == MCS_READY && ST(1, 5, 1) == MCS_READY && ST(3, 21, 1) == MCS_READY);
        for (i = 0; i < N(kRm); ++i) for (j = 0; j < 2; ++j) CK((unsigned)ST(kRm[i].stage, kRm[i].room, j) <= 2);
        for (i = 0; i < MCK_N; ++i) {
            CK(strlen(McAskWords(i, 0)) <= 60 && strlen(McAskWords(i, 1)) <= 60 && !strstr(McAskWords(i, 0), "copied"));
            CK(i == MCK_END || (strstr(McAskWords(i, 1), "copied") && strstr(McAskWords(i, 0), "no save")));
        }
        CK(!McAskWords(-1, 1) && !McAskWords(MCK_N, 1));
        CK(McHpFit(100, 50) == 50 && McHpFit(30, 50) == 30 && McHpFit(150, 150) == 150);
        a = strstr(s, "static int McAct(int act, int arg, int amount)\n"), e = a ? strstr(a, "\n}") : NULL;
        p = a ? strstr(a, "McSaveCopyOnce()") : NULL, q = a ? strstr(a, "McqPut(&g_mcQ") : NULL;
        CK(e && p && q && p < q && q < e);  // the copy before the journey is queued
        CK(strstr(s, "MC_F(0x10A0F28) = McHpFit(MC_F(0x10A0F28)"));
    }
    // the stubs
    g_mcAtkBack = (DWORD)(ULONG_PTR)AtkBackHere;
    g_mcAtk = 2.0f;
    for (i = 0; i < 9; ++i) {
        SetPl(i, 0, 0x12, 7.5f), RunAtk(3.0f);
        CK(g_out == 7.5f && g_st0 == (i >= 3 && i <= 6 ? 6.0f : 3.0f) && g_ebp8 == g_st0);
    }
    SetPl(4, 1, 0x12, 7.5f), RunAtk(3.0f), CK(g_st0 == 3.0f);
    SetPl(4, 0, 0x10, 7.5f), RunAtk(3.0f), CK(g_st0 == 3.0f);
    SetPl(4, 0, 0x11, 7.5f), RunAtk(3.0f), CK(g_st0 == 3.0f);
    g_mcEhp = 2.5f;
    Ehp(NULL, 40.0f, 9.0f);
    { float a, b; memcpy(&a, &g_ecx, 4), memcpy(&b, &g_edx, 4); CK(a == 100.0f && b == 100.0f && g_eax == 0x12345678); }
    g_mcFogBack = (DWORD)(ULONG_PTR)FogBackHere;
    ((void(__cdecl *)(DWORD, DWORD, DWORD, DWORD))McFogOrig)(11, 22, 33, 44);
    CK(g_fog[0] == 11 && g_fog[1] == 33);
    CK((_statusfp() & 0) == 0);
    // the patch table on the clean exe: on, off, on
    if (argc < 2 || !LoadExe(argv[1])) {
        printf("FAIL: the clean exe could not be read\n");
        return 1;
    }
    {
        unsigned char *clean = malloc(g_size), *once = malloc(g_size);
        int fill = 0, used = 0;
        for (i = 0; i < MCP_ALL; ++i) {
            for (j = 0, k = 0; j < g_mcP[i].len; ++j) k |= g_mcP[i].on[j];
            if (!k) {
                if (g_mcP[i].va >= 0x5B7000) memset(g_mcP[i].on, 0x63, 4);
                else McPatchCall(&g_mcP[i], (unsigned char)(g_mcP[i].stock[0] == 0xE8 ? 0xE8 : 0xE9), 0x10001000), ++fill;
            }
            for (j = 0; j < i; ++j) CK(g_mcP[i].va + g_mcP[i].len <= g_mcP[j].va || g_mcP[j].va + g_mcP[j].len <= g_mcP[i].va);  // no overlap
        }
        CK(fill == 7);
        { unsigned char w[5] = { 0xE8, 0, 0, 0, 0 }; const DWORD rel = 0x10001000 - (0x4EF890 + 5); memcpy(w + 1, &rel, 4); CK(!memcmp(g_mcP[8].on, w, 5)); }
        memcpy(clean, g_img, g_size);
        for (i = 0; i < MP_N; ++i) {
            const McPatch *p = &g_mcP[kMcSet[i][0]];
            const int n = kMcSet[i][1];
            used += n;
            CK(McPatchState(p, n, Rd) == MCP_STOCK);
            CK(McPatchSwitch(p, n, 0, Rd, Wr) && !memcmp(clean, g_img, g_size));           // off when off: nothing
            CK(McPatchSwitch(p, n, 1, Rd, Wr) && McPatchState(p, n, Rd) == MCP_OURS && memcmp(clean, g_img, g_size));
            memcpy(once, g_img, g_size);
            CK(McPatchSwitch(p, n, 0, Rd, Wr) && !memcmp(clean, g_img, g_size));           // off: the stock bytes, every one
            CK(McPatchSwitch(p, n, 1, Rd, Wr) && !memcmp(once, g_img, g_size));            // on again: the same bytes
            CK(McPatchSwitch(p, n, 0, Rd, Wr) && !memcmp(clean, g_img, g_size));
            for (k = 1; k <= n; ++k) {                                                     // the k-th write fails: all as before
                g_writes = 0, g_failAt = k;
                CK(!McPatchSwitch(p, n, 1, Rd, Wr));
                g_failAt = 0;
                CK(!memcmp(clean, g_img, g_size));
            }
            for (k = 0; k < n; ++k) {                                                      // another mod's byte in any one of them
                unsigned char *at = g_img + p[k].va - 0x400000 + p[k].len - 1;
                const unsigned char was = *at;
                *at ^= 0x5A;
                memcpy(once, g_img, g_size);
                CK(McPatchState(p, n, Rd) == MCP_FOREIGN && !McPatchSwitch(p, n, 1, Rd, Wr) && !McPatchSwitch(p, n, 0, Rd, Wr) && !memcmp(once, g_img, g_size));
                *at = was;
            }
            if (n > 1) {                                                                   // half in: not ours to touch
                Wr(p[0].va, p[0].on, p[0].len);
                CK(McPatchState(p, n, Rd) == MCP_FOREIGN);
                Wr(p[0].va, p[0].stock, p[0].len);
            }
        }
        CK(used == MCP_ALL && !memcmp(clean, g_img, g_size));
        for (i = 0; i < 19; ++i) {  // the enemy type table: Ignore Henry asks it for the update function
            DWORD fn = 0;
            Rd(0x615348 + 16 * i, (unsigned char *)&fn, 4);
            if (i) CK(fn >= 0x470000 && fn < 0x4D0000);
        }
    }
    printf("menucheat_test: %d checks, %d failed\n", g_n, g_bad);
    return g_bad != 0;
}
