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

// ---------------------------------------------------------------- v3.71.0 P2 PS371: the per-frame split (poke_sim.h section 11)
static TpDds SplitDds(unsigned w, unsigned h, unsigned fmt, unsigned levels)
{
    TpDds t;
    unsigned l, off = 128;
    memset(&t, 0, sizeof t);
    t.w = w, t.h = h, t.fmt = fmt, t.levels = levels;
    t.block = fmt == TP_FMT_DXT1 ? 8 : (fmt == TP_FMT_DXT3 || fmt == TP_FMT_DXT5) ? 16 : 0;
    for (l = 0; l < levels; ++l) {
        t.rowBytes[l] = t.block ? ((w + 3) / 4) * t.block : w * 4;
        t.rows[l] = t.block ? (h + 3) / 4 : h;
        t.size[l] = t.rowBytes[l] * t.rows[l];
        t.off[l] = off;
        off += t.size[l];
        w = w > 1 ? w / 2 : 1;
        h = h > 1 ? h / 2 : 1;
    }
    return t;
}
static unsigned DdsBytes(const TpDds *t)
{
    unsigned l, b = 0;
    for (l = 0; l < t->levels; ++l) b += t->size[l];
    return b;
}

static void TestBands(void)
{
    const TpDds t = SplitDds(4096, 4096, TP_FMT_DXT3, 13);
    const unsigned bandMaxes[4] = { TPK_BAND_FIRST, TPK_BAND_MIN, TPK_BAND_MAX, 0xFFFFFFFFu };
    int m;
    CHECK(DdsBytes(&t) > 22000000u && DdsBytes(&t) < 23000000u);  // the 22 MB probe of TS Session 9's first live run
    for (m = 0; m < 4; ++m) {
        TpkCursor c;
        TpkBand b;
        int lastLevel = 99, order = 1, cover = 1, sizeOk = 1, n = 0;
        unsigned total = 0, rowNext = 0;
        TpkBandStart(&c, t.levels);
        while (TpkBandNext(&t, bandMaxes[m], &c, &b)) {
            ++n;
            if (b.level != lastLevel) {  // a new level: the previous one complete, this one smaller-numbered (bigger) than it
                if (lastLevel != 99 && (b.level != lastLevel - 1 || rowNext != t.rows[lastLevel])) order = 0;
                lastLevel = b.level, rowNext = 0;
            }
            if (b.row != rowNext) cover = 0;  // contiguous, no row twice, none skipped
            rowNext += b.rows;
            if (b.bytes != b.rows * t.rowBytes[b.level] || (b.rows > 1 && b.bytes > bandMaxes[m])) sizeOk = 0;
            if (b.whole != (b.row == 0 && b.rows == t.rows[b.level])) sizeOk = 0;
            total += b.bytes;
        }
        CHECK(order && cover && sizeOk);
        CHECK(lastLevel == 0 && rowNext == t.rows[0]);  // level 0 last, complete
        CHECK(total == DdsBytes(&t));
        CHECK(c.level == -1 && !TpkBandNext(&t, bandMaxes[m], &c, &b));
        if (m == 3) CHECK(n == 13);  // whole levels: one step a level
        if (m == 2) CHECK(n == 32 + 8 + 2 + 1 + 9);  // level 0: 16 MB / 512 KB = 32, level 1: 8, level 2: 2, level 3: 1, the 9 small ones
    }
    {  // the rectangle of a band: block rows x 4, clamped to a level's height
        TpkBand b;
        unsigned w, y0, y1;
        const TpDds a = SplitDds(256, 6, TP_FMT_A8R8G8B8, 1), d = SplitDds(64, 10, TP_FMT_DXT1, 1);
        b.level = 0, b.row = 2, b.rows = 3, b.bytes = 0, b.whole = 0;
        TpkBandRect(&a, &b, &w, &y0, &y1);
        CHECK(w == 256 && y0 == 2 && y1 == 5);
        b.row = 2, b.rows = 1;  // DXT1 64 x 10: 3 block rows, the last one 2 px high
        TpkBandRect(&d, &b, &w, &y0, &y1);
        CHECK(w == 64 && y0 == 8 && y1 == 10);
    }
    // band sizes from the rate; whole levels after TPK_SLOW_STEPS over-cap steps
    CHECK(TpkBandBytes(0, 0) == TPK_BAND_FIRST);
    CHECK(TpkBandBytes(10, 0) == TPK_BAND_MIN && TpkBandBytes(100000, 0) == TPK_BAND_MAX && TpkBandBytes(1000, 1) == 400000u);
    CHECK(TpkBandBytes(1000, TPK_SLOW_STEPS) == 0xFFFFFFFFu);
    CHECK(TpkRateUpdate(0, 400000, 400) == 1000 && TpkRateUpdate(1000, 100000, 1000) == 100);  // slower: at once
    CHECK(TpkRateUpdate(1000, 200000, 100) == 1250);  // faster: a quarter at a time
    CHECK(TpkRateUpdate(777, 100, 1) == 777);  // too small to say
    CHECK(TpkStepAllow(0, 99999, 99999));  // the first step of a frame always
    CHECK(TpkStepAllow(1, 900, 400) && !TpkStepAllow(1, 901, 400) && TpkStepAllow(3, 1500, 0) && !TpkStepAllow(3, 1501, 0));
    {
        int r = 0;
        CHECK(TpkResetRule(5, 5, &r) == 0 && r == 0);
        CHECK(TpkResetRule(5, 6, &r) == 1 && TpkResetRule(5, 7, &r) == 1 && TpkResetRule(5, 8, &r) == 1 && r == 3);
        CHECK(TpkResetRule(5, 9, &r) == 2);
    }
}

