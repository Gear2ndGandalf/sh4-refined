// lantern_pass_host_test.c: the checks of the light pass itself
static float *g_tri;            // what blocks the light: the room's solid triangles without the cut-out ones, then the figures' boxes
static int g_triN, g_triRoom;
static float Turned(const float *p, const float *m, int c) { return p[0] * m[c] + p[1] * m[4 + c] + p[2] * m[8 + c] + m[12 + c]; }
static void Blockers(void)
{
    const int o = DsI(g_room + 8);
    const BYTE *p = g_room + o + DsI(g_room + o + 4);
    int i, q, k, c, r, t;
    if (!g_tri) g_tri = (float *)malloc(36 * 400000);
    g_triN = 0;
    for (i = DsI(g_room + o); i > 0; --i, p += DsI(p)) {
        DsMesh e;
        if (!*(const short *)(p + 0x18) && DsMeshOf(p, &e))
            for (q = 0; q + 2 < e.ni; ++q) {
                if (e.idx[q] == e.idx[q + 1] || e.idx[q + 1] == e.idx[q + 2] || e.idx[q] == e.idx[q + 2]) continue;
                for (c = 0; c < 3; ++c) memcpy(g_tri + 9 * g_triN + 3 * c, e.vtx + 24 * e.idx[q + c], 12);
                ++g_triN;
            }
        if (!DsI(p)) break;
    }
    g_triRoom = g_triN;
    for (i = 0; i < g_figs; ++i)
        for (r = 0; r < (int)D(g_mesh + 0xC); ++r) {
            const BYTE *rec = g_mesh + D(g_mesh + 0x1C + 4 * r), *tr = rec + 0x40;
            for (t = 0; t < 12; ++t, tr += 4, ++g_triN)
                for (k = 0; k < 3; ++k) for (c = 0; c < 3; ++c) g_tri[9 * g_triN + 3 * k + c] = Turned(F(rec + 0x78 + 16 * tr[k]), g_mats[i][0], c);
        }
}
static float Way(const float *l, const float *d, const float *t)  // where the way l + s d meets the triangle; 9: it does not
{
    float e1[3], e2[3], p[3], q[3], s[3], det, u, v;
    LpSub(t + 3, t, e1), LpSub(t + 6, t, e2), LpSub(l, t, s);
    p[0] = d[1] * e2[2] - d[2] * e2[1], p[1] = d[2] * e2[0] - d[0] * e2[2], p[2] = d[0] * e2[1] - d[1] * e2[0], det = LpDot(e1, p);
    if (fabsf(det) < 1e-9f) return 9;
    u = LpDot(s, p) / det;
    q[0] = s[1] * e1[2] - s[2] * e1[1], q[1] = s[2] * e1[0] - s[0] * e1[2], q[2] = s[0] * e1[1] - s[1] * e1[0], v = LpDot(d, q) / det;
    return u >= 0 && v >= 0 && u + v <= 1 ? LpDot(e2, q) / det : 9;
}
static int g_mid, g_say;
static struct { int lit, dark, wrongLit, wrongDark, byRoom, byFig, amount, other, back; } g_t;
static void Truth(void)  // every pixel of the picture against rays from the flame
{
    float l[3], eye[3], plane[20];
    int i, k, t;
    memset(&g_t, 0, sizeof g_t), CK(LpCamera(g_lpa.cam, eye, plane), "an eye");
    Blockers();
    LanFlame(l);
    if (LanFree(NULL, g_drkCarry.p, l) < 1) memcpy(l, g_drkCarry.p, 12);
    for (i = 0; i < W * H; ++i) {
        float d[3], q, want = 0, got = 0, room = 9, fig = 9, near_ = 9, own = .0005f;
        int back = 0;  // a sheet seen from its other side: the flame lights the side one does not see
        for (k = 0; k < 3; ++k) got += g_col[i][k] - g_dark[i][k];
        if (g_soft[i]) continue;
        LpSub(g_wp[i], l, d), q = 1 - LpDot(d, d) / (g_drkCarry.r * g_drkCarry.r);
        if (q <= 0) { g_t.other += got > .002f; continue; }
        for (k = 0; k < 3; ++k) want += g_al[i][k] * q * q * g_drkCarry.rgb[k];
        if (want < .06f) continue;
        for (t = 0; t < g_triN; ++t) {
            const float s = Way(l, d, g_tri + 9 * t);
            if (s > .0005f && s < .985f) { if (t < g_triRoom) room = s; else fig = s; }
            else if (s >= .985f && s < .9998f) near_ = s;
            if (t < g_triRoom && fabsf(s - 1) < own) {
                float n[3], a[3], b[3];
                LpNormal(g_tri + 9 * t, g_tri + 9 * t + 3, g_tri + 9 * t + 6, n), LpSub(eye, g_tri + 9 * t, a), LpSub(l, g_tri + 9 * t, b), own = fabsf(s - 1), back = LpDot(n, a) * LpDot(n, b) < 0;
            }
        }
        if (near_ < 9 && room == 9 && fig == 9) continue;  // (something a hand's breadth before it: too near to say)
        if (back && fig == 9) room = 1, ++g_t.back;
        if (room < 9 || fig < 9) {
            ++g_t.dark, g_t.wrongLit += got > .3f * want;
            if (got <= .3f * want) { if (room < 9) ++g_t.byRoom; else ++g_t.byFig; }
        } else {
            if (g_say && got < .3f * want && g_t.wrongDark % 40 == 0) printf("   wrongly dark %d,%d at %.0f %.0f %.0f from %.0f %.0f %.0f, stencil way %.3f\n", i % W, i / W, g_wp[i][0] - g_her[0], g_wp[i][1] - g_her[1], g_wp[i][2] - g_her[2], l[0] - g_her[0], l[1] - g_her[1], l[2] - g_her[2], near_);
            ++g_t.lit, g_t.wrongDark += got < .3f * want;
            if (got >= .3f * want) g_t.amount += fabsf(got - want) > .05f * want + .02f && g_col[i][0] < 1;
        }
    }
    printf("   pixels: %d lit (%d wrongly dark, %d another amount), %d in shadow (%d wrongly lit; right: %d by the room, %d by a figure; %d on a side turned away), %d beyond the reach\n",
           g_t.lit, g_t.wrongDark, g_t.amount, g_t.dark, g_t.wrongLit, g_t.byRoom, g_t.byFig, g_t.back, g_t.other);
}
static void Check(const char *what) { CK(D(0xF2A868) == 1 && !D(0xF2A870), "%s: the game's switches are back", what), CK(StatesBack(), "%s: every state is back", what), CK(g_mid || StencilEmpty(), "%s: the stencil is empty", what), g_mid = 0; }  // g_mid: the pass did not get as far as the stencil
static float g_off[W * H][3], g_old[W * H][3];
static int Same(const float (*a)[3], const float (*b)[3]) { return !memcmp(a, b, sizeof g_off); }
#define Col(a) ((const float(*)[3])(a))
static int g_armFail, g_armFault, g_armGet, g_fadeAll;
static int g_armClear;
static int Arm(void) { g_failClear = g_armClear, g_armClear = 0, g_failDraw = g_armFail, g_faultDraw = g_armFault, g_failGet = g_armGet, g_armFail = g_armFault = g_armGet = 0; return 0; }
static LpaPart g_seen[LPA_PARTS];
static int g_seenN;
static const BYTE *g_seenHalf;
static int Fade(void)  // what walls.inc says while the parts are drawn, put into the list behind them
{
    int i;
    if (!g_fadeAll) memcpy(g_seen, g_lpaPart, sizeof g_seen), g_seenN = g_lpa.n;
    for (i = 0; i < g_lpa.n && g_fadeAll; ++i) g_lpaPart[i].faded = g_fadeAll < 3 ? g_fadeAll : g_lpaPart[i].part == g_seenHalf ? 4 - g_fadeAll : 2;
    if (g_fadeAll == 1 && g_lpa.n) { LpaPart *const q = &g_lpaPart[g_lpa.n - 1]; q->faded = 0, LpaFaded(q->part + 4, 1), CK(!q->faded, "another part"), LpaFaded(q->part, 0), CK(q->faded == 2, "a thing"), LpaFaded(q->part, 1), CK(q->faded == 1, "a room's part"); }
    return 0;
}
// v3.109.0 WALLS: the faint layer of See Through Walls gets the pass's light with the pass's shadows: every part of the room is also written down for it, whole:
// its picture must be the scene's, pixel for pixel, room and figures' shadows and all
static int g_layAll, g_layLit;
static void SeenBoth(void *dev, const BYTE *part, int lit, const BYTE *frame, const float w[3][4], const float *mn, const float *mx)
{
    const int was = g_lpa.n;
    LpaPartSeen(dev, part, lit, frame, w, mn, mx);
    if (!g_layAll || g_lpa.passed == g_fxFrame) return;
    if (was == g_lpa.n && S.rs[27]) return;
    g_stlOn = 1, g_stwLamp = g_lpa.n > was ? g_lpa.n : 0;
    if (g_stl.frame != g_fxFrame) StlDrop();
    if (StlTake(dev, 5, 0, (UINT)*(const int *)(frame - (lit ? 0x1C : 0x10)))) StlPiece(0, (UINT)*(const int *)(frame - (lit ? 0x18 : 0x0C)) - 2, 255);
}
static int LayOff(const float (*a)[3], const float (*b)[3]) { int i, k, n = 0; for (i = 0; i < W * H; ++i) for (k = 0; k < 3; ++k) if (!g_soft[i] && fabsf(a[i][k] - b[i][k]) > .003f) { ++n; break; } return n; }
static void Layer(void)
{
    static float scene[W * H][3];
    const DWORD op1 = S.ts[1][1];
    int i, dark, refs;
    S.ts[1][1] = 1;  // (DISABLE, as the game has it: the layer takes no part with a second stage)
    Picture(), memcpy(scene, g_col, sizeof scene), refs = Refs();
    if (!StlMake(&g_dev)) { CK(0, "the layer's targets"); return; }
    refs = Refs(), g_drkLpPart = SeenBoth, g_layAll = 1;
    for (i = 0; i < 2; ++i) {
        Picture(), dark = LayOff(Col(g_layCol), Col(g_dark));
        CK(Same(Col(scene), Col(g_col)) && !g_onLayer, "the scene is lit as without the layer");
        CK(g_stl.n > 3 && g_stl.lit == g_stl.n && dark > 300, "%d parts lie in the layer, %d lit; %d pixels have light of the lantern", g_stl.n, g_stl.lit, dark);
        CK(LayOff(Col(g_layCol), Col(g_col)) == 0, "%d pixels of the layer are not as the scene", LayOff(Col(g_layCol), Col(g_col)));
        CK(StencilEmpty(), "the game's stencil is empty"), Check("the layer");
    }
    // refused in the middle: the scene keeps its light, the layer comes without, the third time for good
    for (i = 0; i < 3; ++i) g_failRt = 1, Picture(), CK(!g_onLayer && g_stlLitBad == i + 1 && !g_stl.lit && Same(Col(scene), Col(g_col)) && !g_lpaBad, "refused %d", i), g_failRt = 0, Check("the layer refused");
    memset(g_layCol, 0, sizeof g_layCol), Picture(), CK(!g_stl.lit && Same(Col(scene), Col(g_col)), "three times: not asked any more");
    g_layAll = 0, g_drkLpPart = LpaPartSeen, g_stlLitBad = 0, g_stlOn = 0, StlFree(), Picture();
    CK(Same(Col(scene), Col(g_col)) && g_ds2Obj.ref == 1 && g_rt2Obj.ref == 1, "and all is given back");
    S.ts[1][1] = op1;
}
static double DarkSum(void) { double s = 0; int i; for (i = 0; i < W * H; ++i) s += g_dark[i][0] + g_dark[i][1] + g_dark[i][2]; return s; }
static StwRun g_run[2];
static StwPart *g_half;
static int g_halfAt;
static const BYTE *SplitHalf(void)  // the biggest part's triangles in two groups: the first half stands, the second is on its way
{
    static Group grp[3];
    static StwPart pt[1];
    const LpaPart *q = NULL;
    const BYTE *part = NULL;
    int i, k, nv = 0, ni = 0;
    double most = 1;
    Obj *ib;
    WORD *o;
    g_fadeAll = 0, g_edge = Fade, Picture(), g_edge = NULL;  // (Fade keeps a copy of the list)
    for (i = 0; i < g_seenN; ++i) {  // the one that shows the most light
        g_seenHalf = g_seen[i].part, g_fadeAll = 4, g_edge = Fade, Picture(), g_edge = NULL;
        if (Sum() - DarkSum() > most) most = Sum() - DarkSum(), q = &g_seen[i];
    }
    if (!q) return NULL;
    part = q->part, nv = q->nv, ni = q->ni;
    ib = New(2, 6 * (UINT)ni, 0, 0), o = (WORD *)ib->mem;
    for (i = 0; i + 2 < ni; ++i) for (k = 0; k < 3; ++k) o[3 * (i & 1 ? (ni - 1) / 2 + i / 2 : i / 2) + k] = ((const WORD *)((Obj *)q->ib)->mem)[i + k];  // (every other one)
    memset(g_stwWorld.hash, 0, sizeof g_stwWorld.hash);
    g_stwWorld.pt = pt, g_half = &pt[0], memset(g_half, 0, sizeof *g_half);
    g_stwWorld.hash[(unsigned)(ULONG_PTR)part * 2654435761u >> 21] = 1, g_stwWorld.grp = grp;
    g_half->part = part, g_half->runs = 2, g_half->run = g_run, g_half->nv = nv, g_half->ni = ni;
    g_run[0].group = 1, g_run[0].at = 0, g_run[0].n = (ni - 1) / 2, g_run[1].group = 2, g_run[1].at = (ni - 1) / 2, g_run[1].n = (ni - 2) - (ni - 1) / 2;
    g_half->s[0].state = 1, g_half->s[0].nv = nv, g_half->s[0].ni = ni, g_half->s[0].ib = ib, g_half->s[0].run = g_run;
    g_stwShow.level[2] = 255, g_seenHalf = part;
    return part;
}
static void SplitDrop(void) { if (!g_half || !g_half->s[0].ib) return;  /* v3.95.1 BD04: no part was lit, nothing was split (said by the check before) */ ORel((Obj *)g_half->s[0].ib), memset(g_stwWorld.hash, 0, sizeof g_stwWorld.hash), memset(g_half, 0, sizeof *g_half), g_stwWorld.grp = NULL, g_stwWorld.pt = NULL, ShowForget(&g_stwShow); }
// v3.91.3 JOIN: S1 (shadows_fade.inc) sits at the head of 0x424E80, which the pass calls with the flame as the light. S1 must neither take that for a
// new lamp (its change would never end) nor keep the volume back (the figure would throw no shadow in the lantern's light)
static int g_joinOnly;
static void JoinS1(void)
{
    static float before[W * H][3];
    DWORD lamp;
    int i, n = 0, k = 0;
    ShfInstall();
    if (!g_shfOn) { CK(0, "S1 can be put in beside the pass"); return; }
    g_shfN = 0, memset(&g_shfSt, 0, sizeof g_shfSt);
    for (i = 0; i < 12; ++i) Picture(), k += !Same(Col(g_off), Col(g_col)), n += g_shfN + (i ? g_shfSt.snaps : 0), g_shfN = 0, g_shfSt.snaps = 0, ShfFrameEnd();
    CK(!k && g_t.byFig > 100, "both on, nothing changes: the lantern's picture with its figure shadows is the same (%d of 12 differ)", k);
    CK(!n && !g_shfSt.starts, "both on, nothing changes: S1 sees no change of light (%d volumes kept or turns at once, %u starts)", n, g_shfSt.starts);
    n = 0;
    // High: here the lamps count for the figures' own shadows, the flame for the pass
    Rows(DS_HIGH, LAN_LONG), Setup(DS_HIGH); for (i = 0; i < 4; ++i) Picture(), g_shfN = 0, ShfFrameEnd();
    for (i = 0; i < 6; ++i) Sleep(110), Picture(), g_shfN = 0, ShfFrameEnd();  // (a picture counts as 0.1 s at most)
    memset(&g_shfSt, 0, sizeof g_shfSt), Picture(), Truth();
    CK(!g_shfN && !g_shfSt.starts && g_drkCarryOut && g_t.byFig > 50, "High with a lamp, at rest: the pass is on, S1 has nothing to do (%d, %u, %d)", g_shfN, g_shfSt.starts, g_t.byFig);
    ShfFrameEnd(), memcpy(before, g_col, sizeof before), lamp = D(0xF2A850);
    LampAt(1, g_her[0] - 10, -300, g_her[2] - 130, 3000);  // now a real lamp, nearer than the other (v3.95.1 BD04: to both figures: between them)
    for (i = 0; i < 4; ++i) {
        Picture(), n += g_shfN, k += !Same(Col(before), Col(g_col)), g_shfN = 0, ShfFrameEnd(), Sleep(20);
        CK(StatesBack(), "in the middle of a change: every state is back");
    }
    CK(n >= 4 && lamp && D(0xF2A850) && lamp != D(0xF2A850) && g_shfSt.starts > 0 && g_shfSt.starts <= (unsigned)g_figs, "a real lamp: S1 keeps the volumes for its two (%d kept, %u starts, lamp %08lX, was %08lX)", n, g_shfSt.starts, D(0xF2A850), lamp);
    CK(!k, "in the middle of S1's change the figures still stand in the lantern's light (%d of 4 differ)", k);
    CK(!g_shfIn && !g_shfOff, "S1's own flag is down again, S1 lives");
    g_armFault = 1, g_edge = Arm, Picture(), g_edge = NULL, g_faultDraw = 0;
    CK(!g_shfIn && !g_shfOff, "a fault in the pass's first volume: the flag is down, S1 lives");
    memset((void *)(ULONG_PTR)(0x12E5A80 + 0xC0), 0, 0xC0), Poke(kShfSite.va, kShfSite.stock, 6), g_shfOn = g_shfN = 0;
    Rows(DS_PITCH, LAN_LONG), Setup(DS_PITCH), g_lan.on = 1, g_lan.reach = kLanReach[LAN_LONG], g_lan.have = 0;
    g_lpa.skip = 0, g_lpaBad = 0; for (i = 0; i < 80; ++i) Picture();
}
// v3.93.1 PASS: what a refusal says in the log, and what it counts for
#ifdef L6_OLD  // (this file over a tree from before it, to see what it finds there)
#define OWN_BUFS 0
static LONG g_lpaMenuQ;
static int LpaNo(HRESULT hr, const char *c, const char *f, ...) { (void)hr, (void)c, (void)f; return 0; }
#else
#define OWN_BUFS ((g_lpaRes.vb != NULL) + (g_lpaRes.ib != NULL))
#endif
static char g_said[40000];
static int g_armRs, g_armSave;
static HRESULT __stdcall DGetRsNo(void *d, DWORD s, DWORD *v) { if (s == 53 && g_armRs && !--g_armRs) return (HRESULT)0x8876086C; return DGetRs(d, s, v); }
static HRESULT __stdcall DGetVscNo(void *d, DWORD r, void *v, DWORD n) { if (n == DOF_HF_VSC && g_armSave && g_armSave--) return (HRESULT)0x8876086C; return DGetVsc(d, r, v, n); }
static const char *Said(void)  // the log since the last call
{
    size_t n;
    fflush(g_log), rewind(g_log), n = fread(g_said, 1, sizeof g_said - 1, g_log), g_said[n] = 0;
    fclose(g_log), g_log = fopen("out\\lph\\pass.log", "w+");
    return g_said;
}
static void Fresh(void) { g_lpa.skip = 0, g_lpaBad = 0, g_lpaQ = 0, g_lpaMenuQ = 0, Picture(), Picture(), Said(); }
static void Refused(const char *call, const char *hr, const char *more)
{
    const char *t = Said();
    CK(strstr(t, call) && strstr(t, hr) && strstr(t, more), "the log names the refused call: %s %s %s; it says: %s", call, hr, more, t);
}
static void Refusals(void)
{
    static MlLens was;
    int i;
    g_log = fopen("out\\lph\\pass.log", "w+");
    if (!g_log) { CK(0, "a log"); return; }
    Fresh(), g_armFail = 13, g_edge = Arm, Picture(), g_edge = NULL, g_failDraw = 0, Refused("DrawIndexedPrimitive: 80004005", "the room's volume", "corners"), CK(g_lpaBad == 1, "in play it counts");
    Fresh(), g_armFail = 15, g_edge = Arm, Picture(), g_edge = NULL, g_failDraw = 0, Refused("DrawIndexedPrimitive:", "80004005", "a part's strip");
    Fresh(), g_armClear = 1, g_edge = Arm, Picture(), g_edge = NULL, g_failClear = 0, Refused("Clear", "80004005", "160 x 90");
    g_vt[51] = DGetRsNo, Fresh(), g_armRs = 1, Picture(), Refused("GetRenderState", "8876086C", "state 53"), g_vt[51] = DGetRs, g_armRs = 0;
    g_vt[80] = DGetVscNo, Fresh(), g_armSave = 2, Picture(), Refused("GetVertexShaderConstant", "8876086C", "DofHfDevSave"), g_vt[80] = DGetVsc, g_armSave = 0;
    // while the floating menu draws its living picture: said, not counted, and the pass comes back
    Fresh(), was = g_mfL;
    for (i = 0; i < 5; ++i) {
        g_lpa.skip = 0, Picture(), Picture();
        g_mfL.state = ML_IN, g_mfL.bPhase.open = 1, g_mfL.bPhase.old = ML_PAUSE, CK(MfLive(), "the living picture");
        g_armFail = 14, g_edge = Arm, Picture(), g_edge = NULL, g_failDraw = 0;
        CK(g_lpa.skip == 30, "refused in the menu: the old way for a second (%d)", g_lpa.skip), g_mfL = was;
    }
    CK(!g_lpaBad && !g_lpaOff, "five refusals while the menu is open do not end the pass (%d, %d)", g_lpaBad, g_lpaOff), Refused("DrawIndexedPrimitive", "80004005", "not counted");
    // the volume that gives up without a call
    LpaNo(0, "LpVolume (no call of the device)", "%d flat pieces", 7), Said(), LpaFail("a test"), Refused("LpVolume (no call of the device)", "00000000", "7 flat pieces");
    fclose(g_log), g_log = NULL, g_lpa.skip = 0, g_lpaBad = 0, g_lpaQ = 0, Picture(), Picture(), CK(Same(Col(g_off), Col(g_col)), "after the refusals: the picture of before");
}
static void Named(void);
static HRESULT __stdcall DMakeBufNo(void *d, UINT n, DWORD a, DWORD b, DWORD c, void **o) { (void)d, (void)n, (void)a, (void)b, (void)c, (void)o; return (HRESULT)0x8876086C; }
static void OwnBufs(void)  // the volume lies in two buffers of our own; without them all is as before
{
#ifndef L6_OLD
    LpOut o;
    static float v[9] = { 0, 0, 0, 1, 0, 0, 0, 1, 0 };
    static unsigned short ix[3] = { 0, 1, 2 };
    int k, n;
    CK(OWN_BUFS == 2, "both are there");
    n = g_ownMade, g_locks = g_vols = g_ups = 0; for (k = 0; k < 10; ++k) Picture();
    CK(g_ownMade == n && g_locks == 20 && g_vols == 20 && !g_ups, "ten pictures: none made, one upload each, two draws (%d, %d, %d)", g_ownMade - n, g_locks, g_vols);
    g_log = fopen("out\\lph\\pass.log", "w+");
    for (k = 0; k < 4 && g_log; ++k) {  // the vertices, the indices cannot be made; the same cannot be locked
        LpaDevDrop(DEV), g_lpaQ = 0, Said(), g_lpaBad = 0;
        if (!k) g_failBuf = 1; else if (k == 1) g_vt[24] = NULL, g_vt[24] = DMakeBufNo; else g_failLock = k - 1;
        g_vols = g_ups = 0, Picture(), Picture(), Picture();
        g_vt[24] = DMakeBuf, g_failBuf = g_failLock = 0;
        CK(g_drkCarryOut && !g_vols && g_ups >= 4 && !g_lpaBad && !g_lpa.skip && !OWN_BUFS && g_lpaRes.noBuf, "way %d refused: drawn from memory, nothing counted, nothing held (%d, %d, %d)", k, g_vols, g_ups, g_lpaBad);
        CK(Same(Col(g_off), Col(g_col)), "way %d refused: the same picture", k);
        { const char *t = Said(), *a = strstr(t, "drawn from memory instead"); CK(a && !strstr(a + 1, "drawn from memory instead") && strstr(t, "8876086C"), "way %d refused: one line: %s", k, t); }
    }
    if (g_log) fclose(g_log), g_log = NULL;
    LpaReset(0), Picture(), Picture(), Wait(), CK(OWN_BUFS == 2 && !g_lpaRes.noBuf && Same(Col(g_off), Col(g_col)), "after a reset it is tried again");
    // a second piece of the same picture: from memory (one DISCARD a picture)
    memset(&o, 0, sizeof o), o.v = (void *)v, o.ix = ix, o.nv = o.ni = 3, g_locks = g_ups = g_vols = 0, g_lpaKeep.pieces = 1;
    { const State was = S; g_lpaBufTest = 1, LpaFlush(DEV, &o), g_lpaBufTest = 0, S = was, Named(); }
    CK(!g_locks && !g_vols && g_ups == 2, "a second piece goes from memory (%d, %d, %d)", g_locks, g_vols, g_ups), g_lpaNo.call = NULL;
    // another device: the old one's are given back, too
    {
        Obj *const map = g_lpaRes.map, *const left = g_lpaRes.left;  // (not given back there: they went with their device)
        k = Refs(), n = OWN_BUFS, LpaDevDrop((void *)&k), CK(n == 2 && !OWN_BUFS && Refs() == k - n, "another device: none of them stays alive (%d, %d)", Refs(), k);
        if (map) ORel(map);
        if (left) ORel(left);  // v3.102.0 NITE
    }
    Picture(), Picture(), Wait(), g_lpaQ = 0;
#endif
}
static void Restored(void)  // a draw from memory empties stream 0 and the indices, ori_d3d8.dll keeps the names: what our two restores leave behind it
{
    const State was = S;
    int chain, way;
    Obj *vb = New(2, 2400, 0, 0), *ib = New(2, 600, 0, 0);
    for (chain = 1; chain < 3; ++chain) for (way = 0; way < 2; ++way) {
        FxSaved sv;
        DofHfDev hf;
        g_chain = chain, DSetStream(NULL, 0, vb, 24), DSetIx(NULL, ib, 3);
        CK(FxSave(DEV, &sv, 0) && (!way || DofHfDevSave(DEV, &hf)), "asked");
        S.vb[0] = NULL, S.stride[0] = 0, S.ib = NULL;  // (as DUp)
        FxRestore(DEV, &sv); if (way) S.ib = NULL, DofHfDevRestore(DEV, &hf);
        DSetStream(NULL, 0, vb, 24), DSetIx(NULL, ib, 3);  // the game names the same ones again: left out
        CK(S.vb[0] == vb && S.stride[0] == 24 && S.ib == ib && S.base == 3, "chain %d, way %d: the game's next draw has its buffers (%p %p)", chain, way, (void *)S.vb[0], (void *)S.ib);
        CK(vb->ref == 1 && ib->ref == 1, "and no reference is left (%d %d)", vb->ref, ib->ref);
    }
    g_chain = 1, S = was, Named(), vb->ref = ib->ref = 0;
}
static void Named(void) { memcpy(g_named.vb, S.vb, sizeof S.vb), memcpy(g_named.stride, S.stride, sizeof S.stride), g_named.ib = S.ib, g_named.base = S.base; }
static void Chains(void)  // the same picture on every chain, and nothing foreign left on the device
{
    static const char *const kName[] = { "a device that knows everything", "dgVoodoo2", "Windows' own d3d9" };
    int k;
    for (k = 0; k < 3; ++k) {
        g_chain = k, Named(), g_lpa.skip = 0, g_lpaBad = 0;
        Picture(), Picture(), CK(g_drkCarryOut && !g_lpaBad && Same(Col(g_off), Col(g_col)), "%s: the pass's picture (%d, %d)", kName[k], g_drkCarryOut, g_lpaBad), Check(kName[k]), CK(!S.rs[47], "%s: no depth bias (%lX)", kName[k], S.rs[47]);
    }
    g_chain = 1, Named(), Picture();
    CK(!g_asked47, "the state that Direct3D 9 does not have is never asked for (%d)", g_asked47);
}
// v3.95.1 BD04: the checks in parts that run side by side, each in a process of its own (lantern_pass_host_test.c Parts). Every part begins with the start
// room's two pictures (g_old: the old way, g_off: the pass) and ends in it again. 0: all of them in one process, one after the other
// v3.102.0 NITE: the lift of dark pictures ([ScreenEffects] LanternLift). Every picture of the test one flat grey: dark ones, and two above the knee
static float g_flat[W * H][3];
static void Lift(void)
{
    static const BYTE kGrey[8] = { 0, 10, 24, 40, 64, 100, 140, 220 };
    static const char *const kG[] = { "0.5", "1.5", "3" };
    static const LONG kF[] = { FXF_GHOST, FXF_SKETCH, FXF_RUST };
    static BYTE keep[8][4 * 256];
    int i, k, j, at, why, turn, bad = 0, n[8] = { 0 };
    const LONG f0 = g_fx[FX_FILTER];
    float most = 0;
    SetKey("LanternLift", ""), LanReadIni(0), CK(g_lpaLift == LP_LIFT_DEF, "as made"), Wait(), CK(LpaLiftNow() == LP_LIFT_DEF && g_lpaRes.psLift && g_lpaRes.left, "the lift is on");
    {   // the nightmare at the start: the game's own RoomGetVariant (0x4F6EB0) says which files stand there; twice, until the intro (story flag 0x5E0) is through
        BYTE f[0x140]; const DWORD st = D(0xFD5A90), rm = D(0xFD5A94);
        memcpy(f, (void *)0x13D80A0, sizeof f), memset((void *)0x13D80A0, 0, sizeof f), D(0xFD5A90) = 1, D(0xFD5A94) = 1;
        CK(LpaLiftNow() == 2 * LP_LIFT_DEF, "the living room at the start: twice"), D(0xFD5A94) = 2, CK(LpaLiftNow() == 2 * LP_LIFT_DEF, "the bedroom at the start: twice");
        D(0xFD5A94) = 3, CK(LpaLiftNow() == LP_LIFT_DEF, "the bathroom: as everywhere"), D(0xFD5A94) = 1;
        ((BYTE *)0x13D80A0)[0x5E0 / 8] |= 1 << (0x5E0 & 7), CK(LpaLiftNow() == LP_LIFT_DEF, "after the intro: as everywhere"), D(0xFD5A94) = 2, CK(LpaLiftNow() == LP_LIFT_DEF, "the bedroom too");
        memcpy((void *)0x13D80A0, f, sizeof f), D(0xFD5A90) = st, D(0xFD5A94) = rm;
    }
    SetKey("LanternLift", "0"), LanReadIni(0), Picture();
    for (i = 0; i < W * H; ++i) for (k = 0; k < 3; ++k) most = fabsf(g_col[i][k] - g_off[i][k]) > most ? fabsf(g_col[i][k] - g_off[i][k]) : most;
    CK(most < .5f / 255, "bright pictures: the same light with the lift and without (%f)", most);
    {   // the forms GOG's translator is known to take (v0 beside them: the light's first shader has it too)
        PsTok c[sizeof kLpaPsLift / sizeof kLpaPsLift[0]];
        const char *w = "";
        for (i = 0; i < (int)(sizeof c / sizeof c[0]); ++i) c[i] = kLpaPsLift[i] == 0x90E40000u ? S_R(1) : kLpaPsLift[i];
        k = PsLint(c, (int)(sizeof c / sizeof c[0]), &j, &w), CK(!k, "the shader's instruction %d: %s", j, w);
    }
    for (i = 0; i < 8; ++i) memcpy(keep[i], g_tx[i]->mem, sizeof keep[i]);
    for (turn = 0; turn < 8; ++turn) {  // every picture has every grey once
    SetKey("LanternLift", "0"), LanReadIni(0);
    for (i = 0; i < 8; ++i) for (k = 0; k < 256; ++k) ((DWORD *)g_tx[i]->mem)[k] = 0xFF000000u | kGrey[(i + turn) & 7] * 0x010101u;
    Picture(), memcpy(g_flat, g_col, sizeof g_flat), Check("dark pictures, no lift");
    for (j = 0; j < 3; ++j) {
        const float g = (float)atof(kG[j]);
        SetKey("LanternLift", kG[j]), LanReadIni(0), Picture(), Check("dark pictures, lifted");
        for (i = 0; i < W * H; ++i) {
            const float t = g_al[i][0], a = g_flat[i][0] - g_dark[i][0], b = g_col[i][0] - g_dark[i][0];
            if (g_soft[i]) continue;
            for (k = 0; k < 8 && fabsf(t * 255 - kGrey[k]) > .1f; ++k) {}
            if (k < 8 && a > .002f) n[k] += !j;
            if (fabsf(b - (t > 0 ? a * LpLift(t, g) / t : 0)) > .5f / 255 || (k == 0 && b != 0) || (k > 5 && fabsf(a - b) > .5f / 255) || b < a - 1e-6f || g_col[i][0] > 1) ++bad;
        }
    }
    }
    CK(!bad, "each pixel's light is lifted by the rule: black stays black, above the knee nothing changes (%d wrong)", bad);
    for (i = 1, at = 0; i < 6; ++i) at += n[i] > 20;
    CK(at == 5 && n[6] > 20 && n[7] > 20, "every grey in the light in the light (%d %d %d %d %d %d %d)", n[1], n[2], n[3], n[4], n[5], n[6], n[7]);
    printf("   the lift: pixels in the light by grey 10: %d, 24: %d, 40: %d, 64: %d, 100: %d, 140: %d, 220: %d; %d wrong\n", n[1], n[2], n[3], n[4], n[5], n[6], n[7], bad);
    for (i = 0; i < 3; ++i) InterlockedExchange(&g_fx[FX_FILTER], kF[i]), Picture(), CK(!g_drkCarryOut || Same(Col(g_flat), Col(g_col)), "filter %ld: the picture it had", kF[i]), CK(LpaLiftNow() == 0, "no lift under it"),
        CK((kF[i] == FXF_GHOST) == !g_drkCarryOut, "filter %ld: only Spirit Vision has the simpler light", kF[i]);
    InterlockedExchange(&g_fx[FX_FILTER], f0);
    LpaLiftDrop(DEV), g_failMake = 1, Picture(), g_failMake = 0, why = g_lpaRes.noLift, Picture();
    CK(why && g_drkCarryOut && !g_lpaBad && !g_lpaRes.left && !g_lpaRes.psLift && Same(Col(g_flat), Col(g_col)), "refused: the light as it was, nothing counted (%d)", why), Check("no lift shader");
    for (i = 0; i < 8; ++i) memcpy(g_tx[i]->mem, keep[i], sizeof keep[i]);
    LpaLiftDrop(DEV), SetKey("LanternLift", ""), LanReadIni(0), Picture(), Picture(), CK(Same(Col(g_off), Col(g_col)), "as made again: the picture of the start");
}
// ---------------------------------------------------------------- v3.102.0 FLICK: the pictures round a menu, one by one
// The game's order (gameloop.c 4EF980, menu_submode.c 4F9110, sys_render.c 55ABF0 / 55AE20): the picture in which a menu is asked for is one of play, and its photo is
// taken at its end, behind the pass; then phase 2: the photo, no world; the first picture behind it is one of play again. The floating menu: one photo, then the living
// picture (phase 2, but phase 0 while the nine steps draw), up to and with the picture in which it closes.
// p play, a play with the photo taken at its end, f a photo (nobody asks the darkness), x a photo under a text or the floating menu (the scene pass asks it),
// l the living picture, b play in which an event begins a cutscene, s a cutscene, e the picture in which it ends (phase 0 before its rooms are drawn)
static float g_offDark[W * H][3];
static int g_mnRef;  // the pictures' references stand
static int ToScene(void) { D(0xFD5C20) = 1; return 0; }
static void Clock(double s) { g_fxQb.QuadPart -= (LONGLONG)(s * (double)g_fxQf.QuadPart); }
static void One(char k)
{
    static MlLens out;
    D(0x107BF54) = k == 'f' ? 2 : k == 'x' || k == 'l' ? 1 : 0, D(0x107BF5C) = 0x50A5A0, D(0x12E3E2C) = k == 'a' ? 1 : k == 'f' || k == 'x' ? 2 : 0;
    D(0xFD5C20) = strchr("fxl", k) ? 2 : k == 's' ? 1 : 0;
    if (k == 'f') Begin();
    else if (k == 'x') Begin(), DrkPitch();
    else if (k == 'l') {
        g_mfL.state = ML_IN, CK(MlAIn(&g_mfL, ML_PHASE, *ML_PHOTO) && !D(0xFD5C20), "the living picture's window"), World(1), MlAOut(&g_mfL, 1);
        CK(D(0xFD5C20) == 2, "the pause's phase is back"), g_mfL = out;
    } else {
        if (k == 'b') g_edge = ToScene;
        World(k != 's' && k != 'e'), g_edge = NULL;
    }
}
static void Menu(const char *name, const char *way, int fps)
{
    int i, comps, lit;
    for (i = 0; way[i]; ++i) {
        const char k = way[i];
        const LanSt was = g_lan;
        const float at[3] = { g_drkCarry.p[0], g_drkCarry.p[1], g_drkCarry.p[2] };
        const int who = g_lanIn.whoN, back = i && strchr("fx", way[i - 1]) && strchr("pal", k);  // the first picture behind a photo
        comps = g_comps, lit = g_lpaSt.pictures, g_lpaSt.draws = 0;
        Clock(1.0 / fps), One(k);
        if (strchr("pabl", k)) {
            CK(g_drkCarryOut && g_lpa.due == -1 && !g_lpa.miss, "%s, %d a second, picture %d of %s: the pass lights it", name, fps, i, way);
            CK(g_comps == comps + 1 && (g_lpaSt.pictures == lit + 1 || (lit == 299 && !g_lpaSt.pictures)), "%s, %d a second, picture %d of %s: the light is drawn once (%d, %d)", name, fps, i, way, g_comps - comps, g_lpaSt.pictures - lit);
            if (g_mnRef) CK(Same(Col(g_offDark), Col(g_dark)) && Same(Col(g_off), Col(g_col)), "%s, %d a second, picture %d of %s: the same picture as in play (light %.0f, in play %.0f)", name, fps, i, way, Sum() - DarkSum(), g_mnRef * 1.0);
            if (back) CK(g_lan.clock == was.clock && !memcmp(at, g_drkCarry.p, 12) && g_lanIn.whoN == who, "%s, %d a second, picture %d of %s: the flame is where it was before the photo (%f, %d of %d others)", name, fps, i, way,
                         g_lan.clock - was.clock, g_lanIn.whoN, who);
            else if (i && strchr("pal", way[i - 1])) CK(g_lan.clock > was.clock, "%s, %d a second, picture %d of %s: and it goes on", name, fps, i, way);
        } else if (strchr("se", k)) CK(!g_drkCarryOut && g_lpaSt.pictures == lit && g_lpa.due == -1, "%s, %d a second, picture %d of %s: a cutscene's steps: the old way", name, fps, i, way);
        else CK((k == 'f' || !g_drkCarryOut) && !LpaOwed() && g_lpaSt.pictures == lit && g_lpa.due == -1 && g_comps == comps, "%s, %d a second, picture %d of %s: a photo: nothing is drawn", name, fps, i, way);
        Ends();
    }
}
static void NewRoom(void) { D(0xFD5A94) = 2, Picture(), D(0xFD5A94) = 1, Picture(); }
static int Ready(void) { return g_lpa.job && g_lpa.wait < 0 && g_lpa.job->state == 1; }
static void Menus(void)
{
    static const struct { const char *name, *way; } kWay[] = {
        { "pause, and back", "ppaffffffffppp" }, { "pause, and back at once", "ppafppp" }, { "pause twice", "ppafffpafffpp" }, { "inventory, map, Options over the pause", "ppaffffffffffffffffffpp" },
        { "examine text, box", "ppaxxxxxxxxppp" }, { "floating menu", "ppaxllllllllppp" }, { "floating menu, closed on its photo", "ppaxppp" }, { "floating menu, a text over it", "ppaxlllxxxxxppp" },
        { "floating menu, a text over it, and back to it", "ppaxlllxxxxxlllppp" }, { "cutscene", "ppbsssssseppp" }, { "cutscene behind a pause", "ppaffffpbssseppp" }, { "a text in a cutscene", "ppbssxxxxssseppp" } };
    static const int kFps[] = { 30, 60, 144, 240 };
    int i, k, n;
    for (i = 0; i < 80; ++i) Clock(.05), Picture();
    memcpy(g_offDark, g_dark, sizeof g_dark), CK(Same(Col(g_off), Col(g_col)) && g_drkCarryOut, "the picture of play"), g_mnRef = (int)(Sum() - DarkSum());
    for (k = 0; k < 4; ++k) for (i = 0; i < (int)(sizeof kWay / sizeof kWay[0]); ++i) {
        Menu(kWay[i].name, kWay[i].way, kFps[k]);
        for (n = 0; n < 6; ++n) Clock(.1), Picture();  // (what a cutscene moved is back)
    }
    // the flame flickers: the first picture behind a photo has the flame of the last one of play
    g_mnRef = 0, g_lanFlick = 100; for (i = 0; i < 6; ++i) Clock(.05), Picture();
    for (k = 0; k < 4; ++k) for (i = 0; i < 9; ++i) Menu(kWay[i].name, kWay[i].way, kFps[k]);
    g_lanFlick = 0; for (i = 0; i < 80; ++i) Clock(.05), Picture();
    CK(Same(Col(g_off), Col(g_col)), "without flicker: the picture of play again");
    // a room that becomes ready in the very picture in which a menu is asked for, under its photo, and in the living picture
    for (k = 0; k < 8; ++k) {
        static const char *const kIn[] = { "affffppp", "axllllppp" };
        const char *const way = kIn[k & 1];
        int old = 0, on = 0, first = 0;
        NewRoom();
        if (k < 4) for (i = 0; i < 400 && !Ready(); ++i) Sleep(2), Picture();     // ready after this picture: the next one, the menu's, is its first
        else for (i = 0; i < 400 && g_lpa.wait >= 0; ++i) Picture();               // on its way: the menu's picture is the old way (or not: the thread is quick)
        for (i = 0; way[i]; ++i) {
            const int lit = g_lpaSt.pictures;
            Clock(1.0 / 60), One(way[i]);
            if (k >= 4 && way[i] == 'a') first = g_drkCarryOut;
            if (k >= 4 && way[i] != 'a') for (n = 0; n < 400 && strchr("fx", way[i]) && !Ready(); ++n) Sleep(2);
            if (strchr("pal", way[i])) {
                if (g_drkCarryOut) ++on, CK((g_lpaSt.pictures == lit + 1 || lit == 299) && Same(Col(g_off), Col(g_col)), "a room gets ready, %d: picture %d of %s has the light once, by the pass", k, i, way);
                else ++old, CK(g_lpaSt.pictures == lit && Same(Col(g_dark), Col(g_col)) && !on, "a room gets ready, %d: picture %d of %s has it once, the old way, and never after the pass", k, i, way);
            }
            Ends();
        }
        CK(k < 4 ? !old : old <= 1 && old == !first, "a room gets ready, %d: %d picture(s) the old way, %d by the pass", k, old, on);
    }
    // Darkness on its way from one step to the next when the game is paused
    InterlockedExchange(&g_drkLevel, DS_HIGH); for (i = 0; i < 12; ++i) Clock(.1), Picture();
    InterlockedExchange(&g_drkLevel, DS_PITCH), Picture(), Clock(.1), Picture();
    {
        const float t = g_drkT;
        CK(t > 0 && t < 1, "on its way (%f)", t);
        for (i = 0; i < 6; ++i) Clock(1), One(i ? 'f' : 'a'), Ends();
        CK(g_drkT >= 1, "(a second is enough for it: %f)", g_drkT);  // (the picture of the photo itself was a second long)
        InterlockedExchange(&g_drkLevel, DS_HIGH), Picture(), Clock(.1), One('a'), Ends();
    }
    {
        const float t = g_drkT;
        CK(t > 0 && t < 1, "on its way (%f)", t);
        for (i = 0; i < 6; ++i) Clock(1), One('f'), Ends();
        Clock(.1), One('p'), CK(g_drkT == t && g_drkCarryOut, "the first picture behind the pause is as dark as the last one before it (%f, %f)", g_drkT, t), Ends();
        Clock(.1), Picture(), CK(g_drkT > t, "then it goes on");
    }
    InterlockedExchange(&g_drkLevel, DS_PITCH); for (i = 0; i < 80; ++i) Clock(.05), Picture();
    CK(Same(Col(g_off), Col(g_col)), "Pitch Black again");
    // should the call ever fail to come: one picture, then the old way until it has come again
    World(0), CK(g_drkCarryOut && g_lpa.due != -1, "left to the pass, and the call does not come"), Ends();
    World(0), CK(!g_drkCarryOut && g_lpa.miss, "the next one: the old way"), Ends();
    World(1), CK(!g_drkCarryOut && Same(Col(g_dark), Col(g_col)), "it comes again: still the old way"), Ends();
    Picture(), CK(g_drkCarryOut && !g_lpa.miss && g_lpa.due == -1 && Same(Col(g_off), Col(g_col)), "then the pass, and all is forgotten");
    One('a'), Ends(), One('f'), Ends(), One('p'), CK(g_drkCarryOut, "also behind a menu"), Ends();
}

