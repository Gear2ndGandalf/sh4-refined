// v3.61 FR361: native test of the round's frame-rate logic, test\build_fr361_test.cmd.
// 1. The lead-in across a cut (src\cutrate_sim.h CrLeadBlock / CrLeadK): synthetic track blocks laid out as the game's
//    stream (decomp include/cutscene.h); the pictures of a moving camera and actor at 120 / 180 across a cut, played
//    through the game's own blend (lerp / nlerp by t over the pair), with v3.59's hold and with the lead block.
// 2. The stairs height smoother (0x530C60: off = a x off + g x v a tick) with the table's a = 0.9^s and the new gain
//    g = 1 - 0.9^s (src\t60final_sim.h T60fValue), against 30 Hz, per second of real time; v3.60's g = 0.1 for the record.
// 3. The Typewriter's pace (src\subtype_sim.h SubTypeRate / SubCutLineDur): a third of the time on screen at the
//    latest, never slower than 14 a second, the same at every frame rate.
#include <stdio.h>
#include <string.h>
#include <math.h>
#include "../src/cutrate_sim.h"
#include "../src/t60final_sim.h"
#include "../src/subtype_sim.h"

static int g_fail, g_n;
#define CHECK(c, ...) do { ++g_n; if (!(c)) { ++g_fail; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

// ---------------------------------------------------------------- 1. the lead-in
// two objects: slot 0 the camera (rec 0), slot 1 an actor (rec 1); a block = {magic, frame, data}
enum { OFS_CAM = 16, OFS_ACT = 96, BLOCK = 256 };
enum { C_POS = 0, C_ROT = 16, C_FOV = 32, C_FLAG = 36 };                           // the camera's channels (from OFS_CAM)
enum { A_POS = 0, A_ROT = 16, A_KEY = 32, A_FLT = 40, A_SCL = 44 };                // the actor's channels (from OFS_ACT)
static unsigned char g_player[0xF0];
static unsigned char g_recs[2][8 + 8 * 8];
static int g_dummyObj;
static void PutChan(unsigned char *rec, int j, short type, short index, short ofs)
{
    short *c = (short *)(rec + 8 + j * 8);
    c[0] = type, c[1] = index, c[2] = ofs, c[3] = 0;
}
static void SetupPlayer(int version)
{
    short *r;
    memset(g_player, 0, sizeof g_player);
    memset(g_recs, 0, sizeof g_recs);
    *(void **)(g_player + 0) = &g_dummyObj;
    *(void **)(g_player + 8) = g_recs[0];
    *(void **)(g_player + 12) = &g_dummyObj;
    *(void **)(g_player + 20) = g_recs[1];
    r = (short *)g_recs[0];
    r[0] = 1, r[1] = OFS_CAM, r[2] = 4, r[3] = 8;
    // version 0 files: the camera kinds are stored 0x73 lower (0x81 as 0x0E, 0x80 as 0x0D ...), as the game shifts them
    PutChan(g_recs[0], 0, version < 1 ? 0x81 - 0x73 : 0x81, 0, C_POS);
    PutChan(g_recs[0], 1, version < 1 ? 0x80 - 0x73 : 0x80, 0, C_ROT);
    PutChan(g_recs[0], 2, version < 1 ? 0x82 - 0x73 : 0x82, 0, C_FOV);
    PutChan(g_recs[0], 3, version < 1 ? 0x88 - 0x73 : 0x88, 0, C_FLAG);
    r = (short *)g_recs[1];
    r[0] = 2, r[1] = OFS_ACT, r[2] = version < 1 ? 4 : 5, r[3] = 8;
    PutChan(g_recs[1], 0, 4, 0, A_POS);
    PutChan(g_recs[1], 1, 1, 0, A_ROT);
    PutChan(g_recs[1], 2, 8, 0, A_FLT);
    PutChan(g_recs[1], 3, 10, 0, A_SCL);
    if (version >= 1) PutChan(g_recs[1], 4, 13, 0, A_KEY);  // 16-bit keys only in version 1 files
}
static void QuatY(float deg, float *q)  // x y z w
{
    const float h = deg * 3.14159265f / 360.0f;
    q[0] = 0.0f, q[1] = sinf(h), q[2] = 0.0f, q[3] = cosf(h);
}
// frame f of a shot: the camera dollies 12 u a frame in x and pans 3 degrees a frame; the actor walks 8 u a frame and turns
// 4 degrees a frame; the view angle widens 0.2 % a frame; shot 1 is somewhere else entirely
static void MakeBlock(unsigned char *b, int f, int shot)
{
    float *cp = (float *)(b + OFS_CAM + C_POS), *cr = (float *)(b + OFS_CAM + C_ROT), *fov = (float *)(b + OFS_CAM + C_FOV);
    float *ap = (float *)(b + OFS_ACT + A_POS), *ar = (float *)(b + OFS_ACT + A_ROT), *fl = (float *)(b + OFS_ACT + A_FLT);
    float *sc = (float *)(b + OFS_ACT + A_SCL), q[4];
    short *key = (short *)(b + OFS_ACT + A_KEY);
    int i;
    memset(b, 0, BLOCK);
    ((short *)b)[0] = (short)0xABCD, ((short *)b)[1] = (short)f;
    cp[0] = (shot ? 5000.0f : 0.0f) + 12.0f * f, cp[1] = -300.0f, cp[2] = shot ? -2000.0f : 100.0f, cp[3] = 1.0f;
    QuatY((shot ? 120.0f : 0.0f) + 3.0f * f, cr);
    *fov = 0.7854f * (1.0f + 0.002f * f);
    *(short *)(b + OFS_CAM + C_FLAG) = (short)(shot ? 7 : 3);
    ap[0] = 8.0f * f, ap[1] = 0.0f, ap[2] = shot ? 900.0f : 50.0f, ap[3] = 1.0f;
    QuatY(4.0f * f, ar);
    *fl = 0.5f + 0.01f * f;
    sc[0] = sc[1] = sc[2] = 1.0f, sc[3] = 0.0f;
    QuatY(4.0f * f, q);
    for (i = 0; i < 4; ++i) key[i] = (short)(q[i] * 32768.0f > 32767.0f ? 32767 : q[i] * 32768.0f);
}
static void Lerp3(const float *a, const float *b, float t, float *o)
{
    int i;
    for (i = 0; i < 3; ++i) o[i] = a[i] + (b[i] - a[i]) * t;
}
static float AngleY(const float *q) { return 2.0f * atan2f(q[1], q[3]) * 57.29578f; }  // a pure y rotation's angle
static float AngleOff(float a, float b)  // the difference of two angles, modulo a turn (q and -q are one rotation)
{
    float d = fmodf(fabsf(a - b), 360.0f);
    return d > 180.0f ? 360.0f - d : d;
}
static void Nlerp(const float *a, const float *b, float t, float *o)
{
    int i;
    float n = 0.0f;
    for (i = 0; i < 4; ++i) o[i] = a[i] + (b[i] - a[i]) * t, n += o[i] * o[i];
    n = sqrtf(n);
    for (i = 0; i < 4; ++i) o[i] /= n;
}

