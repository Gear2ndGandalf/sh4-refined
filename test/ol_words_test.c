// v3.53 OL1: native test of src\ol_words.h (test\build_ol_words_test.cmd), the Options layout's words (round R1).
// 1. Every text the build shows from the header keeps the plan's limits (staging\options_layout\PLAN.md section 3):
//    labels 18, values 13, descriptions one line of 52, titles 28, an added sentence 52 (a format's %d / %g counted as
//    4 characters); no control character, no leading / trailing / double blank (the game's byte strings show them).
// 2. Every screen word that differs from its ini word (PLAN section 7) round-trips: OlShow(ini) is the screen word,
//    OlIni(screen) the same ini word; inside a map no two screen or ini words alike; a word outside a map shows as
//    written. The maps' ini words are the code's own ini words (the sim headers' tables where the code keeps them there,
//    else a copy of the .inc table, named).
// 3. The composed lines the code builds (a line + " Enter: ...", + " F7 in play: ...", the Renderer's backend, the
//    Regeneration delay) are listed with their worst case.
// Usage: out\ol_words_test.exe
#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../src/ol_words.h"
#include "../src/fadein_sim.h"   // kFiModeName (the [Gameplay] FadeIn words)
#include "../src/rando_sim.h"    // kRzR302Name (the [Randomizer] Room302 words)  // v3.56 RI356: checked equal to the row's values below
#include "../src/font_sim.h"     // kFnRowStem (the [Textures] MenuFont words)
#include "../src/menuwide_sim.h"  // v3.62 MERGE: kMwSidesIni / MwSidesParse ([Window] MenuSides, written by Wide Sides)
#include "../src/ws_sim.h"       // v3.61 WS361: kWsCutIni / WsCutParse (the [Window] CutsceneView words)  // v3.62 WS362: + kWsSidesIni / WsSidesParse
#include "../src/spiritkey_sim.h"  // v3.62 SK362: kSkDurIni / kSkCoolIni (the [Gameplay] SpiritDuration / SpiritCooldown words)
#include "../src/look_sim.h"       // v3.65 RZ365A: LkComposeLine (the v3.65 grey lines: a reason, then the row's line)
#include "../src/weights_sim.h"    // v3.65 RZ365A: WTW_* (the grey reasons' order), WT_ARG_N
#include "../src/loglevel_sim.h"   // v3.68 C LD368: kLogLevelIni (the [Log] Level words Gameplay > Log Detail writes), LOG_ROW_N
#include "../src/preview_sim.h"    // v3.77 ON377: kPvModeName (the [ScreenEffects] Preview words the code writes: Off / Stock / Live; the row shows Stock as On)
#include "../src/hudset_sim.h"     // v3.90 HUD: kHudSetWord (the [HUD] ChargeRing and RegenEffect words)

static int g_fail, g_n;
#define CHECK(c, ...) do { ++g_n; if (!(c)) { ++g_fail; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

static int FmtLen(const char *s)  // as tools\gen_ol_words.py fmt_len: %d / %g at 4 characters, %% one
{
    int n = 0;
    for (; *s; ++s) {
        if (s[0] == '%' && (s[1] == 'd' || s[1] == 'g')) { n += 4; ++s; continue; }
        if (s[0] == '%' && s[1] == '%') { n += 1; ++s; continue; }
        ++n;
    }
    return n;
}
static int Max(char kind) { return kind == 'L' ? 18 : kind == 'V' ? 13 : kind == 'T' ? 28 : 52; }
// v3.59 TV359: one named value at 14 (Effects > Filter "Thermal Vision": tools\valbox_check.py fits it at every Menu Font);
// every other value keeps 13 (tools\gen_ol_words.py MAX_EXC, gen_layout.py MAX_VALUE_EXC)
static int MaxFor(char kind, const char *name, const char *s)
{
    if (kind == 'V' && (!strcmp(name, "OLW_EFFECTS_FILTER_V_THERMAL_VISION") || !strcmp(name, "OLW_EFFECTS_TOGGLE_VISION_V_THERMAL_VISION")) && !strcmp(s, "Thermal Vision")) return 14;  // v3.80 L0: the second 14-letter value (Toggle Vision)
    if (kind == 'V' && (!strcmp(name, "OLW_EFFECTS_FILTER_V_INFRARED_VISION") || !strcmp(name, "OLW_EFFECTS_TOGGLE_VISION_V_INFRARED_VISION")) && !strcmp(s, "Infrared Vision")) return 15;  // v3.81 L0
    if (kind == 'V' && !strcmp(name, "OLW_FINETUNE_TUNING_V_PASTE_TO_FAMILY") && !strcmp(s, "Paste to Family")) return 15;  // v3.82 FT
    if (kind == 'V' && !strcmp(name, "OLW_RANDO_RANDOM_SOUNDS_V_ENEMIES_AND_WORLD") && !strcmp(s, "Enemies and World")) return 17;  // v3.106.0 SFX
    if (kind == 'D' && !strcmp(name, "OLW_ENEMYSPAWNS_ALL_VICTIMS_D")) return 78;  // v3.81 L0: the user's wording (names the five story ghosts)
    return Max(kind);
}
static int ShowMax(const char *show) { return !strcmp(show, "Infrared Vision") ? 15 : !strcmp(show, "Thermal Vision") ? 14 : 13; }  // v3.81 L0: Infrared Vision 15  // v3.59 TV359

typedef struct { char kind; const char *s, *name; } Word;
#define OL_W(k, s, n) { k, s, n },
static const Word kWords[] = { OL_WORDS_LIST(OL_W) };
#undef OL_W

static void TestLimits(void)
{
    int i, perKind[256] = { 0 };
    const int n = (int)(sizeof kWords / sizeof kWords[0]);
    for (i = 0; i < n; ++i) {
        const Word *w = &kWords[i];
        const int len = FmtLen(w->s), sentence = w->kind == 'S';
        const char *p;
        ++perKind[(unsigned char)w->kind];
        CHECK(strchr("LVDTS", w->kind) != NULL, "%s: kind %c", w->name, w->kind);
        CHECK(len <= MaxFor(w->kind, w->name, w->s), "%s (%c): %d > %d: \"%s\"", w->name, w->kind, len, MaxFor(w->kind, w->name, w->s), w->s);  // v3.59 TV359
        if (!strcmp(w->name, "OLW_RESERVED")) continue;
        CHECK(w->s[0] != 0, "%s is empty", w->name);
        for (p = w->s; *p; ++p) CHECK((unsigned char)*p >= 0x20 && (unsigned char)*p < 0x7F, "%s: byte %02X", w->name, (unsigned char)*p);
        CHECK(sentence ? w->s[0] == ' ' && w->s[1] != ' ' : w->s[0] != ' ', "%s: leading blank", w->name);
        CHECK(w->s[strlen(w->s) - 1] != ' ', "%s: trailing blank", w->name);
        CHECK(strstr(w->s + (sentence ? 1 : 0), "  ") == NULL, "%s: two blanks", w->name);
        if ((w->kind == 'D' || w->kind == 'S') && strcmp(w->name, "OLW_GAMEPLAY_ABOUT_D") && strcmp(w->name, "OLW_HERREGEN_HENRY") /* v3.117.0 REGEN: as the rows of her table beside it say it */)  // v3.66 PK366: About's line 1 ends with
            CHECK(w->s[strlen(w->s) - 1] == '.', "%s: a description ends with a full stop", w->name);  // ':' (OLW_ABOUT_TESTERS follows)
        CHECK(strstr(w->s, "Option ") == NULL || !strcmp(w->name, "OLW_RESERVED"), "%s names \"Option N\" (PLAN section 3)", w->name);
        CHECK(strstr(w->s, "Next door") == NULL, "%s: \"Next door.\" is \"Next room.\" now", w->name);
    }
    printf("limits: %d texts (labels %d, values %d, descriptions %d, titles %d, sentences %d)\n", n, perKind['L'], perKind['V'],
           perKind['D'], perKind['T'], perKind['S']);
}

