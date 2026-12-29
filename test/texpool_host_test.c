// texpool_host_test.c: v3.101.0 POOL: the HD pictures' whole path (texpack.inc) with the whole mod source compiled in (as menupv_test.c: the
// game's memory 0x400000..0x1400000 is a blank block of this program's own; the game is never touched). Stand-ins: a Direct3D device behaving as
// GOG's wrapper (S_OK with an empty shell when the texture was refused; DEFAULT textures emptied by a Reset, made again only by one that works),
// and the game's texture list (insert, erase, 0x417480, the reset release 0x417680).
//   1. dgVoodoo2 (a d3d9.dll in the game folder): Pool=1 counts            2. one room's load with every single Direct3D call refused in turn
//   3. resets with mixed pools; a file moved by the game; every call of the refill refused in turn
//   4. a Reset that fails: the device lost again / any other reason        5. the net: whole pictures while there is room, smaller ones when not
// With /DPOOL_BASE it builds on the sources before v3.101.0 (parts 1 to 4, to see them fail there). Build and run: build_texpool_host_test.cmd
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include <string.h>
static BOOL TestWpps(const char *sect, const char *key, const char *val, const char *path) { (void)sect, (void)key, (void)val, (void)path; return TRUE; }
static DWORD TestGpps(const char *sect, const char *key, const char *def, char *out, DWORD n, const char *path) { (void)sect, (void)key, (void)path; strcpy_s(out, n, def ? def : ""); return (DWORD)strlen(out); }
#undef WritePrivateProfileStringA
#undef GetPrivateProfileStringA
#define WritePrivateProfileStringA TestWpps
#define GetPrivateProfileStringA TestGpps
static size_t g_free1 = 1u << 30;   // the largest free block, as the test sets it
static int g_walks;
static size_t FakeWalk(void);
#define TP_NET_WALK FakeWalk
#include "../src/sh4windowmod.c"
static size_t FakeWalk(void) { ++g_walks; return g_free1; }
static int g_bad, g_n;
static void Ck(int ok, int line, const char *f, ...) { va_list a; ++g_n; if (ok) return; if (++g_bad < 40) { printf("BAD line %d: ", line); va_start(a, f), vprintf(f, a), va_end(a), printf("\n"); } }
#define CK(c, ...) Ck((c) != 0, __LINE__, __VA_ARGS__)
#define M(a) (*(volatile DWORD *)(a))
static void Jump(DWORD va, void *f) { BYTE *p = (BYTE *)(ULONG_PTR)va; p[0] = 0xE9; *(int *)(p + 1) = (int)((BYTE *)f - (p + 5)); }

