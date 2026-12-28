// v3.95.1: native test of src\walls_fig.h (test\build_walls_fig_test.cmd): the reader of a wall that is a figure, over a small right file and over damaged
// copies of it (a custom pack can bring a file of any shape). The file lies in 1 MB with a page behind it that nobody may touch. Allowed: refused, read, or a
// fault that the caller's handler catches. Not allowed: a byte written past the memory it asked for, or a file that holds the game up.
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <emmintrin.h>
#include "../src/walls_fig.h"
enum { ROOM = 0x100000, CASES = 400000 };
static unsigned char *g_file;
static int g_checks, g_bad;
static void Ck(int ok, const char *what) { ++g_checks; if (!ok) ++g_bad, printf("BAD: %s\n", what); }
static void Put(int o, int v) { memcpy(g_file + o, &v, 4); }
static void Make(void)  // one part, one piece, one triangle
{
    const int q = 0x100 + 0x80 + 0x1C;
    int i;
    memset(g_file, 0, 0x2000);
    Put(0x00, (int)0xFFFF0003), Put(0x0C, 1), Put(0x20, 1), Put(0x24, 0x100);
    Put(0x100, 0x800), Put(0x11C, 1), Put(0x120, 0x700), Put(0x13C, 0x80), Put(0x100 + 0x90, 1);
    Put(q + 0x40, 3), Put(q + 0x44, 3), Put(q + 0x48, 0x40), Put(q + 0x50, 0x100), Put(q + 0x54, 0x140), Put(q + 0x58, 0x400);
    for (i = 0; i < 3; ++i) g_file[q + 0x100 + 2 * i] = (unsigned char)i;
}
static int Count(void) { Fig f; int r = -1; __try { r = FigCount(g_file, &f); } __except (EXCEPTION_EXECUTE_HANDLER) { } return r; }
int main(void)
{
    static const int kAt[] = { 0x0C, 0x14, 0x18, 0x1C, 0x20, 0x24, 0x28, 0x2C, 0x100, 0x11C, 0x120, 0x124, 0x128, 0x13C, 0x190, 0x1DC, 0x1E0, 0x1EC, 0x1F0, 0x1F4 };
    static const int kVal[] = { 0, 1, -1, 2, 7, 64, 400, 0x5C, 0x800, 0x10000, 0xFFFF0, 0x100000, 0x3FFFFFF, 0x7FFFFFFF, (int)0x80000000, 1000 };
    static float bone[FIG_MATS][16];
    int i, j, k, n, ok = 0, no = 0, fault = 0, over = 0;
    unsigned s = 12345;
    LARGE_INTEGER a, b, hz;
    double ms, most = 0;
    Fig f;
    g_file = (unsigned char *)VirtualAlloc(NULL, ROOM + 4096, MEM_RESERVE, PAGE_NOACCESS);
    if (!g_file || !VirtualAlloc(g_file, ROOM, MEM_COMMIT, PAGE_READWRITE)) return 2;
    setvbuf(stdout, NULL, _IONBF, 0);  // (a broken heap ends the program: what was found must be out by then)
    QueryPerformanceFrequency(&hz);
    Make(), Ck(FigCount(g_file, &f) == 1 && f.nt == 1 && f.nv == 3 && f.subs == 1, "the right file is read");
    Make(), Put(0x100, 0), Put(0x20, 400), Ck(!Count(), "a part of no size: refused, no endless loop");
    Make(), Put(0x100, -8), Put(0x20, 400), Ck(!Count(), "a part that leads back: refused");
    Make(), Put(0x18, 0x190), Put(0x1C, 0x5C), Put(0x14, 0x7FFFFFFF), Ck(!Count(), "so many pairs that the sum turns round: refused");
    Make(), Put(0x18, 0x190), Put(0x1C, 0x5C), Put(0x14, FIG_MATS), Ck(!Count(), "one matrix too many: refused");
    Make(), Put(0x18, 0x190), Put(0x1C, 0x5C), Put(0x14, FIG_MATS - 1), Ck(Count() == 1, "as many matrices as there may be: read");
    for (i = 0; i < CASES; ++i) {
        Make();
        s = s * 1103515245u + 12345u, n = 1 + (s >> 16) % 4;
        for (k = 0; k < n; ++k) {
            s = s * 1103515245u + 12345u, j = (s >> 16) % (sizeof kAt / sizeof kAt[0]);
            s = s * 1103515245u + 12345u, Put(kAt[j], kVal[(s >> 16) % (sizeof kVal / sizeof kVal[0])]);
        }
        QueryPerformanceCounter(&a);
        __try {
            if (FigCount(g_file, &f)) {
                const size_t size = FigBytes(&f);
                unsigned char *const m = (unsigned char *)malloc(size + 64);
                if (!m) return 2;
                memset(m + size, 0xA5, 64);
                __try { FigLoad(g_file, &f, m), FigStand(g_file, &f, bone[0]), ++ok; } __except (EXCEPTION_EXECUTE_HANDLER) { ++fault; }
                for (k = j = 0; j < 64; ++j) k |= m[size + j] != 0xA5;
                if (k) { ++over, printf("written past the end: case %d, %d bones, %d pairs\n", i, f.nb, f.np); break; }  // (the heap is broken now)
                free(m);
            } else ++no;
        } __except (EXCEPTION_EXECUTE_HANDLER) { ++fault; }
        QueryPerformanceCounter(&b), ms = 1000.0 * (double)(b.QuadPart - a.QuadPart) / (double)hz.QuadPart;
        if (ms > most) most = ms;
        ++g_checks;
    }
    Ck(!over, "nothing is written past the memory it asked for");
    Ck(ok > 1000 && no > 1000 && fault > 1000, "the damaged files reach every way out");
    Ck(most < 200.0, "no damaged file holds the game up");
    printf("%d damaged files: %d read, %d refused, %d faults caught, the longest %.2f ms\n", i, ok, no, fault, most);
    printf("walls_fig_test: %d checks, %d failed\n", g_checks, g_bad);
    return g_bad ? 1 : 0;
}
