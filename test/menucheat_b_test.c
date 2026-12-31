// menucheat_b_test.c: v3.91 CHB: the whole mod source over a block at 0x400000 that holds the clean exe's data and the sites
// the unit touches (read only from orig\sh4.exe); the save tests use real files in the folder given to the script.
#include "../src/sh4windowmod.c"

static int g_bad, g_n, g_hudCalls, g_toldWorld;
static const int kFile[9] = { -1, -1, 6, 4, 0, 5, 1, 2, 1 };  // seqN.pac by world, as 0x4114D0 loads it
static void __fastcall ToldWorld(BYTE *mgr) { g_toldWorld = *(int *)(mgr + 0x7DC510); }
#define CK(c) (++g_n, (c) ? 0 : (++g_bad, printf("FAIL line %d: %s\n", __LINE__, #c)))
#define I(a) (*(volatile int *)(a))
#define F(a) (*(volatile float *)(a))
#define B(a) ((unsigned char *)(a))
#define SZ 694288
static unsigned char *g_exeImg;  // the exe's sections laid out from 0x400000, a pristine copy
#define PRISTINE(a) (g_exeImg + (a) - 0x400000)

static int LoadExe(const char *path)
{
    FILE *f = NULL;
    unsigned char *d, *pe, *s;
    long n;
    int i, ns;
    if (fopen_s(&f, path, "rb")) return 0;
    fseek(f, 0, SEEK_END), n = ftell(f), fseek(f, 0, SEEK_SET);
    d = malloc(n), fread(d, 1, n, f), fclose(f);
    g_exeImg = calloc(1, 0x1000000);
    pe = d + *(int *)(d + 0x3C), ns = *(WORD *)(pe + 6), s = pe + 24 + *(WORD *)(pe + 20);
    for (i = 0; i < ns; ++i, s += 40) {
        const DWORD va = *(DWORD *)(s + 12), rs = *(DWORD *)(s + 16), ro = *(DWORD *)(s + 20);
        if (va + rs <= 0x1000000) memcpy(g_exeImg + va, d + ro, rs);
    }
    free(d);
    return 1;
}
static void ExeSite(DWORD a, int n) { memcpy((void *)(ULONG_PTR)a, PRISTINE(a), n); }
static void Path(char *p, const char *name) { sprintf_s(p, MAX_PATH, "%ssave\\%s", g_dir, name); }
static void MkSave(const char *name, int size, int seed)
{
    char p[MAX_PATH];
    unsigned char *b = malloc(size);
    FILE *f;
    int i;
    for (i = 0; i < size; ++i) b[i] = (unsigned char)(i * 31 + seed + (i >> 9));
    Path(p, name), fopen_s(&f, p, "wb"), fwrite(b, 1, size, f), fclose(f), free(b);
}
static int Is(const char *name, int size, int seed)  // the file holds exactly what MkSave(.., size, seed) wrote
{
    char p[MAX_PATH], *d = NULL;
    size_t n = 0, i;
    DWORD e = 0;
    Path(p, name);
    if (!ChrReadFile(p, &d, &n, &e) || n != (size_t)size) return 0;
    for (i = 0; i < n && (unsigned char)d[i] == (unsigned char)(i * 31 + seed + (i >> 9)); ++i) {}
    free(d);
    return i == n;
}
static int List(const char *pat, char names[][64], int max)
{
    char p[MAX_PATH];
    WIN32_FIND_DATAA fd;
    HANDLE h;
    int n = 0;
    Path(p, pat);
    if ((h = FindFirstFileA(p, &fd)) == INVALID_HANDLE_VALUE) return 0;
    do {
        if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) continue;
        if (names && n < max) strcpy_s(names[n], 64, fd.cFileName);
        ++n;
    } while (FindNextFileA(h, &fd));
    FindClose(h);
    return n;
}
static void Wipe(void)
{
    static char nm[64][64];
    char p[MAX_PATH];
    int i, n = List("*", nm, 64);
    for (i = 0; i < n && i < 64; ++i) Path(p, nm[i]), DeleteFileA(p);
}
static FILETIME Stamp(const char *name)
{
    char p[MAX_PATH];
    WIN32_FILE_ATTRIBUTE_DATA a = { 0 };
    Path(p, name), GetFileAttributesExA(p, GetFileExInfoStandard, &a);
    return a.ftLastWriteTime;
}
static int Locks(void) { return (I(0x13D1A50) != 0) + (I(0x13D1A38) != 0) + (I(0x13D1A68) != 0); }
static void Lock(void) { I(0x13D1A50) = I(0x13D1A38) = I(0x13D1A68) = 0; }
static void __cdecl FakeHud(void) { ++g_hudCalls; }
static float Pact(float rnd, int slot)
{
    float res;
    int s = slot * 0x420;
    __asm {
        mov esi, s
        fld rnd
        call hkPactTake
        fstp res
    }
    return res;
}
static int Ask(DWORD a) { return ((int(__cdecl *)(void))(ULONG_PTR)a)(); }

