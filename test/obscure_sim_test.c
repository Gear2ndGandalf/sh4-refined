// v3.83 OV: native test of src\obscure_sim.h (test\build_obscure_test.cmd): the Obscure Victims hide decision's truth table
// (option x phase x type x work check x class x kind x placeholder) and the ini words.
#include <stdio.h>
#include <math.h>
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

// v3.84 OB: Seen in Visions: every combination of the v3.83 table x the row's value x Lens x filter x Spirit shaders x the
// see-through draw -> the state, and each part of it
static void RevealTests(void)
{
    static const int kPh[] = { OB_PH_FAULT, 0, 1, 2, 3, 6 };
    // the parts per state (literal: body, shadow, fx, fire, bar, trail, lens)
    static const int kParts[3][OBP_N] = {
        { OBV_GAME, OBV_GAME, OBV_GAME, OBV_GAME, OBV_GAME, OBV_GAME, OBV_GAME },               // OBS_SHOW
        { OBV_HIDDEN, OBV_HIDDEN, OBV_HIDDEN, OBV_HIDDEN, OBV_HIDDEN, OBV_HIDDEN, OBV_HIDDEN },  // OBS_HIDE
        { OBV_FAINT, OBV_HIDDEN, OBV_FAINT, OBV_HIDDEN, OBV_HIDDEN, OBV_HIDDEN, OBV_GAME } };    // OBS_GHOST
    int on, ph, type, wok, cls, act, plc, rv, lens, f, sok, gok, p, nGhost = 0, nShow = 0;
    for (on = 0; on < 2; ++on)
    for (ph = 0; ph < 6; ++ph)
    for (type = -1; type <= 0x13; ++type)
    for (wok = 0; wok < 2; ++wok)
    for (cls = 0; cls < 3; ++cls)
    for (act = 0; act < 2; ++act)
    for (plc = 0; plc < 2; ++plc) {
        const int hide = ObHideDecide(on, kPh[ph], type, wok, cls, act, plc);
        for (rv = -1; rv <= OBR_N; ++rv)
        for (lens = 0; lens < 2; ++lens)
        for (f = 0; f < 14; ++f)
        for (sok = 0; sok < 2; ++sok)
        for (gok = 0; gok < 2; ++gok) {
            const int fc = ObFilterClass(f, sok);
            const int st = ObStateDecide(hide, rv, lens, fc, gok);
            const int spirit = f == 8 && sok, active = lens || spirit;
            int want;
            if (!hide) want = OBS_SHOW;                                   // not obscured: the game's draw
            else if (rv != OBR_SHOWN && rv != OBR_GHOSTLY) want = OBS_HIDE;  // Hidden (or a value out of range)
            else if (!active) want = OBS_HIDE;                            // Night / Mono / IR / Sketch / none without the Lens
            else if (f == 7) want = rv == OBR_SHOWN ? OBS_SHOW : OBS_HIDE;  // Thermal: cold ghosts
            else if (rv == OBR_SHOWN) want = OBS_SHOW;
            else want = gok ? OBS_GHOST : OBS_HIDE;                       // fail closed
            if (st != want) {
                CHECK(0, "on %d ph %d type %02X wok %d cls %d act %d plc %d reveal %d lens %d filter %d spiritOk %d ghostOk %d: %d (want %d)",
                      on, kPh[ph], type, wok, cls, act, plc, rv, lens, f, sok, gok, st, want);
                continue;
            }
            ++g_n;
            if (!on && st != OBS_SHOW) CHECK(0, "Obscure Off: always the game's draw");
            if (rv == OBR_HIDDEN && st != (hide ? OBS_HIDE : OBS_SHOW)) CHECK(0, "Hidden = v3.83");
            if (!lens && f != 8 && st != (hide ? OBS_HIDE : OBS_SHOW)) CHECK(0, "no Lens, no Spirit Vision: v3.83 (filter %d)", f);
            if (f == 7 && st == OBS_GHOST) CHECK(0, "never a faint shape under Thermal");
            if (st == OBS_GHOST && !gok) CHECK(0, "Ghostly without the see-through draw");
            nGhost += st == OBS_GHOST && hide, nShow += st == OBS_SHOW && hide;
            for (p = 0; p < OBP_N; ++p)
                if (ObPart(st, p) != kParts[st][p]) CHECK(0, "state %d part %d: %d (want %d)", st, p, ObPart(st, p), kParts[st][p]);
            g_n += OBP_N;
            if (ObFxK(st, 1.0f) != (st == OBS_SHOW ? 1.0f : st == OBS_GHOST ? OB_FX_K : 0.0f)) CHECK(0, "fx level of state %d", st);
        }
    }
    CHECK(nGhost > 0 && nShow > 0, "both reveals happen (%d ghostly, %d shown)", nGhost, nShow);
    // the named cases (a victim ghost in play: hide = 1)
    CHECK(ObStateDecide(1, OBR_SHOWN, 1, OBF_PLAIN, 1) == OBS_SHOW, "Shown, the Lens: as Obscure Off");
    CHECK(ObStateDecide(1, OBR_SHOWN, 0, OBF_SPIRIT, 1) == OBS_SHOW, "Shown, Spirit Vision: as Obscure Off");
    CHECK(ObStateDecide(1, OBR_GHOSTLY, 0, OBF_SPIRIT, 1) == OBS_GHOST, "Ghostly, Spirit Vision: faint");
    CHECK(ObStateDecide(1, OBR_GHOSTLY, 1, OBF_NIGHT, 1) == OBS_GHOST, "Ghostly, Night Vision + Lens: faint (green)");
    CHECK(ObStateDecide(1, OBR_GHOSTLY, 0, OBF_NIGHT, 1) == OBS_HIDE, "Ghostly, Night Vision alone: hidden");
    CHECK(ObStateDecide(1, OBR_SHOWN, 0, OBF_NIGHT, 1) == OBS_HIDE, "Shown, Night Vision alone: hidden");
    CHECK(ObStateDecide(1, OBR_SHOWN, 1, OBF_THERMAL, 1) == OBS_SHOW, "Shown, Thermal + Lens: as Obscure Off (Thermal hides)");
    CHECK(ObStateDecide(1, OBR_GHOSTLY, 1, OBF_THERMAL, 1) == OBS_HIDE, "Ghostly, Thermal + Lens: hidden");
    CHECK(ObStateDecide(1, OBR_GHOSTLY, 1, OBF_PLAIN, 0) == OBS_HIDE, "Ghostly without 0x45C880: hidden");
    CHECK(ObStateDecide(1, OBR_GHOSTLY, 0, ObFilterClass(OB_FXF_GHOST, 0), 1) == OBS_HIDE, "Spirit Vision chosen but its shaders failed: no reveal");
    CHECK(ObStateDecide(1, OBR_HIDDEN, 1, OBF_SPIRIT, 1) == OBS_HIDE, "Hidden: hidden under every view");
    CHECK(ObStateDecide(0, OBR_HIDDEN, 0, OBF_PLAIN, 0) == OBS_SHOW, "not obscured: drawn");
    CHECK(ObFilterClass(OB_FXF_IRFILM, 1) == OBF_NIGHT && ObFilterClass(OB_FXF_SKETCH, 1) == OBF_NIGHT &&
          ObFilterClass(OB_FXF_NVMONO, 1) == OBF_NIGHT && ObFilterClass(0, 1) == OBF_PLAIN, "filter classes");
    // the body level: 0 < k <= 0.33 with the veil full; 0 with the veil at 0; never above 0.33
    {
        int i;
        float lo = 1.0f, hi = 0.0f;
        for (i = 0; i <= 1200; ++i) {
            const float k = ObGhostK(1.0f, i * 0.01), k0 = ObGhostK(0.0f, i * 0.01), kh = ObGhostK(0.5f, i * 0.01);
            CHECK(k > 0.26f && k <= 0.3301f, "t %.2f: k %.4f", i * 0.01, k);
            CHECK(k0 == 0.0f, "veil 0: nothing");
            CHECK(kh > 0.13f && kh < 0.17f, "veil 0.5: half (%.4f)", kh);
            if (k < lo) lo = k;
            if (k > hi) hi = k;
            if (i) CHECK(fabsf(k - ObGhostK(1.0f, (i - 1) * 0.01)) < 0.002f, "the breath is slow (t %.2f)", i * 0.01);
        }
        CHECK(lo < 0.275f && hi > 0.325f, "the breath spans 0.27 .. 0.33 (%.3f .. %.3f)", lo, hi);
        CHECK(ObGhostK(2.0f, 0.0) <= 0.3301f && ObGhostK(-1.0f, 0.0) == 0.0f, "veil clamped");
        CHECK(ObGhostK(1.0f, -5.0) > 0.0f && ObGhostK(1.0f, 1.0e300) > 0.0f, "a bad clock: still a level");
        CHECK(ObFxK(OBS_GHOST, 0.5f) == OB_FX_K * 0.5f && ObFxK(OBS_HIDE, 1.0f) == 0.0f && ObFxK(OBS_SHOW, 2.0f) == 1.0f, "fx k");
    }
    // the ini words
    {
        int k;
        CHECK(ObRevealOfText("Hidden", &k) == OBR_HIDDEN && k, "Hidden");
        CHECK(ObRevealOfText("shown", &k) == OBR_SHOWN && k, "shown");
        CHECK(ObRevealOfText("GHOSTLY", &k) == OBR_GHOSTLY && k, "GHOSTLY");
        CHECK(ObRevealOfText("2", &k) == OBR_GHOSTLY && k, "2");
        CHECK(ObRevealOfText("0", &k) == OBR_HIDDEN && k, "0");
        CHECK(ObRevealOfText("", &k) == OBR_DEFAULT && !k, "empty: the default, unknown");
        CHECK(ObRevealOfText(NULL, &k) == OBR_DEFAULT && !k, "NULL");
        CHECK(ObRevealOfText("Ghost", &k) == OBR_DEFAULT && !k, "Ghost: unknown");
        CHECK(OBR_DEFAULT == OBR_SHOWN, "the default is Shown (the lead's decision)");
    }
}

int main(void)
{
    TableTests();
    WordTests();
    RevealTests();
    printf("obscure_sim_test: %d checks, %d failed\n", g_n, g_fail);
    return g_fail != 0;
}
