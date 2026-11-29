// v3.63 HW363: prints the HUD box's numbers (src\hudbox_sim.h, the same functions the dll calls) as JSON for
// tools\hw363_mockup.py: per size and HUD Width, the box's edges and every HUD piece's pixel rectangle. Build:
// tools\build_hw363_dump.cmd. Pieces (canvas units, the stock exe's own numbers; decomp src/hud/*.c):
//   the health gauge's frame 22 .. 222 x 22 .. 70 (0x50DEA0), its fill 41 .. 175 x 44 .. 49 (0x50DD60), the charge pie at
//   (206, 47) r 8 (0x50EC40), Room 302's eye at (117, 74) 40 x 48 (0x4F4A50; Playable Eileen moves it to 182 x A), the item
//   belt's 10 slots at x 41 + 48 i, y 384, 48 x 48 centred (0x516AC0), Refined's curse ring (452, 42) r 17 (hudbars.inc), the
//   small ring (414, 36) r 10.5 beside Playable Eileen's ring (452, 42) r 17, Playable Eileen's plus at [HUD] X 24, Y 24 (91
//   units square at Scale 1, Auto), the quick save note's centre (256, 392), a subtitle line at y 360 .. 380 centred.
#include <stdio.h>
#include "../src/hudbox_sim.h"

static void Rect(const char *name, float x0, float x1, float y0, float y1, int last)
{
    printf("      {\"name\": \"%s\", \"x0\": %.2f, \"x1\": %.2f, \"y0\": %.2f, \"y1\": %.2f}%s\n", name, x0, x1, y0, y1, last ? "" : ",");
}

int main(void)
{
    static const int kSz[][2] = { { 3440, 1440 }, { 5120, 1440 } };
    static const char *const kShape[] = { "21:9", "32:9" };
    int z, m, i;
    printf("{\"sizes\": [\n");
    for (z = 0; z < 2; ++z) {
        const int W = kSz[z][0], H = kSz[z][1];
        const float S = HwSqueeze(W, H), sy = (float)H / 448.0f;
        printf(" {\"shape\": \"%s\", \"w\": %d, \"h\": %d, \"S\": %.4f, \"modes\": [\n", kShape[z], W, H, S);
        for (m = 0; m < HW_N; ++m) {
            float bx0, bx1, q0, q1;
            const float L = HwSideDx(-1, m, S);
            HwBoxPx(m, (float)W, S, &bx0, &bx1);
            HwBoxPx(HW_43, (float)W, S, &q0, &q1);
            printf("  {\"mode\": \"%s\", \"B\": %.4f, \"D\": %.3f, \"box\": [%.2f, %.2f], \"area43\": [%.2f, %.2f], \"pieces\": [\n", kHwName[m],
                   HwBoxB(m, S), HwShift(m, S), bx0, bx1, q0, q1);
            Rect("gauge", HwPxX(22.0f, L, 0, (float)W, S), HwPxX(222.0f, L, 0, (float)W, S), 22.0f * sy, 70.0f * sy, 0);
            Rect("gauge_fill", HwPxX(41.0f, L, 0, (float)W, S), HwPxX(41.0f + 134.0f * 0.72f, L, 0, (float)W, S), 44.0f * sy, 49.0f * sy, 0);
            Rect("pie", HwPxX(206.0f - 8.0f, L, 0, (float)W, S), HwPxX(206.0f + 8.0f, L, 0, (float)W, S), 39.0f * sy, 55.0f * sy, 0);
            Rect("eye", HwPxX(117.0f - 20.0f, L, 0, (float)W, S), HwPxX(117.0f + 20.0f, L, 0, (float)W, S), 50.0f * sy, 98.0f * sy, 0);
            {   // Playable Eileen writes the eye's x as 182 x A (A with the real S: its tick is outside the HUD call)
                const float A = ((float)H / 448.0f) / ((float)W / 512.0f) * S, ex = 182.0f * A;
                Rect("eye_pe", HwPxX(ex - 20.0f, L, 0, (float)W, S), HwPxX(ex + 20.0f, L, 0, (float)W, S), 50.0f * sy, 98.0f * sy, 0);
            }
            for (i = 0; i < 10; ++i) {
                char nm[16];
                sprintf(nm, "belt%d", i);
                Rect(nm, HwPxX(41.0f + 48.0f * i - 22.0f, 0, 0, (float)W, S), HwPxX(41.0f + 48.0f * i + 22.0f, 0, 0, (float)W, S), 362.0f * sy, 406.0f * sy, 0);
            }
            {   // Refined's ring at its own place, and the pair with Playable Eileen (PE spreads its ring by B)
                const float rc = HwRingPx(452.0f, (float)W, S, m), r = 17.0f * sy;
                const float pe = HwPxX(HwSpreadX(452.0f, m, S), 0, 0, (float)W, S), sm = HwRingBesidePx(414.0f, 452.0f, (float)W, S, m);
                Rect("ring", rc - r, rc + r, 42.0f * sy - r, 42.0f * sy + r, 0);
                Rect("pe_ring", pe - r, pe + r, 42.0f * sy - r, 42.0f * sy + r, 0);
                Rect("small_ring", sm - 10.5f * sy, sm + 10.5f * sy, 36.0f * sy - 10.5f * sy, 36.0f * sy + 10.5f * sy, 0);
            }
            {   // Playable Eileen's plus: HudBuild with Auto A and the export's s (its left anchor is the box's left edge)
                const float s = HwExportS(m, S), A = ((float)H / 448.0f) / ((float)W / 512.0f) * s;
                const float x0 = 0.5f * W + (24.0f * A - 256.0f) * (float)W / (512.0f * s), x1 = 0.5f * W + ((24.0f + 91.0f) * A - 256.0f) * (float)W / (512.0f * s);
                Rect("pe_plus", x0, x1, 24.0f * sy, (24.0f + 91.0f) * sy, 0);
            }
            Rect("quicksave", HwPxX(256.0f - 60.0f, 0, 0, (float)W, S), HwPxX(256.0f + 60.0f, 0, 0, (float)W, S), 384.0f * sy, 400.0f * sy, 0);
            Rect("subtitle", HwPxX(256.0f - 150.0f, 0, 0, (float)W, S), HwPxX(256.0f + 150.0f, 0, 0, (float)W, S), 330.0f * sy, 348.0f * sy, 1);
            printf("  ]}%s\n", m + 1 < HW_N ? "," : "");
        }
        printf(" ]}%s\n", z + 1 < 2 ? "," : "");
    }
    printf("]}\n");
    return 0;
}
