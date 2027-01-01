// editor.inc: v3.111.0 EDITOR E3: the in-game editor's game side: the standing world, the free camera, the signs, the hold, the panel and the list.
// Pure half: editor_sim.h (test\editor_test.c). What is changed and what the panel says is unit E4's (editor_e4.h). Included by menu.inc.
//
// The editor is a mode of the floating menu, not a second overlay: its window goes, everything under it stays: the game's own overlay, the living
// picture (menulive.inc), the input that never reaches the game, the closing press that is muted, and every way out. So a fault, a lost device, a
// load, a room change or a death end it as they end the menu; EdeEnd is called on each of them and puts back what is only the editor's: the bodies
// that were shown elsewhere (byte for byte) and the game's own view.
// Closed it costs nothing: all of its calls stand behind the open menu. Open, a frame: one push of the view, one projection a thing and three for the
// pointer, at most 8 rays; while something is dragged one ray more, one or two floor tests and one body.
// Nothing here writes a number of the game's tables: the list of changes is only kept (E5 plays it, E6 writes it).
#pragma warning(push)
#pragma warning(disable : 4996)  // (_snprintf in the pure files of E2 and E4)
#include "editor_sim.h"
#include "editor_e4.h"
#include "nametype_sim.h"  // v3.114.0 A1
#pragma warning(pop)

// ---------------------------------------------------------------- every word the player sees (E7 brings them into the language files)
enum { EDE_T_R302, EDE_T_PHOTO, EDE_T_SCENE, EDE_T_TEXT, EDE_T_ROOM, EDE_T_LOST, EDE_T_FAR, EDE_T_NOFLOOR, EDE_T_WALL, EDE_T_NOUNDO, EDE_T_NOAGAIN, EDE_T_NOBACK,
       EDE_T_KEEPQ, EDE_T_KEEP, EDE_T_DROP, EDE_T_STAY, EDE_T_LIST, EDE_T_EMPTY, EDE_T_LG0, EDE_T_LG1, EDE_T_LG2, EDE_T_LG3, EDE_T_PLAY, EDE_T_SAVE, EDE_T_ROOMBACK,
       EDE_T_LEAVE, EDE_T_NOTHING, EDE_T_CHANGED, EDE_T_ONE, EDE_T_ALL, EDE_T_SPEED, EDE_T_LIGHT,
       EDE_T_NOSAVE, EDE_T_SAVED, EDE_T_SAVEDOFF, EDE_T_SAVEDFOR, EDE_T_SAVEDWAIT, EDE_T_NOFOLDER, EDE_T_NOWAY,
       EDE_T_LOOKFLOOR, EDE_T_NEWOFF, EDE_T_NOTMADE, EDE_T_NEARDOOR, EDE_T_MANY, EDE_T_OTHERVISIT, EDE_T_H_NEW, EDE_T_P_NEW,
       EDE_T_H_RING, EDE_T_SAVEAS, EDE_T_NAMEQ, EDE_T_NAME_SAVE, EDE_T_NAME_NOT, EDE_T_OURSQ, EDE_T_OURS_ADD, EDE_T_OURS_OTHER, EDE_T_NAMELESS, EDE_T_TAKEN, EDE_T_NEWNAME, EDE_T_NOJOIN, EDE_T_NOWALL, EDE_T_ONWALL,
       EDE_T_HW_NEW, EDE_T_HW_CHOSEN, EDE_T_HW_HELD, EDE_T_PW_NEW, EDE_T_PW_HELD,
       EDE_T_PAINT, EDE_T_PAINT_OLD, EDE_T_PAINT_OPEN, EDE_T_PAINT_START, EDE_T_PAINT_NOT, EDE_T_HP_LOOK,
       EDE_T_H_LOOK, EDE_T_H_CHOSEN, EDE_T_H_HELD, EDE_T_H_LIST, EDE_T_H_PANEL, EDE_T_H_ASK, EDE_T_H_NAME, EDE_T_H_OURS, EDE_T_P_LOOK, EDE_T_P_CHOSEN, EDE_T_P_HELD, EDE_T_P_LIST, EDE_T_P_PANEL, EDE_T_P_ASK, EDE_T_P_NAME, EDE_T_P_OURS, EDE_T_N };
static const char *const kEdeText[EDE_T_N] = {
    "Nothing can be edited inside a hole", "Needs the moving picture behind the menu", "Not while the game holds the camera", "Close the message first",
    "The things in this room cannot be read", "The editor had to close", "The game's world ends there", "There is no floor here", "There is a wall in the way",
    "Nothing to undo", "Nothing to do again", "Nothing was changed here",
    "Keep these changes?", "Keep them", "Throw them away", "Go on editing",
    "Things in this room", "Nothing here can be edited", "Enemies", "Pickups", "Doors", "Other",
    "Play it", "Save as a pack", "This room back to the original", "Leave the editor", "Nothing chosen", "changed", "This one", "All of its kind", "Speed", "Light",
    "There is nothing to save yet", "Saved: the pack \"%s\" is in use from the next room on", "Saved as \"%s\". The new things of \"%s\" are off now",
    "Saved as \"%s\", which is in use now. \"%s\" is off",
    "Saved: the pack \"%s\". Your own files are switched off", "There is no folder to save packs in", "This cannot be done now",
    // v3.113.0: new enemies and pickups (more of their words: ednew_sim.h, edlist_sim.h, edpanel_sim.h)
    "Look at the floor first", "New things are off until the game is started again", "Not in the room now: %s",
    "Near a door: you may walk right into it", "More than 4 new enemies here: it may run slower", "Not there on this visit",
    "Mouse or arrow keys: move   Page Up / Down: height   R, T: turn   Enter or click: put down   Esc: add nothing",
    "Left stick: move   Right stick: turn   Triggers: height   {5}: turn a step   {0}: put down   {1}: add nothing",
    // v3.114.0 A1: the ring, and a pack's name
    "Move round it: turn   Ctrl: steps of 15 degrees   Let go: done   Esc or right mouse button: back to the turn it had",
    "Save under another name", "A name for the pack", "Save", "Do not save", "You have a pack with this name already", "Add to it", "Another name",
    "Type a name first", "Another pack has this name. Please type another one", "This pack was changed by hand and stays as it is. Please save under a new name", "Nothing can be added to that pack",
    // v3.115.0 X3: a Wall Man
    "There is no flat, free wall close by for a Wall Man", "It looks straight away from its wall, always at the same height",
    // v3.116.0: the line at the bottom with a Wall Man: he has no height and no turn of his own
    "Mouse or arrow keys: move   Enter or click: put down   Esc: add nothing", "Drag or arrow keys: move   Enter: panel   Ctrl+Z: undo   Esc: let go",
    "Drag it along the wall   Let go: put down   Esc: back to where it was",
    "Left stick: move   {0}: put down   {1}: add nothing", "Left stick: move   {0}: put down   {1}: back",
    // v3.118.0 PAINT: "Paint this"
    "Paint what is in the middle", "Needs a newer SH4 Texture Studio", "SH4 Texture Studio shows this place now", "Open SH4 Texture Studio: it goes to this place", "This place could not be handed over",
    "Right mouse button: look   W A S D, Q, E: fly   Click: choose   Tab: next   L: list   N: new   P: paint this   B: light   H: back to the start   Enter: more   Esc: leave",
    // the line at the bottom: keyboard and mouse
    "Right mouse button: look   W A S D, Q, E: fly   Click: choose   Tab: next   L: list   N: new   B: light   H: back to the start   Enter: more   Esc: leave",
    "Drag or arrow keys: move   Page Up / Down: height   Drag the ring or R, T: turn   Enter: panel   Ctrl+Z: undo   Esc: let go",
    "Drag it along the floor   Let go: put down   Esc: back to where it was",
    "Up / Down   Enter: fly there   Esc: back",
    "Up / Down   Left / Right: change   Enter: do it   Tab: other page   Esc: back",
    "Up / Down   Enter",
    "Type a name   Enter: save under this name   Esc: do not save",
    "Up / Down   Enter   Esc: do not save",
    // ... and the controller; {0} .. {5} = its own names of the buttons A B X Y Menu LB / RB
    "Left stick: fly   Right stick: look   Triggers: down, up   {0}: choose   {2}: light   {3}: list   {4}: play it   {1}: leave",
    "{2}: take hold   D-pad: panel   {3}: list   {1}: let go",
    "Left stick: move   Right stick: turn   Triggers: height   {5}: turn a step   {0}: put down   {1}: back",
    "Up / Down   {0}: fly there   {1}: back",
    "Up / Down   Left / Right: change   {0}: do it   {5}: other page   {1}: back",
    "Up / Down   {0}: yes   {1}: go on editing",
    "{0}: save under this name   {1}: do not save   Another name can only be typed on a keyboard",
    "Up / Down   {0}: yes   {1}: do not save" };

// ---------------------------------------------------------------- what is open
#define EDE_REC ((BYTE *)0x1093AF0)            // the actor records: 0xB0 each, 300 at most; + 0x10 task, + 0x14 model, + 0x20 draw, + 0x2C id
#define EDE_NREC (*(volatile int *)0x10A0930)
#define EDE_NOWMAT ((const float *)0xFD5AC0)   // the view that is drawn
#define EDE_NEXTMAT ((const float *)0xFD5B00)  // what 0x4F7080 keeps for the next picture
#define EDE_BODIES 24
#define EDE_BONES 128
#define EDE_ROWS 25
enum { EDE_R_PLAY = 1000, EDE_R_SAVE, EDE_R_ROOMBACK, EDE_R_LEAVE, EDE_R_SAVEAS, EDE_R_PAINT };
typedef struct { int thing, slot, n; BYTE *rec, *task, *model; EdeBone *bones; unsigned id; EdeBone was[1 + EDE_BONES]; } EdeBody;  // slot: of a new enemy (thing -1: it is no longer in the list), 0 = the game's own
static int g_edeLight;                         // how often the picture under the signs is doubled (0 .. 3); it stays as it was set until the game ends
static int g_edeKey = -1;                      // [Menu] Editor; -1 = not read yet
static EdeSt g_edeSt;
static EdeCam g_edeCam;
static EdeHeld g_edeHeld;
static EdeKeys g_edeLive, g_edePress;          // since the last frame, as menu.inc g_mhIn
static float g_edeDx, g_edeDy, g_edeStick[4];
static int g_edeWheel, g_edeWheelRest, g_edePad;
static LARGE_INTEGER g_edeT0;
static EdThing g_edeThing[ED_ROOM_MAX];
static int g_edeN, g_edeStage, g_edeRoom, g_edeHalf;
static short g_edeList[ED_ADDS + ED_ROOM_MAX + EDE_LGS];
static int g_edeListN;
static EdeMark g_edeMark[ED_ROOM_MAX];
static float g_edeFoot[ED_ROOM_MAX][2];        // where its place on the floor falls on the screen
static signed char g_edeHang[ED_ROOM_MAX];     // EdeHangs: 1 yes, -1 no, 0 = not asked yet
static int g_edeRayAt;
static EdeLens g_edeLens;
static EdcList g_edeChanges, g_edeWas;         // the changes of the session, and as they were when the editor opened
static int g_edeInited;
static EdpRow g_edeRow[EDE_ROWS];
static int g_edeRows, g_edePaint;             // paint: v3.118.0, TPK_PV_* as the rows were made with it
static __declspec(align(16)) float g_edeBase[16], g_edeMat[16];
static EdeBody g_edeBody[EDE_BODIES];
static int g_edeBodyN;
// the hold
static int g_edeLast;                          // the kind of the last change that was taken (1 move, 2 turn): the next of its kind joins it; 0 = a step of its own
static float g_edeFrom[3], g_edeFromTurn, g_edeAt[3], g_edeLift, g_edeGrabX, g_edeGrabY;
static int g_edeMoved, g_edeTurned;            // in this hold
static const char *g_edeRed;                   // why it cannot stay where it is now
static unsigned g_edeWasBits[2048];            // which words a pack holds (a bit by the address's low part: EdeRd's quick no)
static volatile LONG g_edeQuota;
// whose list it is
static char g_edePack[EDS_NAME_BYTES + 1];     // the editor's own pack it came from or was saved to; "" = none yet
static unsigned long long g_edeSum;            // the list as it was then (EdcSum): another one now = there are changes that are not saved
// v3.113.0: new enemies and pickups. They stand behind the game's own things in g_edeThing, made anew after every change (EdeTail)
static int g_edeStock;                         // the game's own things of the room
static unsigned g_edeId;                       // the pack's number for its new things; 0 = none yet
static NthList g_edeMine, g_edeOther, g_edeTried;  // of the list of changes; of another mod, as long as the list has none; what "Play it" took last
static NthList g_edeTheirs;                    // v3.117.0 PACKS: of the first other mod that has some (EdeTheirs): g_edeOther, or nothing (EdeTail)
static EdAddLine g_edeAdd[ED_ADDS];            // the two lines on top of the list
static int g_edeNew;                           // 1 = what is in the hand was made by this very hold: letting go of it takes it away again
static float g_edeRest, g_edeExact[3];         // less than a degree that is not turned yet; where small steps really are (their places are whole units)
static int g_edeExactOn;
// v3.114.0 A1: the ring of the chosen thing, as it was drawn last (EdeProject), and how far it was dragged; the name that is typed
static float g_edeRingPt[EDE_RING_PT][2], g_edeRingR, g_edeRingPx;
static int g_edeRingOk[EDE_RING_PT], g_edeRingOn, g_edeRingLit;
static EdeSpin g_edeSpin;
static float g_edeSpinAt[3];                   // the middle of the ring as it is drawn: a little over the floor
static OpsEdit g_edeName;                      // .on: the window's key messages are its own (EdeTypeMsg), and g_typing is 2: no hotkey, nothing for the game
static int g_edeTypeEnd, g_edeTypeFree, g_edeTypeMsgs, g_edeTypeKeys, g_edeTypeBuzz;
static char g_edeTo[EDS_NAME_BYTES + 1];       // the pack "Add to it" is about

static int EdeOffered(void)
{
    if (g_edeKey < 0) g_edeKey = GetPrivateProfileIntA("Menu", "Editor", 1, g_iniPath) != 0;
    return g_edeKey;
}
static int EdeRd(void *ctx, unsigned va, void *out, unsigned n)  // the game's own words, whatever pack is on
{
    unsigned k;
    int i;
    (void)ctx;
    if (va < 0x401000u || n > 0x10000u || va > 0x700000u - n) return 0;
    __try {
        memcpy(out, (const void *)(ULONG_PTR)va, n);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return 0;
    }
    for (k = va & 3u ? 4u - (va & 3u) : 0u; k + 4u <= n && g_plcN; k += 4u) {
        const unsigned b = (va + k) >> 2 & 0xFFFFu;
        if (!(g_edeWasBits[b >> 5] >> (b & 31) & 1u)) continue;
        for (i = 0; i < g_plcN; ++i)
            if (g_plcW[i].va == va + k) { memcpy((BYTE *)out + k, &g_plcW[i].was, 4); break; }
    }
    return 1;
}
static void EdeWasBits(void)
{
    int i;
    memset(g_edeWasBits, 0, sizeof g_edeWasBits);
    for (i = 0; i < g_plcN; ++i) g_edeWasBits[(g_plcW[i].va >> 2 & 0xFFFFu) >> 5] |= 1u << (g_plcW[i].va >> 2 & 31);
}
#define EDE_WHERE g_edeStage, g_edeRoom, g_edeHalf

