// ================================================================ v3.91.3 SKY: the empty background in the Darkness is dimmed before the room is drawn
// Where nothing is drawn (the sky, the void, a place without its wall) one sees the colour the game cleared the picture to at the end of the
// picture before (RenderFrameEnd 0x55ABF0: [0x13C5CBC]). The Darkness never dimmed it: 9/10/6 behind a black room, a light sky over a dark one;
// and what dimmed it in the open (fog.inc FogDraw, v3.91.2 EDGE) came last of all and wiped the game's drifting dust off the sky but not off the
// houses, which so stood out. Now: ONE device Clear, of the target only, in that colour x DrkFog(), when the first part of the room has our
// shader set and is about to be drawn: the room is the first thing the game draws (sGamePlaySteps 0x62BC78, sGameCutsceneSteps 0x62BCB8).
// Not [0x13C5CBC] itself (the shadows' darkness reads it) and not the game's own Clear (a picture too early: a flash at every pause and vision).
// Included after dark.inc (it fills g_drkSky there); test\dark_sky_host_test.c runs it in the game's own draw loop.
#ifndef DRK_SKY_ENV  // (a test may bring its own)
#define DRK_SKY_ENV
#define DSK_BACKBUFFER(dev) FxOnBackBuffer(dev)
#endif
typedef HRESULT(STDMETHODCALLTYPE *DrkClear_t)(void *, DWORD, const void *, DWORD, DWORD, float, DWORD);
static volatile LONG g_dskQ;
static int g_dskWhyWas = -1;
enum { DSKW_DONE, DSKW_PART, DSKW_PHOTO, DSKW_DRAWN, DSKW_TARGET, DSKW_CLEAR };
static const char *const kDskWhy[] = { "dimmed before the room", "not dimmed early: the first thing drawn is not the room's own", "not dimmed early: the frozen picture lies there",
    "not dimmed early: something was drawn before the room", "not dimmed early: another target", "not dimmed early: the device refused" };

static DWORD DskColour(DWORD c, float k)  // the clear colour x k, rounded as fog.inc's "sky's colour" of the far layers; the alpha stays
{
    const float f = k > 0.0f ? (k < 1.0f ? k : 1.0f) : 0.0f;
    return (c & 0xFF000000u) | (DWORD)((float)(c >> 16 & 255u) * f + 0.5f) << 16 | (DWORD)((float)(c >> 8 & 255u) * f + 0.5f) << 8 | (DWORD)((float)(c & 255u) * f + 0.5f);
}
static int DskWhy(void *dev)  // may this picture's background be cleared now? Only while it is still untouched
{
    const BYTE *const mtx = *(const BYTE *const *)0xED882C;
    int k, own = 0;
    for (k = 0; k < 2; ++k) own |= g_drkRoom.model[k] && mtx == g_drkRoom.model[k] + *(const int *)(g_drkRoom.model[k] + 0x14);
    if (!own || !*(volatile int *)0xFD6C78) return DSKW_PART;
    if (*(volatile int *)0x12E3E2C == 2) return DSKW_PHOTO;                                    // RenderFrameBegin has drawn the pause's picture
    if (*(volatile int *)0x12F6DC4 || *(volatile int *)0x12F6DD0) return DSKW_DRAWN;           // the 2D batches' `used`: emptied at the end of every picture, set by any 2D drawing since
    return DSK_BACKBUFFER(dev) ? DSKW_DONE : DSKW_TARGET;
}
static void DskFirst(void *dev)  // dark.inc DrkPartOn (its fault guard): the first part of this picture is about to be drawn
{
    const float k = g_drkNow.fog;
    int why;
    if (!(k < 1.0f)) return;  // (the step has not begun to ease in: the game's own colour)
    why = DskWhy(dev);
    if (why == DSKW_DONE && FAILED(((DrkClear_t)VT(dev, 36))(dev, 0, NULL, 1 /*D3DCLEAR_TARGET*/, DskColour(*(volatile DWORD *)0x13C5CBC, k), 0.0f, 0))) why = DSKW_CLEAR;
    if (why == DSKW_DONE) g_drkSkyFrame = g_fxFrame;
    if (why != g_dskWhyWas) {
        g_dskWhyWas = why;
        if (LogQuota(&g_dskQ, 40)) LogV("darkness: the empty background: %s (stage %lX room %lX, phase %d)", kDskWhy[why], g_drkRoom.room >> 16, g_drkRoom.room & 0xFFFF, *(volatile int *)0xFD5C20);
    }
}
static void (*g_drkSky)(void *dev) = DskFirst;
