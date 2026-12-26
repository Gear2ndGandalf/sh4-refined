// v3.84 WISP: the near wisps (fog you walk through by the camera). Included from sh4windowmod.c after dof.inc and before fog.inc;
// called from ONE marked line in fog.inc's FogFrame, right after FogDraw (the same point as the slices: the hook at 0x4EFBCA,
// after the world draw, before the light grid). Every decision is pure in fogwisp_sim.h (WspStep): this file reads the camera,
// draws the sprites WspStep lists in ONE batch (FXX_SMOKE, one texture, one DrawPrimitiveUP) and logs once per room.
// Each sprite is a flat quad at its own view depth w (z = P22 + P32 / w, FogQuadZ), depth-tested GREATER like the slices (SH4's
// depth runs backwards), no depth write: walls nearer than the wisp cut it. Colour = the slices' colour (FogFrame's rgb: the
// Colour row incl. World, the filters' own colour); alpha = WspStep's (the fog's level, density, eased k, the filter's k).
// State: saved and put back as FogDraw does (DofCtxSave / DofCtxRestore; a fault: DofCtxRescue, wisps off for the session).
// No game byte is written; no ini is read here.
#include "fogwisp_sim.h"

// v3.84 MERGE: g_fogWisps (0 Off, 1 Low, 2 High) is fxrows.inc's mirror of Environment > Fog > Wisps ([ScreenEffects] FogWisps).
// The frame is split in three so the batch draws INSIDE FogDraw, after the slices and before depth of field's stencil field is
// cleared: FogWispPrep (before FogDraw: the camera, WspStep, the texture), FogWispDraw (in FogDraw: the batch, her stencil test
// when her mark went in), FogWispLog (after FogDraw: the once-a-room line).

