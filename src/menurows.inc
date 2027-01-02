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

enum { MOG_GP = 1, MOG_PC, MOG_FOG, MOG_FXR, MOG_PP, MOG_SUB, MOG_CAM, MOG_HB, MOG_HUD, MOG_ONE, MOG_HDP /* v4.8.0 HDPIC */ };  // the group, arg >> 8
#define MO(g, i) ((g) << 8 | (i))
enum { MO_NC = MO(MOG_ONE, 0), MO_GT, MO_UB, MO_STACKS, MO_BELT, MO_SHINE, MO_PURSUIT, MO_REVEAL, MO_BAROP, MO_FILTER, MO_FSTR, MO_NOISE,
       MO_DOF, MO_SHEDGE, MO_SHDARK, MO_FOV, MO_FOVFP, MO_MOUSE, MO_MSENS, MO_SEE /* v3.89 W */, MO_FPS, MO_DIF, MO_VIB, MO_VOICE, MO_NIGHT, MO_SOUND,
       MO_VISION, MO_LOCKWALK, MO_MAP, MO_DISCARD, MO_RZMON, MO_RZITEMS, MO_OUTFIT, MO_BRIGHT, MO_CONTRAST, MO_HERWEAPON,
       MO_WORLD, MO_PLACE, MO_AMOUNT,
       // v3.91 ROWS: the Options rows that are now in this menu too (each through its owner's setter)
       MO_OBSCURE, MO_OBREVEAL, MO_RZINCL, MO_SPAWNSITE, MO_ONEWPN, MO_LIMITS, MO_RZOUT, MO_REROLL, MO_NTYPE, MO_NCOLOUR, MO_GAUGE,
       MO_ICONS, MO_BARPLACE, MO_MUSIC, MO_SFX, MO_WIDTH, MO_REVERB, MO_SUBS, MO_SPEED, MO_ANALOG, MO_VISDUR, MO_VISCOOL, MO_MENUSIZE, MO_CUTFX /* v3.102.0 SC302 */, MO_HERREGEN /* v3.117.0 REGEN */, MO_ONE_END };
static int MfSizeGet(void);                    // v3.91 ROWS: menu.inc: [Menu] Size in force, 0 = Auto, else 100 / 125 / 150
static void MfSizeApply(int size, int save);   // v3.91 ROWS: menu.inc: the window at that size at once, staying under the pointer
static const int kMrSize[4] = { 0, 100, 125, 150 };  // v3.91 ROWS: Menu Size's values; the ini holds the number
// actions of this file, beside MQ_*; the arg of an action or list row = action << 16 | index
enum { MRA_SEED = 100, MRA_PLACE_SAVE, MRA_DEFEAT, MRA_CHB, MRA_PRESET, MRA_EDITOR };  // v3.87 M2B: MRA_MORE (More in Options) is gone: it only closed the menu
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
static int MrFxrBar(int o) { return o >> 8 == MOG_FXR && FxrBar(o & 0xFF); }  // v4.7.0 BARS: a value, not a place
static int MrSub(int o) { return o >> 8 == MOG_HUD ? HudRowUi(o & 0xFF) : o & 0xFF; }  // v4.7.0 HDBAR: with HUD Style Stock its rows are Stock's own
static int MrCount(int o)
{
    const int g = o >> 8, i = MrSub(o);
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
    case MOG_HDP: return 2;  // v4.8.0 HDPIC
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
    case MO_SHDARK: return ShDarkCount();  // v3.120.0 DEEP: 125 and 150 % only when nobody else scales the shadows
    case MO_FOV: return FOV_N;
    case MO_FOVFP: return FOVFP_N;
    case MO_FPS: return FPS_SHOWN;
    case MO_DIF: return DIF_N;
    case MO_VIB: return 4;
    case MO_SEE: return STW_MODES;  // v3.89 W
    case MO_NIGHT: return SND_NIGHT_N;
    case MO_REVERB: return SND_REV_N;  // v3.119.0 REVSTR
    case MO_SOUND: return SND_MODE_N;
    case MO_VISION: return kSkCount[0];
    case MO_RZMON: return RM_ROW_N;
    case MO_RZITEMS: return RZI_N;
    case MO_OUTFIT: return 3;
    case MO_HERWEAPON: return 6;
    case MO_WORLD: return MR_WORLDS;
    case MO_PLACE: return MR_PLACES;
    case MO_OBREVEAL: return OBR_N;  // v3.91 ROWS
    case MO_REROLL: return RZR_N;
    case MO_NTYPE: return kFxCount[FX_NTYPE];
    case MO_NCOLOUR: return kFxCount[FX_NCOLOUR];
    case MO_BARPLACE: return HBP_N;
    case MO_VISDUR: return kSkCount[1];
    case MO_VISCOOL: return kSkCount[2];
    case MO_MENUSIZE: return 4;
    }
    return 2;  // the switches
}
static int MrCamSwitch(int i) { return i == CAMK_ENABLE || i == CAMK_INVERTX || i == CAMK_INVERTY || i == CAMK_FIXED || i == CAMK_WALLZOOM; }  // v3.91 ROWS: + Wall Zoom
// the text in SH4Refined.ini for value v (the owner's table), or NULL = this setting has no key
static const char *MrIniText(int o, float fv, char *b, size_t n)
{
    const int g = o >> 8, i = MrSub(o), v = MrIdx(fv);
    static const char *const k01[2] = { "0", "1" }, *const kSize[4] = { "0", "100", "125", "150" };
    if (g == MOG_CAM && i != CAMK_SIDE && !MrCamSwitch(i)) {
        CamFmt(b, n, fv);  // the dials
        return b;
    }
    if (g == MOG_HUD && (HudSetLike(i) == HUDR_SIZE || HudSetLike(i) == HUDR_OPAC)) {  // the dials count in percent
        sprintf_s(b, n, "%d %%", v);
        return b;
    }
    if (o == MO_BAROP || o == MO_VOICE || o == MO_MSENS || o == MO_WIDTH) {
        sprintf_s(b, n, "%d", v);
        return b;
    }
    if (MrFxrBar(o)) return kFxrWords[i][FxrBarAt(i, fv)];  // v4.7.0 BARS
    if (v < 0 || v >= MrCount(o)) return NULL;
    switch (g) {
    case MOG_GP: return i == GP_REGEN ? kRgLevelName[v] : kGpName[i][v];
    case MOG_PC: return kPcIni[i][v];
    case MOG_FOG: return kFogRowWords[i][v];
    case MOG_FXR: return kFxrWords[i][v];
    case MOG_PP: return kPpName[i][v];
    case MOG_SUB: return kSubName[i][i == SUB_EDGE ? OfSubEdge(v) : v];  // v3.91 ROWS: v = Edge's place
    case MOG_HB: return kHbName[i][i == HB_K_CURSE ? OfCurse(v) : v];  // v3.91 ORDER: v = the place
    case MOG_CAM:
        if (i != CAMK_SIDE) return k01[v];
        if (v >= kCamOptN[CAMR_SIDE]) return g_mrSideTxt;
        CamFmt(b, n, kCamOptVal[CAMR_SIDE][v]);
        return b;
    case MOG_HDP: return kHdpVal[v & 1];  // v4.8.0 HDPIC
    case MOG_HUD: return HudRowWord(i, HudSetTurn(i, v));  // v3.90 HUD: v = the row's place (Charge Ring runs Off .. On)
    }
    switch (o) {
    case MO_NC: return kNcName[v];
    case MO_GT: return kGtName[v];
    case MO_UB: return kUbName[v];
    case MO_STACKS: case MO_BELT: return kInvName[v];
    case MO_SHINE: return k01[v];
    case MO_PURSUIT: return kEfPursuitName[OfFlip(v, EF_PURSUIT_N)];  // v3.91 ORDER
    case MO_REVEAL: return kFiModeName[v];
    case MO_FILTER: return kFxName[FX_FILTER][FxOrderAt(v)];
    case MO_FSTR: return kPvFsName[v];
    case MO_CUTFX: return kFxName[FX_CUT][OfFlip(v, 2)];  // v3.102.0 SC302: v = the place: Off, On (stored: On 0, Off 1)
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
    case MO_HERREGEN: return v ? "On" : "Off";  // v3.117.0 REGEN
    case MO_MAP: return kMpName[v];
    case MO_DISCARD: return kDcName[v];
    case MO_RZMON: return kRmMonName[kRmRowMode[v]];
    case MO_RZITEMS: return kRzItemsName[v];
    case MO_OUTFIT: sprintf_s(b, n, "%d", v - 1); return b;
    case MO_OBSCURE: return kObName[v];  // v3.91 ROWS (Health Gauge .. Default Speed are the game's bytes: no key)
    case MO_OBREVEAL: return kObRevName[v];
    case MO_RZINCL: case MO_ONEWPN: return kRzKeepName[v];
    case MO_SPAWNSITE: return kRzgName[v];
    case MO_LIMITS: return kRzLimitsName[OfFlip(v, 2)];  // v = the place: Off, Safe
    case MO_RZOUT: return kRzoName[v];
    case MO_REROLL: return kRzRerollName[kRzRerollRow[v]];
    case MO_NTYPE: return kFxName[FX_NTYPE][v];
    case MO_NCOLOUR: return kFxName[FX_NCOLOUR][v];
    case MO_BARPLACE: return kHbxPlIni[v];
    case MO_REVERB: return kSndRevName[v];  // Off / On / Strong (v3.119.0 REVSTR)
    case MO_ANALOG: return kOmModeName[v];
    case MO_VISDUR: return kSkDurIni[v];
    case MO_VISCOOL: return kSkCoolIni[v];
    case MO_MENUSIZE: return kSize[v];
    }
    return NULL;
}
static int MrKey(int o, const char **sect, const char **key)  // 1 = the setting's key in SH4Refined.ini
{
    const int g = o >> 8, i = MrSub(o);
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
    case MOG_HUD: *sect = HudSetSect(i); *key = kHudSetKey[i]; return 1;
    case MOG_HDP: *sect = "HDPictures"; *key = kHdpKey[i]; return 1;  // v4.8.0 HDPIC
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
    case MO_HERREGEN: *key = kRhKey[0]; return 1;  // v3.117.0 REGEN
    case MO_DISCARD: *key = "DiscardBroken"; return 1;
    case MO_SHINE: *sect = "Items"; *key = "Shine"; return 1;
    case MO_FILTER: *sect = "ScreenEffects"; *key = kFxIniKey[FX_FILTER]; return 1;
    case MO_NOISE: *sect = "ScreenEffects"; *key = kFxIniKey[FX_NOISE]; return 1;
    case MO_FSTR: *sect = "ScreenEffects"; *key = "FilterStrength"; return 1;
    case MO_CUTFX: *sect = "ScreenEffects"; *key = kFxIniKey[FX_CUT]; return 1;  // v3.102.0 SC302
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
    case MO_OBSCURE: *key = "ObscureVictims"; return 1;  // v3.91 ROWS
    case MO_OBREVEAL: *key = "ObscureReveal"; return 1;
    case MO_RZINCL: *sect = "Randomizer"; *key = kRzKey[RZS_INCL]; return 1;
    case MO_SPAWNSITE: *sect = "Randomizer"; *key = kRzlKey[1]; return 1;
    case MO_ONEWPN: *sect = "Randomizer"; *key = kRzKey[RZS_ONEWPN]; return 1;
    case MO_LIMITS: *sect = "Randomizer"; *key = kRzKey[RZS_LIMITS]; return 1;
    case MO_RZOUT: *sect = "Randomizer"; *key = kRzlKey[0]; return 1;
    case MO_REROLL: *sect = "Randomizer"; *key = kRzKey[RZS_REROLL]; return 1;
    case MO_NTYPE: *sect = "ScreenEffects"; *key = kFxIniKey[FX_NTYPE]; return 1;
    case MO_NCOLOUR: *sect = "ScreenEffects"; *key = kFxIniKey[FX_NCOLOUR]; return 1;
    case MO_BARPLACE: *key = kHbxKey[HBX_PLACE]; return 1;
    case MO_WIDTH: *sect = "Sound"; *key = "Width"; return 1;
    case MO_REVERB: *sect = "Sound"; *key = "Reverb"; return 1;
    case MO_ANALOG: *sect = "Input"; *key = "OmniMove"; return 1;
    case MO_VISDUR: *key = kSkIniKey[1]; return 1;
    case MO_VISCOOL: *key = kSkIniKey[2]; return 1;
    case MO_MENUSIZE: *sect = "Menu"; *key = "Size"; return 1;
    }
    return 0;
}
static const char *MrWord(int o, int v)  // the word on the row: what the Options row shows
{
    static char t[SH_DARK_N][8];
    static const char *const kOutfit[3] = { "Default", "Dress", "Nurse" },
                             *const kHerWeapon[6] = { "None", "Purse", "Nightstick", "Riding Crop", "Chain", "Submachine Gun" },
                             *const kPlace[MR_PLACES] = { "1", "2", "3", "4", "5" },
                             *const kGameHud[2] = { OLW_INTERFACE_HEALTH_GAUGE_V_ALWAYS, OLW_INTERFACE_HEALTH_GAUGE_V_AUTO_HIDE },  // v3.91 ROWS
                             *const kSpeed[2] = { OLW_CONTROLS_DEFAULT_SPEED_V_WALK, OLW_CONTROLS_DEFAULT_SPEED_V_RUN },
                             *const kSize[4] = { "Auto", "100 %", "125 %", "150 %" };
    static char side[32];
    const int g = o >> 8, i = MrSub(o);
    const char *w;
    if (v < 0 || v >= MrCount(o)) return "";
    if (g == MOG_HUD) return HudRowShown(i, HudSetTurn(i, v));  // v3.90 HUD: (the two dials show their number)
    if (g == MOG_PC) return kPcName[i][v];
    if (g == MOG_HB) return i == HB_K_BARS ? OlShow(OLM_HEALTHBARS_HEALTH_BARS, kHbShown[i][v]) : kHbCmvShown[OfCurse(v)];  // v3.91 ORDER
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
    case MO_GAUGE: case MO_ICONS: return kGameHud[v];  // v3.91 ROWS
    case MO_SPEED: return kSpeed[v];
    case MO_MENUSIZE: return kSize[v];
    }
    w = MrIniText(o, (float)v, side, sizeof side);
    if (!w) return "";
    if (g == MOG_GP)
        return OlShow(i == GP_ECHO ? OLM_POWERS_ECHO_DOUBLES : i == GP_FOLLOW ? OLM_ENEMIES_DOOR_CHASE : i == GP_DROP ? OLM_DROPS_DROP_RATE : -1, w);
    if (o == MO_FILTER) return OlShow(OLM_EFFECTS_FILTER, w);
    if (o == MO_NOISE) return OlShow(OLM_GRAIN_STRENGTH, w);
    if (o == MO_REVEAL) return OlShow(OLM_ENEMIES_REVEAL_METHOD, w);
    if (o == MO(MOG_SUB, SUB_EDGE)) return OlShow(OLM_SUBTITLES_EDGE, w);  // v3.91 ROWS: Outline+Shadow shows Both
    if (o == MO_VISDUR) return OlShow(OLM_SETUP_VISION_DURATION, w);
    if (o == MO_VISCOOL) return OlShow(OLM_SETUP_VISION_COOLDOWN, w);
    return w;
}
static float MrFromIni(int o, const char *s)  // the row's value for an ini text; -1e9 = none (a test and the defaults read it)
{
    char b[32];
    const char *w;
    int v;
    const int g = o >> 8, i = MrSub(o);
    if (g == MOG_CAM && i != CAMK_SIDE && !MrCamSwitch(i)) return (float)atof(s);
    if (MrFxrBar(o)) return (v = FxrParse(i, s)) < 0 ? -1e9f : FxrBarShown(i, v);  // v4.7.0 BARS
    if (o == MO_BAROP || o == MO_VOICE || o == MO_MSENS || o == MO_WIDTH || (g == MOG_HUD && (HudSetLike(i) == HUDR_SIZE || HudSetLike(i) == HUDR_OPAC))) return (float)atoi(s);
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
    if (o == MO_HERREGEN) return 1;  // v3.117.0 REGEN: (the ini's "Auto" is Playable Eileen's own value: On without one)
    // v3.91 ROWS: the game's own bytes: its default options block (0x5C5AF4: 9 = 1, 0x0A = 1, 0x0D = 10, 0x0E = 10, 0x12 = 1, 0x18 = 0)
    if (o == MO_GAUGE || o == MO_ICONS || o == MO_SUBS) return 1;
    if (o == MO_SPEED) return 0;
    if (o == MO_MUSIC || o == MO_SFX) return 100;
    if (!MrKey(o, &sect, &key)) return -1e9f;
    for (k = 0; k < NKEYS; ++k)
        if (!strcmp(kIniKeys[k].section, sect) && !strcmp(kIniKeys[k].key, key)) return MrFromIni(o, kIniKeys[k].def);
    return -1e9f;
}

