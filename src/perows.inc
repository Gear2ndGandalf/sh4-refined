// ================================================================ v3.97.0 ROWS: Playable Eileen's settings, the bridge (perows_fwd.h, the frozen contract)
// Her dll exports SH4PE_Rows: every setting of her pause menu and Play As, with get / set / why. We export SH4R_Rows: takes = 1 says "we show them",
// and her own row and window step aside in the same frame; anything else brings them back. takes is worked out anew each tick from the facts (PwNo) and
// never kept. Her table is copied once (rows and words), so nothing we hand out is her memory. Every call into her dll is guarded: a fault = one
// ANOMALY line and takes 0 for the rest of the session. Game thread only: MfTick (each tick of play, also under the open menu) and MfDraw (each
// frame, also in the pause, in Options and at the title). Nothing is written to our ini; hers is written by her.
// Without her, or with a version that has no SH4PE_Rows: takes stays 0 and no menu changes.
#include "perows_sim.h"
__declspec(align(4)) struct { DWORD magic, version, size; volatile LONG takes; } SH4R_Rows = { 0x52524853, 1, 0x10, 0 };  // 'SHRR', winmm.def @204 DATA
static const char *MfRowsReach(void);           // menu.inc: NULL = the player can open the floating menu, else why not
static int MfHersOnly(void);                    // v3.115.0 X2: menu.inc: [Menu] Enabled=0
static const PeTable *g_prwT;                    // hers (her dll is pinned before this is kept)
static int g_prwHave, g_prwDead, g_prwN, g_prwGen = 1;  // copied (-1 = refused) | a call faulted | rows | PrwGen
static PeRow g_prwRow[PRS_ROWS];                 // our copy, its strings in g_prwText
static const char *g_prwWord[PRS_ROWS * 6], *g_prwHead[PRS_HEADS];
static char g_prwText[32768];
static int g_prwTextN, g_prwWordN;
static BYTE g_prwState[PRS_ROWS], g_prwGrey[PRS_ROWS], g_prwLive[PRS_ROWS];  // PRS_* | 1 = a reason stands | 1 = a set with save 0 stands
static char g_prwWhy[PRS_ROWS][41], g_prwNote[PRS_ROWS][53];  // one place a row: valid long after the next call

