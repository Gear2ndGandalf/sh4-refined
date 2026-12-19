// veil.inc - v3.81 V1: the lens veil ("Unseen Victims"; staging\v381\NOTES_C.md, BUILD_PLAN V1). L0 placed the six calls
// (screenfx.inc ThermDrawFi / ThermShadowC / the glow loop / JasperFlamesOff, hudbars.inc's bar list, svveins.inc SvbAura); this
// file declares them, their bodies are in veil_draw.inc (included at the end of fadein.inc: they need screenfx.inc's ThermDrawC,
// post.inc's lens state and Fade In's draw). Included before screenfx.inc, so the pointers stay `const void *` here.
// While the Otherworld Lens is On (and alive, 0x45C880 stock, play phase 0) every ghost is unseen outside the lens' range and
// fades / flickers in near the player; with the lens Off every call below is neutral (the v3.80 draw).
#include "veil_sim.h"
static float g_vlFiK = 1.0f;  // fadein.inc FiDrawC: the veil's opaque share for the ghost drawn now (1 = none: the v3.80 fade)
// screenfx.inc ThermDrawFi: -1 = not handled (the stock / Fade In path runs); >= 0 = the veil drew (or hid) the body and this is
// ThermDrawFi's return value
static int VlDraw(const void *task, void *model);
// screenfx.inc ThermShadowC: 1 = the ghost's shadow stays (a veiled ghost's goes below half)
static int VlShadow(const void *task);
// screenfx.inc glow loop (the Spirit / night visions' ghost redraw): the glow's weight for this ghost (GvEnt *); <= 0 skips the
// redraw; between 0 and 1 the glow constants are scaled for this ghost's draw (the loop's next call / pass rewrites them)
static float VlGlowK(const void *gvEnt);
// screenfx.inc JasperFlamesOff: 1 = his flame emitters are skipped as well (Jasper veiled below half)
static int VlFlames(void);
// hudbars.inc bar draw list: the factor on an enemy bar's alpha (task); 1 = unchanged
static float VlBarK(const void *task);
// svveins.inc SvbAura: the factor on a ghost's vein aura (GvEnt *); <= 0 gives it none; 1 = unchanged
static float VlAuraK(const void *gvEnt);
