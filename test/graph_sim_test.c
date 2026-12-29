// v3.78 GR378: native test of src/graph_sim.h (the pie and the table as geometry; v3.106.0 CHP: the other styles are gone).
// 1. The pie x n (0, 1, 3, 21, 34, 64) x rest (none / 12) x sel (none, first, middle, last, n, -5, 9999) x scale 1..3:
//    every vertex and label inside the rectangle, clockwise triangles, counts within the caps, only the panel is translucent.
// 2. The pie's angles sum to the whole and are proportional to the values (0.5 deg); GrPieAngles by itself.
// 3. Caps: tiny caps (overflow flagged, nothing written past them: canaries), absurd input (NaN, inf, negative, 1e300, n = 1000, a NaN /
//    negative / tiny rectangle) gives a valid graph.
// 4. The format helpers: GrFormatPct, GrFormatOdds.
// Build and run: test\build_graph_test.cmd (cl /O2 x86, as build.cmd).
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "../src/graph_sim.h"

static int g_fail, g_checks;
#define CHECK(c) do { ++g_checks; if (!(c)) { ++g_fail; if (g_fail <= 40) printf("FAIL line %d: %s\n", __LINE__, #c); } } while (0)

static GrTri g_tri[GR_MAX_TRI + 8];
static GrLabel g_lab[GR_MAX_LABEL + 8];
static GrOut g_o;
static GrIn g_in;

static const char *kNames[GR_MAX_IN] = {
    "Nutrition Drink", "Ampoule", "Portable Medical Kit", "Pistol Bullets", "Revolver Bullets", "Silver Bullets", "Holy Candle",
    "Saint Medallion", "Sword of Obedience", "Steel Pipe", "Paper-Cutting Knife", "Aluminium Bat", "Wine Bottle", "Spade",
    "Rusty Axe", "Pickaxe of Despair", "Chainsaw", "Driver", "3-Wood", "3-Iron", "4-Iron", "5-Iron", "6-Iron", "7-Iron", "8-Iron",
    "9-Iron", "Pitching Wedge", "Sand Wedge", "Putter", "Pistol", "Richard's Revolver", "Stun Gun", "Bug Spray", "Torch",
    "A very long name that cannot possibly fit in any rectangle of the graph", "x", "", "Y", "Z", "n40", "n41", "n42", "n43", "n44",
    "n45", "n46", "n47", "n48", "n49", "n50", "n51", "n52", "n53", "n54", "n55", "n56", "n57", "n58", "n59", "n60", "n61", "n62", "n63"
};

static void Fill(GrIn *in, int style, int n, double rest, int sel, int u, float x, float y, float w, float h)
{
    int i;
    memset(in, 0, sizeof *in);
    in->style = style, in->n = n, in->sel = sel, in->rest = rest, in->scale = u;
    in->x = x, in->y = y, in->w = w, in->h = h;
    in->title = "Hummer: any item 12 %";
    in->groupName[0] = "Common", in->groupName[1] = "Uncommon", in->groupName[2] = "Rare", in->groupName[3] = "Weapons";
    for (i = 0; i < n && i < GR_MAX_IN; ++i) {
        in->e[i].v = i % 7 == 6 ? 0.0 : 0.0125 * (double)(1 + (i * 37) % 97);   // a spread from 0.0125 up, some zeros
        in->e[i].group = i % 4;
        in->e[i].flags = (i % 5 == 4 ? GR_DIM : 0u) | (i % 6 == 3 ? GR_HAND : 0u);
        in->e[i].name = kNames[i];
    }
}
static void Run(const GrIn *in)
{
    g_o.tri = g_tri, g_o.triCap = GR_MAX_TRI, g_o.lab = g_lab, g_o.labCap = GR_MAX_LABEL;
    GrBuild(in, &g_o);
}
static float Cross(const GrTri *t) { return (t->x[1] - t->x[0]) * (t->y[2] - t->y[0]) - (t->y[1] - t->y[0]) * (t->x[2] - t->x[0]); }
static double Area(const GrTri *t) { return 0.5 * fabs((double)Cross(t)); }

// the generic invariants of the last Run
static void Invariants(const GrIn *in)
{
    const float e = 0.01f;
    int i, k;
    const float rx0 = in->x, ry0 = in->y, rx1 = in->x + in->w, ry1 = in->y + in->h;
    CHECK(g_o.nTri >= 0 && g_o.nTri <= GR_MAX_TRI);
    CHECK(g_o.nLab >= 0 && g_o.nLab <= GR_MAX_LABEL);
    CHECK(!g_o.overflow);
    for (i = 0; i < g_o.nTri; ++i) {
        const GrTri *t = &g_tri[i];
        for (k = 0; k < 3; ++k) {
            CHECK(t->x[k] >= rx0 - e && t->x[k] <= rx1 + e && t->y[k] >= ry0 - e && t->y[k] <= ry1 + e);
            CHECK(t->x[k] == t->x[k] && t->y[k] == t->y[k]);
        }
        CHECK(Cross(t) >= -0.01f);                                   // clockwise (y down)
        CHECK(i < 2 ? 1 : (t->c >> 24) == 0xFFu);                    // only the panel is translucent
        CHECK(i >= 2 || (t->c >> 24) != 0xFFu);
    }
    for (i = 0; i < g_o.nLab; ++i) {
        const GrLabel *l = &g_lab[i];
        const float w = (float)((int)strlen(l->text) * PERF_ADV * l->scale - l->scale), h = (float)(7 * l->scale);
        CHECK(strlen(l->text) >= 1 && strlen(l->text) <= GR_LABEL_CHARS);
        CHECK(l->scale >= 1 && l->scale <= 3);
        CHECK(l->x >= rx0 - e && l->x + w <= rx1 + e && l->y >= ry0 - e && l->y + h <= ry1 + e);
        CHECK((l->c >> 24) == 0xFFu);
    }
}

static double Sane(double v) { return !(v > 0.0) ? 0.0 : v; }

