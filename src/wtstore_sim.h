// v3.65 RZ365R: the weight store's pure part (no game memory, no ini calls): the three ini sections' names and notes, the
// section text one WritePrivateProfileSectionA writes (the note, the entries by WtFormat, the hidden ClassTilt kept), the
// log texts (what an edit or a read changed, a list's top shares), and the session's draw tally. src\wtstore.inc runs it;
// test\rzset_test.c tests it (also through the real GetPrivateProfileSectionA / WritePrivateProfileSectionA on a scratch
// ini). Spec: staging\v365_rando\DESIGN.md r4 sections 1, 2, 8, 9.
#ifndef WTSTORE_SIM_H
#define WTSTORE_SIM_H
#include <stdio.h>
#include <string.h>
#include "weights_sim.h"

static const char *const kWtSect[WT_LISTS] = { "RandomizerItems", "RandomizerEnemies", "SupplyWeights" };
static const char *const kWtListName[WT_LISTS] = { "Item Types", "Enemy Types", "Supply Weights" };
// the comment line each written section starts with (a ';' line inside the section: GetPrivateProfileSectionA never
// returns it, WtParse skips it; WritePrivateProfileSectionA keeps the next section's notes, which stand before its header)
static const char *const kWtSectNote[WT_LISTS] = {
    "; Item Types (Options > Gameplay > Randomizer > Item Types): each item's share in percent, two decimals. Other "
    "numbers are read as ratios; 0 never. Written by the menu.",
    "; Enemy Types (Options > Gameplay > Randomizer > Enemy Types): each enemy's share in percent, two decimals. Other "
    "numbers are read as ratios; 0 never. Written by the menu.",
    "; Supply Weights (Options > Gameplay > Items > Supply Weights): each item's share of a drop in percent, two "
    "decimals. Other numbers are read as ratios; 0 never. Written by the menu.",
};

// The section text: the note, then "Key=value\0" per entry (WtFormat), then "ClassTilt=t\0" for Supply Weights when the
// hidden key is kept (it was in the file, or it is not 1), then the final "\0". Returns the bytes used including the
// final "\0" (what WritePrivateProfileSectionA reads), 0 = the buffer is too small.
static unsigned WtSectBuild(int list, const unsigned *s, int classTilt, int tiltKeep, char *buf, unsigned size)
{
    const unsigned nl = (unsigned)strlen(kWtSectNote[list < 0 || list >= WT_LISTS ? 0 : list]) + 1u;
    unsigned o;
    if (list < 0 || list >= WT_LISTS || size < nl + 2u) return 0;
    memcpy(buf, kWtSectNote[list], nl);  // (with its '\0')
    o = WtFormat(list, s, buf + nl, size - nl);
    if (!o) return 0;
    o += nl;  // the offset of the final '\0'
    if (list == WT_SUPPLY && (tiltKeep || classTilt != 1)) {
        char t[24];
        const int k = sprintf_s(t, sizeof t, "ClassTilt=%d", classTilt);
        if (k <= 0 || o + (unsigned)k + 2u > size) return 0;
        memcpy(buf + o, t, (size_t)k + 1u);
        o += (unsigned)k + 1u;
        buf[o] = 0;
    }
    return o + 1u;
}

// "Drink 21.21 -> 31.21, Kit 13.06 -> 9.5, ... (+3 more)": the entries of b that differ from a (bp as the ini writes
// them). Returns the count that differ (0: out = "no change").
static int WtDiffText(int list, const unsigned *a, const unsigned *b, char *out, int size, int maxShown)
{
    const int n = WtListN(list);
    int i, c = 0, o = 0, k;
    if (size <= 0) return 0;
    out[0] = 0;
    int shown = 0;
    for (i = 0; i < n; ++i) {
        char va[16], vb[16];
        if (a[i] == b[i]) continue;
        ++c;
        if (shown >= maxShown || o >= size - 48) continue;  // (counted, not shown: the "more" note says how many)
        WtFormatValue(a[i], va, sizeof va);
        WtFormatValue(b[i], vb, sizeof vb);
        k = _snprintf_s(out + o, (size_t)(size - o), _TRUNCATE, "%s%s %s -> %s", o ? ", " : "", WtKey(list, i), va, vb);
        if (k < 0) {
            out[o] = 0;
            continue;
        }
        o += k, ++shown;
    }
    if (!c) sprintf_s(out, (size_t)size, "no change");
    else if (c > shown && o < size - 16) sprintf_s(out + o, (size_t)(size - o), " (+%d more)", c - shown);
    return c;
}