enum { PART_ALL, PART_START, PART_FAIL, PART_ROOM, PART_MENU, PART_AT };  // the pass, its neighbours and the log; refused draws, faults, a lost device; the start room's other cases; v3.102.0 FLICK: menus; from here on kAt[part - PART_AT]
// (places the game lets her stand at, chosen for the flame before her: each picture has the room's shadow, a figure's and sides turned away in plenty)
static const struct { const char *room; float x, y, z, yaw, far_; } kAt[] = { { "bd04", 3, 0, 429, 4.91f, 40000 }, { "hs01", 639, -579, 305, 5.70f, 40000 }, { "ie04", 316, -706, 1719, 4.91f, 40000 }, { "fr02", -223, -69, 1747, 2.56f, 40000 }, { "bd04", 3, 0, 429, 4.91f, 9000 } };
#define ATS ((int)(sizeof kAt / sizeof kAt[0]))
#define PARTS (PART_AT + ATS)
static void Cases(int part)
{
    unsigned h0;
    int refs, i, d0, made;
    double old;
    LampAt(0, -2300, -300, 1700, 3000);
    // the key off: nothing of it is there
    Rows(DS_PITCH, LAN_LONG), Setup(DS_PITCH), g_lan.on = 1, g_lan.reach = kLanReach[LAN_LONG];
    if (g_joinOnly) {  // `lantern_pass_host_test join`: only S1 beside the pass (a quarter of a minute)
        SetKey("LanternPass", "1"), LanReadIni(0); for (i = 0; i < 80; ++i) Picture();
        Wait(), Truth(), memcpy(g_off, g_col, sizeof g_off), JoinS1(), Picture(), CK(Same(Col(g_off), Col(g_col)), "without S1 again: the same picture");
        return;
    }
    for (i = 0; i < 80; ++i) Picture();
    CK(g_drkF.act && g_drkCarry.on, "Pitch Black with the lantern is drawn (%d %d)", g_drkF.act, g_drkCarry.on);
    CK(!g_lpaIn && SiteOk(&kLpaSite) && !g_drkLpFrame && !g_drkLpPart && !g_stwFaded && !g_lpa.job && !g_ups, "off: the game's bytes at 4EF760, no room copied, no draw");
    g_hashOn = 1, g_hash = 1, Picture(), g_hashOn = 0, h0 = g_hash, memcpy(g_old, g_col, sizeof g_old), d0 = g_dips;
    Picture(), d0 = g_dips - d0, old = Sum();
    // on
    SetKey("LanternPass", "1"), LanReadIni(0);
    CK(g_lpaIn && LpaOurs() && !g_lpaOff, "on: the call at 4EF760 is ours");
    refs = Refs(), Wait();
    CK(g_lpa.job && g_lpa.job->ok && g_drkCarryOut, "the room is ready and the pass lights it (%d)", g_lpa.job ? g_lpa.job->ok : -1);
    g_comps = g_passes = g_ups = g_vols = g_dips = g_volTris = 0, memset(&g_lpaSt, 0, sizeof g_lpaSt), Picture();
    CK(g_comps == 1 && g_passes == 3 && g_vols == 2 && !g_ups, "the composite and the game's three steps run once, the volume is drawn both ways round, not from memory (%d %d %d %d)", g_comps, g_passes, g_vols, g_ups);
    printf("   Pitch Black, Long: %d draws with buffers (%d without the pass), %d volume draws, %d volume triangles, %d draws of the pass's own, CPU with this device %.1f ms; light %.0f (old way %.0f)\n", g_dips, d0, g_vols + g_ups, g_volTris, g_lpaSt.draws, g_lpaSt.ms, Sum(), old);
    Check("Pitch Black");
    if (part <= PART_START) {
    g_say = 1, Truth(), g_say = 0;
    { const int f = g_figs; g_figs = 0, g_figDraw = 0, Picture(), Truth(), g_figs = f, g_figDraw = 1, Picture(), Truth(); }
    CK(g_t.lit > 500 && g_t.dark > 500 && g_t.byRoom > 100 && g_t.byFig > 100, "a picture that says something");
    CK(g_t.wrongDark <= g_t.lit / 50 && g_t.wrongLit <= g_t.dark / 50 && g_t.amount <= g_t.lit / 50 && !g_t.other, "lit where a ray from the flame gets through, dark elsewhere, by the right amount");
    }
    memcpy(g_off, g_col, sizeof g_off);
    Picture();
    CK(Same(Col(g_off), Col(g_col)), "the next picture is the same");
    if (part <= PART_START) {
    SetKey("LanternPass", "0"), LanReadIni(0), Picture(), Picture(), g_hashOn = 1, g_hash = 1, Picture(), g_hashOn = 0;
    CK(Same(Col(g_old), Col(g_col)) && g_hash == h0, "the key off again: the calls and the picture of before (%08X, %08X)", g_hash, h0);
    SetKey("LanternPass", "1"), LanReadIni(0), Wait(), CK(Same(Col(g_off), Col(g_col)), "on again: the same picture");
    // v3.112.0 LSH: the same by the row Lantern Shadows, twice: Off gives back every site, thing and state, On makes them anew
    for (i = 0; i < 2; ++i) {
        const int hooks = g_drkLpFrame && g_drkLpPart && g_drkLpDrop && g_stwFaded;
        FxrSet(FXR_LPASS, 0, 1);
        CK(hooks && !g_lpaOn && !g_lpaIn && !g_lpaOff && SiteOk(&kLpaSite) && !g_drkLpFrame && !g_drkLpPart && !g_drkLpDrop && !g_stwFaded && !g_drkCarryOut, "the row Off: the game's bytes, nobody is asked any more");
        CK(!g_lpa.job && !g_lpaRes.map && !g_lpaRes.left && !g_lpaRes.vs && !g_lpaRes.vsVol && !g_lpaRes.ps && !g_lpaRes.psLift && !OWN_BUFS && Refs() == refs, "... and nothing of the pass is left (%d, %d)", Refs(), refs);
        g_mid = 1, Check("the row Off"), Picture(), CK(Same(Col(g_old), Col(g_col)), "... the picture without the pass");
        FxrSet(FXR_LPASS, 1, 1), CK(g_lpaOn && g_lpaIn && LpaOurs() && !FxrFogWhy(FXR_LPASS), "the row On: the call is ours again");
        Wait(), CK(g_drkCarryOut && !g_lpaBad && Same(Col(g_off), Col(g_col)), "... and the same picture as before"), Check("the row On");
    }
    // (after the comparison of the calls: the game has two sets of buffers for the volumes in turn, and these pictures shift the turn)
    JoinS1(), Picture(), CK(Same(Col(g_off), Col(g_col)), "without S1 again: the same picture");
    Lift();  // v3.102.0 NITE
    Chains(), Refusals(), OwnBufs(), Restored();  // v3.93.1 PASS
    CK(Same(Col(g_off), Col(g_col)) && Refs() == refs + (g_lpaRes.map != NULL) + (g_lpaRes.left != NULL) + OWN_BUFS, "after all that: the same picture, nothing kept from the game's things (%d, %d)", Refs(), refs);
    }
    if (part == PART_ALL || part == PART_FAIL) {
    // the rooms' own pass leaves the lantern out: before the pass the picture is that of Lantern Off
    { static float dark[W * H][3]; memcpy(dark, g_dark, sizeof dark), g_figDraw = 0, FxrSet(FXR_LANT, 0, 1), g_lan.on = 0; for (i = 0; i < 3; ++i) Picture(); CK(Same(Col(dark), Col(g_col)), "before the pass: the room without a lantern"); g_figDraw = 1; }
    CK(!g_lpaIn && SiteOk(&kLpaSite), "Lantern Off: the site is the game's again");
    FxrSet(FXR_LANT, LAN_LONG, 1), g_lan.on = 1, g_lan.reach = kLanReach[LAN_LONG], g_lan.have = 0, Wait();
    CK(Same(Col(g_off), Col(g_col)), "on again: the same picture");
    // things
    made = g_objN;
    for (i = 0; i < 40; ++i) Picture();
    CK(g_objN == made, "no buffer or picture is made in a running room (%d)", g_objN - made);
    // a refused draw, at each place in the pass
    for (i = 13; i < 28; i += 4) {  // (the 12 before are the game's own draws of the figures' volumes: it does not ask)
        g_lpa.skip = 0, g_lpaBad = 0, Picture(), Picture();
        if (!g_drkCarryOut) { CK(0, "back on (%d)", i); break; }
        g_armFail = i, g_edge = Arm, Picture(), g_edge = NULL, g_failDraw = 0;
        Check("a refused draw");
        CK(!g_drkCarryOut && g_lpa.skip == 30, "refused at %d: the old way for a second (%d, %d)", i, g_drkCarryOut, g_lpa.skip);
        Picture(), CK(Same(Col(g_old), Col(g_col)), "and that is the old picture");
    }
    for (i = 1; i < 3; ++i) {  // the stencil cannot be emptied: before the volumes, after the light
        g_lpa.skip = 0, g_lpaBad = 0, Picture(), Picture();
        g_armClear = i, g_edge = Arm, Picture(), g_edge = NULL;
        CK(!g_failClear && StatesBack(), "a refused clear (%d): every state is back", i), g_failClear = 0;
        CK(g_lpa.skip == 30, "a refused clear (%d) counts as a refusal (%d)", i, g_lpa.skip);
        Picture(), CK(Same(Col(g_old), Col(g_col)), "a refused clear: the old picture after it");
    }
    for (i = 1; i < 28; i += 5) {
        g_lpa.skip = 0, g_lpaBad = 0, Picture(), Picture();
        g_armFault = i, g_edge = Arm, Picture(), g_edge = NULL, g_faultDraw = 0;
        CK(StatesBack(), "a fault in draw %d: every state is back", i);
        Picture(), CK(Same(Col(g_old), Col(g_col)), "a fault: the old picture after it");
    }
    g_lpa.skip = 0, g_lpaBad = 0, Picture(), Picture(), g_armGet = 5, g_edge = Arm, Picture(), g_edge = NULL, g_failGet = 0, g_mid = 1, Check("a refused question");
    CK(Refs() == refs + (g_lpaRes.map != NULL) + (g_lpaRes.left != NULL) + OWN_BUFS, "nothing kept from the game's things (%d, %d)", Refs(), refs);
    // three times: for good
    g_lpaBad = 2, g_lpa.skip = 0, Picture(), Picture(), g_armFail = 14, g_edge = Arm, Picture(), g_edge = NULL, g_failDraw = 0;
    CK(g_lpaOff, "the third refusal: off for the session"), CK(FxrFogWhy(FXR_LPASS) && !strcmp(FxrFogWhy(FXR_LPASS), OLW_OFF_SESSION), "... and the row Lantern Shadows says so"), Picture(), CK(Same(Col(g_old), Col(g_col)), "the old picture");
    LanReadIni(0), CK(!g_lpaIn && SiteOk(&kLpaSite), "and the site is given back at the next change");
    g_lpaOff = g_lpaBad = 0, LanReadIni(0), Wait(), CK(Same(Col(g_off), Col(g_col)), "(on again for the test)");
    // a lost device and its reset
    PpBeforeReset(); CK(!g_lpaRes.map && !g_lpaRes.left && !g_lpaRes.psLift && !g_lpaRes.vs && !g_lpaRes.ps && !OWN_BUFS && Refs() <= refs, "before a reset nothing of ours is left (%d, %d)", Refs(), refs);
    g_lost = 1, Picture(), g_lost = 0, g_drkFails = 0; for (i = 0; i < 80; ++i) Picture();
    CK(g_drkCarryOut && !g_lpaOff && Same(Col(g_off), Col(g_col)), "after it: the pass again (%d)", g_drkCarryOut);
    PpBeforeReset(), g_failMake = 1; for (i = 0; i < 3; ++i) Picture(); g_failMake = 0;
    CK(!g_drkCarryOut, "a device that makes nothing: the old way"), g_mid = 1, Check("no shader");
    g_drkFault = g_drkFails = g_lpaBad = g_lpaOff = 0, g_lpa.skip = 0, DrkApply(), LanReadIni(0), Wait(); for (i = 0; i < 80; ++i) Picture();
    }
    if (part == PART_ALL || part == PART_MENU) Menus();  // v3.102.0 FLICK
    if (part == PART_ALL || part == PART_ROOM) {
    Layer();  // v3.109.0 WALLS
    // See Through Walls: what is on its way is not lit
    {
        const BYTE *p = NULL;
        double all, less;
        Picture(), all = Sum();
        g_fadeAll = 2, g_edge = Fade, Picture(), g_edge = NULL, less = Sum() - DarkSum();
        CK(all > DarkSum() + 50 && fabs(less) < .01, "parts that are on their way get no light (%f)", less), Check("faded");
        g_fadeAll = 1, g_edge = Fade, Picture(), g_edge = NULL;
        CK(fabs(Sum() - DarkSum()) < .01, "a room's part whose groups are not known: none either");
        p = SplitHalf();
        g_fadeAll = 3, g_edge = Fade, Picture(), g_edge = NULL;
        CK(p && Sum() > DarkSum() + 1 && Sum() < all - 1, "groups: those that stand are lit (%f of %f)", Sum() - DarkSum(), all - DarkSum()), Check("groups");
        SplitDrop();
    }
    // High, with lamps and Realtime Shadow On: the figures' game shadows go by the lamp, the pass by the lantern
    Rows(DS_HIGH, LAN_LONG), Setup(DS_HIGH); for (i = 0; i < 3; ++i) Picture();
    CK(g_drkCarryOut && g_lpa.figs == 0 && *(DWORD *)0xF2A850 == 0x12E5A80, "High: the game's own light for the composite (%lX)", *(DWORD *)0xF2A850), Check("High"), Truth();
    CK(g_t.wrongDark <= g_t.lit / 50 && g_t.wrongLit <= g_t.dark / 50, "High: the same rule");
    { LanMix m; Room(), g_drkF.frame = g_fxFrame, LanShade(0x3C000000, .4f, .85f, &m), CK(!m.on || m.A == .4f, "the mask is as strong as without the lantern (%f)", m.A); }
    Picture();
    // Realtime Shadow Off: the pass has its shadows, the game none
    ((BYTE *)(ULONG_PTR)0x1091AD0)[0x19] = 0, D(0x699C30) = 1, Picture(), Picture(), Truth();
    CK(g_t.byFig > 50 && g_t.wrongLit <= g_t.dark / 50 && !LanForced(), "Realtime Shadow Off: the figures still stand in the lantern's light, no composite asked for (%d)", LanForced());
    ((BYTE *)(ULONG_PTR)0x1091AD0)[0x19] = 1, D(0x699C30) = 0;
    // visions, cutscenes, another view
    InterlockedExchange(&g_drkLevel, DS_HIGH), D(0xFD5C20) = 1, Picture(); CK(!g_drkCarryOut, "a cutscene begins: the old way at once"), g_mid = 1, Check("cutscene");
    D(0xFD5C20) = 0, Picture(), Picture(), Picture(), CK(g_drkCarryOut, "and play again");
    g_fxFrame += 5, Picture(), CK(g_drkCarryOut, "pictures without the world lay between: the pass at once (v3.102.0 FLICK; it was the old way for one picture)"), Picture(), CK(g_drkCarryOut, "then on");
    D(0x1236D50) = 1, Picture(), CK(!g_drkCarryOut && !g_drkF.act, "the darkness lifted (as in Thermal, Night Vision, Night Mono): no pass"), g_mid = 1, Check("lifted"), D(0x1236D50) = 2, Picture(), Picture();
    // another room while the old one is made ready, many times
    for (i = 0; i < 12; ++i) D(0xFD5A94) = 1 + (i & 1), Picture(), Picture();
    D(0xFD5A94) = 1, Picture(), Picture(), Wait(), CK(g_drkCarryOut && g_lpa.job && g_lpa.job->ok, "rooms change while the thread works: the right one in the end");
    Rows(DS_PITCH, LAN_LONG), Setup(DS_PITCH), g_lan.on = 1, g_lan.reach = kLanReach[LAN_LONG], g_lan.have = 0; for (i = 0; i < 80; ++i) Picture();
    CK(Same(Col(g_off), Col(g_col)), "and the picture of the start");
    // off: as if it had never been
    SetKey("LanternPass", "0"), LanReadIni(0), Picture(), Picture();
    CK(Same(Col(g_old), Col(g_col)), "the key off at the end: the picture of the start");
    CK(!g_lpa.job && !g_lpaRes.map && Refs() == refs && SiteOk(&kLpaSite), "nothing is left (%d, %d)", Refs(), refs);
    SetKey("LanternPass", "1"), LanReadIni(0), Wait();
    }
    // other rooms, and a camera that does not see so far
    {
        BYTE *const was = g_room;
        for (i = 0; i < ATS; ++i) {
            BYTE *r;
            if (part != PART_ALL && part != PART_AT + i) continue;
            r = RoomFile(kAt[i].room);
            if (!r) { CK(0, "%s.bin", kAt[i].room); continue; }
            g_room = r, D(0xFD6C5C) = (DWORD)(ULONG_PTR)r, D(0xFD5A94) = 10 + i, g_far = kAt[i].far_, Stand(kAt[i].x, kAt[i].y, kAt[i].z, kAt[i].yaw), g_lan.have = 0;
            Picture(), Picture(), Wait(), printf("   %s, far plane %.0f\n", kAt[i].room, g_far), Truth(), Check(kAt[i].room);
            CK(g_drkCarryOut && g_t.lit > 100 && g_t.dark > 100 && g_t.wrongDark <= g_t.lit / 25 && g_t.wrongLit <= g_t.dark / 25 && g_t.amount <= g_t.lit / 25, "%s: lit where a ray gets through", kAt[i].room);
        }
        g_room = was, D(0xFD6C5C) = (DWORD)(ULONG_PTR)was, D(0xFD5A94) = 1, g_far = 40000, Stand(-2461, 20, 1631, 3.44f), g_lan.have = 0, Picture(), Picture(), Wait();
    }
    CK(Same(Col(g_off), Col(g_col)), "back in the first room"), Picture();
    SetKey("LanternPass", "0"), LanReadIni(0);
    CK(!g_lpa.job && !g_lpaRes.map && (part == PART_ALL || part >= PART_AT || Refs() == refs) && SiteOk(&kLpaSite), "nothing is left at the end of this part (%d, %d)", Refs(), refs);  // (another room: the game has made its own buffers for it)
    // foreign bytes
    *(BYTE *)0x4EF761 ^= 1, SetKey("LanternPass", "1"), LanReadIni(0), CK(!g_lpaIn && g_lpaOff && *(BYTE *)0x4EF761 == (0x0B ^ 1), "foreign bytes: nothing patched"), CK(FxrFogWhy(FXR_LPASS) && !strcmp(FxrFogWhy(FXR_LPASS), OLW_OFF_SESSION), "... and the row says so");
    *(BYTE *)0x4EF761 ^= 1;
}
