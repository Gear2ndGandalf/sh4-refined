// v3.65 PHASE0 (FROZEN, owner W-R): the Randomizer's weight model, pure (no game memory, no floats). DESIGN.md
// (staging\v365_rando, r3) section 2 = the model, 5 = the reroll, 6 = Roll Weights, 8 = WtRep and the row args, 10 = the
// tests. Native test: test\weights_sim_test.c (test\build_weights_test.cmd). Every signature below is frozen for the six
// workers of round 1 (W-R, W-A, W-B, W-C, W-D, W-E): a wrong one is reported in BUILD_NOTES.md, never changed in place.
// v3.68 A368 (staging\v368\STEP01_DESIGN.md): the PHASE0 freeze is lifted for the 0.1 % step. Every signature is kept; the
// unit of WtEditStep's `points` and of WtRepStep's result is now a TENTH of a percent (WT_STEP_BP = 10 bp of effective
// share), the hold repeat is WtRepTenths, WtPressTenths says a press's size. The ini words and the shown values are unchanged.
//
// (v3.105.0 EILEEN WPN: Item Types and Supply Weights 34 + Eileen's 5, see WT_N_HENRY below)
// The model in one paragraph: each list (Item Types 34, Enemy Types 21, Supply Weights 34) stores shares s[i] in basis
// points (bp, 0.01 %), sum exactly 10000. On = s[i] > 0. A context gives an eligible mask E; the effective shares are
// e = WtApportion(10000, s restricted to E) (Hamilton, ties to the lower index), so excluded entries' share goes to the
// others by their own ratios; zeros stay zero and an on entry in E stays >= 1 bp. The menu shows WtShownTenths(e) (one
// decimal, sums to 100.0). An edit moves one entry's effective share to the next whole tenth of a percent (10 bp a tenth;
// v3.68 A368, was 100 bp a point) and refits the other on entries of E by their reference shares. Reroll By World / By Room scales each on entry by Spread^(2u - 1) and refits. The legacy
// predicates name the only vectors that replay v3.64's draws exactly (exact equality, no tolerance).
#ifndef WEIGHTS_SIM_H
#define WEIGHTS_SIM_H
#include <string.h>

// ---------------------------------------------------------------- lists, sizes, masks
enum { WT_ITEMS, WT_ENEMIES, WT_SUPPLY, WT_LISTS };
// v3.105.0 EILEEN WPN: entries 0..33 = Henry's (v3.104.0's list), 34..38 = Playable Eileen's five weapons 0x80..0x84. Henry's part keeps
// its own scale (a default / an old file: sum 10000 without hers); hers lie on top of it, so with hers out every number is v3.104.0's.
#define WT_N_HENRY 34
#define WT_N_HERS 5
#define WT_N_ITEMS (WT_N_HENRY + WT_N_HERS)
#define WT_N_ENEMIES 21
#define WT_N_SUPPLY WT_N_ITEMS
#define WT_N_MAX WT_N_ITEMS
#define WT_TOTAL 10000u          // basis points in a list
#define WT_SHOWN_TOTAL 1000u     // tenths of a percent shown
typedef unsigned long long WtMask;  // bit i = entry i of the list (kWtItems / kWtEnemies order)
#define WT_BIT(i) (1ull << (i))
#define WT_ALL(n) ((n) >= 64 ? ~0ull : (1ull << (n)) - 1ull)
static int WtListN(int list) { return list == WT_ENEMIES ? WT_N_ENEMIES : list == WT_ITEMS || list == WT_SUPPLY ? WT_N_ITEMS : 0; }

#define WT_HERS_MASK (WT_ALL(WT_N_ITEMS) & ~WT_ALL(WT_N_HENRY))  // v3.105.0 EILEEN WPN
// v3.105.0 EILEEN WPN: a weapon's bit in the "owned" / "used" / "answered" words: Henry's 0x10..0x35 = bits 0..37 as ever, hers = 40..44; -1 = none
#define WT_HERS_BIT0 40
#define WT_WRITTEN_MAX WT_RATIO_MAX  // v4.0.0 HUNDRED: a stored list's sum: 10000 up to this (ChpApplyShare keeps small parts exact by a larger sum)
static int WtWpnBit(int item)
{
    return item >= 0x10 && item <= 0x35 ? item - 0x10 : item >= 0x80 && item < 0x80 + WT_N_HERS ? WT_HERS_BIT0 + item - 0x80 : -1;
}
static int WtWpnIn(unsigned long long bits, int item) { const int b = WtWpnBit(item); return b >= 0 && (bits >> b & 1u); }
static int WtIsHers(int item) { return item >= 0x80 && item < 0x80 + WT_N_HERS; }

// the weight rows' OLK_WEIGHT arg (DESIGN 8): Item Types 0..33, Enemy Types 34..54, Supply Weights 55..88
// v3.105.0 EILEEN WPN: hers after them (89..93 Item Types, 94..98 Supply Weights): the old args keep their numbers
#define WT_ARG_ITEMS0 0
#define WT_ARG_ENEMIES0 34
#define WT_ARG_SUPPLY0 55
#define WT_ARG_OLD_N 89
#define WT_ARG_N (WT_ARG_OLD_N + 2 * WT_N_HERS)
static int WtArgList(int arg, int *i)  // the list of a row arg (-1 = none), *i its entry
{
    if (arg >= WT_ARG_ITEMS0 && arg < WT_ARG_ENEMIES0) return *i = arg - WT_ARG_ITEMS0, WT_ITEMS;
    if (arg >= WT_ARG_ENEMIES0 && arg < WT_ARG_SUPPLY0) return *i = arg - WT_ARG_ENEMIES0, WT_ENEMIES;
    if (arg >= WT_ARG_SUPPLY0 && arg < WT_ARG_OLD_N) return *i = arg - WT_ARG_SUPPLY0, WT_SUPPLY;
    if (arg >= WT_ARG_OLD_N && arg < WT_ARG_N)  // v3.105.0 EILEEN WPN
        return *i = WT_N_HENRY + (arg - WT_ARG_OLD_N) % WT_N_HERS, arg < WT_ARG_OLD_N + WT_N_HERS ? WT_ITEMS : WT_SUPPLY;
    *i = -1;
    return -1;
}
static int WtArgOf(int list, int i)  // the row arg of an entry (-1 = none)
{
    if (i < 0 || i >= WtListN(list)) return -1;
    if (list != WT_ENEMIES && i >= WT_N_HENRY) return WT_ARG_OLD_N + (list == WT_SUPPLY ? WT_N_HERS : 0) + i - WT_N_HENRY;  // v3.105.0 EILEEN WPN
    return i + (list == WT_ITEMS ? WT_ARG_ITEMS0 : list == WT_ENEMIES ? WT_ARG_ENEMIES0 : WT_ARG_SUPPLY0);
}

// ---------------------------------------------------------------- grey reasons (W-A's ids MSG_V65 + 16 + (why - 1))
// The order is the id block's (DESIGN 8, ids 16..31). WTW_ONE_ON is an edit refusal (WtEdit's WTE_LAST), not a mask
// reason. WTW_WORLD and WTW_NOT_LOADED have no words in DESIGN r3 yet (ids 28 / 29: W-A / the Options Layout session).
// v3.67 WP367 (staging\v367_weapons\RESEARCH.md section 5): the words of 20 / 21 / 28 / 29 say why (gen_ol_words.py), and
// two reasons take the block's last two ids (30, 31: no new id block): WTW_NO_TEXT (Pistol, Torch) and WTW_PIPE (the
// Steel Pipe before Room 302's bathroom pipe, story flag 0x5EB). The block is full now (WTW_N 17).
enum {
    WTW_NONE,          // eligible (no grey)
    WTW_ITEMS_OFF,     // 16 "Needs Items on."
    WTW_ENEMIES_OFF,   // 17 "Needs Enemies on."
    WTW_SUPPLY_OFF,    // 18 "Needs Drop Rate on." (v3.80 G2)
    WTW_OWNED,         // 19 "Already yours."
    WTW_NEVER_LOOSE,   // 20 "Its model is in too few rooms." (v3.68 A368 words; Item Types: never placeable; v3.67 WP367: Steel Pipe, Knife,
                       //    Stun Gun, Spade, the never-placeable entries left once WTW_NO_TEXT takes the Pistol and the Torch)
    WTW_NEVER_DROPS,   // 21 "No pickup script for it."  (Supply Weights: no pickup script; v3.67 WP367: what is left once
                       //    WTW_NO_TEXT takes the Pistol / Torch: the hook's weapons when the hook is not in)
    WTW_NEED_PISTOL,   // 22 "Needs the pistol."
    WTW_NEED_REVOLVER, // 23 "Needs the revolver."
    WTW_CRASH_GUARD,   // 24 "Needs the crash guard."   (both Gum Head rows)
    WTW_ONE_ON,        // 25 "One stays on."            (the refusal line, 1 s)
    WTW_ONE_WEAPON,    // 26 "Out in One Weapon games."
    WTW_NO_ROOM,       // 27 "No room for it yet."      (the Wheelchair)
    WTW_WORLD,         // 28 "Not found in this world." not in this world's set (Same World)
    WTW_NOT_LOADED,    // 29 "Its model isn't loaded here." (Supply: a weapon whose pickup model is not resident now)
    WTW_NO_TEXT,       // 30 "No pickup message for it yet." (v3.68 A368 words; v3.67 WP367: Pistol, Torch: never placed, never dropped)
    WTW_PIPE,          // 31 "Not before the bathroom pipe." (v3.68 A368 words; v3.67 WP367: the Steel Pipe while story flag 0x5EB is clear)
    WTW_EILEEN,        // 254 "Only when you play Eileen." (v3.105.0 EILEEN WPN: the block 16..31 is full, 254 was free)
    WTW_N              // 18
};
#define WT_WHY_EILEEN_ID 254
static int WtWhyTextOffset(int why)  // + MSG_V65 (16 .. 31, 254)
{
    return why == WTW_EILEEN ? WT_WHY_EILEEN_ID : why > WTW_NONE && why < WTW_N ? 16 + why - 1 : -1;
}
// Take the entries of `out` from *E, giving each one still in *E the reason `why` (the first reason wins)
static void WtMaskOut(WtMask *E, unsigned char *whyOut, int n, WtMask out, int why)
{
    int i;
    for (i = 0; i < n; ++i)
        if ((out >> i & 1u) && (*E >> i & 1u)) {
            *E &= ~WT_BIT(i);
            if (whyOut) whyOut[i] = (unsigned char)why;
        }
}

