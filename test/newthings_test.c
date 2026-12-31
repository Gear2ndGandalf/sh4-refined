// v3.113.0 NEW THINGS: native test of src\newthings_sim.h: every refusal with its line, written = read, damaged files,
// the room table, the save bits against the stock ones, the ids. build: test\build_newthings_test.cmd
#define _CRT_SECURE_NO_WARNINGS
#pragma warning(disable : 4505 4127)  // (functions a program does not call; CHECK of constants)
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../src/newthings_sim.h"
#include "../src/enemies_sim.h"  // EnmCopyId
#include "newthings_stock.h"     // tools\gen_newrooms.py

static int g_checks, g_fails;
#define CHECK(c) do { ++g_checks; if (!(c)) { if (++g_fails <= 30) printf("FAIL line %d: %s\n", __LINE__, #c); } } while (0)

static unsigned g_seed = 12345;
static unsigned Rnd(unsigned n) { g_seed = g_seed * 1103515245u + 12345u; return (g_seed >> 8) % n; }

static unsigned char g_text[NTH_FILE_MAX + 4096];
static NthList g_list, g_back;

// ---------------------------------------------------------------- files made by hand
// head + id + body, then an end line that fits (count and sum of what stands before it)
static unsigned Sign(const char *front)
{
    unsigned n = (unsigned)strlen(front), i;
    int lines = 0;
    memcpy(g_text, front, n);
    for (i = 0; i < n; ++i) lines += front[i] == '\n';
    return n + (unsigned)sprintf((char *)g_text + n, "end %d %016llX\n", lines, PlcFnv(PLC_FNV0, g_text, n));
}
static void Refused(const unsigned char *b, unsigned len, int why, int line, int from)
{
    NthResult r;
    memset(&g_back, 0x55, sizeof g_back);
    ++g_checks;
    if (NthRead(b, len, &g_back, &r) || r.why != why || r.line != line || g_back.n || g_back.id) {
        if (++g_fails <= 30) printf("FAIL case at line %d: why %d line %d (want %d line %d) n %d\n", from, r.why, r.line, why, line, g_back.n);
    }
}
#define HEAD "sh4things 1\nid 5E1A09C3\n"
#define BAD(text, why, line) Refused((const unsigned char *)(text), (unsigned)strlen(text), why, line, __LINE__)
#define SIGNED(body, why, line) do { const unsigned n_ = Sign(HEAD body); Refused(g_text, n_, why, line, __LINE__); } while (0)
static int Good(const char *front)
{
    NthResult r;
    const unsigned n = Sign(front);
    return NthRead(g_text, n, &g_back, &r);
}

