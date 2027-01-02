// hudset_fwd.h: v3.86, THE FROZEN CONTRACT of the HUD settings (Session 56). Owner of the real code: unit U6 (hudset_sim.h, hudset.inc).
// Readers: U4 (hud.inc), U5 (hudbelt.inc), the Options rows (U6) and the floating menu's HUD page (M3). Copy it unchanged to src\hudset_fwd.h.
#ifndef HUDSET_FWD_H
#define HUDSET_FWD_H
enum { HUDR_STYLE,    // 0 Stock 1 Glass 2 Grunge 3 Abstract 4 Flat            = HSS_*
       HUDR_COLOUR,   // Health: 0 Pink 1 Cyan 2 Gold 3 Red 4 Green 5 Silver    = HSC_*
       HUDR_LINE,     // Outline: the same six
       HUDR_RING,     // Ring: the same six
       HUDR_SIZE,     // 0..6  = 50 % .. 200 % in steps of 25
       HUDR_OPAC,     // 0..9  = 100 % .. 10 % in steps of 10
       HUDR_CHARGE,   // 0 Always 1 Charging 2 Off
       HUDR_REGEN,    // 0 Off 1 On 2 Always
       HUDR_BELT,     // 0 Stock 1 By Type
       HUDR_EYE,      // 0 Eye 1 Hand
       HUDR_WCUR,     // v3.91 LOOK: Weapon Cursor: 0..5 the six colours, 6 White 7 Blue 8 Own (the hex of the hidden key WeaponColour)
       HUDR_ICUR,     // v3.91 LOOK: Item Cursor: the same words (Own = ItemColour)
       HUDR_LOOK,     // v3.91 LOOK: HUD Look: 0 Own 1 Clean 2 Classic 3 Blood 4 Night. HudRowGet gives what is drawn, look included
       // v4.7.0 HDBAR: the game's own bar (Style Stock), drawn by us (stockbar_sim.h)
       HUDR_BAR,      // Health Bar: 0 HD 1 Original                            [HDPictures] HealthBar
       HUDR_SFX,      // Charge Effect: 0 Off 1 Glowing Frame 2 Lit Marks 3 Surge 4 Hot Metal = STBF_*
       HUDR_SCOL,     // Stock's own values of the seven rows COLOUR .. REGEN, in their order: 0 Original, then the six colours = STBC_*
       HUDR_SLINE, HUDR_SRING, HUDR_SSIZE, HUDR_SOPAC, HUDR_SCHARGE, HUDR_SREGEN,
       HUDR_N };
static int HudRowGet(int r);
static void HudRowSet(int r, int v, int save);   // clamps; save 0 = live only; save 1 writes the key even if the value is unchanged
static int HudRowUi(int r);                      // v4.7.0 HDBAR: the row a menu row stands for now: with Style Stock its seven plus rows are Stock's own
static int HudRowCount(int r);
static int HudRowOffers(int r);                  // v3.91 LOOK: how many of them a row steps through (a cursor's Own only when the ini has a colour of its own)
static const char *HudRowWhy(int r);             // v3.91 LOOK: NULL = usable, else the grey reason
static unsigned HudCursorRgb(int item);          // v3.91 LOOK: the belt cursor's colour By Type, 0xRRGGBB
static const char *HudRowWord(int r, int v);     // the word in the ini
static const char *HudRowShown(int r, int v);    // v3.90 HUD: the word on the row (Charge Ring's Always is On; Regen Effect's On is Healing, its Always is On)
// hidden keys, read once and after an ini change (names in hudset_sim.h): place, brightness, pulse, curse ring place and size, belt colours as hex
typedef struct { float x, y, bright; int pulse; float curseX, curseY, curseSize; unsigned weaponRgb, itemRgb; int keysFound; } HudHidden;
static const HudHidden *HudHiddenNow(void);      // keysFound 0 = SH4Refined.ini had no [HUD] key at start (U4 decides: import or Stock)
static void HudSetAll(const int v[HUDR_N], const HudHidden *h, int save);   // the import writes everything at once
#endif
