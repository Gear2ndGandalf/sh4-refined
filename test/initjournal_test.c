// v3.72 FIX (R372-001): native test of src\initjournal_sim.h (the init journal and the patch gate).
// Build + run: test\build_initjournal_test.cmd
#include <stdio.h>
#include <string.h>
#define IJ_MAX_ENTRIES 8u
#define IJ_POOL_BYTES 64u
#include "../src/initjournal_sim.h"

static int g_fail, g_pass;
static void Check(int ok, const char *what)
{
    if (ok) ++g_pass;
    else { ++g_fail; printf("FAIL %s\n", what); }
}

static int g_writes;
static int WriteMem(void *dst, const void *src, unsigned len) { memcpy(dst, src, len); ++g_writes; return 1; }
static int g_refuseAt;  // the n-th write fails (0 = none)
static int WriteSome(void *dst, const void *src, unsigned len)
{
    if (++g_writes == g_refuseAt) return 0;
    memcpy(dst, src, len);
    return 1;
}

// The caller's pattern: gate, then the write (skipped when refused).
static IjJournal g_j;
static volatile long g_faulted, g_on;
static int Patch(unsigned char *p, const char *bytes, unsigned len)
{
    if (!IjGate(&g_faulted, &g_on, &g_j, p, len)) return 0;
    memcpy(p, bytes, len);
    return 1;
}

int main(void)
{
    unsigned char buf[64], orig[64];
    unsigned i, n;
    int failed;
    for (i = 0; i < sizeof buf; ++i) buf[i] = (unsigned char)(i * 7 + 1);
    memcpy(orig, buf, sizeof buf);

    // 1. record + reverse restore; overlapping ranges end at the original bytes
    IjReset(&g_j);
    g_faulted = 0, g_on = 1;
    Check(Patch(buf + 4, "AAAAAAAA", 8), "patch 1 allowed");
    Check(Patch(buf + 8, "BBBBBBBB", 8), "patch 2 (overlaps 1) allowed");
    Check(Patch(buf + 2, "CCCC", 4), "patch 3 (overlaps 1) allowed");
    Check(Patch(buf + 6, "DD", 2), "patch 4 (inside 1 and 3's neighbour) allowed");
    Check(g_j.n == 4 && g_j.used == 22 && !g_j.overflow, "4 ranges, 22 bytes, no overflow");
    Check(memcmp(buf, orig, sizeof buf) != 0, "buffer changed");
    g_writes = 0;
    n = IjRestore(&g_j, WriteMem, &failed);
    Check(n == 4 && !failed && g_writes == 4, "4 ranges restored, none failed");
    Check(memcmp(buf, orig, sizeof buf) == 0, "overlapping ranges restore to the original");

    // 2. the same byte written twice: the restore ends at the first original
    IjReset(&g_j);
    Patch(buf + 20, "X", 1);
    Patch(buf + 20, "Y", 1);
    Check(buf[20] == 'Y', "second write landed");
    IjRestore(&g_j, WriteMem, &failed);
    Check(buf[20] == orig[20], "twice-written byte back to the original");

    // 3. journal off (after Init): writes allowed, nothing recorded
    IjReset(&g_j);
    g_on = 0;
    Check(Patch(buf + 30, "ZZ", 2), "journal off: allowed");
    Check(g_j.n == 0 && g_j.used == 0, "journal off: nothing recorded");
    memcpy(buf, orig, sizeof buf);

    // 4. overflow: entries
    IjReset(&g_j);
    g_on = 1;
    for (i = 0; i < 9; ++i) Check(Patch(buf + i, "Q", 1), "overflow by entries: every write still allowed");
    Check(g_j.n == 8 && g_j.overflow, "overflow by entries: 8 kept, flag set");
    memcpy(buf, orig, sizeof buf);

    // 5. overflow: pool bytes (64)
    IjReset(&g_j);
    Check(Patch(buf, "0123456789012345678901234567890123456789", 40), "pool: 40 bytes allowed");
    Check(!g_j.overflow, "pool: 40 of 64 fit");
    Check(Patch(buf + 40, "012345678901234567890123", 24), "pool: 24 more allowed");
    Check(g_j.used == 64 && !g_j.overflow, "pool: exactly full, no overflow");
    {
        unsigned char extra[2] = { 1, 2 };
        Check(Patch(extra, "x", 1), "pool full: write still allowed");
        Check(extra[0] == 'x', "pool full: the write landed");
    }
    Check(g_j.overflow && g_j.n == 2, "pool full: overflow set, the range not kept");
    IjRestore(&g_j, WriteMem, &failed);
    Check(memcmp(buf, orig, sizeof buf) == 0, "pool full: the recorded ranges restored");
    memcpy(buf, orig, sizeof buf);

    // 6. a failed restore write: the others are still written, failed set
    IjReset(&g_j);
    Patch(buf + 0, "aa", 2);
    Patch(buf + 10, "bb", 2);
    Patch(buf + 20, "cc", 2);
    g_writes = 0, g_refuseAt = 2;  // the middle one (restored second)
    n = IjRestore(&g_j, WriteSome, &failed);
    Check(n == 2 && failed, "one restore write failed: 2 written, failed set");
    Check(buf[0] == orig[0] && buf[10] == 'b' && buf[20] == orig[20], "the other two restored");
    memcpy(buf, orig, sizeof buf);

    // 7. the gate refuses after the fault flag (and records nothing)
    IjReset(&g_j);
    g_on = 1;
    Patch(buf + 5, "ok", 2);
    g_faulted = 1;
    Check(!Patch(buf + 40, "no", 2), "faulted: refused");
    Check(buf[40] == orig[40] && buf[41] == orig[41], "faulted: the bytes are untouched");
    Check(g_j.n == 1, "faulted: nothing recorded");
    g_on = 0;
    Check(!Patch(buf + 40, "no", 2), "faulted, journal off: still refused");
    IjRestore(&g_j, WriteMem, &failed);
    Check(memcmp(buf, orig, sizeof buf) == 0, "faulted: the rollback restores the earlier write");

    // 8. zero length: allowed, nothing recorded
    IjReset(&g_j);
    g_faulted = 0, g_on = 1;
    Check(IjGate(&g_faulted, &g_on, &g_j, buf, 0) == 1 && g_j.n == 0, "zero length: allowed, not recorded");

    printf("initjournal_test: %d passed, %d failed\n", g_pass, g_fail);
    return g_fail ? 1 : 0;
}
