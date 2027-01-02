// v3.73.0 U4: native test of src\preset_sim.h, the pure rules of the presets (P4): the file-name rule, the whitelist check
// of a key and a value, the parser, the undo file, the save text, the free "My preset N", the help line.
// Two builds of this one file (test\build_preset_test.cmd): the default runs every case over a small fixture table
// (PK_FIXTURE), -DPS_GEN runs the table-independent cases and the table checks over the generated src\preset_keys.h.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifndef PS_GEN
#define PK_FIXTURE
typedef struct { const char *sect, *key; unsigned char rule, live; const char *words; double lo, hi; } PkKey;
enum { PKV_ENUM, PKV_INT, PKV_DEC, PKV_WEIGHT, PKV_DROPROW };
enum { PK_NEXT_START, PK_LIVE };
#define PK_N 6
static const PkKey kPkKeys[PK_N] = {
    { "Camera", "Distance", PKV_INT, PK_NEXT_START, 0, 0, 1000 },
    { "Camera", "TurnSpeed", PKV_DEC, PK_NEXT_START, 0, 0.02, 0.3 },
    { "Gameplay", "MoveSpeed", PKV_ENUM, PK_LIVE, "|Normal|x1.25|x1.5|x2|", 0, 0 },
    { "Gameplay", "Unbreakable", PKV_ENUM, PK_NEXT_START, "|Off|On|", 0, 0 },
    { "RandomizerItems", "Hammer", PKV_WEIGHT, PK_LIVE, 0, 0, 0 },
    { "Window", "FOV", PKV_ENUM, PK_NEXT_START, "|Default|60|90|", 0, 0 },
};
#endif
#include "../src/preset_sim.h"

static int g_checks, g_fails;
#define CHECK(c, ...)                                                                                                  \
    do {                                                                                                               \
        ++g_checks;                                                                                                    \
        if (!(c)) {                                                                                                    \
            ++g_fails;                                                                                                 \
            printf("FAIL line %d: ", __LINE__);                                                                        \
            printf(__VA_ARGS__);                                                                                       \
            printf("\n");                                                                                              \
        }                                                                                                              \
    } while (0)

static int Find(const char *sect, const char *key)
{
    int i;
    for (i = 0; i < PK_N; ++i)
        if (!_stricmp(kPkKeys[i].sect, sect) && !_stricmp(kPkKeys[i].key, key)) return i;
    return -1;
}
static int Chk(const char *s, const char *k, const char *v)
{
    int pk = -1;
    return PsKeyCheck(s, k, v, &pk);
}
typedef struct { int n, why[32]; char key[32][40]; } Skips;
static void OnSkip(void *ctx, int why, const char *sect, const char *key)
{
    Skips *s = (Skips *)ctx;
    (void)sect;
    if (s->n < 32) {
        s->why[s->n] = why;
        sprintf_s(s->key[s->n], sizeof s->key[0], "%s", key);
    }
    ++s->n;
}
static int Parse(const char *t, PsFile *f, Skips *s)
{
    memset(s, 0, sizeof *s);
    return PsParse(t, strlen(t), f, OnSkip, s);
}
static const char *ValOf(const PsFile *f, int pk)
{
    int i;
    for (i = 0; i < f->n; ++i)
        if (f->e[i].pk == pk) return f->e[i].value;
    return NULL;
}

// ---------------------------------------------------------------- stems
static void TestStem(void)
{
    char stem[64], big[80];
    CHECK(PsStemOk("My preset 1.ini", stem, sizeof stem) && !strcmp(stem, "My preset 1"), "ok, stem '%s'", stem);
    CHECK(PsStemOk("UPPER.INI", stem, sizeof stem) && !strcmp(stem, "UPPER"), "upper-case extension");
    CHECK(!PsStemOk(".ini", stem, sizeof stem), "empty stem");
    memset(big, 'a', 49);
    strcpy_s(big + 49, 8, ".ini");
    CHECK(!PsStemOk(big, stem, sizeof stem), "49-byte stem");
    memset(big, 'a', 48);
    strcpy_s(big + 48, 8, ".ini");
    CHECK(PsStemOk(big, stem, sizeof stem) && strlen(stem) == 48, "48-byte stem");
    CHECK(!PsStemOk("a=b.ini", stem, sizeof stem), "'='");
    CHECK(!PsStemOk(" x.ini", stem, sizeof stem), "leading blank");
    CHECK(!PsStemOk("x .ini", stem, sizeof stem), "trailing blank");
    CHECK(!PsStemOk("x..ini", stem, sizeof stem), "trailing dot");
    CHECK(!PsStemOk(".x.ini", stem, sizeof stem), "leading dot");
    CHECK(!PsStemOk("x.txt", stem, sizeof stem), "not .ini");
    CHECK(!PsStemOk("ini", stem, sizeof stem), "no extension");
    CHECK(!PsStemOk("caf\xC3\xA9.ini", stem, sizeof stem), "a UTF-8 name");
    CHECK(!PsStemOk("a;b.ini", stem, sizeof stem) && !PsStemOk("a#b.ini", stem, sizeof stem) && !PsStemOk("a[b.ini", stem, sizeof stem) &&
              !PsStemOk("a]b.ini", stem, sizeof stem) && !PsStemOk("a<b.ini", stem, sizeof stem) && !PsStemOk("a|b.ini", stem, sizeof stem) &&
              !PsStemOk("a?b.ini", stem, sizeof stem) && !PsStemOk("a*b.ini", stem, sizeof stem) && !PsStemOk("a:b.ini", stem, sizeof stem) &&
              !PsStemOk("a\"b.ini", stem, sizeof stem) && !PsStemOk("a/b.ini", stem, sizeof stem) && !PsStemOk("a\\b.ini", stem, sizeof stem),
          "each bad byte");
    CHECK(PsStemOk("a b.v2.ini", NULL, 0), "inner blank and dot, no stem buffer");
}

