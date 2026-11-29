// ================================================================ v3.63.1 PX363: picture edges (the bottom line)
// The user (2026-11-29, v3.63.0, Borderless 32:9): "there is a horizontal pixel running across the bottom of the ultra
// wide screens". The cause, the proof and the rule: pxedge_sim.h (test\pxedge_sim_test.c); the plan and the audit of the
// other pixel edges: staging/v363_feedback/w9_edges/PLAN.md.
// In short: the title / Options / Button Config backdrop (flush return 0x553286) and the title's Load Game picture
// (0x570584) draw a 512 x 448 picture out of a 512 x 512 texture through the batch flush 0x564210, bilinear with CLAMP;
// the last screen row blends in texel row 448 (white with alpha 0 in the Options backdrop), so a light, partly
// see-through row runs along the bottom, under the black sides too (they are drawn from the same batch). The game's
// sprite draw keeps half a texel inside every picture (0x564F00: u0 + 0.5 .. u1 - 0.5, the 0.5 at 0x5B79E0); here the
// same half texel is applied to those two batches, on the edges that lie inside the texture, before anything reads them
// (Wide Art's batch draw and the black / ambient strips take their v range from the batch, so they follow).
// No exe byte is patched: it runs inside Menus43's flush hook (Flush, 0x564210). Hidden [Window] PictureEdgeFix=0 turns
// it off (v3.63.0's look). A fault turns it off for the start (LogAnomaly).
#include "pxedge_sim.h"

static int g_pxEdgeFix = 1;  // v3.63.1 PX363: hidden [Window] PictureEdgeFix (1 = on)
static volatile LONG g_pxFaults;
typedef struct { DWORD site; int tw, th, mask; } PxSeen;
static PxSeen g_pxSeen[16];
static int g_pxSeenN;

// 1 the first time this (site, texture size, edges) is seen (game thread only; bounded: when full, nothing is new)
static int PxFirst(DWORD site, int tw, int th, int mask)
{
    int i;
    for (i = 0; i < g_pxSeenN; ++i)
        if (g_pxSeen[i].site == site && g_pxSeen[i].tw == tw && g_pxSeen[i].th == th && g_pxSeen[i].mask == mask) return 0;
    if (g_pxSeenN >= (int)(sizeof g_pxSeen / sizeof g_pxSeen[0])) return 0;
    g_pxSeen[g_pxSeenN].site = site;
    g_pxSeen[g_pxSeenN].tw = tw;
    g_pxSeen[g_pxSeenN].th = th;
    g_pxSeen[g_pxSeenN].mask = mask;
    ++g_pxSeenN;
    return 1;
}

// Settings (with the other [Window] keys)
static void PxReadIni(void)
{
    g_pxEdgeFix = GetPrivateProfileIntA("Window", "PictureEdgeFix", 1, g_iniPath) ? 1 : 0;  // v3.63.1 PX363 (hidden)
    if (!g_pxEdgeFix)
        Log("2D edges: [Window] PictureEdgeFix=0: the title / Options backdrop and the Load Game picture are drawn as in "
            "v3.63.0 (their last screen row blends in the texture's unused rows: a light line along the bottom)");
}

// Flush (0x564210 entry), before Wide Art and the sides read the batch: the half-texel inset of the two pictures
static void PxEdgeFlush(DWORD site, const MwFlushArgs *fa)
{
    float r[4], tw = 0.0f, th = 0.0f;
    int b, mask = 0, moved = 0;
    if (!g_pxEdgeFix || (site != MW_SITE_GRID && site != MW_SITE_LOAD) || (BYTE)fa->mode > 1 || !fa->tex) return;
    __try {
        const float aw = *(const float *)&fa->a8, ah = *(const float *)&fa->a9;
        const WORD *hdr = (const WORD *)fa->tex;  // the game's texture header: width at +0, height at +4 (0x42AE20)
        const int sized = PxTexSize(aw, ah, hdr[0], hdr[2], &tw, &th);
        int used = 0;
        for (b = 0; b < BATCH_SLOTS; ++b) used += BATCH_USED(b) != 0;
        if (used != 1) return;  // v3.63.1 V3631-001 (Codex PX363-001): only the picture's own batch, alone in its slot
                                // (another pending batch is never touched; WartFlushArt / MwBatchSides refuse it too)
        for (b = 0; sized && b < BATCH_SLOTS; ++b) {
            float *v = (float *)(0x12F6DE0 + b * 280000);  // the slot's vertices (BATCH_VERTS, writable; 10000 a slot)
            const DWORD n = BATCH_COUNT(b);
            int m;
            if (!BATCH_USED(b) || n < 3 || n > 10000 || !PxUvRange(v, (int)n, 7, r)) continue;
            m = PxEdgesInside(r, tw, th);
            moved += PxInsetVerts(v, (int)n, 7, r, m);
            mask |= m;
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        g_pxEdgeFix = 0;
        if (LogQuota(&g_pxFaults, 1))
            LogAnomaly("2D edges", "the picture edge inset of %s (from %08lX) faulted: off for the rest of this start (the "
                       "light bottom row may show)", MwWhat(site), site);
        return;
    }
    if (moved && PxFirst(site, (int)tw, (int)th, mask))
        LogV("2D edges: picture edges: %s (from %08lX) at %dx%d: its picture ends inside its %.0fx%.0f texture (u %.1f .. %.1f, "
             "v %.1f .. %.1f): the %s edge drawn half a texel in (%d vertices), so the last screen row does not blend in "
             "the texture's unused texels", MwWhat(site), site, *(int *)0x5D524C, *(int *)0x5D5250, tw, th, r[0], r[2],
             r[1], r[3], PxEdgeNames(mask), moved);
}
// ================================================================ v3.63.1 PX363 (end)
