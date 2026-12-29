// v3.106.0 CHP: the window on the right of Item Drops, World Items and Enemy Spawns, drawn over the Options background (chpwin_sim.h: types,
// layout, geometry). The page (chances.inc CnFrame, once a frame, row 0 of the page at rest) calls ChpWinSet(&in, its page) every frame and
// ChpWinOff() when it is left. graph.inc GraphDrawC, the graphs' place in the page frame, calls ChpWinDrawC: the window stands where today's graph
// panels stand, over the background and every effect preview and under the page's text, with the graphs' own batch, states and fade: a special
// filter (Thermal, Spirit Vision, Night Vision, Night Mono) sees no difference. The triangles are made only when the content or the picture's size
// changed. The name and the odds are the game's own letters, so they are put into the game's text queue: in ChpWinSet, among the rows' texts.
// Nothing is made or drawn on another page: one test of g_chpwOn a frame. A fault turns the window off for this start; the rows stay.
// Included after chpics.inc (ChpPicItem, ChpPicEnemy, ChpPicEnd), graph.inc, subtitles.inc (SubSmallText), words.inc, wordfit_sim.h; before look.inc.
#include "chpwin_sim.h"

static float LkSpacing(void);                                   // look.inc (included after this file)
static float LkTextW(const BYTE *s, int font, float sp);
typedef int(__cdecl *ChpwTextFn)(int, int, int, int, int, int);  // 0x50B5B0

static ChpWinIn g_chpwIn;               // the content asked for
static ChpwLayout g_chpwL;
static GrVtx g_chpwV[CHPW_MAX_VTX];     // the window's triangles, kept between frames
static int g_chpwNv;
static int g_chpwOn, g_chpwLp = -1, g_chpwDirty, g_chpwDead;
static int g_chpwDrew;                  // the window was drawn for this page: only then its two texts (never letters without the window)
static LONG g_chpwSeen = -1;            // the frame (g_fxFrame) of the last ChpWinSet
static float g_chpwKey[3];              // the size the triangles were made for: back buffer w, h and the 2D squeeze
static volatile LONG g_chpwQ;

static void ChpWinOff(void)
{
    if (!g_chpwOn) return;
    g_chpwOn = g_chpwDrew = 0, g_chpwLp = -1;
    ChpPicEnd();
}
static void ChpwFault(const char *where)
{
    if (!g_chpwDead) LogAnomaly("chances window", "%s faulted: no window for the rest of this start (the pages keep their rows)", where);
    g_chpwDead = 1;
    ChpWinOff();
}

// ---------------------------------------------------------------- the name and the odds: the game's letters
static int ChpwLetters(const BYTE *s)  // as LkTextW counts them
{
    int i = s[0] == 0x00 && s[1] == 0x80 ? 2 : 0, n = 0, len;
    for (; n < 128 && !(s[i] == 0xFF && s[i + 1] == 0xFF); i += len) {
        WfStep(s + i, NULL, 0.0f, &len);
        n += s[i] != 0xFF && s[i] != 0xFC && s[i] != 0xFE;
    }
    return n;
}
static void ChpwBigText(int font, const char *text, int y, DWORD bgr)
{
    BYTE enc[2 * 40 + 8];
    static BYTE s_cut[2][WF_TEXT];      // (the queue takes the letters at once; kept anyway, as every text handed to the game)
    const DWORD c00 = *(volatile DWORD *)0x1261C00, c14 = *(volatile DWORD *)0x1261C14, c18 = *(volatile DWORD *)0x1261C18;
    const BYTE *t, *f = *(const BYTE *const *)(ULONG_PTR)(0x1261B98 + 4 * font);
    const float sp = LkSpacing();
    const int canScale = g_subOn && g_subRN < SUB_RANGES;  // SubSmallText's hooks and a free place
    ChpwBig b;
    int n, n0, x;
    if (!text[0]) return;
    Encode(enc, sizeof enc, text);
    t = WdBytes(enc);                   // a translation's word for it
    n = ChpwLetters(t);
    ChpwFitBig(&b, LkTextW(t, font, sp), n, sp, CHPW_BIG_ROOM);
    if (b.cut || (b.s < 1.0f && !canScale)) {
        float w;
        if (!canScale) b.s = 1.0f;
        if (!WfCut(t, f, b.sp, CHPW_BIG_ROOM / b.s, s_cut[font & 1], WF_TEXT, &w)) return;
        t = s_cut[font & 1], b.w = w * b.s, n = ChpwLetters(t);
    }
    n0 = *(volatile int *)0x1261BF4;
    if (n < 1 || n0 < 0 || n0 + 2 * n > 790) return;  // the text queue holds 800: never the last places
    x = (int)(CHPW_CX - 0.5f * b.w + 0.5f), y += ChpwBigDown(font, b.s);
    ((Fn1)0x556A40)(font);
    if (b.sp != sp) *(volatile float *)0x1261C20 = b.sp;
    ((Fn1)0x556A50)(8);
    ((ChpwTextFn)0x50B5B0)(-1, (int)(ULONG_PTR)t, x + 2, y + 2, 0, 0);
    ((Fn1)0x556A90)((int)bgr);
    ((ChpwTextFn)0x50B5B0)(-1, (int)(ULONG_PTR)t, x, y, 0, 0);
    if (b.sp != sp) *(volatile float *)0x1261C20 = sp;
    if (b.s < 1.0f) SubSmallText(n0, *(volatile int *)0x1261BF4, (float)x, (float)y, b.s);
    *(volatile DWORD *)0x1261C00 = c00;
    *(volatile DWORD *)0x1261C14 = c14;
    *(volatile DWORD *)0x1261C18 = c18;
}