// Size and Opacity are dials in percent; Opacity's own list runs downwards, so it goes through U6's HudSetTurn: right raises both
static float MrHudShown(int r, int v)
{
    const int k = HudSetLike(r);  // v4.7.0 HDBAR
    return (float)(k == HUDR_SIZE ? 50 + 25 * HudSetTurn(r, v) : k == HUDR_OPAC ? 10 + 10 * HudSetTurn(r, v) : HudSetTurn(r, v));  // v3.90 HUD: Charge Ring too
}
static int MrHudValue(int r, int shown)
{
    const int k = HudSetLike(r);
    return k == HUDR_SIZE ? HudSetTurn(r, HudSetClamp(r, (shown - 50 + 12) / 25)) : k == HUDR_OPAC ? HudSetTurn(r, HudSetClamp(r, (shown - 10 + 5) / 10)) : HudSetTurn(r, HudSetClamp(r, shown));
}

// ---------------------------------------------------------------- the trio for the existing settings
static float MrGet(int o)
{
    const int g = o >> 8, i = MrSub(o), w = MrWaitIdx(o);
    int v;
    if (w >= 0 && g_mrWait[w]) return (float)(g_mrWait[w] - 1);  // v3.88 M
    switch (g) {
    case MOG_GP: return (float)(i == GP_REGEN && RgRowModeNow() != RGR_LEGACY ? g_rgLevel : i == GP_REGEN && g_gp[i] >= RG_LEVELS ? 0 : g_gp[i]);
    case MOG_PC: return (float)(i == PC_AMMO ? g_pcAmmo : i == PC_PACT ? g_pcPact : i == PC_GRAB ? g_pcGrab : i == PC_QC ? g_pcQc : g_pcSteal);
    case MOG_FOG: return (float)(FogRowGet(i) - (i == 2 && FogCustomNow()));  // v3.89 FB: Custom's colours have no "By Type" (MfPageBuild)
    case MOG_FXR: return FxrBar(i) ? FxrBarShown(i, FxrGet(i)) : (float)FxrGet(i);  // v4.7.0 BARS
    case MOG_PP: return (float)g_pp[i];
    case MOG_HDP: return (float)HdpGet(i);  // v4.8.0 HDPIC
    case MOG_SUB: return (float)(i == SUB_EDGE ? OfSubEdge((int)g_sub[i]) : (int)g_sub[i]);  // v3.91 ROWS
    case MOG_HB: return (float)(i == HB_K_CURSE ? OfCurse((int)g_hb[i]) : (int)g_hb[i]);  // v3.91 ORDER
    case MOG_CAM:
        if (i == CAMK_SIDE) {
            for (v = 0; v < kCamOptN[CAMR_SIDE]; ++v)
                if (g_camRaw[i] == kCamOptVal[CAMR_SIDE][v]) return (float)v;
            return (float)(g_mrSideCustom ? kCamOptN[CAMR_SIDE] : 6);
        }
        if (MrCamSwitch(i)) return g_camRaw[i] != 0.0f ? 1.0f : 0.0f;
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
    case MO_PURSUIT: return (float)OfFlip((int)g_enmPursuit, EF_PURSUIT_N);  // v3.91 ORDER
    case MO_REVEAL: return (float)g_fiMode;
    case MO_BAROP: return (float)HboPct(HbxGet(HBX_OPAC));
    case MO_FILTER: return (float)FxOrderPos((int)g_fx[FX_FILTER]);
    case MO_FSTR: return (float)(PvFsLocked((int)g_fx[FX_FILTER]) && g_pvFsFloorOn ? PVS_ULTRA : g_pvFs);  // a special filter always draws in full
    case MO_CUTFX: return (float)OfFlip((int)g_fx[FX_CUT], 2);  // v3.102.0 SC302
    case MO_NOISE: return (float)g_fx[FX_NOISE];
    case MO_DOF: return (float)g_dofPlay;
    case MO_SHEDGE: return (float)g_shEdge;
    case MO_SHDARK: return (float)ShDarkGet();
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
    case MO_HERREGEN: return (float)RhShows(&g_rh);  // v3.117.0 REGEN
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
    case MO_OBSCURE: return (float)ObGetRaw();  // v3.91 ROWS
    case MO_OBREVEAL: return (float)ObRevGet();
    case MO_RZINCL: return (float)RzIncludeRoom();
    case MO_SPAWNSITE: return g_rzgMode ? 1.0f : 0.0f;
    case MO_ONEWPN: return g_rzOneWpn ? 1.0f : 0.0f;
    case MO_LIMITS: return (float)OfFlip(RzLimitsOff(), 2);
    case MO_RZOUT: return g_rzoMode ? 1.0f : 0.0f;
    case MO_REROLL: return (float)RzRerollRowOf(RzRerollNow());
    case MO_NTYPE: return (float)g_fx[FX_NTYPE];
    case MO_NCOLOUR: return (float)g_fx[FX_NCOLOUR];
    case MO_GAUGE: return CFG[9] ? 1.0f : 0.0f;
    case MO_ICONS: return CFG[0x0A] ? 1.0f : 0.0f;
    case MO_BARPLACE: return (float)HbxGet(HBX_PLACE);
    case MO_MUSIC: case MO_SFX: v = CFG[o == MO_MUSIC ? 0x0D : 0x0E]; return (float)(10 * (v > 10 ? 10 : v));
    case MO_WIDTH: return (float)(SndWidthGet() * SND_WIDTH_STEP);
    case MO_REVERB: return (float)g_sndReverb;
    case MO_SUBS: return CFG[0x12] ? 1.0f : 0.0f;
    case MO_SPEED: return CFG[0x18] ? 1.0f : 0.0f;
    case MO_ANALOG: return (float)OmGet();
    case MO_VISDUR: return (float)g_skVal[1];
    case MO_VISCOOL: return (float)g_skVal[2];
    case MO_MENUSIZE: for (v = 3; v > 0 && kMrSize[v] != MfSizeGet(); --v) {} return (float)v;
    }
    return 0;
}
// v3.91 ROWS: Music / SFX Volume, as the game's own rows do it (0x524C00 / 0x524CD0): the byte 0 .. 10, then 0x524250(level) -> the
// volume, set by 0x56D3A0 (music) / 0x56C470 (effects). Nothing is called while the level stays.
static void MrVolume(int o, int percent)
{
    const int at = o == MO_MUSIC ? 0x0D : 0x0E, level = (percent + 5) / 10;
    float v;
    if (level < 0 || level > 10 || CFG[at] == (BYTE)level) return;
    CFG[at] = (BYTE)level;
    v = ((float(__cdecl *)(int))0x524250)(level);
    ((void(__cdecl *)(float))(ULONG_PTR)(o == MO_MUSIC ? 0x56D3A0u : 0x56C470u))(v);
}
static void MrApply(int o, float fv, int save)  // the owner's setter; with save 0 g_iniFallback is up
{
    const int g = o >> 8, i = MrSub(o), v = MrIdx(fv);
    static const char from[] = "floating menu";
    char b[32];
    const char *t;
    switch (g) {
    case MOG_GP:
        if (i == GP_REGEN && RgRowModeNow() != RGR_LEGACY) {  // v3.102.0 PEC: also while Playable Eileen's own heals
            GpLock();
            RgSetLocked(v, from);
            GpUnlock();
        } else {
            GpSet(i, v);
        }
        return;
    case MOG_PC: GpLock(); PcSetLocked(i, v); GpUnlock(); return;
    case MOG_FOG: FogSetRow(i, v + (i == 2 && FogCustomNow()), save); return;
    case MOG_FXR: FxrSet(i, FxrBar(i) ? FxrBarAt(i, fv) : v, save); return;  // v4.7.0 BARS
    case MOG_PP: PpSet(i, v, save); return;
    case MOG_HDP: HdpSet(i, v, save, from); return;  // v4.8.0 HDPIC
    case MOG_SUB: SubSet(i, i == SUB_EDGE ? OfSubEdge(v) : v); return;  // v3.91 ROWS
    case MOG_HB: GpLock(); HbSetLocked(i, i == HB_K_CURSE ? OfCurse(v) : v); GpUnlock(); return;  // v3.91 ORDER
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
    case MO_PURSUIT: GpLock(); EfSetLocked(OfFlip(v, EF_PURSUIT_N)); GpUnlock(); return;  // v3.91 ORDER
    case MO_REVEAL: GpLock(); FiSetLocked(v); GpUnlock(); return;
    case MO_BAROP: HbxSet(HBX_OPAC, (100 - v + 5) / 10, save); return;
    case MO_FILTER: FxSet(FX_FILTER, FxOrderAt(v)); return;
    case MO_FSTR: PvFsSet(v, save); return;
    case MO_CUTFX: FxSet(FX_CUT, OfFlip(v, 2)); return;  // v3.102.0 SC302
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
    case MO_HERREGEN: GpLock(); RhSetLocked(v, from); GpUnlock(); return;  // v3.117.0 REGEN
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
    case MO_OBSCURE: ObSet(v, from); return;  // v3.91 ROWS
    case MO_OBREVEAL: ObRevSet(v, from); return;
    case MO_RZINCL: GpLock(); RzSetLocked(RZS_INCL, v, from); GpUnlock(); return;
    case MO_SPAWNSITE: GpLock(); RzlSetLocked(1, v); GpUnlock(); return;
    case MO_ONEWPN: GpLock(); RzSetLocked(RZS_ONEWPN, v, from); GpUnlock(); return;
    case MO_LIMITS: GpLock(); RzSetLocked(RZS_LIMITS, OfFlip(v, 2), from); GpUnlock(); return;
    case MO_RZOUT: GpLock(); RzlSetLocked(0, v); GpUnlock(); return;
    case MO_REROLL: GpLock(); RzSetLocked(RZS_REROLL, kRzRerollRow[v], from); GpUnlock(); return;
    case MO_NTYPE: FxSet(FX_NTYPE, v); return;
    case MO_NCOLOUR: FxSet(FX_NCOLOUR, v); return;
    case MO_GAUGE: CFG[9] = (BYTE)v; return;  // the game's bytes: kept by the game when it writes its options (a save, leaving Options)
    case MO_ICONS: CFG[0x0A] = (BYTE)v; return;
    case MO_BARPLACE: HbxSet(HBX_PLACE, v, save); return;
    case MO_MUSIC: case MO_SFX: MrVolume(o, v); return;
    case MO_WIDTH: SndSetWidth((v + SND_WIDTH_STEP / 2) / SND_WIDTH_STEP * SND_WIDTH_STEP, from); return;
    case MO_REVERB: SndSetReverb(v, from); return;
    case MO_SUBS: CFG[0x12] = (BYTE)v; return;
    case MO_SPEED: CFG[0x18] = (BYTE)v; return;
    case MO_ANALOG: GpLock(); OmSetLocked(v, from); GpUnlock(); return;
    case MO_VISDUR: GpLock(); SkSetLocked(1, v, from); GpUnlock(); return;
    case MO_VISCOOL: GpLock(); SkSetLocked(2, v, from); GpUnlock(); return;
    case MO_MENUSIZE: MfSizeApply(kMrSize[v], save); return;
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
    else if (o == MO_VOICE || o == MO_MUSIC || o == MO_SFX || o == MO_WIDTH) v = v < 0 ? 0 : v > 100 ? 100.0f : v;  // v3.91 ROWS
    else if (MrFxrBar(o)) v = FxrBarShown(o & 0xFF, FxrBarAt(o & 0xFF, v));  // v4.7.0 BARS: a step of the bar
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
    if (!MfRowsWait() || MfOpen() || MfStands() || *(volatile int *)0x107BF54 == 1) return;  // v3.91.2 MTEXT: (1: closed over a text of the game: when that has gone)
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
    const int g = o >> 8, i = MrSub(o);
    int ok = 1;
    switch (g) {
    case MOG_GP:
        if (i == GP_REGEN) return NULL;  // v3.102.0 PEC: never grey (was while Playable Eileen's own heals)
        if (i == GP_ECHON && g_echoReady && MrGet(MO(MOG_GP, GP_ECHO)) == 0.0f) return MrShort(kLkReason[LKR_ECHO]);
        ok = i == GP_MOVE ? g_moveOn : i == GP_MED ? g_medOn : i == GP_OHK ? g_ohkOn : i == GP_DP ? g_dpReady : i == GP_AI ? g_aiReady :
             i == GP_ECHO || i == GP_ECHON ? g_echoReady : i == GP_FOLLOW ? g_enmFollowReady : i == GP_DROP ? g_dropReady :
             i == GP_COPIES ? g_enmCopiesReady : i == GP_REVIVE ? g_enmReviveReady : 1;  // v3.91 ROWS
        return ok ? NULL : MrShort(OLW_NA_GAME);
    case MOG_PC: return g_pcOn[i] ? NULL : MrShort(OLW_NA_GAME);
    case MOG_FOG: return FogRowWhy(i);  // v3.89 FB: dof.inc
    case MOG_FXR: return FxrFogWhy(i);  // v3.89 FB: fxrows.inc
    case MOG_PP: return g_ppDead || g_ppFailed[i] ? MrShort(OLW_OFF_SESSION) : i == PPE_BLOOM && PpBloomPitch() ? "Off in Pitch Black." : NULL;  // v3.91 GLOW
    case MOG_SUB: return g_subOn ? NULL : MrShort(OLW_NA_GAME);
    case MOG_CAM:
        if (!CamOurs()) return MrShort(OLW_CAM_PE);
        if (i == CAMK_WALLMARGIN && LkRuleOn(LKR_CAM) && !LkRuleOn(LKR_MARGIN)) return MrShort(kLkReason[LKR_MARGIN]);  // v3.91 ROWS
        return i == CAMK_ENABLE || LkRuleOn(LKR_CAM) ? NULL : MrShort(kLkReason[LKR_CAM]);
    case MOG_HUD:
        return HudRowWhy(i);  // v3.91 LOOK: + the cursor rows' reason (hudset.inc)
    case MOG_HB: return NULL;
    case MOG_HDP: return MrShort(HdpWhy(i));  // v4.8.0 HDPIC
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
    case MO_HERREGEN: return MrShort(RhWhy());  // v3.117.0 REGEN
    case MO_MAP: ok = g_mpReady; break;
    case MO_DISCARD: ok = DcAvail(); break;
    case MO_RZMON: ok = RmAvail(); break;
    case MO_RZITEMS: ok = RzAvail(); break;
    case MO_FILTER: case MO_CUTFX: ok = g_fxOn; break;  // v3.102.0 SC302: + MO_CUTFX
    case MO_BAROP: return HbxBarsOff() ? OLW_HEALTHBARS_GREY : NULL;
    case MO_FSTR:
        if (!LkRuleOn(LKR_FILTER)) return MrShort(kLkReason[LKR_FILTER]);
        return PvFsLocked((int)g_fx[FX_FILTER]) && g_pvFsFloorOn ? MrShort(OLW_FS_LOCKED_ULTRA) : NULL;
    case MO_NOISE: case MO_NTYPE: case MO_NCOLOUR:  // v3.91 ROWS
        if (!g_fxOn) { ok = 0; break; }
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
    case MO_OBREVEAL: return ObGetRaw() ? NULL : MrShort(OLW_ENEMIES_SEEN_IN_VISIONS_GREY);  // v3.91 ROWS
    case MO_RZINCL: case MO_REROLL: ok = RzAvail(); break;
    case MO_SPAWNSITE: ok = RzgAvail(); break;
    case MO_RZOUT: ok = RzoAvail(); break;
    case MO_BARPLACE: return HbxBarsOff() ? OLW_HEALTHBARS_GREY : NULL;
    case MO_WIDTH:
        if (!g_sndPanOn) return MrShort(OLW_NA_SESSION);
        return LkRuleOn(LKR_WIDTH) ? NULL : MrShort(kLkReason[LKR_WIDTH]);
    case MO_REVERB: return g_sndRevOn && g_sndRevProbe != 0 ? NULL : MrShort(OLW_NA_SESSION);
    case MO_ANALOG: ok = g_omReady; break;
    case MO_VISDUR: case MO_VISCOOL: return !SkAvail() ? MrShort(OLW_NA_GAME) : g_skVal[0] ? NULL : OLW_SK_NEEDS_KEY;
    }
    return ok ? NULL : MrShort(OLW_NA_GAME);
}

// ---------------------------------------------------------------- v3.107.0 MENU: the randomizer's presets (chances.inc's pick and load)
static const char *g_mrPreName[CN_PRESET_N + OPS_N];  // the built-in ones, then the player's own that exist
static int g_mrPreId[CN_PRESET_N + OPS_N], g_mrPreN;
static char g_mrLoadHelp[61];
static void MrPresetList(void)  // from what OpsScan holds: no file is read
{
    int i, n = 0;
    for (i = 0; i < CN_PRESET_N + OPS_N; ++i) {
#if V373_HAVE_PRESETS
        if (i >= CN_PRESET_N && !(OpsMask() >> (i - CN_PRESET_N) & 1)) continue;
#else
        if (i >= CN_PRESET_N) continue;
#endif
        g_mrPreId[n] = i, g_mrPreName[n] = CnPickName(i), ++n;
    }
    g_mrPreN = n;
}
static void MrPresetRead(void)  // the menu opens (menu.inc): the own ones' files; a save or a rename in Options reads them itself
{
#if V373_HAVE_PRESETS
    __try {
        OpsScan();
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        LogAnomaly("floating menu", "reading the own presets faulted");
    }
#endif
    MrPresetList();
}
static float MrPreGet(int o)
{
    const int id = CnPick();
    int i;
    (void)o;
    for (i = 0; i < g_mrPreN; ++i)
        if (g_mrPreId[i] == id) return (float)i;
    return (float)(id < CN_PRESET_N ? id : 0);
}
static void MrPreSet(int o, float v, int save)  // only picks: nothing is loaded
{
    const int i = (int)v;
    (void)o, (void)save;
    if (i >= 0 && i < g_mrPreN && g_mrPreId[i] != CnPick()) CnPresetPicked(g_mrPreId[i]);
}
static const char *MrPreWhy(int o) { (void)o; return NULL; }  // the choice is always free: only Load Preset greys
static const char *MrPreLoadWhy(void)
{
    if (CnPickBad(CnPick())) return MrShort(OLW_MFM_BAD_FILE);
#if V373_HAVE_PRESETS
    return g_iniFallback ? MrShort(OLW_NA_GAME) : NULL;
#else
    return MrShort(OLW_NA_GAME);
#endif
}
static int MrPreLoad(void)
{
    char b[112], was[MR_WAITS][64], now[64];
    const char *sect, *key;
    int k, r;
    for (k = 0; k < MR_WAITS; ++k) {  // a row that waits for the menu's closing must not undo what the preset writes
        was[k][0] = 0;
        if (g_mrWait[k] && MrKey(kMrWait[k], &sect, &key)) GetPrivateProfileStringA(sect, key, "", was[k], sizeof was[k], g_iniPath);
    }
    r = CnPresetLoad(CnPick(), b, sizeof b);
    for (k = 0; k < MR_WAITS; ++k) {
        if (!g_mrWait[k] || !MrKey(kMrWait[k], &sect, &key)) continue;
        GetPrivateProfileStringA(sect, key, "", now, sizeof now, g_iniPath);
        if (strcmp(now, was[k])) g_mrWait[k] = g_mrWaitDue[k] = 0;
    }
    MfSay(b);
    return r;
}

// ---------------------------------------------------------------- actions and list rows
static int MrIdxOf(int arg) { return arg >> 16 == MQ_PLACE_GO ? g_mrPlace : arg & 0xFFFF; }
static const char *MrActWhy(int arg)
{
    const int a = arg >> 16, i = MrIdxOf(arg);
    int m;
    if (a == MRA_PRESET) return MrPreLoadWhy();  // v3.107.0 MENU
    if (a == MRA_SEED) return RzAvail() ? NULL : MrShort(OLW_NA_GAME);
    if (a == MRA_PLACE_SAVE) return RzInGame() ? NULL : "Only in a game.";
    if (a == MQ_GIVE && (unsigned)i < (unsigned)MF_NITEM && !strcmp(kMfItem[i].group, "Weapons")) {
        m = RzGameMode();  // 0x13D1AA0: 1 and 2 = the One Weapon games, whose belt holds one weapon only
        if (m == 1 || m == 2) return "Not in One Weapon Mode.";
    }
    if (a == MRA_DEFEAT) return McaActWhy(MCAQ_DEFEAT, 0);  // v3.91 CHA
    if (a == MRA_CHB) return McbActWhy(i, 0);                // v3.91 CHB: Unlock Extras, Copy My Save
#ifdef EDE_HOOKS
    if (a == MRA_EDITOR) return EdeRowWhy();                 // v3.111.0 EDITOR E3
#endif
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
#define MAR(l, h, p, k, w, lo, hi, st, big, def, un, id) { l, h, p, k, w, MFR_CHEAT, lo, hi, st, big, def, un, McaGet, McaSet, McaWhy, id, NULL, 0, 0, 0 }  // v3.91 CHA (menucheat_a.inc)
#define MAS(l, h, p, w, id) MAR(l, h, p, MF_SWITCH, w, 0, 1, 1, 1, 0, NULL, id)
#define MBR(l, h, p, k, w, lo, hi, st, big, def, id) { l, h, p, k, w, MFR_CHEAT, lo, hi, st, big, def, NULL, McbGet, McbSet, McbWhy, id, NULL, 0, 0, 0 }  // v3.91 CHB (menucheat_b.inc)
#define MBS(l, h, p, w, id) MBR(l, h, p, MF_SWITCH, w, 0, 1, 1, 1, 0, id)
#define MRH(l, p) { l, "", p, MF_HEAD, MF_NOW, 0, 0, 0, 1, 1, -1, NULL, NULL, NULL, NULL, 0, NULL, 0, 0, 0 }  // v3.91 TABS: a heading in a page's own rows
#define GPO(i) MO(MOG_GP, i)
#define PCO(i) MO(MOG_PC, i)
#define CAMO(i) MO(MOG_CAM, i)
#define HUDO(i) MO(MOG_HUD, i)
static char g_mrPlaceHelp[61], g_mrGoHelp[61], g_mrBackHelp[61], g_mrRegenHelp[61] = OLW_PLAYER_REGENERATION_D;  // v3.102.0 PEC: + g_mrRegenHelp
// when = MF_ONCLOSE also stands for what is drawn, but not in the standing picture behind the menu (unit M2's verdict table): clocks that stand
// (Death Presence, the lens, Echo Doubles, After Shock) and things the open menu hides (the haunting's tint, the belt, the icon, the curse rings).
static const char *const kMrSounds[SNR_N] = { "Off", "Enemies and World", "Everything" };  // v3.106.0 SFX
static const char *const kMrEnding[MCBE_N] = { "As Played", "Escape", "Mother", "Eileen's Death", "21 Sacraments" };  // v3.91 CHB
static MfRow g_mrDef[] = {
    // Henry
    MCR("Damage Taken", "How hard hits hurt you. 0: they do not.", MFP_HENRY, MF_DIAL, MF_NOW, MFR_CHEAT, 0, 300, 10, 50, 100, "%", MC_TAKEN),
    MCR("Damage Dealt", "How hard your hits are.", MFP_HENRY, MF_DIAL, MF_NOW, MFR_CHEAT, 10, 1000, 10, 100, 100, "%", MC_DEALT),
    MCR("Game Speed", "Only while you play. V-Sync can hold it back above 100 %.", MFP_HENRY, MF_DIAL, MF_NOW, MFR_CHEAT, 25, 200, 5, 25, 100, "%", MC_SPEED),
    MCR("Health", "Your health now.", MFP_HENRY, MF_BAR, MF_NOW, 0, 1, 100, 1, 10, 0, NULL, MC_HEALTH),
    MOA("Heal Now", "Fills your health.", MFP_HENRY, MF_NOW, 0, MQ_HEAL, 0),
    MCR("Full Health", "The most health you can have. Normal is 100.", MFP_HENRY, MF_BAR, MF_NOW, MFR_CHEAT, 50, 500, 10, 50, 100, NULL, MC_FULL_HEALTH),
    MOC("Regeneration", g_mrRegenHelp, MFP_HENRY, MF_NOW, GPO(GP_REGEN)),
    MOC("Walk Speed", OLW_PLAYER_MOVE_SPEED_D, MFP_HENRY, MF_NOW, GPO(GP_MOVE)),
    MCR("Player Size", "Looks only. Normal in Room 302 and in cutscenes.", MFP_HENRY, MF_BAR, MF_NOW, MFR_CHEAT, 30, 300, 5, 25, 100, "%", MC_SIZE),
    MCS("Invisible Body", "You are not drawn. Enemies still find you.", MFP_HENRY, MF_NOW, MFR_CHEAT, MC_INVISIBLE),
    MBS("Safe Room 302", "Hauntings in Room 302 do not hurt you.", MFP_HENRY, MF_NOW, MCB_SAFE302),  // v3.91 CHB
    MOC("No Clip", OLW_PLAYER_NO_CLIP_D, MFP_HENRY, MF_NOW, MO_NC),
    // Combat (v3.91 TABS)
    MCR("Pistol Magazine", "Rounds in a magazine and in a box. A gun keeps its load.", MFP_COMBAT, MF_DIAL, MF_NOW, MFR_CHEAT, 1, 99, 1, 10, 10, NULL, MC_MAG_PISTOL),
    MCR("Revolver Load", "Rounds in the revolver and in a box. A gun keeps its load.", MFP_COMBAT, MF_DIAL, MF_NOW, MFR_CHEAT, 1, 99, 1, 10, 6, NULL, MC_MAG_REVOLVER),
    MCR("Rapid Fire", "How fast the pistol and the revolver shoot.", MFP_COMBAT, MF_DIAL, MF_NOW, MFR_CHEAT, 100, 900, 50, 100, 100, "%", MC_RAPID),
    MAS("Hold to Fire", "Hold aim and attack: pistol and revolver keep firing.", MFP_COMBAT, MF_NOW, MCA_FIRE),  // v3.91 CHA
    MOS("One-Hit Kill", OLW_COMBAT_ONE_HIT_KILL_D, MFP_COMBAT, MF_NOW, GPO(GP_OHK)),
    MCR("Attack Speed", "How fast you swing. Very fast blows can miss.", MFP_COMBAT, MF_BAR, MF_NOW, MFR_CHEAT, 25, 250, 5, 25, 100, "%", MC_ATTACK),
    MOC("Quick Charge", OLW_COMBAT_QUICK_CHARGE_D, MFP_COMBAT, MF_NOW, PCO(PC_QC)),
    MOC("Life Steal", OLW_COMBAT_LIFE_STEAL_D, MFP_COMBAT, MF_NOW, PCO(PC_STEAL)),
    MOC("Dark Pact", OLW_COMBAT_DARK_PACT_D, MFP_COMBAT, MF_NOW, PCO(PC_PACT)),
    MOC("Grab Escape", OLW_PLAYER_GRAB_ESCAPE_D, MFP_COMBAT, MF_NOW, PCO(PC_GRAB)),
    MOC("Ammo Saver", OLW_COMBAT_AMMO_SAVER_D, MFP_COMBAT, MF_NOW, PCO(PC_AMMO)),
    MOS("Unbreakable", OLW_COMBAT_UNBREAKABLE_D, MFP_COMBAT, MF_NOW, MO_UB),
    MRH("Powers", MFP_COMBAT),
    MOC("Death Presence", OLW_POWERS_DEATH_PRESENCE_D, MFP_COMBAT, MF_ONCLOSE, GPO(GP_DP)),
    MOC("Echo Doubles", OLW_POWERS_ECHO_DOUBLES_D, MFP_COMBAT, MF_ONCLOSE, GPO(GP_ECHO)),
    MOC("Echo Count", OLW_POWERS_ECHO_COUNT_D, MFP_COMBAT, MF_ONCLOSE, GPO(GP_ECHON)),
    MOC("After Shock", OLW_POWERS_AFTER_SHOCK_D, MFP_COMBAT, MF_ONCLOSE, GPO(GP_AI)),
    MOS("Ghost Teleport", OLW_POWERS_GHOST_TELEPORT_D, MFP_COMBAT, MF_NOW, MO_GT),  // v3.113.0 BUNDLE: was on Player
    // Items: the settings, then the give list (MfPageBuild)
    MCS("Endless Healing", "Drinks, ampoules and kits are not used up.", MFP_ITEMS, MF_NOW, MFR_CHEAT, MC_E_HEALING),
    MCS("Endless Candles", "Holy Candles are not used up.", MFP_ITEMS, MF_NOW, MFR_CHEAT, MC_E_CANDLES),
    MCS("Endless Swords", "Swords of Obedience are not used up.", MFP_ITEMS, MF_NOW, MFR_CHEAT, MC_E_SWORDS),
    MCS("Nobody Steals", "Nobody takes items away from you.", MFP_ITEMS, MF_NOW, MFR_CHEAT, MC_NO_STEAL),
    MOC("Medallion Lasts", OLW_COMBAT_MEDALLION_D, MFP_ITEMS, MF_NOW, GPO(GP_MED)),
    MBR("Drinks per Find", "How many Nutrition Drinks one find gives.", MFP_ITEMS, MF_BAR, MF_NOW, 1, 99, 1, 10, 1, MCB_DRINKS),  // v3.91 CHB
    MBR("Ampoules per Find", "How many Ampoules one find gives.", MFP_ITEMS, MF_BAR, MF_NOW, 1, 99, 1, 10, 1, MCB_AMPOULES),  // v3.91 CHB
    MBR("Med Kits per Find", "How many Portable Medical Kits one find gives.", MFP_ITEMS, MF_BAR, MF_NOW, 1, 99, 1, 10, 1, MCB_MEDKITS),  // v3.119.0
    MOS("Item Stacks", OLW_ITEMS_ITEM_STACKS_D, MFP_ITEMS, MF_ONCLOSE, MO_STACKS),
    MOS("Extended Toolbelt", OLW_ITEMS_TOOLBELT_D, MFP_ITEMS, MF_ONCLOSE, MO_BELT),
    MOS("Item Shine", OLW_ITEMS_ITEM_SHINE_D, MFP_ITEMS, MF_NOW, MO_SHINE),
    MOS("Discard Broken", OLW_ITEMS_DISCARD_BROKEN_D, MFP_ITEMS, MF_NOW, MO_DISCARD),
    MOA("Storage Chest", "Opens the chest.", MFP_ITEMS, MF_ONCLOSE, MFR_QUEUED, MQ_CHEST, 0),
    MOR("How Many", "For the list below. Bullets come as boxes, not one by one.", MFP_ITEMS, MF_BAR, MF_NOW, 1, 99, 1, 10, NULL, MO_AMOUNT),
    // Enemies (Health Bars and Bar Opacity are on the HUD page)
    MCR("Enemy Health", "How much enemies can take.", MFP_ENEMIES, MF_DIAL, MF_NEXTROOM, MFR_CHEAT, 10, 1000, 10, 100, 100, "%", MC_ENEMY_HP),
    MCS("Stand Still", "Enemies stop. You cannot hurt them meanwhile.", MFP_ENEMIES, MF_NOW, MFR_CHEAT, MC_STAND),
    MCS("Ignore Player", "Enemies do not notice you.", MFP_ENEMIES, MF_NOW, MFR_CHEAT, MC_IGNORE),
    MAS("Hit Each Other", "Their blows hurt other enemies too. They still hunt you.", MFP_ENEMIES, MF_NOW, MCA_HITEACH),  // v3.91 CHA
    MAR("Enemy Size", "How big enemies are. Their reach grows or shrinks too.", MFP_ENEMIES, MF_BAR, MF_ONCLOSE, 50, 200, 5, 25, 100, "%", MCA_ESIZE),  // v3.91 CHA
    MOC("Door Chase", OLW_ENEMIES_DOOR_CHASE_D, MFP_ENEMIES, MF_NOW, GPO(GP_FOLLOW)),
    MOC("Pursuit", OLW_ENEMIES_PURSUIT_D, MFP_ENEMIES, MF_NOW, MO_PURSUIT),
    MOC("Reveal Method", OLW_ENEMIES_REVEAL_METHOD_D, MFP_ENEMIES, MF_NOW, MO_REVEAL),
    MOC("Extra Enemies", OLW_ENEMIES_EXTRA_ENEMIES_D, MFP_ENEMIES, MF_NEXTROOM, GPO(GP_COPIES)),  // v3.91 ROWS
    MOC("Enemies Return", OLW_ENEMIES_ENEMIES_RETURN_D, MFP_ENEMIES, MF_NEXTROOM, GPO(GP_REVIVE)),  // v3.91 ROWS
    MOS("Obscure Victims", OLW_ENEMIES_OBSCURE_VICTIMS_D, MFP_ENEMIES, MF_NOW, MO_OBSCURE),  // v3.91 ROWS
    MOC("Seen in Visions", OLW_ENEMIES_SEEN_IN_VISIONS_D, MFP_ENEMIES, MF_NOW, MO_OBREVEAL),  // v3.91 ROWS
    MOA("Defeat All", "Enemies here fall as your kills, not bosses or story ghosts.", MFP_ENEMIES, MF_ONCLOSE, MFR_QUEUED | MFR_ASK, MRA_DEFEAT, 0),  // v3.91 CHA
    // Random (v3.91 TABS)
    { "Preset", OLW_MFM_PRESET_D, MFP_RANDOM, MF_CHOICE, MF_NOW, 0, 0, CN_PRESET_N - 1, 1, 1, -1, NULL, MrPreGet, MrPreSet, MrPreWhy, 0, g_mrPreName, CN_PRESET_N, 0, 0 },  // v3.107.0 MENU
    MOA("Load Preset", g_mrLoadHelp, MFP_RANDOM, MF_NOW, MFR_ASK, MRA_PRESET, 0),
    MOC("Drop Rate", OLW_DROPS_DROP_RATE_D, MFP_RANDOM, MF_NOW, GPO(GP_DROP)),  // v3.113.0 BUNDLE: here only (it stood on Items too)
    MOC("Random Items", "Other items than usual in each room.", MFP_RANDOM, MF_NEXTROOM, MO_RZITEMS),
    MOC("Random Enemies", "Other enemies than usual in each room.", MFP_RANDOM, MF_NEXTROOM, MO_RZMON),
    MOS("Room 302 Items", OLW_RANDO_INCLUDE_ROOM_D, MFP_RANDOM, MF_NEXTROOM, MO_RZINCL),  // v3.91 ROWS
    MOS("Spawn Site", OLW_RANDO_SPAWN_SITE_D, MFP_RANDOM, MF_NEXTROOM, MO_SPAWNSITE),  // v3.91 ROWS
    MOS("One Weapon Mode", OLW_CHANCES_ONE_WEAPON_MODE_D, MFP_RANDOM, MF_NEXTROOM, MO_ONEWPN),  // v3.91 ROWS
    MOC("Weapon Limits", OLW_CHANCES_WEAPON_LIMITS_D, MFP_RANDOM, MF_NEXTROOM, MO_LIMITS),  // v3.91 ROWS
    MOC("Random Outfit", OLW_RANDO_EILEEN_OUTFIT_D, MFP_RANDOM, MF_NEXTROOM, MO_RZOUT),  // v3.91 ROWS
    MOC("Reroll", OLW_RANDO_REROLL_D, MFP_RANDOM, MF_NEXTROOM, MO_REROLL),  // v3.91 ROWS
    MBS("Random Music", "Each world plays another world's music.", MFP_RANDOM, MF_ONCLOSE, MCB_MUSIC),  // v3.91 CHB; v3.106.0 SFX: this world's music changes too
    { "Random Sounds", "Enemies and things sound like others of their kind.", MFP_RANDOM, MF_CHOICE, MF_NOW, MFR_CHEAT, 0, SNR_N - 1, 1, 1, 0, NULL, McbGet, McbSet, McbWhy, MCB_SOUNDS, kMrSounds, SNR_N, 0, 0 },  // v3.106.0 SFX
    MOA("New Seed", "Mixes the random items and enemies anew.", MFP_RANDOM, MF_NEXTROOM, 0, MRA_SEED, 0),
    // Camera
    MOR("Distance", OLW_CAMERA_DISTANCE_D, MFP_CAMERA, MF_DIAL, MF_NOW, 0, 2000, 25, 100, NULL, CAMO(CAMK_DISTANCE)),
    MOR("Height", OLW_CAMERA_HEIGHT_D, MFP_CAMERA, MF_DIAL, MF_NOW, 0, 600, 10, 50, NULL, CAMO(CAMK_HEIGHT)),
    MOR("Camera FOV", "View angle of the shoulder camera.", MFP_CAMERA, MF_DIAL, MF_NOW, 20, 120, 1, 10, "deg", CAMO(CAMK_FOV)),
    MOS("Shoulder Camera", OLW_CAMERA_CAMERA_MODE_D, MFP_CAMERA, MF_NOW, CAMO(CAMK_ENABLE)),
    MOC("Side", OLW_CAMERA_SIDE_D, MFP_CAMERA, MF_NOW, CAMO(CAMK_SIDE)),
    MOR("Look Down", OLW_CAMERA_TILT_DOWN_D, MFP_CAMERA, MF_BAR, MF_NOW, -68, 68, 1, 10, "deg", CAMO(CAMK_TILTDOWN)),
    MOR("Smoothing", "How softly the camera follows. Low is softer.", MFP_CAMERA, MF_BAR, MF_NOW, 0.01f, 1, 0.01f, 0.1f, NULL, CAMO(CAMK_SMOOTHING)),
    MOC("World FOV", OLW_CONTROLS_WORLD_FOV_D, MFP_CAMERA, MF_NOW, MO_FOV),
    MOC("Room 302 FOV", OLW_CONTROLS_ROOM_302_FOV_D, MFP_CAMERA, MF_NOW, MO_FOVFP),
    MOS("Fixed Cameras", OLW_CAMERA_FIXED_ANGLES_D, MFP_CAMERA, MF_ONCLOSE, CAMO(CAMK_FIXED)),
    // (no Freeze Camera: unit M4 did not find it safe, MC_FREEZE_CAM has no row)
    MCS("No Run Zoom", "The game's cameras do not zoom when you run.", MFP_CAMERA, MF_NOW, MFR_CHEAT, MC_NO_RUN_ZOOM),
    MAR("Game Cam Distance", "How far the game's own following cameras stand.", MFP_CAMERA, MF_BAR, MF_ONCLOSE, 30, 400, 10, 50, 100, "%", MCA_CAMDIST),  // v3.91 CHA
    MRH("Walls", MFP_CAMERA),
    MOC("See Through Walls", OLW_STEERING_SEE_THROUGH_WALLS_D, MFP_CAMERA, MF_NOW, MO_SEE),  // v3.89 W
    MOS("Wall Zoom", OLW_STEERING_WALL_ZOOM_D, MFP_CAMERA, MF_NOW, CAMO(CAMK_WALLZOOM)),  // v3.91 ROWS
    MOR("Wall Margin", OLW_STEERING_WALL_MARGIN_D, MFP_CAMERA, MF_BAR, MF_NOW, 0, 200, 10, 50, NULL, CAMO(CAMK_WALLMARGIN)),  // v3.91 ROWS
    MRH("Steering", MFP_CAMERA),
    MOR("Turn Speed", OLW_STEERING_TURN_SPEED_D, MFP_CAMERA, MF_BAR, MF_NOW, 0, 1, 0.01f, 0.1f, NULL, CAMO(CAMK_TURNSPEED)),
    MOR("Tilt Speed", OLW_STEERING_TILT_SPEED_D, MFP_CAMERA, MF_BAR, MF_NOW, 0, 1, 0.01f, 0.1f, NULL, CAMO(CAMK_TILTSPEED)),
    MOS("Invert Sideways", OLW_STEERING_INVERT_TURN_D, MFP_CAMERA, MF_NOW, CAMO(CAMK_INVERTX)),
    MOS("Invert Up/Down", OLW_STEERING_INVERT_TILT_D, MFP_CAMERA, MF_NOW, CAMO(CAMK_INVERTY)),
    MOS("Mouse Camera", OLW_STEERING_MOUSE_CAMERA_D, MFP_CAMERA, MF_NOW, MO_MOUSE),
    MOR("Mouse Speed", OLW_STEERING_MOUSE_SENSITIVITY_D, MFP_CAMERA, MF_BAR, MF_NOW, CM_SENS_MIN, CM_SENS_MAX, 1, 5, NULL, MO_MSENS),
    // Picture
    MOR("Brightness", "The notch is your Options setting.", MFP_PICTURE, MF_DIAL, MF_NOW, 60, 255, 1, 10, NULL, MO_BRIGHT),
    MOR("Contrast", "The notch is your Options setting.", MFP_PICTURE, MF_DIAL, MF_NOW, 40, 255, 1, 10, NULL, MO_CONTRAST),
    MOC("Filter", OLW_EFFECTS_FILTER_D, MFP_PICTURE, MF_NOW, MO_FILTER),
    MOC("Filter Strength", OLW_EFFECTS_FILTER_STRENGTH_D, MFP_PICTURE, MF_NOW, MO_FSTR),
    MOS("Cutscene Filter", OLW_SETUP_CUTSCENE_FILTER_D, MFP_PICTURE, MF_NOW, MO_CUTFX),  // v3.102.0 SC302: the row of Effects > Environment
    MOR("Darkness", OLW_SETUP_DARKNESS_D, MFP_PICTURE, MF_BAR, MF_NOW, 0, 100, DS_PCT, 20, "%", MO(MOG_FXR, FXR_DARK)),  // v4.7.0 BARS: three bars
    MOS("Lantern", OLW_SETUP_LANTERN_D, MFP_PICTURE, MF_NOW, MO(MOG_FXR, FXR_LANT)),  // v3.91 LANT
    MOR("Lantern Range", OLW_SETUP_LANTERN_RANGE_D, MFP_PICTURE, MF_BAR, MF_NOW, 2, 12, 0.5f, 2, "m", MO(MOG_FXR, FXR_LRANGE)),
    MOR("Lantern Brightness", OLW_SETUP_LANTERN_BRIGHTNESS_D, MFP_PICTURE, MF_BAR, MF_NOW, 25, 200, 5, 25, "%", MO(MOG_FXR, FXR_LBRIGHT)),
    MOC("Bloom", OLW_EFFECTS_BLOOM_D, MFP_PICTURE, MF_NOW, MO(MOG_PP, PPE_BLOOM)),
    MOC("Colour Grade", OLW_EFFECTS_COLOUR_GRADE_D, MFP_PICTURE, MF_NOW, MO(MOG_PP, PPE_GRADE)),
    MOC("Depth of Field", OLW_DOF_IN_PLAY_D, MFP_PICTURE, MF_NOW, MO_DOF),
    MOC("Focus Radius", OLW_DOF_FOCUS_RADIUS_D, MFP_PICTURE, MF_NOW, MO(MOG_FXR, FXR_FOCUS)),  // v3.100.0 FOCUS
    MOS("Otherworld Lens", OLW_EFFECTS_OTHERWORLD_LENS_D, MFP_PICTURE, MF_ONCLOSE, MO(MOG_PP, PPE_LENS)),
    MCS("No Haunting Tint", "Hauntings do not colour the picture. They still hurt.", MFP_PICTURE, MF_ONCLOSE, MFR_CHEAT, MC_NO_TINT),
    MRH("Shadows", MFP_PICTURE),
    MOC("Shadow Edge", "Hard or soft edges of the shadows.", MFP_PICTURE, MF_NOW, MO_SHEDGE),
    MOC("Shadow Darkness", "How dark shadows are.", MFP_PICTURE, MF_NOW, MO_SHDARK),
    MRH("Film grain", MFP_PICTURE),
    MOC("Noise Strength", OLW_GRAIN_STRENGTH_D, MFP_PICTURE, MF_NOW, MO_NOISE),
    MOC("Grain Type", OLW_GRAIN_GRAIN_TYPE_D, MFP_PICTURE, MF_NOW, MO_NTYPE),  // v3.91 ROWS
    MOC("Grain Colour", OLW_GRAIN_GRAIN_COLOUR_D, MFP_PICTURE, MF_NOW, MO_NCOLOUR),  // v3.91 ROWS
    MOC("Lens Effect", OLW_GRAIN_LENS_EFFECT_D, MFP_PICTURE, MF_NOW, MO(MOG_FXR, FXR_LENS)),  // v3.93 LENS
    MOC("Lens Strength", OLW_GRAIN_LENS_STRENGTH_D, MFP_PICTURE, MF_NOW, MO(MOG_FXR, FXR_LENSSTR)),  // v3.93 LENS
    MRH("HD Pictures", MFP_PICTURE),  // v4.7.0 HDBAR
    MOC("Health Bar", OLW_HDPICTURES_HEALTH_BAR_D, MFP_PICTURE, MF_NOW, HUDO(HUDR_BAR)),
    MOC("Maps", OLW_HDPICTURES_MAPS_D, MFP_PICTURE, MF_NOW, MO(MOG_HDP, HDP_MAPS)),  // v4.8.0 HDPIC
    MOC("Memos", OLW_HDPICTURES_MEMOS_D, MFP_PICTURE, MF_NOW, MO(MOG_HDP, HDP_MEMOS)),
    MOC("Menu Backgrounds", OLW_HDPICTURES_MENU_BACKGROUNDS_D, MFP_PICTURE, MF_NOW, MO(MOG_HDP, HDP_MENUS)),
    MOC("Item Pictures", OLW_HDPICTURES_ITEM_PICTURES_D, MFP_PICTURE, MF_NOW, MO(MOG_HDP, HDP_ICONS)),
    // Fog (v3.91 TABS)
    MOC("Fog", OLW_FOG_FOG_D, MFP_FOG, MF_NOW, MO(MOG_FOG, 0)),
    MOC("Fog Density", OLW_FOG_DENSITY_D, MFP_FOG, MF_NOW, MO(MOG_FOG, 1)),
    MOC("Fog Colour", OLW_FOG_COLOUR_D, MFP_FOG, MF_NOW, MO(MOG_FOG, 2)),
    MOC("Fog Scatter", OLW_FOG_SCATTER_D, MFP_FOG, MF_NOW, MO(MOG_FOG, 3)),
    MOC("Fog Style", OLW_FOG_COMPLEX_FOG_D, MFP_FOG, MF_NOW, MO(MOG_FXR, FXR_STYLE)),
    MOC("Fog Wisps", OLW_FOG_WISPS_D, MFP_FOG, MF_NOW, MO(MOG_FXR, FXR_WISPS)),
    MOC("Ground Fog", OLW_FOG_GROUND_FOG_D, MFP_FOG, MF_NOW, MO(MOG_FXR, FXR_GROUND)),
    MCR("Game's Own Fog", "The fog the game itself puts in some rooms.", MFP_FOG, MF_SWITCH, MF_NOW, MFR_CHEAT, 0, 1, 1, 1, 1, NULL, MC_GAME_FOG),
    // HUD
    MOR("HUD Size", "How big the health and the rings are.", MFP_HUD, MF_DIAL, MF_NOW, 50, 200, 25, 25, "%", HUDO(HUDR_SIZE)),
    MOR("HUD Opacity", "How solid the HUD is.", MFP_HUD, MF_DIAL, MF_NOW, 10, 100, 10, 20, "%", HUDO(HUDR_OPAC)),
    MOR("Bar Opacity", "How solid the enemies' health bars are.", MFP_HUD, MF_DIAL, MF_NOW, 10, 100, 10, 20, "%", MO_BAROP),
    MOC("HUD Look", "Style, colours and opacity at once. Own = your own.", MFP_HUD, MF_NOW, HUDO(HUDR_LOOK)),  // v3.91 LOOK
    MOC("HUD Style", "The look of the HUD.", MFP_HUD, MF_NOW, HUDO(HUDR_STYLE)),
    MOC("Health Colour", "The colour of your health.", MFP_HUD, MF_NOW, HUDO(HUDR_COLOUR)),
    MOC("Outline Colour", "The colour of the HUD's outline.", MFP_HUD, MF_NOW, HUDO(HUDR_LINE)),
    MOC("Ring Colour", "The colour of the charge ring.", MFP_HUD, MF_NOW, HUDO(HUDR_RING)),
    MOC("Charge Ring", "When the ring for charged swings shows.", MFP_HUD, MF_NOW, HUDO(HUDR_CHARGE)),
    MOC("Charge Effect", OLW_HUDCOLOURS_CHARGE_EFFECT_D, MFP_HUD, MF_NOW, HUDO(HUDR_SFX)),  // v4.7.0 HDBAR
    MOC("Regen Effect", "A soft pulse while your health comes back.", MFP_HUD, MF_NOW, HUDO(HUDR_REGEN)),
    MOC("Curse Meter", OLW_HUD_CURSE_METER_D, MFP_HUD, MF_NOW, MO(MOG_HB, HB_K_CURSE)),
    MOC("Health Gauge", "Auto Hide shows it when needed. Kept with your next save.", MFP_HUD, MF_ONCLOSE, MO_GAUGE),  // v3.91 ROWS
    MOC("Item Icons", "The item icons on screen. Kept with your next save.", MFP_HUD, MF_ONCLOSE, MO_ICONS),  // v3.91 ROWS
    MOC("Belt Colours", "The Toolbelt's frames by kind of item.", MFP_HUD, MF_ONCLOSE, HUDO(HUDR_BELT)),
    MOC("Weapon Cursor", "The belt cursor's colour on a weapon.", MFP_HUD, MF_ONCLOSE, HUDO(HUDR_WCUR)),  // v3.91 LOOK
    MOC("Item Cursor", "The belt cursor's colour on an item.", MFP_HUD, MF_ONCLOSE, HUDO(HUDR_ICUR)),  // v3.91 LOOK
    MOC("Examine Icon", "What shows when you can look at something.", MFP_HUD, MF_ONCLOSE, HUDO(HUDR_EYE)),
    MBS("Hide HUD", "Health, belt and icons are not drawn. For pictures.", MFP_HUD, MF_NOW, MCB_HIDEHUD),  // v3.91 CHB
    MRH("Enemies' bars", MFP_HUD),
    MOC("Health Bars", OLW_HEALTHBARS_HEALTH_BARS_D, MFP_HUD, MF_NOW, MO(MOG_HB, HB_K_BARS)),
    MOC("Bar Place", "Where the enemies' health bars are drawn.", MFP_HUD, MF_NOW, MO_BARPLACE),  // v3.91 ROWS
    // Sound (v3.91 TABS)
    MOR("Music Volume", "Music volume. Kept with your next save.", MFP_SOUND, MF_DIAL, MF_NOW, 0, 100, 10, 20, "%", MO_MUSIC),  // v3.91 ROWS
    MOR("SFX Volume", "Effects volume. Kept with your next save.", MFP_SOUND, MF_DIAL, MF_NOW, 0, 100, 10, 20, "%", MO_SFX),  // v3.91 ROWS
    MOR("Voice Volume", OLW_SOUND_VOICE_VOLUME_D, MFP_SOUND, MF_DIAL, MF_NOW, 0, 100, SND_VOICE_STEP, 20, "%", MO_VOICE),
    MOC("Sound Output", OLW_SOUND_SOUND_MODE_D, MFP_SOUND, MF_NOW, MO_SOUND),
    MOC("Night Mode", OLW_SOUND_NIGHT_MODE_D, MFP_SOUND, MF_NOW, MO_NIGHT),
    MOR("Stereo Width", OLW_SOUND_STEREO_WIDTH_D, MFP_SOUND, MF_BAR, MF_NOW, 0, 100, SND_WIDTH_STEP, 20, "%", MO_WIDTH),  // v3.91 ROWS
    MOC("Room Reverb", OLW_SOUND_ROOM_REVERB_D, MFP_SOUND, MF_NOW, MO_REVERB),  // v3.91 ROWS
    MRH("Subtitles", MFP_SOUND),
    MOS("Subtitles", "Subtitles on or off. Kept with your next save.", MFP_SOUND, MF_NOW, MO_SUBS),  // v3.91 ROWS
    MOC("Subtitle Size", OLW_SUBTITLES_SIZE_D, MFP_SOUND, MF_NOW, MO(MOG_SUB, SUB_SIZE)),
    MOC("Subtitle Colour", "The colour of the subtitles.", MFP_SOUND, MF_NOW, MO(MOG_SUB, SUB_COLOUR)),
    MOC("Subtitle Edge", OLW_SUBTITLES_EDGE_D, MFP_SOUND, MF_NOW, MO(MOG_SUB, SUB_EDGE)),  // v3.91 ROWS
    MOC("Subtitle Box", OLW_SUBTITLES_BOX_D, MFP_SOUND, MF_NOW, MO(MOG_SUB, SUB_BOX)),  // v3.91 ROWS
    // Travel: the places, then World with its rooms right below (MfPageBuild)
#ifdef EDE_HOOKS
    MOA("Editor", "Fly through this room and change what is in it.", MFP_TRAVEL, MF_NOW, 0, MRA_EDITOR, 0),  // v3.111.0 EDITOR E3: first of its page (MfRowsInit)
#endif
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
    // Settings (Menu Size first: a second click finds it again after the window changed)
    MOC("Menu Size", "Size of this window. Auto: larger below 720 lines.", MFP_SETTINGS, MF_NOW, MO_MENUSIZE),  // v3.91 ROWS
    MOC("Frame Rate", "More is smoother. Above 60 needs a fast PC.", MFP_SETTINGS, MF_ONCLOSE, MO_FPS),
    { "Difficulty", OLW_COMBAT_DIFFICULTY_D, MFP_SETTINGS, MF_CHOICE, MF_NOW, MFR_ASK, 0, 0, 1, 1, MR_NO, NULL, MrGet, MrSet, MrWhy, MO_DIF, NULL, 0, 0, 0 },
    MCS("Keep Cheats", "This menu's cheats stay on at the next start.", MFP_SETTINGS, MF_NEXTSTART, 0, MC_KEEP),
    MRH("Controls", MFP_SETTINGS),
    MOC("Vibration", "Pad rumble. Low is the game's. Off: kept at your next save.", MFP_SETTINGS, MF_NOW, MO_VIB),  // v3.91 ROWS: Off is the game's byte
    MOS("Lock-On Walk", OLW_COMBAT_LOCK_ON_WALK_D, MFP_SETTINGS, MF_NOW, MO_LOCKWALK),
    MOS("Map Shortcut", OLW_CONTROLS_MAP_SHORTCUT_D, MFP_SETTINGS, MF_NOW, MO_MAP),
    MOC("Default Speed", "Walk or run when you move. Kept with your next save.", MFP_SETTINGS, MF_NOW, MO_SPEED),  // v3.91 ROWS
    MOS("Analog Movement", OLW_CONTROLS_ANALOG_MOVEMENT_D, MFP_SETTINGS, MF_NOW, MO_ANALOG),  // v3.91 ROWS
    MRH("Vision key", MFP_SETTINGS),
    MOC("Toggle Vision", OLW_EFFECTS_TOGGLE_VISION_D, MFP_SETTINGS, MF_NOW, MO_VISION),
    MOC("Vision Duration", "How long the key's vision lasts, from its next use.", MFP_SETTINGS, MF_NOW, MO_VISDUR),  // v3.91 ROWS
    MOC("Vision Cooldown", OLW_SETUP_VISION_COOLDOWN_D, MFP_SETTINGS, MF_NOW, MO_VISCOOL),  // v3.91 ROWS
    MRH("Story and save", MFP_SETTINGS),  // v3.91 CHB
    { "Choose Ending", "Set it before the last fight ends. Your save counts it.", MFP_SETTINGS, MF_CHOICE, MF_NOW, MFR_CHEAT, 0, MCBE_N - 1, 1, 1, 0, NULL, McbGet, McbSet, McbWhy, MCB_ENDING, kMrEnding, MCBE_N, 0, 0 },
    MOA("Unlock Extras", "Nurse and second outfit, All Weapons. Copies the save first.", MFP_SETTINGS, MF_NOW, MFR_CHEAT | MFR_ASK, MRA_CHB, MCBQ_UNLOCK),
    MOA("Copy My Save", "Keeps a copy of your save file next to it.", MFP_SETTINGS, MF_NOW, 0, MRA_CHB, MCBQ_COPY),
};
#define MR_DEFS ((int)(sizeof g_mrDef / sizeof g_mrDef[0]))
// v3.117.0 REGEN: the row under Regeneration (tab Player), only beside a Playable Eileen without the row Regen (PrwRegenGone): so it is no part of g_mrDef,
// MrHerList puts it in. Beside an older version her own three rows stand there instead
static MfRow g_mrHerRegen[1] = {
    MOS("Eileen's Regen", "Eileen heals slowly when unhurt. Needs Regeneration Off.", MFP_HENRY, MF_NOW, MO_HERREGEN),
};
// v3.119.0 (the user: "Companion set to Henry should cycle his outfits not Eileen's"): in the place of Companion Outfit while Henry walks with her. He has one
// so far: the row is grey and says so. A second one (the brown coat) = its word here and what MrHisOutGet / Set do with it. Eileen's own choice
// ([EileenOutfit] Outfit) is never touched from here.
static const char *const kMrHisOutfit[] = { "Default" };
#define MR_HIS_OUTFITS ((int)(sizeof kMrHisOutfit / sizeof kMrHisOutfit[0]))
#define MR_HIS_ONE "Henry has one outfit so far."
static float MrHisOutGet(int o) { (void)o; return 0.0f; }
static void MrHisOutSet(int o, float v, int save) { (void)o, (void)v, (void)save; }
static const char *MrHisOutWhy(int o) { (void)o; return MR_HIS_OUTFITS < 2 ? MR_HIS_ONE : NULL; }
static MfRow g_mrHisOutfit[1] = {
    { "Companion Outfit", MR_HIS_ONE, MFP_EILEEN, MF_CHOICE, MF_ONCLOSE, 0, 0, (float)(MR_HIS_OUTFITS - 1), 1, 1, 0, NULL, MrHisOutGet, MrHisOutSet, MrHisOutWhy, 0,
      kMrHisOutfit, MR_HIS_OUTFITS, 0, 0 },
};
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

// ---------------------------------------------------------------- v3.97.0 ROWS: Playable Eileen's rows (perows.inc), the third list made at run time
// While we show them the tab Eileen is one list: Play As, then her groups with their headings, our own rows of the tab under At Your Side; the tab Settings
// gets the heading Cutscenes at its end. The list holds pointers, and a row's place in memory never changes (menu.inc MhRebuild counts on it).
// Without her (PrwOn() 0) there is no list and both tabs are g_mrDef's rows as before.
#define MR_HER_MAX (PRS_ROWS + PRG_N + 48)
static MfRow g_mrHer[PRS_ROWS], g_mrHerHead[PRG_N], *g_mrList[PRB_N][MR_HER_MAX];
static int g_mrListN[PRB_N], g_mrListGen[PRB_N], g_mrFresh = 1, g_mrOursOn;  // 0 = no list | PrwGen as it was built | the next build opens a page | our rows of a pair that were on then
static void MfRowsFresh(void) { g_mrFresh = 1; }
static const BYTE kMrHerPage[PRB_N] = { MFP_EILEEN, MFP_SETTINGS, MFP_HUD, MFP_HENRY };  // v3.113.0 BUNDLE: + HUD, Player
static int MrHerIx(int page) { int i; for (i = 0; i < PRB_N; ++i) if (kMrHerPage[i] == page) return i; return -1; }
static int MfRowsHers(int page) { return MrHerIx(page) >= 0; }
static float MrHerGet(int id) { return PrwGet(id); }
static int g_mrHis;                            // v3.108.0 COMPANION: Henry walks with her (or will, from the next door on)
static int MrHis(void) { return PrwOn() && PrwGet(PRW_COMPANION) == 1.0f && PrwGet(PRW_PLAYAS) == 1.0f; }  // (-1 = she has no such row)
// v3.119.0 (the user): Never Cursed, hers and ours, is grey while Henry is the companion. Only the row: what is chosen stays, in force too
static const char kMrNeedsHer[] = "Needs Companion Eileen";
static const char *MrHerWhy(int id) { return g_mrHis && id == (int)kPrsPair[PRP_UNCURSED] ? kMrNeedsHer : PrwWhy(id); }
static const char *MrUncursedWhy(int id) { return g_mrHis ? kMrNeedsHer : McWhy(id); }
static void MrHerSet(int id, float v, int save)
{
    const PeRow *const r = PrwFind(id);
    const char *why;
    if (!r || !PrsSend(r, &v)) return;          // her side has gone, or "Custom" came back meanwhile: that is never sent
    if (PrwSet(id, v, save)) return;
    why = PrwOn() ? PrwWhy(id) : NULL;
    if (save && PrwOn()) PwSettle(id, 0);       // not saved: what stood without the file goes too, the row shows what holds
    g_mfRefused = 1;
    if (why) MfSay(why);
    else MfSay(save ? "It could not be saved." : "Not possible now.");
}
static int MfRowRing(const MfRow *r, int *curse)  // v3.113.0 BUNDLE: her ring by its word (hers begin with Always, ours with Off)
{
    const PeRow *p;
    const char *w;
    int v;
    if (!r || r->set != MrHerSet || PrsAnchor((DWORD)r->arg) != PRA_CURSE) return 0;
    if (!curse) return 1;
    p = PrwFind(307), v = (int)PrwGet(307);
    w = p && p->kind == PRK_CHOICE && v >= 0 && v < p->nwords ? p->words[v] : "";
    *curse = !strcmp(w, "Off") ? HB_CMV_OFF : !strcmp(w, "With Curse") ? HB_CMV_WITH : HB_CMV_ON;
    return 1;
}
static const char *MfRowNote(const MfRow *r) { return r->set == MrHerSet ? PrwNote(r->arg) : NULL; }
static MfRow *MrHerRow(int i)
{
    static const MfRow zero;
    const PeRow *const p = PwRowNo(i);
    MfRow *const r = &g_mrHer[i];
    *r = zero;
    r->label = PrsLabel(p->id) ? PrsLabel(p->id) : p->label, r->help = p->help, r->unit = p->unit;
    r->page = kMrHerPage[MfHersOnly() ? PRB_EILEEN : PrsTabOf(p)];  // v3.115.0 X2
    r->kind = (unsigned char)(p->kind == PRK_BAR ? MF_BAR : p->kind == PRK_SWITCH ? MF_SWITCH : MF_CHOICE);  // (Play As, 16: a choice)
    r->when = p->when, r->flags = MFR_CUSTOM;   // (her cheats are not MFR_CHEAT: they stay in her ini, whatever Keep Cheats says)
    r->lo = p->lo, r->hi = p->hi, r->step = p->step, r->big = PrsBig(p), r->def = p->def < p->lo ? p->lo - 1.0f : p->def;
    r->get = MrHerGet, r->set = MrHerSet, r->why = MrHerWhy, r->arg = (int)p->id;
    if (r->kind == MF_CHOICE) r->names = p->words, r->count = p->nwords, r->lo = 0, r->hi = (float)(p->nwords - 1);
    return r;
}
static int MrPairOurs(const MfRow *r)           // PRP_* of a row of ours that has a double, else -1
{
    if (r->get == McGet) return r->arg == MC_HER_UNHURT ? PRP_UNHURT : r->arg == MC_HER_UNCURSED ? PRP_UNCURSED : -1;
    return r->get == MrGet && r->arg == MO_HERWEAPON ? PRP_WEAPON : -1;
}
static int MrOursOn(void)                       // which of our doubles are on (Her Weapon is one order, not a setting that stays)
{
    return (McGet(MC_HER_UNHURT) != 0.0f ? 1 << PRP_UNHURT : 0) | (McGet(MC_HER_UNCURSED) != 0.0f ? 1 << PRP_UNCURSED : 0);
}
static int MrCurseOurs(const MfRow *r) { return r->get == MrGet && r->arg == MO(MOG_HB, HB_K_CURSE); }
static int MrHerBeside(int anchor, const BYTE *use, int fill, MfRow **out, int n)  // v3.113.0 BUNDLE: her rows that stand beside one of ours
{
    int i;
    for (i = 0; i < PwRows(); ++i)
        if (use[i] && PrsAnchor(PwRowNo(i)->id) == anchor) out[n++] = fill ? MrHerRow(i) : &g_mrHer[i];
    return n;
}
static int MrHerList(int ix, int fill, MfRow **out)  // the page's list as it should be now; 0 = none
{
    static const char *const kHead[PRG_N] = { "Play As", "Her Look", "When You Play Her", "At Your Side", "In Scenes", "Eileen's HUD", "Colours", "Room 302", "Cutscenes" };
    const int page = kMrHerPage[ix], own = g_mrCount[page], rows = PwRows(), on = g_mrOursOn | MrOursOn();
    int see[PRP_N], n = 0, g, i, k, h, coat = -1;
    const int his = MrHis();                    // v3.119.0
    const int one = MfHersOnly();               // v3.115.0 X2: all of hers on this one page, nothing of ours (MfRowsInit did not run: own is 0), so no doubles
    BYTE use[PRS_ROWS];
    if (!rows) return 0;
    for (i = 0; i < rows; ++i) use[i] = (BYTE)PrwShown((int)PwRowNo(i)->id);  // (asks her now)
    if (!PrwOn()) return 0;                     // (a call faulted)
    // v3.123.0: one outfit row follows the companion: her row 710 (Henry's Outfit) stands in the place of ours while he is there, and nowhere else
    for (i = 0; i < rows && !one; ++i)
        if (use[i] && PwRowNo(i)->id == PRW_HISOUTFIT) coat = his ? i : -1, use[i] = 0;
    for (k = 0; k < PRP_N; ++k) {
        see[k] = PRP_SEE_OURS;
        for (i = 0; i < rows && !one; ++i)
            if (PwRowNo(i)->id == kPrsPair[k]) see[k] = PrsPair(k, use[i], PwStateOf(kPrsPair[k]), on >> k & 1), use[i] = (BYTE)(use[i] && (see[k] & PRP_SEE_HERS));
    }
    if (ix != PRB_EILEEN)
        for (i = 0; i < own; ++i) {
            MfRow *const r = &g_mrDef[g_mrFirst[page] + i];
            if (MrCurseOurs(r)) n = MrHerBeside(PRA_CURSE, use, fill, out, n);  // v3.113.0 BUNDLE
            out[n++] = r;
            if (r->get == MrGet && r->arg == GPO(GP_REGEN)) {
                if (PrwRegenGone()) out[n++] = &g_mrHerRegen[0];  // v3.117.0 REGEN: ours, only when hers (502) is gone
                n = MrHerBeside(PRA_REGEN, use, fill, out, n);
            }
        }
    for (g = 0; g < PRG_N; ++g) {
        if (!PrsHere(one, ix, g)) continue;
        h = n;
        if (g != PRG_PLAYAS) {                  // (Play As is one row and says it itself)
            if (fill) {
                MrListRow(&g_mrHerHead[g], page, PwHeading(PrsHeadOf(g), kHead[g]), "", 0, -1);
                g_mrHerHead[g].why = NULL;
            }
            out[n++] = &g_mrHerHead[g], ++h;
        }
        if (g == PRG_SIDE)
            for (i = 0; i < own; ++i) {
                MfRow *r = &g_mrDef[g_mrFirst[page] + i];
                if (his && r->get == MrGet && r->arg == MO_OUTFIT) r = coat < 0 ? &g_mrHisOutfit[0] : fill ? MrHerRow(coat) : &g_mrHer[coat];  // v3.119.0; v3.123.0: her 710
                k = MrPairOurs(r);
                if (k < 0 || (see[k] & PRP_SEE_OURS)) out[n++] = r;
            }
        for (i = 0; i < rows; ++i)
            if (use[i] && !PrsBeside(one, PwRowNo(i)->id) && PrsGroup(PwRowNo(i)) == g) out[n++] = fill ? MrHerRow(i) : &g_mrHer[i];
        if (n == h && g != PRG_PLAYAS) --n;     // a heading without rows
    }
    return n;
}
// v3.108.0 COMPANION: g_mrHis: our rows of the one at your side say "his"
static void MrHisWords(MfRow *r)
{
    if (r->get != McGet) return;
    switch (r->arg) {
    case MC_HER_HEALTH:
        r->label = g_mrHis ? "His Health" : "Her Health";
        r->help = g_mrHis ? "Henry's health now." : "Eileen's health now.";
        break;
    case MC_HER_UNHURT:
        r->label = g_mrHis ? "He Is Unhurt" : "She Is Unhurt";
        r->help = g_mrHis ? "Henry's health is filled all the time." : "Eileen's health is filled all the time.";
        break;
    case MC_HER_UNCURSED: r->why = MrUncursedWhy; break;  // v3.119.0
    case MC_HER_FOLLOWS:
        r->label = g_mrHis ? "He Follows" : "She Follows";
        r->help = g_mrHis ? "Henry comes along even when he is far away." : "Eileen comes along even when she is far away.";
        break;
    }
}
static void MrHerBuild(int ix)
{
    int i;
    if (g_mrFresh) g_mrOursOn = 0;
    g_mrOursOn |= MrOursOn();                   // a double of ours that is on stays there until the page is opened anew, also when it is switched off now
    g_mrListN[ix] = MrHerList(ix, 1, g_mrList[ix]);
    g_mrListGen[ix] = PrwGen();
    if (ix == PRB_HUD)
        for (i = 0; i < g_mrCount[MFP_HUD]; ++i) {  // v3.113.0 BUNDLE: ours is the ring of the one at your side, hers the played Eileen's
            MfRow *const r = &g_mrDef[g_mrFirst[MFP_HUD] + i];
            if (!MrCurseOurs(r)) continue;
            r->label = g_mrListN[ix] ? "Companion Meter" : OLW_HUD_CURSE_METER_L;
            r->help = g_mrListN[ix] ? "The curse ring of the one at your side." : OLW_HUD_CURSE_METER_D;
        }
    if (ix) return;
    g_mrHis = g_mrListN[0] && MrHis();
    for (i = 0; i < g_mrCount[MFP_EILEEN]; ++i) {  // our outfit row is the companion's, her row Outfit is the played Eileen's
        MfRow *const r = &g_mrDef[g_mrFirst[MFP_EILEEN] + i];
        MrHisWords(r);
        if (r->get != MrGet || r->arg != MO_OUTFIT) continue;
        r->label = g_mrListN[0] ? "Companion Outfit" : "Her Outfit";
        r->help = g_mrListN[0] ? "Eileen at your side. The Randomizer can overrule it." : "Default: the game decides. The Randomizer can overrule it.";
    }
}
static int MfRowsMoved(int page)
{
    MfRow *now[MR_HER_MAX];
    const int ix = MrHerIx(page);
    int n;
    if (page == MFP_ENEMIES) return PaPStale();  // v3.102.0 PLAYAS
    if (ix < 0 || g_mrListGen[ix] == PrwGen()) return 0;
    n = MrHerList(ix, 0, now);
    g_mrListGen[ix] = PrwGen();
    return n != g_mrListN[ix] || (!ix && g_mrHis != (n && MrHis())) || memcmp(now, g_mrList[ix], n * sizeof now[0]) != 0;
}

// ---------------------------------------------------------------- the contract
// v3.91 TABS: once, at the first opening after the update, the bottom line names the new tabs. [Menu] TabsSeen (hidden) keeps that it was said.
static int g_mrTabsDone;
static void MrTabsSeen(void)
{
    if (!g_iniFallback && !WritePrivateProfileStringA("Menu", "TabsSeen", "1", g_iniPath))
        Log("floating menu: [Menu] TabsSeen could not be saved (error %lu): the notice of the new tabs comes again", GetLastError());
}
static void MrTabsNotice(void)
{
    char b[8];
    if (g_mrTabsDone || !MfOpen() || MfHersOnly()) return;  // v3.115.0 X2: (no other tab there)
    g_mrTabsDone = 1;
    GetPrivateProfileStringA("Menu", "TabsSeen", "0", b, sizeof b, g_iniPath);
    if (b[0] == '1') return;
    MfSay("New tabs: Combat, Random, Fog, Sound.");
    MrTabsSeen();
}
static int MrColourRow(int arg) { return arg >> 8 == MOG_HUD && (arg & 0xFF) >= HUDR_COLOUR && (arg & 0xFF) <= HUDR_RING; }  // v4.7.0 HDBAR: their lists hold Original too (Stock); MfPageBuild
static void MfRowsInit(void)
{
    static const char *pool[512];  // v3.91 TABS: room for the rows this version adds
    static int used;
    int i, v, n;
    if (used) return;
    g_mrHerRegen[0].def = MrDefault(MO_HERREGEN);  // v3.117.0 REGEN
    MrPresetList();  // v3.107.0 MENU: the row Preset has its names before its page is first built
    for (i = 0; i < MR_DEFS; ++i) {
        MfRow *const r = &g_mrDef[i];
        if (!g_mrCount[r->page]) g_mrFirst[r->page] = i;
        ++g_mrCount[r->page];
        if (r->get != MrGet) continue;
        if (r->kind == MF_CHOICE) {
            n = MrColourRow(r->arg) ? 7 : r->arg == MO_FPS ? FPS_N : MrCount(r->arg) + (r->arg == CAMO(CAMK_SIDE) ? 1 : 0);  // (room for 120 / 180 and for Custom)
            if (used + n > (int)(sizeof pool / sizeof pool[0])) {
                Log("floating menu: no room for the words of %s: the row shows none", r->label);  // (the test keeps this from happening)
                continue;
            }
            r->names = pool + used;
            for (v = 0; v < n; ++v)
                pool[used++] = MrColourRow(r->arg) ? HudRowWord(HUDR_SCOL, v) : r->arg == MO_FPS ? kFpsName[v] : r->arg == CAMO(CAMK_SIDE) && v == kCamOptN[CAMR_SIDE] ? "Custom" : MrWord(r->arg, v);
            r->count = MrCount(r->arg);
            r->hi = (float)(r->count - 1);
        }
        r->def = r->arg >> 8 == MOG_HUD ? MrHudShown(r->arg & 0xFF, kHudSetNew[r->arg & 0xFF]) : MrDefault(r->arg);  // (a new install's values)
        if (r->def < r->lo || r->def > r->hi) r->def = r->lo - 1;  // none (World, Place, Difficulty)
        if (r->arg >> 8 == MOG_CAM)  // two notches: what the Options row offers
            for (v = 0; v < CAMR_N; ++v)
                if (kCamRowKey[v] == (r->arg & 0xFF) && CamIsRange(v) && (kCamLo[v] > r->lo || kCamHi[v] < r->hi))  // v3.91 ROWS: none for Wall Margin
                    r->mark0 = kCamLo[v], r->mark1 = kCamHi[v];
    }
#ifdef EDE_HOOKS
    if (!EdeOffered()) ++g_mrFirst[MFP_TRAVEL], --g_mrCount[MFP_TRAVEL];  // v3.111.0 EDITOR E3: the hidden [Menu] Editor=0: no row
#endif
    MfPageBuild(MFP_ITEMS);
    MfPageBuild(MFP_TRAVEL);
    if (g_iniCreated) MrTabsSeen();  // v3.91 TABS: a new install has no old tabs to be told about
}
static void MfPageBuild(int page)
{
    int i, v, d;
    if (page < 0 || page >= MFP_N) return;
    MrTabsNotice();  // v3.91 TABS: (the first page built while the menu is open: MhBegin)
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
    if (page == MFP_RANDOM) MrPresetList();  // v3.107.0 MENU
    d = page == MFP_COMBAT ? DifRead() : 0;  // v3.91 TABS: the magazines' tab
    for (i = 0; i < g_mrCount[page]; ++i) {
        MfRow *const r = &g_mrDef[g_mrFirst[page] + i];
        if (r->get == MrGet && (r->arg == CAMO(CAMK_SIDE) || r->arg == MO_FPS)) {
            r->count = MrCount(r->arg);
            r->hi = (float)(r->count - 1);
        }
        if (r->get == MrPreGet) r->count = g_mrPreN, r->hi = (float)(g_mrPreN - 1);  // v3.107.0 MENU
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
        if (r->get == MrGet && MrColourRow(r->arg) && r->names) {  // v4.7.0 HDBAR: with a HUD Style: without Original, the list's first
            static const char *const *s_all[HUDR_N];
            const int k = r->arg & 0xFF, off = HudRowUi(k) == k;
            if (!s_all[k]) s_all[k] = r->names;
            r->names = s_all[k] + off, r->count = 7 - off, r->hi = (float)(r->count - 1);
        }
        if (r->get == MrGet && r->arg >> 8 == MOG_HUD) r->def = MrHudShown(MrSub(r->arg), kHudSetNew[MrSub(r->arg)]);
        if (r->get == MrGet && (r->arg == HUDO(HUDR_WCUR) || r->arg == HUDO(HUDR_ICUR))) r->count = HudRowOffers(r->arg & 0xFF), r->hi = (float)(r->count - 1);  // v3.91 LOOK
        if (r->get == MrGet && (r->arg == MO_BRIGHT || r->arg == MO_CONTRAST)) r->def = (float)MrPicGame(r->arg == MO_BRIGHT);
        if (r->get == McGet && r->arg == MC_MAG_PISTOL)  // the game's own magazine: 12 on Easy, 10 on Normal, 8 on Hard (the revolver: always 6)
            r->def = d == 1 ? 12.0f : d == 3 ? 8.0f : 10.0f;
    }
    if (MrHerIx(page) >= 0) MrHerBuild(MrHerIx(page));  // v3.97.0 ROWS
    if (page == MFP_ENEMIES) PaPBuild();  // v3.102.0 PLAYAS: Play As, behind the page's own rows
    g_mrFresh = 0;  // v3.97.0 ROWS
}
static int MfRowCount(int page)
{
    if (page < 0 || page >= MFP_N) return 0;
    if (MrHerIx(page) >= 0 && g_mrListN[MrHerIx(page)]) return g_mrListN[MrHerIx(page)];  // v3.97.0 ROWS
    if (page == MFP_TRAVEL && g_mrRoomsOf != g_mrWorld) MrBuildRooms();  // World was changed: its rooms at once
    return g_mrCount[page] + (page == MFP_ITEMS ? g_mrItems : page == MFP_TRAVEL ? g_mrRooms : page == MFP_ENEMIES ? PaPCount() : 0);  // v3.102.0 PLAYAS: + Play As
}
static int MrPaRow(unsigned id) { return g_mrCount[MFP_ENEMIES] + PaPFind(id); }  // v3.102.0 PLAYAS: the line of a row of Play As on the page Enemies
static const MfRow *MfRowAt(int page, int i)
{
    static const MfRow none = { "", "", 0, MF_HEAD, 0, 0, 0, 1, 1, 1, -1 };
    const int n = MfRowCount(page);
    MfRow *r;
    float m;
    if (i < 0 || i >= n) return &none;
    if (MrHerIx(page) >= 0 && g_mrListN[MrHerIx(page)]) {  // v3.97.0 ROWS
        r = g_mrList[MrHerIx(page)][i];
        if (r < g_mrDef || r >= g_mrDef + MR_DEFS) return r;
    } else if (i >= g_mrCount[page]) return page == MFP_ENEMIES ? PaPAt(i - g_mrCount[page]) : page == MFP_ITEMS ? &g_mrItem[i - g_mrCount[page]] : &g_mrRoom[i - g_mrCount[page]];
    else r = &g_mrDef[g_mrFirst[page] + i];  // v3.97.0 ROWS
    if (r->get == McGet && (r->arg == MC_HEALTH || r->arg == MC_HER_HEALTH)) {  // their end is the present maximum (Full Health, difficulty)
        m = McMax(r->arg);
        r->hi = m >= 2 && m < 100000 ? m : 100.0f;
    }
    if (page == MFP_TRAVEL && r->arg == MO_PLACE && r->get == MrGet) MrPlaceTexts();
    if (r->help == g_mrLoadHelp) _snprintf_s(g_mrLoadHelp, sizeof g_mrLoadHelp, _TRUNCATE, OLW_MFM_LOADS, CnPickName(CnPick()));  // v3.107.0 MENU
    if (r->help == g_mrRegenHelp)  // v3.102.0 PEC: Off with Playable Eileen's own healing: the line says that hers goes on
        MrHelp(g_mrRegenHelp, RgOffStillHeals() ? RG_TXT_PE_OFF : NULL, OLW_PLAYER_REGENERATION_D);
    return r;
}
static int MfRowAct(const MfRow *r)
{
    int a, i;
    const char *w;
    if (!r || (r->kind != MF_ACTION && r->kind != MF_ITEM)) return 0;
    if (PaPIdOf(r)) return PaPAct(r);  // v3.102.0 PLAYAS
    a = r->arg >> 16;
    i = MrIdxOf(r->arg);
    w = MrActWhy(r->arg);
    if (w) {
        MfSay(w);
        return 0;
    }
    switch (a) {
    case MRA_PRESET: return MrPreLoad();  // v3.107.0 MENU: asked (MFR_ASK); the menu stays open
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
    case MRA_DEFEAT:  // v3.91 CHA: runs after the menu has closed (McaTick); a refusal is said there
        if (!McaAct(MCAQ_DEFEAT, 0, 0)) return 0;
        MfCloseSoon();
        return 1;
    case MRA_CHB: return McbAct(i, 0, 0);  // v3.91 CHB: at once, the menu stays open
#ifdef EDE_HOOKS
    case MRA_EDITOR: return EdeOpen();     // v3.111.0 EDITOR E3: in this window's place
#endif
    }
    if (!McAct(a, i, a == MQ_GIVE ? g_mrAmount : 1)) return 0;
    MfCloseSoon();
    return 1;
}