// ---------------------------------------------------------------- the entries
// Item Types and Supply Weights share one table (kWtSupply = kWtItems): the layout's order (V365_LAYOUT L365-2, the
// group pages Supplies / Melee / Long Clubs / Short Clubs / Others), the ini key, the item id, the page group, Supply
// Drops' rarity group (DESIGN 7: D_g) and the facts of DESIGN 0 (fits.py, ItemGetPickupScript 0x62DD18, drops.inc).
enum { WTG_SUPPLIES, WTG_MELEE, WTG_LONG, WTG_SHORT, WTG_OTHERS, WTG_N };
// v3.80 G1: five rarities (Common .. Mythic) and the weapons; kWtItems[].drop is the DEFAULT allocation, the stored one is DtTable.rar (droptable_sim.h)
enum { WTD_COMMON, WTD_UNCOMMON, WTD_RARE, WTD_LEGENDARY, WTD_MYTHIC, WTD_WEAPON, WTD_N };  // drops.inc DRG_* + weapons
// v3.67 WP367 (staging\v367_weapons\RESEARCH.md section 5, step 1): Refined's ItemGetPickupScript hook (pickscript.inc)
// answers the ids the stock table 0x62DD18 lacks for five weapons with their own stock bank-1 scripts: Revolver,
// Rusty Axe, Pickaxe and Chainsaw lose WTF_SPOT_ONLY / WTF_NEVER_DROP (plain spots and drops; wp_model.bin), the Spade
// loses WTF_NEVER_DROP and drops where its model is resident (WTF_DROP_LOADED; placement stays greyed until probe P3).
// They carry WTF_HOOK_SCRIPT: without the hook (fail closed) they never drop (WtMaskNoScript) and plain spots never take
// them (rando_sim.h RzWeapons.hook). flags is 16 bits from v3.67 (was a byte).
#define WTF_WEAPON 0x01       // one of Henry's 25 weapons
#define WTF_NEVER_PLACE 0x02  // never in a pickup spot (Pistol, Steel Pipe, Knife, Stun Gun, Spade, Torch)
#define WTF_SPOT_ONLY 0x04    // weapon spots only (v3.67 WP367: no entry: Revolver, Rusty Axe, Pickaxe, Chainsaw had it)
#define WTF_NEVER_DROP 0x08   // no pickup script at all (v3.67 WP367: Pistol, Torch; was also 0x11, 0x2F, 0x30, 0x31, 0x35)
#define WTF_DROP_LOADED 0x10  // drops only where its model is resident (Steel Pipe, Knife, Stun Gun; v3.67 WP367: + Spade)
#define WTF_NEED_PISTOL 0x20  // drops.inc DROP_NEED_PISTOL (Pistol / Silver Bullets)
#define WTF_NEED_REVOLVER 0x40  // DROP_NEED_REVOLVER (Revolver Bullets)
#define WTF_HOOK_SCRIPT 0x80  // v3.67 WP367: its pickup script is the hook's (Revolver, Spade, Rusty Axe, Pickaxe, Chainsaw)
#define WTF_NO_TEXT 0x100     // v3.67 WP367: no pickup text for it yet (Pistol, Torch: WTW_NO_TEXT in both lists)
#define WTF_PIPE_GUARD 0x200  // v3.67 WP367: never while story flag 0x5EB is clear (Steel Pipe: the Room 302 hole soft-lock)
#define WTF_BREAKABLE 0x400   // v3.79 R5: a golf club (breaks into the next id: ItemPocketBreak): owning it does not take it out of drops and spawns
#define WTF_EILEEN 0x800      // v3.105.0 EILEEN WPN: hers: in the lists only while Playable Eileen says it is to be found (WTW_EILEEN)
#define WT_FLAG_PIPE 0x5EB    // v3.67 WP367: story flag 0x5EB, set by Room 302's bathroom pipe (key 6; 0x4F7A90 in mode 1)
typedef struct { const char *key; unsigned char item, group, drop; unsigned short flags; } WtItemEntry;
// v3.85 CAL: WT_CONST is `const` in the product; share385_test defines it empty to inject v3.84.1's classes and shares (dt384_ref.h Ref384Inject)
#ifndef WT_CONST
#define WT_CONST const
#endif
static WT_CONST WtItemEntry kWtItems[WT_N_ITEMS] = {
    { "Drink", 0x09, WTG_SUPPLIES, WTD_COMMON, 0 },
    { "Ampoule", 0x0A, WTG_SUPPLIES, WTD_LEGENDARY, 0 },
    { "Kit", 0x0B, WTG_SUPPLIES, WTD_UNCOMMON, 0 },
    { "PistolAmmo", 0x01, WTG_SUPPLIES, WTD_COMMON, WTF_NEED_PISTOL },
    { "RevolverAmmo", 0x02, WTG_SUPPLIES, WTD_UNCOMMON, WTF_NEED_REVOLVER },
    { "SilverAmmo", 0x03, WTG_SUPPLIES, WTD_MYTHIC, WTF_NEED_PISTOL },
    { "Candle", 0x04, WTG_SUPPLIES, WTD_RARE, 0 },
    { "Medallion", 0x08, WTG_SUPPLIES, WTD_MYTHIC, 0 },
    { "Sword", 0x05, WTG_SUPPLIES, WTD_MYTHIC, 0 },
    { "SteelPipe", 0x12, WTG_MELEE, WTD_COMMON, WTF_WEAPON | WTF_NEVER_PLACE | WTF_DROP_LOADED | WTF_PIPE_GUARD },  // v3.67 WP367
    { "Knife", 0x13, WTG_MELEE, WTD_COMMON, WTF_WEAPON | WTF_NEVER_PLACE | WTF_DROP_LOADED },
    { "Bat", 0x14, WTG_MELEE, WTD_RARE, WTF_WEAPON },
    { "WineBottle", 0x2D, WTG_MELEE, WTD_COMMON, WTF_WEAPON },
    { "Spade", 0x2F, WTG_MELEE, WTD_LEGENDARY, WTF_WEAPON | WTF_NEVER_PLACE | WTF_DROP_LOADED | WTF_HOOK_SCRIPT },  // v3.67 WP367
    { "Axe", 0x30, WTG_MELEE, WTD_LEGENDARY, WTF_WEAPON | WTF_HOOK_SCRIPT },       // v3.67 WP367 (was SPOT_ONLY | NEVER_DROP)
    { "Pickaxe", 0x31, WTG_MELEE, WTD_LEGENDARY, WTF_WEAPON | WTF_HOOK_SCRIPT },   // v3.67 WP367 (was SPOT_ONLY | NEVER_DROP)
    { "Chainsaw", 0x35, WTG_MELEE, WTD_UNCOMMON, WTF_WEAPON | WTF_HOOK_SCRIPT },  // v3.67 WP367 (was SPOT_ONLY | NEVER_DROP)
    { "Driver", 0x15, WTG_LONG, WTD_RARE, WTF_WEAPON | WTF_BREAKABLE },
    { "Wood3", 0x17, WTG_LONG, WTD_RARE, WTF_WEAPON | WTF_BREAKABLE },
    { "Iron3", 0x19, WTG_LONG, WTD_RARE, WTF_WEAPON | WTF_BREAKABLE },
    { "Iron4", 0x1B, WTG_LONG, WTD_RARE, WTF_WEAPON | WTF_BREAKABLE },
    { "Iron5", 0x1D, WTG_LONG, WTD_UNCOMMON, WTF_WEAPON | WTF_BREAKABLE },
    { "Iron6", 0x1F, WTG_SHORT, WTD_UNCOMMON, WTF_WEAPON | WTF_BREAKABLE },
    { "Iron7", 0x21, WTG_SHORT, WTD_RARE, WTF_WEAPON | WTF_BREAKABLE },
    { "Iron8", 0x23, WTG_SHORT, WTD_RARE, WTF_WEAPON | WTF_BREAKABLE },
    { "Iron9", 0x25, WTG_SHORT, WTD_UNCOMMON, WTF_WEAPON | WTF_BREAKABLE },
    { "PitchingWedge", 0x27, WTG_SHORT, WTD_RARE, WTF_WEAPON | WTF_BREAKABLE },
    { "SandWedge", 0x29, WTG_SHORT, WTD_RARE, WTF_WEAPON | WTF_BREAKABLE },
    { "Putter", 0x2B, WTG_SHORT, WTD_UNCOMMON, WTF_WEAPON | WTF_BREAKABLE },
    { "Pistol", 0x10, WTG_OTHERS, WTD_UNCOMMON, WTF_WEAPON | WTF_NEVER_PLACE | WTF_NEVER_DROP | WTF_NO_TEXT },  // v3.67 WP367
    { "Revolver", 0x11, WTG_OTHERS, WTD_LEGENDARY, WTF_WEAPON | WTF_HOOK_SCRIPT },  // v3.67 WP367 (was SPOT_ONLY | NEVER_DROP)
    { "StunGun", 0x32, WTG_OTHERS, WTD_UNCOMMON, WTF_WEAPON | WTF_NEVER_PLACE | WTF_DROP_LOADED },
    { "BugSpray", 0x33, WTG_OTHERS, WTD_UNCOMMON, WTF_WEAPON },
    { "Torch", 0x34, WTG_OTHERS, WTD_UNCOMMON, WTF_WEAPON | WTF_NEVER_PLACE | WTF_NEVER_DROP | WTF_NO_TEXT },  // v3.67 WP367
    // v3.105.0 EILEEN WPN: the names of items_table.inc (Eileen's Bag, Submachine Gun, Nightstick, Riding Crop, Chain)
    { "EileensBag", 0x80, WTG_OTHERS, WTD_COMMON, WTF_WEAPON | WTF_DROP_LOADED | WTF_EILEEN },
    { "SubmachineGun", 0x81, WTG_OTHERS, WTD_LEGENDARY, WTF_WEAPON | WTF_DROP_LOADED | WTF_EILEEN },
    { "Nightstick", 0x82, WTG_OTHERS, WTD_UNCOMMON, WTF_WEAPON | WTF_DROP_LOADED | WTF_EILEEN },
    { "RidingCrop", 0x83, WTG_OTHERS, WTD_UNCOMMON, WTF_WEAPON | WTF_DROP_LOADED | WTF_EILEEN },
    { "Chain", 0x84, WTG_OTHERS, WTD_RARE, WTF_WEAPON | WTF_DROP_LOADED | WTF_EILEEN },
};
#define kWtSupply kWtItems
static int WtItemIndex(int item)  // the entry of an item id (-1 = not in the lists)
{
    int i;
    for (i = 0; i < WT_N_ITEMS; ++i)
        if (kWtItems[i].item == item) return i;
    return -1;
}
static WtMask WtItemMaskOfFlags(unsigned flags)  // every entry with any of these WTF_* flags
{
    WtMask m = 0;
    int i;
    for (i = 0; i < WT_N_ITEMS; ++i)
        if (kWtItems[i].flags & flags) m |= WT_BIT(i);
    return m;
}
// the masks the three menus and plans take out (DESIGN 3, 7): weapons (One Weapon), never placeable, never dropped
#define WtMaskWeapons() WtItemMaskOfFlags(WTF_WEAPON)
#define WtMaskNeverPlace() WtItemMaskOfFlags(WTF_NEVER_PLACE)
#define WtMaskNeverDrop() WtItemMaskOfFlags(WTF_NEVER_DROP)
// v3.80 G1: the allocation of the entries to the rarities. rar = NULL: the defaults (kWtItems[].drop); else rar[i] for entry i.
static int DtRar(const unsigned char *rar, int i) { return rar ? rar[i] : kWtItems[i].drop; }
static int WtRarIsDefault(const unsigned char *rar)
{
    int i;
    for (i = 0; rar && i < WT_N_ITEMS; ++i)
        if (rar[i] != kWtItems[i].drop) return 0;
    return 1;
}
static WtMask WtMaskDropGroupRar(const unsigned char *rar, int drop)  // v3.80 G1: Supply Drops' group (WTD_*) under an allocation
{
    WtMask m = 0;
    int i;
    for (i = 0; i < WT_N_ITEMS; ++i)
        if (DtRar(rar, i) == drop) m |= WT_BIT(i);
    return m;
}
static WtMask WtMaskDropGroup(int drop) { return WtMaskDropGroupRar(NULL, drop); }  // the default allocation
// Same World: the entries whose item is in a world's stock set (the item ids of its plain pickups and weapon spots)
static WtMask WtItemMaskOfItems(const unsigned char *items, int cnt)
{
    WtMask m = 0;
    int k, i;
    for (k = 0; k < cnt; ++k)
        if ((i = WtItemIndex(items[k])) >= 0) m |= WT_BIT(i);
    return m;
}
// acquired: owned = RzOwned()'s bits (bit item - 0x10 = the obtained byte 0x13D7FF8 + item), the weapons only
static WtMask WtItemMaskOwned(unsigned long long ownedBits)
{
    WtMask m = 0;
    int i;
    for (i = 0; i < WT_N_ITEMS; ++i)
        if ((kWtItems[i].flags & WTF_WEAPON) && !(kWtItems[i].flags & WTF_BREAKABLE) && // v3.79 R5: a club stays available
            WtWpnIn(ownedBits, kWtItems[i].item))
            m |= WT_BIT(i);
    return m;
}
// One Weapon (DESIGN 1: RzWeaponsOut() = game mode 1 && !OneWeaponWeapons): every weapon entry is out
static WtMask WtMaskOneWeapon(int weaponsOut) { return weaponsOut ? WtMaskWeapons() : 0; }
// v3.67 WP367: the hook's weapons it does not answer (hookBits: bit item - 0x10 = pickscript.inc answers the item; 0 = no
// hook): no pickup script for them, so never a drop (WTW_NEVER_DROPS)
static WtMask WtMaskNoScript(unsigned long long hookBits)
{
    WtMask m = 0;
    int i;
    for (i = 0; i < WT_N_ITEMS; ++i)
        if ((kWtItems[i].flags & WTF_HOOK_SCRIPT) && !WtWpnIn(hookBits, kWtItems[i].item))
            m |= WT_BIT(i);
    return m;
}
// v3.67 WP367: the Steel Pipe guard (RESEARCH.md section 3): while story flag 0x5EB is clear (pipeOk 0) a Steel Pipe taken
// first would hide the bathroom pipe, so the hole never opens (soft-lock): out of both lists (WTW_PIPE) in a game
static WtMask WtMaskPipe(int pipeOk) { return pipeOk ? 0 : WtItemMaskOfFlags(WTF_PIPE_GUARD); }
// v3.67 WP367: the story flag n of gStoryFlags (0x13D80A0, 0x140 bytes; the decomp's STORY_FLAG: byte n / 8, bit n & 7)
// v3.69 P4 (W1 section 9, Weapon Limits Off): the entries whose weapon the Refined / stock pickup hook answers (hookBits: bit
// item - 0x10, pickscript.inc's PsHookBits); the Off masks drop NO_TEXT / NEVER_DROPS for exactly these
static WtMask WtMaskAnswered(unsigned long long hookBits)
{
    WtMask m = 0;
    int i;
    for (i = 0; i < WT_N_ITEMS; ++i)
        if (WtWpnIn(hookBits, kWtItems[i].item)) m |= WT_BIT(i);
    return m;
}
// v3.105.0 EILEEN WPN: hers in the two lists' masks, after the owners' masks (which leave them out: WTW_EILEEN). here = Playable Eileen has both
// exports and she is the one played; find = SH4PE_WeaponsToFind (bit k = 0x80 + k is to be found and not hers yet); elsewhere = bits not in
// this world's set (Same World), gone = bits whose model is not loaded (drops). At the title (inGame 0) only `here` counts.
static void WtHersMask(WtMask *E, unsigned char *why, int inGame, int here, int gameMode, unsigned find, unsigned elsewhere, unsigned gone)
{
    int k;
    for (k = 0; k < WT_N_HERS; ++k) {
        const int i = WT_N_HENRY + k;
        const int w = !here ? WTW_EILEEN : !inGame ? WTW_NONE : gameMode == 1 ? WTW_ONE_WEAPON : !(find >> k & 1u) ? WTW_OWNED :
                      (elsewhere >> k & 1u) ? WTW_WORLD : (gone >> k & 1u) ? WTW_NOT_LOADED : WTW_NONE;
        if (w == WTW_NONE) *E |= WT_BIT(i);
        else *E &= ~WT_BIT(i);
        if (why) why[i] = (unsigned char)w;
    }
}
// v3.73 P2: the answered weapons as the masks below see them. Off: exactly hookBits (v3.72.2). Safe: the Torch (item 0x34, bit 0x24)
// counts as answered only while its story net can run (torchNetOk = g_rzOwnedOk; RzNetsTick sets flag 0x21D): the Torch's
// pickup is story-safe only with it. Callers pass PsHookBitsL(off).
static unsigned long long WtHookBitsL(int off, unsigned long long hookBits, int torchNetOk)
{
    return off || torchNetOk ? hookBits : hookBits & ~(1ull << (0x34 - 0x10));
}
// Weapon Limits (off = 1): NEVER_PLACE and the Steel Pipe guard are gone; NO_TEXT / NEVER_DROP stay for a weapon the hook does
// not answer (a fact, not a limit). v3.73 P2: Safe drops NO_TEXT / NEVER_DROP (and NEVER_PLACE for a NO_TEXT weapon) for an
// answered weapon too (Pistol; the Torch with its net, WtHookBitsL); every other Safe limit is v3.68's. hookBits 0: v3.68's masks.
static WtMask WtMaskNeverPlaceL(int off, unsigned long long hookBits)
{
    return off ? 0 : WtMaskNeverPlace() & ~(WtItemMaskOfFlags(WTF_NO_TEXT) & WtMaskAnswered(hookBits));
}
static WtMask WtMaskNoTextL(int off, unsigned long long hookBits)
{
    (void)off;
    return (WtMaskNeverPlace() & WtItemMaskOfFlags(WTF_NO_TEXT)) & ~WtMaskAnswered(hookBits);
}
static WtMask WtMaskNeverDropL(int off, unsigned long long hookBits)
{
    (void)off;
    return WtMaskNeverDrop() & ~WtMaskAnswered(hookBits);
}
static WtMask WtMaskPipeL(int off, int pipeOk) { return off ? 0 : WtMaskPipe(pipeOk); }
static int WtStoryFlag(const unsigned char *flags, int n) { return flags && n >= 0 && n < 0x140 * 8 ? (flags[n / 8] >> (n & 7)) & 1 : 0; }

