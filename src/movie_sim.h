// v3.69.0 P1 I3: Options > Display > Wide Screen > Movies (Original / Zoom / Full Width; ini words Original / Zoom / FullWidth, the older Pillarbox / Fill read too): the pure rules (test\movie_sim_test.c).
// The movie files m_00 .. m_13 are 640x480 with the letterbox baked in: the picture is about 640 x 340..352 rows, the bars
// are the rows around it (research R2: cropdetect 640:334:0:66 .. 640:352:0:64). MovieDrawFrame 0x412CA0 queues one quad
// (0,0)-(640,480) in space 1 (the 4:3 canvas Menus43 centres); Zoom / Fill queue a bigger one around the same centre
// and the viewport clips what leaves the screen.
//   S = 1 / G = (screen aspect) / (4/3), the factor that makes 4:3 fill the screen's width.
//   Original (was Pillarbox): 1 (the 4:3 frame, black sides: v3.68's look).  Full Width (was Fill): S (the full width, top and bottom cut).
//   Zoom (fix 2, MOV-ZOOM-001 / audit R2): the scale that removes the movie's own baked bars, s = 480 / (its active rows) (1.36 .. 1.38),
//         on every wide screen; where the screen is narrower than that picture (16:10, 16:9) the sides are cropped a little, where it is wider
//         (21:9 / 32:9) the picture keeps its 1.82:1 with black sides. The crop is centred on the movie's ACTIVE rows, not on row 240 (the
//         baked pictures are not centred: m_02 .. m_06 are rows 54..404, centre 229); the per-movie table is kMvActive (ffmpeg cropdetect on
//         the user's own movie files, staging/v369/results/fix2_cropdetect.txt). Full Width is centred on the active rows too (the quad is shifted so the
//         centre row lands on the screen's middle, never so far that a black strip shows at the top or bottom).
// The title movie (m_00, movie id 0) stays 4:3 in every mode.
#ifndef SH4_MOVIE_SIM_H
#define SH4_MOVIE_SIM_H

enum { MV_PILLAR = 0, MV_ZOOM = 1, MV_FILL = 2, MV_N = 3 };
#define MV_DEFAULT MV_FILL  // v3.70.1 P3: Full Width for new installs and an ini without the key (was MV_ZOOM; a stored value is kept)
// fix 2: the active (picture) rows of each movie file: [top, bottom) of the 480 rows, measured with ffmpeg cropdetect (limit 40) on the
// 640x480 movie\m_NN.pac files; the union of the full-width samples. m_00 (the title movie) is never scaled. m_06 is a very dark film:
// its samples never reach full width, the top rows it shows (58) are inside the family's 54, so the m_02 .. m_05 rows are used.
static const struct { short top, bottom; } kMvActive[] = {
    { 66, 400 },   // m_00 (not used: 4:3 always)
    { 66, 414 },   // m_01 (346..348 rows)
    { 54, 404 }, { 54, 404 }, { 54, 404 }, { 54, 404 }, { 54, 404 },  // m_02 .. m_06 (350 rows)
    { 64, 416 }, { 64, 416 },  // m_07, m_08
    { 66, 416 },   // m_09
    { 64, 416 }, { 64, 416 }, { 64, 416 }, { 64, 416 },  // m_10 .. m_13
};
#define MV_ACTIVE_DEFAULT_TOP 64   // any other id: 352 rows, centred (the default)
#define MV_ACTIVE_DEFAULT_BOTTOM 416