static void TestLeadK(void)
{
    CHECK(CrLeadK(9, 10, 11) == 1.0f && CrLeadK(8, 10, 11) == 0.5f && CrLeadK(9, 10, 12) == 2.0f && CrLeadK(9, 10, 14) == 2.0f,
          "k = (next - cur) / (cur - prev), at most 2");
    CHECK(CrLeadK(10, 10, 11) == 0.0f && CrLeadK(11, 10, 12) == 0.0f && CrLeadK(4, 10, 11) == 0.0f && CrLeadK(9, 10, 10) == 0.0f,
          "no lead: the same frame, out of order, too far back, no next frame");
}

static void TestLeadChannels(int version)
{
    unsigned char prev[BLOCK], cur[BLOCK], out[BLOCK];
    CrLead st;
    const float *o;
    int moved;
    SetupPlayer(version);
    MakeBlock(prev, 209, 0);
    MakeBlock(cur, 210, 0);
    moved = CrLeadBlock(g_player, prev, cur, out, BLOCK, version, 1.0f, &st);
    CHECK(moved == (version >= 1 ? 7 : 6) && st.held == 0, "v%d: every motion channel led (%d moved, %d held)", version, st.moved, st.held);
    o = (const float *)(out + OFS_CAM + C_POS);
    CHECK(fabsf(o[0] - 12.0f * 211) < 1e-3f && fabsf(o[1] + 300.0f) < 1e-3f && o[3] == 1.0f, "v%d: the camera's lead = its frame 211 (%.3f)", version, o[0]);
    CHECK(AngleOff(AngleY((const float *)(out + OFS_CAM + C_ROT)), 3.0f * 211) < 0.02f, "v%d: the camera's pan led to 633 deg (%.3f)", version,
          AngleY((const float *)(out + OFS_CAM + C_ROT)));
    CHECK(fabsf(*(const float *)(out + OFS_CAM + C_FOV) - 0.7854f * (1.0f + 0.002f * 211)) < 1e-5f, "v%d: the view angle led", version);
    CHECK(*(const short *)(out + OFS_CAM + C_FLAG) == 3, "v%d: a flag channel stays cur's", version);
    o = (const float *)(out + OFS_ACT + A_POS);
    CHECK(fabsf(o[0] - 8.0f * 211) < 1e-3f, "v%d: the actor's walk led", version);
    CHECK(AngleOff(AngleY((const float *)(out + OFS_ACT + A_ROT)), 4.0f * 211) < 0.02f, "v%d: the actor's turn led", version);
    CHECK(*(const float *)(out + OFS_ACT + A_FLT) == *(const float *)(cur + OFS_ACT + A_FLT), "v%d: a plain float stays cur's (mouths, lights)", version);
    if (version >= 1) {
        const short *k = (const short *)(out + OFS_ACT + A_KEY);
        float q[4];
        int i;
        for (i = 0; i < 4; ++i) q[i] = k[i] / 32768.0f;
        CHECK(AngleOff(AngleY(q), 4.0f * 211) < 0.05f, "v1: the 16-bit key rotation led (%.3f)", AngleY(q));
    }
    // a channel that itself jumped from prev to cur (a second cut, a bone put elsewhere) is held: cur's bytes
    MakeBlock(prev, 209, 1);
    moved = CrLeadBlock(g_player, prev, cur, out, BLOCK, version, 1.0f, &st);
    CHECK(!memcmp(out + OFS_CAM, cur + OFS_CAM, 32) && st.held >= 3, "v%d: a camera that jumped from prev to cur is held (%d held)", version, st.held);
    CHECK(fabsf(((const float *)(out + OFS_ACT + A_POS))[2] - 50.0f) < 1e-3f && ((const float *)(out + OFS_ACT + A_POS))[0] == 8.0f * 210,
          "v%d: an actor put 850 u away from prev is held", version);
    // no motion at all: nothing to lead (the caller holds as v3.59: the same picture)
    MakeBlock(prev, 209, 0);
    memcpy(prev + 4, cur + 4, BLOCK - 4);
    moved = CrLeadBlock(g_player, prev, cur, out, BLOCK, version, 1.0f, &st);
    CHECK(!memcmp(out, cur, BLOCK), "v%d: still channels lead to themselves", version);
    // bounds: a channel past the block's size is left out; a bad size or k does nothing
    CHECK(CrLeadBlock(g_player, prev, cur, out, 4, version, 1.0f, &st) == 0 && CrLeadBlock(g_player, prev, cur, out, BLOCK, version, 0.0f, &st) == 0,
          "v%d: a bad size or k leads nothing", version);
    MakeBlock(prev, 209, 0);
    moved = CrLeadBlock(g_player, prev, cur, out, OFS_ACT + 8, version, 1.0f, &st);
    CHECK(moved == 3 && !memcmp(out + OFS_ACT, cur + OFS_ACT, 8), "v%d: channels past the size are left out (%d moved)", version, moved);
}

