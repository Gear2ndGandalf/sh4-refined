// lens_host_test.c: v3.93 LENS: the Lens Effect's host (lens.inc), its two rows (fxrows.inc) and the way of the old Grain Type Rain into it (an
// ini, a preset, a pack's undo record), over the whole mod source. SH4Refined.ini is a list in memory, the game's memory a blank block at
// 0x400000 (the program starts itself a second time to get it), the device a stand-in that keeps states and counts draws and copies.
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include <string.h>
static BOOL TestWpps(const char *sect, const char *key, const char *val, const char *path);
static DWORD TestGpps(const char *sect, const char *key, const char *def, char *out, DWORD n, const char *path);
static UINT TestGpi(const char *sect, const char *key, int def, const char *path);
#define GetPrivateProfileIntA TestGpi
#undef WritePrivateProfileStringA
#undef GetPrivateProfileStringA
#define WritePrivateProfileStringA TestWpps
#define GetPrivateProfileStringA TestGpps
#include "../src/sh4windowmod.c"

static int g_bad, g_n, g_ro, g_left = -1;  // g_left: the game ends after so many writes (-1: it does not)
#define CK(c, ...) do { ++g_n; if (!(c)) { ++g_bad; if (g_bad < 60) { printf("BAD line %d: ", __LINE__); printf(__VA_ARGS__); printf("\n"); } } } while (0)
static struct { char s[32], k[48], v[128]; int on; } g_ini[600];
static int IniAt(const char *s, const char *k)
{
    int i;
    for (i = 0; i < 600; ++i)
        if (g_ini[i].on && !_stricmp(g_ini[i].s, s) && !_stricmp(g_ini[i].k, k)) return i;
    return -1;
}
static BOOL TestWpps(const char *sect, const char *key, const char *val, const char *path)
{
    int i;
    (void)path;
    if (g_ro || g_left == 0) return FALSE;
    if (g_left > 0) --g_left;
    if (!sect || !key) return TRUE;
    i = IniAt(sect, key);
    if (!val) { if (i >= 0) g_ini[i].on = 0; return TRUE; }
    if (i < 0) for (i = 0; i < 599 && g_ini[i].on; ++i) {}
    g_ini[i].on = 1, strcpy_s(g_ini[i].s, 32, sect), strcpy_s(g_ini[i].k, 48, key), strncpy_s(g_ini[i].v, 128, val, _TRUNCATE);
    return TRUE;
}
static DWORD TestGpps(const char *sect, const char *key, const char *def, char *out, DWORD n, const char *path)
{
    const int i = sect && key ? IniAt(sect, key) : -1;
    (void)path;
    strncpy_s(out, n, i >= 0 ? g_ini[i].v : def ? def : "", _TRUNCATE);
    return (DWORD)strlen(out);
}
static UINT TestGpi(const char *sect, const char *key, int def, const char *path) { const int i = IniAt(sect, key); (void)path; return i < 0 ? (UINT)def : (UINT)atoi(g_ini[i].v); }
static const char *Ini(const char *k) { const int i = IniAt("ScreenEffects", k); return i < 0 ? "(none)" : g_ini[i].v; }
static void SetKey(const char *k, const char *v) { TestWpps("ScreenEffects", k, v, ""); }
#define D(a) (*(DWORD *)(ULONG_PTR)(a))
#define FL(a) (*(float *)(ULONG_PTR)(a))

// ---- the device
typedef struct Obj { void **vt; int ref, kind; UINT w, h; DWORD *mem; DWORD ms, fmt; } Obj;  // kind 0 a surface, 1 a texture
static void *g_ovt[32], *g_dvt[128], **g_devObj = g_dvt;
static Obj g_back = { g_ovt, 1, 0, 1280, 720 }, g_copySurf = { g_ovt, 1, 0, 2048, 1024 }, g_copyTex = { g_ovt, 1, 1, 2048, 1024 }, g_other = { g_ovt, 1, 0, 64, 64 };
static struct { DWORD rs[256], ts[8][32], vs, ps; Obj *tex[4], *vb; UINT stride; Viewport8 vp; } S;
static int g_draws, g_tris, g_copies, g_made, g_failMake, g_failCopy, g_offBack, g_nan;
static ULONG __stdcall ORef(Obj *o) { return ++o->ref; }
static ULONG __stdcall ORel(Obj *o) { return --o->ref; }
static HRESULT __stdcall OLevel(Obj *t, UINT l, Obj **s) { (void)t, (void)l; ++g_copySurf.ref; *s = &g_copySurf; return 0; }
static HRESULT __stdcall ODesc(Obj *t, FxSurfDesc8 *o) { memset(o, 0, sizeof *o); o->fmt = t->fmt ? t->fmt : 22, o->ms = t->ms, o->w = t->w, o->h = t->h; return 0; }
static HRESULT __stdcall OLock(Obj *t, UINT l, void *o, const RECT *r, DWORD f) { struct { int pitch; void *bits; } *q = o; (void)l, (void)r, (void)f; q->pitch = (int)(4 * t->w), q->bits = t->mem; return 0; }
static HRESULT __stdcall OUnlock(Obj *t, UINT l) { (void)t, (void)l; return 0; }
static HRESULT __stdcall DMakeTex(void *d, UINT w, UINT h, UINT l, DWORD u, DWORD f, DWORD pool, Obj **o)
{
    (void)d, (void)l, (void)u;
    if (g_failMake || f != 21) return E_FAIL;
    CK(pool == 1, "a texture that is lost at a reset");
    *o = calloc(1, sizeof **o), (*o)->vt = g_ovt, (*o)->ref = 1, (*o)->kind = 1, (*o)->w = w, (*o)->h = h, (*o)->mem = calloc(w, 4 * h), ++g_made;
    return 0;
}
static HRESULT __stdcall DGetRt(void *d, Obj **o) { (void)d; *o = g_offBack ? &g_other : &g_back, ++(*o)->ref; return 0; }
static HRESULT __stdcall DGetBb(void *d, UINT i, int k, Obj **o) { (void)d, (void)i, (void)k; *o = &g_back, ++g_back.ref; return 0; }
static HRESULT __stdcall DCopy(void *d, void *s, const RECT *r, UINT n, void *t, const POINT *p) { (void)d; CK(s == &g_back && t == &g_copySurf, "what is copied");
    CK(n == 1 && r && !p && !r->left && !r->top && r->right == (LONG)g_back.w && r->bottom == (LONG)g_back.h, "v3.99.0 LENS: the whole picture as one rectangle, as 0x4036E0 (none: the wrapper stretches it over the texture)"); ++g_copies; return g_failCopy ? E_FAIL : 0; }
