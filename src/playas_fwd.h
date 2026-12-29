// playas_fwd.h: v3.92 PASA: THE CONTRACT between the core of Play As (playas_sim.h, playas.inc) and its page (unit PASB).
// Everything runs on the game thread. Included early in sh4windowmod.c, right after menu_fwd.h.
//   No rows at all while PaThere() is 0 (no file, a wrong file): none, not grey ones.
//   The page: PaHereBuild() when it opens and about once a second, then PaHereCount / PaHereAt; PaKindCount / PaKindAt never change.
//   A row: PaWhy(act, arg) NULL = usable, else the grey reason (one sentence, at most 40 characters). It may be asked every frame.
//   Confirm: PaAsk(act, arg) non-NULL = put this question first (the save copy, McSaveCopyOnce, is the page's to make), then PaAct(act, arg):
//   1 = accepted: call MfCloseSoon(). It runs once the menu has closed and says by MfSay if it could not after all (5 s; Eileen: 10 s).
//   Texts live as long as the game. The words a being, a look, an attack has come from playas.dat, plain ASCII.
#ifndef PLAYAS_FWD_H
#define PLAYAS_FWD_H
enum { PAA_TAKE_HERE,   // arg = index in PaHereAt: this being of the room, at once
       PAA_TAKE_KIND,   // arg = PA_ARG(index in PaKindAt, look): a being made for the player: here at once, or behind the next door (PaNextDoor) when its files are not in this room
       PAA_BACK,        // give the being back: Eileen again if she was the player before, else Henry. While Eileen is still waited for (PaWaiting): cancel, she stays
       PAA_HENRY,       // give the being back and stay Henry
       PAA_N };
#define PA_ARG(kindIndex, look) ((kindIndex) << 8 | (look))
enum { PAV_STRENGTH,    // 1 .. 10, normal 3
       PAV_HUNT,        // 1 = the others hunt you (normal), 0 = they leave you alone
       PAV_HURT_HER,    // 1 = your blows can hurt the Eileen who walks with you, normal 0
       PAV_N };         // kept for the session only: the ini key and Keep Cheats are the page's
enum { PAK_FLIES = 1, PAK_WALLS = 2, PAK_CLIMBS = 4, PAK_NEEDS_WALL = 8, PAK_LEVEL_FLOOR = 0x10, PAK_RISES = 0x20, PAK_COMPANION = 0x40, PAK_NO_ATTACK = 0x80 };
typedef struct PaKindInfo { int kind, looks, attacks, ways; unsigned flags; } PaKindInfo;
typedef struct PaHereInfo { int kindIndex, look; float dist; const char *name; } PaHereInfo;  // dist in game units (about 190 = 1 metre)

static int PaThere(void);                                     // 1 = playas.dat is good: the tab exists
static int PaKindCount(void);                                 // may be 0: a good file that holds no beings yet. Show the tab with one grey line, PaWhy(PAA_TAKE_KIND, 0)
static int PaKindAt(int i, PaKindInfo *out);                  // 0 = no such index
static const char *PaLookName(int i, int look);               // the being's name ("Sniffer Dog"); NULL = none
static const char *PaWayName(int i, int way);                 // "walk", "trot"; NULL = none
static const char *PaAttackName(int i, int attack);
static int PaAttackAt(int i, int attack, int *row, int *with); // v3.92 MAKE: the rows of the block's button table that make it strike; *with = -1: the one button alone
static const unsigned char *PaButtonRow(int row);             // v3.92 MAKE: pad, key (DirectInput), mouse of a row, as the block has them; NULL = no such row
static int PaHereBuild(void);                                 // looks round the room, nearest first; returns PaHereCount()
static int PaHereCount(void);
static int PaHereAt(int i, PaHereInfo *out);
static const char *PaWhy(int act, int arg);
static const char *PaAsk(int act, int arg);
static int PaAct(int act, int arg);
static float PaGet(int id);
static void PaSet(int id, float v);                           // at once, also in play
static int PaPlaying(void);                                   // 1 from the first borrowed place until all are back (saves are refused as long)
static int PaWaiting(void);                                   // 1 = Eileen was asked to go and is not ready yet (up to 30 s): offer PAA_BACK as "cancel"
static const char *PaNextDoor(void);                          // v3.92 MAKE: the being that comes behind the next door (PAA_BACK cancels), NULL = none
static const char *PaYou(void);                               // the being's name, "Eileen" or "Henry": for "You are: ..."
static float PaHealth(void);                                   // the being's health, 0 .. 100; below 0 = no being is played
static const char *PaSaveWhy(void);                           // NULL = saving is allowed, else the sentence
static const char *PaNotYet(int what);                        // the one place that refuses what needs facts of the real block; NULL = possible
enum { PAX_MAKE, PAX_BUTTONS, PAX_ATTACKS };

// for the other modules (the question "is this enemy me?" is PaIsMe in playas_me.h)
static void PaInstall(void);                                  // Init, last of the game modules: reads the file, writes nothing into the game
static void PaTick(void);                                     // QsTick, before everything that may start a load: the only place that writes hooks
static void __cdecl PaRunTask(unsigned char *task, void(__cdecl *fn)(void *));  // TaskRun while a being is played: the guard round the block's part of the enemy update
static void PaRoomLoad(int room, int inBlock);                // v3.92 MAKE: EnmWrap, before the room's script: the only moment files are read
static void PaLeave(int why);                                 // give back by force, now (a world restart is about to begin)
enum { PAB_TITLE = 1, PAB_LOADING, PAB_FAULT, PAB_EILEEN, PAB_OTHER };  // why: the numbers of PlayAbort
// v3.92 PASB: the page (playas_page.inc), for menu.inc, menurows.inc and PaTick
struct MfRow;
static void PaPBuild(void);                                    // the page's list anew (MfPageBuild)
static int PaPCount(void);
static const struct MfRow *PaPAt(int i);
static int PaPAct(const struct MfRow *r);
static void PaPDenied(const struct MfRow *r);                  // a press on a grey row: one line in the log
static int PaPStale(void);                                     // 1 = the open page is out of date
static unsigned PaPIdOf(const struct MfRow *r);                // who a row is about, 0 = not a row of Play As; PaPFind gives its line after a build
static int PaPFind(unsigned id);
#include "playas_me.h"
#endif