// The model of poke.inc's frame end (TpkFrameEnd + TpkFlStep): the same rules in the same order, over a simulated machine whose
// step costs `fix` us + bytes / `rate` bytes a us, times a jitter of up to +jit percent. A queue of jobs, each with keys; one key in
// flight; a DEFAULT key holds a staging copy against the cap while its bands run; resets at given frames.
typedef struct { int job, act, id; TpDds t; int def, res, frames, restarts; } SimKey;  // act 1 poke, 2 revert
typedef struct { int key, level; unsigned row; int frame; } SimOp;
static SimOp g_ops[20000];
static int g_opN;
static unsigned g_worstFrame, g_simHeld, g_simHeldHigh, g_simCap, g_jobDoneFrame[8];
static unsigned SimCost(unsigned bytes, unsigned fix, unsigned rate, unsigned jit, unsigned *seed)
{
    *seed = *seed * 1103515245u + 12345u;
    return (unsigned)((fix + bytes / rate) * (100u + (*seed >> 16) % (jit + 1)) / 100u);
}
// returns the frames run; resetAt[] = frames before whose frame end a device reset happens (0-terminated)
static int SimRun(SimKey *keys, int nKeys, unsigned fix, unsigned rate, unsigned jit, const int *resetAt, unsigned slowFixed)
{
    unsigned rateM[2] = { 0, 0 }, seed = 7, resets = 0;
    int ki = 0, frame = 0, on = 0, started = 0, slow = 0, inst = 0, restarts = 0, lastFrame = -1, ri = 0, j;
    unsigned resetsAt = 0, stg = 0;
    TpkCursor cur;
    g_opN = 0, g_worstFrame = 0, g_simHeld = 0, g_simHeldHigh = 0;
    for (j = 0; j < 8; ++j) g_jobDoneFrame[j] = 0;
    while (ki < nKeys && frame < 100000) {
        unsigned us = 0;
        int steps = 0;
        ++frame;
        if (resetAt && resetAt[ri] && resetAt[ri] == frame) ++resets, ++ri;
        for (;;) {
            SimKey *k;
            unsigned pred, cost, bytes = 0;
            TpkBand b;
            if (ki >= nKeys) break;
            k = &keys[ki];
            if (!on) on = 1, started = 0, slow = 0, inst = 0, restarts = 0;
            // TpkFlPredict
            if (started && inst == 1) {
                TpkCursor c = cur;
                pred = TpkBandNext(&k->t, TpkBandBytes(rateM[k->def], slow), &c, &b) ? TpkStepUs(rateM[k->def], b.bytes) : TPK_STEP_US0;
            } else if (started && inst == 0)
                pred = TpkStepUs(rateM[1], 65536);
            else
                pred = TPK_STEP_US0;
            if (!TpkStepAllow(steps, us, pred)) break;
            // TpkFlStep
            if (!started) {
                started = 1, resetsAt = resets, cost = 5;
            } else {
                const int rr = TpkResetRule(resetsAt, resets, &restarts);
                if (rr == 1) {
                    resetsAt = resets, inst = 0, k->restarts = restarts;
                    if (stg) g_simHeld -= stg, stg = 0;
                    cost = 5;
                } else if (rr == 2) {
                    if (stg) g_simHeld -= stg, stg = 0;
                    k->res = TPK_R_PEND_SIZE, cost = 1;
                    goto complete;
                } else if (inst == 0) {  // the instance's turn
                    cost = 20;
                    if (k->def) {
                        unsigned __int64 h = g_simHeld;
                        stg = DdsBytes(&k->t);
                        if (!TpkHeldReserve(&h, stg, g_simCap / 1048576u)) {
                            stg = 0, k->res = TPK_R_PEND_SIZE, inst = 2;  // no room: not copied
                            goto stepped;
                        }
                        g_simHeld = (unsigned)h;
                        if (g_simHeld > g_simHeldHigh) g_simHeldHigh = g_simHeld;
                    }
                    TpkBandStart(&cur, k->t.levels), inst = 1;
                } else if (inst == 1) {
                    if (!TpkBandNext(&k->t, TpkBandBytes(rateM[k->def], slow), &cur, &b)) {
                        if (stg) g_simHeld -= stg, stg = 0;
                        k->res = TPK_R_APPLIED, inst = 2, cost = 1;
                    } else {
                        bytes = b.bytes;
                        cost = slowFixed ? slowFixed : SimCost(b.bytes, fix, rate, jit, &seed);
                        if (g_opN < 20000) g_ops[g_opN].key = k->id, g_ops[g_opN].level = b.level, g_ops[g_opN].row = b.row, g_ops[g_opN++].frame = frame;
                    }
                } else {
                complete:
                    cost = cost ? cost : 1;
                    on = 0;
                    if (lastFrame != frame) ++k->frames;
                    if (ki + 1 >= nKeys || keys[ki + 1].job != k->job) g_jobDoneFrame[k->job] = (unsigned)frame;  // the job's ack
                    ++ki, lastFrame = -1;
                    us += cost, ++steps;
                    continue;
                }
            }
        stepped:
            us += cost, ++steps;
            if (lastFrame != frame) ++k->frames, lastFrame = frame;
            if (bytes) {
                rateM[k->def] = TpkRateUpdate(rateM[k->def], bytes, cost);
                if (cost > TPK_FRAME_US) ++slow;
            }
        }
        if (us > g_worstFrame) g_worstFrame = us;
    }
    return frame;
}

