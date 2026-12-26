// v3.91.1 SEE: See Through Walls: our copy of the room's triangles, and of the things in it (included by walls.inc; the asking: walls_see.h).
// The room's own two models (0xFD6C50, 0xFD6C64), lists 0 and 1, as the game's drawer reads them (dark_mesh.inc reads the same): once a room, a slice a
// picture: most rooms take one to four pictures, the largest some twenty. Everything else that comes through the map drawer's two calls (doors, crates, trains, glass) is a thing with the
// matrix it is drawn with: its mesh is copied when it first comes near, its place is taken anew in every picture (and asked in the next one).
// The game's data is only read. Memory: 36 bytes a triangle and 24 for the tree (the largest room 6.4 MB, most 1 to 4), given back with the room.
#define STW_ROOM_MS 8.0     // work a picture while a room's copy is made (the first pictures after a door; the last piece may take up to 2 ms more) ...
#define STW_THING_MS 1.0    // ... and for the things after that
#define STW_MESHES 96
#define STW_ROOM_TRIS 400000  // (the most in the game: 111567)
#define STW_THING_TRIS 60000
enum { STWW_NONE, STWW_COPY, STWW_TREE, STWW_READY, STWW_NO };
typedef struct { const BYTE *part; DWORD sig; SeeMesh m; int state; LONG seen; } StwMesh;
static struct {
    SeeWorld w;
    int state;
    const BYTE *model[2], *lo[2], *hi[2];  // the models; the first and the last of their parts
    DWORD room, sig;
    int k, li, left;                       // the part at work: model, list, how many are left in it
    const BYTE *p;
    int cap, parts, pictures;
    double ms, worst;
    StwMesh mesh[STW_MESHES];
    LONG frame;                            // the things of this picture so far
    SeeInst now[SEE_INST];
    int n;
} g_stwWorld;
static volatile LONG g_stwWorldQ;

