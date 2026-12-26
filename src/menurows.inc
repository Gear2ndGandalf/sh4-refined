// menurows.inc: v3.86 M3: the floating menu's rows (contract: menu_fwd.h; lists: rooms_table.inc, items_table.inc). Everything runs on the game thread.
// A row is data. Three kinds of owner stand behind it:
//   - Refined's existing settings (MO_*): MrGet / MrSet / MrWhy call the SAME setter the Options row calls; words, counts, defaults and
//     the grey reasons come from the owner's own tables, never from a copy here;
//   - the new cheats and actions (MC_*, MQ_*): menucheat.inc (M4), called directly;
//   - the HUD's rows (HUDR_*): hudset.inc and hudset_sim.h (U6: words, keys, new-install values, grey rule, HudSetTurn).
// save 0 / save 1: a setter without a save argument is run with g_iniFallback up for the length of the call (its own "write nothing"
// path), so a drag never touches the file; after save 1 the key is written once more when the value was unchanged, because most setters
// return early then (it IS unchanged after the last live step).
// Nothing here draws, allocates or patches. A page is static data plus one long list, built in MfPageBuild.

enum { MOG_GP = 1, MOG_PC, MOG_FOG, MOG_FXR, MOG_PP, MOG_SUB, MOG_CAM, MOG_HB, MOG_HUD, MOG_ONE };  // the group, arg >> 8
#define MO(g, i) ((g) << 8 | (i))
enum { MO_NC = MO(MOG_ONE, 0), MO_GT, MO_UB, MO_STACKS, MO_BELT, MO_SHINE, MO_PURSUIT, MO_REVEAL, MO_BAROP, MO_FILTER, MO_FSTR, MO_NOISE,
       MO_DOF, MO_SHEDGE, MO_SHDARK, MO_FOV, MO_FOVFP, MO_MOUSE, MO_MSENS, MO_SEE /* v3.89 W */, MO_FPS, MO_DIF, MO_VIB, MO_VOICE, MO_NIGHT, MO_SOUND,
       MO_VISION, MO_LOCKWALK, MO_MAP, MO_DISCARD, MO_RZMON, MO_RZITEMS, MO_OUTFIT, MO_BRIGHT, MO_CONTRAST, MO_HERWEAPON,
       MO_WORLD, MO_PLACE, MO_AMOUNT, MO_ONE_END };
// actions of this file, beside MQ_*; the arg of an action or list row = action << 16 | index
enum { MRA_SEED = 100, MRA_PLACE_SAVE };  // v3.87 M2B: MRA_MORE (More in Options) is gone: it only closed the menu
#define MA(a, i) ((a) << 16 | (i))

// ---------------------------------------------------------------- the two lists as data
// An index into them is what MQ_TRAVEL / MQ_GIVE take. menucheat.inc (included before this file) has them under the same guard; they are
// made here only when it is not there (a sandbox). Rows: tools\gen_menu_rooms.py, tools\gen_menu_items.py.
#ifndef MF_TABLES_DEFINED
#define MF_TABLES_DEFINED
typedef struct { unsigned char id; const char *group; unsigned char ask; const char *name; } MfItem;  // ask 1 = a story item
typedef struct { unsigned char stage, room, door, fixed; float pos[3], yaw; const char *name; } MfRoom;
static const MfItem kMfItem[] = {
#include "items_table.inc"
};
static const MfRoom kMfRoom[] = {
#include "rooms_table.inc"
};
#define MF_NITEM ((int)(sizeof kMfItem / sizeof kMfItem[0]))
#define MF_NROOM ((int)(sizeof kMfRoom / sizeof kMfRoom[0]))
static const char *const kMfWorld[12] = { "", "Room 302", "Subway World", "Forest World", "Water Prison World", "Building World",
    "Apartment World", "Hospital World", "Apartments, later", "Final Battle", "", "Spiral Stairs" };
#endif
static int McSaveCopyOnce(void);  // menucheat_copy.inc (not in menu_fwd.h): 1 = the save is copied, 0 = refused, already said on screen

// ---------------------------------------------------------------- the worlds and the menu's own three values
static const unsigned char kMrStage[] = { 1, 2, 3, 4, 5, 6, 7, 8, 9, 11 };  // World's values; the words: kMfWorld
#define MR_WORLDS ((int)(sizeof kMrStage / sizeof kMrStage[0]))
#define MR_PLACES 5
static int g_mrWorld, g_mrPlace, g_mrAmount = 1;
static int g_mrStageSeen = -1;         // the player's stage at the last look: another one = the list starts at that world again
static int g_mrPendFps = -1, g_mrPendDif = -1, g_mrPendWeapon = -1;  // chosen, not applied yet: these act on save 1 only (a rate change, a write
                                                                      // into the save, one order to Eileen: she is "busy" from the first one on)
// v3.88 M: rows that say "When you close the menu" but would act at once: the rate, and what the standing picture still draws by its setting (Off took
// it away behind the menu). While the menu is open their choice is only shown and saved; MfRowsTick gives it to its owner when the menu has closed.
static const int kMrWait[] = { MO_FPS, MO(MOG_GP, GP_DP), MO(MOG_GP, GP_ECHO), MO(MOG_GP, GP_ECHON), MO(MOG_GP, GP_AI), MO(MOG_PP, PPE_LENS) };
#define MR_WAITS ((int)(sizeof kMrWait / sizeof kMrWait[0]))
static int g_mrWait[MR_WAITS];         // the value that waits + 1; 0 = none
static unsigned char g_mrWaitDue[MR_WAITS];  // ... and it is not in SH4Refined.ini yet
static int MrWaitIdx(int o)
{
    int k;
    for (k = 0; k < MR_WAITS; ++k)
        if (kMrWait[k] == o) return k;
    return -1;
}
static int MfRowsWait(void)
{
    int k, n = 0;
    for (k = 0; k < MR_WAITS; ++k) n += g_mrWait[k] != 0;
    return n;
}
static char g_mrSideTxt[32];           // [Camera] Side as typed in the ini when it is not one of the 13 words
static int g_mrSideCustom;

// ---------------------------------------------------------------- small helpers
#define MR_SHORT 40
static const char *MrShort(const char *s)  // a grey reason of Options in at most 40 characters: its first sentence, else cut at a word
{
    static struct { const char *src; char t[MR_SHORT + 1]; } c[32];
    static int n;
    const char *dot;
    int i;
    size_t len;
    if (!s || strlen(s) <= MR_SHORT) return s;
    for (i = 0; i < n; ++i)
        if (c[i].src == s) return c[i].t;
    dot = strstr(s, ". ");
    len = dot && dot - s + 1 <= MR_SHORT ? (size_t)(dot - s + 1) : MR_SHORT;
    if (len == MR_SHORT)
        while (len > 1 && s[len] != ' ') --len;
    i = n < 32 ? n++ : 31;
    c[i].src = s;
    memcpy(c[i].t, s, len);
    c[i].t[len] = 0;
    return c[i].t;
}
static int MrIdx(float v) { return (int)(v < 0 ? v - 0.5f : v + 0.5f); }
static int MrStageNow(void)
{
    int s = 0;
    __try {
        if (RzInGame()) s = *(volatile const int *)0xFD5A90;  // v3.87 CR2: (0xFD5AA0 is the world asked for: 0 in play)
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        s = 0;
    }
    return s;
}
static int MrPicGame(int bright)  // the brightness / contrast the game's own Options level stands for (tables of 9: level 0..8)
{
    int lv = CFG[bright ? 0x10 : 0x15];
    if (lv > 8) lv = 4;
    return ((const BYTE *)(ULONG_PTR)(bright ? 0x5C5AA8u : 0x5C5AB4u))[lv];
}