static HRESULT __stdcall DSetVp(void *d, const Viewport8 *v) { (void)d; S.vp = *v; return 0; }
static HRESULT __stdcall DGetVp(void *d, Viewport8 *v) { (void)d; *v = S.vp; return 0; }
static HRESULT __stdcall DSetRs(void *d, DWORD s, DWORD v) { (void)d; S.rs[s & 255] = v; return 0; }
static HRESULT __stdcall DGetRs(void *d, DWORD s, DWORD *v) { (void)d; *v = S.rs[s & 255]; return 0; }
static HRESULT __stdcall DSetTs(void *d, DWORD s, DWORD t, DWORD v) { (void)d; S.ts[s & 7][t & 31] = v; return 0; }
static HRESULT __stdcall DGetTs(void *d, DWORD s, DWORD t, DWORD *v) { (void)d; *v = S.ts[s & 7][t & 31]; return 0; }
static HRESULT __stdcall DSetTex(void *d, DWORD s, Obj *t) { (void)d; S.tex[s & 3] = t; return 0; }
static HRESULT __stdcall DGetTex(void *d, DWORD s, Obj **t) { (void)d; if ((*t = S.tex[s & 3]) != NULL) ++(*t)->ref; return 0; }
static HRESULT __stdcall DSetVs(void *d, DWORD v) { (void)d; S.vs = v; return 0; }
static HRESULT __stdcall DGetVs(void *d, DWORD *v) { (void)d; *v = S.vs; return 0; }
static HRESULT __stdcall DSetPs(void *d, DWORD v) { (void)d; S.ps = v; return 0; }
static HRESULT __stdcall DGetPs(void *d, DWORD *v) { (void)d; *v = S.ps; return 0; }
static HRESULT __stdcall DSetSt(void *d, UINT n, Obj *b, UINT s) { (void)d, (void)n; S.vb = b, S.stride = s; return 0; }
static HRESULT __stdcall DGetSt(void *d, UINT n, Obj **b, UINT *s) { (void)d, (void)n; if ((*b = S.vb) != NULL) ++S.vb->ref; *s = S.stride; return 0; }
static HRESULT __stdcall DSetIx(void *d, void *b, UINT s) { (void)d, (void)b, (void)s; return 0; }
static HRESULT __stdcall DGetIx(void *d, void **b, UINT *s) { (void)d; *b = NULL, *s = 0; return 0; }
static HRESULT __stdcall DUp(void *d, DWORD t, UINT n, const void *v, UINT stride)
{
    const UINT nv = t == 4 ? 3 * n : n + 2;
    UINT i;
    (void)d;
    ++g_draws, g_tris += (int)n;
    CK(S.vs == 0x144 ? stride == sizeof(SpVtx) : S.vs == 0x244 && stride == sizeof(RnV2), "the vertices are of the kind that is set (%X, %u)", S.vs, stride);
    for (i = 0; i < nv; ++i) { const float *const f = (const float *)((const BYTE *)v + i * stride); if (!(fabsf(f[0]) < 1e5f && fabsf(f[1]) < 1e5f)) g_nan = 1; }
    return 0;
}
static void Device(void)
{
    int i;
    for (i = 0; i < 4; ++i) S.tex[i] = i == 2 ? &g_copyTex : NULL;
    for (i = 0; i < 256; ++i) S.rs[i] = 1000 + i;
    for (i = 0; i < 256; ++i) S.ts[i >> 5][i & 31] = 5000 + i;
    S.vs = 0x77, S.ps = 5, S.vp.w = 1280, S.vp.h = 720, S.vp.maxZ = 1.0f;
    g_ovt[1] = ORef, g_ovt[2] = ORel, g_ovt[8] = ODesc, g_ovt[15] = OLevel, g_ovt[16] = OLock, g_ovt[17] = OUnlock;
    g_dvt[16] = DGetBb, g_dvt[20] = DMakeTex, g_dvt[28] = DCopy, g_dvt[32] = DGetRt, g_dvt[40] = DSetVp, g_dvt[41] = DGetVp, g_dvt[50] = DSetRs, g_dvt[51] = DGetRs;
    g_dvt[60] = DGetTex, g_dvt[61] = DSetTex, g_dvt[62] = DGetTs, g_dvt[63] = DSetTs, g_dvt[72] = DUp, g_dvt[76] = DSetVs, g_dvt[77] = DGetVs;
    g_dvt[85] = DSetIx, g_dvt[86] = DGetIx;  // v3.93.1 PASS: FxRestore names the indices again
    g_dvt[83] = DSetSt, g_dvt[84] = DGetSt, g_dvt[88] = DSetPs, g_dvt[89] = DGetPs;
    D(0x6E7D94) = (DWORD)(ULONG_PTR)&g_devObj, D(0x13DC3A0) = (DWORD)(ULONG_PTR)&g_copyTex;
    D(0x5D524C) = 1280, D(0x5D5250) = 720;
}

