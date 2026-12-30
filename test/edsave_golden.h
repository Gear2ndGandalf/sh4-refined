// v3.113.0: change lists without a new thing, made the same way every time, and one sum of each file a save writes from them.
// The numbers in edsave_test.c were made with v3.112.0's src\edsave_sim.h: files 1 and 2 (and the list, and pack.ini) must not
// differ by one byte. Addresses and values are invented; the exe is not read.
static unsigned g_goldRnd;
static unsigned GoldRnd(unsigned n) { g_goldRnd = g_goldRnd * 1103515245u + 12345u; return (g_goldRnd >> 8) % n; }
#define GOLD_MAX 400
static int GoldList(EdsChange *c)
{
    const int n = (int)GoldRnd(GoldRnd(3) ? 40 : GOLD_MAX);
    const int mode = (int)GoldRnd(4);  // 0 both files, 1 places only, 2 the rest only, 3 both
    unsigned place = PLC_LO, other = 0x5B8000u;
    int i, k;
    for (i = 0; i < n; ++i) {
        EdsChange *e = &c[i];
        const int kind = mode == 1 ? (int)GoldRnd(2) : mode == 2 ? EDS_GONE + (int)GoldRnd(4) : (int)GoldRnd(6);
        memset(e, 0, sizeof *e);
        e->kind = (unsigned char)kind;
        e->len = (unsigned char)(GoldRnd(4) ? 4 : 1 + GoldRnd(4));
        if (kind == EDS_PLACE || kind == EDS_TURN) place += 4u * (1u + (GoldRnd(3) ? 0u : GoldRnd(9))), e->va = place;
        else other += 4u * (1u + (GoldRnd(3) ? 0u : GoldRnd(9))), e->va = other;
        for (k = 0; k < e->len; ++k) e->now[k] = (unsigned char)GoldRnd(256), e->old[k] = (unsigned char)GoldRnd(256);
        if (!GoldRnd(3)) snprintf(e->what, sizeof e->what, "Sniffer Dog %u: moved", GoldRnd(99));
    }
    for (i = n - 1; i > 0; --i) {  // the caller's order is kept in the list: any order
        const int j = (int)GoldRnd((unsigned)i + 1u);
        const EdsChange t = c[i];
        c[i] = c[j], c[j] = t;
    }
    return n;
}
static void GoldSums(PlcU64 sum[4], int *built)
{
    static EdsChange c[GOLD_MAX];
    int round, f;
    g_goldRnd = 7u, *built = 0;
    for (f = 0; f < 4; ++f) sum[f] = PLC_FNV0;
    for (round = 0; round < 500; ++round) {
        EdsPack p;
        const int n = GoldList(c);
        const int why = EdsBuild(&p, c, n, 5000000u, 0x0123456789ABCDEFull, "Golden", "me", "a line");
        if (why) continue;
        ++*built;
        for (f = 0; f < 4; ++f) {
            const unsigned len = p.f[f].len;
            sum[f] = PlcFnv(sum[f], (const unsigned char *)&len, 4u);
            if (len) sum[f] = PlcFnv(sum[f], p.f[f].b, len);
        }
        EdsFree(&p);
    }
}