static void Sweep(void)
{
    static const int ns[] = { 0, 1, 3, 21, 34, 64 };
    static const double rests[] = { 0.0, 12.0 };
    static const float rects[][4] = { { 0, 0, 300, 240 }, { 17, 9, 170, 250 }, { 100, 50, 560, 230 }, { 5, 5, 90, 70 }, { 36, 246, 440, 176 },
                                        { 36, 256, 440, 160 }, { 36, 244, 440, 172 }, { 36, 212, 440, 204 } /* v3.78 CH378b: the Chances pages' real rectangles (Enemy Drops 160, 172, Fine Tune and the two spawn pages 204) */ };
    int ni, ri, ci, ui, si;
    {
        for (ni = 0; ni < 6; ++ni)
            for (ri = 0; ri < 2; ++ri)
                for (ci = 0; ci < 5; ++ci)
                    for (ui = 1; ui <= 3; ++ui) {
                        const int n = ns[ni];
                        const int sels[7] = { -1, 0, n / 2, n - 1, n, -5, 9999 };
                        for (si = 0; si < 7; ++si) {
                            Fill(&g_in, GR_PIE, n, rests[ri], sels[si], ui, rects[ci][0], rects[ci][1], rects[ci][2], rects[ci][3]);
                            Run(&g_in);
                            Invariants(&g_in);
                            if (n == 0) {
                                CHECK(g_o.empty);
                                if (rects[ci][2] > 100) {
                                    int found = 0, q;
                                    for (q = 0; q < g_o.nLab; ++q) found |= !strncmp(g_lab[q].text, "NOT", 3);
                                    CHECK(found);
                                }
                            }
                        }
                    }
    }
}

// Pie: the fan's angle per entry (from its own apex) follows the value / total * 360; all sum to 360
static void PieAngles(void)
{
    static const int ns[] = { 1, 3, 21, 34, 64 };
    int ni, ri, i, k;
    for (ni = 0; ni < 5; ++ni)
        for (ri = 0; ri < 2; ++ri)
            for (k = 0; k < 3; ++k) {
                const int n = ns[ni];
                double sum = 0.0, rest = ri ? 88.0 : 0.0, tot, deg[GR_MAX_IN + 1], dsum = 0.0, ev;
                Fill(&g_in, GR_PIE, n, rest, k == 0 ? -1 : k == 1 ? 0 : n - 1, 1, 0, 0, 300, 240);
                Run(&g_in);
                Invariants(&g_in);
                for (i = 0; i < n; ++i) sum += Sane(g_in.e[i].v);
                tot = sum + rest;
                memset(deg, 0, sizeof deg);
                for (i = 0; i < g_o.nTri; ++i) {
                    const GrTri *t = &g_tri[i];
                    double a1, a2;
                    if (t->ent < 0 || t->ent > n) continue;
                    a1 = atan2((double)(t->x[1] - t->x[0]), -(double)(t->y[1] - t->y[0]));
                    a2 = atan2((double)(t->x[2] - t->x[0]), -(double)(t->y[2] - t->y[0]));
                    a2 -= a1;
                    if (a2 < -3.2) a2 += 6.2831853;
                    if (a2 > 3.2) a2 -= 6.2831853;
                    deg[t->ent] += a2 * 57.29578;
                }
                for (i = 0; i <= n; ++i) {
                    const double v = i < n ? Sane(g_in.e[i].v) : rest;
                    CHECK(fabs(deg[i] - v / tot * 360.0) <= 0.5);
                    CHECK(fabs((double)(g_o.ent[i].a1 - g_o.ent[i].a0) * 57.29578 - v / tot * 360.0) <= 0.5);
                    dsum += deg[i];
                }
                CHECK(fabs(dsum - 360.0) <= 0.5);
                // starts at 12 o'clock, clockwise: the first drawn entry's first angle is 0
                ev = g_o.ent[0].a0;
                CHECK(fabs(ev) < 1e-6);
                CHECK(g_o.nTri <= 96 + 70 + 2);   // a smooth arc: about 96 steps + one per slice at most
            }
}

// GrPieAngles: nothing to show = 0 and every angle 0; one value = the whole circle; the last one that is not zero ends at exactly 2 pi
static void Angles(void)
{
    double v[GR_MAX_IN];
    float a0[GR_MAX_IN + 1], a1[GR_MAX_IN + 1];
    int i, k, n;
    memset(v, 0, sizeof v);
    CHECK(GrPieAngles(v, 3, 100.0, 0, a0, a1) == 0 && a0[2] == 0.0f && a1[2] == 0.0f);
    CHECK(GrPieAngles(v, 3, 0.0, 1, a0, a1) == 0);
    v[2] = 5.0;
    CHECK(GrPieAngles(v, 3, 0.0, 0, a0, a1) == 1 && a1[2] == 2.0f * GR_PI && a0[0] == 0.0f);
    for (n = 1; n <= GR_MAX_IN; ++n)
        for (k = 0; k < 2; ++k) {
            int cnt = k, last = k ? n : -1;
            for (i = 0; i < n; ++i) v[i] = (i * 7 + n) % 5 ? 0.01 * (double)(1 + (i * 31 + n) % 90) : 0.0, cnt += v[i] > 0.0, last = !k && v[i] > 0.0 ? i : last;
            CHECK(GrPieAngles(v, n, 12.0, k, a0, a1) == cnt);
            if (!cnt) continue;
            CHECK(a0[0] == 0.0f && a1[last] == 2.0f * GR_PI);
            for (i = 1; i <= n; ++i) CHECK(a0[i] == a1[i - 1] && a1[i] >= a0[i]);
        }
}

