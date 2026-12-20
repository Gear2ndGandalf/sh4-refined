// v3.82.1 JF3821: native test of src\jflame_sim.h (test\build_jflame_test.cmd). The crash of 2026-12-19 21:14:01 (a Jasper
// made in Subway 2:2, where file F000F0BF is not loaded: 0x4C5570 read his flame picture at NULL) is the NO_IMAGE case.
#include <stdio.h>
#include "../src/jflame_sim.h"
#include "../src/efsafe_sim.h"

static int g_fail, g_n;
#define CHECK(c, ...) do { ++g_n; if (!(c)) { ++g_fail; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

// v3.82.1 fix 2: enemies.inc GfArriveGate's decision for an UNTAGGED record the stock rule answered r: gateOn = the hidden
// GhostArriveFiles, jf = EnmJfHere's verdict for the record (JF_OK for every type but Jasper 0D v0), own = his create files
// resident (EnmCreateFilesHere: 1 / 0, -2 = the test faulted). EnmLoadedHere = jf == JF_OK && own.
static int Gate(int gateOn, int r, int jf, int own)
{
    const int full = own == -2 ? -2 : (jf == JF_OK && own == 1) ? 1 : 0;
    const int files = gateOn && r ? (JfArriveSkipsFlames(jf) ? own : full) : -1;
    if (files == -2) return 0;  // (unknown files fail closed: V3633-001)
    return GfArriveAnswer(GfArriveVerdictJf(gateOn, r, 0, files, JfArriveRefuses(jf)), r);
}
static void ArriveTests(void)
{
    int g, r, own, jf;
    // the helpers over every verdict
    CHECK(!JfArriveRefuses(JF_OK) && JfArriveRefuses(JF_NO_IMAGE) && !JfArriveRefuses(JF_NOT_STOCK) && JfArriveRefuses(JF_FAULT),
          "refused whatever the switch: no picture, a fault");
    CHECK(!JfArriveSkipsFlames(JF_OK) && !JfArriveSkipsFlames(JF_NO_IMAGE) && JfArriveSkipsFlames(JF_NOT_STOCK) &&
              !JfArriveSkipsFlames(JF_FAULT), "the flames left out: getters not stock only");
    for (g = 0; g < 2; ++g)
        for (own = 0; own < 2; ++own) {
            // a stock no stays a no, whoever he is
            for (jf = 0; jf < JF_N; ++jf) CHECK(Gate(g, 0, jf, own) == 0, "stock no (gate %d jf %d own %d)", g, jf, own);
            // every other type (JF_OK): v3.82.0 / round 1 unchanged: with the switch on, the files test; off, the game's yes
            CHECK(Gate(g, 1, JF_OK, own) == (g ? own : 1), "JF_OK gate %d own %d: the old rule", g, own);
            // JF-A-001: Jasper without his pictures (or a fault) is refused with the switch on AND off
            CHECK(Gate(g, 1, JF_NO_IMAGE, own) == 0, "Jasper no picture, gate %d own %d: refused", g, own);
            CHECK(Gate(g, 1, JF_FAULT, own) == 0, "Jasper fault, gate %d own %d: refused", g, own);
            // JF-C-001: getters not stock: the game's own Jasper gets v3.82.0's answer (his create files; off = the game's yes)
            CHECK(Gate(g, 1, JF_NOT_STOCK, own) == (g ? own : 1), "Jasper not stock, gate %d own %d: v3.82.0's answer", g, own);
        }
    // round 1 gave a game-made Jasper with his create files a no when the getters are not stock (Codex JF-C-001): now a yes
    CHECK(Gate(1, 1, JF_NOT_STOCK, 1) == 1, "JF-C-001: the stock Jasper in his own room with another mod's getters: let in");
    // the switch's opt-out meaning for every other test: off = the stock answer, even without files
    CHECK(Gate(0, 1, JF_OK, 0) == 1, "GhostArriveFiles=0: other types keep the game's yes");
    // faulted files test: kept out (on); off = no files test at all
    CHECK(Gate(1, 1, JF_OK, -2) == 0 && Gate(1, 1, JF_NOT_STOCK, -2) == 0, "a faulted files test: kept out");
    CHECK(Gate(0, 1, JF_NOT_STOCK, -2) == 1, "off: no files test (the game's yes)");
    // a tagged ghost: its own branch (EfTagAdmitFiles), never this verdict
    for (r = 0; r < 2; ++r)
        CHECK(GfArriveVerdictJf(1, r, 1, 0, 1) == GF_ARRIVE_STOCK && GfArriveVerdictJf(0, r, 1, 0, 1) == GF_ARRIVE_STOCK, "tagged %d", r);
}

