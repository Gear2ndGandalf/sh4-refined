// v3.95.0 FIT: native test of src\wordfit_sim.h + src\wordfit.inc inside the real src\valbox.inc and src\words.inc (WdMsg): longer
// translated labels and values fit their page. Every page of the plan (tools\words_render.py --spec writes them), in English, in the
// fake language 30 % longer, with texts of 250 letters, and 1000 swaps. Font: the game's fontdata_kr.bin when given, else a flat one.
//   words_fit_test.exe PAGES FAKE.txt [fontdata_kr.bin]          the test
//   words_fit_test.exe --cli PAGES WORDS.txt fontdata_kr.bin     what is drawn where, a line each (tools\words_render.py draws it)
// build: test\build_words_fit_test.cmd
#define _CRT_SECURE_NO_WARNINGS
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include <math.h>
#include "../src/layout_sim.h"
#include "../src/look_sim.h"
#include "../src/descfit_sim.h"
#include "../src/wideart_sim.h"
// ---- the dll's parts custom.inc uses (stubs)
#define OWN_DIR "SH4Refined"
static char g_dir[MAX_PATH], g_iniPath[MAX_PATH], g_wartDir[MAX_PATH];
static HMODULE g_self;  // v3.72 UN372: NULL here: custom.inc takes g_dir (the test root) as the folder
static int g_iniFallback;
#include "../src/ownpath_sim.h"  // v3.76 L2: the path table (custom.inc's stock font places)
static char g_ownBuf[MAX_PATH];
static const char *g_own = g_ownBuf;
static void OwnNoteOld(int id) { (void)id; }
static int OwnWriteDir(int id, char *out, size_t n) { (void)id, (void)out, (void)n; return 0; }
static DWORD g_wartFrame;
static char g_logBuf[1 << 16];
static size_t g_logLen;
static int g_syncs;
static void Log(const char *fmt, ...)
{
    va_list a;
    int n;
    va_start(a, fmt);
    n = _vsnprintf_s(g_logBuf + g_logLen, sizeof g_logBuf - g_logLen, _TRUNCATE, fmt, a);
    va_end(a);
    if (n > 0) g_logLen += (size_t)n;
    if (g_logLen + 2 < sizeof g_logBuf) g_logBuf[g_logLen++] = '\n', g_logBuf[g_logLen] = 0;
}
#define LogV Log
static int LogQuota(volatile LONG *n, LONG max) { return InterlockedIncrement(n) <= max * 100; }
typedef struct { const BYTE *hdr; BYTE *d3d; const BYTE *l0; DWORD n; unsigned w, h, fmt; } WartOrig;
static int WartOrigOf(const BYTE *hdr, const BYTE *rec, int sel, const void *bound, WartOrig *o, char *why, size_t whyN)
{
    (void)hdr, (void)rec, (void)sel, (void)bound, (void)o, (void)why, (void)whyN;
    return 0;
}
static const char *MwWhat(DWORD site) { (void)site; return "test"; }

// v3.68 FIX2 (CU368-CAP-001): the live set's allocator, made to fail on demand
static int g_failAlloc;
static void *TestRealloc(void *p, size_t n) { return g_failAlloc ? NULL : realloc(p, n); }
#define CU_REALLOC TestRealloc
#include "../src/u8path.inc"  // v3.72 UN372
#include "../src/custom_sim.h"
#include "../src/custom.inc"
// v3.70 P2: handshake.inc's hooks are not under test here (test\handshake_test.c: the formats)
static void HsNotesReset(void) {}
static void HsNote(const char *kind, int layer, const char *key, const char *path, unsigned long long size, long long mtime, const char *result, const char *detail) { (void)kind; (void)layer; (void)key; (void)path; (void)size; (void)mtime; (void)result; (void)detail; }
static void HsNoteOffPack(const char *name, const char *why) { (void)name; (void)why; }
static long long HsUnixOf(const FILETIME *ft) { (void)ft; return 0; }
static void HsScanDone(void) {}
static void HsMarkRefused(const char *path, unsigned long long size, long long mtime, const char *why) { (void)path; (void)size; (void)mtime; (void)why; }  // v3.70 MERGE
static void HsNoteFile(const char *kind, int layer, const char *key, const char *path, const char *result, const char *detail) { (void)kind; (void)layer; (void)key; (void)path; (void)result; (void)detail; }  // v3.70 MERGE
static void WartCuSync(int quiet) { (void)quiet; ++g_syncs; }
static int g_fnReloads;  // v3.68 C YC368: font.inc FnCustomChanged (the sheet chosen again after Your Content switched)
static void FnCustomChanged(void) { ++g_fnReloads; }
#include "../src/preset_sim.h"

