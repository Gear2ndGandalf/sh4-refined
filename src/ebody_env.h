// v3.94.0 EB: Eileen's first-person body in Room 302, what its parts share. The contract with Playable Eileen:
// SH4PlayableEileen\staging\s88_remake\fpc\FPBODY_CONTRACT.md (section numbers in the comments below are its own), our
// answers: staging\fpbody\ANSWERS_FPBODY.md. One body record serves Henry and Eileen (g_hy, hbody.inc; g_hy.who).
//   ebody_env.h                             this file: the shared input of a tick, who draws her
//   ebody_rows_sim.h / ebody_rows.inc       her settings (Controls > Room 302 > Eileen's Body)
//   ebody_cam_sim.h  / ebody_cam.inc        eye, neck, wall, camera feel, step sounds, the head fold
//   ebody_walk_sim.h / ebody_walk.inc       stand, start, walk, steps back and aside, held arms
//   ebody.inc                               the table SH4R_Room302Eileen, the host, build / tick / draw
#ifndef EBODY_ENV_H
#define EBODY_ENV_H
#include "hbody_sim.h"
enum { HY_WHO_HENRY, HY_WHO_EILEEN };
// Who draws her this session (ebody.inc decides once; the rows and the redraws read it)
enum {
    EB_HOST_WAIT,    // Playable Eileen is loaded and has not decided yet
    EB_HOST_US,      // it yields bit 8: its Room 302 sites call SH4R_Room302Eileen while she is played
    EB_HOST_OLD_PE,  // a Playable Eileen that does not know bit 8 (up to v1.4x): it draws her itself
    EB_HOST_PE_NO,   // it knows bit 8 and keeps her ([Room302] HandOver=0, or one of its sites failed)
    EB_HOST_NO_PE,   // no Playable Eileen: there is no Eileen (no rows)
    EB_HOST_NONE     // a fault of ours: off for the session
};
static volatile LONG g_ebHost = EB_HOST_WAIT;
// The input of one Room 302 tick, filled by ebody.inc before any part runs (in a test: by the test)
typedef struct {
    int fps;              // [0x5D5248]
    float dt, k30;        // HyDt(fps), HyRateK(fps)
    int injured;          // SH4PE_Variant cur[0]
    int outfit;           // cur[1]: 0 Casual, 1 Dress, 2 Nurse
    unsigned slots;       // the entry count of her bank (above 223: her own wide side step)
    int startClip;        // slot 2 of her bank is a one-shot (the start of the walk), not a loop
    int inOk;             // 3.2: inF / inS are of this tick
    float inF, inS;       // input ahead / to her right, already x 30 / frame rate
    int collapse;         // 0 none, 1 falls, 2 kneels, 3 rises
    float drop;           // units the view has sunk (already in PL+0x44)
    float yawRate;        // SH4R_Room302.yawRate: the look's turn of this tick
    int shown;            // her body was shown on the last tick
} EbEnv;
static EbEnv g_eb;
// v3.98.0 MOVE: this tick's movement input when the movement is ours (emove.inc fills it); not mine: Playable Eileen's export has it (3.2)
static struct { int mine, inOk; float inF, inS; } g_ebMove;
#endif
