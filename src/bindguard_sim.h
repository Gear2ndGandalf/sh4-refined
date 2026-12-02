// v3.66 IN366: Button Config live bindings and the menu guard, the pure part (staging/v365_next/input/DESIGN.md r1,
// section 1; test\bindguard_sim_test.c). bindguard.inc applies it to the game's tables. GOG v7 (stock exe md5 15a85581):
//   Button Config's rows (input.ini order) = gInputActionNames 0x5FF440 (27 names); the live tables are in the runtime order
//   gInputPamNames 0x5FF3D0: slots 0..18 the digital buttons (bit n of InputDI +0x10), 19 / 20 fixed (F5 / F9), 21..28 the
//   stick directions (bit n - 21 of InputDI +0x38). Keys gInputButtonKeys 0x5FF2E0[29] (DIK codes), pads
//   gInputButtonPads 0x5FF358[29] (pad codes, 0 = none). A row's key / pad is an index into gInputKeyCodes 0x5FF4B0[0x90]
//   / gInputPadCodes 0x5FF6F0[0x2D] (-1 = not bound). InputLoadPamTable 0x406340 maps pam entry i < 19 to slot i, else
//   to slot i + 2 (dinput_4062b0.cpp:170-177).
#ifndef BINDGUARD_SIM_H
#define BINDGUARD_SIM_H
#include <string.h>

#define BG_ROWS 27        // Button Config rows (input.ini order)
#define BG_SLOTS 29       // live slots (runtime order)
#define BG_KEY_N 0x90     // gInputKeyCodes entries
#define BG_PAD_N 0x2D     // gInputPadCodes entries
#define BG_LOCK_N 6       // the menu rows that never lose their last key / pad button

static const char *const kBgRowName[BG_ROWS] = {  // gInputActionNames 0x5FF440 (input_4052d0.c:67)
    "MoveForward", "MoveBackward", "MoveLeft", "MoveRight", "TurnLeft", "TurnRight", "Up", "Down", "Left",
    "Right", "Enter", "Action", "Cancel", "SkipDemo", "Pause", "Pose", "Evade", "RearCamera", "Run",
    "ScrapBook", "Map", "Item", "Iteminfo", "CameraLeft", "CameraRight", "CameraUp", "CameraDown" };
static const char *const kBgPamName[BG_ROWS] = {  // gInputPamNames 0x5FF3D0 (input_4052d0.c:59)
    "Up", "Down", "Left", "Right", "Cancel", "Item", "Action", "Map", "Evade", "SkipDemo", "Pause", "Iteminfo",
    "MoveLeft", "RearCamera", "MoveRight", "Pose", "Run", "Enter", "ScrapBook", "TurnRight", "TurnLeft",
    "MoveForward", "MoveBackward", "CameraRight", "CameraLeft", "CameraUp", "CameraDown" };

// The six locked rows (input.ini order), their slots, their reserved pad codes (GOG's virtual pad: D-pad up / down / left /
// right, Button00 South, Button01 East) and the stock default keys (InputSetDefaultConfig 0x405C00, input_4052d0.c:503)
static const int kBgLockRow[BG_LOCK_N] = { 6, 7, 8, 9, 10, 12 };                  // Up, Down, Left, Right, Enter, Cancel
static const int kBgLockSlot[BG_LOCK_N] = { 0, 1, 2, 3, 17, 4 };
static const int kBgLockPad[BG_LOCK_N] = { 0x2001, 0x2003, 0x2004, 0x2002, 0x3080, 0x3180 };
static const int kBgLockKey[BG_LOCK_N] = { 0xC8, 0xD0, 0xCB, 0xCD, 0x1C, 0x01 };
static const char *const kBgLockName[BG_LOCK_N] = { "Up", "Down", "Left", "Right", "Enter", "Cancel" };