// ---------------------------------------------------------------- key / value rules
static void TestKeyRules(void)
{
    const PkKey *k;
    char v64[80];
    CHECK(Chk("Custom", "Enabled", "1") == PK_SKIP_DENIED && Chk("custom", "Anything", "x") == PK_SKIP_DENIED, "[Custom] denied");
    CHECK(Chk("Textures", "Folder", "x") == PK_SKIP_DENIED, "[Textures] Folder denied");
    CHECK(Chk("Window", "MonitorPath", "x") == PK_SKIP_DENIED && Chk("window", "monitor", "1") == PK_SKIP_DENIED &&
              Chk("Window", "MonitorName", "x") == PK_SKIP_DENIED, "[Window] Monitor* denied");
    CHECK(Chk("Sound", "Device", "x") == PK_SKIP_DENIED && Chk("Sound", "DeviceName", "x") == PK_SKIP_DENIED, "[Sound] Device* denied");
    CHECK(Chk("Interface", "TitleMenu", "Stock") == PK_SKIP_DENIED && Chk("interface", "titlemenu", "Full") == PK_SKIP_DENIED && Chk("Interface", "TitleWord", "1") != PK_SKIP_DENIED, "[Interface] TitleMenu denied (v3.112.0)");
    CHECK(Chk("Gameplay", "EileenRegen", "1") == PK_SKIP_DENIED && Find("Gameplay", "EileenRegen") < 0, "[Gameplay] EileenRegen denied, not in the table (v3.117.0)");
    CHECK(Chk("NoSuchSection", "Key", "1") == PK_SKIP_SECTION, "unknown section");
    CHECK(Chk("Gameplay", "NoSuchKey", "1") == PK_SKIP_KEY || Chk("Camera", "NoSuchKey", "1") == PK_SKIP_KEY, "unknown key");
    CHECK(Chk("Preset", "Name", "x") == PK_RESERVED, "[Preset] reserved");
    memset(v64, 'x', 64);
    v64[64] = 0;
    CHECK(PsValueOk(&kPkKeys[0], "1") >= 0, "api");
    if (PK_N > 0 && Find("Gameplay", "MoveSpeed") >= 0) {
        const int i = Find("Gameplay", "MoveSpeed");
        CHECK(Chk("Gameplay", "MoveSpeed", "NORMAL") == PK_OK, "enum word in another case");
        CHECK(Chk("gameplay", "movespeed", "X1.25") == PK_OK, "section and key case ignored");
        CHECK(Chk("Gameplay", "MoveSpeed", "2") == PK_OK && Chk("Gameplay", "MoveSpeed", "-1") == PK_OK, "enum: a plain integer");
        CHECK(Chk("Gameplay", "MoveSpeed", "1234567") == PK_SKIP_VALUE, "enum: 7 digits");
        CHECK(Chk("Gameplay", "MoveSpeed", "fast") == PK_SKIP_VALUE && Chk("Gameplay", "MoveSpeed", "") == PK_SKIP_VALUE, "enum: another word, empty");
        CHECK(Chk("Gameplay", "MoveSpeed", v64) == PK_SKIP_LONG, "64-byte value");
        CHECK(Chk("Gameplay", "MoveSpeed", "Nor\tmal") == PK_SKIP_VALUE, "a tab in a value");
        CHECK(Chk("Gameplay", "MoveSpeed", "Nor\xC3\xA9") == PK_SKIP_VALUE, "a byte over 0x7E");
        CHECK(PsValueOk(&kPkKeys[i], "Normal") && !PsValueOk(&kPkKeys[i], "Norm"), "a prefix is not the word");
    }
    if ((k = Find("Camera", "Distance") >= 0 ? &kPkKeys[Find("Camera", "Distance")] : NULL) != NULL) {
        CHECK(k->rule == PKV_INT, "Distance is INT");
        CHECK(PsValueOk(k, "0") && PsValueOk(k, "800"), "int: lo, inside");
        CHECK(!PsValueOk(k, "-1"), "int: below");
#ifdef PS_GEN  // v3.75 B1-03: the generated table has the ini's own range, 0 to 2000
        CHECK(PsValueOk(k, "2000") && !PsValueOk(k, "2001"), "int: hi, above (the ini's range)");
#else
        CHECK(PsValueOk(k, "1000") && !PsValueOk(k, "1001"), "int: hi, above");
#endif
        CHECK(!PsValueOk(k, "1.5") && !PsValueOk(k, "abc") && !PsValueOk(k, ""), "int: 1.5, word, empty");
        CHECK(Chk("Camera", "Distance", "1.5") == PK_SKIP_VALUE, "1.5 for an INT -> VALUE");
    }
    if (Find("Camera", "TurnSpeed") >= 0) {
        const PkKey *d = &kPkKeys[Find("Camera", "TurnSpeed")];
        CHECK(PsValueOk(d, "0.02") && PsValueOk(d, "0.1"), "dec: lo, inside");
        CHECK(!PsValueOk(d, "x") && !PsValueOk(d, "0."), "dec: junk");
#ifdef PS_GEN  // v3.75 B1-03: the ini's own range, 0 to 1
        CHECK(PsValueOk(d, "1") && PsValueOk(d, "0.30") && !PsValueOk(d, "1.01") && !PsValueOk(d, "-0.1"), "dec: hi, above (the ini's range)");
#else
        CHECK(PsValueOk(d, "0.3") && PsValueOk(d, "0.30") && !PsValueOk(d, "0.01") && !PsValueOk(d, "0.31") && !PsValueOk(d, "1"), "dec: hi, below, above");
#endif
    }
    if (Find("RandomizerItems", "Hammer") >= 0) {
        CHECK(Chk("RandomizerItems", "Hammer", "12.5") == PK_OK && Chk("RandomizerItems", "Hammer", "0") == PK_OK, "weight 12.5");
        CHECK(Chk("RandomizerItems", "Hammer", "abc") == PK_SKIP_VALUE, "weight abc");
        CHECK(Chk("RandomizerItems", "Hammer", "99999999999") == PK_SKIP_VALUE, "weight past the cap");
    }
    CHECK(PsWhyText(PK_SKIP_KEY)[0] && PsWhyText(PK_SKIP_DENIED)[0] && PsWhyText(PK_SKIP_VALUE)[0] && PsWhyText(PK_SKIP_LONG)[0] &&
              PsWhyText(PK_SKIP_DUP)[0] && PsWhyText(PK_SKIP_SECTION)[0], "a text for each reason");
    CHECK(strstr(PsWhyText(PK_SKIP_DENIED), "never in a preset") != NULL, "denied text");
}

