// v3.56 PV356: native test of src\preview_sim.h (test\build_pv_test.cmd): the capture rule (which layers a capture frame
// needs, which lists the preview collects itself: never twice with a live look; why none), the page's backdrop and the
// layer over it (the pause's only for its own picture, the scene's for Thermal / Spirit Vision), PreviewScene's values,
// the heat key shader (proven forms: PsLint; black keeps the world, a hot body covers it), the title scene at 4:3 ..
// 32:9 and 480 .. 2160 lines (built, nothing lost, every vertex finite and near the screen, the figure in the page's
// clear column between the title and the description, the ghost's lower half behind the cabinet, the figure hot in
// Thermal, the ghost's glow additive and brighter than its own look), the soul fire (sprites at the chest, both batches).
// Usage: build_pv_test.cmd [--dump DIR] (writes pv_scene.txt for tools\pv_mockup.py)
// v3.59 PV359: F7 frames (the capture rule with f7), the picture's layers on the page, the Shadows page by Preview, the layer
// files (pvlayer_sim.h: lossless, the bound, every refusal, the stamp, the paths); writes out\pv359_sample.* for
// tools\pvlayer_check.py.
// v3.60 PV360: the user's own set (pvmine_sim.h): the picture's header check, which picture the stock one is (valid / stale /
// missing / partial / failed), the migration once, F7's let-go / 2 s hold, the F7 sentence; the user's v3.59 set (play copies).
#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "../src/preview_sim.h"
#include "../src/texpack_core.h"  // v3.58 PV358: TpDdsParse (the stock picture as FxDdsLoad reads it)

static int g_fail, g_n;
#define CHECK(c, ...) do { ++g_n; if (!(c)) { ++g_fail; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

