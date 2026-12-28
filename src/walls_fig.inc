// v3.95.1 WALL2: See Through Walls: walls that are a figure (included by walls.inc behind walls_layer.inc; the pure part: walls_fig.h).
// The living red walls of 2:C are one skinned model, made and drawn by the event object 0x4ED7C0 / 0x4ED860, so they never come through the map drawer's two
// calls. No place of the game is patched for them:
//   0x55C7BB / 0x55C7C9  (dark_body.inc) before and behind a figure's draw: is it such a wall? Then its bones, as the game has just set them, move our copy
//                        (asked in the next picture, as the things are), and while something of it goes, g_stwFigDip is set for this one draw
//   0x429338             (screenfx.inc hkGvDip) the figures' DrawIndexedPrimitive, the part in ebx: passed to StwFigDip while that is set
// Then as a part of the room: what stays is drawn from an index list of ours (one for the whole model), what goes is left out and drawn late, very faint
// (StwRunsDraw). The room is drawn before the figures (the game's step list 0x62BC78), so the picture's groups are known here.
// A refusal, a fault, a model that is not what we read: the game's own draw of it; the third fault: these walls stay solid for the session.
#include "walls_fig.h"
static const struct { DWORD room, file; } kStwFig[] = {
    { 0x0002000C, 0xF005F080 },  // sb12.bin entry 5: the red walls, floors and ceilings of the Lower passage
};
static struct {
    const BYTE *model, *file;          // the wall at hand (NULL: none yet); its file
    DWORD id;                          // ... the table's, 0: this room has none
    LONG asked, seen;                  // the pictures in which the file was looked up, and in which it was drawn last
    const BYTE *is;                    // the file as looked up in this picture
    int state, bones;                  // 0 not made, 1 there, -1 cannot be
    void *mem, *ib;
    float *bone;                       // the bones it stands with now
    StwRun *run;
    Fig f;
    const BYTE *part;                  // the part that is being drawn, and which of its pieces comes next
    int k, last;
} g_stwFig;
static int g_stwFigFault;
static volatile LONG g_stwFigQ;
#define STWFIG_LOOK 0x5736D0                 // the game's look-up of a file that is there
static int g_stwFigLook;                     // 0 not asked yet, 1 it is the game's or Playable Eileen's (she keeps its contract), -1 somebody else's

