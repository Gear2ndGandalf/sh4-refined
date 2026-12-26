// v3.90 GUM: the Gum Head crash guard, pure part (gumguard.inc; test\gumguard_test.c): who guards the two places.
// Two places are guarded together: the caller's lookup (0x49B70A) and the shared "where does this monster stand" getter
// (0x45C3C0). Playable Eileen v0.78+ guards both herself (a jmp into her dsound.dll, listed in SH4PE_Patches). She patches in
// her DllMain, whose order with this dll's is the loader's: while she is loaded but her jumps are not there yet, the decision
// waits for the first frame (every DllMain has run by then). Never two hooks on one place; both places guarded, or no write.
#ifndef GUMGUARD_SIM_H
#define GUMGUARD_SIM_H

enum { GG_POSTER, GG_ACTOR, GG_N };       // the two places
enum { GGK_STOCK, GGK_HERS, GGK_OTHER };  // what stands at a place: the GOG v7 code, Playable Eileen's hook, anything else
enum { GGD_OFF,      // [Fixes] GumHeadGuard=0 and not (both) hers: nothing written, Gum Heads out
       GGD_WAIT,     // decided at the first frame
       GGD_OURS,     // write[] says where: every place that is not hers
       GGD_HERS,     // both hers: left alone
       GGD_FOREIGN   // other bytes at a place: nothing written, Gum Heads out
};
// kind[] = GGK_*; on = the ini switch; pe = Playable Eileen is loaded; first = the first frame has come
static int GgDecide(const int kind[GG_N], int on, int pe, int first, int write[GG_N])
{
    int i, hers = 0, other = 0;
    for (i = 0; i < GG_N; ++i) {
        write[i] = 0;
        hers += kind[i] == GGK_HERS;
        other += kind[i] == GGK_OTHER;
    }
    if (hers == GG_N) return GGD_HERS;
    if (pe && !first) return GGD_WAIT;  // she may still patch
    if (!on) return GGD_OFF;
    if (other) return GGD_FOREIGN;
    for (i = 0; i < GG_N; ++i) write[i] = kind[i] == GGK_STOCK;
    return GGD_OURS;
}
// may the randomizer make Gum Heads? 1 / 0; -1 = not decided yet. in = Refined's writes are in (GGD_OURS)
static int GgSafe(int decision, int in)
{
    return decision == GGD_WAIT ? -1 : decision == GGD_HERS || (decision == GGD_OURS && in);
}
// the count's line: at once when the first one comes, then at most every 10 s while it grows
#define GG_SAY_MS 10000u
static int GgSayNow(unsigned count, unsigned said, unsigned now, unsigned last)
{
    return count != said && (!said || now - last >= GG_SAY_MS);
}
#endif