// ---- 1. the old Grain Type Rain in an ini
static int g_leftNext = -1;
static void Start(const char *type, const char *noise, const char *lens, const char *str, int ro)  // an ini, then this start's reading of it
{
    g_ro = 0;
    SetKey("NoiseType", type), SetKey("NoiseStrength", noise), SetKey("LensEffect", lens), SetKey("LensStrength", str);
    g_lensOldKind = g_lensOldStr = -1, g_fxrRead = 0, g_ro = ro, g_left = g_leftNext;
    FxrReadIni();
    g_left = g_leftNext = -1;
}
#define GOT(t, l, s) (!strcmp(Ini("NoiseType"), t) && !strcmp(Ini("LensEffect"), l) && !strcmp(Ini("LensStrength"), s))
static void TestIni(void)
{
    static const char *const kN[4] = { "Low", "Normal", "High", "Very High" };
    int i;
    for (i = 0; i < 4; ++i) {
        const int s = i > 2 ? 2 : i;
        Start("Rain", kN[i], NULL, NULL, 0);
        CK(GOT("Fine", "Rain", kLensStrName[s]) && FxrGet(FXR_LENS) == LENS_RAIN && FxrGet(FXR_LENSSTR) == s, "Rain at %s: %s %s %s", kN[i], Ini("NoiseType"), Ini("LensEffect"), Ini("LensStrength"));
        CK(!strcmp(Ini("NoiseStrength"), kN[i]), "the grain keeps its strength");
        SetKey("LensEffect", "Off"), g_lensOldKind = g_lensOldStr = -1, g_fxrRead = 0, FxrReadIni();
        CK(GOT("Fine", "Off", kLensStrName[s]) && FxrGet(FXR_LENS) == LENS_OFF, "only once: Off stays Off at the next start");
    }
    Start("rain", "High", "Frost", NULL, 0);
    CK(GOT("Fine", "Frost", "Medium") && FxrGet(FXR_LENS) == LENS_FROST, "both keys: Lens Effect's wins: %s %s %s", Ini("NoiseType"), Ini("LensEffect"), Ini("LensStrength"));
    Start("Rain", "High", "Off", "Low", 0);
    CK(GOT("Fine", "Off", "Low") && FxrGet(FXR_LENS) == LENS_OFF, "both keys, Off: stays Off");
    Start("Rain", "High", NULL, "Low", 0);
    CK(GOT("Fine", "Rain", "Low") && FxrGet(FXR_LENSSTR) == LENSS_LOW, "a strength that stands there wins");
    Start("Film", "Low", NULL, NULL, 0);
    CK(GOT("Film", "Off", "Medium") && FxrGet(FXR_LENS) == LENS_OFF && FxrGet(FXR_LENSSTR) == LENSS_NORMAL, "any other old ini: Off, Medium");
    Start("Film", "Low", "Frost", "normal", 0);  // v3.93.1 NAMES
    CK(GOT("Film", "Frost", "Medium") && FxrGet(FXR_LENSSTR) == LENSS_NORMAL, "Normal is read as Medium and written back: %s", Ini("LensStrength"));
    Start("Rain", "High", NULL, "NORMAL", 0);
    CK(GOT("Fine", "Rain", "Medium") && FxrGet(FXR_LENSSTR) == LENSS_NORMAL, "old Rain beside Normal: %s", Ini("LensStrength"));
    Start("Film", "Low", "Frost", "Normal", 1);
    CK(!strcmp(Ini("LensStrength"), "Normal") && FxrGet(FXR_LENSSTR) == LENSS_NORMAL, "an ini that cannot be written: read all the same");
    Start("Rain", "Very High", NULL, NULL, 1);
    CK(FxrGet(FXR_LENS) == LENS_RAIN && FxrGet(FXR_LENSSTR) == LENSS_HIGH && !strcmp(Ini("NoiseType"), "Rain"), "an ini that cannot be written: rain all the same");
    for (i = 0; i < 3; ++i) {  // review 393-3: the game ended between the writes: the next start finishes it
        g_leftNext = i, Start("Rain", "High", NULL, NULL, 0);
        g_lensOldKind = g_lensOldStr = -1, g_fxrRead = 0, FxrReadIni();
        CK(GOT("Fine", "Rain", "High") && FxrGet(FXR_LENS) == LENS_RAIN && FxrGet(FXR_LENSSTR) == LENSS_HIGH, "ended after %d writes: %s %s %s", i, Ini("NoiseType"), Ini("LensEffect"), Ini("LensStrength"));
    }
    Start("Stock", "Normal", "Sleet", "Huge", 0);
    CK(FxrGet(FXR_LENS) == LENS_OFF && FxrGet(FXR_LENSSTR) == LENSS_NORMAL, "nonsense: the defaults");
    CK(kFxCount[FX_NTYPE] == 6 && !strcmp(kFxName[FX_NTYPE][5], "Scan Roll") && !kFxName[FX_NTYPE][6], "Grain Type's list ends at Scan Roll");
    Start("Stock", "Normal", "Off", "Normal", 0);
    {   // v3.100.0 FOCUS: [ScreenEffects] FocusRadius, word -> preset; anything else is Normal
        static const char *const kW[] = { "Narrow", "normal", "WIDE", "Huge", "", "2" };
        static const int kV[] = { DOFRP_NARROW, DOFRP_NORMAL, DOFRP_WIDE, DOFRP_NORMAL, DOFRP_NORMAL, DOFRP_NORMAL };
        int i;
        for (i = 0; i < 6; ++i) {
            SetKey("FocusRadius", kW[i]), g_fxrRead = 0, FxrReadIni();
            CK(FxrGet(FXR_FOCUS) == kV[i], "FocusRadius=%s is preset %d (want %d)", kW[i], FxrGet(FXR_FOCUS), kV[i]);
        }
        g_dofOn = 1, g_dofFailed = 0, g_dofRad = 1, g_dofPlay = 2;
        CK(!DofRadRowWhy(), "live with Depth of Field on");
        g_dofPlay = 0;
        CK(DofRadRowWhy() && !strcmp(DofRadRowWhy(), "Needs Depth of Field on."), "grey with In Play Off");
        g_dofPlay = 2, g_dofRad = 0;
        CK(DofRadRowWhy() && !strcmp(DofRadRowWhy(), "Off in the ini: DofRadius=0."), "grey with DofRadius=0");
        g_dofRad = 1, g_dofFailed = 1;
        CK(DofRadRowWhy() != NULL, "grey when off for the session");
        g_dofFailed = 0;
        g_dofRadInKey = g_dofRadOutKey = 0, g_dofRadIn = 130.0f, g_dofRadOut = 420.0f;
        FxrSet(FXR_FOCUS, DOFRP_WIDE, 0), DofRadFollow(0.016f, 0);
        CK(g_dofRadIn > 130.0f && g_dofRadIn < 200.0f && g_dofRadOut > 420.0f && g_dofRadOut < 700.0f, "the row moves the radii, eased: %g / %g", g_dofRadIn, g_dofRadOut);
        FxrSet(FXR_FOCUS, DOFRP_NORMAL, 0);
        for (i = 0; i < 300; ++i) DofRadFollow(0.016f, 0);
        CK(g_dofRadIn == 130.0f && g_dofRadOut == 420.0f, "Normal again: exactly 130 / 420: %g / %g", g_dofRadIn, g_dofRadOut);
    }
}