// ---------------------------------------------------------------- parse
static void TestParse(void)
{
    PsFile f;
    Skips s;
    int n;
    n = Parse("\xEF\xBB\xBF; comment\r\n# note\r\n[Preset]\r\nDescription=Hard mode\r\nAuthor=Someone\r\nName=x\r\nFoo=bar\r\n"
              "[Gameplay]\r\nMoveSpeed = x2 \r\n[Camera]\r\nDistance=500\n", &f, &s);
    CHECK(n == 2 && f.skipped == 0 && s.n == 0, "BOM, CRLF, comments, [Preset]: n %d skipped %d reported %d", n, f.skipped, s.n);
    CHECK(!strcmp(f.desc, "Hard mode") && !strcmp(f.author, "Someone"), "description / author read");
    CHECK(Find("Gameplay", "MoveSpeed") < 0 || (ValOf(&f, Find("Gameplay", "MoveSpeed")) && !strcmp(ValOf(&f, Find("Gameplay", "MoveSpeed")), "x2")), "blanks around '='");
    n = Parse("MoveSpeed=x2\n[Gameplay]\nMoveSpeed=x2\nmovespeed=x1.5\n[GAMEPLAY]\nMOVESPEED=Normal\n", &f, &s);
    CHECK(s.n >= 1 && s.why[0] == PK_SKIP_SECTION, "a key before any section");
    if (Find("Gameplay", "MoveSpeed") >= 0) {
        CHECK(n == 1 && s.n == 3 && s.why[1] == PK_SKIP_DUP && s.why[2] == PK_SKIP_DUP && f.skipped == 3, "duplicates: n %d reported %d", n, s.n);
        CHECK(!strcmp(ValOf(&f, Find("Gameplay", "MoveSpeed")), "x2"), "the first counts");
    }
    n = Parse("[Gameplay]\nMoveSpeed=x2 ;x\nUnbreakable=On ;x\n", &f, &s);
    CHECK(f.n == 0 && s.n == 2 && s.why[0] == PK_SKIP_VALUE, "' ;x' stays in the value, then the rule judges it: n %d", n);
    if (Find("Gameplay", "MoveSpeed") >= 0) {
        char v[8] = "";
        n = Parse("[Gameplay]\nMoveSpeed=a;b\n", &f, &s);
        (void)v;
        CHECK(n == 0 && s.why[0] == PK_SKIP_VALUE, "';' inside a value is kept, judged");
    }
    Parse("[Custom]\nEnabled=1\n[Window]\nMonitorPath=x\n[Nope]\nA=1\n[Gameplay]\nNoKey=1\n[Gameplay]\nMoveSpeed=zzz\n", &f, &s);
    CHECK(s.n == 5 && s.why[0] == PK_SKIP_DENIED && s.why[1] == PK_SKIP_DENIED && s.why[2] == PK_SKIP_SECTION, "skips reported in order");
    CHECK(f.skipped == s.n, "skipped counts what is reported");
    n = Parse("", &f, &s);
    CHECK(n == 0 && f.n == 0 && s.n == 0, "empty file");
    n = Parse("; only a comment\r\n\r\n   \r\n", &f, &s);
    CHECK(n == 0, "blank lines");
    {
        char big[200];
        memset(big, 'y', 150);
        big[150] = 0;
        n = Parse("[Preset]\nDescription=", &f, &s);
        CHECK(f.desc[0] == 0, "an empty description");
        {
            char t[400];
            sprintf_s(t, sizeof t, "[Preset]\nDescription=%s\nAuthor=%s\n", big, big);
            Parse(t, &f, &s);
            CHECK(strlen(f.desc) == 127 && strlen(f.author) == 63, "description cut 127, author 63: %d %d", (int)strlen(f.desc), (int)strlen(f.author));
        }
    }
    {
        const char *t = "[Camera]\nDistance=5\0[Camera]\nDistance=6\n";  // a NUL inside: only len says where the text ends
        n = PsParse("[Camera]\nDistance=7", 19, &f, NULL, NULL);
        CHECK(n == (Find("Camera", "Distance") >= 0 ? 1 : 0), "no trailing newline, no callback");
        (void)t;
    }
}

// ---------------------------------------------------------------- undo
static void TestUndo(void)
{
    PsFile p, back;
    const char *cur[PK_N];
    char text[4096], stem[64];
    int missing[PK_N], nMiss, n, i, len;
    if (Find("Camera", "Distance") < 0 || Find("Gameplay", "MoveSpeed") < 0 || Find("Window", "FOV") < 0) return;
    {
        PsFile src;
        Skips s;
        Parse("[Camera]\nDistance=300\n[Gameplay]\nMoveSpeed=x2\nUnbreakable=On\n[Window]\nFOV=90\n", &src, &s);
        p = src;
    }
    CHECK(p.n == 4, "the preset has 4 keys: %d", p.n);
    for (i = 0; i < p.n; ++i) cur[i] = NULL;
    cur[0] = "800";   // Distance
    cur[1] = NULL;    // MoveSpeed absent
    cur[2] = "Off";   // Unbreakable
    cur[3] = NULL;    // FOV absent
    len = PsUndoText(&p, cur, "My preset 3", text, sizeof text);
    CHECK(len > 0 && (size_t)len == strlen(text), "undo text written: %d", len);
    CHECK(strstr(text, "[PresetUndo]\r\nPreset=My preset 3\r\n") != NULL && strstr(text, "[PresetUndoMissing]\r\n") != NULL, "undo headers");
    CHECK(strstr(text, "Gameplay.MoveSpeed=1\r\n") != NULL && strstr(text, "Window.FOV=1\r\n") != NULL, "missing lines");
    CHECK(strstr(text, "Camera]\r\nDistance=800\r\n") != NULL, "a present key's old value");
    CHECK(strstr(text, "\n\n") == NULL && strchr(text, '\n') != NULL && text[len - 1] == '\n' && text[len - 2] == '\r', "CRLF");
    n = PsUndoParse(text, strlen(text), &back, missing, &nMiss, stem, sizeof stem);
    CHECK(!strcmp(stem, "My preset 3"), "stem back: '%s'", stem);
    CHECK(n == 2 && back.n == 2, "the present values come back: %d", n);
    CHECK(ValOf(&back, Find("Camera", "Distance")) && !strcmp(ValOf(&back, Find("Camera", "Distance")), "800"), "Distance 800");
    CHECK(ValOf(&back, Find("Gameplay", "Unbreakable")) && !strcmp(ValOf(&back, Find("Gameplay", "Unbreakable")), "Off"), "Unbreakable Off");
    CHECK(nMiss == 2, "missing: %d", nMiss);
    {
        int a = 0, b = 0;
        for (i = 0; i < nMiss; ++i) {
            a |= missing[i] == Find("Gameplay", "MoveSpeed");
            b |= missing[i] == Find("Window", "FOV");
        }
        CHECK(a && b, "the keys that were absent are named");
    }
    CHECK(PsUndoText(&p, cur, "My preset 3", text, 40) == -1, "does not fit -> -1");
    cur[0] = "a\tb";
    CHECK(PsUndoText(&p, cur, "x", text, sizeof text) == -1, "a value that cannot be put back -> -1");
    // an undo text with a denied key, an unknown key, a bad value
    n = PsUndoParse("[PresetUndo]\r\nPreset=Z\r\n[Custom]\r\nEnabled=1\r\n[Camera]\r\nDistance=5\r\n[Gameplay]\r\nMoveSpeed=zzz\r\n"
                    "[PresetUndoMissing]\r\nWindow.MonitorPath=1\r\nNoSect.Key=1\r\nnodot=1\r\nCamera.Distance=1\r\n",
                    strlen("[PresetUndo]\r\nPreset=Z\r\n[Custom]\r\nEnabled=1\r\n[Camera]\r\nDistance=5\r\n[Gameplay]\r\nMoveSpeed=zzz\r\n"
                           "[PresetUndoMissing]\r\nWindow.MonitorPath=1\r\nNoSect.Key=1\r\nnodot=1\r\nCamera.Distance=1\r\n"),
                    &back, missing, &nMiss, stem, sizeof stem);
    CHECK(n == 2 && !strcmp(stem, "Z") && nMiss == 1 && missing[0] == Find("Camera", "Distance"), "denied / unknown lines skipped: n %d miss %d", n, nMiss);
    CHECK(ValOf(&back, Find("Gameplay", "MoveSpeed")) && !strcmp(ValOf(&back, Find("Gameplay", "MoveSpeed")), "zzz"),
          "an old value the whitelist would refuse comes back as it was");
    CHECK(ValOf(&back, Find("Custom", "Enabled")) == NULL, "a denied key never comes back");
    n = PsUndoParse("[PresetUndo]\r\nPreset=Z\r\n[Camera]\r\nDistance=0123456789012345678901234567890123456789012345678901234567890123\r\n",
                    strlen("[PresetUndo]\r\nPreset=Z\r\n[Camera]\r\nDistance=0123456789012345678901234567890123456789012345678901234567890123\r\n"),
                    &back, missing, &nMiss, stem, sizeof stem);
    CHECK(n == 0, "an old value of 64 bytes is not taken: %d", n);
    n = PsUndoParse("", 0, &back, missing, &nMiss, stem, sizeof stem);
    CHECK(n == 0 && nMiss == 0 && stem[0] == 0, "empty undo");
    // all present: no missing section
    for (i = 0; i < p.n; ++i) cur[i] = "1";
    cur[1] = "x1.5";
    cur[3] = "60";
    len = PsUndoText(&p, cur, "q", text, sizeof text);
    CHECK(len > 0 && strstr(text, "PresetUndoMissing") == NULL, "no missing section when nothing was absent");
}

