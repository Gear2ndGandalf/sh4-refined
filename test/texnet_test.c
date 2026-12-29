// texnet_test.c: v3.101.0 POOL: the pure rules of src\texnet_sim.h (how much of an HD picture is loaded with so much of the address space free
// in one piece) and texreset_sim.h rule 4 (after a failed Reset). No game, no Direct3D. Build and run: build_texnet_test.cmd
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "../src/texpack_core.h"
#include "../src/texnet_sim.h"
#include "../src/texreset_sim.h"
static int g_n, g_fail;
#define CHECK(c) (++g_n, (c) ? 0 : (++g_fail, printf("BAD line %d: %s\n", __LINE__, #c)))
#define MB (1048576.0)
static size_t g_free;
static int g_walks;
static size_t Walk(void) { ++g_walks; return g_free; }
static void Dds(TpDds *t, unsigned w, unsigned h, unsigned fmt, unsigned levels)  // through the real parser, header only
{
    unsigned char d[148];
    memset(d, 0, sizeof d), memcpy(d, "DDS ", 4);
    d[4] = 124, *(unsigned *)(d + 8) = 0x20000, *(unsigned *)(d + 12) = h, *(unsigned *)(d + 16) = w, *(unsigned *)(d + 28) = levels, d[80] = 4, *(unsigned *)(d + 84) = fmt;
    CHECK(!TpDdsParse(d, 0x10000000, t));
}
int main(void)
{
    const size_t R = (size_t)TN_RESERVE_MB << 20;
    TpDds t, u;
    TnState s;
    int i, k;
    Dds(&t, 4096, 4096, TP_FMT_DXT3, 13);
    CHECK(TnCopyBytes(&t, 0) / MB > 21.3 && TnCopyBytes(&t, 0) / MB < 21.4);  // u3\RESULTS.md: 21.4 in one piece
    // the largest free blocks measured there: 366 with Pool=1, 237 / 132 at doors with copies: whole; 68, 49 (the copies), 23, 17
    CHECK(TnPick(&t, 256, 256, (size_t)366 << 20, R, R, 0) == 0 && TnPick(&t, 256, 256, (size_t)237 << 20, R, R, 0) == 0 && TnPick(&t, 256, 256, (size_t)132 << 20, R, R, 0) == 0);
    CHECK(TnPick(&t, 256, 256, (size_t)90 << 20, R, R, 0) == 1 && TnPick(&t, 256, 256, (size_t)68 << 20, R, R, 0) == 2);
    CHECK(TnPick(&t, 256, 256, (size_t)49 << 20, R, R, 0) == TN_STOCK && TnPick(&t, 256, 256, 0, R, R, 0) == TN_STOCK);
    for (i = 0, k = TN_STOCK; i < 400; ++i) {  // more room is never a smaller picture
        const int n = TnPick(&t, 256, 256, (size_t)i << 20, R, R, 0), a = k == TN_STOCK ? 9 : k, b = n == TN_STOCK ? 9 : n;
        CHECK(b <= a);
        CHECK(n == TN_STOCK || 2 * TnCopyBytes(&t, n) + R <= (size_t)i << 20);
        k = n;
    }
    CHECK(TnPick(&t, 2048, 2048, (size_t)90 << 20, R, R, 0) == TN_STOCK);  // half of it is no larger than the game's own
    CHECK(TnPick(&t, 1024, 2048, (size_t)70 << 20, R, R, 0) == TN_STOCK);
    CHECK(TnPick(&t, 256, 256, (size_t)366 << 20, R, R, 1) == 1);          // a refill never makes a small one large
    u = t, TnShift(&u, 1);
    CHECK(u.w == 2048 && u.h == 2048 && u.levels == 12 && u.off[0] == t.off[1] && u.size[11] == t.size[12] && TnCopyBytes(&u, 0) == TnCopyBytes(&t, 1));
    CHECK(TnDropTo(&t, 2048, 2048) == 1 && TnDropTo(&t, 1024, 1024) == 2 && !TnDropTo(&t, 512, 512) && !TnDropTo(&t, 4096, 4096) && !TnDropTo(&t, 2048, 1024));
    Dds(&u, 4096, 4096, TP_FMT_DXT3, 1), CHECK(TnPick(&u, 256, 256, (size_t)90 << 20, R, R, 0) == TN_STOCK);  // no smaller level
    Dds(&u, 1032, 1032, TP_FMT_DXT1, 4), CHECK(TnCanDrop(&u, 1) && !TnCanDrop(&u, 2));                      // 516 is whole blocks, 258 is not
    // a batch: 40 pictures of 21.3 MB with a lot of room: one walk as long as the estimate lasts
    memset(&s, 0, sizeof s), g_walks = 0, g_free = (size_t)1900 << 20;
    for (i = 0; i < 40; ++i) CHECK(TnAsk(&s, &t, 256, 256, R, R, 0, i == 0, Walk) == 0);
    CHECK(g_walks == 1);
    g_free = (size_t)366 << 20, g_walks = 0;  // Pool=1's worst: whole all the same, a walk for every few pictures
    for (i = 0; i < 40; ++i) CHECK(TnAsk(&s, &t, 256, 256, R, R, 0, i == 0, Walk) == 0);
    CHECK(g_walks > 1 && g_walks <= 8);
    g_free = 0, g_walks = 0, CHECK(TnAsk(&s, &t, 256, 256, 0, 0, 0, 1, Walk) == 0 && !g_walks);  // off
    // RESERVE: which reserve when; the 128 MB block that dgVoodoo2 takes after a change of room (Pool=0) has its place at every step
    CHECK(TnReserveMB(-1, 1, 0) == 192 && TnReserveMB(-1, 1, 1) == 64 && TnReserveMB(-1, 0, 0) == 64 && TnReserveMB(-1, 0, 1) == 64);
    CHECK(TnReserveMB(0, 1, 0) == 0 && TnReserveMB(64, 1, 0) == 64 && TnReserveMB(512, 0, 1) == 512);
    CHECK(TnLowMB(-1, 1, 0) == 136 && TnLowMB(-1, 1, 1) == 64 && TnLowMB(-1, 0, 0) == 64 && TnLowMB(0, 1, 0) == 0 && TnLowMB(512, 1, 0) == 512);
    {
        const size_t H = (size_t)TnReserveMB(-1, 1, 0) << 20, L = (size_t)TnLowMB(-1, 1, 0) << 20;
        for (i = 0, k = TN_STOCK; i < 600; ++i) {
            const int n = TnPick(&t, 256, 256, (size_t)i << 20, H, L, 0), a = k == TN_STOCK ? 9 : k, c = n == TN_STOCK ? 9 : n;
            CHECK(c <= a);
            CHECK(n == TN_STOCK || ((size_t)i << 20) - 2 * TnCopyBytes(&t, (unsigned)n) >= (n == 2 ? L : H));
            k = n;
        }
        // LIVE3101B: 185, 199, 201, 206 from run to run: softer, never the whole pack off; 140 at worst; below it the game's own
        CHECK(TnPick(&t, 256, 256, (size_t)185 << 20, H, L, 0) == 2 && TnPick(&t, 256, 256, (size_t)199 << 20, H, L, 0) == 2 && TnPick(&t, 256, 256, (size_t)206 << 20, H, L, 0) == 1);
        CHECK(TnPick(&t, 256, 256, (size_t)140 << 20, H, L, 0) == 2 && TnPick(&t, 256, 256, (size_t)138 << 20, H, L, 0) == TN_STOCK && TnPick(&t, 256, 256, (size_t)240 << 20, H, L, 0) == 0);
        Dds(&u, 1024, 1024, TP_FMT_DXT3, 11), CHECK(TnPick(&u, 256, 256, (size_t)140 << 20, H, L, 0) == 0);  // a small one stays whole
        CHECK(TnPick(&u, 256, 256, (size_t)90 << 20, R, L, 0) == 0);  // low is never more than the reserve
    }
    // after a failed Reset
    CHECK(TrsFailRule(0x88760868ul, 1) == TRS_FAIL_KEEP && TrsFailRule(0x88760869ul, 300) == TRS_FAIL_KEEP && TrsFailRule(0x88760868ul, 301) == TRS_FAIL_GIVE);
    CHECK(TrsFailRule(0x8876086Cul, 1) == TRS_FAIL_GIVE && TrsFailRule(0x8876017Cul, 1) == TRS_FAIL_GIVE);
    for (i = 1, k = 0; i <= 3600; ++i) k += TrsFailSay((unsigned)i);
    CHECK(k == 9);
    printf("texnet_test: %d checks, %d failed\n", g_n, g_fail);
    return g_fail != 0;
}
