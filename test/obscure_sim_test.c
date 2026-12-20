// v3.83 OV: native test of src\obscure_sim.h (test\build_obscure_test.cmd): the Obscure Victims hide decision's truth table
// (option x phase x type x work check x class x kind x placeholder) and the ini words.
#include <stdio.h>
#include "../src/obscure_sim.h"
#include "../src/veil_sim.h"

static int g_fail, g_n;
#define CHECK(c, ...) do { ++g_n; if (!(c)) { ++g_fail; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

static void TableTests(void)
{
    int on, ph, type, wok, cls, act, plc, hid = 0;
    static const int kPh[] = { OB_PH_FAULT, 0, 1, 2, 3, 6 };
    for (on = 0; on < 2; ++on)
        for (ph = 0; ph < 6; ++ph)
            for (type = -1; type <= 0x13; ++type)
                for (wok = 0; wok < 2; ++wok)
                    for (cls = 0; cls < 3; ++cls)
                        for (act = 0; act < 2; ++act)
                            for (plc = 0; plc < 2; ++plc) {
                                const int r = ObHideDecide(on, kPh[ph], type, wok, cls, act, plc);
                                const int want = on && (kPh[ph] == 0 || kPh[ph] == 2) && type >= 0x0B && type <= 0x0F && wok &&
                                                 (plc || (cls == 2 && act));
                                CHECK(r == want, "on %d phase %d type %02X work %d cls %d actor %d placeholder %d: %d (want %d)",
                                      on, kPh[ph], type, wok, cls, act, plc, r, want);
                                hid += r;
                                if (!on) CHECK(!r, "Off never hides (the byte-for-byte Off rule)");
                            }
    CHECK(hid > 0, "something is hidden while On");
    // the named cases
    CHECK(ObHideDecide(1, 0, 0x0B, 1, 2, 1, 0), "a victim ghost in play: hidden");
    CHECK(ObHideDecide(1, 2, 0x0F, 1, 2, 1, 0), "Richard in the pause: hidden");
    CHECK(!ObHideDecide(1, 1, 0x0E, 1, 2, 1, 0), "Andrew in a cut-scene: drawn");
    CHECK(!ObHideDecide(1, 0, 0x10, 1, 2, 1, 0), "Walter: drawn");
    CHECK(!ObHideDecide(1, 0, 0x11, 1, 2, 1, 0), "the Patient (Richard's code, type 0x11): drawn");
    CHECK(!ObHideDecide(1, 0, 0x0C, 1, 1, 1, 0), "Cynthia as a companion (class 1, hot): drawn");
    CHECK(!ObHideDecide(1, 0, 0x0B, 1, 2, 0, 0), "a class-2 non-actor (wall ghost / haunting): drawn");
    CHECK(ObHideDecide(1, 0, 0x0D, 1, 2, 0, 1), "the arriving placeholder 0x486030 (GVK_WALL kind): hidden");
    CHECK(!ObHideDecide(1, 0, 0x0D, 0, 2, 1, 1), "a placeholder whose work disagrees: drawn");
    CHECK(!ObHideDecide(1, OB_PH_FAULT, 0x0B, 1, 2, 1, 0), "an unread phase: drawn (fail closed)");
    for (type = -1; type <= 0x13; ++type) CHECK(ObVictimType(type) == LvVeiledType(type), "type %02X: the same set as the lens veil", type);
}

static void WordTests(void)
{
    int k;
    CHECK(ObOfText("On", &k) == 1 && k, "On");
    CHECK(ObOfText("on", &k) == 1 && k, "on");
    CHECK(ObOfText("YES", &k) == 1 && k, "YES");
    CHECK(ObOfText("1", &k) == 1 && k, "1");
    CHECK(ObOfText("Off", &k) == 0 && k, "Off");
    CHECK(ObOfText("no", &k) == 0 && k, "no");
    CHECK(ObOfText("0", &k) == 0 && k, "0");
    CHECK(ObOfText("", &k) == 0 && !k, "empty: Off, unknown");
    CHECK(ObOfText(NULL, &k) == 0 && !k, "NULL: Off, unknown");
    CHECK(ObOfText("Onn", &k) == 0 && !k, "Onn: Off, unknown");
    CHECK(ObOfText("O", &k) == 0 && !k, "O: Off, unknown");
    CHECK(ObOfText("On", NULL) == 1, "no known pointer");
}

int main(void)
{
    TableTests();
    WordTests();
    printf("obscure_sim_test: %d checks, %d failed\n", g_n, g_fail);
    return g_fail != 0;
}