// ---------------------------------------------------------------- the device
typedef struct Tex { void **vt; int ref, dead, shell; DWORD w, h, lv, fmt, pool; BYTE *bits[13]; DWORD size[13], pitch[13]; struct Tex *next; } Tex;
static Tex *g_all;
static int g_call, g_failAt, g_failDefault, g_failAll, g_uaf;   // calls that need memory: CreateTexture, LockRect, UpdateTexture
static int Refuse(void) { return ++g_call == g_failAt || g_failAll; }
static void Bits(Tex *t, int make) { DWORD l; for (l = 0; l < t->lv; ++l) { free(t->bits[l]), t->bits[l] = make ? (BYTE *)calloc(1, t->size[l]) : NULL; } }
static ULONG __stdcall XAdd(Tex *t) { if (t->dead) ++g_uaf; return ++t->ref; }
static ULONG __stdcall XRel(Tex *t) { if (t->dead) { ++g_uaf; return 0; } if (--t->ref == 0) t->dead = 1, Bits(t, 0); return t->ref; }
static DWORD __stdcall XLevels(Tex *t) { return t->lv; }
static HRESULT __stdcall XDesc(Tex *t, UINT l, DWORD *d) { if (t->dead) ++g_uaf; if (t->shell) return 0x8876086C; d[0] = t->fmt, d[1] = 3, d[2] = 0, d[3] = t->pool, d[4] = 0, d[5] = 0, d[6] = t->w >> l, d[7] = t->h >> l; return 0; }
static HRESULT __stdcall XLock(Tex *t, UINT l, TpLocked *o, const RECT *r, DWORD f) { (void)r, (void)f; if (t->dead) ++g_uaf; if (t->shell || t->pool == 0 || l >= t->lv || Refuse()) return 0x8876086C; o->pBits = t->bits[l], o->Pitch = (int)t->pitch[l]; return 0; }
static HRESULT __stdcall XUnlock(Tex *t, UINT l) { (void)l; if (t->dead) ++g_uaf; return 0; }
static void *g_texVt[20], *g_devVt[100], **g_dev = g_devVt;
static HRESULT __stdcall DCoop(void *d) { (void)d; return 0; }
static HRESULT __stdcall DCreate(void *d, UINT w, UINT h, UINT lv, DWORD us, DWORD fmt, DWORD pool, void **out)
{
    Tex *t = (Tex *)calloc(1, sizeof *t);
    DWORD l, a = w, b = h;
    const int dxt = fmt != 21 && fmt != 22;
    (void)d, (void)us;
    t->vt = g_texVt, t->ref = 1, t->w = w, t->h = h, t->lv = lv, t->fmt = fmt, t->pool = pool, t->next = g_all, g_all = t;
    for (l = 0; l < lv; ++l, a = a > 1 ? a / 2 : 1, b = b > 1 ? b / 2 : 1) t->pitch[l] = dxt ? (a + 3) / 4 * (fmt == TP_FMT_DXT1 ? 8 : 16) : a * 4, t->size[l] = t->pitch[l] * (dxt ? (b + 3) / 4 : b);
    t->shell = Refuse() || (g_failDefault && pool == 0);   // the wrapper: S_OK all the same
    if (!t->shell) Bits(t, 1);
    *out = t;
    return 0;
}
static HRESULT __stdcall DUpdate(void *d, Tex *s, Tex *t)
{
    DWORD l;
    (void)d;
    if (s->dead || t->dead) ++g_uaf;
    if (Refuse() || s->shell || t->shell || s->w != t->w || s->h != t->h || s->lv != t->lv || s->fmt != t->fmt || s->pool != 2 || t->pool) return 0x8876086C;
    for (l = 0; l < t->lv; ++l) memcpy(t->bits[l], s->bits[l], t->size[l]);
    return 0;
}
static int Alive(int pool) { const Tex *t; int n = 0; for (t = g_all; t; t = t->next) n += !t->dead && (pool < 0 || (int)t->pool == pool); return n; }

// ---------------------------------------------------------------- the game's texture list (a plain tree in its layout) and its functions
static TpNode g_nil[2];
static void MapInit(int i, DWORD va) { TpNode *h = &g_nil[i]; memset(h, 0, sizeof *h); h->l = h->r = h->p = h, h->isnil = 1; M(va + 4) = (DWORD)(ULONG_PTR)h; }
static TpNode *Head(DWORD map) { return *(TpNode **)(ULONG_PTR)(map + 4); }
static void __stdcall MIns(DWORD map, struct { void *node; BYTE ok; } *res, void **pr)
{
    TpNode *h = Head(map), *p = h, *n = h->p, *x;
    while (!n->isnil) { p = n; if (n->key == pr[0]) { res->node = n, res->ok = 0; return; } n = (ULONG_PTR)pr[0] < (ULONG_PTR)n->key ? n->l : n->r; }
    x = (TpNode *)calloc(1, sizeof *x), x->l = x->r = h, x->p = p, x->key = pr[0], x->val = (void **)pr[1];
    if (p == h) h->p = x; else if ((ULONG_PTR)x->key < (ULONG_PTR)p->key) p->l = x; else p->r = x;
    res->node = x, res->ok = 1;
}
static TpNode *Cut(TpNode *h, TpNode *n, TpNode *v)  // the subtree n without node v
{
    TpNode *m;
    if (n->isnil) return n;
    if (n == v) {
        if (n->l->isnil) return n->r;
        if (n->r->isnil) return n->l;
        for (m = n->r; !m->l->isnil; m = m->l) {}
        m->r = Cut(h, n->r, m), m->l = n->l;
        return m;
    }
    if ((ULONG_PTR)v->key < (ULONG_PTR)n->key) n->l = Cut(h, n->l, v); else n->r = Cut(h, n->r, v);
    return n;
}
static void __stdcall MErase(DWORD map, void **out, TpNode *n) { TpNode *h = Head(map); (void)out; h->p = Cut(h, h->p, n); free(n); }
static __declspec(naked) void T_Ins(void) { __asm { pop eax } __asm { push ecx } __asm { push eax } __asm { jmp MIns } }
static __declspec(naked) void T_Erase(void) { __asm { pop eax } __asm { push ecx } __asm { push eax } __asm { jmp MErase } }
static HRESULT __cdecl T_Create(void *dev, DWORD w, DWORD h, DWORD lv, DWORD us, DWORD fmt, DWORD pool, void **pp, DWORD flag)
{
    const HRESULT r = DCreate(dev, w, h, lv, us, fmt, pool, pp);
    if (r >= 0) TpMapInsert(flag ? TP_MAP_B : TP_MAP_A, *pp, pp);
    return r;
}
static void RelWalk(DWORD map)  // 0x417170: Pool DEFAULT -> Release + erase; a failed GetLevelDesc leaves the pool of the one before
{
    static TpNode *v[256];
    TpNode *st[64], *n = Head(map)->p;
    DWORD d[8] = { 0, 0, 0, 1 };
    int sp = 0, k = 0, i;
    while (!n->isnil || sp) { if (!n->isnil) { st[sp++] = n, n = n->l; continue; } n = st[--sp], v[k++] = n, n = n->r; }
    for (i = 0; i < k; ++i) { XDesc((Tex *)v[i]->key, 0, d); if (!d[3]) { void *o; Tex *t = (Tex *)v[i]->key; XRel(t), MErase(map, &o, v[i]); } }
}
static void __cdecl T_Release(void) { RelWalk(TP_MAP_A), RelWalk(TP_MAP_B); }