static int PwFault(const char *what, DWORD code)
{
    if (!g_prwDead) {
        g_prwDead = 1, ++g_prwGen;
        InterlockedExchange(&SH4R_Rows.takes, 0);
        LogAnomaly("eileen's settings", "Playable Eileen's %s faulted (code %08lX): her own menu shows them again for this session (from v1.58.0 on: only her ini)", what, code);
    }
    return EXCEPTION_EXECUTE_HANDLER;
}
// ---- her table, copied once
static const char *PwCopy(const char *s, int max)  // NULL = not plain text, too long, no room
{
    char *const o = g_prwText + g_prwTextN;
    int n;
    if (!s || g_prwTextN + max + 1 > (int)sizeof g_prwText) return NULL;
    for (n = 0; s[n]; ++n) {
        if (n >= max || s[n] < 0x20 || s[n] > 0x7E) return NULL;
        o[n] = s[n];
    }
    o[n] = 0, g_prwTextN += n + 1;
    return o;
}
static const char *PwRead(const PeTable *t, DWORD *id)  // NULL = g_prwRow holds it all, else why not (id: the row)
{
    static const char *const kOffOn[2] = { "Off", "On" };
    const char *bad = PrsTableBad(t);
    int i, j, k;
    *id = 0;
    if (bad) return bad;
    for (i = 0; i < t->count; ++i) {
        PeRow *const r = &g_prwRow[i];
        memcpy(r, PrsRowIn(t, i), sizeof *r);
        *id = r->id;
        if ((bad = PrsRowBad(r)) != NULL) return bad;
        for (j = 0; j < i; ++j) if (g_prwRow[j].id == r->id) return "an id twice";
        k = PrsWords(r);
        if (g_prwWordN + k > (int)(sizeof g_prwWord / sizeof g_prwWord[0])) return "too many words";
        r->label = PwCopy(r->label, 40), r->help = PwCopy(r->help, 100);
        r->unit = r->unit ? PwCopy(r->unit, 8) : NULL, r->keys = r->keys ? PwCopy(r->keys, 200) : NULL;
        if (!r->label || !r->help) return "a text that is not plain";
        for (j = 0; j < k; ++j)
            if ((g_prwWord[g_prwWordN + j] = r->kind == PRK_SWITCH ? kOffOn[j] : PwCopy(r->words[j], 40)) == NULL) return "a word that is not plain";
        r->words = k ? g_prwWord + g_prwWordN : NULL, r->nwords = k, g_prwWordN += k;
    }
    *id = 0;
    for (i = 1; t->heads && i < t->nheads && i < PRS_HEADS; ++i) g_prwHead[i] = PwCopy(t->heads[i], 40);
    g_prwN = t->count;
    return NULL;
}
static void PwLook(void)                        // looks for her table (at most once a second until it is there)
{
    static DWORD s_t;
    static int s_looked;
    const DWORD now = GetTickCount();
    const char *bad;
    DWORD id = 0;
    if (!g_prwT) {
        HMODULE m, pinned;
        const PeTable *t;
        if (s_looked && now - s_t < 1000) return;
        s_looked = 1, s_t = now;
        m = GetModuleHandleA("dsound.dll");
        t = m ? (const PeTable *)(void *)GetProcAddress(m, "SH4PE_Rows") : NULL;
        if (!t || !GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_PIN, (LPCSTR)t, &pinned)) return;
        g_prwT = t;
    }
    if (g_prwHave || g_prwT->ready != 1) return;
    bad = PwRead(g_prwT, &id);
    g_prwHave = bad ? -1 : 1, ++g_prwGen;
    if (bad) Log("eileen's settings: Playable Eileen's table is not used (%s, row %lu): her own menu shows them (from v1.58.0 on: only her ini)", bad, id);
}
static const char *PwNo(void)                   // NULL = we show her rows now. Every fact is read anew
{
    if (g_prwDead) return "a call faulted";
    __try {
        PwLook();
        if (!g_prwT) return "not there";
        if (g_prwHave < 0) return "a table we cannot read";
        if (!g_prwHave || g_prwT->ready != 1) return "she is not ready";
    } __except (PwFault("table", GetExceptionCode())) {
        return "a call faulted";
    }
    return MfRowsReach();
}
static int PwAt(int id) { int i; for (i = 0; i < g_prwN; ++i) if ((int)g_prwRow[i].id == id) return i; return -1; }
static int PwAsk(int i)                         // her reason of row i now, into g_prwWhy; 1 = grey
{
    char b[41];
    int grey = 0, st;
    b[0] = 0;
    __try {
        const char *const w = g_prwT->why(g_prwRow[i].id);
        if (w) grey = 1, strncpy_s(b, sizeof b, w, _TRUNCATE);  // (before the next call: her text may be a buffer)
    } __except (PwFault("why", GetExceptionCode())) {
        return 1;
    }
    st = PrsState(g_prwState[i], PrsReason(grey ? b : NULL));
    if (st != g_prwState[i] || grey != g_prwGrey[i] || strcmp(b, g_prwWhy[i])) {
        ++g_prwGen;
        g_prwState[i] = (BYTE)st, g_prwGrey[i] = (BYTE)grey;
        strcpy_s(g_prwWhy[i], sizeof g_prwWhy[i], b);
    }
    return grey;
}

