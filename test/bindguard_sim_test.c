// v3.66 IN366: native test of src\bindguard_sim.h (test\build_bindguard_test.cmd; staging/v365_next/input/DESIGN.md r1 1.6)
// and of the stock exe's facts bindguard.inc relies on (read only): the row / pam name tables and the key / pad code tables,
// the Button Config call 0x526C98, the Button Config object's layout as the screen code uses it, InputPollPad's order around
// Refined's OmniSticks site 0x5543C0, the button getters (held = InputDI +0x10, pressed = +0x18 the release edge).
// v3.66 FIX1B R8 (MODES_CUTSCENES_AUDIT_366 R8): BgStickForce / BgStickSelfRead, the exe's digital stick (0x4067C0), the
// stick repeat's one reader (the Map's sheet step), and a poll model of slow stick paths in three layouts on the Map and
// elsewhere (v3.66's first rule kept in the model to show the extra edge).
// Usage: out\bindguard_sim_test.exe [path of the stock sh4.exe] (default SH4Decomp orig\sh4.exe)
#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "../src/bindguard_sim.h"

static int g_fail, g_n;
#define CHECK(c, ...) do { ++g_n; if (!(c)) { ++g_fail; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

static unsigned char *g_exe;
static long g_exeN;
static unsigned char *ReadAll(const char *path, long *n)
{
    FILE *f = fopen(path, "rb");
    unsigned char *b;
    if (!f) return NULL;
    fseek(f, 0, SEEK_END);
    *n = ftell(f);
    fseek(f, 0, SEEK_SET);
    b = (unsigned char *)malloc(*n + 1);
    if (b && fread(b, 1, *n, f) != (size_t)*n) { free(b); b = NULL; }
    if (b) b[*n] = 0;
    fclose(f);
    return b;
}
// the stock exe's sections (md5 15a85581): .text VA - 0x400E00, .rdata VA - 0x401A00, .data VA - 0x402600 (raw part)
static const unsigned char *Va(unsigned long va)
{
    long off = va < 0x5B7000 ? (long)(va - 0x400E00) : va < 0x5D5000 ? (long)(va - 0x401A00) : (long)(va - 0x402600);
    return off >= 0 && off < g_exeN ? g_exe + off : NULL;
}
static unsigned long Dw(unsigned long va) { const unsigned char *p = Va(va); return p ? p[0] | p[1] << 8 | p[2] << 16 | (unsigned long)p[3] << 24 : 0; }

static int g_keyCodes[BG_KEY_N], g_padCodes[BG_PAD_N];

// the stock capture's UNBIND (menu_517560.c:540-559): a code taken from every other row, except the pairs that may share
static void Unbind(int list[BG_ROWS], int row, int code)
{
    int i;
    for (i = 0; i < BG_ROWS; ++i) {
        if (code != list[i]) continue;
        if (row == 12) { if (i != 14 && i != 13 && i != 18) list[i] = -1; }
        else if (row == 14) { if (i != 12 && i != 13) list[i] = -1; }
        else if (row == 13) { if (i != 14 && i != 12) list[i] = -1; }
        else if (row == 10) { if (i != 11) list[i] = -1; }
        else if (row == 18) { if (i != 12) list[i] = -1; }
        else if (row == 11) { if (i != 10) list[i] = -1; }
        else list[i] = -1;
    }
}
static void Capture(int list[BG_ROWS], int row, int code) { Unbind(list, row, code); list[row] = code; }

// GOG's shipped pad layout (input.ini order; buttoncfg.inc's Default) and the stock keys (0x405C00)
static const int kGogPad[BG_ROWS] = { 0x401, 0x403, 0x3480, 0x3580, 1, 3, 0x2001, 0x2003, 0x2004, 0x2002, 0x3080, 0x3080, 0x3180,
                                      0x3980, 0x3980, 0x3780, 0x3A80, 0x3680, 0x3180, 0x3380, 0x3B80, 0x3280, 0x3880, 0x1401, 0x1403,
                                      0x801, 0x803 };
static const int kStockKey[BG_ROWS] = { 0x11, 0x1F, 0x10, 0x12, 0x1E, 0x20, 0xC8, 0xD0, 0xCB, 0xCD, 0x1C, 0x39, 1, 1, 1, 0x30,
                                        0x3A, 0x0F, 0x2A, 0x16, 0x32, 0x9D, 0x14, 0x24, 0x26, 0x17, 0x25 };
static void Layout(int keys[BG_ROWS], int pads[BG_ROWS])
{
    int g;
    for (g = 0; g < BG_ROWS; ++g) {
        keys[g] = BgIndexOf(g_keyCodes, BG_KEY_N, kStockKey[g]);
        pads[g] = BgIndexOf(g_padCodes, BG_PAD_N, kGogPad[g]);
    }
}
static void Live(const int keys[BG_ROWS], const int pads[BG_ROWS], int lk[BG_SLOTS], int lp[BG_SLOTS])
{
    int z[BG_SLOTS] = { 0 };
    BgLiveFromEdit(keys, pads, g_keyCodes, g_padCodes, z, z, lk, lp);
}