// the code's ini words for each map: the sim headers' tables, else a copy of the .inc's (named; keep them equal)
typedef struct { int map; const char *const *ini; int n; const char *where; } MapIni;
static const char *const kGpEcho[] = { "Off", "Shadow Copy", "Shadow Cast" };                     // gameplay.inc kGpName[GP_ECHO]
static const char *const kGpFollow[] = { "Off", "Monsters", "Victims", "Monsters + Victims" };    // gameplay.inc kGpName[GP_FOLLOW]
static const char *const kHbBars[] = { "Off", "Locked Target", "All Near" };                     // hudbars.inc kHbName[HB_K_BARS]
static const char *const kSubEdge[] = { "Shadow", "None", "Outline", "Outline+Shadow" };          // sh4windowmod.c kSubName[SUB_EDGE]
static const char *const kFxFilter[] = { "None", "CRT", "Vivid", "Sepia", "Old Film", "Night Vision", "Night Vision Mono",
                                         "Thermal", "Spirit Vision", "Vignette", "Red Remains", "Infrared Film",
                                         "Otherworld Rust", "Memo Sketch" };  // sh4windowmod.c kFxName[FX_FILTER] (fxorder_sim.h FX_FILTER_WORDS; v3.80 E2: + 4)
static const char *const kInvOnOff[] = { "Off", "On" };                                          // inventory.inc kInvName
static const char *const kZeroOne[] = { "0", "1" };                                              // [ExtraMenu] *, [Camera] Enable, cfg bytes
static const char *const kPcSteal[] = { "Off", "5", "10" };                                      // playercheats.inc kPcIni[PC_LS]
static const char *const kHeadMotion[] = { "Off", "Slight", "On" };                              // the game's Head Motion words
static const char *const kFpMove[] = { "Rotate", "Sideways" }, *const kFpCam[] = { "Normal", "Reverse" };
static const char *const kPcQc[] = { "Off", "1.5x", "2x", "3x" };                                 // playercheats.inc kPcIni[PC_QC]  // v3.57 OLP1
static const char *const kFxNoise[] = { "Low", "Normal", "High", "Very High" };                  // sh4windowmod.c kFxName[FX_NOISE]  // v3.58 MN358
static const char *const kWaRowIni[3] = { "WideArt", "Black", "FullWidth" };  // v3.70.1 P3: + FullWidth
// v3.71 DF371: kDofIni gone (its map went with the Depth of Field row)  // v3.63 WA363: the Wide Sides row writes kMwSidesIni[WIDEART / BLACK]
static const char *const kMvIni[] = { "Original", "Zoom", "FullWidth" };  // v3.69 P1: movie_sim.h MvIni (the older Pillarbox / Fill are read, never written)
static const char *const kMonFifth[] = { "Display 5" };  // v3.64 OL364: OA1-7 Fifth (MonLabel(4)'s old word; [Window] Monitor keeps the device name)
static const char *const kGpDropIni[] = { "Off", "Very Rare", "Rare", "Normal", "Abundant" };  // v3.80 L0: gameplay.inc kGpName[GP_DROP]; x0.5 / x1 / x2 on screen
static const char *const kFogStyleIni[] = { "Simple", "Complex" };  // v3.83 EN: [ScreenEffects] FogStyle (fxrows.inc kFxrStyleName), shown Off / On
static const char *const kRhWord[2] = { "Off", "Auto" };  // v3.117.0 REGEN
static const MapIni kMapIni[] = {
    { OLM_SETUP_LANTERN_SHADOWS, kZeroOne, 2, "fxrows.inc kFxr01Name (v3.112.0 LSH: Lantern Shadows Off / On)" },
    { OLM_FOG_COMPLEX_FOG, kFogStyleIni, 2, "fxrows.inc kFxrStyleName (v3.83 EN: Complex Fog Off / On; v3.84 PAGE: on the Fog page)" },
    { OLM_DROPS_DROP_RATE, kGpDropIni, 5, "gameplay.inc kGpName[GP_DROP] (Drop Rate: Off / x0.25 / x0.5 / x1 / x2)" },  // v3.80 L0
    { OLM_DISPLAY_MONITOR, kMonFifth, 1, "sh4windowmod.c MonLabel (the fifth monitor's old word)" },  // v3.64 OL364
    { OLM_POWERS_ECHO_DOUBLES, kGpEcho, 3, "gameplay.inc kGpName[GP_ECHO]" },
    { OLM_ENEMIES_DOOR_CHASE, kGpFollow, 4, "gameplay.inc kGpName[GP_FOLLOW]" },
    { OLM_HEALTHBARS_HEALTH_BARS, kHbBars, 3, "hudbars.inc kHbName" },  /* v3.83 HB: the row moved to Interface > Health Bars */
    { OLM_SUBTITLES_EDGE, kSubEdge, 4, "sh4windowmod.c kSubName[SUB_EDGE]" },
    { OLM_EFFECTS_FILTER, kFxFilter, 14, "sh4windowmod.c kFxName[FX_FILTER]" },  // v3.80 E2: 14
    { OLM_ENEMIES_REVEAL_METHOD, kFiModeName, FI_MODE_N, "fadein_sim.h kFiModeName" },  // v3.58 MN358: Reveal Method (was Fade In)
    { OLM_GRAIN_STRENGTH, kFxNoise, 4, "sh4windowmod.c kFxName[FX_NOISE]" },  // v3.58 MN358: Ultra on screen, Very High in the ini
    // v3.56 RI356: Room 302 Items shows its ini words (Off / Shuffle / Random): no map any more
    { OLM_INTERFACE_MENU_FONT, kFnRowStem, FN_ROW_N, "font_sim.h kFnRowStem" },
    { OLM_ITEMS_TOOLBELT, kInvOnOff, 2, "inventory.inc kInvName" },
    { OLM_COMBAT_LIFE_STEAL, kPcSteal, 3, "playercheats.inc kPcIni" },
    { OLM_PAUSE_STORAGE_CHEST, kZeroOne, 2, "[ExtraMenu] Chest" }, { OLM_PAUSE_SAVE_GAME, kZeroOne, 2, "[ExtraMenu] Save" },
    { OLM_PAUSE_LOAD_GAME, kZeroOne, 2, "[ExtraMenu] Load" }, { OLM_PAUSE_QUICK_SAVE, kZeroOne, 2, "[ExtraMenu] QuickSave" },
    { OLM_PAUSE_QUICK_LOAD, kZeroOne, 2, "[ExtraMenu] QuickLoad" }, { OLM_PAUSE_EILEEN, kZeroOne, 2, "[ExtraMenu] Eileen" },  // v3.56 MN356
    { OLM_CAMERA_CAMERA_MODE, kZeroOne, 2, "[Camera] Enable" }, { OLM_CONTROLS_DEFAULT_SPEED, kZeroOne, 2, "cfg+0x18" },  // v3.64 OL364
    { OLM_ENEMYSPAWNS_GHOSTS_APPEAR, kZeroOne, 2, "[Randomizer] StoryGhosts (rando_sim.h kRzGhostsIni)" },  // v3.70 P4
    { OLM_SUBTITLES_SUBTITLES, kZeroOne, 2, "cfg+0x12" }, { OLM_GRAIN_FILM_GRAIN, kZeroOne, 2, "cfg+0x14" },
    { OLM_SHADOWS_SHADOWS, kZeroOne, 2, "cfg+0x19" },
    { OLM_INTERFACE_HEALTH_GAUGE, kInvOnOff, 2, "cfg+0x09 (the game's Off / On)" },
    { OLM_INTERFACE_ITEM_ICONS, kInvOnOff, 2, "cfg+0x0A (the game's Off / On)" },
    { OLM_ROOM302_HEAD_BOB, kHeadMotion, 3, "cfg+0x08 (the game's Off / Slight / On)" },
    { OLM_ROOM302_TURN_OR_STRAFE, kFpMove, 2, "cfg+0x17 (the game's Rotate / Sideways)" },  // v3.57 OLP1: Turn or Strafe (was Left / Right)
    { OLM_COMBAT_QUICK_CHARGE, kPcQc, 4, "playercheats.inc kPcIni[PC_QC]" },  // v3.57 OLP1: x1.5 / x2 / x3 on screen, 1.5x / 2x / 3x in the ini
    { OLM_ROOM302_INVERT_LOOK, kFpCam, 2, "cfg+0x16 (the game's Normal / Reverse)" },
    { OLM_WIDESCREEN_MOVIES, kMvIni, 3, "movie_sim.h MvIni ([Window] Movies: Original / Zoom / FullWidth)" },  // v3.69 P1 (Display > Wide Screen > Movies)
    { OLM_WIDESCREEN_CUTSCENES, kWsCutIni, WS_CUT_N, "ws_sim.h kWsCutIni ([Window] CutsceneView)" },  // v3.61 WS361  // v3.70.1 P3: Cutscenes
    { OLM_EFFECTS_TOGGLE_VISION, kSkSetIni, SKV_N, "spiritkey_sim.h kSkSetIni ([Gameplay] SpiritKey: Off / Night Vision / Night Vision Mono / Thermal / Spirit Vision)" },  // v3.80 E1
    { OLM_SETUP_VISION_DURATION, kSkDurIni, 5, "spiritkey_sim.h kSkDurIni ([Gameplay] SpiritDuration)" },  // v3.62 SK362  // v3.64 OL364
    { OLM_SETUP_VISION_COOLDOWN, kSkCoolIni, 5, "spiritkey_sim.h kSkCoolIni ([Gameplay] SpiritCooldown)" },  // v3.62 SK362  // v3.64 OL364
    // v3.71 DF371: OLM_DOF_DEPTH_OF_FIELD gone (In Play / In Cutscenes: the screen words are the ini words)
    { OLM_WIDESCREEN_MENUS, kWaRowIni, 3, "menuwide_sim.h kMwSidesIni ([Window] MenuSides: the row's WideArt / Black / FullWidth)" },  // v3.70.1 P3: Menus, + FullWidth  // v3.63 WA363  // v3.64 OL364
    { OLM_GAMEPLAY_LOG_DETAIL, kLogLevelIni, LOG_ROW_N, "loglevel_sim.h kLogLevelIni ([Log] Level 1 .. 4: Gameplay > Log Detail)" },  // v3.68 C LD368
    { OLM_SETUP_PREVIEW, kPvModeName, PVM_N, "preview_sim.h kPvModeName ([ScreenEffects] Preview: Off / Stock / Live; Stock shows as On)" },  // v3.77 ON377
    { OLM_HUD_CHARGE_RING, kHudSetWord[HUDR_CHARGE], 3, "hudset_sim.h kHudSetWord ([HUD] ChargeRing: Always shows as On)" },  // v3.90 HUD
    { OLM_PEILEEN_EILEEN_S_REGEN, kRhWord, 2, "[Gameplay] EileenRegen: Auto (the normal word) shows as On; a step writes Off / On" },  // v3.117.0 REGEN
    { OLM_HUD_REGEN_EFFECT, kHudSetWord[HUDR_REGEN], 3, "hudset_sim.h kHudSetWord ([HUD] RegenEffect: On shows as Healing, Always as On)" },
};

