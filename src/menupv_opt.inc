// menupv_opt.inc: v3.88 P: the Options pages' new samples (menupv_sim.h draws them), called by hud.inc HudSampleC, which has asked for the page,
// the device, the back buffer and the fade. Included by hud.inc (its batch g_hudB and its clock).
// v3.88 P: the box under the rows of Health Bars (its four rows end at canvas y 222, the description's panel begins at 352)
#define HUD_BARS_X0 34.0f
#define HUD_BARS_Y0 232.0f
#define HUD_BARS_X1 478.0f
#define HUD_BARS_Y1 342.0f
// v3.88 P: the page's other samples (menupv_sim.h): the row Curse Meter: one ring that goes through its stages; Style Stock: the game's gauge at half
// size, in the same place; the page Health Bars: three figures with bars in a box of their own. 1 = this frame's sample is one of these
static int HudSamplePv(void *dev, int page, int a256)
{
    static LARGE_INTEGER s_clock;
    static LONG s_frame = -10;
    static float s_t;
    static int s_said, s_kind;
    static PvwTurn s_turn;                         // v4.7.0 HDBAR
    const float W = FxW(), H = FxH(), S = HwS(), sx = W / (512.0f * S), sy = H / 448.0f, cx = 0.5f * W + (HUD_SAMPLE_X - 256.0f) * sx, cy = (page == LP_HDPICS ? HUD_SAMPLE_Y_HDPICS : HUD_SAMPLE_Y) * sy;
    const int row = page == g_lpage ? ActiveCursor() : -1, onCurse = page == LP_HUD && (unsigned)row < OL_ROWS && g_olSrc[page][row] == OLS_CURSE;
    const int hudRow = HstRowAt(page, row);        // v3.91 LOOK
    const int kind = PvwOnBelt(hudRow) ? MPV_BELT : PvwKind(onCurse, page == LP_HEALTHBARS, HudRowGet(HUDR_STYLE) <= 0);
    HstPick pick;
    HstLook look;
    PvwSet s;
    float dt;
    if (kind == MPV_PLUS) return 0;
    dt = HudClock(&s_clock);
    if (g_fxFrame - s_frame > 2 || g_fxFrame < s_frame) s_t = dt = 0.0f, s_kind = MPV_NONE;   // the page was opened
    s_frame = g_fxFrame;
    s_t += dt < 0.1f ? dt : 0.1f;
    if (s_t >= HUD_SAMPLE_S) s_t -= HUD_SAMPLE_S;
    HudPick(&pick);
    if (pick.style <= HSS_STOCK || pick.style >= HSS_N) pick.style = HSS_GLASS;   // (as the floating menu: Stock has no pictures)
    pick.opacity = 1.0f;
    memset(&look, 0, sizeof look);
    look.cells = HstCells(dev, &pick) != 0;        // (without them the same shapes in plain colours)
    {
        const int cells = look.cells;
        HstLookMake(&look, &pick, HBT_STOCK, 1.0f);
        look.cells = cells;
    }
    look.a = (float)a256 / 256.0f;
    PvwRead(&s, kind, dev);
    s.row = hudRow;                                // v3.91 LOOK
    if (kind != s_kind) {                          // v3.91 LOOK: Curse Meter starts with a curse, not with the empty ring
        s_kind = kind;
        if (kind == MPV_CURSE) s_t = HUD_SAMPLE_S * PvwCurseFrom(s.th);
    }
    s.t = s_t;
    if (PvwTurned(&s_turn, hudRow, HudRowGet(HudRowUi(hudRow))) && kind == MPV_STOCK && HudSampleFrom(PvwAsk(hudRow)) >= 0.0f) s.t = s_t = HudSampleFrom(PvwAsk(hudRow));  // v4.7.0 HDBAR
    HudSampleAt(s_t, &s.hp, &s.charge);
    PvwHd(&s, &look);
    HstBegin(&g_hudB, g_hudV, HST_VTX_HUD, W, H);
    if (kind == MPV_BARS) {
        const float x0 = 0.5f * W + (HUD_BARS_X0 - 256.0f) * sx, x1 = 0.5f * W + (HUD_BARS_X1 - 256.0f) * sx, y0 = HUD_BARS_Y0 * sy, y1 = HUD_BARS_Y1 * sy, d = 3.0f * sy;
        HstPanel(&g_hudB, &look, HSP_FIELD, x0, y0, x1, y1, 0.0f);
        HstClip(&g_hudB, x0 + d, y0 + d, x1 - d, y1 - d);  // (the figures are cut at the box)
        PvwDraw(&g_hudB, &look, kind, &s, x0 + d, y0 + d, x1 - d, y1 - d, sx, sy);
        PvwLabel(&g_hudB, &look, kind, x0 + d, y0 + d, x1 - d, y1 - d);
        HstClipOff(&g_hudB);
    } else if (kind == MPV_CURSE) {
        float v[4];
        int st[4];
        const int n = PvwStages(s.th, v, st);
        PvwRing(&g_hudB, &look, &s, (int)(s_t * (float)n / HUD_SAMPLE_S) % n, cx, cy, 1.3f * sy);
    } else if (kind == MPV_BELT) PvwBelt(&g_hudB, &look, &s, cx, cy, sy);  // v3.91 LOOK
    else if (kind == MPV_STOCK && (s.gauge || s.hdOn)) PvwStock(&g_hudB, &look, &s, cx, cy, 0.5f * sx, 0.5f * sy);
    else {
        PvwText(&g_hudB, &look, cx, cy - 7.0f * sy, 13.0f * sy, HSL_CENTRE, "Stock: the game's", 104.0f * sx);
        PvwText(&g_hudB, &look, cx, cy + 7.0f * sy, 13.0f * sy, HSL_CENTRE, "own gauge", 104.0f * sx);
    }
    if (HstDraw(dev, &g_hudB, &look) && s_said != kind) s_said = kind, LogV("hud: the sample on the Options page shows %s", kPvwName[kind]);
    return 1;
}
