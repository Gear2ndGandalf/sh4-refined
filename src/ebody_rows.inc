// v3.94.0 MENU: Controls > Room 302 > Eileen's Body: the settings ([Room302] Eileen*), their rows (OP_R302, after Henry's) and the
// one-time copy of the user's values from SH4PlayableEileen.ini. Pure part: ebody_rows_sim.h. ebody.inc decides g_ebHost.

static LONG EaTaken(void);           // v3.98.0 ARM: earm.inc: bit 16 is ours
static LONG EvTaken(void);           // v3.98.0 MOVE: emove.inc: bit 32 is ours
#define EY_ROWS_OLD 5                // v3.98.0 ARM: her rows with a Playable Eileen that keeps the hand and the movement
#define EY_GIVE_PE ((1u << 16) | 45u)  // v3.98.0 JOIN: the first Playable Eileen that can give bits 16 and 32 (was EY_HAND_PE, EY_PAD_PE_VER)
// v3.98.0 JOIN: the bit a key belongs to besides her body's (0: none), and whether that bit is ours
static LONG EyBit(int k) { return EyArmKey(k) ? (LONG)R3_EARM : k == EYK_PAD ? (LONG)R3_EMOVE : 0; }
static int EyBitOurs(int k) { return EyArmKey(k) ? EaTaken() != 0 : k == EYK_PAD ? EvTaken() != 0 : 1; }
static float g_eyVal[EYK_N], g_eySnap[EYK_N];
static int g_eyRead, g_eyCopied;
static int g_eySaid[EYK_N];          // an ini value out of range or not a number was logged
static int g_eyRowN;                 // rows of ours on OP_R302 (0: no Playable Eileen, no page)

static void EyText(float v, char *out, size_t n) { sprintf_s(out, n, "%g", (double)v); }
static void EyReadKey(int k)         // (never adds a key: a missing one is what EyTick copies)
{
    char buf[48];
    float v;
    int r;
    if (g_iniFallback || (GetPrivateProfileStringA("Room302", kEyKey[k], "\x01", buf, sizeof buf, g_iniPath) == 1 && buf[0] == 1)) {
        if (!g_eyRead) g_eyVal[k] = kEyDefault[k];  // (fallback later: keep what the session holds)
        return;
    }
    r = EyParse(k, buf, &v);
    if (r != 1 && !g_eySaid[k]++) {
        char t[16];
        EyText(v, t, sizeof t);
        Log("eileen's body: [Room302] %s=%s is %s: %s used", kEyKey[k], buf, r < 0 ? "not a number" : "out of range", t);
    }
    g_eyVal[k] = v;
}
static void EyReadIni(void)
{
    int k;
    for (k = 0; k < EYK_N; ++k) EyReadKey(k);
    g_eyRead = 1;
}
static void EyEnsure(void)
{
    if (!g_eyRead) EyReadIni();
}
static float EyVal(int k)
{
    EyEnsure();
    return k >= 0 && k < EYK_N ? g_eyVal[k] : 0.0f;
}
static int EyRowOn(void) { return EyVal(EYK_BODY) != 0.0f; }
static void EySave(int k)
{
    char t[16];
    EyText(g_eyVal[k], t, sizeof t);
    if (!g_iniFallback && !WritePrivateProfileStringA("Room302", kEyKey[k], t, g_iniPath))
        Log("eileen's body: [Room302] %s could not be written (error %lu): %s for this session only", kEyKey[k], GetLastError(), t);
}
static void EySet(int k, float v, const char *why)
{
    char was[16], now[16];
    EyEnsure();
    if (k < 0 || k >= EYK_N || fabsf(v - g_eyVal[k]) < 1e-4f) return;
    EyText(g_eyVal[k], was, sizeof was);
    EyText(v, now, sizeof now);
    g_eyVal[k] = v;
    EySave(k);
    Log("eileen's body: [Room302] %s %s -> %s (%s)", kEyKey[k], was, now, why);
}
// Once a session, on the first game tick on which she is drawn by us: what our ini does not hold yet comes from hers. Her file is
// only read.
static void EyTick(void)
{
    int k, n = 0, peHas;
    if (g_eyCopied || g_ebHost != EB_HOST_US) return;
    g_eyCopied = 1;
    EyEnsure();
    peHas = GetFileAttributesA(g_r3PeIni) != INVALID_FILE_ATTRIBUTES;
    for (k = 0; k < EYK_N; ++k) {
        char ours[48], pe[48];
        float v;
        const int has = !g_iniFallback && !(GetPrivateProfileStringA("Room302", kEyKey[k], "\x01", ours, sizeof ours, g_iniPath) == 1 &&
                                            ours[0] == 1);
        if (!EyBitOurs(k)) continue;  // v3.98.0 ARM, MOVE: not before it is ours: until then hers counts, and may still change
        if (!EyCopyWanted(k, has, g_eyVal[k], g_iniCreated)) continue;
        pe[0] = 0;
        if (peHas) GetPrivateProfileStringA("Room302", kEyPeKey[k], "", pe, sizeof pe, g_r3PeIni);
        if (pe[0] && EyParse(k, pe, &v) >= 0) {
            g_eyVal[k] = v;
            ++n;
        }
        EySave(k);
    }
    Log("eileen's body: settings: %d value(s) taken from SH4PlayableEileen.ini [Room302], once (her file is not changed): "
        "EileenBody %g, EileenHideHead %g, EileenEyeHeight %g, EileenCameraAhead %g, EileenFeel %g, EileenHeadFollow %g, "
        "EileenBodyDown %g, EileenNearClip %g, EileenWalkPlayback %g, EileenSideStep %g, ArmReach %g, ArmReachNear %g, ArmReachDelay %g, "
        "EileenPadAnalog %g", n, g_eyVal[EYK_BODY], g_eyVal[EYK_HEAD], g_eyVal[EYK_EYE], g_eyVal[EYK_AHEAD], g_eyVal[EYK_FEEL],
        g_eyVal[EYK_FOLLOW], g_eyVal[EYK_DOWN], g_eyVal[EYK_NEAR], g_eyVal[EYK_PLAYBACK], g_eyVal[EYK_SIDESTEP], g_eyVal[EYK_ARM],
        g_eyVal[EYK_ARMNEAR], g_eyVal[EYK_ARMDELAY], g_eyVal[EYK_PAD]);  // v3.98.0 JOIN: by name, + the hand and EileenPadAnalog
}

