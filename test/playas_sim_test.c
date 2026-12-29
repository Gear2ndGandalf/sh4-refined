// playas_sim_test.c: v3.92 PASA: src\playas_sim.h: the reader of playas.dat, the load at two addresses, who holds a place, Playable Eileen's answers.
// Every buffer ends right before a page that cannot be touched, so one byte read or written too far is a crash.
#define WIN32_LEAN_AND_MEAN
#define _CRT_SECURE_NO_WARNINGS
#include <math.h>
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include "../src/playas_sim.h"
static int g_bad, g_n;
#define T(c, ...) do { ++g_n; if (!(c) && ++g_bad < 40) printf("FAIL line %d: ", __LINE__), printf(__VA_ARGS__), printf("\n"); } while (0)
static unsigned char *Tail(unsigned n)  // n bytes that end at a forbidden page
{
    const unsigned pages = (n + 0xFFF) / 0x1000 + 1;
    unsigned char *p = (unsigned char *)VirtualAlloc(NULL, (pages + 1) * 0x1000, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE);
    DWORD old;
    if (!p || !VirtualProtect(p + pages * 0x1000, 0x1000, PAGE_NOACCESS, &old)) exit(3);
    return p + pages * 0x1000 - n;
}
static unsigned char *Whole(const char *path, unsigned *n)
{
    FILE *f = fopen(path, "rb");
    unsigned char *b;
    if (!f) printf("cannot read %s\n", path), exit(3);
    fseek(f, 0, SEEK_END), *n = (unsigned)ftell(f), fseek(f, 0, SEEK_SET);
    b = Tail(*n);
    if (fread(b, 1, *n, f) != *n) exit(3);
    fclose(f);
    return b;
}
static unsigned char *g_bits, *g_mem;
static unsigned g_memN;
static void Put(unsigned char *b, unsigned off, unsigned v) { memcpy(b + off, &v, 4); }
static void Mend(unsigned char *b, unsigned n) { Put(b, 0x10, PaCrc(b + 0x80, n - 0x80)), Put(b, 0x64, PaCrc(b, 0x64)); }  // v3.92 MAKE: + the header's own
static int Use(const unsigned char *b, unsigned n)  // read; when it is taken for good, everything a host could ask of it is asked
{
    PaFile f;
    const int r = PaFileRead(b, n, g_bits, &f);
    unsigned i, sum = 0;
    int j;
    PaHook h;
    PaKind k;
    if (r != PAF_OK) return r;
    if (f.mem <= g_memN) PaLoadInto(&f, g_mem + g_memN - f.mem, 0x12340000);
    for (i = 0; i < f.hookN; ++i) PaHookAt(&f, i, &h), sum += (unsigned)strlen(PaText(&f, PaU32(b + f.hookOff + 32 * i + 0x18)));
    for (i = 0; i < f.kindN; ++i) {
        PaKindRead(&f, i, &k);
        for (j = -1; j <= k.looks; ++j) { const char *s = PaListText(&f, k.lookOff, 4, k.looks, j); if (s) sum += (unsigned)strlen(s); }
        for (j = -1; j <= k.ways; ++j) { const char *s = PaListText(&f, k.wayOff, 4, k.ways, j); if (s) sum += (unsigned)strlen(s); }
        for (j = -1; j <= k.attacks; ++j) { const char *s = PaListText(&f, k.attackOff, 8, k.attacks, j); if (s) sum += (unsigned)strlen(s); }
    }
    return sum == 0xFFFFFFFF ? -1 : r;
}
static unsigned g_seed = 12345;
static unsigned Rnd(void) { return (g_seed = g_seed * 1664525 + 1013904223) >> 8; }

