// GEN by tools\gen_reprows.py from staging\options_layout\tools\layout_data.py + layout_sim.h: do not edit.
// v3.81 G2: the rows whose words are numbers or percentages (5 or more): a held Left / Right repeats and stops at the ends.
// Needs layout_sim.h (OLS_*) first.
#ifndef STEPREP_ROWS_H
#define STEPREP_ROWS_H
static const unsigned char kRepRows[] = {
    OLS_FOV,  // controls > World FOV (14: Default ... 120)
    OLS_FOVFP,  // controls > Room 302 FOV (6: Default ... 120)
    OLS_MOUSESENS,  // steering > Mouse Sensitivity (4: 6 ... 20)
    OLS_R3_DOWN,  // room302 > Look Down (7: Game ... 85)
    OLS_R3_UP,  // room302 > Look Up (7: Game ... 85)
    OLS_R3_FEEL,  // room302 > Look Smoothing (5: Off ... 2)
    OLS_HB_EYE,  // henrybody > Eye Height (6: Game ... 352)
    OLS_HB_BACK,  // henrybody > Camera Ahead (7: 0 ... 40)
    OLS_HB_DOWN,  // henrybody > Body Down (6: -10 ... 20)
    OLS_HB_NEAR,  // henrybody > Near Clip (6: Game ... 30)
    OLS_EB_EYE,  // eileenbody > Eye Height (10: Game ... 360)
    OLS_EB_AHEAD,  // eileenbody > Camera Ahead (7: 0 ... 40)
    OLS_EB_FEEL,  // eileenbody > Camera Feel (9: 0 ... 2)
    OLS_EB_ARMNEAR,  // eileenbody > Arm Reach Near (6: 0 ... 1)
    OLS_EB_ARMDELAY,  // eileenbody > Arm Reach Delay (6: 0 ... 1.5)
    OLS_WIDTH,  // sound > Stereo Width (4: 100 % ... 0 %)
    OLS_SPDUR,  // setup > Vision Duration (5: Off ... 60 s)
    OLS_SPCOOL,  // setup > Vision Cooldown (5: Off ... 60 s)
    OLS_SHDARK,  // shadows > Darkness (8: 25 % ... 150 %)
    OLS_HBOPAC,  // healthbars > Opacity (4: 100 % ... 10 %)
    OLS_HUDSIZE,  // hud > Size (7: 50 % ... 200 %)
    OLS_HUDOPAC,  // hud > Opacity (10: 100 % ... 10 %)
};
#define REP_ROWS_N ((int)(sizeof kRepRows / sizeof kRepRows[0]))
#endif
