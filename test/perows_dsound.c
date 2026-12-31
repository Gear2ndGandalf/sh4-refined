// perows_dsound.c: v3.97.0 ROWS: a stand-in for Playable Eileen's dsound.dll: SH4PE_Rows with the real table (test\data\perows_table.txt), her rules in
// short (grey reasons, save 0 / save 1, settle, -1 = Custom) and knobs for the test. Every text it returns stands in ONE buffer that the next call
// overwrites. Its rows are 0x40 bytes long (she may append). -DOLD: a version without the export.
#include <windows.h>
#include <float.h>
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "../src/perows_fwd.h"
#include "perows_knobs.h"
__declspec(dllexport) int SH4PE_Patches[4];
#ifndef OLD
#ifdef NEW163                                   // v3.123.0: her v1.63.0 as planned: with row 710, Henry's Outfit
#include "out/perows_table_163.h"
#elif defined NEW160                                   // v3.117.0 REGEN: her v1.60.0: without the rows 502 to 504
#include "out/perows_table_160.h"
#elif defined NEW158                                   // v3.115.0 X2: her v1.58.0: 46 rows, no health plus of her own
#include "out/perows_table_158.h"
#else
#include "out/perows_table.h"
#endif
typedef struct { PeRow r; BYTE more[0x40 - sizeof(PeRow)]; } BigRow;
typedef struct { DWORD magic, version, size, rowSize; int count; const BigRow *rows; volatile LONG ready, changed; float (__cdecl *get)(DWORD); int (__cdecl *set)(DWORD, float, int);
    const char *(__cdecl *why)(DWORD); const char *(__cdecl *note)(DWORD); int (__cdecl *settle)(DWORD, int); int (__cdecl *reset)(int); const char *const *heads; int nheads; } Table;
__declspec(dllexport) Knobs K;
static BigRow g_row[ROWS_N];
static char g_say[64];
extern __declspec(dllexport) Table SH4PE_Rows;
static int At(DWORD id) { int i; for (i = 0; i < ROWS_N; ++i) if (kRows[i].id == id) return i; return -1; }
static float V(DWORD id) { return K.val[At(id)]; }
static void Boom(int which) { if (K.fault == which) *(volatile int *)0 = 0; }
static const char *Say(const char *s) { memset(g_say, 'X', sizeof g_say - 1); strcpy_s(g_say, sizeof g_say, s); return g_say; }
static float __cdecl Get(DWORD id) { const int i = At(id); Boom(1); ++K.calls; Say("another call"); return i < 0 || !SH4PE_Rows.ready ? -1.0f : K.val[i]; }
static const char *__cdecl Why(DWORD id)
{
    const int i = At(id);
    Boom(3), ++K.calls;
    if (i < 0) return Say("No such row");
    if (!SH4PE_Rows.ready) return Say("Not ready");
    if (K.moment) return Say(K.moment == 1 ? "Not during a scene" : "Not right now");
    if (id == 1) return K.locked ? Say("Locked in the last fight") : NULL;
    if (K.ours[i]) return Say("SH4 Refined has this setting");
    if (V(1) == 0.0f && !(kRows[i].flags & PRF_HENRY)) return Say("Only while you play Eileen");
    if (V(709) == 1.0f && (id == 701 || id == 702 || id == 704 || id == 705 || id == 707 || id == 708)) return Say("Needs Companion Eileen");  // v3.108.0 (her v1.55.0)
    if (id == 710 && V(709) != 1.0f) return Say("Needs Henry as companion");  // v3.123.0
    if (id == 702 && V(701) != 1.0f) return Say("Needs Eileen At Your Side");
    if ((id == 804 || id == 805) && V(803) != 1.0f) return Say("Needs Skip Scenes On");
    if (id == 807 && V(806) != 1.0f) return Say("Needs Mute Henry On");
    return NULL;
}
static int __cdecl Set(DWORD id, float v, int save)
{
    const int i = At(id);
    Boom(2), ++K.sets, K.lastId = id, K.lastV = v, K.lastSave = save;
    if (i < 0 || !_finite(v) || v == -1.0f || (kRows[i].kind != 1 && (v != floorf(v) || v < 0 || v >= (kRows[i].kind == 2 ? 2 : kRows[i].nwords)))) { ++K.badv; return 0; }
    if (Why(id)) { ++K.greySets; return 0; }
    if (K.refuse && (K.refuse == 1 || save)) return 0;
    if (save) K.ini[i] = v, K.live[i] = 0, ++K.writes; else K.live[i] = 1;
    K.val[i] = v, ++SH4PE_Rows.changed;
    return id == 1 || id / 100 == 1 ? 2 : 1;
}
static const char *__cdecl Note(DWORD id) { Boom(4), ++K.calls; return K.note && id == 1 ? Say("Waits for a safe moment") : NULL; }
static int __cdecl Settle(DWORD id, int keep)
{
    int i;
    Boom(5), ++K.settles;
    for (i = 0; i < ROWS_N; ++i) if (K.live[i] && (!id || kRows[i].id == id)) { K.live[i] = 0; if (keep && !K.refuse) K.ini[i] = K.val[i], ++K.writes; else K.val[i] = K.ini[i]; }
    ++SH4PE_Rows.changed;
    return !K.refuse || !keep;
}
static int __cdecl Reset(int page) { (void)page; return 0; }
__declspec(dllexport) Table SH4PE_Rows = { 0x52504853, 1, 0x40, 0x40, ROWS_N, g_row, 0, 0, Get, Set, Why, Note, Settle, Reset, kHeads, 7 };
__declspec(dllexport) void Fresh(void)          // the table and the values as at a start
{
    int i;
    memset(&K, 0, sizeof K);
    for (i = 0; i < ROWS_N; ++i) memset(&g_row[i], 0xEE, sizeof g_row[i]), g_row[i].r = kRows[i], K.val[i] = K.ini[i] = kRows[i].def;
    SH4PE_Rows.magic = 0x52504853, SH4PE_Rows.version = 1, SH4PE_Rows.size = 0x40, SH4PE_Rows.rowSize = 0x40, SH4PE_Rows.count = ROWS_N, SH4PE_Rows.ready = 1;
}
#if defined NEW158 || defined NEW160            // v3.117.0 REGEN: who is played, and whether she heals herself (a stand-in for v1.60.0 can be told to lie: K.active)
__declspec(dllexport) int __cdecl SH4PE_Enabled(void) { return V(1) != 0.0f; }
__declspec(dllexport) int __cdecl SH4PE_RegenActive(void) { const int i = At(502); return K.active || (V(1) != 0.0f && i >= 0 && K.val[i] != 0.0f && V(503) > 0.0f); }
#endif
__declspec(dllexport) PeRow *RowOf(int id) { return &g_row[At((DWORD)id)].r; }
__declspec(dllexport) int IndexOf(int id) { return At((DWORD)id); }
#endif