// The pictures at `rate` from stream frame 207 to 212 with a cut at 210 -> 211 (shot 0 up to 210, shot 1 from 211), as
// the game shows them: the pair (cur, next) blended by t; at the cut pair v3.59 holds (t = 0), v3.61 blends cur -> lead.
// Returns the largest and the smallest step of the camera's x between two pictures inside shot 0 (frames 207 .. 211).
static void Pictures(int rate, int lead, float *minStep, float *maxStep)
{
    unsigned char blocks[8][BLOCK], leadB[BLOCK];
    const int per = rate / 30;
    float lastX = 0.0f, mn = 1e9f, mx = 0.0f;
    int f, k, first = 1;
    SetupPlayer(1);
    for (f = 206; f <= 212; ++f) MakeBlock(blocks[f - 206], f, f >= 211);
    for (f = 207; f < 211; ++f) {
        const unsigned char *cur = blocks[f - 206], *next = blocks[f - 205], *two = next;
        const int cut = f == 210;
        if (cut && lead) {
            CrLeadBlock(g_player, blocks[f - 207], cur, leadB, BLOCK, 1, CrLeadK(f - 1, f, f + 1), NULL);
            two = leadB;
        }
        for (k = 0; k < per; ++k) {
            const float t = cut && !lead ? 0.0f : (float)k / (float)per;
            float x[3];
            Lerp3((const float *)(cur + OFS_CAM + C_POS), (const float *)(two + OFS_CAM + C_POS), t, x);
            if (!first) {
                const float d = x[0] - lastX;
                if (d < mn) mn = d;
                if (d > mx) mx = d;
            }
            first = 0;
            lastX = x[0];
        }
    }
    *minStep = mn, *maxStep = mx;
}
static void TestLeadPictures(void)
{
    static const int kRates[] = { 60, 120, 180 };
    int i;
    for (i = 0; i < 3; ++i) {
        float mn, mx;
        const float even = 12.0f * 30.0f / (float)kRates[i];
        Pictures(kRates[i], 0, &mn, &mx);
        CHECK(mn == 0.0f, "v3.59 at %d: the shot stops before the cut (smallest step %.2f u)", kRates[i], mn);
        Pictures(kRates[i], 1, &mn, &mx);
        CHECK(fabsf(mn - even) < 1e-3f && fabsf(mx - even) < 1e-3f, "v3.61 at %d: even steps of %.2f u up to the cut (%.3f .. %.3f)",
              kRates[i], even, mn, mx);
    }
    {   // the turn through the game's spherical blend: the angle moves evenly too
        unsigned char p[BLOCK], c[BLOCK], l[BLOCK];
        float q[4], a0, a1;
        SetupPlayer(1);
        MakeBlock(p, 209, 0);
        MakeBlock(c, 210, 0);
        CrLeadBlock(g_player, p, c, l, BLOCK, 1, 1.0f, NULL);
        Nlerp((const float *)(c + OFS_CAM + C_ROT), (const float *)(l + OFS_CAM + C_ROT), 0.25f, q);
        a0 = AngleY(q);
        Nlerp((const float *)(c + OFS_CAM + C_ROT), (const float *)(l + OFS_CAM + C_ROT), 0.5f, q);
        a1 = AngleY(q);
        CHECK(AngleOff(a0, 630.0f + 0.75f) < 0.02f && AngleOff(a1, 630.0f + 1.5f) < 0.02f, "the pan carries on at 3 deg a frame (%.3f %.3f)", a0, a1);
    }
}

