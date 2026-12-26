// menucheat_a_sim.h: v3.91 CHA: the pure rules, the patch table and the two machine-code stubs behind five more cheats of the floating
// menu: Hold to Fire, Hit Each Other, Enemy Size, Defeat All, Game Cam Distance. No game address is read or written by the rules.
// The includer declares g_mcaCam, McaFire, g_mcaFireBack and MCA_READY_HELD (the game's word 0x10A1A50) before it. menucheat_sim.h comes first.
// Test: test\menucheat_a_test.c (test\build_menucheat_a_test.cmd): the rules, the stubs, the table against the clean exe.
#ifndef MENUCHEAT_A_SIM_H
#define MENUCHEAT_A_SIM_H
enum { MCA_FIRE, MCA_HITEACH, MCA_ESIZE, MCA_CAMDIST, MCA_N };  // values; ini words in menucheat_a.inc
enum { MCAQ_NONE, MCAQ_DEFEAT };                                // the one action

// ---------------------------------------------------------------- Hold to Fire
// Stock: a gun shoots when the attack button is LET GO. With the row on it shoots while the button is down (pistol 0x10, revolver 0x11; ready = 2,
// shooting = 3). Then the letting go must not shoot once more (a tap = one shot), and a gun without any round clicks once, not for ever (0x0A).
typedef struct { int fired, dry; } McaFireS;
static int McaIsGun(int weapon) { return weapon == 0x10 || weapon == 0x11; }
static int McaFireStep(McaFireS *s, int weapon, int act, int held, int prev, int attack)  // the "attack" word this tick
{
    if (!McaIsGun(weapon)) { s->fired = s->dry = 0; return attack; }
    if (held) {
        if (!prev) s->fired = s->dry = 0;
        if (act == 0x0A) s->dry = 1;
        if ((act != 2 && act != 3) || s->dry) return attack;
        s->fired = 1;
        return 1;
    }
    if (s->fired) attack = 0;
    s->fired = s->dry = 0;
    return attack;
}

// ---------------------------------------------------------------- which being (kinds 1..18; mode = the low digit of its placement's word)
static int McaWallBoss(int type, int mode, int modeOk) { return type == 5 && (!modeOk || (mode & 0xF) == 8); }  // (not readable = maybe him)
static int McaSizeKind(int type, int mode, int modeOk)  // never fixed ones, Tremers (they crawl on walls by their size), story ghosts, Walter, the wall boss
{
    if (type < 2 || type > 17 || type == 4 || type == 9 || (type >= 13 && type <= 16)) return 0;
    return !McaWallBoss(type, mode, modeOk);
}
static int McaSizeState(int state) { return state != 0x0B && state != 0x10 && state != 0x12; }  // dead, taken away, scripted: as they are
enum { MCF_NOT, MCF_FALL, MCF_LIE };  // stays | dies | a victim's ghost: lies down
static int McaFellKind(int type, int variant, int mode, int modeOk)
{
    if (type == 11) return MCF_LIE;
    if (type == 12) return variant == 0 ? MCF_NOT : MCF_LIE;  // (variant 0 = Cynthia's ghost, of the story)
    if (type == 2 || type == 3 || (type >= 5 && type <= 10) || type == 17) return McaWallBoss(type, mode, modeOk) ? MCF_NOT : MCF_FALL;
    return MCF_NOT;
}

// ---------------------------------------------------------------- Enemy Size
typedef struct { const void *task, *work; float natural, wrote, k, shape[6]; int type, seen; } McaSize;  // k = the factor in force (0 = none yet), shape = what we left there
static int McaSizeSane(float v) { return McFin(v) && v >= 0.05f && v <= 20.0f; }
// cur = its size now, k = the row's factor. 1 = *to is to be set. A size we did not write is the game's own (a new being, or it chose its size only now).
static int McaSizeStep(McaSize *s, float cur, float k, float *to)
{
    if (!McaSizeSane(cur)) return 0;
    if (s->wrote != cur) s->natural = cur;
    *to = k == 1.0f ? s->natural : s->natural * k;
    if (!McaSizeSane(*to)) *to = s->natural;
    s->wrote = *to;
    return *to != cur;
}

