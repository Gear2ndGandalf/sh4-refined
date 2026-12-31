// menu_fwd.h: v3.87, THE FROZEN CONTRACT between the four units of the floating menu (Session 56). Copy it unchanged to src\menu_fwd.h.
// Everything runs on the game thread. Owners: M1 = menu_sim.h, menu.inc | M2 = menulive_sim.h, menulive.inc | M3 = menurows.inc |
// M4 = menucheat_sim.h, menucheat.inc. Include menu_fwd.h early in sh4windowmod.c (before the first module that asks MfOpen), then near the end:
// menu_sim.h, menulive.inc, menucheat.inc, menurows.inc, menu.inc. Parts that are not in your sandbox come from menu_stub.inc.
#ifndef MENU_FWD_H
#define MENU_FWD_H
enum { MFP_HENRY, MFP_COMBAT, MFP_ITEMS, MFP_ENEMIES, MFP_RANDOM, MFP_CAMERA, MFP_PICTURE, MFP_FOG, MFP_HUD, MFP_SOUND, MFP_TRAVEL, MFP_EILEEN, MFP_SETTINGS, MFP_N };  // v3.91 TABS: rail order, 13 icons
enum { MF_DIAL, MF_BAR, MF_SWITCH, MF_CHOICE, MF_ITEM, MF_ACTION, MF_HEAD };      // MF_HEAD = a heading in a long list, never focused
enum { MF_NOW, MF_ONCLOSE, MF_NEXTROOM, MF_NEXTSTART };                           // when a change works (bottom line)
static int g_mfRefused;                        // v3.97.0 ROWS: a setter that did not take the value sets it (MfUiPut, MhFrameC)
enum { MFR_CUSTOM = 8 };                       // v3.97.0 ROWS: -1 is a value of its own, "Custom" (Playable Eileen's rows)
enum { MFR_CHEAT = 1, MFR_QUEUED = 2, MFR_ASK = 4 };                              // obeys Keep Cheats | runs after closing | question first
typedef struct MfRow {
    const char *label, *help;                  // label at most 18 characters, help one line of at most 60
    unsigned char page, kind, when, flags;
    float lo, hi, step, big, def;              // big = the step with a held key; def = the normal value (notch, reset); def < lo = "no normal value"
    const char *unit;                          // "%", "deg" or NULL
    float (*get)(int arg);
    void (*set)(int arg, float v, int save);   // save 0 = live only, while dragging; save 1 = write the ini key EVEN IF the value is unchanged
    const char *(*why)(int arg);               // NULL (pointer or result) = usable, else the grey reason (at most 40 characters)
    int arg;
    const char *const *names; int count;       // MF_CHOICE: the words; value = index
    float mark0, mark1;                        // camera dials: the range Options offers, two notches (the user: full range, Options range marked); equal = none
} MfRow;

// ---- M1, menu.inc
static int MfHersOnly(void);                   // v3.115.0 X2: [Menu] Enabled=0: this window can only show Playable Eileen's settings (one page, from the pause menu)
static int MfOpen(void);                       // from the accepted request to the tick after leaving
static int MfRowsWait(void);                   // v3.88 M: a row that acts "when you close the menu" was changed: chosen and saved, not in force yet (menurows.inc)
static void MfRowsTick(void);                  // v3.88 M: every tick: puts those in force once the menu has closed and the world runs
static int MfEditPending(void);                // v3.88 M: the menu holds a change that is not in SH4Refined.ini yet: every ini poll waits for it
static int MfFocusPage(void);                  // MFP_* of the open page, -1 = closed
static void MfSay(const char *text);           // the notice in the bottom of the screen (as QsSay); works with the menu closed
static void MfCloseSoon(void);                 // a queued row asks to close; the queue runs after leaving
static DWORD MfCbAddr(void);                   // the overlay callback, for the two lists of known callbacks

// ---- M2, menulive.inc
static int MfLiveWhyNot(void);                 // 0 = the living picture may be used now, else a reason number (logged once)
static int MfLiveEnter(void);                  // first call of the overlay callback: photo dropped, 0x62BD08 swapped; 1 = living, 0 = photo stays
static void MfLiveLeave(void);                 // pointer back, words back; safe to call twice and when never entered
static int MfLive(void);                       // this frame shows the living picture
static void MfLiveDrop(void);                  // v3.91.2 MTEXT: at once, with the photo back: the overlay under it goes on
static int MfStands(void);                     // the world stands: lifetimes in the draw half must not advance
static int MfPhase(void);                      // the true phase: 2 inside a window, else *(int*)0xFD5C20
static int MfKeepRate(void);                   // open and not faulted: the Governor keeps the player's rate
static void MfRepair(void);                    // first line of QsTick: puts words back that a fault left in
static void __cdecl MfOverlaysIn(void);
static void __cdecl MfOverlaysOut(void);