// ---------------------------------------------------------------- one thing as it is now
static void EdePlace(int i, float *p)
{
    unsigned v;
    int k;
    for (k = 0; k < 3; ++k) {
        p[k] = g_edeThing[i].place[k];
        if (g_edeThing[i].placeVa && EdcNow(&g_edeChanges, g_edeThing[i].placeVa + 4u * (unsigned)k, &v)) memcpy(&p[k], &v, 4);
    }
    if (g_edeSt.st == EDE_HELD && i == g_edeSt.sel) memcpy(p, g_edeAt, sizeof g_edeAt);
}
static float EdeTurnOf(int i)
{
    unsigned v;
    float a = g_edeThing[i].turn;
    if (g_edeThing[i].turnVa && EdcNow(&g_edeChanges, g_edeThing[i].turnVa, &v)) memcpy(&a, &v, 4);
    return a;
}
static int EdeGone(int i)                      // an enemy that was taken away
{
    unsigned v;
    return g_edeThing[i].thereVa && EdcNow(&g_edeChanges, g_edeThing[i].thereVa, &v) && !v;
}
static const char *EdeName(int i, char *buf)   // a pickup is called after what lies there now (buf: 16 bytes)
{
    unsigned v;
    return g_edeThing[i].kind == ED_K_PICKUP && g_edeThing[i].itemVa && EdcNow(&g_edeChanges, g_edeThing[i].itemVa, &v) ? EdpItem((int)v, buf) : g_edeThing[i].name;
}
static int EdeStands(int i)  // 1 = its body stands otherwise now: its place, its turn, or it is gone
{
    const EdThing *const t = &g_edeThing[i];
    unsigned k;
    if (t->flags & ED_F_NEW) return 0;         // (EdeBodies sees to these by themselves)
    if (EdeGone(i)) return 1;
    for (k = 0; k < 3 && t->placeVa; ++k)
        if (EdcNow(&g_edeChanges, t->placeVa + 4u * k, NULL)) return 1;
    return (t->turnVa && EdcNow(&g_edeChanges, t->turnVa, NULL)) || (g_edeSt.st == EDE_HELD && i == g_edeSt.sel);
}
static int EdeChanged(int i)
{
    const EdThing *const t = &g_edeThing[i];
    unsigned k;
    int r;
    if (EdeStands(i) || (t->thereVa && EdcNow(&g_edeChanges, t->thereVa, NULL)) || (t->itemVa && EdcNow(&g_edeChanges, t->itemVa, NULL))) return 1;
    for (r = 0; r < 2 && r < t->rows; ++r)
        for (k = 0; k < 32u; k += 4u)              // (a lock row: 32 bytes)
            if (EdcNow(&g_edeChanges, t->rowVa[r] + k, NULL)) return 1;
    return 0;
}

// ---------------------------------------------------------------- its living body, as a picture only
static BYTE *EdeModelOf(BYTE *rec)  // an enemy's, or a plain model's (0x52B880 draws the one its task holds)
{
    BYTE *const task = *(BYTE **)(rec + 0x10), *m = *(BYTE **)(rec + 0x14);
    if (!task) return NULL;
    return m ? m : *(DWORD *)(rec + 0x20) == 0x52B880u ? *(BYTE **)(task + 0x408) : NULL;
}
static int EdeBonesOf(BYTE *model, EdeBone **bones, int *n)  // its own skeleton, hung on itself, nobody's hand holds it
{
    const BYTE *const skel = model ? *(const BYTE **)(model + 0xE0) : NULL;
    if (!skel || ((const EdeBone *)model)->parent || *(BYTE **)(skel + 0x1C) != model) return 0;
    *bones = *(EdeBone **)(skel + 0x10), *n = *(const int *)(skel + 0x14);
    return *bones && *n > 0 && *n <= EDE_BONES;
}
static int EdeBodyLives(const EdeBody *b)      // still the very same body in the same memory
{
    EdeBone *bones;
    int n;
    return *ML_STAGE == (DWORD)g_edeStage && (int)(*ML_ROOM & 0xFFFF) == g_edeRoom && *(BYTE **)(b->rec + 0x10) == b->task && *(unsigned *)(b->rec + 0x2C) == b->id &&
           EdeModelOf(b->rec) == b->model && EdeBonesOf(b->model, &bones, &n) && bones == b->bones && n == b->n;
}
static void EdeBodyBack(int k)                 // to the byte
{
    EdeBody *const b = &g_edeBody[k];
    __try {
        if (EdeBodyLives(b)) {
            memcpy(b->model, &b->was[0], sizeof b->was[0]);
            memcpy(b->bones, &b->was[1], (size_t)b->n * sizeof b->was[0]);
        } else if (LogQuota(&g_edeQuota, 40)) Log("editor: the body of thing %d is not there any more: nothing to put back", b->thing);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        LogAnomaly("editor", "putting back the body of thing %d faulted (code %08lX)", b->thing, GetExceptionCode());
    }
    if (k != --g_edeBodyN) memcpy(b, &g_edeBody[g_edeBodyN], sizeof *b);
}
static void EdeBodyKeep(BYTE *rec, int thing, int slot)  // as the game left it
{
    EdeBody *const b = &g_edeBody[g_edeBodyN];
    b->thing = thing, b->slot = slot, b->rec = rec, b->task = *(BYTE **)(rec + 0x10), b->id = *(unsigned *)(rec + 0x2C), b->model = EdeModelOf(rec);
    if (!b->model || !EdeBonesOf(b->model, &b->bones, &b->n)) return;
    memcpy(&b->was[0], b->model, sizeof b->was[0]);
    memcpy(&b->was[1], b->bones, (size_t)b->n * sizeof b->was[0]);
    ++g_edeBodyN;
}
static void EdeBodyTake(int i)
{
    const unsigned id = (unsigned)(g_edeStage & 0x1F) << 24 | (unsigned)(g_edeRoom & 0xFF) << 16 | g_edeThing[i].n | (g_edeHalf ? 0x80000000u : 0u);
    int k, n = EDE_NREC;
    if (g_edeBodyN >= EDE_BODIES || (g_edeThing[i].kind != ED_K_ENEMY && g_edeThing[i].kind != ED_K_MODEL)) return;
    for (k = 0; k < n && k < 300; ++k) {
        BYTE *const rec = EDE_REC + 0xB0 * k;
        if (!*(BYTE **)(rec + 0x10) || *(unsigned *)(rec + 0x2C) != id) continue;
        EdeBodyKeep(rec, i, 0);
        return;
    }
}
static void EdeBodyTakeNew(int slot, int i)    // of a new enemy: the maker knows which task is its own
{
    const BYTE *const task = NtOwn(NTH_ENEMY, g_edeStage, g_edeRoom, slot);
    int k, n = EDE_NREC;
    if (!task || g_edeBodyN >= EDE_BODIES) return;
    for (k = 0; k < n && k < 300; ++k)
        if (*(const BYTE **)(EDE_REC + 0xB0 * k + 0x10) == task) { EdeBodyKeep(EDE_REC + 0xB0 * k, i, slot); return; }
}
static int EdeNewAt(int sort, int slot)        // the entry of the room's new thing, -1 = the list has none
{
    int i;
    for (i = g_edeStock; i < g_edeN; ++i)
        if (EdnSortOf(&g_edeThing[i]) == sort && EdnSlotOf(&g_edeThing[i]) == slot) return i;
    return -1;
}
static int EdeForeign(int i) { return g_edeMark[i].fresh == 2; }
static int EdeAsKind(const BYTE *task, const EdThing *t)  // this body is what the thing is now, and it is there on this visit
{
    const BYTE *const w = EnmWork(task);
    return w && *(const int *)(w + 0x20) == t->type && (int)(EnmModeWord(task) >> 8 & 0xF) == t->variant && !(t->flags & ED_F_NOTNOW);
}
static const NthThing *EdeSlotIn(const NthList *l, const EdThing *t)
{
    int i;
    for (i = 0; i < l->n; ++i)
        if (l->t[i].world == g_edeStage && l->t[i].room == g_edeRoom && l->t[i].sort == EdnSortOf(t) && l->t[i].slot == EdnSlotOf(t)) return &l->t[i];
    return NULL;
}
static int EdeAsBuilt(int i)                   // it was not changed since the room was built with it: what the maker says about its slot is about it
{
    const EdThing *const t = &g_edeThing[i];
    const NthThing *const a = EdeSlotIn(EdeForeign(i) ? &g_edeOther : &g_edeMine, t), *b = EdeSlotIn(&g_edeTried, t);
    if (!a) return 0;
    if (b && !memcmp(a, b, sizeof *a)) return 1;
    b = EdeSlotIn(NtList(), t);
    return b && !memcmp(a, b, sizeof *a);
}
static const char *EdeNotMade(int i)           // why it is not in the room; NULL = it is, or nobody has asked for it yet
{
    const char *const why = g_edeThing[i].flags & ED_F_NEW && EdeAsBuilt(i) ? NtWhy(EdnSortOf(&g_edeThing[i]), g_edeStage, g_edeRoom, EdnSlotOf(&g_edeThing[i])) : NULL;
    return why && why[0] ? why : NULL;
}
static void EdeNewBodies(void)                 // the bodies of new enemies that are in the room since "Play it" or its load; and who needs a ring
{
    int i, k, slot;
    for (i = g_edeStock; i < g_edeN; ++i)      // (a pickup's body stays where it lies, as the game's own do)
        g_edeMark[i].ring = !EdeForeign(i) && !(g_edeThing[i].kind == ED_K_PICKUP && EdeAsBuilt(i) && NtOwn(NTH_ITEM, g_edeStage, g_edeRoom, EdnSlotOf(&g_edeThing[i])));
    for (slot = 1; slot <= NTH_SLOTS; ++slot) {
        float p[3], turn = 0.0f;
        i = EdeNewAt(NTH_ENEMY, slot);
        for (k = 0; k < g_edeBodyN && g_edeBody[k].slot != slot; ++k) {}
        if (i >= 0 && EdeForeign(i)) {         // the game has it as its pack says
            if (k < g_edeBodyN) EdeBodyBack(k);
            continue;
        }
        if (k == g_edeBodyN) EdeBodyTakeNew(slot, i);
        if (k == g_edeBodyN) continue;
        g_edeBody[k].thing = i;
        if (!EdeBodyLives(&g_edeBody[k])) continue;
        p[0] = g_edeBody[k].was[0].pos[0], p[1] = 60000.0f, p[2] = g_edeBody[k].was[0].pos[2];  // taken away, or of another kind now: not seen
        if (i >= 0 && EdeAsKind(g_edeBody[k].task, &g_edeThing[i])) EdePlace(i, p), turn = EdeTurnOf(i), g_edeMark[i].ring = 0;
        EdeBodyPose(g_edeBody[k].was, g_edeBody[k].n, (EdeBone *)g_edeBody[k].model, g_edeBody[k].bones, p, &turn);
    }
}
static void EdeBodies(void)                    // every body stands where its thing stands now; one that is back at its place is the game's again
{
    int i, k;
    for (k = g_edeBodyN - 1; k >= 0; --k)
        if (!g_edeBody[k].slot && !EdeStands(g_edeBody[k].thing)) EdeBodyBack(k);
    for (i = 0; i < g_edeN; ++i) {
        float p[3], turn;
        if (!EdeStands(i)) continue;
        for (k = 0; k < g_edeBodyN && (g_edeBody[k].slot || g_edeBody[k].thing != i); ++k) {}
        if (k == g_edeBodyN) EdeBodyTake(i);
        if (k == g_edeBodyN) continue;         // (nothing living there: the sign alone moves)
        EdePlace(i, p), turn = EdeTurnOf(i);
        if (EdeGone(i)) p[1] = 60000.0f;       // far under the room: nothing of it is seen
        if (!(fabsf(p[0]) < 65000.0f && fabsf(p[1]) < 65000.0f && fabsf(p[2]) < 65000.0f)) continue;  // (a height the game works out itself)
        if (EdeBodyLives(&g_edeBody[k]))
            EdeBodyPose(g_edeBody[k].was, g_edeBody[k].n, (EdeBone *)g_edeBody[k].model, g_edeBody[k].bones, p, g_edeThing[i].flags & ED_F_WALL ? NULL : &turn);
    }
    EdeNewBodies();
}

// ---------------------------------------------------------------- after a change
static EdpRow *EdeRowAdd(int id, int text, int on)
{
    static EdpRow spare;
    EdpRow *const r = g_edeRows < EDE_ROWS ? &g_edeRow[g_edeRows++] : &spare;
    memset(r, 0, sizeof *r);
    r->kind = EDP_DO, r->id = id, r->on = on, r->why = on ? "" : kEdeText[EDE_T_NOBACK];
    strncpy_s(r->name, sizeof r->name, kEdeText[text], _TRUNCATE);
    return r;
}
static int EdeBit(void *ctx, int sort, int world, int room, int slot)  // a slot no new thing may take: killed or taken in this save already (v3.117.0 PACKS: another mod's are never there together with the list's: they take no slot)
{
    (void)ctx;
    return NtBitNow(g_edeId, sort, world, room, slot) || (sort == NTH_ENEMY && NtSwordAt(room, slot));  // v3.120.0 GHOST: nor one whose number a Sword in the floor has: the new one would lie there
}
static void EdeMarkNew(int i, int pack)
{
    const EdThing *const t = &g_edeThing[i];
    EdeMark *const m = &g_edeMark[i];
    m->fresh = (unsigned char)(pack ? 2 : 1), m->changed = 0, m->group = t->group, m->move = t->why[ED_CH_MOVE] == ED_OK, m->dim = pack || (t->flags & ED_F_NOTNOW);
}
static void EdeTail(void)                      // the room's new things as the list of changes has them, the lines of the list, and what is chosen
{
    const int had = g_edeSt.sel >= g_edeStock && g_edeSt.sel < g_edeN, nWas = g_edeN;
    const EdThing was = g_edeThing[had ? g_edeSt.sel : 0];
    const int wasPack = had && EdeForeign(g_edeSt.sel);
    NthThing rest[2 * NTH_SLOTS];
    int i, k, n = 0;
    if (!EdnNthList(&g_edeChanges, g_edeId, &g_edeMine)) g_edeMine.n = 0;  // (cannot be: every change was judged)
    g_edeOther = g_edeTheirs;                                              // v3.117.0 PACKS: only one mod's new things are made: with some in the list its own
    if (g_edeMine.n) g_edeOther.n = 0;
    g_edeN = g_edeStock + EdListNew(g_edeMine.t, g_edeMine.n, EDE_WHERE, ED_OK, g_edeThing + g_edeStock, ED_ROOM_MAX - g_edeStock);
    for (i = g_edeStock; i < g_edeN; ++i) EdeMarkNew(i, 0);
    for (i = 0; i < g_edeOther.n && n < 2 * NTH_SLOTS; ++i) {              // another mod's: shown, not changed
        const NthThing *const o = &g_edeOther.t[i];
        if (o->world != g_edeStage || o->room != g_edeRoom) continue;
        rest[n++] = *o;
    }
    k = g_edeN, g_edeN += EdListNew(rest, n, EDE_WHERE, ED_W_PACK, g_edeThing + g_edeN, ED_ROOM_MAX - g_edeN);
    for (i = k; i < g_edeN; ++i) EdeMarkNew(i, 1);
    for (i = nWas; i < g_edeN; ++i) g_edeMark[i].on = g_edeMark[i].hidden = 0;  // (not projected yet)
    EdListAdds(g_edeStage, g_edeRoom, g_edeMine.t, g_edeMine.n, EdeBit, NULL, g_edeAdd);
    for (i = 0; i < ED_ADDS; ++i) {
        if (g_edeAdd[i].on && NtOff()) g_edeAdd[i].on = 0, g_edeAdd[i].why = kEdeText[EDE_T_NEWOFF];
        if (g_edeAdd[i].on && !NwHasTree2()) g_edeAdd[i].on = 0, g_edeAdd[i].why = kEdnWhy[EDN_ROOM];  // (a room without planes, 2:6: the maker finds no floor there)
        g_edeList[i] = EDE_ADD_LINE(g_edeAdd[i].sort);
    }
    g_edeListN = ED_ADDS + EdeListMake(g_edeThing, g_edeN, g_edeList + ED_ADDS, (int)(sizeof g_edeList / sizeof g_edeList[0]) - ED_ADDS);
    if (!had) return;
    for (i = g_edeStock; i < g_edeN && !(g_edeThing[i].kind == was.kind && g_edeThing[i].n == was.n && EdeForeign(i) == wasPack); ++i) {}
    if (i < g_edeN) { g_edeSt.sel = i; return; }
    g_edeSt.sel = -1, g_edeSt.page = g_edeSt.focus = 0;
    if (g_edeSt.st == EDE_CHOSEN || g_edeSt.st == EDE_PANEL) g_edeSt.st = EDE_LOOK;
}
static void EdeFresh(void)                     // signs, rows and bodies follow the list
{
    int i;
    EdeTail();
    for (i = 0; i < g_edeStock; ++i) g_edeMark[i].changed = (unsigned char)EdeChanged(i);
    g_edeRows = 0;
    if (g_edeSt.sel >= 0) g_edeRows = EdpRows(&g_edeChanges, EdeRd, NULL, EDE_WHERE, &g_edeThing[g_edeSt.sel], g_edeSt.page, g_edeRow, EDE_ROWS - 6);
    if (g_edeRows < 0) g_edeRows = 0;
    if (g_edeRows && g_edeRow[0].kind == EDP_TEXT && !strcmp(g_edeRow[0].name, g_edeThing[g_edeSt.sel].name))  // (its name stands over the window already)
        memmove(&g_edeRow[0], &g_edeRow[1], (size_t)--g_edeRows * sizeof g_edeRow[0]);
    EdeRowAdd(EDE_R_PLAY, EDE_T_PLAY, 1);
    EdeRowAdd(EDE_R_SAVE, EDE_T_SAVE, 1);
    if (g_edePack[0]) EdeRowAdd(EDE_R_SAVEAS, EDE_T_SAVEAS, 1);
    EdeRowAdd(EDE_R_ROOMBACK, EDE_T_ROOMBACK, EdcCount(&g_edeChanges, g_edeStage, g_edeRoom) > 0);
    if ((g_edePaint = TpkPaintState()) != TPK_PV_NONE) {  // v3.118.0 PAINT
        EdpRow *const r = EdeRowAdd(EDE_R_PAINT, EDE_T_PAINT, g_edePaint != TPK_PV_OLD);
        if (!r->on) r->why = kEdeText[EDE_T_PAINT_OLD];
    }
    EdeRowAdd(EDE_R_LEAVE, EDE_T_LEAVE, 1);
    EdeBodies();
}
static void EdeDirty(void) { g_edeSt.dirty = EdcSum(&g_edeChanges) != EdcSum(&g_edeWas); }  // (all undone again: nothing to ask about)
static void EdeDone(void) { EdeDirty(), EdeFresh(); }

