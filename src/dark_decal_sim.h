// dark_decal_sim.h - v3.91 DECAL: blood, decals and light sprites in the Darkness, pure rules (test\dark_decal_test.c). No Windows, no device.
//
// The game draws them with its 2D batch: colours of their own, no light. The user saw Low to Ultra that way and was content: factor 1 there.
//   on a surface or in the air (blood, stains, water, smoke, dust): f = (1 - pitch) + pitch x (the player's own light at the vertex's place)
//   the world's lamps (light points outside the window): f = what the Darkness leaves of lamp glow (dark.inc DrkGlow(0): 0 in Pitch Black)
//   a veil over the picture, with no place of its own: f = 1 - pitch
// Included after dark_sim.h.
#ifndef DARK_DECAL_SIM_H
#define DARK_DECAL_SIM_H

enum { DD_SURFACE, DD_LAMP, DD_VEIL, DD_GROUPS };
typedef struct { unsigned call; unsigned char group; const char *what; } DdSite;  // call: `call 564210`
// The flush 0x564210 is called at 98 places. These 28 are proved (what they draw, their blend, who starts them); every other one is left
// alone. Left on purpose: 433EA1 the light grid (fog.inc), 42E839 / 42EE0D / 42F11A the dark clouds, 43269C the stun gun, 436B53 swirls and
// 438E8D / 43AD13 sparks (additive: a flame or a spark of their own), 45F3F5 the Tremers' shadow (it takes light away), 460B04 / 460D66
// flames, 461079 / 4614A0 the ghosts' trails, 445461 / 546593 muzzle flashes, 54611E / 5461A9 candle flames, 443838 .. 443A20 Eileen's curse
// marks (into a texture), 4F96B4 the peep hole, 431DE6 / 431FFA the loading picture, movies, HUD, maps, menus, text and screen effects.
static const DdSite kDdSite[] = {
    { 0x43043A, DD_SURFACE, "blood drops on the floor" },
    { 0x430E6B, DD_SURFACE, "blood bursts" },
    { 0x477717, DD_SURFACE, "blood pools" },
    { 0x45EBD2, DD_SURFACE, "decals (stains of the Wall Ghosts, Tremers)" },
    { 0x46185D, DD_SURFACE, "the Wall Ghosts' stain on the wall" },
    { 0x461BB7, DD_SURFACE, "the Wall Ghosts' stain on the wall" },
    { 0x45FDE9, DD_SURFACE, "Wall Men on their wall" },
    { 0x45FFE7, DD_SURFACE, "Wall Men on their wall" },
    { 0x46064D, DD_SURFACE, "Wall Men on their wall" },
    { 0x4607A8, DD_SURFACE, "Wall Men on their wall" },
    { 0x45F1C5, DD_SURFACE, "the flat crawlers (type 1)" },
    { 0x45F716, DD_SURFACE, "the flat crawlers (type 1)" },
    { 0x434AFF, DD_SURFACE, "falling drops" },
    { 0x435C3F, DD_SURFACE, "splashes at the feet, running water" },
    { 0x432B31, DD_SURFACE, "the water of the Water Prison" },
    { 0x43CD6F, DD_SURFACE, "mist and rain of the Water Prison" },
    { 0x4318B9, DD_SURFACE, "the pool of the last fight" },
    { 0x437ED9, DD_SURFACE, "dust in the air" },
    { 0x439B66, DD_SURFACE, "smoke" },
    { 0x43B737, DD_SURFACE, "puffs" },
    { 0x54DAC3, DD_LAMP, "the cars' lamps outside the window" },
    { 0x54DEF1, DD_LAMP, "the street lamps outside the window" },
    { 0x4337BD, DD_VEIL, "a stage's veil over the picture" },
    { 0x54C892, DD_VEIL, "the window frame" },
    { 0x54C99E, DD_VEIL, "the window frame" },
    { 0x54CA72, DD_VEIL, "the window frame" },
    { 0x54CB38, DD_VEIL, "the window frame" },
    { 0x54CBEE, DD_VEIL, "the window frame" },
};
#define DD_SITES ((int)(sizeof kDdSite / sizeof kDdSite[0]))
static int DdFind(unsigned ret)  // by the return address
{
    int i;
    for (i = 0; i < DD_SITES; ++i) if (kDdSite[i].call + 5 == ret) return i;
    return -1;
}

