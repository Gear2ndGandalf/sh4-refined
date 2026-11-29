// v3.62 DS362: the monitor list while the game runs, the pure rules (monwatch.inc; test\monwatch_test.c).
// USER_FEEDBACK_v361.md issue 5 (the user, 21:56): "When connecting back my 2nd monitor it becomes impossible to move it
// since our Display option disappeared." The session started with one monitor (log 20:55:22: "monitor 1: Main
// \\.\DISPLAY13"), so v3.61 built Options > Display without the Monitor row (built once, only with 2+ monitors at start)
// and never listed the monitors again. Now the list is read again when Windows says the display set changed
// (WM_DISPLAYCHANGE, WM_DEVICECHANGE) and by a 1 s check of the monitors' names and places; the Monitor row is always
// there (with Display Mode) and is grey while one monitor is connected.
//
// Everything here is plain C without Windows calls: the monitor entry, the order of the list (the v3.19.0 rule), the
// remembered choice (the v1.7 rule: MonitorPath, a unique MonitorName, the GDI name; a plain number = \\.\DISPLAYn), a
// monitor found again in a new list, the cheap signature the watch compares, the Options byte remap, the debounce.
#ifndef MONWATCH_SIM_H
#define MONWATCH_SIM_H

#include <string.h>
#include <stdlib.h>

#define MW_DEV 32           // CCHDEVICENAME
#define MW_NAME 128
#define MW_PATH 260         // MAX_PATH
#define MW_MAX 16           // MON_MAX: more monitors are not listed
#define MW_POLL_MS 1000     // the watch compares the monitors' signature this often
#define MW_SETTLE_MS 400    // after a WM_DISPLAYCHANGE / WM_DEVICECHANGE the list is read this much later (Windows sends several)

typedef struct {
    char dev[MW_DEV];       // \\.\DISPLAYn
    char name[MW_NAME];     // EDID name (DisplayConfig), else the monitor's device string
    char path[MW_PATH];     // monitor device interface path
    int num;                // n of \\.\DISPLAYn (0 if none)
    int primary;
    long rc[4];             // left, top, right, bottom (GetMonitorInfo)
} MwMon;

static int MwIEq(const char *a, const char *b)  // ASCII, case-insensitive
{
    for (;; ++a, ++b) {
        const char x = (char)(*a >= 'A' && *a <= 'Z' ? *a + 32 : *a), y = (char)(*b >= 'A' && *b <= 'Z' ? *b + 32 : *b);
        if (x != y) return 0;
        if (!x) return 1;
    }
}

// \\.\DISPLAYn -> n (0 when the name has no number)
static int MwDevNum(const char *dev)
{
    static const char kPre[] = "\\\\.\\DISPLAY";
    size_t i;
    for (i = 0; i < sizeof kPre - 1; ++i) {
        const char c = dev[i] >= 'a' && dev[i] <= 'z' ? (char)(dev[i] - 32) : dev[i];
        if (c != kPre[i]) return 0;
    }
    return atoi(dev + sizeof kPre - 1);
}

// The list order (v3.19.0, user item 5): the primary first, then the Windows GDI number; ranks Main, Second, ...
static int MwCmp(const void *a, const void *b)
{
    const MwMon *x = (const MwMon *)a, *y = (const MwMon *)b;
    const int nx = x->num ? x->num : 1000, ny = y->num ? y->num : 1000;
    int i;
    if (x->primary != y->primary) return x->primary ? -1 : 1;
    if (nx != ny) return nx - ny;
    for (i = 0; x->dev[i] || y->dev[i]; ++i) {  // (the same order as _stricmp)
        const int cx = x->dev[i] >= 'A' && x->dev[i] <= 'Z' ? x->dev[i] + 32 : (unsigned char)x->dev[i];
        const int cy = y->dev[i] >= 'A' && y->dev[i] <= 'Z' ? y->dev[i] + 32 : (unsigned char)y->dev[i];
        if (cx != cy) return cx - cy;
    }
    return 0;
}

static int MwPrimary(const MwMon *m, int n)
{
    int k;
    for (k = 0; k < n; ++k)
        if (m[k].primary) return k;
    return 0;
}

