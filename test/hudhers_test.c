// v3.98.0 HUD: hudhers_test.c: the selection colours of a played Eileen who leaves them to us (bit 4) against her own way. The exe's own code runs
// here: SH4Decomp's sh4.exe (read only; without it the test says so and fails) is copied to its addresses, so 0x5120F0 (the tab change),
// 0x5109D0 (the mixture), 0x50CFA0 (the bracket's seeds) and 0x50D110 (the setter) are the real ones.
//   hers   her 18 constants in the exe (SH4EileenWeapons.cpp kSelColorSites), our hooks in, the piece not given (v1.45.0)
//   ours   the stock constants, our hooks in, the piece given: every colour must be the same as hers, at every step of a move
//   Henry / an older one / no hook: every colour must be the stock exe's
// Build and run: test\build_hudhers_test.cmd. "hudhers_test sheet" prints the colours of a move and of a tab change for the picture sheet.
#define HUDHERS_TEST
#define main hudbelt_main
#include "hudbelt_test.c"
#undef main
static const struct { DWORD va; int len, kind; BYTE b[10]; } kHers[18] = {  // kind 0: and / add, 1: weapon, 2: item, 3: or rgb
    { 0x51080C, 10, 0, { 0x25, 0xA0, 0x5F, 0, 0, 0x05, 0x7B, 0x04, 0x04, 0x80 } }, { 0x511BA3, 10, 0, { 0x25, 0xA0, 0x5F, 0, 0, 0x05, 0x7B, 0x04, 0x04, 0x80 } },
    { 0x511C11, 10, 0, { 0x25, 0xA0, 0x5F, 0, 0, 0x05, 0x7B, 0x04, 0x04, 0x80 } }, { 0x511C6B, 10, 0, { 0x25, 0xA0, 0x5F, 0, 0, 0x05, 0x7B, 0x04, 0x04, 0x80 } },
    { 0x511CD1, 10, 0, { 0x25, 0xA0, 0x5F, 0, 0, 0x05, 0x7B, 0x04, 0x04, 0x80 } }, { 0x5121FB, 10, 0, { 0x25, 0xA0, 0x5F, 0, 0, 0x05, 0x7B, 0x04, 0x04, 0x80 } },
    { 0x512647, 10, 0, { 0x25, 0xA0, 0x5F, 0, 0, 0x05, 0x7B, 0x04, 0x04, 0x80 } }, { 0x512DEC, 10, 0, { 0x25, 0xA0, 0x5F, 0, 0, 0x05, 0x7B, 0x04, 0x04, 0x80 } },
    { 0x51740E, 10, 0, { 0x25, 0xA0, 0x5F, 0, 0, 0x05, 0x7B, 0x04, 0x04, 0x80 } }, { 0x51751F, 10, 0, { 0x25, 0xA0, 0x5F, 0, 0, 0x05, 0x7B, 0x04, 0x04, 0x80 } },
    { 0x51216A, 10, 1, { 0xC7, 0x05, 0x54, 0xE0, 0x08, 0x01, 0x7B, 0x04, 0x04, 0x80 } }, { 0x512174, 10, 2, { 0xC7, 0x05, 0xA8, 0xDF, 0x08, 0x01, 0x1B, 0x64, 0x04, 0x80 } },
    { 0x512180, 10, 2, { 0xC7, 0x05, 0x54, 0xE0, 0x08, 0x01, 0x1B, 0x64, 0x04, 0x80 } }, { 0x51218A, 10, 1, { 0xC7, 0x05, 0xA8, 0xDF, 0x08, 0x01, 0x7B, 0x04, 0x04, 0x80 } },
    { 0x50D02D, 5, 3, { 0x0D, 0x7B, 0x04, 0x04, 0 } }, { 0x50D03B, 6, 3, { 0x81, 0xC9, 0x7B, 0x04, 0x04, 0 } },
    { 0x50D045, 6, 3, { 0x81, 0xCA, 0x7B, 0x04, 0x04, 0 } }, { 0x50D04F, 5, 3, { 0x0D, 0x7B, 0x04, 0x04, 0 } } };