static WspState g_wspSt;
static float g_wspV[16];                  // last frame's view matrix (0xF4E720): the camera's motion = parallax
static int g_wspVOk;
static int g_wspFailed;                   // a fault or a failed draw: off for the session (the fog goes on)
static DWORD g_wspRoomLogged = 0xFFFFFFFFu;
static unsigned g_wspDrawnN;
static WspIn g_wspIn;                     // v3.84 MERGE: this frame's prepared batch (game thread only)
static WspOut g_wspOut;
static void *g_wspTex;
// v3.91 GLOW: the Darkness takes the fogs' own brightness: set by FogFrame round play's drawing only (1 otherwise: previews keep their look)
static float g_fogDrkK = 1.0f;
static unsigned FogDim(unsigned rgb)  // exactly rgb at 1
{
    const float k = g_fogDrkK;
    if (!(k < 1.0f)) return rgb;
    return (rgb & 0xFF000000u) | (unsigned)((float)(rgb >> 16 & 255u) * k + 0.5f) << 16 |
           (unsigned)((float)(rgb >> 8 & 255u) * k + 0.5f) << 8 | (unsigned)((float)(rgb & 255u) * k + 0.5f);
}
static unsigned g_wspRgb;
static float g_wspP22, g_wspP32;
static int g_wspDrawn;                    // sprites drawn this frame
static FogFleckT g_fogFleck[FTY_FLECK_MAX];  // v3.89 FB: this frame's flakes / embers (pixels), ...
static int g_fogFleckN;                      // ... how many ...
static unsigned g_fogFleckRgb;               // ... their colour
static LARGE_INTEGER g_wspT0;
static void FogWispFail(const char *why)
{
    if (g_wspFailed) return;
    g_wspFailed = 1;
    Log("fog: wisps off for this session: %s (the fog's slices are not affected)", why);
}
// dev: the game's device at 0x4EFBCA; lv / den: the Fog / Density rows; spec: FOGX_*; rgb: the slices' colour (FogColour);
// k: the fog's eased strength (g_fogK); pw: her view depth (0 = not found); fig: her feet / head on screen (pixels; NULL = not
// on screen); vp: the viewport fig is in; dt: seconds; room: stage << 16 | room
static void FogSliceStencil(void *dev, int t);  // fog.inc (v3.84 MASK: a slice's stencil test)
static float FogFrameAlphaAt(float w);          // fog.inc (v3.84.1 CORE: this frame's fog alpha at view depth w; 0 = no fog)
// 1 = a batch is ready for FogWispDraw this frame; phase: 0xFD5C20 (v3.84 FIX1 F1: none in a cut-scene, fogwisp_sim.h WspFrameOn)
// v3.89 FA: lv = the weight's level + 1 (0: no fog), ceil = its ceiling (was: the Fog and Fog Density rows)
// v3.89 FB: lk = what the fog is made of: its wisps row, its colour, a fog type's own alpha / size / brightness for them
static int g_wspLevel;                    // WSP_* of this frame
static int g_fogFleckDrawn;               // v3.89 FB: flakes / embers drawn this frame
static int FogWispPrepB(void *dev, int lv, const FogLookT *lk, int spec, float k, float pw, float (*fig)[2], const Viewport8 *vp,
                        const FogGroundT *gr, float dt, int phase)
{
    const FogTyT *const ty = lk->type ? &kFty[lk->type] : NULL;
    int i;
    WspIn *const pin = &g_wspIn;
    WspOut *const pout = &g_wspOut;
    float P[16], V[16];
    g_wspDrawn = 0, g_wspOut.n = 0, g_wspOut.want = -1;
    g_wspLevel = lk->wisps, g_fogFleckN = g_fogFleckDrawn = 0;
    if (g_wspFailed || lk->wisps <= WSP_OFF || !WspFrameOn(phase)) {  // (a cut-scene: the state starts afresh after it)
        g_wspSt.init = 0, g_wspVOk = 0;
        return 0;
    }
    QueryPerformanceCounter(&g_wspT0);
    if (!g_wspSt.seed) g_wspSt.seed = 0x57155u;  // (a fixed seed: the same room looks the same each visit)
    __try {
        memcpy(P, (const void *)0x12E3ED0, sizeof P);  // the camera's own projection (cam+0xA0, as FogDraw's p22 / p32)
        memcpy(V, (const void *)0xF4E720, sizeof V);   // the view matrix (as Complex Fog's FogCplxFrame)
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        FogWispFail("reading the camera's matrices (012E3ED0 / 00F4E720) faulted");
        return 0;
    }
    memset(pin, 0, sizeof *pin);  // (roomFog, v3.88 G: also in a room's first frames, before its probe answered: FOGG_ENTER)
    pin->dt = dt, pin->level = lk->wisps, pin->fogLv = lv, pin->ceil = lk->weight.ceil, pin->roomFog = g_dofProbeState != 2, pin->spec = spec;
    pin->dbg = g_fogDbg, pin->shed = BgGpuLevel() >= BGG_HALF, pin->k = k, pin->pw = pw;
    if (_finite(P[0] + P[5] + P[10] + P[14]) && fabsf(P[0]) > 1e-3f && fabsf(P[5]) > 1e-3f) {
        pin->tanX = 1.0f / fabsf(P[0]), pin->tanY = 1.0f / fabsf(P[5]);
        pin->sgnX = P[0] > 0.0f ? 1.0f : -1.0f, pin->sgnY = P[5] > 0.0f ? 1.0f : -1.0f;
        if (P[10] < 1.0f && P[14] > 0.0f) pin->wNear = P[14] / (1.0f - P[10]);  // z = 1 (the near plane): w = P32 / (1 - P22)
    }
    pin->moved = g_wspVOk && WspRelMotion(g_wspV, V, pin->M);
    memcpy(g_wspV, V, sizeof g_wspV), g_wspVOk = 1;
    if (fig && vp && vp->w > 0 && vp->h > 0) {
        int e;
        pin->figOk = 1;
        for (e = 0; e < 2; ++e) {
            pin->fig[e][0] = (fig[e][0] - (float)vp->x) / (float)vp->w * 2.0f - 1.0f;
            pin->fig[e][1] = 1.0f - (fig[e][1] - (float)vp->y) / (float)vp->h * 2.0f;
        }
    }
    WspStep(&g_wspSt, pin, spec == FOGX_SPIRIT ? 0.0f : FogVisionK(spec, lk->weight.level), pout);  // v3.89 FB: by Density too (was kFogSpecK)
    if (g_wspOut.n <= 0) return 0;
    for (i = 0; ty && i < pout->n; ++i) {
        WspSpr *const q = &pout->q[i];
        q->a *= ty->wspA, q->hx *= ty->wspR, q->hy *= ty->wspR;
        if (gr) q->cy = 1.0f - 2.0f * FogTyLift(gr, q->w, 0.5f + 0.5f * q->cx, 0.5f - 0.5f * q->cy, 0.5f * q->hy);
    }
    g_wspTex = FxTexture(dev, FXX_SMOKE);
    if (!g_wspTex) {
        FogWispFail("the smoke texture could not be made");
        g_wspOut.n = 0;
        return 0;
    }
    g_wspRgb = FogDim(ty && spec != FOGX_THERMAL ? FogTyScale(lk->nearRgb, ty->wspTone) : lk->nearRgb),  /* v3.91 GLOW */ g_wspP22 = P[10], g_wspP32 = P[14];
    return 1;
}
// v3.84 FIX1 (F6, AUDIT1 L1): a fault anywhere in the wisps' frame code switches only the wisps off (never the fog)
static int FogWispPrep(void *dev, int lv, const FogLookT *lk, int spec, float k, float pw, float (*fig)[2], const Viewport8 *vp,
                       const FogGroundT *gr, float dt, int phase)
{
    __try {
        return FogWispPrepB(dev, lv, lk, spec, k, pw, fig, vp, gr, dt, phase);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        g_wspOut.n = 0;
        FogWispFail("a fault inside their frame step");
        return 0;
    }
}
// v3.89 FB: Ash's flakes, Rust Haze's embers (fogtype_sim.h FogFleckAt): placed in the world, listed here, drawn in the wisps' batch.
// 1 = some are on the screen. gr: this frame's camera (its FogWaveT); k: the fog's eased strength
static int FogFleckPrep(void *dev, const FogLookT *lk, const FogGroundT *gr, const FogFleckMoveT *mv, float k, int spec)
{
    float p22, p32;
    int i;
    g_fogFleckN = 0;
    if (g_wspFailed) return 0;
    __try {
        p22 = *(const volatile float *)(0x12E3ED0 + 4 * 10), p32 = *(const volatile float *)(0x12E3ED0 + 4 * 14);
        for (i = 0; i < lk->flecks && i < FTY_FLECK_MAX; ++i) {
            FogFleckT *const f = &g_fogFleck[g_fogFleckN];
            if (!FogFleckAt(&gr->wv, gr->p0, gr->p5, lk->type, lk->weight.level, mv, i, f)) continue;
            f->a *= k * (1.0f - FogFrameAlphaAt(f->w)), f->x = gr->vx + f->x * gr->vw, f->y = gr->vy + f->y * gr->vh, f->r *= gr->vh;
            if (f->a > 0.004f) ++g_fogFleckN;
        }
        if (g_fogFleckN && (g_wspTex = FxTexture(dev, FXX_SMOKE)) == NULL) g_fogFleckN = 0;  // (its soft disc)
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        g_fogFleckN = 0;
        FogWispFail("a fault inside the flakes' step");
        return 0;
    }
    g_wspP22 = p22, g_wspP32 = p32, g_fogFleckRgb = FogDim(FogTyFleckRgb(lk->type, spec));  // v3.91 GLOW
    return g_fogFleckN > 0;
}
// inside FogDraw (its DofCtxSave already holds every state; DofCtxRestore there puts them back): the batch on the target W x H;
// player: her mark is in depth of field's field this frame -> the sprites skip her pixels (read only NOTEQUAL FOG_M_CODE, as
// the slices nearer than her). A fault or a failed draw: wisps off for the session; the fog's own result is not changed
// v3.84 FIX1 (F2): pw = her view depth (0 = unknown); without her mark (player 0) only the sprites fogwisp_sim.h WspSprOk keeps
// (beyond her depth x 1.1; none when her depth is unknown)
// v3.84.1 CORE: her stencil mark is retired. "Off her face" = WspStep's screen fade round her figure (WSP_FACE*, wisps nearer
// than her depth x WSP_FACE_K), which needs her figure on screen this frame (g_wspIn.figOk): then the sprites in front of her may
// draw (as with her mark before); without it only WspSprOk's beyond-her rule (her depth x 1.1; none if her depth is unknown).
// Each wisp's alpha x (1 - the fog's alpha at its own view depth, FogFrameAlphaAt): far wisps sink into the fog
static void FogWispDraw(void *dev, float W, float H, float pw)
{
    const int face = g_wspIn.figOk && pw > 0.0f;
    static SpVtx v[6 * (WSP_MAX + FTY_FLECK_MAX)];  // v3.89 FB: + the flakes
    const WspOut *const pout = &g_wspOut;
    const float p22 = g_wspP22, p32 = g_wspP32;
    const unsigned rgb = g_wspRgb;
    void *const tex = g_wspTex;
    int i, n = 0, drawn = 0;
    if (g_wspFailed || (pout->n <= 0 && g_fogFleckN <= 0) || !tex) return;
    {
        __try {
            for (i = 0; i < pout->n; ++i) {
                static const float kC[4][2] = { { -1, -1 }, { 1, -1 }, { -1, 1 }, { 1, 1 } };
                static const int kT[6] = { 0, 1, 2, 1, 3, 2 };
                const WspSpr *q = &pout->q[i];
                const float cx = (q->cx * 0.5f + 0.5f) * W, cy = (0.5f - 0.5f * q->cy) * H;
                const float hx = q->hx * 0.5f * W, hy = q->hy * 0.5f * H, cs = cosf(q->rot), sn = sinf(q->rot);
                const float u0 = 0.25f * (float)(q->cell & 3), v0 = 0.5f * (float)(q->cell >> 2);
                const DWORD c = (DWORD)(WspSat(q->a * (1.0f - FogFrameAlphaAt(q->w))) * 255.0f + 0.5f) << 24 | (rgb & 0xFFFFFFu);
                float z;
                int m;
                if (!WspSprOk(q->w, face, pw)) continue;        // v3.84 FIX1 F2 / v3.84.1 CORE: no face rule: none nearer than her
                if (!FogQuadZ(q->w, p22, p32, &z)) continue;  // (before the near plane or beyond the far one: none)
                for (m = 0; m < 6; ++m) {
                    const int cc = kT[m];
                    const float ox = kC[cc][0] * hx, oy = kC[cc][1] * hy;
                    SpVtx *w = &v[n++];
                    w->x = cx + ox * cs - oy * sn - 0.5f;
                    w->y = cy + ox * sn + oy * cs - 0.5f;
                    w->z = z, w->rhw = 1.0f, w->c = c;
                    w->u = u0 + (kC[cc][0] > 0 ? 0.25f - 0.5f / 1024.0f : 0.5f / 1024.0f);
                    w->v = v0 + (kC[cc][1] > 0 ? 0.5f - 0.5f / 512.0f : 0.5f / 512.0f);
                }
                ++drawn;
            }
            for (i = 0; i < g_fogFleckN; ++i) {  // v3.89 FB: small soft discs (cell 5), after the wisps: they fall before them
                static const int kX[6] = { 0, 1, 0, 1, 1, 0 }, kY[6] = { 0, 0, 1, 0, 1, 1 };
                const FogFleckT *const f = &g_fogFleck[i];
                const DWORD c = (DWORD)(WspSat(f->a) * 255.0f + 0.5f) << 24 | (f->tone == 1.0f ? g_fogFleckRgb & 0xFFFFFFu : FogTyScale(g_fogFleckRgb, f->tone));  // v3.90 FOG: + tone
                float z;
                int m;
                if (!FogQuadZ(f->w, p22, p32, &z)) continue;
                for (m = 0; m < 6; ++m) {
                    SpVtx *const w = &v[n++];
                    float ox, oy;
                    FogFleckCorner(f, f->r, kX[m], kY[m], &ox, &oy);  // v3.90 FOG: Ash's flakes turn
                    w->x = f->x + ox - 0.5f, w->y = f->y + oy - 0.5f, w->z = z, w->rhw = 1.0f, w->c = c;
                    w->u = kX[m] ? 0.5f - 0.5f / 1024.0f : 0.25f + 0.5f / 1024.0f, w->v = kY[m] ? 1.0f - 0.5f / 512.0f : 0.5f + 0.5f / 512.0f;
                }
                ++g_fogFleckDrawn;
            }
            if (n) {
                DofFlatStates(dev);                           // FxBase (no stencil, no fog, no alpha test), PS 0, VS 0x144
                FxSampler(dev, tex, 0, 0);                    // clamp, linear
                ((SpSetTSS_t)VT(dev, SPV_SETTSS))(dev, 0, 1 /*COLOROP*/, 2 /*SELECTARG1*/);   // the colour: the fog's, exactly
                ((SpSetTSS_t)VT(dev, SPV_SETTSS))(dev, 0, 2 /*COLORARG1*/, 0 /*DIFFUSE*/);
                ((SpSetTSS_t)VT(dev, SPV_SETTSS))(dev, 0, 4 /*ALPHAOP*/, 4 /*MODULATE*/);     // the alpha: the puff's x ours
                ((SpSetTSS_t)VT(dev, SPV_SETTSS))(dev, 0, 5 /*ALPHAARG1*/, 2 /*TEXTURE*/);
                ((SpSetTSS_t)VT(dev, SPV_SETTSS))(dev, 0, 6 /*ALPHAARG2*/, 0 /*DIFFUSE*/);
                DofRs(dev, 168 /*COLORWRITEENABLE*/, 7);      // RGB (the back buffer's alpha untouched)
                DofRs(dev, 7 /*ZENABLE*/, 1);
                DofRs(dev, 14 /*ZWRITEENABLE*/, 0);
                DofRs(dev, 23 /*ZFUNC*/, 5 /*GREATER*/);      // as the slices: the wisp shows where the scene lies beyond it
                DofRs(dev, 27 /*ALPHABLENDENABLE*/, 1);
                DofRs(dev, 19 /*SRCBLEND*/, 5 /*SRCALPHA*/);  // as the slices (the colour is not premultiplied)
                DofRs(dev, 20 /*DESTBLEND*/, 6 /*INVSRCALPHA*/);
                FogSliceStencil(dev, FOGT_NONE);  // v3.84.1 CORE: no stencil test (her code is retired)
                if (FAILED(((SpDrawUP_t)VT(dev, SPV_DRAWUP))(dev, 4 /*TRIANGLELIST*/, (UINT)(n / 3), v, sizeof(SpVtx)))) {
                    FogWispFail("the wisps' batch could not be drawn");
                    return;
                }
            }
        } __except (EXCEPTION_EXECUTE_HANDLER) {
            FogWispFail("a fault inside their draw");  // (FogDraw's DofCtxRestore puts every state back)
            return;
        }
    }
    g_wspDrawn = drawn;
}
// after FogDraw: the once-a-room line (the count, the coverage, the CPU cost)
static void FogWispLogB(DWORD room, float pw, int spec)
{
    const WspOut *const pout = &g_wspOut;
    const WspIn *const pin = &g_wspIn;
    const int drawn = g_wspDrawn;
    float wMin, wMax;
    LARGE_INTEGER t0 = g_wspT0, t1;
    if (g_wspFailed || g_wspLevel <= WSP_OFF || pout->want < 0) return;
    QueryPerformanceCounter(&t1);
    if (drawn) ++g_wspDrawnN;
    if (room != g_wspRoomLogged && (drawn || pout->want == 0)) {  // once per room: the count, the coverage, the CPU cost
        static volatile LONG s_q;
        g_wspRoomLogged = room;
        WspVolume(pw, pin->wNear, &wMin, &wMax);
        if (LogQuota(&s_q, 200))
            LogV("fog: wisps %s: stage %lX room %lX: %d sprite(s) of %d (%d left out by the coverage cap), 1 draw call, coverage %.2f screens "
                 "(alpha x area %.2f, scale %.2f), view depth %.0f .. %.0f (her depth %.0f), %.3f ms CPU (%s)", kWspName[(unsigned)g_wspLevel < WSP_N ? g_wspLevel : 0],  // v3.84 FIX1 F6 (L2)
                 room >> 16, room & 0xFFFF, drawn, pout->want, pout->dropped, pout->cover, pout->coverA, pout->scale, wMin, wMax, pw,
                 g_dofQf.QuadPart ? (double)(t1.QuadPart - t0.QuadPart) * 1000.0 / (double)g_dofQf.QuadPart : 0.0, kFogSpecName[spec]);
    }
}
static void FogWispLog(DWORD room, float pw, int spec)  // v3.84 FIX1 (F6): its own fault path (wisps off, the fog goes on)
{
    __try {
        FogWispLogB(room, pw, spec);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        FogWispFail("a fault inside their log line");
    }
}