// ---------------------------------------------------------------- what an existing setting is: count, words, ini key
static int MrCount(int o)
{
    const int g = o >> 8, i = o & 0xFF;
    switch (g) {
    case MOG_GP: return i == GP_REGEN ? RG_LEVELS : kGpCount[i];
    case MOG_PC: return kPcCount[i];
    case MOG_FOG: return kFogRowN[i];
    case MOG_FXR: return kFxrCount[i];
    case MOG_PP: return kPpCount[i];
    case MOG_SUB: return kSubCount[i];
    case MOG_CAM: return i == CAMK_SIDE ? kCamOptN[CAMR_SIDE] + (g_mrSideCustom ? 1 : 0) : 2;
    case MOG_HB: return kHbCount[i];
    case MOG_HUD: return HudRowCount(i);
    }
    switch (o) {
    case MO_NC: return 3;
    case MO_PURSUIT: return EF_PURSUIT_N;
    case MO_REVEAL: return FI_MODE_N;
    case MO_FILTER: return FX_FILTERS;
    case MO_FSTR: return PVS_N;
    case MO_NOISE: return kFxCount[FX_NOISE];
    case MO_DOF: return DOF_ROW_N;
    case MO_SHEDGE: return SH_EDGE_N;
    case MO_SHDARK: return SH_DARK_N;
    case MO_FOV: return FOV_N;
    case MO_FOVFP: return FOVFP_N;
    case MO_FPS: return FPS_SHOWN;
    case MO_DIF: return DIF_N;
    case MO_VIB: return 4;
    case MO_SEE: return STW_MODES;  // v3.89 W
    case MO_NIGHT: return SND_NIGHT_N;
    case MO_SOUND: return SND_MODE_N;
    case MO_VISION: return kSkCount[0];
    case MO_RZMON: return RM_ROW_N;
    case MO_RZITEMS: return RZI_N;
    case MO_OUTFIT: return 3;
    case MO_HERWEAPON: return 6;
    case MO_WORLD: return MR_WORLDS;
    case MO_PLACE: return MR_PLACES;
    }
    return 2;  // the switches
}
// the text in SH4Refined.ini for value v (the owner's table), or NULL = this setting has no key
static const char *MrIniText(int o, float fv, char *b, size_t n)
{
    const int g = o >> 8, i = o & 0xFF, v = MrIdx(fv);
    static const char *const k01[2] = { "0", "1" };
    if (g == MOG_CAM && i != CAMK_SIDE && i != CAMK_ENABLE && i != CAMK_INVERTX && i != CAMK_INVERTY && i != CAMK_FIXED) {
        CamFmt(b, n, fv);  // the dials
        return b;
    }
    if (o == MO(MOG_HUD, HUDR_SIZE) || o == MO(MOG_HUD, HUDR_OPAC)) {  // the dials count in percent
        sprintf_s(b, n, "%d %%", v);
        return b;
    }
    if (o == MO_BAROP || o == MO_VOICE || o == MO_MSENS) {
        sprintf_s(b, n, "%d", v);
        return b;
    }
    if (v < 0 || v >= MrCount(o)) return NULL;
    switch (g) {
    case MOG_GP: return i == GP_REGEN ? kRgLevelName[v] : kGpName[i][v];
    case MOG_PC: return kPcIni[i][v];
    case MOG_FOG: return kFogRowWords[i][v];
    case MOG_FXR: return kFxrWords[i][v];
    case MOG_PP: return kPpName[i][v];
    case MOG_SUB: return kSubName[i][v];
    case MOG_HB: return kHbName[i][v];
    case MOG_CAM:
        if (i != CAMK_SIDE) return k01[v];
        if (v >= kCamOptN[CAMR_SIDE]) return g_mrSideTxt;
        CamFmt(b, n, kCamOptVal[CAMR_SIDE][v]);
        return b;
    case MOG_HUD: return HudRowWord(i, HudSetTurn(i, v));  // v3.90 HUD: v = the row's place (Charge Ring runs Off .. On)
    }
    switch (o) {
    case MO_NC: return kNcName[v];
    case MO_GT: return kGtName[v];
    case MO_UB: return kUbName[v];
    case MO_STACKS: case MO_BELT: return kInvName[v];
    case MO_SHINE: return k01[v];
    case MO_PURSUIT: return kEfPursuitName[v];
    case MO_REVEAL: return kFiModeName[v];
    case MO_FILTER: return kFxName[FX_FILTER][FxOrderAt(v)];
    case MO_FSTR: return kPvFsName[v];
    case MO_NOISE: return kFxName[FX_NOISE][v];
    case MO_DOF: return kDofRowName[v];
    case MO_SHEDGE: return kShEdgeName[v];
    case MO_SHDARK: sprintf_s(b, n, "%d", kShDarkPct[v]); return b;
    case MO_FOV: sprintf_s(b, n, "%d", kFovDeg[v]); return b;
    case MO_FOVFP: sprintf_s(b, n, "%d", kFovDeg[kFovFpIdx[v]]); return b;
    case MO_MOUSE: return kCmOnName[v];
    case MO_SEE: return kStwName[v];  // v3.89 W
    case MO_FPS: return kFpsName[v];
    case MO_VIB: return v ? kVibName[v] : NULL;  // Off is the game's own option byte, not a key
    case MO_NIGHT: return kSndNightName[v];
    case MO_SOUND: return kSndModeName[v];
    case MO_VISION: return kSkSetIni[v];
    case MO_LOCKWALK: return kLwName[v];
    case MO_MAP: return kMpName[v];
    case MO_DISCARD: return kDcName[v];
    case MO_RZMON: return kRmMonName[kRmRowMode[v]];
    case MO_RZITEMS: return kRzItemsName[v];
    case MO_OUTFIT: sprintf_s(b, n, "%d", v - 1); return b;
    }
    return NULL;
}
static int MrKey(int o, const char **sect, const char **key)  // 1 = the setting's key in SH4Refined.ini
{
    const int g = o >> 8, i = o & 0xFF;
    *sect = "Gameplay";
    *key = NULL;
    switch (g) {
    case MOG_GP: *key = i == GP_REGEN ? "Regen" : kGpIniKey[i]; return 1;
    case MOG_PC: *key = kPcIniKey[i]; return 1;
    case MOG_FOG: *sect = "ScreenEffects"; *key = i == 2 && FogCustomNow() ? "FogColour" : kFogRowKey[i]; return 1;  // v3.89 FB: Custom's own colour
    case MOG_FXR: *sect = "ScreenEffects"; *key = kFxrKey[i]; return 1;
    case MOG_PP: *sect = "ScreenEffects"; *key = kPpIniKey[i]; return 1;
    case MOG_SUB: *sect = "Subtitles"; *key = kSubIniKey[i]; return 1;
    case MOG_CAM: *sect = "Camera"; *key = kCamKey[i]; return 1;
    case MOG_HB: *key = kHbIniKey[i]; return 1;
    case MOG_HUD: *sect = HUDSET_SECTION; *key = kHudSetKey[i]; return 1;
    }
    switch (o) {
    case MO_NC: *key = "NoClip"; return 1;
    case MO_GT: *key = "GhostTeleport"; return 1;
    case MO_UB: *key = "Unbreakable"; return 1;
    case MO_STACKS: *key = "StackableItems"; return 1;
    case MO_BELT: *key = "ExtendedToolbelt"; return 1;
    case MO_PURSUIT: *key = "EnemyPursuit"; return 1;
    case MO_REVEAL: *key = "FadeIn"; return 1;
    case MO_BAROP: *key = "HealthBarOpacity"; return 1;
    case MO_VISION: *key = kSkIniKey[0]; return 1;
    case MO_LOCKWALK: *key = "LockOnWalk"; return 1;
    case MO_DISCARD: *key = "DiscardBroken"; return 1;
    case MO_SHINE: *sect = "Items"; *key = "Shine"; return 1;
    case MO_FILTER: *sect = "ScreenEffects"; *key = kFxIniKey[FX_FILTER]; return 1;
    case MO_NOISE: *sect = "ScreenEffects"; *key = kFxIniKey[FX_NOISE]; return 1;
    case MO_FSTR: *sect = "ScreenEffects"; *key = "FilterStrength"; return 1;
    case MO_DOF: *sect = "ScreenEffects"; *key = "DofPlay"; return 1;
    case MO_SHEDGE: *sect = "Shadows"; *key = "Edge"; return 1;
    case MO_SHDARK: *sect = "Shadows"; *key = "Darkness"; return 1;
    case MO_FOV: *sect = "Window"; *key = "FOV"; return 1;
    case MO_FOVFP: *sect = "Window"; *key = "FOVFirstPerson"; return 1;
    case MO_FPS: *sect = "Window"; *key = "FrameRate"; return 1;
    case MO_MOUSE: *sect = "Camera"; *key = "MouseCamera"; return 1;
    case MO_MSENS: *sect = "Camera"; *key = "MouseSensitivity"; return 1;
    case MO_SEE: *sect = "Camera"; *key = "SeeThrough"; return 1;  // v3.89 W
    case MO_VIB: *sect = "Input"; *key = "Vibration"; return 1;
    case MO_MAP: *sect = "Input"; *key = "MapShortcut"; return 1;
    case MO_VOICE: *sect = "Sound"; *key = "VoiceVolume"; return 1;
    case MO_NIGHT: *sect = "Sound"; *key = "NightMode"; return 1;
    case MO_SOUND: *sect = "Sound"; *key = "Mode"; return 1;
    case MO_RZMON: *sect = "Randomizer"; *key = kRzKey[RZS_MON]; return 1;
    case MO_RZITEMS: *sect = "Randomizer"; *key = kRzKey[RZS_ITEMS]; return 1;
    case MO_OUTFIT: *sect = "EileenOutfit"; *key = "Outfit"; return 1;
    }
    return 0;
}
static const char *MrWord(int o, int v)  // the word on the row: what the Options row shows
{
    static char t[SH_DARK_N][8];
    static const char *const kOutfit[3] = { "Default", "Dress", "Nurse" },
                             *const kHerWeapon[6] = { "None", "Purse", "Nightstick", "Riding Crop", "Chain", "Submachine Gun" },
                             *const kPlace[MR_PLACES] = { "1", "2", "3", "4", "5" };
    static char side[32];
    const int g = o >> 8, i = o & 0xFF;
    const char *w;
    if (v < 0 || v >= MrCount(o)) return "";
    if (g == MOG_HUD) return HudRowShown(i, HudSetTurn(i, v));  // v3.90 HUD: (the two dials show their number)
    if (g == MOG_PC) return kPcName[i][v];
    if (g == MOG_HB) return i == HB_K_BARS ? OlShow(OLM_HEALTHBARS_HEALTH_BARS, kHbShown[i][v]) : kHbCmvShown[v];
    if (o == MO(MOG_CAM, CAMK_SIDE)) return v < kCamOptN[CAMR_SIDE] ? kCamOptName[CAMR_SIDE][v] : "Custom";
    switch (o) {
    case MO_DIF: return kDifName[v];
    case MO_OUTFIT: return kOutfit[v];
    case MO_HERWEAPON: return kHerWeapon[v];
    case MO_WORLD: return kMfWorld[kMrStage[v]];
    case MO_PLACE: return kPlace[v];
    case MO_FOV: return kFovName[v];
    case MO_FOVFP: return kFovName[kFovFpIdx[v]];
    case MO_VIB: return kVibName[v];
    case MO_VISION: return kSkShow[v];
    case MO_SHDARK: sprintf_s(t[v], sizeof t[v], "%d %%", kShDarkPct[v]); return t[v];
    }
    w = MrIniText(o, (float)v, side, sizeof side);
    if (!w) return "";
    if (g == MOG_GP)
        return OlShow(i == GP_ECHO ? OLM_POWERS_ECHO_DOUBLES : i == GP_FOLLOW ? OLM_ENEMIES_DOOR_CHASE : i == GP_DROP ? OLM_DROPS_DROP_RATE : -1, w);
    if (o == MO_FILTER) return OlShow(OLM_EFFECTS_FILTER, w);
    if (o == MO_NOISE) return OlShow(OLM_GRAIN_STRENGTH, w);
    if (o == MO_REVEAL) return OlShow(OLM_ENEMIES_REVEAL_METHOD, w);
    return w;
}
static float MrFromIni(int o, const char *s)  // the row's value for an ini text; -1e9 = none (a test and the defaults read it)
{
    char b[32];
    const char *w;
    int v;
    const int g = o >> 8, i = o & 0xFF;
    if (g == MOG_CAM && i != CAMK_SIDE && i != CAMK_ENABLE && i != CAMK_INVERTX && i != CAMK_INVERTY && i != CAMK_FIXED) return (float)atof(s);
    if (o == MO_BAROP || o == MO_VOICE || o == MO_MSENS || o == MO(MOG_HUD, HUDR_SIZE) || o == MO(MOG_HUD, HUDR_OPAC)) return (float)atoi(s);
    for (v = 0; v < MrCount(o); ++v)
        if ((w = MrIniText(o, (float)v, b, sizeof b)) != NULL && !_stricmp(w, s)) return (float)v;
    return -1e9f;
}
static float MrDefault(int o)  // the normal value: the one Refined writes into a new SH4Refined.ini (kIniKeys)
{
    const char *sect, *key;
    int k;
    if (o == MO_DOF) return 0;     // not in kIniKeys (DofRowsMigrate): a new install starts with Off
    if (o == MO_AMOUNT) return 1;
    if (!MrKey(o, &sect, &key)) return -1e9f;
    for (k = 0; k < NKEYS; ++k)
        if (!strcmp(kIniKeys[k].section, sect) && !strcmp(kIniKeys[k].key, key)) return MrFromIni(o, kIniKeys[k].def);
    return -1e9f;
}

