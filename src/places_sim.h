// v3.105.0 PLACES: the pure rules of a pack's place list (src\places.inc; test\places_sim_test.c)
// The file is SH4 Unreal's patch.txt (SH4Unreal book/cpp/mods.cpp, trials/T5_hands/CONTRACT_S2B.md "patch.txt"):
//   sh4patch 1
//   exe <size, decimal> <fnv1a64 of the exe file, 16 hex digits>
//   # anything                                     (between exe and end, any number)
//   <address, 8 hex> <length, hex> <new bytes> <old bytes>     addresses ascending, none twice
//   end <number of the lines before it> <fnv1a64 of everything before it>
// Lines end with one line feed, nothing follows the end line. The file is foreign: every number is checked, and one bad
// line refuses all of it. It may write only the numbers behind command 8 (place: x y z) and command 9 (turn) of the room
// scripts (0x52C4C0 / 0x52CA00 / 0x52C530's rules: a word tag | count << 16, then the arguments; F0F0F0F0 ends a stage).
#ifndef PLACES_SIM_H
#define PLACES_SIM_H
#include <string.h>
#define PLC_LO 0x00655420u            // the room scripts (.data): stage 0's start ..
#define PLC_HI 0x00694B78u            // .. behind the last one
#define PLC_WORDS ((int)((PLC_HI - PLC_LO) / 4u))
#define PLC_STARTS 26                 // 0x6553A4[13] and 0x6553D8[13]
#define PLC_FILE_MAX (2u << 20)       // bytes of a file
#define PLC_LINE_MAX 40000            // lines of a file
#define PLC_PLACE_MAX 100000.0f       // a place: the game's world
#define PLC_TURN_MAX 100.0f           // a turn, in radians
#define PLC_OBJ_MAX 16384
typedef unsigned long long PlcU64;

enum { PLC_OK, PLC_BIG, PLC_HEAD, PLC_EXELINE, PLC_EXE, PLC_CUT, PLC_ZERO, PLC_LINES, PLC_BEHIND, PLC_ENDLINE, PLC_COUNT, PLC_SUM, PLC_FORM,
       PLC_ORDER, PLC_FIELD, PLC_TAKEN, PLC_OLD, PLC_NUMBER, PLC_FAR, PLC_ROOM, PLC_N };
static const char *const kPlcWhy[PLC_N] = {
    "", "the file is over 2 MB", "it does not begin with \"sh4patch 1\"", "the line with the size and the mark of the exe cannot be read",
    "it was made for another exe", "the file is cut short", "there is a zero byte in it", "it has over 40000 lines",
    "there is something behind the end line", "the end line cannot be read", "the end line names another number of lines",
    "the end line's sum does not fit: the file was changed after it was written, or is damaged",
    "this is no change (address, length, new bytes, old bytes)", "the address is not behind the line before",
    "this is no place and no turn of a room's table", "another file has changed this place already",
    "the old bytes do not stand there (another mod?)", "the new number is not finite", "the new number lies outside the game's world",
    "too many numbers" };

static PlcU64 PlcFnv(PlcU64 h, const unsigned char *b, unsigned n)
{
    while (n--) h = (h ^ *b++) * 0x100000001B3ull;
    return h;
}
#define PLC_FNV0 0xCBF29CE484222325ull

