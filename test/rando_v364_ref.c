// v3.65 RZ365B: v3.64.0's Random plan (test\rando_v364_ref.h = v3.64.0's src\rando_sim.h verbatim) in its own translation
// unit, for rando_sim_test.c's identical-pick test (DESIGN.md r4 sections 2 and 10). It scans the stock exe image itself
// with v3.64's own scan and plans exactly as v3.64.0's randomizer.inc RzPlanNow did with Items Random: Specials On
// (keep 0), Room 302 by its own row (r302 1 here: the stage's mode), no shared halves (share 0), the weapon table built
// from every script, owned as given, the taken bits as given.
#include "rando_v364_ref.h"

static RzScan s_sc[RZ_STAGES][2];
static int s_has1[RZ_STAGES];
static RzWeapons s_wt;
static unsigned RefU32(const unsigned char *img, unsigned va)
{
    unsigned v;
    memcpy(&v, img + (va - 0x400000u), 4);
    return v;
}
// img = the exe mapped at its VAs (index 0 = 0x400000); 1 = every stage scanned
int Ref364Init(const unsigned char *img)
{
    RzWin w;
    int stage, v, ok = 1;
    w.base = img + (RZ_DATA_LO - 0x400000u), w.lo = RZ_DATA_LO, w.hi = RZ_SCRIPT_HI;
    RzWeaponsInit(&w, &s_wt);
    for (stage = 0; stage < RZ_STAGES; ++stage) {
        const unsigned p0 = RefU32(img, 0x6553A4u + 4u * (unsigned)stage), p1 = RefU32(img, 0x6553D8u + 4u * (unsigned)stage);
        s_has1[stage] = p1 != p0;
        for (v = 0; v < 1 + s_has1[stage]; ++v) {
            ok &= RzScanScript(&w, v ? p1 : p0, &s_sc[stage][v]);
            RzWeaponsAdd(&s_wt, &s_sc[stage][v]);
        }
    }
    return ok;
}
void Ref364Plan(int stage, unsigned seed, const unsigned *roomSalt, unsigned roomAll, unsigned long long owned,
                const unsigned char *taken, unsigned char *out0, unsigned char *pool0, unsigned *rec0, unsigned char *out1,
                unsigned char *pool1, unsigned *rec1)
{
    RzPlanIn in;
    RzPlanStat st0, st1;
    in.mode = RZI_RANDOM, in.keep = 0, in.r302 = 1, in.share = 0, in.seed = seed, in.worldSalt = 0;
    in.roomSalt = roomSalt, in.roomAll = roomAll, in.owned = owned, in.wt = &s_wt, in.taken = taken;
    RzPlanStage(&in, stage, &s_sc[stage][0], s_has1[stage] ? &s_sc[stage][1] : NULL, out0, pool0, rec0, &st0, out1, pool1, rec1,
                &st1);
}