static void Saves(void)
{
    static char nm[32][64], nm2[32][64];
    char p[MAX_PATH];
    FILETIME t0, t1;
    int i, k, n;
    // no save: refused, nothing made
    Wipe();
    CK(McbActWhy(MCBQ_COPY, 0) != NULL && !McbAct(MCBQ_COPY, 0, 1) && List("*", NULL, 0) == 0);
    // one copy: equal, the original untouched (bytes and time), the name said
    MkSave("sh4.sav", SZ, 1), t0 = Stamp("sh4.sav"), Sleep(30);
    g_mhSay[0] = 0;
    CK(McbActWhy(MCBQ_COPY, 0) == NULL && McbAct(MCBQ_COPY, 0, 1));
    CK(List("sh4_copy_*.sav", nm, 32) == 1 && Is(nm[0], SZ, 1) && Is("sh4.sav", SZ, 1));
    t1 = Stamp("sh4.sav");
    CK(!CompareFileTime(&t0, &t1) && strstr(g_mhSay, nm[0]) != NULL && List("*", NULL, 0) == 2);
    // nine more of nine different saves (several inside one second): ten files, none rewritten
    for (i = 2; i <= 10; ++i) MkSave("sh4.sav", SZ, i), CK(McbAct(MCBQ_COPY, 0, 1));
    n = List("sh4_copy_*.sav", nm, 32);
    CK(n == 10);
    for (k = 1; k <= 10; ++k) {
        int hit = 0;
        for (i = 0; i < n; ++i) hit += Is(nm[i], SZ, k);
        CK(hit == 1);
    }
    // the eleventh: refused, all ten as they were
    MkSave("sh4.sav", SZ, 11);
    CK(McbActWhy(MCBQ_COPY, 0) != NULL && !McbAct(MCBQ_COPY, 0, 1) && !McbCopySave());
    CK(List("sh4_copy_*.sav", nm2, 32) == 10 && Is("sh4.sav", SZ, 11) && List("*", NULL, 0) == 11);
    for (i = 0; i < 10; ++i) CK(!strcmp(nm[i], nm2[i]));
    // files already bearing the names of this second and the next: never written over
    Wipe(), MkSave("sh4.sav", SZ, 3);
    {
        SYSTEMTIME t;
        FILETIME ft;
        ULARGE_INTEGER u;
        static char taken[4][64];
        GetLocalTime(&t), SystemTimeToFileTime(&t, &ft), u.LowPart = ft.dwLowDateTime, u.HighPart = ft.dwHighDateTime;
        for (i = 0; i < 4; ++i, u.QuadPart += 10000000) {
            SYSTEMTIME s;
            ft.dwLowDateTime = u.LowPart, ft.dwHighDateTime = u.HighPart, FileTimeToSystemTime(&ft, &s);
            sprintf_s(taken[i], 64, "sh4_copy_%04d%02d%02d_%02d%02d%02d.sav", s.wYear, s.wMonth, s.wDay, s.wHour, s.wMinute, s.wSecond);
            MkSave(taken[i], 100, 50 + i);
        }
        CK(McbAct(MCBQ_COPY, 0, 1));
        for (i = 0; i < 4; ++i) CK(Is(taken[i], 100, 50 + i));
        CK(List("sh4_copy_*.sav", nm, 32) == 5 && strstr(g_mhSay, "b.sav") != NULL && Is(g_mhSay + 8, SZ, 3));
    }
    // a save of the wrong size, a locked save: refused, no file, no leftover
    Wipe(), MkSave("sh4.sav", SZ - 1, 4);
    CK(!McbAct(MCBQ_COPY, 0, 1) && List("*", NULL, 0) == 1 && Is("sh4.sav", SZ - 1, 4));
    MkSave("sh4.sav", SZ, 5), Path(p, "sh4.sav");
    {
        HANDLE h = CreateFileA(p, GENERIC_READ | GENERIC_WRITE, 0, NULL, OPEN_EXISTING, 0, NULL);
        CK(h != INVALID_HANDLE_VALUE && !McbAct(MCBQ_COPY, 0, 1));
        CloseHandle(h);
    }
    CK(List("*", NULL, 0) == 1 && Is("sh4.sav", SZ, 5));
    // bank 2 is the file in use: that one is copied and named
    MkSave("sh4_bank2.sav", SZ, 6), sb_active = 2;
    CK(McbAct(MCBQ_COPY, 0, 1) && List("sh4_copy_*_bank2.sav", nm, 32) == 1 && Is(nm[0], SZ, 6) && Is("sh4.sav", SZ, 5) && Is("sh4_bank2.sav", SZ, 6));
    sb_active = 1;
    CK(List("*.tmp", NULL, 0) == 0);

    // Unlock Extras: the copy first, the save untouched, then the three words
    Wipe(), MkSave("sh4.sav", SZ, 7), Lock(), t0 = Stamp("sh4.sav");
    CK(McbActWhy(MCBQ_UNLOCK, 0) == NULL && McbActAsk(MCBQ_UNLOCK, 0) != NULL && strlen(McbActAsk(MCBQ_UNLOCK, 0)) <= 60 && Locks() == 0);
    CK(McbAct(MCBQ_UNLOCK, 0, 1) && Locks() == 3);
    t1 = Stamp("sh4.sav");
    CK(List("sh4_backup_*.sav", nm, 32) == 1 && Is(nm[0], SZ, 7) && Is("sh4.sav", SZ, 7) && !CompareFileTime(&t0, &t1));
    CK(!McbAct(MCBQ_UNLOCK, 0, 1));  // already
    // no copy possible: nothing unlocked
    Wipe(), MkSave("sh4.sav", SZ - 2, 8), Lock();
    CK(!McbAct(MCBQ_UNLOCK, 0, 1) && Locks() == 0 && List("*", NULL, 0) == 1);
    // at the title: refused, no file
    Wipe(), MkSave("sh4.sav", SZ, 9), I(0x1236D4C) = 2;
    CK(!McbAct(MCBQ_UNLOCK, 0, 1) && Locks() == 0 && List("*", NULL, 0) == 1);
    I(0x1236D4C) = 6;
    // Choose Ending copies first; no copy possible = it stays As Played
    Wipe(), MkSave("sh4.sav", SZ, 10);
    McbSet(MCB_ENDING, 4, 1);
    CK(McbGet(MCB_ENDING) == 4 && List("sh4_backup_*.sav", nm, 32) == 1 && Is(nm[0], SZ, 10) && Is("sh4.sav", SZ, 10));
    McbSet(MCB_ENDING, 0, 1);
    Wipe(), MkSave("sh4.sav", SZ - 3, 11);
    McbSet(MCB_ENDING, 2, 1);
    CK(McbGet(MCB_ENDING) == 0 && !memcmp(B(0x44C6A0), PRISTINE(0x44C6A0), 16) && !memcmp(B(0x547380), PRISTINE(0x547380), 16));
    Wipe();
}