// Enemy Types (DESIGN 1 / 4, V365_LAYOUT L365-3): the ini key, the page group and the one target each entry is (the
// rzmon_sim.h kRmTargets bit: 0..14 v3.64's, 15..20 the six new ones W-C appends), as (type, variant)
enum { WTEG_MONSTERS, WTEG_VICTIMS, WTEG_STORY, WTEG_N };
typedef struct { const char *key; unsigned char group, target, type, variant; } WtEnemyEntry;
static const WtEnemyEntry kWtEnemies[WT_N_ENEMIES] = {
    { "Hummer", WTEG_MONSTERS, 1, 0x03, 0 },
    { "SnifferDog", WTEG_MONSTERS, 7, 0x0A, 0 },
    { "SnifferDog2", WTEG_MONSTERS, 8, 0x0A, 1 },   // Tough Sniffer Dog
    { "TwinVictim", WTEG_MONSTERS, 4, 0x08, 0 },
    { "TwinVictim2", WTEG_MONSTERS, 5, 0x08, 1 },   // Tough Twin Victim
    { "GumHead", WTEG_MONSTERS, 2, 0x07, 0 },
    { "GumHead2", WTEG_MONSTERS, 3, 0x07, 1 },      // Thief Gum Head (r3)
    { "Tremer", WTEG_MONSTERS, 6, 0x09, 0 },
    { "Wheelchair", WTEG_MONSTERS, 15, 0x06, 0 },
    { "Whitestool", WTEG_MONSTERS, 0, 0x02, 0 },    // was "Mush" (enemy_mush.bin)
    { "Victim01", WTEG_VICTIMS, 9, 0x0B, 0 },
    { "Victim04", WTEG_VICTIMS, 14, 0x0D, 1 },
    { "Victim10", WTEG_VICTIMS, 11, 0x0B, 2 },
    { "Victim12", WTEG_VICTIMS, 10, 0x0B, 1 },
    { "Victim13", WTEG_VICTIMS, 13, 0x0C, 1 },
    { "Victim14", WTEG_VICTIMS, 12, 0x0B, 3 },
    { "Cynthia", WTEG_STORY, 16, 0x0C, 0 },
    { "Jasper", WTEG_STORY, 17, 0x0D, 0 },
    { "Andrew", WTEG_STORY, 18, 0x0E, 0 },
    { "Richard", WTEG_STORY, 19, 0x0F, 0 },
    { "Walter", WTEG_STORY, 20, 0x10, 0 },
};
#define WT_ENEMY_TARGETS_V364 0x7FFFu   // the 15 targets of v3.64 (bits 0..14)
#define WT_ENEMY_TARGETS_NEW 0x1F8000u  // the six new targets (bits 15..20)
#define WT_ENTRY_GUMHEAD 5
#define WT_ENTRY_GUMHEAD2 6
#define WT_ENTRY_WHEELCHAIR 8
// q[target bit] = e[entry] (r3: one-to-one; q has WT_N_ENEMIES slots)
static void WtEnemyQ(const unsigned *e, unsigned *q)
{
    int i;
    for (i = 0; i < WT_N_ENEMIES; ++i) q[i] = 0;
    for (i = 0; i < WT_N_ENEMIES; ++i) q[kWtEnemies[i].target] = e[i];
}
static WtMask WtEnemyMaskOfTargets(unsigned targets)  // entries whose target bit is set (a pool -> an E)
{
    WtMask m = 0;
    int i;
    for (i = 0; i < WT_N_ENEMIES; ++i)
        if (targets >> kWtEnemies[i].target & 1u) m |= WT_BIT(i);
    return m;
}
static unsigned WtEnemyTargetsOfMask(WtMask E)  // the target bits of an entry mask
{
    unsigned t = 0;
    int i;
    for (i = 0; i < WT_N_ENEMIES; ++i)
        if (E >> i & 1u) t |= 1u << kWtEnemies[i].target;
    return t;
}

