// v3.66 IN366: native test of src\mapprompt_sim.h (test\build_mapprompt_test.cmd; staging/v365_next/input/DESIGN.md r1 2.5)
// and of mapprompt.inc's sites in the stock exe (read only): the five patch sites' bytes and call targets, the stack
// contracts the replacements keep, the link flag 0x1090888's only reader 0x51E7A0 and its three callers, the control sets'
// masks of actions 0 / 1 / 2 / 0x11 / 0x12, and that mapprompt.inc's Site lines are these bytes.
// Usage: out\mapprompt_sim_test.exe [path of the stock sh4.exe] (default SH4Decomp orig\sh4.exe)
#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../src/mapprompt_sim.h"
#include "../src/stockhash_sim.h"
#define PAD_TAB_LEN 180  // v3.66 fix 1: gInputPadCodes, 45 ints (MP_PAD_N), read from the exe (file 0x1FD0F0), not kept here
#define PAD_TAB_MD5 "61d32bf2e00a66bbf209d7343536eba7"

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
static const unsigned char *Va(unsigned long va)  // .text VA - 0x400E00, .rdata VA - 0x401A00, .data VA - 0x402600
{
    long off = va < 0x5B7000 ? (long)(va - 0x400E00) : va < 0x5D5000 ? (long)(va - 0x401A00) : (long)(va - 0x402600);
    return off >= 0 && off < g_exeN ? g_exe + off : NULL;
}
static unsigned long Dw(unsigned long va) { const unsigned char *p = Va(va); return p ? p[0] | p[1] << 8 | p[2] << 16 | (unsigned long)p[3] << 24 : 0; }
static unsigned long CallTo(unsigned long va) { return va + 5 + Dw(va + 1); }  // E8 rel32 at va
static int CallsTo(unsigned long target)  // E8 rel32 calls in .text reaching target
{
    long o;
    int n = 0;
    for (o = 0x200; o + 5 <= 0x200 + 0x1B5294; ++o)
        if (g_exe[o] == 0xE8 && CallTo((unsigned long)(o + 0x400E00)) == target) ++n;
    return n;
}
static int Refs(unsigned long dw)  // 4-byte occurrences of dw in .text
{
    long o;
    int n = 0;
    for (o = 0x200; o + 4 <= 0x200 + 0x1B5294; ++o)
        if ((g_exe[o] | g_exe[o + 1] << 8 | g_exe[o + 2] << 16 | (unsigned long)g_exe[o + 3] << 24) == dw) ++n;
    return n;
}
static int SrcHas(const char *src, const unsigned char *b, int n)  // mapprompt.inc holds these bytes as "0x.., " in one Site line
{
    char want[256];
    int k = 0, i;
    for (i = 0; i < n; ++i) k += sprintf(want + k, i ? ", 0x%02X" : "0x%02X", b[i]);
    return strstr(src, want) != NULL;
}