int main(void)
{
    int t, v;
    // who needs the flame slots: Jasper 0D v0 only (the old man 0D v1 has no flames: en_47dc40.c:1284)
    CHECK(JfNeedsFlames(0x0D, 0) == 1, "Jasper needs them");
    CHECK(JfNeedsFlames(0x0D, 1) == 0, "0D v1 does not");
    for (t = 0; t <= 0x16; ++t)
        for (v = 0; v < 8; ++v)
            if (!(t == 0x0D && v == 0)) CHECK(!JfNeedsFlames(t, v), "type %02X v%d needs no flames", t, v);
    // image loaded / NULL / a type without the need
    CHECK(JfVerdict(1, 1, JF_SLOTS_ALL, 0) == JF_OK, "every picture here: made");
    CHECK(JfVerdict(1, 1, JF_SLOTS_ALL & ~1u, 0) == JF_NO_IMAGE, "slot 0x0B NULL (the crash): refused");
    CHECK(JfVerdict(1, 1, 0x8u, 0) == JF_NO_IMAGE, "F000F0BF missing, F003F020 here (Subway 2:2): refused");
    CHECK(JfVerdict(1, 1, 0u, 0) == JF_NO_IMAGE, "nothing here: refused");
    for (v = 0; v < (int)JF_SLOTS_ALL; ++v) CHECK(JfVerdict(1, 1, (unsigned)v, 0) == JF_NO_IMAGE, "images %X: refused", v);
    CHECK(JfVerdict(1, 1, JF_SLOTS_ALL | 0xF0u, 0) == JF_OK, "bits above the four slots change nothing");
    CHECK(JfVerdict(0, 1, 0u, 0) == JF_OK, "a type without the need: never refused (no picture asked)");
    CHECK(JfVerdict(0, -1, 0u, 1) == JF_OK, "a type without the need: not even when the getters are not stock");
    // fail closed: getters not stock / not known / a fault
    CHECK(JfVerdict(1, -1, JF_SLOTS_ALL, 0) == JF_NOT_STOCK, "getters not stock: refused");
    CHECK(JfVerdict(1, 0, JF_SLOTS_ALL, 0) == JF_NOT_STOCK, "getters not checked: refused");
    CHECK(JfVerdict(1, 1, JF_SLOTS_ALL, 1) == JF_FAULT, "a fault: refused");
    // the table: slots 0x0B..0x0E, 16 bytes a slot, the stock getters
    CHECK(JF_SLOT_FIRST == 0x0B && JF_SLOT_N == 4, "slots");
    CHECK(JF_TABLE_VA + 16u * JF_SLOT_FIRST == 0x617C28u, "slot 0x0B's entry at 00617C28 (the crash's esi 00FD123C = 00FD1134 + 11 * 0x18)");
    CHECK(kJfGetter[0] == 0x4C4FA0 && kJfGetter[1] == 0x4C4FB0 && kJfGetter[2] == 0x4C4FC0 && kJfGetter[3] == 0x4C4F80, "getters");
    CHECK(0xFD1134u + 11u * 0x18u == 0xFD123Cu, "the size table's element 0x0B is the crash's esi");
    for (v = 0; v < JF_N; ++v) CHECK(kJfWhy[v] && kJfWhy[v][0], "why %d", v);
    ArriveTests();
    printf("jflame_sim: %d checks, %d failed\n", g_n, g_fail);
    return g_fail ? 1 : 0;
}
