# SH4 Refined

**Current version: v3.75.0 (new, not yet tested in game; the last tested version is v3.72.2)**

SH4 Refined is a fan-made enhancement mod for the PC version of **Silent Hill 4: The Room** sold by GOG. It is a
single `winmm.dll` that the game loads from its own folder, with its other files in one `SH4Refined\` folder beside it:
no loader and no changes to the game's exe or data files (an install script that copies it in comes with each
release). It runs the game in a proper window or borderless at any aspect ratio, raises the frame rate, adds
screen effects, softer shadows, an HD menu font, analog movement, many optional gameplay modifiers and a pickup
randomizer, all switched from new pages in the game's own Options menu and saved in `SH4Refined\SH4Refined.ini`. The
optional [dgVoodoo2](https://github.com/dege-diosg/dgVoodoo2) renderer by Dege is included as well.

**Download:** the ready-to-play zip of every version is on the
[Releases page](https://github.com/Gear2ndGandalf/sh4-refined/releases). From v3.66.0 the built `winmm.dll` is only
there (in the zip), not in this repository; build it yourself from `src\` if you like (see Build from source).

> Unofficial fan mod. Not affiliated with or endorsed by Konami or GOG. You need your own copy of the game;
> no other game files are included in this repository. Two pictures come from the game:
> `packaging\game\SH4Refined\preview\SH4Refined_preview_stock.dds` (the backdrop of the Effects pages) is the author's
> own screenshot of it, and the Wide Art pack `packaging\game\SH4Refined\widescreen\` (v3.66.0) holds 45 of the game's
> full-screen pictures (title, Options, the Map, memos and more), widened for wide screens.

## Features at a glance

**Display, window and frame rate**
- Windowed (resizable, snaps to standard sizes) or Borderless; choose the monitor; no freeze or minimise on Alt+Tab;
  the mouse is captured only while the game is in front.
- Aspect Ratio row: 4:3, 16:10, 16:9, 21:9 and 32:9 with a wider 3D view (Hor+); menus, text, HUD and movies stay 4:3
  in the middle, full-screen pictures get black sides.
- Frame Rate 30 or 60 (a true logic rate, with hundreds of timing fixes), or frame interpolation as an alternative mode.
- Separate first- and third-person field of view; Opening: skip the logos (and, with Fast, the long title intro).
- Renderer row (with the included dgVoodoo2): Direct3D 11, Direct3D 11 (16-bit), Direct3D 12 or Stock.
- Cut-scene View: No Bars, Black Bars or Full Width (fills the screen's width; the top and bottom are cut instead).

**Screen effects**
- Noise strength, type (Fine, Coarse, Film, VHS, Scan Roll, rain on the lens) and colour.
- Filters: CRT, Vivid, Sepia, Old Film, Night Vision, Thermal (living bodies glow), Spirit Vision (ghosts and their
  hauntings seen through walls), Vignette; live preview on the page.
- Depth of field, bloom (Low / Medium / High / Ultra), colour grading and an Otherworld lens; ten blood colours.

**Sound**
- Options > Sound: Mono, Stereo (a smooth pan law), Headphones or Surround (3D), the game's Music and Effects
  volumes, Stereo Width, the game's room reverb (off in the PC port, back on) and Night Mode.
- Background: Mute (the game's own) or Play (heard while another window is in front); an inaudible keep-awake signal
  so wireless headsets do not fall asleep while the game is quiet.

**Shadows**
- A Shadows page with soft shadow edges, shadow darkness and a split-view preview, for every real-time shadow the game
  draws (characters, enemies, ghosts, hauntings, figures in cut-scenes); Darkness also on the Tremers' wall shadows.

**Menus and fonts**
- A themed Options menu: six pages (Display, Controls, Interface, Sound, Effects, Gameplay) with a page strip you can
  click, folders marked in blue, rows that depend on a switch greyed while it is off, a short name and a one-line
  description for every row; the game's own rows sit on the same pages.
- HD menu font: EB Garamond, Cormorant Garamond or Crimson Text (or the game's own); a new install starts with EB
  Garamond.
- Subtitle Style: size, colour, edge, box and animated effects (typewriter, fade, wave, glitch, blood drip, embers ...).
- Button Config shows readable pad names and Xbox / PlayStation / Nintendo button glyphs.

**Controls**
- **Omni-Directional Movement**: the left stick walks at any angle, and a lighter push walks slower (Off = the game's
  own 8 directions); in Room 302 the right stick turns the first-person view smoothly (analog). On for a new install.
- Vibration strength (Off / Low / Medium / High).
- Button Config changes work at once, and the menus can never lose their buttons (Up, Down, Left, Right, Enter and
  Cancel always keep a pad button and a key).
- The Map shows your pad's own button prompts, and Map Shortcut opens the Scrap Book from the Map and back.

**Gameplay options** (all Off by default; a new install starts with the Curse Meter On)
- Player: Movement Speed, Medallion Durability, Regeneration, Ammo Saver, Dark Pact, Grab Breaker, Quick Charge,
  Life Steal, Curse Meter.
- Enemies: Enemies Return (Off / By Room / By World), One-Hit Kill, Enemy Copies, Enemies Follow (Monsters, Victims or both; followers stay with you across a
  save and load), Enemy Pursuit (enemies can lose track of you), Fade In (monsters and ghosts fade in, arriving
  ghosts through a blood-red portal), Enemy Health Bars, Supply Drops, Revive Enemies.
- Special: Death Presence (a draining fog around you), After Shock (electric after-images), Echo Doubles (shadow
  copies that fight with you), Ghost Teleport (hold the chord to keep warping; through walls onto floor you could
  walk to, or behind the enemy you face; never past a cut-scene trigger).
- Also on the Gameplay page: No Clip, Extended Toolbelt (20 items on two pages), Stackable Items.

**Randomizer**
- Item and weapon pickups: Shuffle or Random, Keep Specials, Room 302 in or out, new items each visit, a seed you can
  replay.
- Enemies: each enemy rolls its own type from this world's or all worlds' monsters and victims' ghosts; story,
  boss, wheelchair and wall-monster spawns never change. Spawn Site: enemies start somewhere else in their room.
- Specials (Candles, Medallions, Swords) and Room 302 Items (Off / Shuffle / Random); Reroll By Room or By World.
- Eileen's outfit (the companion, room by room) and victim ghosts' starting spots.
- Nothing randomized is written into your saves.

**Quality of life**
- Quick Save (F5) / Quick Load (F9), kept after a restart; Save Banks (up to 99 banks of save slots).
- Saves are titled after the world they were made in.
- A pause Extra Menu: item box, save, load, quick save / load, Eileen's outfit and camera settings
  (including an over-the-shoulder camera).
- Item Shine on items and memos lying in the worlds.
- Fixes: a controller-connect crash in GOG's input layer; GOG's display wrapper drawn sharp at every size.

**Files and logs**
- Everything SH4 Refined keeps is in one `SH4Refined\` folder in the game folder (see "Where is my ini / log?").
- `SH4Refined\SH4Refined.log` (and `SH4Refined.prev.log` for the run before) says what was applied and why, with a
  performance summary every few minutes.
- Gameplay > About shows the version and thanks the QA testers.

Every option, its ini key and its limits are described in [docs/FULL_README.md](docs/FULL_README.md).

## Requirements

- **Silent Hill 4: The Room, GOG version** (GOG v7, December 2025 build): `SILENT HILL 4.exe` with
  md5 `15a85581eca3d0664089c440b0acada1`. Other versions are not supported; the mod checks the game's bytes before it
  changes anything and leaves a feature off when they differ.
- Windows 10 or 11. The dgVoodoo2 renderer needs a Direct3D 11 graphics card; leave it out on Steam Deck / Linux.
- Optional: the author's **Playable Eileen** mod (a separate `dsound.dll` plugin). SH4 Refined works with or without
  it; Playable Eileen v1.24.0 or later follows Omni-Directional Movement, and v1.26.1 or later reads the settings from
  `SH4Refined\SH4Refined.ini` (older versions read the game folder's old copy, which is no longer updated).

## Install

1. Close the game.
2. Download `SH4Refined-v<version>.zip` from the [Releases page](https://github.com/Gear2ndGandalf/sh4-refined/releases)
   and unpack the whole zip anywhere (keep its folders together).
3. Double-click `Install-SH4Refined.cmd`. It finds the game, checks every file, backs up anything it replaces (to
   `SH4Refined\original\` in the game folder) and copies SH4 Refined in. In a command prompt:
   `Install-SH4Refined.cmd -WhatIf` shows what it would do and changes nothing; `-NoRenderer` leaves out the optional
   dgVoodoo2 renderer.
4. Start the game. The new rows and pages are in the game's Options (six pages: Display to Gameplay).

By hand instead: copy everything inside the zip's `Game folder files\` into your Silent Hill 4 folder (the one that
holds `SILENT HILL 4.exe`). For the renderer, also copy `d3d9.dll` from `Optional - Renderer (dgVoodoo2)\`, and its
`dgVoodoo.conf` only if the game folder has none yet. To update, unpack the new zip and run its
`Install-SH4Refined.cmd` again: your settings, logs and saves stay. Details and the file list:
[docs/INSTALL.md](docs/INSTALL.md).

In this repository the player files are in [`packaging\game\`](packaging/game) (the renderer's in
[`packaging\renderer\`](packaging/renderer)); up to v3.65.0 they were in `Install\` (the old tags still have it).
`winmm.dll` itself is not in the repository from v3.66.0: the built dll is on the Releases page.

## Adding your own content

(v3.68.0) Put your own pictures (any menu or memo), textures and fonts in `SH4Refined\custom\` in the game folder; the installer
creates it, empty. What you put there always wins over SH4 Refined's own files and the game's, and updates never touch it
(an uninstall asks first). SH4 Refined only reads that folder. Options > Gameplay > Your Content switches all of it off and
on. Packs are other folders inside it (a folder starting with `_` is off; `load_order.txt` sets which pack wins), and the
hidden `[Custom] Dump=1` writes the pictures you open, with a template to paint on, to `SH4Refined\custom_dump\`. The
how-to is the zip's `SH4Refined\custom_example\README.txt` (with `load_order_example.txt`).

(v3.69.0) Your own data cheats go in `SH4Refined\custom\cheats\cheats.ini` (or a pack's `cheats\cheats.ini`). A cheat runs only when
Your Content and **Gameplay > Your Content > Your Cheats** are both On (Your Cheats is Off by default: a cheat can give an advantage,
and a wrong one can corrupt a save). The format is in [docs/FULL_README.md](docs/FULL_README.md#history).

(v3.74.0) The page is now **Options > Gameplay > Custom Content**, and one pack is active at a time: **Packs** chooses it (or
Off), **Cheats** switches the active pack's cheats On or Off. Only the active pack loads; a pack may also carry Options
settings (`settings.ini`). Until you choose a pack once, your loose files in `custom\` keep loading as before. The bundled
SH4 Content Manager builds packs from your pictures, textures, fonts, cheats and settings. The two paragraphs above describe
v3.68.0 to v3.73.0.

## Where is my ini / log?

From v3.66.0 SH4 Refined keeps its own files in `SH4Refined\` in the game folder:

- Settings: `SH4Refined\SH4Refined.ini`. Log: `SH4Refined\SH4Refined.log` (older logs in `SH4Refined\logs\`).
- Your F7 preview pictures: `SH4Refined\preview\`. Your saves stay in `save\`.
- Coming from v3.65.0 or older: the first start copies your old `SH4Refined.ini` from the game folder into
  `SH4Refined\` once and moves your logs and F7 pictures there (nothing is deleted). The old ini is kept but no longer
  read: edit the one in `SH4Refined\`.

## Uninstall

Close the game and run `Install-SH4Refined.cmd -Uninstall` from the unpacked zip (`-Uninstall -WhatIf` first shows
what it would do). It removes the files it installed, puts back any file it replaced (another mod's `winmm.dll` or
`d3d9.dll`), asks before removing your settings and logs, and never touches `save\`. By hand: delete `winmm.dll` (and
`d3d9.dll` / `dgVoodoo.conf` if you installed the renderer), copy back what `SH4Refined\original\` holds, and only
then delete the `SH4Refined` folder. See [docs/INSTALL.md](docs/INSTALL.md).

## Build from source

Visual Studio 2022 with the C++ desktop tools (x86) is enough; no other libraries.

```
build.cmd [outdir]            -> out\winmm.dll (x86, static CRT)
test\build_<name>_test.cmd    -> builds and runs one native test (about 40 of them)
```

Some tests and tools read your own copy of the game exe (for example `test\build_rando_test.cmd <path to exe>`); the
inventory test needs `test\inventory_rdata.h`, which `python -I tools\inv337_gen.py --exe <your exe>` writes. The
Python tools need Python 3 (some previews use NumPy, Pillow and SciPy). Build notes: [docs/FULL_README.md](docs/FULL_README.md#build).
The released dll of each version is on the Releases page (its md5 is in the zip's `README.txt` and in
`packaging\payload.manifest.csv`).

## Versions

The current version is named at the top of this page. A short list of every release is in
[CHANGELOG.md](CHANGELOG.md); every release, newest changes included, is described in the history of
[docs/FULL_README.md](docs/FULL_README.md#history). v3.75.0: A round of fixes after a full audit of v3.74.0: the Randomizer keeps your seed over a load and rolls more enemies, a number of crashes and hangs are closed, the settings file is read more kindly, data cheats are held to the game's own memory, and the words in the README, the ini file and the Options menu match what the game does. v3.74.0: the Custom Content page with one active pack (Packs, a Cheats folder, pack settings in place of presets), Voice Volume fixed for the voice lines that ignored it and drawn as a bar, the Focus Radius for the depth of field with a far camera (on by default), and a live-preview fix for textures shared by several maps. v3.73.0: a Voice Volume row on the Sound page (Henry's and Eileen's voices in play), "Take it?" pickup texts for the Pistol and the Torch, an On / Off row for each of your content packs with Reload Now (kept in `custom\load_order.txt`), and Presets (load, undo and save a set of settings). v3.72.2: the Wall Boss room's walls without depth get their own depth for the depth of field (no hard line at the top of the drapes, in either camera), and a room counts as open air only with real distance in view; not yet play-tested. v3.72.1: the Wall Boss room's depth-less walls take one depth for the whole room; play-tested: a hard line stayed. v3.72.0: custom content no longer stops the game from starting (0xc0000142 in v3.70.0 to v3.71.0), the Wall Boss fight can no longer be skipped at 60+ fps (a skipped save is repaired), no hard depth-of-field line over the Wall Boss room's drapes, a start-up that survives its own faults (error 0xc0000142) with a troubleshooting list, custom content with non-English names, Frame Pacing no longer always grey, tab slides and preview fades in Options, SH4 Content Manager 0.5.0 (preview) with a Game start check and picture size fixes; not yet play-tested. v3.71.0: depth of field fades in instead of starting on a hard line (hidden `DofFeather`), Effects > Depth of Field becomes In Play and In Cutscenes rows (the words may change), big live-preview textures no longer hitch, a controller check in the log, SH4 Texture Studio 1.19.1 and SH4 Content Manager 0.3.2 (preview) with Getting started guides in the package; not yet play-tested. v3.70.1: Room 302's haunting tasks and Jasper's step sound run at the right speed at 60+ fps, a wider sharp band for depth of field at far focus, Display > Wide Screen reworked (Cutscenes Original / Zoom / Full Width, Menus Full Width), the installer keeps a newer installed Texture Studio or Content Manager (`-ReplaceTools` forces the package's), a faster Test Live Preview; not yet play-tested. v3.70.0: SH4 Texture Studio 1.18.2 and SH4 Content Manager 0.2.1 (preview builds) now ship inside the package and install with it; a live texture preview for Texture Studio (`[Textures] Poke`, with `SH4Refined\tools\Test Live Preview.cmd` to check it); handshake files for the tools in `SH4Refined\logs\`; Ghosts Appear (Story / Any Time) on the Story Ghosts page; Display > Frame Pacing (Off / Even); a fix for the 0.4 second freeze when a controller is plugged in or switched off; not yet play-tested. v3.69.1: a crash fix (with HD textures, changing the resolution or display mode, or alt-tabbing, could crash the game on the next draw of a weapon model) and a new stock picture for the Effects preview; not yet play-tested. v3.69.0: fixes from a play test (the first subtitle letter's outline, no black bars in Room 302's hole scenes at No Bars / Full Width, the ghost scenes' timing at 180 fps, the order effects are drawn in, a GPU step in the frame-rate guard, ambient props that flashed once per loop at 60+ fps); a new Movies row (Original, Zoom, Full Width) in the new Display > Wide Screen folder together with Cut-scene View and Menu Sides; Weapon Limits (Safe / Off, for testing: Off may crash) on the Item Types and Supply Weights pages; and Your Cheats (Off by default): cheats you write yourself in `SH4Refined\custom\cheats\cheats.ini`, with Gameplay > Your Content now a folder; not yet play-tested. v3.68.0: every weight row (Item Types, Enemy Types and Supply Weights) now moves by 0.1 % a tap, and holding Left / Right speeds up (0.1 % steps, then 1 %, then 5 %), so the small shipped shares can be set exactly; your own content in `SH4Refined\custom\` always wins over Refined's files and the game's and survives updates (pictures for any menu or memo, textures, fonts, packs, and a dump to start from; the how-to is in `SH4Refined\custom_example\README.txt`; see "Adding your own content" below); two new Gameplay rows, Your Content (switches all of it off and on) and Log Detail; three grey reasons reworded; not yet play-tested. v3.67.0: more weapons in Gameplay > Items > Supply Weights and the randomizer's Item Types: Richard's Revolver, the Rusty Axe, the Pickaxe of Despair and the Chainsaw now drop when you give them a share and can land at any item spot (with the game's own pickup text for each); the Spade drops in the rooms that load its model; the Steel Pipe never drops before you have taken the pipe in Room 302's bathroom; the grey rows now say why in plain words; the Pistol and Torch, and Item Types placement of the Spade, Steel Pipe, Cutter Knife and Stun Gun, come later; not yet play-tested. v3.66.0: at 60 fps and above you no longer walk through
companion Eileen, and she can be pushed again as at 30; a new Cut-scene View, Full Width (the picture fills the
screen's width, the top and bottom are cut instead); Room 302's story looks out of the window without black bars on
wide screens; the first peephole scenes framed like every other cut-scene; the memory flashes fill the picture; Water
Prison peepholes keep their round hole on wide screens; Quick Save / Quick Load no longer refused after a Yes / No
message; Bloom no longer whitens bright skies; Wide Art for 45 pictures (now with the Map, the Scrap Book tray and the
key and code pads), the scene shown beside see-through memo pages, no black flash when Options reopens; Button Config
changes work at once and the menus always keep their buttons; the Map shows your pad's button prompts and opens the
Scrap Book (Controls > Map Shortcut); all of SH4 Refined's files in one `SH4Refined\` folder (your ini is copied
there once); Gameplay > About with the version and the QA testers; a new install starts with Analog Movement, the
Curse Meter and the EB Garamond menu font on; a new installer (`Install-SH4Refined.cmd`, with `-WhatIf` and
`-Uninstall`) in the release zip; not yet play-tested. v3.65.0 rebuilds the Randomizer around weights:
Item Types (34 items, every golf club its own weight), Enemy Types (21 enemies incl. the tough variants, each victim
ghost and, with guards, the story ghosts and Walter), Supply Weights for Supply Drops (weapons can drop too), Items
Off / Same World / All Worlds, Include Room, Reroll Off / By World / By Room (By World / Room redraw the weights around
yours; 0 % stays 0 %), Roll Now and a fresh seed every New Game (kept with each save), One Weapon Mode; two new
options: Unbreakable (the Wine Bottle and golf clubs never break) and Discard Broken (using a broken club asks "It's
broken. Discard?"); the title, Options and item box Wide Art are redrawn; not yet play-tested. v3.64.0 answers the
v3.63.3 play test and the
queued reports: ghosts pinned with the Sword come back pinned after a Quick Load; with Randomizer > Enemies on, the
story ghosts' copies get random types; Depth of Field set to Cut-scenes never blurs the Options preview; the Options
pages are reworded and regrouped (a Spirit Key folder under Powers, both FOV rows on Controls, Menu Sides); with Menu
Sides set to Black, the sliding Options pages stay inside 4:3; Sniffer Dogs no longer spin at 120 / 180 fps and
bark at the same rate at any frame rate; the over-the-shoulder camera passes the Water Prison's invisible outdoor
edge; two more Wide Art pictures; not yet play-tested. v3.63.3 answers the v3.63.2 play test: Room 302's
window no longer shows past the edge of the street at the pan's ends on wide screens; the HUD Width row is hidden
(the HUD stays in the 4:3 middle); the Room 302 radio plays to its end at 60 fps and above; a crash in the Water
Prison is fixed (a ghost the Randomizer rolled could walk into the next room without its model); the Randomizer's
"Specials" row is now "Special Items"; the save screen's and item box's Wide Art are redrawn; not yet play-tested.
v3.63.2 makes Lock-On Walk smooth when you play as
Henry at 60 fps and above (it slowed his step twice on some frames and not on others); not yet play-tested. v3.63.1
fixes two things in v3.63.0: the Wide Art now
really shows beside the menu pictures (v3.63.0 looked for each picture in the wrong place and always drew black), and
a thin light line along the bottom of the title / Options backdrop and the Load Game picture is gone; not yet
play-tested. v3.63.0 answers the v3.62 play test: bodies no
longer sink into the floor in No Bars cut-scenes and the escalator scene is fixed (the No Bars lens shift now reaches
rooms, props and shadows too); Henry's Room 302 body no longer flickers while he walks; the menus' sides are black or
Wide Art (Display > Wide Sides; the art ships for 38 pictures); Room 302's window gets Stretch Panes;
a new Interface > HUD Width row (4:3 / 16:9 / Full); a fix for things popping in at the screen's edges; not yet
play-tested. v3.62.0 answers the v3.61 play test: Henry's own
first-person body in Room 302 (with Playable Eileen 1.26 or later, or without Playable Eileen); soft "ambient" sides
instead of black for ultrawide cut-scenes and for every full-screen menu (Display > Wide Sides); Room 302's window
with its full pan at every shape; the pause picture never stretched; the Monitor row following monitors plugged in
or out; clean cut-scene camera cuts and steady stairs for Henry at 60 to 180 fps; drawn shadows in the Effects
preview; heat prints through see-through models and paused in menus; enemy bars hidden behind your character; new
Spirit Vision looks for the Saint Medallion and the Holy Candle; a Spirit Vision key (G, or both strafe buttons)
with Duration and Cooldown; followers that face you at doors and an unstick for wandering enemies; pinned ghost
copies kept across rooms, worlds and saves; random types for story ghosts' copies; play-tested 2026-11-29: most items
passed (sunk feet in cut-scenes, the escalator, Henry's Room 302 body flicker and Wide Sides on the Options page
failed: fixed in v3.63.0). v3.61.0
answers the v3.60 play test: a fix for a
crash on a Quick Load with followers; widescreen cut-scenes that show the game's own picture between its black bars
as large as the screen allows, with no bars and nothing beside the 4:3 frame (Display > Cut-scene View); Room 302's
window look-out at full width; a controller plugged in while the game runs works at once; the Background mute that
follows a headset switched off and on, and a faster device follow; Lock-On Walk while attacking that no longer stops
after a swing into a wall; no stutter at cut-scene camera cuts and steady stairs for Henry at 60 fps and up; faster
Typewriter subtitles; heat prints shaped like the feet, paws and hands that made them; no heat flash at the unpause;
a new shipped Effects preview picture, its ghost hidden under Thermal Vision and its depth of field on the background;
Depth of Field that checks the graphics card's read-back first (it was never drawn on some cards); Ghost Teleport
down from a railing or ledge; a filled Spirit Vision portal and victims' aura; downed ghosts that follow get up after
20 s; not yet play-tested. v3.60.0 answers the v3.59 play test: the game's sound
follows a new sound device (a headset switched off or on) and a Sound > Audio Device row, F7 makes your own Effects
preview picture (hold F7 2 s for the shipped one), no filter on the Game Over screen, the special filters never below
High, Item Shine behind see-through models, longer heat trails with each monster's own prints, steady heat while
paused, the final boss's cold ropes and its soul fire, taller and creepier enemy bars with a look per special filter,
a remade Spirit Vision portal, Ghost Teleport onto stairs, walking while attacking with Lock-On Walk, followers that
keep their places through a Quick Load and a door chase by distance; fixes for a crash with Sword-pinned ghosts and
for a crash when a monitor is unplugged on the Load screen; not yet play-tested. v3.59.0 answers the v3.58 play test: the game no
longer crashes when its sound device goes away (a stock bug), F7 also saves the Thermal and Spirit Vision layers for
the Effects pages, Depth of Field Ultra (Medium and High weaker; never over Spirit Vision), Thermal Vision with no heat
through walls and footprints by character, health and revive bars themed for every special filter, bars above tall
enemies, Walter's bars while he is down, Sword-pinned victims that stay, followers kept through Quick Load, a portal
that stands on the floor (spirit-blue under Spirit Vision), Ghost Teleport up and down stairs, cut-scenes and Room
302's window views at the gameplay frame rate, no analog control loss after camera changes, and Lock-On Walk; not
yet play-tested. v3.58.0 answers the v3.56 / v3.57 play test: an
Effects > Preview row (Off / Stock / Live; the stock picture is the author's screenshot), Filter Strength Low to Ultra,
a Depth of Field > folder, value arrows that stay in place, Reveal Method (was Fade In) with a bigger portal and
clinging tar strands, a clean Ghost Teleport fade (under Thermal and Spirit Vision too), Shadows Off obeyed by the
preview and Echo Doubles, Walter's bar while he is down, no health bars before an enemy appears, randomized victims
that chase you again, the randomizer's Reroll keeping the dead dead and copies of other kinds with Extra Enemies, Music
and Effects Volume 0 really silent, and a Background Mute that mutes the whole game in Windows while it is behind;
play-tested 2026-11-27 (passed; the game can crash when its sound device is switched off, being fixed next). v3.57.0 rewords the Options menu after a review of
every row (clearer descriptions; Turn or Strafe, Reroll, Quick Charge x1.5 / x2 / x3; no setting changes); play-tested
2026-11-27. v3.56.0 answers the v3.55 play test: folder rows open
with one click, every value has its own description, the Effects preview shows Thermal and Spirit Vision (and draws its
own scene from the title menu), the final boss room's device turns at the right speed at every frame rate, a guard
steps the frame rate down when the PC cannot hold it, Enemies Return By Room / By World, the randomizer's Specials,
Room 302 Items, Enemies, Spawn Site and Reroll rows, After Shock fainter in front of the over-the-shoulder camera, and
the sound Background row. It was play-tested 2026-11-27 with v3.57.0: it passed, with a few changes requested
(the Effects preview, the randomizer's Reroll with Enemies Return, a few slow seconds with several powers at 180 fps).
v3.55.0 (with v3.53.0 and v3.54.0, which were not
released on their own) reorganises the whole Options menu into six themed pages, the game's own rows included, with
shorter names and descriptions, folders, greyed rows and a clickable page strip; no setting or save changes. It has
passed its play test (2026-11-26). v3.52.0 adds the sound options, Bloom levels, Depth of
Field with a close camera, a stronger Otherworld Lens, health bars only for enemies really in the room, Ghost Teleport
landings that never end inside a wall, Quick Load from the pause and ghosts that really give up on Forgetful; its play
test passed (2026-11-26). v3.51.0 makes Enemy Pursuit work inside a room
(monsters and victims' ghosts give up and go back to their routine), gives Fade In's arriving ghosts the game's own tar
portal (it slows them for a moment), randomizes the first Sniffer Dogs once their scene has played, keeps Ghost
Teleport from warping behind an enemy on the other side of a wall, and keeps the level music paused in the Extra Menu's
Load / Save / Storage Chest lists; its play test passed (2026-11-26). v3.50.0 adds Ghost Teleport through walls and behind
the enemy you face, a working monster randomizer in saved games (plus All Worlds), the outfit per room, ghost spots you
can see, Fade In, followers across saves, Enemy Pursuit and a Room 302 page (live once Playable Eileen v1.25.0 hands it
over); its play test passed everything but Enemy Pursuit (enemies still chase you inside a room). v3.49.0 was partly play-tested (its save list,
teleport, crash fix, Victims, Room 302 look and Tremer shadows passed). To stay on the fully tested v3.48.0, take the
repository as of the commit "SH4 Refined v3.48.0" (the Install folder there).

## Credits

SH4 Refined is by Gear2ndGandalf, built with Claude Code (Anthropic) and reviewed with OpenAI Codex. With thanks to
Konami and Team Silent for the game, GOG for the PC release, Dege for dgVoodoo2, ThirteenAG (WidescreenFixesPack),
vallfrr (sh4vita, the idea behind the frame interpolation), Kenney (Input Prompts), the authors of EB Garamond,
Cormorant Garamond and Crimson Text, and the SH4 decompilation project. Thank you to the QA testers: Perfect End
Strange, Lexzeyfer, Prime and EliParker28. The full list: [CREDITS.md](CREDITS.md);
licences of included third-party files: [THIRD-PARTY-NOTICES.txt](THIRD-PARTY-NOTICES.txt).

## Licence

SH4 Refined's own code and files: [MIT](LICENSE). Third-party files keep their own licences
([THIRD-PARTY-NOTICES.txt](THIRD-PARTY-NOTICES.txt)). Silent Hill is a trademark of Konami; no game assets are included except the two pictures named at the top
of this page.
