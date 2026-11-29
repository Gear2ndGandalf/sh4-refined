// v3.62 DS362: the pause picture's shape, the pure rules (pausepic.inc; test\pausepic_test.c; tools\pausepic_mockup.py
// draws its sheet from the same formulas).
// USER_FEEDBACK_v361.md issue 2: "Pausing in 32:9 aspect showed a bug where the background stretched oddly around 9:20 PM
// CST. It went away after switching to 21:9 and back again to 32:9." (log: 16:9 -> 32:9 from the pause's Options at
// 21:21:47, the pause pictures of 21:21:52 / :57 / 21:22:03, fixed by 21:9 at 21:22:15 -> 32:9 at 21:22:24.)
//
// The game's frozen picture (decomp src/system/sys_55a040.c): the capture frame's end copies the back buffer into the
// screen copy (0x4036E0) and draws it, whatever the back buffer's shape, over the whole 4096 x 4096 fixed target 1
// ([0x6E8DF4], RenderCaptureTake 0x55A5C0 at 0x55AC0C); every overlay frame then draws that target over the whole back
// buffer (RenderCaptureDraw 0x55A8C0 at 0x55AE31 / 0x55AE44). The target keeps no shape: it is shown in the shape of the
// back buffer of the frame that draws it. A size change made from the pause's Options resets the device: fixed target 1
// is made again and filled back from its backup (0x403360), i.e. the picture of the old shape, which the new back buffer
// then shows stretched (16:9 -> 32:9: twice as wide). Every capture taken inside that pause (back from Options, the Extra
// Menu, the map ...) copies the frame that drew it, so the stretch is kept until a capture of the world at the new shape.
// [inferred, from the log and the decomp; the v3.62 log line "pause picture: taken at ..." proves it next time] The
// 21:9 round trip came with a frame of play (items.inc's check at 21:22:17, 3840x1600, the camera live), so the later
// captures were of the world at the shapes in force, and the stretch was gone.
//
// The rule: remember the shape of the back buffer at each capture; when the frozen picture is drawn into a back buffer
// of another shape, draw it again over the whole screen in its own shape, centred and cropped to fill (no stretch, no
// black sides: the user does not want "a black square box", QA 7), as the Screen Effects page fills its picture
// (screenfx.inc FxDrawPic, the same formula as PpicFillUV). The next capture then holds the corrected frame, so its shape
// is the new one and nothing is drawn twice any more.
#ifndef PAUSEPIC_SIM_H
#define PAUSEPIC_SIM_H

#define PPIC_SHAPE_TOL 0.005  // shapes closer than 0.5 % are the same (1280x960 / 2048x1536 / 1024x768 are all 4:3)

// 1 = a w0 x h0 picture fits a w1 x h1 back buffer by a uniform stretch (the game's own draw is right)
static int PpicSameShape(int w0, int h0, int w1, int h1)
{
    double a, b, d;
    if (w0 <= 0 || h0 <= 0 || w1 <= 0 || h1 <= 0) return 1;  // unknown: the game's draw
    a = (double)w0 * (double)h1;
    b = (double)w1 * (double)h0;
    d = a > b ? a - b : b - a;
    return d <= PPIC_SHAPE_TOL * b;
}

// The picture's UVs that fill a w x h screen with a pw x ph picture, centred, cropped (screenfx.inc FxDrawPic)
static void PpicFillUV(float w, float h, float pw, float ph, float *u0, float *v0, float *u1, float *v1)
{
    const float a = w / h, b = pw / ph;
    *u0 = 0.0f, *v0 = 0.0f, *u1 = 1.0f, *v1 = 1.0f;
    if (b > a) *u0 = 0.5f - 0.5f * a / b, *u1 = 1.0f - *u0;
    else *v0 = 0.5f - 0.5f * b / a, *v1 = 1.0f - *v0;
}

// What the frame-start draw does: 0 = the game's own (shapes alike, or the picture's shape unknown), 1 = drawn again in
// its own shape (fill). on = [Window] PauseShapeFix.
enum { PPIC_STOCK = 0, PPIC_FILL = 1 };
static int PpicDecide(int on, int picW, int picH, int w, int h)
{
    if (!on || picW <= 0 || picH <= 0) return PPIC_STOCK;
    return PpicSameShape(picW, picH, w, h) ? PPIC_STOCK : PPIC_FILL;
}

// The picture's shape after a capture taken at w x h: always the back buffer's (the whole frame was copied; the frame
// start drew the old picture filled, or the world was drawn), never an older one.
static void PpicOnCapture(int w, int h, int *picW, int *picH)
{
    if (w > 0 && h > 0) *picW = w, *picH = h;
}

#endif