// ---------------------------------------------------------------- the rows
static DWORD g_eyIds[EY_UI_N][EY_EYE_N];
static int g_eyRowD[EY_UI_N], g_eyGreyOld, g_eyGreyPeDoes, g_eyGreyNa;
static int EyRowLive(int k) { return g_ebHost == EB_HOST_US && EyBitOurs(k); }  // v3.98.0 ARM, MOVE: k
static int EyGet(int k) { return EyIndex(k, EyVal(k), NULL); }
static int EyStep(int k)
{
    int v, exact, i;
    if (!EyRowLive(k)) return GreyRowBuzz();
    i = EyIndex(k, EyVal(k), &exact);
    if (exact) {
        v = StepValue(i, kEyCount[k]);
        if (v >= 0) EySet(k, EyListVal(k, v), "Options");
        return 0;
    }
    v = StepValue(1, 3);  // between two values: only the direction is asked (0 = left, 2 = right)
    if (v < 0) return 0;
    v = EyNext(k, EyVal(k), v > 1 ? 1 : -1);
    if (v >= 0) EySet(k, EyListVal(k, v), "Options");
    return 0;
}
static int EyDescOf(int k)
{
    const LONG h = g_ebHost;
    if (h == EB_HOST_US && EyRowLive(k)) return g_eyRowD[k];
    // v3.98.0 MOVE, JOIN: her body is ours and the hand / the movement is not: she kept it, or gave it and our hook is not in
    if (h == EB_HOST_US) return g_r3Yield && (g_r3Yield->yield & EyBit(k)) ? g_eyGreyNa : g_eyGreyPeDoes;
    return h == EB_HOST_OLD_PE || h == EB_HOST_WAIT ? g_eyGreyOld : h == EB_HOST_PE_NO ? g_eyGreyPeDoes : g_eyGreyNa;
}
#define EY_ROW(n) \
    static int __cdecl EyIn##n(BYTE *c, int k) { (void)c; (void)k; return EyStep(n); } \
    static int __cdecl EyGet##n(void) { return EyGet(n); } \
    static int __cdecl EyDesc##n(void) { return EyDescOf(n); }
