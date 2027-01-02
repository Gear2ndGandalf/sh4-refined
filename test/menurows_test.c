// menurows_test.c: v3.86 M3: the floating menu's rows (src\menurows.inc), tested with the REAL setters: the whole mod source is compiled in,
// SH4Refined.ini is a list in memory (every write is counted) and the game's memory 0x400000..0x1400000 is a blank block (code = ret).
// The program starts itself a second time, suspended, to get that block before anything else takes the addresses. The game is never touched.
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include <string.h>
static BOOL TestWpps(const char *sect, const char *key, const char *val, const char *path);
static DWORD TestGpps(const char *sect, const char *key, const char *def, char *out, DWORD n, const char *path);
#undef WritePrivateProfileStringA
#undef GetPrivateProfileStringA
static BOOL (WINAPI *const RealWpps)(LPCSTR, LPCSTR, LPCSTR, LPCSTR) = WritePrivateProfileStringA;  // v3.107.0 MENU: a real ini for the preset test
static DWORD (WINAPI *const RealGpps)(LPCSTR, LPCSTR, LPCSTR, LPSTR, DWORD, LPCSTR) = GetPrivateProfileStringA;
static int g_realIni;
#define WritePrivateProfileStringA TestWpps
#define GetPrivateProfileStringA TestGpps
#include "../src/sh4windowmod.c"

static int g_bad, g_n, g_writes, g_otherWrites;
static char g_wSect[32], g_wKey[48], g_wVal[128];
static char g_tabsSeen[8];  // v3.91 TABS
static const char *g_expSect, *g_expKey;
static BOOL TestWpps(const char *sect, const char *key, const char *val, const char *path)
{
    if (g_realIni) return RealWpps(sect, key, val, path);
    (void)path;
    ++g_writes;
    if (!strcmp(key, "TabsSeen")) strcpy_s(g_tabsSeen, sizeof g_tabsSeen, val ? val : "");
    if (g_expKey && (strcmp(sect, g_expSect) || strcmp(key, g_expKey))) { ++g_otherWrites; return TRUE; }  // (a version marker beside the key)
    strcpy_s(g_wSect, sizeof g_wSect, sect);
    strcpy_s(g_wKey, sizeof g_wKey, key);
    strcpy_s(g_wVal, sizeof g_wVal, val ? val : "(deleted)");
    return TRUE;
}
static DWORD TestGpps(const char *sect, const char *key, const char *def, char *out, DWORD n, const char *path)
{
    if (g_realIni) return RealGpps(sect, key, def, out, n, path);
    (void)sect; (void)path;
    strcpy_s(out, n, !strcmp(key, "TabsSeen") && g_tabsSeen[0] ? g_tabsSeen : def ? def : "");
    return (DWORD)strlen(out);
}
#define CK(c, ...) do { ++g_n; if (!(c)) { ++g_bad; if (g_bad < 60) { printf("BAD line %d: ", __LINE__); printf(__VA_ARGS__); printf("\n"); } } } while (0)

#ifdef MF_SANDBOX  // the sandbox: units M1 and M4 as fakes that count (after the merge the real ones are in the source)
static float f_mc[MC_N];
static int f_mcSets, f_mcSave[MC_N], f_close, f_act, f_actArg, f_actN, f_place[5];
static char f_said[128];
static const char *f_why;
static int f_copyNo, f_copies;
static int McSaveCopyOnce(void) { ++f_copies; if (f_copyNo) { strcpy_s(f_said, sizeof f_said, "Refused"); return 0; } return 1; }
static int MfOpen(void) { return 1; }
static int MfEditPending(void) { return 0; }
static int MfFocusPage(void) { return -1; }
static void MfSay(const char *t) { strcpy_s(f_said, sizeof f_said, t); }
static void MfCloseSoon(void) { ++f_close; }
static DWORD MfCbAddr(void) { return 0; }
static float McGet(int i) { return f_mc[i]; }
static void McSet(int i, float v, int s) { ++f_mcSets; f_mc[i] = v; f_mcSave[i] = s; }
static const char *McWhy(int i) { (void)i; return NULL; }
static float McMax(int i) { return i == MC_HEALTH ? 150.0f : 100.0f; }
static const char *McActWhy(int a, int i) { (void)a; (void)i; return f_why; }
static const char *McActAsk(int a, int i) { return a == MQ_GIVE && kMfItem[i].id == 0x3C ? "A key item with a warning that is far too long for the one line at the bottom" : NULL; }
static int McAct(int a, int i, int n) { f_act = a; f_actArg = i; f_actN = n; return 1; }
static void McQueueTick(void) {}
static int McPlaceSave(int i) { f_place[i] = 1; return 1; }
static const char *McPlaceName(int i) { return f_place[i] ? "Water Prison World, a very long name of a room that goes on" : NULL; }
static void McLoad(void) {}
static void McInstall(void) {}
static void McTick(void) {}
static float McSpeedFactor(void) { return 1.0f; }
#endif

static int Ascii(const char *s) { for (; *s; ++s) if (*s < 32 || *s > 126) return 0; return 1; }
static int OnStep(const MfRow *r, float v) { const float n = (v - r->lo) / r->step; return fabsf(n - (float)floor(n + 0.5f)) < 0.01f; }
static const MfRow *Find(int page, const char *label)
{
    int i;
    for (i = 0; i < MfRowCount(page); ++i)
        if (!strcmp(MfRowAt(page, i)->label, label)) return MfRowAt(page, i);
    CK(0, "no row %s on page %d", label, page);
    return MfRowAt(page, -1);
}
static const int kCheat[] = { MC_FULL_HEALTH, MC_TAKEN, MC_DEALT, MC_ATTACK, MC_SPEED, MC_SIZE, MC_INVISIBLE, MC_E_HEALING, MC_E_CANDLES,
    MC_E_SWORDS, MC_NO_STEAL, MC_MAG_PISTOL, MC_MAG_REVOLVER, MC_RAPID, MC_STAND, MC_IGNORE, MC_ENEMY_HP, MC_NO_RUN_ZOOM,
    MC_GAME_FOG, MC_NO_TINT, MC_HER_UNHURT, MC_HER_UNCURSED, MC_HER_FOLLOWS };
static int IsCheat(int id) { int i; for (i = 0; i < (int)(sizeof kCheat / sizeof kCheat[0]); ++i) if (kCheat[i] == id) return 1; return 0; }

