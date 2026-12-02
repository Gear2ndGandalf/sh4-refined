// v3.65 CH365E (DESIGN.md r4 13.0, R365-P4-001): the Special origin page's size, in ONE place. The page (OP_SPECIAL,
// gameplay.inc GpBuildPages) holds Death Presence, After Shock, Echo Doubles, Echo Count, Ghost Teleport, Spirit Key,
// Spirit Duration, Spirit Cooldown, Unbreakable and Discard Broken (10 rows) + Back. Every array sized by this page
// is sized from GP_SPECIAL_ROWS: gameplay.inc g_gpSpecialRow[GP_SPECIAL_MAP_N] (row -> GP index; the Back row's slot
// holds the sentinel -1) and sh4windowmod.c g_rowsSpecial[GP_SPECIAL_TAB_N] (7 dwords a row: the rows, Back, the end
// mark). A literal size for either array is a review defect. Pure: test\gpspecial_test.c includes it natively.
// Included by sh4windowmod.c on the line above g_rowsSpecial (after layout_sim.h, before gameplay.inc).
#ifndef GPSPECIAL_SIM_H
#define GPSPECIAL_SIM_H
#include "layout_sim.h"  // OL_MAX_ROWS (the page maximum, 11 rows)

#define GP_SPECIAL_ROWS 10                                 // the rows, Back not counted
#define GP_SPECIAL_MAP_N (GP_SPECIAL_ROWS + 1)             // g_gpSpecialRow: the rows + the Back row's sentinel
#define GP_SPECIAL_TAB_N ((GP_SPECIAL_ROWS + 1) * 7 + 1)   // g_rowsSpecial: the rows + Back, 7 dwords each, + the end mark

// The rows in GpBuildPages' order (the Spirit rows are spiritkey.inc SkFillRows' SK_ROWS = 3)
enum {
    GPS_DP,          // Death Presence (GP_DP)
    GPS_AI,          // After Shock (GP_AI)
    GPS_ECHO,        // Echo Doubles (GP_ECHO)
    GPS_ECHON,       // Echo Count (GP_ECHON)
    GPS_GT,          // Ghost Teleport (teleport.inc GtFillRow)
    GPS_SK_KEY,      // Spirit Key (spiritkey.inc SkFillRows, 3 rows)
    GPS_SK_DUR,      // Spirit Duration
    GPS_SK_COOL,     // Spirit Cooldown
    GPS_UNBREAK,     // Unbreakable (unbreakable.inc UbFillRow; layout: Gameplay > Combat)
    GPS_DISCARD,     // Discard Broken (discard.inc DcFillRow; layout: Gameplay > Items)
    GPS_N
};
typedef char GpSpecialCount[GPS_N == GP_SPECIAL_ROWS ? 1 : -1];          // the enum and the constant agree
typedef char GpSpecialPage[GP_SPECIAL_ROWS + 1 <= OL_MAX_ROWS ? 1 : -1];  // the rows + Back fit one page (no 11th row
                                                                          // without a page split)
typedef char GpSpecialTab[GP_SPECIAL_TAB_N == 78 && GP_SPECIAL_MAP_N == 11 ? 1 : -1];  // DESIGN 13.0's numbers

// A bounded model of GpBuildPages' writes into the row map (gpspecial_test): map[] holds cap entries; GpsMapPut writes
// map[*n] = v and advances when *n < cap, else counts an overflow (the writer v3.64's g_gpSpecialRow[8] lacked).
static int GpsMapPut(int *map, int cap, int *n, int v, int *overflow)
{
    if (*n < 0 || *n >= cap) {
        ++*overflow;
        return 0;
    }
    map[(*n)++] = v;
    return 1;
}
#endif