static int MvSame(const char *a, const char *b)
{
    for (; *a && *b; ++a, ++b)
        if ((*a | 0x20) != (*b | 0x20)) return 0;
    return !*a && !*b;
}
// ini [Window] Movies: Original (also the older Pillarbox, Pillar, 4:3, 0), Zoom (1), FullWidth (also Full Width and the older Fill, 2); *known = 0 for another word (then Zoom)
static int MvParse(const char *s, int *known)
{
    *known = 1;
    if (!s || !*s) return MV_DEFAULT;
    if (MvSame(s, "Original") || MvSame(s, "Pillarbox") || MvSame(s, "Pillar") || MvSame(s, "4:3") || MvSame(s, "0")) return MV_PILLAR;
    if (MvSame(s, "Zoom") || MvSame(s, "1")) return MV_ZOOM;
    if (MvSame(s, "FullWidth") || MvSame(s, "Full Width") || MvSame(s, "Fill") || MvSame(s, "2")) return MV_FILL;
    *known = 0;
    return MV_DEFAULT;
}
// v3.69 fix 1 (P1-MOV-001): the Options snapshot test: the row differs from its value when Options opened (the unsaved-changes prompt, the discard)
static int MvDirty(int snapOn, int mode, int snap) { return snapOn && mode != snap; }
static const char *MvIni(int mode) { return mode == MV_PILLAR ? "Original" : mode == MV_FILL ? "FullWidth" : "Zoom"; }
// the movie's active rows [top, bottom) of the 480 (the table; another id = the default 352 rows, centred)
static void MvActive(int movieId, int *top, int *bottom)
{
    if (movieId >= 0 && movieId < (int)(sizeof kMvActive / sizeof kMvActive[0])) *top = kMvActive[movieId].top, *bottom = kMvActive[movieId].bottom;
    else *top = MV_ACTIVE_DEFAULT_TOP, *bottom = MV_ACTIVE_DEFAULT_BOTTOM;
}
// the factor the 640x480 quad is scaled by around the canvas centre; shape = G = (4/3) * h / w (ws_sim.h WsShape)
static float MvScale(int mode, float shape, int movieId)
{
    int t, b;
    if (mode != MV_ZOOM && mode != MV_FILL) return 1.0f;
    if (movieId == 0 || !(shape > 0.05f && shape < 0.999f)) return 1.0f;
    if (mode == MV_FILL) return 1.0f / shape;
    MvActive(movieId, &t, &b);
    return 480.0f / (float)(b - t);  // Zoom: the baked bars leave the screen, whatever the (wide) shape
}
// the row of the 480-row frame that lands on the screen's middle: the middle of the movie's active rows (Original: 240, the stock quad)
static float MvCentre(int mode, int movieId)
{
    int t, b;
    if (mode != MV_ZOOM && mode != MV_FILL) return 240.0f;
    MvActive(movieId, &t, &b);
    return 0.5f * (float)(t + b);
}
// the quad's corners in the 640x480 canvas for factor s with source row c on the middle (y 240); the quad always covers the
// canvas' 0..480 rows (no black strip above or below the picture): the shift is clamped when s is small
static void MvRect(float s, float c, float *x0, float *y0, float *x1, float *y1)
{
    *x0 = 320.0f - 320.0f * s, *x1 = 320.0f + 320.0f * s;
    *y0 = 240.0f - c * s;
    if (*y0 > 0.0f) *y0 = 0.0f;
    *y1 = *y0 + 480.0f * s;
    if (*y1 < 480.0f) *y1 = 480.0f, *y0 = 480.0f - 480.0f * s;
}
// the rows of the 480-row frame that stay on the screen (for the log line): canvas rows 0..480 map to (0 - y0) / s .. (480 - y0) / s
static void MvRows(float s, float y0, int *a, int *b)
{
    const float sc = s < 1.0f ? 1.0f : s;
    const float o = s < 1.0f ? 0.0f : y0;
    *a = (int)(-o / sc + 0.5f), *b = (int)((480.0f - o) / sc + 0.5f);
}
// 1 = the call's arguments are the stock full-frame quad (0,0,640,480, 0,0,640,480)
static int MvStockQuad(float x0, float y0, float x1, float y1, float u0, float v0, float u1, float v1)
{
    return x0 == 0.0f && y0 == 0.0f && x1 == 640.0f && y1 == 480.0f && u0 == 0.0f && v0 == 0.0f && u1 == 640.0f && v1 == 480.0f;
}
#endif