EY_ROW(0) EY_ROW(1) EY_ROW(2) EY_ROW(3) EY_ROW(4)
EY_ROW(5) EY_ROW(6) EY_ROW(7)  // v3.98.0 ARM
EY_ROW(8)  // v3.98.0 MOVE: EYK_PAD
// R3PresRow: the records after Henry's (the layout finds them by their inputs); returns the next free row. Without Playable
// Eileen there is no Eileen: no records, so the layout leaves the page and its folder row out.
static int EyPresRows(DWORD *t, int n)
{
    static const void *const kIn[EY_UI_N] = { EyIn0, EyIn1, EyIn2, EyIn3, EyIn4,
        EyIn5, EyIn6, EyIn7, EyIn8 };  // v3.98.0 ARM, MOVE
    static const void *const kGet[EY_UI_N] = { EyGet0, EyGet1, EyGet2, EyGet3, EyGet4,
        EyGet5, EyGet6, EyGet7, EyGet8 };  // v3.98.0 ARM, MOVE
    static const void *const kDesc[EY_UI_N] = { EyDesc0, EyDesc1, EyDesc2, EyDesc3, EyDesc4,
        EyDesc5, EyDesc6, EyDesc7, EyDesc8 };  // v3.98.0 ARM, MOVE
    static const char *const kLabel[EY_UI_N] = { OLW_EILEENBODY_SHOW_BODY_L, OLW_EILEENBODY_HIDE_HEAD_L, OLW_EILEENBODY_EYE_HEIGHT_L,
                                                 OLW_EILEENBODY_CAMERA_AHEAD_L, OLW_EILEENBODY_CAMERA_FEEL_L,
        OLW_EILEENBODY_ARM_REACH_L, OLW_EILEENBODY_ARM_REACH_NEAR_L, OLW_EILEENBODY_ARM_REACH_DELAY_L,  // v3.98.0 ARM
        OLW_EILEENBODY_ANALOG_WALK_L };  // v3.98.0 MOVE
    static const char *const kDescT[EY_UI_N] = { OLW_EILEENBODY_SHOW_BODY_D, OLW_EILEENBODY_HIDE_HEAD_D, OLW_EILEENBODY_EYE_HEIGHT_D,
                                                 OLW_EILEENBODY_CAMERA_AHEAD_D, OLW_EILEENBODY_CAMERA_FEEL_D,
        OLW_EILEENBODY_ARM_REACH_D, OLW_EILEENBODY_ARM_REACH_NEAR_D, OLW_EILEENBODY_ARM_REACH_DELAY_D,  // v3.98.0 ARM
        OLW_EILEENBODY_ANALOG_WALK_D };  // v3.98.0 MOVE
    static const char *const kV[EY_UI_N][EY_EYE_N] = {
        { OLW_EILEENBODY_SHOW_BODY_V_OFF, OLW_EILEENBODY_SHOW_BODY_V_ON },
        { OLW_EILEENBODY_HIDE_HEAD_V_OFF, OLW_EILEENBODY_HIDE_HEAD_V_ON },
        { OLW_EILEENBODY_EYE_HEIGHT_V_GAME, OLW_EILEENBODY_EYE_HEIGHT_V_282, OLW_EILEENBODY_EYE_HEIGHT_V_292,
          OLW_EILEENBODY_EYE_HEIGHT_V_302, OLW_EILEENBODY_EYE_HEIGHT_V_312, OLW_EILEENBODY_EYE_HEIGHT_V_322,
          OLW_EILEENBODY_EYE_HEIGHT_V_332, OLW_EILEENBODY_EYE_HEIGHT_V_342, OLW_EILEENBODY_EYE_HEIGHT_V_352,
          OLW_EILEENBODY_EYE_HEIGHT_V_360 },
        { OLW_EILEENBODY_CAMERA_AHEAD_V_0, OLW_EILEENBODY_CAMERA_AHEAD_V_5, OLW_EILEENBODY_CAMERA_AHEAD_V_10,
          OLW_EILEENBODY_CAMERA_AHEAD_V_15, OLW_EILEENBODY_CAMERA_AHEAD_V_20, OLW_EILEENBODY_CAMERA_AHEAD_V_30,
          OLW_EILEENBODY_CAMERA_AHEAD_V_40 },
        { OLW_EILEENBODY_CAMERA_FEEL_V_0, OLW_EILEENBODY_CAMERA_FEEL_V_0_25, OLW_EILEENBODY_CAMERA_FEEL_V_0_5,
          OLW_EILEENBODY_CAMERA_FEEL_V_0_75, OLW_EILEENBODY_CAMERA_FEEL_V_1, OLW_EILEENBODY_CAMERA_FEEL_V_1_25,
          OLW_EILEENBODY_CAMERA_FEEL_V_1_5, OLW_EILEENBODY_CAMERA_FEEL_V_1_75, OLW_EILEENBODY_CAMERA_FEEL_V_2 },
        // v3.98.0 ARM
        { OLW_EILEENBODY_ARM_REACH_V_OFF, OLW_EILEENBODY_ARM_REACH_V_ON },
        { OLW_EILEENBODY_ARM_REACH_NEAR_V_0, OLW_EILEENBODY_ARM_REACH_NEAR_V_0_2, OLW_EILEENBODY_ARM_REACH_NEAR_V_0_35,
          OLW_EILEENBODY_ARM_REACH_NEAR_V_0_5, OLW_EILEENBODY_ARM_REACH_NEAR_V_0_75, OLW_EILEENBODY_ARM_REACH_NEAR_V_1 },
        { OLW_EILEENBODY_ARM_REACH_DELAY_V_0, OLW_EILEENBODY_ARM_REACH_DELAY_V_0_2, OLW_EILEENBODY_ARM_REACH_DELAY_V_0_35,
          OLW_EILEENBODY_ARM_REACH_DELAY_V_0_5, OLW_EILEENBODY_ARM_REACH_DELAY_V_1, OLW_EILEENBODY_ARM_REACH_DELAY_V_1_5 },
        { OLW_EILEENBODY_ANALOG_WALK_V_OFF, OLW_EILEENBODY_ANALOG_WALK_V_ON } };  // v3.98.0 MOVE
    const int rows = g_r3PeVer >= EY_GIVE_PE ? EY_UI_N : EY_ROWS_OLD;  // v3.98.0 ARM, MOVE: an older Playable Eileen never gives them: the page as it was
    int k, i;
    g_eyRowN = 0;
    if (!g_r3Pe) return n;
    g_eyGreyOld = Ol4Add(OLW_EB_OLD_PE), g_eyGreyPeDoes = Ol4Add(OLW_EB_PE_DOES);
    g_eyGreyNa = Ol4Add(OLW_R302_NA);
    for (k = 0; k < rows; ++k) {
        for (i = 0; i < kEyCount[k]; ++i) g_eyIds[k][i] = (DWORD)Ol4Add(kV[k][i]);
        g_eyRowD[k] = Ol4Add(kDescT[k]);
        FillRow(t + 7 * n++, kIn[k], kGet[k], g_eyIds[k], kEyCount[k], Ol4Add(kLabel[k]), kDesc[k]);
    }
    g_eyRowN = rows;
    return n;
}
static int EyRowGrey(int k) { return k >= 0 && k < EY_UI_N && !EyRowLive(k); }
static void EySnapshot(void)
{
    int k;
    if (!g_iniFallback || !g_eyRead) EyReadIni();  // an ini edit since: the rows show it
    for (k = 0; k < EYK_N; ++k) g_eySnap[k] = g_eyVal[k];
}
static int EyRowChanged(int k) { return g_snapOn && k >= 0 && k < EY_UI_N && fabsf(g_eyVal[k] - g_eySnap[k]) >= 1e-4f; }
static int EyChanged(void)
{
    int k;
    for (k = 0; k < EY_UI_N; ++k)
        if (EyRowChanged(k)) return 1;
    return 0;
}
static void EyDiscard(void)  // (the exact value of before, also one between the row's values)
{
    int k;
    if (!g_snapOn) return;
    for (k = 0; k < EY_UI_N; ++k) EySet(k, g_eySnap[k], "discarded");
}