static void TestSplitModel(void)
{
    const TpDds big = SplitDds(4096, 4096, TP_FMT_DXT3, 13), small = SplitDds(512, 512, TP_FMT_DXT1, 10);
    const unsigned rates[5] = { 60, 200, 1000, 1800, 5000 };  // bytes / us: 60 MB/s .. 5 GB/s (v3.70's 12.82 ms for 22 MB = 1800)
    int r, d;
    g_simCap = 256u * 1048576u;
    for (d = 0; d < 2; ++d)
        for (r = 0; r < 5; ++r) {
            SimKey k[1];
            int frames;
            memset(k, 0, sizeof k);
            k[0].t = big, k[0].def = d, k[0].act = 1, k[0].id = 1;
            frames = SimRun(k, 1, 30, rates[r], 30, NULL, 0);
            CHECK(g_worstFrame <= TPK_FRAME_US);  // the cap is real in the model: no frame above 1.5 ms (with +30 % jitter)
            CHECK(k[0].res == TPK_R_APPLIED && k[0].frames > 1);  // the 22 MB key is split
            CHECK(g_opN > 13 && g_ops[g_opN - 1].level == 0 && g_ops[0].level == 12);  // smallest mip first, level 0 last
            if (r == 3) printf("split model (%s, 1.8 GB/s): 22 MB DXT3 in %d frame(s), %d band(s), worst frame %u us\n",
                               d ? "DEFAULT" : "MANAGED", k[0].frames, g_opN, g_worstFrame);
            (void)frames;
        }
    {  // a backend whose every lock costs 2 ms whatever its size: whole levels after two, so the key ends in about 15 frames
        SimKey k[1];
        memset(k, 0, sizeof k);
        k[0].t = big, k[0].id = 1;
        SimRun(k, 1, 30, 1800, 0, NULL, 2000);
        CHECK(k[0].res == TPK_R_APPLIED && k[0].frames <= 13 + TPK_SLOW_STEPS + 2);
    }
    {  // the queue: job 0 = poke A (22 MB) + poke B (small); job 1 = revert A; job 2 = poke C. One key in flight, request order.
        SimKey k[4];
        int i, lastA = -1, firstB = 99999, lastB = -1, firstRevA = 99999, firstC = 99999, inter = 0, cur = 0, seenEnd[8] = { 0 };
        memset(k, 0, sizeof k);
        k[0].job = 0, k[0].id = 1, k[0].act = 1, k[0].t = big, k[0].def = 1;
        k[1].job = 0, k[1].id = 2, k[1].act = 1, k[1].t = small;
        k[2].job = 1, k[2].id = 3, k[2].act = 2, k[2].t = big, k[2].def = 1;  // the revert of A (copies the source back)
        k[3].job = 2, k[3].id = 4, k[3].act = 1, k[3].t = small;
        SimRun(k, 4, 30, 1800, 30, NULL, 0);
        CHECK(g_worstFrame <= TPK_FRAME_US);
        for (i = 0; i < g_opN; ++i) {
            const int id = g_ops[i].key;
            if (id != cur) {  // a key's ops never interleave with another's: one key in flight
                if (seenEnd[id]) inter = 1;
                seenEnd[cur] = 1, cur = id;
            }
            if (id == 1) lastA = i;
            if (id == 2) firstB = i < firstB ? i : firstB, lastB = i;
            if (id == 3 && i < firstRevA) firstRevA = i;
            if (id == 4 && i < firstC) firstC = i;
        }
        CHECK(!inter);
        CHECK(lastA < firstB && lastB < firstRevA && firstRevA < firstC);  // request order; the revert waits behind its poke
        CHECK(g_ops[firstRevA].frame >= g_ops[lastA].frame);
        CHECK(g_jobDoneFrame[0] >= (unsigned)g_ops[lastB].frame);  // job 0's ack: after its last band (B's, after all of A's)
        CHECK(g_jobDoneFrame[1] >= (unsigned)g_ops[firstC - 1].frame);  // job 1's (the revert): after its last band
        CHECK(g_jobDoneFrame[0] <= g_jobDoneFrame[1] && g_jobDoneFrame[1] <= g_jobDoneFrame[2]);
        CHECK(k[0].res == TPK_R_APPLIED && k[1].res == TPK_R_APPLIED && k[2].res == TPK_R_APPLIED && k[3].res == TPK_R_APPLIED);
        CHECK(g_simHeld == 0 && g_simHeldHigh == DdsBytes(&big));  // the staging copy counted while it lived, given back after
    }
    {  // a device reset mid-split: the key starts again from its first band (the smallest mip), at most TPK_RESTART_MAX times
        SimKey k[1];
        const int at1[2] = { 4, 0 }, at4[5] = { 3, 5, 7, 9, 0 };
        int i, again = 0;
        memset(k, 0, sizeof k);
        k[0].t = big, k[0].def = 1, k[0].id = 1;
        SimRun(k, 1, 30, 1800, 30, at1, 0);
        for (i = 1; i < g_opN; ++i)
            if (g_ops[i].frame >= 4 && g_ops[i - 1].frame < 4) again = g_ops[i].level == 12 && g_ops[i].row == 0;
        CHECK(again && k[0].restarts == 1 && k[0].res == TPK_R_APPLIED && g_simHeld == 0);
        CHECK(g_ops[g_opN - 1].level == 0 && g_worstFrame <= TPK_FRAME_US);
        memset(k, 0, sizeof k);
        k[0].t = big, k[0].def = 1, k[0].id = 1;
        SimRun(k, 1, 30, 1800, 30, at4, 0);
        CHECK(k[0].res == TPK_R_PEND_SIZE && g_simHeld == 0);  // the 4th reset: given up, the staging released
    }
    {  // the staging copy counts against PokeMaxMB: 16 MB cannot hold a 22 MB staging copy (not copied, pending:size); 32 MB can
        SimKey k[1];
        memset(k, 0, sizeof k);
        k[0].t = big, k[0].def = 1, k[0].id = 1;
        g_simCap = 16u * 1048576u;
        SimRun(k, 1, 30, 1800, 30, NULL, 0);
        CHECK(k[0].res == TPK_R_PEND_SIZE && g_opN == 0 && g_simHeldHigh == 0);
        memset(k, 0, sizeof k);
        k[0].t = big, k[0].def = 1, k[0].id = 1;
        g_simCap = 32u * 1048576u;
        SimRun(k, 1, 30, 1800, 30, NULL, 0);
        CHECK(k[0].res == TPK_R_APPLIED && g_simHeldHigh <= g_simCap);
        g_simCap = 256u * 1048576u;
    }
}

