r"""v3.53 OL1 (SH4 Refined, Options layout round R1): writes src\ol_words.h, every Options text of the new layout.

The texts come from the plan's data, staging\options_layout\tools\layout_data.py (PLAN.md section 5), byte for byte.
v3.75 D: the layout data of record is THIS tree's staging\options_layout\tools\layout_data.py (45 pages, 316 rows in v3.75.0), not the
v3.62 plan file of the same name in the audit's tree (22 pages);
EXTRA below adds the R1 texts the plan leaves to the build (page titles before the moves, the combo rows' Enter part,
the Back lines of today's parents, the shortened state lines). The header holds:
  - one #define per text (OLW_<PAGE>_<ROW>_L label, _D row line, _V_<VALUE> value, _VD_<VALUE> value line);
  - OL_WORDS_LIST(X): every text with its kind, for test\ol_words_test.c (the plan's limits);
  - kOlMap / OlShow / OlIni: the screen words that differ from the ini words (PLAN section 7), for the round trip.
Usage: py -3 tools\gen_ol_words.py   (from the sandbox or the real tree; layout_data.py is found from the tree root)
       py -3 tools\gen_ol_words.py --layout DIR   (v3.65 RZ365A: DIR holds the layout_data.py to read, e.g. a proposal's)
"""
import os, re, sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)  # the sandbox or the real tree
OUT = os.path.join(ROOT, 'src', 'ol_words.h')


def find_layout():
    if '--layout' in sys.argv[1:]:  # v3.65 RZ365A (DESIGN 8): an explicit layout folder
        i = sys.argv.index('--layout')
        p = os.path.abspath(sys.argv[i + 1]) if i + 1 < len(sys.argv) else ''
        if not os.path.isfile(os.path.join(p, 'layout_data.py')):
            raise SystemExit('--layout: no layout_data.py in %r' % p)
        return p
    d = ROOT
    for _ in range(6):
        p = os.path.join(d, 'staging', 'options_layout', 'tools')
        if os.path.isfile(os.path.join(p, 'layout_data.py')):
            return p
        d = os.path.dirname(d)
    raise SystemExit('layout_data.py not found above ' + ROOT)


sys.path.insert(0, find_layout())
import layout_data as L  # noqa: E402

MAX = {'L': 18, 'V': 13, 'D': 52, 'T': 28, 'S': 52}  # label, value, description, title, an added sentence (PLAN section 3)
# v3.59 TV359: one named value at 14 (Effects > Filter "Thermal Vision"; tools\valbox_check.py: the Effects box takes it at
# every Menu Font); every other value keeps 13 (gen_layout.py MAX_VALUE_EXC, test\ol_words_test.c MaxFor)
MAX_EXC = {'OLW_RANDO_RANDOM_SOUNDS_V_ENEMIES_AND_WORLD': 17,  # v3.106.0 SFX: the floating menu's word (tools\valbox_check.py)
           'OLW_EFFECTS_FILTER_V_THERMAL_VISION': 14,  # v3.59 TV359
           'OLW_EFFECTS_TOGGLE_VISION_V_THERMAL_VISION': 14,  # v3.80: the same word on the same page (the same value box)
           'OLW_EFFECTS_FILTER_V_INFRARED_VISION': 15,  # v3.81 L0: Infrared Film is renamed Infrared Vision (a special vision)
           'OLW_EFFECTS_TOGGLE_VISION_V_INFRARED_VISION': 15,
           # 'OLW_FINETUNE_TUNING_V_PASTE_TO_FAMILY': 15 (gone in v3.106.0),  # v3.82 FT: the user's word (Fine Tune > Tuning); the Chances box holds item names of 18
           }  # v3.81 L0: the user's wording (names the five story ghosts); G1 gives it room
# PLAN section 3: delayed settings end with "Next room.". The plan's Randomizer value lines drop it "to stay one line";
# every one of them still fits 52 with it, so R1 keeps the delay on screen: the _VDT_ / _DT variants (lint-checked)
TAG = ' Next room.'
TAGGED = set()  # v3.56 RI356: was {'rando'}; the user (v3.55 QA, improvement 11): no "Next room." on the Randomizer page

