// wordfit.inc - v3.95.0 FIT: a translated label or value that is wider than its room is drawn with "..." (wordfit_sim.h has the rules).
// Included by valbox.inc. No hook of its own: valbox.inc measures a page once (its first draw, a swap of the words), notes the row being
// drawn, and words.inc WdMsg, the door every Options text passes, hands out the cut text for that row's label and value only: another
// page or a measure that asks for the same id gets the whole text. English = WdOn() 0: none of this runs.
// The cut texts live in a ring of their own (never in the tables that are swapped): a pointer the game got stays good until 256 other cuts
// were made. Each holds the hash of the text it was cut from: a text that changed is cut again.
#include "wordfit_sim.h"

#ifndef WF_FONT_AT  // (test\words_fit_test.c has its own)
#define WF_FONT_AT 0x1261B98     // font 0, the rows' font (LabelW)
#define WF_SPACING_AT 0x1261C20  // the letter spacing
#endif

#define WF_RING 256
typedef struct { unsigned hash; int room; float w; BYTE out[WF_TEXT]; } WfSlot;
static WfSlot g_wfRing[WF_RING];
static int g_wfNext;
static LONG g_wfCuts;            // cuts made (the test: none in English)
static int g_wfId, g_wfRoom;     // the label id of the row being drawn and its room (0 = whole)
static int g_wfValId;            // the value id of the row being drawn and its cut text
static const BYTE *g_wfVal;
static struct { const BYTE *s, *out; int room; } g_wfPm[64];  // the pause menu's: by pointer (WfPmFit)

static int WdOn(void);                    // words.inc: a translation is loaded
static int WdPooled(const BYTE *msg);     // words.inc: a text of the live table (it cannot change before the swap)

static const BYTE *WfFont0(void) { return *(const BYTE *const *)WF_FONT_AT; }
static float WfSpacing(void)
{
    const float sp = *(volatile float *)WF_SPACING_AT;
    return sp > 0.0f && sp < 20.0f ? sp : 2.5f;
}
static unsigned WfHash(const BYTE *s)
{
    unsigned h = 2166136261u;
    int i;
    for (i = 0; i < 1024 && !(s[i] == 0xFF && s[i + 1] == 0xFF); ++i) h = (h ^ s[i]) * 16777619u;
    return h;
}
// s cut to room px (NULL = it cannot be cut: draw s); *w its width
static const BYTE *WfCutOf(const BYTE *s, int room, float *w)
{
    const unsigned h = WfHash(s);
    WfSlot *e;
    int i;
    for (i = 0; i < WF_RING; ++i)
        if (g_wfRing[i].room == room && g_wfRing[i].hash == h) {
            if (w) *w = g_wfRing[i].w;
            return g_wfRing[i].out;
        }
    e = &g_wfRing[g_wfNext];
    e->room = 0;
    if (!WfCut(s, WfFont0(), WfSpacing(), (float)room, e->out, sizeof e->out, &e->w)) return NULL;
    g_wfNext = (g_wfNext + 1) % WF_RING;
    e->hash = h, e->room = room;
    ++g_wfCuts;
    if (w) *w = e->w;
    return e->out;
}
static int WfOwn(const BYTE *p) { return p >= (const BYTE *)g_wfRing && p < (const BYTE *)(g_wfRing + WF_RING); }  // v3.95.0 MERGE: a cut text (words.inc WdBytes)
static void WfRowOff(void) { g_wfId = g_wfValId = 0; }  // no row is being drawn: every text whole
static void WfForget(void)                              // words.inc: the words were swapped
{
    WfRowOff();
    memset(g_wfPm, 0, sizeof g_wfPm);
}
// words.inc WdMsg: m = the text of id as it is shown
static const BYTE *WfMsg(int id, const BYTE *m)
{
    const BYTE *c;
    if (!id || (id != g_wfId && id != g_wfValId)) return m;
    if (id == g_wfValId) return g_wfVal;
    __try {
        return (c = WfCutOf(m, g_wfRoom, NULL)) != NULL ? c : m;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        WfRowOff();
    }
    return m;
}
// extramenu.inc: a text drawn by pointer into room px (every frame: a translated one is measured once)
static const BYTE *WfPmFit(const BYTE *s, int room)
{
    const int k = (int)(((DWORD)(ULONG_PTR)s >> 2 ^ (DWORD)(ULONG_PTR)s >> 8 ^ (DWORD)room) & 63), keep = WdPooled(s);
    const BYTE *c = s;
    if (keep && g_wfPm[k].s == s && g_wfPm[k].room == room) return g_wfPm[k].out;
    if (room > 0 && LabelW(s) > (float)room && (c = WfCutOf(s, room, NULL)) == NULL) c = s;
    if (keep) g_wfPm[k].s = s, g_wfPm[k].room = room, g_wfPm[k].out = c;
    return c;
}
