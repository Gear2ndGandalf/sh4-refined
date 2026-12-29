// ================================================================ v3.91 BODY: people and monsters in the Darkness, and the carried light on them
// The rules: dark_body_sim.h. This file: four places in the game's figure draw, each passed on (test\dark_body_host_test.c runs the game's own
// draw with them). Included after dark.inc. Every figure, the weapon in the hand, the moving things of events and the pick-ups that lie in
// a room (EventObjectDraw 0x4CF350) go this way (ModelDraw 0x55C650); rooms, doors and props do not (dark.inc).
//
//   0x55C7BB `mov [12E4170], ecx` and 0x55C7C9 `call 429F70`, right before and behind the draw in ModelDraw (ebx = the model): the game has
//            handed its lights to the draw module; ours go in before and out behind it, the room's own point lights fade there with Pitch
//            Black. Nothing is ever entered in the game's table. The draw itself, 0x55C7C1 `call 429FA0`, stays as it is: Playable Eileen
//            (1.34, curse marks) puts its own call there and asks for the game's bytes first
//   0x4296F0 `call 426AE0`: the three directions' colours, fetched anew for each part list: x f; with them the ambient [F4E6D0] and the
//            strength of the highlight [F63718], both filled anew by the game before the next figure
//   0x429553 `call 4287F0`: one part. A self-lit part (mode 1: colour = constant c1, white): c1 x glow (DrbSelfLit); a part with the round highlight
//            (mode 4: a fixed colour in the part, +80 .. +88): x shine. Both as they were behind that one part
// Off, lifted by a vision, no room drawn dark, one of Refined's own redraws (Echo Doubles, heat, glows, depth): the four only pass on.
// Item views and figures in menus: dark.inc's gate says no. A fault: off for this session, the figures as the game draws them.
#include "dark_body_sim.h"
#include "playas_me.h"  // v3.102.0 PLAYAS

static const Site kDrbS[] = {
    { 0x55C7B4, { 0x8D, 0x83, 0xB4, 0x00, 0x00, 0x00, 0x50, 0x89, 0x0D, 0x70, 0x41, 0x2E, 0x01 }, 13 },  // lea eax, [ebx + B4]; push eax; mov [12E4170], ecx
    { 0x4296E9, { 0x6A, 0x00, 0x68, 0x30, 0x29, 0xF5, 0x00, 0xE8, 0xEB, 0xD3, 0xFF, 0xFF, 0x83, 0xC4, 0x10 }, 15 },                                // push 0; push F52930; call 426AE0
    { 0x429550, { 0x8B, 0x06, 0x50, 0xE8, 0x98, 0xF2, 0xFF, 0xFF, 0x83, 0xC4, 0x04, 0x83, 0xC6, 0x04, 0x4F }, 15 },                                // mov eax, [esi]; push eax; call 4287F0
    { 0x55C7C6, { 0x83, 0xC4, 0x04, 0xE8, 0xA2, 0xD7, 0xEC, 0xFF }, 8 }, { 0x55C7C1, { 0xE8 }, 1 },  // add esp, 4; call 429F70; the draw: some call (the game's or Playable Eileen's)
    { 0x429F70, { 0x6A, 0x00, 0xE8, 0x79, 0xDC, 0xFF, 0xFF, 0x59, 0xC3 }, 9 },
    { 0x55C650, { 0x55, 0x8B, 0xEC, 0x83, 0xE4, 0xF0, 0x83, 0xEC, 0x24, 0x53, 0x8B, 0x5D, 0x08 }, 13 },                                            // ModelDraw: ebx = the model
    { 0x55D010, { 0x55, 0x8B, 0xEC, 0x8B, 0x45, 0x08, 0x8B, 0x08, 0x89, 0x0D, 0xA0, 0x73, 0x2E, 0x01 }, 14 },                                      // its place to [12E73A0]
    { 0x42960E, { 0xD9, 0x1D, 0x18, 0x37, 0xF6, 0x00 }, 6 },                                                                                       // the highlight's strength
    { 0x428020, { 0xA1, 0x24, 0x62, 0x3D, 0x01, 0x8B, 0x0D, 0x28, 0x62, 0x3D, 0x01, 0x8B, 0x15, 0x2C, 0x62, 0x3D, 0x01, 0xA3, 0xD0, 0xE6, 0xF4, 0x00 }, 22 },  // the ambient
    { 0x428820, { 0x0F, 0xB6, 0x43, 0x40, 0x03, 0xD3, 0x48, 0x83, 0xF8, 0x03 }, 10 },                                                              // a part's mode: +40, 1 .. 4
    { 0x428BD3, { 0xD9, 0x83, 0x80, 0x00, 0x00, 0x00 }, 6 },                                                                                       // mode 4's colour: +80 ..
    { 0x405252, { 0x68, 0x3C, 0xF2, 0x5F, 0x00, 0x6A, 0x00, 0x50 }, 8 },                                                                           // c0, c1 from 5FF23C
    { 0x42A280, { 0x55, 0x8B, 0xEC, 0x83, 0xE4, 0xF0, 0x83, 0xEC, 0x44, 0x53, 0x56, 0x57, 0xE8, 0xDF, 0xFE, 0xFF, 0xFF }, 17 },                    // a light into the draw module
    { 0x42A800, { 0x53, 0x8B, 0x5C, 0x24, 0x08, 0x56, 0x57, 0x8B, 0xF3, 0x33, 0xFF, 0xC1, 0xE6, 0x04 }, 14 },                                            // ... and out of it
    { 0x4260E0, { 0x55, 0x8B, 0xEC, 0x8B, 0x45, 0x08, 0x56, 0x8D, 0x34, 0x80 }, 10 },                                                              // ... its colour
    { 0x426BE0, { 0x55, 0x8B, 0xEC, 0x53, 0x8B, 0x5D, 0x08, 0x56, 0x8D, 0x14, 0x9B, 0xC1, 0xE2, 0x05, 0x57, 0x8D, 0xB2, 0x20, 0xDA, 0xF3, 0x00 }, 21 },     // a point light into one place of it
    { 0x426010, { 0x55, 0x8B, 0xEC, 0x8B, 0x45, 0x08, 0x8D, 0x04, 0x80, 0xC1, 0xE0, 0x05, 0xC7, 0x80, 0x20, 0xDA, 0xF3, 0x00 }, 18 },                       // ... a place empty again
    { 0x4269D4, { 0xBE, 0x20, 0xDA, 0xF3, 0x00 }, 5 }, { 0x426A14, { 0x81, 0xFE, 0x20, 0xE4, 0xF3, 0x00 }, 6 },                                       // the choice looks at all sixteen
    { 0x55D69F, { 0x8B, 0x86, 0xB0, 0x00, 0x00, 0x00, 0x83, 0xF8, 0xFF }, 9 },                                                                     // the table's +B0: its number there
};
#define DRB_SITES ((int)(sizeof kDrbS / sizeof kDrbS[0]))
#define DRB_OWN 8  // our places in the draw module (DrbRoomLights)
static int g_drbIn, g_drbFault;
static struct { int on, amb, n, dim; float f, shine, glow, a[3], c[8][3], fill[3]; } g_drb;  // the figure that is being drawn