// Size and Opacity are dials in percent; Opacity's own list runs downwards, so it goes through U6's HudSetTurn: right raises both
static float MrHudShown(int r, int v)
{
    return (float)(r == HUDR_SIZE ? 50 + 25 * HudSetTurn(r, v) : r == HUDR_OPAC ? 10 + 10 * HudSetTurn(r, v) : HudSetTurn(r, v));  // v3.90 HUD: Charge Ring too
}
static int MrHudValue(int r, int shown)
{
    return r == HUDR_SIZE ? HudSetTurn(r, HudSetClamp(r, (shown - 50 + 12) / 25)) : r == HUDR_OPAC ? HudSetTurn(r, HudSetClamp(r, (shown - 10 + 5) / 10)) : HudSetTurn(r, HudSetClamp(r, shown));
}

// ---------------------------------------------------------------- the trio for the existing settings
static float MrGet(int o)
{
    const int g = o >> 8, i = o & 0xFF, w = MrWaitIdx(o);
    int v;
    if (w >= 0 && g_mrWait[w]) return (float)(g_mrWait[w] - 1);  // v3.88 M
    switch (g) {
    case MOG_GP: return (float)(i == GP_REGEN && RgRowModeNow() != RGR_LEGACY ? g_rgLevel : i == GP_REGEN && g_gp[i] >= RG_LEVELS ? 0 : g_gp[i]);
    case MOG_PC: return (float)(i == PC_AMMO ? g_pcAmmo : i == PC_PACT ? g_pcPact : i == PC_GRAB ? g_pcGrab : i == PC_QC ? g_pcQc : g_pcSteal);
    case MOG_FOG: return (float)(FogRowGet(i) - (i == 2 && FogCustomNow()));  // v3.89 FB: Custom's colours have no "By Type" (MfPageBuild)
    case MOG_FXR: return (float)FxrGet(i);
    case MOG_PP: return (float)g_pp[i];
    case MOG_SUB: return (float)g_sub[i];
    case MOG_HB: return (float)g_hb[i];
    case MOG_CAM:
        if (i == CAMK_SIDE) {
            for (v = 0; v < kCamOptN[CAMR_SIDE]; ++v)
                if (g_camRaw[i] == kCamOptVal[CAMR_SIDE][v]) return (float)v;
            return (float)(g_mrSideCustom ? kCamOptN[CAMR_SIDE] : 6);
        }
        if (i == CAMK_ENABLE || i == CAMK_INVERTX || i == CAMK_INVERTY || i == CAMK_FIXED) return g_camRaw[i] != 0.0f ? 1.0f : 0.0f;
        if (i == CAMK_FOV && g_camRaw[i] == 0.0f) return kCamDefault[i];  // 0 in the ini = the game's angle, no number: the dial rests at the normal one
        return g_camRaw[i];
    case MOG_HUD:
        return MrHudShown(i, HudRowGet(i));
    }
    switch (o) {
    case MO_NC: return (float)g_ncSet;
    case MO_GT: return (float)g_gtSet;
    case MO_UB: return (float)g_ubOn;
    case MO_STACKS: return (float)g_invStSet;
    case MO_BELT: return (float)g_invTbSet;
    case MO_SHINE: return (float)g_sparkleOn;
    case MO_PURSUIT: return (float)g_enmPursuit;
    case MO_REVEAL: return (float)g_fiMode;
    case MO_BAROP: return (float)HboPct(HbxGet(HBX_OPAC));
    case MO_FILTER: return (float)FxOrderPos((int)g_fx[FX_FILTER]);
    case MO_FSTR: return (float)(PvFsLocked((int)g_fx[FX_FILTER]) && g_pvFsFloorOn ? PVS_ULTRA : g_pvFs);  // a special filter always draws in full
    case MO_NOISE: return (float)g_fx[FX_NOISE];
    case MO_DOF: return (float)g_dofPlay;
    case MO_SHEDGE: return (float)g_shEdge;
    case MO_SHDARK: return (float)ShDarkIndex((int)g_shDark);
    case MO_FOV: return (float)FovGet();
    case MO_FOVFP: return (float)FovFpGet();
    case MO_MOUSE: return g_cmOn ? 1.0f : 0.0f;
    case MO_MSENS: return (float)g_cmSens;
    case MO_SEE: return (float)g_stwMode;  // v3.89 W
    case MO_FPS: return (float)(g_mrPendFps >= 0 ? g_mrPendFps : g_fpsSel);
    case MO_DIF:
        if (g_mrPendDif >= 0) return (float)g_mrPendDif;
        v = DifIdxOfGame(DifRead());
        return (float)(v < 0 ? 1 : v);
    case MO_VIB: return (float)VibGet();
    case MO_VOICE: return (float)g_sndVoice;
    case MO_NIGHT: return (float)g_sndNight;
    case MO_SOUND: return (float)SndModeNow();
    case MO_VISION: return (float)g_skVal[0];
    case MO_LOCKWALK: return (float)g_lwMode;
    case MO_MAP: return (float)g_mpOn;
    case MO_DISCARD: return (float)g_dcOn;
    case MO_RZMON: return (float)RmRowOfMode((int)g_rzMon);
    case MO_RZITEMS: return (float)g_rzItems;
    case MO_OUTFIT: return (float)(eo_outfit < 0 ? 0 : eo_outfit > 0 ? 2 : 1);
    case MO_BRIGHT: case MO_CONTRAST: {
        const float m = McGet(o == MO_BRIGHT ? MC_BRIGHT : MC_CONTRAST);
        return m > 0 ? m : (float)MrPicGame(o == MO_BRIGHT);  // 0 = the game's own: the dial stands where the picture is
    }
    case MO_HERWEAPON: return g_mrPendWeapon >= 0 ? (float)g_mrPendWeapon : McGet(MC_HER_WEAPON);
    case MO_WORLD: return (float)g_mrWorld;
    case MO_PLACE: return (float)g_mrPlace;
    case MO_AMOUNT: return (float)g_mrAmount;
    }
    return 0;
}
static void MrApply(int o, float fv, int save)  // the owner's setter; with save 0 g_iniFallback is up
{
    const int g = o >> 8, i = o & 0xFF, v = MrIdx(fv);
    static const char from[] = "floating menu";
    char b[32];
    const char *t;
    switch (g) {
    case MOG_GP:
        if (i == GP_REGEN && RgRowModeNow() == RGR_PE) return;  // Playable Eileen heals her: the row is grey
        if (i == GP_REGEN && RgRowModeNow() == RGR_OWN) {
            GpLock();
            RgSetLocked(v, from);
            GpUnlock();
        } else {
            GpSet(i, v);
        }
        return;
    case MOG_PC: GpLock(); PcSetLocked(i, v); GpUnlock(); return;
    case MOG_FOG: FogSetRow(i, v + (i == 2 && FogCustomNow()), save); return;
    case MOG_FXR: FxrSet(i, v, save); return;
    case MOG_PP: PpSet(i, v, save); return;
    case MOG_SUB: SubSet(i, v); return;
    case MOG_HB: GpLock(); HbSetLocked(i, v); GpUnlock(); return;
    case MOG_CAM:
        if (!CamOurs()) return;
        t = MrIniText(o, fv, b, sizeof b);
        if (t) CamMenuKey(i, t, save);
        return;
    case MOG_HUD: HudRowSet(i, MrHudValue(i, v), save); return;  // (writes on save even if unchanged)
    }
    switch (o) {
    case MO_NC:
        if (v == 2 && !CamOtsOn()) {  // as the Options row: Fly only with an over-the-shoulder camera
            MfSay("Fly needs the shoulder camera.");
            return;
        }
        GpLock(); NcSetLocked(v); GpUnlock();
        return;
    case MO_GT: GpLock(); GtSetLocked(v); GpUnlock(); return;
    case MO_UB: GpLock(); UbSetLocked(v, from); GpUnlock(); return;
    case MO_STACKS: GpLock(); InvSetLocked(1, v); GpUnlock(); return;
    case MO_BELT:
        GpLock();
        if (v || !g_invTbSet || InvOffAllowed()) InvSetLocked(0, v);
        else MfSay("Page 2 of your Toolbelt is not empty.");
        GpUnlock();
        return;
    case MO_SHINE: SparkleUserChanged(v); return;
    case MO_PURSUIT: GpLock(); EfSetLocked(v); GpUnlock(); return;
    case MO_REVEAL: GpLock(); FiSetLocked(v); GpUnlock(); return;
    case MO_BAROP: HbxSet(HBX_OPAC, (100 - v + 5) / 10, save); return;
    case MO_FILTER: FxSet(FX_FILTER, FxOrderAt(v)); return;
    case MO_FSTR: PvFsSet(v, save); return;
    case MO_NOISE: FxSet(FX_NOISE, v); return;
    case MO_DOF: DofSetRow(0, v, save); return;
    case MO_SHEDGE: ShSet(v, save); return;
    case MO_SHDARK: ShDarkSet(kShDarkPct[v], save); return;
    case MO_FOV: SetFov(v, save, 0); return;
    case MO_FOVFP: SetFov(kFovFpIdx[v], save, 1); return;
    case MO_MOUSE: CmSet(0, v, from); return;
    case MO_MSENS: CmSet(1, v, from); return;
    case MO_SEE: StwSet(v, from); return;  // v3.89 W
    case MO_FPS:  // as FpsInput, but on save only: each change starts the rate guard again
        g_mrPendFps = v;
        if (!save) return;
        g_mrPendFps = -1;
        if (v == (int)g_fpsSel) return;
        InterlockedExchange(&g_fpsSel, v);
        if (!g_iniFallback) WritePrivateProfileStringA("Window", "FrameRate", kFpsName[v], g_iniPath);
        FpsUserChanged(kFps[v]);
        return;
    case MO_DIF:
        g_mrPendDif = v;
        if (!save) return;
        g_mrPendDif = -1;
        if (DifGrey(&g_dif, DifInGame(), DifRead()) || DifRead() == v + 1) return;
        if (!McSaveCopyOnce()) return;  // the level goes into the save: no copy, no change (the row shows the game's level again)
        DifWrite(DifRead(), v + 1);
        return;
    case MO_VIB:  // as VibIn, without its test rumble
        if (!v && CFG[0x0B]) ((void(__cdecl *)(void))0x553CF0)();  // the stock "stop all"
        CFG[0x0B] = (BYTE)(v ? 1 : 0);
        if (v) VibSetLevel(v);
        return;
    case MO_VOICE: SndSetVoice(v, from); return;
    case MO_NIGHT: SndSetNight(v, from); return;
    case MO_SOUND: SndSetMode(v, from); return;
    case MO_VISION: GpLock(); SkSetLocked(0, v, from); GpUnlock(); return;
    case MO_LOCKWALK: GpLock(); LwSetLocked(v, from); GpUnlock(); return;
    case MO_MAP: GpLock(); MpSetLocked(v, from); GpUnlock(); return;
    case MO_DISCARD: GpLock(); DcSetLocked(v, from); GpUnlock(); return;
    case MO_RZMON: GpLock(); RzSetLocked(RZS_MON, kRmRowMode[v], from); GpUnlock(); return;
    case MO_RZITEMS: GpLock(); RzSetLocked(RZS_ITEMS, v, from); GpUnlock(); return;
    case MO_OUTFIT:
        if (!save) {
            eo_outfit = v - 1;  // stored only: EoSaveOutfit would take it for saved
            return;
        }
        eo_menu_set_c(v - 1);  // always allowed: the choice for the next time she is loaded
        if (v && eo_menu_can_c() && eo_getcur() == 2 - v) eo_menu_go_c();  // she is here in the other one: changed when play goes on
        return;
    case MO_BRIGHT: case MO_CONTRAST:  // back at the game's own value = 0 = "leave it to the game"
        McSet(o == MO_BRIGHT ? MC_BRIGHT : MC_CONTRAST, v == MrPicGame(o == MO_BRIGHT) ? 0.0f : fv, save);
        return;
    case MO_HERWEAPON:
        g_mrPendWeapon = v;
        if (!save) return;
        g_mrPendWeapon = -1;
        if (MrIdx(McGet(MC_HER_WEAPON)) != v) McSet(MC_HER_WEAPON, (float)v, 1);
        return;
    case MO_WORLD: g_mrWorld = v; return;
    case MO_PLACE: g_mrPlace = v; return;
    case MO_AMOUNT: g_mrAmount = v; return;
    }
}
static void MrWaitSet(int w, int v, int save)  // v3.88 M: the menu is open: noted (and saved), not in force
{
    const char *sect, *key, *t = NULL;
    char b[32];
    g_mrWait[w] = v + 1, g_mrWaitDue[w] = 1;
    if (!save || !MrKey(kMrWait[w], &sect, &key) || (t = MrIniText(kMrWait[w], (float)v, b, sizeof b)) == NULL) return;
    if (!g_iniFallback && WritePrivateProfileStringA(sect, key, t, g_iniPath)) g_mrWaitDue[w] = 0;
    Log("floating menu: [%s] %s=%s %s, in force when the menu has closed", sect, key, t, g_mrWaitDue[w] ? "chosen (not saved yet)" : "saved");
}
static void MrSet(int o, float v, int save)
{
    const int fb = g_iniFallback, w = MrWaitIdx(o);
    float was;
    const char *sect, *key, *t;
    char b[32];
    if (!(v > -1e6f && v < 1e6f)) return;  // (NaN too)
    if (o == MO_AMOUNT) v = v < 1 ? 1.0f : v > 99 ? 99.0f : v;
    else if (o == MO_VOICE) v = v < 0 ? 0 : v > 100 ? 100.0f : v;
    else if (o == MO_BAROP) v = v < 10 ? 10.0f : v > 100 ? 100.0f : v;
    else if (o == MO_MSENS) v = v < CM_SENS_MIN ? (float)CM_SENS_MIN : v > CM_SENS_MAX ? (float)CM_SENS_MAX : v;
    else if (o >> 8 != MOG_CAM && o >> 8 != MOG_HUD && o != MO_BRIGHT && o != MO_CONTRAST &&
             (MrIdx(v) < 0 || MrIdx(v) >= MrCount(o)))
        return;
    if (w >= 0) {  // v3.88 M
        if (MfOpen()) {
            MrWaitSet(w, MrIdx(v), save);
            return;
        }
        g_mrWait[w] = g_mrWaitDue[w] = 0;  // (the menu ended by another path: at once, by the owner's setter)
    }
    was = MrGet(o);
    __try {
        if (!save) g_iniFallback = 1;  // "write nothing": the setters' own path for a read-only SH4Refined.ini
        MrApply(o, v, save);
    } __finally {
        g_iniFallback = fb;
    }
    if (!save || fb || o >> 8 == MOG_CAM || o >> 8 == MOG_HUD || MrGet(o) != was || !MrKey(o, &sect, &key)) return;  // (CamMenuKey and HudRowSet always write)
    // unchanged (a drag that ends where it is, or a step that was live already): most setters returned without writing
    t = MrIniText(o, was, b, sizeof b);
    if (t && !WritePrivateProfileStringA(sect, key, t, g_iniPath))
        Log("floating menu: [%s] %s=%s applies now but could not be saved in SH4Refined.ini (error %lu)", sect, key, t, GetLastError());
    if (o == MO_OUTFIT && t) g_eoSaved = eo_outfit;
}
static void MfRowsTick(void)  // v3.88 M: the menu has closed and the world runs again: what waited is in force now
{
    int k;
    if (!MfRowsWait() || MfOpen() || MfStands()) return;
    for (k = 0; k < MR_WAITS; ++k) {
        const int o = kMrWait[k], v = g_mrWait[k] - 1, due = g_mrWaitDue[k];
        if (v < 0) continue;
        g_mrWait[k] = g_mrWaitDue[k] = 0;
        if (due) MrSet(o, (float)v, 1);        // (it could not be saved before: the owner's own way, with its own lines)
        else if (MrIdx(MrGet(o)) == v) continue;  // back at what is in force
        else if (o == MO_FPS) InterlockedExchange(&g_fpsSel, v), FpsUserChanged(kFps[v]);
        else MrSet(o, (float)v, 0);            // (in the file already)
    }
}
static const char *MrWhy(int o)  // NULL = usable, else the reason the Options row gives, shortened
{
    const int g = o >> 8, i = o & 0xFF;
    int ok = 1;
    switch (g) {
    case MOG_GP:
        if (i == GP_REGEN) return RgRowModeNow() == RGR_PE ? "Playable Eileen heals her now." : NULL;
        if (i == GP_ECHON && g_echoReady && MrGet(MO(MOG_GP, GP_ECHO)) == 0.0f) return MrShort(kLkReason[LKR_ECHO]);
        ok = i == GP_MOVE ? g_moveOn : i == GP_MED ? g_medOn : i == GP_OHK ? g_ohkOn : i == GP_DP ? g_dpReady : i == GP_AI ? g_aiReady :
             i == GP_ECHO || i == GP_ECHON ? g_echoReady : i == GP_FOLLOW ? g_enmFollowReady : i == GP_DROP ? g_dropReady : 1;
        return ok ? NULL : MrShort(OLW_NA_GAME);
    case MOG_PC: return g_pcOn[i] ? NULL : MrShort(OLW_NA_GAME);
    case MOG_FOG: return FogRowWhy(i);  // v3.89 FB: dof.inc
    case MOG_FXR: return FxrFogWhy(i);  // v3.89 FB: fxrows.inc
    case MOG_PP: return g_ppDead || g_ppFailed[i] ? MrShort(OLW_OFF_SESSION) : NULL;
    case MOG_SUB: return g_subOn ? NULL : MrShort(OLW_NA_GAME);
    case MOG_CAM:
        if (!CamOurs()) return MrShort(OLW_CAM_PE);
        return i == CAMK_ENABLE || LkRuleOn(LKR_CAM) ? NULL : MrShort(kLkReason[LKR_CAM]);
    case MOG_HUD:
        return HudSetGrey(i, HudRowGet(HUDR_STYLE)) ? "Needs a HUD Style." : NULL;
    case MOG_HB: return NULL;
    }
    switch (o) {
    case MO_NC: ok = g_ncReady; break;
    case MO_GT: ok = GtAvail(); break;
    case MO_UB: ok = g_ubReady; break;
    case MO_STACKS: ok = g_invReady && g_invStOk; break;
    case MO_BELT: ok = g_invReady && g_invTbOk; break;
    case MO_PURSUIT: ok = EfAvail(); break;
    case MO_REVEAL: ok = g_fiReady && !g_fiFail; break;
    case MO_VISION: ok = SkAvail(); break;
    case MO_LOCKWALK: ok = g_lwReady; break;
    case MO_MAP: ok = g_mpReady; break;
    case MO_DISCARD: ok = DcAvail(); break;
    case MO_RZMON: ok = RmAvail(); break;
    case MO_RZITEMS: ok = RzAvail(); break;
    case MO_FILTER: ok = g_fxOn; break;
    case MO_BAROP: return HbxBarsOff() ? OLW_HEALTHBARS_GREY : NULL;
    case MO_FSTR:
        if (!LkRuleOn(LKR_FILTER)) return MrShort(kLkReason[LKR_FILTER]);
        return PvFsLocked((int)g_fx[FX_FILTER]) && g_pvFsFloorOn ? MrShort(OLW_FS_LOCKED_ULTRA) : NULL;
    case MO_NOISE:
        if (!g_fxOn) break;
        return LkRuleOn(LKR_GRAIN) ? NULL : MrShort(kLkReason[LKR_GRAIN]);
    case MO_DOF: return g_dofFailed ? MrShort(OLW_OFF_SESSION) : NULL;
    case MO_SHEDGE: case MO_SHDARK:
        if (g_shFailed) return MrShort(OLW_OFF_SESSION);
        return LkRuleOn(LKR_SHADOW) ? NULL : MrShort(kLkReason[LKR_SHADOW]);
    case MO_MOUSE: case MO_MSENS:
        if (!CamOurs()) return MrShort(OLW_CAM_PE);
        if (!LkRuleOn(LKR_CAM)) return MrShort(kLkReason[LKR_CAM]);
        return o == MO_MSENS && !g_cmOn ? OLW_STEERING_MOUSE_GREY : NULL;
    case MO_SEE:  // v3.89 W
        if (!CamOurs()) return MrShort(OLW_CAM_PE);
        if (!LkRuleOn(LKR_CAM)) return MrShort(kLkReason[LKR_CAM]);
        return StwDead() ? MrShort(OLW_OFF_SESSION) : NULL;
    case MO_DIF: return DifGrey(&g_dif, DifInGame(), DifRead()) ? MrShort(g_dif.faulted ? kDifLine[DIFT_FAULT] : kDifLine[DIFT_GREY]) : NULL;
    case MO_BRIGHT: return McWhy(MC_BRIGHT);
    case MO_CONTRAST: return McWhy(MC_CONTRAST);
    case MO_HERWEAPON: return McWhy(MC_HER_WEAPON);
    }
    return ok ? NULL : MrShort(OLW_NA_GAME);
}

