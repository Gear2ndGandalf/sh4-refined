// v3.111.0 EDITOR E5: "Play it": what the modules above edplay.inc call (sh4windowmod.c includes this right after places.inc).
// g_edy is the one int they test: 0 = no trial, and nothing of edplay.inc is called.
#ifndef EDPLAY_FWD_H
#define EDPLAY_FWD_H
static int g_edy;                                   // 1 = a trial's numbers are in, or enemy records wait to be put back
static void EdyRoomLoad(int room);                  // enemies.inc EnmWrap, before all else: the old room has written its records, the new one is not built
static int EdySaveBegin(void);                      // enmfollow.inc EfMgrSave, right before the stock EnemyManagerSave: 1 = EdySaveEnd is due
static void EdySaveEnd(void);                       // right after it, also after a fault
static int EdySaveSkip(const unsigned char *task, int type);  // enemies.inc EnmSaveRecord: 1 = this being is left out of the save
static void EdyLoad(void);                          // enmfollow.inc EfMgrLoad, before the stock EnemyManagerLoad
static void EdyEnd(void);                           // the dll's end, before PlcEnd
#endif