static void DrbTint(int k, const float *rgb, float w);
static void DrbTake(void)  // our lights out of the draw module, the ambient back
{
    float *const a = (float *)0xF4E6D0;
    int k;
    g_drb.on = 0;
    if (g_drb.amb) g_drb.amb = 0, a[0] = g_drb.a[0], a[1] = g_drb.a[1], a[2] = g_drb.a[2];
    while (g_drb.n > 0) ((void(__cdecl *)(int))0x426010)(DRB_OWN + --g_drb.n);
    for (k = 0; g_drb.dim; ++k) if (g_drb.dim >> k & 1) g_drb.dim &= ~(1 << k), DrbTint(k, g_drb.c[k], 1.0f);
}
static void DrbDie(const char *where)
{
    if (g_drbFault++) return;
    __try {
        DrbTake();
    } __except (EXCEPTION_EXECUTE_HANDLER) {
    }
    g_drb.on = g_drb.n = g_drb.amb = g_drb.dim = 0;
    LogAnomaly("darkness", "a fault %s: people and monsters keep the game's own light for this session", where);
}
static int DrbIsPlayer(const BYTE *model)  // her own model, or a thing that hangs on it (the weapon in the hand): the top of its bones' parents
{
    const BYTE *const her = g_drkCarrier ? g_drkCarrier : *(const BYTE *const volatile *)(0x10A0F20 + 0x1B0), *b = model;
    int i;
    for (i = 0; i < 64 && b && b != her; ++i) b = *(const BYTE *const *)(b + 0x50);
    return (her && b == her) || PaIsMyModel(model);  // v3.102.0 PLAYAS: or the being that is played: the lantern hangs where Henry would stand
}
// The draw module keeps sixteen lights (0xF3DA20, 0xA0 bytes each: +0 kind, 2 = a point light; +60 its colour) and shows a figure the four strongest
// point lights of all sixteen. The game fills only the first eight, two for a lamp: a lamp that finds no second one stays there without an
// owner, and shines (a fault of the game that we leave alone). Ours use DRB_OWN .. + 3, so no lamp loses its place to them.
static void DrbTint(int k, const float *rgb, float w)
{
    static __declspec(align(16)) float s_c[4];
    s_c[0] = rgb[0] * w, s_c[1] = rgb[1] * w, s_c[2] = rgb[2] * w, s_c[3] = 1.0f;
    ((void(__cdecl *)(int, const float *))0x4260E0)(k, s_c);
}
static void DrbRoomLights(const BYTE *model, float pitch)  // the room's point lights in the draw module x 1 - pitch; her own (Torch, stun gun, shots) stays
{
    const int own = *(volatile DWORD *)0x10A5090 == 0x10A5040 ? *(volatile int *)0x10A5094 : -1;
    BYTE *const mine = own >= 0 && own < 32 ? (BYTE *)(ULONG_PTR)(0x12E4280u + 0xC0u * (unsigned)own) : NULL;
    int h = mine && mine[0xB8] ? *(int *)(mine + 0xB0) : -1, keep, k;
    if (pitch >= 1.0f && mine && mine[0xB8] && *(int *)(mine + 0x30) == 3 && h < 0 && !(model[0xE4] & 0x19) && *(float *)(mine + 0x50) < 1.5f * *(float *)(mine + 0x38)) {
        // hers found no place among the nearer lamps, which are out now: one of them makes room
        int i;
        for (i = 0; i < 32; ++i) {
            BYTE *const s = (BYTE *)(ULONG_PTR)(0x12E4280u + 0xC0u * (unsigned)i);
            if (i == own || !s[0xB8] || *(int *)(s + 0x30) != 3 || *(int *)(s + 0xB0) < 0) continue;
            ((void(__cdecl *)(int))0x42A800)(*(int *)(s + 0xB0)), *(int *)(s + 0xB0) = -1;  // (as the game does it; it hands all over again for the next figure)
            break;
        }
        h = *(int *)(mine + 0xB0) = ((int(__cdecl *)(const void *))0x42A280)(mine);
    }
    keep = h >= 0 && h < 8 ? *(const int *)(ULONG_PTR)(0xF8D618u + 16u * (unsigned)h) : -1;
    for (k = 0; k < DRB_OWN; ++k) {
        BYTE *const e = (BYTE *)(ULONG_PTR)(0xF3DA20u + 0xA0u * (unsigned)k);
        if (k == keep || (*(const int *)e != 2 && *(const int *)e != 3)) continue;
        memcpy(g_drb.c[k], e + 0x60, 12), g_drb.dim |= 1 << k;
        DrbTint(k, g_drb.c[k], 1.0f - pitch);
    }
}
static void DrbAdd(const DrbLight *l)
{
    static __declspec(align(16)) float s_p[4], s_c[4];
    memcpy(s_p, l->p, 12), s_p[3] = 1.0f, memcpy(s_c, l->rgb, 12), s_c[3] = 1.0f;
    ((void(__cdecl *)(int, const float *, const float *, float, float))0x426BE0)(DRB_OWN + g_drb.n++, s_p, s_c, l->n, l->r);
}
// v3.93.1 BODY: where a figure stands. In play the game hands the place over (its model's own). In a cutscene the tracks move the bones and the model
// itself stays at 0 0 0, so its people and doors were lit as if they stood there: out of the lantern's reach. There: its bones.
// The scene's models: the list 1077460, how many 10774A8 (as LanFigure in lantern.inc reads it)
static int DrbInScene(const BYTE *model)
{
    const int n = *(volatile int *)0x10774A8;
    int i;
    if (n < 1 || n > 16) return 0;
    for (i = 0; i < n; ++i) {
        const BYTE *const t = *(const BYTE *const *)(ULONG_PTR)(0x1077460u + 4u * (unsigned)i), *const *const top = t ? *(const BYTE *const *const *)(t + 0x400) : NULL;
        if (top && *top == model) return 1;
    }
    return 0;
}
static const float *DrbPlace(const BYTE *model)
{
    static float s_at[3];
    const float *const at = (const float *)0x12E73A0, *m;
    const BYTE *file;
    int n, box, i, k;
    if (*(volatile int *)0xFD5C20 != 1 || !model || !DrbInScene(model)) return at;
    file = *(const BYTE *const *)(model + 0xB4), m = *(const float *const *)(model + 0xC0);
    if (!file || !m || (n = DsI(file + 12)) < 1 || n > 128) return at;
    if (n >= 22) {  // people: the hips, over the lowest of the joints
        static const int kLow[] = { 2, 3, 4, 5, 6, 7, 8, 11 };
        const float *const l = m + 16 * 5 + 12, *const r = m + 16 * 2 + 12;
        s_at[0] = .5f * (l[0] + r[0]), s_at[2] = .5f * (l[2] + r[2]), s_at[1] = -1.0e6f;
        for (i = 0; i < (int)(sizeof kLow / sizeof kLow[0]); ++i) if (m[16 * kLow[i] + 13] > s_at[1]) s_at[1] = m[16 * kLow[i] + 13];
    } else {  // a door hangs on its hinge: the middle of the model's box counts
        float q[3] = { 0, 0, 0 };
        box = DsI(file + 0x60);
        for (i = 0; box > 0 && i < 8; ++i) for (k = 0; k < 3; ++k) q[k] += .125f * ((const float *)(file + box))[4 * i + k];
        for (k = 0; k < 3; ++k) s_at[k] = m[12 + k] + q[0] * m[k] + q[1] * m[4 + k] + q[2] * m[8 + k];
        s_at[1] += DRB_MID;  // (the rules look so far above the place)
    }
    return DrbSane(s_at) ? s_at : at;
}
static int LanWho(const BYTE *m);                          // lantern.inc: she, or what she holds
static void LanSeen(const BYTE *m);                       // v3.95.1 FRONT: ... others, whom the flame keeps clear of
static void LanMark(int spared), LanMarkEnd(void);         // ... the lantern's shadow spares people
static void LanMarkShade(const BYTE *model);              // v3.99.0 SHADE2: ... and a kept shadow on shade floor its own figure (whatever the Darkness does)
static void DrbBegin(const BYTE *model)  // 1 = this figure is drawn in the dark
{
    static int s_said;
    DrbFigure w;
    const float *at;
    float glow;
    int i, self;
    if (g_drkIn != 3 || g_gvGlow || g_thMode || g_fxDipOvr || !DrkPicture()) return;
    self = DrbIsPlayer(model);
    LanMark(self || DsI(*(const BYTE *const *)(model + 0xB4) + 12) > DRB_OBJ_BONES || LanWho(model));  // v3.93.1 BODY
    if (!self && DsI(*(const BYTE *const *)(model + 0xB4) + 12) > DRB_OBJ_BONES && !LanWho(model)) LanSeen(model);  // v3.95.1 FRONT
    if (!DrbSane(at = DrbPlace(model))) return;  // v3.93.1 BODY: (was 12E73A0)
    DrbFigureOf(&g_drkNow, g_drkF.lamp, g_drkF.n, g_drkF.lamps + g_drkF.own, g_drkF.candles, &g_drkCarry, at, self, &w);
    glow = DrbSelfLit(&g_drkNow, DsI(*(const BYTE *const *)(model + 0xB4) + 12), self, w.shine);
    if (glow == 1.0f && DrbNothing(&g_drkNow, &w)) return;
    g_drb.f = w.f, g_drb.shine = w.shine, g_drb.glow = glow, g_drb.on = 1;
    memcpy(g_drb.fill, w.fill, 12);  // v3.91.3 FILL
    if (g_drkNow.pitch > 0.0f) DrbRoomLights(model, DsSat(g_drkNow.pitch));
    for (i = 0; i < w.n; ++i) DrbAdd(&w.l[i]);
    if (!s_said && self) {
        s_said = 1;
        LogV("darkness: figures too: the player's light x %.2f, highlights x %.2f, %d light(s) of her own added, %.3f thrown back by the room", w.f, w.shine, g_drb.n, DsMax3(w.fill[0], w.fill[1], w.fill[2]));
    }
}
static void StwFigBefore(const BYTE *model), StwFigAfter(void);  // v3.95.1 WALL2: walls_fig.inc: walls that are a figure (whatever the Darkness does)
static void __cdecl DrbBefore(const BYTE *model)
{
    StwFigBefore(model);  // v3.95.1 WALL2
    LanMarkEnd();  // v3.93.1 BODY: (as the next line)
    if (g_drb.on) {  // the last draw never came back to 55C7C9: only our own lights are still there, the game has filled in all the rest anew
        g_drb.on = g_drb.amb = g_drb.dim = 0;
        while (g_drb.n > 0) ((void(__cdecl *)(int))0x426010)(DRB_OWN + --g_drb.n);
    }
    if (g_drbFault) return;
    __try {
        DrbBegin(model);
        LanMarkShade(model);  // v3.99.0 SHADE2
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        DrbDie("before a figure was drawn");
    }
}
static void __cdecl DrbAfter(void)  // 55C7C9: was `call 429F70`
{
    StwFigAfter();  // v3.95.1 WALL2
    LanMarkEnd();  // v3.93.1 BODY
    if (g_drb.on) DrbTake();
    ((void(__cdecl *)(void))0x429F70)();
}
static __declspec(naked) void hkDrbBefore(void)  // 55C7BB: was `mov [12E4170], ecx`; ebx = the model; the draw's argument is pushed already
{
    __asm {
        mov ds:[0x12E4170], ecx
        push ebx
        call DrbBefore
        add esp, 4
        ret
    }
}
static void __cdecl DrbDir(float *dst, int i)  // 4296F0: was `call 426AE0`: three rows of colours (the fourth number of a row is not ours)
{
    float *const a = (float *)0xF4E6D0;
    int k;
    ((void(__cdecl *)(float *, int))0x426AE0)(dst, i);
    if (!g_drb.on) return;
    for (k = 0; k < 12; ++k) if ((k & 3) != 3) dst[k] *= g_drb.f;
    if (!g_drb.amb) g_drb.amb = 1, memcpy(g_drb.a, a, 12);  // (both part lists of a figure come by here, its ambient is filled once)
    DrbAmbient(g_drb.a, g_drb.f, g_drb.fill, a);  // v3.91.3 FILL (was a x f)
    *(float *)0xF63718 *= g_drb.shine;
}
static void __cdecl DrbPart(BYTE *part)  // 429553: was `call 4287F0`
{
    const int mode = g_drb.on ? part[0x40] : 0;
    void *const dev = DEV;
    if (mode == 1 && dev && g_drb.glow != 1.0f) {
        static __declspec(align(16)) float s_c[4];
        s_c[0] = s_c[1] = s_c[2] = g_drb.glow, s_c[3] = 1.0f;
        ((DrkConst_t)VT(dev, DRKV_SETVSC))(dev, 1, s_c, 1);
        __try {
            ((void(__cdecl *)(void *))0x4287F0)(part);
        } __finally {
            ((DrkConst_t)VT(dev, DRKV_SETVSC))(dev, 1, (const void *)0x5FF24C, 1);
        }
    } else if (mode == 4 && g_drb.shine != 1.0f) {
        float *const c = (float *)(part + 0x80), b[3] = { c[0], c[1], c[2] };
        __try {
            c[0] = b[0] * g_drb.shine, c[1] = b[1] * g_drb.shine, c[2] = b[2] * g_drb.shine;
            ((void(__cdecl *)(void *))0x4287F0)(part);
        } __finally {
            c[0] = b[0], c[1] = b[1], c[2] = b[2];
        }
    } else ((void(__cdecl *)(void *))0x4287F0)(part);
}

