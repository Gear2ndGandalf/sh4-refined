// hudstyle_api.h: THE FROZEN CONTRACT of the shared HUD / menu drawing module (INV_HUD, v3.86). Prototypes only: hudstyle_sim.h
// (pure) and hudstyle.inc (device) define them; hudstyle_stub.h defines empty ones, so the callers build before the module does.
// Units: every x, y, r, w, h is a PIXEL of the back buffer (float, no half-pixel offset: the module subtracts 0.5 itself);
// angles in radians, 0 = up, clockwise; colours 0xRRGGBB with a separate alpha 0..1; HstCol = a finished vertex colour.
// Rules: the pure part has no static that changes, reads no clock, no ini and no game memory. Values are eased by the caller.
// Game thread only, except the bake worker inside hudstyle.inc. NaN or empty shapes draw nothing.
#ifndef HUDSTYLE_API_H
#define HUDSTYLE_API_H
#include "hbtheme_sim.h"  // HBT_* : the vision ids (HBT_STOCK, THERMAL, SPIRIT, NV, MONO, IR, SKETCH)

enum { HSS_STOCK, HSS_GLASS, HSS_GRUNGE, HSS_ABSTRACT, HSS_FLAT, HSS_N };          // [HUD] Style, in the row's order
enum { HSC_PINK, HSC_CYAN, HSC_GOLD, HSC_RED, HSC_GREEN, HSC_SILVER, HSC_N };      // [HUD] Colour, in the row's order

// ---------------------------------------------------------------- 1. the batch (one a caller: HUD, menu)
typedef unsigned HstCol;                                                    // premultiplied D3DCOLOR; alpha 0 = additive light
typedef struct { float x, y, z, rhw; HstCol c; float u, v; } HstVtx;         // = SpVtx = HbdVtx (28 bytes, FVF 0x144)
enum { HST_ATLAS, HST_FONT, HST_USER, HST_N };                             // a segment's texture (atlas and font hold a white texel)
typedef struct { int tex, first; void *user; int grey; } HstSeg;            // from vertex first on; user: HST_USER's IDirect3DTexture8
enum { HST_SEG_MAX = 96, HST_VTX_HUD = 12288, HST_VTX_MENU = 24576 };
typedef struct {
    HstVtx *v; int n, max;                      // the caller's static buffer; n is always a multiple of 3
    HstSeg seg[HST_SEG_MAX]; int nseg;
    float w, h, px;                            // back buffer; px = one hairline: max(1, h / 1080)
    float cx0, cy0, cx1, cy1;                  // the clip rectangle now (geometry is cut: Direct3D 8 has no scissor)
    int lost;                                  // triangles dropped (buffer or segment table full): the caller logs it once
} HstBatch;
static void HstBegin(HstBatch *b, HstVtx *mem, int max, float w, float h);     // empties it, no clip
static void HstClip(HstBatch *b, float x0, float y0, float x1, float y1);     // replaces the clip (no stack); HstClipOff = whole screen
static void HstClipOff(HstBatch *b);

// ---------------------------------------------------------------- 2. the look (made once a frame, by value, by each caller)
typedef struct {                               // what the user chose; the caller reads its own rows
    int style;                                 // HSS_*; HSS_STOCK is taken as HSS_GLASS (the menu under Style Stock)
    int colMain, colLine, colRing;             // HSC_*: liquid + accent, outline + glass, charge ring (one row sets all three)
    float opacity;                             // 0.1 .. 1
    float bright;                              // 0.2 .. 1 (default 0.70; Glass and Flat only)
} HstPick;
typedef struct {
    int style, vision;                         // resolved: HSS_GLASS .. HSS_FLAT, HBT_*
    float a, over, bright;                     // opacity; overlay strength (0 under HBT_STOCK, to 1.35 at Ultra)
    int grey;                                  // 1 = the atlas is drawn as its luma x the vertex colour (every vision but stock)
    int cells;                                 // 1 = atlas ready; 0 = widgets draw without cells (HstReady tells; set by the caller)
    int heat, scan, grain, halo, flames;       // overlay flags as HbTheme's
    // colours, already in the vision's palette
    unsigned text, textDim, textOff, shadow;           // normal, secondary, greyed, text shadow
    unsigned accent, accentHi, accentDeep, onAccent;   // fill, its light and dark end, text on the fill
    unsigned track, line, panel0, panel1, knob;        // empty track, hairline / frame, panel top / bottom, handle
    unsigned good, warn, danger;                       // state words
    unsigned full, half, low, hi, heal, beat;          // the plus: liquid at 100 / 50 / 15 %, surface light, heal, heartbeat
    unsigned glass, outline, ringFill, ringEmpty;
    unsigned haloRgb, grainRgb; float haloA, grainA, scanA;
} HstLook;
enum { HSR_BACK, HSR_LINE, HSR_FILL, HSR_TEXT, HSR_ALERT };                 // what a foreign colour is used for
static void HstLookMake(HstLook *o, const HstPick *p, int vision, float fsK);  // fsK = kPvFsK[PvFsNow()]
static unsigned HstMap(const HstLook *l, unsigned rgb, int role);             // any stock colour -> the vision (HBT_STOCK: unchanged)
static unsigned HstValueRgb(const HstLook *l, float u);                       // the liquid's colour at u 0..1 (Thermal: the heat scale)
static unsigned HstMix(unsigned a, unsigned b, float t);                     // 0xRRGGBB
static HstCol HstC(const HstLook *l, unsigned rgb, float a);                   // over: x l->a, premultiplied
static HstCol HstAdd(const HstLook *l, unsigned rgb, float k);                 // light: x l->a, alpha 0 (Memo Sketch: ink instead)