// ---------------------------------------------------------------- save, free N, line
static void TestSave(void)
{
    const char *val[PK_N];
    char text[8192];
    PsFile f;
    Skips s;
    int i, len, n, want = 0;
    for (i = 0; i < PK_N; ++i) {
        static char store[PK_N][80];
        const PkKey *k = &kPkKeys[i];
        if (i % 7 == 3) {
            val[i] = NULL;
            continue;
        }
        if (k->rule == PKV_ENUM) {
            const char *w = k->words + 1;
            const char *e = strchr(w, '|');
            sprintf_s(store[i], sizeof store[i], "%.*s", (int)(e - w), w);
        } else if (k->rule == PKV_WEIGHT) {
            sprintf_s(store[i], sizeof store[i], "12.5");
        } else if (k->rule == PKV_DROPROW) {  // v3.78 DT378
            sprintf_s(store[i], sizeof store[i], "11.45, 0.5, 0.05");
        } else if (k->rule == PKV_INT) {
            sprintf_s(store[i], sizeof store[i], "%d", (int)k->lo);
        } else {
            sprintf_s(store[i], sizeof store[i], "%g", k->lo);
        }
        val[i] = store[i];
        ++want;
    }
    len = PsSaveText(val, text, sizeof text);
    CHECK(len > 0 && (size_t)len == strlen(text), "save text: %d", len);
    CHECK(!strncmp(text, "; SH4 Refined preset, saved in game\r\n", 37) && (unsigned char)text[0] != 0xEF, "header line, no BOM");
    CHECK(strstr(text, "[Preset]") == NULL, "no [Preset] section");
    for (i = 0; i < len; ++i)
        if (text[i] == '\n' && (i == 0 || text[i - 1] != '\r')) break;
    CHECK(i == len, "CRLF only");
    n = PsParse(text, strlen(text), &f, OnSkip, &s);
    CHECK(n == want, "every value comes back: %d of %d", n, want);
    for (i = 0; i < PK_N; ++i) {
        const char *b = ValOf(&f, i);
        CHECK((!val[i] && !b) || (val[i] && b && !strcmp(val[i], b)), "key %d [%s] %s round trip", i, kPkKeys[i].sect, kPkKeys[i].key);
    }
    {  // sections appear in table order, each once
        const char *p = text;
        int seen = 0, last = -1;
        char hdr[64];
        for (i = 0; i < PK_N; ++i) {
            if (!val[i]) continue;
            if (i > 0 && last >= 0 && !_stricmp(kPkKeys[last].sect, kPkKeys[i].sect)) continue;
            sprintf_s(hdr, sizeof hdr, "[%s]", kPkKeys[i].sect);
            p = strstr(p, hdr);
            if (!p) break;
            ++seen;
            last = i;
        }
        CHECK(p != NULL || seen == 0, "sections in table order");
    }
    CHECK(PsSaveText(val, text, 20) == -1, "does not fit -> -1");
    {
        const char *none[PK_N];
        for (i = 0; i < PK_N; ++i) none[i] = NULL;
        len = PsSaveText(none, text, sizeof text);
        CHECK(len == 37 && PsParse(text, (size_t)len, &f, NULL, NULL) == 0, "nothing present: the header only");
    }
}
static void TestFreeN(void)
{
    const char *none[1] = { 0 };
    const char *a[3] = { "My preset 1", "My preset 2", "My preset 4" };
    const char *b[1] = { "my PRESET 1" };
    const char *c[1] = { "My preset 07" };
    const char *all[99];
    char names[99][16];
    int i;
    CHECK(PsFreeN(none, 0) == 1, "none -> 1");
    CHECK(PsFreeN(a, 3) == 3, "1, 2, 4 -> 3");
    CHECK(PsFreeN(b, 1) == 2, "case ignored");
    CHECK(PsFreeN(c, 1) == 1, "'My preset 07' does not take 7 (or 1)");
    for (i = 0; i < 99; ++i) {
        sprintf_s(names[i], sizeof names[i], "My preset %d", i + 1);
        all[i] = names[i];
    }
    CHECK(PsFreeN(all, 99) == 0, "1..99 taken -> 0");
    all[10] = "other";  // frees 11
    CHECK(PsFreeN(all, 99) == 11, "11 freed");
    CHECK(PsFreeN(all, 0) == 1, "n 0");
}
static void TestLine(void)
{
    PsFile f;
    char out[64], stem40[48], big[160];
    int n;
    memset(&f, 0, sizeof f);
    n = PsLine(&f, "Easy", 0, NULL, out, sizeof out);
    CHECK(n == (int)strlen(out) && !strcmp(out, "Easy - yours"), "root 0: '%s'", out);
    PsLine(&f, "Easy", 1, NULL, out, sizeof out);
    CHECK(!strcmp(out, "Easy - custom\\presets"), "root 1: '%s'", out);
    PsLine(&f, "Easy", 2, "Pack One", out, sizeof out);
    CHECK(!strcmp(out, "Easy - Pack One"), "root pack: '%s'", out);
    strcpy_s(f.desc, sizeof f.desc, "Fewer enemies, more ammo.");
    PsLine(&f, "Easy", 0, NULL, out, sizeof out);
    CHECK(!strcmp(out, "Fewer enemies, more ammo."), "description, short stem: '%s'", out);
    PsLine(&f, "Exactly eighteen ch", 0, NULL, out, sizeof out);
    CHECK(!strcmp(out, "Exactly eighteen ch: Fewer enemies, more ammo.") || strlen(out) == 52, "19-byte stem is cut in the label");
    memset(stem40, 's', 40);
    stem40[40] = 0;
    PsLine(&f, stem40, 0, NULL, out, sizeof out);
    CHECK(!strncmp(out, stem40, 40) && !strncmp(out + 40, ": ", 2) && strlen(out) == 52, "40-byte stem first, cut to 52: '%s'", out);
    memset(big, 'd', 127);
    big[127] = 0;
    memcpy(f.desc, big, 128);
    PsLine(&f, "Easy", 0, NULL, out, sizeof out);
    CHECK(strlen(out) == 52, "long description cut to 52");
    f.desc[0] = 0;
    PsLine(&f, "Easy", 2, "A pack with a very long name that goes past the line limit for sure", out, sizeof out);
    CHECK(strlen(out) == 52 && !strncmp(out, "Easy - A pack", 13), "pack label cut to 52");
    n = PsLine(&f, "Easy", 0, NULL, out, 8);
    CHECK(n == 7 && out[7] == 0, "a small buffer is respected");
}