static void TestExe(void)
{
    static const unsigned char kCall[10] = { 0x68, 0xD0, 0x1A, 0x09, 0x01, 0xE8, 0x93, 0x1B, 0xFF, 0xFF };
    static const unsigned char kPoll[23] = { 0x6A, 0x00, 0xA3, 0x00, 0x6D, 0x23, 0x01, 0xE8, 0x5B, 0xF9, 0xFF, 0xFF, 0x8B, 0x35,
                                             0x30, 0x6C, 0x23, 0x01, 0x8B, 0xCE, 0x83, 0xC4, 0x04 };
    static const unsigned char kHeld[9] = { 0xE8, 0xEB, 0xF4, 0xFF, 0xFF, 0x8B, 0x40, 0x10, 0xC3 };  // 0x407430: InputDIGet()->buttons
    static const unsigned char kUp[9] = { 0xE8, 0xDB, 0xF4, 0xFF, 0xFF, 0x8B, 0x40, 0x18, 0xC3 };    // 0x407440: ->buttonsUp
    static const unsigned char kPollHead[23] = { 0x56, 0xE8, 0x6A, 0x38, 0xEB, 0xFF, 0xE8, 0x95, 0x30, 0xEB, 0xFF, 0xA3, 0x30, 0x6C,
                                                 0x23, 0x01, 0xE8, 0x9B, 0x30, 0xEB, 0xFF, 0xA3, 0x34 };  // 0x554390: held, pressed
    int i, xref = 0;
    long o;
    CHECK(Va(0x526C93) && !memcmp(Va(0x526C93), kCall, 10), "0x526C93: push 01091AD0; call 518830 (Button Config)");
    CHECK(0x526C9D + (long)Dw(0x526C99) == 0x518830, "0x526C98's target is 0x518830");
    for (o = 0x200; o + 5 <= 0x200 + 0x1B5294; ++o)  // every E8 rel32 in .text that reaches 0x518830
        if (g_exe[o] == 0xE8 && (unsigned long)(o + 0x400E00 + 5 + (long)(g_exe[o + 1] | g_exe[o + 2] << 8 | g_exe[o + 3] << 16 |
                                                                     (unsigned long)g_exe[o + 4] << 24)) == 0x518830) ++xref;
    CHECK(xref == 1, "0x518830 has %d call(s) (want 1: 0x526C98)", xref);
    CHECK(Va(0x5543B9) && !memcmp(Va(0x5543B9), kPoll, 23), "0x5543B9: InputPollPad's call 553D20 (Refined's OmniSticks site)");
    CHECK(Va(0x554390) && !memcmp(Va(0x554390), kPollHead, 23), "0x554390: held = 0x407430(), pressed = 0x407440()");
    CHECK(Va(0x407430) && !memcmp(Va(0x407430), kHeld, 9), "0x407430 = InputDI +0x10 (held)");
    CHECK(Va(0x407440) && !memcmp(Va(0x407440), kUp, 9), "0x407440 = InputDI +0x18 (the release edge)");
    // the name tables (pointers into the exe) and the code tables
    for (i = 0; i < BG_ROWS; ++i) {
        const unsigned char *r = Va(Dw(0x5FF440 + 4 * i)), *p = Va(Dw(0x5FF3D0 + 4 * i));
        CHECK(r && !strcmp((const char *)r, kBgRowName[i]), "gInputActionNames[%d] = %s", i, kBgRowName[i]);
        CHECK(p && !strcmp((const char *)p, kBgPamName[i]), "gInputPamNames[%d] = %s", i, kBgPamName[i]);
    }
    CHECK(Dw(0x5FF3D0 + 4 * BG_ROWS) == 0, "gInputPamNames ends with a null word");
    for (i = 0; i < BG_KEY_N; ++i) g_keyCodes[i] = (int)Dw(0x5FF4B0 + 4 * i);
    for (i = 0; i < BG_PAD_N; ++i) g_padCodes[i] = (int)Dw(0x5FF6F0 + 4 * i);
    CHECK(g_padCodes[27] == 0x3F80 && g_padCodes[28] == 0x3F80 && g_padCodes[44] == 0x4F80 && g_padCodes[0] == 0x2001,
          "pad codes: 27 / 28 both 3F80, 44 4F80, 0 2001");
    for (i = 0; i < BG_LOCK_N; ++i) {
        CHECK(BgIndexOf(g_padCodes, BG_PAD_N, kBgLockPad[i]) >= 0, "reserved pad %04X is a pad code", kBgLockPad[i]);
        CHECK(BgIndexOf(g_keyCodes, BG_KEY_N, kBgLockKey[i]) >= 0, "stock key %02X is a key code", kBgLockKey[i]);
        // the exe's static pad table is the old PS2-adapter layout (Enter 3280 X); GOG's Default (buttoncfg.inc) has Enter on A
        CHECK((int)Dw(0x5FF358 + 4 * kBgLockSlot[i]) == (i == 4 ? 0x3280 : kBgLockPad[i]), "the exe's default pad of slot %d", kBgLockSlot[i]);
        CHECK(kGogPad[kBgLockRow[i]] == kBgLockPad[i], "GOG's Default pad of %s is the reserved %04X", kBgLockName[i], kBgLockPad[i]);
        CHECK((int)Dw(0x5FF2E0 + 4 * kBgLockSlot[i]) == kBgLockKey[i], "the exe's default key of slot %d is %02X", kBgLockSlot[i], kBgLockKey[i]);
    }
    for (i = 0; i < BG_ROWS; ++i) CHECK(BgIndexOf(g_keyCodes, BG_KEY_N, kStockKey[i]) >= 0, "stock key %02X indexable", kStockKey[i]);
    for (i = 0; i < BG_ROWS; ++i) CHECK(BgIndexOf(g_padCodes, BG_PAD_N, kGogPad[i]) >= 0, "GOG pad %04X indexable", kGogPad[i]);
    // the screen's object as the code uses it: 0x517DA0 sets fade +0x1C8 = 0x80 (0x517E35: mov dword ptr [ebx + 1C8h], 80h)
    {
        static const unsigned char kFade[10] = { 0xC7, 0x83, 0xC8, 0x01, 0x00, 0x00, 0x80, 0x00, 0x00, 0x00 };
        int found = 0;
        for (o = 0x517DA0 - 0x400E00; o < 0x517E60 - 0x400E00 - 10; ++o)
            if (!memcmp(g_exe + o, kFade, 10)) found = 1;
        CHECK(found, "0x517DA0 writes fade (+0x1C8) = 0x80 (this visit's load)");
    }
}