static void TestRefusals(void)
{
    NthResult r;
    unsigned n, i;
    char *big;

    CHECK(Good(HEAD "# Sniffer Dog 1\nenemy 2 6 1 0 10 0 -1250 0 3480 90\nitem 2 6 1 1 9 -900 0 3100 0\n"));
    CHECK(g_back.id == 0x5E1A09C3u && g_back.n == 2);
    CHECK(g_back.t[0].sort == NTH_ENEMY && g_back.t[0].world == 2 && g_back.t[0].room == 6 && g_back.t[0].slot == 1 && g_back.t[0].visit == 0);
    CHECK(g_back.t[0].type == 10 && g_back.t[0].look == 0 && g_back.t[0].item == 0);
    CHECK(g_back.t[0].x == -1250 && g_back.t[0].y == 0 && g_back.t[0].z == 3480 && g_back.t[0].turn == 90);
    CHECK(g_back.t[1].sort == NTH_ITEM && g_back.t[1].item == 9 && g_back.t[1].type == 0 && g_back.t[1].visit == 1);
    CHECK(g_back.t[1].x == -900 && g_back.t[1].y == 0 && g_back.t[1].z == 3100 && g_back.t[1].turn == 0);
    {   // the README's example, with its sum as printed there (another program's maker will check his writer with it)
        static const char ex[] = "sh4things 1\nid 5E1A0911\n# anything you like to note\nenemy 2 5 1 0 10 0 -8120 0 455 90\n"
                                 "item 2 5 1 0 8 -8010 0 530 0\nend 5 C28746D7A9E66347\n";
        CHECK(NthRead((const unsigned char *)ex, sizeof ex - 1, &g_back, &r) && g_back.id == 0x5E1A0911u && g_back.n == 2);
        CHECK(g_back.t[0].type == 10 && g_back.t[0].x == -8120 && g_back.t[1].item == 8 && g_back.t[1].z == 530);
    }
    CHECK(Good(HEAD));
    CHECK(Good(HEAD "enemy 8 4 8 0 10 1 -100000 100000 -100000 359\n"));

    // the frame
    BAD("", NTH_HEAD, 1);
    BAD("sh4things 2\n", NTH_NEWER, 1);
    BAD("sh4things 11\n", NTH_NEWER, 1);
    BAD("sh4things 2\nthing 1 2 3\n", NTH_NEWER, 1);
    BAD("sh4things 0\n", NTH_HEAD, 1);
    BAD("sh4things -2\n", NTH_HEAD, 1);
    BAD("sh4things 02\n", NTH_HEAD, 1);
    BAD("sh4things 2 \n", NTH_HEAD, 1);
    BAD("sh4things 2x\n", NTH_HEAD, 1);
    BAD("sh4things \n", NTH_HEAD, 1);
    BAD("sh4thing 2\n", NTH_HEAD, 1);
    BAD("sh4things 1", NTH_CUT, 1);
    BAD("sh4things 1\n", NTH_CUT, 2);
    BAD(HEAD, NTH_CUT, 3);
    BAD(HEAD "item 2 6 1 0 9 0 0 0 0\n", NTH_CUT, 4);
    BAD(HEAD "item 2 6 1 0 9 0 0 0 0", NTH_CUT, 3);
    BAD("sh4things 1\r\nid 5E1A09C3\n", NTH_CR, 1);
    SIGNED("# a\r\n", NTH_CR, 3);
    BAD("sh4things 1\nid 00000000\n", NTH_ID, 2);
    BAD("sh4things 1\nid 5E1A09C\n", NTH_ID, 2);
    BAD("sh4things 1\nid 5E1A09C33\n", NTH_ID, 2);
    BAD("sh4things 1\nid 5E1A09CG\n", NTH_ID, 2);
    BAD("sh4things 1\nix 5E1A09C3\n", NTH_ID, 2);
    BAD("sh4things 1\n# c\n", NTH_ID, 2);
    memcpy(g_text, HEAD "# a\0b\n", sizeof(HEAD "# a\0b\n") - 1);
    Refused(g_text, (unsigned)sizeof(HEAD "# a\0b\n") - 1, NTH_ZERO, 3, __LINE__);
    big = (char *)malloc(70000);
    memset(big, '#', 70000);
    memcpy(big, HEAD, strlen(HEAD));
    Refused((unsigned char *)big, 65537, NTH_BIG, 0, __LINE__);
    big[65535] = '\n';  // 65536 bytes are not too big
    Refused((unsigned char *)big, 65536, NTH_CUT, 4, __LINE__);
    // 512 lines with the end line pass, 513 do not
    strcpy(big, HEAD);
    for (i = 0; i < 509; ++i) strcat(big, "#\n");
    CHECK(Good(big));
    strcat(big, "#\n");
    n = Sign(big);
    Refused(g_text, n, NTH_LINES, 513, __LINE__);

    // words and numbers
    SIGNED("\n", NTH_WORD, 3);
    SIGNED("door 2 6 1 0 9 0 0 0 0\n", NTH_WORD, 3);
    SIGNED("Item 2 6 1 0 9 0 0 0 0\n", NTH_WORD, 3);
    SIGNED("item\n", NTH_WORD, 3);
    SIGNED(" item 2 6 1 0 9 0 0 0 0\n", NTH_BLANK, 3);
    SIGNED("item 2 6 1 0 9 0 0 0 0 \n", NTH_BLANK, 3);
    SIGNED("item 2 6 1 0 9  0 0 0 0\n", NTH_BLANK, 3);
    SIGNED("item 2 6 1 0 9 0 0 0\n", NTH_FORM, 3);
    SIGNED("item 2 6 1 0 9 0 0 0 0 0\n", NTH_FORM, 3);
    SIGNED("enemy 2 6 1 0 10 0 0 0 0\n", NTH_FORM, 3);
    SIGNED("enemy 2 6 1 0 10 0 0 0 0 0 0\n", NTH_FORM, 3);
    SIGNED("item 2 6 1 0 9 +1 0 0 0\n", NTH_NUMBER, 3);
    SIGNED("item 2 6 1 0 9 01 0 0 0\n", NTH_NUMBER, 3);
    SIGNED("item 2 6 1 0 9 -0 0 0 0\n", NTH_NUMBER, 3);
    SIGNED("item 2 6 1 0 9 - 0 0 0\n", NTH_NUMBER, 3);
    SIGNED("item 2 6 1 0 9 1.5 0 0 0\n", NTH_NUMBER, 3);
    SIGNED("item 2 6 1 0 9 1,5 0 0 0\n", NTH_NUMBER, 3);
    SIGNED("item 2 6 1 0 9 nan 0 0 0\n", NTH_NUMBER, 3);
    SIGNED("item 2 6 1 0 9 10000000 0 0 0\n", NTH_NUMBER, 3);
    SIGNED("item 2 6 1 0 9 4294967297 0 0 0\n", NTH_NUMBER, 3);

    // limits
    SIGNED("item 1 1 1 0 9 0 0 0 0\n", NTH_WORLD, 3);
    SIGNED("item 9 1 1 0 9 0 0 0 0\n", NTH_WORLD, 3);
    SIGNED("item 258 6 1 0 9 0 0 0 0\n", NTH_WORLD, 3);
    SIGNED("item 2 6 1 3 9 0 0 0 0\n", NTH_VISIT, 3);
    SIGNED("item 2 6 1 -1 9 0 0 0 0\n", NTH_VISIT, 3);
    SIGNED("item 6 3 1 1 9 0 0 0 0\n", NTH_VISIT, 3);
    SIGNED("item 8 3 1 2 9 0 0 0 0\n", NTH_VISIT, 3);
    CHECK(Good(HEAD "item 5 3 1 2 9 0 0 0 0\n"));
    SIGNED("item 2 6 0 0 9 0 0 0 0\n", NTH_SLOT, 3);
    SIGNED("item 2 6 9 0 9 0 0 0 0\n", NTH_SLOT, 3);
    SIGNED("item 2 0 1 0 9 0 0 0 0\n", NTH_ROOM, 3);
    SIGNED("item 2 26 1 0 9 0 0 0 0\n", NTH_ROOM, 3);
    SIGNED("item 2 -1 1 0 9 0 0 0 0\n", NTH_ROOM, 3);
    SIGNED("item 2 70 1 0 9 0 0 0 0\n", NTH_ROOM, 3);
    SIGNED("enemy 2 6 1 0 1 0 0 0 0 0\n", NTH_KIND, 3);
    SIGNED("enemy 2 6 1 0 10 2 0 0 0 0\n", NTH_KIND, 3);
    // v3.115.0 X3: the kinds of an earlier version's list only, so far: what else the game has stays out
    SIGNED("enemy 2 6 1 0 5 1 0 0 0 0\n", NTH_KIND, 3);
    SIGNED("enemy 5 17 1 0 6 1 0 0 0 0\n", NTH_KIND, 3);
    SIGNED("enemy 2 6 1 0 7 2 0 0 0 0\n", NTH_KIND, 3);
    SIGNED("enemy 2 6 1 0 6 0 0 0 0 0\n", NTH_KINDROOM, 3);
    SIGNED("enemy 2 3 1 0 9 0 0 0 0 0\n", NTH_KINDROOM, 3);
    CHECK(Good(HEAD "enemy 2 6 1 0 5 0 0 0 0 0\n") && Good(HEAD "enemy 5 17 1 0 6 0 0 0 0 0\n") && Good(HEAD "enemy 7 32 1 0 6 0 0 0 0 0\n"));
    CHECK(Good(HEAD "enemy 2 6 1 0 7 1 0 0 0 0\n") && Good(HEAD "enemy 2 6 1 0 9 0 0 0 0 0\n"));
    SIGNED("enemy 2 6 1 0 266 0 0 0 0 0\n", NTH_KIND, 3);
    SIGNED("item 2 6 1 0 6 0 0 0 0\n", NTH_ITEMNO, 3);
    SIGNED("item 2 6 1 0 7 0 0 0 0\n", NTH_ITEMNO, 3);
    SIGNED("item 2 6 1 0 12 0 0 0 0\n", NTH_ITEMNO, 3);
    SIGNED("item 2 6 1 0 0 0 0 0 0\n", NTH_ITEMNO, 3);
    SIGNED("item 2 6 1 0 265 0 0 0 0\n", NTH_ITEMNO, 3);
    SIGNED("item 2 6 1 0 9 100001 0 0 0\n", NTH_PLACE, 3);
    SIGNED("item 2 6 1 0 9 0 -100001 0 0\n", NTH_PLACE, 3);
    SIGNED("item 2 6 1 0 9 0 0 100001 0\n", NTH_PLACE, 3);
    SIGNED("item 2 6 1 0 9 0 0 0 360\n", NTH_TURN, 3);
    SIGNED("item 2 6 1 0 9 0 0 0 -1\n", NTH_TURN, 3);
    SIGNED("enemy 2 1 1 0 10 0 0 0 0 0\n", NTH_CLOSED, 3);
    SIGNED("enemy 8 19 1 0 10 0 0 0 0 0\n", NTH_CLOSED, 3);
    CHECK(Good(HEAD "item 2 1 1 0 9 0 0 0 0\n"));

    // order, twice
    SIGNED("item 2 6 1 0 9 0 0 0 0\nitem 2 6 1 0 9 0 0 0 0\n", NTH_TWICE, 4);
    SIGNED("item 2 6 1 1 9 0 0 0 0\n# c\nitem 2 6 1 2 4 0 0 0 0\n", NTH_TWICE, 5);
    SIGNED("item 2 6 2 0 9 0 0 0 0\nitem 2 6 1 0 9 0 0 0 0\n", NTH_ORDER, 4);
    SIGNED("item 2 7 1 0 9 0 0 0 0\nitem 2 6 2 0 9 0 0 0 0\n", NTH_ORDER, 4);
    SIGNED("item 3 1 1 0 9 0 0 0 0\nitem 2 6 2 0 9 0 0 0 0\n", NTH_ORDER, 4);
    SIGNED("item 2 6 1 0 9 0 0 0 0\nenemy 2 6 1 0 10 0 0 0 0 0\n", NTH_ORDER, 4);
    CHECK(Good(HEAD "item 2 6 8 0 9 0 0 0 0\nitem 2 7 1 0 9 0 0 0 0\nitem 3 1 1 0 9 0 0 0 0\n"));

    // 256 things pass, the 257th does not
    strcpy(big, HEAD);
    for (i = 0; i < 256; ++i) sprintf(big + strlen(big), "item 4 %u %u 0 9 0 0 0 0\n", 1 + i / 8, 1 + i % 8);
    CHECK(Good(big) && g_back.n == 256);
    strcat(big, "item 4 33 1 0 9 0 0 0 0\n");
    n = Sign(big);
    Refused(g_text, n, NTH_MANY, 259, __LINE__);
    free(big);

    // the end line
    BAD(HEAD "end\n", NTH_WORD, 3);
    BAD(HEAD "end 2\n", NTH_ENDLINE, 3);
    BAD(HEAD "end x 0000000000000000\n", NTH_ENDLINE, 3);
    BAD(HEAD "end 2 000000000000000\n", NTH_ENDLINE, 3);
    BAD(HEAD "end 2 00000000000000000\n", NTH_ENDLINE, 3);
    BAD(HEAD "end 2 000000000000000G\n", NTH_ENDLINE, 3);
    BAD(HEAD "end 3 0000000000000000\n", NTH_COUNT, 3);
    BAD(HEAD "end 2 0000000000000000\n", NTH_SUM, 3);
    n = Sign(HEAD "# abc\n");
    g_text[strlen(HEAD) + 2] = 'x';
    Refused(g_text, n, NTH_SUM, 4, __LINE__);
    n = Sign(HEAD);
    g_text[n++] = '\n';
    Refused(g_text, n, NTH_BEHIND, 4, __LINE__);
    n = Sign(HEAD);
    g_text[n++] = 'x';
    Refused(g_text, n, NTH_BEHIND, 4, __LINE__);

    // the writer's own refusals
    memset(&g_list, 0, sizeof g_list);
    CHECK(!NthWrite(&g_list, g_text, sizeof g_text, &r) && r.why == NTH_ID);
    g_list.id = 7;
    CHECK(NthWrite(&g_list, g_text, sizeof g_text, &r) && r.why == NTH_OK);
    g_list.n = 257;
    CHECK(!NthWrite(&g_list, g_text, sizeof g_text, &r) && r.why == NTH_MANY);
    g_list.n = -1;
    CHECK(!NthWrite(&g_list, g_text, sizeof g_text, &r) && r.why == NTH_MANY);
    g_list.n = 3;
    for (i = 0; i < 3; ++i) {
        NthThing *t = &g_list.t[i];
        t->sort = NTH_ITEM, t->world = 2, t->room = 6, t->slot = (unsigned char)(3 - i), t->item = 9;
    }
    CHECK(NthWrite(&g_list, g_text, sizeof g_text, &r));
    g_list.t[2].slot = 3;
    CHECK(!NthWrite(&g_list, g_text, sizeof g_text, &r) && r.why == NTH_TWICE && r.line == 3);
    g_list.t[2].slot = 1, g_list.t[1].item = 6;
    CHECK(!NthWrite(&g_list, g_text, sizeof g_text, &r) && r.why == NTH_ITEMNO && r.line == 2);
    g_list.t[1].item = 9, g_list.t[1].sort = 2;
    CHECK(!NthWrite(&g_list, g_text, sizeof g_text, &r) && r.why == NTH_SORT && r.line == 2);
    g_list.t[1].sort = NTH_ITEM;
    n = NthWrite(&g_list, g_text, sizeof g_text, &r);
    CHECK(n > 0);
    for (i = 0; i < n; ++i) CHECK(!NthWrite(&g_list, g_text, i, &r) && r.why == NTH_SPACE);
    CHECK(NthWrite(&g_list, g_text, n, &r) == n);
    for (i = 1; i < NTH_N; ++i) CHECK(kNthWhy[i] && kNthWhy[i][0]);
}

