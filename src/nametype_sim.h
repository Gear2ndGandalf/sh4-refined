// v3.114.0 A1: typing a short name with the window's key messages: the rules of v3.106.0 CHP (ownpreset_sim.h), now for the Randomizer's own presets and
// for the names of the editor's packs. No Windows calls, no globals (test\ownpreset_test.c, test\editor_test.c).
#ifndef NAMETYPE_SIM_H
#define NAMETYPE_SIM_H
#include <stdio.h>
#include <string.h>
#define OPE_MAX 32
typedef int (*OpsTakes)(const char *name, size_t n, unsigned c);  // 1 = c may stand behind the n characters of name (its length limit too)
typedef struct { int on, slot, n, fresh; OpsTakes takes; char s[OPE_MAX + 1]; } OpsEdit;  // fresh = a proposed name stands there, marked: the first letter takes its place
enum { OPE_NONE, OPE_TYPED, OPE_REFUSED, OPE_KEEP, OPE_LEAVE };
static void OpsEditBegin(OpsEdit *e, OpsTakes takes, int slot, const char *name, const char *own)
{
    memset(e, 0, sizeof *e);
    e->on = 1, e->takes = takes, e->slot = slot, e->fresh = !name[0];
    _snprintf_s(e->s, sizeof e->s, _TRUNCATE, "%s", name[0] ? name : own);
    e->n = (int)strlen(e->s);
}
static int OpsEditChar(OpsEdit *e, unsigned c)  // WM_CHAR: a character of the player's own keyboard layout
{
    if (!e->on || c < 0x20 || c == 0x7F) return OPE_NONE;  // (Enter, Esc and Backspace come as keys; Ctrl + a letter is nothing)
    if ((!e->fresh && e->n >= OPE_MAX) || !e->takes(e->s, e->fresh ? 0 : (size_t)e->n, c)) return OPE_REFUSED;
    if (e->fresh) e->fresh = 0, e->n = 0;
    e->s[e->n++] = (char)c, e->s[e->n] = 0;
    return OPE_TYPED;
}
static int OpsEditKey(OpsEdit *e, unsigned vk, int repeat)  // WM_KEYDOWN; a held Enter or Esc from before is no answer
{
    if (!e->on) return OPE_NONE;
    if (vk == 0x08) {
        if (!e->n) return repeat ? OPE_NONE : OPE_REFUSED;
        e->s[--e->n] = 0, e->fresh = 0;
        return OPE_TYPED;
    }
    if (repeat || (vk != 0x0D && vk != 0x1B)) return OPE_NONE;
    while (e->n && e->s[e->n - 1] == ' ') e->s[--e->n] = 0;
    return vk == 0x0D ? OPE_KEEP : OPE_LEAVE;
}
// a message of the window while a name is typed: 1 = it was the typing's and goes no farther, *r = what it did. ended: Enter or Esc came already
static int OpsEditMsg(OpsEdit *e, int ended, unsigned msg, unsigned wp, long lp, int *r)
{
    *r = OPE_NONE;
    switch (msg) {
    case 0x100: if (!ended) *r = OpsEditKey(e, wp, (lp & 0x40000000) != 0); return 1;  // WM_KEYDOWN
    case 0x102: if (!ended) *r = OpsEditChar(e, wp); return 1;                         // WM_CHAR
    case 0x104: case 0x105: return wp != 0x73;                                         // WM_SYSKEYDOWN, WM_SYSKEYUP: Alt+F4 stays Windows'
    case 0x101: case 0x106: return 1;                                                  // WM_KEYUP, WM_SYSCHAR
    }
    return 0;
}
#endif