static void TestMaps(void)
{
    int i, j, m, covered[OLM_N] = { 0 };
    for (i = 0; i < OL_MAP_N; ++i) {
        const OlMapEntry *e = &kOlMap[i];
        CHECK(e->map >= 0 && e->map < OLM_N, "entry %d: map %d", i, e->map);
        CHECK(!strcmp(OlShow(e->map, e->ini), e->show), "map %d: %s shows %s, not %s", e->map, e->ini, OlShow(e->map, e->ini), e->show);
        CHECK(!strcmp(OlIni(e->map, e->show), e->ini), "map %d: %s stands for %s, not %s", e->map, e->show, OlIni(e->map, e->show), e->ini);
        CHECK(!strcmp(OlIni(e->map, OlShow(e->map, e->ini)), e->ini), "map %d: %s does not round-trip", e->map, e->ini);
        CHECK((int)strlen(e->show) <= ShowMax(e->show), "map %d: the screen word %s is over 13", e->map, e->show);  // v3.59 TV359
        CHECK(strcmp(e->show, e->ini) != 0, "map %d: %s maps to itself", e->map, e->ini);
        for (j = 0; j < OL_MAP_N; ++j) {
            if (j == i || kOlMap[j].map != e->map) continue;
            CHECK(!OlSame(kOlMap[j].show, e->show), "map %d: two values show %s", e->map, e->show);
            CHECK(!OlSame(kOlMap[j].ini, e->ini), "map %d: %s twice", e->map, e->ini);
        }
    }
    for (m = 0; m < (int)(sizeof kMapIni / sizeof kMapIni[0]); ++m) {
        const MapIni *mi = &kMapIni[m];
        covered[mi->map] = 1;
        for (i = 0; i < OL_MAP_N; ++i) {  // every mapped ini word is one the code writes
            int found = 0;
            if (kOlMap[i].map != mi->map) continue;
            for (j = 0; j < mi->n; ++j) found |= !strcmp(mi->ini[j], kOlMap[i].ini);
            CHECK(found, "map %d: %s is not one of %s's words", mi->map, kOlMap[i].ini, mi->where);
        }
        for (j = 0; j < mi->n; ++j) {  // every word the code writes shows as one word, and its shown word leads back to it
            const char *show = OlShow(mi->map, mi->ini[j]);
            int k;
            CHECK(!strcmp(OlIni(mi->map, show), mi->ini[j]), "%s: %s -> %s -> %s", mi->where, mi->ini[j], show, OlIni(mi->map, show));
            CHECK((int)strlen(show) <= ShowMax(show), "%s: %s shows %s (over 13)", mi->where, mi->ini[j], show);  // v3.59 TV359
            for (k = 0; k < mi->n; ++k)
                if (k != j) CHECK(strcmp(show, OlShow(mi->map, mi->ini[k])) != 0, "%s: %s and %s show alike", mi->where, mi->ini[j], mi->ini[k]);
        }
    }
    covered[OLM_DROPS_RARITY] = 1; covered[OLM_ITEMSPAWNS_RARITY] = 1;  // v3.80 L0: unit G2 (the Rarity words) adds its ini table (E1's Toggle Vision table is above)
    for (i = 0; i < SKV_N; ++i) {  // v3.80 E1: the screen words of spiritkey_sim.h are the layout's words
        static const char *const kLay[SKV_N] = { OLW_EFFECTS_TOGGLE_VISION_V_OFF, OLW_EFFECTS_TOGGLE_VISION_V_NIGHT_VISION,
                                                 OLW_EFFECTS_TOGGLE_VISION_V_NIGHT_MONO, OLW_EFFECTS_TOGGLE_VISION_V_THERMAL_VISION,
                                                 OLW_EFFECTS_TOGGLE_VISION_V_SPIRIT_VISION, OLW_EFFECTS_TOGGLE_VISION_V_INFRARED_VISION };  // v3.81 E1
        CHECK(!strcmp(kSkShow[i], kLay[i]), "Toggle Vision value %d: kSkShow %s, layout %s", i, kSkShow[i], kLay[i]);
        CHECK(!strcmp(OlShow(OLM_EFFECTS_TOGGLE_VISION, kSkSetIni[i]), kLay[i]), "Toggle Vision: ini %s shows %s", kSkSetIni[i],
              OlShow(OLM_EFFECTS_TOGGLE_VISION, kSkSetIni[i]));
    }
    for (m = 0; m < OLM_N; ++m) CHECK(covered[m], "map %d has no ini table in this test", m);
    CHECK(!strcmp(OlShow(OLM_POWERS_ECHO_DOUBLES, "Off"), "Off"), "a word outside the map shows as written");
    CHECK(!strcmp(OlShow(OLM_EFFECTS_FILTER, "night vision mono"), "Night Mono"), "the ini reads case-blind");
    CHECK(!strcmp(OlShow(OLM_HUD_REGEN_EFFECT, "On"), "Healing") && !strcmp(OlShow(OLM_HUD_REGEN_EFFECT, "Always"), "On") && !strcmp(OlIni(OLM_HUD_REGEN_EFFECT, "On"), "Always") &&
          !strcmp(OlIni(OLM_HUD_REGEN_EFFECT, "Healing"), "On") && !strcmp(OlShow(OLM_HUD_CHARGE_RING, "Always"), "On"), "v3.90 HUD: On is the ini's Always, Healing its On");
    CHECK(!strcmp(OlShow(-1, "Monsters + Victims"), "Monsters + Victims"), "map -1: no map");
    CHECK(OlShow(OLM_ENEMIES_DOOR_CHASE, NULL) == NULL, "NULL stays NULL");
    printf("maps: %d maps, %d entries\n", OLM_N, OL_MAP_N);
}

