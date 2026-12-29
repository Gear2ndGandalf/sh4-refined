// playas_sim.h: v3.92 PASA: Play As, the pure half: the file playas.dat (interface 1), the load into memory, who holds a place, and
// what Playable Eileen's switch allows. No game address is read or written here. Host: playas.inc; test: test\playas_sim_test.c.
#ifndef PLAYAS_SIM_H
#define PLAYAS_SIM_H
#include <string.h>

// ---------------------------------------------------------------- the file
#define PA_MARK 0x41504853u        // 'SHPA'
#define PA_IFACE 1u
#define PA_HEAD 0x80u
#define PA_FILE_MAX 0x800000u
#define PA_MEM_MAX 0x400000u       // 147,092 bytes in the build of 2026-12-25
#define PA_FIX_MAX 0x40000u
#define PA_HOOK_MAX 256u
#define PA_KIND_MAX 48u
#define PA_LOOK_MAX 16u
#define PA_LIST_MAX 32u
#define PA_PLAY_MIN 0x120u         // the state struct of interface 1
#define PA_TEXT_LO 0x401000u       // the exe's code and what lies behind it (GOG v7)
#define PA_TEXT_HI 0x5B7000u
#define PA_IMAGE_HI 0x13DF000u
#define PA_EXE_CRC 0x46F68C95u     // .text on disk, 0x1B5294 bytes
#define PA_EXE_LEN 0x1B5294u
#define PA_ROOM_SITE 0x4F0CD3u     // Refined's own place: the call "does he leave the room"
#define PA_INPUT_SITE 0x534B2Eu    // the call of the input function: chained
#define PA_ROWS 14                 // rows of gPadButtons, 4 bytes each: pad, key, mouse, 0
#define PA_ABORT_STEPS 16          // the steps of PlayAbort, by the notes of build 2026122601 (the file itself does not say it): it goes on behind the one that faulted
#define PA_ABORT_CALLS (PA_ABORT_STEPS + 1)
static const unsigned char kPaMd5[16] = { 0x15, 0xa8, 0x55, 0x81, 0xec, 0xa3, 0xd0, 0x66, 0x40, 0x89, 0xc4, 0x40, 0xb0, 0xac, 0xad, 0xa1 };

enum { PAE_PLAY = 1, PAE_FRAME, PAE_RIDE, PAE_WALLPLACE, PAE_ANDREW, PAE_GONE, PAE_FILESLETGO, PAE_WALLMAN, PAE_STOOL, PAE_WHEELCHAIR, PAE_PWEAPON,
       PAE_PCURSE, PAE_PLIFT, PAE_FADE, PAE_PADBUTTONS, PAE_PADCELLS, PAE_ABORT, PAE_IDLE, PAE_N };
enum { PAH_CALL, PAH_JUMP, PAH_DATA };
enum { PAF_OK, PAF_SMALL, PAF_MARK, PAF_IFACE, PAF_SIZE, PAF_CRC, PAF_EXE, PAF_CODE, PAF_FIXES, PAF_ENTRIES, PAF_HOOKS, PAF_KINDS, PAF_TEXTS, PAF_N };
static const char *const kPaErr[PAF_N] = { "good", "too short to be one", "not a Play As file", "made for another interface number", "its size is not what it says",
    "damaged (the checksum differs)", "made for another exe", "its code part is not possible", "its list of addresses is not possible", "its list of entries is not possible",
    "its list of places is not possible", "its list of beings is not possible", "its texts are not possible" };

typedef struct PaFile {
    const unsigned char *b;
    unsigned n, build, codeOff, codeLen, mem, fixOff, fixN, entOff, entN, hookOff, hookN, kindOff, kindN, textOff, textN, playSize;
    unsigned at[PAE_N];            // block offset of an entry, by id
} PaFile;
typedef struct PaHook { unsigned site, target, chain; int group, how, len; unsigned char stock[8]; } PaHook;
typedef struct PaKind { int kind, looks, attacks, ways, bones, endMs; unsigned flags, worlds, lookOff, attackOff, wayOff; unsigned char play[4], make[4]; float camDist, camHeight; } PaKind;

