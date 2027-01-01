// v4.1.0 SPOTS: native test of src\spots.inc (test\build_spots_host_test.cmd) on the game's OWN draw loop, as dark_host_test.c, whose stand-ins, device and
// loading of the stock exe it takes over: 0x424830 draws a real room of the game with our two calls in it; the Studio's real spot files lie in packs of
// a folder of the test. Real: spots.inc, spots_sim.h, dark.inc with dark_mesh.inc, the .dds reading. Stand-ins: the packs' list, the texture's making, See Through Walls' answer.
#define main DarkHostMain
#include "dark_host_test.c"
#undef main
#include "../src/texpack_core.h"
#define DATA_ "data"
#define STUDIO "spots_test_files"
#define LOOSE "spots_test_files"

// ---- what the mod gives spots.inc
typedef HRESULT(STDMETHODCALLTYPE *Release_t)(void *);
#define VT_RELEASE 2
typedef HRESULT(STDMETHODCALLTYPE *SpSetRS_t)(void *, DWORD, DWORD);
typedef HRESULT(STDMETHODCALLTYPE *SpGetRS_t)(void *, DWORD, DWORD *);
typedef HRESULT(STDMETHODCALLTYPE *SpGetTex_t)(void *, DWORD, void **);
typedef HRESULT(STDMETHODCALLTYPE *SpSetTex_t)(void *, DWORD, void *);
typedef HRESULT(STDMETHODCALLTYPE *SpSetTSS_t)(void *, DWORD, DWORD, DWORD);
typedef HRESULT(STDMETHODCALLTYPE *SpGetTSS_t)(void *, DWORD, DWORD, DWORD *);
typedef HRESULT(STDMETHODCALLTYPE *StwDip_t)(void *, DWORD, UINT, UINT, UINT, UINT);
enum { SPV_SETRS = 50, SPV_GETRS = 51, SPV_GETTEX = 60, SPV_SETTEX = 61, SPV_GETTSS = 62, SPV_SETTSS = 63, STWV_DIP = 71 };
#define STW_SETRS(d, s, v) (((SpSetRS_t)VT(d, SPV_SETRS))(d, s, v))
#define STW_GETRS(d, s, v) (((SpGetRS_t)VT(d, SPV_GETRS))(d, s, v))
#define CU_LAYER_MAX 9
static struct { char name[64], dir[MAX_PATH]; } g_cuLayer[CU_LAYER_MAX];
static int g_cuLayerN, g_cuLooseOff = 1, g_cuEnabled = 1, g_cuInitDone = 1, g_dofHfGameHeld, g_iniFallback, g_iniOn = 1;
static char g_dir[MAX_PATH] = "";
static const void *g_stwOuter[2];
static int g_gone, g_goneAsks, g_room4;
static int StwTrisGone(const BYTE *part, const int *ord, int k) { (void)part; ++g_goneAsks; T(k > 0 && ord[0] >= 0, "asked with its triangles"); return g_gone; }
static int CuJoin(char *o, size_t c, const char *a, const char *b) { if (strlen(a) + strlen(b) + 2 > c) return o[0] = 0; sprintf_s(o, c, "%s\\%s", a, b); return 1; }
static const char *CuRel(const char *p) { return p; }
static unsigned long long g_budget, g_budgetMax = 1ull << 40;
static int CuBudgetTake(unsigned long long b, int w) { (void)w; if (g_budget + b > g_budgetMax) return 0; g_budget += b; return 1; }
static void CuBudgetGive(unsigned long long b, int w) { (void)w; g_budget -= b; }
static size_t g_free = 1u << 30;
static size_t TpNetWalk(void) { return g_free; }
#define TP_NET_WALK TpNetWalk
static int TpNetLowMB(void) { return 64; }
static HANDLE U8CreateFile(const char *p, DWORD a, DWORD s, DWORD d, DWORD f) { return CreateFileA(p, a, s, NULL, d, f, NULL); }
static BOOL U8GetAttrEx(const char *p, WIN32_FILE_ATTRIBUTE_DATA *a) { return GetFileAttributesExA(p, GetFileExInfoStandard, a); }
static DWORD U8GetAttr(const char *p) { return GetFileAttributesA(p); }
static int TpLoadPath(const char *path, LONGLONG cap, int swz, BYTE **out, TpDds *t, char *why, size_t whyN, int *hard, void *ask)
{
    unsigned len;
    BYTE *b = Load(path, &len);
    const char *e;
    (void)swz, (void)hard, (void)ask;
    if (!b || len > cap) { sprintf_s(why, whyN, "cannot open the file"); return 0; }
    *out = (BYTE *)VirtualAlloc(NULL, len, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE), memcpy(*out, b, len), free(b);
    if ((e = TpDdsParse(*out, len, t)) != NULL) { sprintf_s(why, whyN, "%s", e), VirtualFree(*out, 0, MEM_RELEASE); return 0; }
    return 1;
}
typedef struct { void **vt; int refs; DWORD sum; } Tex;
static void *g_texVt[4];
static Tex g_texs[4000], g_wallTex = { g_texVt, 1 };
static int g_texs_, g_texAlive;
static HRESULT __stdcall XRef(Tex *t) { return ++t->refs; }
static HRESULT __stdcall XRel(Tex *t) { T(t->refs > 0, "a picture given back too often"); if (!--t->refs && t != &g_wallTex) --g_texAlive; return t->refs; }
static void *TpFileManaged(void *dev, const BYTE *b, const TpDds *t)
{
    Tex *const x = &g_texs[g_texs_++];
    T(dev == DEV, "this device");
    x->vt = g_texVt, x->refs = 1, x->sum = Sum(2166136261u, b + t->off[0], t->size[0]), ++g_texAlive;
    return x;
}
static int IniInt(const char *s, const char *k) { T(!strcmp(s, "Textures") && !strcmp(k, "PaintedSpots"), "%s %s", s, k); return g_iniOn; }
static UINT IniIntA(const char *s, const char *k, int d, const char *p) { (void)d, (void)p; return (UINT)IniInt(s, k); }
#define GetPrivateProfileIntA IniIntA
static struct { TpKey key; const BYTE *b; TpDds t; } g_ov;  // the live preview's poked picture (poke.inc's overlay)
static int TpkOvGet(TpKey k, const BYTE **b, TpDds *t) { if (!g_ov.b || g_ov.key != k) return 0; *b = g_ov.b, *t = g_ov.t; return 1; }
#include "../src/spots.inc"