// caps and absurd input
static void Caps(void)
{
    static GrTri tri[40];
    static GrLabel lab[10];
    static const int canary = 0x5A5A5A5A;
    GrOut o;
    GrIn in;
    int i;
    {
        int caps[4][2] = { { 0, 0 }, { 1, 1 }, { 10, 2 }, { 36, 9 } };
        int c;
        for (c = 0; c < 4; ++c) {
            memset(tri, 0x5A, sizeof tri), memset(lab, 0x5A, sizeof lab);
            Fill(&in, GR_PIE, 34, 12.0, 4, 2, 0, 0, 300, 240);
            memset(&o, 0, sizeof o);
            o.tri = tri, o.triCap = caps[c][0], o.lab = lab, o.labCap = caps[c][1];
            GrBuild(&in, &o);
            CHECK(o.nTri <= caps[c][0] && o.nLab <= caps[c][1]);
            if (c < 3) CHECK(o.overflow);
            for (i = caps[c][0]; i < 40; ++i) CHECK(memcmp(&((int *)tri)[i * (int)sizeof(GrTri) / 4], &canary, 4) == 0);
            for (i = caps[c][1]; i < 10; ++i) CHECK(memcmp(&((int *)lab)[i * (int)sizeof(GrLabel) / 4], &canary, 4) == 0);
        }
    }
    // NaN / inf / negative / huge
    {
        Fill(&in, GR_PIE, 40, 1e300, 3, 1, 0, 0, 300, 240);
        in.n = 1000;
        for (i = 0; i < 64; ++i) in.e[i].v = i % 5 == 0 ? NAN : i % 5 == 1 ? -3.0 : i % 5 == 2 ? INFINITY : i % 5 == 3 ? 1e300 : 2.0, in.e[i].group = i - 20;
        in.rest = NAN;
        Run(&in);
        Invariants(&in);
        in.rest = INFINITY;
        Run(&in);
        Invariants(&in);
        Fill(&in, GR_PIE, 5, -4.0, 2, 1, 0, 0, 300, 240);
        for (i = 0; i < 5; ++i) in.e[i].v = i == 0 ? NAN : -1.0;
        Run(&in);
        Invariants(&in);
        CHECK(g_o.empty);
        Fill(&in, GR_PIE, 5, 0.0, 2, 1, 0, 0, 300, 240);
        for (i = 0; i < 5; ++i) in.e[i].v = 0.0;
        Run(&in);
        Invariants(&in);
        CHECK(g_o.empty);
        in.rest = 100.0;   // v3.78 GR378-R1: every value 0 with a rest: still no geometry path, the rest as one text line
        Run(&in);
        Invariants(&in);
        CHECK(g_o.empty);
        in.restName = NULL;
        Run(&in);
        Invariants(&in);
        CHECK(g_o.empty);
        in.rest = 0.0;
        in.n = -3;
        Run(&in);
        Invariants(&in);
        in.n = 5, in.scale = 99;
        Run(&in);
        Invariants(&in);
        in.scale = -2;
        Run(&in);
        Invariants(&in);
        in.style = 77;
        Run(&in);
        Invariants(&in);
        // rectangles: NaN, negative, zero, tiny, huge
        {
            static const float bad[][4] = { { 0, 0, NAN, 10 }, { NAN, 0, 100, 100 }, { 0, 0, -50, 40 }, { 0, 0, 0, 0 }, { 0, 0, 5, 5 },
                                            { 0, 0, 29, 25 }, { -100, -100, 40, 40 }, { 0, 0, 1e30f, 1e30f }, { 1e30f, 0, 100, 100 } };
            int b;
            for (b = 0; b < 9; ++b) {
                Fill(&in, GR_PIE, 21, 12.0, 2, 3, bad[b][0], bad[b][1], bad[b][2], bad[b][3]);
                g_o.tri = g_tri, g_o.triCap = GR_MAX_TRI, g_o.lab = g_lab, g_o.labCap = GR_MAX_LABEL;
                GrBuild(&in, &g_o);
                CHECK(g_o.nTri >= 0 && g_o.nTri <= GR_MAX_TRI && g_o.nLab >= 0 && g_o.nLab <= GR_MAX_LABEL);
                for (i = 0; i < g_o.nTri; ++i) CHECK(g_tri[i].x[0] == g_tri[i].x[0] && g_tri[i].y[2] == g_tri[i].y[2]);
                if (b < 4) CHECK(g_o.nTri == 0);
            }
        }
    }
    // a NULL input / arrays: nothing happens
    memset(&o, 0, sizeof o);
    GrBuild(NULL, &o);
    CHECK(o.nTri == 0);
    Fill(&in, GR_PIE, 3, 0.0, 1, 1, 0, 0, 300, 240);
    GrBuild(&in, &o);
    CHECK(o.nTri == 0 && o.nLab == 0);
}

// names: cut with "..", NULL / empty / lower case, the picked line, texts
static void Labels(void)
{
    GrIn in;
    int i, found;
    char b[GR_LABEL_CHARS + 1];
    CHECK(GrFit(b, "Paper-Cutting Knife", 12) == 12 && !strcmp(b, "Paper-Cutt.."));
    CHECK(GrFit(b, "Torch", 12) == 5 && !strcmp(b, "Torch"));
    CHECK(GrFit(b, "Sword of Obedience", 8) == 7 && !strcmp(b, "Sword.."));   // the space before ".." goes
    CHECK(GrFit(b, "ABCDEFGH", 3) == 3 && !strcmp(b, "ABC"));
    CHECK(GrFit(b, NULL, 5) == 0 && b[0] == 0);
    CHECK(GrFit(b, "AB", 0) == 0);
    CHECK(GrCharsFor(1, 11.0f) == 2 && GrCharsFor(1, 4.0f) == 0 && GrCharsFor(2, 34.0f) == 3);
    Fill(&in, GR_PIE, 34, 0.0, 12, 1, 0, 0, 300, 240);
    Run(&in);
    found = 0;
    for (i = 0; i < g_o.nLab; ++i) found |= strstr(g_lab[i].text, "Wine Bottle") != NULL && strstr(g_lab[i].text, "1 in ") != NULL;
    CHECK(found);
    Fill(&in, GR_PIE, 34, 0.0, 34 - 1, 1, 0, 0, 120, 100);   // a name wider than the box
    in.e[33].name = "Pickaxe of Despair with a very long name";
    Run(&in);
    Invariants(&in);
    found = 0;
    for (i = 0; i < g_o.nLab; ++i) found |= strstr(g_lab[i].text, "..") != NULL;
    CHECK(found);
}