// ---- the dll's parts valbox.inc and words.inc use (stand-ins)
#define MSG_BASE 0x4000
#define T_MAX 9000
#define MSG_END (MSG_BASE + T_MAX)
#define MSG_V65 (MSG_END - 100)
#define LogAnomaly(a, ...) Log(__VA_ARGS__)
static BYTE g_flat[0x200], *g_fontP[2] = { g_flat, g_flat };
static float g_spP = 2.5f;
#define WF_FONT_AT (&g_fontP[0])
#define WF_SPACING_AT (&g_spP)
#define VBX_MSG(id) WdMsg(id)
static int g_snapOn = 1, g_checks, g_fails, g_olOn = 1, g_drawSlot, g_drawRow, g_lpage, g_slotPage[3] = { 0, 1, 2 }, g_cur;
static DWORD *g_lpTable[LP_MAX];
static int g_lpCount[LP_MAX];
static const BYTE *__cdecl WdMsg(int id);
static const char *WdWord(const char *english);
static const BYTE *WdBytes(const BYTE *msg), *WdValText(void);
static float LabelW(const BYTE *s);
static void LkWordsChanged(void) {}
static size_t WdEncode(unsigned char *out, size_t n, const char *s);
static void Encode(BYTE *out, size_t n, const char *s) { WdEncode(out, n, s); }
// texts by id, one id a text (as the tree shares "Back", "Off")
static BYTE *g_txt[T_MAX];
static char *g_en[T_MAX];
static int g_txtN = 1;
static const BYTE *__cdecl MsgText(int id) { return id == MSG_V65 + 90 ? WdValText() : g_txt[id - MSG_BASE]; }
static int IdOf(const char *s)
{
    int i;
    for (i = 1; i < g_txtN; ++i) if (!strcmp(g_en[i], s)) return MSG_BASE + i;
    g_en[i] = _strdup(s);
    g_txt[i] = (BYTE *)malloc(strlen(s) + 8);
    Encode(g_txt[i], strlen(s) + 8, s);
    if (++g_txtN >= T_MAX - 100) printf("too many texts\n"), exit(3);
    return MSG_BASE + i;
}
static int Ol4Add(const char *s) { return IdOf(s); }
static void FillRow(DWORD *r, const void *in, const void *get, const DWORD *ids, int n, int label, const void *desc) { (void)r, (void)in, (void)get, (void)ids, (void)n, (void)label, (void)desc; }
static int StepValue(int v, int n) { return (v + 1) % n; }
#define WD_GAME_LANG() 1
// the pages of the spec
typedef struct { char kind; int label, nv, nd; DWORD *v; int *d; } Row;   // kind: v value, b bar, f folder, a action, p plain (Back, Exit)
typedef struct { int have, title, n; Row r[OL_ROWS]; } Page;
static Page g_pg[LP_MAX];
static const char *g_cand[2000];
static int g_candN;
static const char *CnRowCandidate(int lp, int row, int i) { (void)lp, (void)row, (void)i; return NULL; }
static const char *CnArgCandidate(int arg, int i) { return !arg && i < g_candN ? g_cand[i] : NULL; }
static int VbBarRule(DWORD in, DWORD label) { (void)label; return in == 0xBA5; }
static int SubmenuRowPage(int lp, int row) { return g_pg[lp].r[row].kind == 'f'; }
static int __cdecl GetCur(void) { return g_cur; }
static int __cdecl GetNone(void) { return -1; }
#include "../src/valbox_sim.h"
static const VbxBox *g_vbxRow;
#include "../src/words_sim.h"
#define VBX_HOST_SPACING  // v3.106.0 CHP
static float DescSpacing0(void) { return g_spP; }
#include "../src/valbox.inc"
static float LabelW(const BYTE *s) { return WfWidth(s, g_fontP[0], g_spP, 64); }
static int CyrReady(void) { return 0; }  // v4.2.0 CYR: font.inc
static void CyrSet(int on) { (void)on; }
static const BYTE *g_bloodTxt;  // v4.5.0: the label of Blood Colour, and the game's own look-up
static BYTE g_gameTxt[4] = { 0xFF, 0xFF, 0xFF, 0xFF };
#define MSG_V53 MSG_BASE
enum { OLT_BLOOD_L = 1 };
static const BYTE *OlText(int id) { (void)id; return g_bloodTxt; }
static const BYTE *__cdecl PeMsgText(int bank, int id) { (void)bank, (void)id; return g_gameTxt; }
#include "../src/words.inc"
#define CHECK(c, ...) do { ++g_checks; if (!(c)) { ++g_fails; if (g_fails < 40) printf("FAIL line %d: ", __LINE__), printf(__VA_ARGS__), printf("\n"); } } while (0)

