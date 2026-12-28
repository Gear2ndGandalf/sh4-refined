// v3.95.1 WALL2: a small software Direct3D 8 device for walls_fig_host_test.c: it runs the figures' own vertex shaders, keeps every state, and draws colour,
// depth, stencil and a second target. No pictures: a solid colour a corner (the light the shader gives, the walls red).
static const DWORD *g_code[400];
static int g_made;
static float g_c[96][4];
// vs.1.1 with what the figures' shaders use on top of dark_vs11.h's: a0, the matrix macros. 0 = an instruction we do not know
static int Skin(const unsigned *p, const float in[5][4], float pos[4], float d0[4])
{
    float r[12][4] = { 0 }, x[4][4] = { 0 };  // x: oPos, oD0, others
    int a0 = 0;
    if (*p++ != 0xFFFE0101u) return 0;
    for (; *p != 0xFFFFu;) {
        const unsigned op = *p & 0xFFFFu, d = p[1], dt = d >> 28 & 7, dn = d & 0x1FFF;
        const int ns = op == 4 ? 3 : op == 1 || op == 6 || op == 7 ? 1 : 2;
        float s[3][4], v[4] = { 0 }, *w;
        int i, c, k;
        if (op == 0xFFFEu) { p += 1 + (*p >> 16 & 0x7FFF); continue; }
        for (i = 0; i < ns; ++i) {
            const unsigned t = p[2 + i], ty = t >> 28 & 7, nr = (t & 0x7FF) + (t & 0x2000 ? (unsigned)a0 : 0u);
            const float *f = ty == 0 && nr < 12 ? r[nr] : ty == 1 && nr < 5 ? in[nr] : ty == 2 && nr < 96 ? g_c[nr] : NULL;
            if (!f) return 0;
            for (c = 0; c < 4; ++c) s[i][c] = f[t >> 16 >> (2 * c) & 3] * ((t >> 24 & 15) == 1 ? -1.0f : 1.0f);
            if (i == 1 && op >= 20 && op <= 23) {
                const int rows = op == 20 || op == 22 ? 4 : 3, cols = op == 20 || op == 21 ? 4 : 3;
                if (ty != 2 || nr + rows > 96) return 0;
                for (c = 0; c < rows; ++c) for (k = 0; k < cols; ++k) v[c] += s[0][k] * g_c[nr + c][k];
            }
        }
        if (dt == 3) { a0 = (int)floorf(s[0][0]), p += 2 + ns; continue; }
        for (c = 0; c < 4; ++c) switch (op) {
            case 1: v[c] = s[0][c]; break;
            case 2: v[c] = s[0][c] + s[1][c]; break;
            case 4: v[c] = s[0][c] * s[1][c] + s[2][c]; break;
            case 5: v[c] = s[0][c] * s[1][c]; break;
            case 6: v[c] = s[0][3] != 0.0f ? 1.0f / s[0][3] : 1e30f; break;
            case 7: v[c] = s[0][3] != 0.0f ? 1.0f / sqrtf(fabsf(s[0][3])) : 1e30f; break;
            case 8: v[c] = s[0][0] * s[1][0] + s[0][1] * s[1][1] + s[0][2] * s[1][2]; break;
            case 9: v[c] = s[0][0] * s[1][0] + s[0][1] * s[1][1] + s[0][2] * s[1][2] + s[0][3] * s[1][3]; break;
            case 10: v[c] = s[0][c] < s[1][c] ? s[0][c] : s[1][c]; break;
            case 11: v[c] = s[0][c] >= s[1][c] ? s[0][c] : s[1][c]; break;
            case 20: case 21: case 22: case 23: break;
            default: return 0;
        }
        w = dt == 0 && dn < 12 ? r[dn] : dt == 4 && dn == 0 ? x[0] : dt == 5 && dn == 0 ? x[1] : dt == 4 || dt == 6 || dt == 5 ? x[2] : NULL;
        if (!w) return 0;
        for (c = 0; c < 4; ++c) if (d >> 16 >> c & 1) w[c] = v[c];
        p += 2 + ns;
    }
    memcpy(pos, x[0], 16), memcpy(d0, x[1], 16);
    return 1;
}