static void Formats(void)
{
    char b[48];
    struct { double v; const char *s; } p[] = {
        { 11.45, "11.45 %" }, { 0.5, "0.5 %" }, { 0.013, "0.013 %" }, { 0.0125, "0.013 %" }, { 12.0, "12 %" }, { 100.0, "100 %" },
        { 3.8167, "3.82 %" }, { 0.05, "0.05 %" }, { 0.3333, "0.33 %" }, { 0.0005, "0.0005 %" }, { 0.0, "0 %" }, { -1.0, "0 %" },
        { NAN, "0 %" }, { 1e-9, "0 %" }, { 88.0, "88 %" }, { 2.5, "2.5 %" }, { 0.1, "0.1 %" }, { 0.001, "0.001 %" }, { 99.999, "100 %" }
    };
    struct { double v; const char *s; } q[] = {
        { 12.0, "1 in 8" }, { 3.8167, "1 in 26" }, { 100.0, "1 in 1" }, { 0.0125, "1 in 8000" }, { 0.0, "never" }, { -2.0, "never" },
        { NAN, "never" }, { 50.0, "1 in 2" }, { 1e-9, "never" }, { 0.5, "1 in 200" }, { 150.0, "1 in 1" }, { 0.00000101, "1 in 99009901" }
    };
    int i;
    for (i = 0; i < (int)(sizeof p / sizeof p[0]); ++i) {
        GrFormatPct(p[i].v, b, sizeof b);
        if (strcmp(b, p[i].s)) printf("pct %g: got '%s' want '%s'\n", p[i].v, b, p[i].s);
        CHECK(!strcmp(b, p[i].s));
    }
    for (i = 0; i < (int)(sizeof q / sizeof q[0]); ++i) {
        GrFormatOdds(q[i].v, b, sizeof b);
        if (strcmp(b, q[i].s)) printf("odds %g: got '%s' want '%s'\n", q[i].v, b, q[i].s);
        CHECK(!strcmp(b, q[i].s));
    }
    GrFormatPct(11.45, b, 4);   // a small buffer: cut, never a write past it
    CHECK(strlen(b) <= 3);
    GrFormatOdds(12.0, b, 3);
    CHECK(strlen(b) <= 2);
    GrFormatPct(1.0, b, 0);
    GrFormatOdds(1.0, b, 0);
}

// v3.78 GR378 (S2b): GrToPixels (canvas units -> back buffer pixels, text rectangles snapped to whole pixels)
static GrVtx g_vtx[GR_MAX_VTX + 8];
static void Pixels(void)
{
    static const GrMap maps[5] = { { 0.0f, 0.0f, 2.41f, 2.41f }, { 240.0f, 0.0f, 2.8125f, 2.4107f }, { 0.0f, 0.0f, 1.25f, 1.0714f },
                                   { 160.0f, 0.0f, 1.0f, 1.0f }, { 1000.0f, 5.0f, 5.0f, 4.82f } };
    static const float rc[3][4] = { { 36, 246, 440, 176 }, { 0, 0, 300, 240 }, { 20, 100, 170, 250 } };
    static const GrMap bad[6] = { { 0, 0, 0, 1 }, { 0, 0, 1, -1 }, { 0, 0, (float)NAN, 1 }, { (float)NAN, 0, 1, 1 }, { 0, 0, 1e9f, 1 }, { 1e9f, 0, 1, 1 } };
    int r, k, i, mi, cap;
    GrVtx canary;
    memset(&canary, 0xA5, sizeof canary);
    CHECK(PerfGlyphOf('\'') != NULL);
    CHECK(PerfGlyphOf('A') != NULL);
    {
        for (r = 0; r < 3; ++r)
            for (mi = 0; mi < 5; ++mi) {
                int n, nt, lost = 0;
                Fill(&g_in, GR_PIE, 34, 12.0, 30, 1, rc[r][0], rc[r][1], rc[r][2], rc[r][3]);
                Run(&g_in);
                memset(g_vtx, 0xA5, sizeof g_vtx);
                n = GrToPixels(&g_o, &maps[mi], g_vtx, GR_MAX_VTX, &lost);
                CHECK(lost == 0);
                nt = g_o.nTri * 3;
                CHECK(n >= nt && n <= GR_MAX_VTX && n % 3 == 0);
                CHECK(memcmp(&g_vtx[GR_MAX_VTX], &canary, sizeof canary) == 0);   // nothing past the cap
                for (i = 0; i < n; ++i) {
                    const float x = g_vtx[i].x + 0.5f, y = g_vtx[i].y + 0.5f;
                    CHECK(x == x && y == y && g_vtx[i].rhw == 1.0f && g_vtx[i].z == 0.0f);
                    CHECK(x >= maps[mi].ox + rc[r][0] * maps[mi].sx - 1.0f && x <= maps[mi].ox + (rc[r][0] + rc[r][2]) * maps[mi].sx + 3.0f);
                    CHECK(y >= maps[mi].oy + rc[r][1] * maps[mi].sy - 1.0f && y <= maps[mi].oy + (rc[r][1] + rc[r][3]) * maps[mi].sy + 3.0f);
                    if (i >= nt) CHECK(x == floorf(x) && y == floorf(y));          // text rectangles: whole-pixel edges
                }
                for (i = nt; i + 6 <= n; i += 6) {                                 // each rectangle: two triangles, >= 1 px, clockwise
                    CHECK(g_vtx[i + 1].x - g_vtx[i].x >= 1.0f && g_vtx[i + 2].y - g_vtx[i + 1].y >= 1.0f);
                    CHECK(g_vtx[i].c == g_vtx[i + 5].c && (g_vtx[i].c >> 24) == 0xFFu);
                }
            }
    }
    // a cap: never a write past it, a whole number of triangles, the loss counted
    Fill(&g_in, GR_PIE, 34, 0.0, 3, 1, 36, 246, 440, 176);
    Run(&g_in);
    for (cap = 0; cap <= 40; ++cap) {
        int lost = 0, n;
        memset(g_vtx, 0xA5, sizeof g_vtx);
        n = GrToPixels(&g_o, &maps[0], g_vtx, cap, &lost);
        CHECK(n >= 0 && n <= cap && n % 3 == 0);
        CHECK(cap < 6 ? n == 0 : 1);
        CHECK(memcmp(&g_vtx[cap], &canary, sizeof canary) == 0);
        CHECK(cap < 6 || lost > 0);
    }
    for (k = 0; k < 6; ++k) CHECK(GrToPixels(&g_o, &bad[k], g_vtx, GR_MAX_VTX, NULL) == 0);
    CHECK(GrToPixels(NULL, &maps[0], g_vtx, 100, NULL) == 0);
    CHECK(GrToPixels(&g_o, NULL, g_vtx, 100, NULL) == 0);
    CHECK(GrToPixels(&g_o, &maps[0], NULL, 100, NULL) == 0);
}