static void HerBytes(DWORD w, DWORD it)                     // her SelColorBytes; the stock pair gives the stock bytes
{
    int i;
    for (i = 0; i < 18; ++i) {
        BYTE *p = (BYTE *)(ULONG_PTR)kHers[i].va;
        memcpy(p, kHers[i].b, kHers[i].len);
        if (kHers[i].kind == 0) *(DWORD *)(p + 1) = it - w, *(DWORD *)(p + 6) = w;
        else if (kHers[i].kind == 3) *(DWORD *)(p + kHers[i].len - 4) = w & 0xFFFFFF;
        else *(DWORD *)(p + 6) = kHers[i].kind == 1 ? w : it;
    }
}
static int Load(void)                                       // the exe's bytes from 0x4F0000 on (this test's own code lies below)
{
    FILE *f = fopen("sh4.exe", "rb");
    const IMAGE_SECTION_HEADER *s;
    const IMAGE_NT_HEADERS32 *nt;
    DWORD was;
    int i;
    if (!f) return 0;
    fseek(f, 0, SEEK_END), g_exeLen = ftell(f), fseek(f, 0, SEEK_SET), g_exe = malloc(g_exeLen);
    if (fread(g_exe, 1, g_exeLen, f) != g_exeLen) return 0;
    fclose(f);
    nt = (const IMAGE_NT_HEADERS32 *)(g_exe + ((IMAGE_DOS_HEADER *)g_exe)->e_lfanew), s = IMAGE_FIRST_SECTION(nt);
    if ((DWORD)(ULONG_PTR)g_game > 0x4F0000 || !VirtualProtect(g_game, sizeof g_game, PAGE_EXECUTE_READWRITE, &was)) return 0;
    for (i = 0; i < nt->FileHeader.NumberOfSections; ++i) {
        DWORD a = 0x400000 + s[i].VirtualAddress, n = s[i].SizeOfRawData, skip = a < 0x4F0000 ? 0x4F0000 - a : 0;
        if (n > skip) memcpy((void *)(ULONG_PTR)(a + skip), g_exe + s[i].PointerToRawData + skip, n - skip);
    }
    *(BYTE *)0x510190 = 0xC3;                               // (the tab change's middle: the box's lists, not a colour)
    return 1;
}
static DWORD g_go, g_a, g_b;
static float g_t;
static BYTE g_box[0x1000];
static int g_step;
static __declspec(naked) void CallSite(void)               // the colour of a category, by a site's own code: eax = g_a; g_go = a copy with a ret
{
    __asm {
        mov eax, g_a
        call dword ptr [g_go]
        mov g_b, eax
        ret
    }
}
static __declspec(naked) void CallMove(void)               // 0x511D30 .. 0x511DA4: the two ends, the mixture as the site calls it, the setter
{
    __asm {
        push esi
        push edi
        mov esi, dword ptr ds:[108E040h]
        mov edi, dword ptr ds:[108EB18h]
        push g_t
        call dword ptr [g_go]
        push eax
        mov ecx, 50D110h
        call ecx
        add esp, 8
        mov g_a, esi
        mov g_b, edi
        pop edi
        pop esi
        ret
    }
}
static __declspec(naked) void CallTab(void)
{
    __asm {
        lea eax, g_box
        push g_step
        mov ecx, 5120F0h
        call ecx
        add esp, 4
        ret
    }
}
#define OUTN 700
static int Site15(int i, int cat, DWORD *c)                // dec eax / neg eax / sbb eax,eax / and / add of site i
{
    static BYTE code[32];
    DWORD was;
    VirtualProtect(code, sizeof code, PAGE_EXECUTE_READWRITE, &was);
    memcpy(code, (void *)(ULONG_PTR)(kHers[i].va - 5), 15), code[15] = 0xC3;
    if (code[0] != 0x48) return 0;
    g_a = cat, g_go = (DWORD)(ULONG_PTR)code, CallSite(), *c = cat ? g_b : 0x80505050;
    return 1;
}
static int Run(DWORD *o)                                   // everything the 18 places put on the screen
{
    int i, a, b, k, n = 0;
    DWORD c, d;
    for (i = 0; i < 10; ++i)
        for (a = 0; a < 7; ++a) {
            if (!Site15(i, a, &c)) return 0;
            if (i >= 1 && i <= 4) continue;                 // (the four of a move: below)
            ((DWORD(__cdecl *)(DWORD))0x50D110)(c), o[n++] = *(DWORD *)0x108D940;
        }
    g_go = 0x511D99 + 5 + *(DWORD *)0x511D9A;
    for (i = 1; i < 5; i += 2)
        for (a = 0; a < 3; ++a) for (b = 0; b < 3; ++b)
            for (k = 0; k <= 8; ++k) {
                const DWORD go = 0x511D99 + 5 + *(DWORD *)0x511D9A;
                Site15(i, a, &c), Site15(i + 1, b, &d);
                *(DWORD *)0x108EB18 = i == 1 ? c : d, *(DWORD *)0x108E040 = i == 1 ? d : c;
                g_t = (float)k * 0.125f, g_go = go, CallMove(), o[n++] = *(DWORD *)0x108D940;
                OK(g_a == *(DWORD *)0x108E040 && g_b == *(DWORD *)0x108EB18, "esi and edi come back");
            }
    for (a = 0; a < 2; ++a)
        for (*(int *)(g_box + 0x8A0) = a, g_step = 0; g_step <= 17; ++g_step) CallTab(), o[n++] = *(DWORD *)0x108D940;
    for (k = 0; k < 3; ++k) {
        *(float *)0x653B3C = (float)k * 0.5f;
        ((void(__cdecl *)(void))0x50CFA0)();
        for (i = 0; i < 4; ++i) for (a = 0; a < 4; ++a) o[n++] = *(DWORD *)(ULONG_PTR)(0x108D6C8 + i * 0x78 + 0x50 + a * 4);
    }
    return n <= OUTN ? n : 0;
}
static int Same(const DWORD *a, const DWORD *b, int n) { int i; for (i = 0; i < n; ++i) if (a[i] != b[i]) return i; return -1; }
int main(int argc, char **argv)
{
    static const DWORD kPair[7][2] = { { 0xFFFFFF, 0x3C8CFF }, { 0xFF69B4, 0x00E5FF }, { 0x3C8CFF, 0xFFFFFF }, { 0x36C808, 0xF60808 } /* hers = the stock two, turned */,
                                       { 0xFFFFFF, 0xFFFFFF }, { 0xFFD700, 0xC0C0C0 }, { 0x000000, 0x123456 } };
    static DWORD stock[OUTN], got[OUTN], want[OUTN];
    static const Site kAll[3] = { { 0x511D99, { 0xE8, 0x32, 0xEC, 0xFF, 0xFF }, 5 }, { 0x51214D, { 0xE8, 0x7E, 0xE8, 0xFF, 0xFF }, 5 }, { 0x50D056, { 0xE8, 0x75, 0x79, 0x05, 0x00 }, 5 } };
    int i, k, n, bad, m;
    if (!Load()) { printf("FAIL: sh4.exe is not here or its memory is not free\n"); return 1; }
    for (i = 0; i < 18; ++i) OK(!memcmp((void *)(ULONG_PTR)kHers[i].va, kHers[i].b, kHers[i].len), "her place %08lX is the stock exe's", kHers[i].va);
    n = Run(stock);
    OK(n > 250, "the exe's own code runs: %d colours", n);
    // the hooks: all or none. The third branch cannot be written: the first two go back and the piece is not offered
    g_spr40Tramp = FakeSprite, g_flushTramp = FakeFlush;
    memcpy((void *)0x56439D, "\xE8\xDE\x07\xEA\xFF", 5), g_pokes = 0, g_pokeFail = 5, HbltInstall();
    OK(!g_hbltSelAll && !(HbltCan() & 4) && SiteOk(&kAll[0]) && SiteOk(&kAll[1]) && SiteOk(&kAll[2]), "a branch that fails: all three as before, bit 4 not offered");
    memcpy((void *)0x50D110, "\x8B\x44\x24\x04\xA3\x40\xD9\x08\x01", 9), memcpy((void *)0x56439D, "\xE8\xDE\x07\xEA\xFF", 5);
    *(BYTE *)0x51214E ^= 1, g_pokeFail = 0, HbltInstall();
    OK(!g_hbltSelAll && SiteOk(&kAll[0]) && SiteOk(&kAll[2]), "a foreign byte at one: none is touched"), *(BYTE *)0x51214E ^= 1;
    memcpy((void *)0x50D110, "\x8B\x44\x24\x04\xA3\x40\xD9\x08\x01", 9), memcpy((void *)0x56439D, "\xE8\xDE\x07\xEA\xFF", 5);
    HerBytes(HbltPs2(0xFFFFFF), HbltPs2(0x3C8CFF));         // on the user's PC her constants may stand there already
    HbltInstall();
    OK(g_hbltSelAll && HbltCan() == 12, "installed over her constants");
    for (k = 0; k < 7; ++k) {
        const DWORD w = kPair[k][0], it = kPair[k][1];
        g_hid.weaponRgb = w, g_hid.itemRgb = it, g_row[HUDR_BELT] = 1;
        g_pe = 3, g_owns = 11, HerBytes(HbltPs2(w), HbltPs2(it)), Run(want);
        OK(k || want[1] == 0x80808080, "hers: the weapon is white: %08lX", want[1]);
        g_owns = 15, HerBytes(HBLT_STOCK_WEAPON, HBLT_STOCK_ITEM), Run(got), bad = Same(got, want, n);
        OK(bad < 0, "pair %d: colour %d of %d: ours %08lX, hers %08lX", k, bad, n, got[bad < 0 ? 0 : bad], want[bad < 0 ? 0 : bad]);
        // she gives the piece and leaves her constants in: hers go through (but where one of them is a stock colour)
        HerBytes(HbltPs2(w), HbltPs2(it)), Run(got);
        if (k != 3) OK(Same(got, want, n) < 0, "pair %d: her constants under our hooks", k);
        // Stock in our row, Henry, no Playable Eileen, an older one: nothing but the setter's two colours, as in v3.97.0
        HerBytes(HBLT_STOCK_WEAPON, HBLT_STOCK_ITEM), g_row[HUDR_BELT] = 0, Run(got);
        OK(Same(got, stock, n) < 0, "pair %d: Belt Stock: the stock exe", k), g_row[HUDR_BELT] = 1;
        for (m = 0; m < 3; ++m) {
            g_pe = m, g_owns = m == 2 ? 1 : 15, Run(got);
            for (i = 0; i < n; ++i) want[i] = i < n - 48 ? HbltSelMap(stock[i], m != 2, w, it) : stock[i];
            bad = Same(got, want, n), OK(bad < 0, "pair %d, kind %d: colour %d is v3.97.0's: %08lX, %08lX", k, m, bad, got[bad < 0 ? 0 : bad], want[bad < 0 ? 0 : bad]);
        }
    }
    // the visions: the frame on its way stands between the look's two shades, and is one of them at its ends
    g_pe = 3, g_owns = 15, g_hid.weaponRgb = 0xFFFFFF, g_hid.itemRgb = 0x3C8CFF, g_hwIn = 1, g_hbltIn = 1;
    for (k = 0; k < 6; ++k) {
        static const int kF[6] = { FXF_THERMAL, FXF_GHOST, FXF_NV, FXF_NVMONO, FXF_IRFILM, FXF_SKETCH };
        const HbltSite cur = { 0, HBLG_HUD, HBLR_CURSOR };
        const HbltRamp *r;
        unsigned last = 0, a, b;
        g_fx[FX_FILTER] = kF[k], *(int *)0xFD5C20 = 0, *(int *)0x12E3E2C = 0;
        for (i = 0; i <= 8; ++i) {
            *(DWORD *)0x108EB18 = HBLT_STOCK_WEAPON, *(DWORD *)0x108E040 = HBLT_STOCK_ITEM, g_t = (float)i / 8, g_go = 0x511D99 + 5 + *(DWORD *)0x511D9A, CallMove();
            r = HbltRampNow(&cur);
            OK(r != NULL, "vision %d: a look", k);
            if (!r) break;
            a = HbltSelRgb(&g_hbltC.l, HBLS_WEAPON), b = HbltSelRgb(&g_hbltC.l, HBLS_ITEM);
            OK(r->mid == HstMix(a, b, g_t) && (i || r->mid == a) && (i < 8 || r->mid == b) && (!i || r->mid != last), "vision %d step %d: %06X between %06X and %06X", k, i, r->mid, a, b);
            last = r->mid;
            if (argc > 1) printf("vision %d %d #%06X\n", kF[k], i, r->mid);
        }
        hkHbltSel(HBLT_STOCK_WEAPON), r = HbltRampNow(&cur), OK(r && r->mid == HbltSelRgb(&g_hbltC.l, HBLS_WEAPON), "vision %d: at rest again", k);
    }
    g_fx[FX_FILTER] = 0;
    if (argc > 1 && !strcmp(argv[1], "sheet"))
        for (m = 0; m < 3; ++m) {                           // hers, ours now, v3.97.0
            g_pe = m == 2 ? 0 : 3, g_owns = m ? 15 : 11;
            HerBytes(m ? HBLT_STOCK_WEAPON : HbltPs2(0xFFFFFF), m ? HBLT_STOCK_ITEM : HbltPs2(0x3C8CFF)), Run(got);
            for (i = 0; i < 9; ++i) printf("move %d %d #%06X\n", m, i, HbltRgbOfPs2(got[42 + 45 + i]));   // from a weapon to an item
            for (i = 0; i < 17; ++i) printf("tab %d %d #%06X\n", m, i, HbltRgbOfPs2(got[42 + 162 + i]));
            printf("seed %d 0 #%06X\n", m, HbltRgbOfPs2(got[n - 1]));
        }
    // the hand: she keeps the icon where ours cannot be made
    g_row[HUDR_EYE] = 1, g_peOn = 1, g_hbltHandBad = 0, g_hbltOff = 0;
    OK(HbltIconOk(), "the hand can be drawn");
    g_hbltHandBad = 1, OK(!HbltIconOk(), "no texture");
    g_row[HUDR_EYE] = 0, OK(HbltIconOk(), "the eye needs none"), g_row[HUDR_EYE] = 1, g_hbltHandBad = 0;
    g_hbltOff = 1, OK(!HbltIconOk(), "a fault"), g_hbltOff = 0;
    { SprDraw_t t = g_spr40Tramp; g_spr40Tramp = NULL, OK(!HbltIconOk() && !(HbltCan() & 8), "no Menus43"), g_spr40Tramp = t; }
    printf("hudhers_test: %d checks, %d failed (%d colours a run)\n", g_checks, g_fails, n);
    return g_fails != 0;
}
