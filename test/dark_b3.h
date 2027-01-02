// v3.91 PITCH: a fingerprint of what Off .. Ultra give the device without a carried light: the tokens of all 21 shaders, and the constants of 20000 made-up
// parts at every step and on the way between two of them. The value in dark_sim_test.c was made with this file from the tree before Pitch Black
// was drawn (staging\v391in\b3), whose picture the user has seen and accepted: it must not change by a bit. Included after dark_sim.h.
static unsigned B3Sum(unsigned h, const void *p, size_t l) { const unsigned char *b = (const unsigned char *)p; while (l--) h = (h ^ *b++) * 16777619u; return h; }
static unsigned g_b3Seed;
static float B3Rnd(float a, float b) { g_b3Seed = g_b3Seed * 1103515245u + 12345u; return a + (b - a) * (float)(g_b3Seed >> 16 & 0x7FFF) / 32767.0f; }
static unsigned B3Consts(void)
{
    unsigned h = 2166136261u;
    int t, i, j;
    g_b3Seed = 391;
    for (t = 0; t < 20000; ++t) {
        float c[DS_CN][4], part[16], w[16];
        DsLamp l[DS_LAMPS];
        DsStats st;
        int pick[DS_LAMPS], n = (int)B3Rnd(0, 8.99f);
        const int a = t % 5, z = t / 5 % 5;
        const DsLook look = DsMix(&kDsLook[a * DS_WAS], &kDsLook[z * DS_WAS], t % 3 ? B3Rnd(0, 1) : 1.0f);
        float at[3], f;
        memset(l, 0, sizeof l);
        for (i = 0; i < 16; ++i) part[i] = B3Rnd(-2, 2), w[i] = B3Rnd(-2, 2);
        for (i = 0; i < n; ++i) {
            for (j = 0; j < 3; ++j) l[i].p[j] = B3Rnd(-900, 900);
            l[i].r = B3Rnd(100, 1200), l[i].s = B3Rnd(0, 1), l[i].own = B3Rnd(0, 1) < .3f;
        }
        st.lo = B3Rnd(0, .5f), st.hi = st.lo + B3Rnd(0, .5f), st.flat = st.hi - st.lo < DS_FLAT;
        n = DsPick(l, n, NULL, NULL, st.flat, pick);
        DsConsts(c, t % 4 ? part : NULL, t % 5 ? w : NULL, &look, &st, l, pick, n);
        for (j = 0; j < 3; ++j) at[j] = B3Rnd(-900, 900);
        f = DsAt(&look, &st, l, n, at, B3Rnd(0, 1));
        h = B3Sum(B3Sum(B3Sum(h, c, sizeof c), &f, 4), &look, sizeof look);
    }
    return h;
}
static unsigned B3Tokens(unsigned h, const unsigned *game)  // one shader of the game
{
    static unsigned out[DS_SHADER_MAX];
    const int n = DsBuild(game, 512, out, NULL);
    return n > 0 ? B3Sum(h, out, 4 * (size_t)n) : 0;
}
#define B3_TOKENS 0xA53EE929u
#define B3_CONSTS 0x498DDB8Eu