// v3.79 R2: the graph's page gate and the fade's alpha factor
static void PageGate(void)
{
    GrVtx a[4], b[4];
    int i;
    CHECK(GrShown(1, 5, 5) && !GrShown(0, 5, 5));                 // on, own page
    CHECK(!GrShown(1, 5, 4) && !GrShown(1, 5, -1));                 // another page (the parent while it fades in)
    CHECK(!GrShown(1, -1, -1) && !GrShown(1, -1, 5));               // never set
    CHECK(GrFadeA256(0) == 256 && GrFadeA256(-9) == 256 && GrFadeA256(0x80) == 0 && GrFadeA256(0x400) == 0);
    CHECK(GrFadeA256(0x40) == 128 && GrFadeA256(8) == 240 && GrFadeA256(0x7F) == 2);
    for (i = 0; i < 0x81; ++i) CHECK(GrFadeA256(i) >= 0 && GrFadeA256(i) <= 256 && (i == 0 || GrFadeA256(i) <= GrFadeA256(i - 1)));
    memset(a, 0, sizeof a);
    for (i = 0; i < 4; ++i) a[i].c = (i == 0 ? 0xC0u : i == 1 ? 0xFFu : i == 2 ? 0x01u : 0u) << 24 | 0x123456u, a[i].x = (float)i;
    GrScaleAlpha(b, a, 4, 256);
    CHECK(!memcmp(a, b, sizeof a));                                // clear: a copy
    GrScaleAlpha(b, a, 4, 128);
    CHECK((b[0].c >> 24) == 0x60 && (b[1].c >> 24) == 0x80 && (b[2].c >> 24) == 1 && (b[3].c >> 24) == 0);
    CHECK((b[0].c & 0xFFFFFF) == 0x123456u && b[2].x == 2.0f);       // colour and position untouched
    GrScaleAlpha(b, a, 4, 0);
    CHECK((b[0].c >> 24) == 0 && (b[1].c >> 24) == 0);
    GrScaleAlpha(b, a, 4, -5);
    CHECK((b[1].c >> 24) == 0);
}