static void TestMap(void)
{
    int seen[BG_SLOTS] = { 0 }, g;
    for (g = 0; g < BG_ROWS; ++g) {
        const int r = BgSlotOfRow(g);
        CHECK(r >= 0 && r < BG_SLOTS && r != 19 && r != 20, "row %d (%s) -> slot %d", g, kBgRowName[g], r);
        if (r >= 0 && r < BG_SLOTS) ++seen[r];
    }
    for (g = 0; g < BG_SLOTS; ++g) CHECK(seen[g] == (g == 19 || g == 20 ? 0 : 1), "slot %d used %d time(s)", g, seen[g]);
    CHECK(BgSlotOfRow(5) == 21 && BgSlotOfRow(10) == 17 && BgSlotOfRow(19) == 18 && BgSlotOfRow(20) == 7 && BgSlotOfRow(12) == 4 &&
          BgSlotOfRow(0) == 23 && BgSlotOfRow(26) == 28, "TurnRight 21, Enter 17, ScrapBook 18, Map 7, Cancel 4, MoveForward 23, CameraDown 28");
    for (g = 0; g < BG_LOCK_N; ++g) CHECK(BgSlotOfRow(kBgLockRow[g]) == kBgLockSlot[g], "lock %s: row %d -> slot %d", kBgLockName[g], kBgLockRow[g], kBgLockSlot[g]);
    CHECK(BgCodeOf(g_padCodes, BG_PAD_N, 27) == 0x3F80 && BgCodeOf(g_padCodes, BG_PAD_N, 28) == 0x3F80 &&
          BgCodeOf(g_padCodes, BG_PAD_N, 44) == 0x4F80 && BgCodeOf(g_padCodes, BG_PAD_N, -1) == 0 && BgCodeOf(g_padCodes, BG_PAD_N, 45) == 0,
          "index -> code (27 / 28 3F80, 44 4F80, -1 / 45 none)");
    CHECK(BgIndexOf(g_padCodes, BG_PAD_N, 0x3F80) == 27 && BgIndexOf(g_padCodes, BG_PAD_N, 0) == -1, "code -> first index");
}