// v3.91.3 SKY: what drifts in the air, all through the picture, in front of things and of the sky alike. In Pitch Black our fogs are black layers over it:
// one on the sky takes nearly all of it, on a house near by hardly any, and so the house stands out from a black sky by the dust's light alone (8 levels
// of 255 against 0: test\fogedge_test.c TestDust). Under a fog of ours only a quarter of its light is left: at most 2 levels between the two.
// JOIN: Low .. Ultra the same, as far as the sky is dark there (sky: DrkFog, 1 as the game's .. 0 black): the dust's whole light stood before Ultra's sky
#define DD_AIR_FOG 0.25f
static float DdAir(unsigned call, float fog, float sky)  // fog: how much of our fog is there, 0 .. 1 (0: Fog Off: nothing taken)
{
    return call == 0x437ED9 || call == 0x43CD6F ? 1.0f - (1.0f - DD_AIR_FOG) * DsSat(fog) * (1.0f - DsSat(sky)) : 1.0f;
}
// the blend (the flush's first argument, the low byte): 1 = the colour is light on the picture (0x44 / 0x64 laid over it, 0x48 added to it).
// 0x42 takes light away (the first coat of a blood pool, shadows): black stays black, so it keeps its colour. Any other: left alone
static int DdScales(unsigned blend) { blend &= 0xFF; return blend == 0x44 || blend == 0x64 || blend == 0x48; }

// ---------------------------------------------------------------- a vertex's place in the world
// The game's matrix (0x55BF50, row vectors) takes a place to the PS2's screen: x / w, y / w, z / w; a batch in space 0 or 2 holds those three,
// x and y less 2048 and half the canvas. So its inverse gives the place back. 0 = no inverse
static int DdInvert(const float m[16], double o[16])
{
    double a[4][8];
    int i, j, k;
    for (i = 0; i < 4; ++i) for (j = 0; j < 4; ++j) a[i][j] = m[4 * i + j], a[i][4 + j] = i == j;
    for (i = 0; i < 4; ++i) {
        int p = i;
        for (k = i + 1; k < 4; ++k) if (fabs(a[k][i]) > fabs(a[p][i])) p = k;
        if (!(fabs(a[p][i]) > 1.0e-12 && fabs(a[p][i]) < 1.0e30)) return 0;
        for (j = 0; j < 8; ++j) { const double t = a[i][j]; a[i][j] = a[p][j], a[p][j] = t; }
        for (j = 7; j >= i; --j) a[i][j] /= a[i][i];
        for (k = 0; k < 4; ++k) {
            const double f = a[k][i];
            if (k != i) for (j = i; j < 8; ++j) a[k][j] -= f * a[i][j];
        }
    }
    for (i = 0; i < 4; ++i) for (j = 0; j < 4; ++j) o[4 * i + j] = a[i][4 + j];
    return 1;
}
static int DdWorld(const double inv[16], double x, double y, double z, float p[3])  // 0 = no place (behind everything, or nonsense)
{
    double h[4];
    int j;
    for (j = 0; j < 4; ++j) h[j] = x * inv[j] + y * inv[4 + j] + z * inv[8 + j] + inv[12 + j];
    if (!(fabs(h[3]) > 1.0e-12)) return 0;
    for (j = 0; j < 3; ++j) {
        h[j] /= h[3];
        if (!(fabs(h[j]) < 1.0e6)) return 0;
        p[j] = (float)h[j];
    }
    return 1;
}

// ---------------------------------------------------------------- the light and the factor
// the player's own light at a place, 0 .. 1 a colour: the largest pool of candles, Torch and zap (as the rooms take them), plus the lantern
static void DdLight(const DsLamp *l, int n, const DsCarry *c, const float *p, float out[3])
{
    float q = 0.0f, k = 0.0f;
    int i;
    for (i = 0; i < n; ++i)
        if (l[i].own) {
            const float v = DsPool(&l[i], p);
            if (v > q) q = v;
        }
    if (c && c->on && c->r > 1.0f && c->r < 1.0e6f) {
        const float x = (p[0] - c->p[0]) / c->r, y = (p[1] - c->p[1]) / c->r, z = (p[2] - c->p[2]) / c->r, d = 1.0f - (x * x + y * y + z * z);
        if (d > 0.0f) k = d * d;
    }
    for (i = 0; i < 3; ++i) out[i] = DsSat(q + (k > 0.0f ? c->rgb[i] * k : 0.0f));
}
static float DdFactor(float pitch, float light) { return (1.0f - pitch) + pitch * light; }
static unsigned DdColour(unsigned c, const float f[3])  // 0xAARRGGBB; the alpha stays (how much is covered does not change)
{
    unsigned o = c & 0xFF000000u;
    int i;
    for (i = 0; i < 3; ++i) {
        const int s = 16 - 8 * i;
        o |= (unsigned)((float)(c >> s & 0xFF) * DsSat(f[i]) + 0.5f) << s;
    }
    return o;
}
#endif