static unsigned PaU32(const unsigned char *p) { return p[0] | (unsigned)p[1] << 8 | (unsigned)p[2] << 16 | (unsigned)p[3] << 24; }
static unsigned PaU16(const unsigned char *p) { return p[0] | (unsigned)p[1] << 8; }
static unsigned PaCrc(const unsigned char *p, unsigned n)  // zlib's
{
    static unsigned t[256];
    unsigned c, i, k;
    if (!t[1])
        for (i = 256; i-- > 0; t[i] = c)  // (t[1] last but one: a half-made table is never taken for a whole one)
            for (c = i, k = 0; k < 8; ++k) c = c >> 1 ^ (0xEDB88320u & (0u - (c & 1u)));
    for (c = ~0u, i = 0; i < n; ++i) c = c >> 8 ^ t[(c ^ p[i]) & 0xFF];
    return ~c;
}
static int PaSpan(unsigned off, unsigned count, unsigned size, unsigned max, unsigned n)  // count things of `size` bytes at off lie behind the header and inside the file
{
    return count <= max && off >= PA_HEAD && off <= n && !(off & 3) && count * size <= n - off;  // (max * size stays far below 2^32)
}
static int PaMeets(unsigned a, unsigned an, unsigned b, unsigned bn) { return a < b + bn && b < a + an; }

static void PaHookAt(const PaFile *f, unsigned i, PaHook *h)
{
    const unsigned char *p = f->b + f->hookOff + 32 * i;
    h->site = PaU32(p), h->group = (int)PaU16(p + 4), h->how = p[6], h->len = p[7], h->target = PaU32(p + 8), h->chain = PaU32(p + 0x14);
    memcpy(h->stock, p + 0xC, 8);
}
static void PaKindRead(const PaFile *f, unsigned i, PaKind *k)
{
    const unsigned char *p = f->b + f->kindOff + 64 * i;
    k->kind = (int)PaU16(p), k->looks = (int)PaU16(p + 2), k->flags = PaU32(p + 4);
    memcpy(k->play, p + 8, 4), memcpy(k->make, p + 0xC, 4);
    k->bones = (int)PaU16(p + 0x10), k->endMs = (int)PaU16(p + 0x12);
    memcpy(&k->camDist, p + 0x14, 4), memcpy(&k->camHeight, p + 0x18, 4);
    k->lookOff = PaU32(p + 0x1C), k->attacks = p[0x20], k->ways = p[0x21], k->attackOff = PaU32(p + 0x24), k->wayOff = PaU32(p + 0x28), k->worlds = PaU32(p + 0x2C);
}
static const char *PaText(const PaFile *f, unsigned off) { return off < f->textN ? (const char *)f->b + f->textOff + off : ""; }
static const char *PaListText(const PaFile *f, unsigned listOff, unsigned stride, int count, int i)  // NULL = no such line
{
    return i < 0 || i >= count ? NULL : PaText(f, PaU32(f->b + listOff + stride * (unsigned)i));
}
// v3.92 PASB: a look without a name does not exist: it is never offered, its number stays free
static const char *PaLookText(const PaFile *f, const PaKind *k, int look)  // NULL = no such look
{
    const char *s = PaListText(f, k->lookOff, 4, k->looks, look);
    return s && s[0] ? s : NULL;
}
static int PaLookFirst(const PaFile *f, const PaKind *k)  // the first one there is, -1 = none
{
    int j;
    for (j = 0; j < k->looks; ++j)
        if (PaLookText(f, k, j)) return j;
    return -1;
}
static int PaGroupThere(const PaFile *f, int group)
{
    unsigned i;
    for (i = 0; i < f->hookN; ++i)
        if ((int)PaU16(f->b + f->hookOff + 32 * i + 4) == group) return 1;
    return 0;
}