// ---------------------------------------------------------------- 2. the stairs height smoother
static const float kRetain[3] = { 0.948683298f, 0.974003746f, 0.982593194f };  // the table's row 0x530CA2 (fps_tail_table.h)
// off after `secs` of a held level v at `rate`: off = a x off + g x v a tick
static float Smooth(int rate, float a, float g, float v, float secs)
{
    const int ticks = (int)(secs * rate + 0.5f);
    float off = 0.0f;
    int i;
    for (i = 0; i < ticks; ++i) off = a * off + g * v;
    return off;
}
static void TestStairs(void)
{
    int ri;
    const float v = -30.0f;  // a foot 30 u below the tread
    for (ri = 0; ri < 3; ++ri) {
        const int rate = ri == 0 ? 60 : ri == 1 ? 120 : 180;
        const float g = (float)T60fValue(0.1, T60F_APPROACH, ri), a = kRetain[ri];
        const float old = Smooth(rate, a, 0.1f, v, 10.0f);
        CHECK(fabsf(a + g - 1.0f) < 1e-6f, "%d: the retain and the gain add up to 1 (%.7f + %.7f)", rate, a, g);
        CHECK(fabsf(Smooth(rate, a, g, v, 10.0f) - v) < 0.01f, "%d: it settles at the level, as at 30 (%.3f)", rate, Smooth(rate, a, g, v, 10.0f));
        {
            int s;
            for (s = 1; s <= 30; ++s) {  // every 30 Hz tick of the first second: the same height as the 30 Hz game
                const float at30 = Smooth(30, 0.9f, 0.1f, v, s / 30.0f), atN = Smooth(rate, a, g, v, s / 30.0f);
                if (fabsf(at30 - atN) > 0.01f) {
                    CHECK(0, "%d: after %d / 30 s %.3f against %.3f at 30", rate, s, atN, at30);
                    break;
                }
            }
        }
        CHECK(fabsf(old / v - 0.1f / (1.0f - a)) < 0.01f && old / v > 1.9f, "%d: v3.60 (0.1 kept) settled at %.2f x the level", rate, old / v);
    }
    CHECK(fabsf(Smooth(180, kRetain[2], 0.1f, -40.0f, 10.0f) + 229.7f) < 1.0f, "v3.60 at 180: the deepest offset 230 u (the clamp 40 x 5.74)");
}

