// ================================================================ v3.86 PV: the Fog rows on the Options pages' still picture
// The user (2026-12-25): "Some effects darkness and fog are not represented in our Stock and Live preview screenshots." The fog in
// play is drawn between depths (fog.inc); a still picture has none, so <picture>.depth gives them (pvdepth_sim.h: read once a page
// opening, checked, released with the page). PvFogOver turns the live rows into one alpha map with the LIVE functions and lays it over
// the picture in the fog's colour on the light grid's 17 x 12 points (Scatter), before every other effect, as in play. Complex Fog:
// the map in PVD_CPLX_PASSES draws, each with the noise of one of play's strips, drifting. Wisps: the live WspStep with this page's own
// state, cut softly where the picture is nearer. Infrared Vision: its lamp's black map over the fog. Which filter colours the fog:
// PvPageFilter (the Environment pages show most rows plain). Nothing here touches fog.inc's draw, its state or the game's memory.
// Preview Live: v3.86 PV2: pvlive.inc keeps the pause's frame from before its fog, with its depth: the same draws, and the lamp glow.
// Included by preview.inc (after PvLayGet's helpers). A fault: off for the session, one line, nothing else changes.
#include "pvdepth_sim.h"
// v3.86 PV2: pvlive.inc (included after this file)
static int PvvFresh(void);                      // this frame's Live picture is the one kept before its fog
static int PvvHere(void);                       // play draws fog in that room
static int PvvPause(void *dev, const unsigned short **code, UINT *w, UINT *h, PvdInfo *in);  // its depth
static void PvvLit(const PvdLookT *L, FogGridCopyT *g);           // its light grid under this look
static void PvvGlowOver(void *dev, float a, const PvdLookT *L);   // the grid's glow, which that picture does not have
static int PvvPicBits(const char *path);        // an F7 picture's record: bit 0 = its own fog is in it

typedef struct {
    void *dev;
    int pic, tried;                // pic: 0 the stock picture, 1 PreviewImage, 2 the paused scene (code: pvlive.inc's); tried: read this page opening
    UINT w, h;
    unsigned short *code;          // w x h depth codes (NULL: no usable .depth)
    PvdInfo in;
    void *tex, *lampTex;           // the fog's map, Infrared Vision's lamp (MANAGED A8R8G8B8)
    int key, lampKey;              // the rows the maps were made for (-1: none)
    PvdLookT L;
} PvFogT;
static PvFogT g_pvf;
static int g_pvfOff;               // a fault or a failed draw: off for the session
static LONG g_pvfFrame = -10;      // the last frame that asked for the fog (PvFogFrameEnd frees after it)
static float g_pvfWind[PVD_CPLX_PASSES][2][2];  // the page's own wind (play's g_fogWind is not touched)
static float g_pvfT = -1.0f;
static WspState g_pvfWsp;          // the page's own wisps
static volatile LONG g_pvQFog;
static int g_pvfSaid = -1;         // PVFW_* last logged
enum { PVFW_NONE, PVFW_DRAWN, PVFW_LIVE, PVFW_NODEPTH, PVFW_OWN, PVFW_N };