# (name, kind, text): the R1 texts (the rows where they are today; PLAN section 9, R1)
EXTRA = [
    # page titles (w3 OL2 draws the breadcrumbs and the strip: these are the plain names)
    ('OLW_T_DISPLAY', 'T', 'Display'), ('OLW_T_CONTROLS', 'T', 'Controls'), ('OLW_T_INTERFACE', 'T', 'Interface'),
    ('OLW_T_PRESENTATION', 'T', 'Presentation'), ('OLW_T_GAMEPLAY', 'T', 'Gameplay'), ('OLW_T_PAUSE', 'T', 'Pause Menu'),
    ('OLW_T_SUBTITLES', 'T', 'Subtitles'), ('OLW_T_EFFECTS', 'T', 'Effects'), ('OLW_T_SHADOWS', 'T', 'Shadows'),
    ('OLW_T_ROOM302', 'T', 'Room 302'), ('OLW_T_PLAYER', 'T', 'Player'), ('OLW_T_ENEMIES', 'T', 'Enemies'),
    ('OLW_T_POWERS', 'T', 'Powers'), ('OLW_T_RANDO', 'T', 'Randomizer'), ('OLW_T_SOUND', 'T', 'Sound'),
    # Back lines of today's parents
    ('OLW_BACK', 'L', 'Back'),
    ('OLW_BACK_DISPLAY', 'D', 'Back to Display.'), ('OLW_BACK_INTERFACE', 'D', 'Back to Interface.'),
    ('OLW_BACK_PRESENTATION', 'D', 'Back to Presentation.'), ('OLW_BACK_GAMEPLAY', 'D', 'Back to Gameplay.'),
    # rows whose plan name needs its folder: kept or prefixed while they sit on today's pages
    ('OLW_L_FOV_3RD', 'L', '3rd Person FOV'), ('OLW_L_FOV_1ST', 'L', '1st Person FOV'),
    ('OLW_L_GRAIN_STRENGTH', 'L', 'Grain Strength'),
    ('OLW_L_FILM_GRAIN', 'L', 'Film Grain'), ('OLW_L_SHADOWS', 'L', 'Shadows'), ('OLW_L_SUBTITLES', 'L', 'Subtitles'),
    # the combo rows (a value AND Enter opens a page; R5 makes them pure folders)
    ('OLW_COMBO_SUB_OFF', 'D', 'Off: no subtitles. Enter: their look.'),
    ('OLW_COMBO_SUB_ON', 'D', 'On: subtitles in scenes and talk. Enter: their look.'),
    ('OLW_COMBO_GRAIN', 'D', 'Grain on or off. Enter: the Effects page.'),
    ('OLW_COMBO_SHADOWS', 'D', 'Real-time shadows on or off. Enter: edge, darkness.'),
    ('OLW_SND_ENTER', 'S', ' Enter: the Sound page.'),
    ('OLW_CAM_SETTINGS', 'S', ' Settings: pause > Submenu > Camera Settings.'),
    # state lines (one line each)
    ('OLW_NA_GAME', 'D', 'Not available in this game. See SH4Refined.log.'),  # v3.57 OLP1
    ('OLW_NA_SESSION', 'D', 'Not available this session. See SH4Refined.log.'),  # v3.57 OLP1
    ('OLW_OFF_SESSION', 'D', 'Off this session. See SH4Refined.log.'),  # v3.57 OLP1
    ('OLW_SND_PAN_STOCK', 'D', "The game's own steep pan."),  # v3.57 OLP1
    ('OLW_SND_PAN_NA', 'D', "The game's own steep pan. See SH4Refined.log."),  # v3.57 OLP1
    ('OLW_SND_WIDTH_STOCK', 'D', "No width with the game's own pan."),  # v3.57 OLP1
    ('OLW_SND_REV_NOPROBE', 'D', 'No reverb on this sound device. See SH4Refined.log.'),  # v3.57 OLP1
    ('OLW_SND_DEVICE_NEW', 'D', 'New sound device: restart the game to use it.'),  # v3.56 SD356 (Sound Mode's line)
    # v3.60 SD360: Sound > Audio Device's run-time lines (%s = a device's short name, 13 characters at most)
    ('OLW_SNDDEV_NOW', 'D', "Default: Windows' default, now %s."),  # v3.60 SD360
    ('OLW_SNDDEV_START', 'D', "Default: Windows' default when the game starts."),  # v3.60 SD360 (FollowDevice=0)
    ('OLW_SNDDEV_NEXT', 'D', '%s: Next start.'),  # v3.60 SD360 (FollowDevice=0)  # v3.64 OL364: pass 2 (D6; was "%s: used from the next start.")
    ('OLW_SNDDEV_ABSENT', 'D', "%s: not connected; sound on Windows' default."),  # v3.60 SD360
    ('OLW_SNDDEV_FAILED', 'D', '%s: could not be opened. See SH4Refined.log.'),  # v3.60 SD360
    ('OLW_FONT_MISSING', 'D', 'Font not loaded: stock shown. See SH4Refined.log.'),  # v3.57 OLP1
    ('OLW_FONT_FAILED', 'D', 'HD font failed: next start. See SH4Refined.log.'),  # v3.57 OLP1
    ('OLW_REND_16BIT', 'D', '16-bit Direct3D 11: more lag, AMD only. Next start.'),
    ('OLW_REND_OTHER', 'D', 'An SH4 Graphics Plus renderer. Next start.'),
    ('OLW_REND_TEST', 'D', 'A Graphics Plus test renderer. Next start.'),  # v3.57 OLP1
    ('OLW_FPS_60_FM1', 'D', '60: a smoother picture; the game stays at 30.'),
    ('OLW_R302_FOLDER_PE', 'D', 'Playable Eileen sets these for now.'),
    ('OLW_R302_NA', 'D', 'Not available. See SH4Refined.log.'),  # v3.57 OLP1
    ('OLW_HB_NEEDS_PE', 'D', 'Needs Playable Eileen 1.26 or later.'),  # v3.62 HY362: an older Playable Eileen holds the sites
    ('OLW_HB_HANDOVER', 'D', "Off in Playable Eileen's ini: [Room302] HandOver."),  # v3.62 HY362: v1.26+ with HandOver=0
    ('OLW_EB_OLD_PE', 'D', 'Needs a newer Playable Eileen.'),  # v3.94.0 MENU: Eileen's Body grey
    ('OLW_EB_PE_DOES', 'D', 'Playable Eileen does this itself.'),  # v3.94.0 MENU
    ('OLW_CAM_PE', 'D', "Playable Eileen's camera menu has it."),
    ('OLW_CAM_V_PE', 'V', 'Eileen'), ('OLW_CAM_V_NA', 'V', 'Unavailable'),
    ('OLW_REGEN_PE_LEGACY', 'D', 'Playable Eileen heals after %d seconds unhurt.'),  # v3.57 OLP1 (gameplay.inc GpSnapshot uses it now)
    ('OLW_FADEIN_NA', 'D', 'Not available. See SH4Refined.log.'),  # v3.57 OLP1
    ('OLW_FADEIN_V_VORTEX', 'D', 'Portal: fade in; ghosts rise from a blood portal.'),
    ('OLW_TELEPORT_ON_CD', 'D', 'On: behind the enemy you face, %g seconds apart.'),  # v3.57 OLP1
    ('OLW_RANDO_CT', 'D', "Off: the cheat table's randomizer is on."),
    ('OLW_RANDO_USED_BY_MOD', 'D', 'Used by another mod.'),  # v3.106.0 SFX: the floating menu's reason, on the Randomizer page
    ('OLW_PP_NOT_FILTER', 'D', 'Not with this Filter.'),
    ('OLW_PP_NOT_SPIRIT', 'D', 'Not with Spirit Vision.'),
    ('OLW_PP_NORESET', 'D', "Not available: the game's reset code is not stock."),
    ('OLW_SHD_EDGE_NOPREVIEW', 'D', "The shadows' edge: Stock or Soft."),
    ('OLW_SHD_EDGE_FAILED', 'D', 'Off this session: Stock. See SH4Refined.log.'),  # v3.57 OLP1
    ('OLW_SHD_DARK_NOPREVIEW', 'D', 'How dark shadows are.'),
    ('OLW_FILTER_F7', 'S', ' Press F%d in play for a new preview.'),  # v3.57 OLP1 (was ' F%d in play: new preview.'): the Filter
    # lines + it are two lines now (descfit wraps; the longest, Old Film's, 79 characters with F12); g_txtFxD 64 -> 80
    ('OLW_OMNI_PE', 'D', 'On: any angle (Eileen keeps her own speed).'),
    ('OLW_OMNI_BIND', 'D', 'Movement is not on a stick: no effect.'),
    ('OLW_OMNI_NOSRC', 'D', 'The stick could not be read: no effect.'),
    # v3.57 OLP1: OLW_PLAYER_FOLDER_R1_D retired (the Player folder line is OLW_GAMEPLAY_PLAYER_D now: Codex OLP1-002)
    # v3.58 MN358: OLW_EXTRA_ENEMIES_R1_D retired too (the user: no "Next room." in Extra Enemies' lines; its row line is
    # the plan's OLW_ENEMIES_EXTRA_ENEMIES_D)
    ('OLW_RESERVED', 'V', ''),
]
# v3.54 OL34 (rounds R3 + R4): the texts of the moved layout that the plan leaves to the build: the new pages' titles (the
# leaf; look.inc draws "Parent > Page"), the Back lines of the new parents, and the interim rows of PLAN section 4's
# fallbacks (stock rows stay on their stock pages until R5: Interface 13 -> 11 puts Menu Font and Start-Up into the Pause
# Menu folder, renamed Menus; the Film Grain / Shadows switches stay on Interface and point at their Effects folders)
EXTRA34 = [
    ('OLW_T_CAMERA', 'T', 'Camera'), ('OLW_T_STEERING', 'T', 'Steering'), ('OLW_T_COMBAT', 'T', 'Combat'),
    ('OLW_T_ITEMS', 'T', 'Items'), ('OLW_T_GRAIN', 'T', 'Film Grain'), ('OLW_T_MENUS', 'T', 'Menus'),
    ('OLW_BACK_CONTROLS', 'D', 'Back to Controls.'), ('OLW_BACK_EFFECTS', 'D', 'Back to Effects.'),
    ('OLW_BACK_CAMERA', 'D', 'Back to Camera.'),
    ('OLW_T_HENRYBODY', 'T', "Henry's Body"), ('OLW_BACK_ROOM_302', 'D', 'Back to Room 302.'),  # v3.62 HY362
    ('OLW_T_EILEENBODY', 'T', "Eileen's Body"),  # v3.94.0 MENU
    ('OLW_WORDS_NONE_D', 'D', "Put refined.txt in a pack's text folder for more."),  # v3.95.0 LOAD: Menu Words, no pack with words
    ('OLW_WORDS_BAD_D', 'D', "This pack's words are missing: English is shown."),  # v3.95.0 LOAD
    ('OLW_MENUS_L', 'L', 'Menus'), ('OLW_MENUS_D', 'D', 'The pause list, the menu font and the start-up.'),
    ('OLW_GRAIN_SWITCH_D', 'D', 'Grain on or off. Settings: Effects > Film Grain.'),
    ('OLW_SHADOWS_SWITCH_D', 'D', 'Real-time shadows. Settings: Effects > Shadows.'),
    ('OLW_T_DOF', 'T', 'Depth of Field'),
    ('OLW_L_BLUR_STRENGTH', 'L', 'Blur Strength'),  # v3.58 PV358: the record's own label (the layout calls it Strength in its folder)  # v3.58 PV358: Effects > Depth of Field (the folder's page title, the leaf)
    ('OLW_PV_STOCK_NOFILE', 'D', "On: no picture file; Refined's own scene."),  # v3.58 PV358: Preview Stock without the file
    ('OLW_FS_FLOOR_HIGH', 'D', 'High: special filters use High or Ultra.'),  # v3.60 FQ360: Filter Strength's High under a special filter
    # v3.60 PV360: Preview's lines that say which picture Stock shows (preview.inc PvModeLines; %d = the PreviewKey's number)
    ('OLW_PV_STOCK_MINE', 'D', 'On: your picture; hold F%d for the shipped one.'),  # v3.60 PV360
    ('OLW_PV_STOCK_MINE_NOKEY', 'D', 'On: your own picture, also in a pause.'),  # v3.60 PV360: PreviewKey=None
    ('OLW_PV_STOCK_SHIPPED', 'D', 'On: the shipped picture; press F%d for yours.'),  # v3.60 PV360
    ('OLW_PV_STOCK_SHIPPED_NOKEY', 'D', 'On: the shipped picture, also in a pause.'),  # v3.60 PV360: PreviewKey=None
    ('OLW_PV_LIVE_MINE', 'D', 'Live: your picture; a pause shows its scene.'),  # v3.60 PV360: Live with your picture
    ('OLW_MON_ONE', 'D', 'Only one monitor is connected now.'),  # v3.62 DS362: Display > Monitor, grey (monwatch.inc)
    # v3.80 E1: Toggle Vision's line by the vision (the first %s) and the key in use (spiritkey.inc SkTextOn); was: the Spirit Key's On line by the key in use (spiritkey.inc SkTextOn; %s = SpiritKeyBind, 3 characters at
    # most: fmt_len counts it as 2, the lines stay <= 50) and Duration / Cooldown's grey reason
    ('OLW_SK_ON_KEYPAD', 'D', '%s: %s, or both strafe buttons together.'),  # v3.62 SK362
    # v3.64 OL364: pass 2 (D5, D8): SK_ON_KEY is SkTextOn's line only with SpiritKeyPad=0, when the strafe chord is off too,
    # so "only" is true (was "On: the %s key fades it in and out."); SK_ON_NONE D3, D8 (was "On: no key and no strafes (see
    # SH4Refined.log).")
    ('OLW_SK_ON_KEY', 'D', '%s: the %s key only.'),  # v3.62 SK362: SpiritKeyPad=0  # v3.64 OL364
    ('OLW_SK_ON_PAD', 'D', '%s: both strafe buttons together.'),  # v3.62 SK362: no key (None, or taken)
    ('OLW_SK_ON_NONE', 'D', '%s: no key or buttons set. See SH4Refined.log.'),  # v3.62 SK362  # v3.64 OL364
    ('OLW_SK_NEEDS_KEY', 'D', 'Needs Toggle Vision on.'),  # v3.62 SK362
    # v3.64 OL364: OA1-7 renames the row Menu Sides (was OLW_DISPLAY_WIDE_SIDES_GREY); pass 2 D3 (was "Not available this
    # start (see SH4Refined.log).")
    ('OLW_DISPLAY_MENU_SIDES_GREY', 'D', 'Not available this start. See SH4Refined.log.'),  # v3.62 WS362  # v3.62 MERGE: Wide Sides when neither the cut-scene nor the menu hooks are in  # v3.64 OL364
    # v3.64 OL364: OA1-3's folder page Powers > Spirit Key (page id 20): its title (the leaf) and its Back line
    ('OLW_T_SPIRITKEY', 'T', 'Spirit Key'), ('OLW_BACK_POWERS', 'D', 'Back to Powers.'),  # v3.64 OL364
]
EXTRA += EXTRA34
# v3.65 RZ365A (V365_LAYOUT.md L365-0 .. L365-4, staging/v365_rando/DESIGN.md section 8): the 16 new pages' titles (the leaf;
# look.inc draws "Parent > Page" from MSG_V65 + 0 .. 15), the new parents' Back lines, the weight rows' grey reasons (wtrows.inc,
# MSG_V65 + 16 .. 29, in weights_sim.h's WTW_* order) and the Randomizer page's seed line (randomizer.inc RzSeedLabel; %s = the
# seed, ten digits at most: 36 characters)
EXTRA365 = [
    ('OLW_T_ITEM_TYPES', 'T', 'Item Types'), ('OLW_T_ENEMY_TYPES', 'T', 'Enemy Types'),
    ('OLW_T_SUPPLY_WEIGHTS', 'T', 'Supply Weights'), ('OLW_T_SUPPLIES', 'T', 'Supplies'), ('OLW_T_MELEE', 'T', 'Melee'),
    ('OLW_T_LONG_CLUBS', 'T', 'Long Clubs'), ('OLW_T_SHORT_CLUBS', 'T', 'Short Clubs'), ('OLW_T_OTHERS', 'T', 'Others'),
    ('OLW_T_MONSTERS', 'T', 'Monsters'), ('OLW_T_VICTIMS', 'T', 'Victims'), ('OLW_T_STORY_GHOSTS', 'T', 'Story Ghosts'),
    ('OLW_BACK_RANDOMIZER', 'D', 'Back to Randomizer.'), ('OLW_BACK_ITEM_TYPES', 'D', 'Back to Item Types.'),
    ('OLW_BACK_ENEMY_TYPES', 'D', 'Back to Enemy Types.'), ('OLW_BACK_ITEMS', 'D', 'Back to Items.'),
    ('OLW_BACK_SUPPLY_WEIGHTS', 'D', 'Back to Supply Weights.'),
    # v3.69 (the Options Layout session's v369 layout): the two new folder pages' titles, and Wide Screen's Back line when its folder sits on Sound (StockMoves=0)
    ('OLW_T_WIDE_SCREEN', 'T', 'Wide Screen'), ('OLW_T_YOUR_CONTENT', 'T', 'Custom Content'), ('OLW_BACK_SOUND', 'D', 'Back to Sound.'),
    ('OLW_WTW_ITEMS_OFF', 'D', 'Needs Items on.'), ('OLW_WTW_ENEMIES_OFF', 'D', 'Needs Enemies on.'),
    ('OLW_WTW_SUPPLY_OFF', 'D', 'Needs Drop Rate on.'), ('OLW_WTW_OWNED', 'D', 'Already yours.'),
    ('OLW_WTW_NEVER_LOOSE', 'D', 'Its model is in too few rooms.')  # v3.65 FIX3 F8  # v3.67 WP367: was 'Never found lying around.'  # v3.68 A368: the Options Layout session's words (its review of v3.67's, 2026-12-02); v3.67 'Its model loads in few rooms.'
    , ('OLW_WTW_NEVER_DROPS', 'D', 'No pickup script for it.'),  # v3.67 WP367: was 'Never drops.'
    ('OLW_WTW_NEED_PISTOL', 'D', 'Drops once you own the pistol.'), ('OLW_WTW_NEED_REVOLVER', 'D', 'Drops once you own the revolver.'),  # v3.65 FIX3 F8
    ('OLW_WTW_CRASH_GUARD', 'D', 'Needs the Gum Head crash fix.'), ('OLW_WTW_ONE_ON', 'D', 'At least one must stay above 0 %.'),  # v3.65 FIX3 F8
    ('OLW_WTW_ONE_WEAPON', 'D', 'Out in One Weapon games.'), ('OLW_WTW_NO_ROOM', 'D', 'Not placed anywhere yet.')  # v3.65 FIX3 N4
    ,
    # phase 0's two reasons without words (PHASE0.md decision 7): the Options Layout session's final words (v3.65 MERGE)
    ('OLW_WTW_WORLD', 'D', 'Not found in this world.'), ('OLW_WTW_NOT_LOADED', 'D', "Its model isn't loaded here."),  # v3.67 WP367: were 'Same World: not in this world.' / 'Cannot drop in this world.'
    # v3.67 WP367 (staging/v367_weapons/RESEARCH.md section 5): the block's last two reasons (MSG_V65 + 30, 31); words for the Options Layout session to confirm
    # v3.68 A368: the Options Layout session's words (its review of v3.67's, 2026-12-02); v3.67 'No pickup text for it yet.' / "Not before Room 302's pipe."
    ('OLW_WTW_NO_TEXT', 'D', 'No pickup message for it yet.'), ('OLW_WTW_PIPE', 'D', 'Not before the bathroom pipe.'),
    ('OLW_WTW_EILEEN', 'D', 'Only when you play Eileen.'),  # v3.105.0 EILEEN WPN: Eileen's five weapons on the Chances pages
    # v3.70 fix 2 (Modes audit D7 / D8): Frame Pacing's grey reason (the row is inert at 30 fps and with FrameMode 1; "Frame Rate" is the row's in-game
    # name) and Ghosts Appear's Any Time line while Cynthia's create wrapper is out (only Jasper and Richard come before they die)
    ('OLW_DISPLAY_FRAME_PACING_GREY', 'D', 'Needs a Frame Rate above 30 in true frames.'),
    ('OLW_ENEMYSPAWNS_GHOSTS_APPEAR_VD_ANY_TIME_NOCYN', 'D', 'Any Time: Jasper and Richard before they die.'),
    # v3.65 FIX3 E1: OLW_RZ_SEED_LINE removed (unused; the line is randomizer.inc's RZ_SEED_LINE_NG)
]
EXTRA += EXTRA365
# v3.66 PK366: Gameplay > About's line 2 (V365_LAYOUT.md L365-8; the user's QA testers)
EXTRA366 = [('OLW_ABOUT_TESTERS', 'D', 'Perfect End Strange, Lexzeyfer, Prime, EliParker28.')]
EXTRA += EXTRA366
# v3.70.1 P3 (staging/options_layout/v3701/WIDESCREEN_WORDS.md "At 4:3"): the grey reason of Display > Wide Screen's three rows
# (Cutscenes, Movies, Menus) on a screen no wider than 4:3 (replaces Cutscenes' old "4:3 is unchanged.")
EXTRA3701 = [('OLW_WIDESCREEN_GREY_43', 'D', 'Only for wide screens.')]
EXTRA += EXTRA3701
# v3.73 P3 / P4 (CONTRACT_P3P4.md 1.5): the three new pages' titles (look.inc draws "Parent > Page") and their Back lines
EXTRA373 = [('OLW_T_MORE_PACKS', 'T', 'More Packs'), ('OLW_T_PRESETS', 'T', 'Presets'), ('OLW_T_MORE_PRESETS', 'T', 'More Presets'),
            ('OLW_BACK_YOUR_CONTENT', 'D', 'Back to Custom Content.'), ('OLW_BACK_PRESETS', 'D', 'Back to Presets.'),
            ('OLW_DY_OFF_FOLDER', 'L', 'Off (folder)')]  # dynrows.inc: an underscore pack folder's value (MSG_V73 + DY_VFOLDER; kind L, not V: its line is the provider's, test/vlines_test.c; the value limit 13 is checked in dynrows.inc)