// What a shape is multiplied by. byGame = the game itself wrote the size since our last look; same = the shape is still as we left it (then our old factor
// is in it already), else the game made it anew, at the size it had just written.
static float McaShapeMul(int byGame, int same, float kNew, float kOld) { return byGame && !same ? kNew : kNew / kOld; }

// ---------------------------------------------------------------- Defeat All: a hit is posted until the being falls
#define MCA_TRIES 6
#define MCA_GAP_MS 333ul   // 10 ticks of 30 a second
#define MCA_LIE_MS 1000ul  // a ghost reels first
typedef struct { const void *task, *work; int kind, tries, done; unsigned long last; } McaFoe;
enum { MCAF_WAIT, MCAF_HIT, MCAF_FELL, MCAF_GAVEUP };
static int McaFoeStep(McaFoe *f, int state, float hp, unsigned long now)
{
    if (state == 0x0B || !(hp > 0.0f) || (f->kind == MCF_LIE && state == 0x0A)) return MCAF_FELL;
    if (state >= 0x10) return MCAF_GAVEUP;
    if (f->kind == MCF_LIE && state == 9 && f->tries && now - f->last < 3 * MCA_LIE_MS) return MCAF_WAIT;  // falling: a hit on a lying ghost would wake it sooner
    if (f->tries && now - f->last < (f->kind == MCF_LIE ? MCA_LIE_MS : MCA_GAP_MS)) return MCAF_WAIT;
    if (f->tries >= MCA_TRIES) return MCAF_GAVEUP;
    ++f->tries, f->last = now;
    return MCAF_HIT;
}
#define MCA_HIT_ID 0x25     // attack number, its class
#define MCA_HIT_CLASS 0x0D

// ---------------------------------------------------------------- the stubs
static __declspec(naked) void McaFireStub(void)  // jmp from 0x52FAFC (aim is held); edi = 1; eax, ecx, edx and the flags are free there (0x52FB0D on)
{
    __asm {
        mov dword ptr ds:[MCA_READY_HELD], edi  // the 6 bytes this jump replaced
        call McaFire
        jmp dword ptr [g_mcaFireBack]        // 0x52FB02
    }
}
static __declspec(naked) void McaCamStub(void)  // call from 0x5029A1: eax = the camera's data; the distance stays in st0, the next word in eax
{
    __asm {
        fld dword ptr [eax + 6Ch]
        fmul dword ptr [g_mcaCam]
        mov eax, [eax + 70h]
        ret
    }
}

// ---------------------------------------------------------------- the patch table (all or none per cheat; off = the stock bytes)
#define MCA_16(b) { b, b, b, b, b, b, b, b, b, b, b, b, b, b, b, b }
#define MCA_13(b) { b, b, b, b, b, b, b, b, b, b, b, b, b }
enum { MCAP_FIRE, MCAP_HITEACH, MCAP_CAM, MCAP_N };
static McPatch g_mcaP[] = {
    { 0x52FAFC, 6, { 0x89, 0x3D, 0x50, 0x1A, 0x0A, 0x01 }, { 0 } },  // 0 the third-person input: "aim is held"
    { 0x44F8AE, 16, MCA_16(1), MCA_16(3) },                          // 1..3 attack numbers 0x49..0x65 and 0x6D (the enemies' own): may hit another enemy
    { 0x44F8BE, 13, MCA_13(1), MCA_13(3) },
    { 0x44F8D2, 1, { 1 }, { 3 } },
    { 0x5029A1, 6, { 0xD9, 0x40, 0x6C, 0x8B, 0x40, 0x70 }, { 0 } },  // 4 the following cameras' distance
};
#define MCAP_ALL ((int)(sizeof g_mcaP / sizeof g_mcaP[0]))
static const unsigned char kMcaSet[MCAP_N][2] = { { 0, 1 }, { 1, 3 }, { 4, 1 } };  // first, count
#endif