static void TestGuard(void)
{
    int keys[BG_ROWS], pads[BG_ROWS], pk[BG_ROWS], pp[BG_ROWS], lk[BG_SLOTS], lp[BG_SLOTS], nk[BG_SLOTS], np[BG_SLOTS];
    const int A = BgIndexOf(g_padCodes, BG_PAD_N, 0x3080), B = BgIndexOf(g_padCodes, BG_PAD_N, 0x3180);
    const int RET = BgIndexOf(g_keyCodes, BG_KEY_N, 0x1C);
    unsigned d;
    // Default: GOG's layout: every row bound, nothing for G1
    Layout(keys, pads);
    memcpy(pk, keys, sizeof pk), memcpy(pp, pads, sizeof pp);
    CHECK(!BgGuard(keys, pk) && !BgGuard(pads, pp), "Default: no guard action");
    CHECK(BgEditValid(keys, pads), "Default is valid");
    // A captured onto Map (row 20): UNBIND takes it from Enter and Action; G1 gives Enter A back (shared), Map = A
    Capture(pads, 20, A);
    CHECK(pads[10] == -1 && pads[11] == -1 && pads[20] == A, "the stock capture empties Enter and Action");
    d = BgGuard(pads, pp);
    CHECK(d == 1u << 4 && pads[10] == A && pads[20] == A && pads[11] == -1, "G1: Enter keeps A (shared with Map); Action stays empty");
    // the live tables follow: Enter (slot 17) and Map (slot 7) A, Action (slot 6) none
    Layout(pk, pp);
    Live(pk, pp, lk, lp);
    d = BgLiveFromEdit(keys, pads, g_keyCodes, g_padCodes, lk, lp, nk, np);
    CHECK((d >> 6 & 1) && (d >> 7 & 1) && !(d >> 17 & 1) && np[17] == 0x3080 && np[7] == 0x3080 && np[6] == 0,
          "live: Map 3080, Enter 3080 kept, Action 0 (changed %07X)", d);
    CHECK(!(d >> 19 & 1) && !(d >> 20 & 1), "slots 19 / 20 (F5 / F9) never written");
    // a keyboard capture: Return onto Map: Enter keeps Return
    Layout(keys, pads);
    memcpy(pk, keys, sizeof pk);
    Capture(keys, 20, RET);
    CHECK(keys[10] == -1, "the stock capture empties Enter's Return");
    CHECK(BgGuard(keys, pk) == 1u << 4 && keys[10] == RET && keys[20] == RET, "G1 (keys): Enter keeps Return");
    // B captured onto Up: Cancel loses B (Run keeps it? no: Up is not a sharing row): Cancel gets B back
    Layout(keys, pads);
    memcpy(pp, pads, sizeof pp);
    Capture(pads, 6, B);
    CHECK(pads[12] == -1 && pads[18] == -1, "B onto Up empties Cancel and Run");
    d = BgGuard(pads, pp);
    CHECK(d == 1u << 5 && pads[12] == B && pads[18] == -1, "G1: Cancel keeps B; Run (not a menu row) stays empty");
    // a capture onto a locked row itself (Up gets X): its old D-pad Up is not lost by anyone else, nothing restored
    Layout(keys, pads);
    memcpy(pp, pads, sizeof pp);
    Capture(pads, 6, BgIndexOf(g_padCodes, BG_PAD_N, 0x3280));
    CHECK(!BgGuard(pads, pp), "Up rebound to X: no restore (Up is not -1)");
    // out of range edits
    Layout(keys, pads);
    pads[3] = BG_PAD_N;
    CHECK(!BgEditValid(keys, pads), "pad index 45 is invalid");
    pads[3] = -2;
    CHECK(!BgEditValid(keys, pads), "pad index -2 is invalid");
}

static void TestRepairSeed(void)
{
    int lk[BG_SLOTS], lp[BG_SLOTS], keys[BG_ROWS], pads[BG_ROWS], g, k;
    unsigned d;
    Layout(keys, pads);
    Live(keys, pads, lk, lp);
    CHECK(!BgRepair(lk, lp), "G3: a full layout needs no repair");
    lp[17] = 0, lk[4] = 0, lp[7] = 0;  // Enter's pad, Cancel's key, Map's pad
    d = BgRepair(lk, lp);
    CHECK(d == ((1u << 4) | (0x100u << 5)) && lp[17] == 0x3080 && lk[4] == 0x01 && lp[7] == 0, "G3: Enter pad 3080, Cancel key Escape, Map untouched (%X)", d);
    // a blank file: every row -1; G3 fills the live tables; G4 seeds the six locked rows only
    for (g = 0; g < BG_ROWS; ++g) keys[g] = pads[g] = -1;
    Live(keys, pads, lk, lp);
    for (g = 0; g < BG_SLOTS; ++g) CHECK(!lk[g] && !lp[g], "blank: slot %d empty", g);
    d = BgRepair(lk, lp);
    CHECK(d == 0x3F3F, "blank: G3 repairs all six pads and keys");
    d = BgSeed(keys, pads, g_keyCodes, g_padCodes, lk, lp);
    CHECK(d == 0x3F3F, "blank: G4 seeds all six rows (pads and keys)");
    for (k = 0; k < BG_LOCK_N; ++k) {
        const int r = kBgLockRow[k];
        CHECK(BgCodeOf(g_padCodes, BG_PAD_N, pads[r]) == kBgLockPad[k] && BgCodeOf(g_keyCodes, BG_KEY_N, keys[r]) == kBgLockKey[k],
              "seeded %s = pad %04X, key %02X (what Exit then saves)", kBgLockName[k], kBgLockPad[k], kBgLockKey[k]);
    }
    for (g = 0; g < BG_ROWS; ++g) {
        for (k = 0; k < BG_LOCK_N && kBgLockRow[k] != g; ++k) {}
        if (k == BG_LOCK_N) CHECK(keys[g] == -1 && pads[g] == -1, "row %d (not locked) stays blank", g);
    }
    CHECK(!BgSeed(keys, pads, g_keyCodes, g_padCodes, lk, lp), "G4 twice: nothing more (only -1 rows)");
    // a bound row is never seeded over
    Layout(keys, pads);
    Live(keys, pads, lk, lp);
    lp[17] = 0x3280;  // live differs from the edit: the edit stays
    CHECK(!BgSeed(keys, pads, g_keyCodes, g_padCodes, lk, lp) && BgCodeOf(g_padCodes, BG_PAD_N, pads[10]) == 0x3080, "G4: bound rows untouched");
}

