// v3.65 CH365E: native test of src\discard_sim.h and Discard Broken's sites (test\build_discard_test.cmd;
// DISCARD_DESIGN.md section 8). DcIsBroken for 0x00-0xFF (exactly the 12 clubs) against the exe's broken-id table, the
// prompt's bytes (00 80 header, Encode's characters, FF F6 FF FF), the pending request's rules (order, waits, the clock),
// Room 302's test, the box's steps; the stock exe (read only): the 16 bytes at 0x5304BA, the 14 at 0x53046B, every
// callee's first bytes, PlayerItemUse's gates that make Room 302's state assumption hold; and that discard.inc /
// post.inc / screenfx.inc say the same.
// Usage: out\discard_test.exe [path of the stock sh4.exe] (default SH4Decomp orig\sh4.exe)
#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../src/discard_sim.h"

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
// the stock exe's sections (GOG v7): .text VA 0x401000 at file 0x200, .rdata VA 0x5B7000 at 0x1B5600
static const unsigned char *Va(unsigned long va)
{
    if (va >= 0x401000 && va < 0x401000 + 0x1B5294) return g_exe + (va - 0x400E00);
    if (va >= 0x5B7000 && va < 0x5B7000 + 0x1D302) return g_exe + (va - 0x5B7000 + 0x1B5600);
    return NULL;
}
static char *Squash(const char *path)  // a source file without blanks (Site lines compare as written, line breaks or not)
{
    long n;
    char *s = (char *)ReadAll(path, &n);
    int i, j;
    if (!s) return NULL;
    for (i = j = 0; s[i]; ++i)
        if (s[i] != ' ' && s[i] != '\t' && s[i] != '\r' && s[i] != '\n') s[j++] = s[i];
    s[j] = 0;
    return s;
}

// ---------------------------------------------------------------- which items
static void TestBroken(void)
{
    int id, n = 0, nAny = 0;
    for (id = 0; id <= 0xFF; ++id) {
        n += DcIsBroken(id);
        nAny += DcIsBrokenAny(id);
        if (DcIsBroken(id)) CHECK(id >= 0x16 && id <= 0x2C && !(id & 1), "%02X is a broken club", id);
    }
    CHECK(n == 12 && nAny == 13, "12 broken clubs, 13 with the bottle (%d / %d)", n, nAny);
    CHECK(!DcIsBroken(0x2E) && DcIsBrokenAny(0x2E), "the Broken Wine Bottle: no prompt (Q1), logged as broken");
    CHECK(!DcIsBroken(0x15) && !DcIsBroken(0x2D) && !DcIsBroken(0x08) && !DcIsBroken(0x80), "whole clubs, the bottle, the Medallion, Eileen's: none");
}
static void TestBrokenTable(void)
{
    const unsigned char *brk = Va(0x5BF188), *bid = Va(0x5BF298);
    int i;
    if (!g_exe) return;
    for (i = 0; i < 13; ++i) {
        CHECK(bid[i] == brk[i] + 1, "gItemBrokenIds[%d] %02X = gItemBreakableIds %02X + 1", i, bid[i], brk[i]);
        CHECK(DcIsBrokenAny(bid[i]) && DcIsBroken(bid[i]) == (bid[i] != 0x2E), "broken id %02X: the rule agrees", bid[i]);
    }
    CHECK(brk[13] == 8 && bid[13] == 8, "the 14th entry is the Medallion (no broken form)");
}