// v3.57 OLP1: the renamed rows keep their ini words. Quick Charge shows x1.5 / x2 / x3 and the ini keeps 1.5x / 2x / 3x
// (playercheats.inc writes kPcIni, read here from the source itself); Turn or Strafe keeps the game's Rotate / Sideways;
// Reroll's values (By Room / By World) are its ini words (rando_sim.h kRzRerollName)
static void TestIniWords(void)
{
    static const char *const kShow[4] = { OLW_COMBAT_QUICK_CHARGE_V_OFF, OLW_COMBAT_QUICK_CHARGE_V_X1_5, OLW_COMBAT_QUICK_CHARGE_V_X2,
                                          OLW_COMBAT_QUICK_CHARGE_V_X3 };
    static const char *const kWant[4] = { "Off", "x1.5", "x2", "x3" };
    char line[4096];
    int i, found = 0;
    FILE *f = fopen("../src/playercheats.inc", "r");
    for (i = 0; i < 4; ++i) {
        CHECK(!strcmp(kShow[i], kWant[i]), "Quick Charge value %d shows %s, not %s", i, kShow[i], kWant[i]);
        CHECK(!strcmp(OlShow(OLM_COMBAT_QUICK_CHARGE, kPcQc[i]), kShow[i]), "Quick Charge: ini %s shows %s", kPcQc[i],
              OlShow(OLM_COMBAT_QUICK_CHARGE, kPcQc[i]));
        CHECK(!strcmp(OlIni(OLM_COMBAT_QUICK_CHARGE, kShow[i]), kPcQc[i]), "Quick Charge: %s writes %s", kShow[i],
              OlIni(OLM_COMBAT_QUICK_CHARGE, kShow[i]));
    }
    CHECK(!strcmp(OlIni(OLM_COMBAT_QUICK_CHARGE, "x1.5"), "1.5x") && !strcmp(OlIni(OLM_COMBAT_QUICK_CHARGE, "x2"), "2x") &&
          !strcmp(OlIni(OLM_COMBAT_QUICK_CHARGE, "x3"), "3x"), "Quick Charge's ini words stay 1.5x / 2x / 3x");
    CHECK(!strcmp(OlShow(OLM_COMBAT_QUICK_CHARGE, "1.5X"), "x1.5"), "Quick Charge: the ini reads case-blind");
    CHECK(f != NULL, "../src/playercheats.inc not found (run from test\\)");
    if (f) {
        while (fgets(line, sizeof line, f))
            if (strstr(line, "{ \"Off\", \"1.5x\", \"2x\", \"3x\" },")) ++found;
        fclose(f);
    }
    CHECK(found == 1, "playercheats.inc kPcIni[PC_QC] is { \"Off\", \"1.5x\", \"2x\", \"3x\" } (%d line(s))", found);
    CHECK(!strcmp(OlShow(OLM_ROOM302_TURN_OR_STRAFE, "Rotate"), OLW_ROOM302_TURN_OR_STRAFE_V_TURN) &&
          !strcmp(OlShow(OLM_ROOM302_TURN_OR_STRAFE, "Sideways"), OLW_ROOM302_TURN_OR_STRAFE_V_STRAFE) &&
          !strcmp(OlIni(OLM_ROOM302_TURN_OR_STRAFE, "Turn"), "Rotate") && !strcmp(OlIni(OLM_ROOM302_TURN_OR_STRAFE, "Strafe"), "Sideways"),
          "Turn or Strafe: Turn / Strafe stand for the game's Rotate / Sideways");
    CHECK(!strcmp(kRzRerollName[RZR_ROOM], OLW_RANDO_REROLL_V_BY_ROOM) && !strcmp(kRzRerollName[RZR_WORLD], OLW_RANDO_REROLL_V_BY_WORLD),
          "Reroll: the screen words are the ini words By Room / By World");
    CHECK(!strcmp(OLW_ROOM302_TURN_OR_STRAFE_L, "Turn or Strafe") && !strcmp(OLW_RANDO_REROLL_L, "Reroll"), "the two renamed labels");
    {   // v3.58 MN358: Reveal Method (was Fade In): Fade In on screen = Fade in the ini, Portal = Fade + Portal; Film Grain >
        // Strength: Ultra on screen = Very High in the ini (the code writes kFiModeName / kFxName; both words read)
        CHECK(!strcmp(OLW_ENEMIES_REVEAL_METHOD_L, "Reveal Method") && !strcmp(OLW_ENEMIES_REVEAL_METHOD_V_FADE_IN, "Fade In") &&
              !strcmp(OLW_ENEMIES_REVEAL_METHOD_V_PORTAL, "Portal") && !strcmp(OLW_GRAIN_STRENGTH_V_ULTRA, "Ultra"),
              "v3.58: Reveal Method / Fade In / Portal / Ultra on screen");
        CHECK(!strcmp(OlShow(OLM_ENEMIES_REVEAL_METHOD, "Fade"), "Fade In") && !strcmp(OlIni(OLM_ENEMIES_REVEAL_METHOD, "Fade In"), "Fade") &&
              !strcmp(OlShow(OLM_ENEMIES_REVEAL_METHOD, "Fade + Portal"), "Portal") &&
              !strcmp(OlIni(OLM_ENEMIES_REVEAL_METHOD, "Portal"), "Fade + Portal") &&
              !strcmp(OlShow(OLM_ENEMIES_REVEAL_METHOD, "Off"), "Off"), "Reveal Method: Fade / Fade + Portal stay the ini words");
        CHECK(!strcmp(kFiModeName[FI_MODE_FADE], "Fade") && !strcmp(kFiModeName[FI_MODE_PORTAL], "Fade + Portal"),
              "fadein_sim.h writes Fade / Fade + Portal");
        CHECK(FiModeParse("Fade", NULL) == FI_MODE_FADE && FiModeParse("Fade In", NULL) == FI_MODE_FADE &&
              FiModeParse("fadein", NULL) == FI_MODE_FADE && FiModeParse("Fade + Portal", NULL) == FI_MODE_PORTAL &&
              FiModeParse("Portal", NULL) == FI_MODE_PORTAL && FiModeParse("Off", NULL) == FI_MODE_OFF,
              "[Gameplay] FadeIn reads Fade, Fade In, Fade + Portal, Portal, Off");
        CHECK(!strcmp(OlShow(OLM_GRAIN_STRENGTH, "Very High"), "Ultra") && !strcmp(OlIni(OLM_GRAIN_STRENGTH, "Ultra"), "Very High") &&
              !strcmp(OlIni(OLM_GRAIN_STRENGTH, "ultra"), "Very High") && !strcmp(OlShow(OLM_GRAIN_STRENGTH, "High"), "High"),
              "Film Grain > Strength: Very High stays the ini word (Ultra reads as it)");
    }
    {   // v3.70.1 P3: Display > Wide Screen > Cutscenes (was Cut-scene View): Original / Zoom / Full Width, the screen words =
        // the ini words but Full Width (FullWidth); v3.61's Vanilla / Wide and v3.62's No Bars / Black Bars still read (Zoom /
        // Full Width) and are rewritten once at the start (ws_sim.h WsCutIniWord)
        int known = 0;
        CHECK(!strcmp(OLW_WIDESCREEN_CUTSCENES_L, "Cutscenes") && !strcmp(OLW_WIDESCREEN_CUTSCENES_V_ORIGINAL, "Original") &&
              !strcmp(OLW_WIDESCREEN_CUTSCENES_V_ZOOM, "Zoom") && !strcmp(OLW_WIDESCREEN_CUTSCENES_V_FULL_WIDTH, "Full Width"),
              "v3.70.1: Cutscenes shows Original / Zoom / Full Width");
        CHECK(!strcmp(OlShow(OLM_WIDESCREEN_CUTSCENES, kWsCutIni[WS_CUT_ORIGINAL]), OLW_WIDESCREEN_CUTSCENES_V_ORIGINAL) &&
              !strcmp(OlShow(OLM_WIDESCREEN_CUTSCENES, kWsCutIni[WS_CUT_ZOOM]), OLW_WIDESCREEN_CUTSCENES_V_ZOOM) &&
              !strcmp(OlShow(OLM_WIDESCREEN_CUTSCENES, kWsCutIni[WS_CUT_FILL]), OLW_WIDESCREEN_CUTSCENES_V_FULL_WIDTH) &&
              !strcmp(OlIni(OLM_WIDESCREEN_CUTSCENES, OLW_WIDESCREEN_CUTSCENES_V_FULL_WIDTH), "FullWidth"),
              "Cutscenes: Original / Zoom / FullWidth are the ini words of the three values");
        CHECK(WsCutParse(OLW_WIDESCREEN_CUTSCENES_V_ORIGINAL, &known) == WS_CUT_ORIGINAL && known &&
              WsCutParse(OLW_WIDESCREEN_CUTSCENES_V_ZOOM, &known) == WS_CUT_ZOOM && known &&
              WsCutParse(OLW_WIDESCREEN_CUTSCENES_V_FULL_WIDTH, &known) == WS_CUT_FILL && known &&
              WsCutParse("No Bars", &known) == WS_CUT_ZOOM && known && WsCutParse("Black Bars", &known) == WS_CUT_FILL && known &&
              WsCutParse("Vanilla Frame", &known) == WS_CUT_ZOOM && known && WsCutParse("Wide + Bars", &known) == WS_CUT_FILL && known,
              "Cutscenes: the screen words read, and the old ones (No Bars = Zoom, Black Bars = Full Width)");
        CHECK(!strcmp(OLW_WIDESCREEN_CUTSCENES_VD_ZOOM, OLW_WIDESCREEN_MOVIES_VD_ZOOM) &&
              !strcmp(OLW_WIDESCREEN_CUTSCENES_VD_ORIGINAL, OLW_WIDESCREEN_MOVIES_VD_ORIGINAL) &&
              !strcmp(OLW_WIDESCREEN_CUTSCENES_VD_FULL_WIDTH, OLW_WIDESCREEN_MOVIES_VD_FULL_WIDTH) &&
              !strcmp(OLW_WIDESCREEN_MENUS_VD_FULL_WIDTH, OLW_WIDESCREEN_MOVIES_VD_FULL_WIDTH),
              "v3.70.1: one meaning, one line: Cutscenes' and Movies' lines are the same, Menus' Full Width too");
        CHECK(!strcmp(OLW_WIDESCREEN_GREY_43, "Only for wide screens.") && strlen(OLW_WIDESCREEN_GREY_43) <= 52,
              "v3.70.1: the 4:3 grey reason of the three rows");
    }
    {   // v3.62 WS362: Display > Cut-scene Sides: the screen words are the ini words (Ambient / Black; ws_sim.h writes them)
        int known = 0;
        // v3.62 MERGE: the row is Wide Sides (it writes CutsceneSides and MenuSides: both keys take the same two words)
        // v3.63 WA363: the row is MenuSides only: Wide Art (ini WideArt) / Black; CutsceneSides keeps Black / hidden Ambient
        CHECK(!strcmp(OLW_WIDESCREEN_MENUS_V_WIDE_ART, "Wide Art") && !strcmp(kMwSidesIni[MW_SIDES_WIDEART], "WideArt") &&  // v3.64 OL364
              !strcmp(OLW_WIDESCREEN_MENUS_V_BLACK, kMwSidesIni[MW_SIDES_BLACK]), "Wide Sides: Wide Art / Black on screen, WideArt / Black in the ini");  // v3.64 OL364
        CHECK(WsSidesParse(OLW_WIDESCREEN_MENUS_V_BLACK, &known) == WS_SIDES_BLACK && known &&  // v3.64 OL364
              WsSidesParse("Ambient", &known) == WS_SIDES_AMBIENT && known,
              "Wide Sides: CutsceneSides still reads Black / Ambient");
        CHECK(!strcmp(kMwSidesIni[MW_SIDES_AMBIENT], kWsSidesIni[WS_SIDES_AMBIENT]) &&
              !strcmp(kMwSidesIni[MW_SIDES_BLACK], kWsSidesIni[WS_SIDES_BLACK]) &&
              MwSidesParse(OLW_WIDESCREEN_MENUS_V_WIDE_ART, &known) == MW_SIDES_WIDEART && known &&  // v3.64 OL364
              MwSidesParse(kMwSidesIni[MW_SIDES_WIDEART], &known) == MW_SIDES_WIDEART && known &&
              MwSidesParse(OLW_WIDESCREEN_MENUS_V_BLACK, &known) == MW_SIDES_BLACK && known,  // v3.64 OL364
              "Wide Sides: MenuSides reads the screen and the ini words (menuwide_sim.h)");
        CHECK(strlen(OLW_WIDESCREEN_MENUS_VD_WIDE_ART) <= 52 && strlen(OLW_WIDESCREEN_MENUS_VD_BLACK) <= 52 &&  // v3.64 OL364
              strlen(OLW_WIDESCREEN_MENUS_D) <= 52, "Wide Sides: the lines fit 52 (v3.63 WA363)");  // v3.64 OL364
        CHECK(strlen(OLW_DISPLAY_MENU_SIDES_GREY) <= 52, "Wide Sides: the grey line fits 52");  // v3.64 OL364
    }
    {   // v3.59 TV359: Effects > Filter shows Thermal Vision; the ini word stays Thermal (sh4windowmod.c kFxName writes it)
        CHECK(!strcmp(OLW_EFFECTS_FILTER_V_THERMAL_VISION, "Thermal Vision"), "v3.59: Thermal Vision on screen");
        CHECK(!strcmp(OlShow(OLM_EFFECTS_FILTER, "Thermal"), "Thermal Vision") && !strcmp(OlIni(OLM_EFFECTS_FILTER, "Thermal Vision"), "Thermal") &&
              !strcmp(OlShow(OLM_EFFECTS_FILTER, "thermal"), "Thermal Vision") && !strcmp(OlIni(OLM_EFFECTS_FILTER, "thermal vision"), "Thermal"),
              "Filter: Thermal stays the ini word (Thermal Vision reads as it)");
        CHECK(!strcmp(kFxFilter[7], "Thermal"), "the code's Filter word 7 is Thermal");
        CHECK(strstr(OLW_EFFECTS_FILTER_STRENGTH_VD_ULTRA, "Thermal") == NULL, "Filter Strength > Ultra names no filter by its old name");
    }
    {   // v3.64 OL364: OA1's renames keep every ini word; issue 2 of the v3.63.3 QA (Curse Meter says Eileen)
        int known = 0;  // v3.70.1 P3
        CHECK(!strcmp(OLW_DISPLAY_MONITOR_V_FIFTH, "Fifth") && !strcmp(OlIni(OLM_DISPLAY_MONITOR, "Fifth"), "Display 5"),
              "Monitor: Fifth on screen (was Display 5)");
        CHECK(!strcmp(OLW_WIDESCREEN_MENUS_L, "Menus") && !strcmp(OlIni(OLM_WIDESCREEN_MENUS, "Wide Art"), "WideArt") &&  // v3.70.1 P3: Menus (was Menu Sides)
              !strcmp(OlIni(OLM_WIDESCREEN_MENUS, "Black"), "Black") && !strcmp(OlIni(OLM_WIDESCREEN_MENUS, "Full Width"), "FullWidth") &&
              MwSidesParse(OlIni(OLM_WIDESCREEN_MENUS, "Full Width"), &known) == MW_SIDES_FULLWIDTH && known,
              "Menus (was Menu Sides): WideArt / Black stay the ini words, FullWidth is Full Width's");
        CHECK(!strcmp(OLW_CAMERA_CAMERA_MODE_L, "Camera Mode") && !strcmp(OlIni(OLM_CAMERA_CAMERA_MODE, OLW_CAMERA_CAMERA_MODE_V_GAME), "0") &&
              !strcmp(OlIni(OLM_CAMERA_CAMERA_MODE, OLW_CAMERA_CAMERA_MODE_V_SHOULDER), "1"), "Camera Mode: [Camera] Enable stays 1 / 0");
        CHECK(!strcmp(OLW_HENRYBODY_SHOW_BODY_L, "Show Body") && !strcmp(OLW_CONTROLS_WORLD_FOV_L, "World FOV") &&
              !strcmp(OLW_CONTROLS_ROOM_302_FOV_L, "Room 302 FOV") && !strcmp(OLW_SETUP_VISION_DURATION_L, "Vision Duration") &&
              !strcmp(OLW_SETUP_VISION_COOLDOWN_L, "Vision Cooldown") && !strcmp(OLW_COMBAT_MEDALLION_L, "Medallion"), "OA1's names (v3.80 L0: Duration / Cooldown under Effects > Setup, Medallion in Combat)");
        CHECK(!strcmp(OlIni(OLM_SETUP_VISION_DURATION, OLW_SETUP_VISION_DURATION_V_30_S), "30") &&
              !strcmp(OlIni(OLM_SETUP_VISION_COOLDOWN, OLW_SETUP_VISION_COOLDOWN_V_5_S), "5"), "Duration / Cooldown keep the seconds as ini words");
        CHECK(!strcmp(OLW_HUD_CURSE_METER_VD_WITH_CURSE, "With Curse: only while Eileen is cursed.") && !strstr(OLW_HUD_CURSE_METER_VD_ALWAYS, " her ") &&
              !strcmp(OLW_HUD_CURSE_METER_D, "A ring for Eileen's curse."), "Curse Meter says Eileen, not her (v3.63.3 QA issue 2)");  // v3.86 U6: on the HUD page
        CHECK(!strcmp(OLW_T_SETUP, "Environment") && !strcmp(OLW_T_ITEM_DROPS, "Item Drops") && !strcmp(OLW_T_WORLD_ITEMS, "World Items") && !strcmp(OLW_BACK_POWERS, "Back to Powers."), "v3.80 L0: the Setup and Item Rarity titles");
    }
    printf("ini words: Quick Charge, Turn or Strafe, Reroll, Reveal Method, Strength, Thermal Vision checked\n");  // v3.59 TV359
}

