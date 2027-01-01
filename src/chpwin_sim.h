// v3.106.0 CHP: the window on the right of the three Chances pages (Item Drops, World Items, Enemy Spawns): the picture's frame, the name,
// "1 in 38 kills", a small head line, the round pie, up to eight lines with numbers and a foot line. The pure part: types, layout, how a text
// is made to fit, the geometry. No game memory, no Windows. chpwin.inc draws it; test\chpwin_test.c checks it and draws it into a picture.
//
// Units: the 512 x 448 page (graph.inc GraphMap: pixel = ox + x * sx, oy + y * sy). A page unit is wider than high on the screen (17 % at every
// size but 5:4), so everything that has to be round or square is made in heights: x distances times asp = sy / sx.
// Two kinds of text: the small 5 x 7 letters (perfhud_sim.h's font) are part of the geometry; the name and the odds are the game's own letters:
// here only their place, letter spacing and size (ChpwBig), the caller hands them to the game.
// A text that is too wide: first closer letters, then smaller ones, then cut with "..". Never over the window's edge.
//
// For the page builder (brief B):
//   slice[].rgb   the plain colour of its class (0xRRGGBB; the top byte is ignored). Neighbours with the same colour are shaded in turns here,
//                 and the chosen slice is made lighter here: do neither yourself
//   slice[].frac  0 .. 1 of the whole; what is missing to 1 is drawn as empty track. A slice of 0 may stay in the list (the pointer finds it)
//   footName      beside its number when both fit in one row, else the number stands in the row under it
#ifndef CHPWIN_SIM_H
#define CHPWIN_SIM_H
#include "graph_sim.h"

enum { CHPW_SLICES = 48, CHPW_LINES = 8, CHPW_MORE = 2 };
typedef struct { float frac; unsigned long rgb; int sel; } ChpWinSlice;  // clockwise from the top; frac 0..1 (sum <= 1); sel = pulled out, with the pointer
typedef struct { unsigned long rgb; char name[32]; float pct; int arrow; int hot; } ChpWinLine;  // arrow +1 / -1 / 0: rose / fell since the page was opened; hot = bright
typedef struct { char name[32], text[24]; unsigned long rgb; } ChpWinMore;  // rgb 0: the foot's colour
typedef struct {
    int kind, pic;             // kind 0 item (pic = entry 0..38), 1 enemy (pic = index in kWtEnemies); pic -1 = none ("All Enemies" and the like)
    unsigned long nameRgb;     // the name, for items the frame round the picture too (the rarity's colour; enemies: white)
    char name[40], odds[40];   // "Medical Kit", "1 in 10 kills"
    char head[48];             // the small line over the pie: "WHAT GUM HEAD LEAVES"
    int nSlice, nLine;
    ChpWinSlice slice[CHPW_SLICES];
    ChpWinLine line[CHPW_LINES];
    int nMore;
    ChpWinMore more[CHPW_MORE];        // v4.0.0 HUNDRED: rows under the gap, before the foot: "TOTAL" "97.00 %"
    char footName[32], footText[24];   // under a gap: "ALL WEAPONS" "1.35 %", or "MONSTERS : VICTIMS" "1.5 : 1"; empty = none
} ChpWinIn;

// ---- the places (page units)
#define CHPW_X0 365.0f
#define CHPW_X1 506.0f
#define CHPW_Y0 94.0f
#define CHPW_Y1 415.0f
#define CHPW_CX (0.5f * (CHPW_X0 + CHPW_X1))
#define CHPW_PAD 4.0f                              // the small letters' distance from the window's edge
#define CHPW_BOX_Y 97.0f                           // the picture's frame: its top and its side (a square on the screen)
#define CHPW_BOX_H 70.5f
#define CHPW_PIC_H 65.0f                           // the picture in it
#define CHPW_NAME_Y 162                            // the name, the game's font 0
#define CHPW_ODDS_Y 184                            // the odds, font 1
#define CHPW_BIG_ROOM (CHPW_X1 - CHPW_X0 - 8.0f)   // 133: 4 units air on both sides, the shadow (2 to the right) in it
#define CHPW_BIG_SP 0.8f                           // the closest letters of the game's fonts (2.5 = normal, font units)
#define CHPW_BIG_MIN 0.5f                          // the smallest size
#define CHPW_HEAD_Y 212.0f
#define CHPW_PIE_CY 280.0f
#define CHPW_PIE_R 54.0f
#define CHPW_PIE_REACH 11.5f                       // the pulled-out slice and the pointer reach this far over the rim (GR_PIE_REACH)
#define CHPW_LINE_Y 346.0f
#define CHPW_LINE_B 413.0f                         // the lowest line's bottom edge at most
#define CHPW_LINE_X (CHPW_X0 + CHPW_PAD)           // the coloured square; its name 7 units right of it
#define CHPW_NUM_X1 (CHPW_X1 - CHPW_PAD)           // the numbers' right edge
#define CHPW_ARROW_X 448.5f                        // the small arrow, 5.5 wide; "100.00 %" starts at 455
#define CHPW_MIN_DEG 1.0f                          // a chosen slice smaller than this is not pulled out: only the pointer shows it
#define CHPW_SMALL_ADV 5.4f                        // the closest small letters (6 = normal, 5 = they touch)
#define CHPW_SMALL_MIN 0.6f                        // the smallest small letters
#define CHPW_HEAD_ONE 0.8f                         // a head line that had to be smaller than this in one row takes two rows
#define CHPW_LABELS (2 + 2 * CHPW_LINES + 2 * CHPW_MORE + 2)
#define CHPW_MAX_VTX 24576
#define CHPW_ARROW_C 0xFFFFF0A0u
#define CHPW_ROWS_X0 30.0f                        // the darkening behind the page's rows (their values stand on the background's bright door): from here ..
#define CHPW_ROWS_X1 58.0f                         // .. full from here to the window
#define CHPW_ROWS_C 0xE00A0A10u                    // v3.119.0: 88 % (was 61 %)
#define CHPW_FRAME_ENEMY 0xFF8C8C96u  // the frame round an enemy's picture