// ---------------------------------------------------------------- the table (both builds)
static void TestTable(void)
{
    int i, j, pk;
    CHECK(PK_N > 0, "PK_N > 0");
    for (i = 0; i < PK_N; ++i) {
        const PkKey *k = &kPkKeys[i];
        char buf[512];
        CHECK(PsKeyCheck(k->sect, k->key, NULL, &pk) == PK_OK && pk == i, "[%s] %s is found as itself", k->sect, k->key);
        CHECK(!PsDenied(k->sect, k->key), "[%s] %s is not a denied key", k->sect, k->key);
        CHECK(_stricmp(k->sect, "Custom") != 0 && _stricmp(k->sect, "Preset") != 0, "no [Custom] / [Preset] key");
        if (k->rule == PKV_ENUM) {
            const char *p = k->words;
            int words = 0;
            CHECK(p && p[0] == '|', "[%s] %s: ENUM words start with '|'", k->sect, k->key);
            while (p && *p) {
                const char *e;
                if (*p == '|') {
                    ++p;
                    continue;
                }
                e = strchr(p, '|');
                if (!e) e = p + strlen(p);
                sprintf_s(buf, sizeof buf, "%.*s", (int)(e - p), p);
                CHECK(PsValueOk(k, buf), "[%s] %s: its own word '%s' passes", k->sect, k->key, buf);
                CHECK(PsKeyCheck(k->sect, k->key, buf, NULL) == PK_OK, "[%s] %s: '%s' through PsKeyCheck", k->sect, k->key, buf);
                ++words;
                p = e;
            }
            CHECK(words >= 1, "[%s] %s: an ENUM has a word", k->sect, k->key);
        } else if (k->rule == PKV_INT || k->rule == PKV_DEC) {
            CHECK(k->lo <= k->hi, "[%s] %s: lo <= hi", k->sect, k->key);
            sprintf_s(buf, sizeof buf, k->rule == PKV_INT ? "%.0f" : "%g", k->lo);
            CHECK(PsValueOk(k, buf), "[%s] %s: lo passes", k->sect, k->key);
            sprintf_s(buf, sizeof buf, k->rule == PKV_INT ? "%.0f" : "%g", k->hi);
            CHECK(PsValueOk(k, buf), "[%s] %s: hi passes", k->sect, k->key);
        } else if (k->rule == PKV_DROPROW) {  // v3.78 DT378
            CHECK(!_stricmp(k->sect, "DropTable") && PsValueOk(k, "11.45, 0.5, 0.05") && !PsValueOk(k, "abc") && !PsValueOk(k, "1, 2"), "[%s] %s: a drop row", k->sect, k->key);
        } else {
            CHECK(k->rule == PKV_WEIGHT && PsValueOk(k, "12.5") && !PsValueOk(k, "abc"), "[%s] %s: a weight", k->sect, k->key);
        }
        for (j = i + 1; j < PK_N; ++j)
            CHECK(_stricmp(k->sect, kPkKeys[j].sect) || _stricmp(k->key, kPkKeys[j].key), "[%s] %s is listed once", k->sect, k->key);
    }
    {
        int ow = Find("Randomizer", "OneWeaponWeapons"), cnt = 0;
        for (i = 0; i < PK_N; ++i) cnt += !_stricmp(kPkKeys[i].sect, "Randomizer") && !_stricmp(kPkKeys[i].key, "OneWeaponWeapons");
        CHECK(ow < 0 || cnt == 1, "One Weapon Mode's key is present once");
#ifdef PS_GEN
        CHECK(ow >= 0 && cnt == 1, "One Weapon Mode's key is in the generated table");
        CHECK(Find("Randomizer", "WeaponLimits") >= 0, "Weapon Limits is in the generated table");
        CHECK(Find("Custom", "Enabled") < 0 && Find("Window", "Monitor") < 0 && Find("Sound", "Device") < 0 && Find("Textures", "Folder") < 0,
              "no denied key in the generated table");
        CHECK(Chk("Custom", "Enabled", "1") == PK_SKIP_DENIED && Chk("Window", "MonitorPath", "x") == PK_SKIP_DENIED &&
                  Chk("Textures", "Folder", "x") == PK_SKIP_DENIED && Chk("Sound", "DeviceName", "x") == PK_SKIP_DENIED, "denied keys through the table");
        CHECK(Chk("Gameplay", "MoveSpeed", "x1.5") == PK_OK && Chk("Camera", "Distance", "1.5") == PK_SKIP_VALUE, "real keys: MoveSpeed, Distance");
        CHECK(Chk("ScreenEffects", "LanternPass", "1") == PK_OK && Chk("ScreenEffects", "LanternPass", "0") == PK_OK && Chk("ScreenEffects", "LanternPass", "On") == PK_SKIP_VALUE && Chk("ScreenEffects", "Lantern", "Long") == PK_OK, "[ScreenEffects] LanternPass as Lantern (v3.112.0 LSH)");
        CHECK(Chk("ScreenEffects", "Lantern", "On") == PK_OK && Chk("ScreenEffects", "Lantern", "Short") == PK_OK && Chk("ScreenEffects", "Lantern", "torch") == PK_SKIP_VALUE &&
              Chk("ScreenEffects", "LanternRange", "2") == PK_OK && Chk("ScreenEffects", "LanternRange", "7.5") == PK_OK && Chk("ScreenEffects", "LanternRange", "12") == PK_OK && Chk("ScreenEffects", "LanternRange", "12.5") == PK_SKIP_VALUE &&
              Chk("ScreenEffects", "LanternBright", "25") == PK_OK && Chk("ScreenEffects", "LanternBright", "200") == PK_OK && Chk("ScreenEffects", "LanternBright", "205") == PK_SKIP_VALUE, "v4.7.0 BARS: the Lantern's three keys");
        CHECK(Chk("ScreenEffects", "DarkLevel", "45%") == PK_OK && Chk("ScreenEffects", "DarkLevel", "0%") == PK_OK && Chk("ScreenEffects", "DarkLevel", "100%") == PK_OK && Chk("ScreenEffects", "DarkLevel", "Pitch Black") == PK_OK && Chk("ScreenEffects", "DarkLevel", "Medium") == PK_OK && Chk("ScreenEffects", "DarkLevel", "105%") == PK_SKIP_VALUE, "v4.7.0 BARS: Darkness in percent and the old words");
        CHECK(Find("Interface", "TitleMenu") < 0 && Find("ScreenEffects", "LanternPass") >= 0, "Title Menu is not in the table, Lantern Shadows is (v3.112.0)");
        // v3.75 B1-02: a pack (or preset) cannot switch Save Banks or the log level
        CHECK(Chk("SaveBanks", "Enabled", "On") == PK_SKIP_DENIED && Chk("Log", "Level", "4") == PK_SKIP_DENIED &&
                  Find("SaveBanks", "Enabled") < 0 && Find("Log", "Level") < 0, "Save Banks and Log Level are denied, not in the table");
        // v3.75 D5-02: Curse Meter takes the ini's words  // v3.86 U6: Off / Always / With Curse, and the old Companion and On (= Always)
        CHECK(Chk("Gameplay", "CurseMeter", "Companion") == PK_OK && Chk("Gameplay", "CurseMeter", "Off") == PK_OK &&
                  Chk("Gameplay", "CurseMeter", "On") == PK_OK && Chk("Gameplay", "CurseMeter", "Always") == PK_OK &&
                  Chk("Gameplay", "CurseMeter", "With Curse") == PK_OK && Chk("Gameplay", "CurseMeter", "Player") == PK_SKIP_VALUE, "Curse Meter's words");
        // v3.86 U6: [HUD]: the rows' own words, and plain numbers for Size and Opacity; the hidden keys are not a preset's
        CHECK(Chk("HUD", "Style", "Glass") == PK_OK && Chk("HUD", "Style", "Stock") == PK_OK && Chk("HUD", "Style", "Original") == PK_SKIP_VALUE &&
                  Chk("HUD", "Size", "125 %") == PK_OK && Chk("HUD", "Size", "125") == PK_OK && Chk("HUD", "Size", "130 %") == PK_SKIP_VALUE &&
                  Chk("HUD", "Opacity", "10 %") == PK_OK && Chk("HUD", "BeltColours", "By Type") == PK_OK && Chk("HUD", "ColourRing", "Silver") == PK_OK &&
                  Find("HUD", "X") < 0 && Find("HUD", "Brightness") < 0 && Find("HUD", "ItemColour") < 0, "v3.86 U6: [HUD] in a preset");
        // v3.75 B1-03: the ini's own ranges (kIniKeys help), not the menu's
        CHECK(Chk("Camera", "Height", "500") == PK_OK && Chk("Camera", "Height", "601") == PK_SKIP_VALUE &&
                  Chk("Camera", "Distance", "1500") == PK_OK && Chk("Camera", "TiltDown", "-30") == PK_OK &&
                  Chk("Camera", "TurnSpeed", "0.5") == PK_OK && Chk("Room302", "WalkSpeed", "0.9") == PK_OK &&
                  Chk("Room302", "WalkSpeed", "Game") == PK_OK, "camera and walk ranges are the ini's");
#endif
    }
}

