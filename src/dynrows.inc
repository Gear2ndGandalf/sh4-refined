// ================================================================ v3.73 P3 / P4: the dynamic-row engine (CONTRACT_P3P4.md 2.1, unit U6)
// Gameplay > Your Content (page 39), More Packs (40), Presets (41) and More Presets (42) hold OLK_DYN rows: 35 fixed slots
// (layout_sim.h DY_N; the role of each slot below), each with ONE thunk set (input, getter, description) made by DY_ROW as
// wtrows.inc's WT_ROW, its record built once by layout.inc OlBuildPage (DyRowFill) like any row. The pages are built once
// as templates; OlDyRefill (layout.inc, it owns g_olLive) recomposes a page from its template at every Options opening
// (ResetPages) and in SubScreen just before LoadSlot (the screen is black there): a slot's row is kept when its provider
// (v373_iface.h: packrows.inc / presets.inc) has bound it (g_dy[k].shown). A slot's texts have fixed ids (MSG_V73 + k: the
// label, MSG_V73 + DY_LINE0 + k: the line), re-encoded when the provider sets them: no id is handed out at open.
// Included by layout.inc after wtrows.inc (before g_olLive). The slots, value tables and prototypes are in v373_iface.h.
typedef char DyKeyFits[DY_KEY_MAX == CU_NAME_MAX && sizeof OLW_DY_OFF_FOLDER - 1 <= 13 && DY_N == 45 && DY_N0 == 35 && DY_TITLE40 + 5 == DY_LABEL1 &&
                       DY_END1 <= V73_N && CHE_NAME_MAX <= DY_KEY_MAX ? 1 : -1];  // v3.74 MENU374B: 45 slots (35 .. 44: pages 43 / 44, the second text run)

static const BYTE kDyRole[DY_N] = {
    // v3.74 PACKS374: slot 0 Packs, slot 1 Cheats (page 39); slots 2 .. 35 are not placed on any page (pages 40 .. 42 / 44 unused)
    DYR_PACKS, DYR_CHFOLDER, DYR_NONE, DYR_NONE, DYR_NONE, DYR_NONE,                                            // 0 .. 5
    DYR_NONE, DYR_NONE, DYR_NONE, DYR_NONE, DYR_NONE, DYR_NONE, DYR_NONE, DYR_NONE, DYR_NONE, DYR_NONE,          // 6 .. 15
    DYR_NONE, DYR_NONE, DYR_NONE, DYR_NONE, DYR_NONE, DYR_PE, DYR_PE, DYR_PE, DYR_PE,                            // 16 .. 24  // v3.97.0 OPTIONS: 21 .. 34 Playable Eileen's settings (peopt.inc; v3.108.0: + 21)
    DYR_PE, DYR_PE, DYR_PE, DYR_PE, DYR_PE, DYR_PE, DYR_PE, DYR_PE, DYR_PE,                                      // 25 .. 33
    DYR_PEFOLDER,  // 34  // v3.97.0 OPTIONS
    DYR_NONE, DYR_CHEAT, DYR_CHEAT, DYR_CHEAT, DYR_CHEAT, DYR_CHEAT, DYR_CHEAT, DYR_CHEAT, DYR_CHEAT, DYR_CHEAT };  // 35 .. 44 pages 43 / 44 (v3.74)
typedef char DyRolesFit[sizeof kDyRole / sizeof kDyRole[0] == DY_N ? 1 : -1];  // v3.74 MENU374B
static BYTE g_dyTxt[DY_N][2][64];  // [slot][0 label, 1 line]: encoded game strings (DyLabelId / DyLineId)  // v3.74 MENU374B: [DY_N] = 45
static BYTE g_dyChGrey[64], g_dyMore[64];  // v3.74 MENU374B: MSG_V73 + DY_CHGREY / DY_MORE (the cheat rows' fixed words)
static BYTE g_dyVFolder[64];       // MSG_V73 + DY_VFOLDER: "Off (folder)"  // v3.74 PACKS374: the Packs row's value (the pack's name)
static DWORD g_dyOnOff[2];         // Off / On (layout.inc g_olOnOffIds, copied by DyInit)
static int g_dyRowsBuilt;

