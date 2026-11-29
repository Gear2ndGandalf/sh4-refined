// v3.61 DF361: the Effects preview's depth for a still picture (pure; test\dofpic_sim_test.c). dof.inc DofPicDepth.
// staging/v361_feedback/w2_dof/PLAN.md.
//
// USER_FEEDBACK_v360 issue 5 ("Depth of Field is not showing properly in our preview. It shows in the foreground, not the
// background like it should."): a still picture has no depth buffer, so v3.44 .. v3.60 marked it with a fixed "sample
// depth" (dof_sim.h DofCardG: a floor plane, far at the top, the focus at 52 .. 70 % of the height, near at the bottom).
// The user's picture (Eileen in front, her feet at 96 % of the height, a victim far behind her in the middle) got the
// focus on the corridor behind her and the near blur on her legs: the wrong part. Now the picture's own heat layer (F7
// keeps it beside every picture since v3.59: Thermal's bodies over black, the picture's size) says where the bodies are:
// - the largest body is the subject: in focus (code 0: sharp);
// - the floor rule, anchored at the subject's feet (her lowest row) and scaled by her height on screen: the floor right
//   behind her feet is near her depth and eases to the background within DFP_EASE body heights above the foot line;
//   everything higher is the background (DFP_BG_G: 4 x her distance, past every strength's last far slice, so each
//   strength shows its whole far blur); below the foot line the floor comes nearer (the near side, as in play);
// - every other body (a monster, a footprint) takes the floor's depth at its own foot line (higher on screen = farther).
// A picture without a usable heat layer (taken before v3.59, or nothing hot in it): a person-sized ellipse in the middle
// is the subject (sharp), eased out to the same rule. The title scene (SH4 Refined's own drawn room): its figure's
// triangles are the subject's mask (DfpTriMask).
// The result is a band index a texel (dof_sim.h DofBandGrid: how many band slices the texel lies behind), the same
// strength-free map the pause's depth map holds, so the preview's marking (DofMarkFromBand) and every strength work as
// they do over a paused scene.
#ifndef DOFPIC_SIM_H
#define DOFPIC_SIM_H
#include "dof_sim.h"

#define DFP_BG_G 48.0f        // the background's grid (2 octaves: 4 x the focus distance; the last far slice of any strength is 44)
#define DFP_EASE 0.35f        // body heights above the foot line over which the floor behind the subject reaches the background
#define DFP_NEAR 48.0f        // grid steps a body height below the foot line (half the subject's distance half a body height down)
#define DFP_NEAR_MIN (-40.0f) // the nearest the floor gets (0.31 x the distance)
#define DFP_CELL 8            // the body grid's cell (texels a side): bodies are found as 8-connected groups of cells
#define DFP_LIT 24            // a heat texel is a body's when one of its channels is above this
#define DFP_SUBJ_MIN 4        // a subject has at least this many cells (and DFP_SUBJ_SHARE of the picture's)
#define DFP_SUBJ_SHARE 0.002f
#define DFP_BLOBS_MAX 255     // bodies told apart (more: the rest count as the background)
// no subject: a person-sized ellipse in the middle (centre x 0.5 w, y 0.66 h; radii 0.09 h, 0.27 h: the feet at 0.93 h)
#define DFP_GUESS_CY 0.66f
#define DFP_GUESS_RX 0.09f
#define DFP_GUESS_RY 0.27f
#define DFP_GUESS_EASE 0.5f   // the ellipse's own ease: sharp inside, the rule's depth from 1.5 x its radius

typedef struct { int x0, y0, x1, y1, cells; } DfpBlob;  // a body: texel bounds (x1 / y1 past the last), its cells
typedef struct {
    int blobs;                 // bodies found
    int subject;               // the subject's blob (-1: none, the guess)
    DfpBlob s;                 // the subject's bounds (the guess: the ellipse's)
    float footY, bodyH;        // the rule's anchor (texels)
    int idxFocus, idxBg;       // the band indices of the subject and of the background
} DfpInfo;

