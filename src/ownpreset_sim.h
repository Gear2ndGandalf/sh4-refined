// v3.103.0 CH: the player's own five presets (Chances > Save Preset), the pure rules (no Windows calls): the scope of such a file, its check,
// its shown name, its text, and the lines of the Save Preset row. The Windows side is ownpreset.inc; test\ownpreset_test.c runs both.
// The file SH4Refined\presets\My Preset N.ini is a preset / settings.ini text (preset_sim.h PsParse). It holds what a built-in preset sets
// (5 [Gameplay] keys, the three share lists, the drop table), the rarity allocation, Fine Tune's hand-set chances and the eight switches of
// the Randomizer page (chances_sim.h kCnRzKey). Any other key in such a file is left out (logged), so a file passed on never moves the
// picture, the sound or the camera.
#ifndef OWNPRESET_SIM_H
#define OWNPRESET_SIM_H
#include "preset_sim.h"
#define OPS_N 5
#define OPS_NAME_MAX 13  // the value column's limit (gen_ol_words.py MAX V)
#define OPS_WORDS 13
enum { OPS_EMPTY, OPS_OK, OPS_BAD };
// the word keys: section, key, the shipped default (what a missing or refused value counts as)
static const char *const kOpsWord[OPS_WORDS][3] = {
    { "Gameplay", "SupplyDrops", "Normal" }, { "Gameplay", "EnemyCopies", "Off" }, { "Gameplay", "EnemyRevive", "By World" },
    { "Gameplay", "EnemyFollow", "Monsters + Victims" }, { "Gameplay", "EnemyPursuit", "Normal" },
    { "Randomizer", "Items", "Off" }, { "Randomizer", "IncludeRoom", "Off" }, { "Randomizer", "Enemies", "Off" }, { "Randomizer", "SpawnSite", "Off" },
    { "Randomizer", "Reroll", "Off" }, { "Randomizer", "OneWeaponWeapons", "Off" }, { "Randomizer", "WeaponLimits", "Off" }, { "Randomizer", "StoryGhosts", "0" } };