static void PvFogFree(void)  // the page closed, or another picture (an older device's textures went with it)
{
    if (g_pvf.dev && g_pvf.dev == DEV) {
        __try {
            if (g_pvf.tex) ((Release_t)VT(g_pvf.tex, VT_RELEASE))(g_pvf.tex);
            if (g_pvf.lampTex) ((Release_t)VT(g_pvf.lampTex, VT_RELEASE))(g_pvf.lampTex);
        } __except (EXCEPTION_EXECUTE_HANDLER) {
        }
    }
    if (g_pvf.pic != 2) free(g_pvf.code);  // v3.86 PV2: (2: not ours)
    memset(&g_pvf, 0, sizeof g_pvf);
    g_pvf.key = g_pvf.lampKey = -1;
}
static void PvFogOff(const char *why)
{
    if (g_pvfOff) return;
    g_pvfOff = 1;
    PvFogFree();
    LogAnomaly("screen effects", "the preview's fog is off for this session: %s (the picture and play's fog are not affected)", why);
}
// PvFrameEnd (every frame): the page closed and its picture has faded out: the depths and maps go; read again at the next opening
static void PvFogFrameEnd(int shown)
{
    if (shown || (!g_pvf.tried && !g_pvf.code) || (LONG)(g_fxFrame - g_pvfFrame) <= 2) return;
    PvFogFree();
    g_pvfWsp.init = 0, g_pvfT = -1.0f, g_pvfSaid = -1;
}
// the file at path for the picture (pw x ph, its stamp): checked and decoded into g_pvf. PVLR_*
static int PvFogLoad(const char *path, UINT pw, UINT ph, PvlU32 stamp)
{
    HANDLE f = CreateFileA(path, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL);
    unsigned char *buf = NULL;
    unsigned short *code = NULL;
    DWORD sz, got = 0;
    int r = PVLR_READ;
    if (f == INVALID_HANDLE_VALUE) return PVLR_MISSING;
    sz = GetFileSize(f, NULL);
    if (sz == INVALID_FILE_SIZE || sz < PVD_OPS || (size_t)sz > PvdMaxBytes(pw, ph)) r = PVLR_HEADER;
    else if ((buf = (unsigned char *)malloc(sz)) != NULL && ReadFile(f, buf, sz, &got, NULL) && got == sz) {
        r = PvdCheck(buf, sz, pw, ph, stamp);
        if (r == PVLR_OK) {
            code = (unsigned short *)malloc((size_t)pw * ph * sizeof *code);
            r = !code ? PVLR_READ : PvdDecode(buf, sz, &g_pvf.in, code) ? PVLR_OK : PVLR_DATA;
        }
    }
    CloseHandle(f);
    free(buf);
    if (r == PVLR_OK) g_pvf.code = code;
    else free(code);
    return r;
}
// the drawn picture's depth, read once a page opening (as PvLayGet: your own picture without a .depth of its own takes the shipped
// set's when it is the same shot, by the stamp). 1 = g_pvf.code is this picture's
// v3.86 PV2: back PVB_PAUSE = the pause's own depth, kept at the capture
static int PvFogSource(void *dev, int back, int mayRead)
{
    const int pic = back == PVB_PICTURE;
    const char *const picPath = pic ? g_fxPrevPath : g_pvStockPath;
    const UINT pw = pic ? g_fxPrevW : g_pvStockW, ph = pic ? g_fxPrevH : g_pvStockH;
    char path[MAX_PATH], ship[MAX_PATH];
    unsigned char hdr[128];
    PvlU32 stamp = 0, sw = 0, sh = 0;
    HANDLE f;
    int r, shipped = 0;
    if (back == PVB_PAUSE) {  // v3.86 PV2
        const unsigned short *code = NULL;
        PvdInfo in;
        UINT w = 0, h = 0;
        if (!PvvPause(dev, &code, &w, &h, &in)) return 0;
        if (g_pvf.dev == dev && g_pvf.pic == 2 && g_pvf.code == code) return 1;
        PvFogFree();
        g_pvf.dev = dev, g_pvf.pic = 2, g_pvf.tried = 1, g_pvf.w = w, g_pvf.h = h, g_pvf.code = (unsigned short *)code, g_pvf.in = in;
        return 1;
    }
    if (g_pvf.dev == dev && g_pvf.tried && g_pvf.pic == pic && g_pvf.w == pw && g_pvf.h == ph) return g_pvf.code != NULL;
    if (!mayRead) return 0;
    PvFogFree();
    g_pvf.dev = dev, g_pvf.pic = pic, g_pvf.tried = 1, g_pvf.w = pw, g_pvf.h = ph;
    if (!picPath[0] || !pw || !ph || !PvlSizeOk(pw, ph) || !PvlPath(picPath, PVLK_DEPTH, path, sizeof path)) return 0;
    f = CreateFileA(picPath, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL);
    if (f != INVALID_HANDLE_VALUE) {
        DWORD g = 0;
        if (ReadFile(f, hdr, sizeof hdr, &g, NULL)) stamp = PvlPicStamp(hdr, g, &sw, &sh);
        CloseHandle(f);
    }
    if (sw != pw || sh != ph) stamp = 0;  // (the file changed since its texture was made)
    r = PvFogLoad(path, pw, ph, stamp);
    if (r == PVLR_MISSING && !pic && g_pvStockKind == PVK_MINE && PvlPath(g_pvShipPath, PVLK_DEPTH, ship, sizeof ship) &&
        PvFogLoad(ship, pw, ph, stamp) == PVLR_OK)
        r = PVLR_OK, shipped = 1, memcpy(path, ship, sizeof path);
    if (g_pvLayLast[pic][PVLK_DEPTH] != r + 1 + shipped * PVLR_N && LogQuota(&g_pvQLay, 40)) {  // (once a state, as the other layers)
        g_pvLayLast[pic][PVLK_DEPTH] = r + 1 + shipped * PVLR_N;
        if (r == PVLR_MISSING)
            LogV("screen effects: the picture's depth layer %s: no file (the Fog rows do not show on this picture)", path);
        else if (r == PVLR_OK)
            Log("screen effects: the picture's depth layer %s: used (%ux%u, her view depth %.0f)%s", path, pw, ph, g_pvf.in.pw,
                shipped ? " (the shipped set's: your picture is the same shot)" : "");
        else
            Log("screen effects: the picture's depth layer %s: not used: %s (the Fog rows do not show on this picture)", path, kPvlWhy[r]);
    }
    return g_pvf.code != NULL;
}
static void PvFogSay(int what, int back, double ms)  // one line a change
{
    if (what == g_pvfSaid || !LogQuota(&g_pvQFog, 40)) return;
    g_pvfSaid = what;
    if (what == PVFW_DRAWN)
        LogV("fog: the Options preview draws the Fog rows over %s (the map made in %.1f ms)", PvBackName(back), ms);
    else if (what == PVFW_LIVE)
        LogV("fog: the Options preview: a paused scene shows the fog it had when the pause began");
    else if (what == PVFW_OWN)  // v3.86 PV2
        LogV("fog: the Options preview draws no fog over %s: it was taken with fog in it", PvBackName(back));
    else if (what == PVFW_NODEPTH)
        LogV("fog: the Options preview draws no fog over %s: it has no usable depth layer", PvBackName(back));
}
// a map (lamp 0 the fog's, 1 the lamp's) into its texture, made at the first use. 1 = done
static int PvFogMap(void *dev, void **tex, int lamp)
{
    struct { int pitch; BYTE *bits; } lr;
    if (!*tex && (FAILED(((SpCreateTex_t)VT(dev, SPV_CREATETEX))(dev, g_pvf.w, g_pvf.h, 1, 0, 21 /*A8R8G8B8*/, 1 /*MANAGED*/, tex)) || !*tex)) {
        *tex = NULL;
        return 0;
    }
    if (FAILED(((SpLock_t)VT(*tex, 16))(*tex, 0, &lr, NULL, 0))) return 0;
    PvdMap(&g_pvf.L, g_pvf.code, (int)g_pvf.w, (int)g_pvf.h, lamp, lr.bits, lr.pitch);
    ((SpUnlock_t)VT(*tex, 17))(*tex, 0);
    return 1;
}
// the picture's part on the screen: a point u v of the picture -> screen pixels
typedef struct { float w, h, u0, v0, u1, v1; } PvFogView;
static float PvfX(const PvFogView *v, float u) { return (u - v->u0) / (v->u1 - v->u0) * v->w; }
static float PvfY(const PvFogView *v, float t) { return (t - v->v0) / (v->v1 - v->v0) * v->h; }
// one draw of a map on the light grid's 17 x 12 points (rgb NULL: black). off: this pass's noise offsets (NULL: no noise)
// tt, tw: v3.89 FB: a kind of fog: its noise fixed in the world, as it stands at view depth tw (NULL: off's)
static int PvFogGrid(void *dev, const PvFogView *v, unsigned (*rgb)[FOG_GRID_COLS], DWORD alpha, const float (*off)[2], int slice, const FogTyTexT *tt, float tw)
{
    static FxVtx4 q[(FOG_GRID_COLS - 1) * (FOG_GRID_ROWS - 1) * 6];  // (game thread only)
    static const int kC[6] = { 0, 1, 0, 1, 1, 0 }, kR[6] = { 0, 0, 1, 0, 1, 1 };
    const float asp = (float)g_pvf.w / (float)g_pvf.h;
    int c, r, k, st, m = 0;
    for (r = 0; r < FOG_GRID_ROWS - 1; ++r)
        for (c = 0; c < FOG_GRID_COLS - 1; ++c)
            for (k = 0; k < 6; ++k) {
                const int cc = c + kC[k], rr = r + kR[k];
                const float u = (float)cc / (float)(FOG_GRID_COLS - 1), t = (float)rr / (float)(FOG_GRID_ROWS - 1);
                FxVtx4 *x = &q[m++];
                memset(x, 0, sizeof *x);
                x->x = PvfX(v, u) - 0.5f, x->y = PvfY(v, t) - 0.5f, x->rhw = 1.0f;
                x->c = alpha << 24 | (rgb ? rgb[rr][cc] & 0xFFFFFFu : FOG_IR_RGB);
                x->t[0][0] = u, x->t[0][1] = t;
                if (tt) {
                    const float xr = (2.0f * u - 1.0f) * g_pvf.in.tanY * asp, yr = -(1.0f - 2.0f * t) * g_pvf.in.tanY;  // (PvdCamera's projection)
                    int ax;
                    for (st = 0; st < 2; ++st)
                        for (ax = 0; ax < 2; ++ax) x->t[st + 1][ax] = tt->o[st][ax] + tw * (xr * tt->x[st][ax] + yr * tt->y[st][ax] + tt->z[st][ax]);
                } else if (off)
                    for (st = 0; st < 2; ++st) {
                        const float rep = FogCplxRep(slice, FOG_CRV_N, st);
                        x->t[st + 1][0] = u * asp * rep + off[st][0], x->t[st + 1][1] = t * rep + off[st][1];
                    }
            }
    return SUCCEEDED(((SpDrawUP_t)VT(dev, SPV_DRAWUP))(dev, 4 /*TRIANGLELIST*/, (UINT)(m / 3), q, sizeof(FxVtx4)));
}
// the stages: colour = the vertex's, alpha = the map x the vertex's (x the noise on stages 1 and 2)
static const BYTE kPvfTss[][2] = { { 2, 2 }, { 2, 3 }, { 2, 5 }, { 2, 6 }, { 3, 1 }, { 3, 4 } };  // (not in FxSave's list: saved here)
enum { PVF_NTSS = sizeof kPvfTss / sizeof kPvfTss[0] };
// v3.89 FB: ty: a kind of fog: colour = the map's (the fog's own, by depth) + the vertex's (the lamps' light), x the noise's brightness
static void PvFogStages(void *dev, int noise, int ty)
{
    SpSetTSS_t set = (SpSetTSS_t)VT(dev, SPV_SETTSS);
    int st;
    ((SpSetDW_t)VT(dev, SPV_SETPS))(dev, 0);
    ((SpSetDW_t)VT(dev, SPV_SETVS))(dev, 0x444);
    set(dev, 0, 1 /*COLOROP*/, ty ? 7 /*ADD: TEXTURE + DIFFUSE*/ : 3 /*SELECTARG2: DIFFUSE*/);
    set(dev, 0, 4 /*ALPHAOP*/, 4 /*MODULATE: TEXTURE x DIFFUSE*/);
    for (st = 1; st < 3; ++st) {
        ((SpSetTex_t)VT(dev, SPV_SETTEX))(dev, (DWORD)st, noise ? (ty ? g_fogTyNoise : g_fogNoise) : NULL);
        set(dev, (DWORD)st, 1, noise ? (ty ? 4 /*MODULATE*/ : 3) : 1 /*DISABLE*/);
        set(dev, (DWORD)st, 4, noise ? 4 : 1);
        if (!noise) continue;
        set(dev, (DWORD)st, 2, 2), set(dev, (DWORD)st, 3, 1 /*CURRENT*/), set(dev, (DWORD)st, 5, 2 /*TEXTURE*/), set(dev, (DWORD)st, 6, 1);
        set(dev, (DWORD)st, 11 /*TEXCOORDINDEX*/, (DWORD)st);
        set(dev, (DWORD)st, 13 /*ADDRESSU*/, 1 /*WRAP*/), set(dev, (DWORD)st, 14, 1);
    }
    if (noise) set(dev, 3, 1, 1), set(dev, 3, 4, 1);
}
// the wisps: play's step on the picture's camera, each sprite PVF_WC x PVF_WC cells whose corners know what stands before them
#define PVF_WC 5
static int PvFogWisps(void *dev, const PvFogView *v, int lv, const FogLookT *lk, int spec, float a, float dt)  // v3.89 FB: lk (was the rows)
{
    const FogTyT *const ty = lk->type ? &kFty[lk->type] : NULL;
    const unsigned rgb = ty && spec != FOGX_THERMAL ? FogTyScale(lk->nearRgb, ty->wspTone) : lk->nearRgb;
    static WspOut s_out;
    WspIn in;
    void *tex;
    const float asp = (float)g_pvf.w / (float)g_pvf.h, su = v->u1 - v->u0, sv = v->v1 - v->v0;
    int i, x, y, e;
    if (lk->wisps <= WSP_OFF) {
        g_pvfWsp.init = 0;
        return 1;
    }
    memset(&in, 0, sizeof in);
    in.dt = dt, in.level = lk->wisps, in.fogLv = lv, in.ceil = lk->weight.ceil, in.roomFog = 1, in.spec = spec, in.k = 1.0f, in.pw = g_pvf.in.pw;
    in.tanY = g_pvf.in.tanY * sv, in.tanX = g_pvf.in.tanY * asp * su, in.sgnX = in.sgnY = 1.0f;  // (the part on the screen)
    in.figOk = !(g_pvf.in.flags & (PVD_F_NOPL | PVD_F_NOFIG));  // v3.86 PV2 (was 1)
    if (g_pvf.in.flags & PVD_F_NOPL) in.pw = 0.0f;  // (as play without her)
    for (e = 0; e < 2; ++e) {
        const float *p = e ? g_pvf.in.head : g_pvf.in.foot;
        in.fig[e][0] = PvfX(v, p[0]) / v->w * 2.0f - 1.0f, in.fig[e][1] = 1.0f - PvfY(v, p[1]) / v->h * 2.0f;
    }
    if (!g_pvfWsp.seed) g_pvfWsp.seed = 0x57155u;
    WspStep(&g_pvfWsp, &in, spec == FOGX_SPIRIT ? 0.0f : FogVisionK(spec, lk->weight.level), &s_out);
    for (i = 0; ty && i < s_out.n; ++i) s_out.q[i].a *= ty->wspA, s_out.q[i].hx *= ty->wspR, s_out.q[i].hy *= ty->wspR;  // (as fogwisp.inc)
    if (s_out.n <= 0) return 1;
    if ((tex = FxTexture(dev, FXX_SMOKE)) == NULL) return 1;  // (no smoke texture: none, as in play)
    ((SpSetDW_t)VT(dev, SPV_SETVS))(dev, 0x144);
    FxSampler(dev, tex, 0, 0);  // clamp, linear
    for (i = 0; i < s_out.n; ++i) {
        const WspSpr *q = &s_out.q[i];
        const float cx = (q->cx * 0.5f + 0.5f) * v->w, cy = (0.5f - 0.5f * q->cy) * v->h, hx = q->hx * 0.5f * v->w, hy = q->hy * 0.5f * v->h;
        const float cs = cosf(q->rot), sn = sinf(q->rot), full = q->a * a * (1.0f - (g_pvf.L.fog ? FogCurveAt(&g_pvf.L.c, q->w) : 0.0f));
        const float tu = 0.25f * (float)(q->cell & 3) + 0.5f / 1024.0f, tv = 0.5f * (float)(q->cell >> 2) + 0.5f / 512.0f;
        SpVtx p[PVF_WC + 1][PVF_WC + 1], t[PVF_WC * PVF_WC * 6];
        int n = 0, any = 0;
        for (y = 0; y <= PVF_WC; ++y)
            for (x = 0; x <= PVF_WC; ++x) {
                const float fx = (float)x / PVF_WC, fy = (float)y / PVF_WC, ox = (2.0f * fx - 1.0f) * hx, oy = (2.0f * fy - 1.0f) * hy;
                SpVtx *o = &p[y][x];
                float vis;
                int b8;
                o->x = cx + ox * cs - oy * sn, o->y = cy + ox * sn + oy * cs, o->z = 0.0f, o->rhw = 1.0f;
                vis = PvdWispVis(q->w, PvdCodeW(PvdCodeAt(g_pvf.code, (int)g_pvf.w, (int)g_pvf.h, v->u0 + o->x / v->w * su, v->v0 + o->y / v->h * sv)));
                b8 = (int)(WspSat(full * vis) * 255.0f + 0.5f);
                any |= b8;
                o->x -= 0.5f, o->y -= 0.5f, o->c = (DWORD)b8 << 24 | (rgb & 0xFFFFFFu);
                o->u = tu + fx * (0.25f - 1.0f / 1024.0f), o->v = tv + fy * (0.5f - 1.0f / 512.0f);
            }
        if (!any) continue;
        for (y = 0; y < PVF_WC; ++y)
            for (x = 0; x < PVF_WC; ++x) {
                t[n++] = p[y][x], t[n++] = p[y][x + 1], t[n++] = p[y + 1][x];
                t[n++] = p[y][x + 1], t[n++] = p[y + 1][x + 1], t[n++] = p[y + 1][x];
            }
        if (FAILED(((SpDrawUP_t)VT(dev, SPV_DRAWUP))(dev, 4 /*TRIANGLELIST*/, (UINT)(n / 3), t, sizeof(SpVtx)))) return 0;
    }
    return 1;
}
// v3.89 FB: Ash's flakes, Rust Haze's embers on the picture, each where the picture is behind it (as fogwisp.inc FogFleckPrep)
static int PvFogFlecks(void *dev, const PvFogView *v, const FogLookT *lk, const FogWaveT *wv, int spec, float a, float dt)
{
    static FogFleckMoveT s_mv;
    static SpVtx s_q[6 * FTY_FLECK_MAX];  // (game thread only)
    static const int kX[6] = { 0, 1, 0, 1, 1, 0 }, kY[6] = { 0, 0, 1, 0, 1, 1 };
    const float p0 = 1.0f / (g_pvf.in.tanY * (float)g_pvf.w / (float)g_pvf.h), p5 = -1.0f / g_pvf.in.tanY;
    const unsigned rgb = FogTyFleckRgb(lk->type, spec);
    void *tex;
    int i, m, n = 0;
    FogFleckStep(&s_mv, lk->type, dt);
    for (i = 0; i < lk->flecks && i < FTY_FLECK_MAX; ++i) {
        FogFleckT f;
        float r, vis;
        int b8;
        if (!FogFleckAt(wv, p0, p5, lk->type, lk->weight.level, &s_mv, i, &f)) continue;
        vis = PvdWispVis(f.w, PvdCodeW(PvdCodeAt(g_pvf.code, (int)g_pvf.w, (int)g_pvf.h, f.x, f.y)));
        b8 = (int)(WspSat(f.a * a * vis * (1.0f - FogCurveAt(&g_pvf.L.c, f.w))) * 255.0f + 0.5f);
        if (!b8) continue;
        f.x = PvfX(v, f.x), f.y = PvfY(v, f.y), r = f.r * v->h / (v->v1 - v->v0);
        for (m = 0; m < 6; ++m) {
            SpVtx *const o = &s_q[n++];
            float ox, oy;
            FogFleckCorner(&f, r, kX[m], kY[m], &ox, &oy);  // v3.90 FOG: Ash's flakes turn
            o->x = f.x + ox - 0.5f, o->y = f.y + oy - 0.5f, o->z = 0.0f, o->rhw = 1.0f, o->c = (DWORD)b8 << 24 | (f.tone == 1.0f ? rgb & 0xFFFFFFu : FogTyScale(rgb, f.tone));
            o->u = kX[m] ? 0.5f - 0.5f / 1024.0f : 0.25f + 0.5f / 1024.0f, o->v = kY[m] ? 1.0f - 0.5f / 512.0f : 0.5f + 0.5f / 512.0f;
        }
    }
    if (!n || (tex = FxTexture(dev, FXX_SMOKE)) == NULL) return 1;
    PvFogStages(dev, 0, 0);
    ((SpSetDW_t)VT(dev, SPV_SETVS))(dev, 0x144);
    FxSampler(dev, tex, 0, 0);
    return SUCCEEDED(((SpDrawUP_t)VT(dev, SPV_DRAWUP))(dev, 4 /*TRIANGLELIST*/, (UINT)(n / 3), s_q, sizeof(SpVtx)));
}
static int PvFogSpec(int f)  // the filter -> FOGX_* (fog.inc FogSpecNow, for the page's filter)
{
    return f == FXF_NV || f == FXF_NVMONO ? FOGX_NV : f == FXF_THERMAL ? FOGX_THERMAL : f == FXF_GHOST ? FOGX_SPIRIT :
           f == FXF_IRFILM ? FOGX_IR : FOGX_NONE;
}
static void PvFogDraw(void *dev, int back, float a, const FogLookT *lk, int noise, int lv, int spec, float dt)  // v3.89 FB: lk = play's look (fog.inc FogLookNow)
{
    static float s_tyWind[2][2];
    unsigned rgb[FOG_GRID_ROWS][FOG_GRID_COLS], base;
    const int key = FogKeyNow() | spec << 23 | noise << 26, ty = lk->type;
    FogTyTexT tt;
    FogWaveT wv;
    const DWORD alpha = (DWORD)(WspSat(a) * 255.0f + 0.5f);
    PvFogView v;
    FxSaved sv;
    DWORD tss[PVF_NTSS];
    LARGE_INTEGER t0, t1, qf;
    int i, c, r, st, ax, ok = 1, saved = 0;
    QueryPerformanceFrequency(&qf), QueryPerformanceCounter(&t0);
    if (g_pvf.key != key) {  // a Fog row, the filter or the picture changed: the look, and its maps
        g_pvf.key = key;
        PvdLookF(&g_pvf.in, lk, noise, ty ? g_fogTyLut.mean : PVD_CPLX_MEAN, ty ? g_fogTyLut.gain : 1.0f, lv != FTY_OFF, spec, &g_pvf.L);
        if (g_pvf.pic == 2) PvvLit(&g_pvf.L, &g_pvf.in.grid);  // v3.86 PV2: the pause's lamps, each behind THIS fog (unit LT)
        if ((g_pvf.L.fog && !PvFogMap(dev, &g_pvf.tex, 0)) || (g_pvf.L.lamp && !PvFogMap(dev, &g_pvf.lampTex, 1))) {
            PvFogOff("its texture could not be made");
            return;
        }
    }
    QueryPerformanceCounter(&t1);
    if (!g_pvf.L.fog && !g_pvf.L.lamp) return;
    v.w = FxW(), v.h = FxH();
    PvdCrop(v.w, v.h, (float)g_pvf.w, (float)g_pvf.h, &v.u0, &v.v0, &v.u1, &v.v1);
    base = FogTyMean(lk);
    memset(&wv, 0, sizeof wv);
    if (ty) {  // v3.89 FB: the picture's camera stands in the same world-fixed banks
        static const float kPh[3] = { 0, 0, 0 };
        float V[16], P[16], feet[3];
        PvdCamera(&g_pvf.in, (float)g_pvf.w / (float)g_pvf.h, V, P, feet);
        FogWaveSetup(V, P, feet, &g_pvf.L.c, lk->weight.level, kPh, &wv);
        FogTyWind(s_tyWind, ty, spec, dt), FogTyTexMake(&wv, ty, (const float (*)[2])s_tyWind, &tt);
    }
    for (r = 0; r < FOG_GRID_ROWS; ++r)
        for (c = 0; c < FOG_GRID_COLS; ++c) {
            float l[3];
            FogLitSample(&g_pvf.in.grid, c, r, l);
            if (!ty) rgb[r][c] = FogLitColour(base, l, lk->scatter, spec, 0);
            else {  // v3.89 FB: the lamps' light alone: the map brings the fog's own colour
                const unsigned x = FogLitColourK(base, l, lk->litK, lk->litCap, spec), y = base;
                unsigned d3 = 0;
                int sh;
                for (sh = 0; sh < 24; sh += 8) {
                    const int dl = (int)(x >> sh & 255u) - (int)(y >> sh & 255u);
                    if (dl > 0) d3 |= (unsigned)dl << sh;
                }
                rgb[r][c] = lk->litK > 0.0f ? FogTyScale(d3, g_pvf.L.gain) : 0u;
            }
        }
    if (!FxSave(dev, &sv, 0)) return;
    for (i = 0; i < PVF_NTSS; ++i)
        if (FAILED(((SpGetTSS_t)VT(dev, SPV_GETTSS))(dev, kPvfTss[i][0], kPvfTss[i][1], &tss[i]))) saved = -1;
    if (saved < 0) {
        FxRestore(dev, &sv);
        return;
    }
    __try {
        FxBase(dev);
        PvBlend(dev, 5 /*SRCALPHA*/, 6 /*INVSRCALPHA*/);
        if (g_pvf.L.fog) {
            const int nz = g_pvf.L.passes > 1;
            FxSampler(dev, g_pvf.tex, 0, 0);
            PvFogStages(dev, nz, ty != 0);
            for (i = 0; i < g_pvf.L.passes && ok; ++i) {
                const int slice = PvdCplxSlice(i);
                float off[2][2];
                for (st = 0; nz && !ty && st < 2; ++st) {
                    for (ax = 0; ax < 2; ++ax) g_pvfWind[i][st][ax] = FogCplxWindStep(g_pvfWind[i][st][ax], slice, FOG_CRV_N, st, ax, spec, dt);
                    FogCplxOffset(slice, FOG_CRV_N, st, g_pvfWind[i][st], 0.0f, g_pvf.in.pitch, 1, &off[st][0], &off[st][1]);
                }
                ok = PvFogGrid(dev, &v, rgb, alpha, nz ? (const float (*)[2])off : NULL, slice, nz && ty ? &tt : NULL,
                               ty ? FogCurveInv(&g_pvf.L.c, g_pvf.L.c.veil + (FTY_FLAT_Y * g_pvf.L.c.top - g_pvf.L.c.veil) * ((float)i + 0.5f) / (float)g_pvf.L.passes) : 0.0f);
            }
        }
        if (ok && g_pvf.L.lamp) {  // Infrared Vision: black with distance, over its fog (flat: no noise)
            FxSampler(dev, g_pvf.lampTex, 0, 0);
            PvFogStages(dev, 0, 0);
            ok = PvFogGrid(dev, &v, NULL, alpha, NULL, 0, NULL, 0.0f);
        }
        if (ok) {
            PvFogStages(dev, 0, 0);
            ok = PvFogWisps(dev, &v, lv != FTY_OFF ? lk->weight.level + 1 : 0, lk, spec, a, dt);
            if (ok && lk->flecks && wv.on && g_pvf.L.fog) ok = PvFogFlecks(dev, &v, lk, &wv, spec, a, dt);  // v3.89 FB
        }
    } __finally {
        for (i = 0; i < PVF_NTSS; ++i) ((SpSetTSS_t)VT(dev, SPV_SETTSS))(dev, kPvfTss[i][0], kPvfTss[i][1], tss[i]);
        FxRestore(dev, &sv);
    }
    if (!ok) {
        PvFogOff("a draw failed");
        return;
    }
    if (g_pvf.L.fog) PpFogPicture(base, g_pvf.L.c.top * a);  // v3.86 BL: Stock's Bloom holds back on this fog too (post.inc)
    PvFogSay(PVFW_DRAWN, back, qf.QuadPart ? (double)(t1.QuadPart - t0.QuadPart) * 1000.0 / (double)qf.QuadPart : 0.0);
}
// screenfx.inc FxBackdropFilter: the page's picture is on the back buffer (its ghosts hidden, its shadows drawn), nothing else yet.
// a: the picture's fade (1 = opaque); while a page is left its fog goes with the picture
static void PvFogOver(float a)
{
    void *dev = DEV;
    const int shown = FxPageShown();
    const int back = g_fxFading ? g_pvFade.shown : g_pvBackFrame == g_fxFrame ? g_pvBack : PVB_STOCK;
    const int f = shown ? PvPageFilter() : PvLeaveFilter(), spec = PvFogSpec(f);
    const int lv = FogRowGet(0), ty = FogTyOn(lv);  // v3.89 FB
    const int live = back == PVB_PAUSE && PvvFresh();  // v3.86 PV2: the pause's picture from before its fog (else its own: nothing is added)
    const int none = FogGateLevel(lv != FTY_OFF ? FOG_LOW : FOG_OFF, spec) == FOG_OFF || f == FXF_SKETCH || (live && !PvvHere());
    int drawn = 0;
    float now, dt;
    if (g_pvfOff || g_fogFailed || !dev || !(a > 0.0f)) return;
    if (none && !live) return;  // (Off, but Infrared Vision's lamp; none under Memo Sketch: as play)
    if (back == PVB_PAUSE && !live) {
        if (shown && PvPageEnv()) PvFogSay(PVFW_LIVE, back, 0.0);
        return;
    }
    if (!live && back != PVB_STOCKPIC && back != PVB_PICTURE) return;  // (the hallway, the title scene, Off)
    if (!live && PvvPicBits(back == PVB_PICTURE ? g_fxPrevPath : g_pvStockPath) & 1) {  // v3.86 PV2: an F7 picture taken in fog: never a second one
        if (shown) PvFogSay(PVFW_OWN, back, 0.0);
        return;
    }
    __try {
        if (!FxOnBackBuffer(dev)) return;
        FxDeviceCheck(dev);
        g_pvfFrame = g_fxFrame;
        if (!none && !PvFogSource(dev, back, shown)) {
            if (shown) PvFogSay(PVFW_NODEPTH, back, 0.0);
            return;
        }
        now = FxSecs();
        dt = g_pvfT < 0.0f || now < g_pvfT ? 0.0f : now - g_pvfT;
        if (dt > 0.1f) dt = 0.1f;
        g_pvfT = now;
        if (!none) {
            FogLookT lk;
            FogLookNow(g_pvf.in.stage, spec, 0.25f, 1.0f, &lk);  // v3.89 FB: the look play draws (a breath half in; its layer)
            if (lk.noise) DofDevCheck(dev);  // (a new device forgets the old one's noise first, as fog.inc)
            PvFogDraw(dev, back, a, &lk, lk.noise && (ty ? FogTyNoiseTex(dev, lk.type, lk.weight.level, spec) : FogNoiseTex(dev)), lv, spec, dt);
            drawn = !g_pvfOff;
        }
        if (live) PvvGlowOver(dev, a, drawn ? &g_pvf.L : NULL);  // v3.86 PV2: after the fog, as play
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        PvFogOff("a fault inside its draw");
    }
}