// ---------------------------------------------------------------- the vectors (DESIGN 2 "Vectors"; test-pinned)
// L_items = the Item Types defaults: WtApportion(10000) of v3.64 Random's per-slot mix (in 16302nds: Drink / Pistol /
// Revolver Bullets 3458, Kit 2128, Candle 1064, the four rare 513, each of the 19 placeable weapons 36, the 6 others 0)
static const unsigned kWtLItems[WT_N_ITEMS] = {
    2121, 315, 1306, 2121, 2121, 315, 653, 315, 315,  // Drink, Ampoule, Kit, Pistol / Revolver / Silver, Candle, Medallion, Sword
    0, 0, 22, 22, 0, 22, 22, 22,                      // Steel Pipe, Knife, Bat, Wine Bottle, Spade, Axe, Pickaxe, Chainsaw
    22, 22, 22, 22, 22,                               // Driver, 3-Wood, 3 / 4 / 5-Iron
    22, 22, 22, 22, 22, 22, 22,                       // 6 / 7 / 8 / 9-Iron, Pitching / Sand Wedge, Putter
    0, 22, 0, 22, 0,                                  // Pistol, Revolver, Stun Gun, Bug Spray, Torch (hers 0: v3.64 had none)
};
// L_supply = the Supply Weights defaults: v3.64's weak-class mix given a drop (in 14400ths: Drink / Pistol / Revolver
// Bullets 4580, Kit 400, Candle 200, the four rare 15; weapons 0): common 9543, uncommon 417, rare 40
static const unsigned kWtLSupply[WT_N_SUPPLY] = {
    3181, 10, 278, 3181, 3181, 10, 139, 10, 10,
    0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0,
};
// v3.79 R7: the DEFAULTS of Item Types and Supply Weights (kWtLItems / kWtLSupply above stay as the v3.64 vectors: the legacy draws
// and their tests compare against those exact lists). Item Types: each of the 13 weapons that are not golf clubs 100 bp (1.00 %), each
// of the 12 clubs 25 bp (0.25 %), weapons 1600 bp; the other nine WtApportion(8400) of L_items' own nine. Supply Weights: each non-club
// weapon 417 bp (0.50 % per kill on a 12 % row), each club 42 bp (0.05 % per kill), weapons 5925 bp; the other nine WtApportion(4075) of L_supply's.
// v3.119.0 PRE: until v3.118 these were the defaults. They stay as the meaning of a missing line in a section that is there (WtParse), so an old
// settings file and an old preset give the numbers they gave; the ten built-in presets are built on them (test\presetgen_test.c).
static const unsigned kWtBaseItems[WT_N_ITEMS] = {
    1860, 276, 1145, 1859, 1859, 276, 573, 276, 276,  // Drink, Ampoule, Kit, Pistol / Revolver / Silver, Candle, Medallion, Sword
    100, 100, 100, 100, 100, 100, 100, 100,           // Steel Pipe, Knife, Bat, Wine Bottle, Spade, Axe, Pickaxe, Chainsaw
    25, 25, 25, 25, 25,                               // Driver, 3-Wood, 3 / 4 / 5-Iron
    25, 25, 25, 25, 25, 25, 25,                       // 6 / 7 / 8 / 9-Iron, Pitching / Sand Wedge, Putter
    100, 100, 100, 100, 100,                          // Pistol, Revolver, Stun Gun, Bug Spray, Torch
    // v3.105.0 EILEEN WPN: on top of the 10000: the bag as one of Henry's weapons, the gun as one golf club
    100, 25, 75, 75, 50,                              // Eileen's Bag, Submachine Gun, Nightstick, Riding Crop, Chain
};
// v3.84 RC: v3.79's Supply Weights defaults (v3.79 .. v3.83, every shipped preset text and pack built from them): an OLD default. A
// [SupplyWeights] list that parses to exactly this (or to v3.64's kWtLSupply) reads as the new defaults (WtSupplyIsOldDefault in WtParse).
static const unsigned kWtOldDefSupply379[WT_N_SUPPLY] = {
    1296, 4, 114, 1296, 1296, 4, 57, 4, 4,
    417, 417, 417, 417, 417, 417, 417, 417,
    42, 42, 42, 42, 42,
    42, 42, 42, 42, 42, 42, 42,
    417, 417, 417, 417, 417,
};
// v3.85 CAL (F3): v3.84.0 / v3.84.1's Supply Weights defaults, an exact copy of the vector above as it was shipped (sum 10000; every class chance
// split by these under the v3.84 classes). A [SupplyWeights] list that parses to exactly this reads as the new defaults (a pack's settings.ini, an old
// preset text, the Content Manager's v3.84-built packs); nothing is written because of it.
static const unsigned kWtOldDefSupply384[WT_N_SUPPLY] = {
    3534, 20, 360, 3534, 240, 10, 240, 10, 10,  // Drink, Ampoule, Kit, Pistol / Revolver / Silver Bullets, Candle, Medallion, Sword
    94, 94, 80, 94, 60, 60, 20, 80,             // Steel Pipe, Knife, Bat, Wine Bottle, Spade, Axe, Pickaxe, Chainsaw
    80, 80, 80, 80, 94,                         // Driver, 3-Wood, 3 / 4 / 5-Iron
    94, 94, 94, 94, 94, 94, 94,                 // 6 / 7 / 8 / 9-Iron, Pitching / Sand Wedge, Putter
    94, 60, 60, 80, 94,                         // Pistol, Revolver, Stun Gun, Bug Spray, Torch
};
// v3.85 CAL2 (PLAN_385 "Weapons' part", the user: weapons = "1 in 20" of the DROPS MADE; scratchM2\final.py): the default shares for the new classes
// (kWtItems[].drop). Under the per-item model (p = row[class] x s_i / D_class) a share only decides the split INSIDE its class; the class totals are
// the [DropTable] row's numbers. Every weapon 20 bp; the supplies take the rest of their class (Drink / Pistol Bullets 918, Ampoule 2469, Kit /
// Revolver Bullets 679, Candle 2349, Silver Bullets / Medallion / Sword 496: a Mythic class holds no weapon, so only their ratios count). A weapon is
// then about 1.0 % of its class (Uncommon 1.3 %, Rare / Legendary 0.8 %), and per item the chance falls class by class (Common > Uncommon > Rare >
// Legendary > Mythic) for weapons on the average kill and on each of the five enemy classes, and for supplies on the average kill and four of the
// five enemy classes (the named row: Candle, the only Rare supply, 4.64 % against 3.53 % for a Kit: its class holds 5 %, see NOTES_MERGE2).
// At Normal, average kill: droppable weapons 1.24 % of kills = 5.00 % of the 24.83 % of kills that drop an item (one weapon per 80 kills; 1.41 %
// with Pistol and Torch, which never drop); any item 25.00 % nominal, 24.83 % effective (v3.84.1: 25.00 / 24.64).
static WT_CONST unsigned kWtDefSupply[WT_N_SUPPLY] = {
    918, 2469, 679, 918, 679, 496, 2349, 496, 496,  // Drink, Ampoule, Kit, Pistol / Revolver / Silver Bullets, Candle, Medallion, Sword
    20, 20, 20, 20, 20, 20, 20, 20,                // Steel Pipe, Knife, Bat, Wine Bottle, Spade, Axe, Pickaxe, Chainsaw
    20, 20, 20, 20, 20,                            // Driver, 3-Wood, 3 / 4 / 5-Iron
    20, 20, 20, 20, 20, 20, 20,                    // 6 / 7 / 8 / 9-Iron, Pitching / Sand Wedge, Putter
    20, 20, 20, 20, 20,                            // Pistol, Revolver, Stun Gun, Bug Spray, Torch
    20, 20, 20, 20, 20,                            // v3.105.0 EILEEN WPN: hers as Henry's weapons (the user: "Enemies drop them too"); on top of his 10000, and in no
                                                   // class sum (DtBandD, DtBandN, DtMasses, DropWtD count his 34 alone), so his chances stay v3.104.0's
};
// v3.84 RC: 1 when a parsed [SupplyWeights] list is an OLD shipped default: v3.79's (kWtOldDefSupply379) or v3.64's (kWtLSupply; its legacy
// draw is retired). Whole-list compare after WtApportion(10000): one edit re-normalises all 34, so a per-key compare means nothing.
static int WtSupplyIsOldDefault(const unsigned *s)
{
    const size_t z = sizeof(unsigned) * WT_N_HENRY;  // v3.105.0 EILEEN WPN: (his part alone: those files have no key of hers)
    return !memcmp(s, kWtOldDefSupply379, z) || !memcmp(s, kWtLSupply, z) || !memcmp(s, kWtOldDefSupply384, z);  // v3.85 CAL F3: + v3.84.0 / v3.84.1's
}
// L_enemy (r3): v3.64's 15 targets alike (ratio 1 each in kWtEnemies order, ties to the lower index): ten 667, five
// 666, the six new 0. A compatibility vector only, never the default.
static const unsigned kWtLEnemy[WT_N_ENEMIES] = {
    667, 667, 667, 667, 667, 667, 667, 667, 0, 667,  // Hummer .. Tremer, Wheelchair 0, Whitestool
    667, 666, 666, 666, 666, 666,                    // Victim01, 04, 10, 12, 13, 14
    0, 0, 0, 0, 0,                                   // the story ghosts
};
// the shipped enemy defaults (Q3, r3): Monsters 6000 (Wheelchair 120 = 2 %; the other nine WtApportion(5880, 1 x 9)),
// Ghosts 4000 (each story entry 80 = 2 % of 4000; each victim 600)
static const unsigned kWtBaseEnemies[WT_N_ENEMIES] = {  // v3.119.0 PRE: the defaults until v3.118 (as kWtBaseItems)
    654, 654, 654, 653, 653, 653, 653, 653, 120, 653,
    600, 600, 600, 600, 600, 600,
    80, 80, 80, 80, 80,
};
// v3.119.0 PRE: the defaults: the user's own preset ("My Preset 1", 2026-12). A file without the section reads as these, and Reset This Page gives them.
// Supply Weights and [DropTable] are the same in it as before (kWtDefSupply; droptable_sim.h kDtDefCell holds its drop chances).
static const unsigned kWtDefItems[WT_N_ITEMS] = {
    1780, 157, 578, 1777, 578, 157, 317, 157, 50,  // Drink, Ampoule, Kit, Pistol / Revolver / Silver, Candle, Medallion, Sword
    578, 578, 157, 578, 157, 157, 157, 157,  // Steel Pipe, Knife, Bat, Wine Bottle, Spade, Axe, Pickaxe, Chainsaw
    417, 25, 25, 25, 50,  // Driver, 3-Wood, 3 / 4 / 5-Iron
    50, 25, 25, 50, 25, 25, 50,  // 6 / 7 / 8 / 9-Iron, Pitching / Sand Wedge, Putter
    261, 157, 200, 260, 260,  // Pistol, Revolver, Stun Gun, Bug Spray, Torch
    400, 100, 200, 200, 200,  // Eileen's Bag, Submachine Gun, Nightstick, Riding Crop, Chain (on top)
};
static const unsigned kWtDefEnemies[WT_N_ENEMIES] = {
    315, 992, 790, 1248, 834, 1246, 832, 206, 120, 413,  // Hummer .. Whitestool
    413, 413, 413, 413, 413, 413,  // the six victims
    108, 107, 106, 106, 99,  // the story ghosts
};
static const unsigned *WtDefaults(int list)
{
    return list == WT_ITEMS ? kWtDefItems : list == WT_ENEMIES ? kWtDefEnemies : list == WT_SUPPLY ? kWtDefSupply : NULL;  // v3.79 R7: new weapon defaults
}
static const unsigned *WtBase(int list)  // v3.119.0 PRE: what a missing key of a section that is there means
{
    return list == WT_ITEMS ? kWtBaseItems : list == WT_ENEMIES ? kWtBaseEnemies : WtDefaults(list);
}