// v3.74.0 RM374 (poke_sim.h rule 12): the remake set, and a model of the receiver around it: a key table of live textures
// (key, creation number, size), a poke that copies in place only at the live size, a room load that makes the room's own
// textures again (through the "create hook": from the overlay) but keeps the shared ones, then the sweep.
typedef struct { TpKey key; unsigned madeSeq, size; int shared, live; } RmTex;
static RmTex g_rmT[1024];
static int g_rmN;
static unsigned g_rmSeq;
static TpkRemake g_rm;
static struct { TpKey key; unsigned size; } g_rmOv[16];
static int g_rmOvN;
static unsigned RmStock(TpKey k) { (void)k; return 512; }
static unsigned RmLayerSize(TpKey k)  // what the create hook makes now: the overlay's size, else stock
{
    int i;
    for (i = 0; i < g_rmOvN; ++i)
        if (g_rmOv[i].key == k) return g_rmOv[i].size;
    return RmStock(k);
}
static void RmMake(TpKey k, int shared)
{
    RmTex *t = &g_rmT[g_rmN++];
    t->key = k, t->shared = shared, t->live = 1, t->madeSeq = ++g_rmSeq, t->size = RmLayerSize(k);
}
static int RmPoke(TpKey k, unsigned size)  // the result of the key's copy
{
    int i, live = 0, copied = 0, res;
    for (i = 0; i < g_rmOvN && g_rmOv[i].key != k; ++i) {}
    if (i == g_rmOvN) ++g_rmOvN;
    g_rmOv[i].key = k, g_rmOv[i].size = size;
    for (i = 0; i < g_rmN; ++i)
        if (g_rmT[i].live && g_rmT[i].key == k) ++live, copied += g_rmT[i].size == size;
    res = TpkKeyResult(live, copied);
    TpkRemakeNote(&g_rm, k, res, g_rmSeq);
    return res;
}
static int RmRevert(TpKey k)
{
    int i, live = 0, copied = 0, res;
    for (i = 0; i < g_rmOvN && g_rmOv[i].key != k; ++i) {}
    if (i < g_rmOvN) g_rmOv[i] = g_rmOv[--g_rmOvN];
    for (i = 0; i < g_rmN; ++i)
        if (g_rmT[i].live && g_rmT[i].key == k) ++live, copied += g_rmT[i].size == RmStock(k);
    res = !live ? TPK_R_APPLIED : copied == live ? TPK_R_APPLIED : TPK_R_PEND_SIZE;
    TpkRemakeNote(&g_rm, k, res, g_rmSeq);
    return res;
}
// A room load: the room's own textures are released and made again; the shared ones stay. remake = the v3.74.0 sweep runs.
// Returns the textures the sweep released (each is made again at its next draw: modelled at once).
static int RmRoomLoad(int remake)
{
    int i, n = g_rmN, released = 0;
    for (i = 0; i < n; ++i)
        if (g_rmT[i].live && !g_rmT[i].shared) {
            g_rmT[i].live = 0;
            RmMake(g_rmT[i].key, 0);
        }
    if (!remake) return 0;
    while (g_rm.n) {
        const TpKey k = g_rm.key[0];
        const unsigned seq = g_rm.seq[0];
        n = g_rmN;
        for (i = 0; i < n; ++i)
            if (g_rmT[i].live && g_rmT[i].key == k && TpkRemakeDue(seq, g_rmT[i].madeSeq)) {
                g_rmT[i].live = 0, ++released;
                RmMake(k, g_rmT[i].shared);
            }
        TpkRemakeDrop(&g_rm, 0);
    }
    return released;
}
static int RmShown(unsigned size)  // every live texture has this size
{
    int i;
    for (i = 0; i < g_rmN; ++i)
        if (g_rmT[i].live && g_rmT[i].size != size) return 0;
    return 1;
}
static void RmReset(void)
{
    memset(g_rmT, 0, sizeof g_rmT), memset(&g_rm, 0, sizeof g_rm), memset(g_rmOv, 0, sizeof g_rmOv);
    g_rmN = g_rmOvN = 0, g_rmSeq = 0;
}
static void TestRemake(void)
{
    static TpkRemake s;
    int i, pass;
    // the set
    memset(&s, 0, sizeof s);
    CHECK(TpkRemakeAt(&s, 5) < 0);
    CHECK(TpkRemakeNote(&s, 5, TPK_R_PEND_SIZE, 10) == 1 && s.n == 1 && s.seq[0] == 10);
    CHECK(TpkRemakeNote(&s, 5, TPK_R_PEND_SIZE, 14) == 1 && s.n == 1 && s.seq[0] == 14);  // a later poke: the newer number
    CHECK(TpkRemakeNote(&s, 5, TPK_R_REF_MD5, 20) == 1 && s.n == 1 && s.seq[0] == 14);    // a refusal changes nothing
    CHECK(TpkRemakeNote(&s, 6, TPK_R_REF_DDS, 20) == 0 && s.n == 1);
    CHECK(TpkRemakeNote(&s, 6, TPK_R_PEND_SIZE, 21) == 1 && s.n == 2);
    CHECK(TpkRemakeNote(&s, 5, TPK_R_APPLIED, 22) == 0 && s.n == 1 && s.key[0] == 6 && s.seq[0] == 21);  // applied: no entry
    CHECK(TpkRemakeNote(&s, 6, TPK_R_PEND_NOTLOADED, 23) == 0 && s.n == 0);                              // not loaded: no entry
    CHECK(TpkRemakeNote(&s, 7, TPK_R_APPLIED, 23) == 0 && s.n == 0);
    TpkRemakeDrop(&s, 0), TpkRemakeDrop(&s, -1);
    CHECK(s.n == 0);
    CHECK(TpkRemakeDue(10, 10) && TpkRemakeDue(10, 3) && !TpkRemakeDue(10, 11));
    for (i = 0; i < TPK_REMAKE_MAX; ++i) CHECK(TpkRemakeNote(&s, 1000 + i, TPK_R_PEND_SIZE, 1) == 1);
    CHECK(TpkRemakeNote(&s, 5, TPK_R_PEND_SIZE, 1) == -1 && s.n == TPK_REMAKE_MAX);          // full: refused, logged by the caller
    CHECK(TpkRemakeNote(&s, 1000, TPK_R_PEND_SIZE, 9) == 1 && s.n == TPK_REMAKE_MAX);        // a key it holds still updates
    CHECK(TpkRemakeNote(&s, 1001, TPK_R_APPLIED, 9) == 0 && s.n == TPK_REMAKE_MAX - 1);
    CHECK(TpkRemakeNote(&s, 5, TPK_R_PEND_SIZE, 1) == 1 && s.n == TPK_REMAKE_MAX);
    // the case of 2026-12-05 (sb01): nine sheets live at 512, seven the room's own, two shared by seven banks; all poked at 2048
    for (pass = 0; pass < 2; ++pass) {  // 0 = v3.73.0 (no sweep), 1 = v3.74.0
        int rel[3];
        RmReset();
        for (i = 0; i < 9; ++i) RmMake(100 + i, i >= 7);
        for (i = 0; i < 9; ++i) CHECK(RmPoke(100 + i, 2048) == TPK_R_PEND_SIZE);
        CHECK(g_rm.n == 9 && !RmShown(2048));
        for (i = 0; i < 3; ++i) rel[i] = RmRoomLoad(pass);
        if (!pass) {
            CHECK(!RmShown(2048));  // the bug: the two shared sheets stay 512 over three room loads
            CHECK(rel[0] == 0 && g_rm.n == 9);
        } else {
            CHECK(RmShown(2048));
            CHECK(rel[0] == 2 && rel[1] == 0 && rel[2] == 0 && g_rm.n == 0);  // only the two the game kept; nothing released twice
            // a second poke of the same size now copies in place: applied, no entry
            for (i = 0; i < 9; ++i) CHECK(RmPoke(100 + i, 2048) == TPK_R_APPLIED);
            CHECK(g_rm.n == 0 && RmRoomLoad(1) == 0);
            // the revert: stock is 512, live 2048: pending:size, shown at the next room load, shared ones too
            for (i = 0; i < 9; ++i) CHECK(RmRevert(100 + i) == TPK_R_PEND_SIZE);
            CHECK(g_rm.n == 9 && RmRoomLoad(1) == 2 && RmShown(512) && g_rm.n == 0);
            // a poke at the stock size: in place at once, nothing waits
            CHECK(RmPoke(100, 512) == TPK_R_APPLIED && g_rm.n == 0);
            // poke 2048 (pending), then a poke 512 before any room load: applied, the entry goes, nothing released at the load
            CHECK(RmPoke(108, 2048) == TPK_R_PEND_SIZE && g_rm.n == 1);
            CHECK(RmPoke(108, 512) == TPK_R_APPLIED && g_rm.n == 0 && RmRoomLoad(1) == 0);
        }
    }
    {  // a key live in two banks at two sizes (one already the poke's): pending:size; both are released (the copied one is made again
       // with the same content), both then have the poke's size
        RmReset();
        RmMake(7, 1);
        g_rmT[0].size = 2048;
        RmMake(7, 1);
        CHECK(RmPoke(7, 2048) == TPK_R_PEND_SIZE);
        CHECK(RmRoomLoad(1) == 2 && RmShown(2048) && RmRoomLoad(1) == 0);
    }
}

