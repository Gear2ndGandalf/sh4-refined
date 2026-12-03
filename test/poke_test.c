// v3.70 P1 PK370: the native test of the Texture Poke receiver's pure rules (src\poke_sim.h): request.ini's parse, the stale
// seq at start, the per-key file checks, the overlay cap, the per-frame budget, the busy rule, the status and ack text, the
// shape rule and the probe's choice. Build and run: test\build_poke_test.cmd.
#include <stdio.h>
#include <stdlib.h>
#include "../src/poke_sim.h"

static int g_fail, g_n;
#define CHECK(c)                                                         \
    do {                                                                 \
        ++g_n;                                                           \
        if (!(c)) ++g_fail, printf("FAIL line %d: %s\n", __LINE__, #c); \
    } while (0)

static TpkReq g_r;

static void Parse(const char *s) { TpkParseRequest(s, strlen(s), &g_r); }

static void TestParse(void)
{
    // the spec's example, with its inline comments
    Parse("[Request]\r\nseq=1732719012345      ; rising\r\naction=poke            ; poke | revert | revert_all\r\n"
          "keys=28ae5b01237f3457,e07cef893127f481\r\n[Files]\r\n"
          "28ae5b01237f3457=md5:0123456789ABCDEF0123456789abcdef,bytes:4096\r\n");
    CHECK(!g_r.invalid && g_r.hasSeq && g_r.seq == 1732719012345ull && g_r.action == TPK_ACT_POKE);
    CHECK(g_r.n == 2 && g_r.k[0].valid && g_r.k[0].key == 0x28ae5b01237f3457ull && g_r.k[1].key == 0xe07cef893127f481ull);
    CHECK(g_r.k[0].hasFile && g_r.k[0].bytes == 4096 && !strcmp(g_r.k[0].md5, "0123456789abcdef0123456789abcdef"));
    CHECK(!g_r.k[1].hasFile);  // no [Files] line -> refused:md5 at the check
    CHECK(g_r.k[0].result == TPK_R_QUEUED && g_r.k[1].result == TPK_R_QUEUED);
    // parts in another order, spaces, a BOM, LF only, upper-case key
    Parse("\xEF\xBB\xBF[request]\nSEQ = 5\nAction = Poke\nkeys = 28AE5B01237F3457 , 28ae5b01237f3457\n[files]\n"
          "28AE5B01237F3457 = bytes:10 , md5:ffffffffffffffffffffffffffffffff\n");
    CHECK(!g_r.invalid && g_r.seq == 5 && g_r.n == 1 && g_r.k[0].hasFile && g_r.k[0].bytes == 10);  // the duplicate once
    // invalid requests
    Parse("[Request]\naction=poke\nkeys=28ae5b01237f3457\n");
    CHECK(g_r.invalid && !g_r.hasSeq);
    Parse("[Request]\nseq=0\naction=poke\nkeys=28ae5b01237f3457\n");
    CHECK(g_r.invalid);  // seq 0 is not a seq
    Parse("[Request]\nseq=12x\naction=poke\nkeys=28ae5b01237f3457\n");
    CHECK(g_r.invalid);
    Parse("[Request]\nseq=99999999999999999999999\naction=poke\nkeys=28ae5b01237f3457\n");
    CHECK(g_r.invalid);  // overflow
    Parse("[Request]\nseq=7\naction=paint\nkeys=28ae5b01237f3457\n");
    CHECK(g_r.invalid && g_r.hasSeq && g_r.seq == 7 && g_r.action == TPK_ACT_NONE);
    Parse("[Request]\nseq=7\naction=poke\nkeys=\n");
    CHECK(g_r.invalid);  // no keys
    Parse("");
    CHECK(g_r.invalid);
    Parse("garbage\x01\x02 no sections = at all");
    CHECK(g_r.invalid);
    // keys in the wrong section do not count
    Parse("[Files]\nseq=7\naction=poke\nkeys=28ae5b01237f3457\n");
    CHECK(g_r.invalid);
    // a bad key is refused, the others go on
    Parse("[Request]\nseq=8\naction=revert\nkeys=xyz,28ae5b01237f345,28ae5b01237f3457\n");
    CHECK(!g_r.invalid && g_r.n == 3 && g_r.k[0].result == TPK_R_REF_KEY && !strcmp(g_r.k[0].text, "xyz") &&
          g_r.k[1].result == TPK_R_REF_KEY && g_r.k[2].result == TPK_R_QUEUED && g_r.action == TPK_ACT_REVERT);
    // revert_all: no keys needed, keys ignored
    Parse("[Request]\nseq=9\naction=revert_all\n");
    CHECK(!g_r.invalid && g_r.action == TPK_ACT_REVERT_ALL && g_r.n == 0);
    Parse("[Request]\nseq=9\naction=revert_all\nkeys=28ae5b01237f3457\n");
    CHECK(!g_r.invalid && g_r.n == 0);
    // a [Files] line with a bad md5 -> no file spec
    Parse("[Request]\nseq=10\naction=poke\nkeys=28ae5b01237f3457\n[Files]\n28ae5b01237f3457=md5:123,bytes:5\n");
    CHECK(!g_r.invalid && !g_r.k[0].hasFile);
    // too many keys: the request is refused
    {
        static char big[TPK_MAX_KEYS * 20 + 200];
        int i, o = sprintf_s(big, sizeof big, "[Request]\nseq=11\naction=revert\nkeys=");
        for (i = 0; i <= TPK_MAX_KEYS; ++i) o += sprintf_s(big + o, sizeof big - o, "%016x,", i + 1);
        Parse(big);
        CHECK(g_r.invalid);
        o = sprintf_s(big, sizeof big, "[Request]\nseq=11\naction=revert\nkeys=");
        for (i = 0; i < TPK_MAX_KEYS; ++i) o += sprintf_s(big + o, sizeof big - o, "%016x,", i + 1);
        Parse(big);
        CHECK(!g_r.invalid && g_r.n == TPK_MAX_KEYS);
    }
}

static void TestSeq(void)
{
    CHECK(!TpkSeqIsNew(100, 100));  // the request.ini found at start: handled, no ack
    CHECK(!TpkSeqIsNew(99, 100));
    CHECK(TpkSeqIsNew(101, 100));
    CHECK(TpkSeqIsNew(1, 0));  // nothing at start
}

// a 8x8 DXT1 DDS with 1 level (32 bytes of data)
static size_t MakeDds(unsigned char *b, unsigned w, unsigned h, unsigned fourcc, unsigned levels)
{
    unsigned l, x = w, y = h, at = 128;
    memset(b, 0, 128);
    memcpy(b, "DDS ", 4);
    b[4] = 124;
    *(unsigned *)(b + 8) = 0x1007 | (levels > 1 ? 0x20000 : 0);
    *(unsigned *)(b + 12) = h;
    *(unsigned *)(b + 16) = w;
    *(unsigned *)(b + 28) = levels;
    *(unsigned *)(b + 76) = 32;
    *(unsigned *)(b + 80) = 4;
    *(unsigned *)(b + 84) = fourcc;
    for (l = 0; l < levels; ++l) {
        unsigned sz = ((x + 3) / 4) * ((y + 3) / 4) * (fourcc == TP_FMT_DXT1 ? 8 : 16);
        memset(b + at, 0x55, sz);
        at += sz;
        x = x > 1 ? x / 2 : 1;
        y = y > 1 ? y / 2 : 1;
    }
    return at;
}

static void Md5Hex(const unsigned char *d, size_t n, char out[33])
{
    TpMd5 m;
    unsigned char r[16];
    int i;
    TpMd5Init(&m);
    TpMd5Add(&m, d, n);
    TpMd5End(&m, r);
    for (i = 0; i < 16; ++i) sprintf_s(out + 2 * i, 3, "%02x", r[i]);
}

static void TestCheck(void)
{
    static unsigned char b[4096];
    TpkKeyReq q;
    TpDds t;
    size_t n = MakeDds(b, 8, 8, TP_FMT_DXT1, 4);
    memset(&q, 0, sizeof q);
    q.valid = 1;
    q.hasFile = 1;
    q.bytes = n;
    Md5Hex(b, n, q.md5);
    CHECK(n == 128 + 32 + 8 + 8 + 8);
    CHECK(TpkCheckFile(&q, b, n, &t) == TPK_R_QUEUED && t.w == 8 && t.h == 8 && t.fmt == TP_FMT_DXT1 && t.levels == 4);
    CHECK(TpkCheckFile(&q, NULL, 0, &t) == TPK_R_REF_BYTES);  // missing file
    CHECK(TpkCheckFile(&q, b, n - 1, &t) == TPK_R_REF_BYTES);  // truncated vs [Files]
    q.md5[0] = q.md5[0] == '0' ? '1' : '0';
    CHECK(TpkCheckFile(&q, b, n, &t) == TPK_R_REF_MD5);
    q.hasFile = 0;
    CHECK(TpkCheckFile(&q, b, n, &t) == TPK_R_REF_MD5);
    // a bad header (md5 and size made to match the bad file)
    q.hasFile = 1;
    b[0] = 'X';
    Md5Hex(b, n, q.md5);
    CHECK(TpkCheckFile(&q, b, n, &t) == TPK_R_REF_DDS);
    // an unsupported FourCC -> format
    n = MakeDds(b, 8, 8, 0x31495441u /* ATI1 */, 1);
    q.bytes = n;
    Md5Hex(b, n, q.md5);
    CHECK(TpkCheckFile(&q, b, n, &t) == TPK_R_REF_FORMAT);
    // a truncated level 0 -> dds
    n = MakeDds(b, 64, 64, TP_FMT_DXT5, 1) - 100;
    q.bytes = n;
    Md5Hex(b, n, q.md5);
    CHECK(TpkCheckFile(&q, b, n, &t) == TPK_R_REF_DDS);
}

static TpkProj g_p;
static void TestCap(void)
{
    const unsigned __int64 MB = 1048576u;
    TpkProjClear(&g_p);
    CHECK(TpkProjPoke(&g_p, 1, 200 * MB, 256));
    CHECK(!TpkProjPoke(&g_p, 2, 100 * MB, 256));  // 300 > 256: refused:memory, nothing counted
    CHECK(g_p.total == 200 * MB && g_p.n == 1);
    CHECK(TpkProjPoke(&g_p, 1, 250 * MB, 256));  // a newer poke of the same key frees the old bytes
    CHECK(g_p.total == 250 * MB);
    CHECK(TpkProjPoke(&g_p, 2, 6 * MB, 256));  // exactly the cap
    CHECK(!TpkProjPoke(&g_p, 3, 1, 256));
    TpkProjRevert(&g_p, 1);  // a revert frees them
    CHECK(g_p.total == 6 * MB && g_p.n == 1 && g_p.key[0] == 2);
    TpkProjRevert(&g_p, 77);  // not there: nothing
    CHECK(g_p.total == 6 * MB);
    TpkProjClear(&g_p);  // revert_all
    CHECK(g_p.total == 0 && g_p.n == 0);
    CHECK(!TpkProjPoke(&g_p, 9, 257 * MB, 256));  // one file above the cap
    // v3.70 Codex PO370-001: the queued jobs' buffers are capped as well (a stalled frame end, new-seq pokes of one key)
    CHECK(TpkHeldFits(0, 256 * MB, 256));
    CHECK(TpkHeldFits(200 * MB, 56 * MB, 256));
    CHECK(!TpkHeldFits(200 * MB, 57 * MB, 256));  // the next queued 57 MB file is refused: nothing piles up
    CHECK(!TpkHeldFits(256 * MB, 1, 256));
    CHECK(TpkHeldFits(0, 0, 8));
    // v3.70 fix 2 (PO370-001): the reservation is made before the allocation and returned on every failure path
    {
        unsigned __int64 held = 0;
        CHECK(TpkHeldReserve(&held, 200 * MB, 256) && held == 200 * MB);
        CHECK(!TpkHeldReserve(&held, 57 * MB, 256) && held == 200 * MB);  // refused: nothing reserved, nothing to read
        CHECK(TpkHeldReserve(&held, 56 * MB, 256) && held == 256 * MB);
        TpkHeldRelease(&held, 56 * MB);  // a read / md5 / queue failure gives it back
        CHECK(held == 200 * MB && TpkHeldReserve(&held, 56 * MB, 256));
        TpkHeldRelease(&held, 999 * MB);
        CHECK(held == 0);
    }
    // v3.70 fix 2 (PO370-008): what a revert / revert_all may cancel
    CHECK(TpkCancelable(TPK_R_QUEUED, 1, 1, 0, 0));    // revert of the same key
    CHECK(!TpkCancelable(TPK_R_QUEUED, 1, 0, 0, 0));   // another key stays
    CHECK(TpkCancelable(TPK_R_QUEUED, 1, 0, 1, 0));    // revert_all: any key
    CHECK(!TpkCancelable(TPK_R_QUEUED, 1, 1, 1, 1));   // the key the game thread may be applying
    CHECK(!TpkCancelable(TPK_R_APPLIED, 0, 1, 1, 0));  // already applied / refused / cancelled: nothing to cancel
    CHECK(!TpkCancelable(TPK_R_REF_MD5, 0, 1, 1, 0));
    CHECK(!TpkCancelable(TPK_R_QUEUED, 0, 1, 1, 0));   // no buffer (a revert key): not a poke
    // v3.70 Codex PO370-002: more than 32 live instances: 33 live, 32 copied is pending:size, never applied
    CHECK(TpkKeyResult(33, 32) == TPK_R_PEND_SIZE && TpkKeyResult(40, 40) == TPK_R_APPLIED);
    CHECK(TpkMaxMBClamp(0) == 256 && TpkMaxMBClamp(-5) == 256 && TpkMaxMBClamp(3) == 8 && TpkMaxMBClamp(5000) == 1024 &&
          TpkMaxMBClamp(512) == 512);
}

static void TestBudget(void)
{
    const unsigned __int64 MB = 1048576u;
    CHECK(TpkBudgetAllow(0, 0, 256 * MB, 0));  // the first key always (a 256 MB key gets its frame)
    CHECK(TpkBudgetAllow(1, 10 * MB, 22 * MB, 100));  // 32 MB exactly
    CHECK(!TpkBudgetAllow(1, 10 * MB, 23 * MB, 100));
    CHECK(!TpkBudgetAllow(3, 1 * MB, 1 * MB, 1500));  // the time is up
    CHECK(TpkBudgetAllow(3, 1 * MB, 1 * MB, 1499));
}

static void TestBusy(void)
{
    CHECK(!TpkBusyDue(1000, 2999, 0, 0));
    CHECK(TpkBusyDue(1000, 3000, 0, 0));
    CHECK(!TpkBusyDue(1000, 9000, 1, 0));  // done: the final ack instead
    CHECK(!TpkBusyDue(1000, 9000, 0, 1));  // once
    CHECK(TpkBusyDue(0xFFFFFF00u, 2000, 0, 0));  // the tick count wrapped
}

static void TestStatus(void)
{
    int a[3];
    a[0] = TPK_R_APPLIED, a[1] = TPK_R_APPLIED;
    CHECK(TpkStatus(TPK_ACT_POKE, 0, a, 2) == TPK_ST_APPLIED);
    a[1] = TPK_R_PEND_SIZE;
    CHECK(TpkStatus(TPK_ACT_POKE, 0, a, 2) == TPK_ST_PENDING);
    a[0] = TPK_R_REF_EXCLUDE, a[1] = TPK_R_APPLIED;  // per key, not atomic
    CHECK(TpkStatus(TPK_ACT_POKE, 0, a, 2) == TPK_ST_APPLIED);
    a[1] = TPK_R_REF_MD5;
    CHECK(TpkStatus(TPK_ACT_POKE, 0, a, 2) == TPK_ST_REFUSED);  // no key accepted
    CHECK(TpkStatus(TPK_ACT_REVERT, 0, a, 0) == TPK_ST_REFUSED);
    CHECK(TpkStatus(TPK_ACT_REVERT_ALL, 0, a, 0) == TPK_ST_APPLIED);  // a no-op revert_all
    a[0] = TPK_R_PEND_SIZE;
    CHECK(TpkStatus(TPK_ACT_REVERT_ALL, 0, a, 1) == TPK_ST_PENDING);
    CHECK(TpkStatus(TPK_ACT_POKE, 1, a, 1) == TPK_ST_REFUSED);  // invalid
    a[0] = TPK_R_PEND_NOTLOADED;
    CHECK(TpkStatus(TPK_ACT_POKE, 0, a, 1) == TPK_ST_PENDING);
}

static void TestAck(void)
{
    static char out[8192];
    TpKey k[3] = { 0x28ae5b01237f3457ull, 0xe07cef893127f481ull, 0 };
    int v[3] = { 1, 1, 0 };
    char txt[3][24] = { "", "", "xyz" };
    int r[3] = { TPK_R_QUEUED, TPK_R_REF_EXCLUDE, TPK_R_REF_KEY };
    int n = TpkAckFormat(out, sizeof out, 1732719012345ull, 1, TPK_ACT_POKE, 0, 4242, k, v, (const char(*)[24])txt, r, 3, 1);
    CHECK(n > 0 && !strcmp(out, "[Ack]\r\nseq=1732719012345\r\nstatus=pending\r\npid=4242\r\n[Keys]\r\n"
                                "28ae5b01237f3457=pending:busy\r\ne07cef893127f481=refused:exclude\r\nxyz=refused:key\r\n"));
    r[0] = TPK_R_APPLIED;  // the second ack, same seq
    n = TpkAckFormat(out, sizeof out, 1732719012345ull, 1, TPK_ACT_POKE, 0, 4242, k, v, (const char(*)[24])txt, r, 3, 0);
    CHECK(n > 0 && strstr(out, "status=applied\r\n") && strstr(out, "28ae5b01237f3457=applied\r\n"));
    n = TpkAckFormat(out, sizeof out, 0, 0, TPK_ACT_NONE, 1, 1, k, v, NULL, r, 0, 0);
    CHECK(n > 0 && !strcmp(out, "[Ack]\r\nseq=\r\nstatus=refused\r\npid=1\r\n[Keys]\r\n"));
    n = TpkAckFormat(out, sizeof out, 9, 1, TPK_ACT_REVERT_ALL, 0, 1, k, v, NULL, r, 0, 0);
    CHECK(n > 0 && strstr(out, "status=applied"));
    CHECK(TpkAckFormat(out, 40, 9, 1, TPK_ACT_POKE, 0, 1, k, v, NULL, r, 2, 0) == 0);  // no room: 0, never a cut ack
    CHECK(!strcmp(TpkResultText(TPK_R_PEND_NOTLOADED), "pending:notloaded") && !strcmp(TpkResultText(TPK_R_REF_MEMORY), "refused:memory") &&
          !strcmp(TpkResultText(TPK_R_PEND_SIZE), "pending:size"));
}

static void TestShape(void)
{
    TpDds t;
    memset(&t, 0, sizeof t);
    t.w = 256, t.h = 128, t.fmt = TP_FMT_DXT5, t.levels = 9;
    CHECK(TpkSameShape(256, 128, TP_FMT_DXT5, 9, &t));
    CHECK(TpkSameShape(256, 128, TP_FMT_DXT5, 1, &t));  // more levels in the poke: the live ones copied
    CHECK(!TpkSameShape(256, 128, TP_FMT_DXT5, 10, &t));  // fewer: size
    CHECK(!TpkSameShape(512, 128, TP_FMT_DXT5, 9, &t));
    CHECK(!TpkSameShape(256, 128, TP_FMT_DXT1, 9, &t));
    CHECK(TpkKeyResult(0, 0) == TPK_R_PEND_NOTLOADED);
    CHECK(TpkKeyResult(2, 2) == TPK_R_APPLIED);
    CHECK(TpkKeyResult(2, 1) == TPK_R_PEND_SIZE);
}

static void TestProbe(void)
{
    const unsigned __int64 big = TpkProbeScore(0, TP_FMT_DXT1, 1024, 1024, 11, 0, 5),
                           drawnSmall = TpkProbeScore(0, TP_FMT_DXT1, 64, 64, 1, 1, 1),
                           newer = TpkProbeScore(0, TP_FMT_DXT5, 1024, 1024, 1, 0, 6);
    CHECK(TpkProbeScore(1, TP_FMT_DXT1, 1024, 1024, 1, 1, 1) == 0);  // excluded: never
    CHECK(TpkProbeScore(0, 50 /* D3DFMT_P8 */, 256, 256, 1, 1, 1) == 0);
    CHECK(TpkProbeScore(0, TP_FMT_DXT1, 6, 8, 1, 1, 1) == 0);  // not whole blocks
    CHECK(TpkProbeScore(0, TP_FMT_A8R8G8B8, 6, 8, 1, 1, 1) != 0);
    CHECK(TpkProbeScore(0, TP_FMT_DXT1, 8192, 8, 1, 1, 1) == 0);
    CHECK(drawnSmall > big);  // drawn in the last second first
    CHECK(newer > big);  // same area: the newer
    CHECK(TpkProbeScore(0, TP_FMT_DXT1, 2048, 1024, 1, 0, 1) < newer);  // v3.70.1: undrawn: the smaller first
    {   // v3.70.1 P4: the pick order (a drawn 256 .. 1024 texture, else the smallest drawn, else the smallest of the rest)
        const unsigned __int64 d512 = TpkProbeScore(0, TP_FMT_DXT1, 512, 512, 10, 1, 1), d1024 = TpkProbeScore(0, TP_FMT_DXT1, 1024, 512, 1, 1, 2),
                               d256 = TpkProbeScore(0, TP_FMT_DXT5, 256, 256, 9, 1, 9), d4096 = TpkProbeScore(0, TP_FMT_DXT3, 4096, 4096, 13, 1, 9),
                               d64 = TpkProbeScore(0, TP_FMT_DXT1, 64, 64, 1, 1, 1), d2048 = TpkProbeScore(0, TP_FMT_DXT1, 2048, 2048, 1, 1, 1),
                               u4096 = TpkProbeScore(0, TP_FMT_DXT3, 4096, 4096, 13, 0, 9), u128 = TpkProbeScore(0, TP_FMT_DXT1, 128, 128, 1, 0, 1),
                               u512 = TpkProbeScore(0, TP_FMT_DXT1, 512, 512, 1, 0, 1);
        CHECK(d1024 > d512 && d512 > d256);  // in the band: the larger first
        CHECK(TpkProbeScore(0, TP_FMT_DXT1, 512, 512, 1, 1, 7) > d512);  // same size: the newer
        CHECK(d256 > d64 && d256 > d2048 && d256 > d4096);  // a band texture beats a tiny or a big drawn one
        CHECK(d64 > d2048 && d2048 > d4096);  // outside the band: the smallest drawn first
        CHECK(d4096 > u512 && d4096 > u128 && d64 > u128);  // any drawn beats any undrawn
        CHECK(u128 > u512 && u512 > u4096);  // undrawn: the smallest first; 4096 x 4096 last
        CHECK(u4096 != 0 && TpkProbeScore(0, TP_FMT_DXT1, 8192, 8, 1, 1, 1) == 0);  // still eligible, only last
    }
}

// poke_test.exe <dir>: the files Test Live Preview.ps1 -SelfTest -FixtureDir <dir> wrote (its own DDS writer and request.ini)
// read by the receiver's parser and checks: every format accepted, the size, levels and format the probe named.
static unsigned char *ReadAll(const char *path, size_t *n)
{
    FILE *f = NULL;
    unsigned char *b;
    long sz;
    if (fopen_s(&f, path, "rb") || !f) return NULL;
    fseek(f, 0, SEEK_END);
    sz = ftell(f);
    fseek(f, 0, SEEK_SET);
    b = (unsigned char *)malloc(sz > 0 ? sz : 1);
    *n = b ? fread(b, 1, sz, f) : 0;
    fclose(f);
    return b;
}
static void TestFixtures(const char *dir)
{
    static const char *const fmts[5] = { "DXT1", "DXT3", "DXT5", "A8R8G8B8", "X8R8G8B8" };
    int i;
    for (i = 0; i < 5; ++i) {
        char p[512];
        size_t rn = 0, dn = 0, en = 0;
        unsigned char *req, *dds, *ex;
        unsigned w = 0, h = 0, lv = 0;
        TpDds t;
        sprintf_s(p, sizeof p, "%s\\%s\\request.ini", dir, fmts[i]);
        req = ReadAll(p, &rn);
        sprintf_s(p, sizeof p, "%s\\%s\\28ae5b01237f3457.dds", dir, fmts[i]);
        dds = ReadAll(p, &dn);
        sprintf_s(p, sizeof p, "%s\\%s\\expect.txt", dir, fmts[i]);
        ex = ReadAll(p, &en);
        CHECK(req && dds && ex);
        if (!req || !dds || !ex) continue;
        ex = (unsigned char *)realloc(ex, en + 1);
        ex[en] = 0;
        sscanf_s((const char *)ex, "%u %u %u", &w, &h, &lv);
        TpkParseRequest((const char *)req, rn, &g_r);
        CHECK(!g_r.invalid && g_r.action == TPK_ACT_POKE && g_r.n == 1 && g_r.k[0].hasFile);
        CHECK(TpkCheckFile(&g_r.k[0], dds, dn, &t) == TPK_R_QUEUED);
        CHECK(t.w == w && t.h == h && t.levels == lv && !strcmp(TpFmtName(t.fmt), fmts[i]));
        printf("fixture %s: %ux%u %s %u level(s), %u bytes: %s\n", fmts[i], t.w, t.h, TpFmtName(t.fmt), t.levels, (unsigned)dn,
               t.w == w && t.h == h && t.levels == lv ? "accepted" : "WRONG");
        free(req), free(dds), free(ex);
    }
}

int main(int argc, char **argv)
{
    if (argc > 1) {
        TestFixtures(argv[1]);
        printf("poke_test fixtures: %d check(s), %d failed\n", g_n, g_fail);
        return g_fail ? 1 : 0;
    }
    {
    TestParse();
    TestSeq();
    TestCheck();
    TestCap();
    TestBudget();
    TestBusy();
    TestStatus();
    TestAck();
    TestShape();
    TestProbe();
    printf("poke_test: %d check(s), %d failed\n", g_n, g_fail);
    return g_fail ? 1 : 0;
    }
}
