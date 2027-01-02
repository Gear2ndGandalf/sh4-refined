// v3.76 L1: tests src\ownpath_sim.h (the path table of layout 2: new place, old places in read order, the root layout, buffers).
// Pure: a fake exists(), no files. Build: test\build_ownpath_test.cmd
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "..\src\ownpath_sim.h"
static int fails, checks;
#define CHECK(c) do { ++checks; if (!(c)) { ++fails; printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #c); } } while (0)

static const char kDir[] = "C:\\Game\\", kOwn[] = "C:\\Game\\SH4Refined\\";
static char g_have[8][260];   // the fake file system: these paths exist
static int g_haveN;
static char g_asked[32][260];  // every path exists() was asked about, in order
static int g_askedN;
static int Fake(const char *p)
{
    int i;
    if (g_askedN < 32) strcpy_s(g_asked[g_askedN++], 260, p);
    for (i = 0; i < g_haveN; ++i) if (!_stricmp(g_have[i], p)) return 1;
    return 0;
}
static void Reset(void) { g_haveN = g_askedN = 0; }
static void Have(const char *p) { strcpy_s(g_have[g_haveN++], 260, p); }

int main(void)
{
    char o[260];
    int id, k;
    // 1. every item's new place (own layout)
    static const char *const kNew[OWNP_N] = {
        "C:\\Game\\SH4Refined\\logs\\SH4Refined.log", "C:\\Game\\SH4Refined\\logs\\SH4Refined.prev.log",
        "C:\\Game\\SH4Refined\\logs\\winmm_start.txt", "C:\\Game\\SH4Refined\\data\\SH4Refined.muted",
        "C:\\Game\\SH4Refined\\logs\\retired", "C:\\Game\\SH4Refined\\data\\fonts", "C:\\Game\\SH4Refined\\data\\widescreen",
        "C:\\Game\\SH4Refined\\data\\dgVoodoo", "C:\\Game\\SH4Refined\\data\\preview", "C:\\Game\\SH4Refined\\custom\\preview",
        "C:\\Game\\SH4Refined\\Tools\\Texture Studio", "C:\\Game\\SH4Refined\\logs\\custom_dump",
        "C:\\Game\\SH4Refined\\logs\\widescreen_dump", "C:\\Game\\SH4Refined\\logs\\diag",
        "C:\\Game\\SH4Refined\\data\\presets_undo.ini", "C:\\Game\\SH4Refined\\data\\hdpics" };  // (v3.76 L3)
    for (id = 0; id < OWNP_N; ++id) {
        CHECK(OwnPathNew(id, kDir, kOwn, o, sizeof o));
        CHECK(!strcmp(o, kNew[id]));
        CHECK(OwnPathAt(id, 0, kDir, kOwn, o, sizeof o) && !strcmp(o, kNew[id]));
        CHECK(kOwnNames[id] && kOwnNames[id][0]);
    }
    // 2. the old places in read order (spec section 4) and "no such place"
    CHECK(OwnPathAt(OWNP_FONTS, 1, kDir, kOwn, o, sizeof o) && !strcmp(o, "C:\\Game\\SH4Refined\\fonts"));
    CHECK(OwnPathAt(OWNP_FONTS, 2, kDir, kOwn, o, sizeof o) && !strcmp(o, "C:\\Game\\fonts"));
    CHECK(!OwnPathAt(OWNP_FONTS, 3, kDir, kOwn, o, sizeof o) && o[0] == 0);
    CHECK(OwnPathAt(OWNP_DGV, 2, kDir, kOwn, o, sizeof o) && !strcmp(o, "C:\\Game\\dgVoodoo_variants"));
    CHECK(OwnPathAt(OWNP_PREVIEW_STOCK, 2, kDir, kOwn, o, sizeof o) && !strcmp(o, "C:\\Game\\"));
    CHECK(OwnPathAt(OWNP_PREVIEW_MINE, 1, kDir, kOwn, o, sizeof o) && !strcmp(o, "C:\\Game\\SH4Refined\\preview"));
    CHECK(!OwnPathAt(OWNP_RETIRED, 1, kDir, kOwn, o, sizeof o));  // (new only)
    CHECK(!OwnPathAt(OWNP_N, 0, kDir, kOwn, o, sizeof o) && !OwnPathAt(-1, 0, kDir, kOwn, o, sizeof o));
    CHECK(OwnPathAt(OWNP_LOG, 2, kDir, kOwn, o, sizeof o) && !strcmp(o, "C:\\Game\\SH4Refined.log"));  // the log's last fallback
    CHECK(OwnPathAt(OWNP_MUTED, 1, kDir, kOwn, o, sizeof o) && !strcmp(o, "C:\\Game\\SH4Refined\\SH4Refined.muted"));
    CHECK(OwnPathAt(OWNP_PRESETS_UNDO, 1, kDir, kOwn, o, sizeof o) && !strcmp(o, "C:\\Game\\SH4Refined\\presets_undo.ini"));  // v3.76 L3
    CHECK(!OwnPathAt(OWNP_PRESETS_UNDO, 2, kDir, kOwn, o, sizeof o));
    CHECK(OwnPathAt(OWNP_START, 1, kDir, kOwn, o, sizeof o) && !strcmp(o, "C:\\Game\\SH4Refined\\winmm_start.txt"));
    // 3. find with a fake exists: new first, then the old ones in order
    Reset(); Have("C:\\Game\\SH4Refined\\data\\fonts"); Have("C:\\Game\\fonts");
    CHECK(OwnPathFind(OWNP_FONTS, NULL, kDir, kOwn, o, sizeof o, Fake) == 0 && !strcmp(o, "C:\\Game\\SH4Refined\\data\\fonts"));
    CHECK(g_askedN == 1);  // (stopped at the first hit)
    Reset(); Have("C:\\Game\\SH4Refined\\fonts"); Have("C:\\Game\\fonts");
    CHECK(OwnPathFind(OWNP_FONTS, NULL, kDir, kOwn, o, sizeof o, Fake) == 1 && !strcmp(o, "C:\\Game\\SH4Refined\\fonts"));
    Reset(); Have("C:\\Game\\fonts");
    CHECK(OwnPathFind(OWNP_FONTS, NULL, kDir, kOwn, o, sizeof o, Fake) == 2 && !strcmp(o, "C:\\Game\\fonts"));
    CHECK(g_askedN == 3);
    // 4. nowhere = -1 and the NEW place (with the leaf for a folder item)
    Reset();
    CHECK(OwnPathFind(OWNP_FONTS, NULL, kDir, kOwn, o, sizeof o, Fake) == -1 && !strcmp(o, "C:\\Game\\SH4Refined\\data\\fonts"));
    CHECK(OwnPathFind(OWNP_PREVIEW_MINE, "a.dds", kDir, kOwn, o, sizeof o, Fake) == -1 &&
          !strcmp(o, "C:\\Game\\SH4Refined\\custom\\preview\\a.dds"));
    CHECK(OwnPathFind(OWNP_MUTED, NULL, kDir, kOwn, o, sizeof o, Fake) == -1 && !strcmp(o, "C:\\Game\\SH4Refined\\data\\SH4Refined.muted"));
    CHECK(OwnPathFind(OWNP_LOG, "ignored.txt", kDir, kOwn, o, sizeof o, Fake) == -1 && !strcmp(o, kNew[OWNP_LOG]));  // (a file item takes no leaf)
    // 5. leaf handling: "<place>\<leaf>" in every place; the game folder itself ("") takes the leaf straight after its backslash
    Reset(); Have("C:\\Game\\x.dds");
    CHECK(OwnPathFind(OWNP_PREVIEW_STOCK, "x.dds", kDir, kOwn, o, sizeof o, Fake) == 2 && !strcmp(o, "C:\\Game\\x.dds"));
    CHECK(!strcmp(g_asked[0], "C:\\Game\\SH4Refined\\data\\preview\\x.dds") && !strcmp(g_asked[1], "C:\\Game\\SH4Refined\\preview\\x.dds"));
    Reset(); Have("C:\\Game\\SH4Refined\\preview\\x.dds");
    CHECK(OwnPathFind(OWNP_PREVIEW_MINE, "x.dds", kDir, kOwn, o, sizeof o, Fake) == 1 && !strcmp(o, "C:\\Game\\SH4Refined\\preview\\x.dds"));
    // 6. the root layout (own == dir): no duplicate place is asked or returned; <game>\fonts is still found
    Reset();
    CHECK(OwnPathFind(OWNP_FONTS, NULL, kDir, kDir, o, sizeof o, Fake) == -1 && !strcmp(o, "C:\\Game\\data\\fonts"));
    CHECK(g_askedN == 2);  // data\fonts, fonts (<game>\fonts is the same path as <own>\fonts: skipped)
    CHECK(!strcmp(g_asked[0], "C:\\Game\\data\\fonts") && !strcmp(g_asked[1], "C:\\Game\\fonts"));
    Reset(); Have("C:\\Game\\fonts");
    k = OwnPathFind(OWNP_FONTS, NULL, kDir, kDir, o, sizeof o, Fake);
    CHECK(k == 1 && !strcmp(o, "C:\\Game\\fonts"));  // (found at the first old place; never again as the third)
    Reset();
    for (id = 0; id < OWNP_N; ++id) {  // no item asks the same path twice in the root layout
        int a, b;
        g_askedN = 0;
        OwnPathFind(id, NULL, kDir, kDir, o, sizeof o, Fake);
        for (a = 0; a < g_askedN; ++a) for (b = a + 1; b < g_askedN; ++b) CHECK(_stricmp(g_asked[a], g_asked[b]));
    }
    Reset();
    OwnPathFind(OWNP_PREVIEW_STOCK, "s.dds", kDir, kDir, o, sizeof o, Fake);
    CHECK(g_askedN == 3 && !strcmp(g_asked[2], "C:\\Game\\s.dds"));  // (data\preview, preview, the game folder itself: all different)
    // 7. a too-small buffer: 0 / -1 and nothing written past it
    {
        char b[40];
        int r;
        memset(b, 'Z', sizeof b);
        CHECK(!OwnPathNew(OWNP_LOG, kDir, kOwn, b, 10) && b[0] == 0 && b[10] == 'Z' && b[39] == 'Z');
        memset(b, 'Z', sizeof b);
        CHECK(!OwnPathAt(OWNP_FONTS, 1, kDir, kOwn, b, 20) && b[0] == 0 && b[20] == 'Z');
        memset(b, 'Z', sizeof b);
        Reset(); Have("C:\\Game\\SH4Refined\\fonts");
        r = OwnPathFind(OWNP_FONTS, NULL, kDir, kOwn, b, 12, Fake);
        CHECK(r == -1 && b[0] == 0 && b[12] == 'Z');
        memset(b, 'Z', sizeof b);
        CHECK(OwnPathNew(OWNP_RETIRED, "C:\\G\\", "C:\\G\\S\\", b, 17) == 0 || b[17] == 'Z');  // (exact fit is 20 bytes: 19 characters + NUL)
        memset(b, 'Z', sizeof b);
        CHECK(OwnPathNew(OWNP_RETIRED, "C:\\G\\", "C:\\G\\S\\", b, 20) == 1 && !strcmp(b, "C:\\G\\S\\logs\\retired") && b[20] == 'Z');
        memset(b, 'Z', sizeof b);
        CHECK(OwnPathNew(OWNP_RETIRED, "C:\\G\\", "C:\\G\\S\\", b, 19) == 0 && b[19] == 'Z');  // one byte short
        CHECK(!OwnPathNew(OWNP_LOG, kDir, kOwn, NULL, 0));
    }
    // 8. v3.76 L2: the choices the converted sites make (dump folder old-or-new, wide art default, poke default, dgVoodoo variants)
    {
        static const int kDump[3] = { OWNP_CUSTOM_DUMP, OWNP_WIDE_DUMP, OWNP_DIAG };
        static const char *const kDn[3] = { "custom_dump", "widescreen_dump", "diag" };
        char b[260], want[260];
        int i;
        for (i = 0; i < 3; ++i) {
            char nw[260], od[260];
            sprintf_s(nw, sizeof nw, "C:\\Game\\SH4Refined\\logs\\%s", kDn[i]);
            sprintf_s(od, sizeof od, "C:\\Game\\SH4Refined\\%s", kDn[i]);
            Reset();  // neither: the new place (to be made), -1
            CHECK(OwnPathFind(kDump[i], NULL, kDir, kOwn, b, sizeof b, Fake) == -1 && !strcmp(b, nw));
            Reset(); Have(nw);  // new only
            CHECK(OwnPathFind(kDump[i], NULL, kDir, kOwn, b, sizeof b, Fake) == 0 && !strcmp(b, nw));
            Reset(); Have(od);  // old only: the old one is written (no split dump), counted old
            CHECK(OwnPathFind(kDump[i], NULL, kDir, kOwn, b, sizeof b, Fake) == 1 && !strcmp(b, od));
            Reset(); Have(od); Have(nw);  // both: the new one
            CHECK(OwnPathFind(kDump[i], NULL, kDir, kOwn, b, sizeof b, Fake) == 0 && !strcmp(b, nw));
            Reset();  // root layout: logs\<name> under the game folder; the old one is <game>\<name>
            sprintf_s(want, sizeof want, "C:\\Game\\logs\\%s", kDn[i]);
            CHECK(OwnPathFind(kDump[i], NULL, kDir, kDir, b, sizeof b, Fake) == -1 && !strcmp(b, want));
        }
        // wide art default: the first place that is there, else the new one (relative to the game folder as the ini's own form)
        Reset();
        CHECK(OwnPathFind(OWNP_WIDE, NULL, kDir, kOwn, b, sizeof b, Fake) == -1 && !strcmp(b, "C:\\Game\\SH4Refined\\data\\widescreen"));
        Reset(); Have("C:\\Game\\SH4Refined\\widescreen");
        CHECK(OwnPathFind(OWNP_WIDE, NULL, kDir, kOwn, b, sizeof b, Fake) == 1 && !strcmp(b, "C:\\Game\\SH4Refined\\widescreen"));
        // poke default: Tools\Texture Studio, else Texture Studio, neither = the new name (the site finds it missing: no default)
        Reset();
        CHECK(OwnPathFind(OWNP_TS, NULL, kDir, kOwn, b, sizeof b, Fake) == -1 && !strcmp(b, "C:\\Game\\SH4Refined\\Tools\\Texture Studio"));
        Reset(); Have("C:\\Game\\SH4Refined\\Texture Studio");
        CHECK(OwnPathFind(OWNP_TS, NULL, kDir, kOwn, b, sizeof b, Fake) == 1 && !strcmp(b, "C:\\Game\\SH4Refined\\Texture Studio"));
        Reset(); Have("C:\\Game\\SH4Refined\\Texture Studio"); Have("C:\\Game\\SH4Refined\\Tools\\Texture Studio");
        CHECK(OwnPathFind(OWNP_TS, NULL, kDir, kOwn, b, sizeof b, Fake) == 0 && !strcmp(b, "C:\\Game\\SH4Refined\\Tools\\Texture Studio"));
    }
    {   // dgVoodoo variants: the folder that holds manifest.csv, new first; none = dgVoodoo_variants (as v3.75)
        static const char *const kRel[3] = { "SH4Refined\\data\\dgVoodoo", "SH4Refined\\dgVoodoo", "dgVoodoo_variants" };
        char b[80], m[120];
        int i, r;
        Reset();
        r = OwnPathPickRel(OWNP_DGV, "manifest.csv", "SH4Refined\\", b, sizeof b, Fake);
        CHECK(r == 2 && !strcmp(b, "dgVoodoo_variants"));
        for (i = 0; i < 3; ++i) {  // only place i has it
            sprintf_s(m, sizeof m, "%s\\manifest.csv", kRel[i]);
            Reset(); Have(m);
            r = OwnPathPickRel(OWNP_DGV, "manifest.csv", "SH4Refined\\", b, sizeof b, Fake);
            CHECK(r == i && !strcmp(b, kRel[i]));
        }
        Reset(); Have("SH4Refined\\dgVoodoo\\manifest.csv"); Have("dgVoodoo_variants\\manifest.csv");  // two old places: the first
        CHECK(OwnPathPickRel(OWNP_DGV, "manifest.csv", "SH4Refined\\", b, sizeof b, Fake) == 1 && !strcmp(b, "SH4Refined\\dgVoodoo"));
        Reset(); Have("SH4Refined\\data\\dgVoodoo\\manifest.csv"); Have("SH4Refined\\dgVoodoo\\manifest.csv");  // both: the new one
        CHECK(OwnPathPickRel(OWNP_DGV, "manifest.csv", "SH4Refined\\", b, sizeof b, Fake) == 0 && !strcmp(b, kRel[0]));
        CHECK(!OwnPathRelAt(OWNP_DGV, 3, "SH4Refined\\", b, sizeof b) && !OwnPathRelAt(OWNP_DGV, 0, "SH4Refined\\", b, 8) && b[0] == 0);
    }
    printf("ownpath_test: %d checks, %d failed\n", checks, fails);
    return fails != 0;
}
