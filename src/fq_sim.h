// v3.60 FQ360: the filter rules and Item Shine's see-through test, the pure part (test\fq_sim_test.c, build_fq_test.cmd)
// staging/v360_feedback/w2_filters/PLAN.md. No game memory, no device: every rule the game side (screenfx.inc,
// preview.inc, items.inc) asks.
//   1. The end of a session (USER_FEEDBACK_v359 issue 2: no filter on the Game Over screen): FqEndScreen.
//   2. The special filters' strength floor (issue 3: Night Vision, Night Mono, Thermal Vision, Spirit Vision never below
//      High): FqFsFloor (the strength in use), FqFsPick (the row's arrows: High / Ultra only).
//   3. Item Shine behind see-through models (issue 6): which items get a depth mark before the light grid (FqMarkWanted),
//      the depth of a point (FqDepthZ), the mark's square (FqMarkHalf), and the match between a mark and a draw (FqMarkSame).
#ifndef FQ_SIM_H
#define FQ_SIM_H

// ---------------------------------------------------------------- 1. the end of a session
// gSfStep 0x1236D48 = { depth, step[15] }: mode [0x1236D4C] (6 the game), the game's step [0x1236D50] (2 running), the
// game state machine 0x4EFB80's step [0x1236D54] (table 0x62BC64: 0 a new session 0x4EF960, 1 the game frame 0x4EF980 =
// play, cut-scenes, the pause and every in-game menu, 2 the end 0x4EFA30). In step 2 the world is not drawn; its own step
// [0x1236D58] is 0 the black clear colour, 1 the Game Over picture 0x50DB10, 2 the ending's results 0x5278C0, 3 the save
// outside Room 302 0x4CD060; then the session ends (the title menu, mode 3).
enum { FQE_PLAY, FQE_INIT, FQE_GAMEOVER, FQE_RESULTS, FQE_SAVE, FQE_OTHER };
static int FqEndScreen(int mode, int run, int state)
{
    return mode == 6 && run == 2 && state == 2;
}
static int FqEndKind(int mode, int run, int state, int sub)  // which end screen (FQE_PLAY outside the end)
{
    if (!FqEndScreen(mode, run, state)) return FQE_PLAY;
    return sub == 0 ? FQE_INIT : sub == 1 ? FQE_GAMEOVER : sub == 2 ? FQE_RESULTS : sub == 3 ? FQE_SAVE : FQE_OTHER;
}
static const char *const kFqEndName[FQE_OTHER + 1] = { "play", "the end of a session (its first frame)", "the Game Over screen",
                                                       "the ending's results", "the save after the ending", "the end of a session" };

// ---------------------------------------------------------------- 2. the special filters' strength floor
// Filter Strength (preview_sim.h PVS_*: 0 Low, 1 Medium, 2 High, 3 Ultra; preview.inc checks the order). Under a special
// filter the strength in use is never below High; the stored value stays as set (the other filters keep using it).
#define FQS_LOW 0     // (defines, not an enum: preview.inc compares them with PVS_* at compile time)
#define FQS_MEDIUM 1
#define FQS_HIGH 2
#define FQS_ULTRA 3
#define FQS_N 4
static int FqFsFloor(int stored, int special, int floorOn)
{
    if (stored < 0 || stored >= FQS_N) stored = FQS_HIGH;
    return floorOn && special && stored < FQS_HIGH ? FQS_HIGH : stored;
}
// 1 = the row shows a value other than the stored one (Low / Medium stored, a special filter on)
static int FqFsFloored(int stored, int special, int floorOn) { return FqFsFloor(stored, special, floorOn) != stored; }
// The row's arrows: next = StepValue's answer from the value shown (-1 nothing pressed). Under the floor only High and
// Ultra can be picked: any press goes to the other one (right from High = Ultra, left from High wraps to Ultra). The
// pick is what gets stored (a stored Low / Medium becomes High or Ultra only when the user presses an arrow).
static int FqFsPick(int shown, int next, int special, int floorOn)
{
    if (next < 0 || next >= FQS_N) return -1;
    if (!floorOn || !special) return next;
    if (next == shown) return -1;
    return shown == FQS_ULTRA ? FQS_HIGH : FQS_ULTRA;
}
// v3.83 FL (E1, the user: "Memo Sketch/Night Vision/Night Mono/Thermal Vision/Spirit Vision/Infrared Vision are special
// filters. Go ahead and lock them to Ultra only."): under a locked filter (preview.inc PvFsLocked: the five of PvFsSpecial
// plus Memo Sketch) the strength in use is always Ultra, whatever is stored; the stored value never changes (choosing
// another filter gives it back). lockOn = the hidden FilterStrengthFloor key (0: v3.59, the stored value everywhere).
// Every reader of the strength goes through this (preview.inc PvFsFor), so nothing floors at High any more.
static int FqFsLock(int stored, int locked, int lockOn)
{
    if (stored < 0 || stored >= FQS_N) stored = FQS_HIGH;
    return lockOn && locked ? FQS_ULTRA : stored;
}
// The row's arrows under the lock: the row is inert (-1: nothing stored; the caller buzzes); else StepValue's answer
static int FqFsLockPick(int next, int locked, int lockOn)
{
    if (next < 0 || next >= FQS_N) return -1;
    return lockOn && locked ? -1 : next;
}