// ---------------------------------------------------------------- a room: 8 pictures, 6 with a file
#define NREC 8
#define NFILE 6
#define SW 64                      // the game's own: 64 x 64 DXT1, 2 levels
#define FW 512                     // the files: 512 x 512 DXT3, all levels
#define SLOT(i) (*(Tex **)(g_rec[i] + 0x1C))
static BYTE *g_rec[NREC];
static TpKey g_key[NREC];
static char g_tdir[MAX_PATH];
static BYTE FByte(int i, DWORD l) { return (BYTE)(0x40 + i * 8 + l); }      // what level l of file i is made of
static void WriteDds(int i, DWORD w, DWORD levels)
{
    char p[MAX_PATH]; BYTE h[128] = { 'D', 'D', 'S', ' ', 124 }, *b; FILE *f = NULL; DWORD l, a = w;
    *(DWORD *)(h + 8) = 0x21007, *(DWORD *)(h + 12) = w, *(DWORD *)(h + 16) = w, *(DWORD *)(h + 28) = levels, *(DWORD *)(h + 76) = 32, *(DWORD *)(h + 80) = 4, *(DWORD *)(h + 84) = TP_FMT_DXT3;
    sprintf_s(p, sizeof p, "%s\\textures\\%016I64x.dds", g_tdir, g_key[i]);
    if (fopen_s(&f, p, "wb") || !f) { printf("cannot write %s\n", p); exit(1); }
    fwrite(h, 1, 128, f);
    for (l = 0; l < levels; ++l, a = a > 1 ? a / 2 : 1) { const DWORD n = (a + 3) / 4 * ((a + 3) / 4) * 16; b = (BYTE *)malloc(n), memset(b, FByte(i, l), n), fwrite(b, 1, n, f), free(b); }
    fclose(f);
}
static void Recs(void)
{
    BYTE *arena = (BYTE *)0x900000;
    int i;
    M(0x11B6000) = 0x900000, M(0x11B6008) = 0xA00000;
    for (i = 0; i < NREC; ++i) {
        BYTE *r = g_rec[i] = arena + 0x4000 * i;
        memset(r, 0, 0x4000);
        *(DWORD *)(r + 0x20) = *(DWORD *)(r + 0x24) = SW, *(DWORD *)(r + 0x28) = TP_FMT_DXT1, *(DWORD *)(r + 0x2C) = 2;
        *(DWORD *)(r + 0x30) = 2048, *(DWORD *)(r + 0x34) = 512, *(DWORD *)(r + 0x50) = 0x100, *(DWORD *)(r + 0x54) = 0x900;
        memset(r + 0x100, i + 1, 2048 + 512);
        g_key[i] = TpKeyOf(r + 0x100, 2048);
    }
}
static void Get(int i)  // the game's getter (0x42AAC0 and the others): a texture when the slot has none
{
    BYTE *r = g_rec[i];
    DWORD a[10], l;
    int rep = 0;
    if (SLOT(i)) return;
    a[0] = 0x42AB10, a[1] = (DWORD)(ULONG_PTR)&g_dev, a[2] = SW, a[3] = SW, a[4] = 2, a[5] = 0, a[6] = TP_FMT_DXT1, a[7] = 1, a[8] = (DWORD)(ULONG_PTR)(r + 0x1C), a[9] = i & 1;
    if (TexCreate(r, a + 1, &rep) < 0 || rep) return;
    for (l = 0; l < 2; ++l) { TpLocked k; if (XLock(SLOT(i), l, &k, NULL, 0) >= 0) memcpy(k.pBits, r + *(DWORD *)(r + 0x50 + 4 * l), *(DWORD *)(r + 0x30 + 4 * l)); }
}
static void Room(void) { int i; for (i = 0; i < NREC; ++i) Get(i); }
static void Leave(void)  // the arena's release 0x4172C0
{
    int i;
    for (i = 0; i < NREC; ++i) if (SLOT(i)) { Tex *t = SLOT(i); const DWORD map = i & 1 ? TP_MAP_B : TP_MAP_A; TpNode *n = TpMapFind(map, t); void *o; CK(n && n->val == (void **)(g_rec[i] + 0x1C), "leave: record %d is in the list", i); if (n) MErase(map, &o, n); SLOT(i) = NULL, XRel(t); }
}
static int Whole(const Tex *t, BYTE v0, int byLevel) { DWORD l, k; for (l = 0; l < t->lv; ++l) for (k = 0; k < t->size[l]; k += 7) if (t->bits[l][k] != (BYTE)(v0 + (byLevel ? l : 0))) return 0; return 1; }
// what record i shows: 0 = none, 1 = the game's own, 2 = the file whole, 3 / 4 = from its second / third level, -1 = bad (freed, empty, wrong)
static int Shows(int i)
{
    const Tex *t = SLOT(i);
    const TpNode *n;
    if (!t) return 0;
    n = TpMapFind(i & 1 ? TP_MAP_B : TP_MAP_A, t);
    if (t->dead || t->shell || t->ref != 1 || !n || n->val != (void **)(g_rec[i] + 0x1C)) return -1;
    if (t->w == SW && t->lv == 2 && t->fmt == TP_FMT_DXT1) return Whole(t, (BYTE)(i + 1), 0) ? 1 : -1;
    if (i < NFILE && t->w == FW) return t->lv == 10 && Whole(t, FByte(i, 0), 1) ? 2 : -1;
    if (i < NFILE && t->w == FW / 2) return t->lv == 9 && Whole(t, FByte(i, 1), 1) ? 3 : -1;
    if (i < NFILE && t->w == FW / 4) return t->lv == 8 && Whole(t, FByte(i, 2), 1) ? 4 : -1;
    return -1;
}
static int Count(int what) { int i, n = 0; for (i = 0; i < NREC; ++i) n += Shows(i) == what; return n; }
static void Quiet(void) { g_failAt = g_failDefault = g_failAll = g_call = 0; }
// v3.101.0 / the base: nothing may remember a bad file from one part to the next
static void Fresh(int pool)
{
    Quiet(), Leave(), CK(Alive(-1) == 0, "nothing left over: %d", Alive(-1)), CK(!g_uaf, "a freed texture was used %d time(s)", g_uaf), g_uaf = 0;
    g_tpDefN = 0, g_texPool = pool, memset(g_tpSeenFlag, 0, sizeof g_tpSeenFlag), g_tpSeenN = 0;
}
static void Reset(HRESULT hr)  // 0x402CD0: the release, the wrapper's Reset, what comes after it
{
    Tex *t;
    TpBeforeReset();
    for (t = g_all; t; t = t->next) if (!t->dead && t->pool == 0) t->shell = 1, Bits(t, 0);
    if (hr >= 0) for (t = g_all; t; t = t->next) if (!t->dead && t->pool == 0) t->shell = 0, Bits(t, 1);
    M(0x6E7D94) = (DWORD)(ULONG_PTR)&g_dev;
    TpAfterReset(hr);
}