static void ChpWinSet(const ChpWinIn *in, int lp)
{
    if (!in || g_chpwDead) return;
    __try {
        if (g_chpwLp != lp) g_chpwDrew = 0;
        if (!g_chpwOn || memcmp(&g_chpwIn, in, sizeof g_chpwIn) != 0) {
            memcpy(&g_chpwIn, in, sizeof g_chpwIn);
            g_chpwIn.name[sizeof g_chpwIn.name - 1] = g_chpwIn.odds[sizeof g_chpwIn.odds - 1] = 0;
            g_chpwDirty = 1;
        }
        g_chpwOn = 1, g_chpwLp = lp, g_chpwSeen = g_fxFrame;
        if (!g_chpwDrew || lp != g_lpage) return;
        ChpwBigText(0, g_chpwIn.name, CHPW_NAME_Y, GrTextBgr(0xFF000000u | (unsigned)g_chpwIn.nameRgb));
        ChpwBigText(1, g_chpwIn.odds, CHPW_ODDS_Y, 0x808080);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        ChpwFault("its text");
    }
}

// ---------------------------------------------------------------- the drawing (GraphDrawC)
static void ChpwDraw(void)
{
    void *const dev = DEV;
    const float W = FxW(), H = FxH(), S = SH4WM_Scale2D();
    static int s_logged;
    GrMap map;
    int a256, r;
    if (g_fxFrame - g_chpwSeen > 8 || g_fxFrame < g_chpwSeen) {  // the page asks every frame: it is gone (Options closed over it)
        ChpWinOff();
        return;
    }
    if (g_chpwDead || g_chpwLp != g_lpage || !dev || !GraphMap(&map, W, H, S)) return;
    if (*(volatile int *)0x12E3E2C == 1) return;  // the pause picture is copied now: not drawn into it (as the graph)
    if (g_chpwDirty || g_chpwKey[0] != W || g_chpwKey[1] != H || g_chpwKey[2] != S) {
        int lost = 0;
        g_chpwNv = ChpwBuild(&g_chpwIn, &map, &g_chpwL, g_chpwV, CHPW_MAX_VTX, &lost);
        g_chpwDirty = 0, g_chpwKey[0] = W, g_chpwKey[1] = H, g_chpwKey[2] = S;
        if (lost && LogQuota(&g_chpwQ, 3)) LogAnomaly("chances window", "%d triangle(s) / rectangle(s) did not fit", lost);
        if (!s_logged++)
            LogV("chances window: first one (%d vertices, %d small texts; the pie %.0f px high and %.0f px wide; %.0fx%.0f, squeeze %.3f)", g_chpwNv, g_chpwL.nText,
                 2.0f * g_chpwL.R * map.sy, 2.0f * g_chpwL.R * g_chpwL.asp * map.sx, W, H, S);
    }
    a256 = GrFadeA256(*(volatile int *)0x137F98C);  // the page comes and goes with the game's global fade
    if (a256 <= 0) return;
    r = GraphBatch(dev, g_chpwV, g_chpwNv, a256);
    if (r < 0) {
        ChpwFault("its drawing");
        return;
    }
    if (!r) return;
    g_chpwDrew = 1;
    if (!g_chpwL.frame) return;
    if (g_chpwIn.kind == 1) ChpPicEnemy(g_chpwIn.pic, g_chpwL.px, g_chpwL.py, g_chpwL.pw, g_chpwL.ph, 1.0f);  // (they fade by themselves)
    else if (g_chpwIn.pic < WT_N_ITEMS) ChpPicItem(kWtItems[g_chpwIn.pic].item, g_chpwL.px, g_chpwL.py, g_chpwL.pw, g_chpwL.ph, 1.0f);
}
static void ChpWinDrawC(void)
{
    if (!g_chpwOn) return;
    __try {
        ChpwDraw();
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        ChpwFault("its set-up");
    }
}
