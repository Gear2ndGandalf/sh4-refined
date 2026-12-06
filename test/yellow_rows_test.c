// v3.70.1 P4 (QUEUE item 6): the changed-row yellow must see every Options row that has a value. RowChangedDraw answers per
// row by the row's ORIGIN (a stock record or an owner's origin page row); a row built by layout.inc OlSrcNew has none and
// used to answer 0 (Movies, Log Detail, Your Content, Your Cheats never turned yellow). The fix: OlSrcChanged (layout.inc)
// answers for every OlSrcNew source from its owner's Options-open snapshot (no default is copied: P3 may change Movies' or
// Menus' default and nothing here needs an edit). This test scans the sources (plain text, no game code):
//  1. every OLK_VALUE source of layout_sim.h's pages is an OlSrcIn source (it has an origin record) or an OlSrcNew source;
//  2. every OlSrcNew source has an OlSrcChanged case that tests a snapshot (a line with Snap or Changed);
//  3. the four rows the user named are value rows built by OlSrcNew and answered;
//  4. RowChangedDraw asks OlSrcChangedAt in its `op < 0` branch, and OlBuildPage stores each row's source.
// A new value row without either an origin or a yellow rule fails here. build: test\build_yellow_rows_test.cmd
#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

static int g_fail;
#define CHECK(c, ...) do { if (!(c)) { ++g_fail; printf("FAIL: " __VA_ARGS__); printf("\n"); } } while (0)