// ---------------------------------------------------------------- hashes (RzHash4's mixing and salt, rando_sim.h:150)
#define WT_HASH_SALT 0x52A3D348u
static unsigned WtMix(unsigned h)
{
    h ^= h >> 16;
    h *= 0x7FEB352Du;
    h ^= h >> 15;
    h *= 0x846CA68Bu;
    h ^= h >> 16;
    return h;
}
static unsigned WtHash4(unsigned a, unsigned b, unsigned c, unsigned d)  // == rando_sim.h RzHash4 (test-pinned)
{
    unsigned h = WtMix(WT_HASH_SALT ^ a);
    h = WtMix(h + 0x9E3779B9u + b);
    h = WtMix(h ^ (c * 0x85EBCA6Bu));
    return WtMix(h + d);
}

// ---------------------------------------------------------------- apportion (Hamilton, ties to the lower index)
// out[i] = floor(total * w[i] / S), then the r = total - sum(floors) left go one each to the largest remainders (ties to
// the lower index). A zero weight gets 0 (its remainder is 0 and fewer than r + 1 entries carry a remainder). Returns 0
// when every weight is 0 (out all 0), else 1. Weights up to 2^44 with total 10000 stay exact in 64 bits.
static int WtApportion64(unsigned total, const unsigned long long *w, int n, unsigned *out)
{
    unsigned long long S = 0, rem[64];
    unsigned given = 0;
    unsigned char got[64];
    int i, r;
    if (n <= 0 || n > 64) return 0;
    for (i = 0; i < n; ++i) S += w[i];
    if (!S) {
        for (i = 0; i < n; ++i) out[i] = 0;
        return 0;
    }
    for (i = 0; i < n; ++i) {
        const unsigned long long x = (unsigned long long)total * w[i];
        out[i] = (unsigned)(x / S);
        rem[i] = x % S;
        got[i] = 0;
        given += out[i];
    }
    for (r = (int)(total - given); r > 0; --r) {
        int best = -1;
        for (i = 0; i < n; ++i)
            if (!got[i] && rem[i] && (best < 0 || rem[i] > rem[best])) best = i;
        if (best < 0) break;  // (cannot happen: see above)
        got[best] = 1;
        ++out[best];
    }
    return 1;
}
static int WtApportion(unsigned total, const unsigned *w, int n, unsigned *out)
{
    unsigned long long w64[64];
    int i;
    if (n <= 0 || n > 64) return 0;
    for (i = 0; i < n; ++i) w64[i] = w[i];
    return WtApportion64(total, w64, n, out);
}
// Hamilton, then every entry with a weight > 0 kept >= 1 (one taken from the largest share, ties to the lower index).
// Needs total >= the count of weights > 0 (the lists: 10000 or 1000 >= 34). Used where "on stays on" must hold through a
// scaling: the reroll, Roll Weights, the shown tenths, an edit's refit.
static int WtApportionMin1(unsigned total, const unsigned long long *w, int n, unsigned *out)
{
    int i, j, on = 0;
    if (!WtApportion64(total, w, n, out)) return 0;
    for (i = 0; i < n; ++i) on += w[i] != 0;
    if ((unsigned)on > total) return 1;  // (cannot keep them all: Hamilton as it is)
    for (i = 0; i < n; ++i) {
        int big = -1;
        if (!w[i] || out[i]) continue;
        for (j = 0; j < n; ++j)
            if (out[j] > 1 && (big < 0 || out[j] > out[big])) big = j;
        if (big < 0) break;
        --out[big];
        out[i] = 1;
    }
    return 1;
}

// ---------------------------------------------------------------- effective, shown, pick
// e = WtApportion(10000, s restricted to E) (one function for menu and play). An on entry in E keeps >= its own s
// (sum over E <= 10000), so it stays >= 1 bp. Returns the count of entries > 0 in e (0 = nothing eligible is on).
static int WtEffective(const unsigned *s, int n, WtMask E, unsigned *e)
{
    unsigned long long w[64], F = 0;
    int i, on = 0;
    if (n <= 0 || n > 64) return 0;
    for (i = 0; i < n; ++i) w[i] = (E >> i & 1u) ? s[i] : 0, F += w[i];
    if (F > WT_TOTAL) WtApportionMin1(WT_TOTAL, w, n, e);  // v3.105.0 EILEEN WPN: (hers on top: an on entry still stays >= 1 bp)
    else WtApportion64(WT_TOTAL, w, n, e);
    for (i = 0; i < n; ++i) on += e[i] != 0;
    return on;
}
// v3.105.0 EILEEN WPN: hers for the draw. e39 = the effective (rerolled) shares over Henry's and hers together; out[34..38] = hers on the
// scale on which Henry's own 34 (drawn as v3.104.0) sum to 10000. Henry's part 0: hers as they are (nothing else is on).
static void WtHersScale(const unsigned *e39, unsigned *out)
{
    unsigned long long h = 0;
    int i;
    for (i = 0; i < WT_N_HENRY; ++i) h += e39[i];
    for (i = WT_N_HENRY; i < WT_N_ITEMS; ++i)
        out[i] = !e39[i] ? 0u : !h ? e39[i] : (unsigned)(((unsigned long long)e39[i] * WT_TOTAL + h / 2) / h);
    for (i = WT_N_HENRY; i < WT_N_ITEMS; ++i)
        if (e39[i] && !out[i]) out[i] = 1;
}
// the shown values: tenths of a percent, Apportion(1000, e), every on entry >= 0.1 % (sum 1000; 0 = not on or not in E)
static void WtShownTenths(const unsigned *e, int n, unsigned *tenths)
{
    unsigned long long w[64];
    int i;
    if (n <= 0 || n > 64) return;
    for (i = 0; i < n; ++i) w[i] = e[i];
    WtApportionMin1(WT_SHOWN_TOTAL, w, n, tenths);
}
// the value text (Q7, one decimal): "21.2 %"; grey (tenths < 0) or 0 -> "0 %". Returns the length (buf >= 8 bytes).
static int WtFormatShown(int tenths, char *buf, int size)
{
    char t[16];
    int n = 0, k = 0;
    if (size <= 0) return 0;
    if (tenths <= 0) {
        t[n++] = '0';
    } else {
        char d[8];
        int whole = tenths / 10;
        do d[k++] = (char)('0' + whole % 10); while ((whole /= 10) && k < 7);
        while (k) t[n++] = d[--k];
        t[n++] = '.';
        t[n++] = (char)('0' + tenths % 10);
    }
    t[n++] = ' ', t[n++] = '%', t[n] = 0;
    if (n >= size) n = size - 1;
    memcpy(buf, t, (size_t)n);
    buf[n] = 0;
    return n;
}
// P(i) = w[i] / total up to the modulo bias (< total / 2^32): x = key % total over the cumulative weights. -1 = all 0.
static int WtPick(const unsigned *w, int n, unsigned key)
{
    unsigned long long total = 0, x;
    int i;
    for (i = 0; i < n; ++i) total += w[i];
    if (!total) return -1;
    x = (unsigned long long)key % total;
    for (i = 0; i < n; ++i) {
        if (x < w[i]) return i;
        x -= w[i];
    }
    return -1;
}

