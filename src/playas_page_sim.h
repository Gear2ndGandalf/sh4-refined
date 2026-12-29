// playas_page_sim.h: v3.92 PASB: the page "Play As", the pure half: the words about a being, the camera's way.
// Needs playas_fwd.h (PAK_*) and playas_sim.h (PaHer). Host: playas_page.inc; test: test\playas_page_test.c.
#ifndef PLAYAS_PAGE_SIM_H
#define PLAYAS_PAGE_SIM_H
#include <stdio.h>
#include <math.h>

// ---------------------------------------------------------------- what a being can do, in one line of at most 60 characters
#define PPG_LINE 60
static int PaPAdd(char *out, const char *s)  // one more part, whole or not at all
{
    const size_t n = strlen(out), m = s ? strlen(s) : 0;
    if (!m || n + m + (n ? 2 : 0) + 1 > PPG_LINE) return 0;  // (1 = the full stop)
    if (n) memcpy(out + n, ", ", 3);
    memcpy(out + n + (n ? 2 : 0), s, m + 1);
    return 1;
}
static void PaPWay(char *out, const char *s, unsigned flags)  // a way of moving, small as inside a sentence; a name that says nothing (or "Fly" after "flies") is left out
{
    char w[PPG_LINE];
    if (!s || !_strnicmp(s, "Way of moving", 13) || (flags & PAK_FLIES && !_stricmp(s, "Fly"))) return;
    strncpy_s(w, sizeof w, s, _TRUNCATE);
    if (w[0] >= 'A' && w[0] <= 'Z' && w[1] >= 'a' && w[1] <= 'z') w[0] = (char)(w[0] + 32);
    PaPAdd(out, w);
}
static void PaPEnd(char *out)
{
    const size_t n = strlen(out);
    if (!n) return;
    if (out[0] >= 'a' && out[0] <= 'z') out[0] = (char)(out[0] - 32);
    if (n < PPG_LINE) out[n] = '.', out[n + 1] = 0;
}
static void PaPFlags(char *out, unsigned flags, int attacks)
{
    static const struct { unsigned bit; const char *word; } k[] = { { PAK_COMPANION, "only while with you" }, { PAK_FLIES, "flies" }, { PAK_WALLS, "passes walls" },
        { PAK_CLIMBS, "climbs walls" }, { PAK_NEEDS_WALL, "needs a wall" }, { PAK_LEVEL_FLOOR, "needs level floor" }, { PAK_RISES, "gets up again" } };
    char s[24];
    int i;
    if (attacks > 0 && !(flags & PAK_NO_ATTACK)) _snprintf_s(s, sizeof s, _TRUNCATE, "%d attack%s", attacks, attacks == 1 ? "" : "s"), PaPAdd(out, s);
    else PaPAdd(out, "no attack");
    for (i = 0; i < (int)(sizeof k / sizeof k[0]); ++i)
        if (flags & k[i].bit) PaPAdd(out, k[i].word);
}