// ---------------------------------------------------------------- 3. Item Shine behind see-through models
// The shine's wall test is the camera's collision query 0x561CD0 from the eye to the item (front faces of the room's BSP
// and the stage's polygon tables). Collision is not what the camera sees: an escalator's or a railing's collision hull
// stands where no drawn surface is (the subway escalator, USER_FEEDBACK_v359 issue 6: every flashing item "behind walls"
// while in plain view), and glass is drawn in the translucent list without depth. So an item whose ray is blocked gets a
// second test from the scene's own depth: at 0x4EFBCA (before the light grid 0x433F00 writes depth 0.000596 over the
// screen in lit rooms, KB 147 / depthfix.inc) a square at the item's depth marks the stencil where the scene lies behind
// it (GREATEREQUAL: the 3D pass stores z = P22 + P32 / w, near 1); the shine is then drawn with the stencil test. Drawn
// opaque surfaces in front hide it pixel by pixel, as walls hide it today; what collision alone blocked shows.
// Items that may flash this frame: flashing now (u < 1) or within lead seconds of their next flash (the shine clock steps
// at most 0.1 s between the mark and the draw). every / dur: [Items] ShineEvery / ShineFor (u = cycle time / dur).
static int FqMarkWanted(double u, float every, float dur, float lead)
{
    if (!(dur > 0.0f) || !(every >= dur)) return 0;
    if (u < 1.0) return u >= 0.0;
    return u * (double)dur >= (double)(every - lead);
}
// The depth the 3D pass stores for view depth w (0x12E3ED0's P22 / P32; 0 = no usable projection or w: no mark)
static float FqDepthZ(float w, float p22, float p32)
{
    float z;
    if (!(w > 1.0f) || !(p32 > 0.0f) || !(p22 < 0.0f)) return 0.0f;
    z = p22 + p32 / w;
    if (!(z > 0.0f)) return 0.0f;
    return z < 1.0f ? z : 0.99999f;
}
// The mark's half size in pixels: the glow's largest quad (size x 1.6, SpEmit's 1.1 + 0.5 x envelope) as a square whose
// inscribed circle holds it (the star spins; the texture is round: nothing outside the circle draws)
static float FqMarkHalf(float size) { return size > 0.0f ? size * 0.8f + 1.0f : 0.0f; }
// The glow reaches below the surface the item lies on (its point is 25 above the model's origin, the glow's radius about
// 48 units), and from a low camera the floor just in front of the item is much nearer than the item: a square at one
// depth would lose its lower half to the floor. So the square's bottom edge takes the depth where the ray from the eye
// to the glow's bottom point first meets the item's surface (the plane y = yf; y points down): the fraction of the way
// (0 .. 1] returned here (1 = no crossing: the eye is below that surface, or the point is not below it). The square's
// depth then runs from its top edge to that: a drawn floor never cuts the glow; a wall or body in front still does.
static float FqFloorT(float eyeY, float bY, float yf)
{
    const float d = bY - eyeY;
    float t;
    if (!(bY > yf) || !(eyeY < yf) || !(d > 1e-3f)) return 1.0f;
    t = (yf - eyeY) / d;
    return t > 0.0f && t <= 1.0f ? t : 1.0f;
}
// a mark and a draw are the same item when its point is the same (the same frame, the same descriptor read twice)
static int FqMarkSame(const float a[3], const float b[3])
{
    const float dx = a[0] - b[0], dy = a[1] - b[1], dz = a[2] - b[2];
    return dx * dx + dy * dy + dz * dz < 1.0f;
}
// the viewport the marks were drawn in is the one the shine draws in (else the stencil squares are elsewhere: no use)
static int FqSameVp(const unsigned a[4], const unsigned b[4])
{
    return a[0] == b[0] && a[1] == b[1] && a[2] == b[2] && a[3] == b[3];
}
#endif
