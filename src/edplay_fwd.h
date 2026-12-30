// v3.111.0 EDITOR E5: "Play it": what the modules above edplay.inc call (sh4windowmod.c includes this right after places.inc).
// g_edy is the one int they test: 0 = no trial, and nothing of edplay.inc is called.
#ifndef EDPLAY_FWD_H
#define EDPLAY_FWD_H
#include "edsave_sim.h"     // EdsChange (pure)
#include "newthings_fwd.h"  // NthList
static int g_edy;                                   // 1 = a trial's numbers are in, or enemy records wait to be put back
static void EdyRoomLoad(int room);                  // enemies.inc EnmWrap, before all else: the old room has written its records, the new one is not built
static int EdySaveBegin(void);                      // enmfollow.inc EfMgrSave, right before the stock EnemyManagerSave: 1 = EdySaveEnd is due
static void EdySaveEnd(void);                       // right after it, also after a fault
static int EdySaveSkip(const unsigned char *task, int type);  // enemies.inc EnmSaveRecord: 1 = this being is left out of the save
static void EdyLoad(void);                          // enmfollow.inc EfMgrLoad, before the stock EnemyManagerLoad
static void EdyEnd(void);                           // the dll's end, before PlcEnd
static void EdySaveTaken(void);                     // v3.113.0 pickpool.inc PpSave: the save has its copy of the "taken" bits: the trial's stand again

// ---- the editor's page (editor.inc)
// v3.113.0 "Play it" with new things. c, n: EdcOut's words, whole 1 = they are all that shall stand (the pack in use is the editor's own), as
// before; the invented words among them (EDN_IN) are cut off here, not by the caller.
// things: EdnNthList of the SAME list of changes, of all rooms, any id (0 too); it is copied. Not NULL and empty = "this list has no new things"
// (whole 1: then the pack's are not there either). whole 0: the pack's new things stay, the editor's hold where both have the same slot of a room.
// NULL = as before v3.113.0: nothing is said about new things, the pack's stand; with invented words in c it is refused.
// 1 = the trial begins (close the menu); 0 = nothing was changed, EdyWhy() is the sentence.
// The room's own 16 save bits are kept, cleared and put back in here. NtList() is the pack's list again right after EdyStop; the bodies of
// the trial stay in the room until it is left (NtOwn and NtWhy answer for them).
static int EdyStartNew(const EdsChange *c, int n, int whole, const NthList *things, int stage, int room);
static int EdyStart(const EdsChange *c, int n, int whole, int stage, int room);  // = EdyStartNew with things NULL
static void EdyStop(const char *why);
static const char *EdyWhy(void);
#endif
