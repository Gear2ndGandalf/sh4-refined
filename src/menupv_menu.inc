// menupv_menu.inc: v3.88 P: the floating menu's samples (menupv_sim.h draws them, menupv.inc reads the values): what the HUD page's box shows,
// the box beside the window when the window has no room for it, and where the Settings page's subtitle line goes (subtitles.inc SubMenuSample).
// Included by menu.inc. Everything is asked anew in every frame from the chosen row, so a sample is gone in the frame its row, its page, the
// window (H) or the menu is.
static void MhSample(HstBatch *b, const HstLook *l, float x0, float y0, float x1, float y1);  // menu.inc
static void MhHudLook(const HstLook *l, float opacity, HstLook *o);  // v3.90 HUD: menu.inc
static int MhPvArg(void)                       // the chosen row (menurows.inc's MO_*), -1 = none
{
    const int f = g_mhUi.focus;
    return f >= 0 && f < g_mhPage.n && f < MF_MAXROWS && g_mhRow[f] ? g_mhRow[f]->arg : -1;
}
static int MhPvKind(void)
{
    const int a = MhPvArg();
    return PvwKind(a == MO(MOG_HB, HB_K_CURSE), a == MO(MOG_HB, HB_K_BARS) || a == MO_BAROP, HudRowGet(HUDR_STYLE) == HSS_STOCK);
}
static int MhPvSample(HstBatch *b, const HstLook *l, float x0, float y0, float x1, float y1)  // 1 = drawn; 0 = MhSample's plus is the sample
{
    const unsigned ms = GetTickCount() - g_mhOpenT;
    const int kind = MhPvKind();
    const float S = HwS();
    PvwSet s;
    HstLook hud;
    int regen;
    if (kind == MPV_PLUS) return 0;
    PvwRead(&s, kind, DEV);
    HstVisionNow(&s.fsK);
    s.t = (float)(ms % 3600000u) * 0.001f;
    MfSampleAt((float)(ms % (unsigned)(MF_SAMPLE_S * 1000.0f)) * 0.001f, &s.hp, &s.charge, &regen);  // (the plus's own ten seconds)
    MhHudLook(l, 1.0f, &hud);                  // v3.90 HUD: the HUD's own style in the Flat window
    PvwDraw(b, &hud, kind, &s, x0, y0, x1, y1, b->w / (512.0f * (S > 0.0f ? S : 1.0f)), b->h / 448.0f);
    PvwLabel(b, l, kind, x0, y0, x1, y1);
    return 1;
}
static void MhPvBeside(HstBatch *b, const HstLook *l, const MfGeo *g, float t)  // before MfPaint: the window's own box is MfPaint's
{
    static const char *const kAt[3] = { "nowhere (no room beside the window)", "in the window", "beside the window" };
    static int s_said = -1;
    const float win[4] = { g->win.x, g->win.y, g->win.w, g->win.h }, k = b->h / 720.0f, d = 4.0f * k;
    float o[4];
    int at = 1, now;
    if (g_mhUi.page != MFP_HUD) return;
    if (!(g->sample.h > 0.0f)) {
        at = PvwBeside(b->w, b->h, win, g->u, MF_EDGE * k, o) ? 2 : 0;
        if (at) {
            HstPanel(b, l, HSP_WINDOW, o[0], o[1], o[2], o[3], 0.0f);
            HstClip(b, o[0] + 0.5f * d, o[1] + 0.5f * d, o[2] - 0.5f * d, o[3] - 0.5f * d);  // (the figures are cut at the box, as MfPaint cuts them)
            MhSample(b, l, o[0] + d, o[1] + d, o[2] - d, o[3] - d);
            HstClipOff(b);
            HstOverlay(b, l, o[0], o[1], o[2], o[3], t);
        }
    }
    now = MhPvKind() * 4 + at;
    if (now != s_said) s_said = now, LogV("floating menu: the sample shows %s, %s", kPvwName[now / 4], kAt[at]);
}
// 1 = a subtitle row is chosen in an open, visible menu: *x = the middle of the wider free side (canvas x; outside 0 .. 512 on a wide
// picture), *room = what a line may take there (canvas units)
static int MhPvSubAt(float *x, float *room)
{
    const int a = MhPvArg();
    const float W = FxW(), H = FxH(), S = HwS(), sx = W / (512.0f * (S > 0.0f ? S : 1.0f));
    float L, R;
    MfGeo g;
    if (g_mhOff || g_mhSt.st != MFS_OPEN || !g_mhSt.started || g_mhUi.hide || g_mhUi.page != MFP_SETTINGS) return 0;
    if ((a != MO(MOG_SUB, SUB_SIZE) && a != MO(MOG_SUB, SUB_COLOUR)) || !(sx > 0.0f) || !MhGeo(&g)) return 0;
    L = g.win.x, R = W - g.win.x - g.win.w;
    *x = 256.0f + ((L >= R ? 0.5f * L : W - 0.5f * R) - 0.5f * W) / sx;
    *room = ((L >= R ? L : R) - 24.0f * H / 448.0f) / sx;
    return 1;
}