// ---------------------------------------------------------------- the prompt's bytes
static void TestAsk(void)
{
    unsigned char b[64], e[64];
    const char *s = "It's broken. Discard?";
    const int len = (int)strlen(s);
    int k, i, over = 0;
    k = DcAskBytes(b, sizeof b, s);
    CHECK(k == 2 + len + 4, "the prompt is %d bytes (%d)", 2 + len + 4, k);
    CHECK(b[0] == 0x00 && b[1] == 0x80, "header 00 80 (byte mode)");
    CHECK(b[k - 4] == 0xFF && b[k - 3] == 0xF6 && b[k - 2] == 0xFF && b[k - 1] == 0xFF, "ends FF F6 FF FF (Yes/No, No first)");
    for (i = 2; i < k - 4; ++i) over += b[i] > 0xE0;
    CHECK(over == 0, "no byte above 0xE0 inside the words (%d)", over);
    // the same characters as sh4windowmod.c Encode (space 0, else 0x100 - c)
    e[0] = 0x00, e[1] = 0x80;
    for (i = 0; i < len; ++i) e[2 + i] = s[i] == ' ' ? 0 : (unsigned char)(0x100 - (unsigned char)s[i]);
    CHECK(!memcmp(b, e, 2 + len), "the words are Encode's bytes");
    CHECK(DcAskBytes(b, 2 + len + 3, s) == 0 && b[0] == 0 && b[1] == 0x80 && b[2] == 0xFF && b[3] == 0xFF, "too small: 0, an empty string");
    CHECK(DcAskBytes(b, 2 + len + 4, s) == 2 + len + 4, "exactly enough fits");
    CHECK(DcAskBytes(b, 64, s) <= 64 && 2 + len + 4 <= 64, "fits discard.inc's 64-byte buffer");
    CHECK(len == 21, "the user's sentence is 21 characters");
}