// the k largest shares of e (bp; ties to the lower index) as "Drink 21.2 %, Kit 13.1 %, ..." (shown tenths, Q7)
static void WtTopText(int list, const unsigned *e, int k, char *out, int size)
{
    const int n = WtListN(list);
    unsigned t[WT_N_MAX];
    unsigned char used[WT_N_MAX];
    int j, o = 0;
    if (size <= 0) return;
    out[0] = 0;
    if (n <= 0) return;
    WtShownTenths(e, n, t);
    memset(used, 0, sizeof used);
    for (j = 0; j < k; ++j) {
        int i, best = -1, w;
        char v[16];
        for (i = 0; i < n; ++i)
            if (!used[i] && e[i] && (best < 0 || e[i] > e[best])) best = i;
        if (best < 0) break;
        used[best] = 1;
        WtFormatShown((int)t[best], v, sizeof v);
        w = sprintf_s(out + o, (size_t)(size - o), "%s%s %s", o ? ", " : "", WtKey(list, best), v);
        if (w < 0) break;
        o += w;
        if (o >= size - 32) break;
    }
    if (!o) sprintf_s(out, (size_t)size, "none on");
}

// which named vector a stored list is (the start line): 1 the defaults, 2 the v3.64 compatibility vector (enemies), 0 the
// user's own
static int WtVecKind(int list, const unsigned *s)
{
    const int n = WtListN(list);
    const unsigned *def = WtDefaults(list);
    if (!n || !def) return 0;
    if (!memcmp(s, def, sizeof(unsigned) * (size_t)n)) return 1;
    if (list == WT_ENEMIES && !memcmp(s, kWtLEnemy, sizeof kWtLEnemy)) return 2;
    return 0;
}
static const char *const kWtVecKindName[3] = { "your own", "the defaults", "v3.64's enemy mix (L_enemy)" };

// the session's tally of one list's draws (the plans call WtNoteDraw with the effective shares they drew from): how often
// each entry was drawn against the mean of its effective share at those draws (DESIGN 9 "Session: per list a histogram")
typedef struct {
    unsigned draws;
    unsigned drawn[WT_N_MAX];
    unsigned long long eSum[WT_N_MAX];  // sum of e[i] (bp) over the draws
} WtTally;
static void WtTallyAdd(WtTally *t, int n, int i, const unsigned *e)
{
    int j;
    if (n <= 0 || n > WT_N_MAX || i < 0 || i >= n || t->draws == 0xFFFFFFFFu) return;
    ++t->draws;
    ++t->drawn[i];
    if (e)
        for (j = 0; j < n; ++j) t->eSum[j] += e[j];
}
// "812 draws: Drink 172 (21.2 % drawn, 21.0 % expected), ...": the k entries with the largest expected share
static void WtTallyText(int list, const WtTally *t, int k, char *out, int size)
{
    const int n = WtListN(list);
    unsigned char used[WT_N_MAX];
    int j, o;
    if (size <= 0) return;
    out[0] = 0;
    o = sprintf_s(out, (size_t)size, "%u draw(s)", t->draws);
    if (o < 0 || !t->draws || n <= 0) return;
    memset(used, 0, sizeof used);
    for (j = 0; j < k; ++j) {
        int i, best = -1, w;
        for (i = 0; i < n; ++i)
            if (!used[i] && (t->eSum[i] || t->drawn[i]) &&
                (best < 0 || t->eSum[i] > t->eSum[best] || (t->eSum[i] == t->eSum[best] && t->drawn[i] > t->drawn[best])))
                best = i;
        if (best < 0) break;
        used[best] = 1;
        w = sprintf_s(out + o, (size_t)(size - o), "%s %s %u (%.1f %% drawn, %.1f %% expected)", j ? "," : ":",
                      WtKey(list, best), t->drawn[best], 100.0 * t->drawn[best] / t->draws,
                      (double)t->eSum[best] / t->draws / 100.0);
        if (w < 0) break;
        o += w;
        if (o >= size - 64) break;
    }
}
#endif
