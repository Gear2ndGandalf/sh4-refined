// v3.65 CH365E: Unbreakable's pure rules (DESIGN.md 13.1, CHEATS_DESIGN.md part 1; unbreakable.inc runs them, native
// test test\unbreakable_test.c). The wear lookup ItemGetWear 0x4F5C60 (item in edx, wear in st0) has one caller,
// ItemWear's `call` at 0x4F6B0A; with the row On every item but the Saint Medallion (8) gets wear 0.0 there, so a club's
// condition never moves and its `<= 0` break test (0x4F6B0F-0x4F6B35) never holds. Pure: no game memory.
#ifndef UNBREAKABLE_SIM_H
#define UNBREAKABLE_SIM_H

#define UB_ITEM_MEDALLION 8  // the Saint Medallion: ItemGetWear's own first branch (the frame time); never touched

// 1 = the hook returns wear 0.0 for this item (the row is On and the item is not the Medallion); 0 = the stock lookup
static int UbWear(int on, int item) { return on && item != UB_ITEM_MEDALLION; }

// [Gameplay] Unbreakable's words: Off / On, 0 / 1, No / Yes (case-insensitive, spaces around ignored). *known = 0 for any
// other text (the caller logs it once); empty text (no key) is known and gives the default. Returns 0 Off / 1 On.
static int UbLower(int c) { return c >= 'A' && c <= 'Z' ? c - 'A' + 'a' : c; }
static int UbWordIs(const char *s, int n, const char *w)
{
    int i;
    for (i = 0; i < n && w[i]; ++i)
        if (UbLower((unsigned char)s[i]) != w[i]) return 0;
    return i == n && !w[i];
}
static int UbOfText(const char *s, int def, int *known)
{
    int a = 0, b;
    *known = 1;
    if (!s) return def;
    while (s[a] == ' ' || s[a] == '\t') ++a;
    for (b = a; s[b]; ++b) {}
    while (b > a && (s[b - 1] == ' ' || s[b - 1] == '\t')) --b;
    if (b == a) return def;
    if (UbWordIs(s + a, b - a, "on") || UbWordIs(s + a, b - a, "1") || UbWordIs(s + a, b - a, "yes")) return 1;
    if (UbWordIs(s + a, b - a, "off") || UbWordIs(s + a, b - a, "0") || UbWordIs(s + a, b - a, "no")) return 0;
    *known = 0;
    return def;
}
#endif