// ---------------------------------------------------------------- the legacy predicates (r3: exact, no tolerance)
// Read the STORED vector s (after the ini's normalisation), never a pool's effective q. rerollScales = WtRerollScales().
#define WT_RZI_ALL 2  // = rando_sim.h RZI_ALL (Items All Worlds; W-R keeps RZI_OFF 0 / RZI_WORLD 1 / RZI_ALL 2)
static int WtAllOnEqual(const unsigned *s, int n)  // every s[i] > 0 has one value (at least one on)
{
    unsigned v = 0;
    int i;
    for (i = 0; i < n; ++i) {
        if (!s[i]) continue;
        if (v && s[i] != v) return 0;
        v = s[i];
    }
    return v != 0;
}
static int WtLegacyEnemies(const unsigned *s, int rerollScales)  // s[21]
{
    return !rerollScales && (!memcmp(s, kWtLEnemy, sizeof kWtLEnemy) || WtAllOnEqual(s, WT_N_ENEMIES));
}
static int WtLegacyItems(const unsigned *s, int itemsMode, int rerollScales, int weaponsOut)  // s[34]
{
    return !rerollScales && itemsMode == WT_RZI_ALL && !weaponsOut && !memcmp(s, kWtLItems, sizeof(unsigned) * WT_N_HENRY);  // v3.105.0 EILEEN WPN: Henry's part
}
// v3.84 RC: v3.64's supply draw is RETIRED (INV_RARITY 6.1 item 5): never taken (v3.64's L_supply now reads as an old default, WtParse)
static int WtLegacySupply(const unsigned *s, int classTilt)  // s[34]; ClassTilt = [SupplyWeights] ClassTilt (default 1)
{
    (void)s, (void)classTilt;
    return 0;
}
// v3.80 G1: v3.64's draw also needs the default allocation (a moved item changes which band it is in)
static int WtLegacySupplyRar(const unsigned *s, int classTilt, const unsigned char *rar) { return WtLegacySupply(s, classTilt) && WtRarIsDefault(rar); }

// ---------------------------------------------------------------- the reroll (DESIGN 5)
// rerollScales: Reroll By World / By Room with RerollSpread != 1 (Off never scales; Spread 1 is the identity)
#define WT_SPREAD_DEFAULT 3u
#define WT_SPREAD_MAX 100u
static int WtRerollScales(int rerollOn, unsigned spread) { return rerollOn && spread > 1; }
// K: the visit a reroll belongs to. By World (byRoom 0): (stage, the world visit WvWorld()); By Room: (stage, room, the
// room's visit WvRoomCount) = RzVisitSalt's inputs (visit = RzVisitSalt(stage, room)).
static unsigned WtRerollK(int byRoom, int stage, int room, unsigned visit)
{
    return WtHash4(0x4B56u, (unsigned)stage, byRoom ? (unsigned)room : 0xFFFFu, visit);
}
// the key of one list's reroll: the seed, the list, K
static unsigned WtRerollKey(unsigned seed, int list, unsigned K) { return WtHash4(seed, (unsigned)list, K, 0x52524B59u); }
static unsigned long long WtIsqrt64(unsigned long long x)
{
    unsigned long long r = 0, b = 1ull << 62;
    while (b > x) b >>= 2;
    while (b) {
        if (x >= r + b) {
            x -= r + b;
            r = (r >> 1) + b;
        } else {
            r >>= 1;
        }
        b >>= 2;
    }
    return r;
}
// m = Spread^(k / 1024) in Q24 for k = 0..1023 (integer: Spread^(2^-j) by square roots, multiplied by the bits of k)
static unsigned long long WtPowQ24(unsigned spread, unsigned k)
{
    unsigned long long root[11], p = 1ull << 24;
    int j;
    root[0] = (unsigned long long)spread << 24;
    for (j = 1; j <= 10; ++j) root[j] = WtIsqrt64(root[j - 1] << 24);
    for (j = 0; j < 10; ++j)
        if (k >> j & 1u) p = p * root[10 - j] >> 24;
    return p;
}
// u_i = the top 10 bits of WtHash4(key, i, 'RROL', 0); the exponent 2u - 1 = k / 1024 with k = 2 u10 + 1 - 1024 (odd,
// -1023 .. 1023). Multiplier m_i = Spread^(k / 1024) in [1 / Spread, Spread]; out = WtApportionMin1(10000, e * m).
static unsigned WtRerollExp(unsigned key, int i)  // the k of entry i + 1024 (1 .. 2047, odd)
{
    return ((WtHash4(key, (unsigned)i, 0x52524F4Cu, 0) >> 22) << 1) + 1u;
}
static void WtReroll(const unsigned *e, int n, unsigned key, unsigned spread, unsigned *out)
{
    unsigned long long w[64];
    int i;
    if (n <= 0 || n > 64) return;
    if (spread > WT_SPREAD_MAX) spread = WT_SPREAD_MAX;
    if (spread <= 1) {
        for (i = 0; i < n; ++i) out[i] = e[i];
        return;
    }
    for (i = 0; i < n; ++i) {
        const unsigned k2 = WtRerollExp(key, i);  // k + 1024
        if (!e[i]) {
            w[i] = 0;
        } else if (k2 >= 1024u) {
            w[i] = (unsigned long long)e[i] * WtPowQ24(spread, k2 - 1024u);           // e * m, Q24
        } else {
            w[i] = ((unsigned long long)e[i] << 48) / WtPowQ24(spread, 1024u - k2);   // e / m, Q24
        }
    }
    WtApportionMin1(WT_TOTAL, w, n, out);
}

// ---------------------------------------------------------------- the edit (DESIGN 2 "Edit", r1 section 2; v3.68 A368 the 0.1 % grid)
// One step of `tenths` (signed; v3.68 A368: one tenth = WT_STEP_BP = 10 bp of effective share, was one point = 100 bp) on
// entry i, in place on s. ref = s as it was when the cursor came to this row. v3.68 A368 (staging\v368\STEP01_DESIGN.md
// section 3, + the Codex review's W01): the target is the next whole tenth (a multiple of WT_STEP_BP, anchored at 0, not at
// the reference) |tenths| tenths away in the press direction; a step of 10 tenths or more (the hold's 1 % / 5 % phases, a pad
// press without the held directions) lands on a whole percent (floor going up, ceiling going down). The reference is an extra
// stop: a candidate whose shown tenths equal the reference's, or that reaches or crosses the reference (its effective share
// or its shown tenths; W01: a 10- or 50-tenth step from 22.8 % past a 23.4 % reference), lands on the reference vector
// exactly. So going back until the shown value equals the reference's shown value restores s exactly (the press counts need
// not match when a small F grew a step). Entries outside E never change; the other on entries of E are refitted by their ref
// shares, each kept >= 1 bp; zeros stay zero. If the shown tenths of i did not move (a small F), the step grows (at most
// WT_EDIT_GROW_MAX times) until they do or the clamp is reached; the shown value never moves against the press. At the clamp a
// stored change counts as a move even when the shown tenths stay (v3.65's rule, kept).
#define WT_STEP_BP 10u                              // v3.68 A368: a tenth of a percent of effective share
#define WT_EDIT_GROW_MAX (WT_TOTAL / WT_STEP_BP)    // v3.68 A368: 1000 (was 200 x 100 bp): the grow loop reaches the full range
enum { WTE_MOVED, WTE_GREY, WTE_LAST, WTE_CLAMP, WTE_BAD };  // WTE_LAST = "One stays on." (WTW_ONE_ON); GREY / LAST / CLAMP buzz
typedef struct { unsigned grow; int edge, restored; } WtEditInfo;
static WtEditInfo g_wtEditLast;  // v3.68 A368: the last WtEditStep's grow iterations, a clamp's edge, a reference restore (tests)
static int WtEditTry(unsigned *s, const unsigned *ref, int n, int i, WtMask E, unsigned t, unsigned hi, unsigned F,
                     int restore, unsigned *out)
{
    unsigned long long w[64];
    unsigned part[64], si, R;
    unsigned m = 0;
    int j;
    for (j = 0; j < n; ++j) {
        out[j] = s[j];
        if (j != i && (E >> j & 1u) && s[j]) ++m;
    }
    if (restore) {
        for (j = 0; j < n; ++j)
            if (E >> j & 1u) out[j] = ref[j];
        return 1;
    }
    si = t >= hi ? F - m : (unsigned)(((unsigned long long)t * F + WT_TOTAL / 2) / WT_TOTAL);
    if (si > F - m) si = F - m;
    R = F - si;
    for (j = 0; j < n; ++j)
        w[j] = j != i && (E >> j & 1u) && s[j] ? (ref[j] ? ref[j] : s[j]) : 0;
    if (m) WtApportionMin1(R, w, n, part);
    for (j = 0; j < n; ++j)
        if (j != i && (E >> j & 1u)) out[j] = s[j] ? part[j] : 0;
    out[i] = si;
    return 1;
}
static int WtEditStep(unsigned *s, const unsigned *ref, int n, int i, int tenths, WtMask E)
{
    unsigned e[64], eRef[64], shown[64], shownRef[64], cand[64], back[64], e2[64], t2[64], F = 0, FRef = 0, m = 0, hi, u, tPrev, t = 0;
    int j, g, dir, consistent = 1, haveBack = 0, refAhead, refShownOk;
    long a;
    const size_t bytes = sizeof(unsigned) * (size_t)(n > 0 && n <= 64 ? n : 0);
    g_wtEditLast.grow = 0, g_wtEditLast.edge = 0, g_wtEditLast.restored = 0;
    if (n <= 0 || n > 64 || i < 0 || i >= n || !tenths) return WTE_BAD;
    if (!(E >> i & 1u)) return WTE_GREY;
    for (j = 0; j < n; ++j) {
        if (!(E >> j & 1u)) continue;
        F += s[j], FRef += ref[j];
        if (j != i) {
            m += s[j] != 0;
            if ((ref[j] != 0) != (s[j] != 0)) consistent = 0;
        }
    }
    if (FRef != F) consistent = 0;
    WtEffective(s, n, E, e);
    if (!WtEffective(ref, n, E, eRef)) memcpy(eRef, e, bytes);
    hi = WT_TOTAL - m;
    if (tenths < 0 && !s[i]) return g_wtEditLast.edge = 1, WTE_CLAMP;
    if (tenths < 0 && !m) return WTE_LAST;
    if (tenths > 0 && (e[i] >= hi || F <= m)) return g_wtEditLast.edge = 1, WTE_CLAMP;
    WtShownTenths(e, n, shown);
    WtShownTenths(eRef, n, shownRef);
    dir = tenths > 0 ? 1 : -1;
    u = (unsigned)(tenths > 0 ? tenths : -tenths);
    if (u > WT_EDIT_GROW_MAX) u = WT_EDIT_GROW_MAX;  // (a step of more than the range is the range)
    // the grid index the press starts from: the whole tenths below (a press up) or above (a press down) e[i]
    a = dir > 0 ? (long)(e[i] / WT_STEP_BP) : (long)((e[i] + WT_STEP_BP - 1u) / WT_STEP_BP);
    // the reference stop: only toward the reference (its effective share ahead in the press direction, its shown value not
    // behind), only when the reference can be restored (consistent) and differs from s
    if (consistent) {
        WtEditTry(s, ref, n, i, E, 0, hi, F, 1, back);
        haveBack = memcmp(back, s, bytes) != 0;
    }
    refAhead = dir > 0 ? eRef[i] > e[i] : eRef[i] < e[i];
    refShownOk = ((int)shownRef[i] - (int)shown[i]) * dir >= 0;
    tPrev = e[i];
    for (g = 1; g <= (int)WT_EDIT_GROW_MAX; ++g, tPrev = t) {
        long K = a + (long)dir * (long)u * g, tl;
        int atEdge, ds, cross, restore, dGo;
        if (u >= 10u) K = dir > 0 ? K / 10 * 10 : (K <= 0 ? 0 : (K + 9) / 10 * 10);  // whole percents for the fast steps
        tl = K * (long)WT_STEP_BP;
        t = tl <= 0 ? 0u : tl >= (long)hi ? hi : (unsigned)tl;
        atEdge = t == 0 || t == hi;
        g_wtEditLast.grow = (unsigned)g;
        WtEditTry(s, ref, n, i, E, t, hi, F, 0, cand);
        WtEffective(cand, n, E, e2);
        WtShownTenths(e2, n, t2);
        ds = (int)t2[i] - (int)shown[i];
        cross = t2[i] == shownRef[i] ||
                (dir > 0 ? (shown[i] < shownRef[i] && t2[i] > shownRef[i]) || t >= eRef[i]
                         : (shown[i] > shownRef[i] && t2[i] < shownRef[i]) || t <= eRef[i]);
        restore = haveBack && refAhead && refShownOk && cross;  // lands on the reference exactly
        if (!restore && !(ds * dir > 0 || (atEdge && ds * dir >= 0 && memcmp(cand, s, bytes)))) {
            if (atEdge) return g_wtEditLast.edge = 1, WTE_CLAMP;
            continue;  // the shown value did not move: the step grows
        }
        // v3.68 A368: a 0.1 % press whose move would show more than its tenths (a tiny on entry's 0.1 % lift in
        // WtShownTenths moving on or off entry i as it becomes or stops being the largest; F < 10000): look between the last
        // target and this one, 1 bp at a time, for a share that shows exactly `u` tenths more (or the reference)
        dGo = (restore ? (int)shownRef[i] - (int)shown[i] : ds) * dir;
        if (u < 10u && dGo > (int)u && (dir > 0 ? t > tPrev + 1u : t + 1u < tPrev)) {
            unsigned tt, *sub = e2;  // (e2 is free again: the candidate's shown tenths are in t2)
            unsigned e3[64], t3[64];
            for (tt = dir > 0 ? tPrev + 1u : tPrev - 1u; tt != t; tt = dir > 0 ? tt + 1u : tt - 1u) {
                int d3;
                WtEditTry(s, ref, n, i, E, tt, hi, F, 0, sub);
                WtEffective(sub, n, E, e3);
                WtShownTenths(e3, n, t3);
                d3 = ((int)t3[i] - (int)shown[i]) * dir;
                if (haveBack && refAhead && refShownOk && (t3[i] == shownRef[i] || (dir > 0 ? tt >= eRef[i] : tt <= eRef[i]))) {
                    restore = 1;
                    break;
                }
                if (d3 == (int)u) {
                    memcpy(s, sub, bytes);
                    return WTE_MOVED;
                }
                if (d3 > (int)u) break;
            }
        }
        if (restore) {
            memcpy(s, back, bytes);
            g_wtEditLast.restored = 1;
            return WTE_MOVED;
        }
        memcpy(s, cand, bytes);
        g_wtEditLast.edge = atEdge;
        return WTE_MOVED;
    }
    return WTE_CLAMP;
}

