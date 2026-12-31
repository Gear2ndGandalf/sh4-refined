// v3.116.0: native test of src\ebody_cam_sim.h over the real motion of Eileen's head in Room 302 (test\data\ebody_view.h). Two rules that Playable Eileen's own
// tests kept until her v1.59.0, when her first person went and ours stayed the only one:
// - no jump of the view when her clip changes, when it loops or on a hard cut, and the same way at 30, 60 and 180 pictures a second (her numbers, for the walk;
//   every other clip: the view never goes faster than her head does, and a hard cut reaches it only by the share that the easing lets through; the rates may differ by what the blend
//   itself differs, as it is made once a picture);
// - the view is never inside her, at every Eye Height and Camera Ahead of the rows, looking ahead and down.
// Build and run: test\build_ebody_view_test.cmd
#include <windows.h>
#include <stdio.h>
#include <math.h>
#include <string.h>
#include "../src/ebody_env.h"
#include "../src/ebody_cam_sim.h"
#include "data/ebody_view.h"

static int g_n, g_fail;
#define CHECK(c, ...) do { ++g_n; if (!(c)) { if (++g_fail <= 20) { printf("FAIL line %d: ", __LINE__); printf(__VA_ARGS__); printf("\n"); } } } while (0)
static const EcsSet kSet = { 322.0f, 0.0f, 0.75f, 1.0f, 5.0f };  // eye, ahead, follow, feel, near
#define SEC 6
static float g_path[3][SEC * 180][3], g_head[3][SEC * 180][3];

static void At(const EvTrack *t, float f, float *h)  // a loop, between its frames
{
    const int i = (int)f % t->n, j = (i + 1) % t->n;
    const float u = f - (float)(int)f;
    int k;
    for (k = 0; k < 3; ++k) h[k] = t->h[i][k] + (t->h[j][k] - t->h[i][k]) * u;
}
static void Way(const float *joint, float *h) { h[0] = joint[0], h[1] = joint[1] - ECS_HEAD_JOINT, h[2] = joint[2] - ECS_NECK_REST; }  // as EcsHeadWay gives it
static void Eye(EcsState *e, const EcsSet *s, float pitch, float dt, float *xyz)  // she stands at 0, 0 and looks along +z; the floor is y 0
{
    const float p[3] = { 0.0f, -HY_FLOOR, 0.0f }, a = pitch * 0.017453293f, fwd[3] = { 0.0f, sinf(a), cosf(a) };
    float base[2];
    CHECK(EcsEye(e, s, 1, fwd, p, 0, 1, dt, xyz, base) == 1, "an eye in x and z");
}
static const EvTrack *Track(const char *body, const char *clip)
{
    int i;
    for (i = 0; i < (int)(sizeof kTrack / sizeof kTrack[0]); ++i)
        if (!strcmp(kTrack[i].body, body) && !strcmp(kTrack[i].clip, clip)) return &kTrack[i];
    return NULL;
}
static float Dist(const float *a, const float *b) { return sqrtf((a[0] - b[0]) * (a[0] - b[0]) + (a[1] - b[1]) * (a[1] - b[1]) + (a[2] - b[2]) * (a[2] - b[2])); }