// ---------------------------------------------------------------- in and out
static const char *EdeRowWhy(void)
{
    const DWORD stage = *ML_STAGE;
    if (stage == 0x0A) return kEdeText[EDE_T_R302];  // v3.114.0 B1: (Room 302 itself: yes)
    if (g_mhText) return kEdeText[EDE_T_TEXT];
    if (g_mfLiveFault || g_mfL.state == ML_OUT) return kEdeText[EDE_T_PHOTO];
    if (EdeViewTaken((int)stage, *(volatile DWORD *)0x1084350 != 0, g_camHooked, g_camLastM, (const void *)0x10843B0, HyViewTaken())) return kEdeText[EDE_T_SCENE];  // a scripted view
    return NULL;
}
static void EdePush(const float *m)            // the game's setter; camera.inc CamFilter hands this one on as it is and remembers nothing of it
{
    const float *const last = g_camLastM;
    const int hooked = g_camHooked;
    g_camHooked = 0;
    __try {
        ((void(__cdecl *)(const float *))0x4F7080)(m);
    } __finally {
        g_camHooked = hooked, g_camLastM = last;
    }
}
static void EdeView(void)
{
    if (g_edeCam.moved) EdeCamMat(&g_edeCam, g_edeMat);
    EdePush(g_edeMat);
}
static int EdeSameName(const char *a, const char *b)  // as Windows sees folders
{
    WCHAR x[EDW_PATH], y[EDW_PATH];
    return EdwW(a, x) && EdwW(b, y) && !lstrcmpiW(x, y);
}
// v3.117.0 PACKS: several mods may be on (g_cuOn, the first wins). The editor goes on with the first of them that it made itself, whatever stands above it
static const char *EdeOwnPack(void)            // "" = none of them is one of this editor's
{
    int i;
    for (i = 0; i < g_cuOnN && g_cuDir[0]; ++i) {
        const int state = EdwNameState(g_cuDir, g_cuOn[i]);
        if (state == EDW_NAME_OURS) return g_cuOn[i];
        if (state == EDW_NAME_UNREAD) break;   // (it may be one: not now, and no other one in its place)
    }
    return "";
}
static int EdeIsOn(const char *name)
{
    int i;
    for (i = 0; i < g_cuOnN && name[0]; ++i)
        if (EdeSameName(g_cuOn[i], name)) return 1;
    return 0;
}
// the first mod with a file of new things, but for the one named `but` (may be ""): the one whose are made (newthings.inc NtReloadC). "" = none; l = its list
static const char *EdeThingsOf(const char *but, NthList *l)
{
    int i;
    memset(l, 0, sizeof *l);
    for (i = 0; i < g_cuOnN && g_cuEnabled && g_cuDir[0] && !NtOff(); ++i) {
        if (but[0] && EdeSameName(g_cuOn[i], but)) continue;
        if (!EdwThings(g_cuDir, g_cuOn[i], l) || l->id) return g_cuOn[i];  // (a file that is not good: nobody's are made)
    }
    return "";
}
static EdsChange g_edeOut[EDC_WORDS];
static int EdeListOf(int n, PlcWord *w)        // g_edeOut as words, without the new things' (w NULL: only how many)
{
    int i, k = 0;
    for (i = 0; i < n; ++i) {
        if (EDN_IN(g_edeOut[i].va)) continue;
        if (w) memset(&w[k], 0, sizeof w[k]), w[k].va = g_edeOut[i].va, memcpy(&w[k].now, g_edeOut[i].now, 4), memcpy(&w[k].was, g_edeOut[i].old, 4), w[k].mod = PLC_NOMOD;
        ++k;
    }
    return k;
}
// every number of one of the editor's own packs, also those a mod above keeps out: a save writes the whole pack again. -1 = too many
static int EdeWordsOf(const char *name, PlcWord *w)
{
    const int n = PlcWordsOf(PlcModOf(name), w, EDC_WORDS);
    unsigned size;
    PlcU64 mark;
    EdsList l;
    // the game may have fewer (a file refused, place lists off, a save that was mended just now): then the editor's own list of what it wrote.
    // A pack changed by hand counts as the game has it (the save goes into a new one)
    if (PlcExe(&size, &mark) && !EdwLoad(g_cuDir, name, size, mark, g_edeOut, EDC_WORDS, &l) && EdeListOf(l.n, NULL) != n && EdwAsWritten(g_cuDir, name, &l)) {
        Log("editor: the pack \"%s\": %d of its %d numbers were read: the editor takes its own list", name, n < 0 ? 0 : n, EdeListOf(l.n, NULL));
        return EdeListOf(l.n, w);
    }
    return n;
}
static void EdeSync(void)                      // which list the editor starts from: the own pack in use, or what is not saved yet
{
    int ok, n;
    static NthList s_own;
    static PlcWord s_w[EDC_WORDS];
    const int fresh = !g_edeInited;
    const char *own;
    if (fresh) EdcReset(&g_edeChanges), g_edeInited = 1, g_edeSum = 0, g_edePack[0] = 0, g_edeId = 0;
    if (EdcSum(&g_edeChanges) != g_edeSum) return;                    // changes that are not saved: they stay, whatever pack is in use
    own = EdeOwnPack();
    if (own[0]) {
        if (EdwMend(g_cuDir, own)) g_plcKey = 0, InterlockedCompareExchange(&g_cuRescanAsk, 1, 0);  // (a crash in the middle of a save)
        // (its new things from its own file, not from the maker's list: that one is empty when the maker is off, and a save would throw them away)
        n = EdeWordsOf(own, s_w);              // v3.117.0 PACKS: only its own, never another mod's
        ok = EdwThings(g_cuDir, own, &s_own) && n >= 0;
        if (ok && !strcmp(g_edePack, own) && EdcSumOf(s_w, n) + EdnSumOf(&s_own) == g_edeSum) return;  // (as it was left: its steps can still be undone)
        strcpy_s(g_edePack, sizeof g_edePack, own);
        g_edeId = s_own.n ? s_own.id : 0;
        if (!ok || !EdcTakeIn(&g_edeChanges, EdeRd, NULL, s_w, n) || !EdnTakeIn(&g_edeChanges, &s_own)) {
            Log("editor: the numbers of the pack \"%s\" could not be taken in: a save makes a new pack", own);
            EdcReset(&g_edeChanges), g_edePack[0] = 0, g_edeId = 0;
        } else LogV("editor: goes on with the pack \"%s\": %d changes", g_edePack, EdcCount(&g_edeChanges, 0, 0));
    } else if (g_edePack[0]) EdcReset(&g_edeChanges), g_edePack[0] = 0, g_edeId = 0;  // its pack is no longer in use: a new list
    g_edeSum = EdcSum(&g_edeChanges);
}
static int EdeOpen(void)
{
    const char *const why = EdeRowWhy();
    NcWorld wd;
    int i, k, err = 0;
    if (g_edeOn) return 1;
    if (why) { MfSay(why); return 0; }
    EdyStop("the editor");                     // (a trial: its numbers go, the list has them; the room itself changes when it is loaded again)
    g_edeStage = (int)*ML_STAGE, g_edeRoom = (int)(*ML_ROOM & 0xFFFF), g_edeHalf = ((int(__cdecl *)(void))0x4FC830)() ? 1 : 0;
    EdeWasBits();
    g_edeN = EdListRoom(EdeRd, NULL, EDE_WHERE, g_edeThing, ED_ROOM_MAX, &err);
    if (g_edeN < 0) { MfSay(kEdeText[EDE_T_ROOM]); g_edeN = 0; return 0; }
    if (err) Log("editor: room %d:%d: its list is not complete (%d)", g_edeStage, g_edeRoom, err);
    EdeSync();
    g_edeStock = g_edeN;
    EdeThingsOf(g_edePack, &g_edeTheirs);
    memcpy(&g_edeWas, &g_edeChanges, sizeof g_edeWas);
    memset(g_edeMark, 0, sizeof g_edeMark), memset(g_edeHang, 0, sizeof g_edeHang);
    for (i = 0; i < g_edeN; ++i) {
        const EdThing *const t = &g_edeThing[i];
        int may = 0;
        for (k = 0; k < ED_CH_N; ++k) may |= t->why[k] == ED_OK;
        g_edeMark[i].dim = !may, g_edeMark[i].move = t->why[ED_CH_MOVE] == ED_OK, g_edeMark[i].group = t->group;
    }
    memcpy(g_edeBase, EDE_NEXTMAT, sizeof g_edeBase), memcpy(g_edeMat, g_edeBase, sizeof g_edeMat);
    EdeCamFrom(&g_edeCam, g_edeBase);
    memset(&wd, 0, sizeof wd);
    NwBox(&wd);
    if (wd.boxValid) g_edeCam.box = 1, memcpy(g_edeCam.lo, wd.boxMin, sizeof wd.boxMin), memcpy(g_edeCam.hi, wd.boxMax, sizeof wd.boxMax);
    g_edeBodyN = 0, g_edeLast = 0, g_edeNew = 0, g_edeExactOn = 0, g_edeRest = 0.0f, g_edeRed = NULL, g_edeRayAt = 0, g_edeLens.ok = 0;
    g_edeLive = g_edePress = 0, g_edeDx = g_edeDy = 0.0f, g_edeWheel = g_edeWheelRest = 0, g_edePad = g_mhIsPad;
    memset(g_edeStick, 0, sizeof g_edeStick);
    EdeKeysDead(&g_edeHeld);
    QueryPerformanceCounter(&g_edeT0);
    EdeOpenSt(&g_edeSt);
    g_edeOn = 1;
    HyStandAside(1);                           // v3.114.0 B1: Room 302: the body without a head is not drawn while the view is away from it
    EdeFresh();
    LogV("editor: open in room %d:%d (half %d): %d things, %d changes kept", g_edeStage, g_edeRoom, g_edeHalf, g_edeN, EdcCount(&g_edeChanges, 0, 0));
    return 1;
}
static void EdeGoBack(void);
static void EdeTypeStop(void);
static void EdeEnd(const char *why)
{
    if (!g_edeOn) return;
    EdeTypeStop();
    __try {
        if (g_edeSt.st == EDE_HELD) EdeGoBack();
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        LogAnomaly("editor", "letting go faulted (code %08lX)", GetExceptionCode());
    }
    g_edeOn = 0, g_edeSt.st = EDE_CLOSED;
    HyStandAside(0);
    while (g_edeBodyN > 0) EdeBodyBack(g_edeBodyN - 1);
    __try {
        if (*ML_STAGE == (DWORD)g_edeStage && (int)(*ML_ROOM & 0xFFFF) == g_edeRoom) EdePush(g_edeBase);  // (another room has its own view by now)
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        LogAnomaly("editor", "putting back the view faulted (code %08lX)", GetExceptionCode());
    }
    LogV("editor: closed (%s): %d changes kept", why, EdcCount(&g_edeChanges, 0, 0));
}
static void EdePlay(void)                      // "Play it": the menu closes, the room is loaded again with the changes in it (edplay.inc)
{
    const int n = EdcOut(&g_edeChanges, g_edeOut, EDC_WORDS);
    const char *const own = EdeIsOn(g_edePack) ? g_edePack : NULL;  // (the list of a mod that is on: what was taken out of it is out)
    static NthList s_new;
    int ok = n >= 0 && EdnNthList(&g_edeChanges, g_edeId, &s_new);
    if (ok && !s_new.n && g_edeTheirs.n) s_new = g_edeTheirs;  // v3.117.0 PACKS: as after a save: one mod's new things, the list's own first
    if (!ok || !EdyStartNew(g_edeOut, n, own, &s_new, g_edeStage, g_edeRoom)) {
        MfSay(n >= 0 && EdyWhy()[0] ? EdyWhy() : kEdeText[EDE_T_NOWAY]);
        return;
    }
    g_edeTried = s_new;
    MfCloseSoon();
}
static unsigned EdeRnd(void *ctx)              // numbers nobody chose: a pack's number only has to be another one than other packs'
{
    struct { LARGE_INTEGER t; DWORD tick, pid, n; } x;
    static DWORD s_n;
    PlcU64 h;
    (void)ctx;
    memset(&x, 0, sizeof x);
    QueryPerformanceCounter(&x.t), x.tick = GetTickCount(), x.pid = GetCurrentProcessId(), x.n = ++s_n;
    h = PlcFnv(PLC_FNV0, (const unsigned char *)&x, sizeof x);
    return (unsigned)(h ^ h >> 32);
}
// v3.114.0 A1: the list l as the pack `name` (UTF-8; "" = the next "My Edit n"); add: it is one of the editor's own; have: the number its new things have.
// 1 = saved: l is the session's list now and the pack is the first of those that are on (v3.117.0 PACKS: no other
// goes off, but for the one the list was of when it is saved under another name: what was taken back in the list would come back from there). 0 = *r says why not, and nothing has changed
static int EdeWrite(const EdcList *l, const char *name, int add, unsigned have, EdwResult *r)
{
    const int n = EdcOut(l, g_edeOut, EDC_WORDS);
    char say[256], off[CU_NAME_MAX], from[CU_NAME_MAX], nm[CU_NAME_MAX + 8], shown[EDS_NAME_BYTES + 1];
    const unsigned id = EdnId(have, EdeRnd, NULL);  // (two packs with one number would share what was killed and taken)
    static NthList s_l;
    unsigned size;
    PlcU64 mark;
    memset(r, 0, sizeof *r);
    r->code = EDW_FAILED, strcpy_s(r->why, sizeof r->why, kEdeText[EDE_T_NOWAY]);
    if (n < 0 || !PlcExe(&size, &mark)) return 0;
    strcpy_s(off, sizeof off, EdeThingsOf("", &s_l));  // v3.117.0 PACKS: whose new things are made now
    if (!s_l.n || !EdnNthList(l, id, &s_l) || !s_l.n) off[0] = 0;  // (they stay when the saved pack has none)
    if (!EdwSave(g_cuDir, name, add, "", "Made with the editor in the game.", g_edeOut, n, size, mark, id, r)) {
        Log("editor: not saved: %s", r->why);
        return 0;
    }
    if (l != &g_edeChanges) memcpy(&g_edeChanges, l, sizeof g_edeChanges), g_edeLast = 0;
    strcpy_s(from, sizeof from, EdeIsOn(g_edePack) ? g_edePack : "");
    strcpy_s(g_edePack, sizeof g_edePack, EdwPackName());
    if (EdeSameName(from, g_edePack)) from[0] = 0;
    g_edeId = id;
    g_edeSum = EdcSum(&g_edeChanges);
    memcpy(&g_edeWas, &g_edeChanges, sizeof g_edeWas);
    g_edeSt.dirty = 0;
    Log("editor: %d changes (%d numbers) saved as the pack \"%s\"", EdcCount(&g_edeChanges, 0, 0), n, g_edePack);
    PkPacksFront(g_edePack, from, "editor");   // read at the next frame
    EdeThingsOf(g_edePack, &g_edeTheirs);
    EdeFresh();
    EdeNameShown(g_edePack, shown, sizeof shown);
    if (!g_cuEnabled) _snprintf_s(say, sizeof say, _TRUNCATE, kEdeText[EDE_T_SAVEDWAIT], shown);
    else if (off[0] && !EdeSameName(off, g_edePack) && !EdeSameName(off, from)) PkPacksName(off, nm, sizeof nm), _snprintf_s(say, sizeof say, _TRUNCATE, kEdeText[EDE_T_SAVEDOFF], shown, nm);
    else if (from[0]) PkPacksName(from, nm, sizeof nm), _snprintf_s(say, sizeof say, _TRUNCATE, kEdeText[EDE_T_SAVEDFOR], shown, nm);
    else _snprintf_s(say, sizeof say, _TRUNCATE, kEdeText[EDE_T_SAVED], shown);
    MfSay(say);
    return 1;
}
static int EdeMaySave(void)
{
    const int n = EdcOut(&g_edeChanges, g_edeOut, EDC_WORDS);
    if (n < 0 || (!n && !g_edePack[0])) { MfSay(kEdeText[n < 0 ? EDE_T_NOWAY : EDE_T_NOSAVE]); return 0; }
    if (!g_cuDir[0]) { MfSay(kEdeText[EDE_T_NOFOLDER]); return 0; }
    return 1;
}
static void EdeTypeStop(void)                  // whatever ended it: the key that did is nobody else's (CnTypeHandOver waits until all are up)
{
    if (!g_edeName.on) return;
    g_edeName.on = 0, g_edeTypeEnd = g_edeTypeBuzz = 0;
    CnTypeHandOver();
    EdeKeysDead(&g_edeHeld), g_edeLive = g_edePress = 0;
}
static void EdeNameAsk(const char *name)       // the small window with the name; "" = the next free "My Edit n", marked
{
    char own[EDS_NAME_BYTES + 1];
    int k;
    for (k = 1, own[0] = 0; k <= 99; ++k) {
        _snprintf_s(own, sizeof own, _TRUNCATE, "My Edit %d", k);
        if (EdwNameState(g_cuDir, own) == EDW_NAME_FREE) break;
    }
    if (k > 99) own[0] = 0;
    OpsEditBegin(&g_edeName, EdeNameTakes, 0, name, own);
    g_edeTypeEnd = g_edeTypeFree = g_edeTypeMsgs = g_edeTypeKeys = g_edeTypeBuzz = 0;
    g_typing = 2;
    if (g_edeSt.st != EDE_NAME && g_edeSt.st != EDE_OURS) g_edeSt.back = g_edeSt.st;
    g_edeSt.st = EDE_NAME, g_edeSt.down = 0;
}
static void EdeSaveNew(void)                   // "Save under another name", and the first save: a pack of its own
{
    EdwResult r;
    if (!EdeMaySave()) return;
    if (CnTypeReady()) EdeNameAsk("");
    else if (!EdeWrite(&g_edeChanges, "", 0, 0, &r)) MfSay(r.why);  // (no key messages: as before names could be typed)
}
static void EdeSave(void)                      // "Save as a pack": into the editor's own pack without a question, or a new one
{
    EdwResult r;
    if (!g_edePack[0]) { EdeSaveNew(); return; }
    if (!EdeMaySave() || EdeWrite(&g_edeChanges, g_edePack, 1, g_edeId, &r)) return;
    if (r.code != EDW_HAND && r.code != EDW_TAKEN) { MfSay(r.why); return; }
    Log("editor: the pack \"%s\" is left as it is (%s): the changes go into a new one", g_edePack, r.why);
    EdeSaveNew();                              // changed by hand since: that pack stays as it is
    if (g_edeSt.st == EDE_NAME) MfSay(kEdeText[EDE_T_NEWNAME]);
}
static void EdeNameOnDisk(char *name)          // "both" for the folder "Both": from here on as the folder has it (the pack list knows it by that name)
{
    char p[EDW_PATH], got[EDS_NAME_BYTES + 1];
    WCHAR w[EDW_PATH];
    WIN32_FIND_DATAW fd;
    HANDLE h;
    if (!EdwJoin(p, g_cuDir, name) || !EdwW(p, w) || (h = FindFirstFileW(w, &fd)) == INVALID_HANDLE_VALUE) return;
    FindClose(h);
    if (WideCharToMultiByte(CP_UTF8, 0, fd.cFileName, -1, got, sizeof got, NULL, NULL) > 0 && EdeSameName(got, name)) strcpy_s(name, EDS_NAME_BYTES + 1, got);  // (a short 8.3 name typed: left alone)
}
static void EdeNameTake(unsigned now)          // Enter, A or the line "Save"
{
    char utf[2 * OPE_MAX + 1], name[EDS_NAME_BYTES + 1];
    EdwResult r;
    int state;
    EdeNameUtf8(g_edeName.s, utf, sizeof utf);
    if (!EdsSafeName(utf, name)) { MfSay(kEdeText[EDE_T_NAMELESS]), MhSound(0x9C44, now, 0); return; }
    if (g_edePack[0] && EdeSameName(name, g_edePack)) {  // the pack it is in already
        EdeTypeStop(), g_edeSt.st = g_edeSt.back, EdeSave();
        return;
    }
    state = EdwNameState(g_cuDir, name);
    if (state == EDW_NAME_TAKEN) { MfSay(kEdeText[EDE_T_TAKEN]), MhSound(0x9C44, now, 0); return; }  // (never written over)
    EdeTypeStop();
    if (state == EDW_NAME_OURS) {
        EdeNameOnDisk(name);
        strcpy_s(g_edeTo, sizeof g_edeTo, name);
        g_edeSt.st = EDE_OURS, g_edeSt.ask = EDE_OURS_ADD, MhSound(0x9C40, now, 0);
        return;
    }
    g_edeSt.st = g_edeSt.back, MhSound(0x9C48, now, 0);
    if (!EdeWrite(&g_edeChanges, name, 0, 0, &r)) MfSay(r.why);
}
static int EdeBitOf(void *ctx, int sort, int world, int room, int slot) { return NtBitNow(*(const unsigned *)ctx, sort, world, room, slot); }
static void EdeAddTo(void)                     // "Add to it": what that pack holds, and this list on top of it (EdcJoin)
{
    static NthList s_new;
    EdcList *const l = (EdcList *)calloc(1, sizeof *l);
    PlcWord *const w = (PlcWord *)calloc(EDC_WORDS, sizeof *w);
    unsigned size, id = 0;
    PlcU64 mark;
    EdsList head;
    EdwResult r;
    int n = 0, why = -1;
    g_edeSt.st = g_edeSt.back;
    r.why[0] = 0;
    if (l && w && PlcExe(&size, &mark)) {
        EdwMend(g_cuDir, g_edeTo);             // (a crash in the middle of a save)
        if (!EdwLoad(g_cuDir, g_edeTo, size, mark, g_edeOut, EDC_WORDS, &head) && EdwThings(g_cuDir, g_edeTo, &s_new)) {
            n = EdeListOf(head.n, w);
            id = s_new.n ? s_new.id : 0;
            if (EdcTakeIn(l, EdeRd, NULL, w, n) && EdnTakeIn(l, &s_new)) why = EdcJoin(l, &g_edeChanges, EdeBitOf, &id);
        }
    }
    if (why) {
        Log("editor: nothing was added to the pack \"%s\" (%d)", g_edeTo, why);
        MfSay(why > 0 ? EdcWhyOf(why) : kEdeText[EDE_T_NOJOIN]);
    } else if (!EdeWrite(l, g_edeTo, 1, id, &r)) MfSay(r.why);
    free(w), free(l);
}
static int EdeTypeMsg(unsigned msg, unsigned wp, long lp)  // HookProc: the window's messages while a name is typed
{
    int r;
    if (!g_edeName.on) return 0;
    if (msg == WM_CHAR && wp >= 0x80) {        // a letter with an accent: from the PC's own code page to the one the menu's font has, if it has that letter
        const char c = (char)wp;
        const HstFont *const f = HstFontNow();
        WCHAR u = 0;
        wp = MultiByteToWideChar(CP_ACP, MB_ERR_INVALID_CHARS, &c, 1, &u, 1) == 1 && u >= 0xC0 && u <= 0xFF && f->ready && f->width[u - 0x20] ? u : 0xFFFFu;
    }
    if (!OpsEditMsg(&g_edeName, g_edeTypeEnd, msg, wp, lp, &r)) return 0;
    ++g_edeTypeMsgs, g_edePad = 0;             // (the keyboard is in use: its line at the bottom)
    if ((r == OPE_KEEP || r == OPE_LEAVE) && g_edeTypeFree) g_edeTypeEnd = r;  // (not the Enter that opened the window)
    if (r == OPE_REFUSED) g_edeTypeBuzz = 1;
    return 1;
}