// ---------------------------------------------------------------- 1
static void PutBytes(DWORD va, const char *hex) { BYTE *p = (BYTE *)(ULONG_PTR)va; unsigned b; while (sscanf_s(hex, "%2x", &b) == 1) { *p++ = (BYTE)b, hex += 2; if (!*hex) break; } }
static void TestInstall(void)
{
    char p[MAX_PATH]; FILE *f = NULL;
    PutBytes(0x42AB0B, "E870C9FEFF83C42433F685FF7E"), PutBytes(0x42AC62, "E819C8FEFF83C42433F685FF7E"), PutBytes(0x42AD2D, "E84EC7FEFF83C42433F685FF7E");
    PutBytes(0x417979, "E802FBFFFF83C42433F685FF7E"), PutBytes(0x417A7E, "E8FDF9FFFF8B44243883C42433F685C07E");
    PutBytes(0x402E12, "E859FEFFFFE864480100A1947D6E00"), PutBytes(0x402E29, "FF51388BF0E89D0212004850");
    sprintf_s(p, sizeof p, "%s\\d3d9.dll", g_tdir);
    if (!fopen_s(&f, p, "wb") && f) fclose(f);
    sprintf_s(g_dir, sizeof g_dir, "%s\\", g_tdir), sprintf_s(g_texDir, sizeof g_texDir, "%s\\textures", g_tdir);
    g_texPack = 1, g_texPool = 1;
    TexPackInstall();
    CK(g_tpInstalled, "the five loader hooks are in");
    CK(g_texPool == 1, "dgVoodoo2 beside the game: Pool=1 counts");
    CK(M(0x402E18) == (DWORD)(ULONG_PTR)TpBeforeReset - 0x402E1C && M(0x402E2F) == (DWORD)(ULONG_PTR)hkTexAfterReset - 0x402E33, "both reset hooks are in");
}