// ---------------------------------------------------------------- random lists
static int Allowed(const NthThing *t)  // the limits, said again here
{
    static const int kind[11][2] = { { 2, 0 }, { 3, 0 }, { 7, 0 }, { 8, 0 }, { 8, 1 }, { 10, 0 }, { 10, 1 }, { 5, 0 }, { 6, 0 }, { 7, 1 }, { 9, 0 } };
    const NthRoomRow *w;
    int i;
    if (t->sort > 1 || t->world < 2 || t->world > 8 || t->slot < 1 || t->slot > 8 || t->visit > 2 || (t->world > 5 && t->visit)) return 0;
    w = &kNthRooms[t->world - 2];
    if (t->room > 49 || !(w->first >> t->room & 1u)) return 0;
    if (t->x < -100000 || t->x > 100000 || t->y < -100000 || t->y > 100000 || t->z < -100000 || t->z > 100000) return 0;
    if (t->turn < 0 || t->turn > 359) return 0;
    if (t->sort == NTH_ITEM) return !t->type && !t->look && t->item >= 1 && t->item <= 11 && t->item != 6 && t->item != 7;
    if (t->item || (w->closed >> t->room & 1u)) return 0;
    if (t->type == 6 && !(t->world == 5 && t->room == 17) && !(t->world == 7 && t->room == 32)) return 0;
    if (t->type == 9 && t->world == 2 && t->room == 3) return 0;
    for (i = 0; i < 11; ++i)
        if (kind[i][0] == t->type && kind[i][1] == t->look) return 1;
    return 0;
}
static int Place(void) { const unsigned k = Rnd(8); return k == 0 ? 100000 : k == 1 ? -100000 : k == 2 ? 0 : (int)Rnd(200001) - 100000; }
static void RandomList(int n)
{
    static unsigned char used[2][9][50][9];
    static const int kind[11][2] = { { 2, 0 }, { 3, 0 }, { 7, 0 }, { 8, 0 }, { 8, 1 }, { 10, 0 }, { 10, 1 }, { 5, 0 }, { 6, 0 }, { 7, 1 }, { 9, 0 } };
    static const int item[9] = { 1, 2, 3, 4, 5, 8, 9, 10, 11 };
    memset(used, 0, sizeof used);
    memset(&g_list, 0, sizeof g_list);
    g_list.id = 1u + Rnd(0xFFFFFF) * 251u;
    while (g_list.n < n) {
        NthThing *t = &g_list.t[g_list.n];
        const int sort = (int)Rnd(2), world = 2 + (int)Rnd(7), room = (int)Rnd(50), slot = 1 + (int)Rnd(8), visit = world < 6 ? (int)Rnd(3) : 0;
        if (!NthRoomOk(world, room, visit) || (sort == NTH_ENEMY && !NthEnemyRoomOk(world, room, visit)) || used[sort][world][room][slot]) continue;
        used[sort][world][room][slot] = 1;
        t->sort = (unsigned char)sort, t->world = (unsigned char)world, t->room = (unsigned char)room, t->slot = (unsigned char)slot;
        t->visit = (unsigned char)visit;
        if (sort == NTH_ENEMY) {
            int k = (int)Rnd(11);
            if ((kind[k][0] == 6 && !(world == 5 && room == 17) && !(world == 7 && room == 32)) || (kind[k][0] == 9 && world == 2 && room == 3) || (kind[k][0] == 5 && world == 8 && room == 10)) k = 0;
            t->type = (unsigned char)kind[k][0], t->look = (unsigned char)kind[k][1];
        } else {
            t->item = (unsigned char)item[Rnd(9)];
        }
        t->x = Place(), t->y = Place(), t->z = Place(), t->turn = (int)Rnd(360);
        ++g_list.n;
    }
}
static void TestRoundTrip(void)
{
    static unsigned char again[NTH_FILE_MAX];
    NthResult r;
    int it, i, k;
    for (it = 0; it < 2000; ++it) {
        const int n = it < 3 ? 256 : (int)Rnd(it % 10 ? 40 : 257);
        unsigned len, len2;
        RandomList(n);
        len = NthWrite(&g_list, g_text, sizeof g_text, &r);
        CHECK(len > 0 && len <= NTH_FILE_MAX);
        CHECK(NthRead(g_text, len, &g_back, &r));
        if (!len || r.why) {
            printf("  list %d of %d: why %d line %d\n", it, n, r.why, r.line);
            return;
        }
        CHECK(g_back.n == n && g_back.id == g_list.id);
        for (i = 0; i < g_back.n; ++i) {
            CHECK(Allowed(&g_back.t[i]));
            if (i) CHECK(NthCompare(&g_back.t[i - 1], &g_back.t[i]) < 0);
            for (k = 0; k < n && NthCompare(&g_list.t[k], &g_back.t[i]); ++k) {}
            CHECK(k < n && !memcmp(&g_list.t[k], &g_back.t[i], sizeof(NthThing)));
        }
        len2 = NthWrite(&g_back, again, sizeof again, &r);
        CHECK(len2 == len && !memcmp(again, g_text, len));
    }
    // 256 enemies: a comment for each would be over 512 lines, so only the first 253 have one
    memset(&g_list, 0, sizeof g_list);
    g_list.id = 1;
    for (i = 64; g_list.n < NTH_MAX && i < 192; ++i)  // (world 4, then 5)
        for (k = 1; NthEnemyRoomOk(i / 64 + 3, i % 64, 0) && k <= 8 && g_list.n < NTH_MAX; ++k) {
            NthThing *t = &g_list.t[g_list.n++];
            t->sort = NTH_ENEMY, t->world = (unsigned char)(i / 64 + 3), t->room = (unsigned char)(i % 64), t->slot = (unsigned char)k, t->type = 3;
        }
    {
        const unsigned len = NthWrite(&g_list, again, sizeof again, &r);
        CHECK(len && NthRead(again, len, &g_back, &r) && g_back.n == NTH_MAX);
        g_text[0] = 0;
        for (i = 0, k = 0; i < (int)len; ++i) k += again[i] == '\n';
        CHECK(k == NTH_LINE_MAX);
    }
    // the comments: the example of the plan, numbered by kind
    memset(&g_list, 0, sizeof g_list);
    g_list.id = 0x5E1A09C3u, g_list.n = 2;
    g_list.t[0].sort = NTH_ITEM, g_list.t[0].world = 2, g_list.t[0].room = 6, g_list.t[0].slot = 1, g_list.t[0].visit = 1;
    g_list.t[0].item = 9, g_list.t[0].x = -900, g_list.t[0].z = 3100;
    g_list.t[1].sort = NTH_ENEMY, g_list.t[1].world = 2, g_list.t[1].room = 6, g_list.t[1].slot = 1, g_list.t[1].type = 10;
    g_list.t[1].x = -1250, g_list.t[1].z = 3480, g_list.t[1].turn = 90;
    {
        static const char front[] = HEAD "# Sniffer Dog 1\nenemy 2 6 1 0 10 0 -1250 0 3480 90\nitem 2 6 1 1 9 -900 0 3100 0\n";
        const unsigned want = Sign(front), len = NthWrite(&g_list, again, sizeof again, &r);
        CHECK(len == want && !memcmp(again, g_text, want));
    }
}