// ---------------------------------------------------------------- the input (each poll; nothing of it reaches the game: MhPoll blanks its words)
static float EdeAxis(long v) { return v > 250 ? (float)(v > 1000 ? 750 : v - 250) / 750.0f : v < -250 ? (float)(v < -1000 ? -750 : v + 250) / 750.0f : 0.0f; }
static void EdeTypeKeys(const BYTE *in, EdeKeys *down)  // v3.114.0 A1: while a name is typed the keys are the window's messages; only pad and mouse buttons are looked at here
{
    int i, any = 0;
    for (i = 0; i < 256; ++i) any |= in[0x50 + i] & 0x80;
    if (!any && !(*down & EDE_PADKEYS)) g_edeTypeFree = 1;       // (the Enter or A that opened the window is up)
    if (any && g_edeTypeFree && !g_edeTypeMsgs && ++g_edeTypeKeys >= 5) {  // the window gets no messages: Enter and Esc from here, so that nobody is stuck
        if (g_edeTypeKeys == 5) Log("editor: typing a name: the window gets no key messages");
        if (*down & EDE_B(EDE_K_ENTER)) g_edeTypeEnd = OPE_KEEP;
        if (*down & EDE_B(EDE_K_ESC)) g_edeTypeEnd = OPE_LEAVE;
    }
    *down &= EDE_PADKEYS | EDE_B(EDE_K_ML) | EDE_B(EDE_K_MR);
}
static void EdePoll(const BYTE *in, unsigned now, int front)
{
    static const struct { BYTE dik, k; } kDik[] = { { 0x11, EDE_K_FWD }, { 0x1F, EDE_K_BACK }, { 0x1E, EDE_K_LEFT }, { 0x20, EDE_K_RIGHT }, { 0x12, EDE_K_UP }, { 0x10, EDE_K_DOWN },
        { 0x2A, EDE_K_FAST }, { 0x36, EDE_K_FAST }, { 0x1D, EDE_K_CTRL }, { 0x9D, EDE_K_CTRL }, { 0xC8, EDE_K_AU }, { 0xD0, EDE_K_AD }, { 0xCB, EDE_K_AL }, { 0xCD, EDE_K_AR },
        { 0xC9, EDE_K_PGUP }, { 0xD1, EDE_K_PGDN }, { 0x0F, EDE_K_TAB }, { 0x1C, EDE_K_ENTER }, { 0x9C, EDE_K_ENTER }, { 0x01, EDE_K_ESC }, { 0x3F, EDE_K_F5 } };
    static const struct { char vk; BYTE k; } kVk[] = { { 'R', EDE_K_R }, { 'T', EDE_K_T }, { 'L', EDE_K_L }, { 'Z', EDE_K_Z }, { 'Y', EDE_K_Y }, { 'B', EDE_K_LIGHT }, { 'H', EDE_K_HOME }, { 'N', EDE_K_NEW }, { 'P', EDE_K_PAINT } };  // (by their letter: Z and Y change places on some keyboards)
    static const BYTE kBtn[12] = { EDE_K_PA, EDE_K_PB, EDE_K_PX, EDE_K_PY, EDE_K_PLB, EDE_K_PRB, EDE_K_PLT, EDE_K_PRT, EDE_K_N, EDE_K_PSTART, EDE_K_PLS, EDE_K_PRS };
    static const BYTE kPov[4] = { EDE_K_PU, EDE_K_PR, EDE_K_PD, EDE_K_PL };
    EdeKeys down = 0, press;
    long rx = 0, ry = 0;
    int i;
    if (!front) {
        EdeKeysDead(&g_edeHeld);
        g_edeLive = g_edePress = 0, g_edeDx = g_edeDy = 0.0f, g_edeWheel = 0;
        memset(g_edeStick, 0, sizeof g_edeStick);
        return;
    }
    for (i = 0; i < (int)(sizeof kDik / sizeof kDik[0]); ++i)
        if (in[0x50 + kDik[i].dik] & 0x80) down |= EDE_B(kDik[i].k);
    for (i = 0; i < (int)(sizeof kVk / sizeof kVk[0]); ++i)
        if (GetAsyncKeyState(kVk[i].vk) & 0x8000) down |= EDE_B(kVk[i].k);
    if (g_mhVk && (GetAsyncKeyState(g_mhVk) & 0x8000)) down |= EDE_B(EDE_K_MENU);
    if (MH_MOUSE[9]) down |= EDE_B(EDE_K_ML);
    if (MH_MOUSE[10]) down |= EDE_B(EDE_K_MR);
    memset(g_edeStick, 0, sizeof g_edeStick);
    if (*(void *const *)(in + 0xC)) {
        for (i = 0; i < 12; ++i)
            if (in[0x180 + i] && kBtn[i] != EDE_K_N) down |= EDE_B(kBtn[i]);
        for (i = 0; i < 4; ++i)
            if (((const int *)(in + 0x260))[i]) down |= EDE_B(kPov[i]);
        g_edeStick[0] = EdeAxis(g_omCapX), g_edeStick[1] = EdeAxis(g_omCapY);
        if (MhRightStick(in, &rx, &ry) && !OmLookMap(rx, ry, OM_LOOK_DZ, &g_edeStick[2], &g_edeStick[3])) g_edeStick[2] = g_edeStick[3] = 0.0f;
    }
    if (g_edeName.on) EdeTypeKeys(in, &down);
    g_edeLive = EdeKeysStep(&g_edeHeld, down, &press);
    g_edePress |= press;
    {
        const float x = *(volatile float *)&MH_MOUSE[7] * FxW(), y = *(volatile float *)&MH_MOUSE[8] * FxH();
        const int moved = (MH_MOUSE[1] & 3) != 0 && x == x && y == y && (fabsf(x - g_mhIn.mx) > 0.5f || fabsf(y - g_mhIn.my) > 0.5f);
        const float k = 0.011f * 0.01745329f * (float)g_cmSens;  // (Mouse Sensitivity, as the shoulder camera)
        if (x == x && y == y) g_mhIn.mx = x, g_mhIn.my = y;
        if (MH_MOUSE[1] & 3) g_edeDx += (float)MH_MOUSE[2] * k, g_edeDy += (float)MH_MOUSE[3] * k;
        if (MH_MOUSE[1] & 4) g_edeWheel += MfWheelTurn(&g_edeWheelRest, MH_MOUSE[4]);
        if (moved || g_edeWheel || (press & ~EDE_PADKEYS)) g_edePad = 0;
        if ((press & EDE_PADKEYS) || g_edeStick[0] != 0.0f || g_edeStick[1] != 0.0f || g_edeStick[2] != 0.0f || g_edeStick[3] != 0.0f) g_edePad = 1;
        if (moved || g_edeWheel || (press & (EDE_B(EDE_K_ML) | EDE_B(EDE_K_MR)))) g_mhMouseT = now;
        g_mhIsPad = g_edePad;
    }
}