static void TestSmooth(const char *body, const char *clip)  // stand, go (the clip changes in 0.15 s as the game blends), stand (0.25 s)
{
    static const int kFps[3] = { 30, 60, 180 };
    const EvTrack *idle = Track(body, "idle"), *go = Track(body, clip);
    const int walk = !strcmp(clip, "walk");
    int q, i, k;
    CHECK(idle && go, "no track %s %s", body, clip);
    if (!idle || !go) return;
    for (q = 0; q < 3; ++q) {
        const int fps = kFps[q];
        const float dt = 1.0f / (float)fps;
        float w = 0.0f, f = 0.0f, most = 0.0f, head = 0.0f, a[3], b[3], h[3], j[3], was[3] = { 0, 0, 0 };
        EcsState e;
        memset(&e, 0, sizeof e);
        for (i = 0; i < SEC * fps; ++i) {
            const float t = (float)i * dt;
            const int walks = t >= 1.0f && t < 4.5f;
            w = walks ? min(1.0f, w + dt / 0.15f) : max(0.0f, w - dt / 0.25f);
            if (walks || w > 0.0f) f += 0.76f * 30.0f * dt;
            At(idle, t * 30.0f, a), At(go, f, b);
            for (k = 0; k < 3; ++k) j[k] = a[k] + (b[k] - a[k]) * w;
            if (i) head = max(head, Dist(j, was));
            memcpy(was, j, sizeof was), memcpy(g_head[q][i], j, sizeof j);
            Way(j, h);
            EcsFollow(&e, &kSet, h, dt);
            Eye(&e, &kSet, 0.0f, dt, g_path[q][i]);
            if (i) most = max(most, Dist(g_path[q][i], g_path[q][i - 1]));
        }
        if (walk) CHECK(most * (float)fps / 30.0f <= 3.6f, "%s %s at %d: the view goes %.2f in a thirtieth of a second", body, clip, fps, most * fps / 30.0f);
        CHECK(most <= head + 0.01f, "%s %s at %d: the view goes %.2f in a picture, her head %.2f", body, clip, fps, most, head);
        memset(&e, 0, sizeof e);
        for (i = 0; i < 2 * fps; ++i) {        // a hard cut between two clips
            float now[3];
            At(i < fps ? idle : go, 0.0f, j), Way(j, h);
            EcsFollow(&e, &kSet, h, dt);
            Eye(&e, &kSet, 0.0f, dt, now);
            if (i == fps) {
                const float share = 1.0f - expf(-dt / 0.05f), cut = Dist(idle->h[0], go->h[0]);
                if (walk) CHECK(Dist(now, was) <= 16.0f * 0.6f * 30.0f / (float)fps, "%s %s at %d: a hard cut moves the view %.2f at once", body, clip, fps, Dist(now, was));
                CHECK(Dist(now, was) <= cut * share + 0.01f, "%s %s at %d: a hard cut of %.2f moves the view %.2f at once", body, clip, fps, cut, Dist(now, was));
            }
            memcpy(was, now, sizeof was);
        }
    }
    for (i = 0; i < SEC * 30; ++i)
        CHECK(Dist(g_path[1][i * 2], g_path[2][i * 6]) <= 2.0f + (walk ? 0.0f : Dist(g_head[1][i * 2], g_head[2][i * 6])), "%s %s: 60 and 180 a second differ by %.2f at %.2f s", body, clip, Dist(g_path[1][i * 2], g_path[2][i * 6]), i / 30.0f);
}
static void TestNeverInside(void)  // the view settled on the pose: ahead of her front at the eye's own height and up to 12 below it
{
    static const int kPitch[5] = { 0, 30, 60, 75, 85 };
    int f, h, b, p, i, k, tight = 0;
    float least = 1e9f;
    for (f = 0; f < (int)(sizeof kFront / sizeof kFront[0]); ++f) {
        const EvTrack *t = &kTrack[kFront[f].track];
        float way[3];
        Way(t->h[kFront[f].frame], way);
        for (h = 282; h <= 360; h += 2)
            for (b = 0; b <= 40; b += 4) {
                EcsSet s = kSet;
                EcsState e;
                s.eyeH = (float)h, s.ahead = (float)b;
                memset(&e, 0, sizeof e);
                for (k = 0; k < 150; ++k) EcsFollow(&e, &s, way, 1.0f / 30.0f);
                for (p = 0; p < 5; ++p) {
                    float xyz[3], front = -99.0f;
                    int at;
                    Eye(&e, &s, (float)kPitch[p], 1.0f / 30.0f, xyz);
                    at = (int)floorf((-xyz[1] - 200.0f) / 4.0f);
                    for (i = max(at - 2, 0); i <= at && i < 28; ++i) front = max(front, kFront[f].z[i]);
                    if (front > -99.0f) ++tight, least = min(least, xyz[2] + ECS_BODY_BACK - front);
                    CHECK(xyz[2] + ECS_BODY_BACK >= front + 2.0f, "%s %s %d: Eye Height %d, Camera Ahead %d, %d down: the view is at %.1f, her front at %.1f", t->body, t->clip,
                          kFront[f].frame, h, b, kPitch[p], xyz[2] + ECS_BODY_BACK, front);
                }
            }
    }
    printf("never inside: %d views with her front beside them, the nearest %.1f ahead of it\n", tight, least);
    CHECK(tight > 10000, "only %d views had her front beside them", tight);
}
int main(void)
{
    static const char *const kGo[6] = { "walk", "mix", "run", "back", "left", "right" };
    int i;
    for (i = 0; i < 6; ++i) TestSmooth("healthy", kGo[i]), TestSmooth("injured", kGo[i]);
    TestNeverInside();
    printf("ebody_view_test: %d checks, %d failed\n", g_n, g_fail);
    return g_fail != 0;
}