static void TestForced(void)
{
    int keys[BG_ROWS], pads[BG_ROWS], lk[BG_SLOTS], lp[BG_SLOTS];
    const unsigned m0 = 64, m1 = 16, m11 = 0x20000;  // control type 1 (D_005C0408): Action, Cancel, Enter
    const unsigned menu = BgConsumed(BGX_MENU, m0, m1, m11), pause = BgConsumed(BGX_PAUSE, m0, m1, m11);
    unsigned fold = 0, up;
    BgMute m = { 0, 0 };
    int i;
    // the context list
    CHECK(BgContext(3, 0, 0) == BGX_MENU && BgContext(4, 0, 0) == BGX_MENU && BgContext(5, 0, 0) == BGX_MENU, "title / Load / Options");
    CHECK(BgContext(6, 2, 1) == BGX_PAUSE && BgContext(6, 0, 2) == BGX_PAUSE, "pause (phase 2), end screens (overlay 2)");
    CHECK(BgContext(6, 0, 1) == BGX_NONE && BgContext(6, 1, 1) == BGX_NONE && BgContext(2, 0, 0) == BGX_NONE && BgContext(1, 2, 2) == BGX_NONE &&
          BgContext(7, 2, 2) == BGX_NONE, "gameplay, cut-scenes, logos, other modes: none");
    CHECK(menu == (0xFu | 0x10 | 0x40 | 0x1000 | 0x4000 | 0x20000) && pause == 0x7FFFF, "consumed sets");
    // GOG's layout: South (Enter + Action): skipped in both (Action is consumed outside confirm): the binding confirms itself
    Layout(keys, pads);
    Live(keys, pads, lk, lp);
    CHECK(BgSkip(lp, 0x3080, menu, m11, 1) && BgSkip(lp, 0x3080, pause, m11, 1), "default South: skipped (its binding already confirms)");
    CHECK(!BgSkip(lp, 0x3180, menu, m1, 1), "default East in Options: back (Cancel only; Run 0x10000 not read there)");
    CHECK(BgSkip(lp, 0x3180, pause, m1, 1), "default East in the pause: skipped (Run is read there; Cancel is bound anyway)");
    for (i = 0; i < 4; ++i) CHECK(!BgSkip(lp, kBgLockPad[i], pause, 1u << i, 1), "default D-pad %d: forced = its own bit (no change)", i);
    CHECK(!BgSkip(lp, 0x3480, menu, 0x1000, 1) && !BgSkip(lp, 0x3580, menu, 0x4000, 1), "default LB / RB: pages");
    // an A <-> B swap: no forced bits on A or B (each is bound to the other meaning, which the screen reads)
    pads[10] = pads[11] = BgIndexOf(g_padCodes, BG_PAD_N, 0x3180);
    pads[12] = BgIndexOf(g_padCodes, BG_PAD_N, 0x3080);
    pads[18] = -1;
    Live(keys, pads, lk, lp);
    CHECK(BgSkip(lp, 0x3080, menu, m11, 1) && BgSkip(lp, 0x3180, menu, m1, 1), "A <-> B swap kept: neither forced in Options");
    CHECK(BgSkip(lp, 0x3080, pause, m11, 1) && BgSkip(lp, 0x3180, pause, m1, 1), "A <-> B swap kept: neither forced in the pause");
    // South bound to Map only (Enter on X): forced confirm in Options (Map not read there), not in the pause screens
    Layout(keys, pads);
    pads[10] = pads[11] = BgIndexOf(g_padCodes, BG_PAD_N, 0x3280);
    pads[20] = BgIndexOf(g_padCodes, BG_PAD_N, 0x3080);
    pads[21] = -1;
    Live(keys, pads, lk, lp);
    CHECK(!BgSkip(lp, 0x3080, menu, m11, 1), "South = Map: confirms in Options");
    CHECK(BgSkip(lp, 0x3080, pause, m11, 1), "South = Map: no confirm in the pause / map (no double trigger)");
    // the same for a key: Return bound to Map only
    Layout(keys, pads);
    keys[10] = BgIndexOf(g_keyCodes, BG_KEY_N, 0x39);
    keys[20] = BgIndexOf(g_keyCodes, BG_KEY_N, 0x1C);
    Live(keys, pads, lk, lp);
    CHECK(!BgSkip(lk, 0x1C, menu, m11, 0) && BgSkip(lk, 0x1C, pause, m11, 0), "Return = Map: confirms in Options, not in the pause");
    // an unbound control is never skipped
    for (i = 0; i < BG_SLOTS; ++i) lp[i] = lk[i] = 0;
    CHECK(!BgSkip(lp, 0x3080, pause, m11, 1) && !BgSkip(lk, 0x01, pause, m1, 0), "unbound: forced");
    // the release edge: held while down, pressed once on the poll after the release
    up = BgForcedEdge(0x20000, &fold);
    CHECK(up == 0 && fold == 0x20000, "down: held, no edge");
    up = BgForcedEdge(0x20000, &fold);
    CHECK(up == 0, "still down: no edge");
    up = BgForcedEdge(0, &fold);
    CHECK(up == 0x20000 && fold == 0, "released: one edge");
    up = BgForcedEdge(0, &fold);
    CHECK(up == 0, "then nothing");
    // the stick: 8 ways, centred sectors, a push over 0.6
    CHECK(BgStickDirs(0, -1000) == 1 && BgStickDirs(0, 1000) == 2 && BgStickDirs(-1000, 0) == 4 && BgStickDirs(1000, 0) == 8, "4 axes");
    CHECK(BgStickDirs(700, -700) == 9 && BgStickDirs(-700, 700) == 6 && BgStickDirs(-700, -700) == 5 && BgStickDirs(700, 700) == 10, "diagonals");
    CHECK(BgStickDirs(0, -600) == 0 && BgStickDirs(0, -601) == 1 && BgStickDirs(420, 420) == 0, "push 0.6: nothing; over: a direction");
    CHECK(BgStickDirs(1000, -380) == 8 && BgStickDirs(1000, -430) == 9, "22.5 degrees: right, then up-right");
    // the mute: until two polls in a row with nothing down
    BgMuteArm(&m);
    CHECK(BgMuteStep(&m, 1) && BgMuteStep(&m, 1) && m.on, "held: muted");
    CHECK(BgMuteStep(&m, 0) && m.on, "released: still muted (1 clean poll)");
    CHECK(BgMuteStep(&m, 1) && m.on && m.clean == 0, "down again: the count restarts");
    CHECK(BgMuteStep(&m, 0) && BgMuteStep(&m, 0) && !m.on, "two clean polls: the second is the last muted one");
    CHECK(!BgMuteStep(&m, 1), "then not muted");
}

