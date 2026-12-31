// perows_knobs.h: v3.97.0 ROWS: what perows_test.c turns in the stand-in perows_dsound.c
typedef struct { int fault, moment, locked, refuse, note, sets, badv, greySets, calls, settles, writes, lastSave; DWORD lastId; float lastV, val[64], ini[64]; BYTE ours[64], live[64]; int active; } Knobs;