// ---- M4, menucheat.inc: values (all neutral = the game's own bytes and numbers untouched)
enum { MC_KEEP, MC_FULL_HEALTH, MC_TAKEN, MC_DEALT, MC_ATTACK, MC_SPEED, MC_SIZE, MC_INVISIBLE,           // Henry
       MC_E_HEALING, MC_E_CANDLES, MC_E_SWORDS, MC_NO_STEAL, MC_MAG_PISTOL, MC_MAG_REVOLVER, MC_RAPID,   // Items
       MC_STAND, MC_IGNORE, MC_ENEMY_HP,                                                                // Enemies
       MC_FREEZE_CAM, MC_NO_RUN_ZOOM,                                                                   // Camera
       MC_BRIGHT, MC_CONTRAST, MC_GAME_FOG, MC_NO_TINT,                                                  // Picture (0 = Game's for the first two)
       MC_HER_UNHURT, MC_HER_UNCURSED, MC_HER_FOLLOWS,                                                   // Eileen
       MC_HEALTH, MC_HER_HEALTH, MC_HER_CURSE, MC_HER_WEAPON,                                            // plain values, no ini key
       MC_N };
static float McGet(int id);
static void McSet(int id, float v, int save);  // MfRow.set's shape: arg = id
static const char *McWhy(int id);              // NULL = usable
static float McMax(int id);                    // MC_HEALTH and MC_HER_HEALTH: the present maximum; others: 0
enum { MQ_NONE, MQ_HEAL, MQ_CHEST, MQ_GIVE, MQ_TRAVEL, MQ_PLACE_GO, MQ_BACK };  // actions; HEAL runs at once, the others after closing
static const char *McActWhy(int act, int arg);  // NULL = possible now
static const char *McActAsk(int act, int arg);  // NULL = no question, else the warning line (story items, key items, every journey)
static int McAct(int act, int arg, int amount); // GIVE: arg = index in kMfItem, TRAVEL: index in kMfRoom, PLACE_GO: 0..4; 1 = accepted
static void McQueueTick(void);                  // MfTick calls it each tick with the menu closed; gives up after 5 s with MfSay("Not right now")
static int McPlaceSave(int i);                  // Remember Place 0..4; 0 = refused (McActWhy(MQ_PLACE_GO, i) tells why a place is empty)
static const char *McPlaceName(int i);          // "South Ashfield Heights, Room 105" or NULL = empty
static void McLoad(void);                       // ini section [Menu]; Keep Cheats 0 = cheats start neutral
static void McInstall(void);                    // Init: byte checks, ListPatch; no value applied yet
static void McTick(void);                       // each play tick: values that must be written again
static float McSpeedFactor(void);               // 1 = normal; ApplyRate reads it
static void McInvDraw(const BYTE *task, BYTE *model);  // v3.90 BODY: Invisible Body, right before each actor is drawn (screenfx.inc)
static int McInvHides(const BYTE *model);       // v3.90 BODY: this body / weapon is hidden by Invisible Body (echo.inc)

// ---- M3, menurows.inc
static void MfRowsInit(void);
static const MfRow *MfRowAt(int page, int i);    // valid until the next MfPageBuild
static void MrPresetRead(void);                // v3.107.0 MENU: the menu opens: the own presets (menurows.inc)
static int MfRowCount(int page);                 // dials first (at most 3), then bars, choices, switches, items
static void MfPageBuild(int page);               // on opening a page and after a World change: builds the long lists
static int MfRowsMoved(int page);                // v3.97.0 ROWS: 1 = the page's list is another one now (Playable Eileen's rows): build it again
static int MfRowsHers(int page);                // v3.113.0 BUNDLE: 1 = Playable Eileen's rows can stand on this page: ask MfRowsMoved
static int MfRowRing(const MfRow *r, int *curse);  // v3.113.0 BUNDLE: 1 = one of the three rows of HER curse ring; curse (if given): HB_CMV_* she shows it by
static void MfRowsFresh(void);                   // v3.97.0 ROWS: the next MfPageBuild opens a page (it is not built again under the player)
static const char *MfRowNote(const MfRow *r);    // v3.97.0 ROWS: what a usable row waits for, in place of the "when" words; NULL = nothing
static int MfRowAct(const MfRow *r);             // confirm on MF_ITEM / MF_ACTION: 1 = done or queued (the row closes the menu itself by MfCloseSoon)
#endif