// ---------------------------------------------------------------- v3.66 FIX1B R8: the forced stick against the game's own
// The exe's side: the stick axes 0x553D20 reads are built from the stick slots' bits (BuildStickAxes 0x4067C0: test
// [esi+38h] then add 7FFFh / 8000h), the stick repeat reader 0x554320 is called only by the Map's sheet step 0x51BAD0, and
// [0x1090880] (the Map / Scrap Book choice) is 0x51E7B0's (and its helpers') word.
static void TestStickExe(void)
{
    static const unsigned char kPlus[10] = { 0x85, 0x5E, 0x38, 0x74, 0x05, 0x66, 0x81, 0x02, 0xFF, 0x7F };
    static const unsigned char kMinus[10] = { 0x85, 0x5E, 0x38, 0x74, 0x05, 0x66, 0x81, 0x02, 0x00, 0x80 };
    unsigned long va;
    int calls = 0, inMap = 0, refs = 0, refsMenu = 0;
    CHECK(Va(0x4067DC) && !memcmp(Va(0x4067DC), kPlus, 10) && Va(0x4067F0) && !memcmp(Va(0x4067F0), kMinus, 10),
          "0x4067C0 BuildStickAxes: axis += 7FFF / 8000 per stick bit (InputDI +0x38): the stick strength is digital");
    for (va = 0x401000; va < 0x5B7000 - 5; ++va) {
        const unsigned char *p = Va(va);
        if (!p) continue;
        if (p[0] == 0xE8 && va + 5 + (long)Dw(va + 1) == 0x554320) {
            ++calls;
            inMap += va >= 0x51BAD0 && va < 0x51BC00;
        }
        if (Dw(va) == 0x1090880) {
            ++refs;
            refsMenu += va >= 0x51E790 && va < 0x51E950;
        }
    }
    CHECK(calls == 2 && inMap == 2, "0x554320 (the stick repeat of slots 23 / 24) is called %d time(s), %d in the Map's sheet step 0x51BAD0 (want 2 / 2)",
          calls, inMap);
    CHECK(refs >= 1 && refs == refsMenu, "[0x1090880] is read / written only by 0x51E790 .. 0x51E950 (%d of %d)", refsMenu, refs);
}