static void Plain(const BYTE *s, char *o)  // game bytes -> Windows-1252; a line break = |
{
    int i;
    for (i = s[0] == 0 && s[1] == 0x80 ? 2 : 0; !(s[i] == 0xFF && s[i + 1] == 0xFF); ++i) {
        if (s[i] == 0xFF && s[i + 1] == 0xFD) { *o++ = '|', ++i; continue; }
        *o++ = s[i] ? (char)(0x100 - s[i]) : ' ';
    }
    *o = 0;
}
static int LpOf(const char *plan)
{
    int lp;
    for (lp = 0; lp < LP_MAX; ++lp) if (kOlPage[lp].plan && !strcmp(kOlPage[lp].plan, plan)) return lp;
    return -1;
}
typedef struct { char list[24], what; int x, y, align, id, nv; DWORD v[64]; } PmText;  // what: K a text, G a value row of the Camera page
static PmText g_pm[200];
static int g_pmN;
static int LoadPages(const char *path)
{
    static char line[4096];
    static DWORD tab[LP_MAX][OL_ROWS][7], none[2], press[1];
    FILE *f = fopen(path, "rb");
    Page *p = NULL;
    Row *r = NULL;
    int lp, i;
    press[0] = IdOf("Press");
    if (!f) return 0;
    while (fgets(line, sizeof line, f)) {
        char *t = line + 2;
        line[strcspn(line, "\r\n")] = 0;
        if (line[0] == 'P') {
            lp = LpOf(t);
            if (lp < 0) { printf("no page %s in layout_sim.h\n", t); return 0; }
            p = &g_pg[lp], p->have = 1, p->title = IdOf(kOlPage[lp].title), r = NULL;
        } else if (line[0] == 'R') {
            r = &p->r[p->n++];
            r->kind = t[0], r->label = IdOf(t + 2);
            r->v = (DWORD *)calloc(700, 4), r->d = (int *)calloc(100, sizeof(int));
        } else if (line[0] == 'V') r->v[r->nv++] = IdOf(t);
        else if (line[0] == 'D') r->d[r->nd++] = IdOf(t);
        else if (line[0] == 'C') g_cand[g_candN++] = _strdup(t);
        else if (line[0] == 'K' || line[0] == 'G') {
            PmText *m = &g_pm[g_pmN++];
            int used = 0;
            m->what = line[0];
            sscanf(t, "%23[^\t]\t%d\t%d\t%d\t%n", m->list, &m->x, &m->y, &m->align, &used);
            m->id = IdOf(t + used);
        } else if (line[0] == 'W') g_pm[g_pmN - 1].v[g_pm[g_pmN - 1].nv++] = IdOf(t);
    }
    fclose(f);
    for (lp = 0; lp < LP_MAX; ++lp) {
        p = &g_pg[lp];
        if (!p->n) continue;
        for (i = 0; i < p->n; ++i) {
            DWORD *d = tab[lp][i];
            r = &p->r[i];
            d[0] = r->kind == 'b' ? 0xBA5 : 1;
            d[1] = (DWORD)(ULONG_PTR)(r->kind == 'v' ? (void *)GetCur : (void *)GetNone);
            d[3] = (DWORD)(ULONG_PTR)(r->nv ? r->v : r->kind == 'a' ? press : none);
            d[4] = r->nv ? r->nv : 1;
            d[5] = r->label;
        }
        g_lpTable[lp] = &tab[lp][0][0], g_lpCount[lp] = p->n;
    }
    return 1;
}
static BYTE *g_bank;
static int LoadFonts(const char *path)
{
    FILE *f = path ? fopen(path, "rb") : NULL;
    long sz;
    if (!f) return 0;
    fseek(f, 0, SEEK_END), sz = ftell(f), fseek(f, 0, SEEK_SET);
    g_bank = (BYTE *)calloc(1, (size_t)sz + 64);
    if (fread(g_bank, 1, (size_t)sz, f) != (size_t)sz) return 0;
    fclose(f);
    g_fontP[0] = g_bank + ((DWORD *)g_bank)[1], g_fontP[1] = g_bank + ((DWORD *)g_bank)[2];
    return 1;
}
static char *ReadAll(const char *path, size_t *n)
{
    FILE *f = fopen(path, "rb");
    char *b;
    if (!f) return NULL;
    b = (char *)malloc(WD_FILE_MAX + 1);
    *n = fread(b, 1, WD_FILE_MAX, f);
    fclose(f);
    return b;
}
static void Words(const char *data, size_t n)  // as WdStep: into the table that is not live, then the swap; NULL = English
{
    WdTable *t = &g_wdTab[g_wdNext];
    if (!data) { WdSwap(NULL); return; }
    WdClear(t);
    WdRead(t, data, n);
    WdSwap(t);
}