static int PaHooksOk(const PaFile *f)
{
    unsigned i, j;
    int input = 0;
    for (i = 0; i < f->hookN; ++i) {
        PaHook h, o;
        PaHookAt(f, i, &h);
        if (h.group > 63 || h.group == 40 || h.how > PAH_DATA || PaU32(f->b + f->hookOff + 32 * i + 0x18) >= f->textN) return 0;
        if (h.how == PAH_DATA) {
            if (h.len != 4 || h.chain || h.site < PA_TEXT_HI || h.site > PA_IMAGE_HI - 4 || h.target >= f->mem) return 0;
        } else {
            if (h.len < 5 || h.len > 8 || h.site < PA_TEXT_LO || h.site > PA_TEXT_HI - 8 || h.target >= f->codeLen) return 0;
            if (h.chain && (h.how != PAH_CALL || h.len != 5 || h.stock[0] != 0xE8 || h.chain > f->mem - 4)) return 0;
        }
        if (PaMeets(h.site, h.len, PA_ROOM_SITE, 5) || PaMeets(h.site, h.len, 0x42490E, 12)) return 0;  // Refined's own places
        if (h.site == PA_INPUT_SITE) input = h.chain != 0 && h.group == 0;
        for (j = 0; j < i; ++j) {
            PaHookAt(f, j, &o);
            if (PaMeets(h.site, h.len, o.site, o.len)) return 0;
        }
    }
    return input;  // (interface 1 has the pointer for the input function: without it Playable Eileen's frame work would be cut off)
}
static int PaKindsOk(const PaFile *f)
{
    unsigned i, j;
    for (i = 0; i < f->kindN; ++i) {
        PaKind k, o;
        PaKindRead(f, i, &k);
        if (k.kind < 1 || k.kind > 31 || k.looks < 1 || k.looks > (int)PA_LOOK_MAX || !PaSpan(k.lookOff, k.looks, 4, PA_LOOK_MAX, f->n)) return 0;
        if (k.attacks && !PaSpan(k.attackOff, k.attacks, 8, PA_LIST_MAX, f->n)) return 0;
        if (k.ways && !PaSpan(k.wayOff, k.ways, 4, PA_LIST_MAX, f->n)) return 0;
        for (j = 0; j < 4; ++j) {
            if (k.play[j] != 0xFF && (!k.play[j] || !PaGroupThere(f, k.play[j]))) return 0;
            if (k.make[j] != 0xFF && (!k.make[j] || !PaGroupThere(f, k.make[j]))) return 0;
        }
        if (!(k.camDist > 0.0f && k.camDist < 10.0f && k.camHeight >= 0.0f && k.camHeight < 10.0f)) return 0;  // (a NaN fails too)
        for (j = 0; j < (unsigned)k.looks; ++j)
            if (PaU32(f->b + k.lookOff + 4 * j) >= f->textN) return 0;
        for (j = 0; j < (unsigned)k.ways; ++j)
            if (PaU32(f->b + k.wayOff + 4 * j) >= f->textN) return 0;
        for (j = 0; j < (unsigned)k.attacks; ++j) {
            const unsigned char *a = f->b + k.attackOff + 8 * j;
            if (PaU32(a) >= f->textN || a[4] >= PA_ROWS || (a[5] != 0xFF && a[5] >= PA_ROWS)) return 0;
        }
        for (j = 0; j < i; ++j) {
            PaKindRead(f, j, &o);
            if (o.kind == k.kind) return 0;
        }
    }
    return 1;
}
// b, n = the whole file; bits = PA_MEM_MAX / 8 bytes to work in. PAF_OK: every offset and count of *f has been checked
// The checksum leaves the header out: a count that lost some fixes or places would pass every other check. So each list must end (to the next 4) where
// something else begins. The memory size (+0x34) has no such second witness.
static int PaEndsWell(const PaFile *f, unsigned end)
{
    unsigned i;
    end = (end + 3) & ~3u;
    if (end >= f->n || end == f->fixOff || end == f->entOff || end == f->hookOff || end == f->kindOff || end == f->textOff) return 1;
    for (i = 0; i < f->kindN; ++i) {
        PaKind k;
        PaKindRead(f, i, &k);
        if (end == k.lookOff || end == k.attackOff || end == k.wayOff) return 1;
    }
    return 0;
}
static int PaFileRead(const unsigned char *b, unsigned n, unsigned char *bits, PaFile *f)
{
    static const unsigned char kData[PAE_N] = { 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 1, 1, 0, 0 };
    unsigned i;
    memset(f, 0, sizeof *f);
    if (n < PA_HEAD) return PAF_SMALL;
    if (PaU32(b) != PA_MARK) return PAF_MARK;
    if (PaU32(b + 4) != PA_IFACE) return PAF_IFACE;
    if (n > PA_FILE_MAX || PaU32(b + 8) != PA_HEAD || PaU32(b + 0xC) != n) return PAF_SIZE;
    if (PaU32(b + 0x64) != PaCrc(b, 0x64)) return PAF_CRC;  // v3.92 PASB: the header's own. v3.92 MAKE (F1): always: without it nothing vouches for the memory size
    if (PaU32(b + 0x10) != PaCrc(b + PA_HEAD, n - PA_HEAD)) return PAF_CRC;
    if (memcmp(b + 0x18, kPaMd5, 16) || PaU32(b + 0x28) != PA_EXE_CRC) return PAF_EXE;
    f->b = b, f->n = n, f->build = PaU32(b + 0x14);
    f->codeOff = PaU32(b + 0x2C), f->codeLen = PaU32(b + 0x30), f->mem = PaU32(b + 0x34);
    f->fixOff = PaU32(b + 0x38), f->fixN = PaU32(b + 0x3C), f->entOff = PaU32(b + 0x40), f->entN = PaU32(b + 0x44);
    f->hookOff = PaU32(b + 0x48), f->hookN = PaU32(b + 0x4C), f->kindOff = PaU32(b + 0x50), f->kindN = PaU32(b + 0x54);
    f->textOff = PaU32(b + 0x58), f->textN = PaU32(b + 0x5C), f->playSize = PaU32(b + 0x60);
    if (!f->codeLen || f->mem > PA_MEM_MAX || f->codeLen > f->mem || f->codeOff < PA_HEAD || f->codeOff > n || f->codeLen > n - f->codeOff) return PAF_CODE;
    if (!PaSpan(f->fixOff, f->fixN, 4, PA_FIX_MAX, n)) return PAF_FIXES;
    memset(bits, 0, (f->mem + 7) / 8);
    for (i = 0; i < f->fixN; ++i) {
        const unsigned e = PaU32(b + f->fixOff + 4 * i), off = e & 0x7FFFFFFFu;
        unsigned v, j;
        if (f->codeLen < 4 || off > f->codeLen - 4) return PAF_FIXES;
        for (j = off; j < off + 4; ++j) {  // no byte is mended twice
            if (bits[j >> 3] >> (j & 7) & 1) return PAF_FIXES;
            bits[j >> 3] |= (unsigned char)(1u << (j & 7));
        }
        v = PaU32(b + f->codeOff + off);
        if (e >> 31) v += off + 4;         // a distance: where it goes, from load address 0
        if (e >> 31 ? v < PA_TEXT_LO || v >= PA_TEXT_HI : v > f->mem) return PAF_FIXES;
    }
    if (!f->textN || f->textN > 0x10000 || f->textOff < PA_HEAD || f->textOff > n || f->textN > n - f->textOff || b[f->textOff + f->textN - 1]) return PAF_TEXTS;
    for (i = 0; i < f->textN; ++i)
        if (b[f->textOff + i] && (b[f->textOff + i] < 0x20 || b[f->textOff + i] > 0x7E)) return PAF_TEXTS;
    if (!PaSpan(f->entOff, f->entN, 16, 64, n)) return PAF_ENTRIES;
    for (i = 0; i < PAE_N; ++i) f->at[i] = ~0u;
    for (i = 0; i < f->entN; ++i) {
        const unsigned char *p = b + f->entOff + 16 * i;
        const unsigned id = PaU32(p), off = PaU32(p + 4), size = PaU32(p + 8);
        if (!id || id >= PAE_N) continue;  // (not one Refined knows: never used)
        if (f->at[id] != ~0u || (size != 0) != kData[id] || PaU32(p + 12) >= f->textN) return PAF_ENTRIES;
        if (size ? off > f->mem || size > f->mem - off || (off & 3) : off >= f->codeLen) return PAF_ENTRIES;
        if (id == PAE_PLAY && (size != f->playSize || size < PA_PLAY_MIN)) return PAF_ENTRIES;
        if (id == PAE_PADBUTTONS && size < 4 * PA_ROWS) return PAF_ENTRIES;
        if (id == PAE_PADCELLS && size < 4) return PAF_ENTRIES;
        f->at[id] = off;
    }
    for (i = 1; i < PAE_N; ++i)
        if (f->at[i] == ~0u) return PAF_ENTRIES;
    if (!PaSpan(f->hookOff, f->hookN, 32, PA_HOOK_MAX, n) || !PaHooksOk(f)) return PAF_HOOKS;
    if (f->kindN && (!PaSpan(f->kindOff, f->kindN, 64, PA_KIND_MAX, n) || !PaKindsOk(f))) return PAF_KINDS;  // (none: a good file, only nobody can be chosen yet)
    if (!PaEndsWell(f, f->codeOff + f->codeLen)) return PAF_CODE;
    if (!PaEndsWell(f, f->fixOff + 4 * f->fixN)) return PAF_FIXES;
    if (!PaEndsWell(f, f->entOff + 16 * f->entN)) return PAF_ENTRIES;
    if (!PaEndsWell(f, f->hookOff + 32 * f->hookN)) return PAF_HOOKS;
    return PAF_OK;
}
// the block into f->mem bytes at mem, mended for the address `base` (mem's own; the test loads for others too)
static void PaLoadInto(const PaFile *f, unsigned char *mem, unsigned base)
{
    unsigned i;
    memcpy(mem, f->b + f->codeOff, f->codeLen);
    memset(mem + f->codeLen, 0, f->mem - f->codeLen);
    for (i = 0; i < f->fixN; ++i) {
        const unsigned e = PaU32(f->b + f->fixOff + 4 * i), off = e & 0x7FFFFFFFu;
        const unsigned v = PaU32(mem + off) + (e >> 31 ? 0u - base : base);
        memcpy(mem + off, &v, 4);
    }
}
// the exe's .text raw data on disk; 1 = the exe the block was made for
static int PaExeOk(const unsigned char *e, unsigned n)
{
    unsigned pe, i, secs, at;
    if (n < 0x400 || e[0] != 'M' || e[1] != 'Z' || (pe = PaU32(e + 0x3C)) > n - 0x200 || PaU32(e + pe) != 0x4550) return 0;
    secs = PaU16(e + pe + 6), at = pe + 24 + PaU16(e + pe + 20);
    for (i = 0; i < secs && i < 32 && at <= n - 40; ++i, at += 40)
        if (!memcmp(e + at, ".text\0\0", 8)) {
            const unsigned size = PaU32(e + at + 16), off = PaU32(e + at + 20);
            return size == PA_EXE_LEN && off <= n && size <= n - off && PaCrc(e + off, size) == PA_EXE_CRC;
        }
    return 0;
}

