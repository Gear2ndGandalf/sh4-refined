// perows_sim.h: v3.97.0 ROWS: Playable Eileen's settings in SH4 Refined's menus, the pure half: her table's shape and its checks, which rows are shown and
// where, what her reasons mean, the doubles. No Windows call, no call into her dll (perows.inc does those). Test: test\perows_test.c.
// Contract: SH4PlayableEileen k1\ROWS_CONTRACT.md; the rows' type: perows_fwd.h.
#ifndef PEROWS_SIM_H
#define PEROWS_SIM_H
#include <math.h>
#include <string.h>
typedef struct PeTable {                        // SH4PE_Rows
    DWORD magic, version, size, rowSize;
    int count; const BYTE *rows;
    volatile LONG ready, changed;
    float (__cdecl *get)(DWORD);
    int (__cdecl *set)(DWORD, float, int);
    const char *(__cdecl *why)(DWORD);
    const char *(__cdecl *note)(DWORD);
    int (__cdecl *settle)(DWORD, int);
    int (__cdecl *reset)(int);
    const char *const *heads; int nheads;
} PeTable;
typedef char PeRowIs34[sizeof(PeRow) == 0x34 ? 1 : -1];
typedef char PeTableIs40[sizeof(PeTable) == 0x40 ? 1 : -1];
#define PRS_MAGIC 0x52504853u                   // 'SHPR'
#define PRS_ROWS 128                            // rows at most (she has 56)
#define PRS_WORDS 16                            // words of one row at most
#define PRS_HEADS 16
enum { PRK_BAR = 1, PRK_SWITCH = 2, PRK_CHOICE = 3, PRK_FOLDER = 6, PRK_PLAYAS = 16 };  // PeRow.kind (the first four are MF_*'s numbers)

// NULL = this table can be read, else why not (the log). ready is not looked at here
static const char *PrsTableBad(const PeTable *t)
{
    if (t->magic != PRS_MAGIC) return "another mark";
    if (t->version < 1) return "no version";
    if (t->size < sizeof(PeTable)) return "too short";
    if (t->rowSize < sizeof(PeRow) || t->rowSize > 0x1000) return "rows of another size";
    if (t->count < 1 || t->count > PRS_ROWS || !t->rows) return "no rows, or too many";
    if (!t->get || !t->set || !t->why || !t->note || !t->settle) return "a call is missing";
    return NULL;
}
static const PeRow *PrsRowIn(const PeTable *t, int i) { return (const PeRow *)(t->rows + (size_t)i * t->rowSize); }  // (she may append to a row)
static int PrsNum(float v) { return v == v && v < 1e6f && v > -1e6f; }  // no NaN, no infinity
// NULL = this row can be shown (or is a folder), else why not. With one bad row the whole table is left alone: her own window then still has every row
static const char *PrsRowBad(const PeRow *r)
{
    if (!r->id || r->id > 0x7FFFFFFF) return "no id";
    if (!r->label || !r->label[0] || !r->help) return "no words";
    if (r->kind == PRK_FOLDER) return NULL;
    if (r->kind != PRK_BAR && r->kind != PRK_SWITCH && r->kind != PRK_CHOICE && r->kind != PRK_PLAYAS) return "a kind this version does not know";
    if (r->when > 3) return "a moment this version does not know";
    if (!PrsNum(r->lo) || !PrsNum(r->hi) || !PrsNum(r->step) || !PrsNum(r->def)) return "a number that is none";
    if (r->kind == PRK_BAR) return r->hi > r->lo && r->step > 0.0f ? NULL : "a bar without a way";
    if (r->kind == PRK_SWITCH) return NULL;
    return r->words && r->nwords >= 2 && r->nwords <= PRS_WORDS ? NULL : "a choice without words";
}
static int PrsWords(const PeRow *r) { return r->kind == PRK_SWITCH ? 2 : r->kind == PRK_BAR || r->kind == PRK_FOLDER ? 0 : r->nwords; }
// what may be sent to her: never NaN, infinity, "Custom" (-1) or a word that does not exist. A bar is cut to its limits
static int PrsSend(const PeRow *r, float *v)
{
    if (!PrsNum(*v) || r->kind == PRK_FOLDER) return 0;
    if (r->kind == PRK_BAR) {
        if (*v == -1.0f && r->lo > -1.0f) return 0;
        *v = *v < r->lo ? r->lo : *v > r->hi ? r->hi : *v;
        return 1;
    }
    return *v > -0.01f && *v < (float)PrsWords(r) - 0.99f && fabsf(*v - floorf(*v + 0.5f)) <= 0.01f;
}
static float PrsBig(const PeRow *r)  // the step with a held key: about a sixth of the way
{
    const float n = floorf((r->hi - r->lo) / r->step / 6.0f + 0.5f);
    return r->kind != PRK_BAR ? 1.0f : r->step * (n < 1.0f ? 1.0f : n);
}

