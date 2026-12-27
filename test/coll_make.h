// v3.91 STAIRS: a collision file (magic 0xFF11, box tree, polygon lists: the format src\fogfloor_sim.h reads) made of level and sloped
// quads for the tests. Two nodes: the root holds every second quad, its child the others.
#include <string.h>
typedef struct { float q[512][4][3]; unsigned char s[512]; int n; unsigned char f[64 + 512 * 64 + 256]; unsigned size; } CollMake;
static void CmQuad(CollMake *c, float x0, float z0, float x1, float z1, float y0, float y1)  // y0 at z0, y1 at z1; facing up (y grows down)
{
    const float v[4][3] = { { x0, y0, z0 }, { x1, y0, z0 }, { x1, y1, z1 }, { x0, y1, z1 } };
    if (c->n < 512) c->s[c->n] = 0, memcpy(c->q[c->n++], v, sizeof v);
}
// v3.91.2 MISTW: a wall from (x0, z0) to (x1, z1), y0 its top; and what the last quad's surface is made of (2, 3: earth, grass)
static void CmWall(CollMake *c, float x0, float z0, float x1, float z1, float y0, float y1)
{
    const float v[4][3] = { { x0, y0, z0 }, { x1, y0, z1 }, { x1, y1, z1 }, { x0, y1, z0 } };
    if (c->n < 512) c->s[c->n] = 0, memcpy(c->q[c->n++], v, sizeof v);
}
static void CmSoil(CollMake *c) { c->s[c->n - 1] = 2; }
static const unsigned char *CmFile(CollMake *c)
{
    unsigned char *f = c->f, *p = f + 16 + 0x30;
    int part, i, k;
    unsigned char *node = f + 16;
    memset(f, 0, sizeof c->f);
    *(unsigned short *)f = 0xFF11, *(int *)(f + 4) = 16;
    for (part = 0; part < 2; ++part) {
        int cnt = 0;
        *(int *)(node + 0x24) = (int)(p - (node + 0x20));
        for (i = part; i < c->n; i += 2, ++cnt)
            for (k = 0; k < 4; ++k, p += 16) memcpy(p, c->q[i][k], 12), p[12] = k ? 0 : 4, p[14] = k == 3 ? c->s[i] : 0;
        *(int *)(node + 0x20) = cnt;
        if (!part) *(int *)(node + 12) = 1, *(int *)(node + 0x28) = (int)(p - node), node = p, p += 0x30;
    }
    c->size = (unsigned)(p - f);
    return f;
}
