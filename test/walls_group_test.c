// v3.91.2 GROUP: native test of src\walls_group.h (the room's triangles in whole objects) and src\walls_show.h (which of them go), pure: no game, no device
// (test\build_walls_group_test.cmd). A room whose objects are known; then random rooms from random eyes: what the rule promises.
#define main SeeTestMain
#include "walls_see_test.c"
#undef main
#include "../src/walls_group.h"
#include "../src/walls_show.h"
static Group g_grp[GRP_MOST];
static int g_ng;
static void Quad4(const float *a, const float *b, const float *c, const float *d) { Add(&g_w.room, a, b, c, NULL), Add(&g_w.room, a, c, d, NULL); }
static void Up(float x0, float z0, float x1, float z1, float y0, float y1) { const float a[3] = { x0, y0, z0 }, b[3] = { x1, y0, z1 }, c[3] = { x1, y1, z1 }, d[3] = { x0, y1, z0 }; Quad4(a, b, c, d); }  // an upright face
static void Level(float x0, float z0, float x1, float z1, float y) { const float a[3] = { x0, y, z0 }, b[3] = { x1, y, z0 }, c[3] = { x1, y, z1 }, d[3] = { x0, y, z1 }; Quad4(a, b, c, d); }
static void Bx(float x0, float y0, float z0, float x1, float y1, float z1) { const float a[3] = { x0, y0, z0 }, b[3] = { x1, y1, z1 }; Box(&g_w.room, a, b, NULL); }
static void Cloth(float x0, float z0, float x1, float z1, float y0, float y1)  // a curtain round a place, in pleats, one piece: north, south, west, east (56 triangles a side)
{
    int s, i;
    for (s = 0; s < 4; ++s) for (i = 0; i < 28; ++i) {
        float p[2][2];
        int k;
        for (k = 0; k < 2; ++k) {
            const float t = (float)(i + k) / 28, in = (i + k) % 28 && (i + k) & 1 ? 26.0f : 0.0f;
            p[k][0] = s < 2 ? x0 + (x1 - x0) * t : s == 2 ? x0 + in : x1 - in, p[k][1] = s > 1 ? z0 + (z1 - z0) * t : s ? z0 + in : z1 - in;
        }
        Up(p[0][0], p[0][1], p[1][0], p[1][1], y0, y1);
    }
}
static float g_foot[40][6]; static int g_nfoot;  // v4.7.0 FOOT: the game's own floors: x0 z0 x1 z1, how high at z0 and at z1
static int FootRay(void *ctx, const float *s, float *q)
{
    int i;
    (void)ctx;
    for (i = 0; i < g_nfoot; ++i) {
        const float *const f = g_foot[i], k = (f[5] - f[4]) / (f[3] - f[1]), y = f[4] + k * (s[2] - f[1]);
        if (s[0] < f[0] || s[0] > f[2] || s[2] < f[1] || s[2] > f[3] || y < s[1] || y > s[5]) continue;
        q[0] = 0.0f, q[1] = -1.0f / sqrtf(1.0f + k * k), q[2] = -k * q[1], q[3] = -(q[1] * y + q[2] * s[2]);
        return 1;
    }
    return 0;
}
static void Foot(float x0, float z0, float x1, float z1, float y0, float y1) { float *const f = g_foot[g_nfoot++]; f[0] = x0, f[1] = z0, f[2] = x1, f[3] = z1, f[4] = y0, f[5] = y1; }
static int MakeGroups(void)  // as walls_world.inc does it; how many steps
{
    GrpJob j;
    void *const mem = malloc(GrpBytes(g_w.room.nt));
    int k = 0;
    GrpBegin(&j, g_w.room.tri, g_w.room.nt, g_grp, GRP_MOST, g_of, mem);
    if (g_nfoot) j.ray = FootRay;
    while (j.phase < GRP_TOUCH && GrpStep(&j)) ++k;
    Tree(&g_w.room), j.mesh = &g_w.room;
    while (GrpStep(&j)) ++k;
    g_ng = j.ng, g_w.of = g_of, free(mem);
    return k;
}
static int Root(int g) { return g_grp[g].parent ? g_grp[g].parent : g; }
static int Hides(const float *p, const float *x, const Show *c, int level)  // groups between p and x that are not gone (all: level 256), triangle by triangle; an edge: -1
{
    const float d[3] = { x[0] - p[0], x[1] - p[1], x[2] - p[2] };
    int i, edge = 0;
    for (i = 0; i < g_tn; ++i) {
        const double t = One(&g_tr[i], p, d);
        const int g = g_tr[i].group >= 900 ? SHOW_THING0 + g_tr[i].group - 900 : g_of[i];
        if (level < 256 && ShowLevel(c, g_grp, g) == 255) continue;
        if (t == -1) edge = 1; else if (t > 1e-6 && t < 1 - 30 / sqrt(SeeDot(d, d))) return g ? g : 1;
    }
    return edge ? -1 : 0;
}
static void View(SeeView *v, float yaw, float pitch, float dist, float side)
{
    int i;
    memset(v, 0, sizeof *v), v->kx = 0.72f, v->ky = 0.407f, v->high = 318;
    v->fwd[0] = sinf(yaw) * cosf(pitch), v->fwd[1] = sinf(pitch), v->fwd[2] = cosf(yaw) * cosf(pitch);
    v->right[0] = cosf(yaw), v->right[2] = -sinf(yaw), v->down[0] = -sinf(yaw) * sinf(pitch), v->down[1] = cosf(pitch), v->down[2] = -cosf(yaw) * sinf(pitch);
    for (i = 0; i < 3; ++i) v->eye[i] = (i == 1 ? -200.0f : 0) - v->fwd[i] * dist + v->right[i] * side;
}
int main(void)
{
    static Show c;
    int i, k, j;
    srand(3912);
    Make(&g_w.room, 6000);
    for (i = 0; i < 6; ++i) Make(&g_obj[i], 64);
    // ---- a room whose objects are known, its triangles in two orders
    {
        enum { FLOOR = 1, NORTH, SOUTH, EAST, WEST, PILLAR, CRATE, TABLE, STAIR, RAIL, POSTER, PIPE, CLOTH, KINDS };
        static const char *const kName[KINDS] = { "", "floor", "north wall", "south wall", "east wall", "west wall", "pillar", "crate", "table", "stair", "railing", "poster", "pipe", "curtain" };
        static int s_what[6000], s_part[2][6000];
        for (k = 0; k < 2; ++k) {
            int of[KINDS] = { 0 }, side[4] = { 0 }, torn = 0, split = 0, steps, left = 0;
            g_tn = 0, g_w.ni = 0, g_w.room.nt = 0;
#define IS(w) for (; j < g_tn; ++j) s_what[j] = w
            j = 0;
            Level(-1500, -1000, 0, 1000, 0), Level(0, -1000, 1500, 1000, 0); IS(FLOOR);
            Up(-1500, 1000, -400, 1000, -500, 0), Up(-400, 1000, -250, 1000, -500, -330), Up(-250, 1000, 1500, 1000, -500, 0);     // (over a doorway)
            Up(-1500, 990, -400, 990, -30, 0), Up(-250, 990, 1500, 990, -30, 0), Up(-1500, 1015, 1500, 1015, -500, 0); IS(NORTH);  // its board, its other side
            Up(-1500, -1000, 1500, -1000, -500, 0); IS(SOUTH);
            Up(1500, -1000, 1500, 1000, -500, 0); IS(EAST);
            Up(-1500, -1000, -1500, 1000, -500, 0); IS(WEST);
            Bx(200, -480, 100, 330, 0, 230), Bx(190, -300, 90, 340, -270, 240), Bx(190, -40, 90, 340, 0, 240); IS(PILLAR);          // with a collar and a foot
            Bx(480, -120, 100, 620, 0, 240); IS(CRATE);
            Bx(-700, -110, -300, -400, -95, -100), Bx(-690, -95, -290, -675, 0, -275), Bx(-425, -95, -290, -410, 0, -275), Bx(-690, -95, -125, -675, 0, -110), Bx(-425, -95, -125, -410, 0, -110); IS(TABLE);
            for (i = 0; i < 8; ++i) Level(800, 100.0f + 30 * i, 1000, 130.0f + 30 * i, -20.0f * (i + 1)), Up(800, 100.0f + 30 * i, 1000, 100.0f + 30 * i, -20.0f * (i + 1), -20.0f * i); IS(STAIR);
            for (i = 0; i < 6; ++i) Bx(-300.0f + 100 * i, -110, -700, -290.0f + 100 * i, 0, -690); Bx(-310, -120, -702, 220, -110, -688); IS(RAIL);
            Up(600, 996, 700, 996, -330, -200); IS(POSTER);
            Bx(-1100, -500, 940, -1070, 0, 970); IS(PIPE);
            Cloth(-1400, -900, -780, -250, -300, 0); IS(CLOTH);
#undef IS
            if (k)  // backwards
                for (i = 0; i < g_tn / 2; ++i) { const SeeTri t = g_w.room.tri[i]; const int w = s_what[i], o = g_tn - 1 - i; g_w.room.tri[i] = g_w.room.tri[o], g_w.room.tri[o] = t, g_w.room.tri[i].id = i, g_w.room.tri[o].id = o, s_what[i] = s_what[o], s_what[o] = w; }
            steps = MakeGroups();
            T(steps > 3 && g_ng > 8 && g_ng < 40, "%d groups in %d steps", g_ng - 1, steps);
            for (i = 0; i < g_tn; ++i) {
                const int g = g_of[i], w = s_what[i], rt = Root(g);
                left += g <= 0 || g >= g_ng;
                if (w == CLOTH) { const int at = (k ? g_tn - 1 - i : i) - (g_tn - 224), s = at / 56, m = at % 56; if (m >= 14 && m < 42) { if (!side[s]) side[s] = rt; else torn += side[s] != rt; } }
                else if (!of[w]) of[w] = rt; else if (of[w] != rt) ++split, printf("  %s: %d and %d\n", kName[w], of[w], rt);
                s_part[k][k ? g_tn - 1 - i : i] = rt;
            }
            T(!left && !split, "order %d: %d triangles without a group, %d not with the rest of their object", k, left, split);
            of[CLOTH] = side[0];
            T(!torn && side[0] != side[1] && side[2] != side[3] && side[0] != side[2] && side[1] != side[3], "order %d: the curtain's sides are groups %d %d %d %d, %d triangles astray", k, side[0], side[1], side[2], side[3], torn);
            for (i = side[0], j = 1; g_grp[i].next && g_grp[i].next != side[0] && j < 20; i = g_grp[i].next) ++j;
            T(j >= 3 && j <= GRP_SIDES && g_grp[i].next == side[0], "order %d: a way round its %d sides", k, j);
            T(!g_grp[of[PILLAR]].next && !g_grp[of[CRATE]].next && !g_grp[of[RAIL]].next && !g_grp[of[TABLE]].next && !g_grp[of[STAIR]].next, "real objects are not cut");
            for (i = 1; i < KINDS; ++i) for (j = 1; j < i; ++j) if (!(i >= POSTER && (j == NORTH || j == POSTER))) T(of[i] != of[j], "order %d: %s and %s are one", k, kName[i], kName[j]);
            T(of[POSTER] == of[NORTH] && of[PIPE] == of[NORTH], "the poster and the pipe go with their wall");
            for (i = NORTH; i <= WEST; ++i) T(g_grp[of[i]].kind == GRP_WALL, "%s is a wall (%d)", kName[i], g_grp[of[i]].kind);
            T(g_grp[of[FLOOR]].kind == GRP_FLOOR && g_grp[of[PILLAR]].kind == GRP_THING && g_grp[of[CRATE]].kind == GRP_THING && g_grp[of[TABLE]].kind == GRP_THING && g_grp[of[RAIL]].kind == GRP_THING, "kinds %d %d %d %d %d", g_grp[of[FLOOR]].kind, g_grp[of[PILLAR]].kind, g_grp[of[CRATE]].kind, g_grp[of[TABLE]].kind, g_grp[of[RAIL]].kind);
        }
        for (i = k = 0; i < g_tn; ++i) for (j = 0; j < i; ++j) k += (s_part[0][i] == s_part[0][j]) != (s_part[1][i] == s_part[1][j]);
        T(!k, "%d pairs of triangles are together in one order of the triangles and not in the other", k);
    }
    // ---- v3.109.0 WALLS: a cell narrower than GRP_THING_SIZE, its walls and its floor flat pieces of their own (7:1A, 7:21): walls and a floor, not things. The eye
    // behind one of the walls: that wall goes, the floor she stands on, the bed and the other walls stay
    {
        SeeView v;
        int of[6], y;
        g_tn = 0, g_w.ni = 0, g_w.room.nt = 0;
        Bx(-230, 0, -300, 230, 7, 300);                                                                          // the floor
        Bx(-250, -545, 301, 250, 0, 316), Bx(-250, -545, -316, 250, 0, -301);                                     // north, south
        Bx(-246, -545, -300, -231, 0, 300), Bx(231, -545, -300, 246, 0, 300);                                     // west, east
        Bx(-220, -60, 60, -110, -1, 290);                                                                         // a bed
        MakeGroups();
        for (i = 0; i < 6; ++i) of[i] = Root(g_of[12 * i]);
        T(g_grp[of[0]].kind == GRP_FLOOR, "the cell's floor is a floor (%d)", g_grp[of[0]].kind);
        for (i = 1; i < 5; ++i) T(g_grp[of[i]].kind == GRP_WALL && of[i] != of[0], "the cell's wall %d is a wall of its own (%d, group %d, the floor %d)", i, g_grp[of[i]].kind, of[i], of[0]);
        for (y = 0; y < 4; ++y) {
            static const int behind[4] = { 2, 3, 1, 4 };  // looking north: the south wall is behind her ...
            View(&v, 1.5707963f * y, 0.1f, 520, 0), memset(&c, 0, sizeof c), ShowForget(&c);
            for (k = 0; k < 60; ++k) ShowStep(&g_w, &v, &c, g_grp, g_ng, 1, 1 / 60.0f);
            T(ShowLevel(&c, g_grp, of[behind[y]]) == 255 && !ShowLevel(&c, g_grp, of[0]), "looking %d: the wall behind her %d, her floor %d", y, ShowLevel(&c, g_grp, of[behind[y]]), ShowLevel(&c, g_grp, of[0]));
            for (i = 1; i < 5; ++i) if (i != behind[y]) T(!ShowLevel(&c, g_grp, of[i]), "looking %d: wall %d stays (%d)", y, i, ShowLevel(&c, g_grp, of[i]));
        }
    }
    // ... and with its walls in one piece, 499 wide, as 7:21 has them (GRP_RING_WIDE): four sides, the floor apart from them
    {
        SeeView v;
        int of[5];
        g_tn = 0, g_w.ni = 0, g_w.room.nt = 0;
        for (i = 0; i < 4; ++i) { Up(-249.5f, 339, 249.5f, 339, -545.0f + 136.25f * i, -408.75f + 136.25f * i), Up(-249.5f, -339, 249.5f, -339, -545.0f + 136.25f * i, -408.75f + 136.25f * i); }
        for (i = 0; i < 4; ++i) { Up(-249.5f, -339, -249.5f, 339, -545.0f + 136.25f * i, -408.75f + 136.25f * i), Up(249.5f, -339, 249.5f, 339, -545.0f + 136.25f * i, -408.75f + 136.25f * i); }
        Bx(-232, 0, -308, 232, 7, 308);
        MakeGroups();
        for (i = 0; i < 2; ++i) of[i] = g_of[2 * i], of[2 + i] = g_of[16 + 2 * i];  // north, south, west, east
        of[4] = Root(g_of[32]);
        T(of[0] != of[1] && of[2] != of[3] && of[0] != of[2] && of[1] != of[3], "the ring's sides are groups %d %d %d %d", of[0], of[1], of[2], of[3]);
        View(&v, 0, 0.1f, 520, 0), memset(&c, 0, sizeof c), ShowForget(&c);
        for (k = 0; k < 60; ++k) ShowStep(&g_w, &v, &c, g_grp, g_ng, 1, 1 / 60.0f);
        T(ShowLevel(&c, g_grp, of[1]) == 255 && !ShowLevel(&c, g_grp, of[0]) && !ShowLevel(&c, g_grp, of[4]), "the ring: behind her %d, before her %d, her floor %d", ShowLevel(&c, g_grp, of[1]), ShowLevel(&c, g_grp, of[0]), ShowLevel(&c, g_grp, of[4]));
    }
    // ---- v3.109.0 WALLS: the faint layer thins out before the eye stands in it: smooth, by a wall's depth (a slanting one: not by its box), 0 inside
    {
        Group q[3];
        float at[3] = { 0, -200, 0 }, was = -1, most = 0;
        memset(q, 0, sizeof q);
        q[1].kind = GRP_WALL, q[1].n[0] = q[1].n[2] = 0.70710678f, q[1].d0 = -10, q[1].d1 = 10;  // through 0, 0, 0 at 45 degrees
        q[1].lo[0] = q[1].lo[2] = -900, q[1].hi[0] = q[1].hi[2] = 900, q[1].lo[1] = -600;
        q[2].kind = GRP_THING, q[2].parent = 1, q[2].lo[0] = 5000, q[2].hi[0] = 5010, q[2].hi[1] = q[2].hi[2] = 20;  // hangs on it
        for (i = 0; i < 400; ++i) {
            float w;
            at[0] = at[2] = (float)i, w = ShowNearOf(q, 1, at);
            T(w >= was && w >= 0 && w <= 1 && w == ShowNearOf(q, 2, at), "at %d: %.3f behind %.3f", i, w, was);
            if (was >= 0 && w - was > most) most = w - was;
            was = w;
        }
        T(was == 1 && most < 0.02f, "all of it at 400, %.3f a step at most", most);
        at[0] = at[2] = 12, T(ShowNearOf(q, 1, at) == 0, "close to it: nothing");
        at[0] = 20, at[2] = -20, T(ShowNearOf(q, 1, at) == 0, "in it: nothing");
        {
            const float a[3] = { 300, -200, 10 }, b[3] = { 10, -300, 200 }, c_[3] = { -300, -200, 100 }, low[3] = { 0, 200, 0 };
            T(ShowLitOf(q, 1, a, b) == 1 && !ShowLitOf(q, 1, a, c_) && ShowLitOf(q, 2, a, b) == 1 && !ShowLitOf(q, 2, c_, b), "a wall and what hangs on it: the lamp on the eye's side of its plane");
            for (was = -1, most = 0, i = -100; i <= 100; ++i) { const float l[3] = { (float)i, -200, 0 }, w = ShowLitOf(q, 1, a, l), v = ShowLitBox(low, b, a, l); T(w >= was && v >= 0 && v <= 1, "the lamp comes over the wall's line: %d", i); if (was >= 0 && w - was > most) most = w - was; was = w; }
            T(was == 1 && most > 0 && most < 0.03f, "... smooth: %.3f a unit at most", most);
            q[1].kind = GRP_FLOOR, q[1].lo[1] = -5, q[1].hi[1] = 5;
            T(ShowLitOf(q, 1, a, c_) == 1 && !ShowLitOf(q, 1, low, c_), "a floor: from above, not from below");
        }
    }
    // ---- a curtain round her: only the side between the eye and her goes. She stands outside it: it is an object, all of it goes
    for (k = 0; k < 8; ++k) {
        const int out = k & 1;
        SeeView v;
        int sides = 0, gone = 0, far_ = 0;
        const float yaw = k < 4 ? (k & 2) * 1.5708f : 0.4f + 1.5708f * (k >> 1), z = out ? -900.0f : 0.0f;
        g_tn = 0, g_w.ni = 0, g_w.room.nt = 0;
        Level(-3000, -3000, 3000, 3000, 0), Cloth(-420, z - 420, 420, z + 420, -340, 0), MakeGroups(), ShowForget(&c);
        View(&v, out ? 0.05f * k : yaw, 0.1f, out ? 1800.0f : 900.0f, 40);
        SeeAimAt(&v, 3.2f);
        for (i = 0; i < 30; ++i) ShowStep(&g_w, &v, &c, g_grp, g_ng, 1, 1 / 60.0f);
        for (i = 1; i < g_ng; ++i) if (g_grp[i].next) ++sides, gone += ShowLevel(&c, g_grp, i) == 255;
        for (i = 2; i < g_tn; ++i) {  // triangles behind her, seen from the eye, that are gone
            const float d[3] = { (float)(g_tr[i].p[0][0] + g_tr[i].p[1][0]) / 2, 0, (float)(g_tr[i].p[0][2] + g_tr[i].p[1][2]) / 2 };
            far_ += SeeDot(d, v.fwd) > 330 && ShowLevel(&c, g_grp, g_of[i]) == 255;
        }
        if (out) T(sides >= 3 && gone == sides, "outside: %d of %d sides go", gone, sides);
        else T(sides >= 3 && gone > 0 && gone < sides && !far_, "round her, view %d: %d of %d sides go, %d triangles behind her", k, gone, sides, far_);
    }
    // ---- random rooms, random eyes: she is seen whole; what goes hides her (Small), or her or a good part of what she sees (Wide); she in plain sight: Small
    // changes nothing; the space of an answer: never more groups than there are, nothing left at a level that is no group's
    {
        int open[2] = { 0 }, asked = 0, hidden = 0, idle = 0, plain = 0, gone = 0, none = 0, wide;
        for (k = 0; k < 160; ++k) {
            SeeView v;
            const int things = k % 7;
            RoomOf(6 + k % 12, things > 6 ? 6 : things), MakeGroups();
            for (i = 0; i < g_w.ni; ++i) g_w.inst[i].id = SHOW_THING0 + g_w.inst[i].id - 900;
            { const float yaw = Rnd(0, 6.28f), pitch = Rnd(-0.1f, 0.4f), dist = Rnd(300, 700); View(&v, yaw, pitch, dist, 60); }  // (one after the other: a call may ask for its last one first)
            for (wide = 0; wide < 2; ++wide) {
                int body[SHOW_IDS / 8 + 1] = { 0 }, blocked = 0, x, y, on;
                ShowForget(&c);
                if (!SeeAimAt(&v, wide ? 3.2f : 1.8f)) continue;
                for (i = on = 0; i < 30; ++i) on = ShowStep(&g_w, &v, &c, g_grp, g_ng, wide, 1 / 60.0f);
                open[wide] += on;
                for (y = 0; y < 14; ++y) for (x = -1; x < 7; ++x) {  // places of her body, 56 to each side as the rule has it
                    float p[3];
                    int h, a;
                    for (a = 0; a < 3; ++a) p[a] = v.right[a] * (x - 2.5f) * 16;
                    p[1] = -(0.05f + 0.9f * y / 13) * v.high;
                    h = Hides(v.eye, p, &c, 256), blocked += h != 0;
                    if (x < 0 || x > 5) continue;  // (her outline: only asked whether she is in plain sight)
                    ++asked;
                    h = Hides(v.eye, p, &c, 255), hidden += h > 0 && h != c.stand;
                }
                (void)body;
                if (!blocked) ++plain, idle += !wide && on;
                for (i = 0; i < c.n; ++i) {
                    const int id = c.one[i].id;
                    ++gone;
                    if (id == 0 || (id < SHOW_THING0 && (id >= g_ng || (g_grp[id].kind == GRP_FLOOR && !c.one[i].body && !c.one[i].quiet)))) ++none;
                }
            }
        }
        T(open[0] > 60 && open[1] >= open[0] && gone > 100, "%d views with something gone in Small, %d in Wide, %d groups", open[0], open[1], gone);
        T(hidden < asked / 1000, "%d of %d places of her body are hidden", hidden, asked);
        T(plain > 5 && !idle, "she in plain sight (%d views): Small opened %d times", plain, idle);
        T(!none, "%d groups go that may not", none);
    }
    // ---- a slow walk of the camera at 60 pictures a second: a group that comes back stays for good, it does not flicker
    {
        int turns = 0, most = 0, seen = 0, again = 0;
        for (k = 0; k < 24; ++k) {
            SeeView v;
            static unsigned char was[SHOW_IDS], dir[SHOW_IDS];
            static int last[SHOW_IDS];
            RoomOf(8 + k % 10, k % 6), MakeGroups(), ShowForget(&c), memset(was, 0, sizeof was), memset(dir, 0, sizeof dir), memset(last, 0, sizeof last);
            for (i = 0; i < g_w.ni; ++i) g_w.inst[i].id = SHOW_THING0 + g_w.inst[i].id - 900;
            for (j = 0; j < 900; ++j) {
                View(&v, 0.7f * k + 0.0006f * j + 0.001f * sinf(j * 0.9f), 0.15f, 520, 60);
                if (!SeeAimAt(&v, 3.2f)) continue;
                ShowStep(&g_w, &v, &c, g_grp, g_ng, 1, 1 / 60.0f);
                for (i = 1; i < SHOW_IDS; ++i) {
                    if (c.level[i] == was[i]) continue;
                    if ((c.level[i] > was[i]) != (dir[i] == 1)) { ++turns; if (dir[i] && j - last[i] < 28) ++again; last[i] = j, dir[i] = c.level[i] > was[i] ? 1 : 2; }
                    was[i] = c.level[i];
                }
                most = c.n > most ? c.n : most;
            }
            for (i = 1; i < SHOW_IDS; ++i) seen += dir[i] != 0;
        }
        T(seen > 30 && !again && turns < 3 * seen, "%d groups go in 24 walks of 15 s (at most %d at once), %d changes of direction, %d within half a second of the last", seen, most, turns, again);
        printf("walks: %d groups, %d changes of direction\n", seen, turns);
    }
    // ---- a thing that is no more: its place is free; what hangs on a wall that goes goes with it
    {
        const float lo[3] = { -40, -300, 1000 - 12 }, hi[3] = { 60, 0, 1000 };
        memset(&c, 0, sizeof c), g_ng = 2, memset(g_grp, 0, 2 * sizeof g_grp[0]);
        g_grp[1].kind = GRP_WALL, g_grp[1].lo[0] = -500, g_grp[1].hi[0] = 500, g_grp[1].lo[1] = -400, g_grp[1].hi[1] = 0, g_grp[1].lo[2] = g_grp[1].hi[2] = 1000, g_grp[1].n[2] = 1, g_grp[1].d = g_grp[1].d0 = g_grp[1].d1 = 1000, g_grp[1].u0 = -500, g_grp[1].u1 = 500;
        g_grp[1].area = 4e5f, g_grp[1].mid[1] = -200, g_grp[1].mid[2] = 1000;
        c.n = 2, c.one[0].id = 1, c.one[1].id = SHOW_THING0 + 3, c.level[1] = 200, c.level[SHOW_THING0 + 3] = 77;
        T(ShowHung(&c, g_grp, lo, hi) == 200, "a door in the wall: %d", ShowHung(&c, g_grp, lo, hi));
        { const float a[3] = { -40, -300, 400 }, b[3] = { 60, 0, 412 }; T(!ShowHung(&c, g_grp, a, b), "one that stands in the room stays"); }
        ShowDrop(&c, SHOW_THING0 + 3), T(c.n == 1 && c.one[0].id == 1 && !c.level[SHOW_THING0 + 3], "dropped");
        ShowDrop(&c, -1), ShowDrop(&c, SHOW_IDS), ShowDrop(&c, 0), T(c.n == 1, "no thing: nothing");
    }
    // ---- v4.7.0 FOOT: a train driver's cabin (2:C, 2:8, 2:E): floor, walls and ceiling hang together by their edges: one thing. Its floor, where the game's own floor is,
    // has a group of its own: it goes with the cabin only while the eye is under it. The top of the desk goes with the cabin: no floor of the game's is there
    {
        SeeView v;
        int floor, wall, desk, q;
        g_tn = 0, g_w.ni = 0, g_w.room.nt = 0, g_nfoot = 0;
        Level(-160, -320, 160, 320, 0);                                                                                             // 0, 1
        Up(-160, -320, 160, -320, -560, 0), Up(-160, 320, 160, 320, -560, 0), Up(-160, -320, -160, 320, -560, 0), Up(160, -320, 160, 320, -560, 0);  // 2 .. 9
        Level(-160, -320, 160, 320, -560);                                                                                          // 10, 11
        Level(-90, 90, 90, 290, -100), Up(-90, 90, 90, 90, -100, -20), Up(-90, 290, 90, 290, -100, -20);                               // 12 .. 17
        Foot(-170, -330, 170, 330, 4, 4);
        MakeGroups();
        floor = g_of[0], wall = g_of[2], desk = g_of[12];
        T(floor == g_of[1] && floor != wall && g_grp[floor].base == wall && g_grp[floor].foot && !g_grp[wall].foot && g_grp[floor].kind == GRP_FLOOR && g_grp[floor].tris == 2 && g_grp[floor].lo[0] == -160 && g_grp[floor].hi[2] == 320 && g_grp[floor].hi[1] == 0,
          "the cabin's floor: group %d of the thing %d (the wall %d), kind %d, %d triangles", floor, g_grp[floor].base, wall, g_grp[floor].kind, g_grp[floor].tris);
        T(Root(desk) == wall && !g_grp[desk].foot && !g_grp[desk].base && Root(g_of[14]) == wall, "the desk is the cabin's: %d, %d (the cabin %d)", Root(desk), Root(g_of[14]), wall);
        for (q = 2; q < 12; ++q) T(Root(g_of[q]) == wall, "the cabin's triangle %d is in group %d", q, g_of[q]);
        for (q = 0; q < 4; ++q) {
            View(&v, 1.5707963f * q, 0.2f, 620, 0), memset(&c, 0, sizeof c), ShowForget(&c);
            for (k = 0; k < 60; ++k) ShowStep(&g_w, &v, &c, g_grp, g_ng, 1, 1 / 60.0f);
            T(ShowLevel(&c, g_grp, wall) == 255 && !ShowLevel(&c, g_grp, floor) && !ShowBig(&c, g_grp, floor) && ShowLevel(&c, g_grp, desk) == 255, "looking %d: the cabin %d, its floor %d (faint %d), its desk %d", q, ShowLevel(&c, g_grp, wall), ShowLevel(&c, g_grp, floor), ShowBig(&c, g_grp, floor), ShowLevel(&c, g_grp, desk));
            View(&v, 1.5707963f * q, -0.7f, 620, 0), memset(&c, 0, sizeof c), ShowForget(&c);  // the eye far under the floor: it is in the way
            for (k = 0; k < 60; ++k) ShowStep(&g_w, &v, &c, g_grp, g_ng, 1, 1 / 60.0f);
            T(v.eye[1] > 100 && ShowLevel(&c, g_grp, wall) == 255 && ShowLevel(&c, g_grp, floor) == 255 && ShowBig(&c, g_grp, floor) == ShowBig(&c, g_grp, wall), "looking %d from %.0f under it: the cabin %d, its floor %d", q, v.eye[1], ShowLevel(&c, g_grp, wall), ShowLevel(&c, g_grp, floor));
        }
        for (i = 0, k = 1; i <= 80; ++i) {  // the eye comes up through the floor: little by little
            static float last;
            const float y = 20.0f - 0.5f * i, l = (c.eye = y, ShowFloor(&c, &g_grp[floor]));
            if (i && fabsf(l - last) > 0.03f) k = 0;
            last = l;
        }
        T(k && ShowFloor(&c, &g_grp[floor]) == 0.0f, "not at once");
    }
    // ---- v4.7.0 FOOT: a storey and a stair down from it (2:7). She goes down, the eye behind her over the storey's floor: the edge of the floor and the treads hide her legs, then all
    // of her. The user: "should only cull the outside of walls and objects": floor and treads stay, till she would be lost: then the floor shows her, half; from below it goes as a ceiling
    {
        enum { STEPS = 16 };  // 40 down and 80 on, each
        int way, floor[2], tread, table, seen = 0, kept = 0, veil = 0, under = 0, bad0 = 0, bad1 = 0, bad2 = 0, jump = 0, step;
        for (way = 0; way < 2; ++way) {  // 0: the game knows its floors; 1: it has none there (as if all were tables)
            g_tn = 0, g_w.ni = 0, g_w.room.nt = 0, g_nfoot = 0;
            Level(-900, -2000, 900, 0, 0), Up(-900, -2000, 900, -2000, -700, 0);                           // 0 .. 3: the floor, one piece with a wall behind
            Level(-900, 0, -300, 1700, 0), Level(300, 0, 900, 1700, 0);                                    // 4 .. 7: ... and it goes on beside the stairs
            for (i = 0; i < STEPS; ++i) Up(-300, 80.0f * i, 300, 80.0f * i, 40.0f * i, 40.0f * (i + 1)), Level(-300, 80.0f * i, 300, 80.0f * (i + 1), 40.0f * (i + 1));  // 8 ..: 4 a step
            Level(-900, 80.0f * STEPS, 900, 3200, 40.0f * STEPS);
            Bx(-200, -130, -900, 200, -20, -600), table = g_tn - 1;                                        // a table on the storey
            if (!way) Foot(-900, -2000, 900, 0, 0, 0), Foot(-900, 0, -300, 1700, 0, 0), Foot(300, 0, 900, 1700, 0, 0), Foot(-300, 0, 300, 80.0f * STEPS, 20, 40.0f * STEPS + 20), Foot(-900, 80.0f * STEPS, 900, 3200, 40.0f * STEPS, 40.0f * STEPS);
            MakeGroups(), floor[way] = g_of[0], tread = g_of[8 + 4 * 5 + 2];
            T(way ? !g_grp[floor[1]].foot && !g_grp[tread].foot : g_grp[floor[0]].foot && g_grp[tread].foot && !g_grp[g_of[table]].foot, "way %d: the floor %d, a tread %d, the table %d", way, g_grp[floor[way]].foot, g_grp[tread].foot, g_grp[g_of[table]].foot);
            memset(&c, 0, sizeof c), ShowForget(&c);
            for (step = 0; step < 900; ++step) {  // 15 s
                const float z = 1200.0f * step / 900, y = z > 0 ? 40.0f * (float)((int)(z / 80) + 1) : 0;
                SeeView v;
                int l, at = (int)(z / 80) * 4 + 8 + 2, gone = 0;
                static int last;
                View(&v, 0.0f, 0.25f, 800, 0);
                v.feet[0] = 0, v.feet[1] = y, v.feet[2] = z, v.eye[1] += y, v.eye[2] += z;
                ShowStep(&g_w, &v, &c, g_grp, g_ng, 1, 1 / 60.0f);
                l = ShowLevel(&c, g_grp, floor[way]);
                for (i = 0; i < STEPS; ++i) if (8 + 4 * i + 2 <= at && ShowLevel(&c, g_grp, g_of[8 + 4 * i + 2]) > 200) gone = 1;
                if (way) { bad2 += v.eye[1] < -30 && l > 200; continue; }
                if (step && v.eye[1] < -30 && abs(l - last) > 60) ++jump;
                last = l;
                if (v.eye[1] < -30) ++seen, kept += !l, veil += l > 150 && l < 200, bad0 += l >= 200, bad1 += gone;
                if (v.eye[1] > 40) ++under;
            }
        }
        printf("stairs: %d pictures with the eye over the storey: its floor stays in %d, half in %d, gone in %d, a tread gone in %d; jumps %d; without the game's floors gone in %d; under it %d\n", seen, kept, veil, bad0, bad1, jump, bad2, under);
        T(seen > 300 && kept > seen / 2 && !bad0 && !bad1 && !jump, "the floor of a storey and its stairs, from above");
        T(bad2 > 50, "the test sees the fault: %d", bad2);
        // she stands under the storey (640 below it, 600 beside the stairs): the eye over it: it shows her, half; the eye under it: it is a ceiling over both and stays
        g_tn = 0, g_w.ni = 0, g_w.room.nt = 0, g_nfoot = 0;
        Level(-900, -2000, 900, 0, 0), Level(-900, -2000, 900, 0, 640), Foot(-900, -2000, 900, 0, 0, 0), Foot(-900, -2000, 900, 0, 640, 640);
        MakeGroups();
        for (k = 0; k < 3; ++k) {
            SeeView v;
            int l, most = 0, last = 0, leap = 0;
            memset(&c, 0, sizeof c), ShowForget(&c);
            for (i = 0; i < 200; ++i) {  // 2: the eye sinks through the storey
                View(&v, 0.0f, k == 1 ? 0.1f : k ? 1.1f - 1.0f * i / 199 : 1.1f, 700, 0);
                v.feet[1] = 640, v.feet[2] = -900, v.eye[1] += 640, v.eye[2] -= 900;
                ShowStep(&g_w, &v, &c, g_grp, g_ng, 1, 1 / 60.0f), l = ShowLevel(&c, g_grp, g_of[0]);
                if (abs(l - last) > 48) leap = 1;
                last = l, most = l > most ? l : most;
            }
            T(!leap && !ShowLevel(&c, g_grp, g_of[2]) && (k == 1 ? !most : k ? !last && most > 150 && most < 200 : last > 150 && last < 200 && most == last), "she under the storey, case %d: the storey %d (most %d, leap %d), her floor %d; the eye %.0f", k, last, most, leap, ShowLevel(&c, g_grp, g_of[2]), v.eye[1]);
        }
        g_nfoot = 0;
    }
    printf("walls_group_test: %d checks, %d failed: %s\n", n, bad, bad ? "FAILED" : "PASSED");
    return bad != 0;
}