static void Bytes(void)
{
    static const int kAns[4][2] = { { 0, 1 }, { 0, 0 }, { 1, 1 }, { 1, 0 } };  // Escape, Mother, Eileen's Death, 21 Sacraments
    static unsigned char table[0x300];
    int i, v, k;
    unsigned s;
    // Choose Ending: the answers come from the patched functions themselves; Off = the exe's bytes
    for (v = 1; v <= 4; ++v) {
        McbSet(MCB_ENDING, 0, 1);
        McbSet(MCB_ENDING, (float)v, 0);
        CK(McbGet(MCB_ENDING) == 0 && !memcmp(B(0x44C6A0), PRISTINE(0x44C6A0), 16));  // a preview writes nothing
        McbSet(MCB_ENDING, (float)v, 1);
        CK(Ask(0x44C6A0) == kAns[v - 1][0] && Ask(0x547380) == kAns[v - 1][1]);
    }
    McbSet(MCB_ENDING, 0, 1);
    CK(!memcmp(B(0x44C6A0), PRISTINE(0x44C6A0), 16) && !memcmp(B(0x547380), PRISTINE(0x547380), 16));
    B(0x547380)[1] ^= 1;
    CK(McbWhy(MCB_ENDING) != NULL);
    McbSet(MCB_ENDING, 3, 1);
    CK(McbGet(MCB_ENDING) == 0 && !memcmp(B(0x44C6A0), PRISTINE(0x44C6A0), 16));  // all or none
    ExeSite(0x547380, 16);
    // Drinks / Ampoules per Find: through the game's own 0x4F5530
    CK(((int(__cdecl *)(int))0x4F5530)(9) == 1 && ((int(__cdecl *)(int))0x4F5530)(10) == 1);
    McbSet(MCB_DRINKS, 5, 1), McbSet(MCB_AMPOULES, 99, 1);
    for (i = 0; i < 4; ++i) CK(B(0x5BF17C)[i] == 5 && B(0x5BF180)[i] == 99);
    CK(((int(__cdecl *)(int))0x4F5530)(9) == 5 && ((int(__cdecl *)(int))0x4F5530)(10) == 99 && McbGiveUnit(9, 5) == 1 && McbGiveUnit(1, 12) == 12);
    McbUnitHold(1);
    CK(((int(__cdecl *)(int))0x4F5530)(9) == 1 && ((int(__cdecl *)(int))0x4F5530)(10) == 1);
    McbUnitHold(0);
    CK(((int(__cdecl *)(int))0x4F5530)(9) == 5);
    McbUnitHold(1), McbTick(), McbTick();  // a give that never came back
    CK(((int(__cdecl *)(int))0x4F5530)(9) == 5);
    McbSet(MCB_DRINKS, 1, 1), McbSet(MCB_AMPOULES, 1, 1);
    CK(!memcmp(B(0x5BF158), PRISTINE(0x5BF158), 0x30));
    // v3.119.0: Med Kits per Find: the game's table has the row, its function stops before it: both sites or none
    CK(((int(__cdecl *)(int))0x4F5530)(0x0B) == 1 && !McbWhy(MCB_MEDKITS));
    for (i = 0; i < 4; ++i) CK(B(0x5BF184)[i] == 1);
    McbSet(MCB_MEDKITS, 3, 1);
    CK(McbGet(MCB_MEDKITS) == 3 && ((int(__cdecl *)(int))0x4F5530)(0x0B) == 3 && ((int(__cdecl *)(int))0x4F5530)(0x0C) == 1 && ((int(__cdecl *)(int))0x4F5530)(0x40) == 1);
    CK(((int(__cdecl *)(int))0x4F5530)(9) == 1 && ((int(__cdecl *)(int))0x4F5530)(10) == 1 && ((int(__cdecl *)(int))0x4F5530)(8) == 1 && McbGiveUnit(0x0B, 3) == 1);
    McbUnitHold(1);
    CK(((int(__cdecl *)(int))0x4F5530)(0x0B) == 1 && !memcmp(B(0x4F5530), PRISTINE(0x4F5530), 0x3B));
    McbUnitHold(0);
    CK(((int(__cdecl *)(int))0x4F5530)(0x0B) == 3);
    McbUnitHold(1), McbTick(), McbTick();
    CK(((int(__cdecl *)(int))0x4F5530)(0x0B) == 3);
    McbSet(MCB_MEDKITS, 1, 1);
    CK(!memcmp(B(0x5BF158), PRISTINE(0x5BF158), 0x30) && !memcmp(B(0x4F5530), PRISTINE(0x4F5530), 0x3B) && McbGiveUnit(0x0B, 1) == 1);
    B(0x4F5530)[0x23] = 0x0D;  // another mod's number there
    CK(McbWhy(MCB_MEDKITS) != NULL && McbWhy(MCB_AMPOULES) == NULL);
    McbSet(MCB_MEDKITS, 9, 1);
    CK(McbGet(MCB_MEDKITS) == 1 && B(0x5BF184)[0] == 1 && B(0x4F5530)[0x23] == 0x0D);
    ExeSite(0x4F5530, 0x3B);
    g_invGuardOk = 0;
    CK(McbWhy(MCB_MEDKITS) != NULL);
    McbSet(MCB_DRINKS, 50, 1);
    CK(McbWhy(MCB_DRINKS) != NULL && McbGet(MCB_DRINKS) == 1 && B(0x5BF17C)[0] == 1);
    g_invGuardOk = 1, B(0x5BF182)[0] = 7;
    CK(McbWhy(MCB_AMPOULES) != NULL && McbWhy(MCB_DRINKS) == NULL);
    McbSet(MCB_AMPOULES, 9, 1);
    CK(McbGet(MCB_AMPOULES) == 1 && B(0x5BF182)[0] == 7 && B(0x5BF180)[0] == 1);
    ExeSite(0x5BF180, 4);
    // Random Music
    memcpy(table, B(0x69CC28), sizeof table);
    g_rzSeed = 12345;
    McbSet(MCB_MUSIC, 1, 1);
    for (k = 0, i = 0; k < 7; ++k) {
        const unsigned w = *(unsigned *)B(0x69CC28 + k * 0x48);
        int own[16];
        CK(w >= 2 && w <= 8 && w != kMcbWorld[k] && !(i & 1 << w));
        i |= 1 << w;
        CK(!memcmp(B(0x69CC28 + k * 0x48 + 4), table + k * 0x48 + 4, 4));
        McbMusicGroups(k, (int)w, own);  // v3.106.0 SFX: the layers go to the groups its new world turns on
        CK(!memcmp(B(0x69CC28 + k * 0x48 + 8), own, sizeof own));
        McbMusicGroups(k, (int)kMcbWorld[k], own);
        CK(!memcmp(table + k * 0x48 + 8, own, sizeof own));  // in its own world: the game's own row
    }
    CK(McPatchState(g_mcbLoadCall, 1, McRd) == MCP_OURS);  // v3.106.0 SFX: the file goes with the piece
    // v3.106.0 SFX: a world's load, by the game's own SoundSetStage 0x412340 (the loader itself is a stand-in that notes the world it is told)
    for (v = 1; v <= 11; ++v) {
        static BYTE mgr[0x7E21B0];
        const int row = McbMusicRow(g_mcbDeal, v);
        g_toldWorld = 0;
        ((void(__fastcall *)(BYTE *, int, int))0x412340)(mgr, 0, v);
        CK(g_toldWorld == (row < 0 ? v : (int)kMcbWorld[row]) && *(int *)(mgr + 0x7DC510) == v);
        if (row >= 0) CK(McbMusicFile(row) == kFile[g_toldWorld] && ((int(__cdecl *)(int))0x56C0E0)(v) == 43000 + row);  // the file in memory fits the piece asked for
    }
    CK(McbGet(MCB_MUSIC) == 1 && McbWhy(MCB_MUSIC) == NULL);
    for (s = 12346; s < 12360; ++s) g_rzSeed = (LONG)s, McbTick(), CK(McbWhy(MCB_MUSIC) == NULL && McbGet(MCB_MUSIC) == 1);
    McbSet(MCB_MUSIC, 0, 1);
    CK(!memcmp(B(0x69CC28), table, sizeof table) && !memcmp(B(0x41234A), PRISTINE(0x41234A), 5) && g_mcbMusicAsk);
    g_mcbMusicAsk = 0;
    for (s = 1; s < 20000; ++s) {
        unsigned long d[7];
        unsigned seen = 0;
        McbMusicDeal(s * 2654435761u, d);
        for (k = 0; k < 7 && d[k] != kMcbWorld[k]; ++k) seen |= 1u << d[k];
        if (k != 7 || seen != 0x1FC) { CK(!"a deal is no derangement"); break; }
        for (k = 0; k < 7; ++k) {  // v3.106.0 SFX: never its own piece under another number, and no world that would stay silent
            int own[16], j, g;
            McbMusicGroups(k, (int)d[k], own);
            if (!McbMusicFits(k, (int)d[k])) { CK(!"a piece that does not fit its world"); break; }
            for (g = 0; g < kMcbNeed[d[k] - 2].need; ++g) {
                for (j = 1; j <= McbMusicLayers(k) && own[j] != kMcbNeed[d[k] - 2].g[g]; ++j) {}
                if (j > McbMusicLayers(k)) { CK(!"a group of the world has no layer"); break; }
            }
            if (own[0] != -1 || own[15] != 0 || own[McbMusicLayers(k) + 1] != -1) { CK(!"a layer that is not there"); break; }
        }
    }
    CK(s == 20000);
    {
        static const unsigned long kSafe[7] = { 6, 4, 8, 2, 5, 3, 7 };
        for (k = 0; k < 7; ++k) CK(McbMusicFits(k, (int)kSafe[k]));
    }
    B(0x69CC28 + 0x48 * 3)[0] = 9;
    CK(McbWhy(MCB_MUSIC) != NULL);
    McbSet(MCB_MUSIC, 1, 1);
    CK(McbGet(MCB_MUSIC) == 0 && *(unsigned *)B(0x69CC28) == 4);
    ExeSite(0x69CC28, sizeof table);
    B(0x41234B)[0] ^= 1;  // v3.106.0 SFX: another mod at the call: grey, nothing written
    CK(McbWhy(MCB_MUSIC) != NULL);
    McbSet(MCB_MUSIC, 1, 1);
    CK(McbGet(MCB_MUSIC) == 0 && !memcmp(B(0x69CC28), table, sizeof table));
    ExeSite(0x41234A, 5);
    // v3.106.0 SFX: Random Sounds over the exe's own list
    CK(McbWhy(MCB_SOUNDS) == NULL && SnrState() == 0);
    for (v = 1; v < SNR_N; ++v) {
        static BYTE first[39852], now[39852];
        g_rzSeed = 777;
        McbSet(MCB_SOUNDS, (float)v, 1);
        CK(McbGet(MCB_SOUNDS) == v && SnrState() == 1 && McbWhy(MCB_SOUNDS) == NULL && memcmp(B(SNR_AT), PRISTINE(SNR_AT), sizeof now));
        for (k = 0, i = 0; k < SNR_ROWS; ++k) i += *(int *)B(SNR_AT + k * 108) != *(int *)PRISTINE(SNR_AT + k * 108);
        CK(!i);  // the ids stay
        memcpy(first, B(SNR_AT), sizeof first);
        McbTick(), McbTick();
        CK(!memcmp(first, B(SNR_AT), sizeof first));
        g_rzSeed = 778, McbTick();
        CK(SnrState() == 1 && memcmp(first, B(SNR_AT), sizeof first));  // New Seed: another deal
        McbSet(MCB_SOUNDS, (float)(3 - v), 1), McbSet(MCB_SOUNDS, (float)v, 1);
        g_rzSeed = 777, McbTick();
        CK(!memcmp(first, B(SNR_AT), sizeof first));  // the same seed: the same deal, also after a change of the value
        McbSet(MCB_SOUNDS, 0, 1);
        CK(SnrState() == 0 && !memcmp(B(SNR_AT), PRISTINE(SNR_AT), sizeof now));
    }
    McbSet(MCB_SOUNDS, 1, 1), McbEnd();
    CK(!memcmp(B(SNR_AT), PRISTINE(SNR_AT), 39852));
    g_mcbV[MCB_SOUNDS] = 0;
    McbSet(MCB_SOUNDS, 1, 1);  // another mod writes a row of ours meanwhile: that row is left to it, the others go back
    for (k = 368; g_snrFrom[k] == k; --k) {}
    B(SNR_AT + k * 108 + 4)[0] ^= 0x55, i = B(SNR_AT + k * 108 + 4)[0];
    CK(McbWhy(MCB_SOUNDS) != NULL);
    McbSet(MCB_SOUNDS, 0, 1);
    CK(B(SNR_AT + k * 108 + 4)[0] == i && !memcmp(B(SNR_AT), PRISTINE(SNR_AT), k * 108) && McbWhy(MCB_SOUNDS) != NULL);
    McbSet(MCB_SOUNDS, 2, 1);  // not the game's list: nothing is written
    CK(McbGet(MCB_SOUNDS) == 0 && !memcmp(B(SNR_AT), PRISTINE(SNR_AT), k * 108));
    ExeSite(SNR_AT, 39852);
    CK(McbWhy(MCB_SOUNDS) == NULL);
    // v3.106.0 SFX: the Randomizer page's rows and the floating menu's rows are one setting: value, ini, effect
    {
        static const DWORD kAt[4] = { 0x5542C0, 0x4F84A0, 0x405490, 0x56CC40 };  // StepValue's game calls: pad, key, two mouse / sound
        BYTE keep[4][8];
        BYTE *const pad = B(0x5542C0);
        g_rzSeed = 777;
        for (k = 0; k < 4; ++k) memcpy(keep[k], B(kAt[k]), 8), memcpy(B(kAt[k]), "\x31\xC0\xC3", 3);  // xor eax, eax; ret
        pad[0] = 0xB8, pad[1] = 8, pad[2] = pad[3] = pad[4] = 0, pad[5] = 0xC3;  // mov eax, 8 (Right); ret
        I(0x1092214) = I(0x1092218) = 0;
        McbOlSnapshot(), g_snapOn = 1;
        McbOlSoundsIn(NULL, 0);
        CK(McbGet(MCB_SOUNDS) == 1 && McbOlSoundsGet() == 1 && SnrState() == 1);
        CK(g_iniFallback || GetPrivateProfileIntA("Menu", "RandomSounds", -1, g_iniPath) == 1);
        CK(McbOlRowChanged(1) && !McbOlRowChanged(0));
        McbSet(MCB_SOUNDS, 2, 1);  // the floating menu's row
        CK(McbOlSoundsGet() == 2);
        McbOlMusicIn(NULL, 0);
        CK(McbGet(MCB_MUSIC) == 1 && McbOlMusicGet() == 1 && *(unsigned *)B(0x69CC28) != 0 && McbOlRowChanged(0));
        CK(g_iniFallback || GetPrivateProfileIntA("Menu", "RandomMusic", -1, g_iniPath) == 1);
        McbOlDiscard();  // No at the exit
        CK(McbGet(MCB_MUSIC) == 0 && McbGet(MCB_SOUNDS) == 0 && SnrState() == 0 && !memcmp(B(0x69CC28), table, sizeof table));
        CK(g_iniFallback || GetPrivateProfileIntA("Menu", "RandomSounds", -1, g_iniPath) == 0);
        g_snapOn = 0;
        for (k = 0; k < 4; ++k) memcpy(B(kAt[k]), keep[k], 8);
    }
    // Safe Room 302: the game's Damage Taken factor
    for (i = 0; i < 2; ++i) {
        McbSet(MCB_SAFE302, (float)i, 1);
        for (v = 1; v <= 10; ++v) {
            I(0xFD5A90) = v;
            CK(fabsf(Pact(0.5f, 0) - (i && (v == 1 || v == 10) ? 0.0f : 1.0f)) < 1e-6f);
            CK(fabsf(Pact(0.5f, 1) - 1.0f) < 1e-6f);  // her slot: the game's own
        }
    }
    I(0xFD5A90) = 4;
    McbSet(MCB_SAFE302, 0, 1);
    g_pcOn[PC_PACT] = 0;
    McbSet(MCB_SAFE302, 1, 1);
    CK(McbWhy(MCB_SAFE302) != NULL && McbGet(MCB_SAFE302) == 0 && !g_mcbSafe302);
    g_pcOn[PC_PACT] = 1;
}