// ---------------------------------------------------------------- 2
static void TestRefused(void)
{
    int pool, n, calls, i;
    for (pool = 0; pool < 2; ++pool) {
        Fresh(pool), Room(), calls = g_call;
        CK(Count(2) == NFILE && Count(1) == NREC - NFILE, "pool %d: whole: %d of file, %d own", pool, Count(2), Count(1));
        CK(Alive(0) == (pool ? NFILE : 0) && Alive(2) == 0, "pool %d: %d DEFAULT, %d staging left", pool, Alive(0), Alive(2));
        for (n = 1; n <= calls; ++n) {
            int none = 0, bad = 0;
            Fresh(pool), g_failAt = n, Room();
            for (i = 0; i < NREC; ++i) { const int s = Shows(i); none += s == 0; if (s < 0) ++bad; }
            // the call refused may be one of the game's own creation of a picture without a file: that one is the game's business
            if (bad && n > calls - 3 * (NREC - NFILE)) bad = 0, SLOT(NREC - 1);
            CK(!none && !bad, "pool %d, call %d of %d refused: %d without a texture, %d bad", pool, n, calls, none, bad);
            Leave(), CK(Alive(-1) == 0, "pool %d, call %d: %d left over", pool, n, Alive(-1));
        }
        Fresh(pool), g_failDefault = 1, Room();  // video memory full: every DEFAULT one refused
        CK(Count(2) == NFILE && !Alive(0), "pool %d, DEFAULT always refused: %d MANAGED", pool, Count(2));
    }
    // a refusal is not the file's fault: the next load takes it again
    Fresh(0), g_failAt = 1, Get(0), CK(Shows(0) == 1, "refused: the game's own (%d)", Shows(0)), Leave(), Quiet(), Get(0), CK(Shows(0) == 2, "the next load: the file (%d)", Shows(0));
#ifndef POOL_BASE
    // (Codex pass 2, F-01) nor is a file that cannot be opened or read for a moment: another program has it whole, or a part of it
    for (n = 0; n < 2; ++n) {
        char p[MAX_PATH]; HANDLE f;
        sprintf_s(p, sizeof p, "%s\\textures\\%016I64x.dds", g_tdir, g_key[0]);
        Fresh(0), f = CreateFileA(p, GENERIC_READ | GENERIC_WRITE, n ? FILE_SHARE_READ | FILE_SHARE_WRITE : 0, NULL, OPEN_EXISTING, 0, NULL);
        CK(f != INVALID_HANDLE_VALUE && (!n || LockFile(f, 4096, 0, 64, 0)), "the file could not be held (%d)", n);
        Get(0), CK(Shows(0) == 1, "held (%d): the game's own (%d)", n, Shows(0));
        CloseHandle(f), Leave(), Get(0), CK(Shows(0) == 2, "held (%d), then free: the file at the next load (%d)", n, Shows(0));
    }
#endif
}

