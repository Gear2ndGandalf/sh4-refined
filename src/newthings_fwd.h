// v3.113.0 NEW THINGS: a pack's own new enemies and pickups (newthings.inc): what the other modules ask of it. sh4windowmod.c includes this
// with the other contracts, before custom.inc and enemies.inc. Everything here: the game's thread only.
#ifndef NEWTHINGS_FWD_H
#define NEWTHINGS_FWD_H
#include "newthings_sim.h"
#ifndef NT_FLAGS  // (the test has its own)
#define NT_FLAGS ((volatile unsigned char *)(ULONG_PTR)0x13D80A0)  // v3.122.0 ANYGHOST: the story flags
#endif

// ---- the list in use
// The pack's list is read when the packs are read again; the trial's (the editor's "Play it") stands in its place from the next room entry
// on, until the room entry after NtTrialEnd. The room that is loaded keeps the things it was built with, whatever comes meanwhile.
static int NtTrialSet(const NthList *l);  // l is copied, any id (0 too), in any order. 1 = taken; 0 = not (NULL, over NTH_MAX things, or new things are off)
static void NtTrialEnd(void);
static const NthList *NtList(void);       // never NULL; n 0 = none (no pack, a refused file). Good until the next NtTrialSet / NtTrialEnd / NtReload
// While a trial's list is in use nothing here touches the mark in the save bits, and our bits are taken as they stand whoever they belong to:
// the trial keeps, clears and puts back the 16 bits of its room itself (NthBit), before EnmWrap's room load asks them.
static int NtOff(void);                   // 1 = new things are off for this session (a fault, or the room hook is not in)
static int NtBitNow(unsigned id, int sort, int world, int room, int slot);  // the game that runs now: 1 = killed / taken in the pack with this id

// ---- the things of the room that is loaded, by their entry
// the address of its task while it lives / lies there (as ENM_FIND gives an enemy: its work is at +0x408; a pickup's event object is there
// too, its model at that +0x40); NULL = not made, killed, taken, or another room is loaded. An actor record has the task at +0x10.
static const unsigned char *NtOwn(int sort, int world, int room, int slot);
// why it was not made at this room's load (a short sentence part for a log line or the menu); "" = it was made; NULL = no such entry in the
// room that is loaded (also: an entry of the other visit)
static const char *NtWhy(int sort, int world, int room, int slot);

// ---- the calls from the other units
static void NtReload(const char *why);          // custom.inc CuRescanNow, after PlcReload
static void NtBeforeScript(int room, int inBlock);  // enemies.inc EnmWrap: the files. inBlock 1: before the followers' files; 0: only when the call before was left out
static void NtAfterScript(int room);            // enemies.inc EnmWrap: right after the game's room script, before followers and Copies
static void NtTick(void);                       // quicksave.inc QsTick: a killed one is noted in the save bits
static int NtReturn(int room);                  // enemies.inc, Enemies Return: the killed ones of this room (0 = of every room of this world) stand again at their next room entry
static int NtWantsPool(void);                   // enemies.inc: the list in use has an enemy: the bone pool grows as for Copies
// v3.120.0 GHOST: ours under a Sword of Obedience (r: a record of 0x50 bytes, newthings_sim.h NthRecGood)
static void NtRecordGone(const unsigned char *r);   // enemies.inc EnmCopyRecordGone: the game's record of one of ours is about to be deleted
static void NtKeptClear(void);                      // enemies.inc EnmLoadWatch: a save is loaded
static int NtKeptRec(unsigned id, int world, unsigned char *r);  // pincopy.inc PcpCapture: how it lies in another room; 0 = not known
static void NtKeptBack(const unsigned char *r);     // pincopy.inc PcpRestoreAtLoad: from the save's side file
static int NtSwordAt(int room, int slot);           // editor.inc: a Sword stands in a ghost of this number somewhere: no new thing begins in this slot
static int NtPinQuiet(void);                        // v3.122.0 ANYGHOST: rzmon.inc RmStoryGuard: 1 = a Sword into our Andrew can be kept from playing the story's scene
static int NtNamedHere(int type, int look);         // v3.121.0 NAMED: enemies.inc: 1 = a pack's Cynthia, Jasper, Richard or Andrew of this kind is in the room: no copy of the story's comes in
static int NtBrought(int type, int look);       // rzmon.inc: this kind is in the room's files only because of a new enemy
#endif