static int g_gaveUnit;
static void __cdecl FakeGive(int id) { g_gaveUnit = ((int(__cdecl *)(int))0x4F5530)(id); }  // as 0x516D20 -> 0x4F5900: a new entry's count
static void Give(void)  // the menu's give list still gives one, and counts one for the belt's room
{
    int i, arg = -1;
    for (i = 0; i < MF_NITEM; ++i) if (kMfItem[i].id == 9) arg = i;
    g_invGuardOk = 1, g_mcbFault = 0;
    McbSet(MCB_DRINKS, 5, 0);
    *(BYTE *)0x516D20 = 0xE9, *(int *)0x516D21 = (int)((BYTE *)FakeGive - (BYTE *)0x516D25);
    CK(arg >= 0 && McRun(MQ_GIVE, arg) && g_gaveUnit == 1);
    CK(((int(__cdecl *)(int))0x4F5530)(9) == 5);
    memset((void *)0x13D7B60, 0, 0x400);
    for (i = 0; i < 10; ++i) InvP2c(INV_BLOCK), INV_BLOCK->e[i].id = 9, INV_BLOCK->e[i].count = 98;
    g_invStOn = 1, g_invTbLive = 0;
    CK(McGiveWhy(arg) == NULL);  // one more fits the stack of 98
    memset((void *)0x13D7B60, 0, 0x400), g_invStOn = 0;
    McbSet(MCB_DRINKS, 1, 0);
}
static void Rest(void)
{
    static BYTE img[QS_HDR + QS_IMG];
    QsHeader hd;
    int i;
    // Quick Load keeps All Weapons unlocked
    memset(&hd, 0, sizeof hd), memset(img, 0, sizeof img);
    for (i = 0; i < 4; ++i) {
        I(0x13D1A68) = i & 1, hd.awUnlock = i >> 1;
        CK(QsRestart(img + QS_HDR, &hd) && I(0x13D1A68) == (i ? 1 : 0));
    }
    g_qsLoading = 0;
    // Hide HUD: the game's HUD call is left out, and comes back
    g_spHudFn = (DWORD)(ULONG_PTR)FakeHud;
    McbSet(MCB_HIDEHUD, 1, 1);
    CK(McbGet(MCB_HIDEHUD) == 1 && g_mcbHideHud == 1);
    ((void(__cdecl *)(void))hkHudSparkle)();
    CK(g_hudCalls == 0);
    McbSet(MCB_HIDEHUD, 0, 1);
    ((void(__cdecl *)(void))hkHudSparkle)();
    CK(g_hudCalls == 1);
    // Keep Cheats: off = the keys are ignored; on = applied at the first play tick
    McbStock();
    WritePrivateProfileStringA("Menu", "KeepCheats", "0", g_iniPath);
    WritePrivateProfileStringA("Menu", "DrinksPerFind", "7", g_iniPath);
    WritePrivateProfileStringA("Menu", "ChooseEnding", "banana", g_iniPath);
    McbLoad(), McbTick();
    CK(McbGet(MCB_DRINKS) == 1 && B(0x5BF17C)[0] == 1);
    WritePrivateProfileStringA("Menu", "KeepCheats", "1", g_iniPath);
    McbLoad();
    CK(B(0x5BF17C)[0] == 1);
    McbTick();
    CK(McbGet(MCB_DRINKS) == 7 && B(0x5BF17C)[0] == 7 && McbGet(MCB_ENDING) == 0);
    // a fault: everything back, the rows grey
    McbSet(MCB_HIDEHUD, 1, 0), McbSet(MCB_MUSIC, 1, 0), McbSet(MCB_ENDING, 1, 1);
    McbFaulted("the test");
    CK(B(0x5BF17C)[0] == 1 && !g_mcbHideHud && *(unsigned *)B(0x69CC28) == 4 && !memcmp(B(0x44C6A0), PRISTINE(0x44C6A0), 16) &&
       McbWhy(MCB_DRINKS) != NULL && McbActWhy(MCBQ_COPY, 0) != NULL);
}