// The game's stick in one poll (decomp dinput_4062b0.cpp AxisEvent / PadEvent / BuildStickAxes): the codes the raw left
// stick holds (+-300 of 1000, strict), the stick slots 21 .. 28 whose pad code is one of them (bit s - 21), the strength
// (x from bits 0 / 1, y from bits 2 / 3, +-0x7FFF; both bits of one axis cancel): 0 or 1.
static unsigned StickBits(const int lp[BG_SLOTS], long x, long y)
{
    int codes[2], n = 0, s, j;
    unsigned b = 0;
    if (x < -300) codes[n++] = 0x0001;
    else if (x > 300) codes[n++] = 0x0003;
    if (y < -300) codes[n++] = 0x0401;
    else if (y > 300) codes[n++] = 0x0403;
    for (s = 0; s < 8; ++s)
        for (j = 0; j < n; ++j)
            if ((lp[21 + s] & 0xFFFF) && (lp[21 + s] & 0xFFFF) == codes[j]) b |= 1u << s;
    return b;
}
static int StickStrong(unsigned b)
{
    const int ax = ((b & 1) != 0) - ((b & 2) != 0), ay = ((b & 4) != 0) - ((b & 8) != 0);
    return ax != 0 || ay != 0;
}
typedef struct { int polls, forced, gamePolls, both, oldEdge, newEdge, newEdgeOnTook, ownSteps, heldDiff; } StickRun;
// one slow path (10 raw units a poll between the points), no button held. self = the Map. Old = v3.66's first rule (the
// stick's bits in the shared fold: a release edge whenever the forced bits drop); new = BgStickForce.
static StickRun RunStick(const int lp[BG_SLOTS], const long (*pt)[2], int npt, int self)
{
    const unsigned pause = BgConsumed(BGX_PAUSE, 64, 16, 0x20000);
    static const int kStick[4] = { 0x0001, 0x0003, 0x0401, 0x0403 };
    StickRun r;
    unsigned soldOld = 0, soldNew = 0, prevBits = 0;
    int a, k, i, skip;
    memset(&r, 0, sizeof r);
    for (i = 0; i < 4 && !BgSkip(lp, kStick[i], pause, 0xF, 1); ++i) {}
    skip = i < 4;
    for (a = 0; a + 1 < npt; ++a) {
        const long dx = pt[a + 1][0] - pt[a][0], dy = pt[a + 1][1] - pt[a][1];
        const long len = (long)(sqrt((double)(dx * dx + dy * dy)) + 0.5);
        const int steps = len / 10 > 0 ? (int)(len / 10) : 1;
        for (k = 1; k <= steps; ++k) {
            const long x = pt[a][0] + dx * k / steps, y = pt[a][1] + dy * k / steps;
            const unsigned bits = StickBits(lp, x, y), push = BgStickDirs(x, y);
            const int game = StickStrong(bits);
            const unsigned sOld = !game && !skip ? push : 0u, eOld = soldOld & ~sOld;  // v3.66's first rule (no button held)
            unsigned eNew, sNew;
            soldOld = sOld;
            sNew = BgStickForce(push, game, 0, self, skip, &soldNew, &eNew);
            ++r.polls;
            r.forced += sNew != 0;
            r.gamePolls += game;
            r.both += game && (sNew || sOld);
            r.oldEdge += (eOld & 3u) != 0;          // the Map's sheet step reads pressed & 1 / 2
            r.newEdge += (eNew & 3u) != 0;
            r.newEdgeOnTook += eNew && (game || self);
            r.ownSteps += ((bits & ~prevBits) & 0xCu) != 0;  // the Map's own stick: slots 23 / 24 go down (its repeat starts)
            r.heldDiff += !self && sNew != sOld;    // elsewhere the forced bits (held -> dirHeld) are unchanged
            prevBits = bits;
        }
    }
    return r;
}