// ASCII only (Encode draws ASCII): 0x20 .. 0x7E kept, one '?' per other UTF-8 sequence (as packs_sim.h CuAsciiOnly), cut to max
static void DyAscii(const char *in, char *out, int max)
{
    const unsigned char *s = (const unsigned char *)(in ? in : "");
    int n = 0;
    while (*s && n < max) {
        if (*s >= 0x20 && *s <= 0x7E) out[n++] = (char)*s++;
        else {
            out[n++] = '?';
            if (*s >= 0xC0) {
                ++s;
                while (*s >= 0x80 && *s < 0xC0) ++s;  // the sequence's continuation bytes
            } else ++s;
        }
    }
    out[n] = 0;
}
// v3.74 MENU374B: a slot's text ids: slots 0 .. 34 in the first run (labels 0 .., lines 35 ..), 35 .. 44 in the second (76 .., 86 ..)
static int DyLabelId(int k) { return MSG_V73 + (k < DY_N0 ? DY_LABEL0 + k : DY_LABEL1 + (k - DY_N0)); }
static int DyLineId(int k) { return MSG_V73 + (k < DY_N0 ? DY_LINE0 + k : DY_LINE1 + (k - DY_N0)); }
static int DyValueRole(int role) { return role == DYR_PACK || role == DYR_PACKSW || role == DYR_CHEAT || role == DYR_PACKS; }  // v3.74 PACKS374: + Packs  // v3.74: On / Off rows
static void DySetLine(int slot, const char *line)
{
    char s[64];
    if ((unsigned)slot >= DY_N) return;
    DyAscii(line, s, 52);
    Encode(g_dyTxt[slot][1], sizeof g_dyTxt[slot][1], s);
}
static void DySetText(int slot, const char *label, const char *line)
{
    char s[64];
    if ((unsigned)slot >= DY_N) return;
    DyAscii(label, s, 18);
    Encode(g_dyTxt[slot][0], sizeof g_dyTxt[slot][0], s);
    DySetLine(slot, line);
}
static void DySetPacksValue(const char *name)  // v3.74 PACKS374: the Packs row's value (both its value ids name it)
{
    char s[64];
    DyAscii(name, s, 40);
    if (strlen(s) > 24) strcpy_s(s + 21, sizeof s - 21, "...");
    Encode(g_dyVFolder, sizeof g_dyVFolder, s);
}
static void DyPackValIds(int slot, int folderOff)
{
    if ((unsigned)slot >= DY_N || !DyValueRole(kDyRole[slot])) return;
    if (kDyRole[slot] == DYR_PACKS) folderOff = 1;  // v3.74 PACKS374: two values, both the pack's name (PkPacksInput steps it)  // v3.74 MENU374B: + the pack's switch and the cheat rows
    g_dyValIds[slot][0] = folderOff ? MSG_V73 + DY_VFOLDER : g_dyOnOff[0];
    g_dyValIds[slot][1] = folderOff ? MSG_V73 + DY_VFOLDER : g_dyOnOff[1];
}
static void DyBlankVal(int slot)  // v3.74 MENU374B: a value row that draws no value (id 0, as an action row: the "N more" row)
{
    if ((unsigned)slot >= DY_N || !DyValueRole(kDyRole[slot])) return;
    g_dyValIds[slot][0] = g_dyValIds[slot][1] = 0;
}
static int DyRowGrey(int slot) { return (unsigned)slot < DY_N && g_dy[slot].grey; }
static int DyRowChanged(int slot) { return (unsigned)slot < DY_N && g_dy[slot].yellow ? 1 : 0; }
static const BYTE *DyText(int id)  // MsgText: MSG_V73 + 0 .. 70  // v3.74 MENU374B: + 76 .. 97 (slots 35 .. 44, the two words)
{
    static const BYTE kEmpty[4] = { 0x00, 0x80, 0xFF, 0xFF };
    const int k = id - MSG_V73;
    const BYTE *t = k >= DY_LABEL0 && k < DY_LABEL0 + DY_N0 ? g_dyTxt[k - DY_LABEL0][0] : k >= DY_LINE0 && k < DY_LINE0 + DY_N0 ? g_dyTxt[k - DY_LINE0][1]
                    : k == DY_VFOLDER ? g_dyVFolder
                    : k >= DY_LABEL1 && k < DY_LABEL1 + (DY_N - DY_N0) ? g_dyTxt[DY_N0 + k - DY_LABEL1][0]
                    : k >= DY_LINE1 && k < DY_LINE1 + (DY_N - DY_N0) ? g_dyTxt[DY_N0 + k - DY_LINE1][1]
                    : k == DY_CHGREY ? g_dyChGrey : k == DY_MORE ? g_dyMore : kEmpty;
    return t[0] == 0x00 && t[1] == 0x80 ? t : kEmpty;  // a text never set: empty
}

// layout.inc OlLayoutBuild, before the pages are built (onOff = g_olOnOffIds, set just before)
static void DyInit(const DWORD *onOff)
{
    int k;
    g_dyOnOff[0] = onOff[0], g_dyOnOff[1] = onOff[1];
    Encode(g_dyVFolder, sizeof g_dyVFolder, OLW_DY_OFF_FOLDER);
    Encode(g_dyChGrey, sizeof g_dyChGrey, CP_W_NEEDS_CHEATS);  // v3.74 MENU374B (packrows.inc's words)
    Encode(g_dyMore, sizeof g_dyMore, CP_W_MORE_WORDS);
    for (k = 0; k < DY_N; ++k) {
        g_dy[k].role = kDyRole[k];
        g_dy[k].shown = g_dy[k].value = g_dy[k].grey = g_dy[k].yellow = 0;
        g_dy[k].index = -1;
        g_dy[k].key[0] = 0;
        g_dyValIds[k][0] = g_dyValIds[k][1] = 0;  // an action slot: id 0 draws nothing (as layout.inc g_olActIds)
        DyPackValIds(k, 0);
    }
}

