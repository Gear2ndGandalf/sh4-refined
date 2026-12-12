// v3.69 P5: native test of src\cheats_sim.h (the cheats.ini parser, validator, overlaps and the pointer-chain resolver).
#define _CRT_SECURE_NO_WARNINGS
#include "../src/cheats_sim.h"
static int g_checks, g_fails;
#define CHECK(c, ...) do { ++g_checks; if (!(c)) { ++g_fails; printf("FAIL line %d: ", __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

static const CheRange kRg[] = { { 0x00A00000u, 0x00A80000u }, { 0x01000000u, 0x01100000u } };  // .data, .bss (made up)
static CheCheat g_t[CHE_TOTAL];
static int g_n, g_drop;
static int Parse(const char *text, int layer) { return CheParse(text, strlen(text), layer, g_t, &g_n, CHE_TOTAL, kRg, 2, &g_drop); }
static void Reset(void) { g_n = g_drop = 0; memset(g_t, 0, sizeof g_t); }
static const CheCheat *Find(const char *name)
{
    int i;
    for (i = 0; i < g_n; ++i)
        if (!strcmp(g_t[i].name, name)) return &g_t[i];
    return NULL;
}
static int St(const char *name) { const CheCheat *c = Find(name); return c ? c->status : -1; }

// a fake memory for the resolver
static unsigned g_mem[0x400];  // words at 0x00B00000 + 4 * i
static int Rd(void *x, unsigned va, unsigned *o)
{
    (void)x;
    if (va < 0xB00000u || va >= 0xB00000u + sizeof g_mem || (va & 3)) return 0;
    *o = g_mem[(va - 0xB00000u) / 4];
    return 1;
}
static int Wr(void *x, unsigned va, unsigned len)
{
    (void)x;
    return va >= 0xB00000u && va + len <= 0xB00000u + sizeof g_mem;
}