// ---------------------------------------------------------------- actions and list rows
static int MrIdxOf(int arg) { return arg >> 16 == MQ_PLACE_GO ? g_mrPlace : arg & 0xFFFF; }
static const char *MrActWhy(int arg)
{
    const int a = arg >> 16, i = MrIdxOf(arg);
    int m;
    if (a == MRA_SEED) return RzAvail() ? NULL : MrShort(OLW_NA_GAME);
    if (a == MRA_PLACE_SAVE) return RzInGame() ? NULL : "Only in a game.";
    if (a == MQ_GIVE && (unsigned)i < (unsigned)MF_NITEM && !strcmp(kMfItem[i].group, "Weapons")) {
        m = RzGameMode();  // 0x13D1AA0: 1 and 2 = the One Weapon games, whose belt holds one weapon only
        if (m == 1 || m == 2) return "Not in One Weapon Mode.";
    }
    return McActWhy(a, i);
}

// ---------------------------------------------------------------- the pages
#define MR_NO (-1e9f)  // "take it from the owner's tables" (MfRowsInit); an M4 row without a normal value: def < lo
#define MCR(l, h, p, k, w, f, lo, hi, st, big, def, un, id) { l, h, p, k, w, f, lo, hi, st, big, def, un, McGet, McSet, McWhy, id, NULL, 0, 0, 0 }
#define MCS(l, h, p, w, f, id) MCR(l, h, p, MF_SWITCH, w, f, 0, 1, 1, 1, 0, NULL, id)
#define MOR(l, h, p, k, w, lo, hi, st, big, un, o) { l, h, p, k, w, 0, lo, hi, st, big, MR_NO, un, MrGet, MrSet, MrWhy, o, NULL, 0, 0, 0 }
#define MOS(l, h, p, w, o) MOR(l, h, p, MF_SWITCH, w, 0, 1, 1, 1, NULL, o)
#define MOC(l, h, p, w, o) MOR(l, h, p, MF_CHOICE, w, 0, 0, 1, 1, NULL, o)
#define MOA(l, h, p, w, f, a, i) { l, h, p, MF_ACTION, w, f, 0, 0, 0, 0, -1, NULL, NULL, NULL, MrActWhy, MA(a, i), NULL, 0, 0, 0 }
#define GPO(i) MO(MOG_GP, i)
#define PCO(i) MO(MOG_PC, i)
#define CAMO(i) MO(MOG_CAM, i)
#define HUDO(i) MO(MOG_HUD, i)
static char g_mrPlaceHelp[61], g_mrGoHelp[61], g_mrBackHelp[61];
// when = MF_ONCLOSE also stands for what is drawn, but not in the standing picture behind the menu (unit M2's verdict table): clocks that stand
// (Death Presence, the lens, Echo Doubles, After Shock) and things the open menu hides (the haunting's tint, the belt, the icon, the curse rings).
static MfRow g_mrDef[] = {
    // Henry
    MCR("Damage Taken", "How hard hits hurt you. 0: they do not.", MFP_HENRY, MF_DIAL, MF_NOW, MFR_CHEAT, 0, 300, 10, 50, 100, "%", MC_TAKEN),
    MCR("Damage Dealt", "How hard your hits are.", MFP_HENRY, MF_DIAL, MF_NOW, MFR_CHEAT, 10, 1000, 10, 100, 100, "%", MC_DEALT),
    MCR("Game Speed", "Only while you play. V-Sync can hold it back above 100 %.", MFP_HENRY, MF_DIAL, MF_NOW, MFR_CHEAT, 25, 200, 5, 25, 100, "%", MC_SPEED),
    MCR("Health", "Your health now.", MFP_HENRY, MF_BAR, MF_NOW, 0, 1, 100, 1, 10, 0, NULL, MC_HEALTH),
    MOA("Heal Now", "Fills your health.", MFP_HENRY, MF_NOW, 0, MQ_HEAL, 0),
    MCR("Full Health", "The most health you can have. Normal is 100.", MFP_HENRY, MF_BAR, MF_NOW, MFR_CHEAT, 50, 500, 10, 50, 100, NULL, MC_FULL_HEALTH),
    MOS("One-Hit Kill", OLW_COMBAT_ONE_HIT_KILL_D, MFP_HENRY, MF_NOW, GPO(GP_OHK)),
    MOC("Walk Speed", OLW_PLAYER_MOVE_SPEED_D, MFP_HENRY, MF_NOW, GPO(GP_MOVE)),
    MCR("Attack Speed", "How fast you swing. Very fast blows can miss.", MFP_HENRY, MF_BAR, MF_NOW, MFR_CHEAT, 25, 250, 5, 25, 100, "%", MC_ATTACK),
    MOC("Regeneration", OLW_PLAYER_REGENERATION_D, MFP_HENRY, MF_NOW, GPO(GP_REGEN)),
    MOC("Life Steal", OLW_COMBAT_LIFE_STEAL_D, MFP_HENRY, MF_NOW, PCO(PC_STEAL)),
    MOC("Dark Pact", OLW_COMBAT_DARK_PACT_D, MFP_HENRY, MF_NOW, PCO(PC_PACT)),
    MOC("Quick Charge", OLW_COMBAT_QUICK_CHARGE_D, MFP_HENRY, MF_NOW, PCO(PC_QC)),
    MOC("Grab Escape", OLW_PLAYER_GRAB_ESCAPE_D, MFP_HENRY, MF_NOW, PCO(PC_GRAB)),
    MOC("No Clip", OLW_PLAYER_NO_CLIP_D, MFP_HENRY, MF_NOW, MO_NC),
    MOS("Ghost Teleport", OLW_POWERS_GHOST_TELEPORT_D, MFP_HENRY, MF_NOW, MO_GT),
    MCR("Player Size", "Looks only. Normal in Room 302 and in cutscenes.", MFP_HENRY, MF_BAR, MF_NOW, MFR_CHEAT, 30, 300, 5, 25, 100, "%", MC_SIZE),
    MCS("Invisible Body", "You are not drawn. Enemies still find you.", MFP_HENRY, MF_NOW, MFR_CHEAT, MC_INVISIBLE),
    // Items: the settings, then the give list (MfPageBuild)
    MCR("Pistol Magazine", "Rounds in a magazine and in a box. A gun keeps its load.", MFP_ITEMS, MF_DIAL, MF_NOW, MFR_CHEAT, 1, 99, 1, 10, 10, NULL, MC_MAG_PISTOL),
    MCR("Revolver Load", "Rounds in the revolver and in a box. A gun keeps its load.", MFP_ITEMS, MF_DIAL, MF_NOW, MFR_CHEAT, 1, 99, 1, 10, 6, NULL, MC_MAG_REVOLVER),
    MCR("Rapid Fire", "How fast the pistol and the revolver shoot.", MFP_ITEMS, MF_DIAL, MF_NOW, MFR_CHEAT, 100, 900, 50, 100, 100, "%", MC_RAPID),
    MOC("Ammo Saver", OLW_COMBAT_AMMO_SAVER_D, MFP_ITEMS, MF_NOW, PCO(PC_AMMO)),
    MCS("Endless Healing", "Drinks, ampoules and kits are not used up.", MFP_ITEMS, MF_NOW, MFR_CHEAT, MC_E_HEALING),
    MCS("Endless Candles", "Holy Candles are not used up.", MFP_ITEMS, MF_NOW, MFR_CHEAT, MC_E_CANDLES),
    MCS("Endless Swords", "Swords of Obedience are not used up.", MFP_ITEMS, MF_NOW, MFR_CHEAT, MC_E_SWORDS),
    MCS("Nobody Steals", "Nobody takes items away from you.", MFP_ITEMS, MF_NOW, MFR_CHEAT, MC_NO_STEAL),
    MOS("Unbreakable", OLW_COMBAT_UNBREAKABLE_D, MFP_ITEMS, MF_NOW, MO_UB),
    MOC("Medallion Lasts", OLW_COMBAT_MEDALLION_D, MFP_ITEMS, MF_NOW, GPO(GP_MED)),
    MOC("Supply Drops", OLW_DROPS_DROP_RATE_D, MFP_ITEMS, MF_NOW, GPO(GP_DROP)),
    MOS("Item Stacks", OLW_ITEMS_ITEM_STACKS_D, MFP_ITEMS, MF_ONCLOSE, MO_STACKS),
    MOS("Extended Toolbelt", OLW_ITEMS_TOOLBELT_D, MFP_ITEMS, MF_ONCLOSE, MO_BELT),
    MOS("Item Shine", OLW_ITEMS_ITEM_SHINE_D, MFP_ITEMS, MF_NOW, MO_SHINE),
    MOA("Storage Chest", "Opens the chest.", MFP_ITEMS, MF_ONCLOSE, MFR_QUEUED, MQ_CHEST, 0),
    MOR("How Many", "For the list below. Bullets come as boxes, not one by one.", MFP_ITEMS, MF_BAR, MF_NOW, 1, 99, 1, 10, NULL, MO_AMOUNT),
    // Enemies (Health Bars and Bar Opacity are on the HUD page)
    MCR("Enemy Health", "How much enemies can take.", MFP_ENEMIES, MF_DIAL, MF_NEXTROOM, MFR_CHEAT, 10, 1000, 10, 100, 100, "%", MC_ENEMY_HP),
    MCS("Stand Still", "Enemies stop. You cannot hurt them meanwhile.", MFP_ENEMIES, MF_NOW, MFR_CHEAT, MC_STAND),
    MCS("Ignore Player", "Enemies do not notice you.", MFP_ENEMIES, MF_NOW, MFR_CHEAT, MC_IGNORE),
    MOC("Door Chase", OLW_ENEMIES_DOOR_CHASE_D, MFP_ENEMIES, MF_NOW, GPO(GP_FOLLOW)),
    MOC("Pursuit", OLW_ENEMIES_PURSUIT_D, MFP_ENEMIES, MF_NOW, MO_PURSUIT),
    MOC("Death Presence", OLW_POWERS_DEATH_PRESENCE_D, MFP_ENEMIES, MF_ONCLOSE, GPO(GP_DP)),
    MOC("Reveal Method", OLW_ENEMIES_REVEAL_METHOD_D, MFP_ENEMIES, MF_NOW, MO_REVEAL),
    // Camera
    MOR("Distance", OLW_CAMERA_DISTANCE_D, MFP_CAMERA, MF_DIAL, MF_NOW, 0, 2000, 25, 100, NULL, CAMO(CAMK_DISTANCE)),
    MOR("Height", OLW_CAMERA_HEIGHT_D, MFP_CAMERA, MF_DIAL, MF_NOW, 0, 600, 10, 50, NULL, CAMO(CAMK_HEIGHT)),
    MOR("Camera FOV", "View angle of the shoulder camera.", MFP_CAMERA, MF_DIAL, MF_NOW, 20, 120, 1, 10, "deg", CAMO(CAMK_FOV)),
    MOS("Shoulder Camera", OLW_CAMERA_CAMERA_MODE_D, MFP_CAMERA, MF_NOW, CAMO(CAMK_ENABLE)),
    MOC("Side", OLW_CAMERA_SIDE_D, MFP_CAMERA, MF_NOW, CAMO(CAMK_SIDE)),
    MOC("See Through Walls", OLW_STEERING_SEE_THROUGH_WALLS_D, MFP_CAMERA, MF_NOW, MO_SEE),  // v3.89 W
    MOR("Look Down", OLW_CAMERA_TILT_DOWN_D, MFP_CAMERA, MF_BAR, MF_NOW, -68, 68, 1, 10, "deg", CAMO(CAMK_TILTDOWN)),
    MOR("Smoothing", "How softly the camera follows. Low is softer.", MFP_CAMERA, MF_BAR, MF_NOW, 0.01f, 1, 0.01f, 0.1f, NULL, CAMO(CAMK_SMOOTHING)),
    MOR("Turn Speed", OLW_STEERING_TURN_SPEED_D, MFP_CAMERA, MF_BAR, MF_NOW, 0, 1, 0.01f, 0.1f, NULL, CAMO(CAMK_TURNSPEED)),
    MOR("Tilt Speed", OLW_STEERING_TILT_SPEED_D, MFP_CAMERA, MF_BAR, MF_NOW, 0, 1, 0.01f, 0.1f, NULL, CAMO(CAMK_TILTSPEED)),
    MOS("Invert Sideways", OLW_STEERING_INVERT_TURN_D, MFP_CAMERA, MF_NOW, CAMO(CAMK_INVERTX)),
    MOS("Invert Up/Down", OLW_STEERING_INVERT_TILT_D, MFP_CAMERA, MF_NOW, CAMO(CAMK_INVERTY)),
    MOS("Mouse Camera", OLW_STEERING_MOUSE_CAMERA_D, MFP_CAMERA, MF_NOW, MO_MOUSE),
    MOR("Mouse Speed", OLW_STEERING_MOUSE_SENSITIVITY_D, MFP_CAMERA, MF_BAR, MF_NOW, CM_SENS_MIN, CM_SENS_MAX, 1, 5, NULL, MO_MSENS),
    MOS("Fixed Cameras", OLW_CAMERA_FIXED_ANGLES_D, MFP_CAMERA, MF_ONCLOSE, CAMO(CAMK_FIXED)),
    MOC("World FOV", OLW_CONTROLS_WORLD_FOV_D, MFP_CAMERA, MF_NOW, MO_FOV),
    MOC("Room 302 FOV", OLW_CONTROLS_ROOM_302_FOV_D, MFP_CAMERA, MF_NOW, MO_FOVFP),
    // (no Freeze Camera: unit M4 did not find it safe, MC_FREEZE_CAM has no row)
    MCS("No Run Zoom", "The game's cameras do not zoom when you run.", MFP_CAMERA, MF_NOW, MFR_CHEAT, MC_NO_RUN_ZOOM),
    // Picture
    MOR("Brightness", "The notch is your Options setting.", MFP_PICTURE, MF_DIAL, MF_NOW, 60, 255, 1, 10, NULL, MO_BRIGHT),
    MOR("Contrast", "The notch is your Options setting.", MFP_PICTURE, MF_DIAL, MF_NOW, 40, 255, 1, 10, NULL, MO_CONTRAST),
    MOC("Filter", OLW_EFFECTS_FILTER_D, MFP_PICTURE, MF_NOW, MO_FILTER),
    MOC("Filter Strength", OLW_EFFECTS_FILTER_STRENGTH_D, MFP_PICTURE, MF_NOW, MO_FSTR),
    MOC("Darkness", OLW_SETUP_DARKNESS_D, MFP_PICTURE, MF_NOW, MO(MOG_FXR, FXR_DARK)),
    MOC("Bloom", OLW_EFFECTS_BLOOM_D, MFP_PICTURE, MF_NOW, MO(MOG_PP, PPE_BLOOM)),
    MOC("Colour Grade", OLW_EFFECTS_COLOUR_GRADE_D, MFP_PICTURE, MF_NOW, MO(MOG_PP, PPE_GRADE)),
    MOS("Otherworld Lens", OLW_EFFECTS_OTHERWORLD_LENS_D, MFP_PICTURE, MF_ONCLOSE, MO(MOG_PP, PPE_LENS)),
    MOC("Fog", OLW_FOG_FOG_D, MFP_PICTURE, MF_NOW, MO(MOG_FOG, 0)),
    MOC("Fog Density", OLW_FOG_DENSITY_D, MFP_PICTURE, MF_NOW, MO(MOG_FOG, 1)),
    MOC("Fog Colour", OLW_FOG_COLOUR_D, MFP_PICTURE, MF_NOW, MO(MOG_FOG, 2)),
    MOC("Fog Scatter", OLW_FOG_SCATTER_D, MFP_PICTURE, MF_NOW, MO(MOG_FOG, 3)),
    MOC("Fog Style", OLW_FOG_COMPLEX_FOG_D, MFP_PICTURE, MF_NOW, MO(MOG_FXR, FXR_STYLE)),
    MOC("Fog Wisps", OLW_FOG_WISPS_D, MFP_PICTURE, MF_NOW, MO(MOG_FXR, FXR_WISPS)),
    MOC("Ground Fog", OLW_FOG_GROUND_FOG_D, MFP_PICTURE, MF_NOW, MO(MOG_FXR, FXR_GROUND)),
    MCR("Game's Own Fog", "The fog the game itself puts in some rooms.", MFP_PICTURE, MF_SWITCH, MF_NOW, MFR_CHEAT, 0, 1, 1, 1, 1, NULL, MC_GAME_FOG),
    MOC("Depth of Field", OLW_DOF_IN_PLAY_D, MFP_PICTURE, MF_NOW, MO_DOF),
    MOC("Shadow Edge", "Hard or soft edges of the shadows.", MFP_PICTURE, MF_NOW, MO_SHEDGE),
    MOC("Shadow Darkness", "How dark shadows are.", MFP_PICTURE, MF_NOW, MO_SHDARK),
    MOC("Noise Strength", OLW_GRAIN_STRENGTH_D, MFP_PICTURE, MF_NOW, MO_NOISE),
    MCS("No Haunting Tint", "Hauntings do not colour the picture. They still hurt.", MFP_PICTURE, MF_ONCLOSE, MFR_CHEAT, MC_NO_TINT),
    // HUD
    MOR("HUD Size", "How big the health and the rings are.", MFP_HUD, MF_DIAL, MF_NOW, 50, 200, 25, 25, "%", HUDO(HUDR_SIZE)),
    MOR("HUD Opacity", "How solid the HUD is.", MFP_HUD, MF_DIAL, MF_NOW, 10, 100, 10, 20, "%", HUDO(HUDR_OPAC)),
    MOR("Bar Opacity", "How solid the enemies' health bars are.", MFP_HUD, MF_DIAL, MF_NOW, 10, 100, 10, 20, "%", MO_BAROP),
    MOC("HUD Style", "The look of the HUD.", MFP_HUD, MF_NOW, HUDO(HUDR_STYLE)),
    MOC("Health Colour", "The colour of your health.", MFP_HUD, MF_NOW, HUDO(HUDR_COLOUR)),
    MOC("Outline Colour", "The colour of the HUD's outline.", MFP_HUD, MF_NOW, HUDO(HUDR_LINE)),
    MOC("Ring Colour", "The colour of the charge ring.", MFP_HUD, MF_NOW, HUDO(HUDR_RING)),
    MOC("Charge Ring", "When the ring for charged swings shows.", MFP_HUD, MF_NOW, HUDO(HUDR_CHARGE)),
    MOC("Regen Effect", "A soft pulse while your health comes back.", MFP_HUD, MF_NOW, HUDO(HUDR_REGEN)),
    MOC("Belt Colours", "The Toolbelt's frames by kind of item.", MFP_HUD, MF_ONCLOSE, HUDO(HUDR_BELT)),
    MOC("Examine Icon", "What shows when you can look at something.", MFP_HUD, MF_ONCLOSE, HUDO(HUDR_EYE)),
    MOC("Curse Meter", OLW_HUD_CURSE_METER_D, MFP_HUD, MF_NOW, MO(MOG_HB, HB_K_CURSE)),
    MOC("Health Bars", OLW_HEALTHBARS_HEALTH_BARS_D, MFP_HUD, MF_NOW, MO(MOG_HB, HB_K_BARS)),
    // Travel: the places, then World with its rooms right below (MfPageBuild)
    MOC("Place", g_mrPlaceHelp, MFP_TRAVEL, MF_NOW, MO_PLACE),
    MOA("Remember Here", "Keeps this spot as the chosen place.", MFP_TRAVEL, MF_NOW, 0, MRA_PLACE_SAVE, 0),
    MOA("Go to Place", g_mrGoHelp, MFP_TRAVEL, MF_ONCLOSE, MFR_QUEUED | MFR_ASK, MQ_PLACE_GO, 0),
    MOA("Go Back", g_mrBackHelp, MFP_TRAVEL, MF_ONCLOSE, MFR_QUEUED | MFR_ASK, MQ_BACK, 0),
    MOC("World", "Whose rooms are listed below.", MFP_TRAVEL, MF_NOW, MO_WORLD),
    // Eileen and Cynthia (the Curse Meter is on the HUD page)
    MCR("Her Health", "Eileen's health now.", MFP_EILEEN, MF_BAR, MF_NOW, 0, 1, 100, 1, 10, 0, NULL, MC_HER_HEALTH),
    MCR("Her Curse", "How cursed Eileen is now. It changes by itself.", MFP_EILEEN, MF_BAR, MF_NOW, 0, 0, 100, 1, 10, -1, "%", MC_HER_CURSE),
    MCS("She Is Unhurt", "Eileen's health is filled all the time.", MFP_EILEEN, MF_NOW, MFR_CHEAT, MC_HER_UNHURT),
    MCS("She Is Uncursed", "Her curse goes away and does not come back.", MFP_EILEEN, MF_NOW, MFR_CHEAT, MC_HER_UNCURSED),
    MCS("She Follows", "Eileen comes along even when she is far away.", MFP_EILEEN, MF_NEXTROOM, MFR_CHEAT, MC_HER_FOLLOWS),
    MOC("Her Weapon", "What Eileen holds. She takes it when she is free.", MFP_EILEEN, MF_ONCLOSE, MO_HERWEAPON),
    MOC("Her Outfit", "Default: the game decides. The Randomizer can overrule it.", MFP_EILEEN, MF_ONCLOSE, MO_OUTFIT),
    // Settings
    MOC("Frame Rate", "More is smoother. Above 60 needs a fast PC.", MFP_SETTINGS, MF_ONCLOSE, MO_FPS),
    { "Difficulty", OLW_COMBAT_DIFFICULTY_D, MFP_SETTINGS, MF_CHOICE, MF_NOW, MFR_ASK, 0, 0, 1, 1, MR_NO, NULL, MrGet, MrSet, MrWhy, MO_DIF, NULL, 0, 0, 0 },
    MOC("Subtitle Size", OLW_SUBTITLES_SIZE_D, MFP_SETTINGS, MF_NOW, MO(MOG_SUB, SUB_SIZE)),
    MOC("Subtitle Colour", "The colour of the subtitles.", MFP_SETTINGS, MF_NOW, MO(MOG_SUB, SUB_COLOUR)),
    MOC("Vibration", OLW_CONTROLS_VIBRATION_D, MFP_SETTINGS, MF_NOW, MO_VIB),
    MOR("Voice Volume", OLW_SOUND_VOICE_VOLUME_D, MFP_SETTINGS, MF_BAR, MF_NOW, 0, 100, SND_VOICE_STEP, 20, "%", MO_VOICE),
    MOC("Night Mode", OLW_SOUND_NIGHT_MODE_D, MFP_SETTINGS, MF_NOW, MO_NIGHT),
    MOC("Sound Output", OLW_SOUND_SOUND_MODE_D, MFP_SETTINGS, MF_NOW, MO_SOUND),
    MOC("Toggle Vision", OLW_EFFECTS_TOGGLE_VISION_D, MFP_SETTINGS, MF_NOW, MO_VISION),
    MOS("Lock-On Walk", OLW_COMBAT_LOCK_ON_WALK_D, MFP_SETTINGS, MF_NOW, MO_LOCKWALK),
    MOS("Map Shortcut", OLW_CONTROLS_MAP_SHORTCUT_D, MFP_SETTINGS, MF_NOW, MO_MAP),
    MOS("Discard Broken", OLW_ITEMS_DISCARD_BROKEN_D, MFP_SETTINGS, MF_NOW, MO_DISCARD),
    MOC("Echo Doubles", OLW_POWERS_ECHO_DOUBLES_D, MFP_SETTINGS, MF_ONCLOSE, GPO(GP_ECHO)),
    MOC("Echo Count", OLW_POWERS_ECHO_COUNT_D, MFP_SETTINGS, MF_ONCLOSE, GPO(GP_ECHON)),
    MOC("After Shock", OLW_POWERS_AFTER_SHOCK_D, MFP_SETTINGS, MF_ONCLOSE, GPO(GP_AI)),
    MOC("Random Enemies", "Other enemies than usual in each room.", MFP_SETTINGS, MF_NEXTROOM, MO_RZMON),
    MOC("Random Items", "Other items than usual in each room.", MFP_SETTINGS, MF_NEXTROOM, MO_RZITEMS),
    MOA("New Seed", "Mixes the random items and enemies anew.", MFP_SETTINGS, MF_NEXTROOM, 0, MRA_SEED, 0),
    MCS("Keep Cheats", "This menu's cheats stay on at the next start.", MFP_SETTINGS, MF_NEXTSTART, 0, MC_KEEP),
};
#define MR_DEFS ((int)(sizeof g_mrDef / sizeof g_mrDef[0]))
static int g_mrFirst[MFP_N], g_mrCount[MFP_N];  // each page's part of g_mrDef