EXTRA += EXTRA373
# v3.78 CH378: the three Chances pages' titles (look.inc draws "Parent > Page"), their Back lines and Enemy Drops' grey reason
EXTRA378 = [('OLW_T_CHANCES', 'T', 'Chances'), ('OLW_T_WORLD_ITEMS', 'T', 'World Items'), ('OLW_T_ENEMY_SPAWNS', 'T', 'Enemy Spawns'), ('OLW_T_ITEM_DROPS', 'T', 'Item Drops'),
            ('OLW_BACK_CHANCES', 'D', 'Back to Chances.'),
            ('OLW_DROPS_COMMON_GREY', 'D', 'Never dies.')]
EXTRA += EXTRA378
# v3.80 L0: titles of the pages the v3.80 layout adds (look.inc draws "Parent > Page"): Chances > Item Rarity (id 23), Effects > Setup
# (id 20) and the 15 unused ids 22, 24 .. 37 (Back-only shells; no row opens them)
EXTRA380 = [('OLW_T_SETUP', 'T', 'Environment'), ('OLW_T_UNUSED', 'T', 'Unused')]
EXTRA += EXTRA380
# v3.80 E4: the fog rows' grey reason (Fog Density / Colour / Scatter while Fog is Off, dof.inc FogRowDesc) and Fog's line where the
# room's depth probe turned the fog off (GAPS_380 G10: 'Not available in this room.')
EXTRA380E4 = [('OLW_DOF_FOG_GREY', 'D', 'Needs Fog on.'), ('OLW_DOF_FOG_NA_ROOM', 'D', 'Not available in this room.'),
              ('OLW_DOF_FOG_CUSTOM', 'D', 'Only with Custom.')]  # v3.89 FB: Fog Style, Wisps, Ground Fog, Scatter under any other fog