static void TestPaint(void)  // v3.118.0 PAINT: game_view.ini, the room's file name, studio.ini
{
    static char out[TPK_VIEW_HEAD + 8 * TPK_VIEW_LINE];
    TpKey k[5] = { 0xF000000000000001ull, 0x28ae5b01237f3457ull, 0x28ae5b01237f3457ull, 0x0000000000000abcull, 0x28ae5b01237f3457ull };
    char b[32], big[1200];
    TpkView v, w;
    int n;
    memset(&v, 0, sizeof v);
    v.seq = 1798700000123ull, v.game = "C:\\Games\\Silent Hill 4", v.bank = "rl00a", v.stage = 1, v.room = 1, v.half = 0, v.variant = 26, v.hasHit = 1;
    v.eye[0] = 1.5f, v.eye[1] = -900.25f, v.eye[2] = 3000, v.dir[2] = 1, v.hit[0] = 1.5f, v.hit[1] = -900.25f, v.hit[2] = 4000, v.yaw = 0, v.pitch = 0.25f, v.fov = 0.8f, v.aspect = 16.0f / 9;
    n = TpkViewText(out, sizeof out, &v, k, 5);
    CHECK(n == (int)strlen(out) && n < TPK_VIEW_HEAD + 5 * TPK_VIEW_LINE);
    CHECK(!strcmp(out, "[View]\r\nprotocol=1\r\nseq=1798700000123\r\ngame=C:\\Games\\Silent Hill 4\r\nbank=rl00a\r\nstage=1\r\nroom=1\r\nhalf=0\r\nvariant=26\r\n"
                       "eye=1.500,-900.250,3000.000\r\ndir=0.000000,0.000000,1.000000\r\nyaw=0.000000\r\npitch=0.250000\r\nfov=0.800000\r\naspect=1.777778\r\nhit=1.500,-900.250,4000.000\r\n"
                       "key=\r\nu=\r\nv=\r\n\r\n[Loaded]\r\n0000000000000abc=1\r\n28ae5b01237f3457=1\r\nf000000000000001=1\r\n"));
    w = v, w.hasHit = 0, w.hit[0] = (float)sqrt(-1.0), w.bank = "";
    CHECK(TpkViewText(out, sizeof out, &w, k, 0) > 0 && strstr(out, "hit=\r\n") && strstr(out, "bank=\r\n") && strstr(out, "[Loaded]\r\n") + 10 == out + strlen(out));
    w.hasHit = 1; CHECK(!TpkViewText(out, sizeof out, &w, k, 0));
    w = v, w.dir[1] = (float)sqrt(-1.0); CHECK(!TpkViewText(out, sizeof out, &w, k, 0));
    w = v, w.eye[0] = 3e9f; CHECK(!TpkViewText(out, sizeof out, &w, k, 0));
    w = v, w.fov = 0; CHECK(!TpkViewText(out, sizeof out, &w, k, 0));
    w = v, w.aspect = (float)sqrt(-1.0); CHECK(!TpkViewText(out, sizeof out, &w, k, 0));
    CHECK(!TpkViewText(out, TPK_VIEW_HEAD + 5 * TPK_VIEW_LINE - 1, &v, k, 5) && TpkViewText(out, TPK_VIEW_HEAD + 5 * TPK_VIEW_LINE, &v, k, 5) == n);
    memset(big, 'x', sizeof big), big[sizeof big - 1] = 0, w = v, w.game = big; CHECK(!TpkViewText(out, sizeof out, &w, k, 0));
    {   // the longest that is let in fits its room, with the widest numbers
        w = v, big[TPK_VIEW_HEAD - 600] = 0, w.game = big, w.bank = "", w.seq = ~0ull, w.stage = w.room = w.half = w.variant = -2147483647 - 1;
        for (n = 0; n < 3; ++n) w.eye[n] = w.dir[n] = w.hit[n] = -9.9e6f;
        w.yaw = w.pitch = -9.9e6f; n = TpkViewText(out, TPK_VIEW_HEAD, &w, k, 0); CHECK(n > 0 && n < TPK_VIEW_HEAD);
    }
    CHECK(TpkRoomRow(1, 1, 26) == 26 && TpkRoomRow(10, 2, 5) == 5 && TpkRoomRow(2, 4, 26) == 4 && TpkRoomRow(9, 1, 0) == 1 && TpkRoomRow(8, 30, 1) == 30);
    TpkBankName("rl00a.bin", b, sizeof b); CHECK(!strcmp(b, "rl00a"));
    TpkBankName("RL00A_Text.BIN", b, sizeof b); CHECK(!strcmp(b, "RL00A_Text"));
    TpkBankName("..\\x.bin", b, sizeof b); CHECK(!b[0]);
    TpkBankName("m_048.sfd", b, sizeof b); CHECK(!b[0]);
    TpkBankName("", b, sizeof b); CHECK(!b[0]);
    TpkBankName("abcdefghij.bin", b, 6); CHECK(!b[0]);
#define SAYS(s, now) TpkStudioSays(s, strlen(s), now)
    CHECK(SAYS("", 100) == TPK_PV_OLD && SAYS("[Studio]\r\nprotocol=1\r\nversion=1.19.5\r\n", 100) == TPK_PV_OLD);
    CHECK(SAYS("[Studio]\r\nprotocol=1\r\nversion=1.20.0\r\npaint_view=1\r\nheartbeat=1000\r\n", 1003) == TPK_PV_OPEN);
    CHECK(SAYS("\xEF\xBB\xBF; a note\n[Studio]\n protocol = 1 \nPaint_View=1\nheartbeat=1000", 1012) == TPK_PV_OPEN);
    CHECK(SAYS("[Studio]\nprotocol=1\npaint_view=1\nheartbeat=1000\n", 1013) == TPK_PV_KNOWS && SAYS("[Studio]\nprotocol=1\npaint_view=1\nheartbeat=1000\n", 900) == TPK_PV_KNOWS);
    CHECK(SAYS("[Studio]\nprotocol=1\npaint_view=1\n", 1000) == TPK_PV_KNOWS && SAYS("[Studio]\nprotocol=2\npaint_view=1\nheartbeat=1000\n", 1000) == TPK_PV_OLD);
    CHECK(SAYS("[Studio]\nprotocol=1\npaint_view=0\nheartbeat=1000\n", 1000) == TPK_PV_OLD && SAYS("[Other]\nprotocol=1\npaint_view=1\nheartbeat=1000\n", 1000) == TPK_PV_OLD);
    CHECK(SAYS("[Studio]\nprotocol=1\npaint_view=1\nheartbeat=18446744073709551615\n", 1000) == TPK_PV_KNOWS && SAYS("[Studio]\nprotocol=1\npaint_view=1\nheartbeat=-5\n", 5) == TPK_PV_OPEN);
#undef SAYS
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
    TestBands();  // v3.71.0 P2 PS371
    TestSplitModel();
    TestRemake();  // v3.74.0 RM374
    TestPaint();  // v3.118.0 PAINT
    printf("poke_test: %d check(s), %d failed\n", g_n, g_fail);
    return g_fail ? 1 : 0;
    }
}