// ---- 2. a preset, a pack, an undo record
static const char *Val(const PsFile *pf, const char *key) { const int i = PsFogAt(pf, key); return i < 0 ? "(none)" : pf->e[i].value; }
static PsFile g_pf;
static void Pack(const char *t)
{
    PsSkipCtx c;
    memset(&c, 0, sizeof c), c.stem = "test";
    PsParse(t, strlen(t), &g_pf, PsOnSkip, &c);
    CK(!c.n, "a key was skipped: %s", t);
}
static void TestPacks(void)
{
    int i;
    Pack("[ScreenEffects]\r\nNoiseType=Rain\r\nNoiseStrength=Low\r\n");
    CK(PsLensOld(&g_pf, 0) && !strcmp(Val(&g_pf, "NoiseType"), "Fine") && !strcmp(Val(&g_pf, "LensEffect"), "Rain") && !strcmp(Val(&g_pf, "LensStrength"), "Low") &&
       !strcmp(Val(&g_pf, "NoiseStrength"), "Low") && g_pf.n == 4, "a pack with Rain: %s %s %s", Val(&g_pf, "NoiseType"), Val(&g_pf, "LensEffect"), Val(&g_pf, "LensStrength"));
    for (i = 0; i < g_pf.n; ++i) CK(PsValueOk(&kPkKeys[g_pf.e[i].pk], g_pf.e[i].value), "a value the key takes: %s", g_pf.e[i].value);
    CK(!PsLensOld(&g_pf, 0) && !PsLensOld(&g_pf, 1), "once");
    Pack("[ScreenEffects]\r\nNoiseType=Rain\r\n");
    CK(PsLensOld(&g_pf, 0) && g_pf.n == 2 && PsFogAt(&g_pf, "LensStrength") < 0, "without a strength: the player's own stays");
    Pack("[ScreenEffects]\r\nNoiseType=Rain\r\nLensEffect=Cracks\r\nNoiseStrength=High\r\n");
    CK(PsLensOld(&g_pf, 0) && !strcmp(Val(&g_pf, "LensEffect"), "Cracks") && g_pf.n == 3, "a pack for both versions: its Lens Effect");
    Pack("[ScreenEffects]\r\nNoiseType=Film\r\n");
    CK(!PsLensOld(&g_pf, 0) && g_pf.n == 1, "another grain: left alone");
    CK(PsLensOld(&g_pf, 1) && !strcmp(Val(&g_pf, "LensEffect"), "Off") && !strcmp(Val(&g_pf, "NoiseType"), "Film"), "an old undo record takes the pack's rain away");
    Pack("[ScreenEffects]\r\nLensStrength=Normal\r\n");  // v3.93.1 NAMES: a preset, a pack or a saved look of v3.93.0
    PsLensOld(&g_pf, 0);
    CK(g_pf.n == 1 && !strcmp(Val(&g_pf, "LensStrength"), "Medium"), "a pack's Normal is Medium: %s", Val(&g_pf, "LensStrength"));
    Pack("[ScreenEffects]\r\nNoiseType=Rain\r\nNoiseStrength=Normal\r\n");
    CK(PsLensOld(&g_pf, 0) && !strcmp(Val(&g_pf, "LensStrength"), "Medium") && !strcmp(Val(&g_pf, "NoiseStrength"), "Normal"), "old Rain at Normal: %s", Val(&g_pf, "LensStrength"));
    Pack("[ScreenEffects]\r\nLensEffect=Breath\r\nLensStrength=High\r\n");
    CK(!PsLensOld(&g_pf, 1) && g_pf.n == 2, "today's keys");
}