EXTRA += EXTRA380E4
EXTRA391DARK = [('OLW_DARK_NOPOST', 'D', 'PostEffects=0 in SH4Refined.ini.'),
                ('OLW_DARK_FIRST', 'D', 'Turn Darkness on first.'),  # v3.91 LANT: the Lantern row's
            ('OLW_DOF_FOCUS_FIRST', 'D', 'Needs Depth of Field on.'),  # v3.100.0 FOCUS: Focus Radius' two grey reasons
            ('OLW_DOF_FOCUS_INIOFF', 'D', 'Off in the ini: DofRadius=0.')]  # v3.91 DROW: the Darkness row's grey reason
EXTRA += EXTRA391DARK
EXTRA393LENS = [('OLW_LENS_FIRST', 'D', 'Needs Lens Effect on.')]  # v3.93 LENS: Lens Strength's grey reason
EXTRA += EXTRA393LENS
# v3.83 FL (E1): Filter Strength's line while one of the six special filters is chosen (locked to Ultra, preview.inc PvFsDesc;
# replaces OLW_FS_FLOOR_HIGH's use, which stays listed)
EXTRA383FL = [('OLW_FS_LOCKED_ULTRA', 'D', 'Ultra: locked for this special filter.')]
EXTRA += EXTRA383FL
# v3.83 HB: Interface > Health Bars: the page's title (look.inc, page id 22) and the grey line of Opacity / Placement
EXTRA383HB = [('OLW_T_HEALTH_BARS', 'T', 'Health Bars'), ('OLW_HEALTHBARS_GREY', 'D', 'Needs Health Bars on.')]
EXTRA += EXTRA383HB
# v3.84 PAGE: Effects > Environment > Fog (page id 24): the page's title (look.inc draws "Parent > Page"); the grey line is OLW_DOF_FOG_GREY
EXTRA384 = [('OLW_T_FOG', 'T', 'Fog'), ('OLW_BACK_ENVIRONMENT', 'D', 'Back to Environment.')]
EXTRA += EXTRA384
# v3.84 MC: Controls > Camera > Steering > Mouse Sensitivity's grey line (camera.inc CmRowDesc)
EXTRA384MC = [('OLW_STEERING_MOUSE_GREY', 'D', 'Needs Mouse Camera on.')]
EXTRA += EXTRA384MC
# v3.84 OB: Gameplay > Enemies > Seen in Visions: its grey line (obscure.inc ObRevRowDesc while Obscure Victims is Off)
EXTRA384OB = [('OLW_ENEMIES_SEEN_IN_VISIONS_GREY', 'D', 'Needs Obscure Victims on.')]
EXTRA += EXTRA384OB
# v3.86 U6: Interface > HUD (page id 27) and HUD > Colours (28): the pages' titles (look.inc draws "Parent > Page"), Back to HUD and the
# grey line of the rows that need a HUD Style (hudset.inc)
EXTRA386U6 = [('OLW_T_HUD', 'T', 'HUD'), ('OLW_T_COLOURS', 'T', 'Colours'), ('OLW_BACK_HUD', 'D', 'Back to HUD.'),
              ('OLW_HUD_GREY_BAR', 'D', 'Needs Health Bar HD.'), ('OLW_HUD_GREY_STOCK', 'D', 'Only with HUD Style Stock.'),
              ('OLW_T_HD_PICTURES', 'T', 'HD Pictures'), ('OLW_HDPICTURES_GREY', 'D', 'These HD pictures are not installed.'),  # v4.8.0 HDPIC
              ('OLW_BACK_WIDE_SCREEN', 'D', 'Back to Wide Screen.'),  # v4.7.0 HDBAR
              ('OLW_HUDCOLOURS_BELT_GREY', 'D', 'Belt Colours is Stock.')]  # v3.91 LOOK: the two cursor rows
