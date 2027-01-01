// ================================================================ v4.1.0 SPOTS: paint on one single spot ([Textures] PaintedSpots, 1)
// SH4 Texture Studio paints a wall at one place only: a small extra mesh of the wall's own triangles with a picture of its own. The format and the rules:
// spots_sim.h (test\spots_sim_test.c), SH4TextureStudio\docs\SINGLE_SPOT_SPEC.md; this file over a device: test\spots_host_test.c.
//
// Files: SH4Refined\custom\<pack>\spots\<bank>.spot and <key>.dds beside it (custom\spots\ = one's own files: only where one's own files count at all,
//   custom.inc g_cuLooseOff). Every pack that is on is asked; the pack that wins is drawn last, so it lies on top.
// Sites (GOG v7), in only while the room has spots (no file: not a byte of the game is ours): the two calls of the map drawer 0x424830 for one part,
//   0x42490E `call 424580` (no lights, the part in edi) and 0x424915 `call 4246D0` (lit, ebx) -> our stubs: the game's own drawer first, with everything that
//   sits in it (the Darkness, See Through Walls); then each spot on that part, by our own small drawer.
// Our drawer does what the game's two do, from the states the wall has just been drawn with (its matrix, lights, fog and blending stand), but with clamp
//   instead of wrap, our picture and our buffers; every state goes back. The game's loop never meets a part of ours, nothing of the game's memory changes.
//   * Darkness: DrkSelect sets its shader for our part as for the wall's; dark_mesh.inc cuts our parts with the room's (g_drmSpot), so both have the same
//     corners. Lantern Shadows: our part is written down behind the wall's, and that pass lights what was drawn last, once.
//   * See Through Walls: a spot is left out while a group of its triangles is gone or on its way (walls.inc StwTrisGone).
//   * the walls' depth of dof.inc: nothing to do, the wall has the same.
// Which file the room is: the game's file cache 0x13D1BF0 names the file that [FD6C5C] (the part of the file that is drawn) lies in, so a room whose
//   part changes in play (the cells' light, Room 302 by the story) is followed at its next picture.
// v4.4.0 LOOSE: the file's other parts are the room's loose things (a fridge, a cabinet's door), which the props' own code draws through the same drawer (SgEmDraw
//   0x422BA0), with their own matrix, which still stands when our spot is drawn. Their spots are made with the room's own, behind them (g_spot.own). Darkness measures
//   the thing itself for its spot (g_drkLike), its finer floors know the room's own only (SpotPartAt); a thing that See Through Walls takes away takes its paint along.
// v4.5.0 SECOND: two rooms of the Forest (3:10, 3:14) draw a second model with the room, [FD6C70], from a file of its own (fr50, fr51: a building; fr52: its ruin; drawn without lights).
//   Both files are held side by side (g_spot.b), each with its own .spot files; the lists of both models go through the same two calls. No second model: b[1] is empty.
// Live preview: SH4 Texture Studio's poke of a spot's picture (poke.inc, SpotPoke): made anew from the poked bytes, from the file again after a revert.
// Buffers and pictures are MANAGED: they outlive a device reset. Another device, another room, the switch, Your Content: everything goes back.
#include "spots_sim.h"

#define SPOT_FILES CU_LAYER_MAX
#define SPOT_PARTS 1024        // records drawn in a room
#define SPOT_HASH 2048
#define SPOT_TEX 256           // pictures in a room
#define SPOT_TEX_MS 8.0        // reading pictures, in one picture of the game (the first one of a room: SPOT_TEX_MS1)
#define SPOT_TEX_MS1 60.0
#define SPOT_CACHE ((const SpotCached *)(ULONG_PTR)0x13D1BF0)  // the game's file cache, 128 places
#define SPOT_NAMES ((const SpotNamed *)(ULONG_PTR)0x69F698)    // the game's 729 files
typedef struct { DWORD id; const BYTE *addr; DWORD size; int parked, used; } SpotCached;
typedef struct { const char *name; DWORD size; int ref; } SpotNamed;
typedef struct { BYTE *b; DWORD n; int layer; } SpotFile;
typedef struct { void *tex; SptU64 key; int layer, state; unsigned long long bytes; } SpotTex;  // state: 0 not read yet, 1 there, -1 cannot be
typedef struct {
    const BYTE *wall;          // the game's part, and what it had when ours was made
    int wallNv, wallNi;
    BYTE *part;                // ours, in the game's own form; behind it the numbers of its triangles in the wall's strip
    int *ord, nt, nv, ni;
    void *vb, *nb, *ib;
    int tex, next;             // next: the spot drawn behind this one on the same wall, + 1
} SpotPart;
typedef struct {               // v4.5.0 SECOND: a room file a model of which is drawn as the room
    const BYTE *model, *file;
    DWORD size, id, sig;
    int entry;                 // the model's place in the file
    char bank[40];
    SpotFile f[SPOT_FILES];
    int files, own, loose;     // .spot files that are right; meshes on the model, on the file's other parts
} SpotBank;
static const DWORD kSpotModel[2] = { 0xFD6C5C, 0xFD6C70 };  // the room's own model, the second one beside it
static struct {
    int have, away, first;     // this room was looked at; it was gone since; its first pictures are to be read
    DWORD room, stamp;
    void *dev;
    SpotBank b[2];
    int files, n, texN, left;  // files that are right; parts; pictures; pictures not read yet
    int own;                   // v4.4.0 LOOSE: the first of the parts lie on the room's own models, the others on its loose things
    SpotPart *part;            // SPOT_PARTS of them, while a room has spots
    short hash[SPOT_HASH];     // the first spot of a wall + 1
    SpotTex tex[SPOT_TEX];
    int drawn, hidden;         // since the room was looked at
} g_spot;
static int g_spotOn = 1;       // [Textures] PaintedSpots
static int g_spotOff;          // a fault, or a game that is not the one we know: off for this session
static int g_spotIn, g_spotAgain;
static volatile LONG g_spotQ, g_spotRoomQ;
static const DWORD g_spotPlainFn = 0x424580, g_spotLitFn = 0x4246D0;
static const struct { DWORD va; BYTE b[5]; } kSpotSite[2] = { { 0x42490E, { 0xE8, 0x6D, 0xFC, 0xFF, 0xFF } }, { 0x424915, { 0xE8, 0xB6, 0xFD, 0xFF, 0xFF } } };
// around the two calls (which part they get where), the two drawers' heads, what we call and read
static const Site kSpotUse[] = {
    { 0x4248FD, { 0xA1, 0x08, 0x84, 0xED, 0x00, 0x85, 0xC0, 0x89, 0x3D, 0x20, 0x8E, 0xF2, 0x00, 0x75, 0x09, 0x8B, 0xFB }, 17 },
    { 0x424913, { 0xEB, 0x05 }, 2 }, { 0x42491A, { 0x8B, 0x03, 0x85, 0xC0, 0x74, 0x08, 0x03, 0xD8 }, 8 },
    { 0x572DC0, { 0x8D, 0x04, 0x89, 0x8B, 0x14, 0x85, 0xF0, 0x1B, 0x3D, 0x01, 0x85, 0xD2 }, 12 } };