// row g -> live slot by name (the InputLoadPamTable rule); -1 = no such name
static int BgSlotOfRow(int g)
{
    int i;
    if (g < 0 || g >= BG_ROWS) return -1;
    for (i = 0; i < BG_ROWS; ++i)
        if (!strcmp(kBgPamName[i], kBgRowName[g])) return i < 19 ? i : i + 2;
    return -1;
}
// an edit index -> its code (0 = none or out of range)
static int BgCodeOf(const int *codes, int n, int idx) { return idx < 0 || idx >= n ? 0 : codes[idx]; }
// a code -> its first index in the table (-1 = none; 0 is never a code)
static int BgIndexOf(const int *codes, int n, int code)
{
    int i;
    if (!code) return -1;
    for (i = 0; i < n; ++i)
        if (codes[i] == code) return i;
    return -1;
}
// every edit index in range (keys -1 .. 0x8F, pads -1 .. 0x2C)
static int BgEditValid(const int keys[BG_ROWS], const int pads[BG_ROWS])
{
    int g;
    for (g = 0; g < BG_ROWS; ++g)
        if (keys[g] < -1 || keys[g] >= BG_KEY_N || pads[g] < -1 || pads[g] >= BG_PAD_N) return 0;
    return 1;
}

// G1: a locked row whose binding went v -> -1 while another row now holds v gets v back (shared, as the stock Enter /
// Action pair). list = the edit keys or pads, prev = last frame's copy. Returns a mask of the lock entries restored.
static unsigned BgGuard(int list[BG_ROWS], const int prev[BG_ROWS])
{
    unsigned done = 0;
    int k, j;
    for (k = 0; k < BG_LOCK_N; ++k) {
        const int g = kBgLockRow[k], v = prev[g];
        if (v < 0 || list[g] != -1) continue;
        for (j = 0; j < BG_ROWS && !(j != g && list[j] == v); ++j) {}
        if (j < BG_ROWS) {
            list[g] = v;
            done |= 1u << k;
        }
    }
    return done;
}

// L: the live slots an edit gives (keys / pads of every row's slot; slots 19 / 20 untouched). Returns the slots whose
// key or pad differs from live[] (bit r), and writes the new codes into outKeys / outPads (copies of the live tables).
static unsigned BgLiveFromEdit(const int ekeys[BG_ROWS], const int epads[BG_ROWS], const int *keyCodes, const int *padCodes,
                               const int liveKeys[BG_SLOTS], const int livePads[BG_SLOTS], int outKeys[BG_SLOTS], int outPads[BG_SLOTS])
{
    unsigned changed = 0;
    int g;
    memcpy(outKeys, liveKeys, BG_SLOTS * sizeof(int));
    memcpy(outPads, livePads, BG_SLOTS * sizeof(int));
    for (g = 0; g < BG_ROWS; ++g) {
        const int r = BgSlotOfRow(g);
        const int key = BgCodeOf(keyCodes, BG_KEY_N, ekeys[g]), pad = BgCodeOf(padCodes, BG_PAD_N, epads[g]);
        if (r < 0) continue;
        if (outKeys[r] != key || (outPads[r] & 0xFFFF) != pad) changed |= 1u << r;
        outKeys[r] = key;
        outPads[r] = pad;
    }
    return changed;
}

// G3: each locked slot with code 0 gets its reserved pad code / its stock key (shared if taken). Returns bits 0..5 = pads
// repaired, 8..13 = keys repaired (lock entry k).
static unsigned BgRepair(int keys[BG_SLOTS], int pads[BG_SLOTS])
{
    unsigned done = 0;
    int k;
    for (k = 0; k < BG_LOCK_N; ++k) {
        const int r = kBgLockSlot[k];
        if (!(pads[r] & 0xFFFF)) {
            pads[r] = kBgLockPad[k];
            done |= 1u << k;
        }
        if (!keys[r]) {
            keys[r] = kBgLockKey[k];
            done |= 0x100u << k;
        }
    }
    return done;
}