// ---------------------------------------------------------------- damaged files
static void TestDamaged(void)
{
    static unsigned char base[NTH_FILE_MAX], work[NTH_FILE_MAX + 4096];
    static const char pool[] = "0123456789 -+.#\n\r\0abcdefxABCDEFenitmyd";
    int it, i, accepted = 0, refused = 0;
    unsigned baseLen = 0;
    NthResult r;
    for (it = 0; it < 100000; ++it) {
        unsigned len, k, ops;
        unsigned char *exact;
        if (it % 500 == 0) {
            RandomList(it % 5000 == 0 ? 256 : 1 + (int)Rnd(12));
            baseLen = NthWrite(&g_list, base, sizeof base, &r);
            CHECK(baseLen > 0);
        }
        memcpy(work, base, baseLen), len = baseLen;
        for (ops = 1 + Rnd(4); ops; --ops) {
            const unsigned at = len ? Rnd(len) : 0;
            switch (Rnd(6)) {
            case 0: if (len) work[at] = (unsigned char)pool[Rnd(sizeof pool - 1)]; break;
            case 1: if (len) work[at] = (unsigned char)Rnd(256); break;
            case 2: if (len) memmove(work + at, work + at + 1, len - at - 1), --len; break;
            case 3: memmove(work + at + 1, work + at, len - at), work[at] = (unsigned char)pool[Rnd(sizeof pool - 2)], ++len; break;
            case 4: if (!Rnd(4)) len = at; break;
            default:  // a piece twice
                k = 1 + Rnd(60);
                if (at + k <= len && len + k < sizeof work) memmove(work + at + k, work + at, len - at), len += k;
            }
        }
        if (it & 1) {  // sign it again, so that the lines themselves are judged
            unsigned end = len;
            int lines = 0;
            while (end && !(work[end - 1] == '\n' && len - end >= 4 && !memcmp(work + end, "end ", 4))) --end;
            if (end) {
                for (k = 0; k < end; ++k) lines += work[k] == '\n';
                len = end + (unsigned)sprintf((char *)work + end, "end %d %016llX\n", lines, PlcFnv(PLC_FNV0, work, end));
            }
        }
        exact = (unsigned char *)malloc(len ? len : 1);
        memcpy(exact, work, len);
        if (NthRead(exact, len, &g_back, &r)) {
            ++accepted;
            CHECK(g_back.id && g_back.n >= 0 && g_back.n <= NTH_MAX && r.why == NTH_OK);
            for (i = 0; i < g_back.n; ++i) {
                CHECK(Allowed(&g_back.t[i]));
                if (i) CHECK(NthCompare(&g_back.t[i - 1], &g_back.t[i]) < 0);
            }
        } else {
            ++refused;
            CHECK(!g_back.n && !g_back.id && r.why > NTH_OK && r.why < NTH_N && r.line >= 0 && r.line <= NTH_LINE_MAX + 1);
        }
        free(exact);
    }
    printf("damaged: %d taken, %d refused\n", accepted, refused);
    CHECK(accepted > 500 && refused > 50000);
}

// ---------------------------------------------------------------- the rooms
static void TestRooms(void)
{
    int w, m, rooms = 0, closed = 0;
    for (w = 2; w <= 8; ++w)
        for (m = 0; m < 64; ++m) {
            rooms += NthRoomOk(w, m, 0);
            closed += NthRoomOk(w, m, 0) && !NthEnemyRoomOk(w, m, 0);
            CHECK(NthRoomOk(w, m, 0) == (w < 6 ? NthRoomOk(w, m, 1) && NthRoomOk(w, m, 2) : NthRoomOk(w, m, 0)));
            if (w >= 6) CHECK(!NthRoomOk(w, m, 1) && !NthRoomOk(w, m, 2) && !NthEnemyRoomOk(w, m, 1));
            if (m >= 50) CHECK(!NthRoomOk(w, m, 0));
        }
    CHECK(rooms == 203 && closed == 33 && NTH_ROOM_COUNT == 203 && NTH_CLOSED_COUNT == 33);
    CHECK(NthRoomOk(2, 1, 1) && NthRoomOk(2, 25, 2) && !NthRoomOk(2, 26, 1) && NthRoomOk(4, 43, 0) && !NthRoomOk(4, 44, 0));
    CHECK(!NthEnemyRoomOk(2, 0x23 - 12, 0) && !NthEnemyRoomOk(4, 33, 1) && NthEnemyRoomOk(2, 6, 0) && NthEnemyRoomOk(5, 4, 2));
    CHECK(!NthRoomOk(1, 1, 0) && !NthRoomOk(9, 1, 0) && !NthRoomOk(2, -1, 0) && !NthRoomOk(2, 64, 0) && !NthRoomOk(2, 6, 3) && !NthRoomOk(2, 6, -1));
    CHECK(!NthEnemyRoomOk(1, 1, 0) && !NthEnemyRoomOk(9, 1, 0));
    for (m = 0; m < 16; ++m) CHECK(NthItemOk(m) == (NthItemText(m) != NULL) && NthItemOk(m) == PlcItemOk((unsigned)m));
    CHECK(NTH_ITEMS == 9 && NTH_KINDS == 21 && !NthItemOk(-1));
    for (m = 0; m < NTH_KINDS; ++m) CHECK(NthKindFind(kNthKinds[m].type, kNthKinds[m].look) == m);
}