static void SpotDie(const char *why)
{
    if (g_spotOff) return;
    g_spotOff = 1;
    LogAnomaly("painted spots", "%s: off for this session, the walls are the game's", why);
}
// ---------------------------------------------------------------- the two calls
static void __cdecl SpotAfter(const BYTE *wall, int lit);
static __declspec(naked) void hkSpotPlain(void)  // 42490E: was `call 424580`; the part in edi and ebx
{
    __asm {
        call dword ptr [g_spotPlainFn]
        push 0
        push ebx
        call SpotAfter
        add esp, 8
        ret
    }
}
static __declspec(naked) void hkSpotLit(void)  // 424915: was `call 4246D0`; the part in ebx
{
    __asm {
        call dword ptr [g_spotLitFn]
        push 1
        push ebx
        call SpotAfter
        add esp, 8
        ret
    }
}
static const void *SpotTo(int k) { return k ? (const void *)hkSpotLit : (const void *)hkSpotPlain; }
static int SpotSiteOurs(int k)
{
    const BYTE *const p = (const BYTE *)(ULONG_PTR)kSpotSite[k].va;
    return p[0] == 0xE8 && *(const DWORD *)(p + 1) == (DWORD)(ULONG_PTR)SpotTo(k) - (kSpotSite[k].va + 5);
}
static void SpotHook(int in)  // at a frame's end, never inside the loop
{
    int k;
    if (in == g_spotIn) return;
    if (in) {
        for (k = 0; k < 2 && !memcmp((const void *)(ULONG_PTR)kSpotSite[k].va, kSpotSite[k].b, 5); ++k) {}
        if (k < 2) {
            const BYTE *const p = (const BYTE *)(ULONG_PTR)kSpotSite[k].va;
            char why[120];
            sprintf_s(why, sizeof why, "%08lX is not the game's code (%02X %02X %02X %02X %02X; another mod?)", kSpotSite[k].va, p[0], p[1], p[2], p[3], p[4]);
            SpotDie(why);
            return;
        }
        g_stwOuter[0] = SpotTo(0), g_stwOuter[1] = SpotTo(1);  // (walls.inc: known there)
        for (k = 0; k < 2; ++k)
            if (!PokeBranch(kSpotSite[k].va, 0xE8, SpotTo(k), 5) || !SpotSiteOurs(k)) {
                for (; k >= 0; --k) Poke(kSpotSite[k].va, kSpotSite[k].b, 5);
                g_stwOuter[0] = g_stwOuter[1] = NULL;
                SpotDie("0042490E / 00424915 could not be written, the game's bytes are back");
                return;
            }
        g_spotIn = 1;
        return;
    }
    for (k = 0; k < 2; ++k)
        if (SpotSiteOurs(k)) Poke(kSpotSite[k].va, kSpotSite[k].b, 5);
        else LogAnomaly("painted spots", "%08lX is no longer ours: left as it is", kSpotSite[k].va);
    g_stwOuter[0] = g_stwOuter[1] = NULL;
    g_spotIn = 0;
}
// ---------------------------------------------------------------- giving back
static void SpotRelease(void **o)
{
    void *const p = *o;
    *o = NULL;
    if (!p) return;
    __try {
        ((Release_t)VT(p, VT_RELEASE))(p);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        if (LogQuota(&g_spotQ, 10)) Log("painted spots: something of an older Direct3D device was gone already: forgotten");
    }
}
static void SpotPartsDrop(void)
{
    int i;
    const int had = g_spot.n;
    g_spot.n = g_spot.own = 0;
    for (i = 0; i < had; ++i) {
        SpotPart *const q = &g_spot.part[i];
        SpotRelease(&q->vb), SpotRelease(&q->nb), SpotRelease(&q->ib);
        if (q->part) HeapFree(GetProcessHeap(), 0, q->part);
    }
    memset(g_spot.hash, 0, sizeof g_spot.hash);
    if (had) DrmSpotsNew();
}
static void SpotTexFree(SpotTex *t)
{
    SpotRelease(&t->tex);
    if (t->bytes) CuBudgetGive(t->bytes, 1), t->bytes = 0;
}
static void SpotDrop(void)  // the room is over: everything goes back, the game's two calls too
{
    int i;
    SpotHook(0);
    SpotPartsDrop();
    for (i = 0; i < g_spot.texN; ++i) SpotTexFree(&g_spot.tex[i]);
    for (i = 0; i < 2 * SPOT_FILES; ++i) {
        const SpotBank *const b = &g_spot.b[i / SPOT_FILES];
        if (i % SPOT_FILES < b->files) VirtualFree(b->f[i % SPOT_FILES].b, 0, MEM_RELEASE);
    }
    if (g_spot.part) HeapFree(GetProcessHeap(), 0, g_spot.part);
    memset(&g_spot, 0, sizeof g_spot);
}
// ---------------------------------------------------------------- reading
static BYTE *SpotRead(const char *path, DWORD most, DWORD *n)  // a whole file; NULL: none (*n 0), or it cannot be read (*n 1)
{
    LARGE_INTEGER s;
    BYTE *b = NULL;
    DWORD got = 0;
    const HANDLE f = U8CreateFile(path, GENERIC_READ, FILE_SHARE_READ, OPEN_EXISTING, FILE_FLAG_SEQUENTIAL_SCAN);
    *n = 0;
    if (f == INVALID_HANDLE_VALUE) {
        const DWORD e = GetLastError();
        *n = e != ERROR_FILE_NOT_FOUND && e != ERROR_PATH_NOT_FOUND;
        return NULL;
    }
    *n = 1;
    if (GetFileSizeEx(f, &s) && s.QuadPart > 0 && s.QuadPart <= most && (b = (BYTE *)VirtualAlloc(NULL, (SIZE_T)s.QuadPart, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE)) != NULL) {
        if (ReadFile(f, b, (DWORD)s.QuadPart, &got, NULL) && got == (DWORD)s.QuadPart) *n = got;
        else VirtualFree(b, 0, MEM_RELEASE), b = NULL;
    }
    CloseHandle(f);
    return b;
}
static int SpotPath(char *o, size_t cap, int layer, const char *name, const char *ext)  // <layer>\spots\<name><ext>
{
    char d[MAX_PATH], f[64];
    sprintf_s(f, sizeof f, "%s%s", name, ext);
    return CuJoin(d, sizeof d, g_cuLayer[layer].dir, "spots") && CuJoin(o, cap, d, f);
}
static int SpotTexPath(char *o, size_t cap, const SpotTex *t)
{
    char k[20];
    sprintf_s(k, sizeof k, "%016llx", t->key);
    return SpotPath(o, cap, t->layer, k, ".dds");
}
static DWORD SpotStampOf(DWORD h, const char *path)  // a file's size and time into a sum
{
    WIN32_FILE_ATTRIBUTE_DATA a;
    DWORD v[4] = { 0 };
    int i;
    if (U8GetAttrEx(path, &a)) v[0] = 1, v[1] = a.nFileSizeLow, v[2] = a.ftLastWriteTime.dwLowDateTime, v[3] = a.ftLastWriteTime.dwHighDateTime;
    for (; *path; ++path) h = (h ^ (BYTE)*path) * 16777619u;
    for (i = 0; i < 4; ++i) h = (h ^ v[i]) * 16777619u;
    return h;
}
static int SpotLayerLow(void) { return g_cuLooseOff ? 1 : 0; }  // (one's own files, layer 0: only where they count at all)
static DWORD SpotStamp(void)  // all files of this room, as they lie there now
{
    char path[MAX_PATH];
    DWORD h = 2166136261u;
    int i, j;
    for (j = 0; j < 2; ++j)
        for (i = SpotLayerLow(); i < g_cuLayerN && g_spot.b[j].bank[0]; ++i) if (SpotPath(path, sizeof path, i, g_spot.b[j].bank, ".spot")) h = SpotStampOf(h, path);
    for (i = 0; i < g_spot.texN; ++i) if (g_spot.tex[i].layer < g_cuLayerN && SpotTexPath(path, sizeof path, &g_spot.tex[i])) h = SpotStampOf(h, path);
    return h;
}
// ---------------------------------------------------------------- the pictures
static int SpotDdsBad(const TpDds *d, char *why, size_t n)
{
    if (d->fmt != TP_FMT_DXT5) return sprintf_s(why, n, "it is %s, not DXT5", TpFmtName(d->fmt));
    return d->w > SPT_SIDE || d->h > SPT_SIDE ? sprintf_s(why, n, "%u x %u: larger than %d", d->w, d->h, SPT_SIDE) : 0;
}
static int SpotTexRead(SpotTex *t, char *why, size_t whyN)  // 1 = it stands (made anew: the new one); 0 = *why, and the one of before stays if there is one
{
    char path[MAX_PATH];
    BYTE *b = NULL;
    const BYTE *poked = NULL;
    TpDds d;
    void *tex = NULL;
    unsigned long long bytes = 0;
    unsigned l;
    const int had = t->tex != NULL;  // (made anew: the old one stays when the new one cannot be)
    const unsigned long long was = t->bytes;
    t->state = had ? 1 : -1, sprintf_s(why, whyN, "its path is too long");
    if (!SpotTexPath(path, sizeof path, t)) return 0;
    if (was) CuBudgetGive(was, 1), t->bytes = 0;  // (the new one takes the old one's place in the packs' budget)
    if (TpkOvGet(t->key, &poked, &d) && SpotDdsBad(&d, why, whyN)) poked = NULL;  // the live preview's picture (only this thread changes those bytes)
    if (poked || TpLoadPath(path, 64 << 20, 0, &b, &d, why, whyN, NULL, NULL)) {
        if (!SpotDdsBad(&d, why, whyN)) {
            for (l = 0; l < d.levels; ++l) bytes += d.size[l];
            if (TP_NET_WALK() < ((size_t)TpNetLowMB() << 20) + 2 * (size_t)bytes) sprintf_s(why, whyN, "too little memory is free in one piece");
            else if (!CuBudgetTake(bytes, 1)) sprintf_s(why, whyN, "[Custom] MaxMB is used up");
            else if ((tex = TpFileManaged(g_spot.dev, poked ? poked : b, &d)) != NULL) SpotTexFree(t), t->tex = tex, t->state = 1, t->bytes = bytes;
            else CuBudgetGive(bytes, 1), sprintf_s(why, whyN, "the device gives no texture");
        }
        if (b) VirtualFree(b, 0, MEM_RELEASE);
    }
    if (!tex && was && CuBudgetTake(was, 1)) t->bytes = was;
    if (!tex && LogQuota(&g_spotQ, 20)) Log("painted spots: %s: %s: %s", CuRel(path), why, had ? "the picture of before stays" : "this spot is not shown");
    return tex != NULL;
}
static double SpotMs(LONGLONG t0)
{
    LARGE_INTEGER t, f;
    QueryPerformanceCounter(&t), QueryPerformanceFrequency(&f);
    return f.QuadPart > 0 ? 1000.0 * (double)(t.QuadPart - t0) / (double)f.QuadPart : 0.0;
}
static void SpotTexWork(void)  // some of the pictures that are still to be read
{
    LARGE_INTEGER t0;
    const double most = g_spot.first ? SPOT_TEX_MS1 : SPOT_TEX_MS;
    char why[160];
    int i;
    g_spot.first = 0;
    if (g_spot.left <= 0) return;
    QueryPerformanceCounter(&t0);
    for (i = 0; i < g_spot.texN && g_spot.left > 0; ++i) {
        if (g_spot.tex[i].state) continue;
        SpotTexRead(&g_spot.tex[i], why, sizeof why), --g_spot.left;
        if (SpotMs(t0.QuadPart) > most) return;
    }
}
// ---------------------------------------------------------------- the room
static int SpotTexOf(SptU64 key, int layer)
{
    int i;
    for (i = 0; i < g_spot.texN; ++i) if (g_spot.tex[i].key == key && g_spot.tex[i].layer == layer) return i;
    if (i >= SPOT_TEX) return -1;
    memset(&g_spot.tex[i], 0, sizeof g_spot.tex[i]);
    g_spot.tex[i].key = key, g_spot.tex[i].layer = layer, ++g_spot.texN, ++g_spot.left;
    return i;
}
static int SpotBuffer(void *dev, int what, const void *from, UINT n, void **o)
{
    BYTE *p = NULL;
    if (!DrmMake(dev, what, n, o)) return 0;
    if (FAILED(((DrmLock_t)VT(*o, DRMB_LOCK))(*o, 0, n, &p, 0)) || !p) return 0;
    memcpy(p, from, n);
    ((DrmUnk_t)VT(*o, DRMB_UNLOCK))(*o);
    return 1;
}
static int SpotPartMake(const SptRec *r, const BYTE *f, int layer, const BYTE *b, DWORD len, SptFind *w)  // one record on its part of the file (b, len); 0 = no more room
{
    const BYTE *const cor = SptCorner(f, r);
    SpotPart *const q = &g_spot.part[g_spot.n];
    const BYTE *m;
    SptWall a;
    unsigned h, size = SptRoom((int)r->n);
    int i, tex;
    if (g_spot.n >= SPOT_PARTS || (tex = SpotTexOf(r->key, layer)) < 0) return 0;
    if (!SptWallOf(b, len, r->list, r->mesh, &a) || SptTris(w, b, &a, cor, (int)r->n)) return 1;  // (SptCheck has seen it: never)
    memset(q, 0, sizeof *q);
    size = (size + 3) & ~3u;
    if (!(q->part = (BYTE *)HeapAlloc(GetProcessHeap(), 0, size + 4 * (r->n / 3)))) return 0;
    SptBuild(b, &a, cor, (int)r->n, w, q->part);
    m = q->part + SPT_MESH;
    q->ord = (int *)(q->part + size), q->nt = (int)r->n / 3, memcpy(q->ord, w->ord, 4 * (size_t)q->nt);
    q->wall = b + a.part, q->wallNv = a.nv, q->wallNi = a.ni, q->nv = (int)r->n, q->ni = *(const int *)(m + 0x20), q->tex = tex;
    ++g_spot.n;  // (from here on SpotPartsDrop knows it)
    if (!SpotBuffer(g_spot.dev, DRMV_VB, q->part + SPT_DATA, 24u * (UINT)q->nv, &q->vb) || !SpotBuffer(g_spot.dev, DRMV_IB, m + *(const int *)(m + 0x74), 2u * (UINT)q->ni, &q->ib) ||
        (a.nrm && !SpotBuffer(g_spot.dev, DRMV_VB, m + 0x48 + *(const int *)(m + 0x7C), 12u * (UINT)q->nv, &q->nb))) return 0;
    *(DWORD *)(q->part + SPT_MESH + 0x44) = (DWORD)(ULONG_PTR)q->vb;  // (as in the game's own parts: dark_mesh.inc and lantern_pass.inc look there)
    *(DWORD *)(q->part + SPT_MESH + 0x1C) = (DWORD)(ULONG_PTR)q->ib, *(DWORD *)(q->part + SPT_MESH + 0x64) = (DWORD)(ULONG_PTR)q->nb;
    for (h = (unsigned)(ULONG_PTR)q->wall * 2654435761u >> 21; (i = g_spot.hash[h]) != 0; h = (h + 1) & (SPOT_HASH - 1))
        if (g_spot.part[i - 1].wall == q->wall) {
            while (g_spot.part[i - 1].next) i = g_spot.part[i - 1].next;
            g_spot.part[i - 1].next = g_spot.n;
            return 1;
        }
    g_spot.hash[h] = (short)g_spot.n;
    return 1;
}
static void SpotParts(void)  // the spots on the models that are the room now (SpotBank model), then those on the files' loose things
{
    SptFind *const w = (SptFind *)HeapAlloc(GetProcessHeap(), 0, sizeof *w);
    unsigned i, at = 0, len = 0;
    int j, k, loose, full = !w;
    SpotPartsDrop();
    for (j = 0; j < 2; ++j) {
        SpotBank *const b = &g_spot.b[j];
        b->entry = -1, b->own = b->loose = 0;
        for (i = 0; b->file && i < *(const DWORD *)b->file; ++i) if (SptEntry(b->file, b->size, i, &at, &len) && b->file + at == b->model) { b->entry = (int)i; break; }
    }
    for (loose = 0; loose < 2; ++loose) {  // (the room's own first: they are what must not be missing)
        for (j = 0; j < 2; ++j) {
            SpotBank *const b = &g_spot.b[j];
            const int was = g_spot.n;
            for (k = 0; k < b->files && b->entry >= 0 && !full; ++k)
                for (i = 0; i < SptRecs(b->f[k].b) && !full; ++i) {
                    SptRec r;
                    SptRecAt(b->f[k].b, i, &r);
                    if (((int)r.entry != b->entry) == loose && SptEntry(b->file, b->size, r.entry, &at, &len))
                        full = !SpotPartMake(&r, b->f[k].b, b->f[k].layer, b->file + at, len, w);
                }
            *(loose ? &b->loose : &b->own) = g_spot.n - was;
        }
        if (!loose) g_spot.own = g_spot.n;
    }
    if (w) HeapFree(GetProcessHeap(), 0, w);
    if (full && LogQuota(&g_spotQ, 20)) Log("painted spots: %s: no memory, or more spots than fit: some are not shown", g_spot.b[0].bank);
    if (g_spot.n) DrmSpotsNew();
}
static void SpotLoadBank(SpotBank *o)  // the .spot files of one of the room's files, the lowest pack first
{
    char path[MAX_PATH];
    BYTE *tmp = NULL, *disk = NULL;
    SptFind *w = NULL;
    unsigned i, at, len, most = 0;
    int k, no = 0;
    if (g_cuLooseOff && g_cuLayerN > 0 && SpotPath(path, sizeof path, 0, o->bank, ".spot") && U8GetAttr(path) != INVALID_FILE_ATTRIBUTES && LogQuota(&g_spotQ, 20))
        Log("painted spots: %s is not used: files that lie directly in custom\\ do not count, only those of a pack that is on", CuRel(path));
    for (k = g_cuLayerN - 1; k >= SpotLayerLow(); --k) {
        const char *why = "it could not be read";
        DWORD n;
        BYTE *b;
        int r = SPT_BAD;
        if (o->files >= SPOT_FILES || !SpotPath(path, sizeof path, k, o->bank, ".spot")) continue;
        if (!(b = SpotRead(path, SPT_FILE_MAX, &n)) && !n) continue;
        if (b && !tmp) {
            for (i = 0; i < *(const DWORD *)o->file && i < 5000; ++i) if (SptEntry(o->file, o->size, i, &at, &len) && len > most) most = len;
            w = (SptFind *)HeapAlloc(GetProcessHeap(), 0, sizeof *w);
            tmp = (BYTE *)VirtualAlloc(NULL, most ? most : 1, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE);
        }
        if (b && (!tmp || !w)) why = "no memory";
        else if (b) {
            r = SptCheck(b, n, o->file, o->size, NULL, tmp, w, &why);
            if (r == SPT_BADCRC) {  // (something was moved in memory? then the file on the disk decides)
                char p2[MAX_PATH];
                DWORD dn = 0;
                sprintf_s(p2, sizeof p2, "%sdata\\%s.bin", g_dir, o->bank);
                if (!disk && !no) no = !(disk = SpotRead(p2, 256u << 20, &dn)) || dn != o->size;
                if (disk && !no) r = SptCheck(b, n, o->file, o->size, disk, tmp, w, &why);
            }
        }
        if (r != SPT_OK) {
            if (LogQuota(&g_spotQ, 20)) Log("painted spots: %s: left out: %s", CuRel(path), why);
            if (b) VirtualFree(b, 0, MEM_RELEASE);
            continue;
        }
        o->f[o->files].b = b, o->f[o->files].n = n, o->f[o->files++].layer = k;
    }
    if (tmp) VirtualFree(tmp, 0, MEM_RELEASE);
    if (disk) VirtualFree(disk, 0, MEM_RELEASE);
    if (w) HeapFree(GetProcessHeap(), 0, w);
}
static void SpotLoad(void)  // the room's spots, of its one file or of both
{
    LARGE_INTEGER t0;
    int j, k;
    QueryPerformanceCounter(&t0);
    for (j = 0; j < 2; ++j) if (g_spot.b[j].file) SpotLoadBank(&g_spot.b[j]), g_spot.files += g_spot.b[j].files;
    if (g_spot.files && !(g_spot.part = (SpotPart *)HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, SPOT_PARTS * sizeof *g_spot.part))) {
        for (j = 0; j < 2; ++j) {
            for (k = 0; k < g_spot.b[j].files; ++k) VirtualFree(g_spot.b[j].f[k].b, 0, MEM_RELEASE);
            g_spot.b[j].files = 0;
        }
        g_spot.files = 0;
    }
    if (g_spot.files) {
        SpotParts(), g_spot.first = 1;
        SpotTexWork();
        for (j = 0; j < 2; ++j) {
            const SpotBank *const b = &g_spot.b[j];
            if (b->files && LogQuota(&g_spotRoomQ, 60))
                LogV("painted spots: %s: %d file(s), %d spot mesh(es) on part %d, %d on its other parts; %d picture(s) in the room%s; %.1f ms", b->bank, b->files, b->own, b->entry, b->loose, g_spot.texN,
                     g_spot.left ? " (some still to be read)" : "", SpotMs(t0.QuadPart));
        }
    }
    g_spot.stamp = SpotStamp();
}
static int SpotFileOf(const BYTE *model, const BYTE **file, DWORD *size, DWORD *id, char *bank, size_t cap)  // the room file that holds this part; 0 = none
{
    int i;
    for (i = 0; i < 128; ++i) {
        const SpotCached *const c = &SPOT_CACHE[i];
        const char *s;
        size_t n;
        if ((c->id & 0xF000F000u) != 0xF000F000u || c->parked || !c->addr || model <= c->addr || model >= c->addr + c->size || (c->id & 0xFFF) >= 729) continue;
        s = SPOT_NAMES[c->id & 0xFFF].name, n = s ? strnlen(s, cap) : 0;
        if (n < 5 || n >= cap || _stricmp(s + n - 4, ".bin") || strpbrk(s, "\\/:%")) return 0;
        memcpy(bank, s, n - 4), bank[n - 4] = 0;
        *file = c->addr, *size = SPOT_NAMES[c->id & 0xFFF].size, *id = c->id;
        return *size > 8 && *size <= ((c->size + 0x7FF) & ~0x7FFu);
    }
    return 0;
}
static DWORD SpotSig(const BYTE *m)
{
    DWORD s = 0;
    int i;
    for (i = 0; i < 8; ++i) s = s * 31u + ((const DWORD *)m)[i];
    return s;
}
static const BYTE *SpotModel(int j)
{
    const BYTE *const m = *(const BYTE *const volatile *)(ULONG_PTR)kSpotModel[j];
    return m && *(const DWORD *)m == SPT_MAGIC ? m : NULL;
}
static void SpotRoom(void)  // a frame's end: is what we hold this room's
{
    const DWORD room = *(volatile DWORD *)0xFD5A90 << 16 | (*(volatile DWORD *)0xFD5A94 & 0xFFFF);
    const int want = g_spotOn && !g_spotOff && g_cuEnabled && g_cuInitDone && g_cuLayerN > SpotLayerLow() && DEV != NULL;
    const BYTE *m[2];
    int j, same;
    if (g_spot.have && (!want || g_spot.room != room || g_spot.dev != DEV)) SpotDrop();
    if (!want) return;
    if (!DrkRoomStands() || !(m[0] = SpotModel(0))) {  // the next room is being read, or a view without the room
        g_spot.away = 1;
        return;
    }
    m[1] = SpotModel(1);
    if (g_spot.have && (g_spot.away || g_spotAgain) && SpotStamp() != g_spot.stamp) SpotDrop();  // read anew: other files than before
    for (same = g_spot.have, j = 0; j < 2; ++j) same = same && g_spot.b[j].model == m[j] && (!m[j] || g_spot.b[j].sig == SpotSig(m[j]));
    if (same) {
        g_spot.away = g_spotAgain = 0;
        SpotTexWork();
        return;
    }
    {
        struct { const BYTE *file; DWORD size, id; char bank[sizeof g_spot.b[0].bank]; } f[2];
        memset(f, 0, sizeof f);
        for (j = 0; j < 2; ++j)
            if (m[j] && !SpotFileOf(m[j], &f[j].file, &f[j].size, &f[j].id, f[j].bank, sizeof f[j].bank)) memset(&f[j], 0, sizeof f[j]);  // (no file of the game: no spots on it)
        for (same = g_spot.have && f[0].file && !g_spot.away, j = 0; j < 2; ++j) same = same && g_spot.b[j].file == f[j].file && g_spot.b[j].id == f[j].id;
        if (!same) {
            SpotDrop();
            g_spot.dev = DEV;
            for (j = 0; j < 2; ++j) g_spot.b[j].file = f[j].file, g_spot.b[j].size = f[j].size, g_spot.b[j].id = f[j].id, strcpy_s(g_spot.b[j].bank, sizeof g_spot.b[j].bank, f[j].bank);
        }
        for (j = 0; j < 2; ++j) g_spot.b[j].model = m[j], g_spot.b[j].sig = m[j] ? SpotSig(m[j]) : 0;
        if (same && g_spot.files) SpotParts();  // another part of the same file
        if (!same && f[0].file) SpotLoad();
        g_spot.have = 1, g_spot.room = room, g_spot.away = g_spotAgain = 0;
    }
    SpotHook(g_spot.files > 0);
}
static void SpotFrameEnd(void)  // FrameEndC
{
    if (!g_spot.have && !g_spotIn && (!g_spotOn || g_spotOff)) return;
    __try {
        SpotRoom();
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        SpotDie("a fault while a room's spots were read");
        __try {
            SpotDrop();
        } __except (EXCEPTION_EXECUTE_HANDLER) {
            g_spot.n = g_spot.own = g_spot.files = g_spot.b[0].files = g_spot.b[1].files = 0, g_spot.have = 0;
        }
    }
}
static void SpotRescan(void) { g_spotAgain = 1; }  // custom.inc CuRescanNow: the packs were read again
// ---------------------------------------------------------------- the live preview (poke.inc, at a frame's end)
static int SpotOffered(void) { return g_spotOn && !g_spotOff && g_cuEnabled; }  // session.ini [Capabilities] spots=
// The poked picture of a key has changed (t: the new one; NULL: it is gone, the file counts again): the pictures of this room with that key are made anew, here and
// now, so that the answer to the Studio is what is drawn. Returns how many they are; -1 = one of them could not be (*why), what was drawn before stays.
static int SpotPoke(TpKey key, const TpDds *t, char *why, size_t whyN)
{
    int i, n = 0, bad = 0;
    if (g_spotOff || !g_spot.have || g_spot.dev != DEV) return 0;
    __try {
        for (i = 0; i < g_spot.texN; ++i) {
            SpotTex *const x = &g_spot.tex[i];
            if (x->key != key) continue;
            if (t && SpotDdsBad(t, why, whyN)) return -1;
            ++n;
            if (x->state) bad |= !SpotTexRead(x, why, whyN);  // (not read yet: it is read with what counts now)
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        SpotDie("a fault while a spot's picture was made anew");
        sprintf_s(why, whyN, "painted spots are off for this session");
        bad = 1;
    }
    return bad ? -1 : n;
}
// ---------------------------------------------------------------- drawing
typedef struct { void *tex; DWORD u, v, cull, test, ref, func; int on; } SpotKeep;
static int SpotDraw(void *dev, const SpotPart *q, int lit)  // 0 = the device refused something
{
    static const DWORD kTss[2] = { 13 /*ADDRESSU*/, 14 /*ADDRESSV*/ };
    const SpSetTSS_t tss = (SpSetTSS_t)VT(dev, SPV_SETTSS);
    void *const tex = g_spot.tex[q->tex].tex;
    SpotKeep k;
    int frame[16], ok = 0;
    BYTE *const at = (BYTE *)(frame + 12);  // stands for the drawer's ebp: DrkSelect and what hangs on it look there for the two numbers
    int *const nv = (int *)(at - (lit ? 0x1C : 0x10)), *const ni = (int *)(at - (lit ? 0x18 : 0x0C));
    memset(&k, 0, sizeof k), memset(frame, 0, sizeof frame);
    if (FAILED(((SpGetTSS_t)VT(dev, SPV_GETTSS))(dev, 0, kTss[0], &k.u)) || FAILED(((SpGetTSS_t)VT(dev, SPV_GETTSS))(dev, 0, kTss[1], &k.v)) || FAILED(STW_GETRS(dev, 22, &k.cull)) ||
        FAILED(STW_GETRS(dev, 15, &k.test)) || FAILED(STW_GETRS(dev, 24, &k.ref)) || FAILED(STW_GETRS(dev, 25, &k.func)) || FAILED(((SpGetTex_t)VT(dev, SPV_GETTEX))(dev, 0, &k.tex))) return 0;
    __try {
        DWORD cull = q->part[0x1A] ? 3 /*CCW*/ : 1 /*NONE*/, id = 0x20001000u;
        const DWORD stage = *(volatile DWORD *)0xFD5A90, room = *(volatile DWORD *)0xFD5A94;
        k.on = 1;
        if (!lit && stage == 1 && (room == 1 || room == 2)) cull = 1;  // (as 0x424580)
        if (lit)  // (as 0x4246D0: has_light, the number of point lights, the light mode)
            id = 0x20000000u | (*(volatile DWORD *)0xED8610 ? 0x300u : 0u) | *(volatile DWORD *)0xF28EF0 << 4 | (*(volatile DWORD *)0xED8408 * 2 - (*(volatile DWORD *)0xED840C ? 1 : 2));
        STW_SETRS(dev, 22, cull);
        if (!k.test) STW_SETRS(dev, 24, 0), STW_SETRS(dev, 25, 5 /*GREATER*/), STW_SETRS(dev, 15, 1);  // (outside its square the picture is empty)
        tss(dev, 0, kTss[0], 3 /*CLAMP*/), tss(dev, 0, kTss[1], 3);
        ok = !FAILED(((SpSetTex_t)VT(dev, SPV_SETTEX))(dev, 0, tex)) && !FAILED(((DrmStream_t)VT(dev, DRMV_STREAM))(dev, 0, q->vb, 24)) &&
             (!lit || !FAILED(((DrmStream_t)VT(dev, DRMV_STREAM))(dev, 1, q->nb, 12))) && !FAILED(((DrmIdx_t)VT(dev, DRMV_INDICES))(dev, q->ib, 0));
        *nv = q->nv, *ni = q->ni;
        if (ok) {
            if (g_drkIn) g_drkLike = q->wall, DrkSelect(id, q->part, at);  // (v4.4.0 LOOSE: as bright as the thing it lies on)
            else ((int(__cdecl *)(unsigned))0x404EA0)(id);
            ok = !FAILED(((StwDip_t)VT(dev, STWV_DIP))(dev, 5, 0, (UINT)*nv, 0, (UINT)*ni - 2));
        }
    } __finally {
        g_drkLike = NULL;
        ((SpSetTex_t)VT(dev, SPV_SETTEX))(dev, 0, k.tex);
        if (k.tex) ((Release_t)VT(k.tex, VT_RELEASE))(k.tex);  // (GetTexture AddRef'd)
        tss(dev, 0, kTss[0], k.u), tss(dev, 0, kTss[1], k.v);
        STW_SETRS(dev, 22, k.cull);
        if (!k.test) STW_SETRS(dev, 15, 0), STW_SETRS(dev, 24, k.ref), STW_SETRS(dev, 25, k.func);
    }
    return ok;
}
static void SpotOn(const BYTE *wall, int lit)
{
    static LONG s_frame = -1;
    void *const dev = DEV;
    const SpotPart *q;
    int i = 0;
    unsigned h;
    if (dev != g_spot.dev || g_dofHfGameHeld || !*(volatile int *)0xFD6C78) return;  // (the walls' depth of dof.inc: the wall has laid it down already)
    if ((*(volatile DWORD *)0xFD5A90 << 16 | (*(volatile DWORD *)0xFD5A94 & 0xFFFF)) != g_spot.room) return;  // (another room already: the frame's end sees to it)
    if (s_frame != g_fxFrame) {  // once a picture: the room's part was changed since the last one (a cell's light)
        int j, other = 0;
        s_frame = g_fxFrame;
        for (j = 0; j < 2; ++j) {
            SpotBank *const b = &g_spot.b[j];
            const BYTE *const m = SpotModel(j);
            if (b->file && m && m != b->model && m > b->file && m < b->file + b->size && DrkRoomStands()) b->model = m, b->sig = SpotSig(m), other = 1;
        }
        if (other) SpotParts();
    }
    if (!g_spot.n) return;
    for (h = (unsigned)(ULONG_PTR)wall * 2654435761u >> 21; (i = g_spot.hash[h]) != 0 && g_spot.part[i - 1].wall != wall; h = (h + 1) & (SPOT_HASH - 1)) {}
    for (; i; i = q->next) {
        const BYTE *const r = wall + *(const int *)(wall + 8);
        q = &g_spot.part[i - 1];
        if (g_spot.tex[q->tex].state != 1 || !q->ib || (lit && !q->nb)) continue;
        if (*(const int *)(r + 0x20) != q->wallNi || *(const int *)(r + 0x24) != q->wallNv) continue;  // (another mesh lies there now)
        if (StwTrisGone(wall, q->ord, q->nt)) { ++g_spot.hidden; continue; }
        if (SpotDraw(dev, q, lit)) ++g_spot.drawn;
        else {
            static int s_bad;
            if (((HRESULT(STDMETHODCALLTYPE *)(void *))VT(dev, 3 /*TestCooperativeLevel*/))(dev) == 0 && ++s_bad >= 3) SpotDie("the device refused a spot three times");
        }
    }
}
static void __cdecl SpotAfter(const BYTE *wall, int lit)  // the game's part is drawn
{
    if (g_spotOff || !g_spot.files) return;
    __try {
        SpotOn(wall, lit);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        SpotDie("a fault while a spot was drawn");
    }
}
static const BYTE *SpotPartAt(int i) { return i < g_spot.own ? g_spot.part[i].part : NULL; }  // dark_mesh.inc g_drmSpot (v4.4.0 LOOSE: a loose thing is not cut, so its paint is not)
// ---------------------------------------------------------------- the switch
static void SpotReadIni(int atInit)  // the start (DllMain), and an edit of the ini outside the game (items.inc SpIniPoll)
{
    const int v = atInit ? IniInt("Textures", "PaintedSpots") != 0 : g_iniFallback ? g_spotOn : GetPrivateProfileIntA("Textures", "PaintedSpots", g_spotOn, g_iniPath) != 0;
    if (atInit) {
        int k;
        g_drmSpot = SpotPartAt;
        for (k = 0; k < (int)(sizeof kSpotUse / sizeof kSpotUse[0]); ++k)
            if (!SiteOk(&kSpotUse[k])) {
                char why[80];
                sprintf_s(why, sizeof why, "%08lX is not the game's code (another version?)", kSpotUse[k].va);
                SpotDie(why);
                break;
            }
    }
    if (v == g_spotOn) return;
    g_spotOn = v;  // (the next frame's end does the rest)
    Log("painted spots: %s ([Textures] PaintedSpots=%d)", v ? "on" : "off", v);
}
