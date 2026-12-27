// lens_fx_sim_test.c: v3.93 LENS: the pure half of the Lens Effect's host (lens_sim.h): the rows' words, the old Grain Type Rain's strength, what
// the player does at 30 .. 180 frames a second and the preview's demo.
#include <stdio.h>
#include "../src/lens_sim.h"
static int g_n, g_bad;
#define CK(c, ...) do { ++g_n; if (!(c)) { ++g_bad; printf("BAD line %d: ", __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

// the player runs (or walks) for secs at v units a second; the game moves her at `tick` a second, the picture is drawn at `fps`
static LensFeel Go(LensFeel f, double *t, float *x, float v, float hp, double secs, int fps, int tick)
{
    const double end = *t + secs;
    const float x0 = *x;
    const double t0 = *t;
    while (*t < end - 1e-9) {
        *t += 1.0 / fps;
        *x = x0 + v * (float)(floor((*t - t0) * tick + 1e-6) / tick);
        LensFeelStep(&f, *x, 0.0f, hp, 100.0f, 1.0f / (float)fps);
    }
    return f;
}
int main(void)
{
    static const int kFps[] = { 30, 60, 120, 144, 180 };
    int i, k;
    CK(LENS_N == 5 && !strcmp(kLensName[LENS_RAIN], "Rain") && !strcmp(kLensName[LENS_CRACKS], "Cracks"), "the row's order");
    CK(kLensStrength[0] == 0.6f && kLensStrength[1] == 1.0f && kLensStrength[2] == 1.4f, "the three strengths");
    CK(!strcmp(kLensStrName[0], "Low") && !strcmp(kLensStrName[1], "Medium") && !strcmp(kLensStrName[2], "High"), "their words");  // v3.93.1 NAMES
    CK(LensStrFromNoise("Low") == LENSS_LOW && LensStrFromNoise("normal") == LENSS_NORMAL && LensStrFromNoise("High") == LENSS_HIGH &&
       LensStrFromNoise("very high") == LENSS_HIGH && LensStrFromNoise("Ultra") == LENSS_HIGH && LensStrFromNoise("") == LENSS_NORMAL &&
       LensStrFromNoise("nonsense") == LENSS_NORMAL && LensStrFromNoise(NULL) == LENSS_NORMAL, "the strength of the old Rain");
    CK(LensHurtOf(100, 100) == 0 && LensHurtOf(10, 100) > 0.999f && LensHurtOf(0, 100) == 1 && LensHurtOf(55, 100) > 0.49f && LensHurtOf(55, 100) < 0.51f &&
       LensHurtOf(150, 100) == 0 && LensHurtOf(1, 0) == 0 && LensHurtOf(sqrtf(-1.0f), 100) == 0, "hurt from the health");
    for (i = 0; i < 5; ++i) for (k = 30; k <= 60; k += 30) {
        LensFeel f;
        double t = 0;
        float x = 0;
        LensFeelReset(&f);
        LensFeelStep(&f, 0, 0, 40, 100, 0.0f);
        CK(f.hurt > 0.66f && f.hurt < 0.67f, "the first look takes the health as it is: %f", f.hurt);
        f = Go(f, &t, &x, 0.0f, 100, 1.0, kFps[i], k);
        CK(f.run == 0 && f.hurt < 0.01f, "%d fps: standing, healed: %f %f", kFps[i], f.run, f.hurt);
        f = Go(f, &t, &x, 175.5f, 100, 3.0, kFps[i], k);
        CK(f.run < 0.02f, "%d fps, game %d: walking is not running: %f", kFps[i], k, f.run);
        f = Go(f, &t, &x, 663.0f, 100, 0.8, kFps[i], k);
        CK(f.run > 0.93f, "%d fps, game %d: running: %f", kFps[i], k, f.run);
        f = Go(f, &t, &x, 0.0f, 100, 0.8, kFps[i], k);
        CK(f.run < 0.07f, "%d fps: stopped: %f", kFps[i], f.run);
        LensFeelStep(&f, x += 5000.0f, 0, 100, 100, 1.0f / kFps[i]);  // through a door
        f = Go(f, &t, &x, 0.0f, 100, 0.5, kFps[i], k);
        CK(f.run < 0.07f, "%d fps: put somewhere else is not running: %f", kFps[i], f.run);
        { const LensFeel g = f; LensFeelStep(&f, x, 0, 10, 100, 0.0f); CK(f.hurt == g.hurt && f.run == g.run, "the world stands"); }
        LensFeelStep(&f, sqrtf(-1.0f), 1e20f, 100, 100, 0.016f);
        CK(f.x == x && f.run == f.run, "no number: stays");
    }
    for (k = 0; k < LENS_N; ++k) {
        float t, lo = 9, hi = -9, rl = 9, rh = -9, h, r, h0 = 0, r0 = 0;
        for (t = 0; t < 2 * LENS_DEMO_S; t += 0.01f) {
            const float s = LensDemo(k, t, &h, &r);
            CK(s >= 1.0f && s <= 2.5f && h >= 0 && h <= 1 && r >= 0 && r <= 1, "demo %d at %f", k, t);
            if (t > 0) CK(fabsf(h - h0) < 0.06f && fabsf(r - r0) < 0.06f, "demo %d jumps at %f", k, t);
            h0 = h, r0 = r, lo = h < lo ? h : lo, hi = h > hi ? h : hi, rl = r < rl ? r : rl, rh = r > rh ? r : rh;
        }
        CK(k != LENS_FROST || (rl == 0 && rh == 1), "Frost: somebody runs");
        CK((k != LENS_BREATH && k != LENS_CRACKS) || (lo == 0 && hi > 0.99f), "demo %d: healthy and hurt", k);
    }
    printf("lens_fx_sim_test: %d checks, %d bad\n", g_n, g_bad);
    return g_bad != 0;
}
