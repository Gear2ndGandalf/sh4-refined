// v3.95.0 FIT (PLAN_WORDS W4): longer menu words of a translation fit the Options and the pause menu: the pure part (no game memory, no
// Windows). Test: test\words_fit_test.c; pictures of every page: tools\words_render.py (it asks the test exe's --cli, no second copy).
// Only while a translation is loaded: the English pages were laid out to fit and keep valbox_sim.h's box as it is.
//
// How a page shares its width (x 40 .. 500: the labels, the gap, the left arrow, the values with their air, the right arrow):
//   1. the box as for English (VbxMake). Everything fits: nothing else happens.
//   2. it does not: labels and values share WF_ROOM (430 px). The labels are sure of WF_LABEL px, the values of the rest; the side that
//      needs less than its share gives what is left to the other. So one very long label costs only itself, never every value of the page.
//   3. a text wider than its side's room ends in "..." after a whole letter.
// The box stays one box a page: the arrows of all rows still stand in one line.
#ifndef WORDFIT_SIM_H
#define WORDFIT_SIM_H
#include "valbox_sim.h"

#define WF_ROOM (VBX_X0 + VBX_R_MAX - VBX_LABEL_X - VBX_LABEL_GAP - VBX_ARROW_W - 2 * VBX_PAD)  // 430: a label + a value, side by side
#define WF_LABEL 230  // the labels' sure share: about 22 letters (the author's limit is 18); the values keep 200, about 19 (13)
#define WF_PLAIN (VBX_X0 + VBX_R_MAX - VBX_LABEL_X)  // 460: a label with nothing beside it (Back, Exit)
#define WF_TEXT 256   // bytes of a cut text

// ---- widths. One letter (or control) of a game string: its bytes, its advance in font units (640 a screen; canvas px = units / 1.25)
// (the letter rules of the layout 0x557660, moved here from LabelW: the same numbers)
static float WfStep(const unsigned char *s, const unsigned char *font, float sp, int *len)
{
    const unsigned char c = s[0];
    *len = 1;
    if (c == 0xFF) return *len = 2, 0.0f;                                    // a control: nothing drawn
    if (c == 0xE0) return *len = 3, 13.0f + sp;                              // a u16 character: about one letter
    if (c == 0xF0) return *len = 2, 35.0f;                                   // an inline icon (advance 0x23)
    if (c == 0xFC) return *len = 2, -(float)s[1];
    if (c == 0xFE) return *len = 2, (float)s[1];
    if (!font || c > 0xE0) return 13.0f + sp;
    if (c == 0x00) return font[0x10] + sp;
    {
        const int g = 0xE0 - c, k = font[0xF0 + g];
        int lo = k & 0x0F, hi = k >> 4;
        if (lo >= 8) lo -= 16;
        if (hi >= 8) hi -= 16;
        return (float)(font[0x10 + g] + lo + hi) + sp;
    }
}
static float WfWidth(const unsigned char *s, const unsigned char *font, float sp, int letters)  // canvas px of the first `letters`
{
    float u = 0.0f;
    int i, n = 0, len;
    if (!s) return 0.0f;
    i = s[0] == 0x00 && s[1] == 0x80 ? 2 : 0;
    while (n < letters) {
        if (s[i] == 0xFF && s[i + 1] == 0xFF) break;
        n += s[i] != 0xFF;
        u += WfStep(s + i, font, sp, &len);
        i += len;
    }
    return u / 1.25f;
}

// s cut to room px into out, "..." after its last whole letter; *w = the width drawn. Returns the letters kept, 0 = nothing written
// (not a byte-mode string, or no room for one letter: the caller draws s itself)
static int WfCut(const unsigned char *s, const unsigned char *font, float sp, float room, unsigned char *out, int n, float *w)
{
    static const unsigned char kDot = 0x100 - '.';
    int i = 2, k = 2, len, kept = 0, best = 0, bestK = 0, d;
    float u = 0.0f, bestU = 0.0f;
    const float dots = 3.0f * WfStep(&kDot, font, sp, &len);
    if (!s || s[0] != 0x00 || s[1] != 0x80 || n < 8) return 0;
    out[0] = 0x00, out[1] = 0x80;
    while (!(s[i] == 0xFF && s[i + 1] == 0xFF)) {
        const unsigned char c = s[i];
        const float a = WfStep(s + i, font, sp, &len);
        if (k + len + 5 > n || (u + a + dots) / 1.25f > room) break;
        for (d = 0; d < len; ++d) out[k++] = s[i + d];
        i += len, u += a, ++kept;
        if (c != 0x00 && c != 0x100 - '(' && c != 0x100 - '-' && c != 0x100 - '.' && c != 0x100 - ',') best = kept, bestK = k, bestU = u;  // (never "Word ...", "Word (..." or "Word....")
    }
    if (!best) return 0;
    for (d = 0; d < 3; ++d) out[bestK++] = kDot;
    out[bestK++] = 0xFF, out[bestK] = 0xFF;
    *w = (bestU + dots) / 1.25f;
    return best;
}