// ---- one row drawn, as RowChangedDraw, 0x525553 and 0x525802 do it
typedef struct { const BYTE *label, *value; int x, l, r; } Drawn;
static void DrawRow(int lp, int row, int v, Drawn *d)
{
    g_slotPage[0] = lp, g_drawSlot = 0, g_drawRow = row, g_cur = v, g_lpage = lp;
    VbxRowNote(0);
    d->label = WdMsg(g_pg[lp].r[row].label);
    d->value = NULL, d->x = 0;
    d->l = VbxLeftArrowX(g_vbxRow, VBX_X0), d->r = VbxRightArrowX(g_vbxRow, VBX_X0);
    if (g_pg[lp].r[row].nv) {
        const int id = (int)g_pg[lp].r[row].v[v];
        d->x = VbxValueX(id, VBX_X0 - g_vbxRow->move);
        d->value = WdMsg(id);
    }
}
static int Dots(const BYTE *s, const BYTE *whole)  // 0 = the whole text; else the letters kept
{
    char a[1100], b[1100];
    int n;
    Plain(s, a), Plain(whole, b);
    if (!strcmp(a, b)) return 0;
    n = (int)strlen(a) - 3;
    if (n < 1 || strcmp(a + n, "...") || strncmp(a, b, n) || a[n - 1] == ' ') return -1;
    return n;
}
static void CheckAll(const char *what, int *cutL, int *cutV)
{
    int lp, i, v;
    *cutL = *cutV = 0;
    for (lp = 0; lp < LP_MAX; ++lp) {
        const Page *p = &g_pg[lp];
        int l0 = 0, r0 = 0;
        for (i = 0; i < p->n; ++i) {
            const Row *r = &p->r[i];
            const BYTE *whole = WdBytes(MsgText(r->label));
            for (v = 0; v < (r->nv ? r->nv : 1); ++v) {
                Drawn d;
                int k;
                float w;
                DrawRow(lp, i, v, &d);
                if (!i && !v) l0 = d.l, r0 = d.r;
                CHECK(d.l == l0 && d.r == r0 && d.r + VBX_ARROW_W <= 508 && d.l <= 344, "%s: page %d row %d value %d: arrows %d %d", what, lp, i, v, d.l, d.r);
                w = LabelW(d.label), k = Dots(d.label, whole);
                CHECK(k >= 0 && (!k || k >= 6), "%s: page %d row %d: label cut badly (%d letters)", what, lp, i, k);
                CHECK(VBX_LABEL_X + w <= (r->kind == 'v' || r->kind == 'b' ? d.l - (VbxWinPage(lp) ? VBX_WIN_GAP : VBX_LABEL_GAP) /* v3.106.0 CHP */ : r->kind == 'p' ? 500 : VbxWinPage(lp) ? 364 /* an action row has no value and no arrows: up to the window */ : d.l + 20 - VBX_LABEL_GAP) + 0.01f,
                      "%s: page %d row %d: the label ends at %.1f, the left arrow stands at %d", what, lp, i, VBX_LABEL_X + w, d.l);
                if (!v) *cutL += k > 0;
                if (!d.value) continue;
                w = LabelW(d.value), k = Dots(d.value, WdBytes(MsgText((int)r->v[v])));
                CHECK(k >= 0 && (!k || k >= 6), "%s: page %d row %d value %d: cut badly (%d letters)", what, lp, i, v, k);
                if (VbxWinPage(lp)) CHECK(d.x >= d.l + VBX_ARROW_W + VBX_WIN_PAD - 1 && d.x + (w < d.r - d.l - VBX_ARROW_W ? w : 0) <= d.r - VBX_WIN_PAD + 1.01f, "%s: window page %d row %d value %d: %.1f px at %d, arrows %d %d", what, lp, i, v, w, d.x, d.l, d.r);
                else CHECK(d.x >= d.l + VBX_ARROW_W + VBX_PAD - 1 && d.x + w <= d.r - VBX_PAD + 1.01f, "%s: page %d row %d value %d: %.1f px at %d, arrows %d %d", what, lp, i, v, w, d.x, d.l, d.r);
                *cutV += k > 0;
            }
        }
    }
}
static void PageBox(VbxBox *b, int lp)  // v3.106.0 CHP: the pages with the window at the right have a box of their own
{
    if (VbxWinPage(lp)) VbxMakeWin(b, g_vbxWidest[lp], g_vbxLabel[lp]);
    else VbxMake(b, g_vbxWidest[lp], g_vbxLabel[lp]);
}
static void CheckEnglish(void)
{
    int lp, i, v;
    const LONG was = g_wfCuts;
    for (lp = 0; lp < LP_MAX; ++lp)
        for (i = 0; i < g_pg[lp].n; ++i)
            for (v = 0; v < (g_pg[lp].r[i].nv ? g_pg[lp].r[i].nv : 1); ++v) {
                Drawn d;
                VbxBox b;
                DrawRow(lp, i, v, &d);
                PageBox(&b, lp);
                CHECK(!memcmp(&b, &g_vbxBox[lp], sizeof b), "English: page %d has another box", lp);
                CHECK(d.label == MsgText(g_pg[lp].r[i].label) && (!d.value || d.value == MsgText((int)g_pg[lp].r[i].v[v])), "English: page %d row %d: another pointer", lp, i);
                if (d.value && VbxWinPage(lp) && LabelW(d.value) > b.r - b.l - 2 * VBX_WIN_PAD)  // (the one name wider than the room is drawn with closer letters: it fills the room)
                    CHECK(abs(d.x - (VBX_X0 + b.l + VBX_WIN_PAD)) <= 1, "English: page %d row %d: a wide value starts at %d", lp, i, d.x);
                else if (d.value) CHECK(d.x == VbxTextX(&b, VBX_X0 - b.move, LabelW(d.value)), "English: page %d row %d: the value's x", lp, i);
            }
    CHECK(g_wfCuts == was && !g_wfId && !g_wfValId, "English: a cut was made");
}
// LabelW as it was before v3.95.0 (the letter rules moved into WfStep)
static float OldLabelW(const BYTE *s)
{
    const BYTE *font = g_fontP[0];
    const float sp = g_spP;
    float u = 0.0f;
    int i, n = 0;
    if (!s) return 0.0f;
    i = s[0] == 0x00 && s[1] == 0x80 ? 2 : 0;
    while (n < 64) {
        const BYTE c = s[i];
        if (c == 0xFF) {
            if (s[i + 1] == 0xFF) break;
            i += 2;
            continue;
        }
        if (c == 0xE0) u += 13.0f + sp, i += 3;
        else if (c == 0xF0) u += 35.0f, i += 2;
        else if (c == 0xFC) u -= s[i + 1], i += 2;
        else if (c == 0xFE) u += s[i + 1], i += 2;
        else {
            if (!font) u += 13.0f + sp;
            else if (c == 0x00) u += font[0x10] + sp;
            else if (c <= 0xE0) {
                const int g = 0xE0 - c, k = font[0xF0 + g];
                int lo = k & 0x0F, hi = k >> 4;
                if (lo >= 8) lo -= 16;
                if (hi >= 8) hi -= 16;
                u += (float)(font[0x10 + g] + lo + hi) + sp;
            } else {
                u += 13.0f + sp;
            }
            ++i;
        }
        ++n;
    }
    return u / 1.25f;
}
static void TestWidth(void)
{
    int i, k;
    for (i = 0; i < 20000; ++i) {
        BYTE s[120];
        const int n = rand() % 90;
        for (k = 0; k < n; ++k) s[k] = (BYTE)(rand() % 4 ? 0x60 + rand() % 0x80 : rand());
        if (i & 1) s[0] = 0x00, s[1] = 0x80;
        memset(s + n, 0xFF, sizeof s - n);
        CHECK(OldLabelW(s) == LabelW(s), "a width differs from the old LabelW");
    }
}
// texts of 250 letters for every label, value and title
static char *Long250(size_t *n)
{
    char *b = (char *)malloc(WD_FILE_MAX);
    size_t k = 0;
    int i, c = 0;
    for (i = 0; i < WD_KEYS_N && c < 330; ++i) {
        if (!strchr("LVT", kWdKeys[i].kind) || strchr(kWdKeys[i].en, '%') || (i % 3 && kWdKeys[i].kind == 'V')) continue;
        k += sprintf(b + k, "%s = Wort%d ", kWdKeys[i].key, i);
        { int j = (int)(strrchr(b + 0, '=') + 2 - b); while (k - j < 250) b[k] = (k - j) % 9 == 8 && k - j < 249 ? ' ' : 'm', ++k; }
        b[k++] = '\n', b[k] = 0, ++c;
    }
    *n = k;
    return b;
}
static void TestStrip(const char *what)
{
    float w[LP_N], cap, gap, sp, total;
    int adv[LP_N], p;
    BYTE s[LP_N][LK_TXT + 200], c[LK_TXT];
    for (p = 0; p < LP_N; ++p) {
        char t[300];
        Plain(WdMsg(g_pg[p].title), t), t[LK_TXT - 1] = 0;
        LkEncode(s[p], LK_TXT, t);
        w[p] = WfWidth(s[p], g_fontP[1], 1.0f, 128);
    }
    cap = WfStripCap(w, LP_N, 496.0f - 30.0f);
    if (!g_wdLive) CHECK(cap == 0.0f, "English: the strip was cut");
    for (p = 0; p < LP_N; ++p) {
        char t[300];
        float cw;
        if (cap > 0.0f && w[p] > cap && WfCut(s[p], g_fontP[1], 1.0f, cap, c, LK_TXT, &cw)) memcpy(s[p], c, LK_TXT);
        w[p] = WfWidth(s[p], g_fontP[1], 2.5f, 128);
        Plain(s[p], t), adv[p] = (int)strlen(t);
        CHECK(adv[p] >= 6 || !cap, "%s: a strip name of %d letters", what, adv[p]);
    }
    CHECK(LkStripFit(w, adv, LP_N, 2.5f, 496.0f, 6.0f, 22.0f, &gap, &sp, &total), "%s: the strip is %.1f px wide", what, total);
}
static void TestPm(const char *what)
{
    int i, v;
    for (i = 0; i < g_pmN; ++i) {
        const PmText *m = &g_pm[i];
        const int room = WfPmRoomAt(m->x, m->align);
        const BYTE *s = WdBytes(MsgText(m->id)), *o = WfPmFit(s, room);
        CHECK(LabelW(o) <= room + 0.01f && Dots(o, s) >= 0 && WfPmFit(s, room) == o, "%s: %s: \"%s\" %.1f px in %d", what, m->list, g_en[m->id - MSG_BASE], LabelW(o), room);
        for (v = 0; v < m->nv; ++v) {
            const int vr = VbxPmRoom(268, 9999.0f);
            s = WdBytes(MsgText((int)m->v[v])), o = WfPmFit(s, vr);
            CHECK(LabelW(o) <= vr && Dots(o, s) >= 0, "%s: a value of the Camera page", what);
        }
    }
}