// ---------------------------------------------------------------- the hold: where it may stand
static int EdeLine(const float *a, const float *b)  // 1 = something of the room lies between; its plane in g_nwPlane
{
    g_nwLine[0] = a[0], g_nwLine[1] = a[1], g_nwLine[2] = a[2], g_nwLine[3] = 1.0f;
    g_nwLine[4] = b[0], g_nwLine[5] = b[1], g_nwLine[6] = b[2], g_nwLine[7] = 1.0f;
    return ((int(__cdecl *)(float *, float *))0x561CD0)(g_nwLine, g_nwPlane) != 0;
}
static int EdeBlocked(void *ctx, const float *a, const float *b) { (void)ctx; return NwHasTree2() && EdeLine(a, b); }
static int EdeFloorNear(const float *p, float *y)  // under it, or a little over it (rounded ground: the game lifts them onto it)
{
    return NwFloor(NULL, p[0], p[1] - 60.0f, p[1] + 400.0f, p[2], y) || NwFloor(NULL, p[0], p[1] - 200.0f, p[1] - 60.0f, p[2], y);
}
static int EdeHangs(int i)                     // it has no floor in the game either (on a wall, over a shaft): it moves at its own height, without the floor's rules
{
    float y;
    if (g_edeThing[i].flags & ED_F_NEW) return 0;  // (it needs a floor, always)
    if (g_edeThing[i].flags & ED_F_WALL) return 1;
    if (!g_edeHang[i] && NwHasTree2()) g_edeHang[i] = EdeFloorNear(g_edeThing[i].place, &y) ? -1 : 1;
    return g_edeHang[i] > 0;
}
static int EdeFloorAt(int i, const float *p, float *y)  // the floor under (or a little over) p for this thing. NULL reason = 0: found; else EDE_T_*
{
    const EdThing *const t = &g_edeThing[i];
    if (t->kind == ED_K_ENEMY && g_gtWorldOk && SsFnsOk() && NwHasTree2()) {  // an enemy: the game's own questions (spawnsite.inc)
        float c[3] = { p[0], p[1], p[2] };
        int r;
        if (!EdeFloorNear(p, &c[1])) return EDE_T_NOFLOOR;
        r = SsMonTest(NULL, c);
        if (r == SSW_FLOOR || r == SSW_WALL) return r == SSW_FLOOR ? EDE_T_NOFLOOR : EDE_T_WALL;  // (a tight corner or somebody who stands there now: the game's own places are like that too)
        *y = c[1];
        return 0;
    }
    if (!NwHasTree2() || !EdeFloorNear(p, y)) return EDE_T_NOFLOOR;
    return NwSolid(NULL, p[0], *y - 8.0f, p[2]) == 1 ? EDE_T_WALL : 0;
}
// v3.115.0 X3: a new Wall Man. The hand moves a point on the floor (g_edeExact) and he hangs on the wall nearest to it, looking away from it
#define EDE_WALL_REACH 300.0f
static int EdeOnWall(int i) { return i >= 0 && i < g_edeN && (g_edeThing[i].flags & ED_F_NEW) && g_edeThing[i].kind == ED_K_ENEMY && NthWallKind(g_edeThing[i].type); }
static int EdeWallNear(const float *foot, float *place, float *turn)  // his place and turn on the nearest good wall (edpanel_sim.h asks too)
{
    float b[3], y;
    if (!g_gtWorldOk || !NwHasTree2() || !NthWallNear(NwRay, NULL, foot, EDE_WALL_REACH, place, turn)) return 0;
    b[0] = place[0] + sinf(*turn) * NTH_WALL_OUT, b[1] = place[1] + NTH_WALL_HIGH, b[2] = place[2] + cosf(*turn) * NTH_WALL_OUT;
    return EdeFloorNear(b, &y);                // (the maker asks for a floor before the wall)
}
static void EdeHandOf(int i, const float *p)   // the hand's point for him where he hangs
{
    const float a = EdeTurnOf(i);
    g_edeExact[0] = p[0] + sinf(a) * 40.0f, g_edeExact[1] = p[1] + NTH_WALL_HIGH, g_edeExact[2] = p[2] + cosf(a) * 40.0f, g_edeExactOn = 1;
}
static int EdeUnderPointer(float x, float y, float *p)  // where the pointer's ray meets the floor; a wall: the floor before it
{
    const float *const eye = &g_edeLens.m[12];
    float d[3], far_[3];
    int k;
    if (!NwHasTree2() || !EdeRay(&g_edeLens, x, y, d)) return EDE_T_NOFLOOR;
    for (k = 0; k < 3; ++k) far_[k] = eye[k] + d[k] * 12000.0f;
    if (!EdeLine(eye, far_) || !((int(__cdecl *)(float *, float *, float *))0x41E9C0)(g_nwLine, g_nwPlane, g_nwHit)) return EDE_T_NOFLOOR;
    for (k = 0; k < 3; ++k) {
        if (!EdeFinite(g_nwHit[k])) return EDE_T_NOFLOOR;
        p[k] = g_nwHit[k];
    }
    if (fabsf(g_nwPlane[1]) > 0.6f && d[1] > 0.0f) return 0;
    {
        const float l = sqrtf(d[0] * d[0] + d[2] * d[2]);
        if (g_edeSt.st == EDE_HELD && EdeOnWall(g_edeSt.sel) && fabsf(g_nwPlane[1]) < 0.2f) {  // (straight out of the wall: he is where the pointer is)
            const float s = g_nwPlane[0] * d[0] + g_nwPlane[2] * d[2] > 0.0f ? -40.0f : 40.0f;
            p[0] += g_nwPlane[0] * s, p[2] += g_nwPlane[2] * s;
        } else if (l > 1e-3f) p[0] -= d[0] / l * 90.0f, p[2] -= d[2] / l * 90.0f;
    }
    return NwFloor(NULL, p[0], p[1], p[1] + 2000.0f, p[2], &p[1]) ? 0 : EDE_T_NOFLOOR;
}
static int EdeTake(int r, int kind)            // E4's answer: 1 = taken
{
    if (r == EDC_OK) { g_edeLast = kind, EdeDirty(); return 1; }
    g_edeRed = EdcWhyOf(r);
    return 0;
}
// p = the wanted place, its height counted from the floor when `floor`. 1 = it stands there now; else g_edeRed says why not
static int EdeMoveTo(float *p, int floor)
{
    const int i = g_edeSt.sel;
    float y = p[1];
    g_edeRed = NULL;
    if (EdeOnWall(i)) {                        // v3.115.0 X3: p is the hand's point, and becomes his place
        float at[3], a;
        const int why = !NwHasTree2() || !EdeFloorNear(p, &y) ? EDE_T_NOFLOOR : EdeWallNear((p[1] = y, p), at, &a) ? 0 : EDE_T_NOWALL;
        if (!why || g_edeSt.st == EDE_HELD) memcpy(g_edeExact, p, sizeof g_edeExact), g_edeExactOn = 1;
        if (why) { p[1] -= NTH_WALL_HIGH, g_edeRed = kEdeText[why]; return 0; }
        memcpy(p, at, sizeof at);
        return EdeTake(EdnStand(&g_edeChanges, g_edeStage, g_edeRoom, NTH_ENEMY, EdnSlotOf(&g_edeThing[i]), -1, at, a, g_edeLast == 1), 1);
    }
    if (floor && !EdeHangs(i)) {
        const int why = EdeFloorAt(i, p, &y);
        p[1] = (why ? p[1] : y) + g_edeLift;
        if (why) { g_edeRed = kEdeText[why]; return 0; }
    }
    return EdeTake(EdcMove(&g_edeChanges, EdeRd, NULL, EDE_WHERE, &g_edeThing[i], p, g_edeLast == 1), 1);
}
static int EdeTurnTo(float a)
{
    g_edeRed = NULL;
    if (EdeOnWall(g_edeSt.sel)) { g_edeRed = kEdeText[EDE_T_ONWALL]; return 0; }  // v3.115.0 X3
    if (g_edeThing[g_edeSt.sel].flags & ED_F_NEW) a = EdeTurnWhole(a, &g_edeRest);
    return EdeTake(EdcTurn(&g_edeChanges, EdeRd, NULL, EDE_WHERE, &g_edeThing[g_edeSt.sel], EdeWrap(a), g_edeLast == 2), 2);
}
static float EdeLiftOf(int i, const float *p)  // how high over the floor it stands now
{
    float y;
    if (EdeHangs(i) || EdeOnWall(i) || !NwHasTree2() || (!NwFloor(NULL, p[0], p[1] - 10.0f, p[1] + 600.0f, p[2], &y) && !EdeFloorNear(p, &y))) return 0.0f;
    return p[1] - y;
}
static void EdeNotAdded(void)                  // the new thing in the hand was never there: every step of this hold goes, the last of them its adding, and none can be done again
{
    EdcList *const l = &g_edeChanges;
    const int sort = EdnSortOf(&g_edeThing[g_edeSt.sel]), slot = EdnSlotOf(&g_edeThing[g_edeSt.sel]);
    NthThing t;
    while (l->at > 0 && EdnRead(l, g_edeStage, g_edeRoom, sort, slot, &t)) EdcUndo(l);
    if (EdnRead(l, g_edeStage, g_edeRoom, sort, slot, &t)) EdnAway(l, g_edeStage, g_edeRoom, sort, slot);  // (its step fell out of the undo list)
    else l->nSteps = l->at, l->nEnt = l->at ? l->s[l->at - 1].first + l->s[l->at - 1].n : 0;
}
static void EdeGoBack(void)                    // the hold ends where it began
{
    const EdThing *const t = &g_edeThing[g_edeSt.sel];
    if (g_edeNew) {
        EdeNotAdded();
        g_edeNew = 0, g_edeMoved = g_edeTurned = 0, g_edeLast = 0, g_edeRed = NULL, g_edeSt.dirty = g_edeSt.dirty0;
        return;
    }
    if (g_edeMoved && EdeOnWall(g_edeSt.sel)) EdnStand(&g_edeChanges, g_edeStage, g_edeRoom, NTH_ENEMY, EdnSlotOf(t), -1, g_edeFrom, g_edeFromTurn, g_edeLast == 1);  // v3.115.0 X3
    else if (g_edeMoved) EdcMove(&g_edeChanges, EdeRd, NULL, EDE_WHERE, t, g_edeFrom, g_edeLast == 1);
    if (g_edeTurned) EdcTurn(&g_edeChanges, EdeRd, NULL, EDE_WHERE, t, g_edeFromTurn, g_edeLast == 2);
    memcpy(g_edeAt, g_edeFrom, sizeof g_edeAt);
    g_edeMoved = g_edeTurned = 0, g_edeLast = 0, g_edeRed = NULL, g_edeSt.dirty = g_edeSt.dirty0;
}
static void EdeHands(const EdeOut *o, int was, int sel, unsigned now)  // was, sel: before this step
{
    int moved = 0;
    if (o->fresh) g_edeLast = 0, g_edeExactOn = g_edeExactOn && g_edeSt.st == EDE_HELD && EdeOnWall(g_edeSt.sel), g_edeRest = 0.0f;
    if (o->act & EDE_O_CANCEL) {
        const int st = g_edeSt.st, s = g_edeSt.sel;
        g_edeSt.sel = sel, EdeGoBack(), g_edeSt.sel = s, g_edeSt.st = st;
        MhSound(0x9C42, now, 0), moved = 1;
    }
    if (o->act & EDE_O_GRAB) {
        {                                      // (EdePlace answers with the held place by now: the list itself is asked)
            unsigned v;
            int k;
            for (k = 0; k < 3; ++k) {
                g_edeFrom[k] = g_edeThing[g_edeSt.sel].place[k];
                if (EdcNow(&g_edeChanges, g_edeThing[g_edeSt.sel].placeVa + 4u * (unsigned)k, &v)) memcpy(&g_edeFrom[k], &v, 4);
            }
        }
        memcpy(g_edeAt, g_edeFrom, sizeof g_edeAt);
        g_edeFromTurn = EdeTurnOf(g_edeSt.sel), g_edeLift = EdeLiftOf(g_edeSt.sel, g_edeFrom);
        if (EdeOnWall(g_edeSt.sel)) EdeHandOf(g_edeSt.sel, g_edeFrom);  // v3.115.0 X3
        memset(&g_edeSpin, 0, sizeof g_edeSpin), EdeRingAt(g_edeFrom, 0.0f, 0.0f, g_edeSpinAt);
        if (g_edeSt.ring) EdeSpinStep(&g_edeSpin, &g_edeLens, g_edeSpinAt, g_edeRingR, g_edeRingPx, g_mhIn.mx, g_mhIn.my);  // (from here on)
        g_edeMoved = g_edeTurned = 0, g_edeRed = NULL, g_edeRest = 0.0f;
        g_edeGrabX = g_edeFoot[g_edeSt.sel][0] - g_edeSt.x0, g_edeGrabY = g_edeFoot[g_edeSt.sel][1] - g_edeSt.y0;
        MhSound(0x9C48, now, 0), moved = 1;
    }
    if (o->act & EDE_O_SPIN) {                 // v3.114.0 A1: one step however long it is dragged (EdeTurnTo: g_edeLast)
        float a = g_edeFromTurn + EdeSpinStep(&g_edeSpin, &g_edeLens, g_edeSpinAt, g_edeRingR, g_edeRingPx, g_mhIn.mx, g_mhIn.my);
        if (o->snap) a = EdeTurnStep(a);
        if (fabsf(EdeWrap(a - EdeTurnOf(g_edeSt.sel))) > ((g_edeThing[g_edeSt.sel].flags & ED_F_NEW) ? 0.5f * EDE_PI / 180.0f : 1e-4f)) {
            if (EdeTurnTo(a)) g_edeTurned = 1, moved = 1;
            else MfSay(g_edeRed);
            g_edeRed = NULL, g_edeRest = 0.0f;  // (its place is a good one)
        }
    }
    if (o->act & EDE_O_DRAG) {
        const float *const last = EdeOnWall(g_edeSt.sel) ? g_edeExact : g_edeAt;  // (v3.115.0 X3: his place is not where the hand is)
        float p[3];
        int why;
        if (EdeHangs(g_edeSt.sel)) {           // it stays at its own height: the ray meets that height, not a floor
            float d[3];
            const float *const eye = &g_edeLens.m[12];
            why = EDE_T_NOFLOOR;
            if (EdeRay(&g_edeLens, g_mhIn.mx + g_edeGrabX, g_mhIn.my + g_edeGrabY, d) && fabsf(d[1]) > 0.02f) {
                const float k = (g_edeFrom[1] - eye[1]) / d[1];
                if (k > 0.0f && k < 12000.0f) p[0] = eye[0] + d[0] * k, p[1] = g_edeFrom[1], p[2] = eye[2] + d[2] * k, why = 0;
            }
        } else why = EdeUnderPointer(g_mhIn.mx + g_edeGrabX, g_mhIn.my + g_edeGrabY, p);
        if (why) g_edeRed = kEdeText[why], moved = 1;
        else if (fabsf(p[0] - last[0]) + fabsf(p[2] - last[2]) > 0.5f || fabsf(p[1] + g_edeLift - last[1]) > 0.5f || g_edeRed) {
            if (EdeMoveTo(p, 1)) g_edeMoved = 1;
            memcpy(g_edeAt, p, sizeof g_edeAt), moved = 1;  // (the red one follows the pointer too)
        }
    }
    if (o->act & EDE_O_MOVE) {
        const int held = was == EDE_HELD, i = g_edeSt.sel, floor = (o->ahead != 0.0f || o->side != 0.0f) && !EdeHangs(i);
        float p[3];
        EdePlace(i, p);
        if (!held && g_edeExactOn) memcpy(p, g_edeExact, sizeof p);
        if (!held) g_edeLift = EdeLiftOf(i, p);
        if (EdeOnWall(i)) {                    // v3.115.0 X3: along his wall and to other walls; his height is the wall's
            if (!floor && (g_edePress & EDE_NUDGE)) MfSay(kEdeText[EDE_T_ONWALL]);
            if (!g_edeExactOn) EdeHandOf(i, p);
            memcpy(p, g_edeExact, sizeof p);
        }
        EdeAlong(g_edeCam.yaw, o, p);
        if (o->up != 0.0f && !EdeOnWall(i)) g_edeLift -= o->up;
        if (floor) p[1] -= g_edeLift;          // the floor's own height
        if (EdeOnWall(i)) { if (floor && EdeMoveTo(p, 1)) g_edeMoved = held; else if (!floor && held) memcpy(p, g_edeAt, sizeof p); }
        else if (EdeMoveTo(p, floor)) g_edeMoved = held, g_edeExactOn = !held && (g_edeThing[i].flags & ED_F_NEW), memcpy(g_edeExact, p, sizeof p);
        if (held) memcpy(g_edeAt, p, sizeof g_edeAt);
        else if (g_edeRed) {
            if (g_edePress & EDE_NUDGE) MfSay(g_edeRed), MhSound(0x9C44, now, 1);
            g_edeRed = NULL;
        }
        moved = 1;
    }
    if (o->act & EDE_O_TURN) {
        const float a = EdeTurnOf(g_edeSt.sel);
        const char *const red = g_edeRed;
        if (EdeTurnTo(o->snap ? EdeTurnSnap(a, o->snap) : a + g_edeRest + o->turn)) {
            g_edeTurned |= was == EDE_HELD, g_edeRed = red, moved = 1;
            if (o->snap) MhSound(0x9C40, now, 1);
        } else {
            if (o->snap || (g_edePress & EDE_NUDGE) || was == EDE_HELD) MfSay(g_edeRed);
            g_edeRed = red;                    // (that it cannot be turned does not make its place a bad one)
        }
    }
    if (o->act & EDE_O_PUT) {
        if (g_edeRed) {
            const int s = g_edeSt.sel;
            MfSay(g_edeRed), MhSound(0x9C44, now, 0);
            g_edeSt.sel = sel, EdeGoBack(), g_edeSt.sel = s;
        } else {
            const int w = EdeNewWarn(g_edeThing, g_edeN, sel, g_edeAt);
            if (w) MfSay(kEdeText[w == EDE_W_DOOR ? EDE_T_NEARDOOR : EDE_T_MANY]);
            MhSound(0x9C48, now, 0);
        }
        g_edeLast = 0, g_edeNew = 0, moved = 1;
    }
    if (o->act & EDE_O_NOPUT) MfSay(g_edeRed ? g_edeRed : ""), MhSound(0x9C44, now, 0);
    if (moved) EdeFresh();
}

