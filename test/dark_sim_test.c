// v3.91 DARK: native test of src\dark_sim.h (test\build_dark_test.cmd): the steps and words, the rule, the lamps, a room's statistics, and the
// shader built from the game's own (read from the stock exe), run in a small vs.1.1 interpreter against the rule.
// Usage: dark_sim_test.exe                 the test
//        dark_sim_test.exe rooms [folder]  a line per model of the game's data files (the median and the brightest 3 % of the baked light)
//        dark_sim_test.exe shade IN OUT    the real shader over vertices (staging\...\scratch_bDARK\tools\sheet.py)
#define _CRT_SECURE_NO_WARNINGS
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include "../src/dark_sim.h"
#include "dark_vs11.h"
#include "dark_b3.h"  // v3.91 PITCH
static int bad, n;
#define T(c, ...) do { ++n; if (!(c) && ++bad < 40) printf("FAIL line %d: %s: ", __LINE__, #c), printf(__VA_ARGS__), printf("\n"); } while (0)
#define EXE "sh4.exe"
#define DATA "data"
static unsigned char *Load(const char *f, unsigned *len)
{
    FILE *h = fopen(f, "rb");
    unsigned char *p;
    long l;
    if (!h) return NULL;
    fseek(h, 0, SEEK_END), l = ftell(h), fseek(h, 0, SEEK_SET);
    p = (unsigned char *)calloc(1, (size_t)l + 64);
    if (fread(p, 1, (size_t)l, h) != (size_t)l) l = 0;
    fclose(h), *len = (unsigned)l;
    return p;
}
static const unsigned char *At(const unsigned char *d, unsigned va)  // the exe's file bytes of an address
{
    const unsigned pe = *(const unsigned *)(d + 0x3C), ns = *(const unsigned short *)(d + pe + 6), oh = *(const unsigned short *)(d + pe + 20);
    unsigned i;
    for (i = 0; i < ns; ++i) {
        const unsigned *s = (const unsigned *)(d + pe + 24 + oh + 40 * i + 8);
        if (va >= 0x400000 + s[1] && va < 0x400000 + s[1] + s[2]) return d + s[3] + va - 0x400000 - s[1];
    }
    return NULL;
}
static float Rnd(float a, float b) { return a + (b - a) * (float)rand() / (float)RAND_MAX; }
static unsigned g_ours[DS_SHADER_MAX];
static const unsigned *g_game;
static int g_len, g_ops;