static const struct { DWORD va; int site, at, len; const void *to; } kDrbCall[4] = {
    { 0x55C7BB, 0, 7, 6, (const void *)hkDrbBefore }, { 0x55C7C9, 3, 3, 5, (const void *)DrbAfter },
    { 0x4296F0, 1, 7, 5, (const void *)DrbDir }, { 0x429553, 2, 3, 5, (const void *)DrbPart },
};
static void DrbInstall(void)  // the start: all four places or none
{
    int i, k;
    for (i = 0; i < DRB_SITES; ++i)
        if (!SiteOk(&kDrbS[i])) {
            const BYTE *const p = (const BYTE *)(ULONG_PTR)kDrbS[i].va;
            LogAnomaly("darkness", "people and monsters: %08lX is not the game's code (%02X %02X %02X %02X %02X): nothing changed there, they keep the game's own light (another mod?)",
                       kDrbS[i].va, p[0], p[1], p[2], p[3], p[4]);
            return;
        }
    for (i = 0; i < 4; ++i)
        if (!PokeBranch(kDrbCall[i].va, 0xE8, kDrbCall[i].to, kDrbCall[i].len)) {
            for (k = i - 1; k >= 0; --k) Poke(kDrbCall[k].va, kDrbS[kDrbCall[k].site].stock + kDrbCall[k].at, kDrbCall[k].len);
            g_drbFault = 1;  // (a call that could not be put back only passes on)
            LogAnomaly("darkness", "people and monsters: %08lX could not be written: they keep the game's own light for this session", kDrbCall[i].va);
            return;
        }
    g_drbIn = 1;
    LogV("darkness: people and monsters: the calls at 0055C7BB, 0055C7C9, 004296F0 and 00429553 are in; they pass on while the Darkness is not drawn");
}