// ---------------------------------------------------------------- v3.115.0 X3: which kind where, and a Wall Man's wall
static void TestKindRooms(void)
{
    int w, r, k, n5 = 0, n6 = 0, n9 = 0, n12 = 0;
    for (w = 2; w <= 8; ++w)
        for (r = 0; r < 64; ++r)
            for (k = 0; k < NTH_KINDS; ++k) {
                const int t = kNthKinds[k].type, ok = NthKindRoomOk(t, w, r);
                if (t == 6) n6 += ok; else if (t == 5) n5 += !ok; else if (t == 9) n9 += !ok; else if (t == 12) n12 += !ok; else CHECK(ok);
            }
    CHECK(n5 == 1 && !NthKindRoomOk(5, 8, 10) && NthKindRoomOk(5, 8, 17) && NthKindRoomOk(5, 4, 40));
    CHECK(n6 == 2 && n9 == 1 && NthKindRoomOk(6, 5, 17) && NthKindRoomOk(6, 7, 32) && !NthKindRoomOk(9, 2, 3) && NthKindRoomOk(9, 2, 4));
    CHECK(n12 == 2 && !NthKindRoomOk(12, 2, 3) && NthKindRoomOk(12, 2, 4) && NthKindRoomOk(12, 3, 3) && NthKindRoomOk(11, 2, 3) && NthKindRoomOk(13, 2, 3));  // v3.120.0 GHOST
    CHECK(NthEnemyRoomOk(5, 17, 0) && NthEnemyRoomOk(7, 32, 0));
}
static float g_box[8][6];  // solid: from x y z, to x y z
static int g_boxN, g_tilt;
static int BoxRay(void *ctx, const float *a, const float *b, float *hit, float *n)
{
    float best = 2.0f;
    int i, k;
    (void)ctx;
    for (i = 0; i < g_boxN; ++i) {
        float in = -1.0f, out = 2.0f;
        int ax = -1;
        for (k = 0; k < 3; ++k) {
            const float d = b[k] - a[k];
            float s, e, h;
            if (d == 0.0f) { if (a[k] <= g_box[i][k] || a[k] >= g_box[i][3 + k]) { in = 3.0f; break; } continue; }
            s = (g_box[i][k] - a[k]) / d, e = (g_box[i][3 + k] - a[k]) / d;
            if (s > e) h = s, s = e, e = h;
            if (s > in) in = s, ax = k;
            if (e < out) out = e;
        }
        if (in >= out || out < 0.0f || in > 1.0f) continue;
        if (in < 0.0f) return -1;
        if (in < best) best = in, n[0] = n[1] = n[2] = 0.0f, n[ax] = b[ax] > a[ax] ? -1.0f : 1.0f;
    }
    if (best > 1.0f) return 0;
    if (g_tilt) n[1] = 0.5f;
    for (k = 0; k < 3; ++k) hit[k] = a[k] + (b[k] - a[k]) * best;
    return 1;
}
static void Box(float x0, float y0, float z0, float x1, float y1, float z1) { float *b = g_box[g_boxN++]; b[0] = x0, b[1] = y0, b[2] = z0, b[3] = x1, b[4] = y1, b[5] = z1; }
static int Wall(float x, float z, float *p, float *t) { const float f[3] = { x, 0, z }; p[0] = p[1] = p[2] = *t = 7; return NthWallNear(BoxRay, NULL, f, 300, p, t); }
static int Is3(const float *p, float x, float y, float z) { return fabsf(p[0] - x) < 0.6f && fabsf(p[1] - y) < 0.6f && fabsf(p[2] - z) < 0.6f; }
static void TestWall(void)
{
    const float half = 1.5707963f;
    float p[3], t, q[3] = { 1000, -200, 50 };
    g_boxN = 0, Box(1000, -700, -2000, 1100, 0, 2000);
    CHECK(Wall(800, 50, p, &t) && Is3(p, 1000, -200, 50) && fabsf(t + half) < 0.001f);                      // straight out of it, 200 up
    CHECK(Wall(705, 50, p, &t) && !Wall(690, 50, p, &t) && !Wall(1050, 50, p, &t) && !Wall(-5000, 0, p, &t));  // near; not from inside it
    CHECK(Wall(1300, 50, p, &t) && Is3(p, 1100, -200, 50) && fabsf(t - half) < 0.001f);                     // the other side of it
    CHECK(NthWallAt(BoxRay, NULL, q, -half) && NthWallAt(BoxRay, NULL, q, -half + 0.2f) && !NthWallAt(BoxRay, NULL, q, -half + 0.5f) && !NthWallAt(BoxRay, NULL, q, half) && !NthWallAt(BoxRay, NULL, q, 0));
    q[0] = 990; CHECK(NthWallAt(BoxRay, NULL, q, -half)); q[0] = 960; CHECK(!NthWallAt(BoxRay, NULL, q, -half)); q[0] = 1040; CHECK(!NthWallAt(BoxRay, NULL, q, -half));
    g_tilt = 1; CHECK(!Wall(800, 50, p, &t)); g_tilt = 0;                                                    // a slope is no wall
    Box(600, -700, -2000, 650, 0, 2000); CHECK(Wall(800, 50, p, &t) && Is3(p, 650, -200, 50) && Wall(830, 50, p, &t) && Is3(p, 1000, -200, 50));  // the nearest
    g_boxN = 0, Box(1000, -420, -2000, 1100, 0, 2000); CHECK(!Wall(800, 50, p, &t));                        // too low for his stain
    g_boxN = 0, Box(1000, -700, -2000, 1100, 0, 100), Box(1015, -700, 100, 1100, 0, 2000);                  // a step in the wall: to one side of it
    CHECK(Wall(800, 90, p, &t) && Is3(p, 1000, -200, 10) && Wall(800, 110, p, &t) && Is3(p, 1000, -200, -10) && Wall(800, 185, p, &t) && Is3(p, 1015, -200, 185));
    g_boxN = 0, Box(1000, -700, -2000, 1100, 0, 2000), Box(900, -100, -2000, 1000, 0, 2000);                // a low bench before it is no matter
    CHECK(Wall(800, 50, p, &t) && Is3(p, 1000, -200, 50));
    Box(950, -400, 0, 1000, 0, 100); CHECK(Wall(800, 80, p, &t) && Is3(p, 1000, -200, 200) && !Wall(800, 50, p, &t));  // a cupboard is: beside it, or nowhere near
    g_boxN = 0, Box(1000, -700, -2000, 1100, 0, 2000), Box(840, -700, 35, 850, 0, 65);                      // a post between: not behind it
    CHECK(Wall(800, 50, p, &t) && Is3(p, 1000, -200, 130));
}