// ---- the page's box and its two rooms (canvas px)
typedef struct { int label, value, plain; } WfRooms;  // plain = a label with nothing beside it
static void WfRoomsOf(const VbxBox *b, WfRooms *r)
{
    r->label = VBX_X0 + b->l - VBX_ARROW_W - VBX_LABEL_GAP - VBX_LABEL_X;
    r->value = b->r - b->l - 2 * VBX_PAD;
    r->plain = WF_PLAIN;
}
// v3.106.0 CHP: a page with the window on its right (valbox_sim.h VbxMakeWin): the values keep the room they need, up to 200 px (the longest English one),
// the labels the rest; a label with nothing beside it ends before the window
#define WF_WIN_VALUE 200
static void WfPageWin(VbxBox *b, WfRooms *r, float widestVal, float widestLabel)
{
    const int all = VBX_X0 + VBX_WIN_R - VBX_ARROW_W - VBX_WIN_GAP - VBX_LABEL_X;
    VbxMakeWin(b, widestVal, widestLabel);
    if (!b->fits) {
        const int l = VbxCeilI(widestLabel), v = VbxCeilI(widestVal) + 2 * VBX_WIN_PAD, vmin = v < WF_WIN_VALUE ? v : WF_WIN_VALUE;
        const int room = all - l > vmin ? all - l : vmin;
        b->l = b->r - room;
        b->move = VBX_L0 - b->l;
        b->shift = (b->r - b->l) - VBX_SPAN0;
        b->fits = v <= room;
    }
    r->label = VBX_X0 + b->l - VBX_ARROW_W - VBX_WIN_GAP - VBX_LABEL_X;
    r->value = b->r - b->l - 2 * VBX_WIN_PAD;
    r->plain = VBX_X0 + VBX_WIN_R - VBX_LABEL_X;
}
static void WfPage(VbxBox *b, WfRooms *r, float widestVal, float widestLabel)
{
    VbxMake(b, widestVal, widestLabel);
    if (!b->fits) {
        const int l = VbxCeilI(widestLabel), v = VbxCeilI(widestVal);
        const int room = l <= WF_LABEL ? WF_ROOM - l : v <= WF_ROOM - WF_LABEL ? v : WF_ROOM - WF_LABEL;  // the values' side
        b->r = VBX_R_MAX;
        b->l = VBX_R_MAX - 2 * VBX_PAD - room;
        b->move = VBX_L0 - b->l;
        b->shift = (b->r - b->l) - VBX_SPAN0;
        b->fits = v <= room;
    }
    WfRoomsOf(b, r);
}
// a row's label room: its value and arrow beside it, the blue triangle / "Press" (where the values start: 20 px on), or nothing
enum { WF_VALUE_ROW, WF_FOLDER_ROW, WF_PLAIN_ROW };
static int WfLabelRoom(const WfRooms *r, int kind) { return kind == WF_VALUE_ROW ? r->label : kind == WF_FOLDER_ROW ? r->label + 20 : r->plain; }

// ---- the pause list, the Extra Menu and its Camera page (extramenu.inc pm_text): x and the alignment give the room
// (the limits of tools\pause_cam_layout.py: centred lines x 16 .. 496, labels from x 8, values to x 500)
static int WfPmRoomAt(int x, int align)
{
    if (align == 1) return 2 * ((x < 256 ? x : 512 - x) - 16);
    return align == 2 ? x - 8 : VBX_PM_RIGHT - x;
}

// ---- the page strip: names in one line of `room` px. LkStripFit (look_sim.h) narrows gap and spacing first; then the widest names are cut.
// The width no name may pass: 0 = they fit as they are. sum = the names' widths at the smallest spacing, all gaps at their smallest
static float WfStripCap(const float *w, int n, float room)
{
    float cap = 0.0f, sum = 0.0f;
    int i;
    for (i = 0; i < n; ++i) sum += w[i], cap = w[i] > cap ? w[i] : cap;
    if (sum <= room) return 0.0f;
    while (cap > 8.0f) {
        cap -= 1.0f;
        for (sum = 0.0f, i = 0; i < n; ++i) sum += w[i] < cap ? w[i] : cap;
        if (sum <= room) break;
    }
    return cap;
}
#endif