// ---------------------------------------------------------------- 3. the Typewriter
static void TestTypewriter(void)
{
    int n, d10;
    CHECK(fabsf(SubTypeRate(42, 3.0f) - 42.0f) < 1e-4f, "42 letters on screen 3 s: 42 a second (whole after 1 s)");
    CHECK(SubTypeRate(30, 9.0f) == SUBT_MIN_RATE, "a long time on screen: never slower than 14 a second");
    CHECK(fabsf(SubTypeRate(20, 0.0f) - 40.0f) < 1e-4f && fabsf(SubTypeRate(60, -1.0f) - 45.0f) < 1e-4f,
          "unknown: the speech pace (20 letters: 1.5 s -> 40; 60 letters: 4 s -> 45)");
    CHECK(SubTypeRate(0, 3.0f) == SUBT_MIN_RATE && SubTypeRate(200, 0.21f) == SUBT_MAX_RATE && SubTypeRate(5, 500.0f) == SUBT_MIN_RATE,
          "no letters, a bound, a time out of range (unknown)");
    for (n = 1; n <= 160; ++n)
        for (d10 = 2; d10 <= 1200; d10 += 7) {
            const float d = d10 / 10.0f, r = SubTypeRate(n, d);
            if (r < SUBT_MIN_RATE - 1e-4f || (r < SUBT_MAX_RATE && (float)n / r > d / 3.0f + 1e-4f && (float)n / SUBT_MIN_RATE > d / 3.0f)) {
                CHECK(0, "%d letters on screen %.1f s: %.1f a second, whole after %.3f s", n, d, r, n / r);
                d10 = 2000, n = 1000;
            }
        }
    ++g_n;  // the sweep above
    {   // the same at every frame rate: the last letter shows at the first frame at or after n / rate seconds
        static const int kRates[] = { 30, 60, 120, 180 };
        const float r = SubTypeRate(48, 2.4f);
        int i;
        for (i = 0; i < 4; ++i) {
            int fr = 0;
            while (!((float)fr / kRates[i] * r - 47.0f >= 1.0f)) ++fr;  // SubAnim: v = t x rate - g; whole when v = 1
            CHECK(fabsf((float)fr / kRates[i] - 0.8f) <= 1.0f / kRates[i] + 1e-4f, "%d fps: whole after %.3f s (0.8 s)", kRates[i],
                  (float)fr / kRates[i]);
        }
    }
    {   // the scene table: the row of this scene that started last, its end still ahead
        static const unsigned rows[] = { 0x4001401u, 0x41A03C0u, 0x4011402u, 0x00640028u, 0x4021402u, 0x00EB00AAu,
                                         0x4031402u, 0x01B80168u, 0x0221406u, 0x0834079Eu, 0x0u, 0x0u };
        CHECK(fabsf(SubCutLineDur(rows, 400, 1, 960.0f) - 3.0f) < 1e-4f, "scene 1's first line: frames 960 .. 1050, 3 s");
        CHECK(fabsf(SubCutLineDur(rows, 400, 2, 170.4f) - (235 - 170) / 30.0f) < 1e-4f, "scene 2 at 170.4: its row 170 .. 235");
        CHECK(fabsf(SubCutLineDur(rows, 400, 2, 360.0f) - (440 - 360) / 30.0f) < 1e-4f, "scene 2 at 360: the later row");
        CHECK(SubCutLineDur(rows, 400, 2, 300.0f) == 0.0f && SubCutLineDur(rows, 400, 3, 960.0f) == 0.0f && SubCutLineDur(rows, 400, 0, 0.0f) == 0.0f,
              "no row between lines, none for another scene or no scene");
        CHECK(fabsf(SubCutLineDur(rows, 400, 6, 1950.0f) - (2100 - 1950) / 30.0f) < 1e-4f, "a row without the flag bit reads too");
        CHECK(SubCutLineDur(rows, 2, 6, 1950.0f) == 0.0f, "the bound on rows");
    }
}

int main(void)
{
    TestLeadK();
    TestLeadChannels(1);
    TestLeadChannels(0);
    TestLeadPictures();
    TestStairs();
    TestTypewriter();
    printf("fr361: %d check(s), %d failure(s)\n", g_n, g_fail);
    return g_fail ? 1 : 0;
}
