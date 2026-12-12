// v3.75 IV375: native test of src\inival_sim.h, the one ini value reader (switch / word list / integer / number / hex list;
// an empty or unknown value keeps the current one and is reported once per key). Each finding's own example value is a case.
#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include "../src/inival_sim.h"

static int g_fail, g_n;
#define CHECK(c) do { ++g_n; if (!(c)) { ++g_fail; printf("FAIL line %d: %s\n", __LINE__, #c); } } while (0)

static int Sw(const char *s, int cur, int *ok) { return IvSwitch(s, cur, ok); }

int main(void)
{
    int ok, v;
    // ---- switch: all eight words, any case, spaces ignored
    {
        static const char *const on[] = { "On", "on", "ON", " 1 ", "Yes", "yEs", "True", "\tTRUE  " };
        static const char *const off[] = { "Off", "oFF", "0", " 0", "No", "NO ", "False", "false" };
        int i;
        for (i = 0; i < 8; ++i) {
            CHECK(Sw(on[i], 0, &ok) == 1 && ok);
            CHECK(Sw(off[i], 1, &ok) == 0 && ok);
        }
    }
    // ---- empty / unknown keeps the current value and reports it
    CHECK(Sw("", 1, &ok) == 1 && !ok);
    CHECK(Sw("   ", 0, &ok) == 0 && !ok);
    CHECK(Sw("Onn", 1, &ok) == 1 && !ok);      // A3-01 ExtendedToolbelt=Onn / D1-02: a typo is not On and not Off
    CHECK(Sw("Onn", 0, &ok) == 0 && !ok);
    CHECK(Sw("2", 0, &ok) == 0 && !ok);        // D5-05: 2 was "on"; now not understood
    CHECK(Sw("Of", 1, &ok) == 1 && !ok);
    // ---- A2-02 / A3-02 / D2-04: hidden switches typed as words
    CHECK(Sw("On", 1, &ok) == 1 && ok);        // GhostTeleportSound=On / StackGuards=On / GhostDrops=On: on, not 0
    CHECK(Sw("Off", 1, &ok) == 0 && ok);
    // ---- word list (A2-04): its words in any case; unknown keeps
    {
        static const char *const drop[] = { "Off", "Rare", "Normal", "Abundant" };
        static const char *const fol[] = { "Off", "Monsters", "Victims", "Monsters + Victims" };
        static const char *const bars[] = { "Off", "Locked Target", "All Near" };
        static const char *const ecnt[] = { "1", "2", "3" };
        static const char *const offon[] = { "Off", "On" };
        CHECK(IvWord("abundant", drop, 4, 0, 0, &ok) == 3 && ok);
        CHECK(IvWord("  RARE ", drop, 4, 0, 0, &ok) == 1 && ok);
        CHECK(IvWord("Abundent", drop, 4, 2, 0, &ok) == 2 && !ok);   // SupplyDrops=Abundent keeps the current Normal
        CHECK(IvWord("", drop, 4, 3, 0, &ok) == 3 && !ok);
        CHECK(IvWord("Onn", fol, 4, 0, 0, &ok) == 0 && !ok);         // EnemyFollow=Onn
        CHECK(IvWord("monsters + victims", fol, 4, 0, 0, &ok) == 3 && ok);
        CHECK(IvWord("2", ecnt, 3, 0, 0, &ok) == 1 && ok);           // a word list whose words are numbers: by word first
        CHECK(IvWord("2", drop, 4, 0, 0, &ok) == 0 && !ok);          // numbers only where the old code took one
        CHECK(IvWord("2", drop, 4, 0, 1, &ok) == 2 && ok);
        CHECK(IvWord("9", drop, 4, 1, 1, &ok) == 1 && !ok);
        CHECK(IvWord("Target", bars, 3, 0, 0, &ok) == 0 && !ok);     // D5-07: "Target" is the caller's alias (IvEq), not a word
        CHECK(IvEq("Target", "Target") && IvEq(" target ", "Target") && !IvEq("Targets", "Target"));
        CHECK(IvWord("yes", offon, 2, 0, 0, &ok) == 1 && ok);        // an Off / On list reads the switch words
        CHECK(IvWord("False", offon, 2, 1, 0, &ok) == 0 && ok);
        CHECK(IvWord("Maybe", offon, 2, 1, 0, &ok) == 1 && !ok);
    }
    // ---- integer: decimal, clamped as the caller clamps; empty / word keeps
    CHECK(IvInt("30", 10, 120, 30, &ok) == 30 && ok);
    CHECK(IvInt(" 5 ", 10, 120, 30, &ok) == 10 && ok);             // clamped up (RG_DELAY_MIN)
    CHECK(IvInt("500", 10, 120, 30, &ok) == 120 && ok);
    CHECK(IvInt("-4", 10, 120, 30, &ok) == 10 && ok);
    CHECK(IvInt("", 10, 120, 30, &ok) == 30 && !ok);               // A1-02: RegenDelay= keeps 30 (start and reread alike)
    CHECK(IvInt("abc", 10, 120, 45, &ok) == 45 && !ok);
    CHECK(IvInt("12x", 10, 120, 45, &ok) == 12 && ok);             // SH4-375-102: an integer key reads leading digits as GetPrivateProfileInt did (30fps = 30)
    CHECK(IvInt("30fps", 10, 120, 45, &ok) == 30 && ok);
    CHECK(IvInt("x12", 10, 120, 45, &ok) == 45 && !ok);
    CHECK(IvInt("-", 10, 120, 45, &ok) == 45 && !ok);
    CHECK(IvInt("99999999999999999999", 0, 100, 7, &ok) == 100 && ok);
    // ---- frame rate (B2-06): one of the table's rates, else the current one
    {
        static const int fps[4] = { 30, 60, 120, 180 };
        CHECK(IvIntIn("120", fps, 4, 30, &ok) == 120 && ok);
        CHECK(IvIntIn("90", fps, 4, 30, &ok) == 30 && !ok);        // FrameRate=90: not a rate; reported, the default 30 stays
        CHECK(IvIntIn("45", fps, 4, 30, &ok) == 30 && !ok);
        CHECK(IvIntIn("", fps, 4, 30, &ok) == 30 && !ok);
    }
    // ---- decimal numbers (FollowDelay / FollowRange)
    CHECK(IvDouble("3", 0, 30, 3, &ok) == 3.0 && ok);
    CHECK(IvDouble("0.5", 0, 30, 3, &ok) == 0.5 && ok);
    CHECK(IvDouble(" 45 ", 0, 30, 3, &ok) == 30.0 && ok);
    CHECK(IvDouble("-2", 0, 30, 3, &ok) == 0.0 && ok);
    CHECK(IvDouble("abc", 200, 3000, 800, &ok) == 800.0 && !ok);   // D3-03 FollowRange=abc keeps 800 (was 200)
    CHECK(IvDouble("", 0, 30, 3, &ok) == 3.0 && !ok);
    CHECK(IvDouble("3x", 0, 30, 3, &ok) == 3.0 && !ok);
    // ---- BonePool / FollowKeepDoors shapes (D3-03 / D3-02): a word or a number, a non-word keeps
    {
        static const char *const autoW[] = { "Auto" };
        static const char *const alwaysW[] = { "Always" };
        v = IvWord("autoo", autoW, 1, -1, 0, &ok); CHECK(v == -1 && !ok && IvNumber("autoo", &v) == 0);
        v = IvWord("AUTO", autoW, 1, -1, 0, &ok); CHECK(v == 0 && ok);
        v = IvWord("Alwys", alwaysW, 1, -1, 0, &ok); CHECK(v == -1 && !ok && !IvNumber("Alwys", &v));
        CHECK(IvNumber(" -3 ", &v) && v == -3);
        CHECK(IvNumber("2000", &v) && v == 2000);
        CHECK(!IvNumber("", &v) && !IvNumber("-", &v) && !IvNumber("1 2", &v));
    }
    // ---- hex list (C2-01): "none" is not 0E
    {
        unsigned char set[0x20];
        memset(set, 0, sizeof set);
        CHECK(IvHexList("0B, 0C", set, 1, 1, 0x12) == 0 && set[0x0B] && set[0x0C] && !set[0x0E]);
        memset(set, 0, sizeof set);
        CHECK(IvHexList("none", set, 1, 1, 0x12) == 1 && !set[0x0E]);
        CHECK(IvHexList("off", set, 1, 1, 0x12) == 1 && !set[0x0F]);
        CHECK(IvHexList("", set, 1, 1, 0x12) == 0);
        CHECK(IvHexList("FF 0D", set, 1, 1, 0x12) == 0 && set[0x0D]);   // out of range: ignored as before, not "bad"
        CHECK(IvHexList("0e;xx", set, 1, 1, 0x12) == 1 && set[0x0E]);
    }
    // ---- SH4-375-102: a trailing ; comment is cut before reading (a hand-annotated ini)
    CHECK(Sw("Off ; comment", 1, &ok) == 0 && ok);
    CHECK(Sw("1 ;x", 0, &ok) == 1 && ok);
    CHECK(Sw("On;comment", 0, &ok) == 1 && ok);                    // no switch word contains ';': cut with or without a space
    CHECK(Sw(";only a comment", 1, &ok) == 1 && !ok);              // empty = keeps the current value
    CHECK(Sw("  ; x", 0, &ok) == 0 && !ok);
    CHECK(IvInt(" 60 ; fps", 10, 120, 30, &ok) == 60 && ok);
    CHECK(IvInt("60;fps", 10, 120, 30, &ok) == 60 && ok);
    CHECK(IvInt(";60", 10, 120, 30, &ok) == 30 && !ok);
    CHECK(IvNumber("5 ; c", &v) && v == 5 && !IvNumber("; 5", &v));
    CHECK(IvEq("Target ; c", "Target"));
    {
        static const char *const drop[] = { "Off", "Rare", "Normal", "Abundant" };
        static const int fps[4] = { 30, 60, 120, 180 };
        unsigned char set[0x20];
        CHECK(IvWord("Rare ; c", drop, 4, 0, 0, &ok) == 1 && ok);
        CHECK(IvIntIn("60 ; c", fps, 4, 30, &ok) == 60 && ok);
        CHECK(IvDouble("0.5 ; c", 0, 30, 3, &ok) == 0.5 && ok);
        memset(set, 0, sizeof set);
        CHECK(IvHexList("0B, 0C ; c", set, 1, 1, 0x12) == 0 && set[0x0B] && set[0x0C]);
    }
    // ---- the once-only gate
    CHECK(IvFirst("Gameplay", "EnemyFollow") == 1);
    CHECK(IvFirst("gameplay", "enemyfollow") == 0);
    CHECK(IvFirst("Gameplay", "SupplyDrops") == 1);
    CHECK(IvFirst("Input", "MapShortcut") == 1 && IvFirst("Input", "MapShortcut") == 0);
    printf("inival_test: %d checks, %d failed\n", g_n, g_fail);
    return g_fail != 0;
}
