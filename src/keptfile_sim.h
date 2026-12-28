// v3.100.1 PARK: the kept-file guard, pure part (keptfile.inc; test\keptfile_test.c): who has the place 0x4173BE, and the count's line.
// One place, decided once at the start. Playable Eileen v1.47.0+ has the same repair (her S88 PARK, a jmp at the same place); both
// dlls patch in their DllMain and each compares the bytes first, so whoever comes first has it and the other one stays out: never
// two jumps, never none. Hers works for Henry too (her hook has no On / Off gate). An older one of hers does not touch the place.
#ifndef KEPTFILE_SIM_H
#define KEPTFILE_SIM_H

enum { KFK_STOCK, KFK_HERS, KFK_OTHER };              // what stands there: the GOG v7 code, Playable Eileen's jump, anything else
enum { KFD_OFF, KFD_OURS, KFD_HERS, KFD_FOREIGN };    // only KFD_OURS writes
static int KfgDecide(int kind, int on)
{
    if (kind == KFK_HERS) return KFD_HERS;
    if (!on) return KFD_OFF;
    return kind == KFK_STOCK ? KFD_OURS : KFD_FOREIGN;
}
#endif