// the rows' input: by the slot's role. An action role acts on a press as the folders do (gameplay.inc GpOpen): Enter or a
// click on the row (FcClickOk), the stock confirm sound, then the provider. A pack row is a value row (the provider steps it)
static int DyRowInput(int slot)
{
    const int role = (unsigned)slot < DY_N ? g_dy[slot].role : DYR_NONE;
    if (role == DYR_PACKS) return PkPacksInput(slot);       // v3.74 PACKS374: Left / Right switch the pack at once
    if (role == DYR_CHFOLDER) return PkCheatsInput(slot);   // v3.74 PACKS374: Enter / a click opens the active pack's cheats (the row code)
    if (role == DYR_CHEAT) return CpRowInput(slot);  // v3.74 MENU374B: value rows
    if (role == DYR_PE || role == DYR_PEFOLDER) return PeoRowInput(slot);  // v3.97.0 OPTIONS
    return 0;  // v3.74 PACKS374: the pack rows, Reload Now and the preset rows are gone
}

// the thunks: the record's input / getter / description take no row argument (FillRow), so one set per slot, made here
#define DY_ROW(n) \
    static int __cdecl DyIn##n(BYTE *c, int k) { (void)c; (void)k; return DyRowInput(n); } \
    static int __cdecl DyGet##n(void) { return g_dy[n].value; } \
    static int __cdecl DyDs##n(void) { return DyLineId(n); }
DY_ROW(0) DY_ROW(1) DY_ROW(2) DY_ROW(3) DY_ROW(4) DY_ROW(5) DY_ROW(6) DY_ROW(7) DY_ROW(8) DY_ROW(9)
DY_ROW(10) DY_ROW(11) DY_ROW(12) DY_ROW(13) DY_ROW(14) DY_ROW(15) DY_ROW(16) DY_ROW(17) DY_ROW(18) DY_ROW(19)
DY_ROW(20) DY_ROW(21) DY_ROW(22) DY_ROW(23) DY_ROW(24) DY_ROW(25) DY_ROW(26) DY_ROW(27) DY_ROW(28) DY_ROW(29)
DY_ROW(30) DY_ROW(31) DY_ROW(32) DY_ROW(33) DY_ROW(34)
DY_ROW(35) DY_ROW(36) DY_ROW(37) DY_ROW(38) DY_ROW(39) DY_ROW(40) DY_ROW(41) DY_ROW(42) DY_ROW(43) DY_ROW(44)  // v3.74 MENU374B
#define DY_FNS(f) f##0, f##1, f##2, f##3, f##4, f##5, f##6, f##7, f##8, f##9, f##10, f##11, f##12, f##13, f##14, f##15, f##16, \
    f##17, f##18, f##19, f##20, f##21, f##22, f##23, f##24, f##25, f##26, f##27, f##28, f##29, f##30, f##31, f##32, f##33, f##34, \
    f##35, f##36, f##37, f##38, f##39, f##40, f##41, f##42, f##43, f##44
static const void *const kDyIn[DY_N] = { DY_FNS(DyIn) };
static const void *const kDyGet[DY_N] = { DY_FNS(DyGet) };
static const void *const kDyDs[DY_N] = { DY_FNS(DyDs) };
typedef char DyThunksFit[sizeof kDyIn / sizeof kDyIn[0] == DY_N && sizeof kDyGet / sizeof kDyGet[0] == DY_N &&
                         sizeof kDyDs / sizeof kDyDs[0] == DY_N ? 1 : -1];

// layout.inc OlBuildPage: a dynamic row's record (d->arg = its slot; its first label the plan's row name, no line until a
// provider binds it); 0 = not a dynamic row
static int DyRowFill(DWORD *r, const OlRowDef *d)
{
    const int k = d->arg;
    if ((unsigned)k >= DY_N) return 0;
    DySetText(k, d->pn, "");
    if (kDyRole[k] == DYR_PE) {  // v3.97.0 OPTIONS: up to eight words (peopt.inc fills the ids and the count)
        FillRow(r, kDyIn[k], kDyGet[k], g_peoIds[k - PEO_S0], 2, DyLabelId(k), kDyDs[k]);
        return 1;
    }
    if (DyValueRole(kDyRole[k])) FillRow(r, kDyIn[k], kDyGet[k], g_dyValIds[k], 2, DyLabelId(k), kDyDs[k]);  // v3.74: + 35 .. 44
    else FillRow(r, kDyIn[k], (const void *)0x51EB10, g_dyValIds[k], 1, DyLabelId(k), kDyDs[k]);  // v3.73 LIVE FIX: an action
        // row has layout.inc OLK_ACTION's shape (Button Config's getter, one value): the two-value shape drew arrows on the cursor row
        // and "Yes" on a grey one
    if (kDyRole[k] != DYR_PEFOLDER) ++g_dyRowsBuilt;  // v3.97.0 OPTIONS: (the log's count is of the rows every player has)
    return 1;
}