// ---------------------------------------------------------------- which words are a place or a turn, and whose
typedef struct {
    unsigned short f[(PLC_HI - PLC_LO) / 4u];  // 0 = neither, else object << 2 | 2 (in force) | 1 (a turn)
    unsigned char held[PLC_OBJ_MAX];           // 1 = a number of this object is in force
    int objects, places, turns;
} PlcMap;
// mem = the bytes at PLC_LO. 1 = every script was walked to its end
static int PlcMapMake(PlcMap *m, const unsigned char *mem, const unsigned *start, int nStart)
{
    int s, k;
    memset(m, 0, sizeof *m);
    for (s = 0; s < nStart; ++s) {
        unsigned i, w;
        for (k = 0; k < s && start[k] != start[s]; ++k) {}
        if (k < s) continue;  // (a script both halves share)
        if (start[s] < PLC_LO || start[s] >= PLC_HI || (start[s] & 3u)) return 0;
        for (i = (start[s] - PLC_LO) / 4u;; i += (w >> 16) + 1u) {
            if (i >= (unsigned)PLC_WORDS) return 0;  // (no end)
            memcpy(&w, mem + 4u * i, 4);
            if (w == 0xF0F0F0F0u) break;
            if (i + (w >> 16) >= (unsigned)PLC_WORDS) return 0;
            if ((w & 0xFFFFu) <= 1u && ++m->objects >= PLC_OBJ_MAX) return 0;  // a room begins (0) or its next object (1)
            if (w == 0x00040008u) {
                for (k = 1; k <= 3; ++k) m->f[i + k] = (unsigned short)(m->objects << 2);  // (the fourth word, 1.0, is read by nobody)
                ++m->places;
            } else if (w == 0x00010009u) {
                m->f[i + 1] = (unsigned short)(m->objects << 2 | 1);
                ++m->turns;
            }
        }
    }
    return m->places > 0;
}
static int PlcField(const PlcMap *m, unsigned va)  // PlcMap.f of the word at va, 0 = none
{
    return va < PLC_LO || va >= PLC_HI || (va & 3u) ? 0 : m->f[(va - PLC_LO) / 4u];
}
static int PlcMapHeld(const PlcMap *m, unsigned va)  // the object whose place stands at va has a number of a pack in force
{
    const int f = PlcField(m, va);
    return f && m->held[f >> 2];
}