#ifdef PS_GEN
// v3.74 PACKS374 (PACKS374_SPEC.md Amendment A3): tools\preset_keys.txt (the package's whitelist) agrees with the table: every
// line that is not a # note or blank is "[Section] Key" of kPkKeys, in its order, all PK_N of them
static void TestKeysTxt(void)
{
    FILE *f = fopen("..\\tools\\preset_keys.txt", "rb");
    char line[256], want[256];
    int n = 0, bad = 0, notes = 0;
    CHECK(f != NULL, "tools/preset_keys.txt opens");
    if (!f) return;
    while (fgets(line, sizeof line, f)) {
        size_t l = strlen(line);
        while (l && (line[l - 1] == '\n' || line[l - 1] == '\r')) line[--l] = 0;
        if (!l) continue;
        if (line[0] == '#') {
            ++notes;
            continue;
        }
        if (n < PK_N) {
            sprintf_s(want, sizeof want, "[%s] %s", kPkKeys[n].sect, kPkKeys[n].key);
            if (strcmp(line, want) && ++bad <= 5) printf("preset_keys.txt line %d: \"%s\", the table: \"%s\"\n", n + 1, line, want);
        }
        ++n;
    }
    fclose(f);
    CHECK(n == PK_N && !bad && notes >= 1, "tools/preset_keys.txt: %d keys (table %d), %d differ, %d notes", n, PK_N, bad, notes);
}
#endif