static void EdeAdd(int sort, unsigned now)     // a line "New ..." was chosen: it is made on the floor under the middle of the picture and is in the hand
{
    const EdAddLine *const a = &g_edeAdd[sort == NTH_ITEM];
    const int dirty0 = g_edeSt.dirty;
    float p[3], y;
    int why, slot = 0;
    if (!a->on) { MfSay(a->why), MhSound(0x9C44, now, 0); return; }          // (the list stays open)
    if (EdeUnderPointer(0.5f * FxW(), 0.5f * FxH(), p)) {
        MfSay(kEdeText[EDE_T_LOOKFLOOR]), MhSound(0x9C44, now, 0);
        EdeRest(&g_edeSt);                     // (the list would keep the camera still)
        return;
    }
    why = EdnAdd(&g_edeChanges, g_edeStage, g_edeRoom, sort, sort == NTH_ITEM ? EDN_DEF_ITEM : EDN_DEF_ENEMY, p, EdeWrap(g_edeCam.yaw + EDE_PI), EdeBit, NULL, &slot);  // (it looks at the camera)
    if (why) { MfSay(EdcWhyOf(why)), MhSound(0x9C44, now, 0), EdeRest(&g_edeSt); return; }
    g_edeSt.sel = -1;
    EdeDirty(), EdeTail();
    EdeHoldNew(&g_edeSt, EdeNewAt(sort, slot), g_edePad ? 0.5f * FxW() : g_mhIn.mx, g_edePad ? 0.5f * FxH() : g_mhIn.my, g_edePad, dirty0);
    g_edeNew = 1, g_edeLast = 1;               // (its first move is one step with the adding)
    memcpy(g_edeAt, p, sizeof g_edeAt), memcpy(g_edeFrom, p, sizeof g_edeFrom);
    g_edeLift = 0.0f, g_edeGrabX = g_edeGrabY = 0.0f, g_edeMoved = g_edeTurned = 0, g_edeRest = 0.0f;
    why = EdeFloorAt(g_edeSt.sel, p, &y);
    g_edeRed = why ? kEdeText[why] : NULL;     // (red: it cannot be put down before it stands elsewhere)
    MhSound(0x9C48, now, 0), EdeFresh();
}

// ---------------------------------------------------------------- the picture's measures (the drawing and the pointer use the same)
typedef struct { float w, h, u, m; MfBox win; float head, line; int first, shown, n; } EdeGeo;  // win: the panel, the list or the question; m: the margin
static int EdeGeoNow(EdeGeo *g)
{
    const float W = FxW(), H = FxH();
    const int st = g_edeSt.st;
    float fit;
    memset(g, 0, sizeof *g);
    if (W < 320.0f || H < 240.0f || W > 16384.0f || H > 16384.0f) return 0;
    fit = H / 1080.0f < W / 1100.0f ? H / 1080.0f : W / 1100.0f;       // (a narrow picture: smaller, never over the edge)
    g->w = W, g->h = H, g->u = fit * (float)MfSizeNow(g_mhSize, (int)H) / 100.0f, g->m = 24.0f * g->u;
    g->head = 50.0f * g->u, g->line = 38.0f * g->u;
    if (EdeAskRows(st)) {
        g->n = g->shown = EdeAskRows(st);
        g->win.w = (st == EDE_ASK ? 460.0f : 560.0f) * g->u, g->win.h = g->head + g->line * (float)g->n + 14.0f * g->u;
        g->win.x = floorf(0.5f * (W - g->win.w)), g->win.y = floorf(0.5f * (H - g->win.h));
        return 1;
    }
    if (st != EDE_LIST && st != EDE_PANEL && st != EDE_CHOSEN) return 1;  // (nothing chosen: no window)
    g->n = st == EDE_LIST ? g_edeListN : g_edeRows;
    g->win.w = 470.0f * g->u;
    g->shown = (int)((H - 2.0f * g->m - g->head - 70.0f * g->u) / g->line);
    if (g->shown < 1) g->shown = 1;
    if (g->shown > g->n) g->shown = g->n;
    g->win.h = g->head + g->line * (float)(g->shown ? g->shown : 1) + 14.0f * g->u;
    g->win.x = floorf(W - g->m - g->win.w), g->win.y = floorf(g->m + 26.0f * g->u);
    {
        const int at = st == EDE_LIST ? g_edeSt.item : g_edeSt.focus;
        g->first = at - g->shown / 2;
        if (g->first > g->n - g->shown) g->first = g->n - g->shown;
        if (g->first < 0) g->first = 0;
    }
    return 1;
}
static int EdeRowUnder(const EdeGeo *g, float x, float y, int *dir)  // -1 none, -2 the window but no line
{
    int k;
    *dir = 0;
    if (g->win.w <= 0.0f || !MfIn(&g->win, x, y)) return -1;
    k = (int)floorf((y - g->win.y - g->head) / g->line);
    if (y < g->win.y + g->head || k >= g->shown) return -2;
    k += g->first;
    if (!EdeAskRows(g_edeSt.st) && g_edeSt.st != EDE_LIST && g_edeRow[k].kind == EDP_STEP) *dir = x > g->win.x + 0.72f * g->win.w ? 1 : -1;
    return k;
}

static int EdeOnRing(float x, float y, int row, int hover, float u)  // v3.114.0 A1: a sign, its own too, wins over the ring; so does the window
{
    return g_edeRingOn && !g_edePad && row == -1 && hover < 0 && (g_edeSt.st == EDE_CHOSEN || g_edeSt.st == EDE_PANEL) && EdeRingHit(g_edeRingPt, g_edeRingOk, x, y, EDE_RING_BAND * u);
}

// ---------------------------------------------------------------- a frame
static void EdePaint(int mid, unsigned now)    // v3.118.0: "Paint this": where the pointer is (mid: the middle of the picture), for SH4 Texture Studio (poke.inc TpkPaintWrite)
{
    const float W = FxW(), H = FxH(), *const m = g_edeLens.m, *const eye = &m[12];
    const int st = TpkPaintState();
    float far_[3];
    TpkView v;
    int k;
    if (st == TPK_PV_NONE) return;
    memset(&v, 0, sizeof v);
    if (st == TPK_PV_OLD || !EdeRay(&g_edeLens, mid ? 0.5f * W : g_mhIn.mx, mid ? 0.5f * H : g_mhIn.my, v.dir)) {
        MfSay(kEdeText[st == TPK_PV_OLD ? EDE_T_PAINT_OLD : EDE_T_PAINT_NOT]), MhSound(0x9C44, now, 0);
        return;
    }
    v.stage = g_edeStage, v.room = g_edeRoom, v.half = g_edeHalf;
    v.yaw = atan2f(m[8], m[10]), v.pitch = asinf(m[9] > 1.0f ? 1.0f : m[9] < -1.0f ? -1.0f : m[9]);
    v.fov = 2.0f * atanf(0.5f * H / fabsf(g_edeLens.ky)), v.aspect = W / fabsf(g_edeLens.kx) * fabsf(g_edeLens.ky) / H;
    for (k = 0; k < 3; ++k) v.eye[k] = eye[k], far_[k] = eye[k] + v.dir[k] * 12000.0f;
    if (NwHasTree2() && EdeLine(eye, far_) && ((int(__cdecl *)(float *, float *, float *))0x41E9C0)(g_nwLine, g_nwPlane, g_nwHit)) {
        v.hasHit = 1;
        for (k = 0; k < 3; ++k) v.hit[k] = g_nwHit[k], v.hasHit &= EdeFinite(g_nwHit[k]);
    }
    if (!TpkPaintWrite(&v)) { MfSay(kEdeText[EDE_T_PAINT_NOT]), MhSound(0x9C44, now, 0); return; }
    MfSay(kEdeText[st == TPK_PV_OPEN ? EDE_T_PAINT_OPEN : EDE_T_PAINT_START]), MhSound(0x9C48, now, 0);
}
static void EdeRowDo(const EdeOut *o, unsigned now, EdeOut *more)
{
    const EdpRow r = g_edeRow[o->row];
    int e;
    if (o->row < 0 || o->row >= g_edeRows || r.kind == EDP_TEXT) return;
    if (r.kind == EDP_DO && o->dir) return;    // (left and right do nothing on a button)
    if (!r.on) { MfSay(r.why), MhSound(0x9C44, now, 0); return; }
    switch (r.id) {
    case EDE_R_PLAY: MhSound(0x9C48, now, 0), EdePlay(); return;
    case EDE_R_SAVE: MhSound(0x9C48, now, 0), EdeSave(); return;
    case EDE_R_SAVEAS: MhSound(0x9C48, now, 0), EdeSaveNew(); return;
    case EDE_R_ROOMBACK: EdcRoomBack(&g_edeChanges, g_edeStage, g_edeRoom), MhSound(0x9C48, now, 0), g_edeLast = 0, EdeDone(); return;
    case EDE_R_PAINT: EdePaint(1, now); return;
    case EDE_R_LEAVE: EdeAskLeave(&g_edeSt, more); return;
    }
    if (g_edeSt.sel < 0) return;
    g_edpWall = EdeWallNear, g_edpNoWall = g_edpNoGhost = g_edpNoNamed = 0;  // v3.115.0 X3
    e = EdpStep(&g_edeChanges, EdeRd, NULL, EDE_WHERE, &g_edeThing[g_edeSt.sel], g_edeSt.page, r.id, o->dir, o->big);  // (Enter = 0: a number goes back to 100 %)
    if (e == EDC_OK) MhSound(r.kind == EDP_DO ? 0x9C48 : 0x9C40, now, 1), EdeDone();
    else MfSay(EdcWhyOf(e)), MhSound(0x9C44, now, 1);
    if (g_edpNoWall) MfSay(kEdeText[EDE_T_NOWALL]);  // (that kind was passed over)
    else if (g_edpNoGhost) MfSay(EdcWhyOf(EDC_OF_EDN(EDN_TWIN)));  // v3.120.0 GHOST
    else if (g_edpNoNamed) MfSay(EdcWhyOf(EDC_OF_EDN(EDN_NAMED)));  // v3.121.0 NAMED
    g_edpNoWall = g_edpNoGhost = g_edpNoNamed = 0;
}
static int EdeFrame(int front)
{
    const unsigned now = GetTickCount();
    LARGE_INTEGER t, f;
    EdeWorld w;
    EdeIn in;
    EdeOut o, more;
    EdeGeo g;
    int i, was, sel;
    if (g_mfL.state == ML_OUT || g_mfLiveFault) {  // no moving picture any more: there is nothing to edit in
        MfSay(kEdeText[EDE_T_LOST]);
        EdeEnd("the living picture ended");
        return 1;
    }
    EdeWasBits();                              // (a pack may have been read since the last frame: a save)
    if ((TpkPaintState() > TPK_PV_OLD) != (g_edePaint > TPK_PV_OLD)) EdeFresh();  // v3.118.0: the Studio was opened for the first time while the editor is up
    QueryPerformanceCounter(&t), QueryPerformanceFrequency(&f);
    memset(&in, 0, sizeof in), memset(&w, 0, sizeof w), memset(&more, 0, sizeof more);
    in.dt = f.QuadPart > 0 ? (float)((double)(t.QuadPart - g_edeT0.QuadPart) / (double)f.QuadPart) : 0.0f;
    g_edeT0 = t;
    in.dt = in.dt > 0.1f ? 0.1f : in.dt > 0.0f ? in.dt : 0.0f;
    in.live = g_edeLive, in.press = g_edePress, in.dx = g_edeDx, in.dy = g_edeDy, in.wheel = g_edeWheel, in.pad = g_edePad, in.away = !front;
    in.lx = g_edeStick[0], in.ly = g_edeStick[1], in.rx = g_edeStick[2], in.ry = g_edeStick[3];
    in.hover = in.row = -1;
    if (EdeGeoNow(&g)) {
        in.mx = g_edePad ? 0.5f * g.w : g_mhIn.mx, in.my = g_edePad ? 0.5f * g.h : g_mhIn.my;
        if (!g_edePad) in.row = EdeRowUnder(&g, in.mx, in.my, &in.rowDir);
        if (in.row == -1) in.hover = EdePick(g_edeMark, g_edeN, in.mx, in.my, (g_edePad ? 60.0f : 26.0f) * g.u);
        in.ring = EdeOnRing(in.mx, in.my, in.row, in.hover, g.u);
    }
    in.typed = g_edeTypeEnd == OPE_KEEP ? 1 : g_edeTypeEnd == OPE_LEAVE ? 2 : 0, g_edeTypeEnd = 0;
    if (g_edeTypeBuzz) g_edeTypeBuzz = 0, MhSound(0x9C44, now, 1);
    w.m = g_edeMark, w.n = g_edeN, w.list = g_edeList, w.nList = g_edeListN, w.nRows = g_edeRows, w.red = g_edeRed != NULL;
    w.pages = g_edeSt.sel >= 0 && g_edeThing[g_edeSt.sel].group == ED_GROUP_ENEMY ? 2 : 1;
    for (i = 0; i < g_edeRows; ++i)
        if (g_edeRow[i].kind != EDP_TEXT) w.rowOk |= 1ull << i;
    was = g_edeSt.st, sel = g_edeSt.sel;
    EdeStep(&g_edeSt, &in, &w, &o);
    EdeHands(&o, was, sel, now);
    if (o.act & EDE_O_PICKED) MhSound(0x9C40, now, 1), EdeFresh();
    if (o.act & EDE_O_DENY) MfSay(g_edeSt.sel >= 0 ? kEdWhy[g_edeThing[g_edeSt.sel].why[ED_CH_MOVE]] : kEdeText[EDE_T_NOTHING]), MhSound(0x9C44, now, 0);
    if (o.act & (EDE_O_UNDO | EDE_O_AGAIN)) {
        if (o.act & EDE_O_UNDO ? EdcUndo(&g_edeChanges) : EdcAgain(&g_edeChanges)) MhSound(0x9C48, now, 0), EdeDone();
        else MfSay(kEdeText[o.act & EDE_O_UNDO ? EDE_T_NOUNDO : EDE_T_NOAGAIN]), MhSound(0x9C44, now, 0);
    }
    if (o.act & EDE_O_ADD) EdeAdd(o.sort, now);
    if (o.act & EDE_O_ROW) EdeRowDo(&o, now, &more);
    if (o.act & EDE_O_PLAY) EdePlay();
    if (o.act & EDE_O_NAMEOK) EdeNameTake(now);
    if (o.act & EDE_O_NAMENO) EdeTypeStop(), MhSound(0x9C42, now, 0);
    if (o.act & EDE_O_ADDTO) MhSound(0x9C48, now, 0), EdeAddTo();
    if (o.act & EDE_O_RENAME) {
        char was_[OPE_MAX + 1];
        strcpy_s(was_, sizeof was_, g_edeName.s), MhSound(0x9C48, now, 0), EdeNameAsk(was_);
    }
    if (o.act & EDE_O_PAINT) EdePaint(o.mid, now);
    if (o.act & EDE_O_LIGHT) g_edeLight = (g_edeLight + 1) & 3, MhSound(0x9C40, now, 1);
    if ((o.act & EDE_O_FLYTO) && (g_edeThing[g_edeSt.sel].flags & ED_F_PLACED)) {
        float p[3];
        EdePlace(g_edeSt.sel, p);
        EdeCamTo(&g_edeCam, p, EdeBlocked, NULL);
    }
    if (o.act & EDE_O_HOME) EdeCamHome(&g_edeCam, g_edeBase), MhSound(0x9C40, now, 1);
    EdeCamStep(&g_edeCam, &o, in.dt);
    g_edePress = 0, g_edeDx = g_edeDy = 0.0f, g_edeWheel = 0;
    if (!((o.act | more.act) & EDE_O_CLOSE)) return 0;
    if (o.act & EDE_O_DROP) memcpy(&g_edeChanges, &g_edeWas, sizeof g_edeWas);
    EdeEnd(o.act & EDE_O_DROP ? "left, the changes thrown away" : "left");
    return 1;
}

