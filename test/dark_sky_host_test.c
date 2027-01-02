// v3.91.3 SKY: native test of src\dark_sky.inc (test\build_dark_sky_host_test.cmd): the game's own draw loop (dark_host_test.c: the stock exe at its own
// addresses) draws real rooms with our hooks in it, here on a stand-in that also fills the triangles, with a picture and a depth, and clears as asked.
// SKY_B2 defined: without the file (v3.91.2), to see it fail. `pic <file>`: before / after pictures (24 bit, raw)
#define main dark_host_main
#include "dark_host_test.c"
#undef main
static int g_onBB = 1;
static int FxOnBackBuffer(void *d) { (void)d; return g_onBB; }
#ifndef SKY_B2
#include "../src/dark_sky.inc"
#endif
enum { SW = 480, SH = 270 };
static BYTE g_pix[SH][SW][3];
static float g_dep[SH][SW];
static int g_clears, g_clearAt, g_failClear, g_part, g_skip = -1, g_twice, g_capture;
static DWORD g_clearCol;
static float g_cam[16];
static HRESULT __stdcall DClear(void *d, DWORD cnt, const void *r, DWORD fl, DWORD c, float z, DWORD s)
{
    int x;
    (void)d, (void)z, (void)s;
    T(!cnt && !r && fl == 1, "the target only, the whole viewport: %lu rectangles, flags %lu", cnt, fl);
    if (g_failClear) return E_FAIL;
    ++g_clears, g_clearAt = g_draws, g_clearCol = c;
    for (x = 0; x < SW * SH; ++x) (&g_pix[0][0][0])[3 * x] = (BYTE)(c >> 16), (&g_pix[0][0][0])[3 * x + 1] = (BYTE)(c >> 8), (&g_pix[0][0][0])[3 * x + 2] = (BYTE)c;
    return 0;
}
typedef struct { float x, y, w, c[3]; } Pt;
static void Tri(const Pt *a, const Pt *b, const Pt *c)
{
    const float ar = (b->x - a->x) * (c->y - a->y) - (b->y - a->y) * (c->x - a->x);
    int x, y, k, x0 = (int)max(0, min(a->x, min(b->x, c->x))), x1 = (int)min(SW - 1, max(a->x, max(b->x, c->x)));
    const int y0 = (int)max(0, min(a->y, min(b->y, c->y))), y1 = (int)min(SH - 1, max(a->y, max(b->y, c->y)));
    if (!(fabsf(ar) > 1e-6f)) return;
    for (y = y0; y <= y1; ++y) for (x = x0; x <= x1; ++x) {
        const float px = x + .5f, py = y + .5f, u = ((b->x - px) * (c->y - py) - (b->y - py) * (c->x - px)) / ar, v = ((c->x - px) * (a->y - py) - (c->y - py) * (a->x - px)) / ar, t = 1 - u - v;
        float iw;
        if (u < 0 || v < 0 || t < 0) continue;
        iw = u / a->w + v / b->w + t / c->w;
        if (iw <= g_dep[y][x]) continue;
        g_dep[y][x] = iw;
        for (k = 0; k < 3; ++k) { const float q = (u * a->c[k] / a->w + v * b->c[k] / b->w + t * c->c[k] / c->w) / iw * 255; g_pix[y][x][k] = (BYTE)(q < 0 ? 0 : q > 255 ? 255 : q + .5f); }
    }
}
static HRESULT __stdcall DDip2(void *d, DWORD prim, UINT mn, UINT nv, UINT st, UINT cnt)
{
    static VsOut o[70000];
    const WORD *const ix = (const WORD *)g_ib->p;
    UINT i, k, j;
    if (!g_shade) { ++g_draws; return DDip(d, prim, mn, nv, st, cnt), --g_draws, 0; }
    for (i = 0; i < nv && i < 70000; ++i) {
        const BYTE *v = g_vb->p + 24 * i;
        float in[4][4] = { { 0, 0, 0, 1 }, { v[14] / 255.0f, v[13] / 255.0f, v[12] / 255.0f, v[15] / 255.0f }, { 0, 0, 0, 1 } };
        memcpy(in[0], v, 12), memcpy(in[2], v + 16, 8);
        if (g_nb && g_nb->size >= 12 * (i + 1)) memcpy(in[3], g_nb->p + 12 * i, 12);
        VsRun((const unsigned *)g_code[g_vs - 100], g_c, in, &o[i]);
    }
    for (i = 0; i < cnt; ++i) {
        Pt q[8];
        int n2 = 0;
        for (k = 0; k < 3; ++k) {  // cut at w = 20
            const VsOut *a = &o[ix[i + k]], *b = &o[ix[i + (k + 1) % 3]];
            const float wa = a->pos[3] - 20, wb = b->pos[3] - 20;
            int e;
            for (e = 0; e < 2; ++e) {
                const float t = e ? wa / (wa - wb) : 0;
                float p[4], c[3];
                if (e ? (wa > 0) == (wb > 0) : !(wa > 0)) continue;
                for (j = 0; j < 4; ++j) p[j] = a->pos[j] + t * (b->pos[j] - a->pos[j]);
                for (j = 0; j < 3; ++j) c[j] = a->d0[j] + t * (b->d0[j] - a->d0[j]);
                q[n2].x = (p[0] / p[3] + 1) * SW / 2, q[n2].y = (1 - p[1] / p[3]) * SH / 2, q[n2].w = p[3], memcpy(q[n2].c, c, 12), ++n2;
            }
        }
        for (k = 2; (int)k < n2; ++k) Tri(&q[0], &q[k - 1], &q[k]);
    }
    ++g_draws, Put(71, prim, mn, nv, st, cnt);
    return 0;
}
static int __cdecl Cull(const float *a, const float *b) { (void)a, (void)b; return g_part++ == g_skip; }  // the game's box test: 1 = not drawn
static void Look(const float e[3], float yaw, float pitch)  // the game's own handedness: y down; clip x right, y up, w ahead
{
    const float cy = cosf(yaw), sy = sinf(yaw), cp = cosf(pitch), sp = sinf(pitch), r[3] = { cy, 0, -sy }, f[3] = { sy * cp, sp, cy * cp }, u[3] = { sy * sp, -cp, cy * sp }, t = .62f;
    int i;
    for (i = 0; i < 3; ++i) g_cam[4 * i] = r[i] / (t * SW / SH), g_cam[4 * i + 1] = u[i] / t, g_cam[4 * i + 2] = 0, g_cam[4 * i + 3] = f[i];
    for (i = 0; i < 4; ++i) g_cam[12 + i] = -(e[0] * g_cam[i] + e[1] * g_cam[4 + i] + e[2] * g_cam[8 + i]);
}
static void Model2(BYTE *m)  // dark_host_test.c Model with this camera
{
    int k;
    memcpy(MF(0xED8510), g_cam, 64), M(0xED8400) = 0, M(0xED882C) = (DWORD)(ULONG_PTR)(m + DsI(m + 0x14)), M(0xED8408) = 0;
    ((void(__cdecl *)(void))0x424820)();
    for (k = 0; k < 2; ++k) { const int o = DsI(m + 8 + 4 * k); if (o && DsI(m + o) > 0) ((void(__cdecl *)(void *))0x424830)(m + o + DsI(m + o + 4)); }
}
static BYTE *g_first;  // drawn before the room (NULL: nothing)
static void Frame(void)  // the end of the picture before (the game's clear), then this one
{
    const DWORD c = M(0x13C5CBC);
    int x;
    ++g_fxFrame, g_secs += 1.0f / 30, g_calls = g_draws = g_outN = g_part = g_clears = 0, g_clearAt = -1;
    for (x = 0; x < SW * SH; ++x) (&g_pix[0][0][0])[3 * x] = (BYTE)(c >> 16), (&g_pix[0][0][0])[3 * x + 1] = (BYTE)(c >> 8), (&g_pix[0][0][0])[3 * x + 2] = (BYTE)c;
    memset(g_dep, 0, sizeof g_dep);
    if (g_first) Model2(g_first);
    if (M(0xFD6C78)) Model2(g_room);
    if (g_twice) Model2(g_room);
    T(M(0x13C5CBC) == c, "the game's clear colour is not written");
}
static int Void(int rgb[3])  // the pixels nothing was drawn on: how many, their brightest value a colour
{
    int x, k, c = 0;
    rgb[0] = rgb[1] = rgb[2] = 0;
    for (x = 0; x < SW * SH; ++x) if (!(&g_dep[0][0])[x]) for (++c, k = 0; k < 3; ++k) rgb[k] = max(rgb[k], (&g_pix[0][0][0])[3 * x + k]);
    return c;
}
static void Settle(const char *w) { int i, s = g_shade; g_shade = 0, Set(w); for (i = 0; i < 40; ++i) Frame(); g_shade = s, Frame(); }
static void Wants(int clears, const char *what) { Frame(); T(g_clears == clears, "%s: %d early clears, wanted %d", what, g_clears, clears); T(g_drkF.ours == 0 || !clears || g_clearAt == 0, "%s: before the first part", what); }
static void Save(FILE *f) { if (f) fwrite(g_pix, 1, sizeof g_pix, f), fwrite(g_dep, 1, sizeof g_dep, f); }  // (depth: 1 / the view depth, 0 nothing)