// ---------------------------------------------------------------- the hold repeat (DESIGN 8, in ms: fps-independent)
// v3.68 A368 (STEP01_DESIGN.md section 3): in TENTHS of a percent. The press steps 1 tenth at once; held: the first repeat at
// 400 ms, then 8 steps a second, 16 from 1.2 s (0.1 % steps), 32 from 2.4 s with 1 % steps (10 tenths), and from 3.6 s 5 %
// steps (50 tenths, still 32 a second): 0 -> 100 % in 3.94 s (v3.67: 3.79 s with 1 % taps). The tenths due are a function
// of the time held alone, so 30 / 60 / 120 / 180 fps give the same total; one call gives at most WT_REP_FRAME_MAX tenths (a
// hitch never jumps far; at 30 fps the fastest phase gives ~53 a frame).
#define WT_REP_FRAME_MAX 250  // v3.68 A368: tenths a call at most (was 25 points)
static unsigned WtRepTenths(unsigned ms)  // tenths due after ms held (1 at 0 ms)
{
    const unsigned q = ms * 4u;  // quarter milliseconds
    unsigned t = 1;
    if (ms >= 400u) t += q < 4800u ? (q - 1600u) / 500u + 1u : 7u;               // 400 .. 1200: 0.1 every 125 ms (7)
    if (ms >= 1200u) t += q < 9600u ? (q - 4800u) / 250u + 1u : 20u;              // 1200 .. 2400: 0.1 every 62.5 ms (20)
    if (ms >= 2400u) t += 10u * (q < 14400u ? (q - 9600u) / 125u + 1u : 39u);     // 2400 .. 3600: 1 % every 31.25 ms (39)
    if (ms >= 3600u) t += 50u * ((q - 14400u) / 125u + 1u);                       // from 3600: 5 % every 31.25 ms
    return t;  // 0: 1, 399: 1, 400: 2, 1199: 8, 1200: 9, 2399: 28, 2400: 38, 3599: 418, 3600: 468, 3944: 1018
}
typedef struct { int dir; unsigned t0, given; } WtRep;
static void WtRepReset(WtRep *r) { r->dir = 0, r->t0 = 0, r->given = 0; }
// held / press: -1, 0, +1 (held = the direction held now, press = a new press this frame); nowMs: a millisecond clock
// (QPC). Returns the signed tenths to step this frame (0 = none; a press alone: +-1, the caller sizes it: WtPressTenths).
static int WtRepStep(WtRep *r, int held, int press, unsigned nowMs)
{
    unsigned p, dlt;
    if (!held) {
        WtRepReset(r);
        return press;
    }
    if (held != r->dir) {
        r->dir = held, r->t0 = nowMs, r->given = 1;
        return held;
    }
    p = WtRepTenths(nowMs - r->t0 > 0xFFFFFFu ? 0xFFFFFFu : nowMs - r->t0);  // (4.6 hours: q stays in 32 bits)
    dlt = p > r->given ? p - r->given : 0;
    if (dlt > WT_REP_FRAME_MAX) dlt = WT_REP_FRAME_MAX;
    r->given = p;
    return held * (int)dlt;
}
// v3.68 A368 (STEP01_DESIGN.md section 3, the 0x5542A0 fallback): the tenths of a press that is not part of a hold. Without
// the held directions (heldOk 0: 0x5542A0 patched by another mod) a pad / key press steps 1 % (v3.67's step: 1000 presses
// for the range would be too many); a click on a mouse arrow steps 0.1 % (the mouse still repeats while it holds an arrow).
#define WT_PRESS_NOHELD 10
static int WtPressTenths(int heldOk, int byMouse) { return heldOk || byMouse ? 1 : WT_PRESS_NOHELD; }

// ---------------------------------------------------------------- ini words
static int WtTextIs(const char *s, const char *name)  // whole text, no case, spaces / tabs around ignored
{
    size_t n = strlen(name), i;
    if (!s) return 0;
    while (*s == ' ' || *s == '\t') ++s;
    for (i = 0; i < n; ++i) {
        char a = s[i], b = name[i];
        if (a >= 'A' && a <= 'Z') a = (char)(a - 'A' + 'a');
        if (b >= 'A' && b <= 'Z') b = (char)(b - 'A' + 'a');
        if (a != b) return 0;
    }
    for (s += n; *s == ' ' || *s == '\t'; ++s) {}
    return *s == 0;
}
// [Randomizer] OneWeaponWeapons (and the cheats' Off / On keys): On / 1 / Yes = 1, Off / 0 / No = 0, else -1 (the
// caller keeps Off and logs once)
static int WtOnOffOfText(const char *s)
{
    if (WtTextIs(s, "On") || WtTextIs(s, "1") || WtTextIs(s, "Yes")) return 1;
    if (WtTextIs(s, "Off") || WtTextIs(s, "0") || WtTextIs(s, "No")) return 0;
    return -1;
}
// a share: a non-negative decimal, at most two decimals kept (a third rounds half up, more are read and dropped), an
// optional '%' after it, spaces around. *v = hundredths of a percent (= bp of a list summing to 100). 1 = read, 2 = read
// and capped at WT_RATIO_MAX, 0 = not a number.
#define WT_RATIO_MAX 100000000ull  // 1 000 000.00 %
static int WtNumOfText(const char *s, unsigned long long *v)
{
    unsigned long long w = 0;
    int digits = 0, dec = 0, capped = 0, up = 0;
    *v = 0;
    if (!s) return 0;
    while (*s == ' ' || *s == '\t') ++s;
    for (; *s >= '0' && *s <= '9'; ++s, ++digits) {
        w = w * 10u + (unsigned)(*s - '0');
        if (w > WT_RATIO_MAX / 100u) w = WT_RATIO_MAX / 100u + 1u, capped = 1;  // (whole percent)
    }
    w *= 100u;
    if (*s == '.') {
        for (++s; *s >= '0' && *s <= '9'; ++s, ++dec) {
            if (dec == 0) w += 10u * (unsigned)(*s - '0');
            else if (dec == 1) w += (unsigned)(*s - '0');
            else if (dec == 2) up = *s >= '5';
        }
    }
    if (!digits && !dec) return 0;
    while (*s == ' ' || *s == '\t') ++s;
    if (*s == '%') ++s;
    while (*s == ' ' || *s == '\t') ++s;
    if (*s) return 0;
    w += (unsigned)up;
    if (w > WT_RATIO_MAX) w = WT_RATIO_MAX, capped = 1;
    *v = w;
    return capped ? 2 : 1;
}
// the value word of a share in bp: percent with at most two decimals, trailing zeros cut ("21.21", "6.5", "100", "0")
static int WtFormatValue(unsigned bp, char *buf, int size)
{
    char t[24], d[12];
    int n = 0, k = 0;
    unsigned whole = bp / 100u, frac = bp % 100u;
    if (size <= 0) return 0;
    do d[k++] = (char)('0' + whole % 10u); while ((whole /= 10u) && k < 11);
    while (k) t[n++] = d[--k];
    if (frac) {
        t[n++] = '.';
        t[n++] = (char)('0' + frac / 10u);
        if (frac % 10u) t[n++] = (char)('0' + frac % 10u);
    }
    t[n] = 0;
    if (n >= size) n = size - 1;
    memcpy(buf, t, (size_t)n);
    buf[n] = 0;
    return n;
}
static const char *WtKey(int list, int i)
{
    if (i < 0 || i >= WtListN(list)) return NULL;
    return list == WT_ENEMIES ? kWtEnemies[i].key : kWtItems[i].key;
}