static double StwMs(__int64 t0)
{
    LARGE_INTEGER t, f;
    QueryPerformanceCounter(&t), QueryPerformanceFrequency(&f);
    return f.QuadPart > 0 ? 1000.0 * (double)(t.QuadPart - t0) / (double)f.QuadPart : 0.0;
}
static const BYTE *StwModel(int k)  // 0 the room's model, 1 the extra one (NULL: none)
{
    const BYTE *const m = *(const BYTE *const volatile *)(ULONG_PTR)(0xFD6C5Cu + 0x14u * (unsigned)k);
    return m && *(const DWORD *)m == 0xFC030001u ? m : NULL;
}
static void StwMeshFree(StwMesh *q)
{
    int i;
    for (i = 0; i < g_stwWorld.w.ni; ++i) if (g_stwWorld.w.inst[i].m == &q->m) g_stwWorld.w.ni = 0;  // (nobody may point at it any more)
    for (i = 0; i < g_stwWorld.n; ++i) if (g_stwWorld.now[i].m == &q->m) g_stwWorld.n = 0;
    if (q->m.tri) HeapFree(GetProcessHeap(), 0, q->m.tri);
    memset(q, 0, sizeof *q);
}
static void StwWorldDrop(void)
{
    int i;
    void *const mem = g_stwWorld.w.room.tri;
    for (i = 0; i < STW_MESHES; ++i)
        if (g_stwWorld.mesh[i].part) StwMeshFree(&g_stwWorld.mesh[i]);
    memset(&g_stwWorld, 0, sizeof g_stwWorld);
    if (mem) VirtualFree(mem, 0, MEM_RELEASE);
    SeeForget(&g_stwCut);
}
static int StwPartOk(const BYTE *part, const BYTE **r, int *ni, int *nv)  // the part's mesh, with numbers that can be
{
    const int o = *(const int *)(part + 8);
    if (o <= 0 || o > 0x4000000) return 0;
    *r = part + o, *ni = *(const int *)(*r + 0x20), *nv = *(const int *)(*r + 0x24);
    return *ni >= 3 && *ni <= 0x40000 && *nv >= 3 && *nv <= 0x10000 && *(const int *)(*r + 0x74) > 0 && *(const int *)(*r + 0x74) < 0x4000000 && *(const int *)(*r + 0x78) >= 0 &&
           *(const int *)(*r + 0x78) < 0x4000000;
}
static int StwPartRead(const BYTE *part, SeeTri *o, int most)  // its strip as single triangles; how many
{
    const BYTE *r;
    int ni, nv, i, n = 0;
    if (!StwPartOk(part, &r, &ni, &nv)) return 0;
    {
        const WORD *const ix = (const WORD *)(r + *(const int *)(r + 0x74));
        const BYTE *const vx = r + 0x28 + *(const int *)(r + 0x78);
        for (i = 0; i + 2 < ni && n < most; ++i) {
            const int a = ix[i], b = ix[i + 1], c = ix[i + 2];
            if (a == b || b == c || a == c || a >= nv || b >= nv || c >= nv) continue;
            SeeTriSet(&o[n], (const float *)(vx + 24 * a), (const float *)(vx + 24 * b), (const float *)(vx + 24 * c));
            if (_finite(o[n].a[0] + o[n].a[1] + o[n].a[2] + o[n].u[0] + o[n].u[1] + o[n].u[2] + o[n].v[0] + o[n].v[1] + o[n].v[2])) ++n;
        }
    }
    return n;
}
static int StwNextPart(void)  // the next part of the room's lists into g_stwWorld.p; 0: that was the last (as dark_mesh.inc DrmNext)
{
    for (;;) {
        if (g_stwWorld.left > 0 && g_stwWorld.p) {
            const int next = *(const int *)g_stwWorld.p;
            if (--g_stwWorld.left > 0 && next > 0) return g_stwWorld.p += next, 1;
            g_stwWorld.left = 0, g_stwWorld.p = NULL;
        }
        if (++g_stwWorld.li > 1) g_stwWorld.li = 0, ++g_stwWorld.k;
        if (g_stwWorld.k > 1) return 0;
        {
            const BYTE *const m = g_stwWorld.model[g_stwWorld.k];
            const int o = m ? *(const int *)(m + 8 + 4 * g_stwWorld.li) : 0;
            if (!o || *(const int *)(m + o) <= 0 || *(const int *)(m + o) > 4096) continue;
            return g_stwWorld.left = *(const int *)(m + o), g_stwWorld.p = m + o + *(const int *)(m + o + 4), 1;
        }
    }
}
static DWORD StwWorldSig(const BYTE *a, const BYTE *b)
{
    DWORD s = 0;
    int i;
    for (i = 0; i < 8; ++i) s = s * 31u + (a ? ((const DWORD *)a)[i] : 0u), s = s * 31u + (b ? ((const DWORD *)b)[i] : 0u);
    return s;
}
static void StwWorldStart(const BYTE *a, const BYTE *b, DWORD room, DWORD sig)
{
    int n = 0;
    BYTE *mem;
    StwWorldDrop();
    g_stwWorld.model[0] = a, g_stwWorld.model[1] = b, g_stwWorld.room = room, g_stwWorld.sig = sig, g_stwWorld.state = STWW_NO;
    for (g_stwWorld.li = -1; StwNextPart();) {
        const BYTE *const p = g_stwWorld.p, *r;
        const int k = g_stwWorld.k;
        int ni, nv;
        if (!g_stwWorld.lo[k] || p < g_stwWorld.lo[k]) g_stwWorld.lo[k] = p;
        if (p > g_stwWorld.hi[k]) g_stwWorld.hi[k] = p;
        if (StwPartOk(p, &r, &ni, &nv)) n += ni - 2;
    }
    if (n < 1 || n > STW_ROOM_TRIS) {
        if (LogQuota(&g_stwWorldQ, 40)) LogV("see through walls: room %lu:%lX: %d triangles: nothing opens here", room >> 16, room & 0xFFFF, n);
        return;
    }
    // (the tree has about half as many nodes as triangles; with fewer the last pieces are only larger)
    mem = VirtualAlloc(NULL, (SIZE_T)n * sizeof(SeeTri) + ((SIZE_T)n * 3 / 4 + 8) * sizeof(SeeNode), MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE);
    if (!mem) {
        if (LogQuota(&g_stwWorldQ, 40)) Log("see through walls: room %lu:%lX: no memory for %d triangles: nothing opens here", room >> 16, room & 0xFFFF, n);
        return;
    }
    g_stwWorld.w.room.tri = (SeeTri *)mem, g_stwWorld.w.room.node = (SeeNode *)(mem + (SIZE_T)n * sizeof(SeeTri)), g_stwWorld.w.room.maxNode = n * 3 / 4 + 8;
    g_stwWorld.cap = n, g_stwWorld.k = 0, g_stwWorld.li = -1, g_stwWorld.left = 0, g_stwWorld.p = NULL, g_stwWorld.state = STWW_COPY;
}
static void StwMeshWork(__int64 t0)  // things that came near and have no mesh yet
{
    int i;
    for (i = 0; i < STW_MESHES && StwMs(t0) < STW_THING_MS; ++i) {
        StwMesh *const q = &g_stwWorld.mesh[i];
        const BYTE *r;
        int ni, nv;
        if (!q->part || (q->state != STWW_COPY && q->state != STWW_TREE) || (DWORD)(g_fxFrame - q->seen) > 3u) continue;
        if (q->state == STWW_COPY) {
            q->state = STWW_NO;
            if (!StwPartOk(q->part, &r, &ni, &nv) || ni > STW_THING_TRIS) continue;
            q->m.tri = (SeeTri *)HeapAlloc(GetProcessHeap(), 0, (SIZE_T)ni * sizeof(SeeTri) + (SIZE_T)(ni + 8) * sizeof(SeeNode));
            if (!q->m.tri) continue;
            q->m.node = (SeeNode *)(q->m.tri + ni), q->m.maxNode = ni + 8;
            q->m.nt = StwPartRead(q->part, q->m.tri, ni);
            if (q->m.nt < 1) continue;
            SeeBegin(&q->m), q->state = STWW_TREE;
        }
        while (StwMs(t0) < STW_THING_MS) {
            int did = 0, k = 1;
            while (did < 1000 && (k = SeeSplit(&q->m)) > 0) did += k;
            if (!k) { q->state = STWW_READY; break; }
        }
    }
}
static int StwWorldReady(int fresh)  // once a picture: a slice of the work; 1 = the room can be asked
{
    LARGE_INTEGER t0;
    const BYTE *a, *b;
    DWORD room, sig;
    double ms;
    if (!fresh) return g_stwWorld.state == STWW_READY;
    if (!DrkRoomStands()) {  // the next room is being read in
        if (g_stwWorld.state != STWW_NONE) StwWorldDrop();
        return 0;
    }
    a = StwModel(0), b = StwModel(1), room = *(volatile const DWORD *)0xFD5A90 << 16 | (*(volatile const DWORD *)0xFD5A94 & 0xFFFF), sig = StwWorldSig(a, b);
    if (g_stwWorld.state == STWW_NONE || g_stwWorld.model[0] != a || g_stwWorld.model[1] != b || g_stwWorld.room != room || g_stwWorld.sig != sig) StwWorldStart(a, b, room, sig);
    if (g_stwWorld.state == STWW_NO) return 0;
    QueryPerformanceCounter(&t0);
    if (g_stwWorld.state == STWW_READY) {
        StwMeshWork(t0.QuadPart);
        return 1;
    }
    if (g_stwWorld.state == STWW_COPY)
        do {
            if (!StwNextPart()) {
                SeeBegin(&g_stwWorld.w.room), g_stwWorld.state = g_stwWorld.w.room.nt > 0 ? STWW_TREE : STWW_NO;
                break;
            }
            if (*(const short *)(g_stwWorld.p + 0x18)) continue;  // (it moves by a matrix of its own: a thing)
            g_stwWorld.w.room.nt += StwPartRead(g_stwWorld.p, g_stwWorld.w.room.tri + g_stwWorld.w.room.nt, g_stwWorld.cap - g_stwWorld.w.room.nt), ++g_stwWorld.parts;
        } while (StwMs(t0.QuadPart) < STW_ROOM_MS);
    while (g_stwWorld.state == STWW_TREE && StwMs(t0.QuadPart) < STW_ROOM_MS) {
        int did = 0, k = 1;
        while (did < 2000 && (k = SeeSplit(&g_stwWorld.w.room)) > 0) did += k;
        if (!k) g_stwWorld.state = STWW_READY;
    }
    ms = StwMs(t0.QuadPart), g_stwWorld.ms += ms, ++g_stwWorld.pictures;
    if (ms > g_stwWorld.worst) g_stwWorld.worst = ms;
    if (g_stwWorld.state != STWW_READY) return 0;
    if (LogQuota(&g_stwWorldQ, 40))
        LogV("see through walls: room %lu:%lX: %d triangles of %d parts, %d nodes, %.1f ms in %d picture(s), at most %.1f in one", room >> 16, room & 0xFFFF,
             g_stwWorld.w.room.nt, g_stwWorld.parts, g_stwWorld.w.room.nn, g_stwWorld.ms, g_stwWorld.pictures, g_stwWorld.worst);
    return 1;
}
static void StwThings(void)  // the things of the picture before are asked in this one
{
    if (g_stwWorld.frame == g_fxFrame) return;
    g_stwWorld.w.ni = (DWORD)(g_fxFrame - g_stwWorld.frame) <= 3u ? g_stwWorld.n : 0;
    memcpy(g_stwWorld.w.inst, g_stwWorld.now, (size_t)g_stwWorld.w.ni * sizeof(SeeInst));
    g_stwWorld.n = 0, g_stwWorld.frame = g_fxFrame;
}
static void StwWorldBox(const float *box, const float *m, float *lo, float *hi)  // box lo xyz ., hi xyz . through m
{
    int i, k;
    for (k = 0; k < 3; ++k) lo[k] = 1e30f, hi[k] = -1e30f;
    for (i = 0; i < 8; ++i)
        for (k = 0; k < 3; ++k) {
            const float v = box[i & 1 ? 4 : 0] * m[k] + box[i & 2 ? 5 : 1] * m[4 + k] + box[i & 4 ? 6 : 2] * m[8 + k] + m[12 + k];
            if (v < lo[k]) lo[k] = v;
            if (v > hi[k]) hi[k] = v;
        }
}
static int StwToWorld(const float *o, float *w)  // object -> clip (this picture's) into object -> world; 0 = no such thing
{
    int i, j, k;
    for (i = 0; i < 4; ++i)
        for (j = 0; j < 4; ++j) {
            double s = 0.0;
            for (k = 0; k < 4; ++k) s += (double)o[4 * i + k] * g_stwF.inv[4 * k + j];
            w[4 * i + j] = (float)s;
        }
    if (!(fabsf(w[15] - 1.0f) < 0.05f)) return 0;
    w[3] = w[7] = w[11] = 0.0f, w[15] = 1.0f;
    return 1;
}
static int StwFar(const float *lo, const float *hi)  // it stands neither between her and the eye nor near her
{
    int k;
    for (k = 0; k < 3; ++k) {
        const float a = g_stwF.eye[k], b = g_stwF.feet[k];
        if (!(lo[k] < (a > b ? a : b) + 300.0f) || !(hi[k] > (a > b ? b : a) - 400.0f)) return 1;
    }
    return 0;
}
static void StwThingSeen(const BYTE *part)  // a part that is about to be drawn: not the room's own? then where it stands
{
    const int own = *(const short *)(part + 0x18), at = *(const int *)(part + 0x14);
    const float *const o = own ? STW_PARTMAT : STW_MAT;
    StwMesh *q = NULL, *old = NULL;
    const BYTE *r;
    float w[16], lo[3], hi[3], big = 0.0f;
    double inv[16];
    SeeInst *in;
    int i, j, k, ni, nv, hers = 1;
    DWORD sig;
    if (g_stwWorld.state != STWW_READY || g_stwWorld.n >= SEE_INST) return;
    for (k = 0; k < 2 && !own; ++k)
        if (g_stwWorld.lo[k] && part >= g_stwWorld.lo[k] && part <= g_stwWorld.hi[k]) return;
    if (at) {  // far from her and the eye: nothing to do (its box: as the game's own cull asks it, before a matrix of its own)
        if (!StwToWorld(STW_MAT, w)) return;
        StwWorldBox((const float *)(part + at), w, lo, hi);
        if (!own && StwFar(lo, hi)) return;
    }
    if (!StwToWorld(o, w)) return;
    if (!StwPartOk(part, &r, &ni, &nv)) return;
    sig = (DWORD)(ULONG_PTR)r * 31u + (DWORD)ni * 7919u + (DWORD)nv;
    for (i = 0; i < STW_MESHES && !q; ++i) {
        StwMesh *const c = &g_stwWorld.mesh[i];
        if (c->part == part) q = c;
        else if (!old || (old->part && (!c->part || (DWORD)(g_fxFrame - c->seen) > (DWORD)(g_fxFrame - old->seen)))) old = c;
    }
    if (q && q->sig != sig) StwMeshFree(q);
    if (!q) {
        if (!old || (old->part && (DWORD)(g_fxFrame - old->seen) < 60u)) return;  // (more of them than we keep)
        if (old->part) StwMeshFree(old);
        q = old;
    }
    if (!q->part) q->part = part, q->sig = sig, q->state = STWW_COPY;
    q->seen = g_fxFrame;
    if (q->state != STWW_READY || q->m.nn < 1) return;
    {
        const SeeNode *const n = &q->m.node[0];
        const float box[8] = { n->lo[0], n->lo[1], n->lo[2], 1.0f, n->hi[0], n->hi[1], n->hi[2], 1.0f };
        StwWorldBox(box, w, lo, hi);
    }
    if (StwFar(lo, hi)) return;
    for (k = 0; k < 3; ++k) {
        const float a = k == 1 ? g_stwF.feet[1] - g_stwF.high : g_stwF.feet[k] - 45.0f, b = k == 1 ? g_stwF.feet[1] : g_stwF.feet[k] + 45.0f;
        if (hi[k] - lo[k] > big) big = hi[k] - lo[k];
        if (hi[k] < a || lo[k] > b) hers = 0;
    }
    if (hers && big < 260.0f) return;  // something small at her own place: in her hand, or what she stands in
    if (!StwInvert(w, inv)) return;
    in = &g_stwWorld.now[g_stwWorld.n++];
    in->m = &q->m;
    for (k = 0; k < 3; ++k) {
        in->lo[k] = lo[k], in->hi[k] = hi[k];
        for (j = 0; j < 4; ++j) in->in[4 * k + j] = (float)inv[4 * j + k];
    }
}