static void TestComposed(void)
{
    // the combo rows: the longest value line + the Enter sentence (two lines at most: descfit wraps 416 px a line)
    const char *const kSnd[] = { OLW_SOUND_SOUND_MODE_VD_MONO, OLW_SOUND_SOUND_MODE_VD_STEREO, OLW_SOUND_SOUND_MODE_VD_HEADPHONES,
                                 OLW_SOUND_SOUND_MODE_VD_SURROUND, OLW_SND_PAN_STOCK, OLW_SND_PAN_NA };
    const char *const kFilter[] = { OLW_EFFECTS_FILTER_D, OLW_EFFECTS_FILTER_VD_NONE, OLW_EFFECTS_FILTER_VD_CRT,
                                    OLW_EFFECTS_FILTER_VD_VIVID, OLW_EFFECTS_FILTER_VD_SEPIA, OLW_EFFECTS_FILTER_VD_OLD_FILM,
                                    OLW_EFFECTS_FILTER_VD_NIGHT_VISION, OLW_EFFECTS_FILTER_VD_NIGHT_MONO, OLW_EFFECTS_FILTER_VD_THERMAL_VISION,  /* v3.59 TV359 */
                                    OLW_EFFECTS_FILTER_VD_SPIRIT_VISION, OLW_EFFECTS_FILTER_VD_VIGNETTE };
    const char *const kRend[] = { OLW_DISPLAY_RENDERER_VD_DIRECT3D_11, OLW_REND_16BIT, OLW_DISPLAY_RENDERER_VD_DIRECT3D_12,
                                  OLW_DISPLAY_RENDERER_VD_STOCK, OLW_REND_OTHER, OLW_REND_TEST, OLW_DISPLAY_RENDERER_VD_CUSTOM,
                                  OLW_DISPLAY_RENDERER_VD_UNAVAILABLE };
    const char *const kRegen[] = { OLW_PLAYER_REGENERATION_VD_X1, OLW_PLAYER_REGENERATION_VD_X1_25, OLW_PLAYER_REGENERATION_VD_X2 };
    char t[256];
    int i;
    for (i = 0; i < (int)(sizeof kSnd / sizeof kSnd[0]); ++i) {
        sprintf(t, "%s%s", kSnd[i], OLW_SND_ENTER);
        CHECK((int)strlen(t) <= 2 * 52 && FmtLen(kSnd[i]) <= 52, "Sound Mode + Enter: \"%s\"", t);
    }
    for (i = 0; i < (int)(sizeof kFilter / sizeof kFilter[0]); ++i) {
        sprintf(t, "%s", kFilter[i]);
        sprintf(t + strlen(t), OLW_FILTER_F7, 7);  // the default PreviewKey F7  // v3.57 OLP1: two lines at most (was: the row line one)
        CHECK(strlen(t) <= 2 * 52, "Filter + F7: \"%s\" (%u; two lines at most)", t, (unsigned)strlen(t));
        sprintf(t, "%s", kFilter[i]);
        sprintf(t + strlen(t), OLW_FILTER_F7, 12);  // F10 - F12: one character more
        CHECK(strlen(t) <= 2 * 52 && strlen(t) + 4 <= 128 && (i || strlen(t) + 4 <= 80), "Filter + F12: \"%s\" (%u; g_txtFxD 80 / g_txtOlFilter 128)",
              t, (unsigned)strlen(t));  // v3.57 OLP1: g_txtFxD 64 -> 80
    }
    for (i = 0; i < (int)(sizeof kRend / sizeof kRend[0]); ++i) {  // + the longest backend text (perfhud_sim.h PerfBackendName)
        sprintf(t, "%s %s.", kRend[i], "Direct3D: GOG -> dgVoodoo2, a_manifest_variant_named_long");
        CHECK(strlen(t) < 160 && strlen(t) <= 3 * 52, "Renderer + backend: \"%s\" (%u)", t, (unsigned)strlen(t));
    }
    // v3.57 OLP1: only x1's line names the delay ("after 30 seconds"; x1.25 / x2 say "faster than x1"); with RegenDelay 120 it
    // still fits one line
    CHECK(strstr(kRegen[0], "after 30 seconds") != NULL, "%s: regen.inc replaces \"after 30 seconds\" by the delay", kRegen[0]);
    for (i = 1; i < 3; ++i) CHECK(strstr(kRegen[i], "after 30") == NULL, "%s: no delay in this line (regen.inc leaves it)", kRegen[i]);
    CHECK(strlen(kRegen[0]) + 1 <= 52, "x1's line with a 3-digit RegenDelay: %u", (unsigned)strlen(kRegen[0]) + 1);
    CHECK(strlen(OLW_CAMERA_CAMERA_MODE_VD_SHOULDER OLW_CAM_SETTINGS) < 96 && strlen(OLW_CAMERA_CAMERA_MODE_VD_GAME OLW_CAM_SETTINGS) < 96,  // v3.64 OL364
          "the Camera row's lines fit g_txtOl's 96 bytes");
    CHECK(strlen(OLW_DISPLAY_DISPLAY_MODE_D) + 4 <= 64, "Display Mode's line fits g_txtDispDesc[64]");
    CHECK(strlen(OLW_EFFECTS_FILTER_D) + strlen(OLW_FILTER_F7) + 1 + 4 <= 80, "Filter's row line + the F-key sentence fit g_txtFxD's 80 bytes");  // v3.57 OLP1: was 26 / 64
    CHECK(strlen(OLW_REGEN_PE_LEGACY) - 2 + 3 <= 52 && strlen(OLW_REGEN_PE_LEGACY) - 2 + 3 + 4 <= 56, "Playable Eileen's Regeneration line with "
          "RegenDelay 120 fits one line and gameplay.inc's d[56]");  // v3.57 OLP1
    CHECK(strlen(OLW_TELEPORT_ON_CD) + 8 < 64, "Ghost Teleport's On line with a cooldown fits teleport.inc's d[64]");  // v3.57 OLP1
    printf("composed lines checked\n");
}