int main(int argc, char **argv)
{
    static const BYTE ret0[] = { 0x31, 0xC0, 0x31, 0xD2, 0xC3 };
    static const struct { const char *f; int stage, room; DWORD clear; const char *what; float e[3], yaw, pitch; int cut; } kR[] = {
        { "ie11.bin", 6, 0x0B, 0xFF090A06, "a closed hall whose wall is gone", { 0, 0, 0 }, 0, 0, 1 },
        { "mz31.bin", 4, 0x1F, 0xFFC8C8C8, "the Water Prison's outer stairs", { -2254, 841, -1154 }, .793f, .103f, 0 } };
    static const char *const kStep[] = { "Low", "Medium", "High", "Ultra", "Pitch Black" };
    FILE *const pic = argc > 2 ? fopen(argv[2], "wb") : NULL;
    unsigned len, i;
    int r, s, k, v, rgb[3], was, made;
    BYTE *exe = Load("sh4.exe", &len), *coll, *other;
    if ((ULONG_PTR)g_arena > 0x400000 || (ULONG_PTR)g_arena + sizeof g_arena < 0x13E0000 || !exe) { printf("FAIL: the block for the game lies at %p, or no exe\n", (void *)g_arena); return 1; }
    g_arena[0] = 1;
    SetUnhandledExceptionFilter(Crash);
    {
        const unsigned pe = *(unsigned *)(exe + 0x3C), ns = *(unsigned short *)(exe + pe + 6), oh = *(unsigned short *)(exe + pe + 20);
        for (i = 0; i < ns; ++i) { const unsigned *q = (const unsigned *)(exe + pe + 24 + oh + 40 * i + 8); memcpy((void *)(ULONG_PTR)(0x400000 + q[1]), exe + q[3], q[2] < q[0] || !q[0] ? q[2] : q[0]); }
    }
    memcpy((void *)0x4232B0, ret0, 5), memcpy((void *)0x422E40, ret0, 5), memcpy((void *)0x423210, ret0, 5), memcpy((void *)0x416B80, "\xC2\x08\x00", 3);
    ((void(__cdecl *)(void))0x402400)();
    for (i = 0; i < 100; ++i) g_devVt[i] = (void *)DTrap;
    for (i = 0; i < 20; ++i) g_bufVt[i] = (void *)DTrap;
    g_devVt[3] = DCoop, g_devVt[23] = DMakeVb, g_devVt[24] = DMakeVb, g_devVt[36] = DClear, g_devVt[50] = D3, g_devVt[61] = DTex, g_devVt[63] = DTss, g_devVt[71] = DDip2, g_devVt[75] = DMakeVs;
    g_devVt[76] = DVs, g_devVt[77] = DGetVs, g_devVt[78] = DDelVs, g_devVt[79] = DVsc, g_devVt[83] = DStream, g_devVt[85] = DIdx;
    g_bufVt[2] = BRelease, g_bufVt[11] = BLock, g_bufVt[12] = BUnlock, g_devObj.vt = g_devVt, DEV = &g_devObj;
    g_out = (float *)malloc(12 * OUT_MAX);
    ((void(__cdecl *)(void))0x4050D0)();
    M(0xFD5C20) = 0, M(0xFD6C78) = 1, g_ini[0] = 0, DrkInstall(), g_drmOff = 1;  // (the finer floors have their own test)
    {   // the box test is ours: a jump
        const DWORD rel = (DWORD)(ULONG_PTR)Cull - (0x4232B0 + 5);
        *(BYTE *)0x4232B0 = 0xE9, memcpy((void *)0x4232B1, &rel, 4);
    }
    other = RoomFile("hs01.bin", &coll);
    for (r = 0; r < 2; ++r) {
        float e[3], yaw = kR[r].yaw;
        if (!(g_room = RoomFile(kR[r].f, &coll))) { printf("FAIL: %s is not there\n", kR[r].f); return 1; }
        M(0xFD6C5C) = (DWORD)(ULONG_PTR)g_room, M(0xFD5A90) = (DWORD)kR[r].stage, M(0xFD5A94) = (DWORD)kR[r].room, M(0x13C5CBC) = kR[r].clear, g_skip = -1, g_first = NULL;
        Look(kR[r].e, yaw, kR[r].pitch), Settle("Off");
        memcpy(e, kR[r].e, 12);
        if (kR[r].cut) {  // stand in the middle of the room's largest floor-like box, look the four ways, take away the part that opens most
            const float *mn = NULL;
            int best = 0, yb = 0, pb = -1, parts, y2;
            const int o = DsI(g_room + 8);
            const BYTE *p = g_room + o + DsI(g_room + o + 4);
            float a = 0;
            for (k = DsI(g_room + o); k > 0; --k, p += DsI(p)) if (DsI(p + 0x14)) { const float *b = (const float *)(p + DsI(p + 0x14)), q = (b[4] - b[0]) * (b[6] - b[2]); if (q > a) a = q, mn = b; }
            e[0] = (mn[0] + mn[4]) / 2, e[2] = (mn[2] + mn[6]) / 2, e[1] = mn[5] - 430;
            parts = g_draws;
            for (y2 = 0; y2 < 4; ++y2) for (Look(e, y2 * 1.5708f, .1f), k = 0; k < parts; ++k) { g_skip = k, Frame(), v = Void(rgb); if (v > best && v < SW * SH / 2) best = v, yb = y2, pb = k; }
            g_skip = pb, yaw = yb * 1.5708f, Look(e, yaw, .1f), Frame();
            printf("%s: from %.0f %.0f %.0f, way %d, without part %d of %d\n", kR[r].f, e[0], e[1], e[2], yb, pb, parts);
        }
        was = Void(rgb);
        printf("%s: %d of %d pixels have nothing drawn on them\n", kR[r].what, was, SW * SH);
        T(was > 500 && was < SW * SH * 9 / 10, "a view with empty background (%d)", was);
        // (4) Off: every call the game's, the background its own
        T(StockSite() && !g_clears && rgb[0] == (int)(kR[r].clear >> 16 & 255), "Off: the game's own background %d", rgb[0]);
        g_refN = g_calls, memcpy(g_ref, g_call, sizeof g_ref), g_refDraws = g_draws, memcpy(g_refDraw, g_draw, sizeof g_draw), Save(pic);
        // (1), (3) each step
        for (s = 0; s < 5; ++s) {
            const float f = kDsLook[(s + 1) * DS_WAS].fog;  // v4.7.0 BARS: the old levels are every fourth step
            Settle(kStep[s]), v = Void(rgb);
            printf("  %-12s the empty background: %d %d %d (x %.2f)\n", kStep[s], rgb[0], rgb[1], rgb[2], g_drkNow.fog);
            T(v == was, "the same empty places");
            for (k = 0; k < 3; ++k) T(rgb[k] == (int)((float)(kR[r].clear >> (16 - 8 * k) & 255) * f + .5f), "%s, %s, colour %d: %d of %lu x %.2f", kR[r].what, kStep[s], k, rgb[k], kR[r].clear >> (16 - 8 * k) & 255, f);
            T(g_clears == 1 && g_clearAt == 0 && g_clearCol >> 24 == 255, "%s: one clear (%d), before the first part (%d), the alpha stays", kStep[s], g_clears, g_clearAt);
            Save(pic);
        }
        if (pic) {  // ... with the lantern, a step ahead of the eye (4:1F: where she stood in the user's picture)
            g_lan.on = 1, g_lan.r = 1300, g_lan.rgb[0] = 1, g_lan.rgb[1] = .72f, g_lan.rgb[2] = .42f;
            for (k = 0; k < 3; ++k) g_lan.p[k] = r ? k == 0 ? -1691.0f : k == 1 ? 840.0f : -696.0f : e[k] + 350 * g_cam[4 * k + 3];
            Frame(), Save(pic), g_lan.on = 0, Frame();
        }
        T(!rgb[0] && !rgb[1] && !rgb[2], "Pitch Black: black where nothing is (%d %d %d)", rgb[0], rgb[1], rgb[2]);
#ifndef SKY_B2
        T(DrkSkyDone(), "the fog is told");
        {   // the device's states: every other call is what it is without the clear
            static Call with[40000];
            int n1;
            Frame(), n1 = g_calls, memcpy(with, g_call, sizeof(Call) * (size_t)n1), g_drkSky = NULL, Frame(), g_drkSky = DskFirst;
            T(n1 == g_calls && !memcmp(with, g_call, sizeof(Call) * (size_t)n1), "no state, shader, stream, texture or viewport is touched: %d calls, %d", n1, g_calls);
            T(!DrkSkyDone(), "no clear: the fog's own sinking of the sky stays");
        }
#endif
        g_shade = 0;
        g_twice = 1, Wants(1, "the room drawn twice in one picture"), g_twice = 0;
        M(0x12E3E2C) = 1, Wants(1, "the picture the pause takes"), M(0x12E3E2C) = 2, Wants(0, "the pause's picture lies there"), M(0x12E3E2C) = 0;
        Wants(1, "the first picture after the pause");
        M(0x12F6DC4) = 1, Wants(0, "a 2D drawing before the room"), M(0x12F6DC4) = 0, M(0x12F6DD0) = 1, Wants(0, "... in the second batch"), M(0x12F6DD0) = 0;
        g_onBB = 0, Wants(0, "another target"), g_onBB = 1;
        g_first = other, Wants(0, "something else drawn first"), g_first = NULL;
        M(0xFD6C78) = 0, Wants(0, "a room being read"), g_first = other, Wants(0, "a look-out: another model, the room not drawn"), g_first = NULL, M(0xFD6C78) = 1;
        g_play = 0, Wants(0, "outside the running game"), g_play = 1;
        M(0xFD5C20) = 2, Wants(0, "a 3D view in a menu"), M(0x107BF54) = 1, M(0x107BF5C) = 0x1234, g_mfOpen = 1, Wants(1, "the world behind the floating menu"), g_mfOpen = 0, M(0x107BF54) = 0, M(0x107BF5C) = 0;
        M(0xFD5C20) = 1, Wants(1, "a cutscene"), M(0xFD5C20) = 0;
        for (i = 0; i < 32; ++i) {
            g_filter = (int)i, Wants(DkGate((int)i) != 0, "a filter");
            if (!DkGate((int)i)) T(g_calls == g_refN, "filter %u lifts the Darkness: every call the game's", i);
        }
        g_filter = 0;
        g_lost = 1, DrkBeforeReset(), Wants(0, "a lost device"), g_lost = 0, Wants(1, "and back");
#ifndef SKY_B2
        g_failClear = 1, Wants(0, "refused"), T(!DrkSkyDone() && !g_drkFault, "a refused clear: the old way stays"), g_failClear = 0;
#endif
        // a change of step and back to Off: in every picture the background has the rooms' own share, and never a step back
        {
            int last = 256;
            Settle("Off"), Set("Pitch Black");
            for (i = 0; i < 40; ++i) {
                Frame(), k = g_clears ? (int)(g_clearCol >> 16 & 255) : (int)(M(0x13C5CBC) >> 16 & 255);
                T(k == (int)((float)(M(0x13C5CBC) >> 16 & 255) * g_drkNow.fog + .5f) && k <= last, "easing in, picture %u: %d, x %.3f, before %d", i, k, g_drkNow.fog, last), last = k;
            }
            for (Set("Off"), i = 0; i < 40; ++i) {
                Frame(), k = g_clears ? (int)(g_clearCol >> 16 & 255) : (int)(M(0x13C5CBC) >> 16 & 255);
                T(k == (int)((float)(M(0x13C5CBC) >> 16 & 255) * g_drkNow.fog + .5f) && k >= last, "easing out, picture %u: %d, x %.3f, before %d", i, k, g_drkNow.fog, last), last = k;
            }
        }
        g_shade = 1, Frame();
        T(StockSite() && !g_clears && SameAsGame(), "Off again: every call the game's, no clear");
    }
    {   // every room of the game: its first drawn thing is a part of its own model
        WIN32_FIND_DATAA fd;
        HANDLE h = FindFirstFileA("data\\*.bin", &fd);
        int rooms = 0, none = 0;
        g_shade = 0, g_skip = -1, Set("Pitch Black"), made = g_bufN;
        do {
            BYTE *const m = RoomFile(fd.cFileName, &coll);
            if (!m || !coll) continue;
            g_room = m, M(0xFD6C5C) = (DWORD)(ULONG_PTR)m, M(0xFD5A90) = 5, M(0xFD5A94) = (DWORD)++rooms;
            Frame(), Frame();
            if (g_clears != 1) ++none, printf("   %s: %d clears, %d parts\n", fd.cFileName, g_clears, g_draws);
        } while (FindNextFileA(h, &fd));
        FindClose(h);
        printf("%d rooms, %d without the early clear\n", rooms, none);
        T(rooms > 200 && !none, "every room (%d without)", none);
    }
    if (pic) fclose(pic);
    printf("%s: %d checks, %d failed\n", bad ? "FAIL" : "PASS", n, bad);
    return bad != 0;
}