// ---------------------------------------------------------------- v3.92 MAKE: a being made for the player
#define PA_FOES 20                  // enemies in a room, the being among them
#define PA_TRY_MS 8000u             // this long in one room without coming: not here
static int PaWorldOk(const PaKind *k, int stage) { return stage >= 0 && stage < 32 && (k->worlds >> stage & 1u) && stage != 1 && stage != 9 && stage != 10; }
static int PaBonesOk(int freeRec, int total, int need) { return total > 0 && freeRec - 400 - total / 10 >= need; }
#define PA_COMES " comes behind the next door."
static const char *PaComes(const char *name, const char *plain, char *out, size_t n)  // v3.92 MAKE: the heading while one is waited for; plain = when the name does not fit
{
    if (!name || !name[0] || strlen(name) + sizeof PA_COMES > n) return plain;
    strcpy_s(out, n, name), strcat_s(out, n, PA_COMES);
    return out;
}
static int PaPend(int rate) { return rate > 60 && rate <= 1000 ? 90 * rate / 60 : 90; }  // 1.5 s above 60, too; at 30 as the cheat table has it
// Andrew's group 30 while the Randomizer's own jumps stand at his create and update: only the six tests of his story flags
static int PaAndrewSix(unsigned va) { return va == 0x478758 || va == 0x47A3F1 || va == 0x47AB09 || va == 0x47AB39 || va == 0x47AFF5 || va == 0x47B124; }
static int PaSiteUse(const PaKind *k, int group, unsigned va, int made, int andrewOurs)  // 0 = not needed, 1 = to play it, 2 = to make it: for as long as it is in the room
{
    int j, use = group == 0;
    for (j = 0; j < 4; ++j) use |= k->play[j] != 0xFF && k->play[j] == group;
    if (use) return 1;
    for (j = 0; made && j < 4; ++j) use |= k->make[j] != 0xFF && k->make[j] == group;
    return use && !(group == 30 && andrewOurs && !PaAndrewSix(va)) ? 2 : 0;
}
static int PaMakeGroup(const PaKind *k, int group) { int j; for (j = 0; j < 4; ++j) if (k->make[j] != 0xFF && k->make[j] == group) return 1; return 0; }
static int PaMakerOf(int kind, int andrewOurs)  // the block's own entry that makes it, 0 = the game's from the row at 0x615348
{
    return kind == 2 ? PAE_STOOL : kind == 5 ? PAE_WALLMAN : kind == 6 ? PAE_WHEELCHAIR : kind == 14 && !andrewOurs ? PAE_ANDREW : 0;
}