// ---------------------------------------------------------------- v3.92 MAKE: a blow and its button
static const char *PaPPad(int b)
{
    static const char *const k[8] = { "A", "B", "X", "Y", "LB", "RB", "LT", "RT" };
    return b >= 0 && b < 8 ? k[b] : NULL;
}
static const char *PaPKey(int c)  // DirectInput's numbers
{
    static const char *const k[] = { "", "Esc", "1", "2", "3", "4", "5", "6", "7", "8", "9", "0", "-", "=", "Backspace", "Tab", "Q", "W", "E", "R", "T", "Y", "U", "I", "O", "P", "[", "]", "Enter", "Ctrl",
        "A", "S", "D", "F", "G", "H", "J", "K", "L", ";", "'", "`", "Shift", "\\", "Z", "X", "C", "V", "B", "N", "M", ",", ".", "/", "Right Shift", "Num *", "Alt", "Space" };
    return c > 0 && c < (int)(sizeof k / sizeof k[0]) ? k[c] : NULL;
}
// v3.104.0 PLAYASFIX (F6): a name cut to what a row holds, always behind a whole thought ("Take a club from Henry's belt, or give it back"): the line below has all of it
#define PPG_LABEL 40  // characters of a row without a value: 390 units at 24 (measured: test\playas_page_test.c)
static void PaPShort(const char *name, size_t max, char *out, size_t n)
{
    static const char *const kAt[] = { " (", " near ", ", " };
    size_t len = strlen(name);
    int i;
    for (i = 0; i < (int)(sizeof kAt / sizeof kAt[0]) && len > max; ++i) {
        const char *const p = strstr(name, kAt[i]);
        if (p && p > name && (size_t)(p - name) < len) len = (size_t)(p - name);
    }
    _snprintf_s(out, n, _TRUNCATE, "%.*s", (int)len, name);
}
static const char *PaPBack(const char *plain, const char *rb, const char *b, const char *key, char *out, size_t n)  // (F8) how to go back without the menu
{
    if (rb && b && key) _snprintf_s(out, n, _TRUNCATE, "%s Or press %s + %s, or %s.", plain, rb, b, key);
    else if (key) _snprintf_s(out, n, _TRUNCATE, "%s Or press %s.", plain, key);
    else _snprintf_s(out, n, _TRUNCATE, "%s", plain);
    return out;
}
static void PaPCombo(const char *name, const unsigned char *with, const unsigned char *b, const unsigned char *k, char *label, size_t ln, char *help, size_t hn)  // (F8) "RB + A: Through a wall" | "Through a wall. X."
{
    const char *const w = with ? PaPPad(with[0]) : NULL, *const p = b ? PaPPad(b[0]) : NULL, *const key = k ? PaPKey(k[1]) : NULL;
    if (p && (w || !with)) _snprintf_s(label, ln, _TRUNCATE, "%s%s%s: %s", w ? w : "", w ? " + " : "", p, name);
    else _snprintf_s(label, ln, _TRUNCATE, "%s", name);
    if (key) _snprintf_s(help, hn, _TRUNCATE, "%s. On the keyboard: %s.", name, key);
    else _snprintf_s(help, hn, _TRUNCATE, "%s.", name);
}
static void PaPStrike(const char *name, const unsigned char *b, const unsigned char *with, char *label, size_t ln, char *help, size_t hn)
{                                                                   // "LB + X: Bite" | "Bite (only close). Ctrl + S or Ctrl + right mouse."
    static const char *const kMouse[3] = { "left mouse", "right mouse", "middle mouse" };
    const char *const p = b ? PaPPad(b[0]) : NULL, *const w = with ? PaPPad(with[0]) : NULL, *const k = b ? PaPKey(b[1]) : NULL, *const wk = with ? PaPKey(with[1]) : NULL;
    const char *const m = b && b[2] < 3 ? kMouse[b[2]] : NULL;
    char keys[80] = "";
    size_t n;
    if (p && (w || !with)) _snprintf_s(label, ln, _TRUNCATE, "%s%s%s: ", w ? w : "", w ? " + " : "", p);
    else label[0] = 0;
    n = strlen(label), PaPShort(name, PPG_LABEL < ln - 1 ? PPG_LABEL - n : ln - 1 - n, label + n, ln - n);
    if (k && (wk || !with)) _snprintf_s(keys, sizeof keys, _TRUNCATE, " %s%s%s", wk ? wk : "", wk ? " + " : "", k);
    if (keys[0] && m && strlen(name) + 2 * strlen(keys) + strlen(m) + 9 < hn) _snprintf_s(keys + strlen(keys), sizeof keys - strlen(keys), _TRUNCATE, " or %s%s%s", wk ? wk : "", wk ? " + " : "", m);
    if (strlen(name) + strlen(keys) + 3 > hn) keys[0] = 0;
    _snprintf_s(help, hn, _TRUNCATE, "%s.%s%s", name, keys, keys[0] ? "." : "");
}

// ---------------------------------------------------------------- the shoulder camera's two factors: 90 % of the way in 0.6 s, then exactly there
static float PaPEase(float k, float to, float dt)
{
    float d;
    if (!(to == to)) to = 1.0f;
    d = to - k;
    if (!(k == k) || fabsf(d) < 0.002f) return to;
    if (!(dt > 0.0f)) return k;
    return k + d * (1.0f - expf(-3.84f * (dt > 0.25f ? 0.25f : dt)));
}
#endif