// ---------------------------------------------------------------- 3. shapes
static void HstTri(HstBatch *b, const float x[3], const float y[3], const HstCol c[3]);
static void HstQuad(HstBatch *b, const float x[4], const float y[4], const HstCol c[4]);   // TL, TR, BL, BR
static void HstRect(HstBatch *b, float x0, float y0, float x1, float y1, HstCol top, HstCol bottom);
static void HstRectH(HstBatch *b, float x0, float y0, float x1, float y1, HstCol left, HstCol right);
static void HstRRect(HstBatch *b, float x0, float y0, float x1, float y1, float r, HstCol top, HstCol bottom);  // round corners
static void HstRRectLine(HstBatch *b, float x0, float y0, float x1, float y1, float r, float w, HstCol c);
static void HstLine(HstBatch *b, float ax, float ay, float bx, float by, float w, HstCol ca, HstCol cb);
static void HstRing(HstBatch *b, float cx, float cy, float r0, float r1, float a0, float a1, HstCol in, HstCol out);  // steps by size
static void HstDisc(HstBatch *b, float cx, float cy, float r, HstCol centre, HstCol edge);
static void HstGlow(HstBatch *b, float cx, float cy, float rx, float ry, HstCol c);        // the atlas's soft dot

// ---------------------------------------------------------------- 4. atlas cells and icons
typedef struct { short x, y, size; float rng; } HstCell;                     // texels; the cell shows local -rng .. rng
enum { HSA_RING, HSA_BODY, HSA_FILL, HSA_OVER, HSA_GLOW, HSA_DROP, HSA_EXTRA, HSA_PANEL, HSA_N };
//     EXTRA: Grunge 4 x 4 ember sprites, Abstract cracks, Flat 16 caustic frames (frame 0..15), Glass none
typedef struct { float ox, oy, s; } HstXf;                                   // local units -> pixels: px = ox + s * lx
static HstCell HstCellOf(int style, int cell, int frame);                     // size 0 = this style has none
static void HstCellTri(HstBatch *b, HstCell k, const HstXf *t, const float lx[3], const float ly[3], const HstCol c[3]);
static void HstCellQuad(HstBatch *b, HstCell k, const HstXf *t, float x0, float y0, float x1, float y1, HstCol c);
enum { HSI_HAND, HSI_EYE, HSI_HEART, HSI_CAMERA, HSI_PICTURE, HSI_ITEMS, HSI_TRAVEL, HSI_ENEMY, HSI_FRIEND, HSI_SETTINGS,
       HSI_PIN, HSI_BACK, HSI_CLOSE, HSI_RESET, HSI_LOCK, HSI_CHECK,
       HSI_BLADES, HSI_DIE, HSI_WAVES, HSI_SPEAKER,   // v3.91 TABS: the tabs Combat, Random, Fog, Sound
       HSI_N, HSI_MAX = 32 };   // 64 texel cells, white
static void HstIcon(HstBatch *b, int icon, float cx, float cy, float size, HstCol c);
static void HstUserQuad(HstBatch *b, void *tex, int grey, float x0, float y0, float x1, float y1,
                       float u0, float v0, float u1, float v1, HstCol c);     // a game texture (item icons); not AddRef'd: this frame only

