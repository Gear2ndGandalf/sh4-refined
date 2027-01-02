// v3.55 OL56: the volume-bar rule of the Options row draw (R0_REPORT.md section 1.4 and its R5 change 1). The game's row
// draw 0x5254F0 draws a record as a volume bar (0x5238F0, arrows at x - 20 / x + 100) instead of its value text when the
// record's label id [ecx+14h] is 0x25 (BGM Volume) or 0x26 (SE Volume), on any page:
//   0x525672 8B 41 14           mov eax,[ecx+14h]
//   0x525675 83 F8 25           cmp eax,25h
//   0x525678 89 6C 24 38        mov [esp+38h],ebp      (mov: the flags stay)
//   0x52567C 0F 8C ...          jl  text
//   0x525682 83 F8 26 / 0F 8F   cmp eax,26h / jg text
// So a renamed record (Music Volume / Effects Volume: a private label id) would draw its value ids 0x3E..0x48 as text.
// The patch (layout.inc VbInstall, [Options] StockMoves=1 only) writes `call VbLabelCmp; nop` over the first 6 bytes: the
// stub answers "a bar" for the two stock volume inputs (0x524C00 BGM, 0x524CD0 SE) whatever the label, else compares the
// label as the game did, and returns with the flags of `cmp eax,25h` for the jl / jg that follow. Pure code: the stub and
// the rule are tested natively (test\volbar_test.c runs the stub inside the game's own jl / cmp / jg sequence).
#ifndef VOLBAR_SIM_H
#define VOLBAR_SIM_H

#define VB_SITE 0x525672u
#define VB_LEN 6
#define VB_IN_BGM 0x524C00u   // 0x524C00: BGM Volume's input (cfg+0x0D)
#define VB_IN_SE 0x524CD0u    // 0x524CD0: SE Volume's input (cfg+0x0E)
static const unsigned char kVbStock[VB_LEN] = { 0x8B, 0x41, 0x14, 0x83, 0xF8, 0x25 };

// v3.74 BARS374: Refined's own volume rows draw the same stock gauge. The game's bar (0x5238F0 -> 0x523880, called at
// 0x52569E with ebx = the record's getter value) draws 10 segments, the first ebx of them lit; the arrows at x - 20 / x + 100.
// So a Refined volume row's getter answers the lit segment count 0 .. VB_SEGS and its input steps one segment, clamped at
// both ends as the stock BGM / SE inputs (0x524C00: dec / inc of cfg+0x0D, no change and no sound at 0 / 10; sound 0x9C45).
// The ini value stays a percent: shown as the nearest segment, rewritten only when the row is changed.
// g_vbExtraIn: the input of the one Refined volume row (Sound > Voice Volume, sound.inc SndVoiceIn), set by layout.inc
// VbInstall only once the 0x525672 stub is in (without it the row keeps its percent text, as BGM / SE keep their labels).
#define VB_SEGS 10
static unsigned long g_vbExtraIn;
// v4.7.0 BARS: any row may be a bar with its own number of steps: Darkness, Lantern Range, Lantern Brightness (fxrows.inc). Set with g_vbExtraIn; 0: free
#define VB_MORE 3
static unsigned long g_vbMore[VB_MORE];
static int VbMore(unsigned long input)  // 1 = one of them, and the stub is in
{
    int i;
    for (i = 0; input && i < VB_MORE; ++i) if (g_vbMore[i] == input) return 1;
    return 0;
}
// the lit segments of place v of 0 .. top: none only at the lowest, all ten only at the highest
static int VbSegOf(int v, int top)
{
    int s;
    if (v <= 0) return 0;
    if (v >= top) return VB_SEGS;
    s = (v * VB_SEGS + top / 2) / top;
    return s < 1 ? 1 : s > VB_SEGS - 1 ? VB_SEGS - 1 : s;
}
static int VbStep(int v, int top, int left)  // one step of a bar of 0 .. top; -1 = no change (at that end already)
{
    if (v < 0) v = 0;
    if (v > top) v = top;
    if (left) return v > 0 ? v - 1 : -1;
    return v < top ? v + 1 : -1;
}
// percent (0 .. 100, clamped) -> the nearest segment 0 .. VB_SEGS (a half rounds up: 5 % lights one, 95 % all ten)
static int VbSegOfPct(int pct)
{
    if (pct <= 0) return 0;
    if (pct >= 100) return VB_SEGS;
    return (pct * VB_SEGS + 50) / 100;
}
// segment 0 .. VB_SEGS (clamped) -> percent, evenly (10 % each)
static int VbPctOfSeg(int seg)
{
    if (seg <= 0) return 0;
    if (seg >= VB_SEGS) return 100;
    return seg * 100 / VB_SEGS;
}
// one step of the gauge as the stock inputs do it: left (1) or right (0) from seg; -1 = no change (already at that end)
static int VbSegStep(int seg, int left)
{
    if (seg < 0) seg = 0;
    if (seg > VB_SEGS) seg = VB_SEGS;
    if (left) return seg > 0 ? seg - 1 : -1;
    return seg < VB_SEGS ? seg + 1 : -1;
}