// v3.65 RZ365A (DESIGN 8): the grey reasons are DESIGN 8's words in weights_sim.h's WTW_* order (wtrows.inc kWtWhyWords, ids
// MSG_V65 + 16 + why - 1); every reason composed with every weight row's line and every v3.65 DEPS row's line keeps the reason
// whole, one line of 52 at most (look.inc LkGrey65 also checks the drawn width); the weight rows' lines and labels fit
// wtrows.inc's buffers; the seed line with a ten-digit seed fits one line
static void TestV365(void)
{
    static const char *const kWhy[WTW_N] = { "", OLW_WTW_ITEMS_OFF, OLW_WTW_ENEMIES_OFF, OLW_WTW_SUPPLY_OFF, OLW_WTW_OWNED,
        OLW_WTW_NEVER_LOOSE, OLW_WTW_NEVER_DROPS, OLW_WTW_NEED_PISTOL, OLW_WTW_NEED_REVOLVER, OLW_WTW_CRASH_GUARD, OLW_WTW_ONE_ON,
        OLW_WTW_ONE_WEAPON, OLW_WTW_NO_ROOM, OLW_WTW_WORLD, OLW_WTW_NOT_LOADED, OLW_WTW_NO_TEXT, OLW_WTW_PIPE,
        OLW_WTW_EILEEN };  // v3.67 WP367: + 30, 31  // v3.105.0 EILEEN WPN: + 254
    static const char *const kDesign8[13] = { "", "Needs Items on.", "Needs Enemies on.", "Needs Drop Rate on.", "Already yours.",
        "Its model is in too few rooms.", "No pickup script for it.", "Drops once you own the pistol.", "Drops once you own the revolver.",  // v3.65 FIX3 F8 / N4  // v3.67 WP367: 5, 6 say why  // v3.68 A368: 5 in the Options Layout session's words
        "Needs the Gum Head crash fix.", "At least one must stay above 0 %.", "Out in One Weapon games.", "Not placed anywhere yet." };
    // v3.80 L0: the weight rows are gone (OL_PLAN_WROWS removed); the reasons are still composed with the Chances Share lines
    typedef struct { const char *page, *name, *line; } WRow;
    static const WRow kW[] = { { "chances", "Chance", OLW_ITEMSPAWNS_CHANCE_D }, { "chances", "Chance", OLW_ENEMYSPAWNS_CHANCE_D },  // v3.106.0 CHP: (were Share, All Weapons, All Victims)
                               { "chances", "Item", OLW_ITEMSPAWNS_ITEM_D }, { "chances", "Enemy", OLW_ENEMYSPAWNS_ENEMY_D } };
    static const char *const kDeps[] = { OLW_RANDO_INCLUDE_ROOM_VD_OFF, OLW_RANDO_INCLUDE_ROOM_VD_ON, OLW_RANDO_CHANCES_D,
                                         OLW_CHANCES_ITEM_DROPS_D, OLW_CHANCES_WORLD_ITEMS_D };
    const int nw = (int)(sizeof kW / sizeof kW[0]);
    int w, i, worst = 0;
    char o[160];  // v3.65 FIX3 E1
    CHECK(WTW_N == 18, "weights_sim.h has %d grey reasons (18 with WTW_NONE)", WTW_N);  // v3.67 WP367: was 15
    {   // v3.67 WP367 (RESEARCH.md 5): the clearer reasons, each at most 30 characters (the existing style)
        // v3.68 A368: three in the Options Layout session's words (its review of v3.67's, 2026-12-02)
        static const char *const kV67[6] = { "Its model is in too few rooms.", "No pickup script for it.", "Not found in this world.",
                                             "Its model isn't loaded here.", "No pickup message for it yet.", "Not before the bathroom pipe." };
        static const int kAt[6] = { WTW_NEVER_LOOSE, WTW_NEVER_DROPS, WTW_WORLD, WTW_NOT_LOADED, WTW_NO_TEXT, WTW_PIPE };
        for (w = 0; w < 6; ++w) CHECK(!strcmp(kWhy[kAt[w]], kV67[w]) && strlen(kV67[w]) <= 30, "v3.67 reason %d is \"%s\" (%d chars)", kAt[w], kV67[w], (int)strlen(kV67[w]));
    }
    for (w = 1; w < 13; ++w) CHECK(!strcmp(kWhy[w], kDesign8[w]), "reason %d is DESIGN 8's \"%s\" (has \"%s\")", w, kDesign8[w], kWhy[w]);
    
    for (w = 1; w < WTW_N; ++w) {
        for (i = 0; i < nw + 5; ++i) {
            const char *own = i < nw ? kW[i].line : kDeps[i - nw];
            const int n = LkComposeLine(kWhy[w], own, LK_DESC_MAX, o, sizeof o);
            CHECK(n == (int)strlen(o) && n <= LK_DESC_MAX && !strncmp(o, kWhy[w], strlen(kWhy[w])),
                  "reason %d + \"%s\": \"%s\" (%d)", w, own, o, n);
            if (n > worst) worst = n;
        }
    }
    for (i = 0; i < nw; ++i) CHECK(strlen(kW[i].line) + 4 <= 112 &&  /* v3.81 L0: 112 = layout.inc g_txtOl4 slot (All Victims' line is 78) */  strlen(kW[i].name) + 4 <= 40, "%s / %s: its line and label fit", kW[i].page, kW[i].name);
    // v3.65 FIX3 E1: OLW_RZ_SEED_LINE is gone (the code builds "Seed n, new each New Game" itself)
    printf("v3.65: %d reasons x %d lines composed, the longest %d\n", WTW_N - 1, nw + 5, worst);
}

int main(void)
{
    TestLimits();
    TestMaps();
    TestIniWords();  // v3.57 OLP1
    TestComposed();
    TestV365();  // v3.65 RZ365A
    printf("%s: %d of %d checks passed\n", g_fail ? "FAILED" : "OK", g_n - g_fail, g_n);
    return g_fail ? 1 : 0;
}