static void TestStickR8(void)
{
    int keys[BG_ROWS], pads[BG_ROWS], lk[BG_SLOTS], lp[BG_SLOTS], lpNone[BG_SLOTS], lpX23[BG_SLOTS];
    static const long kUp[3][2] = { { 0, 0 }, { 0, -1000 }, { 0, 0 } };
    static const long kTurn[5][2] = { { 0, 0 }, { 0, -1000 }, { 800, -600 }, { 0, -1000 }, { 0, 0 } };   // up, up-right, up, release
    static const long kRight[5][2] = { { 0, 0 }, { 1000, 0 }, { 600, -800 }, { 0, -1000 }, { 0, 0 } };  // right, round to up, release
    unsigned sold = 0, e, s;
    int d, self, s23;
    StickRun r;
    // BgStickForce's rules one by one
    s = BgStickForce(1, 0, 0, 0, 0, &sold, &e);
    CHECK(s == 1 && !e, "push up: forced up, no edge");
    s = BgStickForce(0, 0, 0, 0, 0, &sold, &e);
    CHECK(!s && e == 1, "released under 0.6: one edge (a step on a screen that reads pressed)");
    BgStickForce(1, 0, 0, 0, 0, &sold, &e);
    s = BgStickForce(1, 1, 0, 0, 0, &sold, &e);
    CHECK(!s && !e && !sold, "the game's own stick takes the push: dropped without an edge");
    s = BgStickForce(0, 0, 0, 0, 0, &sold, &e);
    CHECK(!s && !e, "then released: no edge (the game's stick gave its own)");
    BgStickForce(1, 0, 0, 0, 0, &sold, &e);
    s = BgStickForce(1, 0, 2, 0, 0, &sold, &e);
    CHECK(!s && !e, "a D-pad / bound direction held: dropped without an edge");
    BgStickForce(9, 0, 0, 0, 0, &sold, &e);
    s = BgStickForce(9, 0, 0, 1, 0, &sold, &e);
    CHECK(!s && !e, "the Map (the screen reads the stick itself): nothing forced, no edge");
    BgStickForce(1, 0, 0, 0, 0, &sold, &e);
    s = BgStickForce(1, 0, 0, 0, 1, &sold, &e);
    CHECK(!s && e == 1, "an axis bound to a consumed action (skip): released with its edge, as before");
    s = BgStickForce(0x1F, 0, 0, 0, 0, &sold, &e);
    CHECK(s == 0xF, "only the direction bits");
    CHECK(BgStickSelfRead(6, 3, 0) && !BgStickSelfRead(6, 3, 1) && !BgStickSelfRead(6, 2, 0) && !BgStickSelfRead(5, 3, 0) &&
          !BgStickSelfRead(6, 0, 0), "the Map: mode 6, sub-mode 3, [0x1090880] 0 only (not the Scrap Book, the pause, Options)");
    // the layouts: GOG's; the left stick unbound from the four movement slots; MoveForward on x+ only (a stick turned from
    // an unbound direction into a bound one)
    Layout(keys, pads);
    Live(keys, pads, lk, lp);
    memcpy(lpNone, lp, sizeof lpNone);
    lpNone[21] = lpNone[22] = lpNone[23] = lpNone[24] = 0;
    memcpy(lpX23, lpNone, sizeof lpX23);
    lpX23[23] = 0x0003;
    CHECK((lp[21] & 0xFFFF) == 3 && (lp[22] & 0xFFFF) == 1 && (lp[23] & 0xFFFF) == 0x401 && (lp[24] & 0xFFFF) == 0x403,
          "GOG's layout: TurnRight x+, TurnLeft x-, MoveForward y-, MoveBackward y+ (slots 21 .. 24)");
    // GOG's layout, 64 directions, a slow push to full and back, the Map and elsewhere: the guard never forces the stick
    // (strength 1 from +-300 on), so the audit's 0.6 .. 0.69 band does not exist there; nothing changes
    for (self = 0; self <= 1; ++self)
        for (d = 0; d < 64; ++d) {
            const double t = d * 6.283185307179586 / 64.0;
            const long p[3][2] = { { 0, 0 }, { (long)(1000.0 * cos(t)), (long)(1000.0 * sin(t)) }, { 0, 0 } };
            r = RunStick(lp, p, 3, self);
            CHECK(!r.forced && !r.oldEdge && !r.newEdge, "GOG layout, direction %d, Map %d: no forced stick (%d polls, %d with the game's)",
                  d, self, r.polls, r.gamePolls);
        }
    // every layout and path: the guard's stick and the game's own never run in the same poll; no edge of ours on a hand-over
    for (s23 = 0; s23 < 3; ++s23) {
        const int *L = s23 == 0 ? lp : s23 == 1 ? lpNone : lpX23;
        for (self = 0; self <= 1; ++self) {
            StickRun a = RunStick(L, kUp, 3, self), b = RunStick(L, kTurn, 5, self), c = RunStick(L, kRight, 5, self);
            CHECK(!a.both && !b.both && !c.both, "layout %d Map %d: forced and the game's stick never in one poll", s23, self);
            CHECK(!a.newEdgeOnTook && !b.newEdgeOnTook && !c.newEdgeOnTook, "layout %d Map %d: no edge of ours on a hand-over", s23, self);
            CHECK(!a.heldDiff && !b.heldDiff && !c.heldDiff, "layout %d Map %d: the forced bits themselves unchanged outside the Map", s23, self);
            if (self) CHECK(!a.newEdge && !b.newEdge && !c.newEdge && !a.forced && !b.forced && !c.forced, "layout %d: nothing forced on the Map", s23);
        }
    }
    // the audit's double step, made real by MoveForward on x+: up (forced), turned up-right (the game's MoveForward: the Map's
    // own step), back to up (forced again), released. v3.66's first rule: our edge at the hand-over and at the release, on top
    // of the Map's own step. Now: none on the Map; elsewhere only the release's
    r = RunStick(lpX23, kTurn, 5, 1);
    CHECK(r.ownSteps >= 1 && r.oldEdge == 2 && r.newEdge == 0, "MoveForward on x+, the Map: own steps %d, old extra edges %d, new %d",
          r.ownSteps, r.oldEdge, r.newEdge);
    r = RunStick(lpX23, kTurn, 5, 0);
    CHECK(r.oldEdge == 2 && r.newEdge == 1, "MoveForward on x+, a screen reading pressed: old %d edges, new %d (the release only)",
          r.oldEdge, r.newEdge);
    // the stick unbound from movement: the forced stick is the only stick; a screen reading pressed still gets one step per push
    r = RunStick(lpNone, kUp, 3, 0);
    CHECK(r.forced > 0 && r.oldEdge == 1 && r.newEdge == 1, "stick unbound: one step per push elsewhere (old %d, new %d)", r.oldEdge, r.newEdge);
    r = RunStick(lpNone, kUp, 3, 1);
    CHECK(!r.forced && !r.newEdge && !r.ownSteps, "stick unbound, the Map: no stick step (the game reads none either)");
    {   // ... and the Map keeps a working control: the D-pad and the arrow keys are still forced there (pause consumed set)
        const unsigned pause = BgConsumed(BGX_PAUSE, 64, 16, 0x20000);
        int i, ok = 1;
        for (i = 0; i < 4; ++i) ok &= !BgSkip(lpNone, kBgLockPad[i], pause, 1u << i, 1) && !BgSkip(lk, kBgLockKey[i], pause, 1u << i, 0);
        CHECK(ok, "the Map: the D-pad and the arrows keep their forced directions");
    }
}

int main(int argc, char **argv)
{
    const char *path = argc > 1 ? argv[1] : "sh4.exe";
    g_exe = ReadAll(path, &g_exeN);
    if (!g_exe || g_exeN != 0x2AA000) {
        printf("FAIL: cannot read the stock exe %s (size %ld)\n", path, g_exeN);
        return 1;
    }
    TestExe();
    TestMap();
    TestGuard();
    TestRepairSeed();
    TestForced();
    TestStickExe();  // v3.66 FIX1B R8
    TestStickR8();   // v3.66 FIX1B R8
    printf("%s: %d checks, %d failed\n", g_fail ? "FAILED" : "OK", g_n, g_fail);
    return g_fail ? 1 : 0;
}