// ---- 1. every row of every page as data
static void TestPages(void)
{
    static const char *const kPage[MFP_N] = { "Player", "Combat", "Items", "Enemies", "Random", "Camera", "Picture", "Fog", "HUD", "Sound", "Travel", "Eileen", "Settings" };  // v3.91 TABS
    int seen[MC_N] = { 0 }, seenA[MCA_N] = { 0 }, seenB[MCB_N] = { 0 };
    int p, i, j, k;
    for (p = 0; p < MFP_N; ++p) {
        int n, dials = 0, rest = 0, own = 0;
        MfPageBuild(p);
        n = MfRowCount(p);
        for (i = 0; i < n; ++i) {
            const MfRow *r = MfRowAt(p, i);
            const int list = r->kind == MF_ITEM || r->kind == MF_HEAD;
            const char *w;
            CK(r->page == p, "%s: page %d", r->label, r->page);
            CK(r->label[0] && Ascii(r->label) && strlen(r->label) <= (list ? 40u : 18u), "label '%s' %u", r->label, (unsigned)strlen(r->label));
            CK(r->help && Ascii(r->help) && strlen(r->help) <= 60 && (r->help[0] || r->kind == MF_HEAD), "%s: help '%s' %u", r->label, r->help, (unsigned)strlen(r->help));
            for (j = 0; j < i; ++j) CK(r->kind == MF_HEAD || MfRowAt(p, j)->kind == MF_HEAD || strcmp(r->label, MfRowAt(p, j)->label), "%s twice on page %s", r->label, kPage[p]);  // v3.91 ROWS: a heading may share a row's name (Subtitles)
            if (!list) ++own;
            if (r->kind == MF_DIAL) { ++dials; CK(!rest, "%s: a dial after another row", r->label); } else ++rest;
            w = r->why ? r->why(r->arg) : NULL;
            CK(!w || (strlen(w) <= 40 && Ascii(w)), "%s: reason '%s'", r->label, w);
            if (r->get == McGet) { CK(r->arg >= 0 && r->arg < MC_N, "%s", r->label); ++seen[r->arg]; CK(!!(r->flags & MFR_CHEAT) == IsCheat(r->arg), "%s: cheat flag", r->label); }
            else if (r->get == McaGet || r->get == McbGet || (r->kind == MF_ACTION && r->arg == MA(MRA_CHB, MCBQ_UNLOCK))) { CK(r->flags & MFR_CHEAT, "%s: no cheat flag", r->label); if (r->get == McaGet) ++seenA[r->arg]; if (r->get == McbGet) ++seenB[r->arg]; }  // v3.91 CHA, CHB
            else CK(!(r->flags & MFR_CHEAT), "%s: cheat flag on a setting that is saved as before", r->label);
            if (r->kind == MF_HEAD) { CK(!r->get && !r->why, "%s", r->label); continue; }
            if (r->kind == MF_ITEM || r->kind == MF_ACTION) {
                CK(!r->get && !r->set && r->why, "%s: an action has only why", r->label);
                CK(!(r->flags & MFR_QUEUED) || r->when == MF_ONCLOSE, "%s: queued", r->label);
                continue;
            }
            CK(r->get && r->set && r->why, "%s: get, set, why", r->label);
            CK(r->lo < r->hi && r->step > 0 && r->big >= r->step, "%s: %g..%g step %g big %g", r->label, r->lo, r->hi, r->step, r->big);
            CK(OnStep(r, r->hi), "%s: the end %g is not on a step", r->label, r->hi);
            CK(r->def < r->lo || (r->def <= r->hi && OnStep(r, r->def)), "%s: normal %g", r->label, r->def);
            if (r->kind == MF_SWITCH) CK(r->lo == 0 && r->hi == 1 && r->def >= 0, "%s: switch", r->label);
            if (r->kind == MF_CHOICE) {
                CK(r->names && r->count >= 2 && r->hi == (float)(r->count - 1) && r->lo == 0, "%s: %d words", r->label, r->count);
                for (k = 0; r->names && k < r->count; ++k) CK(r->names[k] && r->names[k][0] && strlen(r->names[k]) <= 20 && Ascii(r->names[k]), "%s: word %d '%s'", r->label, k, r->names[k] ? r->names[k] : "-");
            } else CK(!r->names && !r->count, "%s: words on a number", r->label);
            CK(r->mark0 == r->mark1 || (r->mark0 >= r->lo && r->mark1 <= r->hi && r->mark0 < r->mark1), "%s: notches", r->label);
            if (r->get == MrGet) {  // only these have no normal value
                const int none = r->arg == MO_HERWEAPON || r->arg == MO_WORLD || r->arg == MO_PLACE || r->arg == MO_DIF;
                CK((r->def < r->lo) == none, "%s: normal value %g", r->label, r->def);
            }
        }
        CK(dials <= 3, "%s: %d dials", kPage[p], dials);
        printf("  %-8s %3d rows of its own, %3d with its list, %d dials\n", kPage[p], own, n, dials);
    }
    for (i = 0; i < MCA_N; ++i) CK(seenA[i] == 1, "MCA %d is on %d rows", i, seenA[i]);
    for (i = 0; i < MCB_N; ++i) CK(seenB[i] == 1, "MCB %d is on %d rows", i, seenB[i]);
    for (i = 0; i < MC_N; ++i) CK(seen[i] == (i == MC_BRIGHT || i == MC_CONTRAST || i == MC_HER_WEAPON || i == MC_FREEZE_CAM ? 0 : 1), "MC %d is on %d rows", i, seen[i]);
    for (p = 0; p < MFP_N; ++p) { int k; MfPageBuild(p); for (k = 0; k < MfRowCount(p); ++k) CK(!strstr(MfRowAt(p, k)->label, "Options"), "%s: a row that only leads away", MfRowAt(p, k)->label); }
    CK(MfRowAt(MFP_HENRY, 999)->kind == MF_HEAD && MfRowCount(99) == 0 && MfRowCount(-1) == 0, "outside");
}
// ---- 1b. v3.91 TABS: which row stands on which tab, in which order ([x] = a heading). v4.7.0 BARS: + Lantern Range, Lantern Brightness; v3.93: 172 rows (LENS: + Lens Effect, Lens Strength; LANT: + Lantern; 124, the 29 from Options, 13 cheats, HUD Look and the two cursors), each exactly once
static const char *const kWhere[MFP_N] = {
    "Damage Taken|Damage Dealt|Game Speed|Health|Heal Now|Full Health|Regeneration|Walk Speed|Player Size|Invisible Body|Safe Room 302|No Clip",
    "Pistol Magazine|Revolver Load|Rapid Fire|Hold to Fire|One-Hit Kill|Attack Speed|Quick Charge|Life Steal|Dark Pact|Grab Escape|Ammo Saver|Unbreakable|[Powers]|Death Presence|Echo Doubles|Echo Count|After Shock|Ghost Teleport",  // v3.113.0 BUNDLE: + Ghost Teleport (was on Player)
    "Endless Healing|Endless Candles|Endless Swords|Nobody Steals|Medallion Lasts|Drinks per Find|Ampoules per Find|Med Kits per Find|Item Stacks|Extended Toolbelt|Item Shine|Discard Broken|Storage Chest|How Many",
    "Enemy Health|Stand Still|Ignore Player|Hit Each Other|Enemy Size|Door Chase|Pursuit|Reveal Method|Extra Enemies|Enemies Return|Obscure Victims|Seen in Visions|Defeat All",  // v3.91 ROWS
    "Preset|Load Preset|Drop Rate|Random Items|Random Enemies|Room 302 Items|Spawn Site|One Weapon Mode|Weapon Limits|Random Outfit|Reroll|Random Music|Random Sounds|New Seed",  // v3.91 ROWS; v3.106.0 SFX
    "Distance|Height|Camera FOV|Shoulder Camera|Side|Look Down|Smoothing|World FOV|Room 302 FOV|Fixed Cameras|No Run Zoom|Game Cam Distance|[Walls]|See Through Walls|Wall Zoom|Wall Margin|[Steering]|Turn Speed|Tilt Speed|Invert Sideways|Invert Up/Down|Mouse Camera|Mouse Speed",  // v3.91 ROWS
    "Brightness|Contrast|Filter|Filter Strength|Cutscene Filter|Darkness|Lantern|Lantern Range|Lantern Brightness|Bloom|Colour Grade|Depth of Field|Focus Radius|Otherworld Lens|No Haunting Tint|[Shadows]|Shadow Edge|Shadow Darkness|[Film grain]|Noise Strength|Grain Type|Grain Colour|Lens Effect|Lens Strength|[HD Pictures]|Health Bar|Maps|Memos|Menu Backgrounds|Item Pictures",  // v3.91 ROWS
    "Fog|Fog Density|Fog Colour|Fog Scatter|Fog Style|Fog Wisps|Ground Fog|Game's Own Fog",
    "HUD Size|HUD Opacity|Bar Opacity|HUD Look|HUD Style|Health Colour|Outline Colour|Ring Colour|Charge Ring|Charge Effect|Regen Effect|Curse Meter|Health Gauge|Item Icons|Belt Colours|Weapon Cursor|Item Cursor|Examine Icon|Hide HUD|[Enemies' bars]|Health Bars|Bar Place",  // v3.91 ROWS
    "Music Volume|SFX Volume|Voice Volume|Sound Output|Night Mode|Stereo Width|Room Reverb|[Subtitles]|Subtitles|Subtitle Size|Subtitle Colour|Subtitle Edge|Subtitle Box",  // v3.91 ROWS
    "Editor|Place|Remember Here|Go to Place|Go Back|World",  // v3.111.0 EDITOR: + Editor
    "Her Health|Her Curse|She Is Unhurt|She Is Uncursed|She Follows|Her Weapon|Her Outfit",
    "Menu Size|Frame Rate|Difficulty|Keep Cheats|[Controls]|Vibration|Lock-On Walk|Map Shortcut|Default Speed|Analog Movement|[Vision key]|Toggle Vision|Vision Duration|Vision Cooldown|[Story and save]|Choose Ending|Unlock Extras|Copy My Save",  // v3.91 ROWS
};
static void TestWhere(void)
{
    int p, i, q, rows = 0;
    CK(MFP_N == 13, "%d tabs", MFP_N);
    for (p = 0; p < MFP_N; ++p) {
        char got[1024] = "";
        MfPageBuild(p);
        for (i = 0; i < g_mrCount[p]; ++i) {
            const MfRow *r = MfRowAt(p, i);
            if (i) strcat_s(got, sizeof got, "|");
            if (r->kind == MF_HEAD) strcat_s(got, sizeof got, "["), strcat_s(got, sizeof got, r->label), strcat_s(got, sizeof got, "]");
            else {
                strcat_s(got, sizeof got, r->label), ++rows;
                for (q = 0; q < MR_DEFS; ++q)
                    CK(&g_mrDef[q] == r || g_mrDef[q].kind == MF_HEAD || strcmp(g_mrDef[q].label, r->label), "%s is there twice", r->label);  // v3.113.0 BUNDLE: Drop Rate too stands once
            }
        }
        CK(kWhere[p] && !strcmp(got, kWhere[p]), "tab %d: %s", p, got);
    }
    CK(rows == 187, "%d rows", rows);  // v4.8.0 HDPIC: + Maps, Memos, Menu Backgrounds, Item Pictures; v4.7.0: + Lantern Range, Lantern Brightness, Charge Effect, Health Bar; v3.119.0: + Med Kits per Find; v3.113.0 BUNDLE: - the second Drop Rate; v3.111.0 EDITOR: + Editor; v3.106.0 SFX: + Random Sounds; v3.100.0 FOCUS: + Focus Radius; v3.102.0 SC302: + Cutscene Filter
    CK(Find(MFP_SOUND, "Voice Volume")->kind == MF_DIAL, "Voice Volume is Sound's dial");
}
// v3.91 TABS: the notice of the new tabs: at the first opening only, kept in [Menu] TabsSeen
static void TestNotice(void)
{
    static const char kSay[] = "New tabs: Combat, Random, Fog, Sound.";
    const MfSt st = g_mhSt;
    const int on = g_mhOn, fb = g_iniFallback;
    CK(strlen(kSay) <= 60, "the notice's length");
    g_mhOn = 1, g_iniFallback = 0, g_mrTabsDone = 0, g_tabsSeen[0] = 0, g_mhSay[0] = 0;
    g_mhSt.st = MFS_CLOSED, MfPageBuild(MFP_HENRY); CK(!g_mhSay[0] && !g_tabsSeen[0], "closed: no notice");
    g_mhSt.st = MFS_OPEN, MfPageBuild(MFP_HENRY);
    CK(!strcmp(g_mhSay, kSay) && !strcmp(g_tabsSeen, "1"), "the first opening: '%s', TabsSeen '%s'", g_mhSay, g_tabsSeen);
    g_mhSay[0] = 0, MfPageBuild(MFP_COMBAT); CK(!g_mhSay[0], "once a session");
    g_mrTabsDone = 0, MfPageBuild(MFP_HENRY); CK(!g_mhSay[0], "not after TabsSeen=1");
    g_mhSt = st, g_mhOn = on, g_iniFallback = fb, g_mhSayT = 0;
}
// ---- 2. the two lists
static void TestLists(void)
{
    int w, i, n, total = 0, longest = 0, got[256] = { 0 }, items = 0, heads = 0, ask = 0;
    const MfRow *world = Find(MFP_TRAVEL, "World");
    CK(MF_NROOM == 212, "rooms %d", MF_NROOM);
    CK(MF_NITEM == 92, "items %d", MF_NITEM);
    CK(MF_NROOM + MR_WORLDS + 1 <= MR_ROOM_MAX && MF_NITEM + MR_GROUPS <= MR_ITEM_MAX, "buffers");
    for (i = 0; i < MF_NROOM; ++i) {
        for (n = w = 0; w < MR_WORLDS; ++w) n += kMrStage[w] == kMfRoom[i].stage;
        CK(n == 1, "room %d:%d has %d worlds", kMfRoom[i].stage, kMfRoom[i].room, n);
        CK(!(kMfRoom[i].stage == 10 || (kMfRoom[i].stage == 1 && kMfRoom[i].room > 5) || (kMfRoom[i].stage == 9 && kMfRoom[i].room == 2)), "never: %d:%d", kMfRoom[i].stage, kMfRoom[i].room);
    }
    for (w = 0; w < MR_WORLDS; ++w) {
        world->set(world->arg, (float)w, w & 1);  // (without a page build: the list follows by itself)
        n = MfRowCount(MFP_TRAVEL);
        for (i = 0; i < n; ++i) {
            const MfRow *r = MfRowAt(MFP_TRAVEL, i);
            if (r->kind != MF_ITEM) continue;
            ++total;
            CK(r->arg >> 16 == MQ_TRAVEL && kMfRoom[r->arg & 0xFFFF].stage == kMrStage[w] && !strcmp(r->label, kMfRoom[r->arg & 0xFFFF].name), "%s", r->label);
            CK((r->flags & (MFR_ASK | MFR_QUEUED)) == (MFR_ASK | MFR_QUEUED), "%s: every journey asks first", r->label);
        }
        if (g_mrRooms > longest) longest = g_mrRooms;
    }
    CK(total == 212, "%d rooms on the lists", total);
    for (i = 0; i < MfRowCount(MFP_ITEMS); ++i) {
        const MfRow *r = MfRowAt(MFP_ITEMS, i);
        if (r->kind == MF_HEAD) ++heads;
        if (r->kind != MF_ITEM) continue;
        ++items;
        ++got[kMfItem[r->arg & 0xFFFF].id];
        CK(r->arg >> 16 == MQ_GIVE, "%s", r->label);
        CK(!!(r->flags & MFR_ASK) == !!kMfItem[r->arg & 0xFFFF].ask, "%s: question", r->label);
        ask += !!(r->flags & MFR_ASK);
    }
    for (i = 0; i < MF_NITEM; ++i) CK(got[kMfItem[i].id] == 1, "item %02X is %d times on the list", kMfItem[i].id, got[kMfItem[i].id]);
    CK(items == 92 && heads == 6 && ask == 52, "items %d, headings %d, questions %d", items, heads, ask);
    Find(MFP_ITEMS, "Dirty Stone 5");
    Find(MFP_ITEMS, "Red Paper 2");
    printf("  212 rooms in %d worlds (longest list %d of %d), 92 items in %d groups (%d of %d), %d ask first\n", MR_WORLDS, longest, MR_ROOM_MAX, heads, g_mrItems, MR_ITEM_MAX, ask);
}
// ---- 3. live = no file, save = always the file, and the text in the file means the value
static void TestSetters(void)
{
    int p, i, rows = 0, values = 0;
    for (p = 0; p < MFP_N; ++p) {
        MfPageBuild(p);
        for (i = 0; i < g_mrCount[p]; ++i) {
            const MfRow *r = MfRowAt(p, i);
            const char *sect = "", *key = NULL;
            float v, start;
            int hasKey, mc = -1, s;
            if (!r->set) continue;
            if (r->set != MrSet) continue;  // M4's own
            if (r->arg >> 8 == MOG_HUD) MfPageBuild(p);  // v4.7.0 HDBAR: (the menu builds its page in every frame: HUD Style changes the colour rows' lists)
            hasKey = MrKey(r->arg, &sect, &key);
            if (r->arg == MO_BRIGHT) mc = MC_BRIGHT;
            if (r->arg == MO_CONTRAST) mc = MC_CONTRAST;
            CK(hasKey || mc >= 0 || r->arg == MO_WORLD || r->arg == MO_PLACE || r->arg == MO_AMOUNT || r->arg == MO_DIF || r->arg == MO_HERWEAPON ||
               r->arg == MO_GAUGE || r->arg == MO_ICONS || r->arg == MO_SUBS || r->arg == MO_SPEED || r->arg == MO_MUSIC || r->arg == MO_SFX, "%s: no key", r->label);  // v3.91 ROWS: the game's bytes
            ++rows;
#ifndef MF_SANDBOX
            if (r->arg == MO_HERWEAPON) continue;  // (she is not in a blank memory: M4 refuses, as it must)
#endif
            start = r->get(r->arg);
            for (s = 0, v = r->lo; v <= r->hi + r->step * 0.01f; v = r->lo + r->step * (float)++s) {
                const int hidden = r->arg == MO_FSTR || (r->arg == MO_NC && v == 2);
                ++values;
                g_expSect = sect, g_expKey = key;
                g_writes = 0;
                r->set(r->arg, v, 0);
                CK(!g_writes, "%s %g: a live step wrote %s=%s", r->label, v, g_wKey, g_wVal);
                CK(!g_iniFallback, "%s: g_iniFallback left up", r->label);
                CK(hidden || fabsf(r->get(r->arg) - v) < 1e-3f, "%s: live %g reads %g", r->label, v, r->get(r->arg));
                if (r->arg == MO_DIF) CK(*(int *)0xFD5A84 != (int)v + 1 || v == 1, "Difficulty written before it was confirmed");
                g_writes = 0; g_wKey[0] = g_wVal[0] = 0;
                r->set(r->arg, v, 1);  // unchanged now: the key must be written all the same
                CK(hidden || fabsf(r->get(r->arg) - v) < 1e-3f, "%s: %g reads %g", r->label, v, r->get(r->arg));
#ifdef MF_SANDBOX
                if (mc >= 0) CK(f_mcSave[mc] == 1 && (f_mc[mc] == v || (f_mc[mc] == 0 && v == r->def)), "%s %g: %g", r->label, v, f_mc[mc]);
#endif
                if (r->arg == MO_DIF) { CK(*(int *)0xFD5A84 == (int)v + 1, "Difficulty %g", v); *(int *)0xFD5A84 = 2; }
                if (hasKey && !(r->arg == MO_VIB && v == 0)) {
                    CK(g_writes > 0 && !strcmp(g_wSect, sect) && !strcmp(g_wKey, key), "%s %g: saved %d times, [%s] %s", r->label, v, g_writes, g_wSect, g_wKey);
                    CK(hidden || fabsf(MrFromIni(r->arg, g_wVal) - v) < 1e-3f, "%s %g: the file says %s", r->label, v, g_wVal);
                    g_writes = 0; g_wVal[0] = 0;
                    r->set(r->arg, v, 1);
                    CK(g_writes > 0 && g_wVal[0], "%s %g: saved again: nothing written", r->label, v);
                } else CK(!g_writes || r->arg == MO_VIB || mc >= 0, "%s %g: wrote %s", r->label, v, g_wKey);
            }
            // a changed value straight with save 1, and nonsense
            g_writes = 0;
            r->set(r->arg, r->lo, 1);
            r->set(r->arg, r->hi, 1);
            if (hasKey) CK(g_writes > 0, "%s: a changed value was not saved", r->label);
            g_writes = 0;
            v = r->get(r->arg);
            r->set(r->arg, sqrtf(-1.0f), 1);
            r->set(r->arg, 1e30f, 1);
            CK(!g_writes && r->get(r->arg) == v, "%s: nonsense taken", r->label);
            if (r->arg >> 8 != MOG_CAM && r->arg >> 8 != MOG_HUD && mc < 0) {
                r->set(r->arg, r->hi + 50, 1);
                r->set(r->arg, r->lo - 50, 1);
                CK(r->get(r->arg) >= r->lo && r->get(r->arg) <= r->hi, "%s: outside its range: %g", r->label, r->get(r->arg));
            }
            // SH4Refined.ini cannot be written: nothing is tried
            g_iniFallback = 1;
            g_writes = 0;
            r->set(r->arg, r->lo, 0);
            r->set(r->arg, r->hi, 1);
            CK(!g_writes && g_iniFallback == 1, "%s: a write without a file", r->label);
            g_iniFallback = 0;
            r->set(r->arg, r->def >= r->lo ? r->def : start, 1);
            if (r->arg == MO_DIF) *(int *)0xFD5A84 = 2;
        }
    }
    g_expKey = NULL;
    printf("  %d rows on Refined's own setters, %d values: live wrote nothing, save always wrote\n", rows, values);
}
// ---- 4. the normal values are the ones of a new SH4Refined.ini
static void TestDefaults(void)
{
    int p, i, k, n = 0;
    for (p = 0; p < MFP_N; ++p)
        for (i = 0; i < g_mrCount[p]; ++i) {
            const MfRow *r = MfRowAt(p, i);
            const char *sect, *key, *t;
            char b[32];
            if (r->get != MrGet || !MrKey(r->arg, &sect, &key) || r->arg == MO_DOF) continue;
#ifdef MF_SANDBOX
            if (r->arg >> 8 == MOG_HUD) continue;  // (U6's kIniKeys rows come with the merge)
#endif
            for (k = 0; k < NKEYS && (strcmp(kIniKeys[k].section, sect) || strcmp(kIniKeys[k].key, key)); ++k) {}
            CK(k < NKEYS, "%s: [%s] %s is not in kIniKeys", r->label, sect, key);
            if (k == NKEYS) continue;
            t = MrIniText(r->arg, r->def, b, sizeof b);
            CK(t && !_stricmp(t, kIniKeys[k].def), "%s: normal %g = %s, the ini's default is %s", r->label, r->def, t ? t : "-", kIniKeys[k].def);
            ++n;
        }
    printf("  %d normal values equal the ones of a new SH4Refined.ini\n", n);
}
// ---- 5. grey reasons, custom Side, actions, the angle
// v3.88 M: "you", not "Henry": the player may be playing as Eileen. The width as GDI measures EB Garamond (third_party\\fonts), in menu units
static float WordW(const char *s, float h)
{
    static HDC dc; static HFONT f; SIZE z;
    if (!dc) {
        AddFontResourceExA("..\\third_party\\fonts\\EBGaramond\\EBGaramond[wght].ttf", FR_PRIVATE, 0);
        dc = CreateCompatibleDC(NULL), f = CreateFontA(-1000, 0, 0, 0, 400, 0, 0, 0, DEFAULT_CHARSET, 0, 0, ANTIALIASED_QUALITY, 0, "EB Garamond"), SelectObject(dc, f);
        { char n[64] = ""; GetTextFaceA(dc, sizeof n, n); CK(!strcmp(n, "EB Garamond"), "the font is %s", n); }
    }
    return GetTextExtentPoint32A(dc, s, (int)strlen(s), &z) ? (float)z.cx * h / 1000.0f : 1e9f;
}
#define MF_ROWQ (402.0f - MF_LABEL - 24.0f)  // menu_sim.h, the row that asks: x1 - t.x - 24 u
static void TestPlayer(void)
{
    const MfRow *r; int i, p; float w;
    static const char *const kNote[] = { "You are busy now", "You are dying", "A scene has control", "A wall is in the way here" };
    CK(!strcmp(kMfPage[MFP_HENRY], "Player") && (w = WordW("Player", 34.0f)) <= 200.0f && (w = WordW("Player", 18.0f)) <= 46.0f, "the page name: %s, %.0f", kMfPage[MFP_HENRY], w);
    r = Find(MFP_HENRY, "Player Size"); CK(r && !strcmp(r->help, "Looks only. Normal in Room 302 and in cutscenes.") && (w = WordW(r->label, 22.0f)) <= 140.0f, "Player Size");
    r = Find(MFP_HENRY, "Invisible Body"); CK(r && !strcmp(r->help, "You are not drawn. Enemies still find you.") && (w = WordW(r->help, 21.0f)) <= 402.0f, "Invisible");
    r = Find(MFP_ENEMIES, "Ignore Player"); CK(r && (w = WordW(r->label, 24.0f)) <= 242.0f, "Ignore Player");
    r = Find(MFP_SETTINGS, "Frame Rate"); CK(r && !strcmp(r->help, "More is smoother. Above 60 needs a fast PC.") && (w = WordW(r->help, 21.0f)) <= 402.0f, "Frame Rate");
    CK((w = WordW("Normal? Confirm again", 24.0f)) <= MF_ROWQ, "the question beside the left arrow: %.0f u", w);
    for (i = 0; i < 4; ++i) CK((w = WordW(kNote[i], 21.0f)) <= 402.0f, "%s: %.0f", kNote[i], w);
    for (p = 0; p < MFP_N; ++p) for (i = 0; i < g_mrCount[p]; ++i) {  // (Voice Volume names two characters' voices)
        r = &g_mrDef[g_mrFirst[p] + i];
        CK(r->arg == MO_VOICE || !strstr(r->label, "Henry") && (!r->help || !strstr(r->help, "Henry")), "%s: %s", r->label, r->help ? r->help : "");
    }
}
static void TestRest(void)
{
    const MfRow *r;
    int i;
    const char *w;
    static const char *const kLong[] = { OLW_NA_GAME, OLW_NA_SESSION, OLW_OFF_SESSION, OLW_CAM_PE, OLW_FS_LOCKED_ULTRA, OLW_R302_FOLDER_PE };
    for (i = 0; i < LKR_N; ++i) CK(strlen(MrShort(kLkReason[i])) <= 40 && MrShort(kLkReason[i])[0], "%s", kLkReason[i]);
    for (i = 0; i < DIFT_N; ++i) CK(strlen(MrShort(kDifLine[i])) <= 40, "%s", kDifLine[i]);
    for (i = 0; i < 6; ++i) CK(strlen(MrShort(kLong[i])) <= 40, "%s", kLong[i]);
    CK(!strcmp(MrShort(OLW_NA_GAME), "Not available in this game."), "%s", MrShort(OLW_NA_GAME));
    MfPageBuild(MFP_FOG);
    Find(MFP_FOG, "Fog")->set(MO(MOG_FOG, 0), 0, 1);
    r = Find(MFP_FOG, "Fog Density");
    w = r->why(r->arg); CK(w && !strcmp(w, "Needs Fog on."), "Fog Density: %s", w ? w : "-");
    w = Find(MFP_PICTURE, "Darkness")->why(MO(MOG_FXR, FXR_DARK)); CK(!w, "Darkness: %s", w);
    Find(MFP_FOG, "Fog")->set(MO(MOG_FOG, 0), 2, 1);
    CK(!r->why(r->arg), "Fog Density with Fog on");
    {   // v3.89 FB: the four rows of the fog Custom; Fog Colour's words: a kind of fog's with "By Type", Custom's own without, each its own key
        static const char *const kC[4] = { "Fog Style", "Fog Wisps", "Ground Fog", "Fog Scatter" };
        const MfRow *c;
        for (i = 0; i < 4; ++i) { r = Find(MFP_FOG, kC[i]), w = r->why(r->arg); CK(w && !strcmp(w, "Only with Custom."), "%s: %s", kC[i], w ? w : "-"); }
        MfPageBuild(MFP_FOG), c = Find(MFP_FOG, "Fog Colour");
        CK(c->count == FTT_N && !strcmp(c->names[0], "By Type") && c->get(c->arg) == 0 && c->def == 0, "a kind of fog: By Type first (%d, %s)", c->count, c->names[0]);
        c->set(c->arg, 3, 1); CK(!strcmp(g_wKey, "FogTint") && !strcmp(g_wVal, "White") && g_fogCol == FOGC_WORLD, "the kinds' tint: %s=%s", g_wKey, g_wVal);
        Find(MFP_FOG, "Fog")->set(MO(MOG_FOG, 0), FTY_CUSTOM, 1), MfPageBuild(MFP_FOG);
        for (i = 0; i < 4; ++i) { r = Find(MFP_FOG, kC[i]), w = r->why(r->arg); CK(!w, "%s with Custom: %s", kC[i], w); }
        CK(c->count == FOGC_N && !strcmp(c->names[0], "World") && c->get(c->arg) == 0 && c->def == 0, "Custom: World first (%d, %s)", c->count, c->names[0]);
        c->set(c->arg, FOGC_N - 1, 1); CK(!strcmp(g_wKey, "FogColour") && !strcmp(g_wVal, kFogColName[FOGC_N - 1]) && g_fogRow[2] == 3, "Custom's own colour: %s=%s", g_wKey, g_wVal);
        InterlockedExchange(&g_fogCeil, 50), r = Find(MFP_FOG, "Fog Density"), r->set(r->arg, FOGW_LOW, 1);
        CK(!g_fogCeil && FogRowGet(1) == FOGW_LOW, "Fog Density chosen anew: the kept ceiling goes");
        Find(MFP_FOG, "Fog")->set(MO(MOG_FOG, 0), 2, 1), g_fogRow[2] = FTT_TYPE, g_fogCol = FOGC_WORLD, MfPageBuild(MFP_FOG);
    }
    MfPageBuild(MFP_HUD);
    HudRowSet(HUDR_STYLE, 0, 1);
    r = Find(MFP_HUD, "HUD Size"); CK(r->why(r->arg) == NULL && HudRowGet(HUDR_BAR) == 0, "HUD Size with Stock: the HD bar's");  // v4.7.0 HDBAR
    MfPageBuild(MFP_HUD);
    r = Find(MFP_HUD, "Health Colour"); CK(r->count == 7 && !strcmp(r->names[0], "Original") && !strcmp(r->names[6], "Silver") && r->def == 0, "Health Colour with Stock: %d words", r->count);
    r->set(r->arg, 3, 1); CK(HudRowGet(HUDR_SCOL) == 3 && HudRowGet(HUDR_COLOUR) != 3 + 9 && !strcmp(g_wKey, "StockColour") && !strcmp(g_wVal, "Gold"), "... sets %s=%s", g_wKey, g_wVal);
    r->set(r->arg, 0, 1);
    r = Find(MFP_PICTURE, "Health Bar"); r->set(r->arg, 1, 1); CK(!strcmp(g_wSect, "HDPictures") && !strcmp(g_wVal, "Original"), "Health Bar: [%s] %s=%s", g_wSect, g_wKey, g_wVal);
    r = Find(MFP_HUD, "HUD Size"); CK(r->why(r->arg) != NULL, "HUD Size with Stock and the original picture");
    HudRowSet(HUDR_BAR, 0, 1);
    r = Find(MFP_HUD, "Belt Colours"); CK(r->why(r->arg) == NULL, "Belt Colours with Stock");
    HudRowSet(HUDR_STYLE, 1, 1);
    MfPageBuild(MFP_HUD), r = Find(MFP_HUD, "Health Colour"); CK(r->count == 6 && !strcmp(r->names[0], "Pink") && Find(MFP_HUD, "Charge Effect")->why(HUDO(HUDR_SFX)) != NULL, "with Glass: the plus's six");
    r = Find(MFP_HUD, "HUD Size"); CK(r->why(r->arg) == NULL, "HUD Size with Glass");
    r = Find(MFP_HUD, "HUD Opacity"); r->set(r->arg, 60, 1); CK(HudRowGet(HUDR_OPAC) == 4 && !strcmp(g_wVal, "60 %"), "HUD Opacity 60 = %d, %s", HudRowGet(HUDR_OPAC), g_wVal);
    r->set(r->arg, r->get(r->arg) + r->step, 1); CK(r->get(r->arg) == 70 && !strcmp(g_wVal, "70 %"), "HUD Opacity: right raises it: %s", g_wVal);
    r = Find(MFP_HUD, "HUD Size"); r->set(r->arg, 100, 1); r->set(r->arg, r->get(r->arg) + r->step, 1); CK(!strcmp(g_wVal, "125 %"), "HUD Size: right raises it: %s", g_wVal);
    {   // v3.90 HUD (the user, 2026-12-25): Off, Charging, On and Off, Healing, On, in this order; the ini keeps its words
        static const char *const kSay[2][3] = { { "Off", "Charging", "On" }, { "Off", "Healing", "On" } }, *const kIni[2][3] = { { "Off", "Charging", "Always" }, { "Off", "On", "Always" } };
        int q, v;
        for (q = 0; q < 2; ++q) for (r = Find(MFP_HUD, q ? "Regen Effect" : "Charge Ring"), v = 0; v < 3; ++v) {
            CK(r->count == 3 && !strcmp(r->names[v], kSay[q][v]), "%s, place %d: %s", r->label, v, r->names[v]);
            r->set(r->arg, (float)((v + 1) % 3), 1), g_wVal[0] = 0, r->set(r->arg, (float)v, 1);
            CK((int)r->get(r->arg) == v && !strcmp(g_wVal, kIni[q][v]), "%s, place %d: the ini says %s", r->label, v, g_wVal);
        }
        CK(HudRowGet(HUDR_CHARGE) == 0 && HudRowGet(HUDR_REGEN) == 2, "On is the ini's Always: %d %d", HudRowGet(HUDR_CHARGE), HudRowGet(HUDR_REGEN));
        CK(!strcmp(Find(MFP_HUD, "HUD Style")->help, "The look of the HUD."), "HUD Style: %s", Find(MFP_HUD, "HUD Style")->help);  // (the window is Flat: menu_host_test)
    }
    {   // v3.90 HUD: the look of the bars, HUD, belt and menus under each filter: Red Remains and Rust have none
        static const int kF[8][2] = { { FXF_THERMAL, HBT_THERMAL }, { FXF_GHOST, HBT_SPIRIT }, { FXF_NV, HBT_NV }, { FXF_NVMONO, HBT_MONO }, { FXF_IRFILM, HBT_IR }, { FXF_SKETCH, HBT_SKETCH }, { FXF_REDREM, HBT_STOCK }, { FXF_RUST, HBT_STOCK } };
        const LONG fx = g_fxOn, ft = g_ftOn, m = *(int *)0x1236D4C, s = *(int *)0x1236D50, ph = *(int *)0xFD5C20; const LONG was = g_fx[FX_FILTER];
        g_fxOn = g_ftOn = 1, *(int *)0x1236D4C = 6, *(int *)0x1236D50 = 2, *(int *)0xFD5C20 = 0;
        CK(FxSceneGate(), "the scene pass draws in play");
        for (i = 0; i < 8; ++i) {
            g_fx[FX_FILTER] = kF[i][0];
            CK(HbThemeLookNow() == kF[i][1], "filter %d: look %d, not %d", kF[i][0], HbThemeLookNow(), kF[i][1]);
            CK(HbltLookOfFilter(kF[i][0]) == kF[i][1], "filter %d on the belt: look %d, not %d", kF[i][0], HbltLookOfFilter(kF[i][0]), kF[i][1]);
        }
        g_fxOn = fx, g_ftOn = ft, *(int *)0x1236D4C = m, *(int *)0x1236D50 = s, *(int *)0xFD5C20 = ph, g_fx[FX_FILTER] = was;
    }
    CK(Find(MFP_HUD, "Curse Meter")->when == MF_NOW, "Curse Meter shows at once (menulive: hudbars.inc MfLive)");
    CK(!strcmp(Find(MFP_HUD, "Curse Meter")->names[0], kHbCmvShown[0]) && Find(MFP_HUD, "Curse Meter")->count == HB_CMV_N, "Curse Meter's words");
    // a Side of the ini that is none of the words
    CamMenuKey(CAMK_SIDE, "-60", 1);
    MfPageBuild(MFP_CAMERA);
    r = Find(MFP_CAMERA, "Side");
    CK(r->count == 14 && r->get(r->arg) == 13 && !strcmp(r->names[13], "Custom"), "Side -60: %d words, value %g", r->count, r->get(r->arg));
    r->set(r->arg, 12, 0); CK(g_camRaw[CAMK_SIDE] == 150, "Side Right 150: %g", g_camRaw[CAMK_SIDE]);
    r->set(r->arg, 13, 1); CK(g_camRaw[CAMK_SIDE] == -60 && !strcmp(g_wVal, "-60"), "Side back to Custom: %g", g_camRaw[CAMK_SIDE]);
    r->set(r->arg, 6, 1); MfPageBuild(MFP_CAMERA); CK(r->count == 13, "Side: Custom gone, %d", r->count);
    r = Find(MFP_CAMERA, "Distance"); CK(r->mark0 == 0 && r->mark1 == 1000 && r->hi == 2000, "Distance: notches %g %g", r->mark0, r->mark1);
    r = Find(MFP_CAMERA, "Height"); CK(r->mark0 == 150 && r->mark1 == 400, "Height: notches %g %g", r->mark0, r->mark1);
    // World FOV: the live step reaches the camera (it returned before the angle until v3.85)
    g_fovRawBits = 0x3F800000; g_fovLastFp = 0; g_fovOutBits = 0x3F800000; *(DWORD *)0xFD5B80 = 0x3F800000; g_writes = 0;
    SetFov(13, 0, 0);
    CK(*(DWORD *)0xFD5B80 != 0x3F800000 && !g_writes, "World FOV live: %08lX, %d writes", *(DWORD *)0xFD5B80, g_writes);
    SetFov(0, 0, 0);
    CK(*(DWORD *)0xFD5B80 == 0x3F800000, "World FOV back: %08lX", *(DWORD *)0xFD5B80);
    // what the standing picture cannot show says "when you close"
    { static const struct { int p; const char *l; } kC[] = { { MFP_COMBAT, "Death Presence" }, { MFP_PICTURE, "Otherworld Lens" }, { MFP_PICTURE, "No Haunting Tint" },
        { MFP_COMBAT, "Echo Doubles" }, { MFP_COMBAT, "Echo Count" }, { MFP_COMBAT, "After Shock" }, { MFP_CAMERA, "Fixed Cameras" }, { MFP_HUD, "Belt Colours" },
        { MFP_HUD, "Examine Icon" }, { MFP_EILEEN, "Her Weapon" }, { MFP_EILEEN, "Her Outfit" } };
      for (i = 0; i < (int)(sizeof kC / sizeof kC[0]); ++i) CK(Find(kC[i].p, kC[i].l)->when == MF_ONCLOSE, "%s: when", kC[i].l); }
#ifdef MF_SANDBOX
    // brightness: the dial rests at the game's own level; its own value again = "leave it to the game"
    MfPageBuild(MFP_PICTURE);
    r = Find(MFP_PICTURE, "Brightness");
    f_mc[MC_BRIGHT] = 0; CK(r->get(r->arg) == 128 && r->def == 128, "Brightness %g normal %g", r->get(r->arg), r->def);
    r->set(r->arg, 140, 0); CK(f_mc[MC_BRIGHT] == 140 && r->get(r->arg) == 140, "Brightness 140: %g", f_mc[MC_BRIGHT]);
    r->set(r->arg, 128, 1); CK(f_mc[MC_BRIGHT] == 0, "Brightness normal: %g", f_mc[MC_BRIGHT]);
    CK(Find(MFP_HENRY, "Health")->hi == 150, "Health's end");
    // Her Weapon: any number of steps are one order
    MfPageBuild(MFP_EILEEN);
    r = Find(MFP_EILEEN, "Her Weapon"); f_mc[MC_HER_WEAPON] = 1; f_mcSets = 0;
    r->set(r->arg, 2, 0); r->set(r->arg, 3, 0); CK(!f_mcSets && r->get(r->arg) == 3 && f_mc[MC_HER_WEAPON] == 1, "Her Weapon: a step gave an order");
    r->set(r->arg, 3, 1); CK(f_mcSets == 1 && f_mc[MC_HER_WEAPON] == 3, "Her Weapon: %d orders", f_mcSets);
    r->set(r->arg, 3, 1); CK(f_mcSets == 1, "Her Weapon: the same one ordered again");
    // actions
    MfPageBuild(MFP_ITEMS);
    r = Find(MFP_ITEMS, "How Many"); r->set(r->arg, 7, 1);
    f_close = 0; r = Find(MFP_ITEMS, "Pistol Bullets");
    CK(MfRowAct(r) == 1 && f_act == MQ_GIVE && kMfItem[f_actArg].id == 1 && f_actN == 7 && f_close == 1, "Pistol Bullets: %d %d %d", f_act, f_actArg, f_actN);
    CK(strlen(Find(MFP_ITEMS, "Keys of Liberation")->help) == 60, "a long warning is cut at 60");
    r = Find(MFP_ITEMS, "Pistol"); *(DWORD *)0x13D1AA0 = 1; f_act = 0;
    CK(r->why(r->arg) && !MfRowAct(r) && !f_act && f_said[0], "a weapon in One Weapon Mode");
    r = Find(MFP_ITEMS, "Pistol Bullets"); CK(!r->why(r->arg), "bullets in One Weapon Mode");
    *(DWORD *)0x13D1AA0 = 0; r = Find(MFP_ITEMS, "Pistol"); CK(!r->why(r->arg), "a weapon in a normal game");
    f_why = "Busy."; f_close = 0; CK(!MfRowAct(r) && !f_close && !strcmp(f_said, "Busy."), "a refused action"); f_why = NULL;
    f_close = 0; r = Find(MFP_HENRY, "Heal Now"); CK(MfRowAct(r) == 1 && f_act == MQ_HEAL && !f_close, "Heal Now keeps the menu open");
    MfPageBuild(MFP_TRAVEL);
    r = Find(MFP_TRAVEL, "Place"); r->set(r->arg, 2, 1); r = MfRowAt(MFP_TRAVEL, 0); CK(!strcmp(r->help, "Place 3 is empty."), "%s", r->help);
    CK(MfRowAct(Find(MFP_TRAVEL, "Remember Here")) == 1 && f_place[2] && !strncmp(r->help, "Place 3: Water", 14) && strlen(r->help) <= 60, "%s", r->help);
    f_close = 0; CK(MfRowAct(Find(MFP_TRAVEL, "Go to Place")) == 1 && f_act == MQ_PLACE_GO && f_actArg == 2 && f_close == 1, "Go to Place: %d", f_actArg);
    *(int *)0xFD5A90 = 7; *(int *)0xFD5AA0 = 0; MfPageBuild(MFP_TRAVEL); CK(!strcmp(kMfWorld[kMrStage[g_mrWorld]], "Hospital World"), "the list starts at the player's world");
    r = Find(MFP_TRAVEL, "World"); r->set(r->arg, 0, 1); MfPageBuild(MFP_TRAVEL); CK(g_mrWorld == 0, "a chosen world stays");
    r = Find(MFP_RANDOM, "New Seed"); g_enmInstalled = 1; { const LONG was = g_rzSeed; CK(MfRowAct(r) == 1 && g_rzSeed != was, "New Seed"); }
    // Difficulty: the save is copied first, and only for a real change; no copy = no change
    MfPageBuild(MFP_SETTINGS);
    r = Find(MFP_SETTINGS, "Difficulty"); *(int *)0xFD5A84 = 2; f_copies = 0;
    r->set(r->arg, 2, 0); CK(!f_copies && *(int *)0xFD5A84 == 2 && r->get(r->arg) == 2, "Difficulty: a step before the answer");
    f_copyNo = 1; f_said[0] = 0; r->set(r->arg, 2, 1);
    CK(f_copies == 1 && *(int *)0xFD5A84 == 2 && r->get(r->arg) == 1 && f_said[0], "Difficulty without a copy: %d, shows %g", *(int *)0xFD5A84, r->get(r->arg));
    f_copyNo = 0; r->set(r->arg, 1, 1); CK(f_copies == 1, "Difficulty unchanged asked for a copy");
    r->set(r->arg, 2, 1); CK(f_copies == 2 && *(int *)0xFD5A84 == 3, "Difficulty with a copy: %d", *(int *)0xFD5A84);
    r->set(r->arg, 0, 0); MfPageBuild(MFP_SETTINGS); CK(r->get(r->arg) == 2 && *(int *)0xFD5A84 == 3, "a question answered with No leaves nothing behind");
    *(int *)0xFD5A84 = 2;
#endif
}
#ifdef MCP_MAXLEN  // unit M4's real code is in: its ranges, normal values and questions
// v3.102.0 PEC: Regeneration in the three states beside Playable Eileen: never grey, one value in both menus, and Off says whose healing goes on
static int f_peAct, f_peOn;
static int __cdecl FakeActive(void) { return f_peAct; }
static int __cdecl FakeOn(void) { return f_peOn; }
static void TestRegenPe(void)
{
    static const char kOff[] = "Off: only Playable Eileen's own slow healing.";
    const int ready = g_rgReady;
    int st, v;
    g_rgReady = 1;
    for (st = 0; st < 4; ++st) {  // 0 no Playable Eileen, 1 loaded and Off, 2 On with her own healing, 3 On without it
        g_rgPe = st ? (HMODULE)1 : NULL;
        g_rgPeActive = st ? FakeActive : NULL, g_rgPeEnabled = st ? FakeOn : NULL;
        f_peAct = st == 2, f_peOn = st >= 2;
        for (v = 3; v >= 0; --v) {
            const MfRow *r = Find(MFP_HENRY, "Regeneration");
            CK(r && !r->why(r->arg), "Regeneration grey in state %d", st);
            if (!r) return;
            r->set(r->arg, (float)v, 0);
            CK((int)r->get(r->arg) == v && g_rgLevel == v && GpGet2() == v, "Regeneration, state %d: set %d, menu %d, Options %d", st, v, (int)r->get(r->arg), GpGet2());
            r = Find(MFP_HENRY, "Regeneration");
            CK(!strcmp(r->help, st == 2 && !v ? kOff : OLW_PLAYER_REGENERATION_D), "Regeneration, state %d, value %d: the line says %s", st, v, r->help);
            CK(GpDesc2() == (st == 2 && !v ? MSG_RG0 + RGT_PE : MSG_RG0 + RGT_D0 + v), "Regeneration, state %d, value %d: the Options line", st, v);
        }
    }
    g_rgPe = NULL, g_rgPeActive = g_rgPeEnabled = NULL, g_rgReady = ready;
}
static void TestM4(void)
{
    int p, i, n = 0;
    for (p = 0; p < MFP_N; ++p) {
        MfPageBuild(p);
        for (i = 0; i < MfRowCount(p); ++i) {
            const MfRow *r = MfRowAt(p, i);
            const McSpec *s;
            const char *a;
            if (r->kind == MF_ITEM || r->kind == MF_ACTION) {
                a = r->arg >> 16 == MRA_DEFEAT ? McaActAsk(MCAQ_DEFEAT, 0) : r->arg >> 16 == MRA_CHB ? McbActAsk(MrIdxOf(r->arg), 0) : r->arg >> 16 < MRA_SEED ? McActAsk(r->arg >> 16, MrIdxOf(r->arg)) : r->arg >> 16 == MRA_PRESET ? r->help : NULL;  // v3.107.0 MENU: Load Preset asks, its line names the preset
                CK(!!a == !!(r->flags & MFR_ASK), "%s: M4 asks '%s'", r->label, a ? a : "-");
                CK(!a || (strlen(a) <= 60 && !strcmp(a, r->help)), "%s: the question '%s'", r->label, a);
                continue;
            }
            if (r->get != McGet) continue;
            s = &kMcSpec[r->arg];
            ++n;
            CK(!!(r->flags & MFR_CHEAT) == s->cheat, "%s: cheat", r->label);
            if (!s->key) { CK(r->def < r->lo, "%s: a normal value on a plain number", r->label); continue; }
            CK(r->hi == s->hi && (r->lo == s->lo || (s->lo == 0 && r->lo == 1)), "%s: %g..%g, M4 %g..%g", r->label, r->lo, r->hi, s->lo, s->hi);
            if (r->arg != MC_MAG_PISTOL && r->arg != MC_MAG_REVOLVER) CK(r->def == s->def, "%s: normal %g, M4 %g", r->label, r->def, s->def);
            else CK(r->def == (float)g_mcP[r->arg == MC_MAG_PISTOL ? 17 : 18].stock[*(int *)0xFD5A84], "%s: normal %g", r->label, r->def);
        }
    }
    for (i = 1; i <= 3; ++i) {
        *(int *)0xFD5A84 = i;
        MfPageBuild(MFP_COMBAT);
        CK(Find(MFP_COMBAT, "Pistol Magazine")->def == (float)g_mcP[17].stock[i] && Find(MFP_COMBAT, "Revolver Load")->def == (float)g_mcP[18].stock[i], "magazines, difficulty %d", i);
    }
    *(int *)0xFD5A84 = 2;
    printf("  %d rows agree with menucheat.inc: range, normal value, cheat flag; all its questions\n", n);
}
#endif
static void Table(void)  // for the notes and the readme: menurows_test.exe table
{
    static const char *const kKind[] = { "dial", "bar", "switch", "choice", "item", "action", "head" }, *const kWhen[] = { "now", "on close", "next room", "next start" };
    int p, i, k;
    for (p = 0; p < MFP_N; ++p) {
        MfPageBuild(p);
        for (i = 0; i < g_mrCount[p]; ++i) {
            const MfRow *r = MfRowAt(p, i);
            const char *sect = "", *key = NULL;
            char range[200] = "", def[32] = "-";
            if (r->kind == MF_CHOICE) for (k = 0; k < r->count; ++k) { strcat_s(range, sizeof range, k ? ", " : ""); strcat_s(range, sizeof range, r->names[k]); }
            else if (r->get && r->kind != MF_SWITCH) sprintf_s(range, sizeof range, "%g..%g, %g%s%s", r->lo, r->hi, r->step, r->unit ? " " : "", r->unit ? r->unit : "");
            if (r->get && r->def >= r->lo) { if (r->names) strcpy_s(def, sizeof def, r->names[(int)r->def]); else if (r->kind == MF_SWITCH) strcpy_s(def, sizeof def, r->def ? "On" : "Off"); else sprintf_s(def, sizeof def, "%g", r->def); }
            if (r->get == MrGet) MrKey(r->arg, &sect, &key);
            printf("%d|%s|%s%s|%s|%s|%s|%s%s%s%s\n", p, r->label, kKind[r->kind], r->flags & MFR_ASK ? ", asks" : "", range, def, kWhen[r->when],
                   key ? "[" : r->get == McGet ? (r->flags & MFR_CHEAT ? "M4 cheat" : "M4") : r->get && r->arg >> 8 == MOG_HUD ? "[HUD]" : "-", key ? sect : "", key ? "] " : "", key ? key : "");
        }
    }
}
// v3.87 M2B: screenfx.inc FxPreviewKeyFrame (F7) under the floating menu: over its photo and in the living picture (window B shows phase 0 there) the
// key is only marked as held, so nothing is taken and a key still held at the closing must be let go first; in play it is read as before
static void TestShotKey(void)
{
    static const struct { const char *name; int st, ml, open, raw, held; } k[5] = {
        { "play", MFS_CLOSED, ML_OUT, 0, 0, 0 }, { "the menu asked for, still play", MFS_ASKED, ML_OUT, 0, 0, 0 }, { "over the photo", MFS_OPEN, ML_OUT, 0, 2, 1 },
        { "the living picture, window B", MFS_OPEN, ML_IN, 1, 0, 1 }, { "the living picture, frame end", MFS_OPEN, ML_IN, 0, 2, 1 } };
    const LONG vk = g_fxKeyVk;
    const MfSt st = g_mhSt;
    const MlLens l = g_mfL;
    const int sub = *(int *)0x1236D50;
    char path[sizeof g_pvMineNewPath];
    int i, w;
    *(int *)0x1236D50 = 2;  // (FxGameplay: the game runs)
    memcpy(path, g_pvMineNewPath, sizeof path), strcpy_s(g_pvMineNewPath, sizeof g_pvMineNewPath, "X:\\none\\f7.dds"), g_fxKeyVk = VK_F24;  // (a key nobody presses)
    for (i = 0; i < 5; ++i) for (w = 0; w < 2; ++w) {
        g_mhSt.st = k[i].st, g_mfL.state = k[i].ml, g_mfL.bPhase.open = k[i].open, g_mfL.bPhase.old = 2, *(int *)0xFD5C20 = k[i].raw;
        g_fxKeyDown = w, FxPreviewKeyFrame();
        CK(g_fxKeyDown == k[i].held, "F7: %s: held %d, was %d", k[i].name, g_fxKeyDown, w);
    }
    g_fxKeyVk = vk, g_mhSt = st, g_mfL = l, g_fxKeyDown = 0, *(int *)0xFD5C20 = 0, *(int *)0x1236D50 = sub, memcpy(g_pvMineNewPath, path, sizeof path);
}
// v3.107.0 MENU: pick and load in the floating menu = the same ini and lists as a load from Options
typedef struct { char ini[65536]; DWORD len; unsigned s[WT_LISTS][WT_N_MAX]; DtTable t; } PreShot;
static void PreBase(void) { DeleteFileA(g_iniPath); CK(PsLoadPreset(0) == 1, "the base preset does not load"); }
static void PreTake(PreShot *p)
{
    HANDLE h = CreateFileA(g_iniPath, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL);
    memset(p, 0, sizeof *p);
    CK(h != INVALID_HANDLE_VALUE && ReadFile(h, p->ini, sizeof p->ini, &p->len, NULL) && p->len, "no ini written");
    CloseHandle(h);
    memcpy(p->s, g_wtS, sizeof p->s);
    p->t = g_dtT;
}
static void TestPresetMenu(void)
{
    static PreShot opt, mnu, base;
    const MfRow *pick, *load;
    char dir[MAX_PATH], sub_[MAX_PATH];
    const int ids[2] = { 3, CN_PRESET_N + 1 };
    int k, i;
    g_realIni = 1;
    GetCurrentDirectoryA(sizeof dir, dir);
    strcat_s(dir, sizeof dir, "\\work\\mnupre\\");
    CreateDirectoryA("work", NULL); CreateDirectoryA("work\\mnupre", NULL);
    sprintf_s(sub_, sizeof sub_, "%spresets", dir); CreateDirectoryA(sub_, NULL);
    strcpy_s(g_dir, sizeof g_dir, dir); strcpy_s(g_dirU, sizeof g_dirU, dir);
    sprintf_s(g_iniPath, sizeof g_iniPath, "%sSH4Refined.ini", dir);
    { char f[MAX_PATH]; sprintf_s(f, sizeof f, "%sSH4Refined\\presets\\My Preset 2.ini", dir); DeleteFileA(f); }  // left by an earlier run
    PreBase(); CK(PsLoadPreset(5) == 1 && OpsSave(1) == 1, "the own preset is not saved");
    CK(OpsNameSet(1, "Night Run") == 1, "not renamed");
    MrPresetRead();
    MfPageBuild(MFP_RANDOM);
    pick = Find(MFP_RANDOM, "Preset"), load = Find(MFP_RANDOM, "Load Preset");
    CK(g_mrPreN == CN_PRESET_N + 1 && pick->count == g_mrPreN && !strcmp(pick->names[CN_PRESET_N], "Night Run"), "the list: %d", g_mrPreN);
    for (k = 0; k < 2; ++k) {
        PreBase(); PreTake(&base);
        g_cnPreset = ids[k];
        CnPresetEnter(); CnPresetEnter();
        PreTake(&opt);
        CK(memcmp(&base, &opt, sizeof base), "preset %d changes nothing", ids[k]);
        PreBase(); g_cnPreset = 0;
        for (i = 0; i < g_mrPreN && g_mrPreId[i] != ids[k]; ++i) {}
        PreTake(&mnu);
        pick->set(pick->arg, (float)i, 1);
        CK(CnPick() == ids[k] && (int)pick->get(pick->arg) == i, "pick %d", ids[k]);
        { static PreShot after; PreTake(&after); CK(!memcmp(&mnu, &after, sizeof after), "picking loaded something"); }
        CK(strstr(MfRowAt(MFP_RANDOM, 1)->help, CnPickName(ids[k])) && !load->why(load->arg), "help '%s'", load->help);
        CK(MfRowAct(load) == 1, "the action");
        PreTake(&mnu);
        CK(mnu.len == opt.len && !memcmp(mnu.ini, opt.ini, opt.len), "preset %d: another ini than from Options", ids[k]);
        CK(!memcmp(mnu.s, opt.s, sizeof opt.s) && DtSameData(&mnu.t, &opt.t), "preset %d: other lists than from Options", ids[k]);
    }
    g_realIni = 0;
}
int main(int argc, char **argv)
{
    int k;
    if (argc < 2 || strcmp(argv[1], "child")) {
        int tries;
        for (tries = 0; tries < 20; ++tries) {
            char exe[MAX_PATH], cmd[MAX_PATH + 32];
            STARTUPINFOA si = { sizeof si };
            PROCESS_INFORMATION pi;
            DWORD rc = 1;
            void *m;
            GetModuleFileNameA(NULL, exe, sizeof exe);
            sprintf_s(cmd, sizeof cmd, "\"%s\" child %s", exe, argc > 1 ? argv[1] : "");
            if (!CreateProcessA(exe, cmd, NULL, NULL, TRUE, CREATE_SUSPENDED, NULL, NULL, &si, &pi)) return printf("cannot start myself\n"), 1;
            m = VirtualAllocEx(pi.hProcess, (void *)0x400000, 0x1000000, MEM_RESERVE | MEM_COMMIT, PAGE_EXECUTE_READWRITE);
            if (!m) { TerminateProcess(pi.hProcess, 9); CloseHandle(pi.hThread); CloseHandle(pi.hProcess); continue; }
            ResumeThread(pi.hThread);
            WaitForSingleObject(pi.hProcess, 120000);
            GetExitCodeProcess(pi.hProcess, &rc);
            CloseHandle(pi.hThread); CloseHandle(pi.hProcess);
            return (int)rc;
        }
        return printf("the block at 0x400000 is not free\n"), 1;
    }
    memset((void *)0x401000, 0xC3, 0x1BE000);
    { static const BYTE fild[5] = { 0xDB, 0x44, 0x24, 0x04, 0xC3 }; memcpy((void *)0x524250, fild, 5); }  // v3.91 ROWS: level -> volume
    // a game in play, every hook in: the values the rows read
    *(int *)0x1236D4C = 6; *(int *)0xFD5A84 = 2; *(int *)0xFD5A90 = 4; *(int *)0xFD5AA0 = 0;
    { static const BYTE lv[24] = { 112, 116, 120, 124, 128, 132, 136, 140, 144, 0, 0, 0, 128, 80, 96, 112, 128, 144, 160, 176, 192 }; memcpy((void *)0x5C5AA8, lv, 24); }
    CFG[0x10] = 4; CFG[0x15] = 4; CFG[0x0B] = 1; CFG[0x14] = 1; CFG[0x19] = 1;
    strcpy_s(g_iniPath, sizeof g_iniPath, "X:\\none\\SH4Refined.ini");
    g_camOwner = CAM_OWN_REFINED; g_camHooked = 1;
    g_drkIn = 3;  // v3.91 DROW: every hook in: the darkness' call stands (no game code here for its byte check)
    for (k = 0; k < CAMK_N; ++k) CamFmt(g_camTxt[k], sizeof g_camTxt[k], kCamDefault[k]);
    CamApply("test");
#ifdef MF_SANDBOX
    f_mc[MC_GAME_FOG] = 1;
#endif
    if (argc > 2 && !strcmp(argv[2], "noeditor")) {  // v3.111.0 EDITOR: [Menu] Editor=0: the row is gone, the others stand as before (a start of its own: the rows are made once)
        g_edeKey = 0, MfRowsInit(), MfPageBuild(MFP_TRAVEL);
        CK(g_mrCount[MFP_TRAVEL] == 5 && !strcmp(MfRowAt(MFP_TRAVEL, 0)->label, "Place") && !strcmp(MfRowAt(MFP_TRAVEL, 4)->label, "World"), "Editor=0: %d rows, first %s", g_mrCount[MFP_TRAVEL], MfRowAt(MFP_TRAVEL, 0)->label);
        printf("Editor=0: %d checks, %d bad\n", g_n, g_bad);
        return g_bad != 0;
    }
    MfRowsInit();
    if (argc > 2 && !strcmp(argv[2], "table")) { Table(); return 0; }
    MfPageBuild(MFP_TRAVEL); CK(kMrStage[g_mrWorld] == 4, "Travel starts at world %d", kMrStage[g_mrWorld]);  // v3.87 CR2: the player's world, not the one asked for
    printf("pages\n"); TestPages(); TestWhere(); TestNotice();
    printf("lists\n"); TestLists();
    printf("normal values\n"); TestDefaults();
    printf("setters\n"); TestSetters();
#ifdef MCP_MAXLEN
    printf("unit M4\n"); TestM4();
#endif
    printf("rest\n"); TestRest(); TestPlayer();
    printf("regeneration with Playable Eileen\n"); TestRegenPe();  // v3.102.0 PEC
    printf("F7\n"); TestShotKey();
    printf("presets from the menu\n"); TestPresetMenu();  // v3.107.0 MENU
    for (k = 0; k < MR_DEFS; ++k) CK(g_mrDef[k].kind != MF_CHOICE || g_mrDef[k].names, "%s: no room for its words", g_mrDef[k].label);
    TestPages();  // and once more after everything was turned
    printf("%d checks, %d bad\n", g_n, g_bad);
    return g_bad != 0;
}