EXTRA += EXTRA386U6
# v3.97.0 OPTIONS: Player > Eileen's Back line (the folder's label and line are layout_data.py's row player / Eileen)
EXTRA397 = [('OLW_BACK_PLAYER', 'D', 'Back to Player.')]
EXTRA += EXTRA397
# v3.106.0 CHP: the lines of Item Drops, World Items and Enemy Spawns (chances.inc CnRowDesc) and the words of the window beside their rows
# (chpfill_sim.h; the window's small letters are capitals). %s of a chance is "7.35 %"
EXTRA3106 = [
    ('OLW_MFM_PRESET_D', 'D', 'Randomizer settings in one. Load Preset uses it.'),  # v3.107.0 MENU
    ('OLW_MFM_LOADS', 'D', 'Loads %.50s.'), ('OLW_MFM_BAD_FILE', 'D', "This file can't be read. See the log."),
    ('OLW_CHP_RATE_OFF', 'D', 'Drop Rate is Off.'), ('OLW_CHP_NEVER_DIES', 'D', 'Never dies.'),
    ('OLW_CHP_OWNED_W', 'D', "You own it: it won't appear."),
    # v3.119.0 APPLY: the sum of a page, a step past 100 %, the row Apply, the way out while something is not applied
    ('OLW_CHP_TOTAL_ALL', 'D', 'Total %s. Lower one to raise another.'), ('OLW_CHP_TOTAL_NEW', 'D', 'Total %s. Not applied yet: Apply uses it.'),
    ('OLW_CHP_TOTAL_KILL', 'D', 'Total %s: the other kills leave nothing.'), ('OLW_CHP_TOTAL_AVG', 'D', 'Total %s on average over the enemies.'),
    ('OLW_CHP_FULL', 'D', '100 % is the most. Lower another one first.'),
    ('OLW_CHP_OVER', 'D', 'Over 100 % in total: lower another item first.'), ('OLW_CHP_OVER_ENEMY', 'D', '%s would pass 100 %%: lower another item.'),
    ('OLW_CHP_SAME', 'D', 'Nothing to apply: no number was changed.'), ('OLW_CHP_NEED', 'D', 'Total %s: Apply needs 100 %%.'),
    ('OLW_CHP_APPLY_FULL', 'D', 'Uses these numbers. Back throws them away.'),
    ('OLW_CHP_APPLIED', 'D', 'Applied.'),
    ('OLW_CHP_BACK_UNDO', 'D', 'Not applied: leaving undoes your changes.'),
    ('OLW_CHP_LEAVE', 'D', 'Not applied: leave again to undo your changes.'), ('OLW_CHP_UNDONE', 'D', 'Chances: your changes were undone, not applied.'),
    ('OLW_CHP_HAND', 'D', '* = set by hand. Reset This Item undoes it.'),
    ('OLW_CHP_TOP_RATE', 'D', '%s is the most at Drop Rate %s.'), ('OLW_CHP_TOP', 'D', 'It cannot go higher.'),
    ('OLW_CHP_KEEP_1', 'D', '1 enemy keeps the chance you set.'), ('OLW_CHP_KEEP_N', 'D', '%d enemies keep the chance you set.'),
    ('OLW_CHP_CLASS_OVER', 'D', 'No room: an enemy would pass 100 %.'),
    ('OLW_CHP_NO_RESET', 'D', 'Already at its default.'),
    ('OLW_CHP_NAME_ASK', 'D', 'Type a name. Enter keeps it, Esc leaves it.'),  # renaming an own preset on the Save Preset row
    ('OLW_CHP_NAME_SAVED', 'D', 'Saved. Type a name: Enter keeps it, Esc skips it.'),
    ('OLW_CHP_RENAMED', 'D', 'It is now called %s.'), ('OLW_CHP_NOT_RENAMED', 'D', 'Not renamed: nothing changed. See the log.'),
    ('OLW_CHP_RESET_ASK', 'D', 'Press Enter again to reset this page.'), ('OLW_CHP_RESET_DONE', 'D', 'This page is back to its defaults.'),
    ('OLW_CHPW_HEAD_ENEMY', 'T', 'WHAT %s LEAVES'), ('OLW_CHPW_HEAD_KILL', 'T', 'WHAT A KILL LEAVES'),
    ('OLW_CHPW_HEAD_PICKUP', 'T', 'WHAT A PICKUP BECOMES'), ('OLW_CHPW_HEAD_SPAWN', 'T', 'WHAT AN ENEMY BECOMES'),
    ('OLW_CHPW_KILLS', 'T', '1 in %s kills'), ('OLW_CHPW_PICKUPS', 'T', '1 in %s pickups'), ('OLW_CHPW_ENEMIES', 'T', '1 in %s enemies'),
    ('OLW_CHPW_EVERY_KILL', 'T', 'Every kill'), ('OLW_CHPW_EVERY_PICKUP', 'T', 'Every pickup'), ('OLW_CHPW_EVERY_ENEMY', 'T', 'Every enemy'),
    ('OLW_CHPW_NEVER', 'T', 'Never'),
    ('OLW_CHPW_COMMON', 'T', 'COMMON'), ('OLW_CHPW_UNCOMMON', 'T', 'UNCOMMON'), ('OLW_CHPW_RARE', 'T', 'RARE'),
    ('OLW_CHPW_LEGENDARY', 'T', 'LEGENDARY'), ('OLW_CHPW_MYTHIC', 'T', 'MYTHIC'), ('OLW_CHPW_ANY_KILL', 'T', 'ANY KILL'),
    ('OLW_CHPW_NOTHING', 'T', 'NOTHING'), ('OLW_CHPW_HERS', 'T', "EILEEN'S"), ('OLW_CHPW_TOTAL', 'T', 'TOTAL'), ('OLW_CHPW_ALL_WEAPONS', 'T', 'ALL WEAPONS'),
    ('OLW_CHPW_MONSTERS', 'T', 'MONSTERS'), ('OLW_CHPW_VICTIMS', 'T', 'VICTIMS'), ('OLW_CHPW_STORY_GHOSTS', 'T', 'STORY GHOSTS'),
    ('OLW_CHPW_RATIO', 'T', 'MONSTERS : VICTIMS')]