// ---------------------------------------------------------------- the save bits
static unsigned char g_block[NTH_BLOCK_BYTES + 16], g_used[NTH_BLOCK_BYTES];
static void TestBits(void)
{
    int sort, w, m, s;
    unsigned off, i, n = 0, ours = 0;
    unsigned char mask;
    CHECK(NTH_BLOCK_BYTES == 5200 && NTH_BLOCK_VA + NTH_MARK_AT == 0x1079A60u);
    CHECK(NthBit(NTH_ITEM, 2, 1, 1, &off, &mask) && off == 2 * 400 + 8 + 3 && mask == 0x80);       // bit 31
    CHECK(NthBit(NTH_ITEM, 2, 1, 8, &off, &mask) && off == 2 * 400 + 8 + 4 && mask == 0x40);       // bit 38
    CHECK(NthBit(NTH_ENEMY, 8, 49, 1, &off, &mask) && off == 8 * 400 + 392 + 5 && mask == 0x04);   // bit 42
    CHECK(NthBit(NTH_ENEMY, 8, 49, 8, &off, &mask) && off == 8 * 400 + 392 + 6 && mask == 0x02);   // bit 49
    for (sort = 0; sort < 2; ++sort)
        for (w = 2; w <= 8; ++w)
            for (m = 1; m < 50; ++m)
                for (s = 1; s <= 8; ++s) {
                    CHECK(NthBit(sort, w, m, s, &off, &mask));
                    CHECK(off < NTH_MARK_AT && off / 400 == (unsigned)w && off % 400 / 8 == (unsigned)m && !(g_used[off] & mask));
                    g_used[off] |= mask, ++n;
                }
    CHECK(n == 2 * 7 * 49 * 8);
    for (i = 0; i < sizeof kStockBits / sizeof *kStockBits; ++i) {
        const unsigned char *k = kStockBits[i];
        CHECK(!(g_used[(k[0] * 50 + k[1]) * 8 + k[2] / 8] & (1 << k[2] % 8)));
        CHECK(!(k[0] == 12 && k[1] == 49));
    }
    CHECK(sizeof kStockBits / sizeof *kStockBits > 200);
    // bounds
    {
        static const int bad[][4] = { { -1, 2, 1, 1 }, { 2, 2, 1, 1 }, { 0, 1, 1, 1 }, { 0, 9, 1, 1 }, { 1, 2, 0, 1 }, { 1, 2, 50, 1 },
                                      { 0, 2, 1, 0 }, { 0, 2, 1, 9 }, { 1, 2, -1, 1 } };
        for (i = 0; i < sizeof bad / sizeof *bad; ++i) {
            memset(g_block, 0xFF, sizeof g_block);
            CHECK(!NthBit(bad[i][0], bad[i][1], bad[i][2], bad[i][3], &off, &mask));
            CHECK(!NthBitTest(g_block, NTH_BLOCK_BYTES, bad[i][0], bad[i][1], bad[i][2], bad[i][3]));
            memset(g_block, 0, sizeof g_block);
            CHECK(!NthBitSet(g_block, NTH_BLOCK_BYTES, bad[i][0], bad[i][1], bad[i][2], bad[i][3]));
            for (off = 0; off < sizeof g_block && !g_block[off]; ++off) {}
            CHECK(off == sizeof g_block);
        }
    }
    memset(g_block, 0, sizeof g_block);
    CHECK(!NthBitSet(g_block, NTH_BLOCK_BYTES - 1, NTH_ITEM, 2, 1, 1) && !g_block[811]);
    CHECK(!NthBitTest(g_block, NTH_BLOCK_BYTES, NTH_ITEM, 2, 1, 1));
    CHECK(NthBitSet(g_block, NTH_BLOCK_BYTES, NTH_ITEM, 2, 1, 1) && g_block[811] == 0x80);
    CHECK(NthBitTest(g_block, NTH_BLOCK_BYTES, NTH_ITEM, 2, 1, 1) && !NthBitTest(g_block, NTH_BLOCK_BYTES - 1, NTH_ITEM, 2, 1, 1));
    CHECK(!NthBitTest(g_block, NTH_BLOCK_BYTES, NTH_ENEMY, 2, 1, 1));
    // clear all of ours, and nothing else
    memset(g_block, 0xFF, sizeof g_block);
    CHECK(!NthClearOurs(g_block, NTH_BLOCK_BYTES - 1) && g_block[811] == 0xFF);
    CHECK(NthClearOurs(g_block, NTH_BLOCK_BYTES));
    for (i = 0; i < sizeof g_block; ++i) {
        CHECK(g_block[i] == (unsigned char)(i < NTH_BLOCK_BYTES ? ~g_used[i] : 0xFF));
        ours += i < NTH_BLOCK_BYTES && g_used[i];
    }
    CHECK(ours == 7 * 49 * 4);
    // the mark
    memset(g_block, 0, sizeof g_block);
    CHECK(!NthMarkIs(g_block, NTH_BLOCK_BYTES, 5) && !NthMarkPut(g_block, NTH_BLOCK_BYTES - 1, 5) && !NthMarkPut(g_block, NTH_BLOCK_BYTES, 0));
    CHECK(!g_block[NTH_MARK_AT]);
    CHECK(NthMarkPut(g_block, NTH_BLOCK_BYTES, 5) && NthMarkIs(g_block, NTH_BLOCK_BYTES, 5));
    CHECK(!memcmp(g_block + NTH_MARK_AT, "NTW1\5\0\0\0", 8));
    CHECK(!NthMarkIs(g_block, NTH_BLOCK_BYTES, 6) && !NthMarkIs(g_block, NTH_BLOCK_BYTES, 0) && !NthMarkIs(g_block, NTH_BLOCK_BYTES - 1, 5));
    g_block[NTH_MARK_AT] ^= 1;
    CHECK(!NthMarkIs(g_block, NTH_BLOCK_BYTES, 5));
    memset(g_block, 0xFF, sizeof g_block);
    CHECK(!NthBlockSync(g_block, NTH_BLOCK_BYTES, 0) && !NthBlockSync(g_block, NTH_BLOCK_BYTES - 1, 5) && g_block[811] == 0xFF);
    CHECK(NthBlockSync(g_block, NTH_BLOCK_BYTES, 5) && NthMarkIs(g_block, NTH_BLOCK_BYTES, 5) && g_block[811] == 0x7F);
    CHECK(NthBitSet(g_block, NTH_BLOCK_BYTES, NTH_ITEM, 2, 1, 1));
    CHECK(!NthBlockSync(g_block, NTH_BLOCK_BYTES, 5) && g_block[811] == 0xFF);
    CHECK(NthBlockSync(g_block, NTH_BLOCK_BYTES, 6) && g_block[811] == 0x7F && NthMarkIs(g_block, NTH_BLOCK_BYTES, 6));
}

