// perows_fwd.h: v3.97.0, THE FROZEN CONTRACT between the units ROWS (perows.inc) and OPTIONS. Playable Eileen's settings as rows:
// her table SH4PE_Rows (SH4PlayableEileen: k1\ROWS_CONTRACT.md). Game thread only. No call here faults or blocks; every call into her dll is guarded.
#ifndef PEROWS_FWD_H
#define PEROWS_FWD_H
typedef struct PeRow {
    DWORD id; const char *label, *help; BYTE kind, when, flags, mark, head, page, nkeys, zero;
    float lo, hi, step, def; const char *const *words; int nwords; const char *unit, *keys;
} PeRow;                                        // 0x34 (she may append: step by her rowSize)
enum { PRF_OPTIONS = 1, PRF_HENRY = 2, PRF_CHEAT = 4 };   // PeRow.flags
enum { PRW_PLAYAS = 1, PRW_COMPANION = 709, PRW_HISOUTFIT = 710 };  // v3.123.0: 710 = Henry's Outfit (planned for her v1.63.0)
    // PeRow.id of Play As (0 Henry, 1 Eileen); of Companion (0 Eileen, 1 Henry; her v1.55.0)
static int PrwOn(void);                         // 1 = we show her rows (our export SH4R_Rows.takes is 1)
static int PrwGen(void);                        // another number = a value, a reason or PrwOn may be another
static const PeRow *PrwFind(int id);            // NULL = she has no such row, or PrwOn() is 0
static int PrwShown(int id);                    // 1 = to be shown by us; 0 = unknown, a folder, a row whose setting is ours already, or one we hide (v3.119.0)
static float PrwGet(int id);                    // -1 = "Custom", or not there
static int PrwSet(int id, float v, int save);   // 0 refused, 1 done, 2 done and it waits for a safe moment; save 0 = not in her ini yet
static const char *PrwWhy(int id);              // NULL = usable, else the grey reason in English (at most 40; valid until the next Prw call)
static const char *PrwNote(int id);             // NULL, or what a usable row waits for (at most 52)
static int PrwSettle(int keep);                 // everything set with save 0: 1 = into her ini, 0 = forgotten; returns 0 = not all of it is saved
static int PrwOwnPlus(void);                    // v3.115.0 X2: 1 = she can draw a health plus of her own (up to her v1.57.0, or not known yet)
static void PrwTick(void);                      // every game tick and every frame of a pause / Options (cheap): works out takes
#endif