// v3.78 DT378: [DropTable] rows are a key rule (PKV_DROPROW); [DropFine] is sparse: one whole-section rule (PsFile.dropSeen / fine)
static int FineHas(const PsFile *f, const char *line)
{
    const char *p;
    for (p = f->fine; *p; p += strlen(p) + 1)
        if (!strcmp(p, line)) return 1;
    return 0;
}
static void TestDropFine(void)
{
    static PsFile f, g;
    static const char kBoth[] = "[Preset]\r\nDescription=x\r\n[DropTable]\r\nHummer=11.45, 0.5, 0.05\r\n[DropFine]\r\nhummer.drink = 6\r\nWalter.Sword=2.5\r\n"
                                "Foo.Bar=1\r\nHummer.Pistol=3\r\nHummer.Drink=7\r\nHummer.Kit=abc\r\n";
    static const char kNone[] = "[Camera]\r\nDistance=500\r\n";
    static const char kEmpty[] = "[DropFine]\r\n; none\r\n";
    static const char kBadRow[] = "[DropTable]\r\nHummer=1,2\r\n";
    static const char kOldUndo[] = "[PresetUndo]\r\nPreset=x\r\n[Camera]\r\nDistance=500\r\n";
    static char buf[PS_FILE_MAX / 4];
    Skips sk;
    const char *cur[PK_N];
    int pk = 24, n, i;
    memset(&sk, 0, sizeof sk);
    n = PsParse(kBoth, sizeof kBoth - 1, &f, OnSkip, &sk);
#ifdef PS_GEN  // (the fixture table has no [DropTable] key: the generated one has the 26)
    CHECK(n == 1 && f.dropSeen && Find("DropTable", "Hummer") >= 0 && f.e[0].pk == Find("DropTable", "Hummer"), "[DropTable] Hummer is a key of the preset (n=%d)", n);
#else
    CHECK(f.dropSeen, "a [DropTable] / [DropFine] section is seen (n=%d)", n);
#endif
    CHECK(f.fineN == 3 && FineHas(&f, "Hummer.Drink=6") && FineHas(&f, "Walter.Sword=2.5") && FineHas(&f, "Hummer.Pistol=3") && !FineHas(&f, "Hummer.Drink=7"),
          "[DropFine]: three cells kept (canonical names, the first of a repeat counts; a Pistol cell is kept since v3.79 R3), %d", f.fineN);
    CHECK(sk.n >= 3, "[DropFine]: an unknown key, a repeat and a bad value are skipped (%d skipped)", sk.n);
#ifdef PS_GEN
    CHECK(PsKeyCheck("DropTable", "Hummer", "11.45, 0.5, 0.05", &pk) == PK_OK && PsKeyCheck("DropTable", "Hummer", "1, 2", &pk) == PK_SKIP_VALUE &&
              PsKeyCheck("DropTable", "Hummer", "101, 0, 0", &pk) == PK_SKIP_VALUE && PsKeyCheck("DropTable", "Hummer", "60, 50, 40", &pk) == PK_OK &&
              PsKeyCheck("DropTable", "Nobody", "1, 2, 3", &pk) == PK_SKIP_KEY,
          "the DropTable value rule: three numbers, 0 to 100 each (a sum over 100 loads, scaled)");
    for (i = 0, pk = 0; i < PK_N; ++i)
        if (!_stricmp(kPkKeys[i].sect, "DropTable")) ++pk;
    CHECK(pk == 26 && Find("DropTable", "Patient") >= 0 && Find("DropTable", "Wheelchair2") >= 0 && Find("DropTable", "Whitestool") >= 0, "the table lists the 26 [DropTable] keys (%d)", pk);
#endif
    PsParse(kNone, sizeof kNone - 1, &g, NULL, NULL);
    CHECK(!g.dropSeen && g.fineN == 0, "a file with neither section leaves [DropFine] alone");
    PsParse(kEmpty, sizeof kEmpty - 1, &g, NULL, NULL);
    CHECK(g.dropSeen && g.fineN == 0 && !g.fine[0], "an empty [DropFine] section replaces the player's by nothing");
    memset(&sk, 0, sizeof sk);
    PsParse(kBadRow, sizeof kBadRow - 1, &g, OnSkip, &sk);
#ifdef PS_GEN
    CHECK(g.dropSeen && g.n == 0 && sk.n == 1 && sk.why[0] == PK_SKIP_VALUE, "a bad [DropTable] row is skipped (its default stays) but the file still replaces [DropFine]");
#else
    CHECK(g.dropSeen && g.n == 0, "a [DropTable] section with no known key still replaces [DropFine]");
#endif
    // the undo record: the player's cells come back
    for (i = 0; i < PK_N; ++i) cur[i] = NULL;
    cur[0] = "11";
    n = PsUndoTextF(&f, cur, "x", "Andrew.Kit=1.5\0Cynthia.Drink=4\0", buf, sizeof buf);
    CHECK(n > 0 && strstr(buf, "[PresetUndoFine]") != NULL, "the undo record of a file with [DropTable] / [DropFine] holds a [PresetUndoFine] section");
    PsUndoParse(buf, (size_t)n, &g, NULL, &i, NULL, 0);
    CHECK(g.dropSeen && g.fineN == 2 && FineHas(&g, "Andrew.Kit=1.5") && FineHas(&g, "Cynthia.Drink=4"), "undo parse: the two old cells come back (%d)", g.fineN);
    n = PsUndoTextF(&f, cur, "x", NULL, buf, sizeof buf);
    PsUndoParse(buf, (size_t)n, &g, NULL, &i, NULL, 0);
    CHECK(n > 0 && g.dropSeen && g.fineN == 0, "the player had no [DropFine]: undo puts back an empty one (removes it)");
    PsParse(kNone, sizeof kNone - 1, &g, NULL, NULL);
    n = PsUndoTextF(&g, cur, "x", "Andrew.Kit=1.5\0", buf, sizeof buf);
    CHECK(n > 0 && !strstr(buf, "PresetUndoFine"), "a file with neither section writes no [PresetUndoFine]: undo leaves [DropFine] alone");
    PsUndoParse(buf, (size_t)n, &g, NULL, &i, NULL, 0);
    CHECK(!g.dropSeen, "... and its parse says so");
    PsUndoParse(kOldUndo, sizeof kOldUndo - 1, &g, NULL, &i, NULL, 0);
    CHECK(!g.dropSeen && g.fineN == 0, "an undo file of an older build has no fine part");
    {
        static const char kSect[] = "hummer.drink=6\0Hummer.Pistol=1\0X.Y=2\0Walter.Kit = 0.5\0\0";
        char out[200];
        n = PsFineFilter(kSect, sizeof kSect - 1, out, sizeof out);
        CHECK(n == 3 && !strcmp(out, "Hummer.Drink=6") && !strcmp(out + 15, "Hummer.Pistol=1") && !strcmp(out + 31, "Walter.Kit=0.5") && !out[31 + 15], "PsFineFilter keeps the valid cells in canonical form (%d)", n);
    }
}