int main(void)
{
    unsigned char b[4];
    unsigned base, off[8], v;
    int nOff;
    // ---- numbers and values
    CHECK(CheNum("15", &v) && v == 15 && CheNum("0x1F", &v) && v == 31 && CheNum("0xFFFFFFFF", &v) && v == 0xFFFFFFFFu, "CheNum good");
    CHECK(!CheNum("", &v) && !CheNum("0x", &v) && !CheNum("12a", &v) && !CheNum("0x100000000", &v) && !CheNum("4294967296", &v) && !CheNum("-1", &v), "CheNum bad");
    CHECK(CheEncode(CHET_U8, "255", b) && b[0] == 255 && !CheEncode(CHET_U8, "256", b) && !CheEncode(CHET_U8, "-1", b), "u8");
    CHECK(CheEncode(CHET_U16, "0xFFFF", b) && b[0] == 0xFF && b[1] == 0xFF && !CheEncode(CHET_U16, "65536", b), "u16");
    CHECK(CheEncode(CHET_U32, "4294967295", b) && b[3] == 0xFF && !CheEncode(CHET_U32, "4294967296", b), "u32");
    CHECK(CheEncode(CHET_I32, "-1", b) && b[0] == 0xFF && b[3] == 0xFF && CheEncode(CHET_I32, "-2147483648", b) && b[3] == 0x80 && !CheEncode(CHET_I32, "-2147483649", b) &&
          CheEncode(CHET_I32, "2147483647", b) && b[3] == 0x7F && !CheEncode(CHET_I32, "2147483648", b) && CheEncode(CHET_I32, "0xFFFFFFFF", b), "i32");
    CHECK(CheEncode(CHET_F32, "1.5", b) && b[3] == 0x3F && b[2] == 0xC0 && CheEncode(CHET_F32, "-2", b) && !CheEncode(CHET_F32, "nan", b) && !CheEncode(CHET_F32, "inf", b) &&
          !CheEncode(CHET_F32, "1e39", b) && !CheEncode(CHET_F32, "0x10", b) && !CheEncode(CHET_F32, "1.5x", b) && !CheEncode(CHET_F32, "", b), "f32");
    CHECK(!CheEncode(CHET_U8, "1.5", b) && !CheEncode(CHET_U32, "abc", b), "ints are not floats");
    // ---- chains
    CHECK(CheChain("0x00FD5A00+0x230+0x10", &base, off, &nOff) && base == 0xFD5A00 && nOff == 2 && off[0] == 0x230 && off[1] == 0x10, "chain 3");
    CHECK(CheChain("0xA00100 + 8", &base, off, &nOff) && nOff == 1 && off[0] == 8, "chain 2 with spaces");
    CHECK(!CheChain("0xA00100", &base, off, &nOff) && !CheChain("0xA00100+", &base, off, &nOff) && !CheChain("0xA00100+1+2+3+4+5+6", &base, off, &nOff) &&
          CheChain("0xA00100+1+2+3+4+5", &base, off, &nOff) && nOff == 5 && !CheChain("0xA00100+-4", &base, off, &nOff), "chain limits");
    // ---- the parser: the design's example
    Reset();
    {
        const char *f =
            "\xEF\xBB\xBF; a comment\r\n[Other]\r\nx=1\r\n"
            "[Cheat.MoreAmmo]\r\nlabel=More Ammo              ; <= 18 chars\r\ndesc=Pistol rounds stay at 15.   ; <= 52\r\nkind=freeze\r\ntype=u16\r\nat=0x00A01234\r\nvalue=15\r\non=1\r\n"
            "[cheat.PtrOne]\r\nkind=value\r\ntype=f32\r\nptr=0x00A00100+0x230+0x10\r\nvalue=1.5\r\n"
            "[Cheat.NoKnockback]\r\nkind=patch\r\nat=0x0052D0E8\r\nexpect=DC 0D 60 74 5B 00\r\nbytes=90 90 90 90 90 90\r\n";
        CHECK(Parse(f, 0) == 3 && g_n == 3 && g_drop == 0, "3 cheats, %d", g_n);
        CHECK(St("MoreAmmo") == CHE_OK && !strcmp(Find("MoreAmmo")->label, "More Ammo") && !strcmp(Find("MoreAmmo")->desc, "Pistol rounds stay at 15.") &&
              Find("MoreAmmo")->kind == CHEK_FREEZE && Find("MoreAmmo")->size == 2 && Find("MoreAmmo")->at == 0xA01234 && Find("MoreAmmo")->on == 1 &&
              Find("MoreAmmo")->bytes[0] == 15 && Find("MoreAmmo")->line == 4, "MoreAmmo as the design shows it (line %d)", Find("MoreAmmo")->line);
        CHECK(St("PtrOne") == CHE_OK && Find("PtrOne")->usePtr && Find("PtrOne")->nOff == 2 && Find("PtrOne")->on == 0 && !strcmp(Find("PtrOne")->label, "PtrOne"), "ptr cheat: off by default, label = name");
        CHECK(St("NoKnockback") == CHE_PATCH_LATER && Find("NoKnockback")->nPatch == 6 && Find("NoKnockback")->at == 0x52D0E8, "patch parsed, refused for v3.70");
    }
    // ---- refusals, one per reason
    Reset();
    {
        const char *f =
            "[Cheat.Bad Name]\nkind=value\n"                                                           // space
            "[Cheat.LongLabel]\nlabel=This label is too long\nkind=value\ntype=u8\nat=0xA00000\nvalue=1\n"
            "[Cheat.UniLabel]\nlabel=Caf\xC3\xA9\nkind=value\ntype=u8\nat=0xA00000\nvalue=1\n"
            "[Cheat.LongDesc]\ndesc=0123456789012345678901234567890123456789012345678901234\nkind=value\ntype=u8\nat=0xA00000\nvalue=1\n"
            "[Cheat.NoKind]\ntype=u8\nat=0xA00000\nvalue=1\n"
            "[Cheat.BadKind]\nkind=poke\ntype=u8\nat=0xA00000\nvalue=1\n"
            "[Cheat.NoType]\nkind=value\nat=0xA00000\nvalue=1\n"
            "[Cheat.BadType]\nkind=value\ntype=u64\nat=0xA00000\nvalue=1\n"
            "[Cheat.NoAddr]\nkind=value\ntype=u8\nvalue=1\n"
            "[Cheat.BothAddr]\nkind=value\ntype=u8\nat=0xA00000\nptr=0xA00000+4\nvalue=1\n"
            "[Cheat.BadAddr]\nkind=value\ntype=u8\nat=zebra\nvalue=1\n"
            "[Cheat.ZeroAddr]\nkind=value\ntype=u8\nat=0\nvalue=1\n"
            "[Cheat.Code]\nkind=value\ntype=u8\nat=0x0052D0E8\nvalue=1\n"                              // .text
            "[Cheat.EdgeOk]\nkind=value\ntype=u32\nat=0xA7FFFC\nvalue=1\n"
            "[Cheat.EdgePast]\nkind=value\ntype=u32\nat=0xA7FFFD\nvalue=1\n"                            // crosses the end
            "[Cheat.PtrBaseCode]\nkind=value\ntype=u8\nptr=0x0052D0E8+4\nvalue=1\n"
            "[Cheat.PtrNoOff]\nkind=value\ntype=u8\nptr=0xA00000\nvalue=1\n"
            "[Cheat.NoValue]\nkind=value\ntype=u8\nat=0xA00001\n"
            "[Cheat.BigValue]\nkind=freeze\ntype=u8\nat=0xA00002\nvalue=300\n"
            "[Cheat.BadOn]\nkind=value\ntype=u8\nat=0xA00003\nvalue=1\non=yes\n"
            "[Cheat.When]\nkind=value\ntype=u8\nat=0xA00004\nvalue=1\nwhen=Pack:Ammo=On\n"
            "[Cheat.PatchNoExpect]\nkind=patch\nat=0x52D0E8\nbytes=90\n"
            "[Cheat.PatchLen]\nkind=patch\nat=0x52D0E8\nexpect=DC 0D\nbytes=90\n"
            "[Cheat.PatchPtr]\nkind=patch\nptr=0x52D0E8+4\nexpect=DC\nbytes=90\n";
        Parse(f, 0);
        CHECK(St("Bad Name") == CHE_BAD_NAME, "a bad name is refused, listed under its cleaned text");
        CHECK(g_t[0].status == CHE_BAD_NAME, "bad name refused");
        CHECK(St("LongLabel") == CHE_BAD_LABEL && St("UniLabel") == CHE_BAD_LABEL && St("LongDesc") == CHE_BAD_DESC, "label / desc limits");
        CHECK(St("NoKind") == CHE_NO_KIND && St("BadKind") == CHE_NO_KIND && St("NoType") == CHE_NO_TYPE && St("BadType") == CHE_NO_TYPE, "kind / type");
        CHECK(St("NoAddr") == CHE_NO_ADDR && St("BothAddr") == CHE_BOTH_ADDR && St("BadAddr") == CHE_BAD_ADDR && St("ZeroAddr") == CHE_BAD_ADDR, "addresses");
        CHECK(St("Code") == CHE_ADDR_RANGE && St("EdgeOk") == CHE_OK && St("EdgePast") == CHE_ADDR_RANGE && St("PtrBaseCode") == CHE_PTR_BASE, "the writable ranges (a chain's base outside them: CHE_PTR_BASE, v3.69 fix 1 CHE-001)");
        CHECK(St("PtrNoOff") == CHE_BAD_ADDR, "a chain needs an offset");
        CHECK(St("NoValue") == CHE_NO_VALUE && St("BigValue") == CHE_BAD_VALUE && St("BadOn") == CHE_BAD_ON && St("When") == CHE_WHEN_LATER, "value / on / when");
        CHECK(St("PatchNoExpect") == CHE_BAD_PATCH && St("PatchLen") == CHE_BAD_PATCH && St("PatchPtr") == CHE_BAD_PATCH, "patch needs at, expect, bytes of one length");
        CHECK(CheReason(CHE_OK)[0] && CheReason(CHE_TOO_MANY)[0] && !strcmp(CheReason(99), "?"), "reasons");
        CHECK(strstr(CheReason(CHE_PTR_BASE), "game global") && CheReason(CHE_PTR_BASE) != CheReason(CHE_ADDR_RANGE), "v3.69 fix 1 (CHE-001): the chain-start refusal names the rule (%s)", CheReason(CHE_PTR_BASE));
    }
    // ---- duplicates, a long value, many cheats
    Reset();
    Parse("[Cheat.A]\nkind=freeze\ntype=u8\nat=0xA00000\nvalue=1\n[Cheat.A]\nkind=freeze\ntype=u8\nat=0xA00010\nvalue=2\n", 0);
    CHECK(g_t[0].status == CHE_OK && g_t[1].status == CHE_DUP_NAME, "a repeated name in the file is refused");
    Parse("[cheat.a]\nkind=freeze\ntype=u8\nat=0xA00020\nvalue=3\n", 1);
    CHECK(g_t[2].status == CHE_DUP_NAME && g_t[2].layer == 1, "a lower layer's same name (any case) is refused");
    Reset();
    {
        char big[600];
        char f[1024];
        memset(big, 'x', 300), big[300] = 0;
        sprintf(f, "[Cheat.Long]\nkind=value\ntype=u8\nat=0xA00000\nvalue=1\ndesc=%s\n", big);
        Parse(f, 0);
        CHECK(St("Long") == CHE_TOO_LONG, "a value over 256 bytes");
    }
    Reset();
    {
        static char big[60000];
        int i, k = 0;
        for (i = 0; i < 70; ++i) k += sprintf(big + k, "[Cheat.C%d]\nkind=freeze\ntype=u8\nat=0x%X\nvalue=1\n", i, 0xA00000 + i);
        CHECK(Parse(big, 0) == CHE_PER_FILE && g_n == 64 && g_drop == 6, "64 a file, 6 dropped (%d, %d)", g_n, g_drop);
        Reset();
        for (i = 0; i < 70; ++i) k += sprintf(big + k, "[Cheat.D%d]\nkind=freeze\ntype=u8\nat=0x%X\nvalue=1\n", i, 0xA10000 + i);
        CHECK(Parse(big, 1) <= CHE_PER_FILE, "per file cap again");
    }
    // ---- a file cut at 64 KB; a BOM; CRLF; comments
    Reset();
    {
        static char big[CHE_FILE_MAX + 40000];
        int k = 0, i;
        for (i = 0; i < 1200; ++i) k += sprintf(big + k, "# filler line %d to make the file long ........................\n", i);
        k += sprintf(big + k, "[Cheat.TooLate]\nkind=freeze\ntype=u8\nat=0xA00000\nvalue=1\n");
        CHECK((size_t)k > CHE_FILE_MAX && Parse(big, 0) == 0, "text past 64 KB is not read");
    }
    // ---- overlaps (layers: the first wins)
    Reset();
    Parse("[Cheat.A]\nkind=freeze\ntype=u32\nat=0xA00000\nvalue=1\n[Cheat.B]\nkind=freeze\ntype=u16\nat=0xA00002\nvalue=1\n[Cheat.C]\nkind=freeze\ntype=u8\nat=0xA00004\nvalue=1\n", 0);
    Parse("[Cheat.D]\nkind=freeze\ntype=u8\nat=0xA00003\nvalue=1\n[Cheat.E]\nkind=value\ntype=u8\nat=0xA00004\nvalue=1\n[Cheat.F]\nkind=value\ntype=u8\nat=0xA00005\nvalue=1\n", 1);
    CHECK(CheResolveOverlaps(g_t, g_n) == 3 && St("A") == CHE_OK && St("B") == CHE_OVERLAP && St("C") == CHE_OK && St("D") == CHE_OVERLAP && St("E") == CHE_OVERLAP && St("F") == CHE_OK,
          "overlap: A ok, B/D/E refused, C/F ok (%d %d %d %d %d %d)", St("A"), St("B"), St("C"), St("D"), St("E"), St("F"));
    Reset();
    Parse("[Cheat.P]\nkind=freeze\ntype=u16\nptr=0xA00100+0x20+0x10\nvalue=1\n[Cheat.Q]\nkind=freeze\ntype=u16\nptr=0xA00100+0x20+0x11\nvalue=1\n"
          "[Cheat.R]\nkind=freeze\ntype=u16\nptr=0xA00100+0x24+0x10\nvalue=1\n[Cheat.S]\nkind=freeze\ntype=u16\nat=0xA00100\nvalue=1\n[Cheat.T]\nkind=freeze\ntype=u16\nptr=0xA00100+0x20+0x12\nvalue=1\n", 0);
    CheResolveOverlaps(g_t, g_n);
    CHECK(St("P") == CHE_OK && St("Q") == CHE_OVERLAP && St("R") == CHE_OK && St("S") == CHE_OK && St("T") == CHE_OK, "ptr overlap only for the same chain and overlapping bytes");
    // ---- the resolver
    memset(g_mem, 0, sizeof g_mem);
    {
        CheMem m = { Rd, Wr, NULL };
        CheCheat c;
        unsigned at = 0;
        memset(&c, 0, sizeof c);
        c.size = 2, c.at = 0xB00000, c.usePtr = 1, c.nOff = 2, c.off[0] = 0x10, c.off[1] = 0x20;
        CHECK(CheResolve(&c, &m, &at) == CHER_NULL, "null base pointer");
        g_mem[0] = 0xB00100;                          // [base] = 0xB00100
        CHECK(CheResolve(&c, &m, &at) == CHER_NULL, "null second pointer (%d)", CheResolve(&c, &m, &at));
        g_mem[(0x100 + 0x10) / 4] = 0xB00200;         // [0xB00110] = 0xB00200
        CHECK(CheResolve(&c, &m, &at) == CHER_OK && at == 0xB00220, "chain resolves to 0xB00220 (at %08X)", at);
        g_mem[(0x100 + 0x10) / 4] = 0x00001234;       // below 0x10000? no: 0x1234 < 0x10000
        CHECK(CheResolve(&c, &m, &at) == CHER_UNREADABLE, "a small pointer is refused");
        g_mem[(0x100 + 0x10) / 4] = 0xC00000;         // reads fine? no: unreadable in the fake
        CHECK(CheResolve(&c, &m, &at) == CHER_NOT_WRITABLE || CheResolve(&c, &m, &at) == CHER_UNREADABLE, "a final address outside the data is refused");
        g_mem[0] = 0x90000000u;
        CHECK(CheResolve(&c, &m, &at) == CHER_UNREADABLE, "kernel-range pointer");
        g_mem[0] = 0xB00100;
        g_mem[(0x100 + 0x10) / 4] = 0xFFFFFFF0u;
        CHECK(CheResolve(&c, &m, &at) == CHER_UNREADABLE, "a wrapping offset");
        // the fixed form
        memset(&c, 0, sizeof c);
        c.size = 4, c.at = 0xB00040;
        CHECK(CheResolve(&c, &m, &at) == CHER_OK && at == 0xB00040, "fixed address");
        c.at = 0xB00000 + sizeof g_mem - 2;
        CHECK(CheResolve(&c, &m, &at) == CHER_NOT_WRITABLE, "fixed address past the writable end");
        memset(&c, 0, sizeof c);
        CHECK(CheResolve(&c, &m, &at) == CHER_BAD, "a cheat without a size");
    }
    // ---- v3.69 fix 1 (CHE-001): where a chain step may land (the memory class, the exe's sections, the deny ranges)
    {
        const CheRange deny[2] = { { 0x00300000u, 0x00380000u }, { 0x00200000u, 0x00201000u } };  // "Refined's dll image", "a thread's stack"
        const CheRange kHeap[1] = { { 0x00100000u, 0x00F00000u } };  // v3.69 fix 2 (CHE-004): "the process heaps' committed ranges"
        CHECK(CheTargetOk(CHEM_PRIVATE, 0x00800000u, 4, kRg, 2, deny, 2, kHeap, 1), "a private heap address is allowed");
        CHECK(CheTargetOk(CHEM_IMAGE, 0x00A00010u, 4, kRg, 2, deny, 2, kHeap, 1), "the exe's own writable section is allowed");
        CHECK(!CheTargetOk(CHEM_IMAGE, 0x00900000u, 4, kRg, 2, deny, 2, kHeap, 1), "another module's image (not in the exe's sections) is refused");
        CHECK(!CheTargetOk(CHEM_IMAGE, 0x00A7FFFEu, 4, kRg, 2, deny, 2, kHeap, 1), "an image address running past the exe's section end is refused");
        CHECK(!CheTargetOk(CHEM_MAPPED, 0x00800000u, 4, kRg, 2, deny, 2, kHeap, 1) && !CheTargetOk(CHEM_MAPPED, 0x00A00010u, 4, kRg, 2, deny, 2, kHeap, 1), "mapped views are never allowed");
        CHECK(!CheTargetOk(CHEM_OTHER, 0x00800000u, 4, kRg, 2, deny, 2, kHeap, 1), "any other memory type is refused");
        CHECK(!CheTargetOk(CHEM_PRIVATE, 0x00200800u, 4, kRg, 2, deny, 2, kHeap, 1) && !CheTargetOk(CHEM_PRIVATE, 0x001FFFFEu, 4, kRg, 2, deny, 2, kHeap, 1) &&
              CheTargetOk(CHEM_PRIVATE, 0x00201000u, 4, kRg, 2, deny, 2, kHeap, 1) && CheTargetOk(CHEM_PRIVATE, 0x001FFFFCu, 4, kRg, 2, deny, 2, kHeap, 1), "a stack range is refused, touching it too, its edges exact");
        CHECK(!CheTargetOk(CHEM_PRIVATE, 0x00340000u, 4, kRg, 2, deny, 2, kHeap, 1) && !CheTargetOk(CHEM_PRIVATE, 0x0037FFFEu, 4, kRg, 2, deny, 2, kHeap, 1), "Refined's own dll image is refused");
        CHECK(CheTargetOk(CHEM_PRIVATE, 0x00800000u, 4, kRg, 2, NULL, 0, kHeap, 1) && !CheTargetOk(CHEM_PRIVATE, 0x00800000u, 0, kRg, 2, NULL, 0, kHeap, 1) &&
              !CheTargetOk(CHEM_PRIVATE, 0xFFFFFFFEu, 4, kRg, 2, NULL, 0, kHeap, 1), "no deny ranges: private is fine; a zero length and a wrap are not");
    }
    // ---- v3.69 fix 2 (CHE-004): MEM_PRIVATE only inside a process heap's committed ranges
    {
        const CheRange heap[3] = { { 0x01000000u, 0x01100000u }, { 0x01100000u, 0x01101000u }, { 0x05000000u, 0x05080000u } };  // regions, a large busy block
        const CheRange deny[1] = { { 0x01000000u, 0x01001000u } };
        CHECK(CheTargetOk(CHEM_PRIVATE, 0x01050000u, 4, kRg, 2, NULL, 0, heap, 3), "private inside a heap region: allowed");
        CHECK(CheTargetOk(CHEM_PRIVATE, 0x05010000u, 4, kRg, 2, NULL, 0, heap, 3), "private inside a large heap block: allowed");
        CHECK(!CheTargetOk(CHEM_PRIVATE, 0x02000000u, 4, kRg, 2, NULL, 0, heap, 3), "private outside every heap (a VirtualAlloc'd buffer, a thread stack): refused");
        CHECK(!CheTargetOk(CHEM_PRIVATE, 0x01100FFEu, 4, kRg, 2, NULL, 0, heap, 3) && !CheTargetOk(CHEM_PRIVATE, 0x0107FFFEu + 0x80000u, 4, kRg, 2, NULL, 0, heap, 3),
              "bytes running past a heap range's end are refused");
        CHECK(!CheTargetOk(CHEM_PRIVATE, 0x01050000u, 4, kRg, 2, NULL, 0, NULL, 0), "no heap list: private is never allowed");
        CHECK(!CheTargetOk(CHEM_PRIVATE, 0x01000800u, 4, kRg, 2, deny, 1, heap, 3), "a deny range inside a heap (a stack there) still wins");
        CHECK(CheTargetOk(CHEM_IMAGE, 0x00A00010u, 4, kRg, 2, NULL, 0, NULL, 0), "the exe's own sections do not depend on the heap list");
        CHECK(!CheTargetOk(CHEM_MAPPED, 0x01050000u, 4, kRg, 2, NULL, 0, heap, 3), "a mapped view at a heap address is still refused");
        // when the heap list is built again after a miss: once a second at most, the wait doubling while the misses go on (2, 4, 8 s)
        CHECK(CheHeapDue(5000, 0, 0) && !CheHeapDue(5500, 5000, 0) && CheHeapDue(6000, 5000, 0), "refresh: the first is due, then once a second");
        CHECK(!CheHeapDue(6999, 5000, 1) && CheHeapDue(7000, 5000, 1) && !CheHeapDue(8999, 5000, 2) && CheHeapDue(9000, 5000, 2), "refresh: 2 s then 4 s after useless refreshes");
        CHECK(!CheHeapDue(12999, 5000, 3) && CheHeapDue(13000, 5000, 3) && !CheHeapDue(12999, 5000, 9) && CheHeapDue(13000, 5000, 9), "refresh: never longer than 8 s");
        CHECK(!CheHeapDue(1, 0xFFFFFFF0u, 0) && CheHeapDue(1000, 0xFFFFFFF0u, 0), "refresh: the tick count wrapping is handled (unsigned difference)");
    }
    // v3.75 SH4-375-101: a tick's heap-walk budget shared among the chain cheats still to run (what one leaves passes on; never past the budget)
    {
        unsigned walked = 0, s;
        int left;
        CHECK(CheWalkShare(2048, 0, 2) == 1024 && CheWalkShare(2048, 1024, 1) == 1024 && CheWalkShare(2048, 100, 1) == 1948, "share: equal, the unused part passes on");
        CHECK(CheWalkShare(2048, 2048, 1) == 0 && CheWalkShare(2048, 3000, 1) == 0 && CheWalkShare(2048, 0, 0) == 2048 && CheWalkShare(2048, 10, -1) == 2038, "share: nothing past the budget");
        for (left = 7; left >= 1; --left) {  // every cheat uses its whole share (stale pointers): the tick still ends within the budget
            s = CheWalkShare(CHE_WALK_TICK, walked, left);
            CHECK(s >= CHE_WALK_TICK / 8, "share: each of 7 cheats gets at least an eighth (%u)", s);
            walked += s;
        }
        CHECK(walked <= CHE_WALK_TICK, "share: 7 cheats together walk at most the budget (%u)", walked);
    }
    // the resolver with a step outside writable game memory: a pointer cell the chain reads must itself be writable
    memset(g_mem, 0, sizeof g_mem);
    {
        CheMem m = { Rd, Wr, NULL };
        CheCheat c;
        unsigned at = 0;
        memset(&c, 0, sizeof c);
        c.size = 2, c.at = 0xB00000, c.usePtr = 1, c.nOff = 2, c.off[0] = 0x10, c.off[1] = 0x20;
        g_mem[0] = 0xB00100, g_mem[(0x100 + 0x10) / 4] = 0xB00200;
        CHECK(CheResolve(&c, &m, &at) == CHER_OK && at == 0xB00220, "the writable chain resolves");
        c.at = 0x00C00000;  // a base cell outside the writable fake: refused before it is read
        CHECK(CheResolve(&c, &m, &at) == CHER_UNREADABLE, "a base cell that is not writable memory is refused");
        c.at = 0xB00000, g_mem[0] = 0xB00000u + (unsigned)sizeof g_mem;  // the middle pointer points past the fake's writable end
        CHECK(CheResolve(&c, &m, &at) == CHER_NOT_WRITABLE, "an intermediate pointer cell outside writable memory is refused (a step, not only the end)");
    }
    // ---- v3.69 fix 1 (CHE-002): resolved destinations of the cheats that write this tick
    {
        CheRange dest[4];
        unsigned char live[4] = { 1, 0, 1, 1 };
        dest[0].lo = 0xA00000, dest[0].hi = 0xA00004;  // a fixed u32
        dest[1].lo = 0xA00010, dest[1].hi = 0xA00014;  // (not live: waiting)
        dest[2].lo = 0xA00020, dest[2].hi = 0xA00022;  // a chain's u16
        dest[3].lo = 0xA00030, dest[3].hi = 0xA00031;
        CHECK(CheDestClash(dest, live, 3, 0xA00002, 2) == 1, "a chain ending inside a fixed-address cheat's bytes clashes with it (first one wins)");
        CHECK(CheDestClash(dest, live, 3, 0xA00004, 2) == 0, "touching but not overlapping: fine");
        CHECK(CheDestClash(dest, live, 3, 0xA00010, 4) == 0, "a cheat that is not live (waiting) has no destination to clash with");
        CHECK(CheDestClash(dest, live, 3, 0xA00021, 4) == 3, "the first overlapping higher-priority cheat is named (1-based)");
        CHECK(CheDestClash(dest, live, 0, 0xA00000, 4) == 0, "the first cheat has nothing above it");
        CHECK(CheDestClash(dest, live, 2, 0xA00020, 2) == 0, "a later cheat's destination is not compared with itself or the ones after it");
    }
    // ---- the report text
    {
        char d[200];
        Reset();
        Parse("[Cheat.M]\nkind=freeze\ntype=u16\nat=0xA01234\nvalue=15\n[Cheat.N]\nkind=value\ntype=i32\nptr=0xA00100+0x230+0x10\nvalue=-5\n[Cheat.O]\nkind=value\ntype=f32\nat=0xA00200\nvalue=2.5\n[Cheat.U]\nkind=value\ntype=u32\nat=0xA00300\nvalue=4000000000\n", 0);
        CheDescribe(Find("M"), d, sizeof d);
        CHECK(!strcmp(d, "[Cheat.M] freeze u16 at 0x00A01234 = 15"), "describe M: %s", d);
        CheDescribe(Find("N"), d, sizeof d);
        CHECK(!strcmp(d, "[Cheat.N] value i32 ptr 0x00A00100+0x230+0x10 = -5"), "describe N: %s", d);
        CheDescribe(Find("O"), d, sizeof d);
        CHECK(!strcmp(d, "[Cheat.O] value f32 at 0x00A00200 = 2.5"), "describe O: %s", d);
        CheDescribe(Find("U"), d, sizeof d);
        CHECK(!strcmp(d, "[Cheat.U] value u32 at 0x00A00300 = 4000000000"), "describe U: %s", d);
    }
    {   // v3.69 fix 2 (audit D2): the restart generation: due once per move
        int seen = 0;
        CHECK(!CheRearmDue(0, &seen) && seen == 0, "restart generation unchanged: not due");
        CHECK(CheRearmDue(1, &seen) && seen == 1 && !CheRearmDue(1, &seen), "moved: due once");
        CHECK(CheRearmDue(5, &seen) && seen == 5, "several restarts between two looks: due once, the latest seen");
    }
    {   // v3.74 MENU374B: CheSetOnText (the pack page's cheat rows write only the cheat's own on= value)
        static char o[CHE_FILE_MAX + 64];
        size_t n = 0;
        int r;
        const char *t;
#define SETON(txt, nm, v) (n = 0, r = CheSetOnText(txt, strlen(txt), nm, v, o, sizeof o, &n), o[r == CHE_SET_WRITE ? n : 0] = 0, r)
        // CRLF, comments, two cheats: only B's value changes
        t = "; my cheats\r\n[Cheat.A]\r\nkind=freeze\r\ntype=u16\r\nat=0xA01234\r\nvalue=15\r\non=1\r\n\r\n# B\r\n[Cheat.B]\r\nlabel=Bee\r\nkind=value\r\ntype=u8\r\nat=0xA01300\r\nvalue=1\r\non=0   ; off for now\r\n";
        CHECK(SETON(t, "B", 1) == CHE_SET_WRITE && n == strlen(t) && !strcmp(o, "; my cheats\r\n[Cheat.A]\r\nkind=freeze\r\ntype=u16\r\nat=0xA01234\r\nvalue=15\r\non=1\r\n\r\n# B\r\n[Cheat.B]\r\nlabel=Bee\r\nkind=value\r\ntype=u8\r\nat=0xA01300\r\nvalue=1\r\non=1   ; off for now\r\n"),
              "CRLF + comments: one byte changed (%s)", o);
        Reset();
        Parse(o, 0);
        CHECK(Find("A") && Find("A")->on == 1 && Find("B") && Find("B")->on == 1 && St("B") == CHE_OK, "the new text parses: B on");
        CHECK(SETON(t, "a", 0) == CHE_SET_WRITE && strstr(o, "value=15\r\non=0\r\n") && strstr(o, "on=0   ; off for now") && n == strlen(t), "the name's case is ignored; A off");
        CHECK(SETON(t, "A", 1) == CHE_SET_SAME && n == 0, "already on: nothing to write");
        CHECK(SETON(t, "B", 0) == CHE_SET_SAME, "already off: nothing to write");
        CHECK(SETON(t, "C", 1) == CHE_SET_NONE, "no such cheat");
        CHECK(SETON("; [Cheat.A]\non=0\n", "A", 1) == CHE_SET_NONE, "a section in a comment is not the cheat");
        // LF, a missing final newline
        t = "[Cheat.A]\nkind=freeze\ntype=u16\nat=0xA01234\nvalue=15\non=0";
        CHECK(SETON(t, "A", 1) == CHE_SET_WRITE && !strcmp(o, "[Cheat.A]\nkind=freeze\ntype=u16\nat=0xA01234\nvalue=15\non=1"), "LF, no final newline kept (%s)", o);
        // the key's case, blanks around '=', a comment after the value, an empty value, a bad value
        CHECK(SETON("[Cheat.A]\r\n  ON = 0 ; c\r\n", "A", 1) == CHE_SET_WRITE && !strcmp(o, "[Cheat.A]\r\n  ON = 1 ; c\r\n"), "ON = 0 ; c -> ON = 1 ; c (%s)", o);
        CHECK(SETON("[Cheat.A]\non=\n", "A", 1) == CHE_SET_WRITE && !strcmp(o, "[Cheat.A]\non=1\n"), "an empty value gets the digit (%s)", o);
        CHECK(SETON("[Cheat.A]\non=yes\t\n", "A", 0) == CHE_SET_WRITE && !strcmp(o, "[Cheat.A]\non=0\t\n"), "a refused value is replaced, its blanks kept (%s)", o);
        CHECK(SETON("[Cheat.A]\nonx=0\nonly=1\n", "A", 0) == CHE_SET_SAME, "onx= / only= are not on=: no on= line, off already");
        // two on= lines: the last (CheParse's) is the one changed
        CHECK(SETON("[Cheat.A]\non=1\non=0\n", "A", 1) == CHE_SET_WRITE && !strcmp(o, "[Cheat.A]\non=1\non=1\n"), "the last on= line (%s)", o);
        // a second section of the same name (refused by CheParse) is never touched
        CHECK(SETON("[Cheat.A]\non=0\n[Cheat.A]\non=0\n", "A", 1) == CHE_SET_WRITE && !strcmp(o, "[Cheat.A]\non=1\n[Cheat.A]\non=0\n"), "the first section only (%s)", o);
        // no on= line: inserted after the header with its line ending; an on= in the next section is not the cheat's
        t = "[Cheat.A]\r\nkind=freeze\r\ntype=u16\r\nat=0xA01234\r\nvalue=15\r\n[Other]\r\non=0\r\n";
        CHECK(SETON(t, "A", 1) == CHE_SET_WRITE && !strcmp(o, "[Cheat.A]\r\non=1\r\nkind=freeze\r\ntype=u16\r\nat=0xA01234\r\nvalue=15\r\n[Other]\r\non=0\r\n"), "inserted, CRLF (%s)", o);
        Reset();
        Parse(o, 0);
        CHECK(Find("A") && Find("A")->on == 1 && St("A") == CHE_OK, "the inserted line parses: A on");
        CHECK(SETON("[Cheat.A]\nkind=value\n", "A", 1) == CHE_SET_WRITE && !strcmp(o, "[Cheat.A]\non=1\nkind=value\n"), "inserted, LF (%s)", o);
        CHECK(SETON("x=1\r\n[Cheat.A]", "A", 1) == CHE_SET_WRITE && !strcmp(o, "x=1\r\n[Cheat.A]\r\non=1"), "a header that ends the file: the file's line ending, no final newline (%s)", o);
        CHECK(SETON("[Cheat.A]", "A", 1) == CHE_SET_WRITE && !strcmp(o, "[Cheat.A]\r\non=1"), "a one-line file: CRLF (%s)", o);
        CHECK(SETON("x=1\n[Cheat.A]\r", "A", 1) == CHE_SET_WRITE && !strcmp(o, "x=1\n[Cheat.A]\r\non=1"), "a header ending in CR at the end: its CR + LF (%s)", o);
        CHECK(SETON("[Cheat.A]\nkind=value\n", "A", 0) == CHE_SET_SAME, "off with no on= line: already off");
        // a BOM is kept
        CHECK(SETON("\xEF\xBB\xBF[Cheat.A]\non=0\n", "A", 1) == CHE_SET_WRITE && !strcmp(o, "\xEF\xBB\xBF[Cheat.A]\non=1\n"), "the BOM kept");
        // refusals
        n = 0;
        CHECK(CheSetOnText("[Cheat.A]\non=0\n", 15, "A", 1, o, 14, &n) == CHE_SET_BIG && n == 0, "over cap: refused");
        CHECK(CheSetOnText("[Cheat.A]\non=0\n", 15, "A", 1, o, 15, &n) == CHE_SET_WRITE && n == 15, "exactly the room: written");
        CHECK(CheSetOnText("[Cheat.A]\n", 10, "A", 1, o, 14, &n) == CHE_SET_BIG, "an insert past cap: refused");
        CHECK(CheSetOnText("[Cheat.A]\0on=0\n", 15, "A", 1, o, sizeof o, &n) == CHE_SET_BAD, "a NUL byte: refused");
        CHECK(SETON("[Cheat.A b]\non=0\n", "A b", 1) == CHE_SET_BAD, "a name CheParse never accepts: refused");
        CHECK(SETON("[Cheat.A]\non=0\n", "", 1) == CHE_SET_BAD, "an empty name: refused");
#undef SETON
    }
    printf("cheats_sim_test: %d checks, %d failed\n", g_checks, g_fails);
    return g_fails ? 1 : 0;
}