static void TestExe(const char *src)
{
    static const unsigned char kZoom[12] = { 0x68, 0x83, 0x00, 0x00, 0x00, 0x6A, 0x00, 0xE8, 0x89, 0xE2, 0xFE, 0xFF };
    static const unsigned char kScrap[21] = { 0x6A, 0x02, 0xE8, 0x88, 0x9F, 0xFD, 0xFF, 0x50, 0xE8, 0xA2, 0x4D, 0x00, 0x00,
                                              0xA0, 0x84, 0x07, 0x09, 0x01, 0x83, 0xC4, 0x14 };
    static const unsigned char kLink[18] = { 0xE8, 0x6F, 0x2C, 0x00, 0x00, 0x85, 0xC0, 0x74, 0x1A, 0x6A, 0x02, 0x6A, 0x00, 0xE8,
                                             0x62, 0xC9, 0xFD, 0xFF };
    static const unsigned char kToMap[21] = { 0xE8, 0x39, 0x94, 0x03, 0x00, 0x6A, 0x02, 0xE8, 0x22, 0x76, 0xFD, 0xFF, 0x50, 0xE8,
                                               0x3C, 0x24, 0x00, 0x00, 0x83, 0xC4, 0x08 };
    static const unsigned char kFlag[6] = { 0xA1, 0x88, 0x08, 0x09, 0x01, 0xC3 };
    static const unsigned char kFade[12] = { 0x51, 0x8B, 0x0D, 0x84, 0x08, 0x09, 0x01, 0xB8, 0x80, 0x00, 0x00, 0x00 };
    static const unsigned char kMaskGet[11] = { 0x8B, 0x44, 0x24, 0x04, 0x8B, 0x04, 0x85, 0xA0, 0xA1, 0x07, 0x01 };
    static const unsigned long kMasks = 0x5C0408;  // control type 1 (D_005C0408), 22 entries
    // the sites
    CHECK(!memcmp(Va(0x51D2EB), kZoom, 12) && CallTo(0x51D2F2) == 0x50B580, "P1 0x51D2F2: MsgDrawAt(0, 0x83, ..)");
    CHECK(!memcmp(Va(0x51E331), kScrap, 21) && CallTo(0x51E333) == 0x4F82C0 && CallTo(0x51E339) == 0x5230E0,
          "P2 0x51E339: 0x5230E0(InputActionGetMask(2)), the caller pops 5 words at 0x51E343");
    CHECK(!memcmp(Va(0x51BB2C), kLink, 18) && CallTo(0x51BB2C) == 0x51E7A0 && CallTo(0x51BB39) == 0x4F84A0 && Va(0x51BB36)[0] == 0x02,
          "P4 0x51BB36: the Map's dead link reads InputActionPressed(0, 2)");
    CHECK(!memcmp(Va(0x520C92), kToMap, 21) && CallTo(0x520C92) == 0x55A0D0 && CallTo(0x520C99) == 0x4F82C0 && CallTo(0x520C9F) == 0x5230E0,
          "P5 0x520C9F: the Scrap Book's leftover with action 2's mask, the caller pops 2 words");
    CHECK(!memcmp(Va(0x51E7A0), kFlag, 6) && Refs(0x1090888) == 1, "P3: 0x1090888 is read only by 0x51E7A0 (mov eax, [01090888]; ret)");
    CHECK(CallsTo(0x51E7A0) == 3 && CallTo(0x5204F3) == 0x51E7A0 && CallTo(0x520B13) == 0x51E7A0,
          "0x51E7A0's callers: the Map 0x51BB2C, the Scrap Book 0x5204F3 / 0x520B13");
    CHECK(Va(0x1090888) == NULL || Dw(0x1090888) == 0, "0x1090888 is .bss (0 at start)");
    CHECK(!memcmp(Va(0x51E770), kFade, 12), "0x51E770 MenuMapFadeGetRest: (0x80 - [01090884])");
    CHECK(!memcmp(Va(0x4F82C0), kMaskGet, 11), "0x4F82C0 InputActionGetMask = [action * 4 + 0107A1A0]");
    CHECK(CallTo(0x51E319) == 0x55A0D0 && Va(0x51E31E)[0] == 0x83 && Va(0x51E31E)[2] == 0x32 && Dw(0x51E323) == 0x160 &&
          CallTo(0x51E327) == 0x51D2A0, "the zoom line: 0x51D2A0(0x160, canvas height - 50, fade)");
    CHECK(CallTo(0x51D2B0) == 0x556A40 && CallTo(0x51D2D9) == 0x556AE0 && CallTo(0x51D2FC) == 0x556AE0 && CallTo(0x51D303) == 0x556A40 &&
          Va(0x51D2E7)[0] == 0x83 && Va(0x51D2E7)[2] == 0x9C, "0x51D2A0: font 1, alpha, x - 100, then alpha 0x80, font 0");
    // the masks the prompts read (control type 1; types 2 / 3 differ only in actions 0 / 1 / 11 / 14)
    CHECK(Dw(kMasks + 4 * 0) == 64 && Dw(kMasks + 4 * 1) == 16 && Dw(kMasks + 4 * 2) == 128 && Dw(kMasks + 4 * 0x11) == 0x20000 &&
          Dw(kMasks + 4 * 0x12) == 0x40000, "type 1 masks: Action 64, Cancel 16, Map 128, Enter 0x20000, Scrap Book 0x40000");
    CHECK(Dw(0x5C0460 + 4 * 2) == 128 && Dw(0x5C04B8 + 4 * 2) == 128 && Dw(0x5C0460 + 4 * 0x12) == 0x40000 && Dw(0x5C04B8 + 4 * 0x12) == 0x40000,
          "types 2 / 3: Map 128, Scrap Book 0x40000 too");
    // mapprompt.inc's Site lines are these bytes
    CHECK(SrcHas(src, kZoom, 12) && SrcHas(src, kScrap, 13) && SrcHas(src, kLink, 14) && SrcHas(src, kToMap, 14) && SrcHas(src, kFlag, 6) &&
          SrcHas(src, kFade, 12), "mapprompt.inc's Site lines hold the stock bytes");
}

