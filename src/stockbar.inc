// ================================================================ v4.7.0 HDBAR: the game's own health bar in HD: what its rows say and how it moves
// (the picture: stockbar_sim.h; in play: hud.inc HudFrameC; the samples: menupv.inc PvwHd). Included before menupv.inc.
#include "stockbar_sim.h"

typedef struct { HplState st; float run; } StbFeel;   // the charge's rise, hold and release, the full flash, the regen glow: the plus's own clockwork
static float StbSize(void) { return HudSizeMul(HudRowGet(HUDR_SSIZE)); }
static void StbPick(HstPick *p)  // the bar has no pictures of its own (plain shapes): the style only has to be one
{
    memset(p, 0, sizeof *p);
    p->style = HSS_GLASS, p->opacity = HudOpacMul(HudRowGet(HUDR_SOPAC)), p->bright = 0.70f;  // (the plus's hidden Brightness is the plus's)
}
static void StbFeelTick(HplTick *k, float dt, float hp, float maxHp, float charge, int regenOn)
{
    memset(k, 0, sizeof *k);
    k->dt = dt, k->health = hp, k->maxHp = maxHp, k->charge = charge, k->regenOn = regenOn;
    k->style = HSS_GLASS, k->chargeMode = HudRowGet(HUDR_SCHARGE), k->regenMode = HudRowGet(HUDR_SREGEN);
}
static void StbTake(StbIn *in, StbFeel *f, const HplTick *k)  // after HplStep
{
    StbRun(&f->run, f->st.charge, k->dt);
    in->col = HudRowGet(HUDR_SCOL), in->line = HudRowGet(HUDR_SLINE), in->ring = HudRowGet(HUDR_SRING), in->fx = HudRowGet(HUDR_SFX);
    in->charge = f->st.charge, in->vis = f->st.cfade, in->flash = f->st.full, in->dial = f->st.ringVis, in->regen = f->st.regenAny;
    in->t = f->st.t, in->run = f->run;
}
