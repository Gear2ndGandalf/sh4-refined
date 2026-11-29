// ================================================================ v3.62 HL362: the Saint Medallion's ward and the Holy
// Candle's flame (USER_FEEDBACK_v361 improvements 3 and 4; staging/v362_feedback/w9_holy/PLAN.md). Included by
// screenfx.inc after svveins.inc (it uses the Spirit Vision aura code above it: SvSrc / g_svSrc / g_svOwn, SvSprAdd,
// GvXform / GvTri / GvFlush, SvUntextured, SvPoint). The look itself is holy_sim.h (pure, test/holy_test.c).
//  * Spirit Vision: SvAuraFrame calls HlFrameBegin, then HlHolySource for each holy source (the medallion, key 1; the
//    candles) instead of v3.61's SvHolySprites: the sprites go into the aura sprite list (drawn by SvAuraDraw in both
//    depth passes), the triangles into g_hlTri (projected once a frame, HL_TRI_MAX at most) which SvAuraDraw replays
//    in each pass (HlGeomDraw: GvTri, the pass's depth test and strength). HlFrameEnd logs once a room visit.
//  * Thermal Vision: ThHeatPass calls HlThermalDraw with the footprints' depth state: each placed candle's flame hot.
//  * Hidden [ScreenEffects] HolyLook (1 default; 0 = v3.61's glow, halos, thin ring and orbs) and HolyHeat (1 default;
//    0 = no candle heat under Thermal Vision); missing or not a number = 1.
#include "holy_sim.h"

typedef char HlCellsMatch[(HL_CELL_SOFT == SVC_SOFT && HL_CELL_HALO == SVC_HALO && HL_CELL_ORB == SVC_ORB && HL_CELL_SPARK == SVC_SPARK &&
                           HL_CELL_THIN == SVC_THIN && HL_CELL_MIST0 == SVC_MIST0) ? 1 : -1];  // the atlas cells agree
typedef struct { GvHv v[3]; } HlTriRec;
static HlTriRec g_hlTri[HL_TRI_MAX];  // this frame's triangles, projected (96 bytes each: 384 KB)
static int g_hlTriN, g_hlLook = 1, g_hlHeat = 1;
static LONG g_hlStamp = -1;           // the frame g_hlTri was built in (g_fxFrame)
static double g_hlSpin;               // the medallion's turning clock (s; 1 + HL_FLARE_SPIN x the flare as fast)
static float g_hlSpinLast = -1.0f;    // the latest clock it was stepped to (HlClockStep)
// this frame's numbers (HlFrameEnd's room line)
static int g_hlCandles, g_hlAfter, g_hlMedalTris, g_hlCandleTris, g_hlDet[3], g_hlSprs, g_hlDrop, g_hlMedalDet = -1, g_hlFp;
static volatile LONG g_hlQRoom, g_hlQHeat, g_hlQDrop;