// ---------------------------------------------------------------- 5. text (encoding: Latin-1 bytes, as the game's font)
typedef struct { int ready; float lineH, base, cap; unsigned char width[0xE0], kern[0xE0]; } HstFont;  // layout units (24 x 32 font)
enum { HSL_LEFT, HSL_CENTRE, HSL_RIGHT };
static float HstTextW(const HstFont *f, const char *s, float h);              // pixels at line height h
static float HstText(HstBatch *b, const HstLook *l, const HstFont *f, float x, float y, float h, int align, const char *s,
                    unsigned rgb, float a);                                  // y = top of the line; shadow included; returns the width
static float HstTextFit(HstBatch *b, const HstLook *l, const HstFont *f, float x, float y, float h, int align, const char *s,
                       unsigned rgb, float a, float maxW);                   // shrinks to 80 %, then cuts with "..."
static float HstStroke(HstBatch *b, const HstLook *l, float x, float y, float capH, int align, const char *s, unsigned rgb,
                      float a);                                             // PLAYER / EILEEN / CLEAR ... (hudbars_sim.h's stroke font)

// ---------------------------------------------------------------- 6. widgets (stateless; geometry shared with the hit tests)
typedef struct {
    float u;          // shown value 0..1 (already eased)
    float mark;       // the normal value 0..1 (a small notch); < 0 = none
    float from;       // the fill starts here (0; 0.5 for a two-sided value)
    float focus;      // 0..1 selected (eased)
    float press;      // 0..1 held
    int off;          // 1 = greyed: no accent, no knob light
} HstVal;
#define HST_DIAL_A0   (-2.3561945f)     // 7:30 o'clock
#define HST_DIAL_SPAN (4.7123890f)      // 270 degrees clockwise
enum { HSP_WINDOW, HSP_RAIL, HSP_ROW, HSP_CHIP, HSP_CHIP_ON, HSP_TIP, HSP_FIELD };
static void HstPanel(HstBatch *b, const HstLook *l, int kind, float x0, float y0, float x1, float y1, float focus);
static void HstDial(HstBatch *b, const HstLook *l, float cx, float cy, float r, const HstVal *v);              // the value text is the caller's
static void HstBar(HstBatch *b, const HstLook *l, float x0, float y0, float x1, float y1, int knob, const HstVal *v);
static void HstSwitch(HstBatch *b, const HstLook *l, float x, float y, float h, float on, float focus, int off);  // 2h wide; on eased
static void HstArrow(HstBatch *b, const HstLook *l, float cx, float cy, float size, int dir, float focus, int off);  // dir -1 left, 1 right
static void HstKeyCap(HstBatch *b, const HstLook *l, const HstFont *f, float cx, float cy, float h, const char *key);  // A, Y, F8, LB
static void HstOverlay(HstBatch *b, const HstLook *l, float x0, float y0, float x1, float y1, float t);       // scan lines, grain, halo, frost
static int HstDialHit(float cx, float cy, float r, float mx, float my);                                      // 1 = on the dial
static float HstDialAt(float cx, float cy, float mx, float my, float prevU);                                 // never jumps over the gap
static int HstBarHit(float x0, float y0, float x1, float y1, float mx, float my);
static float HstBarAt(float x0, float x1, float mx);

// ---------------------------------------------------------------- 7. the device part (hudstyle.inc; game thread)
enum { HSU_HUD = 1, HSU_MENU = 2 };                                         // who needs it
enum { HSD_ATLAS = 1, HSD_FONT = 2 };
static void HstInstall(void);                                                // Init (DllMain): hidden keys, no device, no thread
static void HstWant(int user, int on, int style);                            // cheap, every frame; starts the bake worker when needed
static int HstReady(void *dev);                                              // HSD_* bits; uploads a finished bake (at most one a frame)
static const HstFont *HstFontNow(void);                                       // never NULL; ->ready 0 = no sheet: HstText uses the 5 x 7 font
static int HstVisionNow(float *fsK);                                         // HBT_* of the filter on the picture now (hudbars' rule)
static int HstDraw(void *dev, HstBatch *b, const HstLook *l);                  // saves, sets, draws, restores; 1 = drawn; empties b
static int HstDrawIn(void *dev, HstBatch *b, const HstLook *l);                // the same inside the caller's own FxSave .. FxRestore
#endif