// the record (7 dwords: +0 input, +0x14 label id) draws as a bar: by its input (the two stock volume rows, + v3.74 BARS374
// the Refined volume row once its input is set), or by the stock label ids as the game's own test (RowValWidths and
// look.inc's glyph count ask this too: a bar has no value text)
static int VbBarRule(unsigned long input, unsigned long label)
{
    return input == VB_IN_BGM || input == VB_IN_SE || (g_vbExtraIn && input == g_vbExtraIn) || VbMore(input) || label == 0x25 || label == 0x26;
}
// v4.7.0 BARS: a grey row's bar is dim as its label is: 0x52569E `call 0x5238F0` (the bar; esi = its colour, loaded anew for the arrows at 0x5256C9) goes
// through VbBarDraw. g_vbGrey: the row that is being drawn is grey (0: nobody asks). Every register but esi, the flags and the stack stay
#define VB_DRAW 0x52569Eu
#define VB_DRAW_LEN 5
static const unsigned char kVbDraw[VB_DRAW_LEN] = { 0xE8, 0x4D, 0xE2, 0xFF, 0xFF };
static int (__cdecl *g_vbGrey)(void);
static unsigned long g_vbBarFn = 0x5238F0u;
static unsigned long __cdecl VbBarColour(unsigned long c) { return g_vbGrey && g_vbGrey() ? (c & 0xFF000000u) | (c >> 1 & 0x7F7F7Fu) : c; }
static __declspec(naked) void VbBarDraw(void)
{
    __asm {
        pushfd
        push eax
        push ecx
        push edx
        push esi
        call VbBarColour
        add esp, 4
        mov esi, eax
        pop edx
        pop ecx
        pop eax
        popfd
        jmp dword ptr [g_vbBarFn]
    }
}
// the 6 bytes written at va: E8 rel32 (to the stub) + one nop
static void VbPatchBytes(unsigned long va, unsigned long to, unsigned char out[VB_LEN])
{
    const unsigned long rel = to - (va + 5);
    out[0] = 0xE8;
    out[1] = (unsigned char)(rel & 0xFF);
    out[2] = (unsigned char)(rel >> 8 & 0xFF);
    out[3] = (unsigned char)(rel >> 16 & 0xFF);
    out[4] = (unsigned char)(rel >> 24 & 0xFF);
    out[5] = 0x90;
}

// the stub (0x525672: call here; ecx = the record). eax: 0x25 for a stock volume input, else the label id; the flags of
// `cmp eax,25h`. Uses eax only (the game's own code set eax here too); the stack is balanced at its ret.
static __declspec(naked) void VbLabelCmp(void)
{
    __asm {
        mov eax, [ecx]
        cmp eax, 524C00h         // BGM Volume's input
        je bar
        cmp eax, 524CD0h         // SE Volume's input
        je bar
        cmp g_vbExtraIn, 0       // v3.74 BARS374: the Refined volume row's input (0: none)
        je bylabel
        cmp eax, g_vbExtraIn
        je bar
        test eax, eax
        jz bylabel
        cmp eax, g_vbMore        // v4.7.0 BARS: and those of the three bars of ours
        je bar
        cmp eax, g_vbMore[4]
        je bar
        cmp eax, g_vbMore[8]
        je bar
    bylabel:
        mov eax, [ecx + 14h]     // the stolen bytes: the label id
        cmp eax, 25h
        ret
    bar:
        mov eax, 25h
        cmp eax, 25h
        ret
    }
}
#endif