// ---------------------------------------------------------------- 3
static void Mixed(void)  // records 0, 2, 4 DEFAULT, 1, 3, 5 MANAGED replacements
{
    int i;
    for (i = 0; i < NREC; ++i) g_failDefault = i & 1, Get(i);
    Quiet();
}
static void Move(int i)  // the game moves a file: the record elsewhere, the list's slot with it (0x417330 / 0x416540)
{
    BYTE *to = g_rec[i] + 0x80000; TpNode *n = TpMapFind(i & 1 ? TP_MAP_B : TP_MAP_A, SLOT(i));
    memcpy(to, g_rec[i], 0x4000), memset(g_rec[i], 0xEE, 0x4000), g_rec[i] = to, n->val = (void **)(to + 0x1C);
}
static void TestReset(void)
{
    int n, calls, i;
    Tex *was;
    Fresh(1), Mixed(), CK(Alive(0) == 3 && Count(2) == NFILE, "mixed: %d DEFAULT, %d files", Alive(0), Count(2));
    was = SLOT(0), Move(2), Reset(0);
    CK(Count(2) == NFILE && Count(1) == NREC - NFILE && Alive(0) == 3 && SLOT(0) == was, "after a reset: %d files, %d own, %d DEFAULT", Count(2), Count(1), Alive(0));
    Fresh(1), Room(), g_call = 0, Reset(0), calls = g_call, CK(Count(2) == NFILE, "all DEFAULT: %d files", Count(2));
    for (n = 1; n <= calls; ++n) {
        Fresh(1), Room(), g_call = 0, g_failAt = n, Reset(0);
        for (i = 0; i < NREC; ++i) CK(Shows(i) >= 0, "refill call %d of %d refused: record %d is bad", n, calls, i);
        Quiet(), Room(), CK(!Count(0) && !Count(-1), "refill call %d: %d none, %d bad at the next use", n, Count(0), Count(-1));
    }
    Fresh(1), Room(), g_failAll = 1, Reset(0), Quiet();  // nothing at all can be made: no empty picture stays, the next use makes them
    CK(!Count(-1), "all refused: %d bad", Count(-1)), Room(), CK(Count(2) == NFILE, "all refused, then the next use: %d files", Count(2));
}

// ---------------------------------------------------------------- 4
#define LOST ((HRESULT)0x88760868)
#define INVAL ((HRESULT)0x8876086C)
static void TestFail(void)
{
    int k;
    Fresh(1), Mixed();
    for (k = 0; k < 5; ++k) { g_call = 0, Reset(LOST); CK(Alive(1) == 5 && Alive(0) == 3 && !g_call, "lost again, try %d: %d MANAGED, %d DEFAULT, %d calls", k, Alive(1), Alive(0), g_call); }
    Reset(0), CK(Count(2) == NFILE && g_texPool == 1, "the Reset that works: %d files, pool %d", Count(2), g_texPool);
    Fresh(1), Room(), Reset(INVAL);
    CK(!Alive(0), "any other failure: %d DEFAULT left", Alive(0)), CK(Count(1) == NREC, "the game's own pictures: %d", Count(1)), CK(g_texPool == 0, "Pool off");
    Reset(INVAL), Reset(0), CK(Count(1) == NREC, "and then a Reset that works: %d", Count(1));
    Leave(), Room(), CK(Count(2) == NFILE && !Alive(0), "the next load: %d files, MANAGED", Count(2));
    Fresh(1), Room(), g_failAll = 1, Reset(INVAL), Quiet();
    CK(!Alive(0) && !Count(-1), "nothing can be made: %d DEFAULT left, %d bad", Alive(0), Count(-1)), Reset(0), Room(), CK(!Count(0) && !Count(-1), "the next use makes them");
}