int main(int argc, char **argv)
{
    char p[300];
    unsigned n, n0, en, i, j, good = 0;
    unsigned char *b, *b0, *w, *exe;
    PaFile f;
    if (argc < 3) return 2;
    sprintf(p, "%s\\standin.dat", argv[1]), b = Whole(p, &n);
    sprintf(p, "%s\\standin0.dat", argv[1]), b0 = Whole(p, &n0);
    exe = Whole(argv[2], &en);
    g_bits = Tail(PA_MEM_MAX / 8), g_memN = 0x20000, g_mem = Tail(g_memN), w = Tail(n);
    // ---- the good files
    T(PaFileRead(b, n, g_bits, &f) == PAF_OK, "the stand-in is good (%d)", PaFileRead(b, n, g_bits, &f));
    T(f.kindN == 4 && f.hookN == 25 && f.at[PAE_IDLE] < f.codeLen && f.mem > f.codeLen, "its counts");
    T(!strcmp(PaText(&f, PaU32(f.b + f.entOff + 12)), "play"), "its texts");
    T(Use(b0, n0) == PAF_OK && (PaFileRead(b0, n0, g_bits, &f), f.kindN == 0), "a file without beings is good");
    PaFileRead(b, n, g_bits, &f);
    {   // two addresses
        const unsigned A = 0x10000000, B = 0x5A7B0000;
        unsigned char *x = Tail(f.mem), *y = Tail(f.mem), *t = (unsigned char *)calloc(1, f.mem);
        unsigned own = 0, game = 0, seen60 = 0;
        PaLoadInto(&f, x, A), PaLoadInto(&f, y, B);
        for (i = 0; i < f.fixN; ++i) {
            const unsigned e = PaU32(b + f.fixOff + 4 * i), o = e & 0x7FFFFFFF, vx = PaU32(x + o), vy = PaU32(y + o);
            memset(t + o, 1, 4);
            if (e >> 31) {
                const unsigned gx = vx + A + o + 4, gy = vy + B + o + 4;
                ++game, seen60 += gx == 0x45E760 || gx == 0x4F84A0;
                T(gx == gy && gx >= PA_TEXT_LO && gx < PA_TEXT_HI, "a way into the game hits the same place: %08X %08X", gx, gy);
            } else {
                ++own;
                T(vy - vx == B - A && vx >= A && vx <= A + f.mem, "an own address goes along: %08X %08X", vx, vy);
            }
        }
        for (i = 0; i < f.mem; ++i)
            if (!t[i] && (x[i] != y[i] || x[i] != (i < f.codeLen ? b[f.codeOff + i] : 0))) break;
        T(i == f.mem, "all other bytes are the file's, the rest is zero (differs at %X)", i);
        T(own > 20 && game == 2 && seen60 == 2, "own %u, game %u", own, game);
    }
    // ---- v3.92 PASB: the header's own checksum at 0x64: v3.92 MAKE (F1): 0 too is damaged; no byte of the header is free
    memcpy(w, b, n); Put(w, 0x64, 0); T(Use(w, n) == PAF_CRC, "0 at 0x64: refused");
    Put(w, 0x64, PaCrc(b, 0x64)); T(Use(w, n) == PAF_OK, "the right one: good (%d)", Use(w, n));
    Put(w, 0x64, PaCrc(b, 0x64) ^ 1); T(Use(w, n) == PAF_CRC, "a wrong one: damaged (%d)", Use(w, n));
    for (i = 0; i < 0x64; ++i) {
        memcpy(w, b, n), Put(w, 0x64, PaCrc(b, 0x64)), w[i] ^= 1 << (i % 8);
        T(Use(w, n) != PAF_OK, "header byte %X changed: refused", i);
    }
    {   // v3.92 MAKE: the heading
        char o[44];
        T(!strcmp(PaComes("Hummer", "plain", o, sizeof o), "Hummer comes behind the next door."), "%s", o);
        T(!strcmp(PaComes("ABCDEFGHIJKLMNO", "plain", o, sizeof o), "ABCDEFGHIJKLMNO comes behind the next door."), "15 letters fit: %s", o);
        T(!strcmp(PaComes("ABCDEFGHIJKLMNOP", "plain", o, sizeof o), "plain") && !strcmp(PaComes("", "plain", o, sizeof o), "plain") && !strcmp(PaComes(NULL, "plain", o, sizeof o), "plain"), "16 do not");
    }
    {   // a look without a name does not exist
        PaKind k;
        unsigned none = f.textN - 1;  // (the last byte of the texts is a 0)
        PaKindRead(&f, 0, &k), memcpy(w, b, n);
        T(k.looks == 2 && PaLookFirst(&f, &k) == 0 && PaLookText(&f, &k, 1) && !PaLookText(&f, &k, 2) && !PaLookText(&f, &k, -1), "two looks");
        Put(w, k.lookOff, none), Mend(w, n); T(PaFileRead(w, n, g_bits, &f) == PAF_OK && !PaLookText(&f, &k, 0) && PaLookFirst(&f, &k) == 1, "the first one has no name");
        Put(w, k.lookOff + 4, none), Mend(w, n); T(PaFileRead(w, n, g_bits, &f) == PAF_OK && PaLookFirst(&f, &k) == -1, "none has");
        PaFileRead(b, n, g_bits, &f);
    }
    // ---- damaged files
    for (i = 0; i < n; ++i) {  // cut off anywhere, header still the old one
        unsigned char *c;
        if (i > 0x200 && i % 97) continue;
        c = Tail(i), memcpy(c, b, i);
        T(Use(c, i) != PAF_OK, "cut to %u bytes", i);
        VirtualFree((void *)((ULONG_PTR)(c + i) - (((i + 0xFFF) / 0x1000 + 1) * 0x1000)), 0, MEM_RELEASE);
    }
    for (i = 0; i < n; ++i) {  // one bit anywhere: the reserved words may differ, nothing else
        if (i >= 0x68 && i < 0x80) continue;  // (behind the header's checksum: not read)
        memcpy(w, b, n), w[i] ^= 1 << (i % 8);
        j = (unsigned)Use(w, n);
        T(j != PAF_OK && (i < 0x80 || j == PAF_CRC), "bit at %X: %s", i, kPaErr[j]);
    }
#define BAD(off, v, want) do { memcpy(w, b, n), Put(w, (off), (v)), Mend(w, n), j = (unsigned)Use(w, n); T(j == (want), "%X = %X: %s, wanted %s", (unsigned)(off), (unsigned)(v), kPaErr[j], kPaErr[want]); } while (0)
    BAD(0, 0x41504854, PAF_MARK); BAD(4, 2, PAF_IFACE); BAD(4, 0, PAF_IFACE); BAD(8, 0x84, PAF_SIZE); BAD(0xC, n + 4, PAF_SIZE); BAD(0xC, n - 4, PAF_SIZE);
    BAD(0x18, 0, PAF_EXE); BAD(0x28, 0, PAF_EXE);
    BAD(0x2C, 0x7C, PAF_CODE); BAD(0x2C, n, PAF_CODE); BAD(0x2C, 0xFFFFFFF0, PAF_CODE); BAD(0x30, 0, PAF_CODE); BAD(0x30, 0xFFFFFFFF, PAF_CODE); BAD(0x30, f.mem + 4, PAF_CODE); BAD(0x34, 0xFFFFFFFF, PAF_CODE); BAD(0x34, f.codeLen - 4, PAF_CODE);
    for (i = 0; i < 4; ++i) {
        static const unsigned kErr[4] = { PAF_FIXES, PAF_ENTRIES, PAF_HOOKS, PAF_KINDS };
        BAD(0x38 + 8 * i, 0, kErr[i]); BAD(0x38 + 8 * i, 0x7E, kErr[i]); BAD(0x38 + 8 * i, n + 4, kErr[i]); BAD(0x38 + 8 * i, 0xFFFFFFFC, kErr[i]); BAD(0x38 + 8 * i, PaU32(b + 0x38 + 8 * i) + 1, kErr[i]);
        BAD(0x3C + 8 * i, 0xFFFFFFFF, kErr[i]); BAD(0x3C + 8 * i, 0x08000000, kErr[i]); BAD(0x3C + 8 * i, 0x10000000, kErr[i]);
    }
    BAD(0x3C, f.fixN - 1, PAF_FIXES); BAD(0x4C, f.hookN - 1, PAF_HOOKS); BAD(0x30, f.codeLen - 4, PAF_FIXES);  // a list cut short (the code: its last address stands outside)
    BAD(0x44, 17, PAF_ENTRIES); BAD(0x4C, 0, PAF_HOOKS);
    BAD(0x58, 0, PAF_TEXTS); BAD(0x58, 0xFFFFFFFF, PAF_TEXTS); BAD(0x5C, 0, PAF_TEXTS); BAD(0x5C, 0xFFFFFFFF, PAF_TEXTS); BAD(0x5C, f.textN - 1, PAF_TEXTS); BAD(f.textOff, 0x07070700, PAF_TEXTS);
    BAD(0x60, 0x11C, PAF_ENTRIES);
    BAD(f.fixOff, f.codeLen - 3, PAF_FIXES); BAD(f.fixOff, 0x7FFFFFFF, PAF_FIXES); BAD(f.fixOff, 0xFFFFFFFF, PAF_FIXES); BAD(f.fixOff + 4, PaU32(b + f.fixOff), PAF_FIXES); BAD(f.fixOff + 4, PaU32(b + f.fixOff) + 2, PAF_FIXES);
    BAD(f.codeOff + (PaU32(b + f.fixOff) & 0x7FFFFFFF), 0x00800000, PAF_FIXES);
    BAD(f.entOff + 16, 1, PAF_ENTRIES); BAD(f.entOff + 4, f.mem - 0x100, PAF_ENTRIES); BAD(f.entOff + 4, 0xFFFFFFF0, PAF_ENTRIES); BAD(f.entOff + 8, 0, PAF_ENTRIES); BAD(f.entOff + 20, f.codeLen, PAF_ENTRIES); BAD(f.entOff + 24, 4, PAF_ENTRIES); BAD(f.entOff + 12, f.textN, PAF_ENTRIES);
    BAD(f.entOff + 14 * 16 + 8, 42, PAF_ENTRIES);  // gPadButtons with rows of 3
    {
        const unsigned h = f.hookOff, d = f.hookOff + 20 * 32;  // the first place; the first data place (group 3)
        unsigned in;
        for (in = 0; PaU32(b + h + 32 * in) != PA_INPUT_SITE; ++in) {}
        BAD(h, 0x400FFF, PAF_HOOKS); BAD(h, 0x5B7000, PAF_HOOKS); BAD(h, 0xFFFFFFFF, PAF_HOOKS); BAD(h, PA_ROOM_SITE, PAF_HOOKS); BAD(h, PA_ROOM_SITE - 4, PAF_HOOKS); BAD(h, 0x42490E, PAF_HOOKS); BAD(h, 0x424919, PAF_HOOKS);
        BAD(h, PaU32(b + h + 32), PAF_HOOKS); BAD(h, PaU32(b + h + 32) + 6, PAF_HOOKS); BAD(h, PaU32(b + h + 32) - 4, PAF_HOOKS);  // two that overlap
        BAD(h + 4, 0x05010028, PAF_HOOKS); BAD(h + 4, 0x05010040, PAF_HOOKS); BAD(h + 4, 0x05030000, PAF_HOOKS); BAD(h + 4, 0x04010000, PAF_HOOKS); BAD(h + 4, 0x09010000, PAF_HOOKS);
        BAD(h + 8, f.codeLen, PAF_HOOKS); BAD(h + 0x14, 0x100, PAF_HOOKS); BAD(h + 0x18, f.textN, PAF_HOOKS);
        BAD(d, 0x5B6FFF, PAF_HOOKS); BAD(d, 0x13DEFFE, PAF_HOOKS); BAD(d + 4, 0x05020003, PAF_HOOKS);
        BAD(h + 32 * in + 0x14, 0, PAF_HOOKS); BAD(h + 32 * in + 0x14, f.mem - 3, PAF_HOOKS); BAD(h + 32 * in + 0x14, 0xFFFFFFFE, PAF_HOOKS);
    }
    {
        const unsigned k = f.kindOff;
        BAD(k, 0x00020000, PAF_KINDS); BAD(k, 0x00020020, PAF_KINDS); BAD(k, 0x0000000A, PAF_KINDS); BAD(k, 0x0011000A, PAF_KINDS); BAD(k + 64, 0x0001000A, PAF_KINDS);
        BAD(k + 8, 0xFFFFFF07, PAF_KINDS); BAD(k + 8, 0xFFFFFF00, PAF_KINDS); BAD(k + 0xC, 0x1EFFFFFF, PAF_KINDS); BAD(k + 0x14, 0x7FC00000, PAF_KINDS); BAD(k + 0x18, 0xBF800000, PAF_KINDS);
        BAD(k + 0x1C, n, PAF_KINDS); BAD(k + 0x1C, 0xFFFFFFFC, PAF_KINDS); BAD(k + 0x24, n - 4, PAF_KINDS); BAD(k + 0x28, 0x10, PAF_KINDS); BAD(k + 0x20, 0x0000FFFF, PAF_KINDS);
        BAD(PaU32(b + k + 0x1C), f.textN, PAF_KINDS); BAD(PaU32(b + k + 0x24) + 4, 0x0000FF0E, PAF_KINDS); BAD(PaU32(b + k + 0x24) + 4, 0x00000E00, PAF_KINDS); BAD(PaU32(b + k + 0x28), 0xFFFFFFFF, PAF_KINDS);
    }
    for (i = 0; i < 120000; ++i) {  // any words changed, the checksum right again: refused or harmless, never a step outside
        const int many = 1 + (int)(Rnd() % 3);
        memcpy(w, b, n);
        for (j = 0; j < (unsigned)many; ++j) {
            static const unsigned kWild[8] = { 0, 1, 0xFFFFFFFF, 0x7FFFFFFF, 0x80000000, 0xFFFFFFFC, 0x10000, 0x40000000 };
            const unsigned where = Rnd() % 4 == 0 ? 0x2C + 4 * (Rnd() % 14) : f.fixOff + (Rnd() % (n - f.fixOff - 4));
            Put(w, where, Rnd() % 3 ? kWild[Rnd() % 8] : PaU32(w + where) + Rnd() % 64 - 32);
        }
        Mend(w, n);
        good += Use(w, n) == PAF_OK;
    }
    T(good > 0 && good < 120000, "of 120000 changed files %u were still possible ones", good);
    // ---- the exe on disk
    T(PaExeOk(exe, en), "the GOG v7 exe is the one");
    exe[0x200 + 0x1000] ^= 1; T(!PaExeOk(exe, en), "one bit of its code"); exe[0x200 + 0x1000] ^= 1;
    { const unsigned pe = PaU32(exe + 0x3C); exe[pe + 22] ^= 0x20; T(PaExeOk(exe, en), "the 4 GB flag alone changes nothing"); exe[pe + 22] ^= 0x20; }
    T(!PaExeOk(exe, 0x300) && !PaExeOk(exe, 0x100000) && !PaExeOk(b, n), "a cut exe, another file");
    // ---- who holds a place
    for (i = 0; i < 64; ++i) {
        const int st = i & 1, br = i >> 1 & 1, li = i >> 2 & 1, pe = i >> 3 & 1, kn = i >> 4 & 1, op = i >> 5 & 1, r = PaPlaceOf(st, br, li, pe, kn, op);
        if (!pe) T(r == (st ? PAP_STOCK : PAP_FOREIGN), "without her only the bytes count (%u)", i);
        else if (kn && !op) T(r == PAP_SHUT, "taken off the list: hers whatever stands there (%u)", i);
        else if (li && !kn) T(r == PAP_SHUT, "a new place of hers (%u)", i);
        else T(r == (st ? PAP_STOCK : li && br && kn ? PAP_HERS : PAP_FOREIGN), "place %u: %d", i, r);
    }
    // ---- her answers
    {
        PaHer h, z;
        memset(&z, 0, sizeof z);
        T(PaHerTake(&z, 3, 1) == PAT_FREE, "not there");
        h = z, h.pe = 1; T(PaHerTake(&h, 3, 1) == PAT_FREE, "old, Off");
        h.changing = 1; T(PaHerTake(&h, 3, 1) == PAT_BUSY, "her outfit is being read");
        h = z, h.pe = h.on = 1; T(PaHerTake(&h, 3, 1) == PAT_OLD, "old, On: grey only");
        h.api = 1, h.want = 1; T(PaHerTake(&h, 3, 1) == PAT_ASK, "new, On");
        T(PaHerTake(&h, 9, 2) == PAT_LOCKED && PaHerTake(&h, 9, 1) == PAT_ASK, "the last boss room");
        h.why = 12; T(PaHerTake(&h, 3, 1) == PAT_LOCKED, "her own word for it");
        h.why = 11, h.status = -1; T(PaHerTake(&h, 3, 1) == PAT_CANNOT, "no bank of Henry's");
        h = z, h.pe = h.api = 1, h.want = 1; T(PaHerTake(&h, 3, 1) == PAT_BUSY, "Off, but she is coming");
        h = z, h.pe = h.api = h.on = h.want = 1, h.taken = 4, h.why = 12, h.status = 2;
        T(PaHerWait(&h, 0, 5, 0) == PAW_WAIT, "the status of an older wish does not count");
        h.taken = 5, h.want = 0; T(PaHerWait(&h, 0, 5, 0) == PAW_LOCKED, "locked: at once, not after 10 s");
        for (i = 0; i < 12; ++i) {
            const unsigned lim = i == 4 || i == 5 ? 30000 : 10000;
            h.why = (int)i;
            T(i == 12 || (PaHerWait(&h, 0, 5, lim - 1) == PAW_WAIT && PaHerWait(&h, 0, 5, lim) == PAW_LATE), "why %u: %u ms", i, lim);
        }
        h.why = 11, h.status = -1; T(PaHerWait(&h, 0, 5, 0) == PAW_CANNOT, "status -1: at once");
        h.why = h.status = 0, h.on = 0; T(PaHerWait(&h, 0, 5, 99999) == PAW_DONE, "done");
        h.on = h.want = 1, h.who = 2, h.taken = 6; T(PaHerWait(&h, 0, 5, 0) == PAW_OTHER, "her page chose again: that wins");
    }
    {   // v3.104.0 PLAYASFIX (F8): RB + B
        PaPair p = { 0 }; int n, k; const int RB = 16, B = 128, A = 1, X = 2, LB = 8;
        T(!PaPairStep(&p, RB, 1, .016f) && PaPairStep(&p, RB | B, 1, .016f) == 1, "RB, then B: at once");
        for (n = k = 0; k < 300; ++k) n += PaPairStep(&p, RB | B, 1, .016f); T(!n, "held on: once only (%d)", n);
        T(!PaPairStep(&p, 0, 1, .016f) && !PaPairStep(&p, B, 1, .016f), "B alone runs");
        for (n = k = 0; k < 600; ++k) n += PaPairStep(&p, B, 1, .016f); T(!n, "however long");
        for (n = k = 0; k < 30 && !n; ++k) n += PaPairStep(&p, RB | B, 1, .016f); T(n == 0, "running, RB comes: not yet (%d)", k);
        for (; k < 60 && !n; ++k) n += PaPairStep(&p, RB | B, 1, .016f); T(n == 1 && k <= 33, "but after half a second: %d", k);
        PaPairStep(&p, B, 1, .016f); PaPairStep(&p, RB | B, 1, .016f);
        for (n = k = 0; k < 300; ++k) n += PaPairStep(&p, RB | B | (k > 5 && k < 12 ? X : 0), 1, .016f); T(!n, "running, RB + X: the way of moving, nothing else");
        T(!PaPairStep(&p, RB, 1, .016f) && PaPairStep(&p, RB | B, 1, .016f) == 1, "B let go and pressed anew: at once, also after X");
        PaPairStep(&p, 0, 1, .016f); PaPairStep(&p, RB | A, 1, .016f); PaPairStep(&p, RB, 1, .016f); T(PaPairStep(&p, RB | B, 1, .016f) == 1, "after RB + A");
        PaPairStep(&p, 0, 1, .016f); PaPairStep(&p, LB | RB, 1, .016f); T(PaPairStep(&p, LB | RB | B, 1, .016f) == 1, "LB + RB + B, the block's own");
        PaPairStep(&p, 0, 1, .016f); PaPairStep(&p, RB | B, 0, .016f); for (n = k = 0; k < 300; ++k) n += PaPairStep(&p, RB | B, 1, .016f); T(!n, "pressed in a menu: not after it");
        PaPairStep(&p, RB, 1, .016f); T(PaPairStep(&p, RB | B, 1, .016f) == 1, "but the next one");
    }
    {   // F9: who can be taken now
        T(PaReady(11, 7, 7, 0, 0, 1) == 0 && PaReady(11, 1, 1, 0, 0, 1) == 1 && PaReady(11, 0x10, 1, 0, 0, 1) == -1 && PaReady(11, 0, 1, 0, 0, 1) == 0, "kind 11");
        T(PaReady(12, 0x15, 1, 0, 0, 1) == -1 && PaReady(12, 0x16, 1, 7, 0, 1) == 1 && PaReady(12, 3, 1, 0, 0, 1) == 0, "kind 12");
        T(PaReady(13, 1, 1, 0, 0, 0) == -1 && PaReady(13, 1, 0x12, 0, 0, 1) == -1 && PaReady(13, 1, 2, 0, 0, 1) == 1, "kind 13");
        T(PaReady(10, 5, 1, 6, 0, 1) == -1 && PaReady(10, 5, 1, 6, 1, 1) == 1 && PaReady(10, 0, 1, 0, 0, 1) == 0, "kind 10");
        T(PaReady(15, 9, 6, 0, 0, 1) == 0 && PaReady(17, 9, 5, 0, 0, 1) == 1 && PaReady(2, 0, 1, 0, 0, 1) == 0 && PaReady(2, 0, 0x10, 0, 0, 1) == -1, "the others");
    }
    {   // F5: how high the camera goes
        T(PaLift(3, 0, -456, 20, 0) == 436 && PaLift(10, 100, 10, 90, 0) == 0 && PaLift(11, 0, -212, 200, 0) == 0, "Hummer in the air; a dog and a ghost on the floor");
        T(PaLift(14, 0, -240, 0, 0) == 0 && PaLift(14, 0, -640, 0, 0) == 400, "Andrew's middle"); T(PaLift(9, 0, -500, 24, 1) == 396 && PaLift(2, 0, 100, 60, 0) == 0, "from the ceiling, below the floor");
        T(PaLift(3, sqrtf(-1.0f), 0, 0, 0) == 0 && PaLift(3, 0, -1e9f, 0, 0) == PA_LIFT_MAX, "never wild");
    }
    printf("%s: %d checks, %d bad (%u of 120000 changed files were possible ones)\n", g_bad ? "FAIL" : "OK", g_n, g_bad, good);
    return g_bad != 0;
}