// ---------------------------------------------------------------- ids
static void TestIds(void)
{
    int m, s, k, room, slot;
    unsigned low, ours = 0;
    CHECK(NthEnemyId(6, 1) == 0x1E001BC4u);
    for (m = -1; m <= 64; ++m)
        for (s = -1; s <= 10; ++s) {
            const unsigned id = NthEnemyId(m, s);
            if (m < 1 || m > 49 || s < 1 || s > 8) {
                CHECK(!id);
                continue;
            }
            CHECK(id == (0x1E000000u | (unsigned)m << 10 | (unsigned)(240 + s) << 2));
            room = slot = -5;
            CHECK(NthIsOurId(id) && NthIdParts(id, &room, &slot) && room == m && slot == s);
            CHECK(EnmIsCopyId(id) && !(id & 3u));
            CHECK(!NthIsOurId(id | 1u) && !NthIsOurId(id | 2u) && !NthIsOurId(id | 3u) && !NthIsOurId(id | 0x10000u) && !NthIsOurId(id | 0x80000000u));
        }
    for (m = 0; m < 64; ++m)
        for (s = 0; s < 256; ++s)
            for (k = 1; k <= 3; ++k) CHECK(!NthIsOurId(EnmCopyId(m, s, k)));
    for (low = 0; low < 0x1000000u; ++low) ours += (unsigned)NthIsOurId(0x1E000000u | low);
    CHECK(ours == 49 * 8);
    CHECK(!NthIsOurId(0) && !NthIsOurId(0xFFFF0001u) && !NthIsOurId(0x02060000u | 241u << 2));
}