// ---------------------------------------------------------------- parse / format a section (DESIGN 1 "Weights")
// sect / len: GetPrivateProfileSectionA's buffer ("key=value\0 ... \0", len = its return value; NULL / 0 = no section).
// Keys match without case, spaces around key and value ignored; lines without '=' or starting with ';' / '#' are
// skipped; the first of a repeated key counts (as GetPrivateProfileString). Missing key = the entry's default; text that
// is not a number = the default (info->bad); a section summing to 0 = the defaults (info->allZero); no entry key at all =
// the defaults silently. Enemy pre-release keys, read only while their new keys are absent, split EXACTLY: Mush ->
// Whitestool; Victims -> the six VictimNN (x 6); SnifferDog without SnifferDog2, TwinVictim without TwinVictim2,
// GumHead without GumHead2 -> half / half (x 2). A split of factor f multiplies every other ratio (and every split
// still pending) by f and gives each of its f entries the old value. Then WtApportion(10000).
// [SupplyWeights] ClassTilt is a known non-entry key (not counted as unknown). Returns 1 = the user's values, 0 = defaults.
#define WTS_MUSH 0x01u
#define WTS_VICTIMS 0x02u
#define WTS_SNIFFER 0x04u
#define WTS_TWIN 0x08u
#define WTS_GUM 0x10u
typedef struct {
    WtMask present;   // entry keys found
    WtMask bad;       // entry keys whose value is not a number (the default used)
    WtMask capped;    // values capped at WT_RATIO_MAX
    unsigned splits;  // WTS_* applied (one log line each)
    int allZero;      // the section summed to 0: defaults
    int unknown;      // lines with a key of no entry (ignored)
    int oldDefault;   // v3.84 RC: [SupplyWeights] was an old shipped default (v3.79's or v3.64's list): read as the new defaults
} WtParseInfo;
static int WtLineKey(const char *line, const char *key, const char **val)  // "key = value": 1 and *val when the key matches
{
    size_t n = strlen(key), i;
    while (*line == ' ' || *line == '\t') ++line;
    for (i = 0; i < n; ++i) {
        char a = line[i], b = key[i];
        if (a >= 'A' && a <= 'Z') a = (char)(a - 'A' + 'a');
        if (b >= 'A' && b <= 'Z') b = (char)(b - 'A' + 'a');
        if (a != b) return 0;
    }
    for (line += n; *line == ' ' || *line == '\t'; ++line) {}
    if (*line != '=') return 0;
    *val = line + 1;
    return 1;
}
// the value of key in the section (NULL = absent)
static const char *WtSectFind(const char *sect, unsigned len, const char *key)
{
    const char *p = sect, *end = sect + len, *val;
    if (!sect) return NULL;
    while (p < end && *p) {
        const size_t l = strlen(p);
        if (*p != ';' && *p != '#' && WtLineKey(p, key, &val)) return val;
        p += l + 1;
    }
    return NULL;
}
static int WtParse(int list, const char *sect, unsigned len, unsigned *s, WtParseInfo *info)
{
    unsigned long long r[WT_N_MAX], pend[5];
    const unsigned *def = WtDefaults(list), *base = WtBase(list);  // v3.119.0 PRE: no key at all = the defaults; some keys = the others as they always were
    const int n = WtListN(list);
    int i, k, anyKey = 0, havePend[5] = { 0, 0, 0, 0, 0 };
    unsigned long long sum = 0;
    WtParseInfo dummy;
    const char *p, *end;
    if (!info) info = &dummy;
    memset(info, 0, sizeof *info);
    if (!n || !def) return 0;
    for (i = 0; i < n; ++i) {
        const char *v = WtSectFind(sect, len, WtKey(list, i));
        unsigned long long x;
        int rc;
        r[i] = base[i];
        if (!v) continue;
        info->present |= WT_BIT(i);
        anyKey = 1;
        rc = WtNumOfText(v, &x);
        if (!rc) info->bad |= WT_BIT(i);
        else r[i] = x;
        if (rc == 2) info->capped |= WT_BIT(i);
    }
    if (list == WT_ENEMIES) {  // the pre-release keys
        unsigned long long x;
        const char *v;
        int vict = 0;
        for (k = 0; k < 6; ++k) vict |= (info->present >> (10 + k) & 1u) != 0;
        // 0 Mush, 1 Victims, 2 SnifferDog, 3 TwinVictim, 4 GumHead (the latter three: the key's own value, read above)
        if (!(info->present >> 9 & 1u) && (v = WtSectFind(sect, len, "Mush")) && WtNumOfText(v, &x)) pend[0] = x, havePend[0] = 1;
        if (!vict && (v = WtSectFind(sect, len, "Victims")) && WtNumOfText(v, &x)) pend[1] = x, havePend[1] = 1;
        if ((info->present >> 1 & 1u) && !(info->present >> 2 & 1u) && !(info->bad >> 1 & 1u)) pend[2] = r[1], havePend[2] = 1;
        if ((info->present >> 3 & 1u) && !(info->present >> 4 & 1u) && !(info->bad >> 3 & 1u)) pend[3] = r[3], havePend[3] = 1;
        if ((info->present >> 5 & 1u) && !(info->present >> 6 & 1u) && !(info->bad >> 5 & 1u)) pend[4] = r[5], havePend[4] = 1;
        for (k = 0; k < 5; ++k) anyKey |= havePend[k];
        if (havePend[0]) r[9] = pend[0], info->splits |= WTS_MUSH;  // a rename (factor 1)
        for (k = 1; k < 5; ++k) {
            static const int kF[5] = { 1, 6, 2, 2, 2 };
            WtMask set;
            int m;
            if (!havePend[k]) continue;
            set = k == 1 ? (WtMask)0x3F << 10 : k == 2 ? WT_BIT(1) | WT_BIT(2) : k == 3 ? WT_BIT(3) | WT_BIT(4) : WT_BIT(5) | WT_BIT(6);
            for (i = 0; i < n; ++i)
                if (!(set >> i & 1u)) r[i] *= (unsigned)kF[k];
            for (m = k + 1; m < 5; ++m)
                if (havePend[m]) pend[m] *= (unsigned)kF[k];
            for (i = 0; i < n; ++i)
                if (set >> i & 1u) r[i] = pend[k];
            info->splits |= k == 1 ? WTS_VICTIMS : k == 2 ? WTS_SNIFFER : k == 3 ? WTS_TWIN : WTS_GUM;
        }
    }
    for (p = sect, end = sect ? sect + len : NULL; p && p < end && *p; p += strlen(p) + 1) {  // count unknown keys
        const char *val;
        int known = *p == ';' || *p == '#' || !strchr(p, '=');
        for (i = 0; i < n && !known; ++i) known = WtLineKey(p, WtKey(list, i), &val);
        if (!known && list == WT_ENEMIES)
            known = WtLineKey(p, "Mush", &val) || WtLineKey(p, "Victims", &val);
        if (!known && list == WT_SUPPLY) known = WtLineKey(p, "ClassTilt", &val);
        if (!known) ++info->unknown;
    }
    for (i = 0; i < n; ++i) sum += r[i];
    if (list != WT_ENEMIES) {  // v3.105.0 EILEEN WPN: Henry's part by itself, hers on top of it
        unsigned long long h = 0;
        const int hers = (info->present & WT_HERS_MASK) != 0;
        for (i = 0; i < WT_N_HENRY; ++i) h += r[i];
        if (hers && sum >= WT_TOTAL && sum <= WT_WRITTEN_MAX) {  // a file of this version: every number as written (v4.0.0 HUNDRED: + the larger lists of ChpApplyShare)
            for (i = 0; i < n; ++i) s[i] = (unsigned)r[i];
        } else if (hers ? sum : anyKey && h) {
            if (!WtApportion64(WT_TOTAL, r, WT_N_HENRY, s)) memset(s, 0, sizeof(unsigned) * WT_N_HENRY);
            for (i = WT_N_HENRY; i < n; ++i) {  // no key of hers = her defaults; else the same scale as Henry's
                const unsigned long long x = !hers ? base[i] : !r[i] ? 0 : h ? (r[i] * WT_TOTAL + h / 2) / h : r[i];
                s[i] = (unsigned)(x > WT_TOTAL ? WT_TOTAL : hers && r[i] && !x ? 1 : x);
            }
        } else {
            sum = 0;  // (all zero: the defaults, as v3.104.0)
        }
    }
    if (!anyKey || !sum) {
        info->allZero = anyKey && !sum;
        memcpy(s, def, sizeof(unsigned) * (size_t)n);
        return 0;
    }
    if (list == WT_ENEMIES) {  // v4.0.0 HUNDRED: with every key there as written, as the items
        if ((info->present & WT_ALL(n)) == WT_ALL(n) && !info->splits && !info->bad && sum >= WT_TOTAL && sum <= WT_WRITTEN_MAX)
            for (i = 0; i < n; ++i) s[i] = (unsigned)r[i];
        else WtApportion64(WT_TOTAL, r, n, s);
    }
    if (list == WT_SUPPLY && WtSupplyIsOldDefault(s)) {  // v3.84 RC: the read rule (an old shipped default reads as the new one; nothing written)
        info->oldDefault = 1;
        memcpy(s, def, sizeof(unsigned) * (size_t)n);
        return 0;
    }
    return 1;
}
// the section for WritePrivateProfileSectionA: "Key=value\0" per entry in table order, then a "\0". Returns the offset
// of that final "\0" (more "key=value\0" lines may be appended there, then a "\0"), 0 = the buffer is too small.
static unsigned WtFormat(int list, const unsigned *s, char *buf, unsigned size)
{
    const int n = WtListN(list);
    unsigned o = 0;
    int i;
    for (i = 0; i < n; ++i) {
        char v[16];
        const char *key = WtKey(list, i);
        const unsigned kl = (unsigned)strlen(key);
        const unsigned vl = (unsigned)WtFormatValue(s[i], v, sizeof v);
        if (o + kl + 1u + vl + 2u > size) return 0;
        memcpy(buf + o, key, kl), o += kl;
        buf[o++] = '=';
        memcpy(buf + o, v, vl), o += vl;
        buf[o++] = 0;
    }
    if (o + 1u > size) return 0;
    buf[o] = 0;
    return o;
}

#endif