// ---------------------------------------------------------------- 5
#ifndef POOL_BASE
static int PresentAll(int what) { int i, n = 0; for (i = 0; i < NFILE; ++i) n += Shows(i) == what; return n; }
static void NetOff(void) { g_tpNetOpen = 0; }
static void TestNet(void)
{
    const size_t MB = 1u << 20, c0 = 349552, c1 = 87408, c2 = 21872;  // a file's bytes from level 0 / 1 / 2 on
    int pool, w;
    LARGE_INTEGER q0, q1, qf;
    void **hold;
    CK(g_tpNetMB == -1, "the key is absent: %d", g_tpNetMB);
    for (pool = 0; pool < 2; ++pool) for (w = 0; w < 4; ++w) {  // RESERVE: these files are small ones: 140 MB in one piece (LIVE3101) do, 130 not for Pool=0 beside dgVoodoo2
        g_texDgv = w & 1, Fresh(pool), NetOff(), g_free1 = (w < 2 ? 140 : 130) * MB, Room();
        CK(PresentAll(w == 3 && !pool ? 1 : 2) == NFILE, "pool %d, dgVoodoo2 %d, %d MB free: %d whole, %d the game's own", pool, w & 1, w < 2 ? 140 : 130, PresentAll(2), PresentAll(1));
    }
    g_texDgv = 0, NetOff(), memset(&g_tpNetB, 0, sizeof g_tpNetB), g_tpNetHalf = g_tpNetQuarter = g_tpNetStock = 0;
    g_tpNetMB = 1;
    for (pool = 0; pool < 2; ++pool) {
        Fresh(pool), NetOff(), g_free1 = 64 * MB, g_walks = 0, Room();
        CK(PresentAll(2) == NFILE && g_walks == 1, "pool %d, room: %d whole, %d walk(s)", pool, PresentAll(2), g_walks);
        Fresh(pool), NetOff(), g_free1 = MB + 2 * c0, g_walks = 0, Room(), CK(PresentAll(2) == NFILE && g_walks > 1 && g_walks <= NFILE, "pool %d, just enough: %d whole, %d walks", pool, PresentAll(2), g_walks);
        Fresh(pool), NetOff(), g_free1 = MB + 2 * c0 - 1, Room(), CK(PresentAll(3) == NFILE, "pool %d, a byte short: %d at half size", pool, PresentAll(3));
        CK(g_tpNetB.half == NFILE && !g_tpNetB.quarter && !g_tpNetB.stock, "counted: %lu / %lu / %lu", g_tpNetB.half, g_tpNetB.quarter, g_tpNetB.stock);
        if (pool) { g_free1 = 64 * MB, Reset(0); CK(PresentAll(3) == NFILE && Alive(0) == NFILE, "a reset keeps the half size: %d", PresentAll(3)); g_free1 = MB + 2 * c1 - 1, Reset(0); CK(PresentAll(4) == NFILE && !Alive(0), "a refill with less room: %d at a quarter", PresentAll(4)); }
        g_tpNetB.half = g_tpNetB.quarter = g_tpNetB.stock = 0;
        Fresh(pool), NetOff(), g_free1 = MB + 2 * c1 - 1, Room(), CK(PresentAll(4) == NFILE && g_tpNetB.quarter == NFILE, "pool %d: %d at a quarter", pool, PresentAll(4));
        g_tpNetB.half = g_tpNetB.quarter = g_tpNetB.stock = 0;
        Fresh(pool), NetOff(), g_free1 = MB + 2 * c2 - 1, Room(), CK(PresentAll(1) == NFILE && g_tpNetB.stock == NFILE, "pool %d: %d the game's own", pool, PresentAll(1));
        if (pool) { Fresh(1), NetOff(), g_free1 = 64 * MB, Room(), g_free1 = MB, Reset(0); CK(PresentAll(1) == NFILE, "a refill with no room: %d the game's own", PresentAll(1)); }
        // no room is no fault of the file: whole again at the next load
        Leave(), NetOff(), g_free1 = 64 * MB, Room(), CK(PresentAll(2) == NFILE, "room again: %d whole", PresentAll(2));
        // the line: once a room, when the loads are over
        g_tpNetB.half = 3, g_tpNetB.said = 0, g_tpNetB.room = M(0xFD5A90) << 16 | (M(0xFD5A94) & 0xFFFF), g_tpNetOpen = 1, g_tpNetLast = GetTickCount(), TpNetFrameEnd(), CK(!g_tpNetB.said, "not while it loads");
        g_tpNetLast -= 2000, TpNetFrameEnd(), CK(g_tpNetB.said && !g_tpNetOpen && !g_tpNetB.half, "said once");
        // off
        g_tpNetMB = 0, Fresh(pool), NetOff(), g_free1 = 0, g_walks = 0, Room(), CK(PresentAll(2) == NFILE && !g_walks, "KeepFreeMB=0: %d whole, %d walks", PresentAll(2), g_walks), g_tpNetMB = 1;
    }
    // a file without smaller levels: whole or the game's own
    Fresh(1), WriteDds(0, FW, 1), NetOff(), g_free1 = MB + 2 * c1, Get(0), CK(Shows(0) == 1, "one level, little room: %d", Shows(0)), WriteDds(0, FW, 10);
    { // every byte as in the file while there is room; from the second level on when not
        BYTE *a = NULL, *b = NULL; TpDds ta, tb; TpAsk k; char why[160];
        memset(&k, 0, sizeof k), k.stockW = k.stockH = SW, NetOff(), g_free1 = 64 * MB;
        CK(TpLoadFile(g_key[1], &a, &ta, why, sizeof why) && TpLoadFileAsk(g_key[1], &b, &tb, why, sizeof why, &k) && !memcmp(&ta, &tb, sizeof ta) && !memcmp(a, b, 128 + c0), "the same bytes");
        VirtualFree(b, 0, MEM_RELEASE), NetOff(), g_free1 = MB + 2 * c1;
        CK(TpLoadFileAsk(g_key[1], &b, &tb, why, sizeof why, &k) && tb.w == FW / 2 && tb.levels == 9 && !memcmp(a + ta.off[1], b + tb.off[0], c1), "from the second level on");
        VirtualFree(a, 0, MEM_RELEASE), VirtualFree(b, 0, MEM_RELEASE);
    }
    // the cost of a real walk, with 6000 blocks more in the way
    hold = (void **)malloc(6000 * sizeof *hold);
    for (w = 0; w < 6000; ++w) hold[w] = VirtualAlloc(NULL, 65536, MEM_RESERVE, PAGE_NOACCESS);
    for (w = 0; w < 6000; w += 2) VirtualFree(hold[w], 0, MEM_RELEASE);
    QueryPerformanceFrequency(&qf), QueryPerformanceCounter(&q0);
    for (w = 0; w < 50; ++w) g_free1 = TpNetWalk();
    QueryPerformanceCounter(&q1);
    { MEMORY_BASIC_INFORMATION mi; const BYTE *p = NULL; int r = 0; void *v; while (VirtualQuery(p, &mi, sizeof mi) && (const BYTE *)mi.BaseAddress + mi.RegionSize > p) p = (const BYTE *)mi.BaseAddress + mi.RegionSize, ++r;
      printf("a walk over %d regions: %.2f ms, largest free block %.0f MB\n", r, 1000.0 * (double)(q1.QuadPart - q0.QuadPart) / 50.0 / (double)qf.QuadPart, (double)g_free1 / 1048576.0);
      v = VirtualAlloc(NULL, g_free1, MEM_RESERVE, PAGE_NOACCESS), CK(v != NULL, "a block of that size can be had"), VirtualFree(v, 0, MEM_RELEASE);
      v = VirtualAlloc(NULL, g_free1 + 65536, MEM_RESERVE, PAGE_NOACCESS), CK(v == NULL, "and none larger"); }
}
#endif

