// v3.91.3 WALL: the faint layer of See Through Walls (src\walls_layer.inc), included by walls_host_test.c: its device, its scenes, the real two stubs and the
// real late call. The user: a wall that hides her "stays, very faint": a quarter of it, as one even layer, no dots, nothing of it in the depth buffer.
// walls_host_test.exe faint runs these alone; built with /DSTW_NOLAYER against v3.91.2's sources the gates (1) .. (3) must fail.
#ifdef WALL_REAL
#include WALL_REAL
#else
static HRESULT RealDip(DWORD type, UINT nv, UINT at, UINT prims) { (void)type, (void)nv, (void)at, (void)prims; return 0; }
static int RealBegin(const BYTE *part) { (void)part; return 0; }
#endif
static float (*g_gone)[3], *g_goneZ, (*g_exp)[3], (*g_was)[3], *g_wasZ, *g_expA;
static int g_dirty, g_nolate, g_lateDraws, g_lateBadN;  // g_dirty: the shadows left something in the stencil
static void FaintMem(void) { if (!g_gone) g_gone = malloc(PIX * 12), g_goneZ = malloc(PIX * 4), g_exp = malloc(PIX * 12), g_was = malloc(PIX * 12), g_wasZ = malloc(PIX * 4), g_expA = malloc(PIX * 4); }
static double Off(const float *a, const float *b) { double m = 0; int k; for (k = 0; k < 3; ++k) m = max(m, fabs(a[k] - b[k])); return 255 * m; }
static void FFrame(void)  // a whole picture: the room, her, then our late call at 0x4EFBCA
{
    static DWORD rs[256], tss[8][32];
    static float c[96][4];
    int i, bad1 = 0, left = 0, d;
    if (g_vpNow.w != (DWORD)W) g_vpNow.w = W, g_vpNow.h = H, g_vpNow.maxZ = 1;
    if (!g_stl.n) g_oldTex.ref = g_vbRef = g_partIb.ref = 1;  // (else the last picture's list still holds some)
    g_faint = 1, g_gamePs = g_ps = 0, g_lateBad = g_badTexel = 0;
    Pictures();
    if (g_nolate) { ++g_fxFrame, g_clock += 16667; return; }
    if (g_dirty) for (i = 0; i < W * H; ++i) g_st[i] = (BYTE)(0xC0 | i % 7);
    g_rs[34] = 0x777777, g_rs[60] = 0x12345678, g_vsc[3][1] = 5, g_curTex1 = NULL;
    memcpy(rs, g_rs, sizeof rs), memcpy(tss, g_tss, sizeof tss), memcpy(c, g_vsc, sizeof c), memcpy(g_was, g_col, W * H * 12), memcpy(g_wasZ, g_z, W * H * 4);
    d = g_dips + g_draws, i = g_stl.n;
    g_late = 1, StlLate(), g_late = 0, g_lateDraws = g_dips + g_draws - d;
    memcpy(g_mat, MF(0xED8510), 64);
    T(g_rtNow == &g_main && g_dsNow == &g_ds && g_main.ref == 1 && !memcmp(rs, g_rs, sizeof rs) && !memcmp(tss, g_tss, sizeof tss) && !memcmp(c, g_vsc, sizeof c), "after the late call: target, states, constants");
    T(g_curTex == &g_oldTex && !g_curTex1 && g_curVb == &g_vb && g_strideNow == 24 && g_curIb == &g_partIb && !g_base && g_vs == 77 && !g_ps && g_vpNow.w == (DWORD)W, "after the late call: buffers, shaders, viewport");
    T(g_oldTex.ref == 1 && g_vbRef == 1 && g_partIb.ref == 1 && !g_stl.n, "after the late call: every reference is given back (%d %d %d)", g_oldTex.ref, g_vbRef, g_partIb.ref);
    T(!memcmp(g_wasZ, g_z, W * H * 4), "the depth buffer is not touched");
    for (d = 0; d < W * H; ++d) left += g_st[d] != (g_dirty ? i ? d % 7 : 0xC0 | d % 7 : 0);
    T(!left, "%d marks are left in the stencil", left);
    g_lateBadN = g_lateBad;
    T(!g_lateBad && !g_badTexel, "drawn late as the game had it: %d states are not, %d texels beside", g_lateBad, g_badTexel);
    memset(g_st, 0, W * H), (void)bad1;
    ++g_fxFrame, g_clock += 16667;
}
static void FSettle(void) { int i; for (i = 0; i < 12; ++i) g_clock += 90000, FFrame(); }
static void FRestart(void) { const int m = g_stwMode; g_stwMode = 0, StwTick(), g_stwMode = m, StwTick(), FORGET(), FFrame(); }
static void FOwn(void) { const int on = g_stlOn; g_stlOn = 0, g_faint = 1, g_ps = g_gamePs, Own(), g_stlOn = on; }  // the game's whole picture -> g_ref, g_refZ
static int RawLevel(int i, int k, int *big)
{
    const StwPart *const q = StwPartOf(PartAt(i));
    float lo[3], hi[3];
    *big = 0;
    if (!g_stwF.act) return 0;
#ifdef STW_NOLAYER
    return q ? StwEff(ShowLevel(&g_stwShow, g_stwWorld.grp, g_stwWorld.of[q->first + 2 * k])) : StwEff(StwThingLevel(PartAt(i), lo, hi));
#else
    if (!q) return StwEff(StwThingLevel(PartAt(i), lo, hi, big));
    *big = ShowBig(&g_stwShow, g_stwWorld.grp, g_stwWorld.of[q->first + 2 * k]);
    return StwEff(ShowLevel(&g_stwShow, g_stwWorld.grp, g_stwWorld.of[q->first + 2 * k]));
#endif
}
static void States(int i) { g_rs[14] = g_partQ[i].li != 1, g_rs[27] = g_partQ[i].li == 1, g_rs[15] = g_partQ[i].q[0].alpha > 1, g_rs[25] = 7, g_rs[24] = 128, g_rs[20] = 6; }
static void Gone(void)  // the picture without all that goes -> g_gone, g_goneZ
{
    int i, k, b;
    Clear();
    for (i = 0; i < g_partCount; ++i) for (States(i), k = 0; k < g_partQ[i].n; ++k) if (!RawLevel(i, k, &b)) DrawQuad(&g_partQ[i].q[k]);
    g_rs[14] = 1, g_rs[27] = g_rs[15] = 0, Her();
    memcpy(g_gone, g_col, W * H * 12), memcpy(g_goneZ, g_z, W * H * 4);
}
static int Expect(void)  // the picture that must come, from the groups' levels alone -> g_exp; how many pixels lie under the layer
{
    int i, k, b, p, under = 0, pass;
    float (*const col)[3] = g_exp;
    Gone(), memcpy(g_exp, g_gone, W * H * 12);
    if (g_stwF.look) return 0;  // (completely)
    Clear();
    for (p = 0; p < W * H; ++p) g_expA[p] = 0;
    for (pass = 0; pass < 2; ++pass)  // the solid ones, the nearest wins; what is blended lies on them
        for (i = 0; i < g_partCount; ++i) for (States(i), k = 0; k < g_partQ[i].n; ++k) {
            const int l = RawLevel(i, k, &b);
            const float a = 1 - (l - 1) / 254.0f + (b ? 0.25f * (b - 1) / 254.0f : 0);
            if (!l || a < 0.002f || (g_partQ[i].li == 1) != pass) continue;
            g_al = g_expA, g_rs[168] = pass ? 7 : 15;
            if (!pass && g_rs[15]) {  // (the holes from the picture's alpha, the share by a second time over the same depth)
                g_rs[168] = 7, DrawQuad(&g_partQ[i].q[k]), g_rs[168] = 8, g_rs[23] = 3, g_rs[15] = 0;
            }
            g_rs[60] = (DWORD)(a * 255 + 0.5f) << 24;
            if (!pass) g_tss[0][4] = 2, g_tss[0][5] = 3;
            DrawQuad(&g_partQ[i].q[k]);
            g_tss[0][4] = 4, g_tss[0][5] = 0, g_rs[23] = 7, g_rs[168] = 7, g_al = NULL, States(i);
        }
    for (p = 0; p < W * H; ++p) if (g_z[p] > 0 && g_z[p] >= g_goneZ[p]) for (++under, k = 0; k < 3; ++k) col[p][k] = g_gone[p][k] * (1 - g_expA[p]) + g_col[p][k] * g_expA[p];
    for (p = 0; p < W * H; ++p) g_expA[p] = g_z[p] > 0 && g_z[p] >= g_goneZ[p] ? 1.0f : 0.0f;  // (taken)
    // the blended ones where nothing solid of ours lies: the first one takes the place
    for (i = 0; i < g_partCount; ++i) for (k = 0; k < g_partQ[i].n; ++k) {
        const int l = RawLevel(i, k, &b);
        const float a = 1 - (l - 1) / 254.0f + (b ? 0.25f * (b - 1) / 254.0f : 0);
        if (!l || a < 0.002f || g_partQ[i].li != 1) continue;
        Clear(), g_rs[27] = 0, DrawQuad(&g_partQ[i].q[k]);
        for (p = 0; p < W * H; ++p) if (g_z[p] > 0 && g_z[p] >= g_goneZ[p] && !g_expA[p]) { int c; const float s = a * g_partQ[i].q[k].alpha; for (g_expA[p] = 1, ++under, c = 0; c < 3; ++c) col[p][c] = col[p][c] * (1 - s) + g_col[p][c] * s; }
    }
    return under;
}
static int Wrong(float (*const a)[3], float (*const b)[3], double most, double *worst) { int i, k = 0; *worst = 0; for (i = 0; i < W * H; ++i) { const double d = Off(a[i], b[i]); k += d > most; *worst = max(*worst, d); } return k; }
static int LayRefs(void) { return g_layTex.ref + g_laySurf.ref + g_layDs.ref; }
static void PanelRoom(void)  // before the wall that hides her a fence with holes and a crate; a curtain (blended) in a wall with a wide gap; a low plank
{
    static const float kC[6] = { -90, -110, -220, -20, 0, -150 };
    int i;
    Scene(0);
    i = NewPart(0, 0, 1), Wall(g_partQ[i].q, -500, -400, -180, 350, 0, -180, 0.7f, 0.2f, 0.2f, 12), g_partQ[i].q[0].alpha = 2;
    i = NewPart(0, 0, 5), Crate(i, 0, kC, 0.6f, 7);
    Lists();
}
static void Curtain(void)  // no solid wall before her: a blended curtain as large as a wall, two folds deep
{
    int i;
    Scene(0), g_partQ[P_BACK].n = 0, g_partCount = P_DECAL;
    i = NewPart(0, 0, 1), Flat(g_partQ[i].q, -600, -900, 600, -20, 0, 0.36f, 0.34f, 0.31f, 16);
    i = NewPart(1, 0, 2), Wall(g_partQ[i].q, -500, -420, -100, 500, 0, -100, 0.2f, 0.5f, 0.2f, 8), Wall(g_partQ[i].q + 1, -500, -420, -108, 500, 0, -108, 0.2f, 0.5f, 0.7f, 8);
    g_partQ[i].q[0].alpha = g_partQ[i].q[1].alpha = 0.8f;
    for (i = P_BACK; i < P_BACK + 1; ++i) g_partQ[i].n = 1, Flat(g_partQ[i].q, -600, -2000, 600, -900, 0, 0.36f, 0.34f, 0.31f, 4);
    Lists();
}
static void Come(const float *e, const float *at) { const float in[3] = { 30, -300, -90 }; Look2(in, at), FSettle(), FSettle(), Look2(e, at); }  // she is in plain sight, then the eye stands past the wall
static void Faint(void)
{
    static const float at[3] = { 0, -230, 60 }, eye[3] = { 40, -330, -330 }, eyeP[3] = { 60, -300, -520 };
    int i, k, p, hers, wrong, dirty;
    double worst;
    FaintMem();
    g_stwMode = STW_WIDE, g_look = g_dofPlay = 0, g_pe = 1, g_dirty = g_nolate = 0, g_stwFault = 0, StwTick();
    // (1) the user's choice: at rest a quarter of the wall over three quarters of her and of the room, everywhere on her, even
    Scene(0), FRestart(), Look2(eye, at), FFrame(), FSettle(), HerAlone(), FFrame(), memcpy(g_new, g_col, W * H * 12), memcpy(g_wasZ, g_z, W * H * 4);
    FOwn(), Gone();
    for (p = hers = wrong = 0, worst = 0; p < W * H; ++p) {
        float c[3];
        double d;
        if (!g_her[p] || g_goneZ[p] == g_refZ[p]) continue;
        for (k = 0; k < 3; ++k) c[k] = 0.75f * g_gone[p][k] + 0.25f * g_ref[p][k];
        d = Off(c, g_new[p]), ++hers, wrong += d > 2, worst = max(worst, d);
    }
    T(hers > 1500 && !wrong, "(1) of %d pixels of her behind the wall %d are not 3/4 her and 1/4 wall (%.0f of 255 off)", hers, wrong, worst);
    T(!memcmp(g_goneZ, g_wasZ, W * H * 4), "(1) the depth buffer is the one with the wall gone");
    for (i = 0; i < 3; ++i) {  // v3.109.0 WALLS: the eye close to it; a black pane of Pitch Black (it looks away from the lantern, which is on her side); the lantern on the eye's side: it stays
        if (!i) g_near0 = 90000, g_near1 = 90001;
        else g_near0 = -2, g_near1 = -1, g_lampOn = 1, g_pane[0] = 0, memcpy(g_lampAt, i == 1 ? at : eye, 12);
        FFrame(), FFrame();
        for (p = dirty = 0; p < W * H; ++p) dirty += g_her[p] && g_goneZ[p] != g_refZ[p] && Off(g_gone[p], g_col[p]) > 1;
        T(i < 2 ? !dirty : dirty > 1000, "(1) case %d: %d pixels of her have some of the wall", i, dirty);
    }
    g_lampOn = 0, g_pane[0] = 1, FFrame(), FFrame();
#ifndef STW_NOLAYER
    {   // what it costs, in calls to the device
        int room[2], late, parts;
        for (i = 1; i >= 0; --i) g_stlFaint = i ? 0 : 25, FSettle(), g_faint = 1, g_ps = 0, g_oldTex.ref = g_vbRef = g_partIb.ref = 1, g_calls9 = 0, Pictures(), room[i] = g_calls9, parts = g_stl.n, g_calls9 = 0, k = g_dips + g_draws, g_late = 1, StlLate(), g_late = 0, late = g_calls9, k = g_dips + g_draws - k, ++g_fxFrame, memcpy(g_mat, MF(0xED8510), 64);
        printf("  a wall at rest, %d parts of it: the room %d calls more than v3.91.2, the late call %d, %d of them draws\n", parts, room[0] - room[1], late, k);
        T(late < 200 + 140 * parts && k <= 3 * parts + 4, "(1) the cost: %d calls, %d draws for %d parts", late, k, parts);
    }
#endif
    // (2) there and back: every picture brings her nearer to that, evenly, without dots and without a jump, the first and the last one too
    for (dirty = 0; dirty < 2; ++dirty) {
        static float last[PIX];
        int up = 0, jump = 0, dots = 0, pics = 0;
        float mid = 0;
        Scene(0), FRestart(), Come(eye, at);
        g_dirty = dirty;
        for (i = 0; i < 14; ++i) {
            float least = 2, most = -1, t0 = 2;
            FFrame(), memcpy(g_new, g_col, W * H * 12);
            if (!i) FOwn(), HerAlone(), memset(last, 0, sizeof last);
            Gone();
            for (p = 0; p < W * H; ++p) {
                float s = 0, l = 0, t;
                if (!g_her[p] || g_goneZ[p] == g_refZ[p]) continue;
                for (k = 0; k < 3; ++k) s += (g_new[p][k] - g_ref[p][k]) * (g_gone[p][k] - g_ref[p][k]), l += (g_gone[p][k] - g_ref[p][k]) * (g_gone[p][k] - g_ref[p][k]);
                if (l < 0.02f) continue;
                t = s / l, up += t < last[p] - 0.004f, jump += t > last[p] + 0.12f, last[p] = t, least = min(least, t), most = max(most, t);
            }
            dots += most - least > 0.02f, pics += most > 0.02f && most < 0.73f, mid = most, (void)t0;
        }
        T(!up && !jump && !dots && pics > 4 && mid > 0.74f && mid < 0.76f, "(2) %d pixels go back on the way, %d jump, %d pictures are not even; %d pictures on the way, at the end %.2f", up, jump, dots, pics, mid);
    }
    g_dirty = 0;
    // (3) a pillar (four sides, a rail on it): one layer, the nearest side, although her pixels lie behind four; the crate beside stands
    Pillar();
    for (i = 2; i < 4; ++i) for (k = 0; k < 5; ++k) for (p = 0; p < 4; ++p) g_partQ[i].q[k].p[p][0] = g_partQ[i].q[k].p[p][0] * 1.8f - 60;  // (as large as a wall: 342 x 520)
    Lists(), FRestart(), Look2(eyeP, at), FFrame(), FSettle(), memcpy(g_new, g_col, W * H * 12), FOwn(), Gone();
    for (p = hers = wrong = 0, worst = 0; p < W * H; ++p) {
        float c[3];
        double d;
        if (g_goneZ[p] == g_refZ[p]) continue;
        for (k = 0; k < 3; ++k) c[k] = 0.75f * g_gone[p][k] + 0.25f * g_ref[p][k];
        d = Off(c, g_new[p]), ++hers, wrong += d > 2, worst = max(worst, d);
    }
    T(hers > 1000 && !wrong, "(3) of %d pixels behind the pillar %d are not 3/4 of what lies there and 1/4 of its nearest side (%.0f off)", hers, wrong, worst);
#ifndef STW_NOLAYER
    W = 160, H = 90;
    // (4) every scene, there and back, every look: the picture that the groups' levels say, pixel for pixel, also where groups are differently far
    for (k = 0; k < 9; ++k) {
        static const float kE[9][3] = { { 40, -330, -330 }, { 60, -330, -440 }, { 0, -300, -300 }, { 30, -330, -330 }, { 60, -300, -520 }, { 40, -330, -330 }, { 40, -330, -330 }, { 250, -330, -330 }, { 40, -330, -330 } };
        int off = 0, half = 0, under = 0, most = 0, looks = k ? 1 : HBT_N, look;
        double w = 0, x;
        for (look = 0; look < looks; ++look) {
            g_look = look, off = under = 0;
            if (k == 1) Corridor(1, -200); else if (k == 3) Things(); else if (k == 4) Pillar(); else if (k == 5 || k == 8) PanelRoom(); else if (k == 6) Curtain(); else if (k == 7) Subway(1); else Scene(k == 2);
            FRestart(), Come(kE[k], at);
            for (i = 0; i < 26; ++i) {
                if (i == 12) { const float in[3] = { 30, -300, -90 }; Look2(in, at); }
                g_clock += i > 12 ? 30000 : 3000, FFrame(), memcpy(g_new, g_col, W * H * 12), most = max(most, g_lateDraws);
                under += Expect(), off += Wrong(g_new, g_exp, 1.01, &x), w = max(w, x);
                for (p = 0; p < g_stwShow.n; ++p) half += g_stwShow.one[p].share > 0 && g_stwShow.one[p].share < 1;
            }
            if (g_look == HBT_SPIRIT || g_look == HBT_SKETCH) T(!off && !under && !most, "(4) look %d: there or completely gone (%d, %d)", look, off, under);
            else T(!off && under > 750 && half > 4, "(4) scene %d look %d: %d pixels are not what the groups say (%.1f of 255), %d under the layer, %d half way", k, look, off, w, under, half);
            most = 0;
        }
        g_look = 0;
    }
    // (5) small things go completely: the crate before her; a thing of its own, too; a door on a wall that goes stays with it
    {
        int b1, b2, l1, l2, gone = 0, large = 0;
        const float e[3] = { 30, -330, -330 };
        Things(), FRestart(), Look2(e, at), FFrame(), FSettle();
        for (i = 3; i < 8; ++i) l1 = RawLevel(i, 0, &b1), gone += l1 == 255, large += l1 && b1;
        T(gone >= 1 && !large && !g_lateDraws, "(5) %d crates go, %d of them count as large, %d draws late", gone, large, g_lateDraws);
        Scene(0), FRestart(), Look2(eye, at), FFrame(), FSettle(), l2 = RawLevel(P_DOOR, 0, &b2);
        T(l2 == 255 && b2 == 255, "(5) the door stays with its wall (%d, large %d)", l2, b2);
        T(StlStays(255, 255, 1.0f) == 64 && !StlStays(255, 0, 1.0f) && StlStays(1, 1, 1.0f) == 255 && StlStays(1, 0, 1.0f) == 255 && StlStays(128, 128, 1.0f) == 159 && StlStays(255, 128, 1.0f) == 32 && !StlStays(255, 1, 1.0f), "(5) the shares"), T(!StlStays(255, 255, 0.0f) && StlStays(255, 255, 0.5f) == 32 && StlStays(1, 255, 0.0f) == 255, "(5) v3.109.0 WALLS: close to the eye nothing of it stays");
        { const float lo[3] = { 0, 0, 0 }, a[3] = { 310, 305, 5 }, b[3] = { 299, 900, 100 }, c[3] = { 8, 1000, 301 }; T(ShowBigBox(lo, a) && !ShowBigBox(lo, b) && ShowBigBox(lo, c), "(5) as large as a wall: 300 both ways"); }
    }
    // (5) v3.109.0 WALLS: the lantern's pass has our picture drawn early (StlLitBegin, StlLitEnd), so that it can light it: the scene as it was, and the late call the same to the bit
    {
        float *const s_a = (float *)malloc((size_t)W * H * 12);
        int lit = 0, same = 1, was = 1;
        for (k = 0; k < 2; ++k) {
            Scene(0), FRestart(), Look2(eye, at), FFrame(), FSettle(), g_faint = 1, g_oldTex.ref = g_vbRef = g_partIb.ref = 1, Pictures();
            if (k) {
                memcpy(g_new, g_col, W * H * 12), memcpy(g_wasZ, g_z, W * H * 4);
                for (i = 0; i < g_stl.n; ++i) g_stlPart[i].lamp = i + 1;
                g_late = 1, lit = StlLitBegin(DEV);
                if (lit) StlLitEnd(DEV, 1);
                g_late = 0, was = !memcmp(g_new, g_col, W * H * 12) && !memcmp(g_wasZ, g_z, W * H * 4), lit = lit && g_stl.lit == g_stl.n && g_stl.n > 0;
            }
            g_late = 1, StlLate(), g_late = 0, memcpy(g_mat, MF(0xED8510), 64), ++g_fxFrame;
            if (!k) memcpy(s_a, g_col, W * H * 12); else same = !memcmp(s_a, g_col, W * H * 12);
        }
        free(s_a), T(lit && was && same, "(5) lit early: %d, the scene untouched %d, the late picture the same %d", lit, was, same);
    }
    // (6) nothing in the way: the game's picture, no draw, no query of ours
    { const float in[3] = { 30, -300, -90 }; Scene(0), FRestart(), Look2(in, at), FSettle(), FFrame(), memcpy(g_new, g_col, W * H * 12), k = g_lateDraws, FOwn(); T(!k && !memcmp(g_new, g_ref, W * H * 12), "(6) nothing in the way: bit for bit the game's"); }
    // (7) SeeThroughFaint: 0 = v3.91.2's picture, to the bit; its range
    g_stlFaint = 0, Come(eye, at);
    for (i = k = 0; i < 12; ++i) FFrame(), k += g_lateDraws + g_stlOn, k += Same();
    T(!k && g_stwF.act, "(7) SeeThroughFaint 0: as v3.91.2 (%d)", k);
    g_faintIni = 99, StwReadIni(1), k = g_stlFaint == 60, g_faintIni = -4, StwReadIni(1), k += g_stlFaint == 0, g_faintIni = 25, StwReadIni(1), T(k == 2 && g_stlFaint == 25, "(7) 0 .. 60, else the nearest"), g_stwMode = STW_WIDE, StwTick();
    // (8) dof.inc's own draw of the lists for the walls' depth: what goes gets no depth there
    Scene(0), FRestart(), Look2(eye, at), FFrame(), FSettle(), g_faint = 1, Pictures(), Gone();
    g_dofHfGameHeld = 1, Pictures(), g_dofHfGameHeld = 0;
    T(!memcmp(g_z, g_goneZ, W * H * 4) && g_stl.n, "(8) the walls' depth: without what goes"), StlDrop(), ++g_fxFrame;
    // (9) a call that fails, each one: this picture shows the whole layer or none of it (what goes is gone), nothing of ours stays behind; the next one is right again
    {
        int none = 0, whole = 0, not = 0;
        PanelRoom(), FRestart(), Look2(eye, at), FFrame(), FSettle();
        for (k = 1; !none && k < 4000; ++k) {
            double w1, w2;
            int o1, o2;
            g_stlBad = 0, g_all[0] = 0;
            g_faint = 1, g_oldTex.ref = g_vbRef = g_partIb.ref = 1, Pictures(), g_failN = k;
            memcpy(g_wasZ, g_z, W * H * 4), g_late = 1, StlLate(), g_late = 0, none = g_failN > 0, g_failN = 0, memcpy(g_mat, MF(0xED8510), 64);
            memcpy(g_new, g_col, W * H * 12);
            for (p = o1 = 0; p < W * H; ++p) o1 += g_st[p] != 0;
            T(!o1 && !memcmp(g_wasZ, g_z, W * H * 4) && g_rtNow == &g_main && g_oldTex.ref == 1 && g_vbRef == 1 && g_partIb.ref == 1 && g_main.ref == 1 && g_curTex == &g_oldTex && g_curIb == &g_partIb && g_curVb == &g_vb && g_vs == 77 && g_rs[52] == 0 && g_rs[168] == 7,
              "(9) call %d fails: %d marks, target, depth, references %d %d %d", k, o1, g_oldTex.ref, g_vbRef, g_partIb.ref);
            Expect(), o1 = Wrong(g_new, g_exp, 1.01, &w1), o2 = Wrong(g_new, g_gone, 0.01, &w2);
            whole += !o1, not += !o2;
            T(!o1 || !o2, "(9) call %d fails: neither the whole layer (%d off) nor none of it (%d off)", k, o1, o2);
            ++g_fxFrame, g_clock += 16667;
        }
        T(none && not > 60 && whole > 0 && !g_stlOff, "(9) %d calls tried, %d pictures without the layer, %d with it", k, not, whole);
        g_stlBad = 0, FFrame(), memcpy(g_new, g_col, W * H * 12), Expect(), T(!Wrong(g_new, g_exp, 1.01, &worst), "(9) and it goes on");
    }
    // ... while a part is written down: it is gone, or the layer is right
    {
        int none = 0, odd = 0;
        for (k = 1; !none && k < 2000; ++k) {
            double w;
            int part;
            Look2(eye, at), g_faint = 1, g_oldTex.ref = g_vbRef = g_partIb.ref = 1, g_failN = k, Pictures(), none = g_failN > 0, g_failN = 0, part = g_stl.bad;
            g_late = 1, StlLate(), g_late = 0, memcpy(g_mat, MF(0xED8510), 64), memcpy(g_new, g_col, W * H * 12), g_stlBad = g_stwFails = 0;
            T(g_oldTex.ref == 1 && g_vbRef == 1 && g_partIb.ref == 1 && !g_stwFault, "(9) query %d fails: references", k);
            Expect(), odd += part != 0, T(!part || !Wrong(g_new, g_gone, 0.01, &w), "(9) query %d fails: half a wall", k);
            ++g_fxFrame, g_clock += 16667;
        }
        T(none && k > 30 && odd > 30 && !g_stwFault, "(9) %d queries tried, %d pictures without a layer", k, odd);
    }
    // (10) the device faults in one of our late draws: taken, everything back, no mark; then v3.91.2's way for the session
    for (k = 1;; ++k) {
        int left = 0, done;
        g_stlOff = 0, FSettle(), g_faint = 1, g_oldTex.ref = g_vbRef = g_partIb.ref = 1, Pictures(), g_raise = k, g_late = 1, StlLate(), g_late = 0, done = g_raise > 0, g_raise = 0, memcpy(g_mat, MF(0xED8510), 64);
        for (p = 0; p < W * H; ++p) left += g_st[p] != 0;
        T(!left && g_rtNow == &g_main && g_oldTex.ref == 1 && g_vbRef == 1 && g_partIb.ref == 1 && g_main.ref == 1 && !g_stwFault && g_stlOff == !done, "(10) fault %d: taken (%d marks)", k, left);
        ++g_fxFrame;
        if (done) break;
    }
    T(k > 5, "(10) %d draws", k);
    g_stlOff = 1, Scene(0), FRestart(), Come(eye, at);
    for (i = p = 0; i < 12; ++i) FFrame(), p += g_stlOn + Same();
    T(!p, "(10) off: v3.91.2's picture (%d)", p), g_stlOff = 0;
    // (11) three refusals in a row: off, said; its targets cannot be made: the same; a lost device is not counted
    g_all[0] = 0, g_stlQ = 0, g_stlBad = 0, FSettle();
    for (i = 0; i < 3; ++i) g_faint = 1, g_ps = 0, Pictures(), g_late = 1, g_failN = 50, StlLate(), g_late = g_failN = 0, ++g_fxFrame;
    T(g_stlOff && strstr(g_all, "for this session"), "(11) refused three times: off"), T(strstr(g_all, "the device refused a step of it: ") && strstr(g_all, ": 80004005 ("), "(11) and the log names the call");
    g_chain47 = 2, g_rs[47] = 0, g_stlOff = g_stlBad = 0, FSettle(), T(g_stlOn && !g_stlBad && !g_rs[47], "(11) Windows' own d3d9: no BAADCAFE is put back (%lX)", g_rs[47]), g_chain47 = 1, g_stlBad = 3;
     g_stlOff = g_stlBad = 0, memcpy(g_mat, MF(0xED8510), 64);
    for (k = 1; k <= 3; ++k) {
        g_stlBad = g_stlOff = 0, StlFree(), g_layFail = k, FSettle();
        T(g_stlOff && !g_stlOn && !LayRefs() && g_stwF.act && !g_stwFault, "(11) step %d of its targets refused: none, nothing held", k);
    }
    g_layFail = g_stlOff = g_stlBad = 0;
    // (12) a reset, another device, the row Off: the targets are given back, once, and made again when needed
    FSettle(), T(LayRefs() == 3 && g_stlOn, "(12) made (%d)", LayRefs()), k = g_layMade, FSettle(), T(g_layMade == k, "(12) once");
    StlFree(), T(!LayRefs(), "(12) before a reset: given back"), FFrame(), T(LayRefs() == 3 && g_stlOn, "(12) and made again");
    g_faint = 1, g_oldTex.ref = g_vbRef = g_partIb.ref = 1, Pictures(), T(g_stl.n > 0, "(12) parts are written down"), StlFree(), T(g_oldTex.ref == 1 && g_vbRef == 1 && g_partIb.ref == 1 && !LayRefs(), "(12) a reset between the room and the late call"), ++g_fxFrame;
    FFrame(), FFrame(), g_stwDev = NULL, FFrame(), FFrame(), T(LayRefs() == 3 && g_stlOn && !g_stwFault, "(12) another device");
    g_stwMode = STW_OFF, StwTick(), T(!LayRefs() && !g_stl.n, "(12) the row Off"), g_stwMode = STW_WIDE, StwTick();
    // a second view of the room in the same picture (a menu's own): only that one's walls lie over it
    {
        static const float eye2[3] = { -60, -330, -330 };
        double w;
        Scene(0), FRestart(), Look2(eye, at), FFrame(), FSettle(), g_faint = 1, g_ps = 0, g_oldTex.ref = g_vbRef = g_partIb.ref = 1, Pictures(), k = g_stl.n;
        Look2(eye2, at), Pictures(), p = g_stl.n, g_late = 1, StlLate(), g_late = 0, memcpy(g_mat, MF(0xED8510), 64), memcpy(g_new, g_col, W * H * 12), i = Expect();
        T(k > 0 && p == k && i > 750 && !Wrong(g_new, g_exp, 1.01, &w) && g_oldTex.ref == 1 && g_partIb.ref == 1, "(12) two views: %d parts, then %d", k, p), ++g_fxFrame;
    }
    // (13) the late call stays away (another mod took its place, a menu's own view): one picture, then v3.91.2's way; nothing is held
    FRestart(), FFrame(), FSettle(), T(g_stlOn, "(13) on"), g_nolate = 1;
    for (i = 0; i < 4; ++i) FFrame();
    T(!g_stlOn && !g_stl.n && g_oldTex.ref == 1, "(13) without the late call: off, given back"), T(!Same(), "(13) and the picture is v3.91.2's"), g_nolate = 0;
#endif
    StlFree(), g_stlSeen -= 100, W = 320, H = 180, g_vpNow.w = 0, g_faint = g_dirty = 0, g_gamePs = g_ps = 5, g_look = 0, g_stwFault = g_stwFails = 0;
    memset(g_st, 0, W * H), Scene(0), Restart(), Settle();
}
static int FaintPics(const char *dir)  // before (the key 0) and after, for a sheet
{
    static const struct { const char *name; int scene; float e[3], at[3], light; } kS[6] = { { "wall", 0, { 40, -330, -330 }, { 0, -230, 60 }, 1 }, { "wall_dark", 0, { 40, -330, -330 }, { 0, -230, 60 }, 0.06f },
        { "corridor", 1, { 60, -330, -440 }, { 30, -250, 300 }, 1 }, { "pillar", 2, { 60, -300, -520 }, { 0, -230, 60 }, 1 }, { "fence", 3, { 40, -330, -330 }, { 0, -230, 60 }, 1 }, { "curtain", 4, { 40, -330, -330 }, { 0, -230, 60 }, 1 } };
    int k, v, i, q;
    char s[64];
    W = 960, H = 540, FaintMem(), g_stwMode = STW_WIDE;
    for (k = 0; k < 6; ++k) for (v = 0; v < 3; ++v) {
        const int c = kS[k].scene;
        if (c == 1) Corridor(1, -200); else if (c == 2) Pillar(); else if (c == 3) PanelRoom(); else if (c == 4) Curtain(); else Scene(0);
        for (i = 0; i < g_partCount; ++i) for (q = 0; q < 8; ++q) { int j; for (j = 0; j < 3; ++j) g_partQ[i].q[q].rgb[j] *= kS[k].light; }
        g_stlFaint = v ? 25 : 0, StwTick(), FRestart(), Come(kS[k].e, kS[k].at);
        if (v == 1) for (i = 0; i < 4; ++i) FFrame(); else FSettle();
        sprintf(s, "%s_%d", kS[k].name, v), Shot(dir, s);
    }
    return bad != 0;
}
