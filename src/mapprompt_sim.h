// v3.66 IN366: the Map's prompts and the Map <-> Scrap Book shortcut, the pure part (staging/v365_next/input/DESIGN.md r1,
// section 2; test\mapprompt_sim_test.c). mapprompt.inc draws with it; buttoncfg.inc's PadCellOfCode uses the cell rule.
// GOG v7: an action's mask gInputActionMask 0x107A1A0[action] holds one digital bit n = live slot n (runtime order); its
// pad code gInputButtonPads 0x5FF358[n]; the code's index in gInputPadCodes 0x5FF6F0 (first match); the index's glyph
// cell as buttoncfg.inc PadMakeTexts: 0..11 the D-pad and sticks, 12 + b for virtual button b < 12 (index 28 is the stock
// duplicate of 27 = button 15: no cell), none for the PlayStation select / start buttons unless a DualSense was found.
#ifndef MAPPROMPT_SIM_H
#define MAPPROMPT_SIM_H

#define MP_PAD_N 0x2D
#define MP_GLYPH_NN0 0x20  // icon number of glyph cell 0 (buttoncfg.inc GLYPH_NN0)

// lowest set bit of a mask (-1 = none)
static int MpLowBit(unsigned mask)
{
    int b;
    for (b = 0; b < 32; ++b)
        if (mask >> b & 1) return b;
    return -1;
}
// the pad code of an action mask (0 = none): its lowest bit's digital slot (0..18) in the live pad table
static int MpPadOfMask(unsigned mask, const int *livePads)
{
    const int b = MpLowBit(mask);
    return b < 0 || b > 18 ? 0 : livePads[b] & 0xFFFF;
}
// a pad code's first index in gInputPadCodes (-1 = none)
static int MpIndexOfPad(const int *padCodes, int code)
{
    int i;
    if (!code) return -1;
    for (i = 0; i < MP_PAD_N; ++i)
        if (padCodes[i] == code) return i;
    return -1;
}
// index -> glyph cell (-1 = no cell): ps = the PlayStation family, share = buttoncfg.inc's g_padShare (0 = a DualSense)
static int MpCellOfIndex(int i, int ps, int share)
{
    int btn;
    if (i < 0 || i >= MP_PAD_N) return -1;
    if (i < 12) return i;
    btn = i < 28 ? i - 12 : i == 28 ? 15 : i - 13;
    if (btn >= 12) return -1;
    if (ps && (btn == 8 || btn == 9) && share) return -1;  // PADNAME-006 / REV-001: only a DualSense's Create / Options cells
    return 12 + btn;
}

// v3.66 IN366-001 (Codex pass 1): the common rule of both lines. The prompt's action has a pad code and a key code (its
// one digital slot: 0x5FF358 / 0x5FF2E0); the two closing actions that the screen tests first have theirs. A pad button
// is the line's binding when there is one (the line shows its glyph): shown when it closes nothing first (close wins,
// as before). With no pad button the key is the binding: shown when it is not a closing action's key (was: shown for
// any key, so an input.ini giving the Scrap Book and the Map one key showed a line whose key only closed the screen).
// A code 0 never conflicts (unbound).
static int MpLineShown(int on, int pad, int key, int closePad1, int closePad2, int closeKey1, int closeKey2)
{
    if (!on || (!pad && !key)) return 0;
    if (pad) return pad != closePad1 && pad != closePad2;
    return key != closeKey1 && key != closeKey2;
}
// The scrap line on the Map: shown while the shortcut is on and the Scrap Book action's binding (MpLineShown) is not one
// that closes the Map first (Cancel = action 1, Map = action 2: the Map's own test comes first, menu_5191a0.c:1786-1795).
// 0 = hidden.
static int MpScrapShown(int on, int scrapPad, int scrapKey, int closePad1, int closePad2, int closeKey1, int closeKey2)
{
    return MpLineShown(on, scrapPad, scrapKey, closePad1, closePad2, closeKey1, closeKey2);
}
// The "To Map" line in the Scrap Book: shown while the shortcut is on and the Map action's binding is not one that closes
// the Scrap Book first (Cancel = action 1, a held Scrap Book = action 0x12: menu_51fab0.c:546-553). 0 = hidden.
static int MpToMapShown(int on, int mapPad, int mapKey, int closePad1, int scrapPad, int closeKey1, int scrapKey)
{
    return MpLineShown(on, mapPad, mapKey, closePad1, scrapPad, closeKey1, scrapKey);
}

// A byte-mode game string (sh4windowmod.c Encode's rules: 00 80, a character c as 0x100 - c, a space as 00, FF FF) with
// icon nn in front (F0 nn, then a space) when nn > 0. Returns the bytes written (the two FF included), 0 when it does not fit.
static int MpCompose(unsigned char *out, int n, int nn, const char *words)
{
    int k = 0;
    if (n < 8) return 0;
    out[k++] = 0x00;
    out[k++] = 0x80;
    if (nn > 0) {
        out[k++] = 0xF0;
        out[k++] = (unsigned char)nn;
        out[k++] = 0x00;
    }
    for (; *words; ++words) {
        if (k + 2 >= n) return 0;
        out[k++] = *words == ' ' ? 0 : (unsigned char)(0x100 - (unsigned char)*words);
    }
    out[k++] = 0xFF;
    out[k++] = 0xFF;
    return k;
}
#endif