static const char *const kOpsSect[5] = { "RandomizerItems", "RandomizerEnemies", "SupplyWeights", "DropTable", "DropRarity" };
static const char *OpsWordDef(int pk)  // the default of a word key, NULL = not one of them
{
    int i;
    for (i = 0; i < OPS_WORDS; ++i)
        if (!PsICmp(kPkKeys[pk].sect, kOpsWord[i][0]) && !PsICmp(kPkKeys[pk].key, kOpsWord[i][1])) return kOpsWord[i][2];
    return NULL;
}
static int OpsScope(int pk)  // 1 = a key such a preset holds
{
    int i;
    if (pk < 0 || pk >= PK_N) return 0;
    for (i = 0; i < 5; ++i)
        if (!PsICmp(kPkKeys[pk].sect, kOpsSect[i])) return 1;
    return OpsWordDef(pk) != NULL;
}
static void OpsFilter(PsFile *f, PsSkipFn onSkip, void *ctx)  // the keys outside the scope go; the file sets its words exactly (PsFile.exact)
{
    int i, n = 0;
    for (i = 0; i < f->n; ++i) {
        if (OpsScope(f->e[i].pk)) {
            if (n != i) f->e[n] = f->e[i];
            ++n;
        } else {
            PsSkip(f, onSkip, ctx, PK_SKIP_SCOPE, kPkKeys[f->e[i].pk].sect, kPkKeys[f->e[i].pk].key);
        }
    }
    f->n = n;
    f->exact = 1;
}
// a file the game saved says "Ends=1" in [Preset] and closes with [PresetEnd]: one cut short on its way is known by that. A file without the
// line (written by a person, a pack's settings.ini) needs no end.
static int OpsEndOk(const char *text, size_t len)
{
    size_t pos = 0;
    char line[PS_LINE_BUF], sect[64] = "", *key, *val;
    int want = 0, end = 0;
    while (PsNextLine(text, len, &pos, line, sizeof line)) {
        const int kind = PsClassify(line, sect, sizeof sect, &key, &val);
        if (kind == 1) end |= !PsICmp(sect, "PresetEnd");
        else if (kind == 2 && !PsICmp(sect, "Preset") && !PsICmp(key, "Ends")) want = !strcmp(val, "1");
    }
    return !want || end;
}
static int OpsCheck(const char *text, size_t len, PsFile *pf)  // 1 = a preset that can be loaded (pf = its keys)
{
    PsFileInit(pf);
    if (!text || !len || len >= PS_FILE_MAX || memchr(text, 0, len)) return 0;  // (a NUL: not a text, or UTF-16)
    PsParse(text, len, pf, NULL, NULL);
    OpsFilter(pf, NULL, NULL);
    pf->skipped = 0;
    return pf->n + pf->fineN > 0 && OpsEndOk(text, len);
}
// [Preset] Name=: letters, digits, space, "." and "-" (what the menu's and the table's fonts both have), other characters dropped, cut to
// OPS_NAME_MAX. Returns its length; 0 = no name (the slot's own "My Preset N" is shown).
static int OpsNameTakes(const char *name, size_t n, unsigned c)  // v3.106.0 CHP: 1 = c may stand behind the n characters of name (the file's reader and the typing ask it)
{
    return n < OPS_NAME_MAX && ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '.' || c == '-' || (c == ' ' && n && name[n - 1] != ' '));
}
static int OpsName(const char *text, size_t len, char *out, size_t cap)
{
    size_t pos = 0, n = 0;
    char line[PS_LINE_BUF], sect[64] = "", *key, *val;
    if (!cap) return 0;
    out[0] = 0;
    if (!text) return 0;
    if (len >= 3 && (unsigned char)text[0] == 0xEF && (unsigned char)text[1] == 0xBB && (unsigned char)text[2] == 0xBF) pos = 3;
    while (PsNextLine(text, len, &pos, line, sizeof line)) {
        if (PsClassify(line, sect, sizeof sect, &key, &val) != 2 || PsICmp(sect, "Preset") || PsICmp(key, "Name")) continue;
        for (; *val && n < OPS_NAME_MAX && n + 1 < cap; ++val) {
            if (OpsNameTakes(out, n, (unsigned char)*val)) out[n++] = *val;
        }
        while (n && out[n - 1] == ' ') --n;
        out[n] = 0;
        break;
    }
    return (int)n;
}
// v3.106.0 CHP: the text with another [Preset] Name ("" = none): only the value behind the Name= that OpsName reads changes. A text without that line gets
// it as the first line of [Preset]; one without the section gets both at its end. Returns the length, -1 = no room.
static int OpsRename(const char *text, size_t len, const char *name, char *out, size_t cap)
{
    size_t pos = 0, at = 0, end = 0, n = 0, k;
    char line[PS_LINE_BUF], sect[64] = "", add[OPS_NAME_MAX + 32], *key, *val;
    int have = 0;  // 1 [Preset] is there (at = behind its line), 2 its Name= (at .. end = the value)
    if (len >= 3 && (unsigned char)text[0] == 0xEF && (unsigned char)text[1] == 0xBB && (unsigned char)text[2] == 0xBF) pos = 3;
    while (have < 2) {
        const size_t from = pos;
        int kind;
        if (!PsNextLine(text, len, &pos, line, sizeof line)) break;
        kind = PsClassify(line, sect, sizeof sect, &key, &val);
        if (kind == 1 && !have && !PsICmp(sect, "Preset")) have = 1, at = end = pos;
        if (kind != 2 || PsICmp(sect, "Preset") || PsICmp(key, "Name")) continue;
        for (have = 2, at = from; text[at] != '='; ++at) {}
        for (++at, end = pos; end > at && (text[end - 1] == '\n' || text[end - 1] == '\r' || PsIsBlank(text[end - 1])); --end) {}
        while (at < end && PsIsBlank(text[at])) ++at;
    }
    if (have == 2) _snprintf_s(add, sizeof add, _TRUNCATE, "%s", name);
    else if (!name[0]) add[0] = 0, at = end = len;
    else {
        const char *nl;
        int cut;  // the line before has no end of its own
        if (!have) at = end = len;
        nl = at >= 2 && text[at - 1] == '\n' && text[at - 2] != '\r' ? "\n" : "\r\n", cut = at > 0 && text[at - 1] != '\n';
        _snprintf_s(add, sizeof add, _TRUNCATE, "%s%s%sName=%s%s", cut ? nl : "", have ? "" : "[Preset]", have ? "" : nl, name, nl);
    }
    k = strlen(add);
    if (at + k + (len - end) >= cap) return -1;
    memcpy(out, text, at), n = at;
    memcpy(out + n, add, k), n += k;
    memcpy(out + n, text + end, len - end), n += len - end;
    out[n] = 0;
    return (int)n;
}
// ---------------------------------------------------------------- v3.106.0 CHP: typing a name (the Save Preset row; chances.inc gives it the window's key messages)
typedef struct { int on, slot, n, fresh; char s[OPS_NAME_MAX + 1]; } OpsEdit;  // fresh = the slot's own "My Preset N" stands there: the first letter takes its place
enum { OPE_NONE, OPE_TYPED, OPE_REFUSED, OPE_KEEP, OPE_LEAVE };
static void OpsEditStart(OpsEdit *e, int slot, const char *name, const char *own)
{
    memset(e, 0, sizeof *e);
    e->on = 1, e->slot = slot, e->fresh = !name[0];
    _snprintf_s(e->s, sizeof e->s, _TRUNCATE, "%s", name[0] ? name : own);
    e->n = (int)strlen(e->s);
}
static int OpsEditChar(OpsEdit *e, unsigned c)  // WM_CHAR: a character of the player's own keyboard layout
{
    if (!e->on || c < 0x20 || c == 0x7F) return OPE_NONE;  // (Enter, Esc and Backspace come as keys; Ctrl + a letter is nothing)
    if (!OpsNameTakes(e->s, e->fresh ? 0 : (size_t)e->n, c)) return OPE_REFUSED;
    if (e->fresh) e->fresh = 0, e->n = 0;
    e->s[e->n++] = (char)c, e->s[e->n] = 0;
    return OPE_TYPED;
}
static int OpsEditKey(OpsEdit *e, unsigned vk, int repeat)  // WM_KEYDOWN; a held Enter or Esc from before is no answer
{
    if (!e->on) return OPE_NONE;
    if (vk == 0x08) {
        if (!e->n) return repeat ? OPE_NONE : OPE_REFUSED;
        e->s[--e->n] = 0, e->fresh = 0;
        return OPE_TYPED;
    }
    if (repeat || (vk != 0x0D && vk != 0x1B)) return OPE_NONE;
    while (e->n && e->s[e->n - 1] == ' ') e->s[--e->n] = 0;
    return vk == 0x0D ? OPE_KEEP : OPE_LEAVE;
}
static const char *OpsEditName(const OpsEdit *e, const char *own) { return strcmp(e->s, own) ? e->s : ""; }  // what the file gets ("My Preset N" itself = no name)
// the file's text. val[k] per kPkKeys index (NULL = the key is not written; every value was checked: one the parser would refuse makes the
// save fail), fine = "Enemy.Item=value\0 ... \0" (NULL = none), name = the kept [Preset] Name or "". -1 = no text.
static int OpsText(const char *const *val, const char *fine, const char *name, char *out, size_t cap)
{
    size_t pos = 0;
    int k;
    const char *last = NULL;
    if (!val || !out || !cap) return -1;
    out[0] = 0;
    if (!PsAppend(out, cap, &pos, "; SH4 Refined: a preset of your own (Gameplay > Randomizer > Chances > Save Preset).\r\n"
                                  "; To pass it on, copy this file to SH4Refined\\presets as My Preset 1.ini .. My Preset 5.ini. Name= is the name the game shows.\r\n[Preset]\r\n")) return -1;
    if (name && name[0] && (!PsAppend(out, cap, &pos, "Name=") || !PsAppend(out, cap, &pos, name) || !PsAppend(out, cap, &pos, "\r\n"))) return -1;
    if (!PsAppend(out, cap, &pos, "Ends=1\r\n[DropFine]\r\n")) return -1;
    for (; fine && *fine; fine += strlen(fine) + 1)
        if (!PsAppend(out, cap, &pos, fine) || !PsAppend(out, cap, &pos, "\r\n")) return -1;
    if (!PsAppend(out, cap, &pos, "[DropRarity]\r\n")) return -1;  // always there: it replaces the whole allocation (preset_sim.h D4)
    for (k = 0; k < PK_N; ++k)
        if (val[k] && !PsICmp(kPkKeys[k].sect, "DropRarity")) {
            if (PsKeyCheck(kPkKeys[k].sect, kPkKeys[k].key, val[k], NULL) != PK_OK) return -1;
            if (!PsAppend(out, cap, &pos, kPkKeys[k].key) || !PsAppend(out, cap, &pos, "=") || !PsAppend(out, cap, &pos, val[k]) || !PsAppend(out, cap, &pos, "\r\n")) return -1;
        }
    for (k = 0; k < PK_N; ++k) {
        if (!val[k] || !PsICmp(kPkKeys[k].sect, "DropRarity")) continue;
        if (!OpsScope(k) || PsKeyCheck(kPkKeys[k].sect, kPkKeys[k].key, val[k], NULL) != PK_OK) return -1;
        if (!last || PsICmp(last, kPkKeys[k].sect)) {
            if (!PsAppend(out, cap, &pos, "[") || !PsAppend(out, cap, &pos, kPkKeys[k].sect) || !PsAppend(out, cap, &pos, "]\r\n")) return -1;
            last = kPkKeys[k].sect;
        }
        if (!PsAppend(out, cap, &pos, kPkKeys[k].key) || !PsAppend(out, cap, &pos, "=") || !PsAppend(out, cap, &pos, val[k]) || !PsAppend(out, cap, &pos, "\r\n")) return -1;
    }
    if (!PsAppend(out, cap, &pos, "[PresetEnd]\r\n")) return -1;
    return (int)pos;
}
// 1 = the text reads back as exactly these values and cells (asked before anything on the disk is touched)
static int OpsProve(const char *text, size_t len, const char *const *val, const char *fine, PsFile *pf)
{
    int i, k, n = 0;
    size_t fl = 0;
    if (!OpsCheck(text, len, pf) || !pf->dropSeen || !pf->rarSeen) return 0;
    for (k = 0; k < PK_N; ++k) n += val[k] != NULL;
    if (n != pf->n) return 0;
    for (i = 0; i < pf->n; ++i)
        if (!val[pf->e[i].pk] || strcmp(val[pf->e[i].pk], pf->e[i].value)) return 0;
    while (fine && fine[fl]) fl += strlen(fine + fl) + 1;
    return fl == (size_t)pf->fineLen && (!fl || !memcmp(fine, pf->fine, fl));
}
// the Save Preset row's line: what the slot holds (52 characters at most). v3.106.0 CHP: f2 = it can be renamed; name = its own name or ""
static void OpsSlotLine(int state, const char *name, int f2, int y, int mo, int d, int h, int mi, char *b, size_t n)
{
    static const char *const kMon[12] = { "Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec" };
    const int m = mo >= 1 && mo <= 12 ? mo - 1 : 0;
    if (state == OPS_EMPTY) _snprintf_s(b, n, _TRUNCATE, "Empty. Enter saves what is set now.");
    else if (state == OPS_BAD) _snprintf_s(b, n, _TRUNCATE, "This file can't be read. Enter replaces it.");
    else if (f2 && name[0]) _snprintf_s(b, n, _TRUNCATE, "%s: saved %s %d, %d. F2: rename.", name, kMon[m], d, y);  // (words_sim.h: six marks at most)
    else if (f2) _snprintf_s(b, n, _TRUNCATE, "Saved %s %d, %d, %d:%02d %s. F2: rename.", kMon[m], d, y, h % 12 ? h % 12 : 12, mi, h < 12 ? "AM" : "PM");
    else _snprintf_s(b, n, _TRUNCATE, "Saved %s %d, %d, %d:%02d %s. Enter replaces it.", kMon[m], d, y, h % 12 ? h % 12 : 12, mi, h < 12 ? "AM" : "PM");
}
// ---------------------------------------------------------------- the Preset row's list: 0 .. nBuilt - 1 the built-in ones, nBuilt + k = slot k,
// there only while its file exists (mask bit k; one that cannot be read counts as there)
static int OpsListOk(int id, int nBuilt, unsigned mask) { return id >= 0 && (id < nBuilt || (id < nBuilt + OPS_N && (mask >> (id - nBuilt) & 1u))); }
static int OpsListStep(int id, int dir, int nBuilt, unsigned mask)
{
    const int n = nBuilt + OPS_N;
    int k;
    if (id < 0 || id >= n) id = 0;
    for (k = 0; k < n; ++k) {
        id = (id + (dir < 0 ? n - 1 : 1)) % n;
        if (OpsListOk(id, nBuilt, mask)) return id;
    }
    return 0;
}
#endif