// ---------------------------------------------------------------- the contract (perows_fwd.h)
static int PrwOn(void) { return SH4R_Rows.takes == 1; }
static int PrwGen(void) { return g_prwGen; }
static const PeRow *PrwFind(int id)
{
    const int i = PrwOn() ? PwAt(id) : -1;
    return i < 0 ? NULL : &g_prwRow[i];
}
static int PrwShown(int id)
{
    const int i = PrwOn() ? PwAt(id) : -1;
    if (i < 0 || g_prwRow[i].kind == PRK_FOLDER || PrsHidden(g_prwRow[i].id)) return 0;  // v3.119.0: + PrsHidden
    PwAsk(i);
    return PrwOn() && !(g_prwState[i] & PRS_OURS);
}
static float PrwGet(int id)
{
    const int i = PrwOn() ? PwAt(id) : -1;
    float v = -1.0f;
    if (i < 0) return -1.0f;
    __try {
        v = g_prwT->get(g_prwRow[i].id);
    } __except (PwFault("get", GetExceptionCode())) {
        return -1.0f;
    }
    return PrsNum(v) ? v : -1.0f;
}
static int PrwSet(int id, float v, int save)
{
    const int i = PrwOn() ? PwAt(id) : -1;
    int r = 0;
    if (i < 0 || !PrsSend(&g_prwRow[i], &v)) return 0;
    __try {
        r = g_prwT->set(g_prwRow[i].id, v, save != 0);
    } __except (PwFault("set", GetExceptionCode())) {
        return 0;
    }
    ++g_prwGen;
    if (r) g_prwLive[i] = !save;
    return r < 0 ? 0 : r > 2 ? 1 : r;
}
static const char *PrwWhy(int id)
{
    const int i = PrwOn() ? PwAt(id) : -1;
    if (i < 0) return "Not ready";
    return PwAsk(i) ? g_prwWhy[i][0] ? g_prwWhy[i] : "Not ready" : NULL;
}
static const char *PrwNote(int id)
{
    const int i = PrwOn() ? PwAt(id) : -1;
    if (i < 0) return NULL;
    __try {
        const char *const s = g_prwT->note(g_prwRow[i].id);
        if (!s || !s[0]) return NULL;
        strncpy_s(g_prwNote[i], sizeof g_prwNote[i], s, _TRUNCATE);
    } __except (PwFault("note", GetExceptionCode())) {
        return NULL;
    }
    return g_prwNote[i];
}
static int PwSettle(int id, int keep)           // id 0 = all rows
{
    int r = 0;
    if (id && PwAt(id) >= 0) g_prwLive[PwAt(id)] = 0;
    __try {
        r = g_prwT->settle((DWORD)id, keep != 0) == 1;
    } __except (PwFault("settle", GetExceptionCode())) {
        r = 0;
    }
    ++g_prwGen;
    return r;
}
static int PrwSettle(int keep)
{
    const int open = memchr(g_prwLive, 1, sizeof g_prwLive) != NULL;
    memset(g_prwLive, 0, sizeof g_prwLive);
    if (!PrwOn()) return !(open && keep);       // (with takes 0 she has forgotten what save 0 left)
    return PwSettle(0, keep);
}
// v3.119.0: Mute Henry has no row any more: a value that is still On goes Off, once a session, through her own set (it writes her ini as her menu did). Asked
// only at that row's turn and only while she gives no reason against a change: then a set is allowed (no scene, no door, Eileen is played)
static int g_prwMuteDone;                       // 1 = looked at and Off, or given up
static void PwMuteOff(int i)
{
    static int s_tries;
    float v;
    if (g_prwMuteDone || g_prwRow[i].id != PRS_MUTE || g_prwGrey[i]) return;
    v = PrwGet(PRS_MUTE);
    if (v < 0.0f) return;
    if (v == 0.0f) { g_prwMuteDone = 1; return; }
    g_prwMuteDone = PrwSet(PRS_MUTE, 0.0f, 1) != 0 || ++s_tries >= 3;
    Log("eileen's settings: Mute Henry (no row any more) was On: %s", g_prwMuteDone && s_tries < 3 ? "set Off in Playable Eileen's settings" : "it could not be set Off");
}
#define PW_NEVER_MS 30000u
static void PwNever(const char *no)             // v3.115.0 X2: [Menu] Enabled=0 and her table does not come: one line says why the pause menu has no row for it
{
    static DWORD s_t;
    static int s_said;
    const DWORD now = GetTickCount();
    HMODULE m;
    if (s_said || !MfHersOnly()) return;
    if (!s_t) s_t = now ? now : 1;
    if ((LONG)(now - s_t) < (LONG)PW_NEVER_MS) return;
    s_said = 1;
    m = GetModuleHandleA("dsound.dll");
    if (m && GetProcAddress(m, "SH4PE_Patches")) Log("eileen's settings: the pause menu has no row Eileen's Settings ([Menu] Enabled=0): %s", no);  // (without her: no line)
}
static int PrwOwnPlus(void) { return PrsOwnPlus(g_prwHave, PwAt(301) >= 0); }  // v3.115.0 X2: hud.inc: 1 = she can draw a health plus of her own
static int PrwRegenGone(void) { return PrsRegenGone(g_prwHave, PwAt(502) >= 0); }  // v3.117.0 REGEN: regen.inc, menurows.inc. (What was read stays true: also while her rows are not shown)
static void PrwTick(void)
{
    static int s_next, s_said;
    static LONG s_changed, s_q;
    const char *const no = PwNo();
    if (!no != PrwOn()) {
        InterlockedExchange(&SH4R_Rows.takes, !no);
        ++g_prwGen;
        if (!no && !s_said++) Log("eileen's settings: Playable Eileen's table (version %lu, %d rows) is shown in SH4 Refined's menus", g_prwT->version, g_prwN);
        else if (LogQuota(&s_q, 20)) Log("eileen's settings: %s%s", no ? "Playable Eileen's own menu shows them (from v1.58.0 on: only her ini): " : "shown in SH4 Refined's menus again", no ? no : "");
    }
    if (no) { PwNever(no); return; }            // v3.115.0 X2
    if (g_prwT->changed != s_changed) s_changed = g_prwT->changed, ++g_prwGen;
    if (++s_next >= g_prwN) s_next = 0;
    PwAsk(s_next);                              // one row a tick: a reason can change without `changed` (a scene, Play As, a hand-over)
    if (PrwOn()) PwMuteOff(s_next);             // v3.119.0
}
// ---------------------------------------------------------------- for the floating menu (menurows.inc)
static int PwRows(void) { return PrwOn() ? g_prwN : 0; }
static const PeRow *PwRowNo(int i) { return &g_prwRow[i]; }
static int PwStateOf(int id) { const int i = PwAt(id); return i < 0 ? 0 : g_prwState[i]; }  // PRS_*, as the last why said
static const char *PwHeading(int h, const char *ours) { return h > 0 && h < PRS_HEADS && g_prwHead[h] && g_prwHead[h][0] ? g_prwHead[h] : ours; }
// v3.103.0 PETEXT: her English texts that name Eileen in place of Henry (her SH4PE_Text, v1.50.0; the whole message with all its pages, valid
// until the game ends). NULL = the game's own text: no such export, she is Off, no text of hers for this message, another language.
// Asked on the game thread at each look-up (0x50C440), after our own ids and the Revolver's two lines.
typedef const BYTE *(__stdcall *PeText_t)(int bank, int id, int language);
static PeText_t g_petFn;
static int g_petState;  // 0 not looked, 1 there, -1 not there or off after a fault
static const BYTE *__cdecl PeMsgText(int bank, int id)
{
    static int in;
    const BYTE *m = NULL;
    if (g_petState < 0 || bank < 0 || in) return NULL;  // (a negative bank: the id is the text itself)
    if (!g_petState) {
        const HMODULE ds = GetModuleHandleA("dsound.dll");
        if (!ds) return NULL;
        g_petFn = HasExport(ds, "SH4PE_Patches") && HasExport(ds, "SH4PE_Text") ? (PeText_t)(void *)GetProcAddress(ds, "SH4PE_Text") : NULL;
        g_petState = g_petFn ? 1 : -1;
        if (!g_petFn) return NULL;
        Log("texts: Playable Eileen brings her own words for some messages (SH4PE_Text)");
    }
    in = 1;
    __try {
        m = g_petFn(bank, id, ((int(__cdecl *)(void))0x413CA0)());
        if (m) (void)*(volatile const BYTE *)m;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        m = NULL, g_petState = -1;
        Log("texts: Playable Eileen's text look-up failed (%08lX) at message %d:%d: the game's own texts from now on", GetExceptionCode(), bank, id);
    }
    in = 0;
    return m;
}
