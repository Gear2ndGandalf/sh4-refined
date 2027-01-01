// v4.2.0 CYR: Cyrillic letters in the menus (design: staging\v410in\CYRILLIC_IDEA.md, plan: staging\v420in\PLAN_420.md).
// A menu text is one byte a letter. Of the 66 Russian letters 20 look like a letter the game's fonts have; the other 46 borrow
// one-byte codes that no text of the game uses in any of its languages (measured over all data\message_*.bin) and no English
// text of ours either. They mean Cyrillic only while a words file with Cyrillic letters is in use. Pure: no Windows calls.
// Shared by words_sim.h (the texts) and font_sim.h / font.inc (widths and pictures). Test: test\cyr_sim_test.c
#ifndef CYR_SIM_H
#define CYR_SIM_H

#define CYR_OWN 46  // letters with a picture of their own
// 0xD0 stands out of line: small zhe had 0x9C first, but the game draws the byte 0x7C (oe in 14 French texts) with the picture of 0x9C.
// U+0410 .. U+042F, then U+0430 .. U+044F -> the one-byte code
static const unsigned char kCyrCode[64] = {
    0x41, 0x80, 0x42, 0x81, 0x83, 0x45, 0x85, 0x86, 0x87, 0x88, 0x4B, 0x89, 0x4D, 0x48, 0x4F, 0x8A,
    0x50, 0x43, 0x54, 0x8B, 0x8C, 0x58, 0x8E, 0x8F, 0x90, 0x91, 0x92, 0x93, 0x94, 0x95, 0x96, 0x97,
    0x61, 0x98, 0x99, 0x9A, 0x9B, 0x65, 0xD0, 0x9D, 0x9E, 0x9F, 0xA2, 0xA3, 0xA8, 0xAC, 0x6F, 0xAD,
    0x70, 0x63, 0xAF, 0x79, 0xB1, 0x78, 0xB2, 0xB3, 0xB4, 0xB5, 0xB6, 0xB8, 0xB9, 0xBC, 0xBD, 0xBE };
// the borrowed codes, in the order of the letter file (fonts\*.sh4cyr): 21 capitals, 25 small letters
static const unsigned char kCyrOwnCode[CYR_OWN] = {
    0x80, 0x81, 0x83, 0x85, 0x86, 0x87, 0x88, 0x89, 0x8A, 0x8B, 0x8C, 0x8E, 0x8F, 0x90, 0x91, 0x92, 0x93, 0x94, 0x95, 0x96, 0x97,
    0x98, 0x99, 0x9A, 0x9B, 0xD0, 0x9D, 0x9E, 0x9F, 0xA2, 0xA3, 0xA8, 0xAC, 0xAD, 0xAF, 0xB1, 0xB2, 0xB3, 0xB4, 0xB5, 0xB6, 0xB8, 0xB9, 0xBC, 0xBD, 0xBE };
static const unsigned short kCyrOwnCp[CYR_OWN] = {  // the letter each of them shows
    0x411, 0x413, 0x414, 0x416, 0x417, 0x418, 0x419, 0x41B, 0x41F, 0x423, 0x424, 0x426, 0x427, 0x428, 0x429, 0x42A, 0x42B, 0x42C, 0x42D, 0x42E, 0x42F,
    0x431, 0x432, 0x433, 0x434, 0x436, 0x437, 0x438, 0x439, 0x43A, 0x43B, 0x43C, 0x43D, 0x43F, 0x442, 0x444, 0x446, 0x447, 0x448, 0x449, 0x44A, 0x44B, 0x44C, 0x44D, 0x44E, 0x44F };

static int CyrIsCp(unsigned cp) { return cp >= 0x400 && cp <= 0x4FF; }  // a letter that turns the table on

// a Cyrillic code point -> its one-byte code; 0 = none (Ukrainian ie, ghe with upturn, short u, historic letters)
static unsigned char CyrCode(unsigned cp)
{
    if (cp >= 0x410 && cp <= 0x44F) return kCyrCode[cp - 0x410];
    switch (cp) {
    case 0x401: return 0xCB;  // Yo = E with two dots
    case 0x451: return 0xEB;
    case 0x405: return 'S';   // letters of other Cyrillic alphabets that look Latin
    case 0x406: return 'I';
    case 0x407: return 0xCF;
    case 0x408: return 'J';
    case 0x455: return 's';
    case 0x456: return 'i';
    case 0x457: return 0xEF;
    case 0x458: return 'j';
    }
    return 0;
}

