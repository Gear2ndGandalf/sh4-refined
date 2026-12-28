// v3.94.0 CAM: the eyes of Eileen's first-person body in Room 302, the calls (pure parts: ebody_cam_sim.h; the contract:
// ebody_env.h). Included by room302.inc after hbody.inc and ebody_rows.inc. Reads the body record g_hy (built, hidden, pos,
// still), the tick's input g_eb and her rows EyVal / EyRowOn. No hook and no game write but the step sound's phase.
//   camera task   EcEye (0x500A29), then EcPush (0x4FFBB3): the camera of the next frame
//   player task   ebody.inc places her behind EcDrawn's point, 0x52E980 builds the pose, then EcTick
//   draw          EcFold in the bone build
#define EC_STEP_PHASE_AT 0x1083544  // the game's step sound plays when this passes pi (0x4FFC40)
typedef void *(__cdecl *EcsFnBone)(void *skel, int bone);              // 0x55C370
typedef void(__cdecl *EcsFnBonePos)(void *bone, float *out);           // 0x419F70: world x, y, z, w
typedef void *(__cdecl *EcsFnLine)(float *out, const float *line, float chance);  // 0x5635F0: the first polygon on a line
typedef void(__cdecl *EcsFnPlane)(const void *poly, float *plane);     // 0x41F360
static EcsState g_ecs;                     // zero at every build and end (EcReset)
static EcsRing g_ecsPush;                  // kept over a rebuild and over a visit, as Playable Eileen does: the camera drawn first is still one of these
static float g_ecsFx, g_ecsFz = 1.0f;      // her body's facing on the last tick
static float g_ecsBase[2];                 // the player's point (x, z) of the last eye, less the wall guard
static int g_ecsXZ;                        // the last eye is ours in x and z: its camera gets the feel and is kept

static EcsSet EcSet(void)
{
    EcsSet s;
    s.eyeH = EyVal(EYK_EYE), s.ahead = EyVal(EYK_AHEAD), s.follow = EyVal(EYK_FOLLOW);
    s.feel = EyVal(EYK_FEEL), s.nearc = EyVal(EYK_NEAR);
    return s;
}
static void EcReset(void) { memset(&g_ecs, 0, sizeof g_ecs); }

// ---------------------------------------------------------------- the camera task
// 0x500A29: worked out there and then from this tick's look (a tick later the view would swim when she looks up and down).
// xyz comes with the game's own eye; without a body only the height is hers. 0 = the game's eye (Eye Height Game, the row
// Off, the opening nightmare: asked here, the last tick's answer may be of another room).
static int EcEye(float *xyz)
{
    const EcsSet s = EcSet();
    g_ecsXZ = 0;
    if (!EyRowOn() || !(s.eyeH > 0.0f) || HyJoseph((int)HY_STAGE, HY_VARIANT, HY_FLAGS)) return 0;
    g_ecsXZ = EcsEye(&g_ecs, &s, g_hy.built, HY_VIEW + 8, (const float *)(HY_P + 0x40), g_ecsFx, g_ecsFz, g_eb.dt, xyz, g_ecsBase);
    return 1;
}
// 0x4FFBB3: the feel goes on the camera handed to the next frame only, never on the game's view (a drawn camera changed late
// made the room bob against itself). 1 = push out.
static int EcPush(const float *m, float *out)
{
    if (!g_hy.built || !g_ecsXZ || HY_STAGE != 1 || m != HY_VIEW) return 0;
    if (EyVal(EYK_FEEL) > 0.0f && !g_hy.hidden) EcsFeelView(&g_ecs, m, out);
    else memcpy(out, m, 64);
    EcsPushAdd(&g_ecsPush, out, g_ecsBase, m);
    return 1;
}