// G4: each locked row with edit -1 gets the index of its live code (the first index of that code). Returns bits as BgRepair.
static unsigned BgSeed(int ekeys[BG_ROWS], int epads[BG_ROWS], const int *keyCodes, const int *padCodes,
                       const int liveKeys[BG_SLOTS], const int livePads[BG_SLOTS])
{
    unsigned done = 0;
    int k;
    for (k = 0; k < BG_LOCK_N; ++k) {
        const int g = kBgLockRow[k], r = kBgLockSlot[k];
        int i;
        if (epads[g] == -1 && (i = BgIndexOf(padCodes, BG_PAD_N, livePads[r] & 0xFFFF)) >= 0) {
            epads[g] = i;
            done |= 1u << k;
        }
        if (ekeys[g] == -1 && (i = BgIndexOf(keyCodes, BG_KEY_N, liveKeys[r])) >= 0) {
            ekeys[g] = i;
            done |= 0x100u << k;
        }
    }
    return done;
}

// ---------------------------------------------------------------- G2: the forced menu controls
enum { BGX_NONE, BGX_MENU, BGX_PAUSE };
#define BG_MODE_TITLE 3
#define BG_MODE_LOAD 4
#define BG_MODE_OPTIONS 5
#define BG_MODE_GAME 6
// The context (positive list): title / Load / Options; the pause and its screens (mode 6, phase [0xFD5C20] 2); the end
// screens (mode 6, [0x1236D54] 2: Game Over, results, the end save). Nothing else (gameplay, cut-scenes, films, logos).
static int BgContext(int mode, int phase, int overlay)
{
    if (mode == BG_MODE_TITLE || mode == BG_MODE_LOAD || mode == BG_MODE_OPTIONS) return BGX_MENU;
    if (mode == BG_MODE_GAME && (phase == 2 || overlay == 2)) return BGX_PAUSE;
    return BGX_NONE;
}
// The digital bits the context's screens read: the menu set (directions, Cancel 0x10, the pages 0x1000 / 0x4000, Enter
// 0x20000 and the control set's masks of actions 0 / 1 / 0x11); the pause screens read every digital action (map, Scrap
// Book, items, memos)
static unsigned BgConsumed(int ctx, unsigned m0, unsigned m1, unsigned m11)
{
    if (ctx == BGX_MENU) return 0xFu | 0x10u | 0x1000u | 0x4000u | 0x20000u | m0 | m1 | m11;
    if (ctx == BGX_PAUSE) return 0x7FFFFu;
    return 0;
}
// A reserved control is skipped for its forced meaning when its live binding (code in any digital slot 0..18) also gives
// it an action the screen consumes outside that meaning (no double trigger; a user's A <-> B swap is kept).
static int BgSkip(const int codes[BG_SLOTS], int code, unsigned consumed, unsigned meaning, int padTable)
{
    int r;
    for (r = 0; r < 19; ++r) {
        const int c = padTable ? codes[r] & 0xFFFF : codes[r];
        if (c && c == code && (consumed & ~meaning) >> r & 1) return 1;
    }
    return 0;
}
// The left stick (raw -1000 .. 1000, DirectInput: y < 0 is up) as 8-way direction bits (1 up, 2 down, 4 left, 8 right),
// centred sectors of 45 degrees; 0 below a push of 0.6 of a full push
static unsigned BgStickDirs(long x, long y)
{
    const double ax = x < 0 ? -(double)x : (double)x, ay = y < 0 ? -(double)y : (double)y;
    unsigned b = 0;
    if (ax * ax + ay * ay <= 600.0 * 600.0) return 0;
    if (ax > ay * 0.41421356) b |= x < 0 ? 4u : 8u;  // tan(22.5 deg)
    if (ay > ax * 0.41421356) b |= y < 0 ? 1u : 2u;
    return b;
}
// The game's own edge: pressed is the release edge (InputDI +0x18 = ~buttons & buttonsOld). Returns the bits to OR into
// pressed for this poll's forced bits f, and keeps f for the next poll.
static unsigned BgForcedEdge(unsigned f, unsigned *fold)
{
    const unsigned up = *fold & ~f;
    *fold = f;
    return up;
}
// v3.66 FIX1B R8 (MODES_CUTSCENES_AUDIT_366 R8): the forced left stick against the game's own stick.
// The game's stick is digital [P, decomp]: InputDI::BuildStickAxes 0x4067C0 builds the axes InputNormalizeSticks 0x553D20
// reads from the stick slots' bits (21 TurnRight / 22 TurnLeft: x +-0x7FFF, 23 MoveForward / 24 MoveBackward: y), so
// stick[0].strength is 0 or 1, and > 0.5 exactly while a code bound to one of those four slots is down (GOG's layout: the
// left stick's axes past +-300 of 1000, AxisEvent 0x406F50). The same bits drive every stock stick reader: the direction
// fallback (0x554390: dirHeld / dirPressed only, never `pressed`), the Map's sheet step (0x51BAD0: the stick repeat 0x554320
// of slots 23 / 24) and the save screens' stick (0x56F7E0: stick[0].x / y past 0.7). The guard's raw stick (push > 0.6,
// strength <= 0.5) therefore never runs in the same poll as the game's own (with GOG's layout: never; the audit's "raw 0.6 ..
// 0.69" band is the analog reading of a digital strength), but a push it was forcing could be taken over by the game's own
// stick mid-push (a code of slots 21 .. 24 goes down: a stick turned from an unbound direction into a bound one, a bound key):
// the forced bit dropped at once and its release edge in `pressed` landed on top of the game's own step (the Map: an extra
// sheet; the save screens' Yes / No and pages). Now:
//   took  the game's stick, a binding or another forced control carries a direction this poll, or the screen reads the stick
//         itself (the Map: BgStickSelfRead): no forced stick, and the bits forced so far are dropped WITHOUT a release edge;
//   skip  an axis is bound to an action the screen reads (BgSkip): no forced stick, a release edge as before;
//   else  the push's 8-way bits; the release edge when the push goes back under 0.6 (or no fresh capture), as any control.
// push = BgStickDirs of this poll's raw stick (0: none), game = stick[0].strength > 0.5, held = the direction bits (0xF) that
// the bindings and the other forced controls hold this poll, *sold = the stick bits forced last poll. Returns this poll's
// forced stick bits (OR into held); *edge = the stick bits to OR into pressed.
static unsigned BgStickForce(unsigned push, int game, unsigned held, int selfRead, int skip, unsigned *sold, unsigned *edge)
{
    const int took = game || (held & 0xFu) != 0 || selfRead;
    const unsigned s = took || skip ? 0u : push & 0xFu;
    *edge = took ? 0u : *sold & ~s;
    *sold = s;
    return s;
}
// The Map reads the stick itself (0x51BAD0, the sheet step: pressed & 1 / 2 or the stick repeat of slots 23 / 24): mode 6,
// sub-mode [0x107BF54] 3 (0x51E7B0's Map / Scrap Book), [0x1090880] 0 = the Map (1 = the Scrap Book, which reads only
// dirHeld / pressed: the forced stick stays there). The D-pad and the arrow keys stay forced on the Map.
#define BG_SUB_MAPBOOK 3
static int BgStickSelfRead(int mode, int sub, int book)
{
    return mode == BG_MODE_GAME && sub == BG_SUB_MAPBOOK && book == 0;
}
// Mute: after a change in Button Config, every poll is zeroed until two polls in a row have nothing down.
typedef struct { int on, clean; } BgMute;
static void BgMuteArm(BgMute *m) { m->on = 1, m->clean = 0; }
static int BgMuteStep(BgMute *m, int anyDown)  // 1 = this poll is muted
{
    if (!m->on) return 0;
    m->clean = anyDown ? 0 : m->clean + 1;
    if (m->clean >= 2) m->on = 0;
    return 1;
}
#endif