static void HlGv(GvHv *o, const HlV *v)
{
    GvXform(v->p, o->h);
    o->k = v->k;
    memcpy(o->rgb, v->rgb, sizeof o->rgb);
}
static void HlStoreTri(HlOut *o, const HlV *a, const HlV *b, const HlV *c)
{
    HlTriRec *t;
    (void)o;
    if (g_hlTriN >= HL_TRI_MAX) return;  // (the output's triMax keeps it below: a second guard)
    t = &g_hlTri[g_hlTriN++];
    HlGv(&t->v[0], a), HlGv(&t->v[1], b), HlGv(&t->v[2], c);
}
static void HlStoreSpr(HlOut *o, const float p[3], float wr, float rot, int cell, const float rgb[3], float a, float minPx)
{
    (void)o;
    SvSprAdd(p, wr, rot, cell, 1, rgb, a, minPx * g_svUnit);  // additive; minPx in 720-line pixels
}
static void HlOutInit(HlOut *o)
{
    memset(o, 0, sizeof *o);
    o->tri = HlStoreTri;
    o->spr = HlStoreSpr;
    o->triMax = HL_TRI_MAX - g_hlTriN;
    o->eyeOk = g_svEyeOk;
    memcpy(o->eye, g_svEye, sizeof o->eye);
}
// SvAuraFrame, after SvAuraSources: the store starts empty; count the candles among this frame's sources
static void HlFrameBegin(void)
{
    int i;
    g_hlTriN = 0;
    g_hlStamp = g_fxFrame;
    g_hlCandles = g_hlAfter = g_hlMedalTris = g_hlCandleTris = g_hlSprs = g_hlDrop = g_hlFp = 0;
    g_hlDet[0] = g_hlDet[1] = g_hlDet[2] = 0;
    g_hlMedalDet = -1;
    for (i = 0; i < g_svSrcN; ++i)
        if (g_svSrc[i].kind == SVS_HOLY && g_svSrc[i].key != 1) ++g_hlAfter;
}
static int HlRoom302(void)  // Room 302's first-person view (stages 1 and 0x0A, as SvTrackStep)
{
    const DWORD stage = *(volatile DWORD *)0xFD5A90;
    return stage == 1 || stage == 0x0A;
}
// one holy source of SvAuraFrame's loop; 0 = not drawn here (HolyLook 0: v3.61's SvHolySprites draws it)
static int HlHolySource(const SvSrc *s, float now)
{
    const int deep = BgLevel() >= BGL_AI3DP;
    HlOut o;
    if (!g_hlLook) return 0;
    HlOutInit(&o);
    if (s->key == 1) {  // the medallion (SvAuraSources: k calm SV_MEDAL_CALM .. 1 while repelling, flare = repelled lately)
        HlMedal m;
        float pp[3];
        memset(&m, 0, sizeof m);
        memcpy(pp, (const void *)0x10A0F60, 12);  // the player's feet (as SvAuraSources)
        if (!_finite(pp[0] + pp[1] + pp[2])) return 1;
        memcpy(m.feet, pp, sizeof m.feet);
        memcpy(m.chest, s->c, sizeof m.chest);  // SvMedalPos: bone 9 + SV_MEDAL_FWD forward
        m.k = s->k;
        m.flare = s->flare ? FxSat((s->k - SV_MEDAL_CALM) / (1.0f - SV_MEDAL_CALM)) : 0.0f;
        g_hlSpin += (double)HlClockStep(&g_hlSpinLast, now) * (1.0 + HL_FLARE_SPIN * (double)m.flare);
        m.spin = g_hlSpin;
        m.now = now;
        m.firstPerson = g_hlFp = HlRoom302();
        m.detail = deep ? 1 : 2;
        m.sparkK = BgSparkNow();
        g_hlMedalTris = HlMedalBuild(&m, &o);
        g_hlMedalDet = m.detail;
    } else {  // a candle (SvAuraSources: k = the burn fade 0.15 .. 1 x the first-sight fade; kv = the burn fade alone)
        SvOwn *ow;
        HlCandle cd;
        float st;
        if (s->own < 0 || s->own >= SV_OWN_MAX) return 1;  // (SvOwner's index: never; not drawn rather than a stray slot)
        ow = &g_svOwn[s->own];
        st = HlClockStep(&ow->hlLast, now);
        memset(&cd, 0, sizeof cd);
        // the flare smoothed over 0.35 s (a haunting coming and going within the reach flips s->flare per frame); the
        // mist's flow clock at 1 / SV_PULSE_S (2.6 s) calm to 1 / SV_PULSE_FLARE_S (1.4 s) flaring (integrated: no jump)
        ow->flareK += ((s->flare ? 1.0f : 0.0f) - ow->flareK) * FxSat(st / 0.35f);
        if (!_finite(ow->flareK)) ow->flareK = 0.0f;
        ow->hlPhase += st / (SV_PULSE_S + (SV_PULSE_FLARE_S - SV_PULSE_S) * FxSat(ow->flareK));
        if (!_finite(ow->hlPhase) || ow->hlPhase > 1000.0f) ow->hlPhase = 0.0f;
        memcpy(cd.c, s->c, sizeof cd.c);
        cd.k = s->k;
        cd.burn = FxSat((s->kv - 0.15f) / 0.85f);
        cd.flare = FxSat(ow->flareK);
        cd.phase = ow->hlPhase;
        cd.R = s->R;
        memcpy(cd.player, (const void *)0x10A0F60, 12);  // the player's feet: the mist parts round her
        cd.playerOk = _finite(cd.player[0] + cd.player[1] + cd.player[2]);
        cd.now = now;
        cd.seed = FxHash(s->key * 0x9E3779B9u + 0x41u);
        if (g_hlAfter > 0) --g_hlAfter;
        cd.detail = HlCandleDetail(o.triMax, g_hlAfter, deep);
        cd.sparkK = BgSparkNow();
        g_hlCandleTris += HlCandleBuild(&cd, &o);
        ++g_hlCandles;
        ++g_hlDet[cd.detail >= 0 && cd.detail <= 2 ? cd.detail : 0];
    }
    g_hlSprs += o.sprN;
    g_hlDrop += o.triDrop;
    return 1;
}
// SvAuraFrame's end: one line a room visit, 2 s after the first holy source showed (the counts of that frame)
static void HlFrameEnd(float now, DWORD rk)
{
    static DWORD s_room = 0xFFFFFFFFu;
    static float s_t0;
    static int s_done;
    if (!g_hlLook) return;
    if (rk != s_room) s_room = rk, s_done = 0, s_t0 = -1.0f;
    if (g_hlDrop && LogQuota(&g_hlQDrop, 20))
        LogAnomaly("holy light", "%d triangle(s) over the budget of %d this frame (stage %lX room %lX): the farthest parts not drawn",
                   g_hlDrop, HL_TRI_MAX, rk >> 16, rk & 0xFFFF);
    if (s_done || (g_hlMedalDet < 0 && !g_hlCandles)) return;
    if (s_t0 < 0.0f) {
        s_t0 = now;
        return;
    }
    if (now - s_t0 < 2.0f) return;
    s_done = 1;
    if (!LogQuota(&g_hlQRoom, 200)) return;
    Log("screen effects: Spirit Vision holy light (stage %lX room %lX): the medallion's ward %s (%d triangle(s)%s), %d candle(s) "
        "(%d triangle(s): %d full, %d low, %d sprites only), %d sprite(s); %d of %d triangles, %d over",
        rk >> 16, rk & 0xFFFF, g_hlMedalDet < 0 ? "not worn" : g_hlMedalDet == 2 ? "full" : "low", g_hlMedalTris,
        g_hlMedalDet >= 0 && g_hlFp ? ", Room 302: the floor seal only" : "", g_hlCandles, g_hlCandleTris, g_hlDet[2], g_hlDet[1],
        g_hlDet[0], g_hlSprs, g_hlTriN, HL_TRI_MAX, g_hlDrop);
}
// SvAuraDraw (each depth pass, both callers): the frame's triangles through the pass's depth test and strength (g_svZ /
// g_svMul); leaves SvUntextured's states
static int HlGeomDraw(void *dev)
{
    int i;
    if (!g_hlLook || g_hlStamp != g_fxFrame || !g_hlTriN || !g_svVp) return 0;
    SvUntextured(dev);
    for (i = 0; i < g_hlTriN; ++i) GvTri(dev, &g_hlTri[i].v[0], &g_hlTri[i].v[1], &g_hlTri[i].v[2], g_svVp, NULL);
    GvFlush(dev);
    return g_hlTriN;
}