// ---------------------------------------------------------------- the player task
// The push the camera came from: p2 = the player's point its eye was made from (x, z), fwd2 = its level facing (x, z)
// without the feel. 0 = none of ours: then p2 is the player's point now and fwd2 the camera's own facing.
static int EcDrawn(const float *cam, float *p2, float *fwd2)
{
    const EcsPush *e = EcsPushOf(&g_ecsPush, cam);
    const float yaw = HyYaw(e ? e->clean : cam, *(const float *)(HY_P + 0xA4));
    p2[0] = e ? e->base[0] : *(const float *)(HY_P + 0x40);
    p2[1] = e ? e->base[1] : *(const float *)(HY_P + 0x48);
    fwd2[0] = sinf(yaw), fwd2[1] = cosf(yaw);
    return e != NULL;
}
static int EcBone(int b, float *out)
{
    void *skel = *(void **)(HY_P + 0x1B0), *bone = skel ? ((EcsFnBone)0x55C370)(skel, b) : NULL;
    if (!bone) return 0;
    ((EcsFnBonePos)0x419F70)(bone, out);
    return HyFinite(out[0]) && HyFinite(out[1]) && HyFinite(out[2]);
}
static void EcWall(const EcsSet *s, float hx, float hz)  // both buffers and the plane: 16-byte aligned (the game's SSE)
{
    __declspec(align(16)) float line[8], hit[8], plane[4];
    const float *p = (const float *)(HY_P + 0x40);
    const void *poly;
    EcsWallLine(p, s->eyeH, hx, hz, line);
    if ((poly = ((EcsFnLine)0x5635F0)(hit, line, 1.0f)) != NULL) ((EcsFnPlane)0x41F360)(poly, plane);
    EcsWallSet(&g_ecs, p, line[1], poly ? plane : NULL);
}
// after 0x52E980 built the pose (g_hy.pos, .still and .hidden are of this tick): f = her body's facing, d = the tick's travel
static void EcTick(float fx, float fz, float dx, float dz)
{
    const EcsSet s = EcSet();
    const float floorY = *(const float *)(HY_P + 0x44) + HY_FLOOR;
    const int walks = g_hy.still < 3 && *(const int *)(HY_P + 0x3B8) != 0;
    __declspec(align(16)) float head[4], toe[4];
    float p2[2], f2[2];
    const int okHead = EcBone(HY_HEAD_BONE, head);
    int step = 0;
    g_ecsFx = fx, g_ecsFz = fz;
    if (EcBone(24, toe)) step |= EcsToe(&g_ecs, 0, floorY - toe[1], walks);
    if (EcBone(22, toe)) step |= EcsToe(&g_ecs, 1, floorY - toe[1], walks);
    g_ecs.steps += (unsigned)step;
    if (okHead) {
        float h[3];
        EcsHeadWay(head, g_hy.pos, fx, fz, h);
        EcsFollow(&g_ecs, &s, h, g_eb.dt);
    }
    if (!(s.feel > 0.0f) || !okHead) {
        EcsFeelRest(&g_ecs);
    } else {
        // the game's bob is off (EcBobMul) and with it the step sound: its phase is held, and let go when a toe comes down
        if (!g_hy.hidden) *(float *)EC_STEP_PHASE_AT = step ? ECS_STEP_PHASE : 0.0f;
        EcsFeel(&g_ecs, s.feel, g_eb.yawRate, fx, fz, dx, dz, g_eb.dt, g_eb.fps);  // v3.96.0 FEEL: fps
    }
    EcDrawn(HY_DRAWN, p2, f2);  // the view's facing, not her body's, which trails a turn
    EcWall(&s, f2[0], f2[1]);
}
static float EcBobMul(void)  // the table's bobMul, after show / hide: 0 while the feel runs, else the game's bob
{
    return g_hy.built && !g_hy.hidden && EyVal(EYK_FEEL) > 0.0f ? 0.0f : HY_STOCK_BOBMUL;
}

// ---------------------------------------------------------------- the draw
// f: her body's facing of the pose. 0 = nothing folded (Hide Head is Off): then there is nothing for HyUnfold.
static int EcFold(float *mats, unsigned n, float fx, float fz, float saved[HY_FOLD_N][16])
{
    return EyVal(EYK_HEAD) != 0.0f ? EcsFold(mats, n, fx, fz, saved) : 0;
}