EXTRA += EXTRA3106
# v3.112.0 TITLE: Interface > Title Menu when only one of its two parts is there (title.inc TtmRowDesc), and its grey line
EXTRA3112 = [('OLW_TITLEMENU_WORD_D', 'D', "Full: SH4 Refined's word under the logo."), ('OLW_TITLEMENU_NAME_D', 'D', 'Full: who you play, as a line of the menu.'),
             ('OLW_TITLEMENU_NO_NAME_D', 'D', 'Stock: no line with who you play.'), ('OLW_TITLEMENU_GREY', 'D', 'SH4 Refined adds nothing to the title now.')]
EXTRA3112 += [('OLW_LANTERN_FIRST', 'D', 'Turn the Lantern on first.')]  # v3.112.0 LSH: Lantern Shadows while Lantern is Off (fxrows.inc)
# v4.7.0 BARS: the lines of the three bars of Effects > Environment (fxrows.inc FxrBarLine): the number and ": " come before them, at most 8 characters
EXTRA470 = [('OLW_BAR_DARK_OFF', 'D', "the game's own light."), ('OLW_BAR_DARK_LOW', 'D', 'dimmer rooms; lamps stand out.'),
            ('OLW_BAR_DARK_MEDIUM', 'D', 'dark rooms with light round the lamps.'), ('OLW_BAR_DARK_HIGH', 'D', 'very dark away from lamps and windows.'),
            ('OLW_BAR_DARK_ULTRA', 'D', 'all but black away from a lamp or candle.'), ('OLW_BAR_DARK_PITCH', 'D', 'only your own light, like a candle.'),
            ('OLW_BAR_LANTERN_RANGE', 'D', 'how far it lights the ground around you.'), ('OLW_BAR_LANTERN_BRIGHT', 'D', 'how bright the flame is.'),
            ('OLW_BAR_LANTERN_FAR', 'D', 'a strong flame; its light goes further too.')]