static char *ReadAll(const char *p)
{
    FILE *f = fopen(p, "rb");
    long n;
    char *b;
    if (!f) { printf("cannot open %s\n", p); exit(2); }
    fseek(f, 0, SEEK_END), n = ftell(f), fseek(f, 0, SEEK_SET);
    b = (char *)malloc((size_t)n + 1);
    if (fread(b, 1, (size_t)n, f) != (size_t)n) exit(2);
    b[n] = 0;
    fclose(f);
    return b;
}
// the text of the function starting at `head` (to the first line that begins with "}")
static char *Body(char *src, const char *head)
{
    char *s = strstr(src, head), *e;
    char *r;
    if (!s) { printf("no %s\n", head); exit(2); }
    e = strstr(s, "\n}");
    if (!e) exit(2);
    r = (char *)malloc((size_t)(e - s) + 2);
    memcpy(r, s, (size_t)(e - s) + 1);
    r[e - s + 1] = 0;
    return r;
}
#define MAXN 200
typedef struct { char n[MAXN][40]; int c; } Set;
static int Has(const Set *s, const char *n) { int i; for (i = 0; i < s->c; ++i) if (!strcmp(s->n[i], n)) return 1; return 0; }
static void Add(Set *s, const char *n) { if (!Has(s, n) && s->c < MAXN) strcpy(s->n[s->c++], n); }
// every OLS_NAME after a "case " in the text (a line's `case A: case B:` all count)
static void Cases(const char *t, Set *s)
{
    const char *p = t;
    while ((p = strstr(p, "case OLS_")) != NULL) {
        char n[40];
        int k = 0;
        p += 5;
        while ((isalnum((unsigned char)*p) || *p == '_') && k < 39) n[k++] = *p++;
        n[k] = 0;
        Add(s, n);
    }
}
// the sources of OLK_VALUE rows in layout_sim.h: OLV(OLS_X, OLV_M(OLS_X, OLV_S(OLS_X, OLR(OLK_VALUE, OLS_X, OLR_M / OLR_S / OLX(.., OLK_VALUE, OLS_X
static void ValueSrcs(const char *t, Set *s)
{
    const char *p = t;
    while ((p = strstr(p, "OLS_")) != NULL) {
        char n[40];
        const char *q = p;
        int k = 0, isValue = 0;
        while ((isalnum((unsigned char)*q) || *q == '_') && k < 39) n[k++] = *q++;
        n[k] = 0;
        // look back on the same line for the macro that holds it
        {
            const char *ls = p;
            while (ls > t && ls[-1] != '\n') --ls;
            if ((p - ls >= 4 && !strncmp(p - 4, "OLV(", 4)) || (p - ls >= 6 && (!strncmp(p - 6, "OLV_M(", 6) || !strncmp(p - 6, "OLV_S(", 6)))) isValue = 1;
            else if (p - ls >= 11 && !strncmp(p - 11, "OLK_VALUE, ", 11)) isValue = 1;
        }
        if (isValue && strcmp(n, "OLS_NONE")) Add(s, n);
        p = q;
    }
}
static int LineWith(const char *body, const char *label, const char *a, const char *b)  // the case's line holds a or b
{
    const char *p = strstr(body, label);
    const char *e;
    char line[400];
    size_t n;
    if (!p) return 0;
    e = strchr(p, '\n');
    n = e ? (size_t)(e - p) : strlen(p);
    if (n >= sizeof line) n = sizeof line - 1;
    memcpy(line, p, n), line[n] = 0;
    return strstr(line, a) || strstr(line, b);
}
int main(void)
{
    char *lay = ReadAll("../src/layout.inc"), *sim = ReadAll("../src/layout_sim.h"), *win = ReadAll("../src/sh4windowmod.c");
    char *bNew = Body(lay, "static int OlSrcNew("), *bChg = Body(lay, "static int OlSrcChanged("), *bIn = Body(lay, "static void OlSrcIn(");
    Set sNew = { {{0}}, 0 }, sChg = { {{0}}, 0 }, sIn = { {{0}}, 0 }, sVal = { {{0}}, 0 };
    int i, n;
    const char *must[2] = { "OLS_MOVIES", "OLS_LOGDETAIL" };  // v3.74 PACKS374: OLS_CUSTOM / OLS_CHEATS retired (no row)
    Cases(bNew, &sNew), Cases(bChg, &sChg), Cases(bIn, &sIn), ValueSrcs(sim, &sVal);
    printf("value sources %d, OlSrcIn %d, OlSrcNew %d, OlSrcChanged %d\n", sVal.c, sIn.c, sNew.c, sChg.c);
    CHECK(sVal.c > 50, "only %d value sources found (the scan is broken)", sVal.c);
    for (i = 0; i < sVal.c; ++i)
        CHECK(Has(&sIn, sVal.n[i]) || Has(&sNew, sVal.n[i]), "%s: a value row with neither an origin record (OlSrcIn) nor a built-here rule (OlSrcNew + OlSrcChanged)", sVal.n[i]);
    for (i = 0; i < sNew.c; ++i) {
        char label[60];
        CHECK(Has(&sChg, sNew.n[i]), "%s is built by OlSrcNew but OlSrcChanged has no case: its row never turns yellow", sNew.n[i]);
        sprintf(label, "case %s:", sNew.n[i]);
        if (Has(&sChg, sNew.n[i]))
            CHECK(LineWith(bChg, label, "Snap", "Changed"), "%s: OlSrcChanged's case does not test a snapshot", sNew.n[i]);
    }
    for (i = 0; i < sChg.c; ++i) CHECK(Has(&sNew, sChg.n[i]), "%s: OlSrcChanged case without an OlSrcNew source (dead)", sChg.n[i]);
    for (n = 0; n < 2; ++n)
        CHECK(Has(&sVal, must[n]) && Has(&sNew, must[n]) && Has(&sChg, must[n]), "%s: a named row must be a value row built here and answered", must[n]);
    {
        char *rc = Body(win, "static int __cdecl RowChangedDraw(");
        char *z = strstr(rc, "if (op < 0)");
        CHECK(z && strstr(z, "OlSrcChangedAt(lp, row)") && (!strstr(z, "row = orow") || strstr(z, "OlSrcChangedAt(lp, row)") < strstr(z, "row = orow")),
              "RowChangedDraw: the op < 0 branch must ask OlSrcChangedAt(lp, row) before row = orow");
        CHECK(strstr(lay, "g_olSrc[lp][n] = (BYTE)d->src") != NULL, "OlBuildPage does not store the row's source");
    }
    printf(g_fail ? "yellow_rows_test: %d FAILED\n" : "yellow_rows_test: all passed\n", g_fail);
    return g_fail ? 1 : 0;
}