// ---------------------------------------------------------------- texts that fit
typedef struct { char t[48]; float x, y, adv, s, w; unsigned c; } ChpwSmall;  // top-left, the letters' advance, their size (1 = a page unit a font pixel), the width
typedef struct { float sp, s, w; int cut; } ChpwBig;                          // the game's letters: spacing, size (1 = full), width in page units; cut = has to be cut to CHPW_BIG_ROOM / CHPW_BIG_MIN at CHPW_BIG_SP
static float ChpwSmallW(int n, float adv, float s) { return n > 0 ? (float)(n - 1) * adv + 5.0f * s : 0.0f; }
// src in at most `room` units at size s0 (a page with many lines has smaller ones) or smaller
static void ChpwFitSmall(ChpwSmall *o, const char *src, float room, float s0)
{
    int n = src ? (int)strlen(src) : 0;
    if (n > 47) n = 47;
    memset(o, 0, sizeof *o);
    o->s = s0, o->adv = 6.0f * s0;
    if (n < 1 || !(room >= 5.0f * CHPW_SMALL_MIN)) return;
    memcpy(o->t, src, (size_t)n);
    if (ChpwSmallW(n, o->adv, s0) > room) {
        const float a = n > 1 ? (room - 5.0f * s0) / (float)(n - 1) : 0.0f;
        if (a >= CHPW_SMALL_ADV * s0) o->adv = a;                         // closer
        else {
            o->s = room / ((float)(n - 1) * CHPW_SMALL_ADV + 5.0f);       // smaller
            if (o->s < CHPW_SMALL_MIN) {                                  // cut
                char b[GR_LABEL_CHARS + 1];
                o->s = CHPW_SMALL_MIN;
                n = GrFit(b, src, 1 + (int)((room / CHPW_SMALL_MIN - 5.0f) / CHPW_SMALL_ADV + 0.001f));
                memcpy(o->t, b, (size_t)n + 1);
            }
            o->adv = CHPW_SMALL_ADV * o->s;
        }
    }
    o->w = ChpwSmallW(n, o->adv, o->s);
}
// a text of the game's letters: w its width at the spacing sp now in use, n its letters. The rules of look_sim.h LkWidthAt (1.25 font units a page unit)
static void ChpwFitBig(ChpwBig *o, float w, int n, float sp, float room)
{
    o->sp = sp, o->s = 1.0f, o->w = w, o->cut = 0;
    if (!(w > room) || n < 1) return;
    o->sp = sp - (w - room) * 1.25f / (float)n;
    if (o->sp >= CHPW_BIG_SP) {
        o->w = room;
        return;
    }
    o->sp = sp < CHPW_BIG_SP ? sp : CHPW_BIG_SP;
    w -= (float)n * (sp - o->sp) / 1.25f;
    o->s = room / w, o->w = room;
    if (o->s < CHPW_BIG_MIN) o->s = CHPW_BIG_MIN, o->cut = 1;
}
// how much lower a smaller text starts so that its letters keep their middle (font 0's stand 17.5 units under the text's y, font 1's 14.5)
static int ChpwBigDown(int font, float s) { return (int)((font ? 14.5f : 17.5f) * (1.0f - s) + 0.5f); }