static void TestMade(void)  // v3.95.0 MERGE: filled patterns: 64 places that are used again; a cut is never the cut of the text that stood there before
{
    char en[96];
    BYTE msg[3 * (WD_MADE + 8)][200];
    int i;
    for (i = 0; i < 3 * (WD_MADE + 8); ++i) {
        const BYTE *s, *o;
        sprintf_s(en, sizeof en, OLW_SNDDEV_NEXT, (sprintf_s((char *)msg[0], 32, "%c%c%d", 'A' + i % 26, 'A' + i / 26, i), (char *)msg[0]));
        Encode(msg[i], sizeof msg[i], en);
        s = WdBytes(msg[i]);
        CHECK(s != msg[i] && !WdPooled(s), "made %d: \"%s\" is %s", i, en, s == msg[i] ? "not translated" : "taken for a text that stays");
        o = WfPmFit(s, 60);
        CHECK(o != s && Dots(o, s) > 0, "made %d: \"%s\": the cut of another text", i, en);
        CHECK(WdBytes(o) == o, "made %d: a cut text is looked up again", i);
    }
}

#define DISP_VAL 4  // v3.109.0 OPT: Display's Aspect Ratio row (a value row), below the three blue rows and Resolution
#define DESC_ROWS(lp, n) (96.0f + (float)(OlPitchFor(lp, n) * ((n) - 1)) + 30.0f)
static void Desc(int lp, int id, char *out, DfPlan *p, float *y)  // descfit.inc DescPlanFor's box
{
    static BYTE buf[DF_MAXBYTES + 16];
    const BYTE *s = WdMsg(id);
    const float bottom = DESC_ROWS(lp, g_pg[lp].n);
    DfFont f = { g_fontP[1], 20.0f, 1 };
    DfBox b;
    b.maxW = 416.0f, b.spacing = 2.5f, b.minSpacing = 1.0f, b.y = 360.0f + (OlTablePage(lp) ? OL_TABLE_DESC_SHIFT : 0), b.lineH = 26.0f * 448.0f / 480.0f, b.gap = 4.0f;
    b.rowsBottom = lp == LP_ENEMYSP ? (bottom < 392.0f ? 392.0f : bottom) : OlTablePage(lp) && bottom < 416.0f ? 416.0f : bottom;
    b.floorY = lp == LP_SUBT ? 376.0f : 444.0f;
    DescFit(s, DF_MAXBYTES, &f, &b, buf, (int)sizeof buf, p);
    Plain(p->outLen > 0 ? buf : s, out);
    *y = b.y + (p->mode > DF_SAME ? p->dy : 0.0f);
}
static int Cli(void)
{
    char a[1100], b[1100];
    int lp, i, v, k;
    float w[LP_N], cap, gap, sp, total;
    int adv[LP_N];
    BYTE s[LP_N][300], c[LK_TXT];
    for (i = 0; i < LP_N; ++i) memcpy(s[i], WdMsg(g_pg[i].title), 290), w[i] = WfWidth(s[i], g_fontP[1], 1.0f, 128);
    cap = g_wdLive ? WfStripCap(w, LP_N, 496.0f - 30.0f) : 0.0f;
    for (i = 0; i < LP_N; ++i) {
        float cw;
        if (cap > 0.0f && w[i] > cap && WfCut(s[i], g_fontP[1], 1.0f, cap, c, LK_TXT, &cw)) memcpy(s[i], c, LK_TXT);
        w[i] = WfWidth(s[i], g_fontP[1], 2.5f, 128), Plain(s[i], a), adv[i] = (int)strlen(a);
    }
    LkStripFit(w, adv, LP_N, 2.5f, 496.0f, 6.0f, 22.0f, &gap, &sp, &total);
    {
        float x = 256.0f - total * 0.5f;
        for (i = 0; i < LP_N; ++i) Plain(s[i], a), Plain(WdMsg(g_pg[i].title), b), printf("S\t%d\t%.1f\t%.2f\t%s\t%s\n", i, x, sp, a, b), x += LkWidthAt(w[i], adv[i], 2.5f, sp) + gap;
    }
    for (lp = 0; lp < LP_MAX; ++lp) {
        const Page *p = &g_pg[lp];
        char crumb[600] = "", own[600];
        BYTE e[600];
        int glyphs = 0, strip = 0, most = 0, par = kOlPage[lp].parent;
        float tw;
        if (!p->n) continue;
        // the title: look.inc LkTitleFor (the crumb when it is short enough, else the page's own name, cut)
        Plain(WdMsg(p->title), own);
        if (par >= 0) Plain(WdMsg(g_pg[par].title), b);
        if (par < 0 || !LkCrumb(b, own, LK_TITLE_MAX, crumb, 72) || (Encode(e, sizeof e, crumb), 140.0f + WfWidth(e, g_fontP[0], 2.5f, 128) > 456.0f)) strcpy(crumb, own);
        Encode(e, sizeof e, crumb);
        k = 0;
        if (g_wdLive && 140.0f + WfWidth(e, g_fontP[0], 2.5f, 128) > 456.0f && WfCut(e, g_fontP[0], 2.5f, 316.0f, c, LK_TXT, &tw)) Plain(c, crumb), k = 1;
        for (i = 0; i < LP_N; ++i) strip += LkGlyphs(s[i]);
        VbxForget(lp);
        { Drawn d; DrawRow(lp, 0, 0, &d); printf("P\t%d\t%s\t%d\t%d\t%d\t%d\t%d\t%d\t%s\t%s\n", lp, kOlPage[lp].plan, d.l, d.r, g_wdLive ? g_vbxRooms[lp].label : 0, g_wdLive ? g_vbxRooms[lp].value : 0, OlPitchFor(lp, p->n), k, crumb, own); }
        Encode(e, sizeof e, crumb);
        glyphs = LkGlyphs(e) + strip;
        for (i = 0; i < p->n; ++i) {
            const Row *r = &p->r[i];
            Drawn d, wide = { 0 };
            float ww = -1.0f, lw = LabelW(WdBytes(MsgText(r->label)));
            int at = 0, gv = 0;
            for (v = 0; v < (r->nv ? r->nv : 1); ++v) {
                DrawRow(lp, i, v, &d);
                if (d.value) {
                    const BYTE *full = WdBytes(MsgText((int)r->v[v]));
                    const float fw = LabelW(full);
                    if (LkGlyphs(d.value) > gv) gv = LkGlyphs(d.value);
                    if (fw > ww) ww = fw, at = v, wide = d;
                    if (Dots(d.value, full)) Plain(d.value, a), Plain(full, b), printf("V\t%d\t%s\t%s\t%.1f\t%.1f\n", i, a, b, LabelW(d.value), fw);
                } else wide = d;
            }
            DrawRow(lp, i, at, &d);
            glyphs += LkGlyphs(d.label) + gv;
            Plain(d.label, a), Plain(WdBytes(MsgText(r->label)), b);
            printf("R\t%d\t%c\t%s\t%s\t%.1f\t%.1f\t%s\t", i, r->kind, a, b, LabelW(d.label), lw, g_en[r->label - MSG_BASE]);
            if (d.value) Plain(d.value, a), printf("%d\t%s\n", d.x, a); else printf("0\t\n");
        }
        {   // the row line that takes the most room; the cut ones each
            int bl = 0, bm = -9, br = 0;
            float bw = -1.0f, y;
            DfPlan q;
            for (i = 0; i < p->n; ++i)
                for (v = 0; v < p->r[i].nd; ++v) {
                    int g;
                    Desc(lp, p->r[i].d[v], a, &q, &y);
                    if (q.mode == DF_SHORT) Plain(WdMsg(p->r[i].d[v]), b), printf("X\t%d\t%s\t%s\n", i, a, b);
                    if (q.wBefore > bw) bw = q.wBefore, bl = p->r[i].d[v], br = i;
                    for (g = 0, k = 0; a[k]; ++k) g += a[k] != ' ' && a[k] != '|';
                    if (g + LkGlyphs(WdMsg(p->r[i].label)) > most) most = g + LkGlyphs(WdMsg(p->r[i].label));
                }
            if (bl) Desc(lp, bl, a, &q, &y), printf("D\t%d\t%.1f\t%.2f\t%d\t%s\n", br, y, q.spacing, q.mode, a);
            (void)bm;
        }
        printf("Q\t%d\n", 2 * (glyphs + most));  // about the text queue's entries (800; look.inc LkPageGlyphs, the flash as one label)
    }
    {   // the pause menu
        const char *list = "";
        float widest = 0.0f;
        int room = 0;
        for (i = 0; i < g_pmN; ++i) {
            const PmText *m = &g_pm[i];
            const BYTE *full = WdBytes(MsgText(m->id)), *o = WdOn() ? WfPmFit(full, WfPmRoomAt(m->x, m->align)) : full;
            if (strcmp(list, m->list)) {
                int j;
                list = m->list, widest = 0.0f;
                for (j = 0; j < g_pmN; ++j)
                    if (!strcmp(g_pm[j].list, list))
                        for (v = 0; v < g_pm[j].nv; ++v) { const float x = LabelW(WdBytes(MsgText((int)g_pm[j].v[v]))); if (x > widest) widest = x; }
                room = VbxPmRoom(268, widest);
            }
            Plain(o, a), Plain(full, b);
            printf("M\t%s\t%d\t%d\t%d\t%s\t%s\t%s\n", m->list, m->x, m->y, m->align, a, b, g_en[m->id - MSG_BASE]);
            if (m->nv) {
                float bw = -1.0f;
                const BYTE *best = NULL;
                for (v = 0; v < m->nv; ++v) {
                    full = WdBytes(MsgText((int)m->v[v])), o = WdOn() ? WfPmFit(full, VbxPmRoom(268, 9999.0f)) : full;
                    if (o != full) Plain(o, a), Plain(full, b), printf("N\t%s\t%s\n", a, b);
                    if (LabelW(o) > bw) bw = LabelW(o), best = o;
                }
                Plain(best, a);
                printf("G\t%s\t%d\t%d\t%d\t%s\n", m->list, VbxPmTextX(268, room, bw), m->y, VbxPmGtX(268, room), a);
            }
        }
    }
    for (i = 1; i < g_txtN; ++i)  // texts the words file has nothing for
        if (WdBytes(g_txt[i]) == g_txt[i]) printf("E\t%d\t%s\n", WdFind(&g_wdTab[0], g_en[i]) >= 0, g_en[i]);
    { const WdCount *n = g_wdLive ? &g_wdLive->count : NULL; if (n) printf("C\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\n", n->used, n->unknown, n->doubled, n->empty, n->badline, n->letters, n->marks, n->toolong); }
    return 0;
}

