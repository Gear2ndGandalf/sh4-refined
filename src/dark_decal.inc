// ================================================================ v3.91 DECAL: blood, decals and light sprites in the Darkness
// The rules and the list of places: dark_decal_sim.h (test\dark_decal_test.c runs the game's own drawing with this file).
//
// 28 of the 98 `call 564210` (the 2D batch flush, cdecl, 14 arguments) go through hkDrc: it changes the colours of the batch that is about to be
// drawn (0x12F6DC0: { kind, used, count } x 2, vertices of 28 bytes at 0x12F6DE0, colour at +0x10) and JUMPS on to the flush, so the return
// address stays the game's: Menus43's Flush and the window view (winpanes.inc) know their batches by it. They look at the stock bytes at
// the start (CheckWorldSites324), so this is installed after them (DrcInstall runs after ScreenFxInstall).
// While the Darkness is off, lifted by a vision or below Pitch Black not one colour is touched, except the lamps outside the window (x DrkGlow).
// The game empties the batch before each of these drawings, and the flush has always overwritten it: nothing lasts longer than one draw.
#include "dark_decal_sim.h"

static const Site kDrcProj = { 0x55BF50, { 0x55, 0x8B, 0xEC, 0x83, 0xE4, 0xF0, 0x83, 0xEC, 0x40, 0x8B, 0x0D, 0x60, 0x41, 0x2E, 0x01 }, 15 };  // DrawCameraGetScreenProjView(out)
static const Site kDrcAdd = { 0x563C10, { 0x53, 0x55, 0x8B, 0x6C, 0x24, 0x0C, 0x56, 0x57, 0x55, 0xE8, 0xA2, 0xFF, 0xFF, 0xFF, 0x8B, 0xF0, 0xA0, 0x79, 0xF9, 0x37, 0x01 }, 21 };  // a vertex into the batch
static unsigned g_drcIn;                  // the places that go through hkDrc, one bit each
static int g_drcFault;                    // a fault: off for this session
static unsigned g_drcSaid;                // groups whose first drawing is logged
static volatile LONG g_drcQ;

static void DrcBatch(int site, unsigned blend, int space)
{
    const DdSite *const s = &kDdSite[site];
    static __declspec(align(16)) float s_m[16];  // (0x55BF50 stores with SSE)
    double inv[16];
    float f[3], pitch = 0.0f, ox = 0.0f, oy = 0.0f, air = 1.0f;
    int b, place = 0;
    unsigned i, total = 0;
    if (!DdScales(blend) || !DrkPicture() || g_drkFault) return;  // (g_drkFault: the rooms are the game's again, so are these)
    if (s->group == DD_LAMP) f[0] = f[1] = f[2] = DrkGlow(0);
    else {
        pitch = DrkPitch(), air = DdAir(s->call, g_fogK, DrkFog());  // v3.91.3 SKY: (the fog of the picture before: this one's comes after the dust)
        f[0] = f[1] = f[2] = (1.0f - pitch) * air;
        if (!(pitch > 0.0f) && air == 1.0f) return;
    }
    if (f[0] == 1.0f) return;
    if (s->group == DD_SURFACE && pitch > 0.0f && (space == 0 || space == 2)) {  // (the two spaces whose vertices are places on the game's screen)
        int own = g_drkCarry.on;
        for (b = 0; b < g_drkF.n && !own; ++b) own = g_drkF.lamp[b].own;
        if (own) {  // (no light of her own: no place needed)
            ((void(__cdecl *)(float *))0x55BF50)(s_m);
            place = DdInvert(s_m, inv);
            ox = (float)(0x800 - ((int(__cdecl *)(void))0x55A0C0)() / 2), oy = (float)(0x800 - ((int(__cdecl *)(void))0x55A0D0)() / 2);  // as the flush (0x564030) adds them
        }
    }
    for (b = 0; b < 2; ++b) {
        const DWORD *const h = (const DWORD *)(ULONG_PTR)(0x12F6DC0u + 12u * (unsigned)b);
        BYTE *v = (BYTE *)(ULONG_PTR)(0x12F6DE0u + 280000u * (unsigned)b);
        if (!h[1] || h[2] > 10000) continue;
        for (i = 0; i < h[2]; ++i, v += 28) {
            const float *const q = (const float *)v;
            float p[3], l[3];
            if (place) {
                if (DdWorld(inv, q[0] + ox, q[1] + oy, q[2], p)) DdLight(g_drkF.lamp, g_drkF.n, &g_drkCarry, p, l);
                else l[0] = l[1] = l[2] = 0.0f;
                f[0] = DdFactor(pitch, l[0]) * air, f[1] = DdFactor(pitch, l[1]) * air, f[2] = DdFactor(pitch, l[2]) * air;
            }
            *(DWORD *)(v + 16) = DdColour(*(const DWORD *)(v + 16), f);
        }
        total += h[2];
    }
    if (!(g_drcSaid & 1u << site)) {
        g_drcSaid |= 1u << site;
        if (LogQuota(&g_drcQ, 40)) LogV("darkness: %s (%08X, %u vertices): %s", s->what, s->call, total,
                                        s->group == DD_LAMP ? "as the lamps' glow" : !(pitch > 0.0f) ? "less of it under the fog" : place ? "lit by the player's own light alone" : "gone with the world's light");
    }
}
static void __cdecl DrcFlush(DWORD ret, unsigned blend, int space)
{
    const int site = DdFind(ret);
    if (site < 0 || g_drcFault || (g_drkLevel == DS_OFF && DsPlain(&g_drkNow))) return;
    __try {
        DrcBatch(site, blend, space & 0xFF);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        g_drcFault = 1;
        LogAnomaly("darkness", "a fault at the batch of %s (%08X): blood and decals keep their own colours for this session", kDdSite[site].what, kDdSite[site].call);
    }
}
static __declspec(naked) void hkDrc(void)  // was `call 564210`: [esp] the return address, [esp + 4] the blend, [esp + 56] the last argument: the space
{
    __asm {
        mov edx, [esp + 56]
        mov eax, [esp + 4]
        mov ecx, [esp]
        push edx
        push eax
        push ecx
        call DrcFlush
        add esp, 12
        mov eax, 0x564210
        jmp eax
    }
}

static int DrcStock(DWORD va)  // `call 564210`
{
    const BYTE *const p = (const BYTE *)(ULONG_PTR)va;
    return p[0] == 0xE8 && *(const DWORD *)(p + 1) == 0x564210u - (va + 5);
}
static void DrcInstall(void)  // each place on its own: one that is not the game's any more keeps its colours, and is named
{
    int i, n = 0, bad = 0;
    DWORD first = 0;
    if (!SiteOk(&kDrcProj) || !SiteOk(&kDrcAdd)) {
        LogAnomaly("darkness", "the 2D batch (00563C10) or the projection (0055BF50) is not the game's code: blood and decals keep their own colours");
        return;
    }
    for (i = 0; i < DD_SITES; ++i) {
        const DWORD va = kDdSite[i].call;
        if (DrcStock(va) && PokeBranch(va, 0xE8, (const void *)hkDrc, 5)) g_drcIn |= 1u << i, ++n;
        else if (!bad++) first = va;
    }
    if (bad) LogAnomaly("darkness", "%d of %d places that draw blood, decals and light points are not the game's code or could not be written (the first: %08lX): they keep their own colours",
                        bad, DD_SITES, first);
    else LogV("darkness: blood, decals and light points: %d places", n);
}