// ---- what her reason says about the row itself. "SH4 Refined has this setting" is asked first in her code of all that belongs to the row, but after
// the moment ("Not ready", a scene, a door). So a word of the moment proves nothing and what we knew stays; every other known word can only come when
// she has looked at that rule and it did not hold: then the row is hers again.
enum { PRR_FREE, PRR_OURS, PRR_HENRY, PRR_NEEDS, PRR_MOMENT, PRR_HIM };
static int PrsReason(const char *why)
{
    if (!why) return PRR_FREE;
    if (!strcmp(why, "SH4 Refined has this setting")) return PRR_OURS;
    if (!strcmp(why, "Only while you play Eileen")) return PRR_HENRY;
    if (!strcmp(why, "Needs Companion Eileen")) return PRR_HIM;  // v3.108.0 COMPANION: Henry walks with her (her v1.55.0)
    if (!strncmp(why, "Needs ", 6)) return PRR_NEEDS;
    return PRR_MOMENT;                          // also every word this version does not know
}
enum { PRS_OURS = 1, PRS_HENRY = 2, PRS_HIM = 4 };  // a row's state: the setting is ours already | grey because Henry is played | because he is her companion
static int PrsState(int was, int reason) { return reason == PRR_MOMENT ? was : reason == PRR_OURS ? PRS_OURS : reason == PRR_HENRY ? PRS_HENRY : reason == PRR_HIM ? PRS_HIM : 0; }

// ---- where a row stands. Her own proposal (head) first; a row she proposed no place for stands by its page of her menu, so none is left out: with
// takes = 1 a row we do not show cannot be reached at all
enum { PRG_PLAYAS, PRG_LOOK, PRG_PLAY, PRG_SIDE, PRG_SCENES, PRG_HUD, PRG_COLOURS, PRG_R302, PRG_CUTS, PRG_N };  // the order on the tab; CUTS: tab Settings
static int PrsGroup(const PeRow *r)
{
    static const BYTE kHead[7] = { 0, PRG_PLAYAS, PRG_LOOK, PRG_PLAY, PRG_SIDE, PRG_SCENES, PRG_CUTS };
    static const BYTE kPage[11] = { PRG_LOOK, PRG_LOOK, PRG_HUD, PRG_PLAY, PRG_PLAY, PRG_PLAY, PRG_SIDE, PRG_SCENES, PRG_R302, PRG_PLAY, PRG_COLOURS };
    if (r->head >= 1 && r->head <= 6) return kHead[r->head];
    return r->page <= 10 ? kPage[r->page] : PRG_PLAY;
}
// v3.113.0 BUNDLE (the user, 2026-12-30: "Two curse meter settings in different areas"): what we have a row for on another tab stands beside that row, not
// on the tab Eileen: her ring's three rows above our Curse Meter (tab HUD), her slow healing under our Regeneration (tab Player). Her other HUD rows and
// Colours (shown only while the HUD is not ours) are the end of the tab HUD.
enum { PRB_EILEEN, PRB_SETTINGS, PRB_HUD, PRB_PLAYER, PRB_N };  // the tabs with a list of hers
enum { PRA_NONE, PRA_CURSE, PRA_REGEN };
static int PrsAnchor(DWORD id) { return id >= 307 && id <= 309 ? PRA_CURSE : id >= 502 && id <= 504 ? PRA_REGEN : PRA_NONE; }  // Curse/Meter, MeterX, MeterSize | Regen, RegenRate, RegenDelay
static int PrsTab(int group) { return group == PRG_CUTS ? PRB_SETTINGS : group == PRG_HUD || group == PRG_COLOURS ? PRB_HUD : PRB_EILEEN; }
static int PrsTabOf(const PeRow *r) { const int a = PrsAnchor(r->id); return a == PRA_CURSE ? PRB_HUD : a == PRA_REGEN ? PRB_PLAYER : PrsTab(PrsGroup(r)); }
// v3.115.0 X2: one = the window has the tab Eileen alone ([Menu] Enabled=0): every row of hers stands there then, each in its own group
static int PrsHere(int one, int tab, int group) { return one ? tab == PRB_EILEEN : PrsTab(group) == tab; }
static int PrsBeside(int one, DWORD id) { return !one && PrsAnchor(id) != PRA_NONE; }  // it stands beside a row of ours, not in its group
// SH4 Refined draws no health: whose gauge is there? From v1.58.0 on she has no health plus of her own (the row Style, 301, went with it): the game's.
// table: 1 = her rows are read, 0 = none (yet), -1 = refused. SH4PE_HudYield.knows cannot tell: with [HUD] HandOver=1 v1.57.0 names the plus as well
static int PrsOwnPlus(int table, int styleRow) { return table > 0 ? styleRow : 1; }
// v3.117.0 REGEN: 1 = her slow healing has gone over to us (her v1.60.0 on): her table is read (table > 0) and has no row Regen (502). No table, not yet, or
// refused: 0, as with a version that heals her itself
static int PrsRegenGone(int table, int row502) { return table > 0 && !row502; }
static const char *PrsLabel(DWORD id)           // her word would not say whose it is there; NULL = her own word
{
    return id == 502 ? "Eileen's Regen" : id == 503 ? "Her Regen Rate" : id == 504 ? "Her Regen Delay" : NULL;
}