// ---------------------------------------------------------------- the request, Room 302, the box
static DcReqState Ok(void)
{
    DcReqState s;
    memset(&s, 0, sizeof s);
    s.on = s.avail = 1;
    s.slot = 3;
    s.item = s.slotItem = 0x16;
    return s;
}
static void TestRequest(void)
{
    DcReqState s = Ok();
    int why, slot, id, bad = 0;
    CHECK(DcWhy(&s) == DCW_OK && DcStep(&s, &why) == 1, "at rest: open");
    s = Ok(), s.on = 0;
    CHECK(DcWhy(&s) == DCW_OFF && DcStep(&s, &why) == -1, "Off: drop");
    s = Ok(), s.avail = 0;
    CHECK(DcWhy(&s) == DCW_OFF, "not available: drop");
    s = Ok(), s.slot = 10;
    CHECK(DcWhy(&s) == DCW_SLOT, "slot 10: drop");
    s = Ok(), s.slot = -1;
    CHECK(DcWhy(&s) == DCW_SLOT, "slot -1: drop");
    s = Ok(), s.slotItem = 0;
    CHECK(DcWhy(&s) == DCW_GONE && DcStep(&s, &why) == -1, "the slot was emptied: drop");
    s = Ok(), s.item = s.slotItem = 0x2E;
    CHECK(DcWhy(&s) == DCW_NOTBROKEN, "the bottle: drop");
    s = Ok(), s.moved = 1;
    CHECK(DcWhy(&s) == DCW_MOVED && DcStep(&s, &why) == -1, "another room or stage (a door, a load): drop at once");
    s = Ok(), s.moved = 1, s.slotItem = 0;
    CHECK(DcWhy(&s) == DCW_GONE, "an emptied slot before a move");
    s = Ok(), s.moved = 1, s.subMode = 2, s.phase = 2;
    CHECK(DcWhy(&s) == DCW_MOVED, "a move before a menu or a load's phase (no wait across a load)");
    s = Ok(), s.subMode = 2;
    CHECK(DcWhy(&s) == DCW_MENU && DcStep(&s, &why) == 0, "the pause: wait");
    s = Ok(), s.subReq = 1;
    CHECK(DcWhy(&s) == DCW_MENU, "a sub-mode requested: wait");
    s = Ok(), s.subMode = -1;
    CHECK(DcWhy(&s) == DCW_MENU, "a sub-mode starting: wait");
    s = Ok(), s.phase = 1;
    CHECK(DcWhy(&s) == DCW_PHASE, "a cut-scene: wait");
    s = Ok(), s.beltState = 2;
    CHECK(DcWhy(&s) == DCW_BELT, "the belt moves: wait");
    s = Ok(), s.beltReq = 2;
    CHECK(DcWhy(&s) == DCW_BELT, "a belt request: wait");
    s = Ok(), s.boxState = 7;
    CHECK(DcWhy(&s) == DCW_BOX, "a line of text up: wait");
    // order: the first that holds
    s = Ok(), s.on = 0, s.slotItem = 0, s.subMode = 2;
    CHECK(DcWhy(&s) == DCW_OFF, "Off before the rest");
    s = Ok(), s.slotItem = 0, s.subMode = 2, s.phase = 1;
    CHECK(DcWhy(&s) == DCW_GONE, "an emptied slot before a menu");
    s = Ok(), s.subMode = 2, s.phase = 1, s.beltState = 1, s.boxState = 3;
    CHECK(DcWhy(&s) == DCW_MENU, "a menu before the phase, the belt, the box");
    s = Ok(), s.phase = 1, s.beltState = 1, s.boxState = 3;
    CHECK(DcWhy(&s) == DCW_PHASE, "the phase before the belt");
    s = Ok(), s.beltState = 1, s.boxState = 3;
    CHECK(DcWhy(&s) == DCW_BELT, "the belt before the box");
    // the clock: a wait drops after DC_REQ_MS (the same at any frame rate); a drop is at once
    s = Ok(), s.subMode = 2, s.ageMs = DC_REQ_MS;
    CHECK(DcStep(&s, &why) == 0 && why == DCW_MENU, "1000 ms: still waiting");
    s.ageMs = DC_REQ_MS + 1;
    CHECK(DcStep(&s, &why) == -1 && why == DCW_MENU, "1001 ms: dropped, the reason kept");
    s = Ok(), s.ageMs = 5000;
    CHECK(DcStep(&s, &why) == 1, "at rest the age does not matter (the slot still holds it)");
    s = Ok(), s.slotItem = 0x18, s.ageMs = 0;
    CHECK(DcStep(&s, &why) == -1 && why == DCW_GONE, "another club in the slot: dropped at once");
    // v3.65 FIX1 P1C-DISCARD-001: a belt page flip since the use drops the request at once (never a wait), after the slot test
    s = Ok(), s.flipped = 1;
    CHECK(DcWhy(&s) == DCW_FLIPPED && DcStep(&s, &why) == -1 && !DcWhyIsWait(DCW_FLIPPED), "v3.65 FIX1: the page flipped: drop at once");
    s = Ok(), s.flipped = 1, s.slotItem = 0;
    CHECK(DcWhy(&s) == DCW_GONE, "v3.65 FIX1: an emptied slot before a flip");
    s = Ok(), s.flipped = 1, s.subMode = 2;
    CHECK(DcWhy(&s) == DCW_FLIPPED, "v3.65 FIX1: a flip before a menu (no wait)");
    // every slot and id
    for (slot = 0; slot < DC_BELT_SLOTS; ++slot)
        for (id = 0; id <= 0xFF; ++id) {
            s = Ok(), s.slot = slot, s.item = s.slotItem = id;
            if ((DcWhy(&s) == DCW_OK) != DcIsBroken(id)) ++bad;
        }
    CHECK(bad == 0, "every slot 0..9 x id: open exactly for the 12 clubs (%d wrong)", bad);
}
static void TestR302(void)
{
    int id, bad = 0;
    CHECK(DcR302Wants(1, 1, 0x16, 0, 0, 0, 0), "Room 302, a broken club, at rest");
    CHECK(!DcR302Wants(0, 1, 0x16, 0, 0, 0, 0), "Off");
    CHECK(!DcR302Wants(1, 2, 0x16, 0, 0, 0, 0) && !DcR302Wants(1, 10, 0x16, 0, 0, 0, 0), "not stage 1 (the worlds' hook; the hole crawl 0x0A out)");
    CHECK(!DcR302Wants(1, 1, 0x16, 1, 0, 0, 0), "[p+0x220] busy");
    CHECK(!DcR302Wants(1, 1, 0x16, 0, 1, 0, 0), "[p+0x218] busy");
    CHECK(!DcR302Wants(1, 1, 0x16, 0, 0, 1, 0), "[p+0x228] busy");
    CHECK(!DcR302Wants(1, 1, 0x16, 0, 0, 0, 1), "[p+0x3B0] busy");
    for (id = 0; id <= 0xFF; ++id)
        if (DcR302Wants(1, 1, id, 0, 0, 0, 0) != DcIsBroken(id)) ++bad;
    CHECK(bad == 0, "every id but the 12 refused (%d wrong)", bad);
}
static void TestBox(void)
{
    CHECK(DcBoxStep(4, 0, 0) == DCB_YES, "answered Yes");
    CHECK(DcBoxStep(4, 1, 0) == DCB_NO, "answered No (cancel picks No too)");
    CHECK(DcBoxStep(4, -1, 0) == DCB_NO, "a strange answer is No");
    CHECK(DcBoxStep(3, 0, 60000) == DCB_WAIT, "the question up: wait for the player, however long");
    CHECK(DcBoxStep(1, 0, 100) == DCB_WAIT && DcBoxStep(1, 0, DC_BOX_MS) == DCB_WAIT, "not yet the answers, <= 2 s: wait");
    CHECK(DcBoxStep(1, 0, DC_BOX_MS + 1) == DCB_STUCK, "no answers after 2 s: left as No");
    CHECK(DcBoxStep(0, 0, 0) == DCB_LOST && DcBoxStep(2, 0, 0) == DCB_LOST, "cleared or closed by another path: No");
}

