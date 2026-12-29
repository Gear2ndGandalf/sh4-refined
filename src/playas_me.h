// playas_me.h: v3.92 PASA: the one question every other module asks about Play As: "is this enemy the player?"
// Stands alone (no other header), so any .inc and its test can include it. Without playas.dat, or while the player is Henry / Eileen,
// g_paPlay is NULL and both answers are 0: nothing changes anywhere.
#ifndef PLAYAS_ME_H
#define PLAYAS_ME_H
#include <stddef.h>
static unsigned char *volatile g_paPlay;  // the block's state struct while a being is played (playas.inc sets it last, takes it away last); +0x00 mode, +0x04 task, +0x2C made
// v3.92 MAKE: a being made for the player: it is the player from the moment the game has made it, and never one of the next room's by its old address
static const void *volatile g_paBorn;     // made a moment ago, the block has not noted it at +0x04 yet
static volatile int g_paAway;             // the room was loaded anew: +0x04 still names a task of the old one
static volatile unsigned g_paGoneFn;      // the block's end function: it stands as "destroy" in the actor record of every enemy Play As made, and of no other
static volatile int g_paHeld;             // places still borrowed though nobody is played any more: for a body that lies here, or because one could not be given back yet
static const void *volatile g_paMeWork;   // a being of the room: its work and its id when it was taken; the game gives a freed task to the next one who needs it
static volatile unsigned g_paMeId;
static int PaIsMade(const void *task)  // v3.92 MAKE: Play As made it, whether it still is the player or lies here defeated: it belongs in no save and is no kill
{
    const unsigned char *const rec = task && g_paGoneFn ? *(const unsigned char *const volatile *)((const unsigned char *)task + 0x41C) : 0;
    return (size_t)rec >= 0x10000 && *(const volatile unsigned *)(rec + 0x1C) == g_paGoneFn;
}
static unsigned PaRecId(const void *task)  // the id in its actor record, 0 = none
{
    const unsigned char *const rec = *(const unsigned char *const volatile *)((const unsigned char *)task + 0x41C);
    return (size_t)rec >= 0x10000 ? *(const volatile unsigned *)(rec + 0x2C) : 0;
}
static int PaIsMe(const void *task)
{
    const unsigned char *const p = g_paPlay;
    if (!p || !task || *(const volatile int *)p == 0) return 0;
    if (task == g_paBorn) return 1;
    if (g_paAway || *(const void *const volatile *)(p + 4) != task) return 0;
    if (*(const volatile int *)(p + 0x2C)) return PaIsMade(task);  // v3.92 MAKE (F5): the address alone is no proof
    return *(const void *const volatile *)((const unsigned char *)task + 0x408) == g_paMeWork && PaRecId(task) == g_paMeId;
}
static int PaIsMyModel(const void *model)  // v3.92 JOIN913: the body of the being that is played (work +0x30), or a part that hangs on it (+0x50, the bones' parent)
{
    const unsigned char *const p = g_paPlay, *const at = p ? *(const unsigned char *const volatile *)(p + 4) : 0;
    const unsigned char *const t = PaIsMe(at) ? at : (const unsigned char *)g_paBorn, *w, *m, *b = (const unsigned char *)model;
    int i;
    if (!PaIsMe(t) || (size_t)(w = *(const unsigned char *const volatile *)(t + 0x408)) < 0x10000) return 0;
    if ((size_t)(m = *(const unsigned char *const volatile *)(w + 0x30)) < 0x10000) return 0;
    for (i = 0; i < 64 && b && b != m; ++i) b = *(const unsigned char *const *)(b + 0x50);
    return b == m;
}
static int PaGuarded(void) { return g_paPlay != 0 || g_paHeld != 0; }  // v3.92 MAKE: the task loop runs under the guard (PaRunTask)
static int PaMeNow(void) { return g_paPlay != 0; }  // a being is played (until every borrowed place is back)
#endif
