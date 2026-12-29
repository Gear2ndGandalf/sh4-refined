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
// v3.88 T: every reason a guard of src\\<file> can give between two marks has words for the player. Returns how many it found
static int Words(const char *file, const char *from, const char *to)
{
    static char s[90000];
    FILE *f = fopen(file, "rb");
    const size_t len = f ? fread(s, 1, sizeof s - 1, f) : 0;
    char *p, *e, *q, line[64];
    int n = 0;
    if (f) fclose(f);
    s[len] = 0;
    p = strstr(s, from), e = p ? strstr(p, to) : NULL;
    CK(p && e);
    if (!p || !e) return 0;
    *e = 0;
    while ((p = strstr(p, "return ")) != NULL) {
        char *const end = strchr(p, ';');
        for (; (q = strchr(p, '"')) != NULL && end && q < end; p = e + 1) {  // (each text of the statement: a ? "x" : "y")
            e = strchr(q + 1, '"');
            if (!e) return n;
            *e = 0;
            if (McWordOf(q + 1) < 0) printf("no words for '%s'\n", q + 1);
            CK(McWordOf(q + 1) >= 0);
            McWhyLine(q + 1, 0, line, sizeof line), CK(strlen(line) <= 40);
            ++n;
        }
        p = end ? end : p + 7;
    }
    return n;
}
static int FileIn(int half, int stage, int room, unsigned file)  // is a file in a list of the exe: room 0 = the stage's own list
{
    DWORD t = 0, l = 0, id = 0;
    int k;
    if (!Rd((half ? 0x62D548 : 0x62D514) + 4 * stage, (unsigned char *)&t, 4) || !t || !Rd(t + 4 * room, (unsigned char *)&l, 4) || !l) return 0;
    for (k = 0; k < 400 && Rd(l + 4 * k, (unsigned char *)&id, 4) && id != 0xFFFFFFF; ++k)
        if (id == (0xF000F000 | file)) return 1;
    return 0;
}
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
    {   // v3.102.0 PEC: Player Size with Playable Eileen: where the bone build's call goes, and what may be chained
        static const unsigned char st[5] = { 0xE8, 0xA7, 0xBC, 0xEB, 0xFF }, up[5] = { 0xE8, 0x00, 0x00, 0x00, 0x10 }, no[5] = { 0xE9, 0xA7, 0xBC, 0xEB, 0xFF };
        CK(McCallTo(st, 0x55C794) == MC_BUILD_STOCK && McCallTo(up, 0x55C794) == 0x1055C799 && McCallTo(no, 0x55C794) == 0);
        CK(McSizeNextOk(MC_BUILD_STOCK, 0, 0) && McSizeNextOk(0x10001000, 0x10000000, 0x10100000) && McSizeNextOk(0x10000000, 0x10000000, 0x10100000));
        CK(!McSizeNextOk(0x10100000, 0x10000000, 0x10100000) && !McSizeNextOk(0x0FFFFFFF, 0x10000000, 0x10100000) && !McSizeNextOk(0, 0, 0x10100000) && !McSizeNextOk(0x418441, 0, 0));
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
        McqDone(&q, 0, 0);
        // v3.88 T: the pause: the clock stands; a reason that does not pass by itself: given up at once
        CK(McqPut(&q, 3, 7, 1, 2, 3, 1000) && McqStep(&q, 0, 0, 2, 3, 4000) == MCQ_WAIT && McqStep(&q, 2, 1, 2, 3, 4016) == MCQ_WAIT && McqStep(&q, 2, 0, 2, 3, 90000) == MCQ_WAIT);
        CK(McqStep(&q, 0, 0, 2, 3, 91999) == MCQ_WAIT && McqStep(&q, 0, 0, 2, 3, 92000) == MCQ_LATE);
        CK(McqStep(&q, 0, -1, 2, 3, 90002) == MCQ_LATE && McqStep(&q, 2, -1, 2, 3, 90003) == MCQ_LATE);
    }
    {   // v3.88 T: the words
        char b[64];
        int n;
        for (i = 0; i < MCW_N; ++i) {
            McWhyLine(kMcWord[i].why, 0, b, sizeof b), CK(strlen(b) <= 40 && strlen(b) > 4);
            McWhyLine(kMcWord[i].why, 1, b, sizeof b), CK(strlen(b) <= 40 && (!strncmp(b, "Not now: ", 9) || (kMcWord[i].kind & MCW_WHOLE)));
            for (j = 0; j < i; ++j) CK(strcmp(kMcWord[i].why, kMcWord[j].why));
        }
        McWhyLine("not in plain gameplay (cutscene or overlay)", 1, b, sizeof b), CK(!strcmp(b, "Not now: a scene is running"));
        McWhyLine("the belt is busy", 0, b, sizeof b), CK(!strcmp(b, "Waiting: the item bar is moving"));
        McWhyLine("no such reason", 1, b, sizeof b), CK(!strcmp(b, "Not now: something else is going on"));
        McWhyLine("Cynthia cannot go there", 1, b, sizeof b), CK(!strcmp(b, "Cynthia cannot go there"));
        CK(McWhyEnds("Cynthia cannot go there") && McWhyEnds("another game is loading") && !McWhyEnds("You are busy now") && McWhyEnds("You are dying") && !McWhyEnds("no such reason") && !McWhyEnds(NULL));
        n = Words("..\\src\\quicksave.inc", "static const char *QsGuardHard(int load, int inPause, int closing)", "static char g_qsPassWhat");
        CK(n >= 20);
        n = Words("..\\src\\quicksave.inc", "static const char *QsGuardPassing(void)", "return NULL;");
        CK(n == 3);
        n = Words("..\\src\\menucheat.inc", "static const char *McGiveWhy(int arg)\n", "static const char *McActWhy(int act, int arg)\n");
        CK(n >= 10);
        n = Words("..\\src\\menucheat.inc", "static const char *McReady(int act, int arg)\n", "\n}");
        CK(n == 3);
    }
    {   // v3.88 T: the notice: after 0.7 s, it stands, it changes once a second at most
        McNote n;
        const char *p;
        memset(&n, 0, sizeof n);
        CK(!McNoteStep(&n, "A", 0, 5000) && !McNoteStep(&n, "A", 699, 5699));
        p = McNoteStep(&n, "A", 700, 5700), CK(p && !strcmp(p, "A"));
        CK(!McNoteStep(&n, "A", 716, 5716) && !McNoteStep(&n, "B", 732, 5732) && !McNoteStep(&n, "B", 1699, 6699));
        p = McNoteStep(&n, "B", 1700, 6700), CK(p && !strcmp(p, "B"));
        for (i = 6716, k = 0; i < 9700; i += 16) k += McNoteStep(&n, "B", i - 5000, i) != NULL;
        CK(k == 2);  // said again each second: a notice lasts two
    }
    {   // v3.88 T: did the journey arrive
        McTrip t = { 1, 3, 1, 2, 4, 1000 };
        CK(McTripStep(&t, 2, 4, 1, 1016) == MCT_WAIT && McTripStep(&t, 3, 4, 1, 1500) == MCT_WAIT && McTripStep(&t, 3, 1, 0, 2000) == MCT_HERE && !t.on && McTripStep(&t, 3, 1, 0, 2016) == MCT_NONE);
        t.on = 1; CK(McTripStep(&t, 2, 4, 0, 1016) == MCT_WAIT && McTripStep(&t, 2, 9, 0, 1500) == MCT_ELSEWHERE && !t.on);
        t.on = 1; CK(McTripStep(&t, 2, 4, 1, 20999) == MCT_WAIT && McTripStep(&t, 2, 4, 1, 21000) == MCT_LATE && !t.on);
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
        StSet(0x5DD); StSet(0x5DE); StSet(0x5E0); StSet(0x5E1);  // v3.88 T: the opening nightmare and its film: he still sleeps (this check took 5DD for his waking)
        CK(ST(1, 1, 0) == MCS_EARLY && McAsleep(1, StFlag) && !McAsleep(2, StFlag) && McWhyEnds("Not before Henry wakes up"));
        StSet(0x5E2); CK(!McAsleep(1, StFlag));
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
    {   // v3.88 T: Cynthia and Eileen: a room they may be taken to has their files in the exe's own lists (the world's or the room's)
        static const unsigned her[] = { 0x05F, 0x060 }, eileen[] = { 0x058, 0x05A, 0x05B };
        int st, rm, grey = 0;
        g_stN = 0;
        for (i = 0; i < N(kRm); ++i) {
            st = kRm[i].stage, rm = kRm[i].room;
            for (k = 0; k < 2; ++k) {
                int all = 1;
                for (j = 0; j < N(eileen); ++j) all &= FileIn(k, st, 0, eileen[j]) || FileIn(k, st, rm, eileen[j]);
                CK(McEileenBlocks(1, st, k) == (st != 1 && !all));  // (Room 302 never makes her)
            }
            if (st != 2) { CK(!McCynthiaBlocks(1, 1, rm, st, rm, 0, StFlag)); continue; }
            for (j = 0, k = 1; j < N(her); ++j) k &= FileIn(0, st, 0, her[j]) || FileIn(0, st, rm, her[j]);
            CK(McCynthiaBlocks(1, 0, 0, 2, rm, 0, StFlag) == !k && McCynthiaBlocks(0, 1, 0, 2, rm, 0, StFlag) == !k && McCynthiaBlocks(2, 0, rm, 2, rm, 0, StFlag) == !k);
            CK(!McCynthiaBlocks(0, 0, rm, 2, rm, 0, StFlag) && !McCynthiaBlocks(2, 0, rm + 1, 2, rm, 0, StFlag) && !McCynthiaBlocks(1, 1, rm, 2, rm, 1, StFlag));
            grey += !k;
        }
        CK(grey == 13);
        CK(McCynthiaBlocks(1, 0, 0, 2, 3, 0, StFlag));
        StSet(0x130), CK(!McCynthiaBlocks(1, 0, 0, 2, 3, 0, StFlag));                        // the game ends her itself
        StSet(0x14A), CK(McCynthiaBlocks(1, 0, 0, 2, 3, 0, StFlag));                         // her second time
        StSet(0x14B), CK(!McCynthiaBlocks(1, 0, 0, 2, 3, 0, StFlag));
        {   // the words of the game the guard reads: 0x4ED490 (she is made in a room), 0x44D840 (her record), 0x4ED1B0 (her task and its function)
            unsigned char b[48];
            DWORD v;
            CK(Rd(0x4ED490, b, 40) && !memcmp(b + 5, "\x8B\x0D\xC8\x5B\xFD\x00", 6) && !memcmp(b + 20, "\x0F\xB6\x40\x2A", 4));
            CK(Rd(0x44D840, b, 6) && b[0] == 0xB8 && (memcpy(&v, b + 1, 4), v + 0x2A == 0xFCE81A));
            CK(Rd(0x4ED1B0, b, 48) && !memcmp(b, "\xA1\x50\x5A\xFD\x00", 5) && !memcmp(b + 17, "\x68\x00\xD0\x4E\x00", 5));
            CK(Rd(0x514A90, b, 12) && !memcmp(b, "\x33\xC0\xA3\xA4\xEC\x08\x01\xA2\xA8\xEC\x08\x01", 12));  // the item bar shown again
        }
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