static void TestWords(void)
{
    int i;
    T(DsParse("Off") == DS_OFF && DsParse(" low ") == DS_LOW && DsParse("MEDIUM") == DS_MEDIUM && DsParse("High") == DS_HIGH && DsParse("ultra") == DS_ULTRA, "the words");
    T(DsParse("3") == DS_HIGH && DsParse("0") == 0 && DsParse("1") == DS_LOW && DsParse("2") == DS_MEDIUM && DsParse("4") == DS_ULTRA && DsParse("6") == -1 && DsParse("") == -1 && DsParse(NULL) == -1 && DsParse("Lo") == -1 && DsParse("Lower") == -1, "numbers and nonsense");
    // v3.91 PITCH: the last step, as the row writes it and as a hand may write it
    T(DsParse("Pitch Black") == DS_PITCH && DsParse("pitchblack") == DS_PITCH && DsParse(" PITCH  BLACK ") == DS_PITCH && DsParse("5") == DS_PITCH, "Pitch Black");
    // v4.7.0 BARS: a percent: with its sign, or from two digits on without it
    for (i = 0; i <= 100; ++i) {
        char t[16];
        sprintf(t, "%d%%", i); T(DsParse(t) == (i + 2) / 5, "%s is %d", t, DsParse(t));
        sprintf(t, " %d %% ", i); T(DsParse(t) == (i + 2) / 5, "%s is %d", t, DsParse(t));
        if (i > 9) { sprintf(t, "%d", i); T(DsParse(t) == (i + 2) / 5, "%s is %d", t, DsParse(t)); }
    }
    T(DsParse("101%") == -1 && DsParse("1000%") == -1 && DsParse("-5%") == -1 && DsParse("%") == -1 && DsParse("5%%") == -1 && DsParse("5x") == -1 && DsParse("20.5%") == -1 && DsParse("7") == -1 && DsParse("99999999999999%") == -1, "not a percent");
    T(DS_N == 21 && DS_LOW * DS_PCT == 20 && DS_MEDIUM * DS_PCT == 40 && DS_HIGH * DS_PCT == 60 && DS_ULTRA * DS_PCT == 80 && DS_PITCH * DS_PCT == 100, "where the old steps lie");
    {   // the table of v4.6.0, to the bit, and between its lines nothing but the way from one to the next
        static const DsLook was[6] = { { 1.00f, 1.00f, 1.0f, 1.00f }, { 0.60f, 0.88f, 1.0f, 0.70f }, { 0.32f, 0.68f, 1.0f, 0.42f }, { 0.14f, 0.48f, 1.0f, 0.20f }, { 0.03f, 0.30f, 1.0f, 0.06f }, { 0.00f, 0.00f, 1.0f, 0.00f, 1.0f } };
        for (i = 0; i < 6; ++i) T(!memcmp(&was[i], &kDsLook[i * DS_WAS], sizeof was[i]), "%d %% is as it was", 20 * i);
        for (i = 0; i < DS_PITCH; ++i) {
            DsLook z = was[i / DS_WAS + 1], m;
            z.pitch = 0, m = DsMix1(&was[i / DS_WAS], &z, .25f * (i % DS_WAS));
            T(fabsf(m.b - kDsLook[i].b) < 1e-6f && fabsf(m.k - kDsLook[i].k) < 1e-6f && fabsf(m.fog - kDsLook[i].fog) < 1e-6f && kDsLook[i].own == 1 && kDsLook[i].pitch == 0, "%d %%", 5 * i);
            T(kDsLook[i].b - kDsLook[i + 1].b < .101f && kDsLook[i].k - kDsLook[i + 1].k < .0751f && kDsLook[i].fog - kDsLook[i + 1].fog < .0751f, "no jump after %d %%", 5 * i);
        }
    }
    T(DsParse("Pitch") == -1 && DsParse("Pitch Blac") == -1 && DsParse("Pitch Blacks") == -1 && DsParse("Pitch Black Pitch Black") == -1, "not quite Pitch Black");
    for (i = 0; i < DS_N; ++i) T(DsParse(kDsName[i]) == i, "each name reads back: %s", kDsName[i]);
    T(DsFromOldWord("Pitch Black") == DS_ULTRA, "the old key's Pitch Black stays Ultra");
    T(DsFromOld(0) == DS_OFF && DsFromOld(1) == DS_LOW && DsFromOld(2) == DS_MEDIUM && DsFromOld(3) == DS_ULTRA && DsFromOld(9) == DS_OFF && DsFromOld(-1) == DS_OFF, "the old row's words");
    T(DsLevel(-1) == 0 && DsLevel(DS_N) == 0 && DsLevel(DS_PITCH) == DS_PITCH && DsLevel(5) == 5 && DsLevel(4) == 4, "levels");
    for (i = 0; i < DS_N; ++i) {  // v3.101.1 SCENE
        const int s = DsSceneStep(i, 1);
        T(DsSceneStep(i, 0) == i && s <= i && (i > DS_LOW ? s == DS_LOW : s == i), "a cutscene: %s gives %s", kDsName[i], kDsName[s]);
        T(!i || (kDsLook[s].b <= kDsLook[DsSceneStep(i - 1, 1)].b && kDsLook[s].k <= kDsLook[DsSceneStep(i - 1, 1)].k), "a darker step is never the brighter one there");
    }
    T(DsSceneNow(0, 1) == 1 && DsSceneNow(1, 0) == 0 && DsSceneNow(1, 2) == 1 && DsSceneNow(0, 2) == 0 && DsSceneNow(1, 3) == 1, "the pause keeps what stands behind it");
    T(DsPlain(&kDsLook[0]), "Off is the game's own light");
    for (i = 1; i < DS_N; ++i) {
        T(kDsLook[i].b < kDsLook[i - 1].b && kDsLook[i].k < kDsLook[i - 1].k && kDsLook[i].fog < kDsLook[i - 1].fog, "step %d is darker, its lamps too", i);
        if (i == DS_PITCH) { T(kDsLook[i].b == 0 && kDsLook[i].k == 0 && kDsLook[i].fog == 0 && kDsLook[i].pitch == 1, "Pitch Black: nothing of the world's light"); continue; }
        T(kDsLook[i].pitch == 0 && kDsLook[i].b < kDsLook[i].k && kDsLook[i].own == 1.0f, "step %d: a lamp is a lamp, a candle keeps everything", i);
    }
    T(kDsLook[DS_LOW].k == .88f && kDsLook[DS_MEDIUM].k == .68f && kDsLook[DS_HIGH].k == .48f && kDsLook[DS_ULTRA].k == .30f, "the user's four numbers for the lamps");
    T(kDsLook[DS_LOW].b == .60f && kDsLook[DS_MEDIUM].b == .32f && kDsLook[DS_HIGH].b == .14f && kDsLook[DS_ULTRA].b == .03f, "the light away from them");
}
static void TestRule(void)
{
    const DsStats st = { .15f, .65f, 0 }, flat = { .75f, .75f, 1 };
    const DsLamp lamp = { { 0, 0, 0 }, 500, 1, 0 }, candle = { { 0, 0, 0 }, 400, 1, 1 };
    const float at[3] = { 0, 0, 0 }, far_[3] = { 0, 0, 600 };
    int lv, i, j;
    for (lv = 0; lv < DS_N; ++lv) {
        const DsLook *l = &kDsLook[lv];
        float last = -1, lastOut = -1, lastPool = 2;
        for (i = 0; i <= 1000; ++i) {
            const float m = (float)i / 1000.0f, f = DsAt(l, &st, NULL, 0, at, m), d[3] = { m * 700.0f, 0, 0 }, q = DsPool(&lamp, d);
            T(f >= last && m * f >= lastOut, "level %d: brighter light stays brighter (%f)", lv, m);
            T(f >= l->b - 1e-6f && f <= l->k + 1e-6f, "level %d: between b and k", lv);
            T(q <= lastPool && q >= 0 && q <= 1, "a pool falls off to nothing");
            last = f, lastOut = m * f, lastPool = q;
            if (!lv) T(f == 1.0f, "Off: exactly 1");
        }
        T(fabsf(DsAt(l, &st, NULL, 0, at, .10f) - l->b) < 1e-6f && fabsf(DsAt(l, &st, NULL, 0, at, .15f) - l->b) < 1e-6f, "the room's weak half sinks to b");
        T(fabsf(DsAt(l, &st, NULL, 0, at, .65f) - l->k) < 1e-6f && fabsf(DsAt(l, &st, NULL, 0, at, 1.0f) - l->k) < 1e-6f, "the brightest baked light keeps k");
        T(fabsf(DsAt(l, &flat, &lamp, 1, at, .75f) - l->k) < 1e-6f, "a listed lamp keeps the same k as a baked one");
        T(fabsf(DsAt(l, &flat, &lamp, 1, far_, .75f) - l->b) < 1e-6f, "beyond its reach: black as the room");
        T(DsAt(l, &flat, &candle, 1, at, .75f) == 1.0f, "a candle's pool is the game's full light at every step");
        T(fabsf(DsAt(l, &st, &candle, 1, far_, .1f) - l->b) < 1e-6f, "... and only its pool");
        T(fabsf(DsBody(l, &lamp, 1, far_) - l->b) < 1e-6f && fabsf(DsBody(l, &lamp, 1, at) - l->k) < 1e-6f && DsBody(l, &candle, 1, at) == 1.0f, "people: black as the room, lit by the pool they stand in");
        T(DsGlow(l, 0) == l->k && DsGlow(l, 1) == 1.0f, "glow and sprites follow the lamps, the player's own do not");
    }
    for (lv = 0; lv < DS_N; ++lv)
        for (j = 0; j < DS_N; ++j) {
            const DsLook a = DsMix(&kDsLook[lv], &kDsLook[j], 0), z = DsMix(&kDsLook[lv], &kDsLook[j], 1), m = DsMix(&kDsLook[lv], &kDsLook[j], .5f);
            T(!memcmp(&a, &kDsLook[lv], sizeof a) && !memcmp(&z, &kDsLook[j], sizeof z), "the ease starts and ends exactly");
            int t;
            if ((lv == DS_PITCH) == (j == DS_PITCH)) T(fabsf(m.b - .5f * (a.b + z.b)) < 1e-6f, "... and passes the middle");
            for (t = 0; t <= 100; ++t) {  // v3.91 PITCH: ... never with light of the world and Pitch Black's own at once, not even when turned round on the way
                const DsLook u = DsMix(&kDsLook[lv], &kDsLook[j], (float)t / 100), v = DsMix(&u, &kDsLook[(lv + t) % DS_N], .3f);
                T(u.pitch >= 0 && u.pitch <= 1 && (u.pitch == 0 || (u.b == 0 && u.k == 0)) && (v.pitch == 0 || (v.b == 0 && v.k == 0)), "%d to %d at %d %%", lv, j, t);
            }
        }
}
static void TestLamps(void)
{
    DsLamp l[DS_LIST];
    int pick[DS_LAMPS], k, i, t;
    const float white[3] = { 1, 1, 1 }, dim[3] = { .05f, .1f, .02f }, black[3] = { 0, 0, 0 }, p[3] = { 1, 2, 3 }, nan_[3] = { 0, (float)HUGE_VAL, 0 };
    DsLamp o;
    T(DsFromLight(p, white, 1000, &o) && fabsf(o.r - 650) < .01f && o.s == 1 && !o.own && o.p[2] == 3, "a listed light");
    T(DsFromLight(p, dim, 1000, &o) && fabsf(o.s - .4f) < 1e-5f, "a light fading out takes its pool along");
    T(!DsFromLight(p, black, 1000, &o) && !DsFromLight(p, white, 0, &o) && !DsFromLight(nan_, white, 100, &o), "out, or nonsense: none");
    T(DsFromCandle(p, 0, &o) && o.r == 400 && o.own && o.s == 1, "a fresh candle");
    T(DsFromCandle(p, 100, &o) && fabsf(o.r - 220) < .01f && o.s == 1, "a candle nearly gone: a smaller pool, still full light in it");
    for (t = 0; t < 4000; ++t) {
        const int cnt = rand() % 40, use = rand() & 1;
        float mn[3], mx[3], v[DS_LIST];
        char in[DS_LIST] = { 0 };
        for (i = 0; i < 3; ++i) mn[i] = Rnd(-900, 900), mx[i] = mn[i] + Rnd(0, 600);
        for (i = 0; i < cnt; ++i) {
            float q[3];
            int j;
            for (j = 0; j < 3; ++j) l[i].p[j] = Rnd(-1500, 1500);
            l[i].r = Rnd(100, 1200), l[i].s = Rnd(.1f, 1), l[i].own = rand() % 4 == 0;
            for (j = 0; j < 3; ++j) q[j] = l[i].p[j] < mn[j] ? mn[j] : l[i].p[j] > mx[j] ? mx[j] : l[i].p[j];
            v[i] = l[i].own || use ? DsPool(&l[i], q) * (l[i].own ? 1.01f : 1) : 0;
        }
        k = DsPick(l, cnt, mn, mx, use, pick);
        for (i = 0; i < k; ++i) {
            T(pick[i] >= 0 && pick[i] < cnt && !in[pick[i]] && v[pick[i]] > 0 && (!i || v[pick[i - 1]] >= v[pick[i]]), "a valid choice, strongest first");
            in[pick[i]] = 1;
        }
        for (i = 0; i < cnt; ++i) T(in[i] || v[i] <= 0 || (k == DS_LAMPS && v[i] <= v[pick[k - 1]]), "nothing stronger is left out");
    }
    {
        const float a[3] = { -1, -2, -3 }, b[3] = { 1, 2, 3 }, w[16] = { 0, 0, 1, 0, 0, 1, 0, 0, -1, 0, 0, 0, 10, 20, 30, 0 };  // a quarter turn
        float mn[3], mx[3];
        DsBox(a, b, w, mn, mx);
        T(mn[0] == 7 && mx[0] == 13 && mn[1] == 18 && mx[1] == 22 && mn[2] == 29 && mx[2] == 31, "a turned door's box");
    }
}
typedef HRESULT(WINAPI *Validate_t)(const DWORD *, const DWORD *, const void *, BOOL, char **);
static void TestShader(const unsigned char *exe)
{
    unsigned t[600], len = 0, i;
    int lv, k;
    g_game = (const unsigned *)At(exe, *(const unsigned *)At(exe, 0x5EAFD8));
    T(*(const unsigned *)At(exe, 0x5EAFD8) == 0x5D5968 && *(const unsigned *)At(exe, 0x5EAFD4) == 0x5D5668, "the table's first entry");
    while (g_game[len] != 0xFFFF && len < 500) ++len;
    g_len = DsBuild(g_game, 512, g_ours, &g_ops);
    T(g_len > 0 && g_ops == 61, "built: %d tokens, %d instructions", g_len, g_ops);
    {   // what must be refused
        memcpy(t, g_game, 4 * (len + 1));
        T(DsBuild(t, (int)len, g_ours + 0, NULL) == -2, "no end");
        t[0] = 0xFFFE0100; T(DsBuild(t, 512, g_ours, NULL) == -1, "another version"); t[0] = g_game[0];
        for (i = 1; i < len && t[i + 1] != 0xD00F0000; ++i) {}
        t[i + 2] = 0x90E40002; T(DsBuild(t, 512, g_ours, NULL) == -4, "a colour that is not the plain vertex colour"); t[i + 2] = 0x90E40001;
        t[i - 3] = 0x800F0005; T(DsBuild(t, 512, g_ours, NULL) == -4, "a register of ours in use"); t[i - 3] = g_game[i - 3]; t[i + 1] = 0xD00F0000;
        t[i] = 0x51; T(DsBuild(t, 512, g_ours, NULL) == -2, "an unknown instruction"); t[i] = 1;
        memmove(t + i, t + i + 3, 4 * (len + 1 - i - 3)); T(DsBuild(t, 512, g_ours, NULL) == -3, "no colour at all");
        g_len = DsBuild(g_game, 512, g_ours, &g_ops);
    }
    {   // Microsoft's own checker, as the Direct3D 8 runtime runs it on CreateVertexShader
        HMODULE m = LoadLibraryExA("d3d8.dll", NULL, LOAD_LIBRARY_SEARCH_SYSTEM32);
        Validate_t v = m ? (Validate_t)GetProcAddress(m, "ValidateVertexShader") : NULL;
        if (v) {
            char *err = NULL;
            HRESULT hr = v((const DWORD *)g_ours, NULL, NULL, TRUE, &err);
            T(SUCCEEDED(hr), "d3d8.dll ValidateVertexShader: %08lX %s", (unsigned long)hr, err ? err : "");
            err = NULL, t[0] = 0xFFFE0101, t[1] = 5, t[2] = 0x800F0001, t[3] = 0xA0E40050, t[4] = 0xA0E40051, t[5] = 1, t[6] = 0xC00F0000, t[7] = 0x80E40001, t[8] = 0xFFFF;
            T(FAILED(v((const DWORD *)t, NULL, NULL, TRUE, &err)), "the checker does refuse a wrong shader (two constants in one instruction)");
        } else printf("note: no ValidateVertexShader in the system's d3d8.dll\n");
    }
    for (lv = 0; lv < DS_PITCH; ++lv)  // (Pitch Black has its own program: TestPrograms)
        for (k = 0; k < 4000; ++k) {
            static float c[96][4];
            float in[3][4], part[16] = { 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1 }, w[16], p[3], q[3], m, f;
            const float an = Rnd(-3, 3);
            DsLamp l[DS_LAMPS];
            DsStats st = { Rnd(0, .5f), 0, 0 };
            int pick[DS_LAMPS] = { 0, 1, 2, 3, 4, 5, 6, 7 }, cnt = rand() % (DS_LAMPS + 1), j, h;
            DsLook look = lv ? DsMix(&kDsLook[lv], &kDsLook[rand() % DS_PITCH], (rand() & 1) ? 0 : Rnd(0, 1)) : kDsLook[0];
            VsOut a, z;
            memset(w, 0, sizeof w), memset(c, 0, sizeof c);
            w[0] = w[10] = cosf(an), w[2] = -sinf(an), w[8] = sinf(an), w[5] = 1, w[12] = Rnd(-900, 900), w[13] = Rnd(-900, 900), w[14] = Rnd(-900, 900);  // (w[15] 0, as the game leaves it)
            part[12] = Rnd(-50, 50), part[14] = Rnd(-50, 50);
            st.hi = st.lo + Rnd(.0f, .6f), st.flat = rand() % 9 ? st.hi - st.lo < DS_FLAT : DS_SHINES;
            for (j = 0; j < 7 * 4; ++j) c[4 + j / 4][j & 3] = Rnd(-2, 2);  // the game's constants: anything
            c[0][3] = 0, c[1][3] = 1;
            for (j = 0; j < 3; ++j) for (h = 0; h < 4; ++h) in[j][h] = j ? (float)(rand() % 256) / 255.0f : Rnd(-1000, 1000);
            in[0][3] = 1;
            for (j = 0; j < 3; ++j) p[j] = in[0][j] + part[12 + j];
            for (j = 0; j < 3; ++j) q[j] = p[0] * w[j] + p[1] * w[4 + j] + p[2] * w[8 + j] + w[12 + j];
            for (j = 0; j < cnt; ++j) {
                for (h = 0; h < 3; ++h) l[j].p[h] = q[h] + Rnd(-500, 500);
                l[j].r = Rnd(100, 1500), l[j].s = Rnd(0, 1), l[j].own = rand() & 1;
            }
            DsConsts((float(*)[4])c[DS_C0], part, w, &look, &st, l, pick, cnt);
            VsRun(g_game, c, in, &a), VsRun(g_ours, c, in, &z);
            T(!a.bad && !z.bad && a.ops == 11 && z.ops == g_ops, "runs (%d %d; %d %d)", a.bad, z.bad, a.ops, z.ops);
            T(!memcmp(a.pos, z.pos, 16) && !memcmp(a.fog, z.fog, 4) && !memcmp(a.t0, z.t0, 16), "place, fog and texture place are the game's to the bit");
            m = DsMax3(in[1][0], in[1][1], in[1][2]), f = DsAt(&look, &st, l, cnt, q, m);
            for (h = 0; h < 3; ++h) T(fabsf(z.d0[h] - in[1][h] * f) < 1.0f / 1024, "level %d: the shader is the rule: %f, should be %f", lv, z.d0[h], in[1][h] * f);
            T(z.d0[3] == in[1][3], "alpha is the game's");
            if (!lv) T(!memcmp(a.d0, z.d0, 16), "Off's numbers: the game's colour to the bit");
        }
}
static int NotBlack(const unsigned char *model, int *verts);
static int g_notBlack, g_verts;
// every model of a data file: the magic at a 16-byte step with a sane head
static void Rooms(const char *dir, int print, int *files, int *models, int *flat, int *broken)
{
    WIN32_FIND_DATAA fd;
    char pat[MAX_PATH];
    HANDLE h;
    snprintf(pat, sizeof pat, "%s\\*.bin", dir);
    if ((h = FindFirstFileA(pat, &fd)) == INVALID_HANDLE_VALUE) return;
    do {
        char f[MAX_PATH];
        unsigned len, o, k = 0;
        unsigned char *d;
        snprintf(f, sizeof f, "%s\\%s", dir, fd.cFileName);
        if (!(d = Load(f, &len))) continue;
        ++*files;
        for (o = 0; o + 0x40 < len; o += 4) {
            static DsHist q;
            DsStats s;
            if (*(unsigned *)(d + o) != DS_MAGIC || DsI(d + o + 4) != 3 || (unsigned)DsI(d + o + 8) >= len - o || (unsigned)DsI(d + o + 0xC) >= len - o) continue;
            memset(&q, 0, sizeof q);
            __try {
                DsScan(d + o, &q);
            } __except (EXCEPTION_EXECUTE_HANDLER) {
                ++q.bad;
            }
            s = DsStatsOf(&q);
            ++*models, *flat += s.flat, *broken += q.bad != 0;
            if (!print && !q.bad) g_notBlack += NotBlack(d + o, &g_verts);  // v3.91 PITCH
            if (print) printf("%s\t%u\t%d\t%d\t%.4f\t%.4f\t%d\t%d\n", fd.cFileName, k, q.parts, q.tris, s.lo, s.hi, s.flat, q.bad);
            ++k;
        }
        free(d);
    } while (FindNextFileA(h, &fd));
    FindClose(h);
}
// IN: int level (+ 256 x the room of Room 302), float lo, hi, int flat, int nLamps, lamps (p[3], r, s, int own), int nParts { float box[6], int nv, nv x { float pos[3], rgb[3] } }  OUT: nv x rgb
// round 2: the twenty shaders of the parts the game lights itself, with the rule at their end
static void TestLit(const unsigned char *exe)
{
    int dir, pt, kind, k, seen = 0, slot, most = 0;
    unsigned used = 0, bad_[] = { 0x20001000, 0x20000006, 0x20000104, 0x20000354, 0x30000004, 0x20000003, 0x10000004 };
    HMODULE m = LoadLibraryExA("d3d8.dll", NULL, LOAD_LIBRARY_SEARCH_SYSTEM32);
    Validate_t val = m ? (Validate_t)GetProcAddress(m, "ValidateVertexShader") : NULL;
    for (k = 0; k < 7; ++k) T(DsLitEntry(bad_[k], &slot) < 0, "%08X is not one of them", bad_[k]);
    for (dir = 0; dir < 4; dir += 3) for (pt = 0; pt < 5; ++pt) for (kind = 4; kind < 6; ++kind) {
        const unsigned id = (((unsigned)dir | 0x200000u) << 4 | (unsigned)pt) << 4 | (unsigned)kind;
        const int e = DsLitEntry(id, &slot);
        const unsigned *src = (const unsigned *)At(exe, *(const unsigned *)At(exe, 0x5EAFD0 + 16 * (unsigned)e + 8));
        static unsigned ours[DS_SHADER_MAX];
        int ops = 0;
        T(e == 1 + (int)((id & 15) + 2 * (3 * ((id >> 4 & 15) + 5 * (id >> 8 & 15)))) && slot >= 0 && slot < DS_LIT_N && !(used >> slot & 1), "its entry and a place of its own");
        used |= 1u << slot, ++seen;
        T(DsBuild(src, 512, ours, &ops) > 0 && ops <= 128, "entry %d is built: %d", e, ops);
        if (ops > most) most = ops;
        if (val) { char *err = NULL; const HRESULT hr = val((const DWORD *)ours, NULL, NULL, TRUE, &err); T(SUCCEEDED(hr), "the checker takes entry %d: %s", e, err ? err : ""); }
        for (k = 0; k < 400; ++k) {
            static float c[96][4];
            float in[4][4], q[3], m_, f;
            DsLamp l[DS_LAMPS];
            DsStats st = { Rnd(0, .5f), 0, 0 };
            int pick[DS_LAMPS] = { 0, 1, 2, 3, 4, 5, 6, 7 }, cnt = rand() % (DS_LAMPS + 1), j, h;
            const DsLook *look = &kDsLook[k % DS_PITCH];
            VsOut a, z;
            st.hi = st.lo + Rnd(.0f, .6f), st.flat = st.hi - st.lo < DS_FLAT;
            for (j = 0; j < 31 * 4; ++j) c[j / 4][j & 3] = Rnd(0, 1);
            for (j = 0; j < 4; ++j) c[0][j] = 0, c[1][j] = 1;
            for (j = 0; j < 4; ++j) for (h = 0; h < 4; ++h) in[j][h] = j == 1 || j == 2 ? (float)(rand() % 256) / 255.0f : j ? Rnd(-1, 1) : Rnd(-1000, 1000);
            in[0][3] = 1, memcpy(q, in[0], 12);
            for (j = 0; j < cnt; ++j) { for (h = 0; h < 3; ++h) l[j].p[h] = q[h] + Rnd(-500, 500); l[j].r = Rnd(100, 1500), l[j].s = Rnd(0, 1), l[j].own = rand() & 1; }
            DsConsts((float(*)[4])c[DS_C0], NULL, NULL, look, &st, l, pick, cnt);
            VsRun(src, c, in, &a), VsRun(ours, c, in, &z);
            T(!a.bad && !z.bad && !memcmp(a.pos, z.pos, 16) && !memcmp(a.fog, z.fog, 4) && !memcmp(a.t0, z.t0, 16) && a.d0[3] == z.d0[3], "entry %d: place, fog, texture place, alpha the game's (%d %d)", e, a.bad, z.bad);
            m_ = DsMax3(in[1][0], in[1][1], in[1][2]), f = DsAt(look, &st, l, cnt, q, m_);
            for (h = 0; h < 3; ++h) T(fabsf(z.d0[h] - a.d0[h] * f) < 1.0f / 512, "entry %d: what the game lit x the rule: %f, should be %f", e, z.d0[h], a.d0[h] * f);
            if (k % DS_PITCH == 0) T(!memcmp(a.d0, z.d0, 16), "Off's numbers: the game's colour to the bit");
        }
    }
    T(seen == 20, "twenty");
    printf("  the lit shaders: at most %d instructions\n", most);
}
// round 2: Room 302's windows, the street outside, the player's own light, what a prop's paint counts for
static void TestHome(void)
{
    const DsHome *h = DsHomeOf(1, 1), *b = DsHomeOf(0x0A, 2);
    const float street0[3] = { 160, -480, -2551 }, street1[3] = { 1303, -7, -896 }, frame0[3] = { 551, -426, -926 }, frame1[3] = { 987, -140, -900 };
    const float next0[3] = { 1296, -453, -509 }, next1[3] = { 2054, -34, 589 }, look0[3] = { -500, -1900, -500 }, look1[3] = { 500, -1400, 500 }, white[3] = { .89f, .67f, .54f }, p[3] = { 1, 2, 3 };
    const DsStats flat = { .75f, .90f, 1 }, dark = { .25f, .60f, 0 };
    DsStats s;
    DsLamp w, o;
    int lv, i;
    T(h && b && h->room == 1 && b->room == 2 && !DsHomeOf(1, 3) && !DsHomeOf(5, 1), "the living room and the bedroom of Room 302, nowhere else");
    T(DsOutside(h, street0, street1) && DsOutside(h, next0, next1) && DsOutside(h, look0, look1) && !DsOutside(h, frame0, frame1) && !DsOutside(h, h->mn, h->mx) && !DsOutside(NULL, street0, street1), "what is seen through a window, and what is not");
    for (i = 0; i < 4; ++i) {
        const DsHome *q = i < 2 ? h : b;
        const float wall[3] = { q->mn[0] < -600 ? 331.0f : q->mn[0], q->win[i & 1][1], q->win[i & 1][2] }, floor_[3] = { q->win[i & 1][0], 0, q->win[i & 1][2] };
        T(DsFromWindow(q, i & 1, &w) && !w.own && w.r == 300, "a window");
        T(DsPool(&w, wall) == 0 && DsPool(&w, floor_) > .2f, "window %d: nothing behind the inner wall (%f), light on the floor below (%f)", i, DsPool(&w, wall), DsPool(&w, floor_));
        for (lv = 1; lv < DS_N; ++lv) T(fabsf(DsAt(&kDsLook[lv], &flat, &w, 1, w.p, .9f) - kDsLook[lv].k) < 1e-6f, "at the window: the lamps' share");
    }
    s = flat, s.flat = DS_SHINES;
    for (lv = 1; lv < DS_N; ++lv) T(DsAt(&kDsLook[lv], &s, NULL, 0, p, 0) == kDsLook[lv].k || fabsf(DsAt(&kDsLook[lv], &s, NULL, 0, p, 0) - kDsLook[lv].k) < 1e-6f, "the street shines with the lamps' share");
    s = DsOfPart(&flat, 0, 0, .75f, 1.0f);
    T(s.flat == 1 && DsCurve(&s, 1.0f) == 0, "a bright prop in a flat room is no lamp");
    s = DsOfPart(&dark, 0, 0, .1f, .5f); T(!s.flat && s.lo == .25f && s.hi == .60f, "in a room with baked light it follows the room's curve");
    s = DsOfPart(&dark, 0, 1, .7f, .7f); T(s.flat == 1, "... a flat one the pools");
    T(DsFromOwn(p, white, 1000, &o) && o.own && o.s == 1 && o.r == DS_CANDLE_R, "a burning Torch: the player's own, as large as a fresh candle's pool");
    T(DsFromOwn(p, white, 400, &o) && fabsf(o.r - 400 * DS_REACH) < .01f, "the stun gun's zap: smaller");
    for (lv = 1; lv < DS_N; ++lv) T(DsAt(&kDsLook[lv], &dark, &o, 1, p, 0) == 1.0f, "full light round the player's own at every step, in a room with baked light too");
    {   // a shade 100 units from its lamp keeps the lamps' share
        const float l3[3] = { 0, 0, 0 }, sh[3] = { 100, 0, 0 }, one[3] = { 1, 1, 1 };
        T(DsFromLight(l3, one, 340, &o) && DsPool(&o, sh) > .97f, "a lampshade by its lamp: %f", DsPool(&o, sh));
    }
}
// v3.91 PITCH: one vertex through one of our programs. src: the game's shader, code: ours of that kind. Returns what the game made of it in *a
static void Through(int kind, const unsigned *src, const unsigned *code, float c[96][4], float in[4][4], const DsLook *l, const DsStats *s, const DsLamp *lamp, int n, const DsCarry *k, VsOut *a, VsOut *z)
{
    static float r[DS_PN][4];
    static const int kPick[DS_LAMPS] = { 0, 1, 2, 3, 4, 5, 6, 7 };
    int i, j;
    for (i = DS_P0; i < 94; ++i) for (j = 0; j < 4; ++j) c[i][j] = 1e9f;  // (a row we do not upload would show)
    DsConstsK(kind, r, NULL, NULL, l, s, lamp, kPick, n, k);
    memcpy(c[kDsFirst[kind]], r[kDsFirst[kind] - DS_P0], 16 * (size_t)kDsRows[kind]);
    VsRun(src, c, in, a), VsRun(code, c, in, z);
}
#define SRC_N 21
static const unsigned *g_src[SRC_N];
static unsigned g_prog[DS_K_N][SRC_N][DS_SHADER_MAX];
static void MadeUp(float c[96][4], float in[4][4], DsStats *st, DsLamp *l, int *cnt, DsCarry *k)  // a random vertex among random lights, the own ones with colours
{
    int j, h;
    memset(c, 0, 96 * 16), memset(l, 0, sizeof(DsLamp) * DS_LAMPS);
    for (j = 0; j < 31 * 4; ++j) c[j / 4][j & 3] = Rnd(0, 1);
    for (j = 0; j < 4; ++j) c[0][j] = 0, c[1][j] = 1;
    for (j = 0; j < 4; ++j) for (h = 0; h < 4; ++h) in[j][h] = j == 1 || j == 2 ? (float)(rand() % 256) / 255.0f : j ? Rnd(-1, 1) : Rnd(-1000, 1000);
    in[0][3] = 1;
    st->lo = Rnd(0, .5f), st->hi = st->lo + Rnd(0, .6f), st->flat = st->hi - st->lo < DS_FLAT;
    *cnt = rand() % (DS_LAMPS + 1);
    for (j = 0; j < *cnt; ++j) {
        for (h = 0; h < 3; ++h) l[j].p[h] = in[0][h] + Rnd(-400, 400), l[j].rgb[h] = Rnd(0, 1);
        l[j].r = Rnd(100, 1200), l[j].s = Rnd(.05f, 1), l[j].own = rand() & 1;
    }
    memset(k, 0, sizeof *k), k->on = rand() % 4 != 0, k->r = rand() & 1 ? 450.0f : 700.0f;
    for (h = 0; h < 3; ++h) k->p[h] = in[0][h] + Rnd(-400, 400), k->rgb[h] = Rnd(0, 1);
}
static void TestPrograms(const unsigned char *exe)
{
    HMODULE m = LoadLibraryExA("d3d8.dll", NULL, LOAD_LIBRARY_SEARCH_SYSTEM32);
    Validate_t val = m ? (Validate_t)GetProcAddress(m, "ValidateVertexShader") : NULL;
    static float c[96][4];
    float in[4][4];
    unsigned tok = 2166136261u;
    int most[DS_K_N] = { 0 }, i, k, t, h, lv;
    DsStats st;
    DsLamp l[DS_LAMPS];
    DsCarry cy;
    VsOut a, z, y;
    g_src[0] = (const unsigned *)At(exe, 0x5D5968);
    for (i = 0; i < DS_LIT_N; ++i) {
        int slot, e = DsLitEntry(0x20000004u | (i / 10 * 3u) << 8 | (i % 10 / 2u) << 4 | (i & 1u), &slot);
        T(slot == i, "slot %d", i); g_src[1 + i] = (const unsigned *)At(exe, *(const unsigned *)At(exe, 0x5EAFD0 + 16 * (unsigned)e + 8));
    }
    for (i = 0; i < SRC_N; ++i) {
        tok = B3Tokens(tok, g_src[i]);
        for (k = 0; k < DS_K_N; ++k) {
            int ops = 0;
            char *err = NULL;
            T(DsBuildK(k, g_src[i], 512, g_prog[k][i], &ops) > 0 && ops <= 128, "shader %d, program %d: %d instructions", i, k, ops);
            if (ops > most[k]) most[k] = ops;
            if (val) { const HRESULT hr = val((const DWORD *)g_prog[k][i], NULL, NULL, TRUE, &err); T(SUCCEEDED(hr), "the checker takes shader %d, program %d: %s", i, k, err ? err : ""); }
        }
    }
    // Off .. Ultra without a carried light: what goes to the device is what the user has seen, to the bit
    T(tok == B3_TOKENS, "the 21 shaders: %08X", tok);
    T((tok = B3Consts()) == B3_CONSTS, "the constants: %08X", tok);
    for (i = 0; i < SRC_N; ++i)
        for (t = 0; t < 600; ++t) {
            const DsLook look = t % 3 ? kDsLook[t % 6 * DS_WAS] : DsMix(&kDsLook[rand() % 6 * DS_WAS], &kDsLook[rand() % 6 * DS_WAS], Rnd(0, 1));  // (v4.7.0 BARS: the six steps of before: the same hash)
            const DsCarry none = { 0 };
            float o[3];
            int cnt, kind;
            MadeUp(c, in, &st, l, &cnt, &cy);
            kind = DsKind(&look, &cy, NULL, NULL);
            T(kind == (look.pitch > 0 ? DS_K_PITCH : cy.on ? DS_K_CARRY : DS_K_ROOM), "the program for it: %d", kind);
            Through(kind, g_src[i], g_prog[kind][i], c, in, &look, &st, l, cnt, &cy, &a, &z);
            T(!a.bad && !z.bad && !memcmp(a.pos, z.pos, 16) && !memcmp(a.fog, z.fog, 4) && !memcmp(a.t0, z.t0, 16) && a.d0[3] == z.d0[3], "shader %d, program %d: place, fog, texture place, alpha the game's (%d)", i, kind, z.bad);
            DsLit(&look, &st, l, cnt, &cy, in[0], a.d0, in[1], o);
            for (h = 0; h < 3; ++h) T(fabsf(z.d0[h] - o[h]) < 1.0f / 512, "shader %d, program %d: the rule: %f, should be %f", i, kind, z.d0[h], o[h]);
            if (kind == DS_K_CARRY) {  // the carried light only adds: without it the b3 program's colour to the bit, with it never darker
                Through(DS_K_ROOM, g_src[i], g_prog[DS_K_ROOM][i], c, in, &look, &st, l, cnt, &cy, &a, &y);
                for (h = 0; h < 3; ++h) T(z.d0[h] >= y.d0[h], "never darker");
                Through(DS_K_CARRY, g_src[i], g_prog[DS_K_CARRY][i], c, in, &look, &st, l, cnt, &none, &a, &z);
                T(!memcmp(z.d0, y.d0, 16), "the same eight pools: without a carried light the same bits");
            }
            if (kind == DS_K_PITCH && look.pitch == 1.0f) {  // black but for the player's own, whatever is baked there
                for (h = 0; h < cnt; ++h) l[h].own = 0;
                Through(kind, g_src[i], g_prog[kind][i], c, in, &look, &st, l, cnt, &none, &a, &z);
                T(z.d0[0] == 0 && z.d0[1] == 0 && z.d0[2] == 0, "no light of the player's own: exactly black (%g %g %g)", z.d0[0], z.d0[1], z.d0[2]);
            }
        }
    // no jump on the way: every step to and from Pitch Black, in 1000 steps, among candles, a Torch, lamps and a carried light
    for (t = 0; t < 60; ++t)
        for (lv = 0; lv < DS_PITCH; ++lv) {
            const int i2 = rand() % SRC_N, back = t & 1;
            float last[3] = { 0 }, worst = 0;
            int cnt, seen = 0;
            MadeUp(c, in, &st, l, &cnt, &cy);
            for (k = 0; k <= 1000; ++k) {
                const DsLook look = DsMix(&kDsLook[back ? DS_PITCH : lv], &kDsLook[back ? lv : DS_PITCH], (float)k / 1000);
                const int kind = DsKind(&look, &cy, NULL, NULL);
                Through(kind, g_src[i2], g_prog[kind][i2], c, in, &look, &st, l, cnt, &cy, &a, &z), seen |= 1 << kind;
                for (h = 0; k && h < 3; ++h) if (fabsf(z.d0[h] - last[h]) > worst) worst = fabsf(z.d0[h] - last[h]);
                memcpy(last, z.d0, 12);
            }
            T(seen == (1 << DS_K_PITCH | 1 << (cy.on ? DS_K_CARRY : DS_K_ROOM)), "both programs take part");
            T(worst < .008f, "step %d %s Pitch Black: at most %f in a thousandth of the way", lv, back ? "from" : "to", worst);
        }
    {   // colours: a candle and the Torch side by side keep their hue; nonsense is no light
        const float p[3] = { 0, 0, 0 }, src[3] = { .5f, .4f, .3f }, torch[3] = { .89f, .67f, .54f }, hot[3] = { 4, 2, 1 };
        float o[3];
        const DsStats flat = { .5f, .5f, 1 };
        DsFromCandle(p, 0, &l[0]), DsFromCandle(p, 0, &l[1]), DsFromOwn(p, torch, 1000, &l[2]);
        DsLit(&kDsLook[DS_PITCH], &flat, l, 2, NULL, p, src, src, o);
        T(!memcmp(o, kDsCandleRgb, 12), "two candles: a candle's colour, not white (%f %f %f)", o[0], o[1], o[2]);
        DsLit(&kDsLook[DS_PITCH], &flat, l, 3, NULL, p, src, src, o);
        T(fabsf(o[0] - .89f) < 1e-6f && fabsf(o[2] - .54f) < 1e-6f, "with the Torch: the Torch's");
        T(DsFromOwn(p, hot, 1000, &l[3]) && l[3].rgb[0] == 1 && l[3].rgb[1] == .5f && l[3].rgb[2] == .25f, "a light brighter than 1 keeps its hue");
        memset(&cy, 0, sizeof cy), cy.on = 1, cy.r = 450, cy.rgb[0] = 1; T(DsCarryOk(&cy) && DsCarryPool(&cy, p) == 1, "a carried light");
        cy.r = 0; T(!DsCarryOk(&cy), "no reach"); cy.r = 450, cy.p[1] = (float)HUGE_VAL; T(!DsCarryOk(&cy), "no place"); cy.p[1] = 0, cy.rgb[2] = -1; T(!DsCarryOk(&cy), "no colour");
        cy.rgb[2] = 0, cy.on = 0; T(!DsCarryOk(&cy) && DsKind(&kDsLook[DS_ULTRA], &cy, NULL, NULL) == DS_K_ROOM, "off");
        {
            const float mn[3] = { 440, -10, -10 }, mx[3] = { 900, 10, 10 }, mn2[3] = { 451, -10, -10 };
            cy.on = 1; T(DsKind(&kDsLook[DS_LOW], &cy, mn, mx) == DS_K_CARRY && DsKind(&kDsLook[DS_LOW], &cy, mn2, mx) == DS_K_ROOM, "only the parts it reaches");
        }
    }
    {   // the rows c72, c73, c92, c93: the exe's calls of SetVertexShaderConstant (`call [reg + 0x13C]`); the one that reaches them is the bones' loop
        const unsigned char *text = At(exe, 0x401000);
        int calls = 0, high = 0;
        for (i = 0; i < 0x1B5000; ++i)
            if (text[i] == 0xFF && text[i + 1] >= 0x90 && text[i + 1] <= 0x97 && *(const unsigned *)(text + i + 2) == 0x13C) {
                const unsigned char *b = text + i;
                ++calls;  // the register's number: `push imm8; push eax (the device)` right before the call; the others count in a register from 0x15 / 0x17
                if (b[-1] == 0x50 && b[-3] == 0x6A && b[-2] >= 72 && b[-2] <= 93) ++high;
            }
        T(calls == 35 && !high, "35 calls, none of them names c72 .. c93: %d, %d", calls, high);
        T(!memcmp(At(exe, 0x428e5b), "\xBF\x22\x00\x00\x00", 5) && !memcmp(At(exe, 0x428e91), "\x83\xC7\x03\x83\xFF\x5E", 6), "the bones: three rows each from c34, the last ends at c93");
    }
    printf("  the programs: at most %d, %d and %d instructions\n", most[0], most[1], most[2]);
}
// v3.91 PITCH: every vertex of a model at Pitch Black, through the unlit program with no light of the player's own: exactly black. Returns the vertices that are not
static int NotBlack(const unsigned char *model, int *verts)
{
    static float c[96][4];
    int li, left, wrong = 0, i;
    for (li = 0; li < 2; ++li) {
        const int o = DsI(model + 8 + 4 * li);
        const unsigned char *p = o ? model + o + DsI(model + o + 4) : NULL;
        for (left = o ? DsI(model + o) : 0; left > 0 && left < 8192; --left, p += DsI(p)) {
            DsMesh m;
            const DsStats st = { .2f, .6f, 0 };
            if (DsMeshOf(p, &m))
                for (i = 0; i < m.nv; ++i) {
                    const unsigned char *v = m.vtx + 24 * i;
                    float in[4][4] = { { DsF(v), DsF(v + 4), DsF(v + 8), 1 }, { v[14] / 255.0f, v[13] / 255.0f, v[12] / 255.0f, v[15] / 255.0f }, { 0 }, { 0 } };
                    VsOut z;
                    if (!i) { static float r[DS_PN][4]; DsConstsK(DS_K_PITCH, r, NULL, NULL, &kDsLook[DS_PITCH], &st, NULL, NULL, 0, NULL), memcpy(c[DS_P0], r, sizeof r); }
                    VsRun(g_prog[DS_K_PITCH][0], c, in, &z), ++*verts;
                    wrong += z.bad || z.d0[0] != 0 || z.d0[1] != 0 || z.d0[2] != 0 || z.d0[3] != in[1][3];
                }
            if (!DsI(p)) break;
        }
    }
    return wrong;
}
static int Shade(const char *in, const char *out)
{
    unsigned len;
    unsigned char *d = Load(in, &len), *p = d;
    FILE *o = fopen(out, "wb");
    static float c[96][4];
    DsLamp l[DS_LIST];
    DsStats st;
    int lv, nl, np, i, j, kind;
    DsCarry cy;  // v3.91 PITCH: after the lamps
    const DsHome *home;
    if (!d || !o) return 1;
    lv = DsI(p) & 255, home = DsHomeOf(1, DsI(p) >> 8), st.lo = DsF(p + 4), st.hi = DsF(p + 8), st.flat = DsI(p + 12), nl = DsI(p + 16), p += 20;
    memcpy(l, p, sizeof(DsLamp) * (size_t)nl), p += sizeof(DsLamp) * (size_t)nl, memcpy(&cy, p, sizeof cy), p += sizeof cy, np = DsI(p), p += 4;
    for (i = 0; i < np; ++i) {
        const float *b = (const float *)p;
        const int nv = DsI(p + 24);
        int pick[DS_LAMPS], k = (kind = DsKind(&kDsLook[lv], &cy, b, b + 3), DsPick(l, nl, b, b + 3, st.flat && kind != DS_K_PITCH, pick));
        DsStats ps = st;
        if (home && DsOutside(home, b, b + 3)) ps.flat = DS_SHINES;
        p += 28;
        { static float r[DS_PN][4]; DsConstsK(kind, r, NULL, NULL, &kDsLook[lv], &ps, l, pick, k, &cy), memcpy(c[kDsFirst[kind]], r[kDsFirst[kind] - DS_P0], 16 * (size_t)kDsRows[kind]); }
        for (j = 0; j < nv; ++j, p += 24) {
            float v[3][4] = { { DsF(p), DsF(p + 4), DsF(p + 8), 1 }, { DsF(p + 12), DsF(p + 16), DsF(p + 20), 1 }, { 0 } };
            VsOut z;
            VsRun(g_prog[kind][0], c, v, &z);
            fwrite(z.d0, 4, 3, o);
        }
    }
    fclose(o);
    return 0;
}
int main(int argc, char **argv)
{
    unsigned len;
    unsigned char *exe = Load(EXE, &len);
    int files = 0, models = 0, flat = 0, broken = 0;
    if (!exe) { printf("FAIL: the stock exe " EXE " is not there\n"); return 1; }
    if (argc > 1 && !strcmp(argv[1], "rooms")) { Rooms(argc > 2 ? argv[2] : DATA, 1, &files, &models, &flat, &broken); return 0; }
    if (argc > 3 && !strcmp(argv[1], "shade")) { g_game = (const unsigned *)At(exe, 0x5D5968), g_len = DsBuild(g_game, 512, g_ours, &g_ops); for (n = 0; n < DS_K_N; ++n) DsBuildK(n, g_game, 512, g_prog[n][0], NULL); return Shade(argv[2], argv[3]); }
    TestWords(), TestRule(), TestLamps(), TestShader(exe), TestLit(exe), TestHome(), TestPrograms(exe);
    Rooms(DATA, 0, &files, &models, &flat, &broken);
    if (files) T(g_verts > 100000 && !g_notBlack, "Pitch Black over all models: %d of %d vertices are not black", g_notBlack, g_verts); if (files) printf("  Pitch Black: %d vertices of all models, %d not black\n", g_verts, g_notBlack);
    if (files) T(models > 300 && broken == 0, "the game's data: %d files, %d models, %d not readable", files, models, broken);
    else printf("note: the game's data files are not there\n");
    printf("dark_sim_test: %d checks, %d failed (%d models of %d files, %d with flat light; the shader: %d instructions)\n", n, bad, models, files, flat, g_ops);
    return bad != 0;
}