// ---------------------------------------------------------------- the two long lists
#define MR_ROOM_MAX 224  // all 212 rooms and a heading per world would fit: one world is listed at a time (43 at most)
#define MR_ITEM_MAX 104  // 92 items + 6 headings
static MfRow g_mrRoom[MR_ROOM_MAX], g_mrItem[MR_ITEM_MAX];
static char g_mrRoomHelp[MR_ROOM_MAX][61], g_mrItemHelp[MR_ITEM_MAX][61], g_mrItemName[MR_ITEM_MAX][41];
static int g_mrRooms, g_mrItems, g_mrRoomsOf = -1;
static const char *const kMrGroup[][2] = { { "Healing", "Healing" }, { "Ammunition", "Ammunition" }, { "Weapons", "Weapons" },
                                           { "Eileen", "Eileen's weapons" }, { "Other", "Other" }, { "Story items", "Story items" } };
#define MR_GROUPS ((int)(sizeof kMrGroup / sizeof kMrGroup[0]))

static void MrHelp(char *out, const char *ask, const char *plain)  // the bottom line, 60 characters
{
    strncpy_s(out, 61, ask && ask[0] ? ask : plain, 60);
}
static void MrListRow(MfRow *r, int page, const char *label, const char *help, int flags, int arg)  // arg < 0: a heading
{
    static const MfRow zero;
    *r = zero;
    r->label = label;
    r->help = help;
    r->page = (unsigned char)page;
    r->kind = (unsigned char)(arg < 0 ? MF_HEAD : MF_ITEM);
    r->when = (unsigned char)(arg < 0 ? MF_NOW : MF_ONCLOSE);
    r->flags = (unsigned char)flags;
    r->def = -1;
    r->arg = arg;
    r->why = arg < 0 ? NULL : MrActWhy;
}
static void MrBuildItems(void)
{
    int g, i, j, n = 0;
    for (g = 0; g < MR_GROUPS; ++g) {
        if (n >= MR_ITEM_MAX) break;
        MrListRow(&g_mrItem[n++], MFP_ITEMS, kMrGroup[g][1], "", 0, -1);
        for (i = 0; i < MF_NITEM && n < MR_ITEM_MAX; ++i) {
            const char *ask;
            int same = 0, nth = 1;
            if (strcmp(kMfItem[i].group, kMrGroup[g][0])) continue;
            for (j = 0; j < MF_NITEM; ++j)
                if (j != i && !strcmp(kMfItem[j].name, kMfItem[i].name)) ++same, nth += j < i;
            if (same) sprintf_s(g_mrItemName[n], sizeof g_mrItemName[n], "%.36s %d", kMfItem[i].name, nth);  // "Dirty Stone 3"
            else strncpy_s(g_mrItemName[n], sizeof g_mrItemName[n], kMfItem[i].name, 40);
            ask = McActAsk(MQ_GIVE, i);
            MrHelp(g_mrItemHelp[n], ask, kMfItem[i].ask ? "A story item: it can upset the story. Save first." : "You get it when this menu closes.");
            MrListRow(&g_mrItem[n], MFP_ITEMS, g_mrItemName[n], g_mrItemHelp[n], MFR_QUEUED | (ask || kMfItem[i].ask ? MFR_ASK : 0), MA(MQ_GIVE, i));
            ++n;
        }
    }
    g_mrItems = n;
}
static void MrBuildRooms(void)
{
    const int st = kMrStage[g_mrWorld];
    int i, n = 0;
    MrListRow(&g_mrRoom[n++], MFP_TRAVEL, "Rooms", "", 0, -1);
    for (i = 0; i < MF_NROOM && n < MR_ROOM_MAX; ++i) {
        if (kMfRoom[i].stage != st) continue;
        MrHelp(g_mrRoomHelp[n], McActAsk(MQ_TRAVEL, i), "Takes you there. The story does not follow: save first.");
        MrListRow(&g_mrRoom[n], MFP_TRAVEL, kMfRoom[i].name, g_mrRoomHelp[n], MFR_QUEUED | MFR_ASK, MA(MQ_TRAVEL, i));
        ++n;
    }
    g_mrRooms = n;
    g_mrRoomsOf = g_mrWorld;
}
static void MrPlaceTexts(void)  // the lines of Place, Go to Place and Go Back
{
    const char *n = McPlaceName(g_mrPlace);
    int i;
    if (n) sprintf_s(g_mrPlaceHelp, sizeof g_mrPlaceHelp, "Place %d: %.48s", g_mrPlace + 1, n);
    else sprintf_s(g_mrPlaceHelp, sizeof g_mrPlaceHelp, "Place %d is empty.", g_mrPlace + 1);
    MrHelp(g_mrGoHelp, McActAsk(MQ_PLACE_GO, g_mrPlace), "Takes you to the chosen place in this room.");  // v3.88 T: (no question: this room, or an empty place, which is grey)
    MrHelp(g_mrBackHelp, McActAsk(MQ_BACK, 0), "Takes you back to where you were before the last journey.");
    for (i = 0; i < g_mrCount[MFP_TRAVEL]; ++i) {  // v3.88 T: the two rows ask only when there is a question: a move inside the room does not
        MfRow *const r = &g_mrDef[g_mrFirst[MFP_TRAVEL] + i];
        const int a = r->arg >> 16;
        if (r->kind == MF_ACTION && (a == MQ_PLACE_GO || a == MQ_BACK)) r->flags = (unsigned char)(McActAsk(a, MrIdxOf(r->arg)) ? MFR_QUEUED | MFR_ASK : MFR_QUEUED);
    }
}

