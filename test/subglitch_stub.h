// what the cut part of src\subtitles.inc asks of the rest of it (subglitch_test.c)
typedef struct { float x0, y0, x1, y1; DWORD c0; } Rec;
static Rec g_rec[4096];
static int g_recN, g_idx, g_edgeTick, g_burst, g_count = 99;
static SubRange g_rng;
static int QUAD(float x0, float y0, float x1, float y1, float u0, float v0, float u1, float v1, DWORD c0, DWORD c1)
{
    Rec *const r = &g_rec[g_recN++ & 4095];
    (void)u0, (void)v0, (void)u1, (void)v1, (void)c1;
    r->x0 = x0, r->y0 = y0, r->x1 = x1, r->y1 = y1, r->c0 = c0;
    return 1;
}
#define SUB_TYPE_RATE 30.0f
static struct { float x, y0, y1, t, done; double q; int ok; } g_subCur;
static int g_subRN, g_optRingN, g_optRingEnd, g_optRingCopies, g_optRingLast;
static double SubQpc(void) { return 0.0; }
static int SubIndex(void) { return g_idx; }
static const SubRange *SubFind(int i) { (void)i; return &g_rng; }
static int SubSpare(int i) { (void)i; return 9000; }
static int OptRingQuad(int i, float a, float b, float c, float d, float e, float f, float g, float h, DWORD j, DWORD k, int *n)
{
    (void)i, (void)a, (void)b, (void)c, (void)d, (void)e, (void)f, (void)g, (void)h, (void)j, (void)k;
    return *n = 0;
}
static void SubAnim(const SubRange *q, int i, SubAnimT *o)
{
    (void)q, (void)i;
    memset(o, 0, sizeof *o), o->a = o->xs = o->sc = 1.0f, o->glitch = g_burst, o->gtick = (DWORD)g_edgeTick;
}
