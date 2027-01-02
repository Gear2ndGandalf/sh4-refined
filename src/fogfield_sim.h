// v3.91.2 MISTW: the fog on the floors as a thing of the world. Pure, included by fog_sim.h in the middle (after FogFloorNear): the room's map
// (fogfloor_sim.h FflField: every level floor, landing and the ground, stairs have none) asked along a ray of the fog's grid.
//
// What lies at a point: the layer's floor under it, its height over that floor, and how much mist the map has there. What a ray has passed stays in
// front of all behind it (the most on its way, as v3.91 MIST has it for an eye in the layer), so over a railing one sees the mist of the upper
// floor's edge first and the hall's own mist down there. The table (fw, fa) replaces the one plane of FogRayPoint; a ray that only ever sees
// one whole level floor, the one she stands on, keeps v3.91's code: there the picture is the same to the bit.
#define FOG_FLD_FAR 30000.0f     // (FOG_MIST_W1)
#define FOG_FLD_W 4500.0f        // in a large place: farther off than this ...
#define FOG_FLD_K 0.05f          // ... the layer's soft top rises by this share of the way: a far house front gets no line across
#define FOG_FLD_S 0.10f          // the samples' distance, a share of the depth (more and more past FOG_FLD_S1: never over 40 on a ray)
#define FOG_FLD_S1 40000.0f
#define FOG_FLD_B 0.30f
static float FogFieldY(const FogGroundT *g, const FfdLayer *l) { return fabsf(l->y - g->floorY) <= g->tol && !l->ground ? g->floorY : l->y; }  // (her own floor: where v3.91 has it)
// a layer of the map's floors for g, after FogGroundPlace, before FogGroundFloor puts the kind's own layer in. even: one level floor and nothing else there
static void FogGroundField(FogGroundT *g, const FflField *f, int even)
{
    float best = 1e9f;
    int i;
    g->fld = g->fldV = NULL;
    if (!f || !f->ok || !(g->up > 0.0f)) return;
    g->fld = f, g->tol = even ? 40.0f : 3.0f, g->eyeY = g->c + 1e6f, g->eyeK = 0.0f, g->cutH = 0.0f;
    for (i = 1; i < f->n; ++i)  // (the lowest needs no such cut)
        if (!f->L[i].ground && fabsf(f->L[i].y - g->feetY) <= 60.0f && f->L[i].y > g->c + 20.0f) g->cutH = FogFieldY(g, &f->L[i]) - g->c;
    for (i = 0; i < f->n; ++i) {  // the floor under the eye
        float y, k = FfdAt(f, &f->L[i], g->ex[0], g->ex[1], &y), h;
        if (!f->L[i].ground) y = FogFieldY(g, &f->L[i]);
        h = y - g->c;
        if (!(k > 0.02f) || h < (i ? 0.0f : -FOG_LOW_UNDER) || h + 500.0f * (1.0f - k) >= best) continue;
        best = h + 500.0f * (1.0f - k), g->eyeY = y, g->eyeK = k;
    }
}
static int FogFieldFar(const FflField *f) { return (float)(f->nx > f->nz ? f->nx : f->nz) * f->cell > 2.0f * FFD_END + FOG_FLD_W + 500.0f; }
// is there a layer whose mist can be over the horizon on the screen (its top is over the eye)
static int FogFieldUp(const FogGroundT *g)
{
    int i;
    for (i = 0; i < g->fld->n; ++i)
        if (g->fld->L[i].lo - g->fl.H < g->c) return 1;
    return 0;
}
// v3.93.1 MIST: the grid's rows between y0 and yt (over the horizon). A roof's mist seen from below is a thin band, thinner than the rows' distance: it broke up
// into flecks. So the rows gather where such bands are on the screen (the corners of each layer's box); n rows, spread by 1 - v^(1 / e) without a band
#define FOG_FLD_ROWS 2.0f        // the bands' share of the rows: this : 1
static int FogFieldRows(const FogGroundT *g, float y0, float yt, int n, float e, float *yf)
{
    const float q = g->dx[0][0] * g->dx[0][0] + g->dx[0][1] * g->dx[0][1] + g->dx[0][2] * g->dx[0][2];
    float lo[FFD_LAYERS], len[FFD_LAYERS], a[FFD_LAYERS], sum = 0.0f, was = 0.0f, yw = y0;
    int i, k, m = 0, r = 1;
    if (!g->fld || !(q > 0.0f) || !(yt > y0) || n < 4) return 0;
    for (i = 0; i < g->fld->n; ++i) {
        const FfdLayer *const l = &g->fld->L[i];
        const float over = g->c - (l->y - g->fl.H);
        float p0 = 1e9f, p1 = -1e9f;
        if (l->ground || !(over > 0.0f) || !(l->bx[0] < l->bx[2])) continue;
        for (k = 0; k < 8; ++k) {
            const float X = l->bx[k & 1 ? 2 : 0] - g->ex[0], Z = l->bx[k & 2 ? 3 : 1] - g->ex[1], Y = (k & 4 ? l->y : l->y - g->fl.H) - g->c;
            const float z = (g->dx[0][2] * X + g->d[2] * Y + g->dx[1][2] * Z) / q, y = (g->dx[0][1] * X + g->d[1] * Y + g->dx[1][1] * Z) / q;
            const float s = z > 20.0f ? 0.5f - 0.5f * g->p5 * y / z : -1.0f;  // (overhead or behind: up to the picture's top)
            p0 = s < p0 ? s : p0, p1 = s > p1 ? s : p1;
        }
        p0 -= 0.01f, p1 += 0.01f, p0 = p0 > y0 ? p0 : y0, p1 = p1 < yt ? p1 : yt;
        if (!(p1 > p0)) continue;
        lo[m] = p0, len[m] = p1 - p0, a[m] = FogEaseT(over / 60.0f) * FogEaseT(len[m] / 0.04f), sum += a[m], ++m;
    }
    if (!(sum > 0.0f)) return 0;
    sum = FOG_FLD_ROWS / (sum > 1.0f ? sum : 1.0f), yf[0] = y0;
    for (k = 1; k <= 256 && r < n; ++k) {
        const float y = y0 + (yt - y0) * (float)k / 256.0f, v = (yt - y) / (yt - y0);
        float c = 1.0f - powf(v > 0.0f ? v : 0.0f, 1.0f / e), all = 1.0f;
        for (i = 0; i < m; ++i) {
            const float t = (y - lo[i]) / len[i];
            c += a[i] * sum * (t < 0.0f ? 0.0f : t < 1.0f ? t : 1.0f), all += a[i] * sum;
        }
        for (; r < n && c * (float)n >= (float)r * all; ++r) yf[r] = yw + (y - yw) * (c > was ? ((float)r * all / (float)n - was) / (c - was) : 1.0f);
        was = c, yw = y;
    }
    for (; r < n; ++r) yf[r] = yt;
    return 1;
}
static __forceinline float FogFieldTot(const FogGroundT *g, float xr, float yr, float w)  // hidden of the floor at view depth w on the ray
{
    const float x = w * xr - g->f[0], y = w * yr - g->f[1], z = w - g->f[2], t = sqrtf(x * x + y * y + z * z) / (g->s * g->fl.reachM * FOG_METRE);
    return g->fl.at0 + (g->fl.far_ - g->fl.at0) * FogEaseT(t < 1.0f ? t : 1.0f);
}
static __forceinline void FogFieldPut(float *w, int *n, float v)
{
    int j = *n;
    if (j >= FOG_FLD_N) return;
    while (j > 0 && w[j - 1] > v) w[j] = w[j - 1], --j;
    if (j > 0 && v - w[j - 1] < 0.5f) { for (; j < *n; ++j) w[j] = w[j + 1]; return; }  // (as good as there)
    w[j] = v, ++*n;
}
static void FogFieldRay(const FogGroundT *g, float xr, float yr, FogRayT *r)
{
    const FflField *const f = g->fld;
    const float mx = xr * g->dx[0][0] + yr * g->dx[0][1] + g->dx[0][2], mz = xr * g->dx[1][0] + yr * g->dx[1][1] + g->dx[1][2], m = r->m, s = g->s;
    const float per = sqrtf(mx * mx + mz * mz), lim = g->iwc > 0.0f ? 1.0f / g->iwc : FOG_FLD_FAR * s, H = g->fl.H, cell = per > 1e-6f ? f->cell / per : 1e9f;
    const float kw = FogFieldFar(f) ? FOG_FLD_K / s : 0.0f, w0 = FOG_FLD_W * s;
    // v3.93.1 MIST: from below a roof's edge runs at a slant over the picture, the steeper the nearer it is: there its band is made higher and softer, up to about
    // the way from one of the grid's columns to the next: thinner it would break up into flecks
    const float kb = m < -1e-6f ? FOG_FLD_B * FogEaseT((-m - 0.10f) / 0.35f) * (-m < 0.4f ? -m : 0.4f) : 0.0f;
    struct { const FfdLayer *l; float h0, a, b, tot, sh; int low; } A[FFD_LAYERS];
    float W[FOG_FLD_N + 1], top = 0.0f;
    int i, j, n = 0, na = 0, whole = 1, own = 0;
    r->fn = r->pit = 0, r->wf = 1e9f;
    if (f->plain && kw == 0.0f && FogFieldY(g, &f->L[0]) == g->floorY) return;  // (v3.91's code for the whole picture)
    r->fd = 0.0f;
    for (i = 0; i < f->n; ++i) {
        const FfdLayer *const l = &f->L[i];
        const float y = FogFieldY(g, l), h0 = y - g->c, hT = l->ground ? l->lo - g->c : h0;  // hT: the ground's highest place
        float a, b, hit = 1e9f, seen = 0.0f, w, st, lw = 0.0f, lh = 0.0f, in = -1.0f, last = 0.0f;
        int cross = 0, all = 1, c;
        float lk = 0.0f;  // v4.8.0 EDGE
        if (m > 1e-6f) {
            if (h0 <= 0.0f) continue;
            b = h0 / m, cross = 1, a = hT > H ? (hT - H) / m : 0.0f;
            if (a > w0 && kw > 0.0f) a = (hT - H + kw * w0) / (m + kw);
        } else {
            if (h0 <= 0.0f && !(m < -1e-6f)) continue;
            a = h0 <= 0.0f ? h0 / m : hT <= H ? 0.0f : m + kw > 1e-6f && kw > 0.0f ? (hT - H + kw * w0) / (m + kw) : 1e9f;
            // v3.109.0 MIST: hT, not h0: a ray over the horizon still meets the hills that rise past the eye. With the ground's lowest place it met none: the mist ended
            // in a level line at the height of the eye, straight across every slope (the same number for a level floor)
            b = m < -1e-6f ? (H - hT) / -m : 1e9f;
            if (h0 <= 0.0f) b = (H - h0) / (-m - kb);  // (v3.93.1 MIST)
            if (-m < kw + 1e-6f && kw > 0.0f) b = 1e9f;  // (flatter than its top: it comes back into it far off)
            else if (b > w0 && kw > 0.0f) b = (H - hT - kw * w0) / (-m - kw);
            if (a == 0.0f && b < 0.0f) continue;
        }
        if (l->ends)  // only as far as its map goes
            for (c = 0; c < 2; ++c) {
                const float e = c ? g->ex[1] - f->z0 : g->ex[0] - f->x0, v = c ? mz : mx, L = (float)(c ? f->nz : f->nx) * f->cell;
                if (fabsf(v) > 1e-6f) {
                    const float p = -e / v, q = (L - e) / v, lo = p < q ? p : q, hi = p < q ? q : p;
                    a = a > lo ? a : lo;
                    if (b > hi) b = hi, cross = 0;
                } else if (e < 0.0f || e > L) b = -1.0f;
            }
        if (b > lim) b = lim, cross = 0;
        if (!(a < b)) continue;
        if (l->ends && l->bx[0] < l->bx[2]) {  // v3.93.1 MIST: a ray that misses the box of this floor meets nothing of it: no walk along it (what touches it is walked as before)
            float a0 = a, b0 = b;
            for (c = 0; c < 2; ++c) {
                const float o = l->bx[c] - 1.5f * f->cell, e = g->ex[c] - o, v = c ? mz : mx, L = l->bx[c + 2] + 1.5f * f->cell - o;
                if (fabsf(v) > 1e-6f) {
                    const float p = -e / v, q = (L - e) / v;
                    a0 = a0 > (p < q ? p : q) ? a0 : p < q ? p : q, b0 = b0 < (p < q ? q : p) ? b0 : p < q ? q : p;
                } else if (e < 0.0f || e > L) b0 = -1.0f;
            }
            if (!(a0 < b0)) continue;
        }
        a = a > 1.0f ? a : 1.0f;
        for (w = a, c = 0; c < 48; ++c) {  // how much lies on the way; the ground: where the ray meets it
            float gy = l->y, k = FfdAt(f, l, g->ex[0] + w * mx, g->ex[1] + w * mz, l->ground ? &gy : NULL), h = l->ground ? gy - g->c - m * w : h0 - m * w;
            if (l->ground && h <= 0.0f && c) {
                hit = lh > h ? lw + (w - lw) * lh / (lh - h) : w, b = hit, cross = 1, FogFieldPut(W, &n, hit);
                if (in < 0.0f) {  // v3.109.0 MIST: from over the mist to under the ground in one step (a steep bank): it had none there, a hole in it
                    in = lw + (hit - lw) * (lh > H ? (lh - H) / lh : 0.0f), FogFieldPut(W, &n, in);
                    k = FfdAt(f, l, g->ex[0] + hit * mx, g->ex[1] + hit * mz, NULL), seen = k > seen ? k : seen;
                }
                if (in >= 0.0f)
                    for (j = 1; j < 8; ++j) FogFieldPut(W, &n, in + (hit - in) * (float)j / 8.0f);
                break;
            }
            if (!l->ground || h < H + kw * (w > w0 ? w - w0 : 0.0f)) {
                if (in < 0.0f) in = l->ground && c ? lw : w, FogFieldPut(W, &n, in);
                if (!l->ground && c && !(lk > 0.0f) && k > 0.0f) {  // v4.8.0 EDGE: where the mist begins between two samples. It rose from the sample before: on the ledge under it
                    float p = lw, q = w;
                    for (j = 0; j < 5; ++j) {
                        const float u = 0.5f * (p + q);
                        if (FfdAt(f, l, g->ex[0] + u * mx, g->ex[1] + u * mz, NULL) > 0.0f) q = u;
                        else p = u;
                    }
                    FogFieldPut(W, &n, p), FogFieldPut(W, &n, 0.5f * (p + w));
                }
                lk = k;
                if (k > seen) seen = k;
                last = w;
                all &= k > 0.998f, FogFieldPut(W, &n, w);
            } else in = -1.0f;
            lw = w, lh = h;
            if (w >= b) break;
            st = (FOG_FLD_S + w / (FOG_FLD_S1 * s)) * w, st = st > cell ? st : cell, st = l->ground || st < (b - a) * 0.1f ? st : (b - a) * 0.1f;
            w = w + st * 1.25f < b ? w + st : b;
        }
        if (cross && !l->ground) hit = b;
        if (!(seen > 0.0f)) {  // (a floor without mist is a floor too)
            if (hit < r->wf && FfdSolid(f, l, g->ex[0] + hit * mx, g->ex[1] + hit * mz)) r->wf = hit;
            continue;
        }
        A[na].l = l, A[na].h0 = h0, A[na].a = a, A[na].b = b, A[na].low = i == 0 || l->ground;
        A[na].tot = FogFieldTot(g, xr, yr, hit < 1e8f ? hit : l->ground && !(m > 1e-6f) && last > 0.0f ? last : cross || !(m > 1e-6f) ? 1e7f : (l->ground ? hT : h0) / m) * (1.0f - FogEaseT((a / s - 7500.0f) / (FOG_FLD_FAR - 7500.0f)));
        A[na].sh = m < -1e-6f ? FogEaseT((H - (h0 > 0.0f ? h0 : 0.0f)) / (-m * FOG_LOW_OUT * s)) : 1.0f;
        if (l->ground) A[na].sh = hit < 1e8f || !g->in ? 1.0f : FogLowOut(g, g->eyeY - g->c > 0.0f ? g->eyeY - g->c : 0.0f, m);  // v3.109.0 MIST: (by the ground under the eye, not by the lowest)
        if (kw > 0.0f && m < -1e-6f && b > w0) A[na].sh = 1.0f;
        // from below: only past the floor's edge (v3.93.1 MIST: from however far below: the gate house's roof lost its band against the sky with the eye
        // 350 under it; a storey nothing is drawn for keeps that)
        if (h0 <= 0.0f && !l->ground) A[na].sh *= (l->unseen ? 1.0f - FogEaseT((-h0 - 100.0f) / 250.0f) : 1.0f) * (1.0f - FogEaseT(4.0f * FfdAt(f, l, g->ex[0] + h0 / m * mx, g->ex[1] + h0 / m * mz, NULL)));
        if (hit < r->wf && hit < 1e8f && (FfdSolid(f, l, g->ex[0] + hit * mx, g->ex[1] + hit * mz) || FfdAt(f, l, g->ex[0] + hit * mx, g->ex[1] + hit * mz, NULL) >= 0.5f)) r->wf = hit;
        whole &= all && !l->ground && (kw == 0.0f || b <= w0) && (cross || (m <= 1e-6f && g->in)), own |= y == g->floorY, ++na;
    }
#ifdef FOG_FLD_FORCE  // (a test sees the table beside the old code)
    if (FOG_FLD_FORCE) whole = 0;
#endif
    if (na == 1 && whole && own && !(g->cutH > 0.0f) && (m > 1e-6f || g->in)) return;  // her own floor and nothing else: v3.91's code
    if (!na) { r->tot = 0.0f; return; }
    for (i = 0; i < n; ++i) {
        const float w = W[i];
        float v = 0.0f;
        if (w > r->wf + 0.5f) break;
        for (j = 0; j < na; ++j) {
            FogFloorT fl = g->fl;
            float y = 0.0f, k, h, a;
            if (w < A[j].a - 0.5f || w > A[j].b + 0.5f) continue;
            k = FfdAt(f, A[j].l, g->ex[0] + w * mx, g->ex[1] + w * mz, A[j].l->ground ? &y : NULL);
            if (!(k > 0.0f)) continue;
            h = (A[j].l->ground ? y - g->c : A[j].h0) - m * w, h = h > 0.0f ? h : 0.0f;
            if (w > w0) fl.H += kw * (w - w0);
            if (A[j].h0 <= 0.0f && !A[j].l->ground) fl.H += kb * w;
            a = FogFloorHide(&fl, FogFloorNearS(g, A[j].tot, w, r->S), h) * A[j].sh * k;
            if (a > v) v = a;
        }
        if (g->bR > 0.0f) v *= 1.0f - g->bR * (1.0f - FogEaseT(w / g->wr));
        top = v > top ? v : top;
        if (r->fn > 1 && r->fa[r->fn - 1] == top && r->fa[r->fn - 2] == top) --r->fn;  // (nothing new)
        r->fw[r->fn] = w, r->fa[r->fn++] = top;
    }
    for (j = 0; j < na; ++j) r->pit |= A[j].low && A[j].b == r->wf && !(g->fl.open >= 1.0f);
}
// v3.95.1 MIST: the view depth at which a ray leaves the last floor it passes over, no higher than the mist (0: it passes over none). A pixel with nothing behind it
// (the gap between a car and the end wall of 2:10) gets what a wall there would get: all that lies over the floor in front of it, nothing of what is past its edge
static float FogFieldLeave(const FogGroundT *g, float xr, float yr, const FogRayT *r)
{
    const FflField *const f = g->fld;
    const float mx = xr * g->dx[0][0] + yr * g->dx[0][1] + g->dx[0][2], mz = xr * g->dx[1][0] + yr * g->dx[1][1] + g->dx[1][2], m = r->m;
    const float per = sqrtf(mx * mx + mz * mz), H = g->fl.H, cell = per > 1e-6f ? f->cell / per : 1e9f;
    float best = 0.0f;
    int i, j, c;
    for (i = 0; i < f->n; ++i) {
        const FfdLayer *const l = &f->L[i];
        const float h0 = FogFieldY(g, l) - g->c, hT = l->ground ? l->lo - g->c : h0;
        float a, b, w, st;
        if (m > 1e-6f) a = hT > H ? (hT - H) / m : 0.0f, b = h0 / m;
        else if (m < -1e-6f) a = h0 < 0.0f ? h0 / m : 0.0f, b = (H - hT) / -m;  // v3.109.0 MIST: hT
        else a = 0.0f, b = h0 > 0.0f && hT < H ? FOG_FLD_FAR * g->s : 0.0f;
        for (c = 0; c < 2; ++c) {  // (no farther than the map)
            const float e = c ? g->ex[1] - f->z0 : g->ex[0] - f->x0, v = c ? mz : mx, L = (float)(c ? f->nz : f->nx) * f->cell;
            if (fabsf(v) > 1e-6f) {
                const float p = -e / v, q = (L - e) / v;
                a = a > (p < q ? p : q) ? a : p < q ? p : q, b = b < (p < q ? q : p) ? b : p < q ? q : p;
            } else if (e < 0.0f || e > L) b = -1.0f;
        }
        a = a > best ? a : best;
        if (!(a < b)) continue;
        st = (b - a) / 32.0f, st = st > 0.5f * cell ? st : 0.5f * cell;
        for (w = b * 0.9999f; w > a; w -= st) {
            float y;
            if (l->ground && (FfdAt(f, l, g->ex[0] + w * mx, g->ex[1] + w * mz, &y), y = y - g->c - m * w, y < -1.0f || y > H)) continue;
            if (!FfdBed(f, l, g->ex[0] + w * mx, g->ex[1] + w * mz)) continue;
            for (j = 0; j < 4 && w < b * 0.999f; ++j) {  // (nearer to the edge)
                st *= 0.5f;
                if (w + st < b && FfdBed(f, l, g->ex[0] + (w + st) * mx, g->ex[1] + (w + st) * mz)) w += st;
            }
            best = w;
            break;
        }
    }
    return best;
}
// what the map's layers hide at view depth w (the table)
static __forceinline float FogFieldHide(const FogGroundT *g, const FogRayT *r, float w)
{
    int a = 0, b = r->fn - 1;
    if (w <= r->fw[0]) return w < r->fw[0] - 0.5f ? 0.0f : r->fa[0];
    if (r->pit && w > r->wf) return 1.0f - (1.0f - r->fa[b]) * (g->fl.open + (1.0f - g->fl.open) * expf((r->wf - w) * r->m / FOG_GR_PIT));  // (under the lowest floor: v3.89's pit)
    if (w >= r->fw[b]) return r->fa[b];
    while (b - a > 1) {
        const int c = (a + b) >> 1;
        if (r->fw[c] <= w) a = c;
        else b = c;
    }
    return r->fa[a] + (r->fa[b] - r->fa[a]) * (w - r->fw[a]) / (r->fw[b] - r->fw[a]);
}
// v3.123.0 MIST: the mist's soft end over the void: what hides a pixel with nothing behind it whose ray only passes BESIDE a floor (or beyond `from`, where it left the
// last one: beside the next). FogFieldLeave alone says yes or no, and a line between the two is drawn on FogSheetT's coarse grid as steps. Nearest to the floor's edge the
// mist there counts, less with the distance, none at FOG_FLD_BESIDE. For an eye over a floor only a ray that comes NEARER to another one has it: past the floor's far
// edge nothing changes (the mist before a gap in a wall stays that before the wall beside it). An eye beside the floor (the camera behind a wall that is not drawn from
// there) sees it along the edge too, and less where the ray goes away from it (FOG_FLD_AWAY times as fast)
#define FOG_FLD_BESIDE 200.0f     // units ...
#define FOG_FLD_AWAY 2.0f
#define FOG_FLD_BESIDE1 0.2f      // ... and so much more a unit of the way: far off the sheet's columns are wider than a floor's edge
static __forceinline float FogRayHide(const FogGroundT *g, const FogRayT *r, float w);
static float FogFieldBeside(const FogGroundT *g, float xr, float yr, const FogRayT *r, float from, float had)  // had: what hides it already
{
    const FflField *const f = g->fld;
    const float mx = xr * g->dx[0][0] + yr * g->dx[0][1] + g->dx[0][2], mz = xr * g->dx[1][0] + yr * g->dx[1][1] + g->dx[1][2], m = r->m, per = sqrtf(mx * mx + mz * mz);
    int i, c;
    if (!(per > 1e-6f) || (r->fn && r->fa[r->fn - 1] <= had + 0.002f)) return had;  // (no more mist farther on)
    for (i = 0; i < f->n; ++i) {
        const FfdLayer *const l = &f->L[i];
        const float h0 = FogFieldY(g, l) - g->c, hT = l->ground ? l->lo - g->c : h0, H = g->fl.H;
        float a = from, S = FfdBeside(f, l, g->ex[0], g->ex[1]) * (1.0f / 80.0f), low = 1e9f, b = m > 1e-6f ? h0 / m : h0 > 0.0f && hT < H ? FOG_FLD_FAR * g->s : 0.0f, w, d, was, top;
        for (c = 0; c < 2; ++c) {  // (no farther than it reaches past the floor)
            const float e = g->ex[c], v = c ? mz : mx, q = v > 0.0f ? l->bb[2 + c] + 2.0f * FOG_FLD_BESIDE : l->bb[c] - 2.0f * FOG_FLD_BESIDE;
            if (fabsf(v) > 1e-6f) b = b < (q - e) / v ? b : (q - e) / v;
        }
        if (m > 1e-6f && hT > H && (hT - H) / m > a) a = (hT - H) / m;  // (over it there is nothing to see)
        if (!(a < b)) continue;
        for (was = top = 0.0f, c = 0; a > from && c < 6; ++c) {  // (the way to there: does it come nearer, and from how far?)
            w = from + (a - from) * (float)c / 6.0f, d = FfdBeside(f, l, g->ex[0] + w * mx, g->ex[1] + w * mz);
            top -= c && d > was ? 4.0f * (d - was) : 0.0f, was = d, top = top > d ? top : d, low = low < d ? low : d;
        }
        S = from > 0.0f ? low = 0.0f, S : S, S = S < 1.0f ? S : 1.0f;  // (0: the eye is over the floor)
        d = FfdBeside(f, l, g->ex[0] + a * mx, g->ex[1] + a * mz), was = a > from ? was : d;
        for (w = a, c = 0; c < 48; ++c) {
            const float D = FOG_FLD_BESIDE + FOG_FLD_BESIDE1 * w / g->s;
            float y, k;
            if (l->ground && (FfdAt(f, l, g->ex[0] + w * mx, g->ex[1] + w * mz, &y), y - g->c - m * w < -1.0f)) break;
            if (d > was) top -= 4.0f * (d - was);  // (it goes away from the floor again: what it came from no longer counts; 4: a step of the map's cells is not that yet)
            was = d, top = top > d ? top : d, k = top < D ? top : D;
            low = low < d ? low : d, k = d < k ? FogEaseT(1.0f - d / k) : 0.0f;
            if (S > 0.0f) y = S * FogEaseT(1.0f - (low + FOG_FLD_AWAY * (d - low)) / D), k = y > k ? y : k;
            if (k > had) k *= FogRayHide(g, r, w), had = k > had ? k : had;
            if (w >= b) break;
            d = d > 1.5f * D ? d - D : 0.5f * (d > f->cell ? d : f->cell), w = w + d * 1.25f / per < b ? w + d / per : b;
            d = FfdBeside(f, l, g->ex[0] + w * mx, g->ex[1] + w * mz);
        }
    }
    return had;
}
// ... and of a thing at world place p, view depth w, her feet at `feet` (FogItemFactor)
static float FogFieldItem(const FogGroundT *g, const float p[3], const float feet[3], float w)
{
    float best = 0.0f;
    int i;
    for (i = 0; i < g->fld->n; ++i) {
        const FfdLayer *const l = &g->fld->L[i];
        float y, a, dx = p[0] - feet[0], dy, dz = p[2] - feet[2];
        const float k = FfdAt(g->fld, l, p[0], p[2], &y);
        if (!l->ground) y = FogFieldY(g, l);
        if (!(k > 0.0f) || p[1] > y + 40.0f) continue;
        dy = y - feet[1], a = sqrtf(dx * dx + dy * dy + dz * dz) / (g->fl.reachM * FOG_METRE);
        a = FogFloorNearS(g, g->fl.at0 + (g->fl.far_ - g->fl.at0) * FogEaseT(a), w, FogLowSpan(g)), a = k * FogFloorHide(&g->fl, a, y - p[1] > 0.0f ? y - p[1] : 0.0f);
        best = a > best ? a : best;
    }
    return best;
}