static PvCapIn Cap(void)
{
    PvCapIn in;
    memset(&in, 0, sizeof in);
    in.on = in.shOn = in.hooks = in.gameplay = in.heatOk = in.edgesOk = 1;
    in.capture = 1;
    return in;
}
static void TestCapture(void)
{
    PvCapIn in = Cap();
    int why;
    CHECK(PvNeed(&in) == (PVL_HEAT | PVL_SPIRIT), "a capture frame in play needs both layers");
    CHECK(PvCollectMask(&in) == (PVL_HEAT | PVL_SPIRIT), "no live look: the preview collects both lists");
    in.heatLive = 1;
    CHECK(PvCollectMask(&in) == PVL_SPIRIT && PvNeed(&in) == (PVL_HEAT | PVL_SPIRIT), "Thermal live: it collects its bodies, the preview the ghosts");
    in.heatLive = 0, in.ghostLive = 1;
    CHECK(PvCollectMask(&in) == PVL_HEAT, "Spirit Vision live: the preview collects the bodies only");
    in = Cap(), in.phase = 1;
    CHECK(PvNeed(&in) == PVL_HEAT, "a real-time cut-scene: heat only (ghosts in play only, FXV2-004)");
    in.phase = 2;
    CHECK(PvNeed(&in) == 0, "a paused frame: nothing");
    in = Cap(), in.capture = 2;
    CHECK(PvNeed(&in) == 0, "a frame over the frozen copy (picture 2): nothing");
    in = Cap(), in.capture = 0;
    CHECK(PvNeed(&in) == 0 && PvCollectMask(&in) == 0, "an ordinary frame of play: nothing collected (no cost)");
    in = Cap(), in.on = 0;
    CHECK(PvNeed(&in) == 0 && !PvCaptureMask(&in, 1, 1, 1, &why) && why == PVW_OFF, "PreviewLayers=0: off");
    in = Cap(), in.shOn = 0;
    CHECK(!PvCaptureMask(&in, 1, 1, 1, &why) && why == PVW_NOTARGETS, "no device-reset hook: no targets of ours");
    in = Cap(), in.hooks = 0;
    CHECK(!PvCaptureMask(&in, 1, 1, 1, &why) && why == PVW_NOHOOKS, "no model hooks");
    in = Cap(), in.fails = PV_FAILS_OFF;
    CHECK(PvNeed(&in) == 0 && !PvCaptureMask(&in, 1, 1, 1, &why) && why == PVW_FAILED, "off after %d failures", PV_FAILS_OFF);
    in = Cap(), in.fails = PV_FAILS_OFF - 1;
    CHECK(PvNeed(&in) == (PVL_HEAT | PVL_SPIRIT), "under the limit: still on");
    in = Cap();
    CHECK(!PvCaptureMask(&in, 0, 1, 1, &why) && why == PVW_NOPIC, "the pause picture read back (not on the GPU): no layers (nothing to restore from)");
    CHECK(PvCaptureMask(&in, 1, 1, 0, &why) == PVL_HEAT && why == PVW_OK, "no ghost or soul: the heat layer only");
    CHECK(!PvCaptureMask(&in, 1, 0, 0, &why) && why == PVW_EMPTY, "nothing collected: nothing drawn");
    in.heatOk = 0;
    CHECK(PvCaptureMask(&in, 1, 1, 1, &why) == PVL_SPIRIT, "no heat redraw (ThermalHeat=0 / faults): the spirit layer only");
    in = Cap(), in.gameplay = 0;
    CHECK(!PvCaptureMask(&in, 1, 1, 1, &why) && why == PVW_NOTPLAY, "the title menu: nothing");
    for (why = 0; why < PVW_N; ++why) CHECK(kPvWhy[why] && (why == 0) == (kPvWhy[why][0] == 0), "a reason text %d", why);
}
static void TestPage(void)
{
    PvBackIn b;
    PvPageIn p;
    int m;
    // v3.58 PV358: by Preview Off / Stock / Live
    memset(&b, 0, sizeof b);
    b.mode = PVM_LIVE, b.sceneOk = 1;
    CHECK(PvBackdrop(&b) == PVB_SCENE, "Live, the title menu, no files: Refined's scene");
    CHECK(PvBackNeedsStock(PVM_LIVE, 0) && PvBackNeedsPicture(PVM_LIVE, 0, 0), "Live without a pause asks the stock picture, then PreviewImage");
    b.picture = 1;
    CHECK(PvBackdrop(&b) == PVB_PICTURE, "Live, no stock file: PreviewImage (F7's preview.dds)");
    b.stockOk = 1;
    CHECK(PvBackdrop(&b) == PVB_STOCKPIC && !PvBackNeedsPicture(PVM_LIVE, 0, 1), "Live, the title menu: the stock picture first; PreviewImage not loaded");
    b.pausePic = 1;
    CHECK(PvBackdrop(&b) == PVB_PAUSE && !PvBackNeedsStock(PVM_LIVE, 1) && !PvBackNeedsPicture(PVM_LIVE, 1, 0),
          "Live in a pause: the paused scene; no file is loaded");
    b.mode = PVM_STOCK;
    CHECK(PvBackdrop(&b) == PVB_STOCKPIC && !PvBackNeedsPause(PVM_STOCK) && PvBackNeedsStock(PVM_STOCK, 1),
          "Stock in a pause: the stock picture, not the paused scene (the pause picture is not even asked)");
    b.stockOk = 0;
    CHECK(PvBackdrop(&b) == PVB_SCENE && !PvBackNeedsPicture(PVM_STOCK, 0, 0), "Stock without the file: Refined's scene (never PreviewImage)");
    b.pausePic = 0;
    CHECK(PvBackdrop(&b) == PVB_SCENE, "Stock, the title menu, no file: Refined's scene");
    b.sceneOk = 0;
    CHECK(PvBackdrop(&b) == PVB_STOCK, "Stock, no file, the scene off after a fault: the hallway");
    for (m = 0; m < 16; ++m) {
        b.mode = PVM_OFF, b.pausePic = m & 1, b.stockOk = m >> 1 & 1, b.picture = m >> 2 & 1, b.sceneOk = m >> 3 & 1;
        CHECK(PvBackdrop(&b) == PVB_OFF, "Off: no backdrop whatever there is (%d)", m);
    }
    CHECK(!PvBackNeedsPause(PVM_OFF) && !PvBackNeedsStock(PVM_OFF, 0) && !PvBackNeedsPicture(PVM_OFF, 0, 0), "Off loads nothing");
    for (m = 0; m < PVB_N; ++m) CHECK(kPvBack[m] && kPvBack[m][0], "a backdrop name %d", m);
    // the F7 sentence only where F7 changes what the page shows
    CHECK(PvF7Shows(PVM_LIVE, PVB_PICTURE) && PvF7Shows(PVM_LIVE, PVB_SCENE) && PvF7Shows(PVM_LIVE, PVB_STOCK),
          "Live outside a pause without the stock picture: F7's picture is (or becomes) the backdrop");
    CHECK(!PvF7Shows(PVM_LIVE, PVB_PAUSE) && !PvF7Shows(PVM_LIVE, -1) && !PvF7Shows(PVM_LIVE, PVB_OFF),
          "Live over a pause / no page: no sentence");  // v3.60 PV360: the stock picture is F7's now (below)
    CHECK(PvF7Shows(PVM_LIVE, PVB_STOCKPIC) && PvF7Shows(PVM_STOCK, PVB_STOCKPIC) && PvF7Shows(PVM_STOCK, PVB_SCENE),
          "v3.60: F7 makes the stock picture: the sentence over it under Live and Stock, and over the scene it replaces");
    CHECK(!PvF7Shows(PVM_OFF, PVB_OFF) && !PvF7Shows(PVM_OFF, PVB_STOCKPIC) && !PvF7Shows(PVM_STOCK, PVB_PAUSE),
          "v3.60: Off never; a pause's own scene never");
    // the stock file is never F7's
    CHECK(PvSamePath("D:\\Games\\SH4\\SH4Refined_preview_stock.dds", "d:/games/sh4/sh4refined_PREVIEW_stock.DDS"), "the same path, case / slash blind");
    CHECK(!PvSamePath("D:\\Games\\SH4\\preview.dds", "D:\\Games\\SH4\\SH4Refined_preview_stock.dds") && !PvSamePath("", "") &&
          !PvSamePath(NULL, "x") && !PvSamePath("D:\\a.dds", "D:\\a.dds.tmp"), "other paths differ (also a prefix, empty, NULL)");
    memset(&p, 0, sizeof p);
    p.thermal = 1, p.back = PVB_PAUSE, p.layersSeq = p.picSeq = 7, p.haveHeat = p.haveSpirit = 1;
    CHECK(PvPageLayer(&p) == PVP_PAUSE_HEAT, "Thermal over this pause: the heat layer");
    p.thermal = 0, p.spirit = 1;
    CHECK(PvPageLayer(&p) == PVP_PAUSE_SPIRIT, "Spirit Vision over this pause: the spirit layer");
    p.picSeq = 8;
    CHECK(PvPageLayer(&p) == PVP_NONE, "the layers of an older pause: none");
    p.picSeq = 7, p.haveSpirit = 0;
    CHECK(PvPageLayer(&p) == PVP_NONE, "no spirit layer kept: none");
    p.layersSeq = p.picSeq = -1, p.haveSpirit = 1;
    CHECK(PvPageLayer(&p) == PVP_NONE, "no layers yet (-1): none");
    p.spirit = 0, p.layersSeq = p.picSeq = 3;
    CHECK(PvPageLayer(&p) == PVP_NONE, "CRT and the other filters: no layer (they are in the picture)");
    p.back = PVB_SCENE, p.thermal = 1;
    CHECK(PvPageLayer(&p) == PVP_SCENE_HEAT, "the scene under Thermal: its heat");
    p.thermal = 0, p.spirit = 1;
    CHECK(PvPageLayer(&p) == PVP_SCENE_SPIRIT, "the scene under Spirit Vision: its spirit");
    p.back = PVB_PICTURE;
    CHECK(PvPageLayer(&p) == PVP_NONE, "the F7 picture: no layer (it has no bodies of its own)");
    p.back = PVB_STOCK;
    CHECK(PvPageLayer(&p) == PVP_NONE, "the hallway: no layer");
    p.back = PVB_STOCKPIC, p.thermal = 1, p.spirit = 0;
    CHECK(PvPageLayer(&p) == PVP_NONE, "v3.58: the stock picture under Thermal: its palette only (a picture has no bodies)");
    p.back = PVB_OFF;
    CHECK(PvPageLayer(&p) == PVP_NONE, "v3.58: Preview Off: no layer");
}
static void TestParse(void)
{
    int k;
    CHECK(PvParseScene("Scene", &k) == 1 && k && PvParseScene("scene", &k) == 1 && k, "Scene");
    CHECK(PvParseScene("Picture", &k) == 0 && k && PvParseScene("PICTURE", &k) == 0 && k, "Picture");
    CHECK(PvParseScene("1", &k) == 1 && k && PvParseScene("0", &k) == 0 && k, "digits");
    CHECK(PvParseScene("", &k) == 1 && k && PvParseScene(NULL, &k) == 1 && k, "empty: the default Scene");
    CHECK(PvParseScene("Hallway", &k) == 1 && !k, "not a value: Scene, flagged");
}
static void TestKey(void)
{
    int at = 0;
    const char *why = NULL;
    CHECK(PsLint(kPvPsKey, 64, &at, &why) == PSL_OK, "the key shader uses proven forms only (at %d: %s)", at, why ? why : "");
    CHECK(fabsf(PvKeyStay(0, 0, 0) - 1.0f) < 1e-6f, "black: the world stays");
    CHECK(PvKeyStay(1, 1, 1) == 0.0f && PvKeyStay(1.0f, 0.66f, 0.0f) == 0.0f, "white / orange heat: the body covers the world");
    CHECK(PvKeyStay(0.04f, 0.0f, 0.0f) > 0.85f, "a faint edge stays mostly world");
    {
        float o[3];
        static const float kCloth[3] = { 0.30f, 0.30f, 0.30f };
        PvHeatRamp(kCloth, 1.0f, o);
        CHECK(PvKeyStay(o[0], o[1], o[2]) == 0.0f, "a living body's darkest heat still covers fully");
    }
}
static void Bounds(const PvV *v, int n, const PvScene *s, float *x0, float *y0, float *x1, float *y1)
{
    int i;
    *x0 = *y0 = 1e9f, *x1 = *y1 = -1e9f;
    for (i = 0; i < n; ++i) {
        if (v[i].x < *x0) *x0 = v[i].x;
        if (v[i].x > *x1) *x1 = v[i].x;
        if (v[i].y < *y0) *y0 = v[i].y;
        if (v[i].y > *y1) *y1 = v[i].y;
    }
    (void)s;
}
static int Finite(const PvV *v, int n, float w, float h)
{
    int i;
    for (i = 0; i < n; ++i)
        if (!_finite(v[i].x + v[i].y) || v[i].x < -2.0f * w || v[i].x > 3.0f * w || v[i].y < -1.0f * h || v[i].y > 2.0f * h) return 0;
    return n % 3 == 0;
}
static float CanvasPx(const PvScene *s, float cx) { return 0.5f * s->w + (cx - 256.0f) * s->w / (512.0f * s->S); }
static PvScene g_s;
static void TestScene(void)
{
    static const float kSize[][3] = { { 640, 480, 1 }, { 1024, 768, 1 }, { 1280, 720, 1.3333f }, { 1920, 1080, 1.3333f },
                                      { 2560, 1440, 1.3333f }, { 3440, 1440, 1.7917f }, { 3840, 2160, 1.3333f }, { 5120, 1440, 2.6667f },
                                      { 1280, 1024, 0.9375f } };
    int t;
    for (t = 0; t < (int)(sizeof kSize / sizeof kSize[0]); ++t) {
        PvScene *s = &g_s;
        const float w = kSize[t][0], h = kSize[t][1], S = kSize[t][2];
        float x0, y0, x1, y1, gx0, gy0, gx1, gy1;
        int i, hot = 1, glow = 1;
        CHECK(PvSceneBuild(s, w, h, S), "%gx%g: built, nothing lost", w, h);
        CHECK(s->nRoom > 300 && s->nRoom <= PV_ROOM_MAX && s->nGlow > 0 && s->nFig > 60 && s->nGhost > 60 && s->nFront > 20 &&
              s->nHeat == 120 + s->nFig && s->nSpirit > s->nGhost * 3, "%gx%g: the lists' sizes (room %d, glow %d, figure %d, ghost %d, "
              "front %d, heat %d, spirit %d)", w, h, s->nRoom, s->nGlow, s->nFig, s->nGhost, s->nFront, s->nHeat, s->nSpirit);
        CHECK(Finite(s->room, s->nRoom, w, h) && Finite(s->glow, s->nGlow, w, h) && Finite(s->fig, s->nFig, w, h) &&
              Finite(s->ghost, s->nGhost, w, h) && Finite(s->front, s->nFront, w, h) && Finite(s->heat, s->nHeat, w, h) &&
              Finite(s->spirit, s->nSpirit, w, h), "%gx%g: every vertex finite, whole triangles", w, h);
        Bounds(s->fig, s->nFig, s, &x0, &y0, &x1, &y1);
        CHECK(x0 >= CanvasPx(s, 222.0f) && x1 <= CanvasPx(s, 330.0f), "%gx%g: the figure in the clear column (%.0f .. %.0f of %.0f .. %.0f)",
              w, h, x0, x1, CanvasPx(s, 222.0f), CanvasPx(s, 330.0f));
        CHECK(y0 >= 70.0f / 448.0f * h && y1 <= 352.0f / 448.0f * h, "%gx%g: the figure below the title, above the description (%.0f .. %.0f)",
              w, h, y0, y1);
        CHECK(y1 - y0 > 0.38f * h, "%gx%g: the figure is large (%.0f px)", w, h, y1 - y0);
        Bounds(s->ghost, s->nGhost, s, &gx0, &gy0, &gx1, &gy1);
        CHECK(gx0 > x1 - 0.02f * h, "%gx%g: the ghost beside the figure, not over it", w, h);
        {
            float cx0, cy0, cx1, cy1;
            Bounds(s->front, s->nFront, s, &cx0, &cy0, &cx1, &cy1);
            CHECK(cx0 <= gx0 + 0.02f * h && cx1 >= gx1 - 0.02f * h && cy0 < gy0 + 0.6f * (gy1 - gy0) && cy1 >= gy1 - 0.02f * h,
                  "%gx%g: the cabinet hides the ghost's lower half (cabinet %.0f..%.0f x %.0f..%.0f, ghost %.0f..%.0f x %.0f..%.0f)", w, h,
                  cx0, cx1, cy0, cy1, gx0, gx1, gy0, gy1);
        }
        for (i = 0; i < s->nFig; ++i) {
            const PvU32 c = s->heat[120 + i].c;
            if ((c >> 24) != 0xFF || PvChan(c, 16) < 0.99f || PvChan(c, 8) < 0.30f) hot = 0;
        }
        CHECK(hot, "%gx%g: Thermal: every vertex of the figure red-hot to white, opaque", w, h);
        for (i = 0; i < s->nSpirit; ++i)
            if ((s->spirit[i].c >> 24) != 0xFF) glow = 0;
        CHECK(glow, "%gx%g: the spirit glow is additive (premultiplied, alpha 1)", w, h);
        CHECK(fabsf(s->chestX - 0.5f * (x0 + x1)) < 0.02f * h && s->chestY > y0 + 0.2f * (y1 - y0) && s->chestY < y0 + 0.4f * (y1 - y0),
              "%gx%g: the soul fire at the chest", w, h);
        {   // the room covers the screen: its triangles' bounding box includes the screen
            float rx0, ry0, rx1, ry1;
            Bounds(s->room, s->nRoom, s, &rx0, &ry0, &rx1, &ry1);
            CHECK(rx0 <= 0.0f && rx1 >= w && ry0 <= 0.0f && ry1 >= h, "%gx%g: the room reaches every edge", w, h);
        }
    }
    {   // the pulse changes the glow, not its shape
        const int n = g_s.nSpirit;
        PvU32 c0;
        CHECK(PvSceneSpirit(&g_s, 1, 1.0f) && g_s.nSpirit == n, "the glow rebuilt: the same count");
        c0 = g_s.spirit[n - 1].c;
        CHECK(PvSceneSpirit(&g_s, 1, 0.6f) && g_s.nSpirit == n && g_s.spirit[n - 1].c != c0, "a lower pulse: a dimmer glow");
        CHECK(PvSceneSpirit(&g_s, 0, 1.0f) && g_s.nSpirit == n, "White ghosts: the same shape");
    }
    CHECK(!PvSceneBuild(&g_s, 0, 0, 1) && !PvSceneBuild(&g_s, 32, 32, 1) && !PvSceneBuild(&g_s, 1e9f, 720, 1), "silly sizes: not built");
}
static SfWorld g_w;
static SfSpr g_spr[SF_SPR_MAX];
static PvTV g_q[PV_FIRE_MAX];
static void TestFire(void)
{
    SfIn in;
    int f, n = 0, nq = 0, pre = 0, i, ok = 1;
    float t = 0.0f;
    PvSceneBuild(&g_s, 1920, 1080, 1.3333f);
    memset(&g_w, 0, sizeof g_w);
    PvFireIn(&in);
    for (f = 0; f < 120; ++f, t += 1.0f / 60.0f) n = SfFrame(&g_w, &in, 1, t, g_spr, SF_SPR_MAX);
    CHECK(n > 6, "a burning fire after 2 s (%d sprites)", n);
    nq = PvFireQuads(g_spr, n, g_s.chestX, g_s.chestY, g_s.figH / PV_PERSON_U, 1080.0f / 720.0f, g_q, PV_FIRE_MAX, &pre);
    CHECK(nq > 0 && nq % 6 == 0 && pre <= nq && pre % 6 == 0, "its quads (%d vertices, %d premultiplied first)", nq, pre);
    for (i = 0; i < nq; ++i)
        if (!_finite(g_q[i].x + g_q[i].y) || fabsf(g_q[i].x - g_s.chestX) > 0.5f * g_s.figH || fabsf(g_q[i].y - g_s.chestY) > 0.7f * g_s.figH ||
            g_q[i].u < 0 || g_q[i].u > 1 || g_q[i].v < 0 || g_q[i].v > 1)
            ok = 0;
    CHECK(ok, "every quad finite, near the chest, in the atlas");
    {
        float y0 = 1e9f;
        for (i = pre; i < nq; ++i) y0 = g_q[i].y < y0 ? g_q[i].y : y0;
        CHECK(y0 < g_s.chestY - 0.08f * g_s.figH, "the flames rise above the chest (top %.0f, chest %.0f)", y0, g_s.chestY);
    }
}
static void Dump(const char *dir)
{
    char p[512];
    FILE *f;
    int i;
    static const char *const kName[7] = { "room", "glow", "fig", "ghost", "front", "heat", "spirit" };
    PvSceneBuild(&g_s, 1280, 720, 1.3333f);
    sprintf(p, "%s\\pv_scene.txt", dir);
    f = fopen(p, "w");
    if (!f) {
        printf("cannot write %s\n", p);
        return;
    }
    fprintf(f, "size %g %g\n", g_s.w, g_s.h);
    for (i = 0; i < 7; ++i) {
        const PvV *v = i == 0 ? g_s.room : i == 1 ? g_s.glow : i == 2 ? g_s.fig : i == 3 ? g_s.ghost : i == 4 ? g_s.front : i == 5 ? g_s.heat : g_s.spirit;
        const int n = i == 0 ? g_s.nRoom : i == 1 ? g_s.nGlow : i == 2 ? g_s.nFig : i == 3 ? g_s.nGhost : i == 4 ? g_s.nFront : i == 5 ? g_s.nHeat : g_s.nSpirit;
        int k;
        fprintf(f, "list %s %d\n", kName[i], n);
        for (k = 0; k < n; ++k) fprintf(f, "%.2f %.2f %08X\n", v[k].x, v[k].y, v[k].c);
    }
    {   // the fire at 2 s
        SfIn in;
        int fr, n = 0, nq, pre;
        float t = 0.0f;
        memset(&g_w, 0, sizeof g_w);
        PvFireIn(&in);
        for (fr = 0; fr < 120; ++fr, t += 1.0f / 60.0f) n = SfFrame(&g_w, &in, 1, t, g_spr, SF_SPR_MAX);
        nq = PvFireQuads(g_spr, n, g_s.chestX, g_s.chestY, g_s.figH / PV_PERSON_U, 1.0f, g_q, PV_FIRE_MAX, &pre);
        fprintf(f, "fire %d %d\n", nq, pre);
        for (fr = 0; fr < nq; ++fr) fprintf(f, "%.2f %.2f %.5f %.5f %08X\n", g_q[fr].x, g_q[fr].y, g_q[fr].u, g_q[fr].v, g_q[fr].c);
    }
    fclose(f);
    printf("wrote %s\n", p);
    sprintf(p, "%s\\pv_atlas.raw", dir);  // the fire atlas (SfAtlasTexel, 512 x 512 bytes), as FXX_FLAME is baked
    f = fopen(p, "wb");
    if (f) {
        int x, y;
        for (y = 0; y < SF_TEX; ++y)
            for (x = 0; x < SF_TEX; ++x) fputc((int)(SfAtlasTexel(x, y) * 255.0f + 0.5f), f);
        fclose(f);
        printf("wrote %s\n", p);
    }
}