EXTRA += EXTRA3112 + EXTRA470
# v3.117.0 REGEN: Eileen's Regen, its grey reasons (regen.inc RhWhy; both menus)
EXTRA += [('OLW_HERREGEN_HENRY', 'D', 'Only while you play Eileen'), ('OLW_HERREGEN_GREY', 'D', 'Not while Regeneration is on.')]
# v3.65 RZ365A: the weight rows (V365_LAYOUT.md L365-2 .. L365-4): a row of a section below is a weight row. Its OLK_WEIGHT arg
# (weights_sim.h WT_ARG_*) is the section's base + its place in the section, in the plan's order (= kWtItems / kWtEnemies'
# order: test\layout_sim_test.c checks every key against WtKey)
KIND_CHAR = {'value': 'v', 'bar': 'b', 'folder': 'f', 'combo': 'c', 'screen': 's', 'action': 'a', 'info': 'i',
             'dynamic': 'd'}  # v3.73: a dynamic row (layout_sim.h OLK_DYN; dynrows.inc fills its words)


def ident(s):
    if re.match(r'^-[0-9]', s):  # v3.62 HY362: a negative number ('-5') is MINUS_5, apart from '5' (no existing name changes)
        s = 'minus ' + s[1:]
    s = re.sub(r'[^A-Za-z0-9]+', '_', s).strip('_').upper()
    return s


def cstr(s):
    return '"' + s.replace('\\', '\\\\').replace('"', '\\"') + '"'


def fmt_len(s):
    # the longest a format can print: %d -> 4 digits (F12, a delay up to 120), %g -> 4 characters
    return len(s.replace('%d', '0000').replace('%g', '0000').replace('%%', '%'))