static int CyrOwnIndex(unsigned code)  // a one-byte code -> its place in the letter file, -1 = not borrowed
{
    int i;
    if (code < 0x80 || (code > 0xBE && code != 0xD0)) return -1;
    for (i = 0; i < CYR_OWN; ++i)
        if (kCyrOwnCode[i] == code) return i;
    return -1;
}

// ---- the words' side (words_sim.h, words.inc)
static int CyrIsLetter(unsigned code)  // a one-byte code that can stand for a Russian letter: a borrowed one, a look-alike, Yo
{
    int i;
    for (i = 0; i < 64; ++i)
        if (kCyrCode[i] == code) return 1;
    return code == 0xCB || code == 0xEB;
}
static unsigned char CyrSmall(unsigned char code)  // a capital of a Cyrillic word -> its small letter; anything else as it is
{
    int i;
    for (i = 0; i < 32; ++i)
        if (kCyrCode[i] == code) return kCyrCode[i + 32];
    return (code >= 'A' && code <= 'Z') || code == 0xCB || code == 0xCF ? (unsigned char)(code + 32) : code;  // (I J S Yi of other alphabets)
}
static const char *CyrPlain(unsigned cp)  // a Latin-1 sign whose code is borrowed: what is drawn for it; NULL = nothing fits
{
    switch (cp) {
    case 0xAF: return "-";
    case 0xB1: return "+/-";
    case 0xB2: return "2";
    case 0xB3: return "3";
    case 0xB4: return "'";
    case 0xB5: return "u";
    case 0xB8: return ",";
    case 0xB9: return "1";
    case 0xBC: return "1/4";
    case 0xBD: return "1/2";
    case 0xBE: return "3/4";
    case 0xD0: return "D";
    }
    return NULL;
}
static const char *CyrLatin(unsigned cp)  // a Cyrillic letter in Latin letters ("Russkij"); NULL = not known
{
    static const char *const kC[32] = { "A", "B", "V", "G", "D", "E", "Zh", "Z", "I", "J", "K", "L", "M", "N", "O", "P",
                                        "R", "S", "T", "U", "F", "Kh", "Ts", "Ch", "Sh", "Shch", "A", "Y", "", "E", "Yu", "Ya" };
    static const char *const kS[32] = { "a", "b", "v", "g", "d", "e", "zh", "z", "i", "j", "k", "l", "m", "n", "o", "p",
                                        "r", "s", "t", "u", "f", "kh", "ts", "ch", "sh", "shch", "a", "y", "", "e", "yu", "ya" };
    static const struct { unsigned short cp; const char *s; } kO[] = {
        { 0x401, "E" }, { 0x451, "e" }, { 0x402, "Dj" }, { 0x452, "dj" }, { 0x403, "G" }, { 0x453, "g" }, { 0x404, "Ye" }, { 0x454, "ye" },
        { 0x405, "Dz" }, { 0x455, "dz" }, { 0x406, "I" }, { 0x456, "i" }, { 0x407, "Yi" }, { 0x457, "yi" }, { 0x408, "J" }, { 0x458, "j" },
        { 0x409, "Lj" }, { 0x459, "lj" }, { 0x40A, "Nj" }, { 0x45A, "nj" }, { 0x40B, "C" }, { 0x45B, "c" }, { 0x40C, "K" }, { 0x45C, "k" },
        { 0x40D, "I" }, { 0x45D, "i" }, { 0x40E, "U" }, { 0x45E, "u" }, { 0x40F, "Dz" }, { 0x45F, "dz" }, { 0x490, "G" }, { 0x491, "g" } };
    int i;
    if (cp >= 0x410 && cp <= 0x42F) return kC[cp - 0x410];
    if (cp >= 0x430 && cp <= 0x44F) return kS[cp - 0x430];
    for (i = 0; i < (int)(sizeof kO / sizeof kO[0]); ++i)
        if (kO[i].cp == cp) return kO[i].s;
    return NULL;
}
#endif
