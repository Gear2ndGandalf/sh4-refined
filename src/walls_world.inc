// v3.91.1 SEE: See Through Walls: our copy of the room's triangles, and of the things in it (included by walls.inc; the asking: walls_see.h).
// The room's own two models (0xFD6C50, 0xFD6C64), lists 0 and 1, as the game's drawer reads them (dark_mesh.inc reads the same): once a room, a slice a
// picture: most rooms take one to four pictures, the largest some twenty. Everything else that comes through the map drawer's two calls (doors, crates, trains, glass) is a thing with the
// matrix it is drawn with: its mesh is copied when it first comes near, its place is taken anew in every picture (and asked in the next one).
// v3.91.2 GROUP: then its groups are made (walls_group.h) and each part's triangles sorted by group, into an index list of our own beside the game's (which is
// only read): StwSplit. A part that the Darkness draws from a finer copy (dark_mesh.inc) gets a second list, made when it is first needed.
// The game's data is only read. Memory: 40 bytes a triangle, 24 for the tree, 120 a group (the largest room 9 MB, most 1.5 to 6) and 6 for the lists, given
// back with the room; and while the groups are made 85 to 100 a triangle.
#define STW_ROOM_MS 8.0     // work a picture while a room's copy is made (the first pictures after a door; the last piece may take up to 2 ms more) ...
#define STW_THING_MS 1.0    // ... and for the things after that
#define STW_MESHES 96
#define STW_ROOM_TRIS 400000  // (the most in the game: 111567)
#define STW_THING_TRIS 60000
#define STW_PARTS 1024        // parts of a room that we sort (the most in the game: 235)
enum { STWW_NONE, STWW_COPY, STWW_GROUP, STWW_TREE, STWW_TOUCH, STWW_SORT, STWW_READY, STWW_NO };
typedef struct { const BYTE *part; DWORD sig; SeeMesh m; int state; LONG seen; } StwMesh;
typedef struct { int group, at, n; } StwRun;                 // triangles at .. at + n - 1 of a list are this group's
typedef struct { int state, nv, ni; void *ib; StwRun *run; } StwSplit;  // for so many vertices and indices in the draw; state 1 there, -1 cannot be made
typedef struct { const BYTE *part; int first, nt, nv, ni, runs; StwRun *run; StwSplit s[2]; } StwPart;  // its triangles' ids from .first on; its groups; the lists: the game's mesh, the finer one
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
    short slot[SEE_INST], root[STW_MESHES];  // their places in mesh[]; the first one of the same object, -1: not there
    int n;
    Group *grp;                            // the groups, the group of each triangle ...
    unsigned short *of;
    int ng;
    GrpJob job;
    void *space;                           // ... and the working space while they are made
    StwPart *pt;                           // the room's own parts, and where to find one
    int npt, sorted;
    short hash[2 * STW_PARTS];
    BYTE now_[GRP_MOST];                   // the levels of the part at hand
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
    const int slot = (int)(q - g_stwWorld.mesh);
    for (i = 0; i < g_stwWorld.w.ni; ++i) if (g_stwWorld.w.inst[i].m == &q->m) g_stwWorld.w.ni = 0;  // (nobody may point at it any more)
    for (i = 0; i < g_stwWorld.n; ++i) if (g_stwWorld.now[i].m == &q->m) g_stwWorld.n = 0;
    ShowDrop(&g_stwShow, SHOW_THING0 + slot), g_stwWorld.root[slot] = -1;
    if (q->m.tri) HeapFree(GetProcessHeap(), 0, q->m.tri);
    memset(q, 0, sizeof *q);
}
static void StwIbFree(void **o)  // (guarded as StwTexFree: forgotten if its device is gone already)
{
    void *const b = *o;
    *o = NULL;
    __try {
        if (b) ((Release_t)VT(b, VT_RELEASE))(b);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        static int s_said;
        if (!s_said++) Log("see through walls: an index list of an older Direct3D device was gone already: forgotten (logged once)");
    }
}
static void StwSplitFree(StwSplit *s)
{
    StwIbFree(&s->ib);
    if (s->run) HeapFree(GetProcessHeap(), 0, s->run);
    memset(s, 0, sizeof *s);
}
static void StwSplitsFree(void)  // the lists alone: another device
{
    int i;
    for (i = 0; i < g_stwWorld.npt && g_stwWorld.pt; ++i) StwSplitFree(&g_stwWorld.pt[i].s[0]), StwSplitFree(&g_stwWorld.pt[i].s[1]);
}
static void StwFigFree(void), StwFigIbFree(void);  // v3.95.1 WALL2: walls_fig.inc
static const SeeMesh *StwFigNow(const unsigned short **of);
static void StwWorldDrop(void)
{
    int i;
    void *const space = g_stwWorld.space;
    void *const mem = g_stwWorld.w.room.tri;
    for (i = 0; i < STW_MESHES; ++i)
        if (g_stwWorld.mesh[i].part) StwMeshFree(&g_stwWorld.mesh[i]);
    StwSplitsFree();
    StwFigFree();  // v3.95.1 WALL2
    for (i = 0; i < g_stwWorld.npt && g_stwWorld.pt; ++i) if (g_stwWorld.pt[i].run) HeapFree(GetProcessHeap(), 0, g_stwWorld.pt[i].run);
    memset(&g_stwWorld, 0, sizeof g_stwWorld);
    if (mem) VirtualFree(mem, 0, MEM_RELEASE);
    if (space) VirtualFree(space, 0, MEM_RELEASE);
    ShowForget(&g_stwShow);
}
static int StwPartOk(const BYTE *part, const BYTE **r, int *ni, int *nv)  // the part's mesh, with numbers that can be
{
    const int o = *(const int *)(part + 8);
    if (o <= 0 || o > 0x4000000) return 0;
    *r = part + o, *ni = *(const int *)(*r + 0x20), *nv = *(const int *)(*r + 0x24);
    return *ni >= 3 && *ni <= 0x40000 && *nv >= 3 && *nv <= 0x10000 && *(const int *)(*r + 0x74) > 0 && *(const int *)(*r + 0x74) < 0x4000000 && *(const int *)(*r + 0x78) >= 0 &&
           *(const int *)(*r + 0x78) < 0x4000000;
}
static int StwStripNext(const WORD *ix, const BYTE *vx, int ni, int nv, int *at)  // the next triangle of a strip that is one; 0 = no more
{
    int i;
    for (i = *at + 1; i + 2 < ni; ++i) {
        const int a = ix[i], b = ix[i + 1], c = ix[i + 2];
        const float *x, *y, *z;
        if (a == b || b == c || a == c || a >= nv || b >= nv || c >= nv) continue;
        x = (const float *)(vx + 24 * a), y = (const float *)(vx + 24 * b), z = (const float *)(vx + 24 * c);
        if (_finite(x[0] + x[1] + x[2]) && _finite(y[0] + y[1] + y[2]) && _finite(z[0] + z[1] + z[2])) return *at = i, 1;
    }
    return 0;
}
static int StwPartRead(const BYTE *part, SeeTri *o, int most)  // its strip as single triangles; how many
{
    const BYTE *r;
    int ni, nv, i = -1, n = 0;
    if (!StwPartOk(part, &r, &ni, &nv)) return 0;
    {
        const WORD *const ix = (const WORD *)(r + *(const int *)(r + 0x74));
        const BYTE *const vx = r + 0x28 + *(const int *)(r + 0x78);
        for (; n < most && StwStripNext(ix, vx, ni, nv, &i); ++n) {
            SeeTriSet(&o[n], (const float *)(vx + 24 * ix[i]), (const float *)(vx + 24 * ix[i + 1]), (const float *)(vx + 24 * ix[i + 2]));
            o[n].id = n;
        }
    }
    return n;
}
static StwPart *StwPartOf(const BYTE *part)  // the room's own part, NULL: a thing
{
    unsigned h = (unsigned)(ULONG_PTR)part * 2654435761u >> 21;  // (2 x STW_PARTS places)
    int i;
    for (; (i = g_stwWorld.hash[h]) != 0; h = (h + 1) & (2 * STW_PARTS - 1)) if (g_stwWorld.pt[i - 1].part == part) return &g_stwWorld.pt[i - 1];
    return NULL;
}
static void StwPartNote(const BYTE *part, int first, int nt)  // the room's copy goes on with nt triangles of this part
{
    unsigned h = (unsigned)(ULONG_PTR)part * 2654435761u >> 21;
    StwPart *q;
    const BYTE *r;
    int i;
    for (i = 0; i < nt; ++i) g_stwWorld.w.room.tri[first + i].id = first + i;
    g_stwWorld.w.room.nt = first + nt;
    if (nt < 1 || g_stwWorld.npt >= STW_PARTS) return;  // (more parts than we sort: they stay whole)
    q = &g_stwWorld.pt[g_stwWorld.npt];
    memset(q, 0, sizeof *q);
    if (!StwPartOk(part, &r, &q->ni, &q->nv)) return;
    q->part = part, q->first = first, q->nt = nt;
    while (g_stwWorld.hash[h]) h = (h + 1) & (2 * STW_PARTS - 1);
    g_stwWorld.hash[h] = (short)++g_stwWorld.npt;
}
static void StwGroupStart(void)
{
    SeeMesh *const m = &g_stwWorld.w.room;
    const int most = g_stwWorld.job.maxG;
    g_stwWorld.state = STWW_NO;
    if (m->nt < 1) return;
    g_stwWorld.space = VirtualAlloc(NULL, GrpBytes(m->nt), MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE);
    if (!g_stwWorld.space) {
        if (LogQuota(&g_stwWorldQ, 40)) Log("see through walls: room %lu:%lX: no working space for the groups of %d triangles: nothing opens here", g_stwWorld.room >> 16, g_stwWorld.room & 0xFFFF, m->nt);
        return;
    }
    GrpBegin(&g_stwWorld.job, m->tri, m->nt, g_stwWorld.grp, most, g_stwWorld.of, g_stwWorld.space);
    g_stwWorld.job.ray = CamGameQuery;  // v4.7.0 FOOT: the room stands, its collision with it
    g_stwWorld.state = STWW_GROUP;
}
static void StwGroupEnd(void)
{
    g_stwWorld.ng = g_stwWorld.job.ng, g_stwWorld.w.of = g_stwWorld.of, g_stwWorld.sorted = 0, g_stwWorld.state = STWW_SORT;
}
static int StwRunsMake(StwPart *q)  // which groups this part has, in the order in which they come first, what hangs on one of them behind it (they go together: one draw); 0 = no memory
{
    static int s_at[GRP_MOST], s_next[GRP_MOST], s_last[GRP_MOST], s_first[GRP_MOST];  // place + 1 in run[], by group; the groups that hang together: the next one, the last one; the first ones
    int i, k, n = 0, at = 0, firsts = 0;
    StwRun *run;
    for (i = 0; i < q->nt; ++i) {
        const int g = g_stwWorld.of[q->first + i], up = g_stwWorld.grp[g].parent ? g_stwWorld.grp[g].parent : g;
        if (s_at[g]) continue;
        s_at[g] = ++n, s_next[g] = 0;
        if (s_last[up]) s_next[s_last[up] - 1] = g + 1; else s_first[firsts++] = g;
        s_last[up] = g + 1;
    }
    for (i = n = 0; i < firsts; ++i) for (k = s_first[i] + 1; k; k = s_next[k - 1]) s_at[k - 1] = ++n;
    run = (StwRun *)HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, (SIZE_T)n * sizeof *run);
    for (i = 0; i < q->nt; ++i) { const int g = g_stwWorld.of[q->first + i]; if (run) run[s_at[g] - 1].group = g, ++run[s_at[g] - 1].n; }
    for (i = 0; i < q->nt; ++i) { const int g = g_stwWorld.of[q->first + i]; s_at[g] = 0, s_last[g] = s_last[g_stwWorld.grp[g].parent] = 0; }
    if (!run) return 0;
    for (i = 0; i < n; ++i) run[i].at = at, at += run[i].n;
    q->run = run, q->runs = n;
    return 1;
}
static int StwLine(const float *a, const float *b, const float *c)  // a triangle so thin that it is a line
{
    SeeTri t;
    float n[3];
    SeeTriSet(&t, a, b, c), SeeNormal(&t, n);
    return !(SeeDot(n, n) > 1e-4f * (SeeDot(t.u, t.u) + SeeDot(t.v, t.v)));
}
static int StwOn(const float *p, const float *a, const float *b, const float *c)  // p lies on this triangle (or a hair beside it)
{
    SeeTri t;
    float n[3], w[3], l, u, v, uu, uv, vv, wu, wv, d;
    int k;
    SeeTriSet(&t, a, b, c), SeeNormal(&t, n), l = SeeDot(n, n);
    for (k = 0; k < 3; ++k) w[k] = p[k] - a[k];
    if (!(l > 1e-9f)) return 0;
    d = SeeDot(n, w);
    if (d * d > 0.25f * l) return 0;
    uu = SeeDot(t.u, t.u), uv = SeeDot(t.u, t.v), vv = SeeDot(t.v, t.v), wu = SeeDot(w, t.u), wv = SeeDot(w, t.v), d = uu * vv - uv * uv;
    if (!(d > 1e-9f)) return 0;
    u = (wu * vv - wv * uv) / d, v = (wv * uu - wu * uv) / d;
    return u > -0.002f && v > -0.002f && u + v < 1.004f;
}
// The part's strip (or the finer one that stands on the device) as a list of triangles, sorted by group, each the way round it was drawn.
// The finer copy keeps the order of the game's triangles (dark_mesh_sim.h): each piece lies on the triangle at hand or on one that comes later.
static int StwSplitMake(void *dev, StwPart *q, StwSplit *s, int nv, int ni)
{
    const BYTE *r, *vx, *fv = NULL, *fb = NULL;
    const WORD *ix, *fx;
    WORD *out = NULL;
    void *vb = NULL, *ib = NULL;
    UINT stride = 0, base = 0;
    int i, k, j = -1, id = q->first - 1, n0, v0, total = 0, ok = 0;
    const int fine = nv != q->nv || ni != q->ni;
    memset(s, 0, sizeof *s), s->state = -1, s->nv = nv, s->ni = ni;
    if (!StwPartOk(q->part, &r, &n0, &v0) || n0 != q->ni || v0 != q->nv || nv < 3 || nv > 0x10000 || ni < 3 || ni > 0x100000) return 0;
    ix = (const WORD *)(r + *(const int *)(r + 0x74)), vx = r + 0x28 + *(const int *)(r + 0x78);
    s->run = (StwRun *)HeapAlloc(GetProcessHeap(), 0, (SIZE_T)q->runs * sizeof *s->run);
    if (!s->run) return 0;
    if (fine) {  // (a list of ours has as many triangles as the strip has places, at most)
        if (FAILED(((SpGetStream_t)VT(dev, SPV_GETSTREAM))(dev, 0, &vb, &stride))) vb = NULL;
        if (FAILED(((DofGetIdx_t)VT(dev, STWV_GETIDX))(dev, &ib, &base))) ib = NULL;
    }
    __try {
        typedef HRESULT(STDMETHODCALLTYPE *Lock_t)(void *, UINT, UINT, BYTE **, DWORD);
        typedef HRESULT(STDMETHODCALLTYPE *Unlock_t)(void *);
        BYTE *p = NULL;
        int pass;
        if (fine && (!vb || !ib || base || stride != 24)) __leave;
        if (fine && (FAILED(((Lock_t)VT(vb, STWB_LOCK))(vb, 0, 24u * (UINT)nv, (BYTE **)&fv, 0x10 /*READONLY*/)) || !fv)) { fv = NULL; __leave; }
        if (fine && (FAILED(((Lock_t)VT(ib, STWB_LOCK))(ib, 0, 2u * (UINT)ni, (BYTE **)&fb, 0x10)) || !fb)) { fb = NULL; __leave; }
        fx = fine ? (const WORD *)fb : ix;
        out = (WORD *)HeapAlloc(GetProcessHeap(), 0, 6 * (SIZE_T)ni);
        if (!out) __leave;
        for (pass = 0; pass < 2; ++pass) {  // counted; then laid down
            if (pass) for (i = 0, total = 0; i < q->runs; ++i) s->run[i].at = total, total += s->run[i].n, s->run[i].n = 0;
            else for (i = 0; i < q->runs; ++i) s->run[i].group = q->run[i].group, s->run[i].at = s->run[i].n = 0;
            for (i = 0, j = -1, id = q->first - 1; i + 2 < ni; ++i) {
                const int a = fx[i], b = fx[i + 1], c = fx[i + 2];
                int g;
                if (a == b || b == c || a == c || a >= nv || b >= nv || c >= nv) continue;
                if (fine) {
                    const float *const x = (const float *)(fv + 24 * a), *const y = (const float *)(fv + 24 * b), *const z = (const float *)(fv + 24 * c);
                    float mid[3];
                    if (StwLine(x, y, z)) continue;  // (a piece without a surface: nothing is lost, and it lies on nothing)
                    for (k = 0; k < 3; ++k) mid[k] = (x[k] + y[k] + z[k]) / 3.0f;
                    while (j < 0 || !StwOn(mid, (const float *)(vx + 24 * ix[j]), (const float *)(vx + 24 * ix[j + 1]), (const float *)(vx + 24 * ix[j + 2])))
                        if (!StwStripNext(ix, vx, n0, v0, &j)) __leave;  // (it is on none of them: not a copy of this part)
                        else ++id;
                } else if (!StwStripNext(ix, vx, n0, v0, &j)) break;
                else {
                    ++id;
                    if (i != j) { i = j - 1, --j, --id; continue; }  // (a triangle that is none, left out in the copy)
                }
                if (id >= q->first + q->nt) break;
                g = g_stwWorld.of[id];
                for (k = 0; k < q->runs && q->run[k].group != g; ++k) {}
                if (k == q->runs) __leave;
                if (pass) {
                    WORD *const o = out + 3 * (s->run[k].at + s->run[k].n);
                    o[0] = fx[i + (i & 1)], o[1] = fx[i + 1 - (i & 1)], o[2] = fx[i + 2];
                }
                ++s->run[k].n;
            }
        }
        if (total < 1) __leave;
        if (FAILED(((HRESULT(STDMETHODCALLTYPE *)(void *, UINT, DWORD, DWORD, DWORD, void **))VT(dev, STWV_MAKEIB))(dev, 6u * (UINT)total, 0, 101 /*INDEX16*/, 1 /*MANAGED*/, &s->ib)) || !s->ib) {
            s->ib = NULL;
            __leave;
        }
        if (FAILED(((Lock_t)VT(s->ib, STWB_LOCK))(s->ib, 0, 6u * (UINT)total, &p, 0)) || !p) __leave;
        memcpy(p, out, 6 * (size_t)total);
        ((Unlock_t)VT(s->ib, STWB_UNLOCK))(s->ib);
        ok = 1;
    } __finally {
        typedef HRESULT(STDMETHODCALLTYPE *Unlock_t)(void *);
        if (fb) ((Unlock_t)VT(ib, STWB_UNLOCK))(ib);
        if (fv) ((Unlock_t)VT(vb, STWB_UNLOCK))(vb);
        if (ib) ((Release_t)VT(ib, VT_RELEASE))(ib);
        if (vb) ((Release_t)VT(vb, VT_RELEASE))(vb);
        if (out) HeapFree(GetProcessHeap(), 0, out);
    }
    if (!ok) StwSplitFree(s), s->state = -1, s->nv = nv, s->ni = ni;
    else s->state = 1;
    return ok;
}
static const StwSplit *StwSplitOf(void *dev, StwPart *q, UINT nv, UINT ni)  // the list for the mesh that is about to be drawn; NULL: none
{
    StwSplit *const s = &q->s[(int)nv != q->nv || (int)ni != q->ni];
    static volatile LONG s_q;
    if (s->state && (s->nv != (int)nv || s->ni != (int)ni)) StwSplitFree(s);  // (another finer copy than before)
    if (!s->state && !StwSplitMake(dev, q, s, (int)nv, (int)ni) && LogQuota(&s_q, 10))
        Log("see through walls: room %lu:%lX: a part of %u indices could not be sorted: it stays whole", g_stwWorld.room >> 16, g_stwWorld.room & 0xFFFF, ni);
    return s->state == 1 ? s : NULL;
}
static void StwSortNext(void)  // the lists of the next part
{
    StwPart *const q = &g_stwWorld.pt[g_stwWorld.sorted];
    if (g_stwWorld.sorted >= g_stwWorld.npt) {
        VirtualFree(g_stwWorld.space, 0, MEM_RELEASE), g_stwWorld.space = NULL, g_stwWorld.state = STWW_READY;
        return;
    }
    ++g_stwWorld.sorted;
    if (StwRunsMake(q) && q->runs > 1) (void)StwSplitOf(DEV, q, (UINT)q->nv, (UINT)q->ni);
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
    int n = 0, most;
    SIZE_T at[5];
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
    most = n + 1 < GRP_MOST ? n + 1 : GRP_MOST;
    at[0] = (SIZE_T)n * sizeof(SeeTri), at[1] = at[0] + ((SIZE_T)n * 3 / 4 + 8) * sizeof(SeeNode), at[2] = at[1] + (SIZE_T)most * sizeof(Group);
    at[3] = at[2] + STW_PARTS * sizeof(StwPart), at[4] = at[3] + (SIZE_T)n * sizeof(unsigned short);
    mem = VirtualAlloc(NULL, at[4], MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE);
    if (!mem) {
        if (LogQuota(&g_stwWorldQ, 40)) Log("see through walls: room %lu:%lX: no memory for %d triangles: nothing opens here", room >> 16, room & 0xFFFF, n);
        return;
    }
    g_stwWorld.w.room.tri = (SeeTri *)mem, g_stwWorld.w.room.node = (SeeNode *)(mem + at[0]), g_stwWorld.w.room.maxNode = n * 3 / 4 + 8;
    g_stwWorld.grp = (Group *)(mem + at[1]), g_stwWorld.pt = (StwPart *)(mem + at[2]), g_stwWorld.of = (unsigned short *)(mem + at[3]), g_stwWorld.job.maxG = most;
    memset(g_stwWorld.root, -1, sizeof g_stwWorld.root);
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
                StwGroupStart();
                break;
            }
            if (*(const short *)(g_stwWorld.p + 0x18)) continue;  // (it moves by a matrix of its own: a thing)
            StwPartNote(g_stwWorld.p, g_stwWorld.w.room.nt, StwPartRead(g_stwWorld.p, g_stwWorld.w.room.tri + g_stwWorld.w.room.nt, g_stwWorld.cap - g_stwWorld.w.room.nt)), ++g_stwWorld.parts;
        } while (StwMs(t0.QuadPart) < STW_ROOM_MS);
    while (g_stwWorld.state == STWW_GROUP && StwMs(t0.QuadPart) < STW_ROOM_MS)
        if (!GrpStep(&g_stwWorld.job) || g_stwWorld.job.phase == GRP_TOUCH) SeeBegin(&g_stwWorld.w.room), g_stwWorld.state = STWW_TREE;
    while (g_stwWorld.state == STWW_TREE && StwMs(t0.QuadPart) < STW_ROOM_MS) {
        int did = 0, k = 1;
        while (did < 2000 && (k = SeeSplit(&g_stwWorld.w.room)) > 0) did += k;
        if (!k) g_stwWorld.job.mesh = &g_stwWorld.w.room, g_stwWorld.state = STWW_TOUCH;
    }
    while (g_stwWorld.state == STWW_TOUCH && StwMs(t0.QuadPart) < STW_ROOM_MS) if (!GrpStep(&g_stwWorld.job)) StwGroupEnd();
    while (g_stwWorld.state == STWW_SORT && StwMs(t0.QuadPart) < STW_ROOM_MS) StwSortNext();
    ms = StwMs(t0.QuadPart), g_stwWorld.ms += ms, ++g_stwWorld.pictures;
    if (ms > g_stwWorld.worst) g_stwWorld.worst = ms;
    if (g_stwWorld.state != STWW_READY) return 0;
    if (LogQuota(&g_stwWorldQ, 40))
        LogV("see through walls: room %lu:%lX: %d triangles of %d parts in %d groups, %d nodes, %.1f ms in %d picture(s), at most %.1f in one", room >> 16, room & 0xFFFF,
             g_stwWorld.w.room.nt, g_stwWorld.parts, g_stwWorld.ng - 1, g_stwWorld.w.room.nn, g_stwWorld.ms, g_stwWorld.pictures, g_stwWorld.worst);
    return 1;
}
// Several parts of one object (a door and its handle, a train) come one by one: the same matrix, side by side. All go as the first one of them
static void StwObjects(void)
{
    SeeInst *const o = g_stwWorld.w.inst;
    int up[SEE_INST], i, j, k, again;
    memset(g_stwWorld.root, -1, sizeof g_stwWorld.root);
    for (i = 0; i < g_stwWorld.w.ni; ++i) up[i] = g_stwWorld.slot[i];
    do {
        again = 0;
        for (i = 1; i < g_stwWorld.w.ni; ++i)
            for (j = 0; j < i; ++j) {
                if (up[i] == up[j]) continue;
                for (k = 0; k < 12 && fabsf(o[i].in[k] - o[j].in[k]) <= 1e-4f + 1e-5f * fabsf(o[j].in[k]); ++k) {}
                if (k < 12) continue;
                for (k = 0; k < 3 && o[i].lo[k] < o[j].hi[k] + 10.0f && o[j].lo[k] < o[i].hi[k] + 10.0f; ++k) {}
                if (k < 3) continue;
                if (up[i] < up[j]) up[j] = up[i]; else up[i] = up[j];
                again = 1;
            }
    } while (again);
    for (i = 0; i < g_stwWorld.w.ni; ++i) g_stwWorld.root[g_stwWorld.slot[i]] = (short)up[i], o[i].id = SHOW_THING0 + up[i];
}
static void StwThings(void)  // the things of the picture before are asked in this one
{
    if (g_stwWorld.frame == g_fxFrame) return;
    g_stwWorld.w.ni = (DWORD)(g_fxFrame - g_stwWorld.frame) <= 3u ? g_stwWorld.n : 0;
    memcpy(g_stwWorld.w.inst, g_stwWorld.now, (size_t)g_stwWorld.w.ni * sizeof(SeeInst));
    StwObjects();
    g_stwWorld.w.fig = StwFigNow(&g_stwWorld.w.figOf);  // v3.95.1 WALL2: ... and the walls that are a figure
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
static int StwHers(const float *lo, const float *hi)  // something small at her own place: in her hand, or what she stands in
{
    float big = 0.0f;
    int k;
    for (k = 0; k < 3; ++k) {
        const float a = k == 1 ? g_stwF.feet[1] - g_stwF.high : g_stwF.feet[k] - 45.0f, b = k == 1 ? g_stwF.feet[1] : g_stwF.feet[k] + 45.0f;
        if (hi[k] - lo[k] > big) big = hi[k] - lo[k];
        if (hi[k] < a || lo[k] > b) return 0;
    }
    return big < 260.0f;
}
static void StwThingSeen(const BYTE *part)  // a part that is about to be drawn: not the room's own? then where it stands
{
    const int own = *(const short *)(part + 0x18), at = *(const int *)(part + 0x14);
    const float *const o = own ? STW_PARTMAT : STW_MAT;
    StwMesh *q = NULL, *old = NULL;
    const BYTE *r;
    float w[16], lo[3], hi[3];
    double inv[16];
    SeeInst *in;
    int i, j, k, ni, nv;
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
    if (StwHers(lo, hi)) return;
    if (!StwInvert(w, inv)) return;
    g_stwWorld.slot[g_stwWorld.n] = (short)(q - g_stwWorld.mesh);
    in = &g_stwWorld.now[g_stwWorld.n++];
    in->m = &q->m;
    for (k = 0; k < 3; ++k) {
        in->lo[k] = lo[k], in->hi[k] = hi[k];
        for (j = 0; j < 4; ++j) in->in[4 * k + j] = (float)inv[4 * j + k];
    }
}
static int StwObjectBig(int root)  // v3.91.3 WALL: all parts of this object together are as large as a wall
{
    float lo[3] = { 1e30f, 1e30f, 1e30f }, hi[3] = { -1e30f, -1e30f, -1e30f };
    int i, k, some = 0;
    for (i = 0; i < g_stwWorld.w.ni; ++i) {
        const SeeInst *const in = &g_stwWorld.w.inst[i];
        if (in->id != SHOW_THING0 + root) continue;
        for (k = 0, some = 1; k < 3; ++k) lo[k] = in->lo[k] < lo[k] ? in->lo[k] : lo[k], hi[k] = in->hi[k] > hi[k] ? in->hi[k] : hi[k];
    }
    return some && ShowBigBox(lo, hi);
}
static int StwThingLevel(const BYTE *part, float *lo, float *hi, int *big)  // how far this thing is gone: 0 there .. 255; its box in the world; v3.91.3 WALL: *big: how far the large one is gone that it is, or hangs on
{
    const int at = *(const int *)(part + 0x14);
    float w[16];
    int i, level = 0;
    *big = 0;
    if (!at || !StwToWorld(STW_MAT, w)) return 0;
    StwWorldBox((const float *)(part + at), w, lo, hi);
    if (StwHers(lo, hi)) return 0;
    for (i = 0; i < STW_MESHES; ++i)
        if (g_stwWorld.mesh[i].part == part) {
            if (g_stwWorld.root[i] >= 0) level = g_stwShow.level[SHOW_THING0 + g_stwWorld.root[i]];
            if (level && StwObjectBig(g_stwWorld.root[i])) *big = level;
            break;
        }
    // a door, a picture on a wall that goes: with it (nothing small: an item before the wall stays)
    if (*big < 255 && (hi[1] - lo[1] > 120.0f || hi[0] - lo[0] > 120.0f || hi[2] - lo[2] > 120.0f)) {
        const int hung = ShowHung(&g_stwShow, g_stwWorld.grp, lo, hi);
        if (hung > level) level = hung;
        if (hung > *big) *big = hung;
    }
    return level;
}
static void StwPlaceOf(const float *lo, const float *hi, float *in)  // a box of the world in the picture: x0, y0, x1, y1, -1 .. 1, y up
{
    float x0 = 9.0f, y0 = 9.0f, x1 = -9.0f, y1 = -9.0f;
    int i;
    in[0] = in[1] = -1.0f, in[2] = in[3] = 1.0f;
    for (i = 0; i < 8; ++i) {
        const float p[3] = { i & 1 ? hi[0] : lo[0], i & 2 ? hi[1] : lo[1], i & 4 ? hi[2] : lo[2] };
        float c[4];
        StwXf(g_stwF.m, p, c);
        if (!(c[3] > 1.0f)) return;  // (it reaches behind the eye: all of the picture)
        c[0] /= c[3], c[1] /= c[3];
        x0 = c[0] < x0 ? c[0] : x0, x1 = c[0] > x1 ? c[0] : x1, y0 = c[1] < y0 ? c[1] : y0, y1 = c[1] > y1 ? c[1] : y1;
    }
    x0 -= 0.02f, y0 -= 0.02f, x1 += 0.02f, y1 += 0.02f;
    if (x0 > -1.0f) in[0] = x0 < 1.0f ? x0 : 1.0f;
    if (y0 > -1.0f) in[1] = y0 < 1.0f ? y0 : 1.0f;
    if (x1 < 1.0f) in[2] = x1 > -1.0f ? x1 : -1.0f;
    if (y1 < 1.0f) in[3] = y1 > -1.0f ? y1 : -1.0f;
}