// ---------------------------------------------------------------- v3.80 G3: GR_TABLE (the preset overview, LAYOUT_380 section 4)
static int TblFontOk(const char *t)  // the graph font's characters: capitals, digits and . % / : - > and space
{
    for (; *t; ++t)
        if (!((*t >= 'A' && *t <= 'Z') || (*t >= '0' && *t <= '9') || strchr(".%/:-> ", *t))) return 0;
    return 1;
}
static void TblFill(GrIn *in, int changedMask, float x, float w)
{
    static const char *const nm[8] = { "DROP RATE", "ENEMY DROPS", "ITEM RARITY", "ITEM SPAWNS", "ENEMY SPAWNS", "EXTRA ENEMIES", "ENEMIES RETURN", "RANDOMIZER" };
    static const char *const ca[8] = { "X1", "11.2 %", "SAME", "HEAL 40 %", "GHOST 50%", "OFF", "BY WORLD", "SAME" };
    static const char *const cb[8] = { "X0.5", "7.3 %", "3 ITEMS", "HEAL 56 %", "GHOST 60%", "X2", "BY ROOM", "2 CHANGE" };
    int i;
    memset(in, 0, sizeof *in);
    in->style = GR_TABLE, in->n = 8, in->scale = 2, in->x = x, in->y = 234.0f, in->w = w, in->h = 182.0f;
    in->title = "SCARCE WOULD CHANGE 2 OF 8", in->head[0] = "NOW", in->head[1] = "SCARCE";
    for (i = 0; i < 8; ++i) {
        in->e[i].name = nm[i], in->e[i].group = i % GR_GROUPS, in->e[i].flags = (changedMask >> i & 1) ? GR_HAND : GR_DIM;
        in->cellA[i] = ca[i], in->cellB[i] = cb[i];
    }
}
static const GrLabel *TblFind(const GrOut *o, float x, float y)
{
    int i;
    for (i = 0; i < o->nLab; ++i)
        if (o->lab[i].x == x && o->lab[i].y == y) return &o->lab[i];
    return NULL;
}
static void TestTable(void)
{
    static GrIn in;
    int mask, i, n, k, u;
    const GrLabel *l;
    CHECK(GR_TABLE == 5 && GR_TABLE_LINES == 12);
    g_o.tri = g_tri, g_o.triCap = GR_MAX_TRI, g_o.lab = g_lab, g_o.labCap = GR_MAX_LABEL;
    for (mask = 0; mask < 256; mask += 5) {   // every kind of mix of changed lines (and 255 below)
        int changed = 0;
        TblFill(&in, mask, 36.0f, 472.0f);
        GrBuild(&in, &g_o);
        for (i = 0; i < 8; ++i) changed += mask >> i & 1;
        CHECK(!g_o.overflow && !g_o.empty);
        CHECK(g_o.nLab == 3 + 3 * 8);                           // title + 2 heads + name, cell A, cell B per line (v3.81 G1: a line that stays shows both)
        CHECK(g_o.nLab <= 27 && g_o.nLab <= GR_MAX_LABEL);
        CHECK(g_o.nTri == 2 + 2 * changed);                     // the panel and ONE marker quad (2 triangles) per changed line
        CHECK((g_tri[0].c >> 24) < 255 && (g_tri[1].c >> 24) < 255 && g_tri[0].ent == -1 && g_tri[1].ent == -1);
        for (i = 2, n = 0; i < g_o.nTri; ++i) {
            CHECK(g_tri[i].ent >= 0 && g_tri[i].ent < 8 && (mask >> g_tri[i].ent & 1) && (g_tri[i].c >> 24) == 255);   // only changed lines, opaque
            CHECK(g_tri[i].c == GrGroupRgb(g_tri[i].ent % GR_GROUPS));
            ++n;
        }
        CHECK(n == 2 * changed);
    }
    TblFill(&in, 0xFF, 36.0f, 472.0f);
    GrBuild(&in, &g_o);
    CHECK(g_o.nLab == 27 && g_o.nTri == 2 + 16);
    for (i = 0; i < g_o.nLab; ++i) CHECK(TblFontOk(g_lab[i].text) && g_lab[i].scale == 2);
    // the columns: x + 24 names, + 204 NOW, + 324 "> cell B"; the heads over NOW (+ 204) and the cell B itself (+ 348); lines 18 apart from the title
    CHECK((l = TblFind(&g_o, 36.0f + 8.0f, 235.0f)) && !strcmp(l->text, "SCARCE WOULD CHANGE 2 OF 8"));
    CHECK((l = TblFind(&g_o, 36.0f + 204.0f, 235.0f + 18.0f)) && !strcmp(l->text, "NOW"));
    CHECK((l = TblFind(&g_o, 36.0f + 348.0f, 235.0f + 18.0f)) && !strcmp(l->text, "SCARCE"));
    for (i = 0; i < 8; ++i) {
        const float ly = 235.0f + 36.0f + 18.0f * (float)i;
        CHECK((l = TblFind(&g_o, 36.0f + 24.0f, ly)) && !strcmp(l->text, in.e[i].name));
        CHECK((l = TblFind(&g_o, 36.0f + 204.0f, ly)) && !strcmp(l->text, in.cellA[i]));
        CHECK((l = TblFind(&g_o, 36.0f + 324.0f, ly)) && l->text[0] == '>' && l->text[1] == ' ' && !strcmp(l->text + 2, in.cellB[i]));
    }
    // a line that stays: dim, its NOW cell only, no marker and no "> ..." label
    TblFill(&in, 0x02, 36.0f, 472.0f);
    GrBuild(&in, &g_o);
    CHECK(g_o.nLab == 27 && g_o.nTri == 4);
    CHECK((l = TblFind(&g_o, 36.0f + 24.0f, 235.0f + 36.0f)) && l->c == GR_TEXTD);          // DROP RATE stays: dim
    CHECK((l = TblFind(&g_o, 36.0f + 24.0f, 235.0f + 36.0f + 18.0f)) && l->c == GR_TEXT);   // ENEMY DROPS changes: bright
    CHECK((l = TblFind(&g_o, 36.0f + 324.0f, 235.0f + 36.0f)) && l->c == GR_TEXTD && !strcmp(l->text, "  X0.5"));   // v3.81 G1: dim, no \">\"
    // v3.81 G1: a rectangle too short for 8 lines drops the last lines (y1 = 234 + 100: heads end at 271, so 3 lines of 18)
    TblFill(&in, 0xFF, 36.0f, 472.0f);
    in.h = 100.0f;
    GrBuild(&in, &g_o);
    CHECK(g_o.nLab == 3 + 3 * 3 && !g_o.overflow);
    for (i = 0; i < g_o.nLab; ++i) CHECK(g_lab[i].y + 14.0f <= in.y + in.h);
    TblFill(&in, 0x02, 36.0f, 472.0f);
    GrBuild(&in, &g_o);
    CHECK(g_tri[2].y[0] >= 235.0f + 36.0f + 18.0f && g_tri[2].y[2] <= 235.0f + 36.0f + 36.0f);   // the marker sits beside line 2
    // the marker is 8 x 8 at x + 8
    {
        float x0 = 1e9f, x1 = -1e9f, y0 = 1e9f, y1 = -1e9f;
        for (i = 2; i < 4; ++i)
            for (k = 0; k < 3; ++k) {
                if (g_tri[i].x[k] < x0) x0 = g_tri[i].x[k];
                if (g_tri[i].x[k] > x1) x1 = g_tri[i].x[k];
                if (g_tri[i].y[k] < y0) y0 = g_tri[i].y[k];
                if (g_tri[i].y[k] > y1) y1 = g_tri[i].y[k];
            }
        CHECK(x0 == 44.0f && x1 == 52.0f && y1 - y0 == 8.0f);
    }
    // the panel width: cell B is 9 characters in a 472 wide panel, cut to 7 in a 440 wide one ("> " + the cell fills the room to the edge)
    TblFill(&in, 0x80, 36.0f, 472.0f);
    in.cellB[7] = "ABCDEFGHI";
    GrBuild(&in, &g_o);
    CHECK((l = TblFind(&g_o, 36.0f + 324.0f, 235.0f + 36.0f + 18.0f * 7.0f)) && !strcmp(l->text, "> ABCDEFGHI"));
    TblFill(&in, 0x80, 36.0f, 440.0f);
    in.cellB[7] = "ABCDEFGHI";
    GrBuild(&in, &g_o);
    CHECK((l = TblFind(&g_o, 36.0f + 324.0f, 235.0f + 36.0f + 18.0f * 7.0f)) && !strcmp(l->text, "> ABCDE.."));
    // cell and name limits: a 14 character name and 9 character cells are whole; longer ones are cut with ".."
    TblFill(&in, 0x01, 36.0f, 472.0f);
    in.e[0].name = "ABCDEFGHIJKLMNOPQRST", in.cellA[0] = "ABCDEFGHIJKL";
    GrBuild(&in, &g_o);
    CHECK((l = TblFind(&g_o, 36.0f + 24.0f, 235.0f + 36.0f)) && strlen(l->text) == 14 && !strcmp(l->text + 12, ".."));
    CHECK((l = TblFind(&g_o, 36.0f + 204.0f, 235.0f + 36.0f)) && strlen(l->text) == 9 && !strcmp(l->text + 7, ".."));
    // every scale, a NULL title / heads / cells, n out of range: valid output inside the rectangle
    for (u = 1; u <= 3; ++u) {
        static const int ns[4] = { 0, 1, 8, 1000 };
        for (k = 0; k < 4; ++k) {
            TblFill(&in, 0xFF, 36.0f, 472.0f);
            in.scale = u, in.n = ns[k];
            if (k == 1) in.title = NULL, in.head[0] = in.head[1] = NULL, in.cellA[0] = NULL, in.cellB[0] = NULL, in.e[0].name = NULL;
            GrBuild(&in, &g_o);
            CHECK(!g_o.overflow && g_o.nLab <= 27);
            for (i = 0; i < g_o.nTri; ++i)
                for (n = 0; n < 3; ++n) CHECK(g_tri[i].x[n] >= 36.0f && g_tri[i].x[n] <= 508.0f && g_tri[i].y[n] >= 234.0f && g_tri[i].y[n] <= 416.0f);
            for (i = 0; i < g_o.nLab; ++i)
                CHECK(g_lab[i].x >= 36.0f && g_lab[i].x + GrTextW(g_lab[i].text, g_lab[i].scale) <= 508.0f + 0.01f && g_lab[i].y >= 234.0f &&
                      g_lab[i].y + 7.0f * (float)g_lab[i].scale <= 416.0f + 0.01f);
        }
    }
    // the ten lines of scale 2 fit the 182 pixel height with their bottom line inside it
    TblFill(&in, 0xFF, 36.0f, 472.0f);
    GrBuild(&in, &g_o);
    CHECK((l = TblFind(&g_o, 36.0f + 24.0f, 235.0f + 36.0f + 18.0f * 7.0f)) && l->y + 14.0f <= 234.0f + 182.0f);
}