// ---- the device: its states are kept; what stands at each draw
static DWORD g_rs[256], g_ts[64];
static Tex *g_t0 = &g_wallTex;
static UINT g_st1;
typedef struct { DWORD u, v, cull, test, func, vs; Tex *t; Buf *vb, *ib, *nb; UINT nv, prims; } At;
static At g_at[600];
static int g_ats, g_refuse, g_refused;
static HRESULT __stdcall ERs(void *d, DWORD s, DWORD v) { g_rs[s & 255] = v; return D3(d, s, v); }
static HRESULT __stdcall EGetRs(void *d, DWORD s, DWORD *v) { (void)d; *v = g_rs[s & 255]; return 0; }
static HRESULT __stdcall ETss(void *d, DWORD s, DWORD t, DWORD v) { if (!s) g_ts[t & 63] = v; return DTss(d, s, t, v); }
static HRESULT __stdcall EGetTss(void *d, DWORD s, DWORD t, DWORD *v) { (void)d, (void)s; *v = g_ts[t & 63]; return 0; }
static HRESULT __stdcall ETex(void *d, DWORD s, void *t) { if (!s) g_t0 = (Tex *)t; return DTex(d, s, t); }
static HRESULT __stdcall EGetTex(void *d, DWORD s, void **t) { (void)d, (void)s; *t = g_t0; if (g_t0) XRef(g_t0); return 0; }
static HRESULT __stdcall EDip(void *d, DWORD prim, UINT mn, UINT nv, UINT st, UINT cnt)
{
    At *const a = &g_at[g_ats < 599 ? g_ats++ : 599];
    a->u = g_ts[13], a->v = g_ts[14], a->cull = g_rs[22], a->test = g_rs[15], a->func = g_rs[25], a->vs = g_vs, a->t = g_t0, a->vb = g_vb, a->ib = g_ib, a->nb = g_nb, a->nv = nv, a->prims = cnt;
    T(prim == 5 && nv * 24 <= g_vb->size && 2 * (cnt + 2) <= g_ib->size, "within its buffers: %u corners of %u bytes, %u triangles of %u bytes", nv, g_vb->size, cnt, g_ib->size);
    if (g_refuse && g_t0 != &g_wallTex) { ++g_refused; return E_FAIL; }
    return DDip(d, prim, mn, nv, st, cnt);
}
// ---- packs in a folder of the test
static char g_work[MAX_PATH];
static const char *g_from = STUDIO;
static void Copy(const char *pack, const char *file, const char *as)
{
    char a[MAX_PATH], b[MAX_PATH];
    sprintf_s(b, sizeof b, "%s\\%s", g_work, pack), CreateDirectoryA(b, NULL), strcat_s(b, sizeof b, "\\spots"), CreateDirectoryA(b, NULL);
    sprintf_s(a, sizeof a, "%s\\%s", g_from, file), strcat_s(b, sizeof b, "\\"), strcat_s(b, sizeof b, as);
    T(CopyFileA(a, b, FALSE), "copy %s", b);
}
static void Clean(const char *pack)
{
    char p[MAX_PATH], q[MAX_PATH];
    WIN32_FIND_DATAA fd;
    HANDLE h;
    sprintf_s(p, sizeof p, "%s\\%s\\spots\\*", g_work, pack);
    if ((h = FindFirstFileA(p, &fd)) != INVALID_HANDLE_VALUE) { do { sprintf_s(q, sizeof q, "%s\\%s\\spots\\%s", g_work, pack, fd.cFileName), DeleteFileA(q); } while (FindNextFileA(h, &fd)); FindClose(h); }
    sprintf_s(q, sizeof q, "%s\\%s\\spots", g_work, pack), RemoveDirectoryA(q), sprintf_s(q, sizeof q, "%s\\%s", g_work, pack), RemoveDirectoryA(q);
}
static void Layers(int k, const char *a, const char *b)
{
    strcpy_s(g_cuLayer[0].dir, MAX_PATH, g_work), g_cuLayerN = 1 + k;
    if (k > 0) sprintf_s(g_cuLayer[1].dir, MAX_PATH, "%s\\%s", g_work, a);
    if (k > 1) sprintf_s(g_cuLayer[2].dir, MAX_PATH, "%s\\%s", g_work, b);
    SpotRescan();
}
// ---- a room as the game holds it: its file in the cache
static BYTE *g_file;
static unsigned g_len;
static void Room(const char *bank, int stage, int room, int entry, int lit)
{
    char p[MAX_PATH], name[40];
    SpotCached *const c = (SpotCached *)(ULONG_PTR)0x13D1BF0;
    int i;
    sprintf_s(p, sizeof p, DATA_ "\\%s.bin", bank), sprintf_s(name, sizeof name, "%s.bin", bank);
    g_file = Load(p, &g_len);
    T(g_file != NULL, "%s", p);
    for (i = 0; i < 729 && _stricmp(SPOT_NAMES[i].name, name); ++i) {}
    T(i < 729 && SPOT_NAMES[i].size == g_len, "%s in the game's list of files", name);
    memset(c, 0, 128 * sizeof *c), c[7].id = 0xF000F000u | (DWORD)i, c[7].addr = g_file, c[7].size = g_len;
    g_room = g_file + ((DWORD *)g_file)[1 + entry], g_door = NULL;
    T(DsI(g_room) == (int)DS_MAGIC, "%s part %d is a model", bank, entry);
    M(0xFD6C5C) = (DWORD)(ULONG_PTR)g_room, M(0xFD5A90) = (DWORD)stage, M(0xFD5A94) = (DWORD)room, M(0xFD6C78) = 1, M(0x12F6D70) = 0;
    g_lit = lit, M(0xF28EF0) = 0, M(0xED8610) = lit != 0;
}
static BYTE *Second(const char *bank, int entry)  // v4.5.0 SECOND: a second file beside it, its model drawn with the room ([FD6C70]; the place g_door of the test's picture)
{
    char p[MAX_PATH], name[40];
    SpotCached *const c = (SpotCached *)(ULONG_PTR)0x13D1BF0;
    unsigned len;
    BYTE *f;
    int i;
    sprintf_s(p, sizeof p, DATA_ "\\%s.bin", bank), sprintf_s(name, sizeof name, "%s.bin", bank);
    f = Load(p, &len);
    T(f != NULL, "%s", p);
    for (i = 0; i < 729 && _stricmp(SPOT_NAMES[i].name, name); ++i) {}
    T(i < 729 && SPOT_NAMES[i].size == len, "%s in the game's list of files", name);
    c[9].id = 0xF000F000u | (DWORD)i, c[9].addr = f, c[9].size = len, g_door = f + ((DWORD *)f)[1 + entry], M(0xFD6C70) = (DWORD)(ULONG_PTR)g_door;
    T(DsI(g_door) == (int)DS_MAGIC, "%s part %d is a model", bank, entry);
    return f;
}
static int PicturesFor(const char *pack, const char *spot)  // every record of this file gets a picture (always the same one); how many records
{
    char p[MAX_PATH], as[40];
    unsigned len, i, k;
    BYTE *f;
    sprintf_s(p, sizeof p, "%s\\%s\\spots\\%s", g_work, pack, spot), f = Load(p, &len);
    T(f != NULL, "%s", p);
    for (i = 0, k = SptRecs(f); i < k; ++i) { SptRec r; SptRecAt(f, i, &r), sprintf_s(as, sizeof as, "%016llx.dds", r.key), Copy(pack, "5b079000000019f1.dds", as); }
    free(f);
    return (int)k;
}
static int Stock(void) { return !memcmp((void *)0x42490E, kSpotSite[0].b, 5) && !memcmp((void *)0x424915, kSpotSite[1].b, 5) && !g_stwOuter[0] && !g_stwOuter[1]; }
static void Frame(void) { g_ats = 0, Picture(), SpotFrameEnd(); }
static int Ours(const At *a) { int i; for (i = 0; i < g_spot.n; ++i) if (g_spot.part[i].vb == a->vb) return i + 1; return 0; }
static int Which(const At *a)  // the spot of a draw, also when the Darkness's finer copy of it stands on the device
{
    int i, j;
    for (i = 0; i < g_spot.n; ++i) {
        if (g_spot.part[i].vb == a->vb) return i;
        for (j = 0; j < g_drm.n; ++j) if (g_drm.part[j].part == g_spot.part[i].part && g_drm.part[j].vb == a->vb) return i;
    }
    T(0, "a draw with a picture of ours that is no spot");
    return 0;
}
static At g_was[600];
static int g_wasN;
static void Refer(void) { memcpy(g_was, g_at, sizeof g_was), g_wasN = g_ats; }
static int Behind(const char *what, int lit)  // the picture against the one without spots: the game's own draws are the same, each spot stands right behind its wall; how many
{
    int i, k = 0, s = 0, last = 0;
    for (i = 0; i < g_ats; ++i) {
        const int o = Ours(&g_at[i]);
        const At *const a = &g_at[i], *const w = &g_was[k ? k - 1 : 0];
        if (!o) { T(k < g_wasN && a->ib == g_was[k].ib && a->t == &g_wallTex && a->u == g_was[k].u && a->v == g_was[k].v && a->cull == g_was[k].cull && a->test == g_was[k].test && a->vs == g_was[k].vs, "%s: draw %d is the game's own", what, k), ++k, last = 0; continue; }
        ++s;
        T(a->u == 3 && a->v == 3 && a->t != &g_wallTex && a->t->refs >= 1, "%s: clamp, and its own picture", what);
        T(a->vs == w->vs && a->cull == w->cull, "%s: the wall's shader (%lu, %lu) and turning", what, a->vs, w->vs);
        T(a->test && a->func == 5, "%s: the empty border is cut out", what);
        T(k && *(DWORD *)(g_spot.part[o - 1].wall + DsI(g_spot.part[o - 1].wall + 8) + 0x1C) == (DWORD)(ULONG_PTR)w->ib, "%s: right behind its wall", what);
        T(!lit || !g_spot.part[o - 1].nb || a->nb == g_spot.part[o - 1].nb, "%s: its own normals", what);
        T(o > last, "%s: in their order", what), last = o;
    }
    T(k == g_wasN, "%s: %d of the game's %d draws", what, k, g_wasN);
    T(g_t0 == &g_wallTex && g_wallTex.refs == 1 && !g_rs[15], "%s: everything went back (%d)", what, g_wallTex.refs);
    return s;
}
static void Gone(const char *what, int bufs)  // nothing of ours is left
{
    T(Stock() && !g_spot.n && !g_spot.files && !g_texAlive && !g_budget && g_bufN - g_released == bufs, "%s: %d buffers more, %d pictures, %llu bytes", what, g_bufN - g_released - bufs, g_texAlive, g_budget);
}
int main(void)
{
    static const BYTE ret0[] = { 0x31, 0xC0, 0x31, 0xD2, 0xC3 };
    unsigned len, i;
    int k, bufs, s;
    DWORD sum;
    BYTE *exe = Load("sh4.exe", &len), *old;
    if ((ULONG_PTR)g_arena > 0x400000 || (ULONG_PTR)g_arena + sizeof g_arena < 0x13E0000) { printf("FAIL: the block for the game lies at %p\n", (void *)g_arena); return 1; }
    g_arena[0] = 1;
    if (!exe) { printf("FAIL: the stock exe is not there\n"); return 1; }
    {
        const unsigned pe = *(unsigned *)(exe + 0x3C), ns = *(unsigned short *)(exe + pe + 6), oh = *(unsigned short *)(exe + pe + 20);
        for (i = 0; i < ns; ++i) {
            const unsigned *q = (const unsigned *)(exe + pe + 24 + oh + 40 * i + 8);
            memcpy((void *)(ULONG_PTR)(0x400000 + q[1]), exe + q[3], q[2] < q[0] || !q[0] ? q[2] : q[0]);
        }
    }
    memcpy((void *)0x4232B0, ret0, 5), memcpy((void *)0x422E40, ret0, 5), memcpy((void *)0x423210, ret0, 5), memcpy((void *)0x416B80, "\xC2\x08\x00", 3);
    ((void(__cdecl *)(void))0x402400)();
    for (i = 0; i < 100; ++i) g_devVt[i] = (void *)DTrap;
    for (i = 0; i < 20; ++i) g_bufVt[i] = (void *)DTrap;
    g_devVt[3] = DCoop, g_devVt[23] = DMakeVb, g_devVt[24] = DMakeVb, g_devVt[50] = ERs, g_devVt[51] = EGetRs, g_devVt[60] = EGetTex, g_devVt[61] = ETex, g_devVt[62] = EGetTss, g_devVt[63] = ETss, g_devVt[71] = EDip, g_devVt[75] = DMakeVs;
    g_devVt[76] = DVs, g_devVt[77] = DGetVs, g_devVt[78] = DDelVs, g_devVt[79] = DVsc, g_devVt[83] = DStream, g_devVt[85] = DIdx;
    g_bufVt[2] = BRelease, g_bufVt[11] = BLock, g_bufVt[12] = BUnlock, g_devObj.vt = g_devVt, DEV = &g_devObj, g_texVt[1] = XRef, g_texVt[2] = XRel;
    g_out = (float *)malloc(12 * OUT_MAX), g_refOut = (float *)malloc(12 * OUT_MAX);
    ((void(__cdecl *)(void))0x4050D0)();
    sprintf_s(g_work, sizeof g_work, "%s", "spots_host"), CreateDirectoryA(g_work, NULL);
    Clean("a"), Clean("b");
    g_ini[0] = 0, DrkInstall(), SpotReadIni(1), g_shade = 0;
    T(!g_spotOff && !g_pokes && Stock() && g_drmSpot, "the game is known, nothing is patched: %s", g_last);

    // 1. no file: not a byte, not a call
    Room("rl00a", 1, 1, 0, 0), Layers(1, "a", NULL), Frame(), Frame(), Frame();
    T(g_spot.have && !g_spot.files && Stock() && !g_pokes && !g_logs, "a room without spots: nothing patched, nothing said");
    Refer(), g_refN = g_calls, memcpy(g_ref, g_call, sizeof g_ref), bufs = g_bufN - g_released;
    T(g_wasN > 20, "the game drew its room: %d parts", g_wasN);
    // 2. the Studio's file in a pack; the room is read again
    Copy("a", "rl00a.spot", "rl00a.spot"), Copy("a", "5b079000000019f1.dds", "5b079000000019f1.dds");
    for (i = 0, s = 0; i < 1; ++i) { WIN32_FIND_DATAA fd; HANDLE h = FindFirstFileA(STUDIO "\\*.dds", &fd); do { Copy("a", fd.cFileName, fd.cFileName); } while (FindNextFileA(h, &fd)); FindClose(h); }
    Frame(), Frame(), T(!g_spot.files, "not before the room is read again");
    sum = Sum(2166136261u, g_file, g_len);
    M(0xFD6C78) = 0, SpotFrameEnd(), M(0xFD6C78) = 1, SpotFrameEnd();
    T(g_spot.files == 1 && g_spot.n == 4 && g_spot.texN == 3 && g_texAlive == 3 && !Stock() && SpotSiteOurs(0) && SpotSiteOurs(1), "%d file(s), %d parts, %d pictures; %s", g_spot.files, g_spot.n, g_spot.texN, g_last);
    printf("  %s\n", g_lastV);
    Frame(), T(Behind("rl00a", 0) == 4, "all four are drawn");
    T(Sum(2166136261u, g_file, g_len) == sum, "nothing of the game's memory changed");
    T(g_stwOuter[0] == (void *)hkSpotPlain && g_goneAsks >= 4, "See Through Walls knows us, and was asked");
    g_gone = 1, Frame(), T(Behind("a wall that is gone", 0) == 0, "no spot on a wall that is gone"), g_gone = 0;
    g_dofHfGameHeld = 1, Frame(), T(Behind("the walls' depth", 0) == 0, "not in dof.inc's own draw of the lists"), g_dofHfGameHeld = 0;
    // 3. the walls' own culling rule: stage 1 rooms 1 and 2 draw both sides (above: Behind compares it); elsewhere as the part says
    M(0xFD5A90) = 5, g_spot.room = 5u << 16 | 1, Frame(), Refer();
    for (i = 0, k = 0; (int)i < g_ats; ++i) { const int o = Ours(&g_at[i]); if (o) ++k, T(g_at[i].cull == (g_spot.part[o - 1].wall[0x1A] ? 3u : 1u), "the side as the part says"); }
    T(k == 4 && g_rs[22] == 1, "four"), M(0xFD5A90) = 1, g_spot.room = 1u << 16 | 1;
    // 4. two packs: the one that wins is drawn last
    Copy("b", "rl00a.spot", "rl00a.spot"), Copy("b", "5b079000000019f1.dds", "5b079000000019f1.dds");
    Layers(2, "a", "b"), SpotFrameEnd(), Frame();
    T(g_spot.files == 2 && g_spot.n == 8 && g_spot.b[0].f[0].layer == 2 && g_spot.b[0].f[1].layer == 1, "both packs, the winner last: %d files, %d parts", g_spot.files, g_spot.n);
    T(strstr(g_last, "cannot open"), "a missing picture is said: %s", g_last);
    for (i = 0; (int)i + 1 < g_ats; ++i) if (Ours(&g_at[i]) && Ours(&g_at[i + 1])) T(Ours(&g_at[i]) < Ours(&g_at[i + 1]), "their order");
    // 5. a picture painted anew, then the room read again; a budget that is used up
    Layers(1, "a", NULL), SpotFrameEnd(), k = g_texs_, M(0xFD6C78) = 0, SpotFrameEnd(), M(0xFD6C78) = 1, SpotFrameEnd();
    T(g_texs_ == k && g_spot.n == 4, "the same files: kept, not read again");
    { char p[MAX_PATH]; HANDLE h; FILETIME t = { 0, 0x01D00000 }; sprintf_s(p, sizeof p, "%s\\a\\spots\\5b079000000019f1.dds", g_work), h = CreateFileA(p, FILE_WRITE_ATTRIBUTES, 0, NULL, OPEN_EXISTING, 0, NULL), SetFileTime(h, NULL, NULL, &t), CloseHandle(h); }
    M(0xFD6C78) = 0, SpotFrameEnd(), M(0xFD6C78) = 1, SpotFrameEnd(), T(g_texs_ == k + 3 && g_texAlive == 3, "another picture: read again: %d, %d alive, %d left, stamp %lX", g_texs_ - k, g_texAlive, g_spot.left, g_spot.stamp);
    g_budgetMax = g_budget, SpotRescan(), g_spot.stamp ^= 1, SpotFrameEnd(), Frame(), T(g_texAlive == 3, "the budget"), g_budgetMax = 1, g_spot.stamp ^= 1, SpotRescan(), SpotFrameEnd(), Frame();
    T(!g_texAlive && strstr(g_last, "MaxMB") && g_spot.n == 4, "nothing left of the budget: %s", g_last), g_budgetMax = 1ull << 40;
    g_free = 1000, g_spot.stamp ^= 1, SpotRescan(), SpotFrameEnd(), T(!g_texAlive && strstr(g_last, "too little memory"), "%s", g_last), g_free = 1u << 30, g_spot.stamp ^= 1, SpotRescan(), SpotFrameEnd(), T(g_texAlive == 3, "again");
    // 5b. the live preview: a poked picture of a spot's key
    {
        char p[MAX_PATH], why[160] = "";
        unsigned pn;
        BYTE *q;
        Tex *was = (Tex *)g_spot.tex[0].tex, *is;
        const DWORD s0 = was->sum;
        const SptU64 key = g_spot.tex[0].key;
        const unsigned long long b0 = g_budget;
        sprintf_s(p, sizeof p, "%s\\a\\spots\\%016llx.dds", g_work, key), q = Load(p, &pn), T(q && !TpDdsParse(q, pn, &g_ov.t), "the picture to poke");
        for (i = 0; i < 64; ++i) q[g_ov.t.off[0] + i] ^= 0x5A;  // (another paint)
        M(0xFD5A90) = 1, g_gone = 1, Frame(), Refer(), g_gone = 0, Frame(), k = g_texs_;
        T(SpotOffered() && SpotPoke(key ^ 0x8000, &g_ov.t, why, sizeof why) == 0 && !g_spot.left, "another key: nothing of this room");
        g_ov.key = key, g_ov.b = q, g_budgetMax = g_budget, T(SpotPoke(key, &g_ov.t, why, sizeof why) == 1 && !g_spot.left, "one picture of this room, at once, with the budget used up: %s", why), g_budgetMax = 1ull << 40;
        is = (Tex *)g_spot.tex[0].tex;
        T(is != was && is->sum != s0 && !was->refs && g_texs_ == k + 1 && g_texAlive == 3 && !g_spot.left && g_budget == b0, "the poked one stands, the old one is given back, the budget is the same");
        Frame(), Behind("the poked picture", 0);
        M(0xFD6C78) = 0, SpotFrameEnd(), M(0xFD6C78) = 1, g_spot.stamp ^= 1, SpotFrameEnd(), T(((Tex *)g_spot.tex[0].tex)->sum == is->sum, "the room read again: the poked one");
        is = (Tex *)g_spot.tex[0].tex, k = (int)g_ov.t.fmt, g_ov.t.fmt = TP_FMT_DXT1;
        T(SpotPoke(key, &g_ov.t, why, sizeof why) == -1 && strstr(why, "not DXT5") && !g_spot.left, "another kind of picture is refused: %s", why), g_ov.t.fmt = (DWORD)k;
        g_free = 1000, g_logs = 0, T(SpotPoke(key, &g_ov.t, why, sizeof why) == -1 && strstr(why, "too little memory"), "said to the Studio: %s", why), SpotFrameEnd();
        T(g_spot.tex[0].tex == (void *)is && g_spot.tex[0].state == 1 && is->refs == 1 && g_logs == 1 && strstr(g_last, "stays") && g_budget == b0, "no room for it: the one of before stays: %s", g_last);
        g_ov.b = NULL, T(SpotPoke(key, NULL, why, sizeof why) == -1 && g_spot.tex[0].tex == (void *)is && g_budget == b0, "a revert that cannot be is said, too"), g_free = 1u << 30;
        T(SpotPoke(key, NULL, why, sizeof why) == 1, "reverted: %s", why), T(((Tex *)g_spot.tex[0].tex)->sum == s0 && g_texAlive == 3 && g_budget == b0 && !g_spot.left, "the file's picture again");
        free(q);
    }
    // 6. the switch, Your Content, one's own files
    M(0xFD5A90) = 1, Frame(), g_iniOn = 0, SpotReadIni(0), SpotFrameEnd(), Gone("PaintedSpots=0", bufs), g_calls = 0, Frame();
    T(g_calls == g_refN && !memcmp(g_call, g_ref, sizeof(Call) * (size_t)g_refN), "the game's own calls, one by one");
    g_iniOn = 1, SpotReadIni(0), SpotFrameEnd(), T(g_spot.n == 4 && !Stock(), "on again");
    Layers(0, NULL, NULL), SpotFrameEnd(), Gone("no pack", bufs);
    g_cuLooseOff = 0, Copy(".", "rl00a.spot", "rl00a.spot"), SpotRescan(), SpotFrameEnd(), T(g_spot.n == 4 && g_spot.b[0].f[0].layer == 0, "one's own files where they count");
    g_cuLooseOff = 1, Layers(1, "a", NULL), SpotFrameEnd(), T(g_spot.b[0].f[0].layer == 1 && strstr(g_lastV, "1 file(s)"), "and where they do not");
    Clean(".");
    // 7. a room that goes, another device, a refusal, a fault
    old = g_file, Room("fr09", 3, 9, 0, 3), SpotFrameEnd(), Frame(), Frame(), T(!g_spot.files && Stock() && !g_texAlive, "another room without a file: all given back"), free(old);
    Copy("a", "fr09.spot", "fr09.spot"), Refer(), M(0xFD6C78) = 0, SpotFrameEnd(), M(0xFD6C78) = 1, SpotFrameEnd(), Frame();
    T(Behind("fr09, lit by the game", 1) == 1 && g_spot.part[0].nb, "the lit room's spot with its normals");
    {   // the Darkness over it: her shader for the spot, and the spot cut as its wall is
        BYTE *coll, *f = RoomFile("fr09.bin", &coll);
        int fine = 0;
        const float *const wv = (const float *)(g_spot.part[0].part + SPT_DATA);
        (void)f, T(coll != NULL, "its floors"), Coll(coll), g_shade = 0, Set("Pitch Black");
        g_lan.on = 1, g_lan.r = 900, memcpy(g_lan.p, wv, 12), g_lan.rgb[0] = g_lan.rgb[1] = g_lan.rgb[2] = .5f;
        for (i = 0; i < 400 && !(g_drm.state == DRM_READY && g_drm.use); ++i) Frame();
        Frame();
        T(g_drm.use && g_drm.spots == 1, "the finer floors with the spot in them: %d, state %d", g_drm.spots, g_drm.state);
        for (i = 0; (int)i < g_ats; ++i) if (g_at[i].t != &g_wallTex) { int j; ++fine; T(g_at[i].vs == g_at[i - 1].vs && g_at[i].u == 3, "the Darkness's shader, the wall's"); for (j = 0; j < DS_K_N * DRK_VS && g_drkVsA[j] != g_at[i].vs; ++j) {} T(j < DS_K_N * DRK_VS, "one of ours"); printf("  the spot of fr09: %d corners, %u as the Darkness cuts it\n", g_spot.part[0].nv, g_at[i].nv); T(g_at[i].nv >= (UINT)g_spot.part[0].nv, "cut"); }
        T(fine == 1, "drawn once: %d", fine);
        g_drm.stale = 0, SpotRescan(), g_spot.stamp ^= 1, SpotFrameEnd(), T(g_drm.stale || g_drm.state == DRM_NONE, "spots read anew: the finer copies are made anew");
        for (i = 0; i < 400 && !(g_drm.state == DRM_READY && g_drm.use); ++i) Frame();
        T(g_drm.spots == 1, "again"), Set("Off"); for (i = 0; i < 40; ++i) Frame();
        T(!g_drkIn && g_drm.state == DRM_NONE, "Off"), M(0x12F6D70) = 0, g_lan.on = 0, Frame(), Behind("the light again", 1);
    }
    {   // Room 302 again: one of its spots lies on long sides: the Darkness cuts it, like its wall
        BYTE *coll;
        int fine = 0, cut = 0;
        (void)RoomFile("rl00a.bin", &coll), Room("rl00a", 1, 1, 0, 0), SpotFrameEnd(), Frame();
        T(g_spot.n == 4 && coll, "rl00a: %d", g_spot.n), Coll(coll), Set("Pitch Black");
        g_lan.on = 1, g_lan.r = 900, memcpy(g_lan.p, g_spot.part[0].part + SPT_DATA, 12), g_lan.p[1] -= 120;
        for (i = 0; i < 400 && !(g_drm.state == DRM_READY && g_drm.use); ++i) Frame();
        g_shade = 1, Frame(), g_shade = 0;
        for (i = 1; (int)i < g_ats; ++i) if (g_at[i].t != &g_wallTex) {
            const Buf *const v = g_at[i].vb, *const x = g_at[i].ib, *w = NULL, *y = NULL;
            int j, a, c, found = 0, all = 0, m;
            for (j = (int)i; j >= 0 && g_at[j].t != &g_wallTex; --j) {}
            w = g_at[j].vb, y = g_at[j].ib, ++fine;
            printf("  Room 302: a spot of %d triangles, %u corners as the Darkness cuts it; its wall %u\n", g_spot.part[Which(&g_at[i])].nt, g_at[i].nv, g_at[j].nv);
            cut += g_at[i].nv > 3 * (UINT)g_spot.part[Which(&g_at[i])].nt;
            for (a = 0; a < (int)g_at[i].prims; ++a) {  // each of its pieces is a piece of the wall, with the same three places
                const WORD *const p = (const WORD *)x->p + a;
                if (p[0] == p[1] || p[1] == p[2] || p[0] == p[2]) continue;
                for (++all, c = 0; c < (int)g_at[j].prims; ++c) {
                    const WORD *const q = (const WORD *)y->p + c;
                    for (m = 0; m < 3; ++m) if (memcmp(v->p + 24 * p[m], w->p + 24 * q[0], 12) && memcmp(v->p + 24 * p[m], w->p + 24 * q[1], 12) && memcmp(v->p + 24 * p[m], w->p + 24 * q[2], 12)) break;
                    if (m == 3) { ++found; break; }
                }
            }
            T(all && found == all, "%d of %d pieces are the wall's", found, all);
        }
        T(fine == 4 && cut, "all four, %d cut: %d", cut, fine), Set("Off"); for (i = 0; i < 40; ++i) Frame();
        M(0x12F6D70) = 0, g_lan.on = 0, Room("fr09", 3, 9, 0, 3), SpotFrameEnd(), Frame(), T(g_spot.n == 1, "fr09 again");
    }
    // 7b. v4.4.0 LOOSE: paint on the room's loose things (the kitchen with its fridge: parts 6 and 7 of the file), drawn by the props' code with a matrix of their own
    {
        static const struct { int entry, spots; } kThing[] = { { 5, 1 }, { 6, 3 }, { 7, 1 }, { 8, 1 } };
        BYTE *coll, *const was = g_door;
        int j;
        Clean("b"), Copy("b", "5b079000000019f1.dds", "5b07b98d89aa9da9.dds"), Copy("b", "5b079000000019f1.dds", "5b07b0e1284de380.dds");
        g_from = LOOSE, Copy("b", "rl00a_loose.spot", "rl00a.spot"), g_from = STUDIO;
        (void)RoomFile("rl00a.bin", &coll);
        for (j = 0; j < 4; ++j) {
            Room("rl00a", 1, 1, 0, 0), g_door = g_file + ((DWORD *)g_file)[1 + kThing[j].entry];
            T(DsI(g_door) == (int)DS_MAGIC, "part %d is a model", kThing[j].entry);
            Layers(0, NULL, NULL), SpotFrameEnd(), Frame(), Refer(), Layers(1, "b", NULL), SpotFrameEnd();
            T(g_spot.files == 1 && g_spot.own == 15 && g_spot.n == 21 && g_spot.texN == 2, "15 on the room, 6 on its things: %d, %d", g_spot.own, g_spot.n - g_spot.own);
            Frame(), i = (unsigned)Behind("a loose thing", 0), T((int)i == 15 + kThing[j].spots, "part %d: %d spots drawn", kThing[j].entry, (int)i);
            g_door = NULL, Frame(), Layers(0, NULL, NULL), SpotFrameEnd(), Frame(), Refer(), Layers(1, "b", NULL), SpotFrameEnd(), Frame(), T(Behind("the thing is not there", 0) == 15, "no paint without its thing");
        }
        printf("  %s\n", g_lastV);
        g_door = g_file + ((DWORD *)g_file)[1 + 6], Coll(coll), Set("Medium"), g_lan.on = 1, g_lan.r = 900, memcpy(g_lan.p, g_spot.part[0].part + SPT_DATA, 12);
        for (i = 0; i < 400 && !(g_drm.state == DRM_READY && g_drm.use); ++i) Frame();
        g_drkRoom.st.flat = 0;  // (Room 302 counts as flat; in the other rooms the thing at hand is measured)
        Frame(), T(g_drm.spots == 15, "the finer floors cut the room's own paint only: %d", g_drm.spots);
        for (i = 0, k = 0, s = 0; i < sizeof g_drkPart / sizeof g_drkPart[0]; ++i)
            for (j = 0; j < g_spot.n; ++j) k += g_drkPart[i].part == g_spot.part[j].part, s += j >= g_spot.own && g_drkPart[i].part == g_spot.part[j].wall;
        T(!k && s && !g_drkLike, "the Darkness measures the thing, never its paint: %d", k), printf("  %d of the things' parts measured\n", s);
        for (i = 1, k = 0; (int)i < g_ats; ++i) if (g_at[i].t != &g_wallTex) ++k, T(g_at[i].vs == g_at[i - 1].vs, "the thing's shader");
        T(k == 18, "in the dark, too: %d", k), Set("Off"); for (i = 0; i < 40; ++i) Frame();
        M(0x12F6D70) = 0, g_lan.on = 0, g_door = was, Clean("b"), Layers(1, "a", NULL), Room("fr09", 3, 9, 0, 3), SpotFrameEnd(), Frame(), T(g_spot.n == 1 && g_spot.own == 1, "fr09 again");
    }
    g_refuse = 1, g_anoms = 0, Frame(), T(!g_spotOff, "refused once"), Frame(), Frame(), Frame(), T(g_spotOff && g_anoms == 1 && g_refused == 3 && Stock() && !g_texAlive, "refused three times: off, said once, all given back"), g_refuse = 0, g_spotOff = 0;
    SpotFrameEnd(), T(g_spot.n == 1, "(the test turns it on again)");
    { void *const vb = g_spot.part[0].part; g_spot.part[0].ord = NULL, g_spot.part[0].part = (BYTE *)16, g_anoms = 0, Frame(), T(g_spotOff && g_anoms == 1, "a fault: off for this session"), T(g_t0 == &g_wallTex && g_wallTex.refs == 1, "... and the states are back"); (void)vb; }
    T(Stock() && !g_spot.have, "... the game's bytes, too"), g_spotOff = 0, g_spotIn = 0, memset(&g_spot, 0, sizeof g_spot), g_budget = 0, g_texAlive = 0;
    // 8. a cell whose light goes out in play: another part of the same file, followed in the very picture
    Room("mz24", 4, 24, 0, 0), Copy("a", "mz24.spot", "mz24.spot"), SpotFrameEnd(), Frame();
    T(g_spot.own == 1 && g_spot.n == 2 && g_spot.b[0].entry == 0, "the cell, part 0 (part 1 is kept beside it): %d, %d", g_spot.own, g_spot.n);
    {
        BYTE c0[24];
        const int t = g_texs_;
        memcpy(c0, ((Buf *)g_spot.part[0].vb)->p, 24);
        g_room = g_file + ((DWORD *)g_file)[2], M(0xFD6C5C) = (DWORD)(ULONG_PTR)g_room, g_ats = 0, Picture();
        for (i = 0, k = 0; (int)i < g_ats; ++i) k += Ours(&g_at[i]) != 0;
        T(k == 1 && g_spot.b[0].entry == 1 && g_spot.own == 1 && g_spot.n == 2 && g_texs_ == t, "the light goes out: the spot of part 1 in the same picture, its picture kept");
        T(!memcmp(c0, ((Buf *)g_spot.part[0].vb)->p, 12) && memcmp(c0 + 12, ((Buf *)g_spot.part[0].vb)->p + 12, 4), "the same place, the other light");
        SpotFrameEnd(), T(g_spot.own == 1 && g_spot.n == 2 && g_texs_ == t, "and it stays");
    }
    // 8b. v4.5.0 SECOND: Forest 3:10 draws a second model with the room, from a file of its own
    {
        BYTE *const f0 = g_file, *f1, *coll;
        DWORD s0, s1;
        int n0, n1, half, x;
        g_from = LOOSE, Copy("a", "fr10.spot", "fr10.spot"), Copy("a", "fr50.spot", "fr50.spot"), g_from = STUDIO, n0 = PicturesFor("a", "fr10.spot"), n1 = PicturesFor("a", "fr50.spot");
        Layers(0, NULL, NULL), Room("fr10", 3, 10, 0, 3), f1 = Second("fr50", 1), SpotFrameEnd(), Frame(), Refer(), T(!g_spot.files && g_wasN > 100, "3:10 without spots: %d draws", g_wasN);
        s0 = Sum(2166136261u, g_file, g_len), s1 = Sum(2166136261u, f1, 0x40000);
        g_logs = 0, Layers(1, "a", NULL), SpotFrameEnd();
        T(n0 > 0 && n1 > 0 && g_spot.files == 2 && g_spot.b[0].files == 1 && g_spot.b[1].files == 1 && g_spot.b[0].entry == 0 && g_spot.b[1].entry == 1, "both files: %d, %d records", n0, n1);
        T(g_spot.b[0].own >= n0 && g_spot.b[1].own >= n1 && !g_spot.b[0].loose && !g_spot.b[1].loose && g_spot.own == g_spot.b[0].own + g_spot.b[1].own && g_spot.own == g_spot.n, "all on the two models: %d, %d", g_spot.b[0].own, g_spot.b[1].own);
        printf("  %s\n", g_lastV);
        for (i = 0; i < 20 && g_spot.left; ++i) Frame();
        half = g_spot.b[1].own, x = g_spot.n, Frame(), T(Behind("3:10 with its second model", 1) == x, "all %d are drawn", x);
        T(Sum(2166136261u, g_file, g_len) == s0 && Sum(2166136261u, f1, 0x40000) == s1, "nothing of the game's memory changed");
        // the Darkness cuts the paint of both as it cuts both models
        (void)RoomFile("fr10.bin", &coll), T(coll != NULL, "its floors"), Coll(coll), Set("Medium"), g_lan.on = 1, g_lan.r = 900, memcpy(g_lan.p, g_spot.part[g_spot.n - 1].part + SPT_DATA, 12);
        for (i = 0; i < 2000 && !(g_drm.state == DRM_READY && g_drm.use); ++i) Frame();
        Frame(), T(g_drm.use && g_drm.spots == x, "the finer floors with the paint of both: %d of %d, state %d", g_drm.spots, x, g_drm.state);
        for (i = 1, k = 0; (int)i < g_ats; ++i) if (g_at[i].t != &g_wallTex) ++k, T(g_at[i].vs == g_at[i - 1].vs, "the wall's shader");
        T(k == x, "in the dark, too: %d", k), Set("Off"); for (i = 0; i < 40; ++i) Frame();
        M(0x12F6D70) = 0, g_lan.on = 0, Frame(), T(Behind("the light again", 1) == x, "as before");
        // the second model goes, and comes back
        M(0xFD6C70) = 0, g_door = NULL, SpotFrameEnd(), T(g_spot.n == x - half && g_spot.b[1].files == 0 && !g_spot.b[1].file, "without it: the room's own: %d", g_spot.n), Frame();
        g_door = f1 + ((DWORD *)f1)[2], M(0xFD6C70) = (DWORD)(ULONG_PTR)g_door, SpotFrameEnd(), T(g_spot.n == x && g_spot.files == 2, "there again: %d", g_spot.n);
        // paint on the second file alone
        { char p[MAX_PATH]; sprintf_s(p, sizeof p, "%s\\a\\spots\\fr10.spot", g_work), DeleteFileA(p); }
        M(0xFD6C78) = 0, SpotFrameEnd(), M(0xFD6C78) = 1, SpotFrameEnd(), T(g_spot.files == 1 && !g_spot.b[0].files && g_spot.own == half && g_spot.n == half, "fr50.spot alone: %d", g_spot.n);
        for (i = 0; i < 20 && g_spot.left; ++i) Frame();
        Frame(), T(Behind("the second file alone", 1) == half && !Stock(), "drawn");
        // a second model that lies in no file of the game: no paint on it, the room's own stays
        g_from = LOOSE, Copy("a", "fr10.spot", "fr10.spot"), g_from = STUDIO;
        ((SpotCached *)(ULONG_PTR)0x13D1BF0)[9].id = 0, M(0xFD6C78) = 0, SpotFrameEnd(), M(0xFD6C78) = 1, M(0xFD5A94) = 11, SpotFrameEnd(), T(g_spot.files == 1 && g_spot.n == x - half && g_spot.b[1].model == g_door && !g_spot.b[1].file, "a model from nowhere: %d", g_spot.n);
        M(0xFD6C70) = 0, g_door = NULL, Room("mz24", 4, 24, 0, 0), SpotFrameEnd(), T(g_spot.files == 1 && g_spot.own == 1 && g_spot.n == 2 && !g_spot.b[1].model, "the cell again: %d", g_spot.n), (void)f0;
        g_room = g_file + ((DWORD *)g_file)[2], M(0xFD6C5C) = (DWORD)(ULONG_PTR)g_room, Frame();
    }
    // 9. broken files, another mod at our place, a device that is another one
    { char p[MAX_PATH]; HANDLE h; DWORD w; sprintf_s(p, sizeof p, "%s\\a\\spots\\mz24.spot", g_work), h = CreateFileA(p, GENERIC_WRITE, 0, NULL, OPEN_EXISTING, 0, NULL), SetFilePointer(h, 48, NULL, FILE_BEGIN), WriteFile(h, "\x01\x02\x03\x04", 4, &w, NULL), CloseHandle(h); }
    g_logs = 0, SpotRescan(), SpotFrameEnd(), T(Stock() && !g_spot.files && g_logs == 1 && strstr(g_last, "left out"), "a broken file: one line: %s", g_last), Frame(), Frame(), T(g_logs == 1, "once");
    Copy("a", "mz24.spot", "mz24.spot"), g_anoms = 0, ((BYTE *)0x424915)[1] ^= 1, SpotRescan(), SpotFrameEnd(), SpotFrameEnd();
    T(g_spotOff && g_anoms == 1 && !memcmp((void *)0x42490E, kSpotSite[0].b, 5) && !g_texAlive, "another mod at 00424915: nothing patched, off: %s", g_last), ((BYTE *)0x424915)[1] ^= 1, g_spotOff = 0;
    SpotFrameEnd(), T(g_spot.own == 1 && g_spot.n == 2 && !Stock(), "in again");
    { static struct { void **vt; } s_dev2; s_dev2.vt = g_devVt, DEV = &s_dev2; k = g_texs_; SpotFrameEnd(), T(g_spot.own == 1 && g_spot.n == 2 && g_spot.dev == (void *)&s_dev2 && g_texs_ == k + 1 && g_texAlive == 1, "another device: everything made anew"); }
    M(0xFD5A94) = 25, SpotFrameEnd(), T(g_spot.have && g_spot.own == 1 && g_spot.n == 2, "another number, the file still stands"), M(0xFD6C5C) = 0, M(0xFD5A94) = 26, SpotFrameEnd(), T(Stock() && !g_spot.have && !g_texAlive && !g_budget, "the room is left");
    Clean("a"), Clean("b"), RemoveDirectoryA(g_work);
    printf("spots_host_test: %d checks, %d failed\n", n, bad);
    return bad != 0;
}