int main(int argc, char **argv)
{
    if (argc < 4 || strcmp(argv[1], "child")) {
        int tries;
        for (tries = 0; tries < 20; ++tries) {
            char exe[MAX_PATH], cmd[3 * MAX_PATH];
            STARTUPINFOA si = { sizeof si };
            PROCESS_INFORMATION pi;
            DWORD rc = 1;
            GetModuleFileNameA(NULL, exe, sizeof exe);
            sprintf_s(cmd, sizeof cmd, "\"%s\" child \"%s\" \"%s\"", exe, argc > 1 ? argv[1] : "", argc > 2 ? argv[2] : "");
            if (!CreateProcessA(exe, cmd, NULL, NULL, TRUE, CREATE_SUSPENDED, NULL, NULL, &si, &pi)) return printf("cannot start myself\n"), 1;
            if (!VirtualAllocEx(pi.hProcess, (void *)0x400000, 0x1000000, MEM_RESERVE | MEM_COMMIT, PAGE_EXECUTE_READWRITE)) {
                TerminateProcess(pi.hProcess, 9), CloseHandle(pi.hThread), CloseHandle(pi.hProcess);
                continue;
            }
            ResumeThread(pi.hThread);
            WaitForSingleObject(pi.hProcess, 120000);
            GetExitCodeProcess(pi.hProcess, &rc);
            CloseHandle(pi.hThread), CloseHandle(pi.hProcess);
            if (rc > 1) printf("the test ended with %08lX\n", rc);
            return (int)rc;
        }
        return printf("the block at 0x400000 is not free\n"), 1;
    }
    setvbuf(stdout, NULL, _IONBF, 0);
    if (!LoadExe(argv[2])) return printf("no exe: %s\n", argv[2]), 1;
    memset((void *)0x401000, 0xC3, 0x1B6000);
    memcpy((void *)0x5B7000, PRISTINE(0x5B7000), 0x1E000);   // .rdata
    memcpy((void *)0x5D5000, PRISTINE(0x5D5000), 0x200000);  // the start of .data (the music table)
    ExeSite(0x44C6A0, 16), ExeSite(0x547380, 16), ExeSite(0x4F5530, 0x3B);
    ExeSite(0x412340, 0x12), ExeSite(0x56C0E0, 0x40);  // v3.106.0 SFX: SoundSetStage, the piece of a world
    {
        const DWORD rel = (DWORD)(ULONG_PTR)ToldWorld - 0x4114D5;
        B(0x4114D0)[0] = 0xE9, memcpy(B(0x4114D1), &rel, 4);
    }
    memcpy((void *)0x4F7640, "\x33\xC0\xC3", 3);  // difficulty: Easy
    memcpy((void *)0x56F540, "\x33\xC0\xC3", 3);  // no clear data
    I(0x1236D4C) = 6, I(0xFD5A90) = 4, F(0x10A0F28) = 80.0f;
    sprintf_s(g_dir, sizeof g_dir, "%s\\", argv[3]);
    sprintf_s(g_iniPath, sizeof g_iniPath, "%sSH4Refined.ini", g_dir);
    g_iniFallback = 0, sb_active = 1, g_mhOn = 1;
    g_pcOn[PC_PACT] = 1, g_spInstalled = 1, g_invGuardOk = 1, g_mcInstalled = 1, g_mcLoaded = 1;
    g_rzSeed = 12345;
    Saves();
    Bytes();
    Give();
    Rest();
    printf("menucheat_b: %d checks, %d failed\n", g_n, g_bad);
    return g_bad != 0;
}