// buttoncfg.inc PadMakeTexts' cell rule, as written there
static int RefCell(int i, int ps, int share)
{
    int cell = -1;
    if (i < 12) return i;
    {
        const int btn = i < 28 ? i - 12 : i == 28 ? 15 : i - 13;
        if (btn < 12) cell = 12 + btn;
        if (ps && (btn == 8 || btn == 9) && share) cell = -1;
    }
    return cell;
}

static void TestRules(void)
{
    // gInputPadCodes 0x5FF6F0 (v3.66 fix 1): read from the stock exe at run time, never kept in the source; the 180 bytes
    // are checked by length + MD5 (stockhash_sim.h) before any assertion uses them
    int kPadCodes[MP_PAD_N];
    int live[29], i, ps, share;
    unsigned char b[64];
    memset(kPadCodes, 0, sizeof kPadCodes);
    CHECK(Va(0x5FF6F0) && StockHashOk(Va(0x5FF6F0), PAD_TAB_LEN, PAD_TAB_MD5), "gInputPadCodes 0x5FF6F0: %d bytes, the stock exe's (md5 61d32bf2)", PAD_TAB_LEN);
    if (Va(0x5FF6F0)) memcpy(kPadCodes, Va(0x5FF6F0), sizeof kPadCodes);
    for (i = 0; i < MP_PAD_N; ++i) CHECK((int)Dw(0x5FF6F0 + 4 * i) == kPadCodes[i], "pad code %d", i);
    // the cell rule equals PadMakeTexts' for every index, family and Sony model
    for (i = 0; i < MP_PAD_N; ++i)
        for (ps = 0; ps <= 1; ++ps)
            for (share = 0; share <= 4; ++share)
                CHECK(MpCellOfIndex(i, ps, share) == RefCell(i, ps, share), "cell of index %d (ps %d, share %d)", i, ps, share);
    CHECK(MpCellOfIndex(-1, 0, 0) == -1 && MpCellOfIndex(MP_PAD_N, 0, 0) == -1, "out of range: no cell");
    // GOG's layout in the live slots (runtime order): Action (slot 6) A, Map (7) RS Click, Scrap Book (18) Y, Cancel (4) B
    memset(live, 0, sizeof live);
    live[4] = 0x3180, live[6] = 0x3080, live[7] = 0x3B80, live[17] = 0x3080, live[18] = 0x3380;
    CHECK(MpPadOfMask(64, live) == 0x3080 && MpCellOfIndex(MpIndexOfPad(kPadCodes, 0x3080), 0, 0) == 12, "Action = A -> cell 12 (South)");
    CHECK(MpPadOfMask(0x40000, live) == 0x3380 && MpCellOfIndex(MpIndexOfPad(kPadCodes, 0x3380), 0, 0) == 15, "Scrap Book = Y -> cell 15");
    CHECK(MpPadOfMask(128, live) == 0x3B80 && MpCellOfIndex(MpIndexOfPad(kPadCodes, 0x3B80), 0, 0) == 23, "Map = RS Click -> cell 23");
    CHECK(MpPadOfMask(0x40000 | 128, live) == 0x3B80, "a mask with two bits: the lowest bit");
    CHECK(MpPadOfMask(0, live) == 0 && MpPadOfMask(1u << 19, live) == 0, "no bit / a non-digital bit: no pad");
    CHECK(MpLowBit(0) == -1 && MpLowBit(0x40000) == 18, "lowest bit");
    // INPUT-R2A-003: the scrap line's glyph is action 0x12's (Y), not the pushed action 2 mask's (RS Click)
    CHECK(MpPadOfMask(0x40000, live) != MpPadOfMask(128, live), "Map RS Click, Scrap Book Y: the scrap line shows Y");
    // the PlayStation select / start cells only with a DualSense
    CHECK(MpCellOfIndex(20, 1, 0) == 20 && MpCellOfIndex(20, 1, 1) == -1 && MpCellOfIndex(21, 1, 2) == -1 && MpCellOfIndex(20, 0, 1) == 20,
          "Create / Options cells: DualSense only (Xbox: View / Menu always)");
    // the hide rules
    // (keys: DIK codes; Scrap Book 0x16 U, Map 0x32 M, Cancel 0x01 Escape; IN366-001: the closing actions' keys now count)
    CHECK(MpScrapShown(1, 0x3380, 0x16, 0x3180, 0x3B80, 0x01, 0x32), "default: the scrap line shows");
    CHECK(!MpScrapShown(0, 0x3380, 0x16, 0x3180, 0x3B80, 0x01, 0x32), "the shortcut off: hidden");
    CHECK(!MpScrapShown(1, 0x3B80, 0x16, 0x3180, 0x3B80, 0x01, 0x32), "Scrap Book on the Map's button: hidden (close wins)");
    CHECK(!MpScrapShown(1, 0x3180, 0x16, 0x3180, 0x3B80, 0x01, 0x32), "Scrap Book on Cancel's button: hidden (close wins)");
    CHECK(MpScrapShown(1, 0, 0x16, 0x3180, 0x3B80, 0x01, 0x32), "no pad button but a key: shown (words)");
    CHECK(!MpScrapShown(1, 0, 0, 0x3180, 0x3B80, 0x01, 0x32), "Scrap Book unbound: hidden");
    CHECK(MpToMapShown(1, 0x3B80, 0x32, 0x3180, 0x3380, 0x01, 0x16), "default: To Map shows");
    CHECK(!MpToMapShown(1, 0x3380, 0x32, 0x3180, 0x3380, 0x01, 0x16), "Map on the Scrap Book's button: hidden (the held Scrap Book closes first)");
    CHECK(!MpToMapShown(1, 0x3180, 0x32, 0x3180, 0x3380, 0x01, 0x16) && !MpToMapShown(0, 0x3B80, 0x32, 0x3180, 0x3380, 0x01, 0x16),
          "Map on Cancel / off: hidden");
    // IN366-001 (Codex pass 1): a key-only binding shared with a closing action (input.ini, no pad buttons)
    CHECK(!MpScrapShown(1, 0, 0x32, 0, 0, 0x01, 0x32), "keys only: Scrap Book on the Map's key: hidden (the Map closes first)");
    CHECK(!MpScrapShown(1, 0, 0x01, 0, 0, 0x01, 0x32), "keys only: Scrap Book on Cancel's key: hidden");
    CHECK(MpScrapShown(1, 0, 0x16, 0, 0, 0x01, 0x32), "keys only, all different: the scrap line shows");
    CHECK(!MpToMapShown(1, 0, 0x16, 0, 0, 0x01, 0x16), "keys only: Map on the Scrap Book's key: hidden (the held Scrap Book closes first)");
    CHECK(!MpToMapShown(1, 0, 0x01, 0, 0, 0x01, 0x16), "keys only: Map on Cancel's key: hidden");
    CHECK(MpToMapShown(1, 0, 0x32, 0, 0, 0x01, 0x16), "keys only, all different: To Map shows");
    // a non-conflicting pad button keeps the line though its key is shared (the line shows that pad button's glyph)
    CHECK(MpScrapShown(1, 0x3380, 0x32, 0x3180, 0x3B80, 0x01, 0x32), "Scrap Book key = Map key but its own pad button Y: shown");
    CHECK(MpToMapShown(1, 0x3B80, 0x16, 0x3180, 0x3380, 0x01, 0x16), "Map key = Scrap Book key but its own pad button: shown");
    // a pad button that closes first still hides the line, a good key or not (close wins: the line shows that glyph)
    CHECK(!MpScrapShown(1, 0x3B80, 0x16, 0x3180, 0x3B80, 0x01, 0x32) && !MpToMapShown(1, 0x3380, 0x32, 0x3180, 0x3380, 0x01, 0x16),
          "a closing pad button hides the line even with a good key");
    // unbound closing actions (code 0) never conflict; an unbound prompt action never shows
    CHECK(MpScrapShown(1, 0, 0x16, 0, 0, 0, 0) && MpToMapShown(1, 0, 0x32, 0, 0, 0, 0), "closing actions unbound: a key line shows");
    CHECK(!MpScrapShown(1, 0, 0, 0, 0, 0, 0) && !MpToMapShown(1, 0, 0, 0, 0, 0, 0), "nothing bound anywhere: hidden");
    // the composed bytes: 00 80, F0 nn, a space (00), the words (0x100 - c, a space 00), FF FF
    {
        static const unsigned char kWant[] = { 0x00, 0x80, 0xF0, 0x2F, 0x00, 0x100 - 'T', 0x100 - 'o', 0x00, 0x100 - 'M', 0x100 - 'a',
                                               0x100 - 'p', 0xFF, 0xFF };
        const int n = MpCompose(b, sizeof b, MP_GLYPH_NN0 + 15, "To Map");
        CHECK(n == (int)sizeof kWant && !memcmp(b, kWant, sizeof kWant), "[Y] To Map composes (%d bytes)", n);
    }
    CHECK(MpCompose(b, sizeof b, 0, "Map") == 7 && b[2] == 0x100 - 'M' && b[5] == 0xFF && b[6] == 0xFF, "words only: no icon");
    CHECK(MpCompose(b, 10, MP_GLYPH_NN0, "To Scrap Book") == 0, "too long for the buffer: 0");
    CHECK(MpCompose(b, sizeof b, MP_GLYPH_NN0 + 12, "Zoom in/out") == 2 + 3 + 11 + 2, "zoom line length");
    CHECK(MpCompose(b, sizeof b, 0, "Press Scrap Book to switch") == 2 + 26 + 2 && MpCompose(b, sizeof b, 0, "Press Map to switch") == 2 + 19 + 2,
          "the words lines fit (26 / 19 characters, the stock zoom line is 27)");
}

int main(int argc, char **argv)
{
    const char *path = argc > 1 ? argv[1] : "sh4.exe";
    long srcN = 0;
    char *src;
    g_exe = ReadAll(path, &g_exeN);
    if (!g_exe || g_exeN != 0x2AA000) {
        printf("FAIL: cannot read the stock exe %s (size %ld)\n", path, g_exeN);
        return 1;
    }
    src = (char *)ReadAll("..\\src\\mapprompt.inc", &srcN);
    if (!src) {
        printf("FAIL: cannot read ..\\src\\mapprompt.inc\n");
        return 1;
    }
    TestExe(src);
    TestRules();
    printf("%s: %d checks, %d failed\n", g_fail ? "FAILED" : "OK", g_n, g_fail);
    return g_fail ? 1 : 0;
}