def main():
    defs, words, maps, seen = [], [], [], {}

    def add(name, kind, text, src):
        if name in seen:
            if seen[name] != text:
                raise SystemExit('two texts for %s: %r / %r' % (name, seen[name], text))
            return
        seen[name] = text
        defs.append((name, text, src))
        words.append((kind, name))

    for p in L.PAGES:
        pg = ident(p['id'])
        for r in p['rows']:
            if r['kind'] in ('back', 'exit'):
                continue
            rn = pg + '_' + ident(r['name'])
            tag = p['id'] in TAGGED and r['kind'] == 'value'
            add('OLW_%s_L' % rn, 'L', r['name'], '%s / %s' % (p['title'], r['name']))
            if r['desc']:
                add('OLW_%s_D' % rn, 'D', r['desc'], '%s / %s' % (p['title'], r['name']))
                if tag and TAG not in r['desc']:
                    add('OLW_%s_DT' % rn, 'D', r['desc'] + TAG, 'R1: %s / %s + the tag' % (p['title'], r['name']))
            mapped = []
            for v in r['values']:
                vi = ident(v['label'])
                if not vi:
                    continue
                if r['kind'] == 'value':
                    add('OLW_%s_V_%s' % (rn, vi), 'V', v['label'], '%s / %s' % (p['title'], r['name']))
                if v['desc']:
                    add('OLW_%s_VD_%s' % (rn, vi), 'D', v['desc'], '%s / %s / %s' % (p['title'], r['name'], v['label']))
                    if tag and TAG not in v['desc']:
                        add('OLW_%s_VDT_%s' % (rn, vi), 'D', v['desc'] + TAG, 'R1: %s / %s / %s + the tag' % (p['title'], r['name'], v['label']))
                if v['ini'] and v['ini'] != v['label']:
                    mapped.append((v['ini'], v['label']))
            if mapped:
                maps.append(('OLM_' + rn, '%s > %s' % (p['title'], r['name']), r['ini'], mapped))
    r4 = set(n for n, _, _ in EXTRA34)
    r365 = set(n for n, _, _ in EXTRA365)  # v3.65 RZ365A
    r366 = set(n for n, _, _ in EXTRA366)  # v3.66 PK366
    r3701 = set(n for n, _, _ in EXTRA3701)  # v3.70.1 P3
    for name, kind, text in EXTRA:
        add(name, kind, text, 'R4' if name in r4 else 'v3.65' if name in r365 else 'v3.66' if name in r366 else 'v3.70.1' if name in r3701 else 'R1')  # v3.54 OL34: its own texts say R4  # v3.66 PK366: + v3.66

    # v3.80 L0: no weight rows any more (the Item Types / Enemy Types / Supply Weights pages are gone): OL_PLAN_W_* and OL_PLAN_WROWS are not written

    bad = []
    for kind, name in words:
        n = fmt_len(seen[name])
        lim = MAX_EXC.get(name, MAX[kind])  # v3.59 TV359
        if n > lim:  # v3.59 TV359: was MAX[kind]
            bad.append('%s (%s) %d > %d: %s' % (name, kind, n, lim, seen[name]))
    for b in bad:
        print('LINT:', b)

    out = []
    out.append('// v3.53 OL1: GENERATED by tools\\gen_ol_words.py from staging\\options_layout\\tools\\layout_data.py (PLAN.md')
    out.append('// section 5, byte for byte) plus its EXTRA list (the R1 texts). Do not edit by hand: change the data, run it again.')
    out.append('// Limits (PLAN section 3): labels 18, values 13 (one at 14: Thermal Vision, v3.59), descriptions 52 (one line),')  # v3.59 TV359
    out.append('// titles 28; test\\ol_words_test.c checks them.')  # v3.59 TV359
    out.append('#ifndef OL_WORDS_H')
    out.append('#define OL_WORDS_H')
    out.append('')
    for name, text, src in defs:
        out.append('#define %-44s %s  /* %s */' % (name, cstr(text), src))
    out.append('')
    out.append('// every text with its kind (L label, V value, D description, T title, S a sentence added to a description)')
    out.append('#define OL_WORDS_LIST(X) \\')
    for kind, name in words:
        out.append("    X('%s', %s, %s) \\" % (kind, name, cstr(name)))
    out.append('')
    out.append('// the screen words that differ from the ini words (PLAN section 7): the row shows the screen word, the ini keeps its')
    out.append('// own; a value outside a map shows as it is written')
    out.append('enum {')
    for m in maps:
        out.append('    %s,  /* %s: %s */' % (m[0], m[1], m[2]))
    out.append('    OLM_N };')
    out.append('typedef struct { int map; const char *ini, *show; } OlMapEntry;')
    # v3.54 OL34: the plan's pages and rows (layout_data.py PAGES / TOP), for test\layout_sim_test.c (the row placement)
    out.append('// v3.54 OL34: the plan\'s pages (id, title, parent id; "" = a top page), its page cycle and every row but Back / Exit')
    out.append('// (page id, row name, kind: v value, b bar, f folder, c combo, s screen, a action, i info; v3.55 OL56: + the page id a')
    out.append('// folder opens, "" for the others), in the plan\'s order')
    out.append('#define OL_PLAN_PAGES(X) \\')
    for p in L.PAGES:
        out.append('    X(%s, %s, %s) \\' % (cstr(p['id']), cstr(p['title']), cstr(p['parent'] or '')))
    out.append('')
    out.append('#define OL_PLAN_TOP(X) \\')
    for t in L.TOP:
        out.append('    X(%s) \\' % cstr(t))
    out.append('')
    out.append('#define OL_PLAN_ROWS(X) \\')
    for p in L.PAGES:
        for r in p['rows']:
            if r['kind'] in ('back', 'exit'):
                continue
            out.append("    X(%s, %s, '%s', %s) \\" % (cstr(p['id']), cstr(r['name']), KIND_CHAR[r['kind']],
                                                    cstr(r['opens'] or '')))  # v3.55 OL56: + the page a folder opens
    out.append('')
    # v3.56 MN356: every value line of the plan by its row (USER_FEEDBACK_v355 issue 3: a value must never show the row's
    # line); src\vlines.inc answers these for a row whose own code still returns the row's line for that value
    out.append('// v3.56 MN356: the value lines by row (page id, row name, the row\'s line, the value\'s screen word, the value\'s line), for')
    out.append('// src\\vlines.inc (a value whose row code still answers the row\'s line gets its own) and test\\vlines_test.c')
    out.append('#define OL_PLAN_VLINES(X) \\')
    for p in L.PAGES:
        pg = ident(p['id'])
        for r in p['rows']:
            if r['kind'] != 'value' or not r['desc']:
                continue
            rn = pg + '_' + ident(r['name'])
            for v in r['values']:
                vi = ident(v['label'])
                if not vi or not v['desc']:
                    continue
                out.append('    X(%s, %s, OLW_%s_D, OLW_%s_V_%s, OLW_%s_VD_%s) \\' % (cstr(p['id']), cstr(r['name']), rn, rn, vi, rn, vi))
    out.append('')
    # v3.64 OL364: every named value, in the plan's order, of each value row where some values have a line and some do not
    # (OA1-8 dropped the colour lines that only repeated the value; numbers keep the row's line): src\vlines.inc keeps the
    # whole list, so a stock word is still matched by its place (Blood Colour's Red keeps "the game's own blood")
    out.append('// v3.64 OL364: the named values (page id, row name, the value\'s screen word, its line or 0) of the rows whose values')
    out.append('// have lines only in part, in the plan\'s order, for src\\vlines.inc (a stock word by its place) and test\\vlines_test.c')
    out.append('#define OL_PLAN_VALUES(X) \\')
    for p in L.PAGES:
        pg = ident(p['id'])
        for r in p['rows']:
            if r['kind'] != 'value' or not r['desc']:
                continue
            named = [v for v in r['values'] if ident(v['label'])]
            lined = [v for v in named if v['desc']]
            if not lined or len(lined) == len(named):
                continue
            rn = pg + '_' + ident(r['name'])
            for v in named:
                vi = ident(v['label'])
                out.append('    X(%s, %s, OLW_%s_V_%s, %s) \\' % (cstr(p['id']), cstr(r['name']), rn, vi,
                                                              'OLW_%s_VD_%s' % (rn, vi) if v['desc'] else '0'))
    out.append('')
    out.append('static const OlMapEntry kOlMap[] = {')
    for m in maps:
        for ini, show in m[3]:
            out.append('    { %s, %s, %s },' % (m[0], cstr(ini), cstr(show)))
    out.append('};')
    out.append('#define OL_MAP_N ((int)(sizeof kOlMap / sizeof kOlMap[0]))')
    out.append('static int OlSame(const char *a, const char *b)  // case-blind, as the ini reads (GetPrivateProfileString + _stricmp)')
    out.append('{')
    out.append('    for (; *a && *b; ++a, ++b) {')
    out.append("        const int x = *a >= 'a' && *a <= 'z' ? *a - 32 : *a, y = *b >= 'a' && *b <= 'z' ? *b - 32 : *b;")
    out.append('        if (x != y) return 0;')
    out.append('    }')
    out.append('    return *a == *b;')
    out.append('}')
    out.append('static const char *OlShow(int map, const char *ini)  // the word the row shows for an ini word')
    out.append('{')
    out.append('    int i;')
    out.append('    if (!ini) return ini;')
    out.append('    for (i = 0; i < OL_MAP_N; ++i)')
    out.append('        if (kOlMap[i].map == map && OlSame(kOlMap[i].ini, ini)) return kOlMap[i].show;')
    out.append('    return ini;')
    out.append('}')
    out.append('static const char *OlIni(int map, const char *show)  // the ini word a shown word stands for')
    out.append('{')
    out.append('    int i;')
    out.append('    if (!show) return show;')
    out.append('    for (i = 0; i < OL_MAP_N; ++i)')
    out.append('        if (kOlMap[i].map == map && OlSame(kOlMap[i].show, show)) return kOlMap[i].ini;')
    out.append('    return show;')
    out.append('}')
    out.append('')
    out.append('#endif')
    text = '\n'.join(out) + '\n'  # LF, as the other src files
    with open(OUT, 'w', encoding='ascii', newline='') as f:
        f.write(text)
    print('wrote %s: %d texts, %d maps (%d entries), lint %d' % (OUT, len(words), len(maps), sum(len(m[3]) for m in maps), len(bad)))
    return 1 if bad else 0


if __name__ == '__main__':
    sys.exit(main())