// ---------------------------------------------------------------- the stock exe and the sources
// v3.65 FIX2 CH365E-DISCARD-001: what discard.inc reads after HudBeltRemoveAt (the real chain runs in inventory_test)
static void TestAfterRemove(void)
{
    int n, bad = 0;
    for (n = 2; n <= 999; ++n) {
        bad += DcAfterRemove(0x16, n, 0x16, n - 1, 0) != DCR_ONE_LEFT;  // one of a stack: the rest stays, no animation
        bad += DcAfterRemove(0x16, n, 0, 0, 1) != DCR_WRONG;            // the whole stack gone: never
        bad += DcAfterRemove(0x16, n, 0x16, n, 0) != DCR_WRONG;         // nothing taken
        bad += DcAfterRemove(0x16, n, 0x16, n - 2, 0) != DCR_WRONG;     // two taken
        bad += DcAfterRemove(0x16, n, 0x18, n - 1, 0) != DCR_WRONG;     // another club there
        bad += DcAfterRemove(0x16, n, 0x16, n - 1, 1) != DCR_WRONG;     // animated while some stay
    }
    CHECK(!bad, "v3.65 FIX2: a stack of 2..999: only count - 1 of the same club without animation is one of a stack (%d wrong)", bad);
    CHECK(DcAfterRemove(0x16, 1, 0, 0, 1) == DCR_LAST && DcAfterRemove(0x16, 1, 0x16, 1, 1) == DCR_LAST &&
          DcAfterRemove(0x16, 1, 0x16, 1, 0) == DCR_WRONG && DcAfterRemove(0x16, 0, 0x16, 0, 0) == DCR_WRONG,
          "v3.65 FIX2: the last one: emptied and animated (the next club may close the gap); not animated or none there: wrong");
}
static void TestExe(const char *path)
{
    static const struct { unsigned long va; unsigned char b[16]; int n; const char *what; } k[] = {
        { 0x5304BA, { 0x57, 0xE8, 0xC0, 0x48, 0x01, 0x00, 0x83, 0xC4, 0x04, 0x85, 0xC0, 0x0F, 0x85, 0x85, 0x00, 0x00 }, 16, "the worlds' site" },
        { 0x53046B, { 0xA1, 0x90, 0x5A, 0xFD, 0x00, 0x83, 0xF8, 0x01, 0x0F, 0x84, 0xD7, 0x00, 0x00, 0x00 }, 14, "Room 302's site" },
        { 0x544D80, { 0x56, 0x8B, 0x74, 0x24, 0x08, 0x57, 0x56, 0x33, 0xFF }, 9, "PlayerWeaponIsBroken" },
        { 0x4F8DD0, { 0xA1, 0x50, 0xBF, 0x07, 0x01, 0x85, 0xC0 }, 7, "overlay request" },
        { 0x4F8E40, { 0xA1, 0x54, 0xBF, 0x07, 0x01, 0x85, 0xC0 }, 7, "overlay callback" },
        { 0x4F8E60, { 0xE8, 0x8B, 0xA3, 0xF0, 0xFF }, 5, "leave the overlay" },
        { 0x50C2A0, { 0x8B, 0x44, 0x24, 0x08, 0x8B, 0x4C, 0x24, 0x04, 0x50, 0x51 }, 10, "MsgBoxOpen" },
        { 0x50ADF0, { 0xA1, 0x60, 0xCF, 0x08, 0x01, 0xC3 }, 6, "MsgBoxGetState" },
        { 0x50C210, { 0xA1, 0x90, 0xCF, 0x08, 0x01, 0xC3 }, 6, "MsgBoxGetAnswer" },
        { 0x50AE00, { 0x33, 0xC0, 0xA3, 0x60, 0xCF, 0x08, 0x01 }, 7, "MsgBoxClear" },
        { 0x516E30, { 0x56, 0x8B, 0x74, 0x24, 0x08, 0x57, 0x56 }, 7, "HudBeltRemoveAt" },
        { 0x515180, { 0x66, 0xA1, 0x84, 0xEC, 0x08, 0x01, 0xC3 }, 7, "HudBeltGetCursor" },
        { 0x514C40, { 0x83, 0xEC, 0x0C, 0x53, 0x56, 0x57, 0x33, 0xFF }, 8, "HudBeltRebuild" },  // v3.65 FIX2 CH365E-DISCARD-001
    };
    // PlayerItemUse's gates (0x53018F-0x5301A9): `push ebx; call 5328C0; test eax, eax; mov ebx, 63h; jne 5301AA;
    // cmp [esi+214h], ebx; jne 530550`: the use goes on only while 0x5328C0 (state 0 and the busy words 0) or the state
    // is 0x63; class 4's own gate at 0x530459 asks state 0 or 0x63 (ebx): so it holds whenever the use reaches it (Room
    // 302 too: hook 2 needs no fallback)
    static const unsigned char kGate[] = { 0x53, 0xE8, 0x2B, 0x27, 0x00, 0x00, 0x85, 0xC0, 0xBB, 0x63, 0x00, 0x00, 0x00, 0x75, 0x0C,
                                           0x39, 0x9E, 0x14, 0x02, 0x00, 0x00, 0x0F, 0x85, 0xA6, 0x03, 0x00, 0x00 };
    static const unsigned char kCase4[] = { 0x8B, 0x86, 0x14, 0x02, 0x00, 0x00, 0x85, 0xC0, 0x74, 0x08, 0x3B, 0xC3, 0x0F, 0x85, 0xE5, 0x00,
                                            0x00, 0x00 };  // 0x530459: mov eax, [esi+214h]; test; je 53046B; cmp eax, ebx; jne 530550
    static const unsigned char k5328C0[] = { 0x8B, 0x0D, 0x34, 0x11, 0x0A, 0x01 };  // mov ecx, [10A1134] (gPlayer[0].state = +0x214)
    char *src;
    int i, j;
    g_exe = ReadAll(path, &g_exeN);
    CHECK(g_exe != NULL && g_exeN > 0x2A0000, "the stock exe %s is readable", path);
    if (!g_exe) return;
    for (i = 0; i < (int)(sizeof k / sizeof k[0]); ++i) CHECK(!memcmp(Va(k[i].va), k[i].b, k[i].n), "%08lX %s: stock bytes", k[i].va, k[i].what);
    CHECK(0x5304BB + 5 + *(const int *)(Va(0x5304BB) + 1) == 0x544D80, "0x5304BB calls PlayerWeaponIsBroken 0x544D80");
    CHECK(*(const unsigned long *)(Va(0x53046B) + 1) == 0xFD5A90, "0x53046B loads gGame.stage 0xFD5A90");
    CHECK(0x530473 + 6 + *(const int *)(Va(0x530473) + 2) == 0x530550 && 0x5304C5 + 6 + *(const int *)(Va(0x5304C5) + 2) == 0x530550,
          "both refusals jump to the same return 0x530550");
    CHECK(!memcmp(Va(0x53018F), kGate, sizeof kGate), "PlayerItemUse's free-player gate (state 0 or 0x63)");
    CHECK(0x530190 + 5 + *(const int *)(Va(0x530190) + 1) == 0x5328C0, "the gate calls 0x5328C0");
    CHECK(!memcmp(Va(0x530459), kCase4, sizeof kCase4), "class 4's state gate (0 or 0x63) at 0x530459");
    CHECK(!memcmp(Va(0x5328C0), k5328C0, sizeof k5328C0), "0x5328C0 reads the player's state first");
    CHECK(Va(0x5304BA)[0] == 0x57, "edi (the item) is pushed for 0x544D80");
    // v3.65 FIX2 CH365E-DISCARD-001: HudBeltRemoveAt takes ONE: GetId 4F5A70, HudBeltRebuild 514C40 (before the consume), then
    // ItemPocketConsume 4F5D90 (count - 1 at 4F5DAE, written at 4F5DB2 = Stackable Items' st_usep site, `ja 4F5DEE` = return 0
    // while the count is above 0); only a return 1 (the entry emptied) sets gHudBelt.request 2 / requestSlot (the animation)
    CHECK(0x516E37 + 5 + *(const int *)(Va(0x516E37) + 1) == 0x4F5A70 && 0x516E3E + 5 + *(const int *)(Va(0x516E3E) + 1) == 0x514C40 &&
          0x516E44 + 5 + *(const int *)(Va(0x516E44) + 1) == 0x4F5D90, "v3.65 FIX2: 0x516E30 calls GetId, Rebuild, then the consume");
    {
        static const unsigned char kStore[] = { 0x66, 0x89, 0x0C, 0xC5, 0x64, 0x7B, 0x3D, 0x01, 0x77, 0x32 };
        static const unsigned char kTest[] = { 0x85, 0xC0, 0x74, 0x5D };
        static const unsigned char kReq[] = { 0xC7, 0x05, 0x98, 0xEC, 0x08, 0x01, 0x02, 0x00, 0x00, 0x00 };
        static const unsigned char kSlot[] = { 0x89, 0x35, 0x9C, 0xEC, 0x08, 0x01 };
        CHECK(Va(0x4F5DAE)[0] == 0x49 && !memcmp(Va(0x4F5DB2), kStore, sizeof kStore),
              "v3.65 FIX2: 0x4F5D90 takes one (dec ecx; the count written; ja 4F5DEE while above 0)");
        CHECK(!memcmp(Va(0x516E4C), kTest, sizeof kTest) && !memcmp(Va(0x516E67), kReq, sizeof kReq) &&
              !memcmp(Va(0x516E71), kSlot, sizeof kSlot), "v3.65 FIX2: only a consume that emptied the entry animates (request 2, the slot)");
    }
    src = Squash("..\\src\\discard.inc");
    CHECK(src != NULL, "src\\discard.inc is readable");
    if (src) {
        for (i = 0; i < (int)(sizeof k / sizeof k[0]); ++i) {
            char want[200];
            int o = sprintf(want, "{0x%06lX,{", k[i].va);
            for (j = 0; j < k[i].n; ++j) o += sprintf(want + o, "0x%02X%s", k[i].b[j], j + 1 < k[i].n ? "," : "");
            sprintf(want + o, "},%d}", k[i].n);
            CHECK(strstr(src, want) != NULL, "discard.inc's Site %s is %s", k[i].what, want);
        }
        CHECK(strstr(src, "GpBranch(&set[0],0x5304BB,0xE8,hkDcBroken,5);GpBranch(&set[1],0x53046B,0xE8,hkDcR302,5);g_dcReady=GpApplyAll(set,2,") != NULL,
              "both hooks are one set (all or nothing)");
        CHECK(strstr(src, "#defineDC_ID0(CH365E_V65+324)") != NULL && strstr(src, "enum{DCM_L,DCM_D0,DCM_D1,DCM_NA,DCM_ASK,DCM_N};") != NULL,
              "the prompt is V65 + 328");
        CHECK(strstr(src, "#defineDC_ASK_TEXT\"It'sbroken.Discard?\"") != NULL, "the user's sentence");
        free(src);
    }
    for (i = 0; i < 2; ++i) {  // DISCARD_DESIGN risk 2: the box keeps the scene filter as the game's message overlay does
        const char *f = i ? "..\\src\\screenfx.inc" : "..\\src\\post.inc";
        char *s = Squash(f);
        CHECK(s && strstr(s, "*(volatileint*)0x107BF54==1&&(*(volatileDWORD*)0x107BF5C==0x50A5A0||*(volatileDWORD*)0x107BF5C==DcAskFrameAddr())"),
              "%s: overlay 1 with the message callback or Discard's box", f);
        CHECK(s && !strstr(s, "0x107BF54==1&&*(volatileDWORD*)0x107BF5C==0x50A5A0;"), "%s: no test left with the message callback alone", f);
        free(s);
    }
}

int main(int argc, char **argv)
{
    TestBroken();
    TestAsk();
    TestRequest();
    TestR302();
    TestBox();
    TestAfterRemove();  // v3.65 FIX2 CH365E-DISCARD-001
    TestExe(argc > 1 ? argv[1] : "sh4.exe");
    TestBrokenTable();
    printf("discard_test: %d checks, %d failures\n", g_n, g_fail);
    return g_fail ? 1 : 0;
}