static float DfpSmooth(float t) { return t <= 0.0f ? 0.0f : t >= 1.0f ? 1.0f : t * t * (3.0f - 2.0f * t); }
// the floor rule: the grid of a texel in row y (texels), the subject's feet at footY and her height bodyH
static float DfpRowG(float y, float footY, float bodyH)
{
    float d;
    if (!(bodyH > 1.0f)) return DFP_BG_G;
    d = (footY - y) / bodyH;  // body heights above the foot line
    if (d <= 0.0f) {
        const float g = DFP_NEAR * d;
        return g < DFP_NEAR_MIN ? DFP_NEAR_MIN : g;
    }
    return DFP_BG_G * DfpSmooth(d / DFP_EASE);
}
// a grid value's band index: how many band slices (every strength's, dof_sim.h DofBandGrid) lie nearer than it
static int DfpIdx(float g)
{
    static int s_b[DOF_BAND_MAX], s_n = -1;  // (the grid is fixed: made once)
    int i, k = 0;
    if (s_n < 0) s_n = DofBandGrid(s_b);
    for (i = 0; i < s_n; ++i) k += (float)s_b[i] < g;
    return k;
}
// the scratch the build needs: two ints a cell
static size_t DfpWorkInts(int w, int h)
{
    const size_t cw = (size_t)((w + DFP_CELL - 1) / DFP_CELL), ch = (size_t)((h + DFP_CELL - 1) / DFP_CELL);
    return 2u * cw * ch;
}
// the heat layer's texels (BGRX, rows of w) -> a mask (1 = a body texel)
static void DfpMaskFromHeat(const unsigned int *px, int w, int h, unsigned char *mask)
{
    const size_t n = (size_t)w * (size_t)h;
    size_t i;
    for (i = 0; i < n; ++i) {
        const unsigned int p = px[i];
        mask[i] = (unsigned char)(((p & 0xFFu) > DFP_LIT) || ((p >> 8 & 0xFFu) > DFP_LIT) || ((p >> 16 & 0xFFu) > DFP_LIT));
    }
}
// triangles (n vertices, x y pairs in a sw x sh space) filled into a w x h mask (the title scene's figure)
static void DfpTriMask(const float *xy, int n, float sw, float sh, unsigned char *mask, int w, int h)
{
    const float kx = sw > 0.0f ? (float)w / sw : 1.0f, ky = sh > 0.0f ? (float)h / sh : 1.0f;
    int t;
    for (t = 0; t + 2 < n; t += 3) {
        const float ax = xy[2 * t] * kx, ay = xy[2 * t + 1] * ky, bx = xy[2 * t + 2] * kx, by = xy[2 * t + 3] * ky;
        const float cx = xy[2 * t + 4] * kx, cy = xy[2 * t + 5] * ky;
        const float area = (bx - ax) * (cy - ay) - (by - ay) * (cx - ax);
        float fx0 = ax < bx ? ax : bx, fx1 = ax > bx ? ax : bx, fy0 = ay < by ? ay : by, fy1 = ay > by ? ay : by;
        int x, y, x0, x1, y0, y1;
        if (!(area != 0.0f) || area != area) continue;
        if (cx < fx0) fx0 = cx;
        if (cx > fx1) fx1 = cx;
        if (cy < fy0) fy0 = cy;
        if (cy > fy1) fy1 = cy;
        x0 = fx0 < 0.0f ? 0 : (int)fx0, y0 = fy0 < 0.0f ? 0 : (int)fy0;
        x1 = fx1 >= (float)w ? w - 1 : (int)fx1, y1 = fy1 >= (float)h ? h - 1 : (int)fy1;
        for (y = y0; y <= y1; ++y)
            for (x = x0; x <= x1; ++x) {
                const float px = (float)x + 0.5f, py = (float)y + 0.5f;
                const float e0 = ((bx - ax) * (py - ay) - (by - ay) * (px - ax)) / area;
                const float e1 = ((cx - bx) * (py - by) - (cy - by) * (px - bx)) / area;
                const float e2 = ((ax - cx) * (py - cy) - (ay - cy) * (px - cx)) / area;
                if (e0 >= 0.0f && e1 >= 0.0f && e2 >= 0.0f) mask[(size_t)y * (size_t)w + (size_t)x] = 1;
            }
    }
}
// the bodies: 8-connected groups of hot cells, numbered 1.. in lab (0 = cold); their texel bounds. Returns how many
// (at most DFP_BLOBS_MAX; cells of more bodies stay 0: the background)
static int DfpBlobs(const unsigned char *mask, int w, int h, int *lab, int *queue, DfpBlob *bl)
{
    const int cw = (w + DFP_CELL - 1) / DFP_CELL, ch = (h + DFP_CELL - 1) / DFP_CELL;
    int x, y, n = 0, c;
    for (c = 0; c < cw * ch; ++c) lab[c] = 0;
    for (y = 0; y < h; ++y)
        for (x = 0; x < w; ++x)
            if (mask[(size_t)y * (size_t)w + (size_t)x]) lab[(y / DFP_CELL) * cw + x / DFP_CELL] = -1;  // hot, not numbered yet
    for (c = 0; c < cw * ch; ++c) {
        int head = 0, tail = 0;
        if (lab[c] != -1) continue;
        if (n >= DFP_BLOBS_MAX) {  // (too many bodies: this one is background)
            lab[c] = 0;
            continue;
        }
        ++n;
        bl[n - 1].x0 = w, bl[n - 1].y0 = h, bl[n - 1].x1 = bl[n - 1].y1 = 0, bl[n - 1].cells = 0;
        lab[c] = n, queue[tail++] = c;
        while (head < tail) {
            const int q = queue[head++], qx = q % cw, qy = q / cw;
            int dx, dy;
            ++bl[n - 1].cells;
            for (dy = -1; dy <= 1; ++dy)
                for (dx = -1; dx <= 1; ++dx) {
                    const int nx = qx + dx, ny = qy + dy;
                    if (nx < 0 || ny < 0 || nx >= cw || ny >= ch || lab[ny * cw + nx] != -1) continue;
                    lab[ny * cw + nx] = n, queue[tail++] = ny * cw + nx;
                }
        }
    }
    for (y = 0; y < h; ++y)  // the texel bounds (only the hot texels, not the whole cells)
        for (x = 0; x < w; ++x) {
            int b;
            if (!mask[(size_t)y * (size_t)w + (size_t)x] || (b = lab[(y / DFP_CELL) * cw + x / DFP_CELL]) <= 0) continue;
            if (x < bl[b - 1].x0) bl[b - 1].x0 = x;
            if (y < bl[b - 1].y0) bl[b - 1].y0 = y;
            if (x + 1 > bl[b - 1].x1) bl[b - 1].x1 = x + 1;
            if (y + 1 > bl[b - 1].y1) bl[b - 1].y1 = y + 1;
        }
    return n;
}
// The band index map (w x h, one byte a texel) for a picture whose body mask is `mask` (NULL: no layer). lab / queue:
// DfpWorkInts(w, h) ints (lab the first half). 1 = built; *info says what it found.
static int DfpBuild(const unsigned char *mask, int w, int h, int *work, unsigned char *out, DfpInfo *info)
{
    static DfpBlob bl[DFP_BLOBS_MAX];
    const int cw = (w + DFP_CELL - 1) / DFP_CELL, ch = (h + DFP_CELL - 1) / DFP_CELL;
    int *const lab = work, *const queue = work + cw * ch;
    int idxBlob[DFP_BLOBS_MAX + 1];
    int x, y, b, best = -1;
    memset(info, 0, sizeof *info);
    info->subject = -1;
    if (w < 16 || h < 16 || !work || !out) return 0;
    info->blobs = mask ? DfpBlobs(mask, w, h, lab, queue, bl) : 0;
    for (b = 0; b < info->blobs; ++b)
        if (best < 0 || bl[b].cells > bl[best].cells) best = b;
    if (best >= 0 && bl[best].cells >= DFP_SUBJ_MIN && (float)bl[best].cells >= DFP_SUBJ_SHARE * (float)(cw * ch)) info->subject = best;
    if (info->subject >= 0) {
        info->s = bl[best];
        info->footY = (float)bl[best].y1, info->bodyH = (float)(bl[best].y1 - bl[best].y0);
    } else {  // the guess: a person in the middle
        const float cy = DFP_GUESS_CY * (float)h, rx = DFP_GUESS_RX * (float)h, ry = DFP_GUESS_RY * (float)h;
        info->s.x0 = (int)(0.5f * (float)w - rx), info->s.x1 = (int)(0.5f * (float)w + rx);
        info->s.y0 = (int)(cy - ry), info->s.y1 = (int)(cy + ry);
        info->footY = cy + ry, info->bodyH = 2.0f * ry;
    }
    info->idxFocus = DfpIdx(0.0f), info->idxBg = DfpIdx(DFP_BG_G);
    idxBlob[0] = -1;
    for (b = 0; b < info->blobs; ++b)  // each other body at the floor's depth of its own foot line
        idxBlob[b + 1] = b == info->subject ? info->idxFocus : DfpIdx(DfpRowG((float)bl[b].y1, info->footY, info->bodyH));
    for (y = 0; y < h; ++y) {
        const int rowIdx = DfpIdx(DfpRowG((float)y + 0.5f, info->footY, info->bodyH));
        unsigned char *o = out + (size_t)y * (size_t)w;
        const float cy = DFP_GUESS_CY * (float)h, rx = DFP_GUESS_RX * (float)h, ry = DFP_GUESS_RY * (float)h;
        for (x = 0; x < w; ++x) {
            int k = rowIdx;
            if (mask && mask[(size_t)y * (size_t)w + (size_t)x] && (b = lab[(y / DFP_CELL) * cw + x / DFP_CELL]) > 0) k = idxBlob[b];
            else if (info->subject < 0) {  // the guess: sharp inside the ellipse, eased to the rule outside it
                const float ex = ((float)x + 0.5f - 0.5f * (float)w) / rx, ey = ((float)y + 0.5f - cy) / ry;
                const float e = sqrtf(ex * ex + ey * ey);
                if (e < 1.0f + DFP_GUESS_EASE) k = DfpIdx(DfpRowG((float)y + 0.5f, info->footY, info->bodyH) * DfpSmooth((e - 1.0f) / DFP_GUESS_EASE));
            }
            o[x] = (unsigned char)k;
        }
    }
    return 1;
}
// a band index as the map's alpha (dof_sim.h DofBandAlpha)
static unsigned DfpAlpha(int idx) { return DofBandAlpha(idx); }
#endif