// ---------------------------------------------------------------- who holds a place
enum { PAP_STOCK, PAP_HERS, PAP_SHUT, PAP_FOREIGN };  // the game's bytes | hers, may be borrowed | hers, may not | anybody else's
// stock = the bytes are the game's; branch = a call / jump into her dll; listed = her list names the place; pe = her dll is loaded;
// known = the place is in Refined's table of hers, open = and switched on there
static int PaPlaceOf(int stock, int branch, int listed, int pe, int known, int open)
{
    if (pe && known && !open) return PAP_SHUT;
    if (pe && listed && !known) return PAP_SHUT;  // (a new place of hers nobody spoke about, whatever stands there now)
    if (stock) return PAP_STOCK;
    return pe && listed && branch && known ? PAP_HERS : PAP_FOREIGN;
}

// ---------------------------------------------------------------- Playable Eileen
#define PA_HER_WAIT_MS 10000u
#define PA_HER_FIT_MS 30000u        // her reasons 4 and 5: a grab, a fit, a collapse, the floating attack: up to 21 s
#define PA_HER_LOCKED 12           // her reason 12: stage 9 room 2, neither On nor Off
typedef struct PaHer { int pe, on, api, status, why, want, who, taken, changing; } PaHer;  // changing = her outfit is being read or waits
enum { PAT_FREE, PAT_ASK, PAT_OLD, PAT_BUSY, PAT_LOCKED, PAT_CANNOT };
static int PaHerTake(const PaHer *h, int stage, int room)  // may a being be taken?
{
    if (!h->pe) return PAT_FREE;
    if (!h->on) return h->changing || (h->api && (h->want || h->status > 0)) ? PAT_BUSY : PAT_FREE;
    if (!h->api) return PAT_OLD;
    if (h->why == PA_HER_LOCKED || (stage == 9 && room == 2)) return PAT_LOCKED;
    if (h->status < 0) return PAT_CANNOT;
    return h->status > 0 || h->changing ? PAT_BUSY : PAT_ASK;
}
static int PaHerFit(const PaHer *h, int req) { return h->taken - req >= 0 && h->status == 2 && (h->why == 4 || h->why == 5); }
enum { PAW_WAIT, PAW_DONE, PAW_LOCKED, PAW_CANNOT, PAW_OTHER, PAW_LATE };
static int PaHerWait(const PaHer *h, int want, int req, unsigned waited)  // after RequestEnabled(want) gave the number req
{
    if (h->taken - req >= 0) {     // (before that the status is of an older wish)
        if ((h->on != 0) == want && (h->want != 0) == want && !h->status) return PAW_DONE;
        if ((h->who == 1 || h->who == 2) && (h->want != 0) != want) return PAW_OTHER;
        if (h->why == PA_HER_LOCKED && h->status) return PAW_LOCKED;
        if (h->status < 0) return PAW_CANNOT;
    }
    return waited >= (PaHerFit(h, req) ? PA_HER_FIT_MS : PA_HER_WAIT_MS) ? PAW_LATE : PAW_WAIT;
}