// ---------------------------------------------------------------- the layout
typedef struct {
    int frame;                                    // a picture is wanted: its frame and its place
    float bx0, by0, bx1, by1, px, py, pw, ph;
    float cx, cy, R, asp;                         // the pie: R in heights (its width on the page is R * asp)
    int nText;
    ChpwSmall text[CHPW_LABELS];
    int nLine;
    struct { float y, s, x1; int arrow; unsigned c; } line[CHPW_LINES];  // the square's top, the size of the row, the square's right edge
    float bottom;                                 // the lowest text's bottom edge
} ChpwLayout;
static void ChpwPut(ChpwLayout *l, const char *s, float x, float y, float room, float s0, int align, unsigned c)  // align 0 left (x = left), 1 middle, 2 right (x = right)
{
    ChpwSmall *t;
    if (!s || !s[0] || l->nText >= CHPW_LABELS) return;
    t = &l->text[l->nText];
    ChpwFitSmall(t, s, room, s0);
    if (!t->t[0]) return;
    t->x = align == 1 ? x - 0.5f * t->w : align == 2 ? x - t->w : x;
    t->y = y + 3.5f * (s0 - t->s), t->c = c;      // a smaller text stands in the middle of its row
    if (t->y + 7.0f * t->s > l->bottom) l->bottom = t->y + 7.0f * t->s;
    ++l->nText;
}
static void ChpwLayOut(const ChpWinIn *in, float asp, ChpwLayout *l)
{
    const int nl = in->nLine < 0 ? 0 : in->nLine > CHPW_LINES ? CHPW_LINES : in->nLine;
    const float nameX = CHPW_LINE_X + 7.0f, footW = (float)GrTextW(in->footText, 1);
    float pitch = 9.0f, gap = 4.0f, s, y, w;
    const int nm = in->nMore < 0 ? 0 : in->nMore > CHPW_MORE ? CHPW_MORE : in->nMore;
    int i, foot, rows, allHot = 1;
    memset(l, 0, sizeof *l);
    if (!(asp > 0.3f && asp < 3.0f)) asp = 6.0f / 7.0f;
    l->asp = asp;
    l->frame = in->pic >= 0;
    l->bx0 = CHPW_CX - 0.5f * CHPW_BOX_H * asp, l->bx1 = CHPW_CX + 0.5f * CHPW_BOX_H * asp, l->by0 = CHPW_BOX_Y, l->by1 = CHPW_BOX_Y + CHPW_BOX_H;
    l->pw = CHPW_PIC_H * asp, l->ph = CHPW_PIC_H, l->px = CHPW_CX - 0.5f * l->pw, l->py = CHPW_BOX_Y + 0.5f * (CHPW_BOX_H - CHPW_PIC_H);
    l->cx = CHPW_CX, l->cy = CHPW_PIE_CY;
    w = (0.5f * (CHPW_X1 - CHPW_X0) - 2.0f) / asp - CHPW_PIE_REACH;  // a very narrow screen: the pointer stays inside the window
    l->R = w < CHPW_PIE_R ? w : CHPW_PIE_R;
    // the head line: one row, or two when it had to be small
    {
        ChpwSmall t;
        const float room = CHPW_X1 - CHPW_X0 - 2.0f * CHPW_PAD;
        const char *cut = NULL, *p;
        ChpwFitSmall(&t, in->head, room, 1.0f);
        if (t.s < CHPW_HEAD_ONE) {  // at the space nearest to its middle
            const int n = (int)strlen(in->head);
            for (p = in->head; (p = strchr(p, ' ')) != NULL; ++p)
                if (!cut || abs((int)(p - in->head) * 2 - n) < abs((int)(cut - in->head) * 2 - n)) cut = p;
        }
        if (cut) {
            char a[48];
            memcpy(a, in->head, (size_t)(cut - in->head)), a[cut - in->head] = 0;
            ChpwPut(l, a, CHPW_CX, CHPW_HEAD_Y - 4.0f, room, 0.85f, 1, GR_TEXT2);
            ChpwPut(l, cut + 1, CHPW_CX, CHPW_HEAD_Y + 3.0f, room, 0.85f, 1, GR_TEXT2);
        } else {
            ChpwPut(l, in->head, CHPW_CX, CHPW_HEAD_Y, room, 1.0f, 1, GR_TEXT2);
        }
    }
    // the lines and the foot: 9 units a row, closer when there are many
    foot = !in->footName[0] && !in->footText[0] ? 0 : in->footName[0] && in->footText[0] && GrTextW(in->footName, 1) > CHPW_NUM_X1 - footW - 3.0f - nameX ? 2 : 1;
    rows = nl + nm + foot;
    if ((!foot && !nm) || !nl) gap = 0.0f;
    if (rows > 1 && (float)(rows - 1) * pitch + gap + 7.0f > CHPW_LINE_B - CHPW_LINE_Y) {
        gap *= 0.5f;
        pitch = (CHPW_LINE_B - CHPW_LINE_Y - gap - 7.0f) / (float)(rows - 1);
    }
    s = pitch < 8.0f ? (pitch - 1.0f) / 7.0f : 1.0f;
    y = CHPW_LINE_Y;
    for (i = 0; i < nl; ++i, y += pitch) {
        const ChpWinLine *e = &in->line[i];
        const unsigned c = e->hot ? GR_TEXT : GR_TEXT2;
        char num[24];
        if (!e->hot) allHot = 0;
        l->line[i].y = y, l->line[i].s = s, l->line[i].x1 = CHPW_LINE_X + 5.0f * s, l->line[i].arrow = e->arrow, l->line[i].c = 0xFF000000u | (unsigned)e->rgb;
        GrPrintf(num, sizeof num, "%.2f %%", GrClampF(e->pct, 0.0f, 100.0f));
        ChpwPut(l, e->name, nameX, y, CHPW_ARROW_X - 0.5f - nameX, s, 0, c);
        ChpwPut(l, num, CHPW_NUM_X1, y, 60.0f, s, 2, c);
    }
    l->nLine = nl;
    y += gap;
    for (i = 0; i < nm; ++i, y += pitch) {  // v4.0.0 HUNDRED
        const ChpWinMore *m = &in->more[i];
        const unsigned c = m->rgb ? 0xFF000000u | (unsigned)m->rgb : allHot ? GR_TEXT : GR_TEXT2;
        ChpwPut(l, m->name, nameX, y, CHPW_ARROW_X - 0.5f - nameX, s, 0, c);
        ChpwPut(l, m->text, CHPW_NUM_X1, y, 60.0f, s, 2, c);
    }
    if (foot == 2) {
        ChpwPut(l, in->footName, nameX, y, CHPW_NUM_X1 - nameX, s, 0, allHot ? GR_TEXT : GR_TEXT2);
        ChpwPut(l, in->footText, CHPW_NUM_X1, y + pitch, CHPW_NUM_X1 - nameX, s, 2, allHot ? GR_TEXT : GR_TEXT2);
    } else if (foot) {
        ChpwPut(l, in->footName, nameX, y, CHPW_NUM_X1 - nameX - (footW > 0.0f ? footW + 3.0f : 0.0f), s, 0, allHot ? GR_TEXT : GR_TEXT2);
        ChpwPut(l, in->footText, CHPW_NUM_X1, y, CHPW_NUM_X1 - nameX, s, 2, allHot ? GR_TEXT : GR_TEXT2);
    }
}