// ---- 3. the rows
static void TestRows(void)
{
    const MfRow *e = NULL, *s = NULL;
    int i, at = -1, col = -1;
    g_fxOn = 1;
    for (i = 0; i < MfRowCount(MFP_PICTURE); ++i) {
        const MfRow *const r = MfRowAt(MFP_PICTURE, i);
        if (!strcmp(r->label, "Lens Effect")) e = r, at = i;
        if (!strcmp(r->label, "Lens Strength")) s = r;
        if (!strcmp(r->label, "Grain Colour")) col = i;
    }
    CK(e && s && at == col + 1, "both on the Picture page under the grain (%d %d)", at, col);
    if (!e || !s) return;
    *(BYTE *)0x1091AE4 = 0;
    CK(!e->why(e->arg), "Lens Effect does not need Film Grain");
    CK(s->why(s->arg) && !strcmp(s->why(s->arg), OLW_LENS_FIRST), "Lens Strength is grey while it is Off");
    CK(FxrRowOfFn((DWORD)(ULONG_PTR)FxrIn6) == FXR_LENS && FxrRowOfFn((DWORD)(ULONG_PTR)FxrIn7) == FXR_LENSSTR, "Options greys them by the same rule");
    e->set(e->arg, (float)LENS_CRACKS, 1);
    CK(!strcmp(Ini("LensEffect"), "Cracks") && !s->why(s->arg), "live and kept");
    s->set(s->arg, (float)LENSS_HIGH, 1);
    CK(!strcmp(Ini("LensStrength"), "High") && FxrGet(FXR_LENSSTR) == LENSS_HIGH, "the strength too");
    g_fxOn = 0;
    CK(e->why(e->arg) && s->why(s->arg), "grey when the screen effects are off");
    g_fxOn = 1, e->set(e->arg, 0.0f, 1), s->set(s->arg, 1.0f, 1);
}