int main(int argc, char **argv)
{
    int k;
    if (argc < 2 || strcmp(argv[1], "child")) {
        int tries;
        for (tries = 0; tries < 20; ++tries) {
            char exe[MAX_PATH], cmd[MAX_PATH + 32]; STARTUPINFOA si = { sizeof si }; PROCESS_INFORMATION pi; DWORD rc = 1; void *m;
            GetModuleFileNameA(NULL, exe, sizeof exe), sprintf_s(cmd, sizeof cmd, "\"%s\" child", exe);
            if (!CreateProcessA(exe, cmd, NULL, NULL, TRUE, CREATE_SUSPENDED, NULL, NULL, &si, &pi)) return printf("cannot start myself\n"), 1;
            m = VirtualAllocEx(pi.hProcess, (void *)0x400000, 0x1000000, MEM_RESERVE | MEM_COMMIT, PAGE_EXECUTE_READWRITE);
            if (!m) { TerminateProcess(pi.hProcess, 9), CloseHandle(pi.hThread), CloseHandle(pi.hProcess); continue; }
            ResumeThread(pi.hThread);
            if (WaitForSingleObject(pi.hProcess, 120000) == WAIT_TIMEOUT) TerminateProcess(pi.hProcess, 8);
            GetExitCodeProcess(pi.hProcess, &rc), CloseHandle(pi.hThread), CloseHandle(pi.hProcess);
            return (int)rc;
        }
        return printf("the block at 0x400000 is not free\n"), 1;
    }
    setvbuf(stdout, NULL, _IONBF, 0);
    memset((void *)0x401000, 0xC3, 0x1BE000);
    strcpy_s(g_iniPath, sizeof g_iniPath, "X:\\none\\SH4Refined.ini");
    GetFullPathNameA("out\\texpool_tmp", sizeof g_tdir, g_tdir, NULL);
    CreateDirectoryA(g_tdir, NULL);
    { char p[MAX_PATH]; sprintf_s(p, sizeof p, "%s\\textures", g_tdir), CreateDirectoryA(p, NULL); }
    g_texVt[1] = XAdd, g_texVt[2] = XRel, g_texVt[13] = XLevels, g_texVt[14] = XDesc, g_texVt[16] = XLock, g_texVt[17] = XUnlock;
    g_devVt[3] = DCoop, g_devVt[20] = DCreate, g_devVt[29] = DUpdate;
    MapInit(0, TP_MAP_A), MapInit(1, TP_MAP_B), M(0x6E7D94) = (DWORD)(ULONG_PTR)&g_dev;
    Jump(0x417480, T_Create), Jump(0x416B80, T_Ins), Jump(0x416C60, T_Erase), Jump(0x417680, T_Release);
    Recs();
    for (k = 0; k < NFILE; ++k) WriteDds(k, FW, 10);
    TestInstall();
    TestRefused();
    TestReset();
    TestFail();
#ifndef POOL_BASE
    TestNet();
#endif
    Fresh(0);
    printf("texpool_host_test: %d checks, %d bad\n", g_n, g_bad);
    return g_bad != 0;
}
