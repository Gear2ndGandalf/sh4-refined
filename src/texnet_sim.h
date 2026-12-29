// ================================================================ v3.101.0 POOL: HD pictures and the room left in the 2 GB
// A replacement of [Textures] Folder (and one of custom\) needs room in one piece twice while it is made: the file's bytes and
// Direct3D's own copy (Pool=0: it stays; Pool=1: the staging texture, given back at once). A request that finds no such piece
// is refused, and dgVoodoo2 does not survive a refusal inside itself. So the largest free block is looked at before a batch
// of loads, and a picture that would not leave the reserve free is taken from the file's next smaller level (4096 -> 2048 ->
// 1024); when that is still too much, or the file has no such level, the game's own picture is used.
// Where the numbers come from (SH4PlayableEileen staging\s88_remake\u3\RESULTS.md, sections 1 and 2): beside the copies
// dgVoodoo2 and the display driver take upload memory in blocks of 32 MB, about 1 MB for each MB of pictures loaded at once.
// TN_RESERVE_MB = two such blocks; TnTaken counts a picture twice (its copy + its upload memory).
// RESERVE (play test LIVE3101): with Pool=0 beside dgVoodoo2 one block of about 128 MB is taken for a second after nearly every
// change of room, when the copies are made already: 64 never acted (33 changes, 16 MB left in one piece at worst), 192 = that
// block + 64 did (140 left at worst). With Pool=1 the copies are given back before that block is asked for: 64 is enough there.
// The largest block settles between 185 and 206 there from run to run (LIVE3101B), so one reserve for all sizes decided between
// half size and no pack at all. A picture that takes little (TN_SMALL, 1024 x 1024 DXT3 and below, or a level like it) needs only
// that block's own place, TN_LOW_DGV_MB.
// Pure rules (no game memory, no D3D; the walk is the caller's): texpack.inc asks these; test\texnet_test.c.
#ifndef TEXNET_SIM_H
#define TEXNET_SIM_H

#define TN_RESERVE_MB 64    // [Textures] KeepFreeMB (hidden), 0 = the net is off
#define TN_RESERVE_DGV_MB 192  // the same beside dgVoodoo2 with Pool=0
#define TN_LOW_DGV_MB 136      // there, for a picture that takes no more than TN_SMALL
#define TN_SMALL ((size_t)3 << 19)
#define TN_RESERVE_MAX 512
#define TN_DROP_MAX 2       // at most two levels left out
#define TN_STOCK (-1)

typedef struct {
    int known;              // est is worth something
    size_t est;             // the largest free block as we believe it now: the last walk less what was made since
    int since;              // pictures made since that walk
    unsigned walks;
} TnState;

// ini = the key as read, -1 = absent or out of range: by the situation, asked anew each time (a failed reset turns Pool=1 off)
static int TnReserveMB(int ini, int dgv, int pool) { return ini >= 0 ? ini : dgv && !pool ? TN_RESERVE_DGV_MB : TN_RESERVE_MB; }

static int TnLowMB(int ini, int dgv, int pool) { return ini >= 0 ? ini : dgv && !pool ? TN_LOW_DGV_MB : TN_RESERVE_MB; }  // for the small ones

static size_t TnCopyBytes(const TpDds *t, unsigned k)  // every level from k on
{
    size_t n = 0;
    for (; k < t->levels; ++k) n += t->size[k];
    return n;
}
static unsigned TnDim(unsigned v, unsigned k) { return (v >> k) ? v >> k : 1; }

// Can level k be a texture's first level? It must be in the file, and a DXT texture's first level is whole 4 x 4 blocks.
static int TnCanDrop(const TpDds *t, unsigned k)
{
    if (!k) return 1;
    if (k >= t->levels) return 0;
    return !t->block || (!(TnDim(t->w, k) & 3) && !(TnDim(t->h, k) & 3));
}

// How many levels to leave out so that the picture is w x h (0 = it is, or it cannot be).
static int TnDropTo(const TpDds *t, unsigned w, unsigned h)
{
    unsigned k;
    if (t->w == w && t->h == h) return 0;
    for (k = 1; k <= TN_DROP_MAX; ++k)
        if (TnCanDrop(t, k) && TnDim(t->w, k) == w && TnDim(t->h, k) == h) return (int)k;
    return 0;
}

// *t without its first k levels (the offsets stay the file's).
static void TnShift(TpDds *t, unsigned k)
{
    unsigned l;
    if (!k || k >= t->levels) return;
    t->w = TnDim(t->w, k), t->h = TnDim(t->h, k);
    t->levels -= k;
    for (l = 0; l < t->levels; ++l)
        t->off[l] = t->off[l + k], t->size[l] = t->size[l + k], t->rows[l] = t->rows[l + k], t->rowBytes[l] = t->rowBytes[l + k];
}

// The levels to leave out (kMin .. TN_DROP_MAX) with `largest` bytes free in one piece, or TN_STOCK. A smaller level that is
// no larger than the game's own picture is not taken: that one is there already.
static int TnPick(const TpDds *t, unsigned stockW, unsigned stockH, size_t largest, size_t reserve, size_t low, int kMin)
{
    int k;
    if (kMin > 0 && !TnCanDrop(t, (unsigned)kMin)) kMin = 0;
    for (k = kMin; k <= TN_DROP_MAX; ++k) {
        size_t c, r;
        if (!TnCanDrop(t, (unsigned)k)) break;
        if (k > kMin && TnDim(t->w, (unsigned)k) <= stockW && TnDim(t->h, (unsigned)k) <= stockH) break;
        c = TnCopyBytes(t, (unsigned)k);
        r = c <= TN_SMALL && low < reserve ? low : reserve;
        if (largest >= r && (largest - r) / 2 >= c) return k;
    }
    return TN_STOCK;
}

static void TnTaken(TnState *s, size_t copy)
{
    s->est = s->est / 2 > copy ? s->est - 2 * copy : 0;
    ++s->since;
}

// One picture's turn. fresh = a new batch of loads: the address space is walked. Within a batch the estimate serves; it is walked
// again only when the estimate would make the picture smaller and something was made since the last walk.
static int TnAsk(TnState *s, const TpDds *t, unsigned stockW, unsigned stockH, size_t reserve, size_t low, int kMin, int fresh,
                 size_t (*walk)(void))
{
    int k;
    if (!reserve) return kMin > 0 && TnCanDrop(t, (unsigned)kMin) ? kMin : 0;
    if (fresh || !s->known) s->est = walk(), s->known = 1, s->since = 0, ++s->walks;
    k = TnPick(t, stockW, stockH, s->est, reserve, low, kMin);
    if (k != kMin && s->since) {
        s->est = walk(), s->since = 0, ++s->walks;
        k = TnPick(t, stockW, stockH, s->est, reserve, low, kMin);
    }
    if (k >= 0) TnTaken(s, TnCopyBytes(t, (unsigned)k));
    return k;
}

#endif