#ifdef PS_GEN
// v3.80 G3: five numbers per [DropTable] line, the [DropRarity] section (decision D4: a file with it replaces the whole allocation, rarSeen), the
// undo record of the player's whole old section, and an old preset's [Randomizer] switches (D5) still parsed
static void TestRarity(void)
{
    static PsFile f, g;
    static char buf[PS_FILE_MAX / 4];
    static const char kSect[] = "Kit=Legendary\0axe = Rare\0Bogus=Rare\0Drink=Nonsense\0; note\0Kit=Mythic\0\0";
    static const char kOnly[] = "[Preset]\r\nDescription=x\r\n[DropRarity]\r\nKit=Rare\r\nChainsaw=Weapon\r\nPistol=Mythic\r\n";
    static const char kEmpty[] = "[Preset]\r\n[DropRarity]\r\n; every item at its default\r\n";
    static const char kNo[] = "[DropTable]\r\nHummer=11.45, 0.5, 0.05, 0, 0\r\n[Gameplay]\r\nSupplyDrops=Rare\r\n";
    static const char kOld[] = "[Randomizer]\r\nItems=Same World\r\nEnemies=All Worlds\r\nWeaponLimits=Off\r\nStoryGhosts=1\r\n[DropTable]\r\nHummer=11.45, 0.5, 0.05\r\n";
    const char *cur[PK_N];
    int pk = -1, n, i, kit = Find("DropRarity", "Kit");
    Skips sk;
    char out[400];
    CHECK(kit >= 0 && Find("DropRarity", "Chainsaw") >= 0 && Find("DropRarity", "Pistol") >= 0, "the real key table lists [DropRarity] items");
    CHECK(PsKeyCheck("DropTable", "Hummer", "11.45, 0.5, 0.05", &pk) == PK_OK, "three numbers");
    CHECK(PsKeyCheck("DropTable", "Hummer", "11.45, 0.5, 0.05, 1, 0.25", &pk) == PK_OK, "five numbers");
    CHECK(PsKeyCheck("DropTable", "Hummer", "11.45, 0.5, 0.05, 1", &pk) == PK_SKIP_VALUE, "four numbers are no row");
    CHECK(PsKeyCheck("DropTable", "Hummer", "1, 2, 3, 4, 5, 6", &pk) == PK_SKIP_VALUE, "six numbers are no row");
    CHECK(PsKeyCheck("DropRarity", "Kit", "Mythic", &pk) == PK_OK && PsKeyCheck("DropRarity", "Kit", "Weapon", &pk) == PK_OK && PsKeyCheck("DropRarity", "Kit", "Shiny", &pk) == PK_SKIP_VALUE,
          "a rarity word is a value; a bad word is skipped");
    memset(&sk, 0, sizeof sk);
    n = PsParse(kOnly, sizeof kOnly - 1, &f, OnSkip, &sk);
    CHECK(n == 3 && f.rarSeen && !f.dropSeen && sk.n == 0 && f.e[0].pk == kit, "a [DropRarity] section: three lines, rarSeen (n=%d skipped %d)", n, sk.n);
    n = PsParse(kEmpty, sizeof kEmpty - 1, &f, NULL, NULL);
    CHECK(n == 0 && f.rarSeen, "an empty [DropRarity] section is seen: it replaces the allocation by nothing (= all default)");
    n = PsParse(kNo, sizeof kNo - 1, &f, NULL, NULL);
    CHECK(n == 2 && !f.rarSeen && f.dropSeen, "a file without the section leaves the allocation alone (rarSeen 0)");
    n = PsParse(kOld, sizeof kOld - 1, &f, NULL, NULL);
    CHECK(n == 5 && !f.rarSeen && Find("Randomizer", "Items") >= 0, "an old file's [Randomizer] switches still parse (D5: %d keys)", n);
    // the player's section for the record: valid lines only
    n = PsRarFilter(kSect, sizeof kSect - 1, out, sizeof out);
    CHECK(n == 3 && !strcmp(out, "Kit=Legendary") && !strcmp(out + 14, "Axe=Rare") && !strcmp(out + 23, "Kit=Mythic") && !out[34], "PsRarFilter keeps the valid lines (%d)", n);
    n = PsRarFilter(NULL, 0, out, sizeof out);
    CHECK(n == 0 && !out[0] && !out[1], "no section: an empty list");
    // the undo record: the file's own [DropRarity] keys are not recorded one by one; the player's whole old section is
    PsParse(kOnly, sizeof kOnly - 1, &f, NULL, NULL);
    for (i = 0; i < PK_N; ++i) cur[i] = NULL;
    for (i = 0; i < f.n; ++i) cur[i] = "Common";   // (what the ini held for those keys: must NOT appear as [DropRarity] lines)
    n = PsUndoTextFR(&f, cur, "x", NULL, "Kit=Legendary\0Axe=Rare\0", buf, sizeof buf);
    CHECK(n > 0 && !strstr(buf, "[DropRarity]") && !strstr(buf, "[PresetUndoMissing]") && strstr(buf, "[PresetUndoRarity]\r\nKit=Legendary\r\nAxe=Rare\r\n"), "the record holds the whole old section only");
    PsUndoParse(buf, (size_t)n, &g, (int[PK_N]){ 0 }, &i, out, sizeof out);
    CHECK(g.rarSeen && !g.dropSeen && g.n == 2 && g.e[0].pk == kit && !strcmp(g.e[0].value, "Legendary") && g.e[1].pk == Find("DropRarity", "Axe") && !strcmp(g.e[1].value, "Rare"),
          "undo parse: the two old lines come back and the section is marked (%d)", g.n);
    n = PsUndoTextFR(&f, cur, "x", NULL, NULL, buf, sizeof buf);
    PsUndoParse(buf, (size_t)n, &g, (int[PK_N]){ 0 }, &i, out, sizeof out);
    CHECK(g.rarSeen && g.n == 0, "the player had no [DropRarity]: undo puts back an empty one (removes it)");
    PsParse(kNo, sizeof kNo - 1, &f, NULL, NULL);
    for (i = 0; i < PK_N; ++i) cur[i] = NULL;
    n = PsUndoTextFR(&f, cur, "x", NULL, "Kit=Rare\0", buf, sizeof buf);
    CHECK(n > 0 && !strstr(buf, "[PresetUndoRarity]") && !strstr(buf, "Kit=Rare"), "a file without the section records nothing of it");
    PsUndoParse(buf, (size_t)n, &g, (int[PK_N]){ 0 }, &i, out, sizeof out);
    CHECK(!g.rarSeen, "... and its parse says so");
    {   // the old PsUndoTextF (three arguments of the v3.78 shape) is the same call with no old section
        PsParse(kOnly, sizeof kOnly - 1, &f, NULL, NULL);
        n = PsUndoTextF(&f, cur, "x", NULL, buf, sizeof buf);
        CHECK(n > 0 && strstr(buf, "[PresetUndoRarity]\r\n") && !strstr(buf, "Kit="), "PsUndoTextF = PsUndoTextFR with no old section");
    }
}
#endif

int main(void)
{
    TestStem();
    TestKeyRules();
    TestParse();
    TestUndo();
    TestSave();
    TestFreeN();
    TestLine();
    TestTable();
    TestDropFine();  // v3.78 DT378
#ifdef PS_GEN
    TestKeysTxt();  // v3.74 PACKS374 (A3)
    TestRarity();   // v3.80 G3
#endif
#ifdef PS_GEN
    printf("preset_sim_test: %d checks, %d failed\n", g_checks, g_fails);
#else
    printf("preset_sim_test[fixture]: %d checks, %d failed\n", g_checks, g_fails);
#endif
    return g_fails ? 1 : 0;
}