static int W = 320, H = 180, g_blank;           // g_blank: nothing is painted (the pictures between)
static float g_mat[16];                          // world -> clip
typedef struct Obj { void **vt; int ref; BYTE *p; UINT size; int kind; } Obj;  // 1 vertices, 2 indices, 3 texture, 4 surface
typedef struct { float (*c)[4], *z; BYTE *s; } Tgt;
static Tgt g_t[2];                               // the game's, ours
static Obj g_obj_[6000], g_main, g_mainDs, g_lay, g_layS, g_layD, g_pat;
static int g_objN, g_live, g_dips, g_layMade, g_refuse, g_corners;
static void *g_devVt[100], *g_objVt[24];
static struct { void **vt; } g_devObj;
static struct { DWORD rs[256], ts[8][32], vs, ps; Obj *tex[8], *vb[2], *ib, *rt, *ds; UINT st[2], base; Viewport8 vp; } g_s;
static int g_seenNv[400], g_seens;
static float (*g_seen)[3];                       // where the shader put the corners of the figure's draws (when asked)
static HRESULT __stdcall DTrap(void *d) { (void)d; printf("FAIL: a device method the test does not know\n"); exit(2); }
static ULONG __stdcall OAdd(Obj *o) { return ++o->ref; }
static ULONG __stdcall ORel(Obj *o) { T(o->ref > 0, "a reference too many"); if (!--o->ref) --g_live; return o->ref; }
static HRESULT __stdcall OLock(Obj *o, UINT at, UINT size, BYTE **p, DWORD f) { (void)f; T(at + size <= o->size && o->ref > 0, "a lock"); *p = o->p + at; return 0; }
static HRESULT __stdcall OUnlock(Obj *o) { (void)o; return 0; }
static HRESULT __stdcall ODesc(Obj *o, FxSurfDesc8 *d) { memset(d, 0, sizeof *d); d->fmt = o == &g_mainDs || o == &g_layD ? 75 : 22, d->w = W, d->h = H; return 0; }
static HRESULT __stdcall OSurf(Obj *o, UINT l, Obj **s) { (void)o, (void)l; ++g_layS.ref, *s = &g_layS; return 0; }
static HRESULT __stdcall OTexLock(Obj *o, UINT l, void *lr, const RECT *r, DWORD f) { struct { int pitch; void *bits; } *q = lr; (void)l, (void)r, (void)f; q->pitch = 32, q->bits = o->p; return 0; }
static HRESULT __stdcall OTexUnlock(Obj *o, UINT l) { (void)o, (void)l; return 0; }
static Obj *New(int kind, UINT size) { Obj *o = &g_obj_[g_objN++]; if (g_objN >= 6000) exit(4); o->vt = g_objVt, o->ref = 1, o->p = (BYTE *)calloc(1, size + 16), o->size = size, o->kind = kind, ++g_live; return o; }
static HRESULT __stdcall DCoop(void *d) { (void)d; return 0; }
static HRESULT __stdcall DRs(void *d, DWORD s, DWORD v) { (void)d; g_s.rs[s & 255] = v; return 0; }
static HRESULT __stdcall DGetRs(void *d, DWORD s, DWORD *v) { (void)d; if (s == 47) return E_FAIL; *v = g_s.rs[s & 255]; return 0; }
static HRESULT __stdcall DTss(void *d, DWORD s, DWORD t, DWORD v) { (void)d; g_s.ts[s][t] = v; return 0; }
static HRESULT __stdcall DGetTss(void *d, DWORD s, DWORD t, DWORD *v) { (void)d; *v = g_s.ts[s][t]; return 0; }
static HRESULT __stdcall DTex(void *d, DWORD s, Obj *t) { (void)d; g_s.tex[s] = t; return 0; }
static HRESULT __stdcall DGetTex(void *d, DWORD s, Obj **t) { (void)d; if ((*t = g_s.tex[s]) != NULL) ++(*t)->ref; return 0; }
static HRESULT __stdcall DStream(void *d, UINT i, Obj *b, UINT st) { (void)d; g_s.vb[i] = b, g_s.st[i] = st; return 0; }
static HRESULT __stdcall DGetStream(void *d, UINT i, Obj **b, UINT *st) { (void)d; if ((*b = g_s.vb[i]) != NULL) ++(*b)->ref; *st = g_s.st[i]; return 0; }
static HRESULT __stdcall DIdx(void *d, Obj *b, UINT base) { (void)d; g_s.ib = b, g_s.base = base; return 0; }
static HRESULT __stdcall DGetIdx(void *d, Obj **b, UINT *base) { (void)d; if ((*b = g_s.ib) != NULL) ++(*b)->ref; *base = g_s.base; return 0; }
static HRESULT __stdcall DVs(void *d, DWORD h) { (void)d; g_s.vs = h; return 0; }
static HRESULT __stdcall DGetVs(void *d, DWORD *h) { (void)d; *h = g_s.vs; return 0; }
static HRESULT __stdcall DPs(void *d, DWORD h) { (void)d; g_s.ps = h; return 0; }
static HRESULT __stdcall DGetPs(void *d, DWORD *h) { (void)d; *h = g_s.ps; return 0; }
static HRESULT __stdcall DMakeVs(void *d, const DWORD *decl, const DWORD *code, DWORD *h, DWORD use) { (void)d, (void)decl, (void)use; g_code[g_made] = code, *h = 100 + (DWORD)g_made++; return 0; }
static HRESULT __stdcall DVsc(void *d, DWORD r, const float *f, DWORD c) { (void)d; memcpy(g_c[r], f, 16 * c); return 0; }
static HRESULT __stdcall DGetVsc(void *d, DWORD r, float *f, DWORD c) { (void)d; memcpy(f, g_c[r], 16 * c); return 0; }
static HRESULT __stdcall DMakeVb(void *d, UINT size, DWORD u, DWORD fvf, DWORD pool, Obj **o) { (void)d, (void)u, (void)fvf, (void)pool; *o = New(1, size); return 0; }
static HRESULT __stdcall DMakeIb(void *d, UINT size, DWORD u, DWORD fmt, DWORD pool, Obj **o) { (void)d, (void)u, (void)fmt, (void)pool; *o = New(2, size); return 0; }
static HRESULT __stdcall DVp(void *d, const Viewport8 *v) { (void)d; g_s.vp = *v; return 0; }
static HRESULT __stdcall DGetVp(void *d, Viewport8 *v) { (void)d; *v = g_s.vp; return 0; }
static HRESULT __stdcall DMakeTex(void *d, UINT w, UINT h, UINT l, DWORD u, DWORD f, DWORD p, Obj **o)
{
    (void)d, (void)l, (void)f, (void)p, (void)h;
    if (u == 1) { ++g_layMade, g_lay.vt = g_objVt, ++g_lay.ref, ++g_live, *o = &g_lay; return 0; }
    *o = New(3, 4 * w * h); return 0;
}
static HRESULT __stdcall DMakeDs(void *d, UINT w, UINT h, DWORD f, DWORD ms, Obj **o) { (void)d, (void)w, (void)h, (void)f, (void)ms; ++g_layD.ref, ++g_live, *o = &g_layD; return 0; }
static HRESULT __stdcall DGetRt(void *d, Obj **o) { (void)d; ++g_s.rt->ref, *o = g_s.rt; return 0; }
static HRESULT __stdcall DGetDs(void *d, Obj **o) { (void)d; ++g_s.ds->ref, *o = g_s.ds; return 0; }
static HRESULT __stdcall DSetRt(void *d, Obj *rt, Obj *ds) { (void)d; if (rt) g_s.rt = rt; g_s.ds = ds; g_s.vp.x = g_s.vp.y = 0, g_s.vp.w = W, g_s.vp.h = H; return 0; }
static Tgt *Now(void) { return &g_t[g_s.rt == &g_layS]; }
static HRESULT __stdcall DClear(void *d, DWORD nr, const void *r, DWORD what, DWORD c, float z, DWORD st)
{
    Tgt *const t = Now();
    int i;
    (void)d, (void)nr, (void)r, (void)c;
    for (i = 0; i < W * H; ++i) { if (what & 1) memset(t->c[i], 0, 16); if (what & 2) t->z[i] = z; if (what & 4) t->s[i] = (BYTE)st; }
    return 0;
}
static int Cmp(DWORD f, float a, float b) { switch (f) { case 1: return 0; case 2: return a < b; case 3: return a == b; case 4: return a <= b; case 5: return a > b; case 6: return a != b; case 7: return a >= b; } return 1; }
static void StOp(BYTE *s, DWORD op) { const BYTE m = (BYTE)g_s.rs[59]; BYTE v = *s; if (op == 2) v = 0; else if (op == 3) v = (BYTE)g_s.rs[57]; else if (op == 6) v = (BYTE)~v; *s = (BYTE)((*s & ~m) | (v & m)); }
typedef struct { float c[4], rgba[4], u, v; } V;
static void Tri(const V *a, const V *b, const V *c, int pre)
{
    const V *const v[3] = { a, b, c };
    Tgt *const t = Now();
    const DWORD *const rs = g_s.rs;
    double x[3], y[3], z[3], iw[3], area;
    int i, k, px, py, x0, x1, y0, y1;
    for (i = 0; i < 3; ++i)
        if (pre) x[i] = v[i]->c[0], y[i] = v[i]->c[1], z[i] = v[i]->c[2], iw[i] = 1;
        else iw[i] = 1.0 / v[i]->c[3], x[i] = (v[i]->c[0] * iw[i] + 1) * 0.5 * W - 0.5, y[i] = (1 - v[i]->c[1] * iw[i]) * 0.5 * H - 0.5, z[i] = v[i]->c[2] * iw[i];
    area = (x[1] - x[0]) * (y[2] - y[0]) - (x[2] - x[0]) * (y[1] - y[0]);
    if (area == 0) return;
#define MN(a, b, c) min(a, min(b, c))
#define MX(a, b, c) max(a, max(b, c))
    x0 = (int)ceil(max(0, MN(x[0], x[1], x[2]))), x1 = (int)floor(min(W - 1.0, MX(x[0], x[1], x[2])));
    y0 = (int)ceil(max(0, MN(y[0], y[1], y[2]))), y1 = (int)floor(min(H - 1.0, MX(y[0], y[1], y[2])));
    for (py = y0; py <= y1; ++py) for (px = x0; px <= x1; ++px) {
        const int at = py * W + px, s = area > 0 ? 1 : -1;
        double w[3], d, u = 0, vv = 0, zz = 0;
        float col[4] = { 0 }, tex[4] = { 1, 1, 1, 1 }, al, tf = (rs[60] >> 24) / 255.0f;
        int skip = 0;
        for (i = 0; i < 3 && !skip; ++i) {
            const int j = (i + 1) % 3, l = (i + 2) % 3;
            w[i] = ((x[l] - x[j]) * (py - y[j]) - (y[l] - y[j]) * (px - x[j])) / area;
            if (w[i] < 0 || (w[i] == 0 && ((y[l] - y[j]) * s > 0 || (y[l] == y[j] && (x[l] - x[j]) * s < 0)))) skip = 1;
        }
        if (skip) continue;
        d = w[0] * iw[0] + w[1] * iw[1] + w[2] * iw[2];
        for (i = 0; i < 3; ++i) { const double q = w[i] * iw[i] / d; zz += w[i] * z[i], u += q * v[i]->u, vv += q * v[i]->v; for (k = 0; k < 4; ++k) col[k] += (float)q * v[i]->rgba[k]; }
        if (pre && g_s.tex[0] == &g_lay) { const int tx = (int)floor(u * W + 1e-2), ty = (int)floor(vv * H + 1e-2); memcpy(tex, g_t[1].c[ty * W + tx], 16); }
        else if (pre && g_s.tex[0]) tex[3] = (((DWORD *)g_s.tex[0]->p)[((int)floor(vv * 8 + 1e-3) & 7) * 8 + ((int)floor(u * 8 + 1e-3) & 7)] >> 24) / 255.0f;
        // stage 0: colour 2 its first argument, 4 times (0 = diffuse, 2 = texture); alpha the same, 7 add; stage 1: what the faint layer uses
        if (g_s.ts[0][1] == 2 && g_s.ts[0][2] == 2) memcpy(col, tex, 12);
        al = g_s.ts[0][4] == 2 ? g_s.ts[0][5] == 3 ? tf : g_s.ts[0][5] == 0 ? col[3] : tex[3] : g_s.ts[0][4] == 7 ? tex[3] + col[3] : tex[3] * col[3];
        if (g_s.ts[1][1] != 1 && g_s.ts[1][4] == 4 && g_s.ts[1][6] == 3) al *= tf;
        al = al > 1 ? 1 : al;
        if (rs[15] && !Cmp(rs[25], floorf(al * 255 + 0.5f), (float)rs[24])) continue;
        if (rs[52] && !Cmp(rs[56], (float)(rs[57] & rs[58]), (float)(t->s[at] & rs[58]))) { StOp(&t->s[at], rs[53]); continue; }
        if (rs[7] && !Cmp(rs[23], (float)zz, t->z[at])) { if (rs[52]) StOp(&t->s[at], rs[54]); continue; }
        if (rs[52]) StOp(&t->s[at], rs[55]);
        if (rs[7] && rs[14]) t->z[at] = (float)zz;
        if (rs[168] & 7) for (k = 0; k < 3; ++k) t->c[at][k] = rs[27] ? t->c[at][k] * (rs[20] == 2 ? 1 : 1 - al) + col[k] * al : col[k];
        if (rs[168] & 8) t->c[at][3] = al;
    }
}
static void Clipped(const V *a, const V *b, const V *c)
{
    const V *const v[3] = { a, b, c };
    V o[4];
    int i, k, m = 0;
    for (i = 0; i < 3; ++i) {
        const V *const p = v[i], *const q = v[(i + 1) % 3];
        if (p->c[3] >= 10) o[m++] = *p;
        if ((p->c[3] >= 10) != (q->c[3] >= 10)) { const float t = (10 - p->c[3]) / (q->c[3] - p->c[3]); for (k = 0; k < 10; ++k) ((float *)&o[m])[k] = ((const float *)p)[k] + (((const float *)q)[k] - ((const float *)p)[k]) * t; ++m; }
    }
    for (i = 2; i < m; ++i) Tri(&o[0], &o[i - 1], &o[i], 0);
}
static void Clip(const float *p, float *c) { int k; for (k = 0; k < 4; ++k) c[k] = p[0] * g_mat[k] + p[1] * g_mat[4 + k] + p[2] * g_mat[8 + k] + g_mat[12 + k]; }
static float g_up = 1;                           // the figures' shaders give y this way up
static HRESULT __stdcall DDip(void *d, DWORD type, UINT low, UINT nv, UINT at, UINT cnt)
{
    static V v[0x10000];
    const WORD *const ix = (const WORD *)g_s.ib->p + at;
    UINT i;
    (void)d, ++g_dips;
    if (g_refuse && !--g_refuse) return E_FAIL;
    T((type == 5 ? at + cnt + 2 : at + 3 * cnt) * 2 <= g_s.ib->size && nv * g_s.st[0] <= g_s.vb[0]->size && !low && g_s.ib->ref > 0, "a draw within its buffers");
    if (g_blank && !g_seen) return 0;
    if (g_seen && g_s.vs != 77) g_seenNv[g_seens++ % 400] = (int)nv;
    for (i = 0; i < nv; ++i) {
        const float *const f = (const float *)(g_s.vb[0]->p + i * g_s.st[0]);
        memset(&v[i], 0, sizeof v[i]);
        if (g_s.vs == 77) { const BYTE *const c = (const BYTE *)(f + 3); int k; Clip(f, v[i].c); for (k = 0; k < 3; ++k) v[i].rgba[k] = 0.25f + 0.6f * c[2 - k] / 255; v[i].rgba[3] = 1; }
        else {
            const float in[5][4] = { { f[0], f[1], f[2], 1 }, { f[3], f[4], f[5], 1 }, { f[6], f[7], 0, 1 }, { f[8], f[9], f[10], f[11] }, { f[12], f[13], f[14], f[15] } };
            float pos[4], d0[4];
            if (!Skin((const unsigned *)g_code[g_s.vs - 100], in, pos, d0)) { T(0, "the shader ran wrong"); return 0; }
            pos[1] *= g_up;
            if (g_seen) memcpy(g_seen[g_corners++], pos, 12);
            Clip(pos, v[i].c), v[i].rgba[0] = 0.15f + 0.6f * d0[0], v[i].rgba[1] = 0.15f * d0[1], v[i].rgba[2] = 0.12f * d0[2], v[i].rgba[3] = 1;
        }
    }
    if (g_blank) return 0;
    for (i = 0; i < cnt; ++i) {
        const WORD *const q = type == 5 ? ix + i : ix + 3 * i;
        if (q[0] != q[1] && q[1] != q[2] && q[0] != q[2]) Clipped(&v[q[0]], &v[q[1]], &v[q[2]]);
    }
    return 0;
}
static HRESULT __stdcall DUp(void *d, DWORD type, UINT cnt, const void *data, UINT st)
{
    const SpVtx *const q = (const SpVtx *)data;
    V v[3];
    UINT i, k;
    (void)d, (void)type;
    T(st == sizeof(SpVtx) && g_s.vs == 0x144, "a flat draw");
    for (i = 0; i < cnt && !g_blank; ++i) {
        for (k = 0; k < 3; ++k) { const SpVtx *const p = &q[3 * i + k]; const float c[4] = { p->x, p->y, p->z, 1 }; memcpy(v[k].c, c, 16), v[k].rgba[0] = v[k].rgba[1] = v[k].rgba[2] = 1, v[k].rgba[3] = (p->c >> 24) / 255.0f, v[k].u = p->u, v[k].v = p->v; }
        Tri(&v[0], &v[1], &v[2], 1);
    }
    g_s.vb[0] = NULL, g_s.st[0] = 0;  // (as Direct3D 8 leaves it)
    return 0;
}
static void DevMake(void)
{
    int i;
    for (i = 0; i < 100; ++i) g_devVt[i] = (void *)DTrap;
    for (i = 0; i < 24; ++i) g_objVt[i] = (void *)DTrap;
    g_objVt[1] = OAdd, g_objVt[2] = ORel, g_objVt[8] = ODesc, g_objVt[11] = OLock, g_objVt[12] = OUnlock, g_objVt[15] = OSurf, g_objVt[16] = OTexLock, g_objVt[17] = OTexUnlock;
    g_devVt[3] = DCoop, g_devVt[20] = DMakeTex, g_devVt[23] = DMakeVb, g_devVt[24] = DMakeIb, g_devVt[26] = DMakeDs, g_devVt[31] = DSetRt, g_devVt[32] = DGetRt, g_devVt[33] = DGetDs, g_devVt[36] = DClear;
    g_devVt[40] = DVp, g_devVt[41] = DGetVp, g_devVt[50] = DRs, g_devVt[51] = DGetRs, g_devVt[60] = DGetTex, g_devVt[61] = DTex, g_devVt[62] = DGetTss, g_devVt[63] = DTss, g_devVt[71] = DDip, g_devVt[72] = DUp;
    g_devVt[75] = DMakeVs, g_devVt[76] = DVs, g_devVt[77] = DGetVs, g_devVt[79] = DVsc, g_devVt[80] = DGetVsc, g_devVt[83] = DStream, g_devVt[84] = DGetStream, g_devVt[85] = DIdx, g_devVt[86] = DGetIdx, g_devVt[88] = DPs, g_devVt[89] = DGetPs;
    g_main.vt = g_mainDs.vt = g_layS.vt = g_layD.vt = g_objVt, g_main.ref = g_mainDs.ref = 1;
    for (i = 0; i < 2; ++i) g_t[i].c = calloc(16, 1280 * 720), g_t[i].z = calloc(4, 1280 * 720), g_t[i].s = calloc(1, 1280 * 720);
    g_s.rt = &g_main, g_s.ds = &g_mainDs, g_s.vp.w = W, g_s.vp.h = H, g_s.vp.maxZ = 1;
    g_devObj.vt = g_devVt, DEV = &g_devObj;
}
