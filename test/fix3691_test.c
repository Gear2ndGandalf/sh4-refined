// v3.69.1 CR3691: the native test of the crash fix's pure rules: texreset_sim.h (a Pool=1 replacement followed through the
// game's moves; which slots are cleared after the reset release), the whole-file keys of EnmEnsureFileKeys (enemies_sim.h
// EnmWholeKey / EnmKeyAdd, the 01:07:04 dump's pairs) and pvship_sim.h (where the shipped stock picture is read from).
// Build and run: test\build_fix3691_test.cmd.
#include <stdio.h>
#include "../src/texreset_sim.h"
#include "../src/enemies_sim.h"
#include "../src/pvship_sim.h"

static int g_fail, g_n;
#define CHECK(c)                                                         \
    do {                                                                 \
        ++g_n;                                                           \
        if (!(c)) ++g_fail, printf("FAIL line %d: %s\n", __LINE__, #c); \
    } while (0)

static void TestLive(void)
{
    TrsAddr pp;
    // the crash: the knife's replacement 0x03C78F60 made at slot 0x15CFB0D4, the file parked and unparked; the list's node now
    // names slot 0x1614D0D4, which holds the texture -> live, our slot follows (v3.69.0 called it dead)
    pp = 0x15CFB0D4;
    CHECK(TrsLive(1, 0x1614D0D4, 0x03C78F60, 0x03C78F60, &pp) == TRS_LIVE_MOVED && pp == 0x1614D0D4);
    CHECK(TrsLive(1, 0x1614D0D4, 0x03C78F60, 0x03C78F60, &pp) == TRS_LIVE && pp == 0x1614D0D4);  // asked again: unchanged
    // released by the arena (node erased) -> dead, slot untouched
    pp = 0x15CFB0D4;
    CHECK(TrsLive(0, 0, 0, 0x03C78F60, &pp) == TRS_DEAD && pp == 0x15CFB0D4);
    // the node's slot names another object (a new texture at the slot) -> dead
    CHECK(TrsLive(1, 0x1614D0D4, 0x03C7CDE0, 0x03C78F60, &pp) == TRS_DEAD && pp == 0x15CFB0D4);
    CHECK(TrsLive(1, 0x1614D0D4, 0, 0x03C78F60, &pp) == TRS_DEAD);  // the slot cleared
    CHECK(TrsLive(1, 0, 0, 0x03C78F60, &pp) == TRS_DEAD);           // a node without a slot
    CHECK(TrsLive(1, 0x1614D0D4, 0, 0, &pp) == TRS_DEAD);           // no texture
}

static void TestNull(void)
{
    const TrsAddr lo = 0x14900000, hi = 0x18900000;  // gArena base / end in the dump
    // an untracked DEFAULT bank texture in a loaded file (128x64, 7 levels) and one in a parked file
    CHECK(TrsNullCandidate(1, 0, 0x1614D0D4, lo, hi, 128, 64, 7));
    CHECK(TrsNullCandidate(1, 0, 0x186DB81C, lo, hi, 512, 256, 10));
    CHECK(!TrsNullCandidate(0, 0, 0x1614D0D4, lo, hi, 128, 64, 7));   // MANAGED (every stock bank texture): never
    CHECK(!TrsNullCandidate(1, 1, 0x1614D0D4, lo, hi, 128, 64, 7));   // held by us (kept over the reset)
    CHECK(!TrsNullCandidate(1, 0, 0x00F777E4, lo, hi, 128, 64, 7));   // a slot outside the arena (the game's globals)
    CHECK(!TrsNullCandidate(1, 0, 0x188FFFFE, lo, hi, 128, 64, 7));   // straddles the end
    CHECK(!TrsNullCandidate(1, 0, 0x18900000, lo, hi, 128, 64, 7));   // at the end
    CHECK(!TrsNullCandidate(1, 0, 0x1614D0D6, lo, hi, 128, 64, 7));   // not aligned
    CHECK(!TrsNullCandidate(1, 0, 0x1614D0D4, 0, 0, 128, 64, 7));     // no arena read
    CHECK(!TrsNullCandidate(1, 0, 0x1614D0D4, lo, hi, 0, 64, 7));     // not a texture record
    CHECK(!TrsNullCandidate(1, 0, 0x1614D0D4, lo, hi, 8192, 64, 7));
    CHECK(!TrsNullCandidate(1, 0, 0x1614D0D4, lo, hi, 128, 64, 0));
    CHECK(!TrsNullCandidate(1, 0, 0x1614D0D4, lo, hi, 128, 64, 14));
    // after the release
    CHECK(TrsShouldNull(0, 0x03C78F60, 0x03C78F60));   // released, the slot still names it -> cleared
    CHECK(!TrsShouldNull(1, 0x03C78F60, 0x03C78F60));  // the release kept it (GetLevelDesc failed): untouched
    CHECK(!TrsShouldNull(0, 0, 0x03C78F60));           // already none
    CHECK(!TrsShouldNull(0, 0x03C7CDE0, 0x03C78F60));  // the slot names another object
    CHECK(!TrsShouldNull(0, 0, 0));
}

static void TestKeys(void)
{
    // RzLoadWeaponFiles' pairs (ItemGetModelFile, ItemGetTextureFile): the Knife 0xF000F01C / 0xF001F01C, the Steel Pipe
    // 0xF000F004 / 0xF001F004: one whole file each (v3.69.0 requested both ids: cache entries 28 + 30, 4 + 5 in the dump)
    unsigned k[8];
    int n = 0;
    CHECK(EnmWholeKey(0xF001F01Cu) == 0xF000F01Cu);
    CHECK(EnmWholeKey(0xF000F01Cu) == 0xF000F01Cu);
    CHECK(EnmWholeKey(0x0801F01Cu) == 0);  // not a file key
    n = EnmKeyAdd(k, n, 8, 0xF000F01Cu);
    n = EnmKeyAdd(k, n, 8, 0xF001F01Cu);
    CHECK(n == 1 && k[0] == 0xF000F01Cu);
    n = 0;
    n = EnmKeyAdd(k, n, 8, 0xF001F004u);  // the texture key first
    n = EnmKeyAdd(k, n, 8, 0xF000F004u);
    CHECK(n == 1 && k[0] == 0xF000F004u);
    n = EnmKeyAdd(k, n, 8, 0xF800F057u);  // bit 27 (the second table) stays: another file
    CHECK(n == 2 && k[1] == 0xF800F057u);
    n = EnmKeyAdd(k, n, 2, 0xF000F058u);  // full: not added
    CHECK(n == 2);
}

static void TestShip(void)
{
    CHECK(PvShipWhere(1, 1, 1) == PVSHIP_SUB);   // the package's place wins over an older root copy
    CHECK(PvShipWhere(1, 0, 1) == PVSHIP_SUB);   // a public install
    CHECK(PvShipWhere(0, 1, 1) == PVSHIP_ROOT);  // an older package / a dev folder: the game folder's copy
    CHECK(PvShipWhere(0, 0, 1) == PVSHIP_SUB);   // missing: named at the package's place
    CHECK(PvShipWhere(0, 1, 0) == PVSHIP_ROOT);  // preview\'s path too long
    CHECK(PvShipWhere(1, 0, 0) == PVSHIP_ROOT);  // (a sub path that did not fit is never used)
    CHECK(PvShipWhere(0, 0, 0) == PVSHIP_ROOT);
}

int main(void)
{
    TestLive();
    TestNull();
    TestKeys();
    TestShip();
    printf("fix3691_test: %d checks, %d failed\n", g_n, g_fail);
    return g_fail ? 1 : 0;
}