// ---------------------------------------------------------------- v3.120.0 GHOST: the victims' ghosts and their Swords
static unsigned char g_pins[NTH_PINS * NTH_PIN_SIZE];
static void Pin(int i, int world, int room, unsigned id) { int v[2]; v[0] = world, v[1] = room; memcpy(g_pins + NTH_PIN_SIZE * i, v, 8), memcpy(g_pins + NTH_PIN_SIZE * i + 0x30, &id, 4); }
static void TestGhosts(void)
{
    static const int kind[6][2] = { { 11, 0 }, { 11, 1 }, { 11, 2 }, { 11, 3 }, { 12, 1 }, { 13, 1 } };
    static NthKept k[NTH_PINS], was[NTH_PINS];
    NthThing t = { 0 };
    NthResult r;
    unsigned char rec[NTH_REC], bad[NTH_REC];
    float p[3] = { 700.0f, 0.0f, -300.0f }, f[8], nan;
    unsigned n, id;
    int i, room, slot;
    for (i = 0; i < 6; ++i) CHECK(NthKindFind(kind[i][0], kind[i][1]) == 11 + i && NthGhostKind(kind[i][0]) && !strncmp(kNthKinds[11 + i].name, "Victim ", 7));
    for (i = 0; i < 11; ++i) CHECK(!NthGhostKind(kNthKinds[i].type));
    CHECK(NthKindFind(12, 0) == 17 && NthKindFind(13, 0) == 18 && NthKindFind(15, 0) == 19 && NthKindFind(11, 4) < 0 && NthKindFind(14, 0) == 20 && NTH_KINDS == 21 && NthKindFind(14, 1) < 0 && NthKindFind(15, 1) < 0);  // v3.121.0 NAMED: Cynthia, Jasper, Richard; v3.122.0 ANYGHOST: Andrew, the last
    for (i = 0; i < NTH_KINDS; ++i) CHECK(NthNamedKind(kNthKinds[i].type, kNthKinds[i].look) == (i >= 17));
    // the file: two ghosts of two worlds with one room number and slot are refused; every other mixture is as before
    CHECK(Good(HEAD "enemy 2 6 1 0 11 0 0 0 0 0\nenemy 2 6 2 0 13 1 0 0 0 0\nenemy 3 6 3 0 12 1 0 0 0 0\n") && g_back.n == 3);
    CHECK(Good(HEAD "enemy 2 6 1 0 11 0 0 0 0 0\nenemy 3 6 1 0 10 0 0 0 0 0\n") && Good(HEAD "enemy 2 6 1 0 10 0 0 0 0 0\nenemy 3 6 1 0 11 0 0 0 0 0\n"));
    CHECK(Good(HEAD "enemy 2 6 1 0 10 0 0 0 0 0\nenemy 3 6 1 0 10 0 0 0 0 0\n") && Good(HEAD "enemy 2 6 1 0 11 0 0 0 0 0\nitem 3 6 1 0 9 0 0 0 0\n"));
    BAD(HEAD "enemy 2 6 1 0 11 0 0 0 0 0\nenemy 3 6 1 0 13 1 0 0 0 0\n", NTH_TWIN, 4);
    BAD(HEAD "enemy 2 3 1 0 12 1 0 0 0 0\n", NTH_KINDROOM, 3);
    // v3.121.0 NAMED: one of each in a room, whatever the visits; each beside the others, the victims, and once more in another room
    CHECK(Good(HEAD "enemy 2 6 1 0 12 0 0 0 0 0\nenemy 2 6 2 0 13 0 0 0 0 0\nenemy 2 6 3 0 15 0 0 0 0 0\nenemy 2 6 4 0 12 1 0 0 0 0\nenemy 2 6 5 0 13 1 0 0 0 0\nenemy 2 6 6 0 12 1 0 0 0 0\nenemy 2 7 1 0 12 0 0 0 0 0\nenemy 3 6 7 0 12 0 0 0 0 0\n") && g_back.n == 8);
    BAD(HEAD "enemy 2 6 1 0 12 0 0 0 0 0\nenemy 2 6 2 0 10 0 0 0 0 0\nenemy 2 6 3 0 12 0 0 0 0 0\n", NTH_NAMED, 5);
    BAD(HEAD "enemy 2 6 1 0 13 0 0 0 0 0\nenemy 2 6 2 0 13 0 0 0 0 0\n", NTH_NAMED, 4);
    BAD(HEAD "enemy 2 6 1 1 15 0 0 0 0 0\nenemy 2 6 2 2 15 0 0 0 0 0\n", NTH_NAMED, 4);
    BAD(HEAD "enemy 2 6 1 0 15 0 0 0 0 0\nenemy 3 6 1 0 12 0 0 0 0 0\n", NTH_TWIN, 4);
    BAD(HEAD "enemy 2 3 1 0 12 0 0 0 0 0\n", NTH_KINDROOM, 3);
    // v3.122.0 ANYGHOST: Andrew beside the others, one of him in a room, a look he has not
    CHECK(Good(HEAD "enemy 2 6 1 0 14 0 0 0 0 0\nenemy 2 6 2 0 15 0 0 0 0 0\nenemy 4 8 1 0 14 0 0 0 0 0\n") && g_back.n == 3 && g_back.t[0].type == 14);
    BAD(HEAD "enemy 4 8 1 1 14 0 0 0 0 0\nenemy 4 8 2 2 14 0 0 0 0 0\n", NTH_NAMED, 4);
    BAD(HEAD "enemy 2 6 1 0 14 1 0 0 0 0\n", NTH_KIND, 3);
    {   // the flags: whose create touches which, and a flag borrowed for one call
        unsigned char fl[256], before[256];
        int ty, lk, w, b, m;
        for (ty = 0; ty < 18; ++ty) for (lk = 0; lk < 4; ++lk) for (w = 2; w <= 8; ++w)
            CHECK(NthFlagOf(ty, lk, w) == (ty == 11 && w == 4 ? 0x2D3 : ty == 13 && lk == 1 ? 0x23B : ty == 12 && lk == 0 ? 0x13E : 0) && NthFlagRec(ty, lk) == (ty != 13 ? 0 : lk ? 0x23B : 0x236));
        CHECK(NthFlagAsked(0x13E) && !NthFlagAsked(0x2D3) && !NthFlagAsked(0x23B));
        for (b = 0; b < 2048; b += 7) for (m = 0; m < 8; ++m) {  // m: set before, asked, the game sets it meanwhile
            const int set = m & 1, ask = m >> 1 & 1;
            int old;
            for (w = 0; w < 256; ++w) fl[w] = (unsigned char)(w * 37);
            if (set) fl[b / 8] |= 1 << (b & 7); else fl[b / 8] &= ~(1 << (b & 7));
            memcpy(before, fl, sizeof before), old = NthFlagHold(fl, b, ask);
            CHECK(old == set && (fl[b / 8] >> (b & 7) & 1) == (set | ask));
            if (m & 4) fl[b / 8] |= 1 << (b & 7);
            fl[(b / 8 + 1) & 255] ^= 0x55, before[(b / 8 + 1) & 255] ^= 0x55;  // (another flag that changes meanwhile stays changed)
            NthFlagBack(fl, b, old);
            CHECK(!memcmp(fl, before, sizeof before));
        }
    }
    BAD(HEAD "enemy 2 6 1 0 15 1 0 0 0 0\n", NTH_KIND, 3);
    memset(&g_list, 0, sizeof g_list), g_list.id = 7, g_list.n = 2;
    t.sort = NTH_ENEMY, t.world = 2, t.room = 6, t.slot = 4, t.type = 15, g_list.t[0] = t, t.slot = 2, g_list.t[1] = t;
    CHECK(!NthWrite(&g_list, g_text, sizeof g_text, &r) && r.why == NTH_NAMED && r.line == 2 && NthNamedTwin(g_list.t, 2, &t) == 0);
    g_list.t[1].type = 13; CHECK(NthWrite(&g_list, g_text, sizeof g_text, &r)); g_list.t[1].type = 15, g_list.t[1].room = 7; CHECK(NthWrite(&g_list, g_text, sizeof g_text, &r)); memset(&t, 0, sizeof t);
    memset(&g_list, 0, sizeof g_list), g_list.id = 7, g_list.n = 2;
    t.sort = NTH_ENEMY, t.world = 2, t.room = 6, t.slot = 1, t.type = 11, g_list.t[0] = t, t.world = 3, t.type = 12, t.look = 1, g_list.t[1] = t;
    CHECK(!NthWrite(&g_list, g_text, sizeof g_text, &r) && r.why == NTH_TWIN && r.line == 2);
    g_list.t[1].slot = 2, n = NthWrite(&g_list, g_text, sizeof g_text, &r); CHECK(n && NthRead((const unsigned char *)g_text, n, &g_back, &r) && g_back.n == 2);
    CHECK(NthGhostTwin(g_list.t, 2, 5, 6, 2) == 1 && NthGhostTwin(g_list.t, 2, 3, 6, 2) < 0 && NthGhostTwin(g_list.t, 2, 5, 6, 3) < 0 && NthGhostTwin(g_list.t, 2, 5, 7, 2) < 0);
    // the record of one that lies at its Sword
    t.world = 2, t.room = 6, t.slot = 1, t.type = 13, t.look = 1, id = NthEnemyId(6, 1);
    NthLie(rec, &t, id, p, 1.0f), memcpy(f, rec, sizeof f);
    CHECK(NthRecGood(rec) && f[0] == 700.0f && f[1] == 0.0f && f[2] == -300.0f && f[4] == 0.0f && f[6] == 0.0f && fabsf(f[5] * f[5] + f[7] * f[7] - 1.0f) < 1e-6f);
    CHECK(NthRecId(rec) == id && NthRecShort(rec, 0x24) == 13 && NthRecShort(rec, 0x26) == NTH_PINNED && rec[0x33] == 1 && rec[0x34] == 5 && rec[0x35] == 0x17 && rec[0x36] == 2 && rec[0x37] == 6);
    t.type = 15, t.look = 0, NthLie(bad, &t, id, p, 1.0f); CHECK(NthRecGood(bad) && bad[0x33] == 0 && bad[0x34] == 4 && bad[0x35] == 0x1C);  // v3.121.0 NAMED: Richard, Cynthia, Jasper
    t.type = 14, NthLie(bad, &t, id, p, 1.0f); CHECK(NthRecGood(bad) && NthRecShort(bad, 0x24) == 14 && bad[0x33] == 0 && bad[0x34] == 8 && bad[0x35] == 0x17);  // v3.122.0 ANYGHOST
    t.type = 12, NthLie(bad, &t, id, p, 1.0f); CHECK(NthRecGood(bad) && bad[0x34] == 2 && bad[0x35] == 0x20); t.type = 13, NthLie(bad, &t, id, p, 1.0f); CHECK(NthRecGood(bad) && bad[0x34] == 5 && bad[0x35] == 0x17); t.look = 1;
    memcpy(bad, rec, sizeof bad), bad[0x26] = 0x0A; CHECK(!NthRecGood(bad));
    memcpy(bad, rec, sizeof bad), bad[0x37] = 7; CHECK(!NthRecGood(bad));
    memcpy(bad, rec, sizeof bad), bad[0x36] = 9; CHECK(!NthRecGood(bad));
    memcpy(bad, rec, sizeof bad), bad[0x24] = 10; CHECK(!NthRecGood(bad));
    n = 0x7FC00000u, memcpy(&nan, &n, 4), memcpy(bad, rec, sizeof bad), memcpy(bad + 8, &nan, 4); CHECK(!NthRecGood(bad));
    // the store: by id and world, only under a Sword; a new record takes the old one's place, one without its Sword gives its place up
    memset(k, 0, sizeof k); CHECK(!NthKeptPut(k, g_pins, rec, 1.0f) && NthKeptFind(k, id, 2) < 0);
    Pin(17, 2, 6, id); CHECK(NthPinAt(g_pins, id, 2, 6) == 17 && NthPinAt(g_pins, id, 3, 6) < 0 && NthPinAt(g_pins, id, 2, 7) < 0);
    CHECK(NthKeptPut(k, g_pins, rec, 1.0f) && NthKeptPut(k, g_pins, rec, 2.0f) && NthKeptFind(k, id, 2) == 0 && k[0].clock == 2.0f && !k[1].used && NthKeptFind(k, id, 3) < 0);
    memcpy(bad, rec, sizeof bad), bad[0x26] = 0x0A; CHECK(!NthKeptPut(k, g_pins, bad, 3.0f) && NthKeptFind(k, id, 2) < 0);  // it lies there beaten: the Sword's record is over
    for (i = 0; i < NTH_PINS; ++i) {
        room = 6 + i / 8, slot = 1 + i % 8, t.room = (unsigned char)room, id = NthEnemyId(room, slot);
        Pin(i, 2, room, id), NthLie(rec, &t, id, p, 0.0f);
        CHECK(NthKeptPut(k, g_pins, rec, (float)i));
    }
    for (i = 0; i < NTH_PINS; ++i) CHECK(NthKeptFind(k, NthEnemyId(6 + i / 8, 1 + i % 8), 2) == i);
    memcpy(was, k, sizeof k), Pin(4, 0, 0, 0), Pin(4, 5, 20, NthEnemyId(20, 1)), t.world = 5, t.room = 20, NthLie(rec, &t, NthEnemyId(20, 1), p, 0.0f);
    CHECK(NthKeptPut(k, g_pins, rec, 9.0f) && NthKeptFind(k, NthEnemyId(20, 1), 5) == 4); was[4] = k[4]; CHECK(!memcmp(was, k, sizeof k));
}

int main(void)
{
    TestGhosts();
    TestRefusals();
    TestKindRooms(), TestWall();
    TestRoundTrip();
    TestDamaged();
    TestRooms();
    TestBits();
    TestIds();
    printf("newthings: %d checks, %d failed\n", g_checks, g_fails);
    return g_fails ? 1 : 0;
}