// v3.119.0 (the user: "Remove Mute Henry rows since we have Eileen's voiceover installed now"): Mute Henry and Henry Line Volume, which only works with it, are
// shown nowhere. The table stays taken as a whole: these two are in her ini only
enum { PRS_MUTE = 806, PRS_MUTELEVEL = 807 };   // Cutscene/MuteHenryVoice, Cutscene/HenryLineVolume
static int PrsHidden(DWORD id) { return id == PRS_MUTE || id == PRS_MUTELEVEL; }

static int PrsHeadOf(int group)                 // the number of her own heading, 0 = ours
{
    return group == PRG_LOOK ? 2 : group == PRG_PLAY ? 3 : group == PRG_SIDE ? 4 : group == PRG_SCENES ? 5 : group == PRG_CUTS ? 6 : 0;
}

// ---- the doubles of the tab Eileen: two rows with one meaning. Hers works only while you play Eileen (as Henry it is grey), ours always, but hers
// has the last word then. So one of them stands there: hers while you play Eileen, ours while you play Henry. A setting of ours that is on when the page
// opens is shown beside hers: it must stay reachable.
// v3.108.0 COMPANION: while Henry walks with her, her Invulnerable does nothing for him and ours does: then ours stands there. Her other two stay (Her Weapon
// is grey: he carries only what she hands him; Never Cursed still counts, but
// v3.119.0: the user wants its row grey then: menurows.inc MrHerWhy).
enum { PRP_WEAPON, PRP_UNHURT, PRP_UNCURSED, PRP_N };
static const WORD kPrsPair[PRP_N] = { 702, 704, 706 };  // Ghost/CompanionWeapon, Ghost/Invulnerable, Ghost/LockCurse
static int PrsPairOf(DWORD id) { int i; for (i = 0; i < PRP_N; ++i) if (kPrsPair[i] == id) return i; return -1; }
enum { PRP_SEE_OURS = 1, PRP_SEE_HERS = 2 };
static int PrsPair(int pair, int shown, int state, int oursOn)
{
    if (!shown || (state & PRS_HENRY) || (pair == PRP_UNHURT && (state & PRS_HIM))) return PRP_SEE_OURS;
    return oursOn ? PRP_SEE_OURS | PRP_SEE_HERS : PRP_SEE_HERS;
}
#endif