static void StwFigIbFree(void) { StwIbFree(&g_stwFig.ib); }
static void StwFigFree(void)
{
    StwFigIbFree();
    if (g_stwFig.mem) VirtualFree(g_stwFig.mem, 0, MEM_RELEASE);
    if (g_stwFig.run) HeapFree(GetProcessHeap(), 0, g_stwFig.run);
    memset(&g_stwFig, 0, sizeof g_stwFig);
    g_stwFigDip = NULL;
}
static const SeeMesh *StwFigNow(const unsigned short **of)  // StwThings: the copy to ask in this picture (NULL: none, or it is drawn no more)
{
    if (g_stwFig.state != 1 || (DWORD)(g_fxFrame - g_stwFig.seen) > 3u) return NULL;
    return *of = g_stwFig.f.of, &g_stwFig.f.m;
}
static int StwFigRuns(void)  // which groups each piece has: its triangles sorted by group, the places in one list for all
{
    Fig *const f = &g_stwFig.f;
    int i, k, n = 0, at = 0, pass;
    for (pass = 0; pass < 2; ++pass) {
        for (i = n = at = 0; i < f->subs; ++i) {
            FigSub *const e = &f->sub[i];
            int j;
            e->run = n, e->runs = 0;
            for (j = 0; j < e->nt; ++j) {
                const int g = f->of[e->first + j];
                int found = 0;
                for (k = 0; k < j && !found; ++k) found = f->of[e->first + k] == g;  // (a piece has some 30 triangles, at most 160)
                if (found) continue;
                if (pass) {
                    StwRun *const r = &g_stwFig.run[n];
                    r->group = g, r->at = at, r->n = 0;
                    for (k = j; k < e->nt; ++k) r->n += f->of[e->first + k] == g;
                    at += r->n;
                }
                ++n, ++e->runs;
            }
        }
        if (!pass && !(g_stwFig.run = (StwRun *)HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, (SIZE_T)(n + 1) * sizeof(StwRun)))) return 0;
    }
    return 1;
}
static int StwFigIb(void *dev)  // the list itself (managed: it outlives a reset; another device: made anew)
{
    typedef HRESULT(STDMETHODCALLTYPE *Lock_t)(void *, UINT, UINT, BYTE **, DWORD);
    const Fig *const f = &g_stwFig.f;
    BYTE *p = NULL;
    int i, j, k;
    if (g_stwFig.ib) return 1;
    if (FAILED(((HRESULT(STDMETHODCALLTYPE *)(void *, UINT, DWORD, DWORD, DWORD, void **))VT(dev, STWV_MAKEIB))(dev, 6u * (UINT)f->nt, 0, 101 /*INDEX16*/, 1 /*MANAGED*/, &g_stwFig.ib)) || !g_stwFig.ib) {
        g_stwFig.ib = NULL;
        return 0;
    }
    if (FAILED(((Lock_t)VT(g_stwFig.ib, STWB_LOCK))(g_stwFig.ib, 0, 6u * (UINT)f->nt, &p, 0)) || !p) { StwFigIbFree(); return 0; }
    for (i = 0; i < f->subs; ++i) {
        const FigSub *const e = &f->sub[i];
        for (k = 0; k < e->runs; ++k) {
            const StwRun *const r = &g_stwFig.run[e->run + k];
            WORD *o = (WORD *)p + 3 * r->at;
            for (j = 0; j < e->nt; ++j) {
                const int *const c = f->ix + 3 * (e->first + j);
                if (f->of[e->first + j] == r->group) o[0] = (WORD)(c[0] - e->v0), o[1] = (WORD)(c[1] - e->v0), o[2] = (WORD)(c[2] - e->v0), o += 3;
            }
        }
    }
    ((HRESULT(STDMETHODCALLTYPE *)(void *))VT(g_stwFig.ib, STWB_UNLOCK))(g_stwFig.ib);
    return 1;
}
static int StwFigMake(const BYTE *file, const float *bone)  // once a room, some 2 ms in one picture. 0 = it stays solid
{
    Fig *const f = &g_stwFig.f;
    LARGE_INTEGER t0;
    BYTE *space;
    SIZE_T own;
    int ng = 0;
    QueryPerformanceCounter(&t0);
    g_stwFig.state = -1;
    if (FigCount(file, f)) {
        g_stwFig.bones = f->nb;
        g_stwFig.mem = VirtualAlloc(NULL, FigBytes(f) + 64 * (SIZE_T)f->nb, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE);
        own = ((SIZE_T)f->nt + 1) * sizeof(Group);
        space = (BYTE *)VirtualAlloc(NULL, own + GrpBytes(f->nt), MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE);
        __try {
            if (g_stwFig.mem && space) {
                g_stwFig.bone = (float *)g_stwFig.mem;
                FigLoad(file, f, (BYTE *)g_stwFig.mem + 64 * (size_t)f->nb);
                memcpy(g_stwFig.bone, bone, 64 * (size_t)f->nb);
                if (f->nt > 0) FigStand(file, f, bone), ng = FigGroups(f, g_stwWorld.grp, g_stwWorld.ng, g_stwWorld.job.maxG, space + own, (Group *)space);
            }
        } __finally {
            if (space) VirtualFree(space, 0, MEM_RELEASE);
        }
        if (ng && StwFigRuns()) g_stwWorld.ng = ng, g_stwFig.state = 1;
    }
    if (g_stwFig.state == 1) {
        if (LogQuota(&g_stwFigQ, 20))
            LogV("see through walls: room %lu:%lX: its walls are a figure (file %08lX): %d triangles in %d pieces, %d groups, %.1f ms", g_stwWorld.room >> 16, g_stwWorld.room & 0xFFFF, g_stwFig.id, f->nt, f->subs, f->ng, StwMs(t0.QuadPart));
    } else if (LogQuota(&g_stwFigQ, 20)) Log("see through walls: room %lu:%lX: the figure %08lX could not be copied: its walls stay solid", g_stwWorld.room >> 16, g_stwWorld.room & 0xFFFF, g_stwFig.id);
    return g_stwFig.state == 1;
}
static int StwFigIs(const BYTE *model)  // this figure is the room's wall: by its file
{
    static const Site kLook = { STWFIG_LOOK, { 0x56, 0x57, 0x8B, 0x7C, 0x24, 0x0C, 0x8B, 0xC7, 0x25, 0x00, 0xF0, 0x00, 0xF0, 0x3D, 0x00, 0xF0, 0x00, 0xF0, 0x75, 0x38 }, 20 };
    int i;
    if (g_stwFig.asked != g_fxFrame) {
        g_stwFig.asked = g_fxFrame, g_stwFig.id = 0, g_stwFig.is = NULL;
        for (i = 0; i < (int)(sizeof kStwFig / sizeof kStwFig[0]); ++i) if (kStwFig[i].room == g_stwWorld.room) g_stwFig.id = kStwFig[i].file;
        if (g_stwFig.id && !g_stwFigLook) {
            g_stwFigLook = SiteOk(&kLook) || PeHookedCallee(STWFIG_LOOK, "see through walls") ? 1 : -1;
            if (g_stwFigLook < 0) Log("see through walls: %08X (the look-up of a file) is not the game's code: walls that are a figure stay solid for this session", STWFIG_LOOK);
        }
        if (g_stwFig.id && g_stwFigLook > 0) g_stwFig.is = ((const BYTE *(__cdecl *)(DWORD))STWFIG_LOOK)(g_stwFig.id);
    }
    return g_stwFig.is && *(const BYTE *const *)(model + 0xB4) == g_stwFig.is;
}
static HRESULT __stdcall StwFigDip(const BYTE *part, void *dev, DWORD type, UINT low, UINT nv, UINT at, UINT prims);
static void StwFigSeen(const BYTE *model)  // the wall is about to be drawn: our copy to where it stands; something of it goes: its pieces come to us
{
    const BYTE *const file = *(const BYTE *const *)(model + 0xB4);
    const float *const bone = *(const float *const *)(model + 0xC0);
    int i;
    if (!bone) return;
    if (g_stwFig.state && (g_stwFig.model != model || g_stwFig.file != file)) { StwWorldDrop(); return; }  // (another one than before: the room's groups anew)
    if (!g_stwFig.state) {
        g_stwFig.model = model, g_stwFig.file = file;
        if (!StwFigMake(file, bone)) return;
    } else if (g_stwFig.state == 1 && memcmp(g_stwFig.bone, bone, 64 * (size_t)g_stwFig.bones)) {
        memcpy(g_stwFig.bone, bone, 64 * (size_t)g_stwFig.bones);
        FigStand(file, &g_stwFig.f, bone), FigMoved(&g_stwFig.f, g_stwWorld.grp);
    }
    if (g_stwFig.state != 1) return;
    g_stwFig.seen = g_fxFrame, g_stwFig.part = NULL;
    if (g_stwF.frame != g_fxFrame || !g_stwF.view || !g_stwF.act) return;
    for (i = g_stwFig.f.g0; i < g_stwFig.f.g0 + g_stwFig.f.ng; ++i) if (StwEff(ShowLevel(&g_stwShow, g_stwWorld.grp, i))) { g_stwFigDip = StwFigDip; return; }
}
static void StwFigFail(const char *where)
{
    g_stwFigDip = NULL, StwWorldDrop();  // (the room's copy is made again)
    if (++g_stwFigFault >= 3) LogAnomaly("see through walls", "the third fault %s: walls that are a figure stay solid for this session", where);
    else if (LogQuota(&g_stwFigQ, 20)) Log("see through walls: a fault %s (%d of 3): they stay solid in this picture", where, g_stwFigFault);
}
static void StwFigBefore(const BYTE *model)  // dark_body.inc DrbBefore: every figure
{
    g_stwFigDip = NULL;
    if (!g_stwIn || g_stwFault || g_stwFigFault >= 3 || g_stwWorld.state != STWW_READY) return;  // (a redraw of Refined's own comes by here too: hkGvDip asks for those first)
    __try {
        if (model && StwFigIs(model)) StwFigSeen(model);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        StwFigFail("while the walls of a figure were read");
    }
}
static void StwFigAfter(void) { g_stwFigDip = NULL; }  // DrbAfter
static int StwFigDraw(const BYTE *part, void *dev, DWORD type, UINT low, UINT nv, UINT at, UINT prims)  // 1 = drawn, or nothing of it is left
{
    const Fig *const f = &g_stwFig.f;
    const FigSub *e = NULL;
    const StwRun *run;
    int i, some = 0;
    memset(&g_stwKeep, 0, sizeof g_stwKeep);
    g_stwFig.k = part == g_stwFig.part ? g_stwFig.k + 1 : 0, g_stwFig.part = part;
    for (i = 0; i < f->subs && !e; ++i) {  // (a part's pieces lie one behind the other: from the last one on)
        const FigSub *const s = &f->sub[(g_stwFig.last + i) % f->subs];
        if (s->part == part && s->k == g_stwFig.k) e = s, g_stwFig.last = (int)(s - f->sub);
    }
    if (!e || type != 5 || low || at || (UINT)e->nv != nv || (UINT)e->ni != prims + 2) return 0;
    run = g_stwFig.run + e->run;
    for (i = 0; i < e->runs; ++i) if ((g_stwWorld.now_[i] = (BYTE)StwEff(ShowLevel(&g_stwShow, g_stwWorld.grp, run[i].group))) != 0) some = 1;
    if (!some || !StwFigIb(dev)) return 0;
    if (++g_stwF.cuts > g_stwRoomCut) g_stwRoomCut = g_stwF.cuts;
    return StwRunsDraw(dev, run, e->runs, g_stwFig.ib, nv);
}
static HRESULT __stdcall StwFigDip(const BYTE *part, void *dev, DWORD type, UINT low, UINT nv, UINT at, UINT prims)
{
    int done = 0;
    if (!g_stwBusy) {
        g_stwBusy = 1;
        __try {
            __try {
                done = StwFigDraw(part, dev, type, low, nv, at, prims);
            } __finally {
                StwDrawBack(dev);
            }
        } __except (EXCEPTION_EXECUTE_HANDLER) {
            done = 0;
            StwFigFail("while the walls of a figure were drawn");
        }
        g_stwBusy = 0;
    }
    return done ? 0 : ((StwDip_t)VT(dev, STWV_DIP))(dev, type, low, nv, at, prims);
}