// The remembered monitor in list m (n entries), by the v1.7 rules (MonInit at start, and now every new list): -1 = the
// primary one (Monitor empty or 0, or the remembered one is not attached). *how says which rule found it (for the log).
static int MwMatchIni(const MwMon *m, int n, const char *monIni, const char *nameIni, const char *pathIni, const char **how)
{
    const char *c;
    int k, sel = -1, digits = 1;
    const char *h = "the primary monitor (Monitor=0)";
    for (c = monIni; *c; ++c)
        if (*c < '0' || *c > '9') digits = 0;
    if (!monIni[0] || !strcmp(monIni, "0")) {
        sel = -1;
    } else if (digits) {
        for (k = 0; k < n && sel < 0; ++k)
            if (m[k].num == atoi(monIni)) sel = k, h = "by its number (Monitor=n)";
        if (sel < 0) h = "the primary monitor: no \\\\.\\DISPLAYn with that number";
    } else {
        for (k = 0; k < n && sel < 0 && pathIni[0]; ++k)
            if (MwIEq(m[k].path, pathIni)) sel = k, h = "by its device path (MonitorPath)";
        if (sel < 0 && nameIni[0]) {
            int hits = 0, hit = -1;
            for (k = 0; k < n; ++k)
                if (MwIEq(m[k].name, nameIni)) ++hits, hit = k;
            if (hits == 1) sel = hit, h = "by its name (MonitorName)";
        }
        for (k = 0; k < n && sel < 0; ++k)
            if (MwIEq(m[k].dev, monIni)) sel = k, h = "by its GDI name (Monitor)";
        if (sel < 0) h = "the primary monitor: the remembered one is not attached";
    }
    if (how) *how = h;
    return sel;
}

// Monitor `old` in a new list: by its device path when it has one (the GDI name \\.\DISPLAYn can move to another screen
// when one is plugged in or out), else by its GDI name; -1 = gone.
static int MwFind(const MwMon *m, int n, const MwMon *old)
{
    int k;
    for (k = 0; k < n; ++k)
        if (old->path[0] ? MwIEq(m[k].path, old->path) : MwIEq(m[k].dev, old->dev)) return k;
    return -1;
}

// 1 when the two lists name the same monitors in the same places (names, paths, rectangles, primary)
static int MwSameList(const MwMon *a, int na, const MwMon *b, int nb)
{
    int k, i;
    if (na != nb) return 0;
    for (k = 0; k < na; ++k) {
        if (strcmp(a[k].dev, b[k].dev) || strcmp(a[k].name, b[k].name) || strcmp(a[k].path, b[k].path) ||
            a[k].primary != b[k].primary)
            return 0;
        for (i = 0; i < 4; ++i)
            if (a[k].rc[i] != b[k].rc[i]) return 0;
    }
    return 1;
}

// The watch's cheap signature: the GDI names and rectangles of the monitors, in any order (EnumDisplayMonitors'
// order is not promised), plus their count. The game thread stores the one of the list it adopted.
static unsigned long MwHashOne(const char *dev, long l, long t, long r, long b, int primary)
{
    unsigned long h = 2166136261u;
    const long v[5] = { l, t, r, b, primary };
    int i, k;
    for (; *dev; ++dev) h = (h ^ (unsigned char)(*dev >= 'A' && *dev <= 'Z' ? *dev + 32 : *dev)) * 16777619u;
    for (i = 0; i < 5; ++i)
        for (k = 0; k < 4; ++k) h = (h ^ (unsigned char)((unsigned long)v[i] >> (8 * k))) * 16777619u;
    return h;
}
static unsigned long MwSigOf(const MwMon *m, int n)
{
    unsigned long s = 0x9E3779B9u * (unsigned long)(n + 1);
    int k;
    for (k = 0; k < n; ++k) s += MwHashOne(m[k].dev, m[k].rc[0], m[k].rc[1], m[k].rc[2], m[k].rc[3], m[k].primary);
    return s;
}

// An Options byte (monitor + 1; 0 or out of range = not chosen) after the list changed: map[old index] = the new index
// (-1 gone). A byte that named the monitor in force (oldSel) names the new one in force (newSel); one that named another
// monitor follows it when it is still there; anything else becomes newSel.
static int MwRemapByte(int b, const int *map, int oldN, int oldSel, int newSel)
{
    if (b < 1 || b > oldN || b - 1 == oldSel) return newSel + 1;
    return map[b - 1] >= 0 ? map[b - 1] + 1 : newSel + 1;
}

// The watch (100 .. 250 ms a turn): a hint from the window's messages is acted on MW_SETTLE_MS after the last one; the
// signature is compared every MW_POLL_MS. Tick arithmetic wraps (GetTickCount).
static int MwHintDue(unsigned long now, unsigned long hintT, int hint) { return hint && now - hintT >= MW_SETTLE_MS; }
static int MwPollDue(unsigned long now, unsigned long last) { return now - last >= MW_POLL_MS; }

// The Monitor row: grey and inert while fewer than two monitors are connected (its one value is Main)
static int MwRowGrey(int n) { return n < 2; }
static int MwRowCount(int n) { return n < 1 ? 1 : n > MW_MAX ? MW_MAX : n; }

#endif
