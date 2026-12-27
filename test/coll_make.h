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
// v3.93.1 MIST: the room's model (0xFC030001, dark_sim.h DsScan has the form): one part a quad, each a strip of two triangles
typedef struct { unsigned char f[256 + 64 * 336]; int n; } ModelMake;
static void MmQuad(ModelMake *m, float x0, float z0, float x1, float z1, float y0, float y1)  // y0 at z0, y1 at z1
{
    const float v[4][3] = { { x0, y0, z0 }, { x1, y0, z0 }, { x0, y1, z1 }, { x1, y1, z1 } };
    unsigned char *p = m->f + 256 + 336 * m->n, *r = p + 32;
    int k;
    if (!m->n) memset(m->f, 0, sizeof m->f), *(unsigned *)m->f = 0xFC030001u, ((int *)m->f)[1] = 3, ((int *)m->f)[2] = 64, ((int *)(m->f + 64))[1] = 192;
    if (m->n >= 64) return;
    if (m->n) *(int *)(p - 336) = 336;
    ((int *)(m->f + 64))[0] = ++m->n, ((int *)p)[2] = 32;
    *(int *)(r + 0x20) = 4, *(int *)(r + 0x24) = 4, *(int *)(r + 0x68) = 24, *(int *)(r + 0x74) = 0x80, *(int *)(r + 0x78) = 0x68;
    for (k = 0; k < 4; ++k) ((unsigned short *)(r + 0x80))[k] = (unsigned short)k, memcpy(r + 0x90 + 24 * k, v[k], 12);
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