// ---------------------------------------------------------------- the drawing: over the finished picture, in the window's own look (its colours follow the special filters)
static unsigned EdeRgb(const HstLook *l, int group)  // (each group has a shape of its own too: a filter may take the colours away)
{
    static const unsigned kRgb[ED_GROUPS] = { 0xE8503C, 0xF2C14A, 0x58B8F0, 0xC8C8C8, 0x9A8CC0 };
    return HstMap(l, kRgb[group < ED_GROUPS ? group : ED_GROUP_OTHER], HSR_FILL);
}
static void EdeSign(HstBatch *b, float x, float y, float r, int group, HstCol c)
{
    float px[3], py[3];
    HstCol cc[3];
    cc[0] = cc[1] = cc[2] = c;
    switch (group) {
    case ED_GROUP_ENEMY: px[0] = x - r, py[0] = y - 0.8f * r, px[1] = x + r, py[1] = y - 0.8f * r, px[2] = x, py[2] = y + r, HstTri(b, px, py, cc); break;
    case ED_GROUP_PICKUP: HstDisc(b, x, y, 0.9f * r, c, c); break;
    case ED_GROUP_DOOR: HstRect(b, x - 0.65f * r, y - r, x + 0.65f * r, y + r, c, c); break;
    default:                                   // a lozenge
        px[0] = x - r, py[0] = y, px[1] = x, py[1] = y - r, px[2] = x + r, py[2] = y, HstTri(b, px, py, cc);
        py[1] = y + r, HstTri(b, px, py, cc);
        break;
    }
}
static void EdePlus(HstBatch *b, const HstLook *l, float x, float y, float r, int group, float a)  // the sign of a new thing: a shape, so that no filter takes it away
{
    const float q = 0.62f * r, w = 0.17f * r > 0.9f ? 0.17f * r : 0.9f, e = b->px;
    const HstCol dark = HstC(l, l->shadow, 0.9f * a), c = HstC(l, l->text, a);
    if (group == ED_GROUP_ENEMY) y -= 0.22f * r;                             // (the middle of the triangle)
    HstRect(b, x - q - e, y - w - e, x + q + e, y + w + e, dark, dark), HstRect(b, x - w - e, y - q - e, x + w + e, y + q + e, dark, dark);
    HstRect(b, x - q, y - w, x + q, y + w, c, c), HstRect(b, x - w, y - q, x + w, y + q, c, c);
}
static void EdeSeg(HstBatch *b, const HstLook *l, const float *p, const float *q, unsigned rgb, float a, int pass, int lit)
{
    if (lit) {                                 // v3.114.0 A1: under the pointer or in the hand: thicker and in the text's colour, so it is seen under every filter
        const float w = (b->px < 1.6f ? 1.4f : 2.0f) * (pass ? 2.2f : 3.6f);
        const HstCol c = pass ? HstC(l, l->text, 1.0f) : HstC(l, l->shadow, 0.85f);
        HstLine(b, p[0], p[1], q[0], q[1], w, c, c);
        return;
    }
    if (!pass) HstLine(b, p[0], p[1], q[0], q[1], 3.0f, HstC(l, l->shadow, 0.8f * a), HstC(l, l->shadow, 0.8f * a));
    else HstLine(b, p[0], p[1], q[0], q[1], b->px < 1.6f ? 1.4f : 2.0f, HstC(l, rgb, a), HstC(l, rgb, a));
}
static void EdeRingPts(const float *p, float r, float turn, const Viewport8 *vp, float (*s)[2], int *ok)  // the ring, then the line: its foot, its end and the two sides of the tip
{
    float w[3];
    int k;
    for (k = 0; k < EDE_RING_PT; ++k) {
        if (k < EDE_RING) EdeRingAt(p, r, (float)k * 2.0f * EDE_PI / EDE_RING, w);
        else EdeRingAt(p, k == EDE_RING ? 0.0f : k == EDE_RING + 1 ? EDE_NOSE * r : 1.25f * r, turn + (k == EDE_RING + 2 ? 0.22f : k == EDE_RING + 3 ? -0.22f : 0.0f), w);
        ok[k] = SpProject(w, vp, &s[k][0], &s[k][1], NULL);
    }
}
static void EdeRingDraw(HstBatch *b, const HstLook *l, float (*s)[2], const int *ok, unsigned rgb, float a, int lit)
{
    int k, pass;
    for (pass = 0; pass < 2; ++pass) {
        for (k = 0; k < EDE_RING; ++k)
            if (ok[k] && ok[(k + 1) % EDE_RING]) EdeSeg(b, l, s[k], s[(k + 1) % EDE_RING], rgb, a, pass, lit);
        for (k = 0; k < 4; ++k)
            if (k != 1 && ok[EDE_RING + k] && ok[EDE_RING + 1]) EdeSeg(b, l, s[EDE_RING + k], s[EDE_RING + 1], rgb, a, pass, lit);
    }
}
static void EdeRings(HstBatch *b, const HstLook *l, int lit)  // a new thing nobody sees yet: its size on the floor, and a line with a tip where it looks. Dark under light: read under every filter
{                                              // v3.114.0 A1: and the chosen thing that can be turned: the same ring, to turn it by
    Viewport8 vp;
    int i;
    memset(&vp, 0, sizeof vp);
    vp.w = (DWORD)FxW(), vp.h = (DWORD)FxH(), vp.maxZ = 1.0f;                // (g_spM: EdeProject has just read it)
    for (i = g_edeStock; i < g_edeN; ++i) {
        const EdeMark *const m = &g_edeMark[i];
        const float a = i == g_edeSt.sel ? 1.0f : m->dim || m->hidden ? 0.45f : 0.85f;
        const int red = g_edeRed && i == g_edeSt.sel && g_edeSt.st == EDE_HELD;
        float p[3], s[EDE_RING_PT][2];
        int ok[EDE_RING_PT];
        if (!m->ring || !m->on || (i == g_edeSt.sel && g_edeRingOn)) continue;
        EdePlace(i, p);
        if (EdeOnWall(i)) {                    // v3.115.0 X3: on the floor before his wall
            const float w = EdeKindSize(&g_edeThing[i]) + 5.0f, t = EdeTurnOf(i);
            p[0] += sinf(t) * w, p[1] += NTH_WALL_HIGH, p[2] += cosf(t) * w;
        }
        EdeRingPts(p, EdeKindSize(&g_edeThing[i]), EdeTurnOf(i), &vp, s, ok);
        EdeRingDraw(b, l, s, ok, red ? l->danger : EdeRgb(l, m->group), a, 0);
    }
    if (!g_edeRingOn) return;
    {
        const int red = g_edeRed && g_edeSt.st == EDE_HELD;
        EdeRingDraw(b, l, g_edeRingPt, g_edeRingOk, red ? l->danger : EdeRgb(l, g_edeMark[g_edeSt.sel].group), 1.0f, lit && !red);
    }
}
static int EdeRingFor(int i)                   // the chosen thing has a ring: it can be turned, it is there, its place is known
{
    const EdThing *const t = i >= 0 && i < g_edeN ? &g_edeThing[i] : NULL;
    return t && !EdeOnWall(i) && (t->flags & ED_F_PLACED) && t->why[ED_CH_TURN] == ED_OK && !EdeForeign(i) && !EdeGone(i) && g_edeLens.ok && (g_edeMark[i].on || g_edeSt.st == EDE_HELD);
}
static void EdeRingFit(const Viewport8 *vp, float u)  // where it is on the screen, for the drawing and the pointer
{
    const int i = g_edeSt.sel;
    float p[3], w;
    int k;
    if (!(g_edeRingOn = EdeRingFor(i))) return;
    EdePlace(i, p);
    for (k = 0, w = 0.0f; k < 3; ++k) w += (p[k] - g_edeLens.m[12 + k]) * g_edeLens.m[8 + k];
    if (w < 1.0f) w = 1.0f;                    // (behind the camera: nothing of it is drawn, it can still be turned)
    g_edeRingR = EdeRingSize(EdeKindSize(&g_edeThing[i]), w, g_edeLens.kx, u), g_edeRingPx = g_edeRingR * fabsf(g_edeLens.kx) / w;
    EdeRingPts(p, g_edeRingR, EdeTurnOf(i), vp, g_edeRingPt, g_edeRingOk);
}
static void EdeProject(const HstLook *l, float u)
{
    Viewport8 vp;
    int i, k, n, at[EDE_RAYS];
    float c[2], r[2], d[2], p[3], z = 0.0f;
    const float *const m = EDE_NOWMAT;
    (void)l;
    memset(&vp, 0, sizeof vp);
    vp.w = (DWORD)FxW(), vp.h = (DWORD)FxH(), vp.maxZ = 1.0f;
    ((void(__cdecl *)(float *))0x55BF50)(g_spM);
    g_edeLens.ok = 0;
    for (k = 0; k < 3; ++k) p[k] = m[12 + k] + 1000.0f * m[8 + k];
    if (SpProject(p, &vp, &c[0], &c[1], NULL)) {
        for (k = 0; k < 3; ++k) p[k] += 250.0f * m[k];
        if (SpProject(p, &vp, &r[0], &r[1], NULL)) {
            for (k = 0; k < 3; ++k) p[k] += 250.0f * (m[4 + k] - m[k]);
            if (SpProject(p, &vp, &d[0], &d[1], NULL)) EdeLensOf(&g_edeLens, m, c, r, d, 0.25f);
        }
    }
    for (i = 0; i < g_edeN; ++i) {
        EdeMark *const k2 = &g_edeMark[i];
        k2->on = 0;
        if (!(g_edeThing[i].flags & ED_F_PLACED)) continue;
        EdePlace(i, p);
        if (!SpProject(p, &vp, &g_edeFoot[i][0], &g_edeFoot[i][1], NULL)) continue;
        p[1] -= 45.0f;
        if (!SpProject(p, &vp, &k2->x, &k2->y, NULL)) continue;
        k2->w = g_spO[3], k2->on = k2->x > -20.0f * u && k2->y > -20.0f * u && k2->x < FxW() + 20.0f * u && k2->y < FxH() + 20.0f * u;
    }
    EdeRingFit(&vp, u);
    n = NwHasTree2() ? EdeRayTurn(g_edeMark, g_edeN, &g_edeRayAt, EDE_RAYS, at) : 0;
    for (k = 0; k < n; ++k) {
        EdePlace(at[k], p), p[1] -= 45.0f, z = 0.0f;
        for (i = 0; i < 3; ++i) z += (p[i] - m[12 + i]) * (p[i] - m[12 + i]);
        z = z > 1.0f ? 1.0f - 25.0f / sqrtf(z) : 0.0f;  // (it stops a little before the thing: a pickup lies in its shelf)
        for (i = 0; i < 3; ++i) p[i] = m[12 + i] + (p[i] - m[12 + i]) * (z > 0.0f ? z : 0.0f);
        g_edeMark[at[k]].hidden = (unsigned char)EdeLine(&m[12], p);
    }
}
// v3.114.0 C1: the pack's word for an English text of the editor, at the moment it is shown (files, logs and the lists stay English).
// A number behind a name that stands twice ("... (2)") is put back behind the translated name.
static const char *EdeW(const char *s)
{
    static char out[4][160];
    static int k;
    const char *q, *b;
    char base[96];
    size_t n;
    if (s && (n = strlen(s)) >= 4 && s[n - 1] == ')') {
        for (q = s + n - 2; q > s && *q >= '0' && *q <= '9'; --q) {}
        if (q - s >= 2 && q != s + n - 2 && *q == '(' && q[-1] == ' ' && (size_t)(q - 1 - s) < sizeof base) {
            memcpy(base, s, (size_t)(q - 1 - s)), base[q - 1 - s] = 0;
            b = WdHstWord(base);  // v4.2.0 CYR (was WdWord)
            if (b != base) {
                k = (k + 1) & 3;
                _snprintf_s(out[k], sizeof out[k], _TRUNCATE, "%s %s", b, q);
                return out[k];
            }
        }
    }
    return WdHstWord(s);
}
static void EdeChip(HstBatch *b, const HstLook *l, const HstFont *f, float x, float y, float u, const char *s, unsigned rgb)
{
    const float h = 21.0f * u, most = b->w - 32.0f * u;
    float w = HstTextW(f, s, h);
    w = (w > most ? most : w) + 20.0f * u;  // v3.114.0 C1: a longer translation shrinks, it never leaves the screen
    if (x + w > b->w - 6.0f * u) x = b->w - 6.0f * u - w;
    if (x < 6.0f * u) x = 6.0f * u;
    HstPanel(b, l, HSP_TIP, x, y - 15.0f * u, x + w, y + 15.0f * u, 0.0f);
    MfFit(b, l, f, x + 10.0f * u, y - HstTextMid(f, h), h, HSL_LEFT, s, rgb, 1.0f, most);
}
static int EdeNote(int i, char *s, size_t cap)  // what there is to know about a new thing: why it is not in the room, whose it is, a warning. 0 = nothing
{
    const char *why;
    float p[3];
    int w;
    if (!(g_edeThing[i].flags & ED_F_NEW)) return 0;
    if ((why = EdeNotMade(i)) != NULL) { _snprintf_s(s, cap, _TRUNCATE, kEdeText[EDE_T_NOTMADE], why); return 1; }
    EdePlace(i, p);
    w = EdeNewWarn(g_edeThing, g_edeN, i, p);
    why = EdeForeign(i) ? kEdWhy[ED_W_PACK] : g_edeThing[i].flags & ED_F_NOTNOW ? kEdeText[EDE_T_OTHERVISIT] : w ? kEdeText[w == EDE_W_DOOR ? EDE_T_NEARDOOR : EDE_T_MANY] : "";
    strncpy_s(s, cap, why, _TRUNCATE);
    return s[0] != 0;
}
static float EdeChipY(float y, float h, float m, float u, int two)  // v3.116.0: a sign's name (and its note under it) ends above the message over the bottom line
{
    const float low = h - 0.5f * m - 34.0f * u - 22.0f * u - 34.0f * u - (two ? 34.0f * u : 0.0f);
    return y < low ? y : low;
}
static void EdeSigns(HstBatch *b, const HstLook *l, const HstFont *f, const EdeGeo *g, int hover, int lit)
{
    const float u = g->u;
    char s[160], note[160], nm[16];
    int i, pass;
    EdeRings(b, l, lit);
    for (pass = 0; pass < 2; ++pass)           // the hidden and the quiet ones first
        for (i = 0; i < g_edeN; ++i) {
            const EdeMark *const m = &g_edeMark[i];
            const int faint = m->dim || m->hidden, red = g_edeRed && i == g_edeSt.sel && g_edeSt.st == EDE_HELD, sel = i == g_edeSt.sel;
            const unsigned rgb = red ? l->danger : EdeRgb(l, m->group);
            float r = (m->w > 0.0f ? 5200.0f / m->w : 9.0f) * u, a = faint ? 0.38f : 0.82f;
            if (!m->on || faint == pass) continue;
            r = r < 6.0f * u ? 6.0f * u : r > 12.0f * u ? 12.0f * u : r;
            if (m->changed || m->fresh) a = faint ? 0.62f : 1.0f, r *= 1.2f;
            if (sel || i == hover) a = 1.0f;
            if (m->move || sel) HstLine(b, m->x, m->y, g_edeFoot[i][0], g_edeFoot[i][1], b->px > 1.0f ? b->px : 1.0f, HstC(l, rgb, 0.7f * a), HstC(l, rgb, 0.15f * a));
            EdeSign(b, m->x, m->y, r + 2.0f * u, m->group, HstC(l, l->shadow, 0.75f * a));
            EdeSign(b, m->x, m->y, r, m->group, HstC(l, rgb, a));
            if (m->fresh) EdePlus(b, l, m->x, m->y, r, m->group, a);
            else if (m->changed) HstDisc(b, m->x, m->y, 0.34f * r, HstC(l, l->text, 1.0f), HstC(l, l->text, 1.0f));
            if (sel) HstRing(b, m->x, m->y, r + 5.0f * u, r + 7.5f * u, 0.0f, 6.2831853f, HstC(l, red ? l->danger : l->accent, 1.0f), HstC(l, red ? l->danger : l->accent, 1.0f));
            else if (i == hover) HstRing(b, m->x, m->y, r + 5.0f * u, r + 6.5f * u, 0.0f, 6.2831853f, HstC(l, l->text, 0.9f), HstC(l, l->text, 0.9f));
        }
    for (pass = 0; pass < 2; ++pass) {
        i = pass ? hover : g_edeSt.sel;
        if (i < 0 || (pass && i == g_edeSt.sel) || !g_edeMark[i].on) continue;
        if (g_edeMark[i].changed) _snprintf_s(s, sizeof s, _TRUNCATE, "%s  (%s)", EdeW(EdeName(i, nm)), EdeW(kEdeText[EDE_T_CHANGED]));
        else strncpy_s(s, sizeof s, EdeW(EdeName(i, nm)), _TRUNCATE);
        {
            const int red = !pass && g_edeRed && g_edeSt.st == EDE_HELD, two = red || EdeNote(i, note, sizeof note);
            const float x = g_edeMark[i].x + 18.0f * u, y = EdeChipY(g_edeMark[i].y, g->h, g->m, u, two);
            EdeChip(b, l, f, x, y, u, s, g_edeMark[i].dim ? l->textDim : l->text);
            if (two) EdeChip(b, l, f, x, y + 34.0f * u, u, EdeW(red ? g_edeRed : note), red ? l->danger : l->warn);
        }
    }
}
static void EdeWindow(HstBatch *b, const HstLook *l, const HstFont *f, const EdeGeo *g)
{
    const float u = g->u, x0 = g->win.x, x1 = x0 + g->win.w, y0 = g->win.y, h = 22.0f * u;
    const int st = g_edeSt.st;
    char nm[16];
    const char *head = st == EDE_ASK ? kEdeText[EDE_T_KEEPQ] : st == EDE_NAME ? kEdeText[EDE_T_NAMEQ] : st == EDE_OURS ? kEdeText[EDE_T_OURSQ] : st == EDE_LIST ? kEdeText[EDE_T_LIST] : g_edeSt.sel < 0 ? kEdeText[EDE_T_NOTHING] : EdeName(g_edeSt.sel, nm);
    int k;
    HstPanel(b, l, HSP_WINDOW, x0, y0, x1, y0 + g->win.h, 0.0f);
    MfFit(b, l, f, x0 + 18.0f * u, y0 + 0.5f * g->head - HstTextMid(f, 26.0f * u), 26.0f * u, HSL_LEFT, EdeW(head), l->text, 1.0f, g->win.w * (EdeAskRows(st) || st == EDE_LIST || g_edeSt.sel < 0 ? 0.9f : 0.55f));
    if (!EdeAskRows(st) && st != EDE_LIST && g_edeSt.sel >= 0 && g_edeThing[g_edeSt.sel].group == ED_GROUP_ENEMY)
        MfFit(b, l, f, x1 - 18.0f * u, y0 + 0.5f * g->head - HstTextMid(f, 19.0f * u), 19.0f * u, HSL_RIGHT, EdeW(kEdeText[g_edeSt.page ? EDE_T_ALL : EDE_T_ONE]), l->accent, 1.0f, 0.36f * g->win.w);
    if (!g->shown) MfFit(b, l, f, x0 + 18.0f * u, y0 + g->head + 0.5f * g->line - HstTextMid(f, h), h, HSL_LEFT, EdeW(kEdeText[EDE_T_EMPTY]), l->textDim, 1.0f, g->win.w - 36.0f * u);
    for (k = 0; k < g->shown; ++k) {
        const int i = g->first + k;
        const float y = y0 + g->head + g->line * (float)k, cy = y + 0.5f * g->line, ty = cy - HstTextMid(f, h);
        const int on = i == (st == EDE_NAME ? EDE_NAME_LINE : st == EDE_ASK || st == EDE_OURS ? g_edeSt.ask : st == EDE_LIST ? g_edeSt.item : st == EDE_PANEL ? g_edeSt.focus : -1);
        if (st == EDE_LIST && EDE_IS_ADD(g_edeList[i])) {
            const EdAddLine *const a = &g_edeAdd[EDE_ADD_SORT(g_edeList[i])];
            const int group = a->sort == NTH_ITEM ? ED_GROUP_PICKUP : ED_GROUP_ENEMY;
            HstPanel(b, l, HSP_ROW, x0 + 8.0f * u, y, x1 - 8.0f * u, y + g->line, on ? 1.0f : 0.0f);
            EdeSign(b, x0 + 30.0f * u, cy, 9.0f * u, group, HstC(l, EdeRgb(l, group), a->on ? 1.0f : 0.45f)), EdePlus(b, l, x0 + 30.0f * u, cy, 9.0f * u, group, a->on ? 1.0f : 0.45f);
            MfFit(b, l, f, x0 + 48.0f * u, ty, h, HSL_LEFT, EdeW(a->name), a->on ? l->text : l->textOff, 1.0f, g->win.w - 70.0f * u);
            continue;
        }
        if (st == EDE_LIST && g_edeList[i] < 0) {
            MfFit(b, l, f, x0 + 18.0f * u, ty, 19.0f * u, HSL_LEFT, EdeW(kEdeText[EDE_T_LG0 - 1 - g_edeList[i]]), l->accent, 1.0f, g->win.w - 36.0f * u);
            continue;
        }
        HstPanel(b, l, HSP_ROW, x0 + 8.0f * u, y, x1 - 8.0f * u, y + g->line, on ? 1.0f : 0.0f);
        if (st == EDE_NAME && i == EDE_NAME_LINE) {  // v3.114.0 A1: a proposed name is marked (the first letter takes its place), a typed one has the cursor behind it
            const float tw = HstTextW(f, g_edeName.s, h), tx = x0 + 22.0f * u, line = b->px > 1.0f ? 2.0f * b->px : 2.0f;
            if (g_edeName.fresh) HstRect(b, tx - 4.0f * u, cy - 14.0f * u, tx + tw + 4.0f * u, cy + 14.0f * u, HstC(l, l->accent, 0.45f), HstC(l, l->accent, 0.45f));
            HstText(b, l, f, tx, ty, h, HSL_LEFT, g_edeName.s, l->text, 1.0f);
            if (!g_edeName.fresh && !g_edePad && (GetTickCount() / 530 & 1)) HstRect(b, tx + tw + 2.0f * u, cy - 12.0f * u, tx + tw + 2.0f * u + line, cy + 12.0f * u, HstC(l, l->text, 1.0f), HstC(l, l->text, 1.0f));
        } else if (st == EDE_NAME || st == EDE_OURS) MfFit(b, l, f, 0.5f * (x0 + x1), ty, h, HSL_CENTRE, EdeW(kEdeText[(st == EDE_NAME ? EDE_T_NAME_SAVE - EDE_NAME_SAVE : EDE_T_OURS_ADD) + i]), l->text, 1.0f, g->win.w - 36.0f * u);
        else if (st == EDE_ASK) MfFit(b, l, f, 0.5f * (x0 + x1), ty, h, HSL_CENTRE, EdeW(kEdeText[EDE_T_KEEP + i]), l->text, 1.0f, g->win.w - 36.0f * u);
        else if (st == EDE_LIST) {
            const int t = g_edeList[i];
            EdeSign(b, x0 + 30.0f * u, cy, 7.0f * u, g_edeMark[t].group, HstC(l, EdeRgb(l, g_edeMark[t].group), g_edeMark[t].dim ? 0.45f : 1.0f));
            if (g_edeMark[t].fresh) EdePlus(b, l, x0 + 30.0f * u, cy, 7.0f * u, g_edeMark[t].group, g_edeMark[t].dim ? 0.45f : 1.0f);
            MfFit(b, l, f, x0 + 48.0f * u, ty, h, HSL_LEFT, EdeW(EdeName(t, nm)), g_edeMark[t].dim ? l->textOff : l->text, 1.0f, g->win.w - 170.0f * u);
            if (g_edeMark[t].changed) MfFit(b, l, f, x1 - 18.0f * u, ty, 19.0f * u, HSL_RIGHT, EdeW(kEdeText[EDE_T_CHANGED]), l->accent, 1.0f, 100.0f * u);
        } else {
            const EdpRow *const r = &g_edeRow[i];
            const unsigned c = !r->on ? l->textOff : r->kind == EDP_TEXT ? l->textDim : l->text;
            const float half = r->value[0] ? 0.46f : 0.92f;
            MfFit(b, l, f, x0 + 18.0f * u, ty, h, HSL_LEFT, EdeW(r->name), c, 1.0f, half * g->win.w - 18.0f * u);
            if (r->kind == EDP_STEP) {
                HstArrow(b, l, x0 + 0.50f * g->win.w, cy, 14.0f * u, -1, on ? 1.0f : 0.0f, !r->on), HstArrow(b, l, x1 - 18.0f * u, cy, 14.0f * u, 1, on ? 1.0f : 0.0f, !r->on);
                MfFit(b, l, f, 0.5f * (x0 + 0.50f * g->win.w + x1 - 18.0f * u), ty, h, HSL_CENTRE, EdeW(r->value), c, 1.0f, 0.38f * g->win.w);
            } else if (r->value[0]) MfFit(b, l, f, x1 - 18.0f * u, ty, h, HSL_RIGHT, EdeW(r->value), c, 1.0f, 0.46f * g->win.w);
        }
    }
    if (g->first > 0) MfFit(b, l, f, x1 - 18.0f * u, y0 + g->head - 18.0f * u, 16.0f * u, HSL_RIGHT, "...", l->textDim, 1.0f, 40.0f * u);
    if (g->first + g->shown < g->n) MfFit(b, l, f, x1 - 18.0f * u, y0 + g->win.h - 17.0f * u, 16.0f * u, HSL_RIGHT, "...", l->textDim, 1.0f, 40.0f * u);
}
static int EdeHelpText(int st, int ring, int carry, int pad, int wall)  // which line stands at the bottom. wall: of a Wall Man, who has no height and no turn of his own
{
    if (st == EDE_HELD && ring) return EDE_T_H_RING;
    if (st == EDE_HELD && carry) return wall ? (pad ? EDE_T_PW_NEW : EDE_T_HW_NEW) : pad ? EDE_T_P_NEW : EDE_T_H_NEW;
    if (wall && st == EDE_HELD) return pad ? EDE_T_PW_HELD : EDE_T_HW_HELD;
    if (wall && st == EDE_CHOSEN && !pad) return EDE_T_HW_CHOSEN;
    if (st == EDE_LOOK && !pad && g_edePaint > TPK_PV_OLD) return EDE_T_HP_LOOK;
    return (pad ? EDE_T_P_LOOK : EDE_T_H_LOOK) + st - EDE_LOOK;
}
static void EdeHelp(char *out, size_t cap)     // the bottom line, with the pad's own names of its buttons
{
    static const BYTE kBtn[5] = { 0, 1, 2, 3, 9 };
    const int fam = g_padFam > 0 && g_padFam < PADFAM_N ? g_padFam : 1;
    const char *s = EdeW(kEdeText[EdeHelpText(g_edeSt.st, g_edeSt.ring, g_edeSt.carry, g_edePad, EdeOnWall(g_edeSt.sel))]);
    size_t n = 0;
    for (; *s && n + 1 < cap; ++s) {
        if (s[0] == '{' && s[1] >= '0' && s[1] <= '5' && s[2] == '}') {
            const char *const a = s[1] == '5' ? kPadBtn[fam][4] : kPadBtn[fam][kBtn[s[1] - '0']];
            n += (size_t)_snprintf_s(out + n, cap - n, _TRUNCATE, s[1] == '5' ? "%s / %s" : "%s", a ? a : "", s[1] == '5' && kPadBtn[fam][5] ? kPadBtn[fam][5] : "");
            if (n >= cap) n = cap - 1;
            s += 2;
        } else out[n++] = *s;
    }
    out[n < cap ? n : cap - 1] = 0;
}
static void EdeDraw(HstBatch *b, const HstLook *l, const HstFont *f, unsigned now)  // menu.inc MhDraw: every displayed frame of the open editor
{
    char s[256];
    EdeGeo g;
    int hover = -1, dir, lit = 0;
    if (!EdeGeoNow(&g)) return;
    EdeProject(l, g.u);
    if (g_edeSt.st != EDE_HELD && g_edeSt.st != EDE_LIST && !EdeAskRows(g_edeSt.st) && !(g_edeLive & EDE_B(EDE_K_MR))) {
        if (g_edePad) hover = EdePick(g_edeMark, g_edeN, 0.5f * g.w, 0.5f * g.h, 60.0f * g.u);
        else if (EdeRowUnder(&g, g_mhIn.mx, g_mhIn.my, &dir) == -1) {
            hover = EdePick(g_edeMark, g_edeN, g_mhIn.mx, g_mhIn.my, 26.0f * g.u);
            lit = EdeOnRing(g_mhIn.mx, g_mhIn.my, -1, hover, g.u);
        }
    }
    EdeSigns(b, l, f, &g, hover, g_edeRingLit = lit || g_edeSt.st == EDE_HELD);
    if (g_edePad && (g_edeSt.st == EDE_LOOK || g_edeSt.st == EDE_CHOSEN)) {  // the cross
        const float x = floorf(0.5f * g.w), y = floorf(0.5f * g.h), r = 11.0f * g.u, q = 4.0f * g.u, w = 2.0f * (b->px > 1.0f ? b->px : 1.0f);
        const HstCol c = HstC(l, l->text, 0.85f);
        HstLine(b, x - r, y, x - q, y, w, c, c), HstLine(b, x + q, y, x + r, y, w, c, c), HstLine(b, x, y - r, x, y - q, w, c, c), HstLine(b, x, y + q, x, y + r, w, c, c);
    }
    if (g.win.w > 0.0f) EdeWindow(b, l, f, &g);
    EdeHelp(s, sizeof s);
    {
        const float h = 19.0f * g.u, y1 = g.h - 0.5f * g.m, y0 = y1 - 34.0f * g.u;
        HstPanel(b, l, HSP_TIP, g.m, y0, g.w - g.m, y1, 0.0f);
        MfFit(b, l, f, 0.5f * g.w, 0.5f * (y0 + y1) - HstTextMid(f, h), h, HSL_CENTRE, s, l->text, 1.0f, g.w - 2.0f * g.m - 24.0f * g.u);
        _snprintf_s(s, sizeof s, _TRUNCATE, "%s %d", EdeW(kEdeText[EDE_T_SPEED]), (int)(g_edeCam.speed / EDE_SPEED_DEF * 100.0f + 0.5f));
        if (g_edeLight) {
            const size_t n = strlen(s);
            _snprintf_s(s + n, sizeof s - n, _TRUNCATE, "   %s x%d", EdeW(kEdeText[EDE_T_LIGHT]), 1 << g_edeLight);
        }
        EdeChip(b, l, f, g.m, y0 - 22.0f * g.u, g.u, s, l->textDim);
        {   // what the last press came to; else what stands against the row in focus
            const char *say = g_mhSayT && (int)(g_mhSayT - now) > 0 ? g_mhSay : g_edeSt.st == EDE_PANEL && g_edeSt.focus < g_edeRows ? g_edeRow[g_edeSt.focus].why :
                g_edeSt.st == EDE_LIST && g_edeSt.item >= 0 && g_edeSt.item < g_edeListN && EDE_IS_ADD(g_edeList[g_edeSt.item]) ? g_edeAdd[EDE_ADD_SORT(g_edeList[g_edeSt.item])].why : NULL;
            if (say && say != g_mhSay) say = EdeW(say);  // (MfSay has its words already)
            if (say && say[0]) EdeChip(b, l, f, 0.5f * (g.w - HstTextW(f, say, 21.0f * g.u) - 20.0f * g.u), y0 - 22.0f * g.u, g.u, say, l->text);
        }
    }
}