// ---- 4. the frames
static struct { int ready, reset, resetP, step, draw, over, fault, recopied; LensDrive d; } T;
static DWORD g_px[4 * 4];
static int TReady(void *dev) { ++T.ready; return LensTexture(dev, 0, 4, 4, g_px) != NULL; }
static void TReset(int p) { ++T.reset, T.resetP = p; }
static void TStep(const LensDrive *d) { ++T.step, T.d = *d; if (T.fault) *(volatile int *)0 = 1; }
static void TDraw(void *dev, const LensDrive *d)
{
    void *f;
    int i;
    (void)d, ++T.draw, T.recopied = 0;
    CK(RnCopy(dev, &f) && f == &g_copyTex, "the frame copy");
    for (i = 0; i < 3; ++i) T.recopied += LensRecopy(dev);
}
static void TOver(void *dev, const LensDrive *d) { (void)dev; CK(d->filter == FXF_THERMAL, "over: Thermal only"); ++T.over; }
static const LensFx kTest = { TReady, TReset, TStep, TDraw, TOver };
static void Frame(double ms)  // one picture, ms after the last
{
    g_fxQb.QuadPart -= (LONGLONG)(ms * 0.001 * (double)g_fxQf.QuadPart), ++g_fxFrame, g_draws = g_tris = g_copies = 0;
    LensFrame();
}
static void Pick(int k) { FxrSet(FXR_LENS, k, 0); }
// v3.99.0 LENS: a multisampled back buffer (GOG's antialiasing=msaa_2x .. 8x): every effect draws what it draws without, under every filter; and
// without a copy (another format) every effect still shows something. The dice are the clock's: each run starts at the same moment and seed.
static void Sums(int k, int f, int *draws, int *tris, int *copies)
{
    int i;
    g_lns[0].kind = 0, g_ckSeeds = 0, *draws = *tris = *copies = 0;
    g_fx[FX_FILTER] = f;
    for (i = 0; i < 700; ++i) {
        Frame(33.333);
        if (i > 450) *draws += g_draws, *tris += g_tris, *copies += g_copies;
        g_draws = 0, LensOver(-1), *draws += i > 450 ? g_draws : 0;
    }
    (void)k;
}
static void TestSamples(void)
{
    static const int kF[4] = { 0, FXF_THERMAL, FXF_NV, FXF_NVMONO };
    static const DWORD kMs[3] = { 2, 4, 8 };
    int k, f, m, d0, t0, c0, d1, t1, c1;
    FL(0x10A0F28) = 15;
    for (k = LENS_RAIN; k < LENS_N; ++k) {
        Pick(k);
        for (f = 0; f < 4; ++f) {
            g_back.ms = 0, Sums(k, kF[f], &d0, &t0, &c0);
            CK(d0 > 249 && c0 >= 200, "%s, filter %d: %d draws, %d copies", kLensName[k], kF[f], d0, c0);
            for (m = 0; m < 3; ++m) {
                g_back.ms = kMs[m], Sums(k, kF[f], &d1, &t1, &c1);
                CK(c1 >= c0 - c0 / 10 && c1 <= c0 + c0 / 10 && t1 > t0 / 2 && t1 < 2 * t0 && d1 > d0 / 2, "%s, filter %d, %lu samples: %d draws (%d), %d triangles (%d), %d copies (%d)", kLensName[k], kF[f], kMs[m], d1, d0, t1, t0, c1, c0);
            }
            if (!f) printf("  %s: 249 frames: %d draws, %d copies; with 8 samples a pixel %d, %d\n", kLensName[k], d0, c0, d1, c1);
            g_back.fmt = 21, Sums(k, kF[f], &d1, &t1, &c1), g_back.fmt = 0;
            CK(!c1 && d1 >= 249 && t1 > 0, "%s, filter %d, no frame copy: %d draws, %d copies", kLensName[k], kF[f], d1, c1);
        }
    }
    g_back.ms = 8, g_fx[FX_FILTER] = 0;
    g_back.w = 4096, Pick(LENS_RAIN), Frame(33), Frame(33);
    CK(!g_copies, "a picture larger than the texture is not copied");
    g_back.w = 1280, g_back.ms = 0, FL(0x10A0F28) = 100, Pick(LENS_OFF);
}
// the effects that are in the table (v3.93: Frost, Breath and Cracks come at the join; an empty row is left out): 40 s each, hurt, standing and
// running, under every filter class
static void TestReal(void)
{
    static const int kF[4] = { 0, FXF_THERMAL, FXF_SKETCH, FXF_GHOST };
    static BYTE before[sizeof S];
    int k, i, f, made;
    memcpy(before, &S, sizeof S);
    for (k = LENS_RAIN; k < LENS_N; ++k) {
        int drawn = 0, most = 0, tris = 0, cop = 0, late = 0;
        if (!kLensFx[k]->ready) { printf("  %s: an empty row\n", kLensName[k]); continue; }
        Pick(k), g_nan = 0, FL(0x10A0F28) = 15, made = g_made;
        for (f = 0; f < 4; ++f) {
            g_fx[FX_FILTER] = kF[f];
            for (i = 0; i < 1200; ++i) {
                if (i > 900) FL(0x10A0F68) += 663.0f / 30;
                Frame(33.333);
                if (g_draws) ++drawn;
                if (f == 0 && i > 60 && !g_draws) ++late;
                if (g_draws > most) most = g_draws;
                if (g_tris > tris) tris = g_tris;
                if (g_copies > cop) cop = g_copies;
                LensOver(-1);
                if (kF[f] == FXF_GHOST) CK(!g_draws, "%s in Spirit Vision", kLensName[k]);
            }
        }
        g_fx[FX_FILTER] = 0;
        for (i = 0; i < 480; ++i) g_fxQb.QuadPart -= g_fxQf.QuadPart / 30, ++g_fxFrame, LensPreview(0), LensOver(1);
        g_failCopy = 1, Frame(33), g_failCopy = 0, LensBeforeReset(), Frame(33);
        printf("  %s: %d frames drawn of 4800 (%d empty without a filter), at most %d draws, %d triangles, %d copies, %d textures\n", kLensName[k], drawn, late, most, tris, cop, g_made - made);
        CK(drawn > 600 && cop <= LENS_COPIES_MAX && most <= 24 && tris < 20000, "%s: what it costs", kLensName[k]);
        CK(!g_nan && !g_lnsDead[k], "%s: no wild vertex, no fault", kLensName[k]);
        CK(!memcmp(before, &S, sizeof S) && g_copySurf.ref == 1 && g_copyTex.ref == 1 && g_back.ref == 1, "%s: states and references", kLensName[k]);
    }
    Pick(LENS_OFF), FL(0x10A0F28) = 100;
}
static void TestFrames(void)
{
    static BYTE before[sizeof S];
    int i, tris;
    g_fxOn = g_spInstalled = 1, D(0x1236D4C) = 6, D(0x1236D50) = 2, D(0xFD5C20) = 0, D(0xFD5A90) = 5, D(0xFD5A94) = 1;
    FL(0x10A0F28) = FL(0x10A0F4C) = 100;
    FxClock();
    TestReal();
    TestSamples();  // v3.99.0 LENS
    g_lnsTexDev = NULL, g_made = 0, g_rnInit[0] = g_rnInit[1] = 0;
    memcpy(before, &S, sizeof S);
    Pick(LENS_OFF), Frame(16);
    CK(!g_draws && !g_copies && !g_made, "Off: nothing at all");
    // Rain
    Pick(LENS_RAIN);
    for (i = 0; i < 240; ++i) Frame(16.667);
    tris = g_tris;
    CK(g_copies == 1 && g_draws >= 5 && tris > 200 && tris < 5000 && !g_nan, "Rain: %d copies, %d draws, %d triangles", g_copies, g_draws, tris);
    CK(!memcmp(before, &S, sizeof S), "every state as it was");
    CK(g_rn[0].step >= 476 && g_rn[0].step <= 490 && !g_rnInit[1], "4 seconds of rain in 4 seconds (%d steps)", g_rn[0].step);
    i = g_rn[0].step, D(0xFD5A94) = 2, Frame(16.667);
    CK(g_rn[0].step >= i, "it falls on through a door");
    g_failCopy = 1, Frame(16.667), g_failCopy = 0;
    CK(g_draws >= 3 && g_draws < 8 && !memcmp(before, &S, sizeof S), "a failed copy: the drops without refraction (%d)", g_draws);
    Frame(3000), i = g_rn[0].step, Frame(3000);
    CK(g_rn[0].step - i == 12, "a stall: at most a tenth of a second (%d)", g_rn[0].step - i);
    // where it is not drawn
    g_offBack = 1, Frame(16), g_offBack = 0;
    CK(!g_draws, "not into another target");
    D(0xFD5C20) = 2, Frame(16);
    CK(!g_draws, "a pause shows its picture");
    D(0xFD5C20) = 1, Frame(16);
    CK(g_draws, "in a cutscene");
    g_fx[FX_CUT] = 1, Frame(16);
    CK(!g_draws, "a cutscene with Cutscene Filter Off");
    // v3.102.0 SC302: Room 302 (stage 1 and 0x0A): its cutscenes follow the row as every other; its own looks (window, peephole, door viewer, hole) are play
    {
        static const DWORD kLook[] = { 0x69843C, 0x698468, 0x61B6B8, 0x61B86C, 0x61B790 };
        static DWORD node[3], inst[1];
        int st, k, f;
        for (st = 1; st <= 10; st += 9) {
            D(0xFD5A90) = st, D(0xFD5C20) = 1;
            for (f = 0; f < FXF_N; ++f) {  // every Filter: the same gate
                g_fx[FX_FILTER] = f;
                g_fx[FX_CUT] = 0; CK(!FxCutOff(), "stage %d filter %d: On", st, f);
                g_fx[FX_CUT] = 1; CK(FxCutOff(), "stage %d filter %d: Off", st, f);
            }
            g_fx[FX_FILTER] = 0;
            g_fx[FX_CUT] = 0, Frame(16); CK(g_draws, "stage %d: a cutscene, On", st);
            g_fx[FX_CUT] = 1, Frame(16); CK(!g_draws, "stage %d: a cutscene, Off", st);
            D(0xFD5BE8) = 1, Frame(16); CK(!!g_draws == (st == 1), "stage %d: a peephole, Off", st); D(0xFD5BE8) = 0;
            node[2] = (DWORD)(ULONG_PTR)inst, D(0xFD1990) = (DWORD)(ULONG_PTR)node;
            for (k = 0; k < 5; ++k) { inst[0] = kLook[k], Frame(16); CK(!!g_draws == (st == 1), "stage %d: look %06lX, Off", st, kLook[k]); }
            inst[0] = 0x61CBF4, Frame(16); CK(!g_draws, "stage %d: no look: The hole is blocked", st);
            D(0xFD1990) = 0;
            // the fog's side of it: the game's memory as FogFrame reads it
            g_fogCutscenes = 1, FL(0x10A0F60) = 0, FL(0x10A0F68) = 0, FL(0xFD5AF0) = 500, FL(0xFD5AF8) = 0, *(short *)0x10775C8 = 0;
            CK(!FogR302Now(DofIsRoom302(st), 1), "stage %d: a cutscene from outside has fog", st);
            CK(!FogR302Now(DofIsRoom302(st), 2), "stage %d: its pause keeps it", st);
            CK(FogR302Now(DofIsRoom302(st), 0) && FogR302Now(DofIsRoom302(st), 2), "stage %d: play has none, nor its pause", st);
            *(short *)0x10775C8 = 1; CK(FogR302Now(DofIsRoom302(st), 1), "stage %d: the way to a peephole", st); *(short *)0x10775C8 = 0;
            FL(0xFD5AF0) = 20; CK(FogR302Now(DofIsRoom302(st), 1), "stage %d: through the eyes", st);
            FL(0xFD5AF0) = 500, g_fogCutscenes = 0; CK(FogR302Now(DofIsRoom302(st), 1), "stage %d: In Cutscenes Off", st);
        }
        CK(!FogR302Now(DofIsRoom302(5), 0), "another room");
        D(0xFD5A90) = 5, FL(0xFD5AF0) = 0, D(0xFD5C20) = 1;
    }
    g_fx[FX_CUT] = 0, D(0xFD5C20) = 0;
    g_fx[FX_FILTER] = FXF_GHOST, Frame(16);
    CK(!g_draws, "not in Spirit Vision");
    g_fx[FX_FILTER] = FXF_SKETCH, Frame(16);
    CK(!g_draws, "Rain not under Memo Sketch");
    g_fx[FX_FILTER] = FXF_THERMAL, Frame(16);
    CK(g_draws, "under Thermal Vision");
    g_draws = 0, LensOver(-1);
    CK(!g_draws, "Rain has nothing over the filter");
    g_fx[FX_FILTER] = 0;
    // the rows without an effect yet
    if (!kLensFx[LENS_FROST]->ready) { Pick(LENS_FROST), Frame(16); CK(!g_draws && !g_copies, "an empty row draws nothing"); }
    // the contract, with an effect of the test's
    kLensFx[LENS_FROST] = kLensFx[LENS_CRACKS] = &kTest;
    Pick(LENS_FROST), Frame(16);
    CK(T.ready == 1 && T.reset == 1 && !T.resetP && T.step == 1 && T.draw == 1 && !T.over && T.d.dt == 0 && T.d.secs == 0, "switched on: empty, dt 0");
    CK(T.d.w == 1280 && T.d.h == 720 && T.d.unit == 1 && T.d.strength == 1 && !T.d.filter && !T.d.preview, "the drive");
    CK(T.recopied == 1 && g_copies == 2, "two copies at most (%d, %d)", T.recopied, g_copies);
    Frame(20);
    CK(T.reset == 1 && fabsf(T.d.dt - 0.020f) < 0.004f && fabsf(T.d.secs - 0.020f) < 0.004f, "dt %f secs %f", T.d.dt, T.d.secs);
    Frame(900);
    CK(T.d.dt == 0.1f, "dt at most 0.1: %f", T.d.dt);
    CK(!memcmp(before, &S, sizeof S), "every state as it was (2)");
    i = g_made, LensBeforeReset(), Frame(16);
    CK(T.reset == 2 && g_made == i, "a device reset: empty again, the textures stay");
    D(0xFD5A94) = 3, Frame(16);
    CK(T.reset == 3 && T.d.secs < 0.05f, "another room: empty again");
    FL(0x10A0F28) = 10;
    for (i = 0; i < 60; ++i) FL(0x10A0F68) += 663.0f / 60, Frame(16.667);
    CK(T.reset == 3 && T.d.hurt > 0.98f && T.d.run > 0.9f, "hurt %f, run %f", T.d.hurt, T.d.run);
    D(0xFD5C20) = 2, i = T.step, Frame(500), Frame(500), D(0xFD5C20) = 0;
    CK(T.step == i, "a pause: no step");
    Frame(16);
    CK(T.d.dt == 0 && T.reset == 3, "after the pause: it goes on where it was");
    FxrSet(FXR_LENSSTR, LENSS_HIGH, 0), g_fx[FX_FILTER] = FXF_THERMAL, Frame(16), LensOver(-1);
    CK(T.d.strength == 1.4f && T.d.filter == FXF_THERMAL && T.over == 1 && !memcmp(before, &S, sizeof S), "High, Thermal: over the filter");
    ++g_fxFrame, LensOver(-1);
    CK(T.over == 1, "over only in a frame that drew");
    Frame(16), g_lnsTexDev = NULL, g_failMake = 1, Pick(LENS_CRACKS), Frame(16), LensOver(-1);  // review 393-1
    CK(T.over == 1 && !g_draws, "another effect that is not ready: nothing of the old one over the filter (%d)", T.over);
    g_lnsTexDev = NULL, g_failMake = 0, Pick(LENS_FROST), Frame(16), LensOver(-1);
    CK(T.over == 2, "ready again: over again");
    g_fx[FX_FILTER] = FXF_SKETCH, i = T.draw, Frame(16);
    CK(T.draw == i + 1, "the others also under Memo Sketch");
    g_fx[FX_FILTER] = 0, FxrSet(FXR_LENSSTR, LENSS_NORMAL, 0);
    // the preview
    i = T.reset, g_draws = 0, ++g_fxFrame, LensPreview(0);
    CK(T.reset == i + 1 && T.resetP == 1 && T.d.preview == 1 && T.d.hurt == 0, "the page opens: its own empty state");
    { float r = 0, t = 0; int n; for (n = 0; n < 60 * 16; ++n) { g_fxQb.QuadPart -= g_fxQf.QuadPart / 60, ++g_fxFrame, LensPreview(0); if (T.d.run > r) r = T.d.run; t = T.d.secs; }
      CK(T.reset == i + 1 && r > 0.99f && t > 38 && t < 42, "a round of the demo: run %f, %f s", r, t); }
    g_fxFrame += 5, LensPreview(0);
    CK(T.reset == i + 2, "the page opened again: from the start");
    i = T.draw, ++g_fxFrame, LensPreview(FXF_GHOST);
    CK(T.draw == i, "no preview in Spirit Vision");
    // no texture, a fault
    g_lnsTexDev = NULL, g_failMake = 1, i = T.draw, Frame(16), Frame(16);
    CK(T.draw == i && !g_draws, "no texture: no effect");
    g_failMake = 0, Frame(16);
    CK(T.draw == i, "not tried every frame");
    g_lnsTexDev = NULL, Frame(16);
    CK(T.draw == i + 1, "a new device: made again");
    T.fault = 1, Frame(16), T.fault = 0, i = T.step, Frame(16);
    CK(T.step == i && !g_draws && g_lnsDead[LENS_FROST], "a fault: off for the session, the picture stays");
    Pick(LENS_CRACKS), Frame(16);
    CK(T.step == i + 1, "the other effects go on");
    CK(!memcmp(before, &S, sizeof S) && g_copySurf.ref == 1 && g_copyTex.ref == 1 && g_back.ref == 1, "states and references (%d %d %d)", g_copySurf.ref, g_copyTex.ref, g_back.ref);
    Pick(LENS_OFF);
}
int main(int argc, char **argv)
{
    (void)argv;
    if (argc < 2) {
        int tries;
        for (tries = 0; tries < 20; ++tries) {
            char exe[MAX_PATH], cmd[MAX_PATH + 32];
            STARTUPINFOA si = { sizeof si };
            PROCESS_INFORMATION pi;
            DWORD rc = 1;
            GetModuleFileNameA(NULL, exe, sizeof exe);
            sprintf_s(cmd, sizeof cmd, "\"%s\" child", exe);
            if (!CreateProcessA(exe, cmd, NULL, NULL, TRUE, CREATE_SUSPENDED, NULL, NULL, &si, &pi)) return printf("cannot start myself\n"), 1;
            if (!VirtualAllocEx(pi.hProcess, (void *)0x400000, 0x1000000, MEM_RESERVE | MEM_COMMIT, PAGE_EXECUTE_READWRITE)) {
                TerminateProcess(pi.hProcess, 9); CloseHandle(pi.hThread); CloseHandle(pi.hProcess); continue;
            }
            ResumeThread(pi.hThread);
            WaitForSingleObject(pi.hProcess, 120000);
            GetExitCodeProcess(pi.hProcess, &rc);
            CloseHandle(pi.hThread); CloseHandle(pi.hProcess);
            if (rc != 0 && rc != 1) printf("lens_host_test: the child ended with %08lX\n", rc);
            return rc != 0;
        }
        return printf("the block at 0x400000 is not free\n"), 1;
    }
    setvbuf(stdout, NULL, _IONBF, 0);
    strcpy_s(g_iniPath, sizeof g_iniPath, "X:\\none\\SH4Refined.ini");
    Device();
    TestIni();
    TestPacks();
    MfRowsInit();
    TestRows();
    TestFrames();
    printf("lens_host_test: %d checks, %d failed\n", g_n, g_bad);
    return g_bad != 0;
}