// v3.81 G3: Bars' section headers (HEAL / AMMO / CHARMS / WEAPONS) under the floor, dividers, and a bright outline round each hand-set bar
static int HasLab(const char *t)
{
    int i;
    for (i = 0; i < g_o.nLab; ++i)
        if (!strcmp(g_lab[i].text, t)) return 1;
    return 0;
}

// ---------------------------------------------------------------- v3.83 DS (R3): the drops-only second pie
static const double kTwoPi = 2.0 * 3.14159265358979;

// ---------------------------------------------------------------- v3.85 COL: the rarity palette
// GrIn.pal = GR_PAL_RARITY (Item Rarity, Enemy Drops, Fine Tune) draws the five rarity colours and a darker No Drop; GR_PAL_STD (0: every
// other page, and the zeroed default) draws exactly what v3.84.1 drew (test\graph_dump.c's compare against that version's dump: byte-equal).
static unsigned Lum(unsigned c) { return (unsigned)((c >> 16 & 255u) * 299u + (c >> 8 & 255u) * 587u + (c & 255u) * 114u); }
static void RarityPalette(void)
{
    static const char kTitle[] = "Hummer  C 11.45 U 0.5 R 0.05 L 0 M 0";
    static GrIn a, b;
    static GrTri ta[GR_MAX_TRI + 8];
    static GrLabel la[GR_MAX_LABEL + 8];
    static GrOut oa;
    int i, j, k, pr, nt, nl;
    // the table: pairwise different, the rest darker than today's, Common white
    CHECK(kGrRarity[0] == 0xFFF4F4F4u && kGrRarity[1] == 0xFF3CBE50u && kGrRarity[2] == 0xFF2F6AEEu && kGrRarity[4] == 0xFFFFD52Au && kGrRarity[5] == 0xFFC98CFFu);
    for (i = 0; i < GR_GROUPS; ++i) {
        CHECK((kGrRarity[i] >> 24) == 255u && kGrRarity[i] != GR_REST_RARITY && kGrRarity[i] != GR_REST);
        for (j = i + 1; j < GR_GROUPS; ++j) CHECK(kGrRarity[i] != kGrRarity[j]);
    }
    {   // v3.86 LT: the class words' colour for the game's text (0x00BBGGRR, 0x80 = full): red low, blue high, each half the graph's
        const unsigned rare = GrTextBgr(kGrRarity[2]), leg = GrTextBgr(kGrRarity[4]);
        CHECK((rare >> 16 & 255u) > (rare & 255u) + 60u);  // Rare: blue
        CHECK((leg & 255u) > (leg >> 16 & 255u) + 60u && (leg >> 8 & 255u) > (leg >> 16 & 255u) + 60u);  // Legendary: yellow
        CHECK(rare == 0x773517u && leg == 0x156A7Fu);
        for (i = 0; i < GR_GROUPS; ++i) {  // (the five words Common .. Mythic and group 3)
            const unsigned c = kGrRarity[i], t = GrTextBgr(c);
            CHECK(t <= 0x7F7F7Fu && (t & 255u) == (c >> 16 & 255u) / 2u && (t >> 8 & 255u) == (c >> 8 & 255u) / 2u && (t >> 16 & 255u) == (c & 255u) / 2u);
        }
    }
    CHECK(Lum(GR_REST_RARITY) < Lum(GR_REST) && Lum(GR_REST_RARITY) * 10u < Lum(GR_REST) * 8u);   // clearly darker (20 % or more)
    CHECK(Lum(kGrRarity[0]) > 200u * 1000u && Lum(GR_REST_RARITY) > Lum(GR_TRACK));   // white reads beside it; it still shows on the panel
    CHECK(GrGroupRgb(0) == 0xFFF0A030u && GrPalRgb(NULL, 2) == GrGroupRgb(2) && GrRestRgb(NULL) == GR_REST);   // the standard palette is untouched
    // the rarity palette changes colours only, never geometry; the default (pal 0) draws no rarity colour
        for (nt = 0; nt < 3; ++nt) {
            const int n = nt == 0 ? 6 : nt == 1 ? 34 : 3;
            Fill(&a, GR_PIE, n, 12.0, nt == 2 ? 1 : -1, 1 + nt % 3, 0.0f, 0.0f, 440.0f, 160.0f);
            for (i = 0; i < n; ++i) a.e[i].group = i % GR_GROUPS, a.e[i].v = 1.0 + (double)(i % 7);
            for (i = 0; i < GR_GROUPS; ++i) a.groupName[i] = "grp";
            a.restName = "No Drop", a.title = "Item Rarity: an average kill";
            b = a, b.pal = GR_PAL_RARITY;
            oa.tri = ta, oa.triCap = GR_MAX_TRI, oa.lab = la, oa.labCap = GR_MAX_LABEL;
            GrBuild(&a, &oa);
            nl = oa.nLab;
            g_o.tri = g_tri, g_o.triCap = GR_MAX_TRI, g_o.lab = g_lab, g_o.labCap = GR_MAX_LABEL;
            GrBuild(&b, &g_o);
            CHECK(g_o.nTri == oa.nTri && g_o.nLab == nl && g_o.overflow == oa.overflow && g_o.empty == oa.empty);   // an ordinary title: not split
            for (i = 0; i < oa.nTri && i < g_o.nTri; ++i) {
                CHECK(ta[i].ent == g_tri[i].ent && ta[i].x[0] == g_tri[i].x[0] && ta[i].y[0] == g_tri[i].y[0] && ta[i].x[2] == g_tri[i].x[2] && ta[i].y[2] == g_tri[i].y[2]);
                for (k = 0; k < GR_GROUPS; ++k) CHECK(ta[i].c != kGrRarity[k] || (ta[i].c == GR_PANEL));   // pal 0: no rarity colour (the shades differ)
                CHECK(ta[i].c != GR_REST_RARITY);
            }
            for (i = 0; i < nl; ++i) CHECK(!strcmp(la[i].text, g_lab[i].text) && la[i].x == g_lab[i].x && la[i].y == g_lab[i].y);
            {   // the rest part: the darker grey, the entries' groups in the rarity colours
                int rest = 0, ent = 0;
                for (i = 0; i < g_o.nTri; ++i) {
                    if (g_tri[i].ent == n) { CHECK(g_tri[i].c == GR_REST_RARITY); ++rest; }
                    for (k = 0; k < GR_GROUPS; ++k) CHECK(g_tri[i].c != kGrGroup[k] && g_tri[i].c != GrScale(kGrGroup[k], 0.82f));   // none of the standard colours
                    if (g_tri[i].ent >= 0 && g_tri[i].ent < n) {   // an entry's slice / bar: its group's rarity colour (the shade of the alternate, the pick mix)
                        const unsigned base = kGrRarity[g_tri[i].ent % GR_GROUPS];
                        if (g_tri[i].c == base || g_tri[i].c == GrScale(base, 0.82f) || g_tri[i].c == GrScale(base, 0.80f) || g_tri[i].c == GrMix(base, GR_PICK, 0.45f)) ++ent;
                    }
                }
                CHECK(rest > 0 && ent > 0);
            }
        }
    // Enemy Drops' title: the five letters in their rarity's colour, every piece on the title's own character grid (6 u an advance), nothing else moves
    for (pr = 0; pr < 2; ++pr)
        for (i = 1; i <= 1; ++i) {   // (the pages draw at scale 1; at 2 and 3 the 36 characters no longer fit 440 units and the title is cut, as before)
            const int u = i;
            static const int kGrp[5] = { 0, 1, 2, 4, 5 };
            const char *let = "CURLM";
            char joined[96];
            int nlet = 0, len = (int)strlen(kTitle);
            Fill(&a, GR_PIE, 6, 12.0, -1, u, 0.0f, 0.0f, 440.0f, 160.0f);
            for (j = 0; j < 6; ++j) a.e[j].group = j % GR_GROUPS, a.e[j].v = 1.0 + j;
            a.title = kTitle, a.pal = pr ? GR_PAL_RARITY : GR_PAL_STD;
            GrBuild(&a, &g_o);
            CHECK(!g_o.overflow);
            if (!pr) {   // standard: one title label as before
                CHECK(!strcmp(g_lab[0].text, kTitle) && g_lab[0].c == GR_TEXT);
                continue;
            }
            memset(joined, ' ', sizeof joined), joined[len] = 0;
            for (j = 0; j < g_o.nLab; ++j) {
                const GrLabel *l = &g_lab[j];
                int at, m;
                if (l->y != g_lab[0].y) continue;   // the title row only
                at = (int)((l->x - g_lab[0].x) / (float)(PERF_ADV * u) + 0.5f);
                CHECK(l->scale == u && l->x == g_lab[0].x + (float)(at * PERF_ADV * u) && at >= 0 && at + (int)strlen(l->text) <= len);
                for (m = 0; l->text[m] && at + m < len; ++m) joined[at + m] = l->text[m];
                if (strlen(l->text) == 1 && strchr(let, l->text[0])) {
                    const int idx = (int)(strchr(let, l->text[0]) - let);
                    CHECK(l->c == kGrRarity[kGrp[idx]]); ++nlet;
                } else {
                    CHECK(l->c == GR_TEXT);
                }
            }
            CHECK(nlet == 5 && !strcmp(joined, kTitle));   // together the original text, in place
        }
    // a title that is not that pattern and a title with only some letters stay one label
    Fill(&a, GR_PIE, 6, 12.0, -1, 1, 0.0f, 0.0f, 440.0f, 160.0f);
    for (j = 0; j < 6; ++j) a.e[j].group = j % GR_GROUPS, a.e[j].v = 1.0 + j;
    a.pal = GR_PAL_RARITY, a.title = "Tough Sniffer: any item 3.2 %  1 IN 31";
    GrBuild(&a, &g_o);
    CHECK(!strcmp(g_lab[0].text, a.title) && g_lab[0].c == GR_TEXT);
    a.title = "Sniffer  C 1 U 2 R 3";
    GrBuild(&a, &g_o);
    CHECK(!strcmp(g_lab[0].text, a.title) && g_lab[0].c == GR_TEXT);
    a.title = "Drop Rate Off: no drops";
    GrBuild(&a, &g_o);
    CHECK(!strcmp(g_lab[0].text, a.title));
    // a tiny label cap: the split falls back to one label (never overflows because of it)
    Fill(&a, GR_PIE, 6, 12.0, -1, 1, 0.0f, 0.0f, 440.0f, 160.0f);
    for (j = 0; j < 6; ++j) a.e[j].group = j % GR_GROUPS, a.e[j].v = 1.0 + j;
    a.pal = GR_PAL_RARITY, a.title = kTitle;
    g_o.tri = g_tri, g_o.triCap = GR_MAX_TRI, g_o.lab = g_lab, g_o.labCap = 8;
    GrBuild(&a, &g_o);
    CHECK(!strcmp(g_lab[0].text, kTitle) && g_lab[0].c == GR_TEXT);
    g_o.labCap = GR_MAX_LABEL;
    // an out-of-range pal is the standard one
    a.pal = 7;
    GrBuild(&a, &g_o);
    CHECK(!strcmp(g_lab[0].text, kTitle));
}

int main(void)
{
    Sweep();
    Angles();
    PieAngles();
    Caps();
    Labels();
    Formats();
    Pixels();
    PageGate();
    TestTable();
    RarityPalette();
    printf("graph_sim_test: %d checks, %d failed; GR_MAX_TRI %d GR_MAX_LABEL %d, sizeof GrIn %d GrOut %d\n", g_checks, g_fail, GR_MAX_TRI,
           GR_MAX_LABEL, (int)sizeof(GrIn), (int)sizeof(GrOut));
    printf("%s\n", g_fail ? "FAILED" : "all passed");
    return g_fail ? 1 : 0;
}