// ---- Thermal Vision: each placed candle's flame hot (ThHeatPass, with the footprints' depth state: walls hide it)
typedef struct { void *dev; const Viewport8 *vp; } HlHeatCtx;
static void HlHeatTri(HlOut *o, const HlV *a, const HlV *b, const HlV *c)
{
    const HlHeatCtx *x = (const HlHeatCtx *)o->ctx;
    GvHv p[3];
    SvPoint(&p[0], a->p, a->k, a->rgb);  // SvPoint: the prints' pull toward the camera (TP_PULL) applies
    SvPoint(&p[1], b->p, b->k, b->rgb);
    SvPoint(&p[2], c->p, c->k, c->rgb);
    GvTri(x->dev, &p[0], &p[1], &p[2], x->vp, NULL);
}
// depthOk: the footprints are depth-tested this frame (ThHeatPass's printZUsed); without the scene's depth a candle behind a
// wall would show, so none is drawn (logged once a session)
static int HlThermalDraw(void *dev, const Viewport8 *vp, float now, int depthOk)
{
    static int s_logged, s_noDepth;
    const BYTE *hs = (const BYTE *)0x10A28E0;
    int n = *(volatile int *)0x10A1EB4, i, drawn = 0, tris = 0;
    HlHeatCtx x;
    HlOut o;
    if (!g_hlHeat || !vp) return 0;
    if (!depthOk) {
        if (n > 0 && !s_noDepth++)
            LogV("screen effects: Holy Candles under Thermal Vision: no scene depth for the footprints this frame: their heat not "
                 "drawn (walls could not hide it)");
        return 0;
    }
    if (n < 0) n = 0;
    if (n > 32) n = 32;
    x.dev = dev, x.vp = vp;
    memset(&o, 0, sizeof o);
    o.tri = HlHeatTri;
    o.ctx = &x;
    o.triMax = 40 * SV_HOLY_MAX;
    o.eyeOk = SvEye(o.eye);
    for (i = 0; i < n && drawn < SV_HOLY_MAX; ++i) {  // the holy snapshot (as SvAuraSources): type 2 = a placed candle
        const BYTE *e = hs + 0x30 * i;
        const float *p = (const float *)(e + 0x10);
        float fade = 1.0f;
        if (*(const int *)e != 2 || !_finite(p[0] + p[1] + p[2])) continue;
        __try {  // the burn 0..100: [[[owner + 0x408] + 0xF0] + 0x20] (as SvAuraSources)
            const BYTE *ow = *(const BYTE *const *)(e + 4), *w = ow ? *(const BYTE *const *)(ow + 0x408) : NULL;
            const BYTE *rec = w ? *(const BYTE *const *)(w + 0xF0) : NULL;
            if (rec) {
                const float burn = *(const float *)(rec + 0x20);
                if (_finite(burn)) fade = 0.35f + 0.65f * FxSat(1.0f - burn / 100.0f);
            }
        } __except (EXCEPTION_EXECUTE_HANDLER) {
        }
        tris += HlCandleHeat(p, fade, now, (unsigned)i * 0x9E3779B9u + 0x7E47u, &o);
        ++drawn;
    }
    GvFlush(dev);
    if (drawn && !s_logged && LogQuota(&g_hlQHeat, 1)) {
        s_logged = 1;
        Log("screen effects: Holy Candles under Thermal Vision: %d flame(s) drawn hot (%d triangle(s); depth-tested with the "
            "footprints: walls hide them)", drawn, tris);
    }
    return drawn;
}
// Init (screenfx.inc's ini block): the two hidden keys and the start line
static int HlKeyRead(const char *key)
{
    char b[16], *end = NULL;
    long v;
    GetPrivateProfileStringA("ScreenEffects", key, "", b, sizeof b, g_iniPath);
    v = b[0] ? strtol(b, &end, 10) : 1;
    return HlKey(b[0] && end && !*end, (int)v);
}
static void HlIniRead(void)
{
    g_hlLook = HlKeyRead("HolyLook");
    g_hlHeat = HlKeyRead("HolyHeat");
    Log("screen effects: Spirit Vision holy light: %s ([ScreenEffects] HolyLook %d); Thermal Vision: %s ([ScreenEffects] HolyHeat %d)",
        g_hlLook ? "v3.62's (the Saint Medallion a ward of turning sigil rings, rays and motes; the Holy Candle a pillar of warm "
                   "light, rising sparks and a layered mist out to its reach, wild flames when a ghost is near)" : "v3.61's (a gold glow, halos, a thin ring and orbs)",
        g_hlLook, g_hlHeat ? "a Holy Candle's flame hot" : "no candle heat", g_hlHeat);
}