// ---------------------------------------------------------------- the contract
static void MfRowsInit(void)
{
    static const char *pool[384];
    static int used;
    int i, v, n;
    if (used) return;
    for (i = 0; i < MR_DEFS; ++i) {
        MfRow *const r = &g_mrDef[i];
        if (!g_mrCount[r->page]) g_mrFirst[r->page] = i;
        ++g_mrCount[r->page];
        if (r->get != MrGet) continue;
        if (r->kind == MF_CHOICE) {
            n = r->arg == MO_FPS ? FPS_N : MrCount(r->arg) + (r->arg == CAMO(CAMK_SIDE) ? 1 : 0);  // (room for 120 / 180 and for Custom)
            if (used + n > (int)(sizeof pool / sizeof pool[0])) {
                Log("floating menu: no room for the words of %s: the row shows none", r->label);  // (the test keeps this from happening)
                continue;
            }
            r->names = pool + used;
            for (v = 0; v < n; ++v)
                pool[used++] = r->arg == MO_FPS ? kFpsName[v] : r->arg == CAMO(CAMK_SIDE) && v == kCamOptN[CAMR_SIDE] ? "Custom" : MrWord(r->arg, v);
            r->count = MrCount(r->arg);
            r->hi = (float)(r->count - 1);
        }
        r->def = r->arg >> 8 == MOG_HUD ? MrHudShown(r->arg & 0xFF, kHudSetNew[r->arg & 0xFF]) : MrDefault(r->arg);  // (a new install's values)
        if (r->def < r->lo || r->def > r->hi) r->def = r->lo - 1;  // none (World, Place, Difficulty)
        if (r->arg >> 8 == MOG_CAM)  // two notches: what the Options row offers
            for (v = 0; v < CAMR_N; ++v)
                if (kCamRowKey[v] == (r->arg & 0xFF) && CamIsRange(v)) r->mark0 = kCamLo[v], r->mark1 = kCamHi[v];
    }
    MfPageBuild(MFP_ITEMS);
    MfPageBuild(MFP_TRAVEL);
}
static void MfPageBuild(int page)
{
    int i, v, d;
    if (page < 0 || page >= MFP_N) return;
    // v3.88 M: every changed choice builds its page again: what is chosen but not saved yet (Frame Rate, Her Weapon, a Side beside Custom) stays then
    if (!MfEditPending()) g_mrPendFps = g_mrPendDif = g_mrPendWeapon = -1;  // a question that was answered with No leaves nothing behind
    if (page == MFP_CAMERA && !MfEditPending()) {        // a Side of the ini that is none of the words stays reachable while the page is open
        for (v = 0; v < kCamOptN[CAMR_SIDE] && g_camRaw[CAMK_SIDE] != kCamOptVal[CAMR_SIDE][v]; ++v) {}
        g_mrSideCustom = v == kCamOptN[CAMR_SIDE];
        if (g_mrSideCustom) strcpy_s(g_mrSideTxt, sizeof g_mrSideTxt, g_camTxt[CAMK_SIDE]);
    }
    if (page == MFP_TRAVEL) {
        const int st = MrStageNow();
        if (st != g_mrStageSeen) {
            g_mrStageSeen = st;
            for (i = 0; i < MR_WORLDS; ++i)
                if (kMrStage[i] == st) g_mrWorld = i;
        }
        MrBuildRooms();
        MrPlaceTexts();
    }
    if (page == MFP_ITEMS) MrBuildItems();
    d = page == MFP_ITEMS ? DifRead() : 0;
    for (i = 0; i < g_mrCount[page]; ++i) {
        MfRow *const r = &g_mrDef[g_mrFirst[page] + i];
        if (r->get == MrGet && (r->arg == CAMO(CAMK_SIDE) || r->arg == MO_FPS)) {
            r->count = MrCount(r->arg);
            r->hi = (float)(r->count - 1);
        }
        if (r->get == MrGet && r->arg == MO_NC) {  // v3.88 M: no Fly without the shoulder camera, as Options skips it (a Fly of the ini is still shown, and left)
            r->count = CamOtsOn() || g_ncSet == 2 ? 3 : 2;
            r->hi = (float)(r->count - 1);
        }
        if (r->get == MrGet && r->arg == MO(MOG_FOG, 2) && r->names) {  // v3.89 FB: Fog Colour: without "By Type" while Fog is Custom
            static const char *const *s_all;
            const int cu = FogCustomNow();
            if (!s_all) s_all = r->names;
            r->names = s_all + cu, r->count = MrCount(r->arg) - cu, r->hi = (float)(r->count - 1), r->def = MrDefault(r->arg) - (float)cu;
        }
        if (r->get == MrGet && (r->arg == MO_BRIGHT || r->arg == MO_CONTRAST)) r->def = (float)MrPicGame(r->arg == MO_BRIGHT);
        if (r->get == McGet && r->arg == MC_MAG_PISTOL)  // the game's own magazine: 12 on Easy, 10 on Normal, 8 on Hard (the revolver: always 6)
            r->def = d == 1 ? 12.0f : d == 3 ? 8.0f : 10.0f;
    }
}
static int MfRowCount(int page)
{
    if (page < 0 || page >= MFP_N) return 0;
    if (page == MFP_TRAVEL && g_mrRoomsOf != g_mrWorld) MrBuildRooms();  // World was changed: its rooms at once
    return g_mrCount[page] + (page == MFP_ITEMS ? g_mrItems : page == MFP_TRAVEL ? g_mrRooms : 0);
}
static const MfRow *MfRowAt(int page, int i)
{
    static const MfRow none = { "", "", 0, MF_HEAD, 0, 0, 0, 1, 1, 1, -1 };
    const int n = MfRowCount(page);
    MfRow *r;
    float m;
    if (i < 0 || i >= n) return &none;
    if (i >= g_mrCount[page]) return page == MFP_ITEMS ? &g_mrItem[i - g_mrCount[page]] : &g_mrRoom[i - g_mrCount[page]];
    r = &g_mrDef[g_mrFirst[page] + i];
    if (r->get == McGet && (r->arg == MC_HEALTH || r->arg == MC_HER_HEALTH)) {  // their end is the present maximum (Full Health, difficulty)
        m = McMax(r->arg);
        r->hi = m >= 2 && m < 100000 ? m : 100.0f;
    }
    if (page == MFP_TRAVEL && r->arg == MO_PLACE && r->get == MrGet) MrPlaceTexts();
    return r;
}
static int MfRowAct(const MfRow *r)
{
    int a, i;
    const char *w;
    if (!r || (r->kind != MF_ACTION && r->kind != MF_ITEM)) return 0;
    a = r->arg >> 16;
    i = MrIdxOf(r->arg);
    w = MrActWhy(r->arg);
    if (w) {
        MfSay(w);
        return 0;
    }
    switch (a) {
    case MRA_SEED:  // as Roll Now (randomizer.inc RzInRollNow), without its click guard and sound
        GpLock();
        RzSetLocked(RZS_SEED, (LONG)RzNewSeed((unsigned)g_rzSeed), "floating menu: seed");
        RzSeedPinSet(RZ_PIN_ROLL_NOW);
        ++g_rzRollNows;
        GpUnlock();
        MfSay("New seed: the next room is mixed anew.");
        return 1;
    case MRA_PLACE_SAVE:
        if (!McPlaceSave(g_mrPlace)) {
            MfSay("This place cannot be kept");
            return 0;
        }
        MrPlaceTexts();
        MfSay(g_mrPlaceHelp);
        return 1;
    case MQ_HEAL: return McAct(MQ_HEAL, 0, 0);
    }
    if (!McAct(a, i, a == MQ_GIVE ? g_mrAmount : 1)) return 0;
    MfCloseSoon();
    return 1;
}