// ---------------------------------------------------------------- v3.104.0 PLAYASFIX
// F8: RB + B on the pad = back to yourself. The block itself takes B only while LB and RB are both down (its LB + RB + B), so Refined looks at the
// buttons the block has read (gPadCells +0x10, a bit for each row). At once when B goes down while RB is held; when B was down first (running), RB
// held with it for half a second. RB with A, X or Y is another wish (a wall, a room, the way of moving): then only a new press of B counts.
#define PA_PAIR_S 0.5f
enum { PAB_BIT_VERBS = 7, PAB_BIT_RB = 1 << 4, PAB_BIT_B = 1 << 7 };
typedef struct { int was, other, done; float held; } PaPair;
static int PaPairStep(PaPair *p, int raw, int live, float dt)  // 1 = once per pair
{
    const int went = raw & ~p->was, both = (raw & PAB_BIT_RB) && (raw & PAB_BIT_B);
    int r = 0;
    p->was = raw;
    if (!(raw & PAB_BIT_RB)) p->other = 0;
    if (!both) p->held = 0.0f, p->done = 0;
    if (!live) p->done = both, p->other = 1;  // (what is down now was not meant for the being)
    if (raw & PAB_BIT_VERBS) p->other = 1;
    if (!both || p->done) return 0;
    if (went & PAB_BIT_B) r = 1;
    else if (!p->other && dt > 0.0f) r = (p->held += dt) >= PA_PAIR_S;
    return p->done = r;
}
// F9: can the block take this being of the room now? As its drivers ask it (`ready`): 1 = yes, 0 = not yet, -1 = no. ai = task +0x410, state = work
// +0x3C, bits = the spawn bits, scene = story flag 0x130 (the dogs that wait for it), parts = its own block and its ghost's are there
static int PaReady(int kind, int ai, int state, int bits, int scene, int parts)
{
    const int low = bits & 0xF, up = state >= 1 && state <= 5;
    switch (kind) {
    case 2: return state == 0x10 ? -1 : ai != 0;
    case 3: return state == 0xB || state == 0xD || state == 0x10 ? -1 : ai != 0 && ai != 0xD && ai != 0xE;
    case 5: return low == 8 || state == 0xB || ai == 11 || ai == 18 ? -1 : 1;
    case 6: return low == 6 || ai == 5 || state == 0xB ? -1 : ai == 1;
    case 7: return state == 0xB || state == 0x10 || state == 0x11 || ai == 0x16 || ai == 0x17 ? -1 : up && ai > 2;
    case 8: return low == 6 || ai >= 13 ? -1 : ai < 11 && up;
    case 9: return state == 0xB || ai == 6 ? -1 : ai != 0;
    case 10: return (ai >= 0xF && ai <= 0x11) || state == 0xB || !parts || ((bits == 6 || bits == 7) && !scene) ? -1 : ai != 0 && ai != 3;
    case 11: return ai == 0x10 ? -1 : !(ai == 0 || (ai == 7 && state == 7) || ai == 8 || ai == 9 || ai == 0x11);
    case 12: return ai == 0x14 || (ai >= 0x15 && ai != 0x16) ? -1 : !(ai == 3 || ai == 5 || ai == 6 || (ai >= 0xC && ai <= 0xE));
    case 13: return !parts || state == 0xB || state == 0xF || state == 0x10 || state == 0x12 ? -1 : 1;
    case 14: return ai == 0x15 ? -1 : (ai >= 1 && ai <= 0xA) || ai == 0x14;
    case 16: return low == 7 || low == 8 ? -1 : (ai < 0xD && up) || ((ai == 0x10 || ai == 0x11) && state <= 5);
    }
    return up;
}
// F5: how high above Henry's feet the being's own feet are (y grows downwards; off = work +0x64, how far its place lies above them): what the shoulder
// camera goes up by. Andrew's place is his middle. over = it hangs from a ceiling: the camera's point stays below it
#define PA_LIFT_MAX 2500.0f
static float PaLift(int kind, float henryY, float y, float off, int over)
{
    float up = henryY - (y + off) - (kind == 14 ? 240.0f : 0.0f) - (over ? 80.0f : 0.0f);
    if (!(up == up) || up < 20.0f) return 0.0f;  // (on his floor, or below it)
    return up < PA_LIFT_MAX ? up : PA_LIFT_MAX;
}
// F3: it did not come into a room it was wished for: after so many of them the wish ends
#define PA_MISS_MAX 3
#endif