// ---------------------------------------------------------------- a file
typedef struct { unsigned va, was, now; int line; } PlcWord;
typedef struct { int why, line, n, things; unsigned at; } PlcResult;  // why PLC_*; n = numbers changed
typedef struct { const unsigned char *b; unsigned i, end; } PlcCur;
static int PlcHex(PlcCur *c, int lo, int hi, PlcU64 *v)  // lo..hi hex digits
{
    int n = 0;
    for (*v = 0; c->i < c->end && n < hi; ++c->i, ++n) {
        const int x = c->b[c->i], d = x >= '0' && x <= '9' ? x - '0' : x >= 'A' && x <= 'F' ? x - 'A' + 10 : x >= 'a' && x <= 'f' ? x - 'a' + 10 : -1;
        if (d < 0) break;
        *v = *v << 4 | (unsigned)d;
    }
    return n >= lo;
}
static int PlcDec(PlcCur *c, unsigned *v)
{
    int n = 0;
    for (*v = 0; c->i < c->end && n < 9 && c->b[c->i] >= '0' && c->b[c->i] <= '9'; ++c->i, ++n) *v = *v * 10u + (c->b[c->i] - '0');
    return n > 0;
}
static int PlcIs(PlcCur *c, const char *s)
{
    const unsigned n = (unsigned)strlen(s);
    if (c->end - c->i < n || memcmp(c->b + c->i, s, n)) return 0;
    c->i += n;
    return 1;
}
static int PlcNo(PlcResult *r, int why, int line, unsigned at) { return r->why = why, r->line = line, r->at = at, r->n = 0, 0; }
// The whole file judged against the exe (size, mark), the memory at PLC_LO and the map. Nothing is written. 1 = good:
// w[0 .. r->n) = the words to write, in address order. cap = room in w
static int PlcParse(const unsigned char *b, unsigned len, unsigned exeSize, PlcU64 exeMark, const unsigned char *mem, const PlcMap *m,
                    PlcWord *w, int cap, PlcResult *r)
{
    unsigned i, size, count, last = 0, first = 0;
    int line = 0, end = 0, pass, n = 0, k, obj = 0;
    PlcU64 v, sum;
    memset(r, 0, sizeof *r);
    if (len > PLC_FILE_MAX) return PlcNo(r, PLC_BIG, 0, 0);
    if (len < 11 || memcmp(b, "sh4patch 1\n", 11)) return PlcNo(r, PLC_HEAD, 1, 0);
    if (memchr(b, 0, len)) return PlcNo(r, PLC_ZERO, 0, 0);
    for (pass = 0; pass < 2; ++pass)  // 0: the frame (head, exe, end line); 1: the changes
        for (i = 0, line = 0; i < len; i = first) {
            PlcCur c;
            const unsigned char *q = (const unsigned char *)memchr(b + i, '\n', len - i);
            ++line;
            if (!q) return PlcNo(r, PLC_CUT, line, 0);
            c.b = b, c.i = i, c.end = (unsigned)(q - b), first = c.end + 1u;
            if (!pass) {
                if (line > PLC_LINE_MAX) return PlcNo(r, PLC_LINES, line, 0);
                if (end) return PlcNo(r, PLC_BEHIND, line, 0);
                if (line == 2) {
                    if (!PlcIs(&c, "exe ") || !PlcDec(&c, &size) || !PlcIs(&c, " ") || !PlcHex(&c, 16, 16, &v) || c.i != c.end)
                        return PlcNo(r, PLC_EXELINE, line, 0);
                    if (size != exeSize || v != exeMark) return PlcNo(r, PLC_EXE, line, 0);
                } else if (line > 2 && PlcIs(&c, "end")) {
                    if (!PlcIs(&c, " ") || !PlcDec(&c, &count) || !PlcIs(&c, " ") || !PlcHex(&c, 16, 16, &sum) || c.i != c.end)
                        return PlcNo(r, PLC_ENDLINE, line, 0);
                    if (count != (unsigned)line - 1u) return PlcNo(r, PLC_COUNT, line, 0);
                    if (sum != PlcFnv(PLC_FNV0, b, i)) return PlcNo(r, PLC_SUM, line, 0);
                    end = 1;
                }
            } else if (line > 2 && b[i] != '#' && first < len) {
                PlcU64 at, l, x;
                PlcCur o;
                unsigned a;
                if (!PlcHex(&c, 8, 8, &at) || !PlcIs(&c, " ") || !PlcHex(&c, 1, 4, &l) || !PlcIs(&c, " ") || l < 1 || l > 0x1000 ||
                    c.end - c.i != 4u * (unsigned)l + 1u || b[c.i + 2u * (unsigned)l] != ' ')
                    return PlcNo(r, PLC_FORM, line, 0);
                a = (unsigned)at;
                if (a < last) return PlcNo(r, PLC_ORDER, line, a);
                o = c, o.i += 2u * (unsigned)l + 1u;
                for (k = 0; k < (int)l; ++k, ++a) {
                    const unsigned word = a & ~3u;
                    if (!n || w[n - 1].va != word) {
                        const int f = a >= PLC_LO && a < PLC_HI ? PlcField(m, word) : 0;
                        if (!f) return PlcNo(r, PLC_FIELD, line, a);
                        if (f & 2) return PlcNo(r, PLC_TAKEN, line, a);
                        if (n >= cap) return PlcNo(r, PLC_ROOM, line, a);
                        w[n].va = word, w[n].line = line;
                        memcpy(&w[n].was, mem + (word - PLC_LO), 4);
                        w[n].now = w[n].was, ++n;
                    }
                    if (!PlcHex(&c, 2, 2, &v) || !PlcHex(&o, 2, 2, &x)) return PlcNo(r, PLC_FORM, line, a);
                    if (mem[a - PLC_LO] != (unsigned char)x) return PlcNo(r, PLC_OLD, line, a);
                    ((unsigned char *)&w[n - 1].now)[a & 3u] = (unsigned char)v;
                }
                last = a;
            }
            if (first >= len && !end) return PlcNo(r, PLC_CUT, line, 0);  // (pass 0's last line is no end line)
        }
    for (k = 0; k < n; ++k) {
        const int f = PlcField(m, w[k].va);
        const float lim = f & 1 ? PLC_TURN_MAX : PLC_PLACE_MAX;
        float x;
        if ((w[k].now >> 23 & 0xFFu) == 0xFFu) return PlcNo(r, PLC_NUMBER, w[k].line, w[k].va);
        memcpy(&x, &w[k].now, 4);
        if (!(x >= -lim && x <= lim)) return PlcNo(r, PLC_FAR, w[k].line, w[k].va);
        if (f >> 2 != obj) obj = f >> 2, ++r->things;
    }
    r->n = n;
    return 1;
}

// ---------------------------------------------------------------- write and take back (w: checked by PlcParse just before)
static void PlcWrite(unsigned char *mem, PlcMap *m, const PlcWord *w, int n)
{
    int i;
    for (i = 0; i < n; ++i) {
        const unsigned k = (w[i].va - PLC_LO) / 4u;
        *(volatile unsigned *)(mem + 4u * k) = w[i].now;
        m->f[k] |= 2, m->held[m->f[k] >> 2] = 1;
    }
}
static int PlcBack(unsigned char *mem, const PlcWord *w, int n)  // the last first; returns how many are another writer's now (left)
{
    int i, other = 0;
    for (i = n - 1; i >= 0; --i) {
        volatile unsigned *p = (volatile unsigned *)(mem + (w[i].va - PLC_LO));
        if (*p == w[i].now) *p = w[i].was;
        else ++other;
    }
    return other;
}
#endif
