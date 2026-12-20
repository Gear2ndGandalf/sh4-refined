// hbhud_sim.h - v3.83 HB: Interface > Health Bars > Opacity and Placement (pure: no game, no D3D; test\hbhud_sim_test.c).
// Opacity: [Gameplay] HealthBarOpacity 100 .. 10 (steps of 10, default 100); one multiply on each bar's alpha (hudbars.inc
// HbEnemies, d->a); 100 % leaves the alpha untouched (no multiply at all: today's picture, bit for bit).
// Placement: [Gameplay] HealthBarPlacement Enemy (default: over each monster, as before) / HUD (a list at the right edge of the
// 3D view: at most HBH_MAX bars, the locked target first, then the nearest; the same bars the mode shows, the same look and
// filter themes; never hidden by the body stencil). The list's band (measured in staging\v383\NOTES_HB.md): below the curse
// rings (canvas y <= 100 of 448: Refined's ring 452,42 r 17, the small ring 414,36 r 10.5, their labels; Playable Eileen's
// ring at its default MeterX 452 / MeterY 42) and above the lower half (the item belt, subtitles, the message box); every
// stock HUD piece and Playable Eileen's plus sit on the left (hudbox_sim.h). Needs hbdraw_sim.h (a bar's size and reach).
#ifndef HBHUD_SIM_H
#define HBHUD_SIM_H
#include "hbdraw_sim.h"

#define HBO_N   10  // Opacity: row value 0 = 100 %, 1 = 90 %, .. 9 = 10 %
#define HBO_DEF 0
static int HboPct(int v) { return v >= 0 && v < HBO_N ? 100 - 10 * v : 100; }
// the ini number (10 .. 100) -> the row value; v3.83 FIX1 A1-2: a number between the steps rounds to the nearest 10 (half
// up: 55 -> 60 %), as the preset whitelist (preset_keys.h: any integer 10 .. 100) lets it through; 100 stays 100 (row 0,
// no multiply). Outside 10 .. 100: *ok = 0 and the default (100 %)
static int HboFromPct(int pct, int *ok)
{
    const int good = pct >= 10 && pct <= 100;
    if (ok) *ok = good;
    return good ? (100 - (pct + 5) / 10 * 10) / 10 : HBO_DEF;
}
// a bar's alpha at Opacity v: 100 % (or a broken v) returns a itself, else a x the share
static float HboApply(float a, int v) { return v > 0 && v < HBO_N ? a * ((float)HboPct(v) * 0.01f) : a; }

enum { HBP_ENEMY, HBP_HUD, HBP_N };  // Placement (ini words Enemy / HUD)

#define HBH_MAX     4        // the list's most bars
#define HBH_TOP_K   0.30f    // the first bar's foot below the 3D view's top (in view heights)
#define HBH_PITCH_K 0.062f   // foot to foot (in back-buffer heights)
#define HBH_EDGE_K  0.025f   // the gap between the bar's marks and the view's right edge (in back-buffer heights)
#define HBH_GAP_PX  2.0f     // below the revive bar (pixel units)

// up to HBH_MAX of the n bars: the locked one first, then the nearest; equal distances keep their index order. out[] gets
// the indexes in list order; returns how many.
static int HbhPick(const float *dist, const int *locked, int n, int *out)
{
    int i, j, m = 0, lockAt = -1, used[64];
    if (n <= 0 || !dist || !locked || !out) return 0;
    if (n > 64) n = 64;
    for (i = 0; i < n; ++i) {
        used[i] = 0;
        if (locked[i] && lockAt < 0) lockAt = i;
    }
    if (lockAt >= 0) out[m++] = lockAt, used[lockAt] = 1;
    while (m < HBH_MAX) {
        int best = -1;
        for (j = 0; j < n; ++j)
            if (!used[j] && (best < 0 || dist[j] < dist[best])) best = j;
        if (best < 0) break;
        out[m++] = best, used[best] = 1;
    }
    return m;
}

// slot i's bar: its centre x and foot y (the bar's bottom, as HbdIn x / y), right-aligned by the bar's own width and reach
static void HbhSlot(int i, int boss, float vx, float vy, float vw, float vh, float H, float *x, float *foot)
{
    *x = vx + vw - HBH_EDGE_K * H - HbdReach(H, boss) - 0.5f * HbdBarW(H, boss);
    *foot = vy + HBH_TOP_K * vh + (float)i * HBH_PITCH_K * H;
}
// slot i's whole drawing: the bar with its marks either side, the scale / flames above (HBD_TOP_K), the revive bar below
// (x0, y0, x1, y1 in pixels)
static void HbhSlotRect(int i, int boss, float vx, float vy, float vw, float vh, float H, float r[4])
{
    const float px = H / 1080.0f > 1.0f ? H / 1080.0f : 1.0f;
    float x, f;
    HbhSlot(i, boss, vx, vy, vw, vh, H, &x, &f);
    r[0] = x - 0.5f * HbdBarW(H, boss) - HbdReach(H, boss);
    r[2] = x + 0.5f * HbdBarW(H, boss) + HbdReach(H, boss);
    r[1] = f - HBD_TOP_K * H;
    r[3] = f + 4.0f * px + HbdRevH(H) + HBH_GAP_PX * px;
}
#endif