// ---------------------------------------------------------------- the geometry (pixels)
typedef struct { GrVtx *v; int n, cap, lost; } ChpwOut;
static void ChpwTri(ChpwOut *o, float ax, float ay, unsigned ca, float bx, float by, unsigned cb, float cx, float cy, unsigned cc)
{
    if (o->n + 3 > o->cap) {
        ++o->lost;
        return;
    }
    if ((bx - ax) * (cy - ay) - (by - ay) * (cx - ax) < 0.0f) {  // clockwise on the screen, as every triangle of the graphs
        const float x = bx, y = by;
        const unsigned c = cb;
        bx = cx, by = cy, cb = cc, cx = x, cy = y, cc = c;
    }
    GrPutVtx(&o->v[o->n++], ax - 0.5f, ay - 0.5f, ca), GrPutVtx(&o->v[o->n++], bx - 0.5f, by - 0.5f, cb), GrPutVtx(&o->v[o->n++], cx - 0.5f, cy - 0.5f, cc);
}
static void ChpwRect(ChpwOut *o, float x0, float y0, float x1, float y1, unsigned c)  // on whole pixels, at least one wide and high
{
    x0 = floorf(x0 + 0.5f), y0 = floorf(y0 + 0.5f), x1 = floorf(x1 + 0.5f), y1 = floorf(y1 + 0.5f);
    if (!(x1 > x0)) x1 = x0 + 1.0f;
    if (!(y1 > y0)) y1 = y0 + 1.0f;
    ChpwTri(o, x0, y0, c, x1, y0, c, x1, y1, c), ChpwTri(o, x0, y0, c, x1, y1, c, x0, y1, c);
}
// a soft edge one pixel wide outside the line a - b (n = the way out): full at the line, clear at its outer side. solid = a full strip before it
static void ChpwEdge(ChpwOut *o, float ax, float ay, float bx, float by, float nx, float ny, float solid, unsigned c)
{
    const unsigned c0 = c & 0x00FFFFFFu;
    if (solid > 0.0f) {
        ChpwTri(o, ax, ay, c, bx, by, c, bx + nx * solid, by + ny * solid, c);
        ChpwTri(o, ax, ay, c, bx + nx * solid, by + ny * solid, c, ax + nx * solid, ay + ny * solid, c);
        ax += nx * solid, ay += ny * solid, bx += nx * solid, by += ny * solid;
    }
    ChpwTri(o, ax, ay, c, bx, by, c, bx + nx, by + ny, c0), ChpwTri(o, ax, ay, c, bx + nx, by + ny, c0, ax + nx, ay + ny, c0);
}
typedef struct { int n, sel, pull; float a0[GR_MAX_IN + 1], a1[GR_MAX_IN + 1]; unsigned c[GR_MAX_IN + 1]; } ChpwPieA;  // the slices as drawn: [n] = what is missing to the whole
static int ChpwPieOf(const ChpWinIn *in, ChpwPieA *p, GrWork *w)
{
    double sum = 0.0;
    unsigned was = 0;
    int k, par = 0, cnt;
    memset(p, 0, sizeof *p), memset(w, 0, sizeof *w);
    p->n = w->n = in->nSlice < 0 ? 0 : in->nSlice > CHPW_SLICES ? CHPW_SLICES : in->nSlice;
    p->sel = w->sel = -1;
    for (k = 0; k < p->n; ++k) {
        const unsigned c = 0xFF000000u | (unsigned)in->slice[k].rgb;
        w->v[k] = GrSane(in->slice[k].frac), sum += w->v[k];
        if (w->v[k] > 0.0 || in->slice[k].sel) par = c == was ? !par : 0, was = c;
        p->c[k] = par ? GrScale(c, 0.82f) : c;
        if (in->slice[k].sel && p->sel < 0) p->sel = k, p->c[k] = GrEntryRgb(p->c[k], 0, 1);
    }
    p->c[p->n] = GR_TRACK;
    w->rest = sum < 0.9995 ? 1.0 - sum : 0.0;  // (under half a tenth of a percent it is the rounding of the list)
    cnt = GrPieAngles(w->v, w->n, w->rest, 1, p->a0, p->a1);
    if (p->sel >= 0) {
        const float span = p->a1[p->sel] - p->a0[p->sel];
        p->pull = cnt > 1 && span >= CHPW_MIN_DEG * GR_PI / 180.0f;  // (the whole pie as one slice stays in the middle)
    }
    return cnt;
}
static void ChpwPie(ChpwOut *o, const ChpWinIn *in, const ChpwLayout *l, const GrMap *m)
{
    static GrTri tri[512];
    static GrIn gi;
    ChpwPieA p;
    GrWork w;
    GrOut go;
    GrCtx c;
    GrEnt ent[GR_MAX_IN + 1];
    const float cx = m->ox + l->cx * m->sx, cy = m->oy + l->cy * m->sy, u = m->sy, r = l->R * u - 0.5f, lift = 4.0f * u;  // (GrPieDisc's pull); half a pixel off the rim: its soft edge
    const int cnt = ChpwPieOf(in, &p, &w);
    int i, k, pass, any = 0;
    memset(&go, 0, sizeof go), memset(&c, 0, sizeof c), memset(ent, 0, sizeof ent), memset(&gi, 0, sizeof gi);
    go.tri = tri, go.triCap = 512;
    c.o = &go, c.x0 = c.y0 = -400.0f, c.x1 = c.y1 = 400.0f, c.u = 1;
    if (!cnt) {  // nothing in the list at all: the empty track
        w.v[0] = 0.0, w.rest = 1.0;
        GrPieAngles(w.v, w.n, w.rest, 1, p.a0, p.a1);
    }
    w.sel = p.pull ? p.sel : -1;
    GrPieDisc(&c, &gi, &w, 0.0f, 0.0f, l->R, 1, ent);  // round the origin, in heights: the same factor for x and y makes it round
    for (k = 0; k <= p.n; ++k) any += p.a1[k] > p.a0[k];
    for (pass = 0; pass < 2; ++pass) {  // the chosen slice and its pointer last, over the soft edges of the others
        if (pass && !p.pull) break;
        for (i = 0; i < go.nTri; ++i) {
            const GrTri *t = &tri[i];
            const int own = p.pull && t->ent == p.sel;
            const unsigned col = t->ent < 0 ? GR_PICK : p.c[t->ent];
            const float f = t->ent < 0 ? u : r / l->R;
            float ox = 0.0f, oy = 0.0f;
            if ((own || t->ent < 0) != pass) continue;
            if (t->ent >= 0) ox = t->x[0], oy = t->y[0];  // the slice's tip
            ChpwTri(o, cx + ox * u + (t->x[0] - ox) * f, cy + oy * u + (t->y[0] - oy) * f, col, cx + ox * u + (t->x[1] - ox) * f, cy + oy * u + (t->y[1] - oy) * f, col,
                    cx + ox * u + (t->x[2] - ox) * f, cy + oy * u + (t->y[2] - oy) * f, col);
            if (t->ent >= 0) {  // the rim's soft edge: from this triangle's two rim points outwards
                const unsigned c0 = col & 0x00FFFFFFu;
                const float x1 = (t->x[1] - ox) / l->R, y1 = (t->y[1] - oy) / l->R, x2 = (t->x[2] - ox) / l->R, y2 = (t->y[2] - oy) / l->R;
                const float gx = cx + ox * u, gy = cy + oy * u, q = r + 1.0f;
                ChpwTri(o, gx + x1 * r, gy + y1 * r, col, gx + x1 * q, gy + y1 * q, c0, gx + x2 * q, gy + y2 * q, c0);
                ChpwTri(o, gx + x1 * r, gy + y1 * r, col, gx + x2 * q, gy + y2 * q, c0, gx + x2 * r, gy + y2 * r, col);
            }
        }
        for (k = 0; k <= p.n && any > 1; ++k) {  // the straight sides
            const int own = p.pull && k == p.sel;
            const float mid = 0.5f * (p.a0[k] + p.a1[k]), gx = cx + (own ? lift * sinf(mid) : 0.0f), gy = cy - (own ? lift * cosf(mid) : 0.0f);
            const float s0 = sinf(p.a0[k]), c0 = cosf(p.a0[k]), s1 = sinf(p.a1[k]), c1 = cosf(p.a1[k]);
            if (own != pass || !(p.a1[k] > p.a0[k])) continue;
            if (own) {  // a dark line on both sides, then the slice's own soft edges over it
                const float d = 0.45f * u;
                ChpwEdge(o, gx, gy, gx + s0 * r, gy - c0 * r, -c0, -s0, d, 0xFF000000u | (GR_PANEL & 0x00FFFFFFu));
                ChpwEdge(o, gx, gy, gx + s1 * r, gy - c1 * r, c1, s1, d, 0xFF000000u | (GR_PANEL & 0x00FFFFFFu));
                ChpwEdge(o, gx, gy, gx + s1 * r, gy - c1 * r, c1, s1, 0.0f, p.c[k]);
            }
            ChpwEdge(o, gx, gy, gx + s0 * r, gy - c0 * r, -c0, -s0, 0.0f, p.c[k]);  // over the slice before it
        }
    }
    if (p.sel >= 0 && !p.pull) {  // too small to see, or the whole pie: the pointer alone. GrPieDisc makes it for a slice of 2 degrees round the same middle
        const float mid = 0.5f * (p.a0[p.sel] + p.a1[p.sel]), h = GR_PI / 180.0f, a = mid < h ? h : mid > 2.0f * GR_PI - h ? 2.0f * GR_PI - h : mid;
        memset(&w, 0, sizeof w);
        w.n = 2, w.sel = 1, w.v[0] = a - h, w.v[1] = 2.0 * h, w.rest = 2.0 * GR_PI - a - h;
        go.nTri = 0;
        GrPieDisc(&c, &gi, &w, 0.0f, 0.0f, l->R, 1, ent);
        for (i = 0; i < go.nTri; ++i)
            if (tri[i].ent < 0) {  // (nothing is pulled out: the pointer stands that much nearer)
                const float qx = cx - lift * sinf(a), qy = cy + lift * cosf(a);
                ChpwTri(o, qx + tri[i].x[0] * u, qy + tri[i].y[0] * u, GR_PICK, qx + tri[i].x[1] * u, qy + tri[i].y[1] * u, GR_PICK, qx + tri[i].x[2] * u, qy + tri[i].y[2] * u, GR_PICK);
            }
    }
}
static void ChpwText(ChpwOut *o, const ChpwSmall *t, const GrMap *m)
{
    static PerfRect rc[40];
    char one[2] = { 0, 0 };
    int i, k, n, d = 0;
    for (i = 0; t->t[i]; ++i) {
        one[0] = t->t[i];
        n = PerfTextRects(one, t->x + (float)i * t->adv, t->y, t->s, rc, 40, &d);
        for (k = 0; k < n; ++k)
            ChpwRect(o, m->ox + rc[k].x * m->sx, m->oy + rc[k].y * m->sy, m->ox + (rc[k].x + rc[k].w) * m->sx, m->oy + (rc[k].y + rc[k].h) * m->sy, t->c);
    }
    o->lost += d;
}
// the whole window but the picture and the two texts in the game's letters. Returns the vertices (three a triangle)
static int ChpwBuild(const ChpWinIn *in, const GrMap *m, ChpwLayout *l, GrVtx *v, int cap, int *lost)
{
    ChpwOut o = { v, 0, cap - cap % 3, 0 };
    int i;
    if (!(m->sx > 0.1f && m->sx < 100.0f) || !(m->sy > 0.1f && m->sy < 100.0f)) return 0;
    ChpwLayOut(in, m->sy / m->sx, l);
    ChpwRect(&o, m->ox + CHPW_X0 * m->sx, m->oy + CHPW_Y0 * m->sy, m->ox + CHPW_X1 * m->sx, m->oy + CHPW_Y1 * m->sy, GR_PANEL);  // as the graphs': no border
    {
        const float x0 = floorf(m->ox + CHPW_ROWS_X0 * m->sx + 0.5f), x1 = floorf(m->ox + CHPW_ROWS_X1 * m->sx + 0.5f);  // (whole pixels: no seam to the rectangle)
        const float y0 = floorf(m->oy + CHPW_Y0 * m->sy + 0.5f), y1 = floorf(m->oy + CHPW_Y1 * m->sy + 0.5f);
        const unsigned c = CHPW_ROWS_C, c0 = CHPW_ROWS_C & 0x00FFFFFFu;
        ChpwTri(&o, x0, y0, c0, x1, y0, c, x1, y1, c), ChpwTri(&o, x0, y0, c0, x1, y1, c, x0, y1, c0);
        ChpwRect(&o, x1, y0, m->ox + CHPW_X0 * m->sx, y1, c);
    }
    if (l->frame) {
        const float t = floorf(0.8f * m->sy + 0.5f) < 1.0f ? 1.0f : floorf(0.8f * m->sy + 0.5f);
        const float x0 = m->ox + l->bx0 * m->sx, x1 = m->ox + l->bx1 * m->sx, y0 = m->oy + l->by0 * m->sy, y1 = m->oy + l->by1 * m->sy;
        const unsigned c = in->kind == 1 ? CHPW_FRAME_ENEMY : 0xFF000000u | (unsigned)in->nameRgb;  // items: the rarity's colour; enemies: grey, their group shows in the pie
        ChpwRect(&o, x0, y0, x1, y0 + t, c), ChpwRect(&o, x0, y1 - t, x1, y1, c);
        ChpwRect(&o, x0, y0 + t, x0 + t, y1 - t, c), ChpwRect(&o, x1 - t, y0 + t, x1, y1 - t, c);
    }
    ChpwPie(&o, in, l, m);
    for (i = 0; i < l->nLine; ++i) {
        const float y = l->line[i].y, s = l->line[i].s;
        const float ax = m->ox + CHPW_ARROW_X * m->sx, aw = 5.5f * s * m->sx, y0 = m->oy + (y + 0.5f * s) * m->sy, y1 = m->oy + (y + 6.5f * s) * m->sy;
        ChpwRect(&o, m->ox + CHPW_LINE_X * m->sx, m->oy + y * m->sy, m->ox + l->line[i].x1 * m->sx, m->oy + (y + 7.0f * s) * m->sy, l->line[i].c);
        if (l->line[i].arrow > 0) ChpwTri(&o, ax, y1, CHPW_ARROW_C, ax + 0.5f * aw, y0, CHPW_ARROW_C, ax + aw, y1, CHPW_ARROW_C);
        else if (l->line[i].arrow < 0) ChpwTri(&o, ax, y0, CHPW_ARROW_C, ax + aw, y0, CHPW_ARROW_C, ax + 0.5f * aw, y1, CHPW_ARROW_C);
    }
    for (i = 0; i < l->nText; ++i) ChpwText(&o, &l->text[i], m);
    if (lost) *lost = o.lost;
    return o.n;
}
// ---------------------------------------------------------------- the examples of chpwin_test and its pictures
// 1 .. 4: the pictures the window was approved by (Item Drops, the same with a raised chance, World Items, Enemy Spawns; the default tables' numbers)
// 5: the longest name, long odds and a slice too small to see; 6: words of double length in every place
// 7: World Items at 97 %, with TOTAL (red) and EILEEN'S under the gap; 8: the same at 100 % in German; 9: Enemy Spawns at 99.35 %  (v4.0.0 HUNDRED)
#define CHPW_EXAMPLES 9
static void ChpwExample(int i, ChpWinIn *o)
{
    typedef struct { unsigned c; float p; int n; } Run;  // n neighbours of one colour with p percent each
    static const Run kDrops[] = { { 0xF4F4F4, 8.505f, 2 }, { 0xF4F4F4, 0.19f, 3 }, { 0x3CBE50, 2.65f, 2 }, { 0x3CBE50, 0.0778f, 9 }, { 0x2F6AEE, 1.11f, 1 }, { 0x2F6AEE, 0.01f, 9 },
                                  { 0xFFD52A, 0.146f, 1 }, { 0xFFD52A, 0.001f, 4 }, { 0xC98CFF, 0.0233f, 3 }, { 0x4A4A58, 75.0f, 1 } };
    static const Run kWorld[] = { { 0xF4F4F4, 18.595f, 2 }, { 0xF4F4F4, 1.0f, 3 }, { 0x3CBE50, 11.45f, 1 }, { 0x3CBE50, 18.59f, 1 }, { 0x3CBE50, 1.0f, 1 }, { 0x3CBE50, 0.25f, 4 }, { 0x3CBE50, 1.0f, 4 },
                                  { 0x2F6AEE, 5.73f, 1 }, { 0x2F6AEE, 1.0f, 1 }, { 0x2F6AEE, 0.25f, 8 }, { 0xFFD52A, 2.76f, 1 }, { 0xFFD52A, 1.0f, 4 }, { 0xC98CFF, 2.76f, 3 } };
    static const Run kFoes[] = { { 0xF0A030, 6.533f, 8 }, { 0xF0A030, 1.2f, 1 }, { 0xF0A030, 6.533f, 1 }, { 0x4CB4F0, 6.0f, 6 }, { 0xE06AAE, 0.8f, 5 } };
    static const char *const kClass[6] = { "COMMON", "UNCOMMON", "RARE", "LEGENDARY", "MYTHIC", "NOTHING" };
    static const char *const kLong[6] = { "AUSSERORDENTLICH", "UNGEWOEHNLICH SELTEN", "BEMERKENSWERT", "LEGENDAERE STUECKE", "AUS DEN MYTHEN", "UEBERHAUPT NICHTS" };
    static const unsigned kRgb[6] = { 0xF4F4F4, 0x3CBE50, 0x2F6AEE, 0xFFD52A, 0xC98CFF, 0x4A4A58 };
    static const float kBefore[6] = { 17.58f, 6.0f, 1.2f, 0.15f, 0.07f, 75.0f }, kAfter[6] = { 17.58f, 13.35f, 1.2f, 0.15f, 0.07f, 67.65f }, kShare[6] = { 40.19f, 36.04f, 8.73f, 6.76f, 8.28f, 0.0f };
    const int more = i > 6;
    int k, q;
    const Run *r;
    if (more) {  // v4.0.0 HUNDRED
        static const char *const kGer[5] = { "GEWOEHNLICH", "UNGEWOEHNLICH", "SELTEN", "LEGENDAER", "MYTHISCH" };
        ChpwExample(i == 9 ? 4 : 3, o);
        o->nMore = i == 9 ? 1 : 2;
        strcpy_s(o->more[0].name, sizeof o->more[0].name, i == 8 ? "GESAMT" : "TOTAL");
        strcpy_s(o->more[0].text, sizeof o->more[0].text, i == 7 ? "97.00 %" : i == 8 ? "100.00 %" : "99.35 %");
        o->more[0].rgb = i == 8 ? 0 : 0xFF6A5A;
        if (i != 9) strcpy_s(o->more[1].name, sizeof o->more[1].name, i == 8 ? "VON EILEEN" : "EILEEN'S"), strcpy_s(o->more[1].text, sizeof o->more[1].text, "16.67 %");
        if (i != 8) o->slice[1].frac -= i == 7 ? 0.03f : 0.0065f, o->line[0].pct -= i == 7 ? 3.0f : 0.65f, o->line[0].arrow = -1;
        for (k = 0; i == 8 && k < 5; ++k) strcpy_s(o->line[k].name, sizeof o->line[k].name, kGer[k]);
        if (i == 8) strcpy_s(o->footName, sizeof o->footName, "ALLE WAFFEN"), strcpy_s(o->head, sizeof o->head, "WAS EIN FUND WIRD");
        return;
    }
    r = i == 3 ? kWorld : i == 4 ? kFoes : kDrops;
    const float *v = i == 3 ? kShare : i == 2 ? kAfter : kBefore;
    const int nr = (int)(i == 3 ? sizeof kWorld : i == 4 ? sizeof kFoes : sizeof kDrops) / (int)sizeof(Run), sel = i == 3 ? 16 : i == 5 ? 23 : 5;
    memset(o, 0, sizeof *o);
    for (k = 0; k < nr; ++k)
        for (q = 0; q < r[k].n; ++q) {
            ChpWinSlice *s = &o->slice[o->nSlice];
            s->rgb = r[k].c, s->frac = 0.01f * r[k].p, s->sel = o->nSlice == sel;
            if (i == 2 && s->sel) s->frac = 0.1f;
            if (i == 2 && r[k].c == 0x4A4A58) s->frac = 0.6765f;
            ++o->nSlice;
        }
    if (i == 4) {
        static const char *const kN[3] = { "MONSTERS", "VICTIMS", "STORY GHOSTS" };
        static const float kP[3] = { 60.0f, 36.0f, 4.0f };
        static const unsigned kC[3] = { 0xF0A030, 0x4CB4F0, 0xE06AAE };
        for (k = 0; k < 3; ++k) strcpy_s(o->line[k].name, sizeof o->line[k].name, kN[k]), o->line[k].rgb = kC[k], o->line[k].pct = kP[k], o->line[k].hot = 1;
        o->nLine = 3, o->kind = 1, o->pic = 5, o->nameRgb = 0xFFFFFF;
        strcpy_s(o->name, sizeof o->name, "Gum Head"), strcpy_s(o->odds, sizeof o->odds, "1 in 15 enemies"), strcpy_s(o->head, sizeof o->head, "WHAT AN ENEMY BECOMES");
        strcpy_s(o->footName, sizeof o->footName, "MONSTERS : VICTIMS"), strcpy_s(o->footText, sizeof o->footText, "1.5 : 1");
        return;
    }
    o->nLine = i == 3 ? 5 : 6;
    for (k = 0; k < o->nLine; ++k) {
        ChpWinLine *e = &o->line[k];
        strcpy_s(e->name, sizeof e->name, i == 6 ? kLong[k] : kClass[k]);
        e->rgb = kRgb[k], e->pct = v[k], e->arrow = i == 2 || i == 6 ? k == 1 ? 1 : k == 5 ? -1 : 0 : 0, e->hot = i != 2 || e->arrow;
    }
    o->pic = i == 3 ? 6 : i == 5 ? 30 : i == 6 ? 8 : 2;
    o->nameRgb = i == 3 || i == 5 || i == 6 ? 0x2F6AEE : 0x3CBE50;
    strcpy_s(o->name, sizeof o->name, i == 3 ? "Holy Candle" : i == 5 ? "Richard's Revolver" : i == 6 ? "Schwert des unbedingten Gehorsams" : "Medical Kit");
    strcpy_s(o->odds, sizeof o->odds, i == 1 ? "1 in 38 kills" : i == 2 ? "1 in 10 kills" : i == 3 ? "1 in 17 pickups" : i == 5 ? "1 in 100000 kills" : "1 von 100000 getoeteten Gegnern");
    strcpy_s(o->head, sizeof o->head, i == 3 ? "WHAT A PICKUP BECOMES" : i == 5 ? "WHAT THIEF GUM HEAD LEAVES" : i == 6 ? "WAS EIN DIEBISCHER GUMMIKOPF ZURUECKLAESST" : "WHAT GUM HEAD LEAVES");
    strcpy_s(o->footName, sizeof o->footName, i == 6 ? "ALLE WAFFEN ZUSAMMEN" : "ALL WEAPONS"), strcpy_s(o->footText, sizeof o->footText, i == 3 ? "16.00 %" : "1.35 %");
}
#endif