int main(int argc, char **argv)
{
    char *fake, *lang;
    size_t fn, ln;
    int i, cl, cv, real;
    memset(g_flat + 0x10, 13, 0xE0);
    strcpy(g_iniPath, ".\\none.ini");
    g_vbxOn = 1;
    if (argc == 5 && !strcmp(argv[1], "--cli")) {
        if (!LoadPages(argv[2]) || !LoadFonts(argv[4])) return 2;
        WdClear(&g_wdTab[0]);
        if (strcmp(argv[3], "-")) {
            if ((fake = ReadAll(argv[3], &fn)) == NULL) return 2;
            Words(fake, fn);
        }
        return Cli();
    }
    if (argc < 3 || !LoadPages(argv[1]) || (fake = ReadAll(argv[2], &fn)) == NULL) return printf("usage: words_fit_test PAGES FAKE [FONTDATA]\n"), 2;
    real = LoadFonts(argc > 3 ? argv[3] : NULL);
    printf("font: %s; %d texts, %d of the pause menu\n", real ? "the game's" : "flat (no fontdata_kr.bin)", g_txtN - 1, g_pmN);
    CHECK(g_txtN > 800 && g_pmN > 20, "the pages are missing");
    TestWidth();
    CheckEnglish();
    TestStrip("English");

    Words(fake, fn);
    CHECK(g_wdLive && g_wdLive->count.used == WD_KEYS_N, "the fake language: %d texts", g_wdLive ? g_wdLive->count.used : 0);
    CheckAll("fake", &cl, &cv), printf("fake language: %d labels and %d values cut\n", cl, cv);
    TestStrip("fake"), TestPm("fake"), TestMade();
    {   // the same pages again: nothing is cut twice; another row or a measure sees the whole text
        const LONG was = g_wfCuts;
        int a, b;
        CheckAll("fake again", &a, &b);
        CHECK(a == cl && b == cv && (g_wfCuts == was || cl + cv > WF_RING), "%ld cuts made again", g_wfCuts - was);
    }
    lang = Long250(&ln);
    Words(lang, ln);
    CHECK(g_wdLive->count.used > 200 && !g_wdLive->count.toolong, "250 letters: %d used", g_wdLive->count.used);
    CheckAll("250 letters", &cl, &cv), printf("texts of 250 letters: %d labels and %d values cut\n", cl, cv);
    CHECK(cl > 100 && cv > 50, "250 letters: hardly anything cut");
    TestStrip("250 letters"), TestPm("250 letters");
    {   // one label far too long costs only itself; both sides long: neither under its sure share
        VbxBox b;
        WfRooms r;
        float v, l;
        WfPage(&b, &r, 190.0f, 400.0f);
        CHECK(b.fits && r.value == 190 && r.label == WF_ROOM - 190, "a long label: rooms %d %d", r.label, r.value);
        for (l = 0.0f; l < 700.0f; l += 7.3f)
            for (v = 0.0f; v < 700.0f; v += 7.3f) {
                VbxBox e;
                VbxMake(&e, v, l), WfPage(&b, &r, v, l);
                CHECK(e.fits ? !memcmp(&b, &e, sizeof b) : r.label + r.value == WF_ROOM && b.r == VBX_R_MAX, "rooms %d %d at %.0f %.0f", r.label, r.value, v, l);
                CHECK((l <= r.label || r.label >= WF_LABEL) && (v <= r.value || r.value >= WF_ROOM - WF_LABEL), "a side shrank: %d %d at %.0f %.0f", r.label, r.value, v, l);
            }
    }
    {   // the text of an id changes while the page is open (a number row): cut again, the old bytes stay
        const int lp = LP_DISPLAY;
        const int id = (int)g_pg[lp].r[DISP_VAL].v[0], k = id - MSG_BASE;
        BYTE *was = g_txt[k], other[300], held[WF_TEXT];
        const BYTE *p;
        Drawn d;
        g_txt[k] = other;
        Encode(other, sizeof other, "Zahl eins mit sehr vielen Buchstaben und noch viel mehr Buchstaben, die nicht passen");
        VbxForget(lp), DrawRow(lp, DISP_VAL, 0, &d);
        p = d.value, memcpy(held, p, sizeof held);
        CHECK(Dots(d.value, other) > 5, "a changing value is not cut");
        Encode(other, sizeof other, "Nummer zwei mit sehr vielen Buchstaben und noch viel mehr Buchstaben, die nicht passen");
        DrawRow(lp, DISP_VAL, 0, &d);
        CHECK(Dots(d.value, other) > 5 && !memcmp(p, held, sizeof held), "a changed value shows its old text");
        g_txt[k] = was;
    }
    {   // drawing goes on for many frames: nothing is cut twice
        const int lp = LP_DISPLAY;
        LONG was = 0;
        for (i = 0; i < 20; ++i) {
            int r;
            Drawn d;
            for (r = 0; r < g_pg[lp].n; ++r) DrawRow(lp, r, 0, &d);
            if (!i) was = g_wfCuts;
        }
        CHECK(g_wfCuts == was, "%ld cuts made again while a page is shown", g_wfCuts - was);
    }
    {   // the label of the row drawn is cut for that row only: a measure in between sees the whole text
        Drawn d;
        int lp = LP_DISPLAY, r;
        for (r = 0; r < g_pg[lp].n; ++r) {
            DrawRow(lp, r, 0, &d);
            if (d.label != WdBytes(MsgText(g_pg[lp].r[r].label))) break;
        }
        CHECK(r < g_pg[lp].n, "no cut label on Display");
        if (r < g_pg[lp].n) {
            const int id = g_pg[lp].r[r].label, back = g_pg[LP_CAMERA].n - 1;  // Back stands alone; its label is another
            VbxForget(LP_CAMERA), VbxOf(LP_CAMERA), DrawRow(lp, r, 0, &d);
            CHECK(WdMsg(id) != WdBytes(MsgText(id)), "the row's own label");
            g_bloodTxt = MsgText(id), g_wfId = 0x2C;  // v4.5.0: the same for a row with a label of the game
            CHECK(WdGameMsg(0, 0x2C) != WdBytes(MsgText(id)) && WdGameMsg(0, 0x2C) != g_gameTxt, "Blood Colour: cut to its row");
            g_wfId = 0;
            CHECK(WdGameMsg(0, 0x2C) == WdBytes(MsgText(id)) && WdGameMsg(0, 0x2B) == g_gameTxt, "Blood Colour: whole elsewhere");
            g_wfId = id;
            g_vbxCuts[LP_CAMERA] = 0, DrawRow(LP_CAMERA, back, 0, &d);
            CHECK(WdMsg(id) == WdBytes(MsgText(id)), "a label stays cut after its row was drawn");
            VbxForget(LP_CAMERA);
            DrawRow(lp, r, 0, &d);
        }
        if (r < g_pg[lp].n) {
            const float was = g_vbxLabel[lp];
            VbxForget(lp), VbxOf(lp);
            CHECK(g_vbxLabel[lp] == was, "the page was measured with a cut label (%.1f, %.1f)", g_vbxLabel[lp], was);
        }
    }
    {   // 1000 swaps: English gives its own pointers and boxes, a cut text the game got stays as it was over the swap
        int bad = 0;
        for (i = 0; i < 1000; ++i) {
            const int lp = i % LP_N;
            const int r = i % g_pg[lp].n;
            Drawn d, e;
            BYTE held[WF_TEXT];
            VbxBox b;
            Words(i & 1 ? lang : fake, i & 1 ? ln : fn);
            DrawRow(lp, r, 0, &d);
            memcpy(held, d.label, 32);
            Words(NULL, 0);
            DrawRow(lp, r, 0, &e);
            PageBox(&b, lp);
            bad += e.label != MsgText(g_pg[lp].r[r].label) || memcmp(&b, &g_vbxBox[lp], sizeof b) || memcmp(held, d.label, 32);
        }
        CHECK(!bad, "%d of 1000 swaps went wrong", bad);
    }
    {   // English on a page that does not fit (a player's own long name): v3.94.0's box and the whole text, as ever
        const int lp = LP_DISPLAY, k = (int)g_pg[lp].r[DISP_VAL].v[0] - MSG_BASE, kl = g_pg[lp].r[DISP_VAL].label - MSG_BASE;
        BYTE *was = g_txt[k], *wasL = g_txt[kl], other[300], label[300];
        const LONG cuts = g_wfCuts;
        VbxBox b;
        Drawn d;
        g_txt[k] = other;
        Encode(other, sizeof other, "A name of a device with many more letters than the page has room for");
        g_txt[kl] = label, Encode(label, sizeof label, "A label that is much too long for the page");
        VbxForget(lp), DrawRow(lp, DISP_VAL, 0, &d);
        PageBox(&b, lp);
        CHECK(!b.fits && !memcmp(&b, &g_vbxBox[lp], sizeof b) && d.value == other && d.label == label && g_wfCuts == cuts, "English: a wide value is not drawn as in v3.94.0");
        g_txt[k] = was, g_txt[kl] = wasL, VbxForget(lp);
    }
    CheckEnglish();
    CHECK(!g_logLen || !strstr(g_logBuf, "fault"), "a fault: %s", g_logBuf);
    printf("%d checks, %d failed\n", g_checks, g_fails);
    return g_fails ? 1 : 0;
}