// v3.58 PV358: Preview's and Filter Strength's ini words, the migration, v3.15's leftover
static void TestIni358(void)
{
    int v, k, i;
    for (i = 0; i < PVM_N; ++i) CHECK(PvParseMode(kPvModeName[i], &k) == i && k, "Preview %s reads", kPvModeName[i]);
    CHECK(PvParseMode("live", &k) == PVM_LIVE && k && PvParseMode("OFF", &k) == PVM_OFF && k && PvParseMode("1", &k) == PVM_STOCK && k,
          "case-blind, digits");
    CHECK(PvParseMode("On", &k) == PVM_STOCK && k && PvParseMode("on", &k) == PVM_STOCK && k && !strcmp(kPvModeName[PVM_STOCK], "Stock"),
          "v3.77 ON377: the screen word On reads as Stock; the ini word stays Stock");
    CHECK(PvParseMode("Scene", &k) == PVM_LIVE && !k && PvParseMode("", &k) == PVM_LIVE && !k && PvParseMode(NULL, &k) == PVM_LIVE && !k &&
          PvParseMode("3", &k) == PVM_LIVE && !k, "not a value: Live, flagged");
    CHECK(PvModeIni(NULL, NULL, &v) == PVI_MISSING && v == PVM_LIVE, "both missing: Live, added");
    CHECK(PvModeIni(NULL, "Scene", &v) == PVI_MIGRATE && v == PVM_LIVE, "v3.56's PreviewScene=Scene alone: migrated to Live");
    CHECK(PvModeIni(NULL, "Picture", &v) == PVI_MIGRATE && v == PVM_LIVE, "PreviewScene=Picture alone: Live too");
    CHECK(PvModeIni(NULL, "", &v) == PVI_MIGRATE && v == PVM_LIVE, "PreviewScene= (empty) alone: Live");
    CHECK(PvModeIni("Stock", "Scene", &v) == PVI_STALE && v == PVM_STOCK, "both: Preview decides, the old key goes");
    CHECK(PvModeIni("Off", NULL, &v) == PVI_OK && v == PVM_OFF, "Preview alone: read");
    CHECK(PvModeIni("Sometimes", NULL, &v) == PVI_BAD && v == PVM_LIVE, "Preview not a value: Live, rewritten");
    CHECK(PVM_DEFAULT == PVM_LIVE && !strcmp(kPvModeName[PVM_DEFAULT], "Live"), "the default is Live");
    for (i = 0; i < PVS_N; ++i) CHECK(PvParseFs(kPvFsName[i], &k) == i && k, "FilterStrength %s reads", kPvFsName[i]);
    CHECK(PVS_DEFAULT == PVS_HIGH && !strcmp(kPvFsName[PVS_DEFAULT], "High"), "the default is High (v3.16 - v3.57's strength)");
    CHECK(PvFsIni("Medium", NULL, &v) == PVF_LEGACY && v == PVS_HIGH, "v3.15's FilterStrength=Medium without the marker: High (the user's ini)");
    CHECK(PvFsIni("Low", "345", &v) == PVF_LEGACY && v == PVS_HIGH, "another marker: not ours, High");
    CHECK(PvFsIni("Low", PV_FS_MARK, &v) == PVF_OK && v == PVS_LOW, "with the marker: the value");
    CHECK(PvFsIni("Ultra", PV_FS_MARK, &v) == PVF_OK && v == PVS_ULTRA, "Ultra with the marker");
    CHECK(PvFsIni("Very High", PV_FS_MARK, &v) == PVF_BAD && v == PVS_HIGH, "not a value with the marker: High, rewritten");
    CHECK(PvFsIni(NULL, NULL, &v) == PVF_MISSING && v == PVS_HIGH && PvFsIni("", PV_FS_MARK, &v) == PVF_MISSING, "missing: High, added");
}
// v3.58 PV358: Filter Strength: High is the identity (byte for byte), Low / Medium mix, Ultra scales; Thermal / Spirit
static void TestStrength358(void)
{
    // the looks of screenfx.inc's kFxLook (mix, con, bri, px, vig, scan, mask, grain, flicker), by family
    static const PvFsLookV kL[] = {
        { PVT_CRT, -0.12f, 1.06f, 0.03f, 1.0f, 0.30f, 0.30f, 0.18f, 0, 0 }, { PVT_VIVID, -0.85f, 1.15f, 0, 1.0f, 0, 0, 0, 0, 0 },
        { PVT_TONE, 0.88f, 1.04f, 0.01f, 0, 0.30f, 0, 0, 0, 0 }, { PVT_TONE, 0.92f, 1.12f, 0.02f, 0, 0.62f, 0, 0, 0.08f /*v3.77.0: was 0.12f*/, 0.006f /*v3.77.0: was 0.035f*/ },
        { PVT_NV, 1, 1, 0, 2.5f, 0.40f, 0, 0, 0.22f, 0 }, { PVT_TONE, 1, 1.06f, 0.02f, 0, 0.30f, 0, 0, 0.12f, 0 },
        { PVT_THERMAL, 1, 1, 0, 0, 0, 0, 0, 0, 0 }, { PVT_GHOST, 1, 1, 0, 1.5f, 0, 0, 0, 0, 0 }, { PVT_OTHER, 0, 1, 0, 0, 0.45f, 0, 0, 0, 0 } };
    int i, v, r;
    for (i = 0; i < (int)(sizeof kL / sizeof kL[0]); ++i) {
        for (v = 0; v < PVS_N; ++v) {
            PvFsLookV L = kL[i];
            const int ch = PvFsLook(&L, v);
            if (v != PVS_ULTRA) CHECK(!ch && !memcmp(&L, &kL[i], sizeof L), "look %d at %s: untouched, byte for byte", i, kPvFsName[v]);
        }
        {
            PvFsLookV L = kL[i];
            const int ch = PvFsLook(&L, PVS_ULTRA);
            if (kL[i].fam == PVT_THERMAL || kL[i].fam == PVT_GHOST)
                CHECK(!ch && !memcmp(&L, &kL[i], sizeof L), "look %d (Thermal / Spirit Vision) at Ultra: as High", i);
            else {
                CHECK(ch && L.vig >= kL[i].vig && L.vig <= 1.0f && L.grain >= kL[i].grain && L.grain <= 1.0f && L.scan <= 1.0f && L.mask <= 1.0f,
                      "look %d at Ultra: the overlays stronger, at most 1", i);
                CHECK(fabsf(L.con - 1.0f) >= fabsf(kL[i].con - 1.0f) && fabsf(L.bri) >= fabsf(kL[i].bri) && fabsf(L.mix) >= fabsf(kL[i].mix) - 1e-6f &&
                      (L.fam != PVT_TONE || L.mix <= 1.0f), "look %d at Ultra: further from neutral (the tone's share at most 1)", i);
                CHECK(L.con > 0.0f && L.con < 2.0f && L.mix > -2.0f, "look %d at Ultra: in the shaders' range", i);
            }
        }
    }
    CHECK(PvFsMixAlpha(PVS_HIGH) == 0.0f && PvFsMixAlpha(PVS_ULTRA) == 0.0f && !PvFsNeedsCopy(PVS_HIGH, 1) && !PvFsNeedsCopy(PVS_ULTRA, 1),
          "High / Ultra: no copy, nothing laid back (High draws exactly v3.57's frame)");
    CHECK(fabsf(PvFsMixAlpha(PVS_LOW) - 0.65f) < 1e-6f && fabsf(PvFsMixAlpha(PVS_MEDIUM) - 0.35f) < 1e-6f, "Low lays 65 %%, Medium 35 %% of the plain picture back");
    CHECK(PvFsNeedsCopy(PVS_LOW, 1) && PvFsNeedsCopy(PVS_MEDIUM, 1) && !PvFsNeedsCopy(PVS_LOW, 0), "a copy only with a filter on");
    {   // v3.75 E3-04: three failures IN A ROW latch High; a success (or a device Reset) starts the count again
        int n = 0, i;
        for (i = 0; i < 2; ++i) n = PvFsFailStep(n, 0);
        CHECK(n == 2 && !PvFsLatched(n), "two failed copies do not latch");
        n = PvFsFailStep(n, 1);
        CHECK(n == 0, "a good copy resets the count");
        for (i = 0; i < 2; ++i) n = PvFsFailStep(n, 0);
        n = PvFsFailStep(n, 1);
        for (i = 0; i < 2; ++i) n = PvFsFailStep(n, 0);
        CHECK(!PvFsLatched(n), "2 + good + 2 failures over a session do not latch (was: 4 of a session)");
        n = PvFsFailStep(n, 0);
        CHECK(PvFsLatched(n), "three in a row latch");
    }
    CHECK(kPvFsK[PVS_HIGH] == 1.0f && kPvFsK[PVS_LOW] < kPvFsK[PVS_MEDIUM] && kPvFsK[PVS_MEDIUM] < 1.0f && kPvFsK[PVS_ULTRA] > 1.0f, "the strengths rise");
    for (r = 0; r < 12; ++r)
        for (v = 0; v < PVS_N; ++v) {
            const int want = v == PVS_ULTRA && r == 2;
            CHECK(PvFsConstK(PVT_VIVID, v, r) == want && PvFsConstK(PVT_NV, v, r) == (v == PVS_ULTRA && r == 4) && !PvFsConstK(PVT_THERMAL, v, r) &&
                  !PvFsConstK(PVT_TONE, v, r), "the constants scaled: Vivid c2 / Night Vision c4 at Ultra only (c%d, %s)", r, kPvFsName[v]);
        }
    {   // Low on Thermal: the hot body stays its colour (drawn after the mix), the world is 35 percent palette, 65 percent picture
        const float world = 0.2f, plain = 0.6f, a = PvFsMixAlpha(PVS_LOW), out = world * (1.0f - a) + plain * a;
        CHECK(fabsf(out - (0.35f * world + 0.65f * plain)) < 1e-5f, "the mix: SRCALPHA / INVSRCALPHA with the plain picture at 1 - k");
    }
}
// v3.58 PV358: the stock picture the installer places: the user's F7 picture (1280 x 720 32-bit) reads as F7's do
static void TestStockFile(void)
{
    static const char *const kAt[] = { "../../../preview_user_F7_2026-11-26_2338.dds", "../../../../preview_user_F7_2026-11-26_2338.dds",
                                         "../../preview_user_F7_2026-11-26_2338.dds",  // v3.58 merge: + merge358/test
                                         "../../../../v358_feedback/preview_user_F7_2026-11-26_2338.dds",  // v3.59 PV359: a v3.59 sandbox
                                         "../../../v358_feedback/preview_user_F7_2026-11-26_2338.dds",  // v3.61 MERGE: a merge tree (merge361\test)
                                         "../staging/v358_feedback/preview_user_F7_2026-11-26_2338.dds" };  // v3.59 PV359: the real tree
    FILE *f = NULL;
    unsigned char *buf;
    long n;
    int i;
    for (i = 0; i < (int)(sizeof kAt / sizeof kAt[0]) && !f; ++i) f = fopen(kAt[i], "rb");  // v3.58 merge: 3 places  // v3.59 PV359: 5
    if (!f) {
        printf("(the user's F7 picture is not beside this sandbox: its parse is not checked)\n");
        return;
    }
    fseek(f, 0, SEEK_END);
    n = ftell(f);
    fseek(f, 0, SEEK_SET);
    buf = (unsigned char *)malloc((size_t)n);
    CHECK(buf && fread(buf, 1, (size_t)n, f) == (size_t)n, "the stock picture reads (%ld bytes)", n);
    fclose(f);
    if (buf) {
        TpDds d;
        const char *why = TpDdsParse(buf, (size_t)n, &d);
        CHECK(!why && d.w == 1280 && d.h == 720 && d.fmt == TP_FMT_X8R8G8B8 && d.levels == 1 && n == 128 + 1280 * 720 * 4,
              "the user's F7 picture is a 1280 x 720 X8R8G8B8 DDS as F7 writes (%s; %ux%u, %ld bytes)", why ? why : "ok", d.w, d.h, n);
        CHECK(PvlPicStamp(buf, (size_t)n, NULL, NULL) == 0, "v3.59 PV359: the user's stock picture (v3.58's F7) has no stamp: its layers come with a new F7 shot");
        free(buf);
    }
}
// ---------------------------------------------------------------- v3.59 PV359: F7's layers, the picture layers, the Shadows page
static void TestF7Capture359(void)
{
    PvCapIn in = Cap();
    int why;
    in.capture = 0, in.f7 = 1;  // an F7 frame: play, not the capture frame
    CHECK(PvNeed(&in) == (PVL_HEAT | PVL_SPIRIT) && PvCollectMask(&in) == (PVL_HEAT | PVL_SPIRIT),
          "v3.59: an F7 frame in play needs and collects both layers (as a capture frame)");
    CHECK(PvCaptureMask(&in, 1, 1, 1, &why) == (PVL_HEAT | PVL_SPIRIT) && why == PVW_OK, "v3.59: F7's mask: both");
    in.heatLive = 1;
    CHECK(PvCollectMask(&in) == PVL_SPIRIT, "v3.59: F7 under a live Thermal: the live pass collects the bodies (never twice)");
    in.heatLive = 0, in.phase = 1;
    CHECK(PvNeed(&in) == 0 && !PvCaptureMask(&in, 1, 1, 1, &why) && why == PVW_NOTPLAY, "v3.59: F7 is play only (phase 0): a cut-scene frame takes none");
    in.phase = 2;
    CHECK(PvNeed(&in) == 0, "v3.59: F7 in a pause: none");
    in = Cap(), in.capture = 0, in.f7 = 0;
    CHECK(PvNeed(&in) == 0 && PvCollectMask(&in) == 0, "v3.59: an ordinary frame (no F7, no capture): nothing collected");
    in = Cap(), in.f7 = 1, in.capture = 0, in.on = 0;
    CHECK(!PvF7CanLayer(&in, &why) && why == PVW_OFF, "v3.59: PreviewLayers=0: F7 takes the picture at once, alone");
    in.on = 1, in.shOn = 0;
    CHECK(!PvF7CanLayer(&in, &why) && why == PVW_NOTARGETS, "v3.59: no device-reset hook: F7's picture alone");
    in.shOn = 1, in.fails = PV_FAILS_OFF;
    CHECK(!PvF7CanLayer(&in, &why) && why == PVW_FAILED, "v3.59: the layers off after failures: F7's picture alone");
    in.fails = 0, in.heatOk = in.edgesOk = 0;
    CHECK(!PvF7CanLayer(&in, &why) && why == PVW_EMPTY, "v3.59: no heat redraw and no Spirit Vision shaders: F7's picture alone");
    in.heatOk = 1, in.f7 = 0, in.capture = 1;
    CHECK(PvF7CanLayer(&in, &why) && why == PVW_OK, "v3.59: F7 can arm in play (the press frame's own capture flag does not matter)");
    CHECK(PvF7When(0, 5, 5) == PVF7_NONE && PvF7When(1, 5, 5) == PVF7_NOW && PvF7When(1, 5, 6) == PVF7_LATE &&
          PvF7When(1, 5, 9) == PVF7_LATE && PvF7When(1, 5, 4) == PVF7_LATE, "v3.59: an armed press is taken in its frame only");
}
static void TestPage359(void)
{
    PvPageIn p;
    memset(&p, 0, sizeof p);
    p.back = PVB_STOCKPIC, p.thermal = 1, p.picHeat = 1;
    CHECK(PvPageLayer(&p) == PVP_PIC_HEAT, "v3.59: the stock picture under Thermal with its heat file: the picture's heat layer");
    p.thermal = 0, p.spirit = 1;
    CHECK(PvPageLayer(&p) == PVP_NONE, "v3.59: Spirit Vision with only a heat file loaded: none");
    p.picSpirit = 1;
    CHECK(PvPageLayer(&p) == PVP_PIC_SPIRIT, "v3.59: Spirit Vision with its spirit file: the picture's spirit layer");
    p.back = PVB_PICTURE;
    CHECK(PvPageLayer(&p) == PVP_PIC_SPIRIT, "v3.59: PreviewImage (F7's picture) has its own layers too");
    p.spirit = 0;
    CHECK(PvPageLayer(&p) == PVP_NONE, "v3.59: CRT, Night Vision, Night Mono ...: no layer over the picture (no per-body parts)");
    p.back = PVB_PAUSE, p.thermal = 1, p.layersSeq = p.picSeq = 4;
    CHECK(PvPageLayer(&p) == PVP_NONE, "v3.59: a pause never uses the picture's files (its own layers only)");
    p.back = PVB_OFF;
    CHECK(PvPageLayer(&p) == PVP_NONE, "v3.59: Preview Off: none");
    CHECK(PvPicLayerWanted(PVB_STOCKPIC, 1, 0) == PVLK_HEAT && PvPicLayerWanted(PVB_PICTURE, 0, 1) == PVLK_SPIRIT &&
          !PvPicLayerWanted(PVB_STOCKPIC, 0, 0) && !PvPicLayerWanted(PVB_PAUSE, 1, 0) && !PvPicLayerWanted(PVB_SCENE, 0, 1) &&
          !PvPicLayerWanted(PVB_OFF, 1, 0) && !PvPicLayerWanted(PVB_STOCK, 1, 0), "v3.59: a file is asked only for a picture under Thermal / Spirit Vision");
    CHECK(kPvPage[PVP_PIC_HEAT] && kPvPage[PVP_PIC_SPIRIT] && kPvPage[PVP_N - 1][0], "v3.59: the layer names");
    // QA 11: the Shadows page by Preview
    CHECK(PvShPage(PVM_OFF, 0) == PVSH_NONE && PvShPage(PVM_OFF, 1) == PVSH_NONE, "v3.59: the Shadows page: Off none");
    CHECK(PvShPage(PVM_STOCK, 0) == PVSH_STILL && PvShPage(PVM_STOCK, 1) == PVSH_STILL,
          "v3.59: Stock: the still picture alone, also over a paused game with its shadow");
    CHECK(PvShPage(PVM_LIVE, 0) == PVSH_STILL, "v3.59 (the session): Live at the title menu / a pause without its shadow: the still picture alone");
    CHECK(PvShPage(PVM_LIVE, 1) == PVSH_SPLIT, "v3.59: the split demonstration only over a live paused game's own shadow (Live)");
}
// a test picture of layer pixels: black with bodies (rects) and a soft edge, a lone black pixel inside, a last lit pixel
static void LayerPix(PvlU32 *px, PvlU32 w, PvlU32 h, unsigned seed)
{
    PvlU32 x, y;
    for (y = 0; y < h; ++y)
        for (x = 0; x < w; ++x) {
            PvlU32 v = 0xFF000000u;
            if (x > w / 3 && x < w / 3 + w / 10 && y > h / 4 && y < h - h / 6) v = 0xFF000000u | (((x * 7 + y * 3 + seed) & 0xFF) << 16) | 0x2000u | (y & 0xFF);
            if (x == w / 3 + 3 && y == h / 2) v = 0xFF000000u;  // a lone black pixel inside a body
            if (x > 2 * w / 3 && x < 2 * w / 3 + 4 && (y & 7) == 1) v = 0x00010101u;  // dim and with alpha 0: stored as lit
            px[y * w + x] = v;
        }
    px[w * h - 1] = 0xFF00FF00u;
}
static int LayerSame(const PvlU32 *a, const unsigned char *out, PvlU32 w, PvlU32 h, int pitch)
{
    PvlU32 x, y, v;
    for (y = 0; y < h; ++y)
        for (x = 0; x < w; ++x) {
            memcpy(&v, out + (size_t)y * pitch + x * 4, 4);
            if (v != (a[y * w + x] | 0xFF000000u)) return 0;
        }
    return 1;
}
static void TestLayerFile359(void)
{
    const PvlU32 w = 1280, h = 720, stamp = 0x1234ABCDu;
    PvlU32 *px = (PvlU32 *)malloc((size_t)w * h * 4), lit = 0, x;
    const size_t cap = PvlMaxBytes(w, h);
    unsigned char *f = (unsigned char *)malloc(cap), *out = (unsigned char *)malloc((size_t)(w + 8) * h * 4), hdr[128];
    size_t n, n2;
    char p[260];
    if (!px || !f || !out) {
        CHECK(0, "memory");
        return;
    }
    CHECK(PvlCrc32((const unsigned char *)"123456789", 9) == 0xCBF43926u, "v3.59: CRC-32 as zlib's (check value)");
    LayerPix(px, w, h, 1);
    n = PvlEncode(px, w, h, PVLK_HEAT, stamp, f, cap, &lit);
    CHECK(n > PVL_HDR && n < (size_t)w * h * 4 / 4, "v3.59: a sparse heat layer is small (%u bytes of %u raw)", (unsigned)n, w * h * 4);
    CHECK(lit > 0 && lit < w * h / 5, "v3.59: the lit pixels counted (%u)", lit);
    CHECK(PvlCheck(f, n, PVLK_HEAT, w, h, stamp) == PVLR_OK, "v3.59: the file checks");
    CHECK(PvlDecode(f, n, out, (int)(w + 8) * 4) && LayerSame(px, out, w, h, (int)(w + 8) * 4), "v3.59: lossless (decoded with a wider pitch)");
    CHECK(PvlCheck(f, n, PVLK_SPIRIT, w, h, stamp) == PVLR_KIND, "v3.59: the other layer's file: refused");
    CHECK(PvlCheck(f, n, PVLK_HEAT, 1280, 704, stamp) == PVLR_SIZE, "v3.59: not the picture's size: refused");
    CHECK(PvlCheck(f, n, PVLK_HEAT, w, h, 0) == PVLR_NOSTAMP, "v3.59: a picture without a stamp (before v3.59): refused");
    CHECK(PvlCheck(f, n, PVLK_HEAT, w, h, stamp + 1) == PVLR_STAMP, "v3.59: another F7 shot's layer: refused");
    CHECK(PvlCheck(f, n - 4, PVLK_HEAT, w, h, stamp) == PVLR_DATA, "v3.59: truncated: refused");
    CHECK(PvlCheck(f, 20, PVLK_HEAT, w, h, stamp) == PVLR_HEADER && PvlCheck(NULL, 0, PVLK_HEAT, w, h, stamp) == PVLR_HEADER,
          "v3.59: shorter than the header: refused");
    f[PVL_HDR + 9] ^= 0x40;
    CHECK(PvlCheck(f, n, PVLK_HEAT, w, h, stamp) == PVLR_CRC, "v3.59: a changed byte: the CRC refuses it");
    f[PVL_HDR + 9] ^= 0x40;
    f[0] = 'X';
    CHECK(PvlCheck(f, n, PVLK_HEAT, w, h, stamp) == PVLR_HEADER, "v3.59: not our magic: refused");
    f[0] = 'P';
    {   // runs past the end, with a matching CRC: the walk refuses them (the decoder is never run on them)
        unsigned char *g = (unsigned char *)malloc(n);
        if (g) {
            memcpy(g, f, n);
            PvlWr32(g + PVL_HDR, w * h);  // the first run alone covers the picture, then more pairs follow
            PvlWr32(g + 28, PvlCrc32(g + PVL_HDR, (size_t)(n - PVL_HDR)));
            CHECK(PvlCheck(g, n, PVLK_HEAT, w, h, stamp) == PVLR_DATA, "v3.59: runs past the picture: refused");
            PvlWr32(g + PVL_HDR, 0), PvlWr32(g + PVL_HDR + 4, 0);  // an empty pair
            PvlWr32(g + 28, PvlCrc32(g + PVL_HDR, (size_t)(n - PVL_HDR)));
            CHECK(PvlCheck(g, n, PVLK_HEAT, w, h, stamp) == PVLR_DATA, "v3.59: an empty pair: refused (no endless walk)");
            PvlWr32(g + 12, 4000), PvlWr32(g + 16, 4000);
            CHECK(PvlCheck(g, n, PVLK_HEAT, 4000, 4000, stamp) == PVLR_HEADER, "v3.59: over %u pixels: refused", PVL_MAX_PIX);
            free(g);
        }
    }
    for (x = 0; x < w * h; ++x) px[x] = 0xFF000000u;  // all black: one pair
    n2 = PvlEncode(px, w, h, PVLK_SPIRIT, stamp, f, cap, &lit);
    CHECK(n2 == PVL_HDR + 8 && lit == 0 && PvlCheck(f, n2, PVLK_SPIRIT, w, h, stamp) == PVLR_OK && PvlDecode(f, n2, out, (int)w * 4) &&
          LayerSame(px, out, w, h, (int)w * 4), "v3.59: an all-black layer: one run, 40 bytes");
    for (x = 0; x < w * h; ++x) px[x] = (x & 1) ? 0xFF000000u : 0xFF102030u;  // the worst case: lone blacks between lit pixels
    n2 = PvlEncode(px, w, h, PVLK_SPIRIT, stamp, f, cap, &lit);
    CHECK(n2 > 0 && n2 <= cap && n2 <= PVL_HDR + (size_t)w * h * 4 + 16 && PvlCheck(f, n2, PVLK_SPIRIT, w, h, stamp) == PVLR_OK &&
          PvlDecode(f, n2, out, (int)w * 4) && LayerSame(px, out, w, h, (int)w * 4), "v3.59: alternating pixels fit the raw size + 16 (%u)", (unsigned)n2);
    for (x = 0; x < w * h; ++x) px[x] = (x % 3) ? 0xFF000000u : 0xFF405060u;  // pairs of blacks: many short pairs
    n2 = PvlEncode(px, w, h, PVLK_HEAT, stamp, f, cap, &lit);
    CHECK(n2 > 0 && n2 <= PVL_HDR + (size_t)w * h * 4 + 16 && PvlCheck(f, n2, PVLK_HEAT, w, h, stamp) == PVLR_OK &&
          PvlDecode(f, n2, out, (int)w * 4) && LayerSame(px, out, w, h, (int)w * 4), "v3.59: one lit, two black: within the bound (%u)", (unsigned)n2);
    px[w * h - 1] = 0xFF000000u, px[w * h - 2] = 0xFF777777u;  // a lone black last pixel
    n2 = PvlEncode(px, w, h, PVLK_HEAT, stamp, f, cap, &lit);
    CHECK(n2 > 0 && PvlCheck(f, n2, PVLK_HEAT, w, h, stamp) == PVLR_OK && PvlDecode(f, n2, out, (int)w * 4) && LayerSame(px, out, w, h, (int)w * 4),
          "v3.59: a lone black last pixel");
    CHECK(!PvlEncode(px, w, h, PVLK_HEAT, stamp, f, cap - 1, &lit), "v3.59: a buffer under PvlMaxBytes is refused, never overrun");
    CHECK(!PvlEncode(px, 8, 8, PVLK_HEAT, stamp, f, cap, &lit) && !PvlEncode(px, w, h, 4, stamp, f, cap, &lit) &&  // v3.61 PV361: 3 is the cold layer now
          !PvlEncode(px, w, h, 0, stamp, f, cap, &lit), "v3.59: too small / a bad kind: refused");
    // the picture's stamp in its DDS header (FxPrevWrite) and the paths
    memset(hdr, 0, sizeof hdr);
    memcpy(hdr, "DDS ", 4), PvlWr32(hdr + 4, 124), PvlWr32(hdr + 12, h), PvlWr32(hdr + 16, w);
    {
        PvlU32 sw = 0, sh = 0;
        CHECK(PvlPicStamp(hdr, 128, &sw, &sh) == 0 && sw == w && sh == h, "v3.59: a picture before v3.59: no stamp");
        PvlPicTag(hdr, stamp);
        CHECK(PvlPicStamp(hdr, 128, &sw, &sh) == stamp && PvlRd32(hdr + 32) == PVL_PIC_TAG, "v3.59: F7's picture carries its stamp");
        CHECK(PvlPicStamp(hdr, 100, &sw, &sh) == 0 && PvlPicStamp(NULL, 128, &sw, &sh) == 0, "v3.59: a short header: no stamp");
    }
    CHECK(PvlPath("D:\\Games\\SH4\\SH4Refined_preview_stock.dds", PVLK_HEAT, p, sizeof p) && !strcmp(p, "D:\\Games\\SH4\\SH4Refined_preview_stock.heat"),
          "v3.59: the stock picture's heat file (%s)", p);
    CHECK(PvlPath("D:\\Games\\SH4\\preview.DDS", PVLK_SPIRIT, p, sizeof p) && !strcmp(p, "D:\\Games\\SH4\\preview.spirit"), "v3.59: .DDS any case (%s)", p);
    CHECK(PvlPath("C:\\a.b\\pic", PVLK_HEAT, p, sizeof p) && !strcmp(p, "C:\\a.b\\pic.heat"), "v3.59: no extension: appended (%s)", p);
    CHECK(PvlPath("C:\\x\\pic.png", PVLK_HEAT, p, sizeof p) && !strcmp(p, "C:\\x\\pic.png.heat"), "v3.59: another extension kept (%s)", p);
    CHECK(!PvlPath("C:\\x\\pic.dds", PVLK_HEAT, p, 12) && !PvlPath("", PVLK_HEAT, p, sizeof p) && !PvlPath("a.dds", 0, p, sizeof p),
          "v3.59: too long / empty / no kind: refused");
    free(px), free(f), free(out);
}
// v3.59 PV359: a sample F7 set (picture + both layers) for tools\pvlayer_check.py (build_pv_test.cmd runs it)
static void WriteSample359(const char *dir)
{
    const PvlU32 w = 320, h = 180, stamp = 0x0BADF00Du;
    static PvlU32 px[320 * 180], dds[32];
    static unsigned char f[32 + 320 * 180 * 4 + 16];
    char p[300];
    FILE *o;
    size_t n;
    int k;
    memset(dds, 0, sizeof dds);
    dds[0] = 0x20534444u, dds[1] = 124, dds[2] = 0x100F, dds[3] = h, dds[4] = w, dds[5] = w * 4, dds[19] = 32, dds[20] = 0x40, dds[22] = 32;
    dds[23] = 0x00FF0000u, dds[24] = 0x0000FF00u, dds[25] = 0x000000FFu, dds[27] = 0x1000;
    PvlPicTag((unsigned char *)dds, stamp);
    sprintf(p, "%s/pv359_sample.dds", dir);
    if ((o = fopen(p, "wb")) != NULL) {
        for (k = 0; k < (int)(w * h); ++k) px[k] = 0xFF404040u;
        fwrite(dds, 4, 32, o), fwrite(px, 4, w * h, o), fclose(o);
    }
    for (k = 1; k <= 2; ++k) {
        LayerPix(px, w, h, (unsigned)k);
        n = PvlEncode(px, w, h, (PvlU32)k, stamp, f, sizeof f, NULL);
        sprintf(p, "%s/pv359_sample.%s", dir, kPvlKind[k]);
        if (n && (o = fopen(p, "wb")) != NULL) fwrite(f, 1, n, o), fclose(o);
        CHECK(n > 0, "v3.59: the sample %s layer written", kPvlKind[k]);
    }
}
// ---------------------------------------------------------------- v3.60 PV360: the user's own set (pvmine_sim.h)
static void MineHdr(unsigned char *hdr, PvlU32 w, PvlU32 h, PvlU32 stamp)  // F7's header (FxPrevWrite), stamp 0 = none
{
    PvlU32 d[32];
    memset(d, 0, sizeof d);
    d[0] = 0x20534444u, d[1] = 124, d[2] = 0x100F, d[3] = h, d[4] = w, d[5] = w * 4, d[19] = 32, d[20] = 0x40, d[22] = 32;
    d[23] = 0x00FF0000u, d[24] = 0x0000FF00u, d[25] = 0x000000FFu, d[27] = 0x1000;
    memcpy(hdr, d, 128);
    if (stamp) PvlPicTag(hdr, stamp);
}
static void TestPicCheck360(void)
{
    unsigned char hdr[128], bad[128];
    PvlU32 w, h, st;
    const unsigned long long full = 128ull + 1280ull * 720ull * 4ull;
    MineHdr(hdr, 1280, 720, 0xFA26AE47u);
    CHECK(PvmPicCheck(hdr, 128, full, &w, &h, &st) == PVMH_OK && w == 1280 && h == 720 && st == 0xFA26AE47u, "v3.60: F7's picture: usable, its size and stamp");
    CHECK(PvmPicCheck(hdr, 128, full - 4, &w, &h, &st) == PVMH_TRUNC && !w && !st, "v3.60: F7's picture cut short (a crash while it was written): refused");
    CHECK(PvmPicCheck(hdr, 128, full + 4, NULL, NULL, NULL) == PVMH_TRUNC, "v3.60: a stamped picture of another size than its header: refused");
    CHECK(PvmPicCheck(hdr, 100, full, NULL, NULL, NULL) == PVMH_SHORT && PvmPicCheck(hdr, 128, 100, NULL, NULL, NULL) == PVMH_SHORT &&
          PvmPicCheck(NULL, 128, full, NULL, NULL, NULL) == PVMH_SHORT, "v3.60: shorter than a header: refused");
    memcpy(bad, hdr, 128), bad[0] = 'X';
    CHECK(PvmPicCheck(bad, 128, full, NULL, NULL, NULL) == PVMH_HEADER, "v3.60: not \"DDS \": refused");
    memcpy(bad, hdr, 128), bad[4] = 100;
    CHECK(PvmPicCheck(bad, 128, full, NULL, NULL, NULL) == PVMH_HEADER, "v3.60: a header size not 124: refused");
    MineHdr(bad, 8, 720, 0x1u);
    CHECK(PvmPicCheck(bad, 128, 128ull + 8ull * 720ull * 4ull, NULL, NULL, NULL) == PVMH_HEADER, "v3.60: a side under 16: refused");
    MineHdr(bad, 9000, 16, 0x1u);
    CHECK(PvmPicCheck(bad, 128, 128ull + 9000ull * 16ull * 4ull, NULL, NULL, NULL) == PVMH_HEADER, "v3.60: a side over 8192: refused");
    MineHdr(bad, 1280, 720, 0);  // (a DDS the user placed: no stamp; any format at least DXT1's size)
    CHECK(PvmPicCheck(bad, 128, 128ull + 1280ull * 720ull / 2ull, &w, &h, &st) == PVMH_OK && !st && w == 1280,
          "v3.60: a picture without a stamp (placed by hand, DXT1's size): usable, no stamp (its layers cannot match)");
    CHECK(PvmPicCheck(bad, 128, 128ull + 1000ull, NULL, NULL, NULL) == PVMH_TRUNC, "v3.60: a picture without a stamp, too small for its size: refused");
    for (w = 0; w < PVMH_N; ++w) CHECK(kPvmWhy[w] && kPvmWhy[w][0], "v3.60: a reason text %u", w);
}
static void TestPick360(void)
{
    PvStockIn in;
    int m;
    in.mine = PVMH_OK, in.mineBad = 0, in.shipped = 1;
    CHECK(PvStockPick(&in) == PVK_MINE, "v3.60: your set usable: yours (over the shipped one)");
    in.shipped = 0;
    CHECK(PvStockPick(&in) == PVK_MINE, "v3.60: your set without a shipped picture: yours");
    in.shipped = 1, in.mineBad = 1;
    CHECK(PvStockPick(&in) == PVK_SHIPPED, "v3.60: your picture failed to load this session: the shipped one");
    in.mineBad = 0, in.mine = PVMH_MISSING;
    CHECK(PvStockPick(&in) == PVK_SHIPPED, "v3.60: no set (or its layers alone, partial): the shipped one");
    in.shipped = 0;
    CHECK(PvStockPick(&in) == PVK_NONE, "v3.60: neither: none (SH4 Refined's scene)");
    for (m = PVMH_SHORT; m < PVMH_N; ++m) {
        in.mine = m, in.shipped = 1;
        CHECK(PvStockPick(&in) == PVK_SHIPPED, "v3.60: your picture %s: the shipped one", kPvmWhy[m]);
    }
    for (m = 0; m < PVK_N; ++m) CHECK(kPvkName[m] && kPvkName[m][0], "v3.60: a kind name %d", m);
    // a stale set: the picture is yours, a layer of another shot is refused by the layer check (the picture still shows)
    {
        static PvlU32 px[64 * 32];
        static unsigned char f[32 + 64 * 32 * 4 + 16];
        size_t n;
        memset(px, 0, sizeof px), px[100] = 0xFFFF8040u;
        n = PvlEncode(px, 64, 32, PVLK_HEAT, 0x1111u, f, sizeof f, NULL);
        CHECK(n && PvlCheck(f, n, PVLK_HEAT, 64, 32, 0x2222u) == PVLR_STAMP && PvlCheck(f, n, PVLK_HEAT, 64, 32, 0x1111u) == PVLR_OK,
              "v3.60: another shot's layer beside your picture: refused (stale), its own fits");
    }
}
static void TestMigrate360(void)
{
    PvMigIn in;
    int r;
    memset(&in, 0, sizeof in);
    in.iniOk = 1, in.prevPic = PVMH_OK, in.stamp = 0xFA26AE47u, in.heatOk = in.spiritOk = 1;
    CHECK(PvMigrate(&in) == PVMG_COPY && PvMigMarks(PVMG_COPY), "v3.60: v3.59's F7 set (stamped, both layers): copied, then marked");
    in.spiritOk = 0;
    CHECK(PvMigrate(&in) == PVMG_COPY, "v3.60: one fitting layer is enough");
    in.heatOk = 0;
    CHECK(PvMigrate(&in) == PVMG_NONE && PvMigMarks(PVMG_NONE), "v3.60: no fitting layer (the first-pause capture's picture): nothing, marked");
    in.heatOk = 1, in.stamp = 0;
    CHECK(PvMigrate(&in) == PVMG_NONE, "v3.60: no stamp (v3.58's picture): nothing");
    in.stamp = 7, in.prevPic = PVMH_MISSING;
    CHECK(PvMigrate(&in) == PVMG_NONE, "v3.60: no PreviewImage: nothing");
    in.prevPic = PVMH_TRUNC;
    CHECK(PvMigrate(&in) == PVMG_NONE, "v3.60: a damaged PreviewImage: nothing");
    in.prevPic = PVMH_OK, in.reserved = 1;
    CHECK(PvMigrate(&in) == PVMG_NONE, "v3.60: PreviewImage is one of the preview's own files: nothing");
    in.reserved = 0, in.mineAny = 1;
    CHECK(PvMigrate(&in) == PVMG_HAVE && PvMigMarks(PVMG_HAVE), "v3.60: a set of yours already (even a part of one): never overwritten, marked");
    in.mineAny = 0, in.iniOk = 0;
    CHECK(PvMigrate(&in) == PVMG_WAIT && !PvMigMarks(PVMG_WAIT), "v3.60: the ini cannot be written: nothing now, again at the next start");
    in.iniOk = 1, in.marked = 1;
    CHECK(PvMigrate(&in) == PVMG_DONE && !PvMigMarks(PVMG_DONE), "v3.60: marked: never again (a hold's removal is not undone)");
    in.iniOk = 0;
    CHECK(PvMigrate(&in) == PVMG_DONE, "v3.60: marked wins over everything");
    // once: the sequence of starts (copy -> marked -> done; the user then removes the set by a hold: still done)
    memset(&in, 0, sizeof in);
    in.iniOk = 1, in.prevPic = PVMH_OK, in.stamp = 0x5u, in.heatOk = 1;
    r = PvMigrate(&in);
    in.marked = PvMigMarks(r), in.mineAny = r == PVMG_COPY;
    CHECK(r == PVMG_COPY && PvMigrate(&in) == PVMG_DONE, "v3.60: the second start: done");
    in.mineAny = 0;
    CHECK(PvMigrate(&in) == PVMG_DONE, "v3.60: after a hold removed the set: still done (no copy again)");
    for (r = 0; r < PVMG_N; ++r) CHECK(kPvmgWhy[r] && kPvmgWhy[r][0], "v3.60: a migration text %d", r);
}
static void TestHold360(void)
{
    PvKeySt s;
    memset(&s, 0, sizeof s);
    CHECK(PvKeyStep(&s, 0, 0, 100) == PVKA_NONE, "v3.60: nothing held, nothing waits");
    // a tap: press, the shot the frame after, let go
    PvKeyPress(&s, 1000);
    CHECK(PvKeyStep(&s, 1, 0, 1008) == PVKA_NONE, "v3.60: held, no shot yet");
    CHECK(PvKeyStep(&s, 1, 1, 1016) == PVKA_NONE, "v3.60: the shot waits while held");
    CHECK(PvKeyStep(&s, 0, 1, 1150) == PVKA_COMMIT && !s.held, "v3.60: let go: in place");
    CHECK(PvKeyStep(&s, 0, 0, 1160) == PVKA_NONE, "v3.60: then nothing");
    // a tap faster than the shot (let go before the armed frame): the shot is put in place when it comes
    PvKeyPress(&s, 2000);
    CHECK(PvKeyStep(&s, 0, 0, 2005) == PVKA_NONE && !s.held, "v3.60: let go before the shot: nothing yet");
    CHECK(PvKeyStep(&s, 0, 1, 2012) == PVKA_COMMIT, "v3.60: the shot after a quick release: in place at once");
    // held 2 s: the set goes aside, the shot is dropped, letting go does nothing more
    PvKeyPress(&s, 5000);
    CHECK(PvKeyStep(&s, 1, 1, 5000 + PV_HOLD_MS - 1) == PVKA_NONE, "v3.60: 1 ms short of the hold: nothing");
    CHECK(PvKeyStep(&s, 1, 1, 5000 + PV_HOLD_MS) == PVKA_CLEAR && s.done, "v3.60: held 2 s: back to the shipped picture (the caller drops the shot)");
    CHECK(PvKeyStep(&s, 1, 0, 9000) == PVKA_NONE, "v3.60: still held after the hold: once only");
    CHECK(PvKeyStep(&s, 1, 1, 9010) == PVKA_DISCARD, "v3.60: a shot that lands after the hold: dropped");
    CHECK(PvKeyStep(&s, 0, 0, 9100) == PVKA_NONE && !s.held && !s.done, "v3.60: let go after the hold: nothing saved");
    PvKeyPress(&s, 9200);
    CHECK(PvKeyStep(&s, 1, 1, 9210) == PVKA_NONE && PvKeyStep(&s, 1, 1, 9200 + PV_HOLD_MS) == PVKA_CLEAR &&
          PvKeyStep(&s, 0, 1, 9200 + PV_HOLD_MS + 5) == PVKA_DISCARD, "v3.60: a shot still waiting when let go after the hold: dropped");
    // the tick count wraps (49.7 days of uptime)
    PvKeyPress(&s, 0xFFFFFF00u);
    CHECK(PvKeyStep(&s, 1, 0, 0x00000010u) == PVKA_NONE, "v3.60: across the wrap, 0.27 s: nothing");
    CHECK(PvKeyStep(&s, 1, 0, 0xFFFFFF00u + PV_HOLD_MS) == PVKA_CLEAR, "v3.60: across the wrap, 2 s: the hold");
    // the window loses the front while held: counts as let go (the caller passes down 0)
    PvKeyPress(&s, 20000);
    CHECK(PvKeyStep(&s, 1, 1, 20010) == PVKA_NONE && PvKeyStep(&s, 0, 1, 20400) == PVKA_COMMIT, "v3.60: focus lost while held: saved");
}
// v3.60 PV360: the user's own v3.59 F7 set (the play copies) passes the migration's checks
static unsigned char *ReadAll(const char *p, long *n)
{
    FILE *f = fopen(p, "rb");
    unsigned char *b = NULL;
    *n = 0;
    if (!f) return NULL;
    fseek(f, 0, SEEK_END), *n = ftell(f), fseek(f, 0, SEEK_SET);
    if (*n > 0 && (b = (unsigned char *)malloc((size_t)*n)) != NULL && fread(b, 1, (size_t)*n, f) != (size_t)*n) free(b), b = NULL;
    fclose(f);
    return b;
}
static void TestUserSet360(void)
{
    static const char *const kAt[] = { "../../../play/", "../../play/", "../staging/v360_feedback/play/" };  // (sandbox, merge, real tree)
    char p[300];
    unsigned char *pic = NULL, *lay;
    long n = 0, ln;
    int i, k;
    PvlU32 w, h, st;
    PvMigIn in;
    for (i = 0; i < (int)(sizeof kAt / sizeof kAt[0]) && !pic; ++i) {
        sprintf(p, "%spreview.dds", kAt[i]);
        pic = ReadAll(p, &n);
    }
    if (!pic) {
        printf("(the user's v3.59 F7 set is not beside this tree: its migration is not checked)\n");
        return;
    }
    --i;
    memset(&in, 0, sizeof in);
    in.iniOk = 1;
    in.prevPic = PvmPicCheck(pic, (size_t)n, (unsigned long long)n, &w, &h, &st);
    in.stamp = st;
    CHECK(in.prevPic == PVMH_OK && w == 1280 && h == 720 && st == 0xFA26AE47u, "v3.60: the user's preview.dds of 10:04: usable, stamp FA26AE47 (%08X)", st);
    for (k = PVLK_HEAT; k <= PVLK_SPIRIT; ++k) {
        sprintf(p, "%spreview.%s", kAt[i], kPvlKind[k]);
        lay = ReadAll(p, &ln);
        CHECK(lay && PvlCheck(lay, (size_t)ln, (PvlU32)k, w, h, st) == PVLR_OK, "v3.60: the user's preview.%s fits its picture", kPvlKind[k]);
        if (k == PVLK_HEAT) in.heatOk = lay && PvlCheck(lay, (size_t)ln, (PvlU32)k, w, h, st) == PVLR_OK;
        else in.spiritOk = lay && PvlCheck(lay, (size_t)ln, (PvlU32)k, w, h, st) == PVLR_OK;
        if (lay) free(lay);
    }
    CHECK(PvMigrate(&in) == PVMG_COPY, "v3.60: the user's set is copied once to " PV_MINE_FILE);
    sprintf(p, "%sSH4Refined_preview_stock.dds", kAt[i]);
    free(pic);
    if ((pic = ReadAll(p, &n)) != NULL) {
        CHECK(PvmPicCheck(pic, (size_t)n, (unsigned long long)n, &w, &h, &st) == PVMH_OK && !st, "v3.60: the shipped picture: usable, no stamp");
        free(pic);
    }
}
// ---------------------------------------------------------------- v3.61 PV361: the cold layer (pvcold_sim.h), F7's shadows
static PvlU32 Bg361(int x, int y) { return 0xFF000000u | (PvlU32)(60 + x / 8) << 16 | (PvlU32)(50 + y / 6) << 8 | (PvlU32)(40 + (x + y) / 16); }
static int Ch(PvlU32 p, int s) { return (int)(p >> s & 0xFFu); }
static void TestCold361(void)
{
    enum { W = 320, H = 180 };
    static PvlU32 pic[W * H], ghost[W * H], out[W * H], dec[W * H];
    static unsigned char mask[W * H], tmp[W * H], f[32 + W * H * 4 + 16];
    size_t masked, n, i;
    int x, y, worst = 0, inside = 1, keep = 1, noblack = 1, a0 = 1, a1 = 1;
    char p[260];
    // a picture: a smooth background with a ghost (two parts 4 px apart, a hole in one) drawn darker and patterned on it
    for (y = 0; y < H; ++y)
        for (x = 0; x < W; ++x) {
            const int part1 = x >= 100 && x < 130 && y >= 40 && y < 140, part2 = x >= 134 && x < 150 && y >= 60 && y < 120;
            const int hole = x >= 112 && x < 116 && y >= 80 && y < 84;
            pic[y * W + x] = Bg361(x, y);
            ghost[y * W + x] = 0xFF000000u;
            if ((part1 && !hole) || part2) {
                pic[y * W + x] = 0xFF000000u | (PvlU32)((x * 13 + y * 7) & 0x3F);  // the ghost's own dark, patterned pixels
                ghost[y * W + x] = 0xFF000000u | (PvlU32)(40 + (x & 0x3F)) << 16 | 0x0A0A;  // its glow: never under PVC_LIT
            }
        }
    masked = PvcMask(ghost, W, H, mask, tmp);
    CHECK(mask[82 * W + 113] && mask[90 * W + 131], "v3.61: the mask closes a 4 px hole and the 4 px gap between the ghost's parts");
    CHECK(mask[(40 - PVC_EDGE) * W + 100 - PVC_EDGE] && !mask[(39 - PVC_EDGE) * W + 99 - PVC_EDGE] && mask[90 * W + 149 + PVC_EDGE] &&
          !mask[90 * W + 150 + PVC_EDGE] && !mask[30 * W + 50], "v3.61: grown by %d px around the ghost, not more", PVC_EDGE);
    CHECK(masked > 30 * 100 + 16 * 60 && masked < (50 + 2 * PVC_EDGE) * (100 + 2 * PVC_EDGE), "v3.61: the masked count (%u)", (unsigned)masked);
    CHECK(PvcMake(pic, ghost, W, H, out, &masked) && masked > 0, "v3.61: made");
    for (i = 0; i < (size_t)W * H; ++i) {
        const int m = mask[i] != 0;
        if (!m && out[i]) keep = 0;
        if (m && !out[i]) inside = 0;
        if (m && !(out[i] & 0xFFFFFFu)) noblack = 0;
        if (m) {
            const PvlU32 b = Bg361((int)(i % W), (int)(i / W));
            int s, d;
            for (s = 0; s <= 16; s += 8)
                if ((d = abs(Ch(out[i], s) - Ch(b, s))) > worst) worst = d;
        }
    }
    CHECK(keep && inside && noblack, "v3.61: every masked pixel replaced (never black), every other one kept (0)");
    CHECK(worst <= 6, "v3.61: the fill follows the background around the ghost (worst channel off by %d of 255)", worst);
    // the file: kind 3, its runs transparent when decoded for the page
    n = PvlEncode(out, W, H, PVLK_COLD, 0x5EEDu, f, sizeof f, NULL);
    CHECK(n > 0 && PvlCheck(f, n, PVLK_COLD, W, H, 0x5EEDu) == PVLR_OK && PvlCheck(f, n, PVLK_HEAT, W, H, 0x5EEDu) == PVLR_KIND,
          "v3.61: the cold file checks as kind 3 (and is refused as a heat layer)");
    CHECK(PvlDecodeEx(f, n, (unsigned char *)dec, W * 4, 0u), "v3.61: decoded with transparent runs");
    for (i = 0; i < (size_t)W * H; ++i) {
        if (mask[i] && dec[i] != ((out[i] & 0xFFFFFFu) | 0xFF000000u)) a1 = 0;
        if (!mask[i] && dec[i] != 0u) a0 = 0;
    }
    CHECK(a0 && a1, "v3.61: the page's texture: opaque fill where the ghost was, alpha 0 elsewhere (the picture shows)");
    CHECK(PvlPath("D:\\SH4\\SH4Refined_preview_stock.dds", PVLK_COLD, p, sizeof p) && !strcmp(p, "D:\\SH4\\SH4Refined_preview_stock.cold"),
          "v3.61: the cold file's name (%s)", p);
    CHECK(PvlKindOk(PVLK_COLD) && !PvlKindOk(0) && !PvlKindOk(4) && !strcmp(kPvlKind[PVLK_COLD], "cold") && PVL_SET_N == 5, "v3.61: kinds");  // v3.86 PV: + depth (was 4)
    CHECK(PvlFileKind(PVLK_DEPTH) && !PvlFileKind(5) && !strcmp(kPvlKind[PVLK_DEPTH], "depth") && PVLK_N == PVL_SET_N &&
          PvlPath("D:\\SH4\\SH4Refined_preview_stock.dds", PVLK_DEPTH, p, sizeof p) && !strcmp(p, "D:\\SH4\\SH4Refined_preview_stock.depth") &&
          PvlCheck(f, n, PVLK_DEPTH, W, H, 0x5EEDu) == PVLR_KIND, "v3.86: the depth file of a set (%s); not read as a BGRX layer", p);
    // no ghost: nothing replaced; a ghost over the whole picture: mid grey (no side to sample), never black
    for (i = 0; i < (size_t)W * H; ++i) ghost[i] = 0xFF000000u | (PVC_LIT - 1);
    CHECK(PvcMake(pic, ghost, W, H, out, &masked) && masked == 0, "v3.61: a frame without a ghost pixel (all under PVC_LIT): nothing to fill");
    for (i = 0, keep = 1; i < (size_t)W * H; ++i) keep &= out[i] == 0;
    CHECK(keep, "v3.61: ... and the layer is empty");
    for (i = 0; i < (size_t)W * H; ++i) ghost[i] = 0xFFFFFFFFu;
    CHECK(PvcMake(pic, ghost, W, H, out, &masked) && masked == (size_t)W * H && out[0] == 0x808080u, "v3.61: all ghost: mid grey");
    CHECK(PvcPix(0, 0, 0) == 0x010101u && PvcPix(300, -4, 12.4f) == 0xFF000Cu, "v3.61: a black fill is stored as 010101; clamped, rounded");
    CHECK(!PvcMake(pic, ghost, 8, 8, out, &masked) && !PvcMake(NULL, ghost, W, H, out, &masked), "v3.61: too small / no picture: refused");
    // the page: the cold layer only under Thermal, for a picture backdrop or a pause with its ghosts kept
    CHECK(PvColdWanted(PVB_STOCKPIC, 1, 0) == PVCL_PIC && PvColdWanted(PVB_PICTURE, 1, 0) == PVCL_PIC, "v3.61: Thermal over a picture: its .cold");
    CHECK(PvColdWanted(PVB_PAUSE, 1, 1) == PVCL_PAUSE && PvColdWanted(PVB_PAUSE, 1, 0) == PVCL_NONE, "v3.61: a pause: only with its ghosts kept");
    CHECK(!PvColdWanted(PVB_STOCKPIC, 0, 1) && !PvColdWanted(PVB_PAUSE, 0, 1) && !PvColdWanted(PVB_SCENE, 1, 1) && !PvColdWanted(PVB_STOCK, 1, 1) &&
          !PvColdWanted(PVB_OFF, 1, 1), "v3.61: not under another filter, not over the scene (it hides its own ghost) / the hallway / Off");
    // issue 7: F7's frame and the real-time shadows
    CHECK(PvShotShadows(1, 1, 0, 0) == PVSS_DRAWN && PvShotShadows(1, 1, 1, 0) == PVSS_DRAWN, "v3.61: a composite in the frame: drawn");
    CHECK(PvShotShadows(1, 0, 0, 0) == PVSS_OFF && PvShotShadows(0, 0, 0, 0) == PVSS_OFF, "v3.61: the game's Shadows Off (not a kept room): Off");
    CHECK(PvShotShadows(1, 0, 0, 1) == PVSS_NONE && PvShotShadows(1, 0, 1, 0) == PVSS_NONE, "v3.61: On (or a kept room), none in the frame: none");
    CHECK(PvShotShadows(0, 0, 1, 0) == PVSS_UNKNOWN && kPvssWord[PVSS_N - 1][0], "v3.61: without our hook: not known");
}
// v3.61 PV361 (QA 4): the user's 17:33 F7 set (play copies) and the shipped set made from it (this sandbox's package mirror)
static PvlU32 *DdsPixels(const unsigned char *d, long n, PvlU32 *w, PvlU32 *h, PvlU32 *st)
{
    PvlU32 *px;
    if (PvmPicCheck(d, (size_t)n, (unsigned long long)n, w, h, st) != PVMH_OK || (unsigned long long)n != 128ull + (unsigned long long)*w * *h * 4ull) return NULL;
    if ((px = (PvlU32 *)malloc((size_t)*w * *h * 4)) != NULL) memcpy(px, d + 128, (size_t)*w * *h * 4);
    return px;
}
static void TestUserSet361(void)
{
    static const char *const kPlay[] = { "../../../play/", "../../play/", "../staging/v361_feedback/play/" };  // (sandbox, merge, real tree)
    static const char *const kShip[] = { "../package/staging/github_release/sh4-refined/Install/",  // (this sandbox's mirror; the merge's
                                         "../../w1_preview/sandbox/package/staging/github_release/sh4-refined/Install/",  // view of it;
                                         "../staging/github_release/sh4-refined/Install/" };  // the real tree's package)
    char p[300];
    unsigned char *mine = NULL, *ship = NULL, *lay;
    long n = 0, sn = 0, ln;
    int i, k;
    PvlU32 w, h, st, sw, shh, sst;
    for (i = 0; i < 3 && !mine; ++i) sprintf(p, "%sSH4Refined_preview_mine.dds", kPlay[i]), mine = ReadAll(p, &n);
    if (!mine) {
        printf("(the user's 17:33 F7 set is not beside this tree: not checked)\n");
        return;
    }
    --i;
    CHECK(PvmPicCheck(mine, (size_t)n, (unsigned long long)n, &w, &h, &st) == PVMH_OK && w == 1280 && h == 720 && st == 0x99284C03u,
          "v3.61: the user's 17:33 picture: usable, stamp 99284C03 (%08X)", st);
    for (k = PVLK_HEAT; k <= PVLK_SPIRIT; ++k) {
        sprintf(p, "%sSH4Refined_preview_mine.%s", kPlay[i], kPvlKind[k]);
        lay = ReadAll(p, &ln);
        CHECK(lay && PvlCheck(lay, (size_t)ln, (PvlU32)k, w, h, st) == PVLR_OK, "v3.61: the user's 17:33 %s layer fits its picture", kPvlKind[k]);
        if (lay) free(lay);
    }
    for (k = 0; k < 3 && !ship; ++k) sprintf(p, "%sSH4Refined_preview_stock.dds", kShip[k]), ship = ReadAll(p, &sn);
    if (!ship) {
        printf("(the shipped set of the package mirror is not here: not checked)\n");
        free(mine);
        return;
    }
    --k;
    CHECK(sn == n && !memcmp(ship, mine, (size_t)n), "v3.61: the shipped picture is the user's 17:33 picture, byte for byte");
    CHECK(PvmPicCheck(ship, (size_t)sn, (unsigned long long)sn, &sw, &shh, &sst) == PVMH_OK && sst == st, "v3.61: ... with its stamp");
    {
        int kk;
        for (kk = PVLK_HEAT; kk <= PVLK_COLD; ++kk) {
            sprintf(p, "%sSH4Refined_preview_stock.%s", kShip[k], kPvlKind[kk]);
            lay = ReadAll(p, &ln);
            CHECK(lay && PvlCheck(lay, (size_t)ln, (PvlU32)kk, w, h, st) == PVLR_OK, "v3.61: the shipped %s layer fits the shipped picture (stamp, size, CRC)",
                  kPvlKind[kk]);
            if (lay && kk == PVLK_COLD) {  // its fills lie where the spirit layer has the ghost, and cover the victim's figure
                static PvlU32 cold[1280 * 720], spirit[1280 * 720];
                unsigned char *sp;
                long spn;
                size_t lit = 0, outside = 0, x, y;
                sprintf(p, "%sSH4Refined_preview_stock.spirit", kShip[k]);
                sp = ReadAll(p, &spn);
                if (sp && PvlDecodeEx(lay, (size_t)ln, (unsigned char *)cold, 1280 * 4, 0u) && PvlDecodeEx(sp, (size_t)spn, (unsigned char *)spirit, 1280 * 4, 0u)) {
                    for (y = 0; y < 720; ++y)
                        for (x = 0; x < 1280; ++x) {
                            int near = 0, dx, dy;
                            if (!cold[y * 1280 + x]) continue;
                            ++lit;
                            for (dy = -8; dy <= 8 && !near; ++dy)
                                for (dx = -8; dx <= 8 && !near; ++dx) {
                                    const long u = (long)x + dx, v = (long)y + dy;
                                    if (u >= 0 && v >= 0 && u < 1280 && v < 720 && (spirit[v * 1280 + u] & 0xFFFFFFu)) near = 1;
                                }
                            outside += !near;
                        }
                    CHECK(lit > 1500 && lit < 1280 * 720 / 50 && !outside, "v3.61: the shipped cold layer: %u pixel(s) filled, %u away from the spirit layer's ghost",
                          (unsigned)lit, (unsigned)outside);
                    CHECK(cold[560 * 1280 + 500] != 0, "v3.61: the victim behind Eileen (500, 560) is filled in");
                    CHECK(!cold[450 * 1280 + 640] && !cold[600 * 1280 + 640], "v3.61: Eileen (640, 450 / 600) is not touched");
                }
                if (sp) free(sp);
            }
            if (lay) free(lay);
        }
    }
    free(mine), free(ship);
}
// v3.61 PV361: --cold PIC GHOST OUT: the cold layer for the picture PIC (F7's DDS) from GHOST (the ghosts alone, w x h BGRX raw)
// as the game makes it (PvcMake + PvlEncode, the picture's stamp): tools361\pv361_ship.py makes the shipped set's this way
static int MakeCold(const char *picPath, const char *ghostPath, const char *outPath)
{
    long n = 0, gn = 0;
    unsigned char *d = ReadAll(picPath, &n), *g = ReadAll(ghostPath, &gn), *f = NULL;
    PvlU32 w = 0, h = 0, st = 0, *pic = d ? DdsPixels(d, n, &w, &h, &st) : NULL, *out = NULL;
    size_t masked = 0, fn = 0;
    FILE *o;
    int ok = 0;
    if (pic && g && gn == (long)(w * h * 4) && st && (out = (PvlU32 *)malloc((size_t)w * h * 4)) != NULL &&
        PvcMake(pic, (const PvlU32 *)g, (int)w, (int)h, out, &masked) && masked && (f = (unsigned char *)malloc(PvlMaxBytes(w, h))) != NULL &&
        (fn = PvlEncode(out, w, h, PVLK_COLD, st, f, PvlMaxBytes(w, h), NULL)) > 0 && (o = fopen(outPath, "wb")) != NULL) {
        ok = fwrite(f, 1, fn, o) == fn;
        fclose(o);
    }
    printf("--cold: %s: %s (%ux%u, stamp %08X, %u pixel(s) filled, %u bytes)\n", outPath, ok ? "written" : "NOT written", w, h, st,
           (unsigned)masked, (unsigned)fn);
    free(d), free(g), free(pic), free(out), free(f);
    return ok;
}
int main(int argc, char **argv)
{
    if (argc == 5 && !strcmp(argv[1], "--cold")) return MakeCold(argv[2], argv[3], argv[4]) ? 0 : 1;  // v3.61 PV361 (a tool mode)
    TestCapture();
    TestPage();
    TestParse();
    TestKey();
    TestScene();
    TestFire();
    TestIni358();  // v3.58 PV358
    TestStrength358();
    TestStockFile();
    TestF7Capture359();  // v3.59 PV359
    TestPage359();
    TestLayerFile359();
    TestPicCheck360();  // v3.60 PV360
    TestPick360();
    TestMigrate360();
    TestHold360();
    TestUserSet360();
    TestCold361();  // v3.61 PV361
    TestUserSet361();
    WriteSample359("out");  // (tools\pvlayer_check.py reads it: build_pv_test.cmd)
    if (argc > 2 && !strcmp(argv[1], "--dump")) Dump(argv[2]);
    printf("preview_sim_test: %d checks, %d failed\n", g_n, g_fail);
    return g_fail ? 1 : 0;
}
