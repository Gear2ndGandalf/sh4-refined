// menupv.inc: v3.88 P: the game side of the HUD samples (menupv_sim.h), for the floating menu (menupv_menu.inc) and the Options pages (hud.inc):
// the values as they stand and the picture of the game's own health gauge. Reads only: no setting, no word of the gauge is written.
#include "hud_sim.h"
#include "menupv_sim.h"
static int HudOwns(int bit);                   // hud.inc
static int g_pvwOff;                           // a fault while the gauge's picture was looked for: words for the session

// v3.88 MERGE: a file counts as "in memory" from the moment it is asked for, and it is read while the game runs on: during a load the bank can be
// half there. The loader would make a broken picture of it, and the game's own gauge would keep that one. So the bank is believed when it is seen
// with nothing being read (as hbody.inc). The music fills its buffers through the same queue, every few seconds: a bank seen whole stays good
// while it is asked for frame after frame (a load closes the menu and the page), or the gauge would flicker to the words each time
#define PVW_SEEN_MS 250
static const void *g_pvwSeen;                  // the bank last seen whole, only compared
static DWORD g_pvwSeenT;
static int PvwBankWhole(const void *bank)
{
    static const Site kIdle = { 0x573370, { 0xE9, 0xAB, 0x61, 0xFF, 0xFF }, 5 };
    const DWORD now = GetTickCount();
    if (!bank || !SiteOk(&kIdle)) g_pvwSeen = NULL;
    else if (((int(__cdecl *)(int))0x573370)(1)) g_pvwSeen = bank;  // FileQueueIsIdle (1 = only asks)
    else if (bank != g_pvwSeen || now - g_pvwSeenT > PVW_SEEN_MS) g_pvwSeen = NULL;
    g_pvwSeenT = now;
    return g_pvwSeen != NULL;
}
// The gauge's picture: file 0xF004F1DF (the HUD's sheet, always in memory), entry 0. A bank holds its headers' offsets, then its records'; the
// record's Direct3D part has the IDirect3DTexture8 at +0x1C (wideart_sim.h, winpanes.inc). It is empty until the game first draws the gauge and
// after a device reset: then the game's own loader 0x42ABF0 fills it, as that first draw would. Nothing is kept here, so a lost device leaves nothing.
static void *PvwGaugeFind(void *dev)
{
    static const Site kLoad = { 0x42ABF0, { 0x8B, 0x4C, 0x24, 0x04, 0x8B, 0x44, 0x24, 0x08 }, 8 };
    BYTE *const bank = ((BYTE *(__cdecl *)(DWORD))0x5736D0)(0xF004F1DF);
    const BYTE *hdr, *rec;
    DWORD oh, or, od;
    void *tex;
    int n;
    if (!PvwBankWhole(bank)) return NULL;
    if (!bank || (n = *(const short *)bank) < 1 || n > 512) return NULL;
    oh = *(const DWORD *)(bank + 0x10), or = *(const DWORD *)(bank + 0x10 + 4 * n);
    if (!oh || !or || oh > 0x1000000 || or > 0x1000000) return NULL;
    hdr = bank + oh, rec = bank + or;
    if (*(const WORD *)hdr != 256 || *(const WORD *)(hdr + 4) != 256) return NULL;
    od = *(const DWORD *)(rec + 0x0C);
    if (!od || od > 0x10000) return NULL;
    tex = *(void *const *)(rec + od + 0x1C);
    if (tex) return tex;
    if (((HRESULT(STDMETHODCALLTYPE *)(void *))VT(dev, 3))(dev) != 0 || !SiteOk(&kLoad)) return NULL;  // (3 = TestCooperativeLevel: nothing is made on a lost device)
    return ((void *(__cdecl *)(void *, int))0x42ABF0)(bank, 0);
}
static void *PvwGauge(void *dev)
{
    void *tex = NULL;
    if (g_pvwOff || !dev) return NULL;
    __try {
        tex = PvwGaugeFind(dev);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        g_pvwOff = 1;
        LogAnomaly("hud samples", "looking for the game's gauge picture faulted (code %08lX): words in its place for this session", GetExceptionCode());
    }
    return g_pvwOff ? NULL : tex;
}
static void PvwRead(PvwSet *s, int kind, void *dev)  // hp, charge, fsK and t are the caller's
{
    static const float kHer[3] = { 0.25f, 0.50f, 0.70f };  // (hudbars.inc: companion Eileen's tiers)
    memset(s, 0, sizeof *s);
    s->fsK = 1.0f;
    s->curse = (int)g_hb[HB_K_CURSE], s->bars = (int)g_hb[HB_K_BARS], s->list = HbxGet(HBX_PLACE) == HBP_HUD, s->opac = (float)HboPct(HbxGet(HBX_OPAC)) * 0.01f;
    s->tag = "EILEEN", memcpy(s->th, kHer, sizeof s->th);
    // v3.98.0 HUD: also while the player's own ring is ours (hud.inc HudCurse): this row is companion Eileen's; the player's follows Playable Eileen's rows
    if (kind == MPV_STOCK) s->gauge = PvwGauge(dev);
    s->hdOn = kind == MPV_STOCK && HudRowGet(HUDR_BAR) == 0;
    s->row = -1;                               // v3.91 LOOK: (the caller's); the belt cursor's two colours as the belt would show them
    s->cur[0] = HudRowGet(HUDR_BELT) == 1 ? HudCursorRgb(0) : HbltRgbOfPs2(HBLT_STOCK_WEAPON), s->cur[1] = HudRowGet(HUDR_BELT) == 1 ? HudCursorRgb(1) : HbltRgbOfPs2(HBLT_STOCK_ITEM);
}
// v4.7.0 HDBAR: the HD bar of a sample (s->hp and s->charge are set), with its rows as they stand and a clock of its own; l gets Opacity
static void PvwHd(PvwSet *s, HstLook *l)
{
    static StbFeel s_f;
    static DWORD s_last;
    const DWORD now = GetTickCount(), gap = now - s_last;
    HplTick k;
    if (!s->hdOn) return;
    if (gap > 500 || (s_f.st.started && s->hp - s_f.st.lastHp > 0.25f)) memset(&s_f, 0, sizeof s_f);  // (the page was opened, the round begins anew)
    s_last = now;
    StbFeelTick(&k, (float)(gap > 100 ? 100 : gap) * 0.001f, s->hp, 100.0f, s->charge, 0);
    HplStep(&s_f.st, &k);
    memset(&s->hd, 0, sizeof s->hd);
    StbTake(&s->hd, &s_f, &k);
    s->hd.hp = HplSat(s->hp), s->hd.a = 1.0f, s->hd.lost = HplSat(s_f.st.ghost - s->hp), s->hd.gain = HplSat(s->hp - s_f.st.level);
    s->hd.beat = StbBeat(s->hp, s->hp >= 0.995f, (int)(s->t * 30.0f));
    s->size = StbSize(), l->a *= HudOpacMul(HudRowGet(HUDR_SOPAC));
}
