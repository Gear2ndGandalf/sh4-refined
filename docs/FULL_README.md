# SH4 Refined (formerly SH4 Window Mod; winmm.dll) for Silent Hill 4: The Room (GOG)

> **About this document.** This is SH4 Refined's complete feature, settings and development history file, as
> kept while the mod was built (v4.9.0). The short overview is the repository's [README](../README.md); install
> steps are in [INSTALL.md](INSTALL.md). Some terms come from the development notes:
> - "the user" is the mod's author and play tester; "main rig" / "laptop rig" are the author's two PCs;
>   "Session N", "worker", "merge agent" and "Codex: n inspections" are AI-assisted development and review rounds
>   (built with Claude Code, reviewed with OpenAI Codex).
> - Paths under `staging/`, `research/`, `history/`, `re_kit/`, `Notes/`, `Mod Backups/` and "KB nnn" (knowledge-base
>   sections) point to the author's working notes and backups, which are not part of this repository.
>   `SH4WindowMod.ini` / `.log` are the file names up to v2.1 (v2.1.1 renamed them to `SH4Refined.ini` / `.log` and
>   moves old files on the first start).
> - **Since v3.66** SH4 Refined keeps its own files in the game's `SH4Refined\` folder: `SH4Refined.ini`,
>   `SH4Refined.log`, `logs\`, `preview\`, `fonts\`, `dgVoodoo\` (was `dgVoodoo_variants\`), `widescreen\`. Older
>   text below that says "next to the game" or names the root `fonts\` / `dgVoodoo_variants\` describes v3.65 and
>   before; the first v3.66 start copies a root `SH4Refined.ini` there once (the old one is kept, unused).
> - "SH4 Graphics Plus" was the author's separate graphics project; its dgVoodoo2 files were merged into SH4 Refined
>   and ship in this repository's `packaging\` folder (`renderer\d3d9.dll`, `renderer\dgVoodoo.conf`,
>   `game\SH4Refined\dgVoodoo\`).
> - md5 values in the history identify the author's builds; this source, built with Visual Studio 2022, gives the
>   v4.9.0 dll except for its time stamps.

Renamed 2026-11-04 (v2.1) at the user's request. v2.1.1 renames the files next to the game: SH4Refined.ini,
SH4Refined.log (+ .prev.log); `src/file_names.inc` moves SH4WindowMod.ini / .log on the first start (tests:
`test/test_names.c`, 24 checks). Unchanged: winmm.dll, the `SH4WM_*` exports (Playable Eileen imports them), the
process mutex `Local\SH4WindowMod.<pid>` and the `refined_mod` folder.

**Current version: v4.9.0 (new, not yet tested in game; the last tested version is v4.6.0).** Separate downloads (Base, Tools, Playable Eileen, HD Textures) and an installer that puts in, updates and takes out each part by itself; see "Details for v4.9.0" below. v4.8.0: The maps, the memos, the menu backgrounds and the item pictures in HD, painted anew; Low Mist stays on its own floor; Playable Eileen 1.67.0; see "Details for v4.8.0" below. v4.7.0: Floors that stay with See Through Walls; bars for Darkness and the Lantern; the health bar in HD with charge effects; see "Details for v4.7.0" below. v4.6.0: Paint that stays where you paint it (SH4 Texture Studio 1.27.0); see "Details for v4.6.0" below. v4.5.0: Paint on the building in the Forest; the curse ring after a switch to Eileen; see "Details for v4.5.0" below. v4.4.0: Painted spots on loose things; see "Details for v4.4.0" below. v4.3.0: The menus in seven languages; see "Details for v4.3.0" below. v4.2.0: Cyrillic letters in the menus; see "Details for v4.2.0" below. v4.1.0: Painted spots: paint on one single place of a wall; see "Details for v4.1.0" below. v4.0.0: Playable Eileen is part of SH4 Refined; see "Details for v4.0.0" below. v3.123.0: the installer has a window; the outfit row follows your companion; Low Mist ends softly over the dark; see "Details for v3.123.0" below. v3.122.0: story ghosts for your own packs at any time, and Andrew as the tenth; shadows start as dark as in the game; see "Details for v3.122.0" below. v3.121.0: the ghosts of Cynthia, Jasper and Richard for your own packs; see "Details for v3.121.0" below. v3.120.0: ghosts of six victims for your own packs, shadows up to 150 %, a shadow for the submachine gun; see "Details for v3.120.0" below. v3.119.0: sound that answers at once, Chances pages with Apply, a picture behind the Effects pages that stays visible; see "Details for v3.119.0" below. v3.118.0: Paint this: from the editor in the game to SH4 Texture Studio; see "Details for v3.118.0" below. v3.117.0: Several mods at once; see "Details for v3.117.0" below. v3.116.0: A quick flick of a stick works at once; see "Details for v3.116.0" below. v3.115.0: Four more kinds of enemies in the editor, Playable Eileen's settings without the floating menu; see "Details for v3.115.0" below. v3.114.0: The editor inside the game finished, and a crash of the original game mended; see "Details for v3.114.0" below. v3.113.0: New enemies and pickups in the editor inside the game; see "Details for v3.113.0" below. v3.112.0: A row for the title menu, no hand in the peephole, Lantern Shadows; see "Details for v3.112.0" below. v3.111.0: An editor inside the game; see "Details for v3.111.0" below. v3.110.0: Packs may change enemies, pickups and doors; see "Details for v3.110.0" below. v3.109.0: Low Mist and See Through Walls mended, Options tidied; see "Details for v3.109.0" below. v3.108.0: the row Companion for Playable Eileen v1.55.0 or later; see "Details for v3.108.0" below. v3.107.0: the randomizer's presets in the floating menu; see "Details for v3.107.0" below. v3.106.0: New Chances pages with pictures and pie charts, Random Music repaired, Random Sounds; see "Details for v3.106.0" below. v3.105.0: Eileen's own weapons in the item randomizer, and content packs can move things in the rooms; see "Details for v3.105.0" below. v3.104.0: Play As: act as an enemy or another person from the floating menu; see "Details for v3.104.0" below. v3.103.0: Items grouped by rarity, five presets of your own, Henry or Eileen on the title menu, and a still 4K picture behind the Options; see "Details for v3.103.0" below. v3.102.0: All cheats work with Playable Eileen, the lantern lights dark walls without flickering shadows, Voice Volume rules cutscenes, and one installer for both mods; see "Details for v3.102.0" below. v3.101.1: Cutscenes are never darker than Low, so they are no longer black with Darkness at Pitch Black; see "Details for v3.101.1" below. v3.101.0: HD textures leave about 500 MB more memory free in Room 302 with dgVoodoo2 when `[Textures] Pool=1` is set, and pictures load smaller instead of risking a crash when memory runs short; see "Details for v3.101.0" below. v3.100.1: Files the game keeps in memory are no longer damaged when it moves them (black spikes or bars on characters, broken bits of a room), and an enemy is no longer mistaken for Cynthia after the Subway World; see "Details for v3.100.1" below. v3.100.0: Henry can reach for doors and things in Room 302 (new row Henry's Hand, off by default), and the depth of field has a Focus Radius choice; see "Details for v3.100.0" below. v3.99.0: Lens Effects work with anti-aliasing, your shadow stays on floors the game marks as shade, the volume bars follow a held mouse button, and Load Game is silent until the room starts; see "Details for v3.99.0" below. v3.98.0: with Playable Eileen v1.45.0 or newer, Eileen's reaching hand and her walk in Room 302 run in SH4 Refined and feel as before, with four new rows on the page Eileen's Body; see "Details for v3.98.0" below. v3.97.0: with Playable Eileen v1.45.0 or newer, all her settings stand in SH4 Refined's own menus: the floating menu's Eileen tab, and Options > Gameplay > Player; see "Details for v3.97.0" below. v3.96.0: Camera Feel in Eileen's first-person view of Room 302 is the same at every frame rate; without Playable Eileen, Henry steps in his ready stance at 60, 120 and 180 fps too when Lock-On Walk is Off, and a dodge goes to the side you push; see "Details for v3.96.0" below. v3.95.1: repairs after the play of v3.94.0 and v3.95.0: the Lantern hangs before you, so that your face is lit, and its own shadows have slightly soft edges; your shadow no longer vanishes between two lamps; Low Mist leaves no black strips beside walls and stays on its floor; See Through Walls opens the living red walls of the Subway World too; see "Details for v3.95.1" below. v3.95.0: SH4 Refined's own menu words can be translated: Interface > Menu Words offers English and every installed pack with a translation, beside any art pack; a list of every text for translators ships beside the custom content guide; see "Details for v3.95.0" below. v3.94.0: Eileen's own body when you look down in Room 302 (needs a coming Playable Eileen; nothing changes with the versions out today), with its page Eileen's Body; Voice Volume also lowers the talks in the rooms, Eileen's lines on the way, the clean radio pieces, the cassette and the whispers; see "Details for v3.94.0" below. v3.93.1: repairs after the first play of v3.93.0: you are no longer black beside your own Lantern, which is held further out; people and doors in cutscenes are lit; Low Mist is seen from below, lies on real floors only and hides the end of the water; the faint wall of See Through Walls appears with dgVoodoo2; Lens Strength reads Low, Medium, High; see "Details for v3.93.1" below. v3.93.0: A Lens Effect, something on the glass in front of you: Rain (it was a Grain Type before), Frost that creeps in and draws back while you run, Breath that fogs a corner, or Cracks that grow as your health drops (Options > Effects > Film Grain, off by default); see "Details for v3.93.0" below. v3.91.3: You are no longer black from behind in Pitch Black with the Lantern on, far things no longer stand out against the black sky, a wall that hides you stays there very faint, shadows change softly from one lamp to the next, and the Lantern can have a light of its own that walls stop (experimental, off by default: [ScreenEffects] LanternPass); see "Details for v3.91.3" below. v3.91.2: Low Mist lies on the floors of the world, our fogs hide its edge, See Through Walls takes whole objects, the Lantern reaches farther and burns in cutscenes, the floating menu opens over game text; see "Details for v3.91.2" below. v3.91.1: Repairs to See Through Walls, the Lantern and the fog; see "Details for v3.91.1" below. v3.91.0: a true Darkness, a floating menu with 13 tabs and more rows, 13 new cheats and a HUD Look row; see "Details for v3.91.0" below. v3.90.0: repairs to the fog, Invisible Body and a Gum Head crash of the original game, and tidier HUD rows; see "Details for v3.90.0" below. The seven kinds of fog, and walls that open between the shoulder camera and you, are in "Details for v3.89.0". The repairs and samples of v3.88.0 are in "Details for v3.88.0". The floating menu itself is in "Details for v3.87.0"; what v3.86.0 changes at the first start is in "Details for v3.86.0". If you come from v3.84.1 or older, the one-time reset of the Chances numbers from v3.85.0 still happens at the first start (your old ini is kept; see "Details for v3.85.0").

Runs the game in a real window and keeps it running when you switch away:

- **Windowed mode**: a 4:3 window (784x588 by default), centred, never always-on-top.
- **Resizing**: drag the edges; with `SnapToStandard=1` the size snaps to standard heights in the picture's shape.
- **No freeze or minimise on Alt+Tab**: the game is always told its window is active (`KeepActiveOnAltTab`), and the
  game's own "minimise when unfocused" check is switched off in memory (`NoMinimize`, also in full screen).
- **Mouse capture**: while the game is in front the cursor is hidden and kept inside the window; Alt+Tab, any other
  focus loss or dragging the window releases it (`CaptureMouse=0` leaves the cursor free). DirectInput runs
  non-exclusive, so keyboard and mouse are never taken away from Windows.
- **Options in plain words** (v3.53.0, round R1 of the Options layout plan). Every Options page, row, value and line
  says what it does, in the plan's words: page names instead of numbers (Display, Controls, Interface, Presentation,
  Gameplay, Pause Menu; Subtitles, Effects, Shadows, Room 302, Player, Enemies, Powers, Randomizer, Sound), short row
  names (labels at most 18 characters, values at most 13, so no value moves the value column), and a one-line
  description that starts with the value where the value has its own line ("Rare: about 1 kill in 16."). Delayed
  settings end with "Next start." or "Next room." (was "Next door."). The rows stay on the pages they were on; the
  later rounds regroup them. The ini keeps every key and every word it writes: where the screen shows a new word, the
  row maps it (the table "Screen words and ini words" below).
- **How the Options pages look** (v3.53.0, round R2 of the Options layout plan; hidden `[Options] Look=0` turns it off).
  - **Page strip.** A line under each page's title names the pages you can step through with the page keys (Display,
    Controls, Interface, Presentation, Gameplay, Pause Menu). The page you are on is white and underlined in red. On a
    folder page (a page you open from a row) the page it belongs to is lit in grey.
  - **Folders.** A row that opens a page or one of the game's own screens has a blue name and a blue triangle in the
    value column (Brightness, Gamma, Buttons, Room 302, the Gameplay folders Player, Enemies, Powers, Randomizer). Rows
    that have a value **and** open a page with Enter (Subtitles, Film Grain, Shadows, Sound Mode) keep their value and
    arrows, with the blue name only.
  - **Folder titles.** A folder page's title shows where it is: "Gameplay > Player", "Interface > Effects",
    "Presentation > Room 302", "Display > Sound" (the last two levels, the page names above).
  - **Grey rows.** A row that does nothing while another setting is off is grey and cannot be changed; its description
    is one line that starts with the reason, then the row's own line when both fit (else the reason alone):

    | Row | Grey while | Reason shown |
    |---|---|---|
    | Strength, Grain Type, Grain Colour (Effects > Film Grain) | Film Grain is Off | Needs Film Grain on. |
    | Lens Strength (Effects > Film Grain) | Lens Effect is Off | Needs Lens Effect on. |
    | Strength (Effects > Depth of Field) | Depth of Field is Off | Needs Depth of Field on. |
    | Echo Count (Gameplay > Powers) | Echo Doubles is Off | Needs Echo Doubles on. |
    | Stereo Width (Sound) | Sound Mode is Mono | Needs a Sound Mode other than Mono. |
    | Edge, Darkness (Effects > Shadows) | Shadows is Off | Needs Shadows on. |
    | Pause > Submenu > Camera Settings: every setting but Camera Mode | Camera Mode is Game | Needs the Shoulder camera. |
    | Pause > Submenu > Camera Settings: Wall margin | Wall zoom is Off | Needs Wall Zoom on. |

    (In the pause Camera page the reason has its own line and the row's own line follows on the next.) The rows
    Playable Eileen owns stay grey as before, with their own reason.
  - One verbose log line per page counts its menu glyphs (`options: page N (...): about G menu glyphs ...`; the game
    queues at most 800 a frame); `tools\logcheck.py` prints an `options look:` summary with the busiest page.
  - **Limits (v3.53.0):** the strip names today's six pages; it follows the real page cycle, so it becomes the plan's
    Display / Controls / Interface / Sound / Effects / Gameplay when round R4 builds that cycle. The strip's names cannot
    be clicked with the mouse yet. On a grey row under the cursor the game's two value arrows stay white (only the label
    and value turn grey). The strip, like every menu text, has a drop shadow: it costs about twice its letters of the
    game's 800 menu glyphs a frame (about 106 with these names: 53 letters).
- **Six themed Options pages** (v3.54.0, rounds R3 + R4 of the Options layout plan). The cycle is Display, Controls, Interface, Sound, Effects, Gameplay; every other setting sits one or two folders deep (Gameplay > Player / Combat / Items / Enemies / Powers / Randomizer, Gameplay > Powers > Spirit Key, Controls > Camera > Steering, Controls > Room 302, Interface > Subtitles / Menus, Effects > Film Grain / Shadows). The pause camera's settings are in Options too (Controls > Camera). v3.55.0 moved the game's own rows too. See "Options pages (v3.55.0)" below.
- **Every Options row on its own page** (v3.55.0, rounds R5 + R6): the game's own rows moved to their themed pages: Sound Mode, Music Volume and SFX Volume to Sound, Invert Look / Head Bob / Left / Right to Controls > Room 302, the Subtitles, Film Grain and Shadows switches into their folders (which only open now), Blood Colour to Gameplay; Renderer, Menu Font, Start-Up and Interface > Pause Menu are back where the plan has them; a click on a name in the page strip opens that page; the pause Extra Menu says Eileen Outfit and its Camera page uses the Options names.
- **Folders open on a click, every value its own line, a clean pause list** (v3.56.0): a mouse click anywhere on a
  folder row (its name, its blue triangle) opens it, whatever row the cursor is on (it opened only on Enter before);
  every setting's value now has its own line under the rows (Supply Drops Off no longer says "Kills sometimes leave an
  item."); the pause Extra Menu says "Eileen Default" / "Eileen Nurse" and draws each row once (no dark second copy
  under the lower rows).
- **The value arrows stay put** (v3.58.0). On every Options page the white left / right arrows of a value row stand at
  the same place for every value of every row of that page: each page has one value box, as wide as its widest value
  (measured in the game's font; the HD menu fonts share its metrics), and every value is drawn centred in it. Pages whose
  values all fit the game's own box keep the game's arrows (x 344 / 464); a page with wider values grows its box to the
  right (the right arrow at most at x 500), then to the left, never into the row names. The mouse rects move with the
  arrows, so clicking an arrow again and again never misses; the volume bars keep their bars and their arrows line up
  with the page's box. Resolution's right arrow no longer jumps 20 px for the wide sizes. The pause Extra Menu > Camera
  page does the same: its values are centred in one room and its ">" stands at one place for every row and value.
  Hidden `[Options] ValueBox=0` brings v3.57's arrows back (Options and the pause page). **Limits (v3.58.0):** a value
  whose text changes with the value (a number row) and turns out wider than the page's measure grows the box once
  (logged); the page keeps the wider box until it is shown again; without the themed layout (it failed to build) or with
  one of the four old hooks not stock, the old arrows (logged).
- **Aspect Ratio in the game's Options** (`[Window] AspectMenu`, v1.3): Options > Option 1 gets an "Aspect Ratio" row
  (4:3, 16:10, 16:9, and since v1.6 the ultrawide 21:9 and 32:9) under Resolution, and Resolution lists six sizes of
  that shape (4:3 640x480 .. 2880x2160, 16:10 768x480 .. 3840x2400, 16:9 854x480 .. 3840x2160, 21:9 1720x720, 1920x800,
  2560x1080, 3440x1440, 3840x1600, 5120x2160, 32:9 1920x540, 2560x720, 3200x900, 3840x1080, 5120x1440, 7680x2160).
  The game's own sizes keep their place, so nothing
  changes until you pick another shape. The 3D view follows the real size (wider sideways in wide shapes, the original
  look in 4:3); menus and text stretch to the picture, as with GOG's own wide sizes. The window keeps its height and
  takes the picture's shape; maximised it is the largest window of that shape. The choice is saved with the game's
  options (a byte the game does not use), so your save also works without the mod.
- **Sound: Mono / Stereo / Headphones / Surround (3D)** (v3.52.0; Options > Option 1 > Sound, `[Sound]`). The game's own
  Sound row (Monaural / Stereo / Dolby Digital) has four values, kept in `[Sound] Mode`. The save still holds the game's
  own value (Mono = Monaural, Stereo and Headphones = Stereo, Surround = Dolby Digital), so the save works without SH4
  Refined; the first start takes the mode from the save. The mode is a setting of your PC, not of a save: loading a save
  made in another mode keeps yours.
  - **Stereo:** sounds glide smoothly between left and right. The game's own pan was very steep (a sound 20 degrees off
    the middle was already in one speaker only); now it follows an equal-power curve, and a sound is in one speaker only
    at the very edge.
  - **Headphones:** Stereo, and every sound also reaches the other ear (at most 9 dB down), as speakers in a room do.
  - **Surround (3D):** the game's Dolby Digital mode: DirectSound places sounds in 3D around the camera (5.1 / 7.1
    speakers, or Windows spatial sound on headphones).
  - **Mono:** every sound in the middle; stereo music and stereo streams are folded to one channel (the game's own
    Monaural dropped the right channel of stereo streams and left the music stereo).
  - **The Sound page** (press Enter on Sound): **Stereo Width** 0 to 100 % (steps of 10; 0 % puts everything in the
    middle); **Room Reverb** Off / On / Strong (v3.119.0: the same echo, louder and longer) (the game's own room echo, 12 area presets, Konami's Waves Reverb; the PC port
    never switched it on; On by default); **Night Mode** Off / Low / High (quiet sounds louder, the loudest quieter, for
    playing at a low volume). Every row applies at once; a changed row is yellow, and "No" when you leave Options puts
    it back. **Fixed:** changing Sound and then answering "No" when leaving Options showed the old value but kept
    playing the last value you passed over (the game's discard skipped Sound). Exe sites: 0x4090BD / 0x40B617 (pan),
    0x4090A6 / 0x409285 / 0x40B5E7 (volume), the operands at 0x409AD0 / 0x409C63 / 0x41076F / 0x4125DA (reverb),
    0x40AB4A / 0x4115E8 (Mono), byte-checked, all or nothing per group. With the Extra Menu's Quick Load from the pause
    (below) the Sound mode keeper waits until the loaded room has its music back; the music comes back through the same
    volume path, so Night Mode and the Mono fold still apply. **Limits (v3.52.0):** in Surround, Stereo Width and the
    pan law act on the 2D sounds and the streams only (3D sounds are placed by DirectSound); Room Reverb applies to
    sounds started after a switch, and if DirectSound refuses a buffer with the reverb at the start (the log's `sound:`
    line) there is no reverb that session; Mono / back to Stereo: the music already in its buffer (about 12 s) plays out
    first; Night Mode narrows the range of the volumes the game sets (the music included), a sound's own loud peaks
    stay; Voice volume is not in this version (planned: in-game voices first); with another frame-rate mod (Refined's
    frame end not hooked) the first start's migration, the reverb probe (no reverb) and the mode keeper do not run.
  - **Background** (Sound page, v3.56.0): **Mute** (the game's own: its sounds are silent while another window is in
    front) or **Play** (the game stays audible behind other windows: its sound buffers get DirectSound's global focus).
    Play applies to sounds that start after the change; a sound already playing (the room's loop, the music) follows at
    the next room / the next track. Exe sites: one byte each at 0x4095FE / 0x409B02 / 0x40A14C / 0x40A723 (the flags of
    the game's four buffer makers), byte-checked, all or nothing.
  - **No silence after Alt+Tab** (v3.56.0): while another window is in front the game's sound is muted, and a wireless
    headset whose stream carries only silence can fall asleep and take seconds to wake when you come back. Refined now
    plays one inaudible keep-awake signal of its own (a 45 Hz tone at -72 dBFS, far below hearing) under the game's
    sound for the whole session, also behind other windows, so the device never idles. Hidden `[Sound] KeepAwake` /
    `KeepAwakeLevel`.
  - **Sound device** (v3.56.0): the game's DirectSound stays on the device that was Windows' default when the game
    started (as before). Refined now notices when the default changes (a headset connected later): the log says "the
    default sound device changed to ...; restart the game to use it", and Options > Sound > Sound Mode's line reads "New
    sound device: restart the game to use it." Following the new device without a restart is not built (it would re-make
    every buffer of the game's sound engine while it plays; planned only if wanted).
  - **Background Mute is silent at once** (v3.58.0). **Mute** is silent while another window is in front, at once and for
    every sound, also the ones already playing: SH4 Refined mutes the game's sound sessions in Windows (the game's
    DirectSound sound, the films' sound and the keep-awake tone) on every output device, and unmutes them when the game is
    in front again. Only what Refined muted is unmuted: if you mute the game yourself in Windows' volume mixer, it stays
    muted. **Play** keeps the game audible behind other windows, also the sounds that started under Mute. While the game is
    behind other windows under Mute, Windows' volume mixer shows it muted; that is Refined's. If the game is closed or ends
    while it is behind other windows, Windows keeps it muted: SH4 Refined unmutes it at its next start. The file
    `SH4Refined.muted` in `SH4Refined\data\` names each sound session Refined muted (Windows' own name for it, the same at
    every start); the next start unmutes only those whose mute was confirmed there (v3.58 SD358-003: "muted", not "pending"),
    and only if they are still muted, then deletes the file (safe to delete
    by hand). A muted session it does not name is yours: it stays muted and the log says "the game is muted in the Windows
    Volume Mixer". If you unmute (or unmute and mute again) the game in the Volume Mixer while it is behind other windows,
    Refined leaves it as you set it. If Windows' sound
    sessions cannot be used (logged at the start), Mute is v3.56's: sounds that start after the switch are silent behind
    other windows, and the keep-awake tone stops there. A wireless headset that sleeps on silence may take a moment to
    wake when you come back under Mute (Mute is real silence, the keep-awake tone included); Play keeps it awake. Hidden
    `[Sound] SessionMute=0` = v3.56's Mute.
  - **Music Volume / SFX Volume 0 is silent** (v3.58.0). The game itself never set a sound below -60 dB (its own 0 was
    -60 dB, and Night Mode lifted that to -40 dB): every 2D sound, the music, every stream and 3D sound set to 0 is now
    silent (Room 302's stream that faded itself back up from 0 too: exe site 0x40B2E7). Every other level is the game's own.
    A pause's silence is real silence too. Hidden `[Sound] ZeroSilent=0` = the game's -60 dB.
  - **A headset switched off no longer crashes the game** (v3.59.0).
    - The stock game crashes the first time it starts a sound or a music layer after its sound device went away. It never
      tests the buffer DirectSound did not make. This was the user's 22:48 crash (2026-11-27): the pause closed after the
      headset went off, and the music restarted.
    - SH4 Refined now hands the game a silent stand-in buffer in that case. The game plays on without sound, and its sounds
      still end on time.
    - **Restart the game to hear it again.** DirectSound stays on the device it started with; following a new device
      without a restart is not built.
    - Exe sites (7 bytes each, byte-checked, all or nothing): PlayMusic 0x40A1DE and the streams 0x40A797. Play2D 0x409691
      and Play3D 0x409BC5 too, unless Playable Eileen guards them itself (v1.22.1 and later: its guard skips the sound).
      Refined leaves PE's in place; the log names who guards each one. The device watch's line says that the game runs on
      silent. Hidden `[Sound] LostDeviceGuard=0` = the stock behaviour (a crash).
  - **The sound follows your sound device** (v3.60.0). When the device the game plays on goes away (a headset switched
    off, a Bluetooth headset that drops) or Windows' default output changes, the game's sound comes back on the new device
    by itself, about two seconds after the devices settle: the music, the room's sounds and the voices go on, and the game
    is listed in the Windows volume mixer again. Nothing to restart. A sound that was paused stays paused; behind other
    windows with Background Mute the game stays silent on the new device too. DirectSound is made again at a safe frame
    end, all or nothing (device, cooperative level, primary buffer, listener), with every game buffer (the 60 2D / 3D /
    music / reverb slots, the 4 streams, the keep-awake tone; their volume, pan, cursor and pause kept); retries after 3 /
    6 / 12 / 24 s; never during Quick Load's sound hold. v3.59's guard stays underneath. Hidden `[Sound] FollowDevice=0` =
    v3.59 (restart to hear it again), `FollowSettle` the quiet time.
  - **Sound > Audio Device** (v3.60.0). **Default** plays on Windows' default output and follows it. Or pick a device by
    name (a short name; the value's line shows the full one): the game then plays on that device whatever Windows' default
    is; while it is not connected the sound plays on Windows' default and moves back when it is. Films (the FMVs) always
    play on Windows' default. Saved as `[Sound] Device` ({GUID} or Default) and `DeviceName`; the game's own
    DirectSoundCreate8 call at the start (exe site 0x40C10C, byte-checked) opens the chosen device. `SH4Refined.muted`
    drops entries of a device Windows no longer has (one log line).
  - **Background Mute follows the sound device** (v3.61.0; the user's QA of v3.60). If the device the game was muted on
    goes away while the game is behind other windows (a headset switched off), the game's sound moves to the next device
    and stays muted there until the game is in front again. In front again, every sound session of the game on every
    connected output device is unmuted, so the Windows Volume Mixer never keeps the game muted; a session you muted again
    yourself in the Volume Mixer while the game was behind stays as you set it. An unmute that could not reach its device
    (it was not connected) is not forgotten: it is done as soon as the device is back and the game's sound plays on it
    (Windows gives a returning device the app's old mute; Refined now takes that one back), when the game is in front
    again, and when the game closes; whatever is still left is done at the next start (`SH4Refined.muted`). Hidden
    `[Sound] FrontUnmuteAll=0` = only the sessions Refined muted (v3.60's rule, with the returning device's mute).
  - **Audio Device, faster** (v3.61.0). The game's sound follows a device change in about half a second (was 2 s), and a
    device picked in Sound > Audio Device at once (a quarter of a second). A device that keeps dropping and coming back
    (a Bluetooth headset at the edge of its range) waits 2 s of quiet, as before. The device is opened on a thread of its
    own, so a slow device no longer freezes the picture (v3.60 had up to 0.6 s on the game thread); the game's buffers move
    over at the next frame end. The log says how long it took from Windows' notification (or your pick) to the sound being
    back. Hidden `[Sound] FollowOpenThread=0` = the open on the game thread (v3.60); `FollowSettle` is now 500 ms.
- **Display Mode** (v1.5; in Options > Option 4 Presentation since v3.5.0): a "Display Mode" row: Windowed, or Borderless
  (the whole screen without a frame, black bars where the monitor has another shape). Alt+Enter switches too. The
  choice is kept in `[Window] Borderless`.
- **Monitor** (v1.7, with two or more screens; Option 4 since v3.5.0): a "Monitor" row under Display Mode
  (Display 1, Display 2, ... as Windows numbers them). Windowed opens centred on that screen, Borderless covers it, and
  the game's graphics device is made on it. The choice is remembered in `SH4Refined\SH4Refined.ini` across game and PC restarts,
  also when you drag the window to another screen. If that screen is not connected, the game uses the main screen.
- **Monitor follows the monitors you plug in or out** (v3.62.0; the user's v3.61 QA, issue 5). SH4 Refined lists your
  monitors again whenever Windows reports a display change (a monitor plugged in or out, a resolution change), and also
  checks once a second. The Monitor row is always on the Display page now (next to Display Mode). With one monitor
  connected it is grey ("Only one monitor is connected now."); plug in a second one and it can be changed at once, no
  restart. The monitor you chose is remembered as before (its device path, its name, its Windows number): if it is
  unplugged the game moves to your main monitor for the moment, and it goes back to the chosen one when you plug it in
  again. The session's end line is now also written when the window is closed or Windows ends the session.
- **The pause picture keeps its shape after an aspect change** (v3.62.0; issue 2). Changing Aspect Ratio from the pause
  menu's Options used to show the frozen picture behind the pause menu stretched to the new shape (16:9 to 32:9: twice as
  wide) until you played again. The picture is now shown in the shape it was taken in, centred and filling the screen.
  Hidden `[Window] PauseShapeFix=0` gives the old behaviour.
- **4:3 menus in wide shapes** (`[Window] Menus43`, v1.4): menus, text, the HUD and movies stay 4:3 in the middle
  while the 3D world fills the wide window (blood, lights, darkness and other world effects stay full width). Peep
  holes get black sides, cinema bars stay full width, the menu mouse follows the 4:3 menus. Based on ThirteenAG's
  Silent Hill 4 widescreen fix (WidescreenFixesPack, MIT). Since v1.6 full-screen darkening and black fills cover the
  whole picture (the darkened background while you examine an item, black backdrops and fades); pictures and the rest
  of the menus stay 4:3. Since v1.8 full-screen pictures (the memo reader, the Scrap Book, the item box, the map,
  puzzle close-ups, game over) get black sides instead of the 3D room showing beside them (`MenuPillars`).
  `[Window] Menus43Log=1` writes each new full-width 2D draw into the log once (diagnostic).
- **Wide menus** (v3.62.0; the user's v3.61 improvement 6; Display > Wide Screen > Menu Sides). In a shape wider than 4:3 every
  full-screen picture of the game stays undistorted in the middle and its sides are no longer plain black: they show an
  ambient edge, the picture's own outer band mirrored at its edge, stretched over the side and darkened toward the screen
  edge, so the picture seems to continue into the dark (no new content, no hard box edge). This covers memos and letters,
  the Scrap Book, the map, the item box, puzzle close-ups, Game Over, the results, the opening pictures, the in-game save
  screen and the title's Load Game screen. The title, Options and Button Config background, which was stretched to the
  full width (2.4 times at 32:9), now stays 4:3 with the same sides (hidden `[Window] MenuBackdrop=Stretch` = v3.61's
  stretch). Text, the HUD and the menus' cursors stay 4:3 as before. The pause menu, the item ring and the item examine
  screen already show the game full width; peepholes and the door scope keep their black mask (the hole is the view).
  Display > Wide Screen > Menu Sides = Black (`[Window] MenuSides=Black`) brings back the black sides. No exe byte is patched: it runs
  inside Menus43's sprite (0x565840) and flush (0x564210) hooks; needs MenuPillars=1.
- **Widescreen cut-scenes: Vanilla Frame** (v3.61.0; Display > Wide Screen > Cut-scene View; the user's QA of v3.60, issue 4). The game
  shows its real-time cut-scenes in the 4:3 frame with black bars at the top and bottom (51 + 68 of 448 rows: 73.4 % of the
  height shows, about 1.82:1). At a wider shape v3.60 showed them wider than 4:3, so characters waiting off-frame came into
  view (Jasper beside the cemetery shot), with the bars on. **Vanilla Frame** (default): exactly the picture vanilla shows
  between its bars, as large as the screen allows, and no bars. At 16:10 and 16:9 it fills the whole screen (a little more
  than the bar-to-bar picture shows above and below, never more to the sides); at 21:9 and 32:9 the picture keeps its whole
  height and black sides fill the rest. Nothing vanilla showed is lost; nothing beside the 4:3 frame shows. A scene the
  game shows without bars keeps its whole 4:3 frame, with black sides (hidden `[Window] CutsceneNoBars=Fill` shows it at the
  4:3 width, cropped top and bottom). **Wide + Bars**: v3.60's look (wider than 4:3, with the game's black bars). At 4:3
  nothing changes. Films, gameplay (your Field of View) and Room 302's window, peephole, door-scope and hole views are not
  changed. The row applies at once, also in a pause. Exe sites 0x4EF867 / 0x4EF7E7 (DrawCameraApply's two calls: the zoom),
  0x41D111 (the frustum in CameraUpdate), 0x4EFC65 (the black sides, before the message box), and 0x4EFC56 without Menus43
  (the bars), byte-checked, all or nothing.
- **Room 302's window look-out at full width** (v3.61.0; improvement 1). Looking out of the living-room or bedroom window
  now fills the whole screen at every wide shape (v3.41 showed it at 4:3 with black sides). The window frame is drawn at its
  true proportions over the wide street, and the look-around is held so you can never pan past the frame on either side:
  16:10 about 80 % of the game's pan, 16:9 66 %, 21:9 22 %. At 32:9 the frame is narrower than the screen: the view stays
  centred (no side-to-side pan; up and down as usual) with black beyond the frame. Exe sites 0x54BC13 (the yaw clamp) and
  0x54BB0B (the scripted look), byte-checked, all or nothing. Hidden `[Window] WindowViewWide=0` brings back v3.41's 4:3 view
  with black sides (`WindowView43`).
- **Cut-scene View: No Bars / Black Bars** (v3.62.0; improvement 2). **No Bars** (default; was "Vanilla Frame") shows a
  real-time cut-scene exactly as the game frames it between its black bars, as large as the screen allows, without the
  bars. **Black Bars** (was "Wide + Bars") is the wider picture with the game's black bars (v3.60's look). The ini words
  are unchanged (Vanilla / Wide).
- (From v3.63.0 on the row's values are Wide Art / Black; Ambient is hidden and no longer the default.) **Menu Sides**
  (v3.62.0 as Wide Sides; Display > Wide Screen > Menu Sides; QA 7 and improvement 6). One row for the sides beside
  every picture narrower than the screen. **Ambient** (v3.62.0's default, hidden since v3.63.0): beside a cut-scene narrower than the screen (21:9 and
  32:9; at 16:9 a scene the game shows without bars) the sides show a soft, dark glow of the picture's own edges: the
  edge mirrored, blurred and darkened toward the screen's edge, moving with the scene, never showing anything beyond the
  game's 4:3 frame; beside the full-screen menu pictures the ambient edge above (Wide menus). **Black** gives plain
  black sides (v3.61's look) for both. The row writes `[Window] CutsceneSides` and `[Window] MenuSides` (each is still
  read on its own); it is grey only when neither the cut-scene hooks nor Menus43's hooks are in. With Cut-scene View =
  Black Bars its cut-scene half rests (the bars, no sides).
- **Room 302's window look-out pans the full range** (v3.62.0; QA 8). The look-out pans as far left and right as at 4:3 on
  every screen shape again (v3.61 held the pan on wide screens). Beyond the window's frame picture its outer wooden post is
  drawn on to the screen's edge, so the view stays full width; the view through the window is the 4:3 one. Hidden
  `[Window] WindowViewPan=Frame` = v3.61's held pan. The start no longer logs Menus43's cinema-bar hook (004EFC56) as a
  failed byte check.
- **V-Sync, anti-aliasing, anisotropic filtering** (v3.12.0 rows; removed from Option 4 in v3.39.0): set them in GOG's
  own tool, GOG Galaxy > Manage > DirectX Settings (`dxcfg.exe`), which writes `dxcfg.ini`; Refined passes those keys
  through to GOG's wrapper. Old `[Graphics] VSync` / `AntiAliasing` / `Anisotropic` values are no longer used (a value
  that is not Default is named once in the log at start). With V-Sync on in `dxcfg.ini`, a Frame Rate above the
  monitor's refresh would run the game in slow motion, so gameplay is capped at the highest rate the monitor shows (60
  at 60-75 Hz, 120 at 120-165 Hz; none at 180 Hz and above), windowed and borderless too. There is no separate frame
  limiter: the Frame Rate row is it (the game paces itself); dxcfg.ini's `fpslimit` is left as it is.
- **Frame rate (v3.56.0).** The final fight's metal contraption in the blood pool turns at the game's own speed at every
  frame rate (it used to swing 2x / 4x / 6x as fast at 60 / 120 / 180). Henry's step onto a spear's spot in that room is
  as smooth as at 30.
- **Rate guard** (v3.56.0). With the true frame rate (FrameMode 0), the game runs one step a frame: a PC that cannot
  draw 180 (or 120) frames a second runs the whole game in slow motion. When the play frames take more than 1.15 x their
  time for two 3-second stretches in a row (menus, cut-scenes, loads, doors and the game out of front do not count),
  Refined runs gameplay one step lower (180 -> 120 -> 60; never below 60) and writes it in the log. The effect budget
  thins the power effects first; the guard waits while it is still doing so, and steps at once when the budget has
  nothing left to shed. After 10 minutes without a slow stretch at the lower rate the higher rate is tried again at the
  next room change; a rate the guard had to leave twice stays off for the rest of the session. The Frame Rate row and
  `[Window] FrameRate` keep your choice; choosing a rate in the row starts the guard again. Hidden `[Window]
  RateGuard=0` turns it off.
- **Cut-scenes and Room 302's views at 60 / 120 / 180** (v3.59.0, FrameMode 0). Real-time cut-scenes now play at the
  gameplay frame rate instead of 30. So do Room 302's window look-out, the peepholes, the door scope and the wall hole.
  Pre-rendered movies keep their own clock.
  - **Smooth in-between pictures.** A scene's stream holds one pose per 1/30 s. The game blends the two poses around
    each picture (actors, camera, lip-sync).
  - **Clean cuts.** A camera cut, or an actor moved between two shots, is never blended. The cut shows at its stock
    moment (exe site 0x5609FB).
  - **Speech stays in sync.** The scene's clock follows real time at 30 frames a second (the v3.2 hook 0x560A6E), so late
    frames at a high rate never put the lips behind the voice.
  - **The window view's street at stock speed and density.** The cars, the birds, the two rare models, the lamps and the
    mouse look are all converted (48 constants, 6 small hooks).
  - **The rate guard** counts a playing scene like play, but not its first frame or the frame of a cut (the effect
    budget's quick go-ahead stays a gameplay rule).
  - **Fallback.** If a site is not stock, that part stays at 30 and the log says why. Hidden `[Window] CutsceneRate=0` /
    `ViewRate=0` give back v3.58's 30.
- **Camera changes in cut-scenes** (v3.61.0, FrameMode 0). At 60, 120 and 180 fps a cut-scene's last frame before a camera
  change no longer stands still: the old shot keeps moving up to the change (one 30 Hz step of its own motion, led on
  through the same hook 0x5609FB), and the change comes at the same moment as at 30 fps. Before, every moving shot paused
  for 1/30 s before each cut (a hitch at every camera change). A channel that jumped in the frame before is held. Hidden
  `[Window] CutsceneCutLead=0` = v3.59 - v3.60's hold.
- **Henry on stairs** (v3.61.0, FrameMode 0). At 60 fps and up the player's body no longer sinks into the steps: the game's
  smoothing of the body's height over uneven feet now follows the frame rate (exe site 0x530CAA, byte-checked: its gain
  1 - 0.9^s with the rate table's 0.9^s at 0x530CA2; at 180 fps it settled up to 5.7 times too deep, so the body dropped
  and popped at every step and the legs bent to reach the treads). The room line `frame rate: stairs: ... dipped at most
  N u` measures it. Hidden `[Window] StairsHeightRate=0` = v3.60.
- **Typewriter subtitles keep up** (v3.61.0; Interface > Subtitles > Appear Typewriter). Each line types fast enough to
  show all of it by a third of its time on screen at the latest, and never slower than before (14 letters a second). The
  time on screen comes from the game (the cut-scene's subtitle table, the voice line's length); lines without one are timed
  by their length.
- **Camera changes in cut-scenes** (v3.62.0, FrameMode 0; QA 9). At 60, 120 and 180 fps every camera change is clean:
  Henry, Eileen and the other main characters no longer stop for 1/30 s just before a camera change (their tracks are
  larger than the rest, up to 198 channels, and v3.59 - v3.61 skipped them); the picture no longer jerks once just before
  a change (the game starts drawing a pair of frames 0.01 of a frame early; v3.61 handled the pair only from its first full
  picture); a character the scene puts somewhere else a frame before the camera changes is shown in place up to the change
  (it no longer slides across the screen, and is no longer carried on past its new place). Hidden
  `[Window] CutsceneCutFirst` / `CutsceneCutRel`.
- **Henry on stairs at 120 / 180** (v3.62.0, FrameMode 0; QA 10). At 120 and 180 fps the body now follows the steps as
  fast as at 30 fps while running (the game's catch-up speed for the body's height was 30 / fps of its own while running:
  0x534E78 k = run x forward, a per-tick forward). He no longer floats above the steps going down or sinks into them going
  up, and no longer pops when the gap grows too large. This affects Eileen too. Exe site 0x534E78 (9 bytes, byte-checked,
  rolled back on a failure); hidden `[Window] StairsRunRate`.
- **Renderer** (v3.39.0, Options > Option 4, with SH4 Graphics Plus installed): Direct3D 11 / Direct3D 11 (16-bit) /
  Direct3D 12 / Stock, the dgVoodoo2 configs SH4 Graphics Plus put in `SH4Refined\data\dgVoodoo\` (was `dgVoodoo_variants\`; the choices are the rows of
  its `manifest.csv`; their md5s are read from it). Leaving Options with "Yes" copies the chosen config over
  `dgVoodoo.conf` (written as `dgVoodoo.conf.new` first, its md5 checked, then moved over the old one); it applies at
  the next start. The row is greyed ("Unavailable") when `d3d9.dll` is not one the manifest allows (its
  `#d3d9.dll=<md5>` lines; without any, dgVoodoo2 2.87.6's CAA75C55...) or the manifest is missing or damaged, and shows "Custom", greyed, when `dgVoodoo.conf` is not one of Graphics Plus's (it is then never replaced);
  a Graphics Plus test config shows as "Graphics Plus: <name>" and can be replaced. Nothing is written into
  `SH4Refined\data\dgVoodoo\`, `d3d9.dll` is never touched and `dgVoodoo.conf` is never created; a `dgVoodoo.conf.new` left by a replace cut
  short is deleted at the next start. Notes (Graphics Plus's
  measurements): Direct3D 12 has 260-530 ms freezes entering rooms and uses about 200 MB more of the 2 GB address
  space; 16-bit adds about 1.7 ms from present to display and was tested on one AMD PC only; Stock (dgVoodoo2 passing
  through) measured the same as the system Direct3D 9; the frame spikes of Death Presence in Room 302 are not explained
  yet. The log names every change, old -> new, with md5s (`renderer:`). Display Mode's description names the running
  config (e.g. "Direct3D: GOG -> dgVoodoo2, Direct3D 11 (16-bit)").
- **Opening** (v3.39.0, Options > Option 4, `[Window] Opening`, applies at the next start): Full (the game's own: the
  KONAMI and KCET logos, the notice, the opening movie on a first start, the long title intro), **Skip Logos** (the
  default: straight to the title, about 12 s sooner; the screen gamma is still applied) or Fast (also no first-start
  movie, and the short title intro: 2.7 s instead of 8.3 s). Exe sites 0x42CD6A (the boot screens' call), 0x42CDA2 and
  0x42CDAB (Fast only), byte-checked, all or nothing; Full patches nothing.
- **Room 302** (v3.50.0, Options > Option 4 > Room 302, a folder row above Exit; `[Room302]`): Room 302's first-person
  look and walk with one set of settings for Henry and Eileen alike, taken over from Playable Eileen: **Look Down** (how
  far down the view goes: Game = 50 degrees, 60 to 85), **Look Up** (Game = 25, 35 to 85), **Look Feel** (the turns and
  tilts ease in and out: Off = the game's own, 0.5 to 2) and **Walk Speed** (Room 302's walking speed: 0.5 to 1.2, Game
  = 1; on top of Movement Speed). The pitch stops exactly at the limit (no overshoot past straight down or up). On the
  first start the values come from Playable Eileen's own [Room302] (LookDownLimit, LookUpLimit, Feel, WalkSpeed), so
  Eileen feels the same. Her body in first person, eye height, arm reach, side steps and the body camera's feel stay
  Playable Eileen's. **While Playable Eileen keeps these (every version up to v1.24.4: it has no hand-over yet), the
  four rows are grey with "Playable Eileen does this for now." and Refined changes nothing in Room 302**; a Playable
  Eileen build that hands them over (its SH4PE_Room302Yield export, planned for PE v1.25.0) lets Refined act for both
  characters. Without Playable Eileen Refined does it for Henry. All apply at once (and are saved at once); "No" at the
  Options exit question puts them back. Exe sites (only while Refined owns the look): 0x52DF74 (the call of
  Room302LookApply), the operands of 0x52DCC6 / 0x52DD14 (the limits), byte-checked, one set with rollback. **Limits:**
  nothing changes with Playable Eileen v1.24.4 (the hand-over needs its next version); Look Feel for Henry is new
  (Playable Eileen eased only her look): Off gives v3.49's look back; stage 0x0A (the crawl through the hole) keeps the
  game's look and walk; eye height, her first-person body, arm reach and the body camera stay Playable Eileen's (Eileen
  only).
- **Room 302's first-person body under Thermal Vision** (v3.61.0; the user's QA of v3.60, issue 9). Playable Eileen can
  hide her head in Room 302's first-person view (its `[Room302] HideHead`). SH4 Refined's own redraws of her body now hide
  it the same way: Thermal Vision's heat body, the Effects page's heat layer and F7's, and the depth restore. Before v3.61
  they drew her head and hair in front of the eye, so the option seemed to do nothing under Thermal Vision. Refined follows
  Playable Eileen's `FirstPersonBody` and `HideHead` in `SH4PlayableEileen.ini`; a change made in its pause menu shows
  within a second. No exe patch, no ini key.
- **Henry's first-person body in Room 302** (v3.62.0; from the v3.62 queue). In Room 302 Henry has a body when you look
  down: his chest, arms and hands, and his walk as you move. His head is hidden from the view. **With Playable Eileen 1.26
  or later**, SH4 Refined draws Henry's body while Playable Eileen is Off (Playable Eileen keeps Eileen's body; its
  `[Room302] HandOver` must be 1, its default). **Without Playable Eileen**, SH4 Refined draws it on its own (ten exe sites,
  all or none, only then: 0x4F34A6 the stage list, 0x52E098 Room 302's tick, 0x52D530 its player destroy, 0x55C794 the
  bone build, 0x4FFBB3 the camera push, 0x500A29 the eye height and the operands of 0x500A4D / 0x500A53 / 0x500A65 /
  0x500A6B, the bob paths). **With an older Playable Eileen** the rows are grey ("Needs Playable Eileen 1.26 or later.").
  It hides in cut-scenes, events, the peephole, the door viewers and other scene cameras. Under Thermal Vision his body is
  hot and his head stays hidden; Spirit Vision, Night Vision and Night Mono show him as the game draws him. Options >
  Controls > Room 302 > Henry's Body: Show Body, Hide Head, Eye Height, Camera Ahead, Body Down, Near Clip, Henry's Hand
  (`[Room302] Henry*`). Henry's own numbers were measured on the vanilla bank (head joint 317.1, eye height 332).
- **Eileen's first-person body in Room 302** (v3.94.0). When Playable Eileen is played in Room 302 and you look down, you
  see her body: her chest, arms and legs, and her walk as you move. Her head and hair are kept out of view. It needs a
  Playable Eileen that hands her body to SH4 Refined; with an older one that version draws her itself and the rows are grey
  ("Needs a newer Playable Eileen."). Options > Controls > Room 302 > Eileen's Body: Show Body, Hide Head, Eye Height,
  Camera Ahead, Camera Feel (`[Room302] Eileen*`). The page is there only with Playable Eileen. Your values from Playable
  Eileen's ini are taken once; its file is not changed. They come from its `[Room302] FirstPersonBody`, `[Room302] HideHead`,
  `[Room302] EyeHeight`, `[Room302] BodyBack`, `[Room302] Feel`, `[Room302] HeadFollow`, `[Room302] BodyDown`,
  `[Room302] NearClip`, `[Room302] WalkPlayback` and `[Room302] SideStep`.
  With Playable Eileen v1.45.0 or newer her reaching hand and her walk come from SH4 Refined too (v3.98.0), with the rows
  Arm Reach, Arm Reach Near, Arm Reach Delay (`[Room302] ArmReach*`) and Analog Walk (`[Room302] EileenPadAnalog`) on the
  same page. Their values are taken once from its `[Room302] ArmReach`, `[Room302] ArmReachNear`, `[Room302] ArmReachDelay`
  and `[Room302] PadAnalog`. With an older Playable Eileen these four rows are not there.
- **Option 5 (Gameplay): Player and Enemies pages** (v3.25.0): Option 5 holds Item Shine, Player, Enemies and Exit;
  Enter on Player / Enemies fades to its page (like Button Config), Back / Cancel return. Player: **Movement Speed**
  (Normal, x1.25, x1.5, x2: her walk and run, the animation follows; Room 302's walk too; x2 may pass through thin
  walls), **Medallion Durability** (Normal, x2, x3, x4 against ghost contact), **Regeneration** (v3.47.0: SH4 Refined's
  own, always on the page, see the next bullet; up to v3.46.0 only while Playable Eileen was loaded, as the front end of
  its `[Defense] Regen` / `RegenRate`). Enemies: **One-Hit Kill** (Off / On: your hits, melee, guns and Playable
  Eileen's weapons, kill monsters at once; ghosts fall down for about 30 s as after any finishing blow; Walter, the
  Conjoined Bodies and the Wall boss take normal damage). Every row applies at once, turns yellow when changed and is
  undone by "No" at the Options exit. `[Gameplay]` keeps them (read again while the game runs). v3.27.0 adds a
  **Special** page (Option 5: Item Shine, Player, Enemies, Special, Exit); v3.29.0 adds rows to all three pages (below).
  Every new row defaults to Off. v3.48.0 adds the **Randomizer** folder under Special (below; its Items row defaults to
  Random); v3.49.0 adds its Monsters, Eileen Outfit and Ghosts rows (defaults This World, Random, Spots). v3.50.0 adds
  the Enemies page's **Enemy Pursuit** and **Fade In** rows (defaults Normal, Fade + Portal), the Monsters value All
  Worlds, and Option 4's **Room 302** folder (below).
- **Regeneration** (v3.47.0: SH4 Refined's own; Option 5 > Player; `[Gameplay] Regen`): Off, x1, x1.25, x2 = 15 / 18.75 /
  30 % of your max health a minute (Playable Eileen's own rates), after `RegenDelay` seconds (10 by the user's ini,
  10-120) without damage, up to full health; never while paused, in events, doors or cut-scenes, at 0 health, while you
  stand in a ghost or haunting aura, or in Room 302 while the room's own healing runs (it runs there afterwards). For
  Henry (no Playable Eileen, or its switch Off) and for Playable Eileen, also beside her own regeneration (v3.102.0; up to
  v3.101.1 the row was grey then). While hers is on (PE v1.23.2's `SH4PE_RegenActive`), Refined adds only what hers lacks
  to the chosen speed: the two are never added up, and it is never slower than hers alone. Refined's part starts after
  `RegenDelay`, hers after her own wait (60 seconds by her ini). Off leaves hers alone, and the row's line says so: "Off:
  only Playable Eileen's own slow healing." With a Playable
  Eileen before v1.23.2 the row is still the front end for its `[Defense] Regen` / `RegenRate` (v3.46). No exe patch:
  Refined's 0x4EF982 tick, heals through the game's PlayerHealAmount 0x52D1D0. Life Steal's heals go to 0x52D1D0
  directly too, except while Playable Eileen's own regeneration is in charge (then through the game's heal path, so its
  guard keeps them; Refined's part of the regeneration goes the same way then). **Limits:** no healing near a ghost aura even with the Saint Medallion worn (the aura's radius
  counts, not its damage); the rate and the wait follow the game's tick rate ([0x5D5248]), so the hidden `[Window]
  RateProbe` test mode makes them wrong, as it does for the game; a brand-new SH4Refined.ini (first install) writes
  `Regen=Off`, `RegenDelay=30` (the copy from Playable Eileen's ini is made only when an existing ini lacks the keys);
  it heals the player's body only (not companion Eileen or Cynthia).
- **Death Presence** (v3.27.0, look reworked in v3.27.1-v3.29.0; Option 5 > Special, `[Gameplay] DeathPresence` Off /
  Weak / Strong): a black-violet fog round you that drains every being in it, more the longer it stays (Weak: radius
  300, 2 % of max health a second rising to 8 % after 10 s; Strong: 400, 5 % to 20 %). A monster brought to 0 dies its
  own death; ghosts go down and stay down while inside; bosses take nothing; enemies hesitate at its edge. Companion
  Eileen takes a real haunting at a quarter of that rate and keeps out of it; Cynthia recoils (no damage); in Room 302
  it slowly clears the hauntings. The look is 3D: a floor pool reaching her feet, soft smoke puffs filling a dome to hip
  height, a black "cloak of death" from toes to shoulders that frays into the pool, violet tendrils round her body, a
  thin black-violet fiery trail behind her (v3.28.0, purple since v3.29.0), and a slowly fading stain on every being it
  wraps (fades in over about 4 s). Its sprites are depth-tested at the depth the game really stores (v3.27.3), so it
  shows at any camera distance. Each filter shows it its own way: Spirit Vision a brighter violet glow, Thermal a black
  void, night vision a pitch-black cloud with green-white filaments.
- **More gameplay rows** (v3.29.0, reworked in v3.30.0; all Off by default). Special: **After Shock** (v3.30.0, was
  After-image; Off / Short / Medium / Long: while you move, 3 / 5 / 8 crackling electric copies of you trail behind over
  0.2 / 0.35 / 0.6 s; an enemy that touches one gets the Stun Gun's own hit, then a cooldown; not in Room 302), **Echo
  Doubles** (v3.30.0, was Echo; Off / Shadow Copy / Shadow Cast: dark shadow soldiers (near-black, violet rim and eyes,
  black-violet flames) repeat your swings, stomps and shots; Shadow Copy stays beside you with a drifting random delay;
  Shadow Cast sends each shadow through smoke to an enemy on your floor while you attack, to strike it from a random
  side; enemies react to their hits but cannot target them; 75 / 60 / 50 % of your damage each for 1 / 2 / 3 shadows,
  One-Hit Kill applies, Dark Pact and Life Steal do not) and **Echo Count** (1 / 2 / 3). Enemies: **Enemy Copies** (Off
  / x2 / x3 / x4: every monster and victim of a room you enter gets copies near it; never bosses, Wall Men, Tremers or
  the story ghosts; copies are not saved and do not count for the kill rank), **Enemies Follow** (Off / Monsters /
  Victims / Monsters + Victims (v3.50.0: Victims was called Victims Only; an ini with `EnemyFollow=Victims Only` still
  reads): up to 6 monsters or copies (v3.34.0; was 3) within 800 units follow you through a door, the first after 3 s;
  never through lifts, holes or into Room 302; v3.49.0: **Victims** = only the victim ghosts (and, as with Monsters +
  Victims, the story ghosts and the ghosts' copies) follow you; monsters and their copies stay in their rooms, and any
  that followed you earlier go home at the next room load. **Limits:** the Twin Victims (08) and the Patient (11) are
  monsters to the game and stay; Victims needs the ghosts' room-rule site 0x486199 (changed by another mod: nobody
  follows, logged); a monster on its way through a door when you switch stops at once and goes home at the next room
  load), **Enemy Health Bars** (Off / Locked Target / All Near; ghosts show their down timer, bosses a wider bar;
  v3.30.0: a bevelled look with a damage chip, ghost bars that show their real health, a violet revive bar while down,
  sealed by the Sword of Obedience), **Supply Drops** (Off / Normal / Generous: killed monsters sometimes leave an item;
  v3.30.0: rolled anew after every load, New Game and game start; a rare Saint Medallion, Sword of Obedience or Ampoule
  when one of the four named ghosts or the stalker Walter is fully downed), **Enemies Return** (v3.30.0 as Revive
  Enemies Off / On; v3.56.0 Off / By Room / By World: below), **Fade In** (v3.50.0, Off / Fade / Fade + Portal, default
  Fade + Portal; the row is **Reveal Method** since v3.58.0, values Off / Fade In / Portal, the ini words unchanged: monsters and victims that appear in a room no longer pop in. Each one fades in over 0.8 s, from
  invisible to whole. That covers the room load, followers coming through the door, wanderers, Enemy Copies, revived
  monsters, and ghosts or monsters the game brings in later. The fade uses the game's own see-through enemy draw, the
  one its ghosts use when they pass through walls. A monster's shadow joins when it is half in. With Fade + Portal, a
  ghost that arrives after you entered also rises from a blood-red portal of Refined's own. Never faded: bosses, Wall
  Men, Walter, event and cut-scene figures, dead bodies, and a ghost that comes out of the game's own wall portal. A
  fading enemy acts as usual. **Limits:** a fading enemy can move and attack while see-through (the stock pop-in also
  acts at once; at 0.8 s the first attack of a follower that comes through the door may land while it is still half
  see-through); see-through, not a silhouette: the game's draw has no depth write, so during the 0.8 s a monster's far
  parts can show through its near parts, as the game's own ghosts do in walls; enemies standing in the room when you
  enter fade in while the game's own screen fade-in runs and get no portal (only ghosts arriving later do); v3.50's
  portal was Refined's own additive crimson vortex (v3.51.0: the tar portal, below; the vortex stays with the hidden
  `FadeInPortalDraw=Vortex`), depth-tested against the room, so walls hide it, and it brightens, never darkens;
  Thermal's heat redraw and Spirit Vision's glow redraw the bodies at full strength over the fading draw; first sight is
  per room visit (an enemy seen while Fade In was Off does not fade when it is switched on in the same visit; a load, a
  quick load or a door starts a new visit); without the screen effects' model hooks, or when 0x45C880 is not the stock
  code (another mod), Fade In is off, the log says why and the row says "Not available"). **Fade + Portal: the tar
  portal** (v3.51.0): a ghost that arrives while you are in the room now tears free of the game's own sticky tar portal,
  the one its victims come out of walls with: a dark blot with runny black drips, and thin dark strands stretched from
  the blot to the ghost's body that snap one by one as it pulls free. The portal sits on the wall behind the ghost (up
  to 180 units behind it, as the camera sees it), else it hangs in the air just behind it. The blot and drips are drawn
  by the game's own wall-portal draws (0x4868B0 / 0x486E80) from blocks of Refined's own, right after the game's own
  effect pass; the strands are the ghost's own (victims and Cynthia have them). The game's portal grab and damage are
  never made. The ghost is held back while the strands hold: 40 % of its speed for 1.5 s, easing to its full speed by
  2.5 s, and it cannot grab or attack you until then (Enemy Pursuit leaves it alone meanwhile). When the game's portal
  textures are not loaded (or the game's draw ever fails), Refined draws a tar portal of its own: near black with a deep
  red core, black drips, 12 strands. Fade alone and Off are unchanged; bosses, story scenes and ghosts that come out of
  the game's own wall portals are left to the game. Row description: "They fade in; ghosts tear free of a tar portal."
  **Limits (v3.51.0):** seen only in the code, not yet in the game: the game's own portal draws are called at the moment
  the game calls them (after its pass 2) with blocks of Refined's own; the first live test should confirm the look, the
  depth and the drips; the portal of a ghost far from any wall hangs in the air behind it; the hold slows the ghost's
  walk across the floor, not its animation; while held, the ghost's deferred actions are refused (its grab and attacks,
  also a state change it asked for); its haunting (the headache near a ghost) is not held back; Jasper, Andrew and
  Richard have no strands of their own: they get Refined's strands with the game's blot; a ghost the game itself sends
  out of a wall (its own portal) is let go at once and its tar portal closes. Player: **Ammo Saver** (Normal / Saver /
  Endless, pistol and revolver only), **Dark Pact** (Off / Pact x1.5 / Blood x2: your hits and the damage you take, both
  ways), **Grab Breaker** (Stock / Quick / Instant against ghost and Sniffer Dog grabs), **Tireless** (no running out of
  breath), **Life Steal** (Off / 5 / 10 % of the damage you deal to monsters heals you), **Curse Meter** (Off / On /
  Companion: Eileen's curse split into its stages, since v3.30.0 a ring of thorns; with Playable Eileen loaded, On shows
  her own curse).
- **Reveal Method's portal is as big as the one who comes out of it, and its tar sticks** (v3.58.0; the user's QA of
  v3.57: "it is smaller than the victims. Make it larger, not by stretching it, but by add to the effect with more similar
  effects on and around it. Make stretchy tar-like substance stick to the victims for a few seconds and let the portal stay
  open for that long too."). When a victim or a story ghost arrives through a tar portal, the arriving body is measured
  (its skeleton as it is drawn; Andrew's bulk, a crouching victim and Playable Eileen's world alike) and the portal is laid
  out to about 1.24 x its height: the first portal at its old size, with up to nine more of the same around it (below at
  the feet, above the head, at the sides and corners, one over the middle), each a smaller copy of the first and opening
  one after another, plus two more sets of tar blots and drips spread over the whole. Nothing is stretched: every piece
  and every blot keeps its own size. On a wall a piece that would hang past the wall's edge (a door, a corner) is left out.
  The game's own wall-portal art is used when it is loaded (as in v3.51); Refined's own near-black version otherwise.
  - Thin black strands of tar run from the portal to the body (16 of Refined's own, or 8 beside a victim's and Cynthia's
    own 32), with a blob of tar on the body where each holds on, running down a little. They follow the body as it moves,
    sag more and get thinner as they stretch and age, and hold on for 3 seconds after the body is fully in. Over their last
    second and a bit they snap one by one: the wall end whips back into the portal and the body end drops off. A strand
    pulled too far (900 units) snaps at once. The portal stays open as long as the strands hold, then closes: the pieces
    around it first, so it shrinks into its centre and fades (about 5.4 s after it opened).
  - What does not change: the arriving ghost is still slowed (40 % for 1.5 s, full speed at 2.5 s) and cannot grab or
    attack for 2.5 s, and Enemy Pursuit starts its timers when that hold ends; Off and Fade In are as before; monsters keep
    their fade (the game itself has no portal for monsters: its wall portal belongs to the ghosts' wall exits and a few
    scripted ghost scenes); a ghost that the game sends out of its own wall portal is left to the game.
  - At high frame rates the extra pieces thin first: the effect budget's spark levels (60 / 35 %) and, on their own, the
    portals whenever their drawing takes more than 8 % of a frame (0.44 ms at 180 fps): the first portal, its own blots and
    every strand always stay. A portal is no power for the budget's start step (above).
  - Also fixed: Jasper, Andrew and Richard (who have no strands of their own) got none of Refined's either in v3.57 (the
    user's log: "strands: none 0"); their strands now start once their body is drawn.
  - Hidden `[Gameplay] FadeInStrandSeconds` (3.0), `FadeInPortalPieces` (9), `FadeInStrands` (16); the first two 0 =
    v3.57's size and timeline.
- **Reveal Method's portal on the floor, the victim at its own height, every special filter** (v3.59.0; the user's QA of
  v3.58 item 9 and "Spirit Vision still uses the old portal effect").
  - **The portal stands on the floor.** The game's own floor ray (0x459490) under the arrival spot keeps the whole tar
    portal, its blots and its drips above the floor (it is moved up its plane, centred on the body otherwise); a ceiling
    over it (the collision segment 0x561CD0) keeps its top under it, and a room lower than the portal makes it as tall as
    the room allows (the first portal smaller when it must be: never squashed or stretched).
  - **The arriving victim comes out where it floats.** A victim (type 0B) still coming out of a wall by itself (its
    appearance, held at its wall point's height with its legs folded, before it rises) with no wall portal of the game's
    is kept unseen until it is out (3 s at most; it cannot grab you before), then fades in from its portal where it is; a
    victim lower than its own height (its size x 180 above the floor: the game's) is put at that height before it is
    seen. Its stock hover is kept.
  - **Every special filter.** Thermal Vision: the portal is a dark, cold void (no heat), the ghost stays cold; a ghost that
    arrives while Thermal Vision hides it still opens its portal and is held, and switching Thermal Vision off no longer
    makes the room's ghosts arrive again. Spirit Vision: the portal (its pieces, drips and sticky strands) is spirit-blue
    tar in Spirit Vision's own pass (a dark-blue fill, a glowing ragged rim; behind walls dimmer), and the game's own wall
    portals look the same (v3.17's crimson vortex is gone). Night Vision / Night Mono: the tar is amplified with the
    filter's colour and grain. Hidden `[Gameplay] FadeInSpiritLook=0` = v3.58 under Spirit Vision.
- **Spirit Vision: a gate into the spirit world** (v3.60.0; the user's QA of v3.59: "portals in the screenshot look low
  quality and rudimentary in Spirit Vision"). Under Spirit Vision every tar portal (Reveal Method's, and the game's own wall
  portals that victims come out of) is one gate over the whole portal instead of v3.59's spirit-blue discs and drips: a void
  that darkens the edge world behind it (darkest just inside its lip), a pale core under two slow counter-turning spirals of
  spectral blue, broken rings that keep falling into it, a ragged pale lip that crawls and stands a little in front with
  tendrils curling off it, wisps spiralling in and embers drifting out toward the camera. Refined's sticky strands are pale
  spirit threads with a light running along them to the body. Behind a wall only its lip and swirl show, dimmed. The effect
  budget thins it (at most 2,800 triangles a gate); more than three at once share the detail. Thermal Vision keeps the dark,
  lifeless tar portal; Night Vision / Night Mono show the tar as a dark stain with their grain; without a filter the tar
  portal is as before. Preview: `staging/v360_feedback/w6_portal/preview_fi360/portal_spirit_sheet.png`.
- **Spirit Vision's portal filled** (v3.61.0; the user's QA of v3.60, improvement 4). The gate is one dark disc, filled: the
  spirit world behind it is gone, its soft edge swells into pale tendrils that curl out of it, and the victims' spirit
  threads rise out of the dark (dark at the portal end, their light coming up along them). No pale middle, no ring; a faint
  deep blue sheen at most. Behind a wall: a faint blue disc and its tendrils. Thermal Vision, Night Vision / Night Mono and
  no filter keep the tar portal. Hidden `[Gameplay] FadeInSpiritLook`: 1 (default) the filled disc, 2 = v3.60's open gate,
  0 = v3.58's vortex.
- **The arriving victim's legs settle** (v3.60.0). A victim's legs hang on two chains that trail its hips under gravity (the
  ghost framework's "arms", 0x469EE0 - 0x46B10F). v3.59 lifted a low arrival to its float height at once and left the chains
  where they were, so they sprang after the body (the Randomizer's Building World victim in the Subway restrooms, lifted
  66 u: "legs go crazy at first"). Now the lift moves the legs with the body, and for 0.6 s after the ghost is held their
  motion is cleared every tick; then they swing freely. One verbose line an arrival.
- **A Quick Load while a portal is open no longer faults** in the game's own portal draw (v3.60.0): its textures are checked
  each frame before it is called (v3.59 caught the fault at 0x42AAC8 and used Refined's own draw for the rest of the
  session).
- **Enemies Return** (v3.30.0 as Revive Enemies; v3.56.0: Off / By Room / By World): when killed monsters come back.
  **Off** is the game's own rule: a killed monster lies dead until you leave its world through the hole, and comes back
  at your next visit; some stay dead for good (Twin Victims, about 1 Tremer in 10, and old bodies the game's record pool
  reuses), and about 4 Tremers in 10 stand again at the room's next visit. **By Room** (v3.30 - v3.55's On): a room's
  killed monsters and its killed copies stand again each time you enter the room. **By World**: killed monsters stay
  dead for the rest of the world visit (Tremers too) and all stand again when you enter the world again (through Room
  302's hole, or when the story moves you to another world). A load (Quick Load, the Load Game list, a Continue) is
  never a room change or a world entry by itself: a Quick Save and Quick Load brings nobody back early, and a save made
  in the world keeps its dead as they were when you saved (killed after the save: standing again after the load, as that
  save had them). Never returning: bosses, Walter, the Wall Men, Wheelchairs, the victims' ghosts (they never die; their
  own down countdown), story ghosts, and the rooms of story events (logged once each). Enemy Copies' copies follow their
  room: By Room brings a room's killed copies back with it; By World and Off keep them dead until you leave the world.
  Revived kills count for the ending's rank (copies never do). The world-visit rule is the one the Randomizer's Reroll
  Visits uses (`src/worldvisit.inc`).
- **After Shock lets you see the player in the over-the-shoulder camera** (v3.56.0; the user's request 9). In the
  Shoulder camera the trail of a run lies between the camera and the player, and every copy there was added over her
  body until she turned white. Now a copy that is nearer the camera than the player and covers her on screen keeps only
  30 % of its light (the nearer and more centred, the dimmer; the streaks along her path the same). Copies beside her on
  screen (when she strafes, turns or side-steps) and copies behind her keep their full glow, and the game's own cameras
  show the trail exactly as before. The size of "her" on screen is read from the body drawn that frame, so it fits
  vanilla Henry (broader) and Playable Eileen alike. The change fades in and out over 0.2 s when the camera switches.
  The stun is not changed: copies still stun what they touch, however dim they are drawn.
- **The powers step down when 120 fps or more cannot be held** (v3.56.0; the user's request 10). At a gameplay rate of
  120 frames a second or more (a true logic rate: every frame that runs late slows the game), the effect budget now
  counts a frame as late from 6 % over its time (was 25 %) and acts within about a second. First it thins the sparks,
  arcs and smoke of the powers (After Shock's lightning, sparks and streaks, Death Presence's trail fire and wisps, Echo
  Doubles' light look) to 60 %, then 35 %, before it touches any body redraw (the v3.35 levels follow, as before; their
  numbers 1 - 9 are now 3 - 11, the log names each). When frames run late while the powers cost little processor time
  (their graphics-card cost cannot be measured), it tries a step and keeps it only if the frames get at least 3 %
  shorter within 1.5 s; otherwise the step is taken back at once and not tried again for 20 s (then 40, 80, up to 120
  s). Everything comes back after a calm stretch. What a power means is never thinned: After Shock's copies and stuns,
  Death Presence's fog and its drain area, Echo's shadows' bodies (by these new levels) and Ghost Teleport's fade (it
  draws nothing extra) stay. Below 120 fps the budget works exactly as in v3.55. When nothing is left to shed, the log
  says so, and the frame-rate guard (above) then lowers the rate without waiting.
- **Powers starting together at 120 / 144 / 180 fps** (v3.58.0; the user's v3.56 QA item 13). When two or more powers
  (Echo Doubles, After Shock, Death Presence, Ghost Teleport's fade) start within a second of each other at a high frame
  rate (you turn them on in the Options, or come back to them after a long while), the effect budget thins them at once
  instead of after late frames, then brings them back a level every half second while the frames hold. They build up
  over a few seconds; the game no longer runs in slow motion while the budget catches up (the log's case: about 11 s of
  slow motion in v3.57, under 1 s in the simulation). Frames that run far over step the budget every quarter second (was
  one level a second). When the budget has nothing left to thin, the rate guard judges the last second of play (was two
  windows of 3 s) and steps 180 -> 120 (-> 60) at once. As before: never across a load, a pause, a capture, a door or the
  game out of front; back up after 10 minutes clean at a room change; `[Window] FrameRate` never changes. Reveal Method's
  portals are no power: they have their own limit (below). Hidden `[Graphics] EffectBudgetQuick=0` = v3.56's budget and
  guard.
- **Enemy Health Bars: which enemies get a bar** (v3.52.0; Option 5 > Enemies > Enemy Health Bars). A bar is drawn only
  for an enemy the game itself draws in this room: not for one that is still on its way in, hidden or a placeholder (the
  states 0, 0x0D, 0x0E and 0x0F of the enemy's work; the game's own draw test 0x45CA40), and not for one whose position
  is the origin, parked away (y 65536 or more) or not a number. This removes the bars that floated over the player in
  tiny rooms (the Building World elevators, the Subway's driver's cab 2:0F): they belonged to victims' ghosts that
  Enemies Follow had let into a room the game keeps them out of. The same rule keeps bars off a Gum Head under the
  floor, a Wall Man inside the wall and Walter before he comes out. A ghost that Enemy Pursuit keeps calm keeps its bar
  while the game draws it. **Bosses:** the bar of a boss (Walter, the Conjoined Bodies, the Wall boss) shows whenever
  the boss is up and in view, at any distance, in Locked Target too; when a body's top is above the screen and its
  middle is on screen, the bar sits at the top edge. Verbose lines for every refused bar and each boss's first bar;
  `tools\logcheck.py` sums them (`enemy health bars: ...`). No new ini key, no exe patch. **Limits (v3.52.0):** D1's
  cause (Walter's missing bar) is not proven from the 2026-11-26 log; the two likely causes (All Near's 3D distance, a
  bar above the top of the screen) are fixed and the boss line shows which it was; a ghost that
  follows you waits outside the Subway's room 2:0F and the Building World's elevator (v3.99.0: the game's arrival code finds
  no wall there, so it stayed invisible on the player for the visit); at most 32 enemies tracked, the nearest 8 bars drawn.
- **Enemy Health Bars: no bar before the body, Walter downed** (v3.58.0). A bar shows only for an enemy the game really
  draws: never at the spawn points of enemies that are not out yet (the Subway's first dogs before their cut-scene, any
  enemy whose task draws nothing yet). With Reveal Method's fade the bar fades in with the body. **Walter downed keeps
  his bars**: knocked down (even at 0 health), Walter keeps his bar at any distance, with the violet revive bar under it
  counting down the game's own time until he gets up (the stalker in the second half: 0.5 - 60 s; the final Walter after
  the eighth spear: 3 - 5 s). While he plays dead (he waits for you to come near) the countdown is not drawn. Only his
  death or a script takes the bar away.
- **Enemy Health: the bar above the head** (v3.59.0). The bar sits above the top of each enemy's head. Each kind of enemy
  has its own head height, measured from the game's own models, so tall heads such as the Twins, Cynthia's ghost and
  Andrew no longer have the bar across their faces. No bar sits lower than before.
- **Walter's bars while he stays down** (v3.59.0). If you hit Walter again while he lies at no health, he stays down until
  he has healed to full, about two minutes. His health bar and the violet revive bar now stay up for the whole time: his
  health bar fills as he heals; the revive bar drains to the moment he gets up.
- **Enemy Health under the special filters** (v3.59.0). The enemy bars are drawn after the Filter, so the HUD stays
  readable; under each special filter they now wear that filter's own look, mixed by Filter Strength (Low 35 %, Medium
  65 %, High and Ultra the full look; the Night Visions' scan lines and grain stronger at Ultra):
  - **Thermal Vision**: the fill is a heat scale (red at the empty end, orange, yellow, white-hot when full), so a monster
    losing health cools; the lost part turns cold blue; the empty part is the cold world's navy. **The victims get no
    bar**: their ghosts give no heat (by the same rule that hides their bodies: every enemy Thermal Vision hides,
    `ThermalGhost` / `ThermalNotGhost` included).
  - **Spirit Vision**: a pale flame with tongues flickering up from the fill: monsters a pale soul-fire gold, the victims
    spirit blue, the bosses Walter's red fire, the bar outlined in the edge world's blue-grey; the revive countdown spirit
    violet, the Sword's seal pale glowing silver. Ghost Teleport's fade turns her soul fire spirit blue.
  - **Night Vision**: phosphor green with a faint bloom, the amplifier's scan lines and grain; the victims paler.
  - **Night Mono**: the same in greys, lighter scan lines and grain.
  - Every other filter (and None) keeps the bars as before. The curse ring keeps its own colours. The powers already had a
    look per filter and keep it (Echo Doubles, After Shock and Death Presence; Item Shine is drawn before the Filter, so
    every filter paints it). Hidden `[ScreenEffects] FilterThemes=0` = v3.58's looks.
- **Enemy Health: taller, creepier bars with a look per special filter** (v3.60.0; replaces v3.59's mixed looks). The enemy
  bars are taller (x 1.6: 11 px at 1080 lines, 15 at 1440) and creepier, in Silent Hill 4's grime, and sit a bit higher
  over every enemy (+ 18 world units, Walter + 30 so his revive bar clears his head; a screen margin of 1.4 %):
  - the casing is rusted iron with corrosion and rivets; the empty part stained, dried-blood plaster; the fill raw flesh
    with bruises and a vein that throbs on a heartbeat that quickens as the health drains; a torn edge with blood drops
    where the fill ends; the quarters cross-stitched with sutures (a boss's tenths threaded too); a victim's ghost cold
    ectoplasm with a drifting streak (no pulse, no blood); the lock marks bone diamonds; the revive bar a thin rust frame.
  - **Under the special filters** each has its own built look at every Filter Strength (Low and Medium look as High; at
    Ultra the Night Visions' scan lines and grain are stronger): **Thermal Vision** a heat-camera instrument (a cold steel
    casing, the fill in isotherm bands, a temperature scale and a white-hot cursor, the lost part cold blue, a steel
    reticle; **no bar for the victims**); **Spirit Vision** soul fire with no box (a wavering spirit outline round an ink
    haze, monsters gold, victims spirit blue, bosses Walter's red fire, flickering tongues and smoke, ghost glyphs at the
    quarters on a slow breath); **Night Vision** an amplifier display (lit segments, phosphor brackets, scan lines, a slow
    refresh roll, grain, a green bloom); **Night Mono** the same in white phosphor without the bloom. Every other filter,
    and None, shows the new base look. The curse ring keeps its own look.
  - Hidden `[ScreenEffects] BarLook=0` = v3.59's bars in full (size, place and filter looks). Draw only, no exe patch.
    Mockups: `staging/v360_feedback/w4_bars/hb360_bars_*.png` (the dll's own triangles).
- **Enemy bars behind bodies** (v3.62.0; the user's v3.61 QA, issue 6). An enemy's health bar is now hidden where you (or
  companion Eileen, or Cynthia) stand in front of it, cut cleanly along your outline, under every filter (none, Thermal
  Vision, Spirit Vision, Night Vision, Night Mono) and every bar look. A monster between you and the camera keeps its bar
  over you, and a bar is never hidden behind its own monster. The curse rings are never hidden. How: the bodies are marked
  in the stencil (bits 0x40 / 0x20 / 0x10; Item Shine keeps 0x80) from the scene's own depth before the light grid (Depth of
  Field's frame hook 0x4EFBCA, which is in whenever Screen Effects is), and each bar is drawn with a stencil test; no new
  exe patch. Hidden `[ScreenEffects] BarBodies=0` = v3.61.
- **The Sword of Obedience keeps its victim** (v3.59.0). A victim pinned by the Sword of Obedience stays pinned with its
  Sword when you leave the room and come back. This also holds for the Randomizer's victims and for victims that followed
  you into a room the game keeps ghosts out of (exe site 0x465123, the game's own ghost gate's call, byte-checked; hidden
  `[Gameplay] PinnedGhostsStay`). Enemies Return no longer takes a pinned victim away.
- **A pinned ghost comes back with its files** (v3.60.0; the 10:40 crash of 2026-11-28). A ghost pinned by the Sword of
  Obedience in a room that is not its own (a victim that followed you, a ghost the Randomizer drew) lies pinned there with
  its Sword when you come back: its files are loaded at the room load, before the followers' files, and the game makes it
  only with its files in memory (v3.59 made it without them, and the game crashed when you walked back in). If its files
  do not fit this time (the file memory is full), the ghost is not made this visit; its record and its Sword stay, and a
  later visit brings it back. A ghost copy that followed you and was pinned there is made pinned again with its Sword (the
  Sword no longer stands alone); with Reroll By Room an Extra Enemies copy pinned in its own room keeps the type it was
  pinned as. A guard in the game's ghost arm code (exe site 0x482A38, byte-checked; hidden `[Gameplay] GhostArmGuard`) lets
  go of an arm whose model has no bones instead of crashing.
- **A lost display device no longer crashes the texture loads** (v3.60.0; the 09:35 crash of 2026-11-28 on the Load
  screen, a monitor unplugged). A bank texture that cannot be locked gets a scratch block instead of a write through a
  garbage pointer (the three bank loaders' lock calls 0x42AB31 / 0x42AC84 / 0x42AD51 and their unlocks, byte-checked, all or
  nothing; hidden `[Graphics] TextureLockGuard`).
- **Followers after a Quick Save and Quick Load** (v3.59.0). Enemies the Randomizer made into another kind that followed
  you into a room are back after a Quick Load (or a load from the Load Game list) and keep following. The game's save stays
  as the game makes it: Refined keeps them in its own side file `save\SH4Refined_follow.dat`, beside the followers it kept
  already.
- **Followers keep their places through a load** (v3.60.0). Monsters, copies and ghost copies that followed you stand where
  they were, facing the way they faced, after a Quick Load, a Load or a Continue (v3.59 put a ghost copy back at the door it
  came in by, and Spawn Site moved the room's monsters and victims to their sites again). With Spawn Site on, every monster
  and victim the save holds stays where the save had it; one the save does not hold (made fresh) still starts at its site.
  A ghost that followed you into the room and had stopped pursuing you comes back too.
- **The door chase by distance** (v3.60.0). An enemy follows you through a door only when it was near enough when you
  left: its distance across the floor plus twice its height difference within the sense range (2500 units; Relentless 4000,
  Forgetful 1800; ghosts 3750 / 6000 / 2700), and on your floor (a storey up or down = no; ghosts pass through floors). A
  monster that "saw" you from farther away, or from another floor, did not see you. The farther it was, the later it comes:
  1.5 s more per 1000 units (at most 9 s more) on top of the 3 s (+1.5 s each) of before; a pursuer in another room comes as
  from the edge of its range. Under Relentless a monster that already pursues you follows from any distance. Five hidden
  keys (`[Gameplay] FollowSenseRange`, `FollowSenseRangeGhosts`, `FollowDelayPer1000`, `FollowDelayCap`,
  `FollowHeightWeight`); `FollowSenseRange=0` / `FollowSenseRangeGhosts=0` = v3.59.
- **Ghosts that follow you through a load, and ghosts lying down** (v3.61.0; the 18:03 crash of 2026-11-28 and "the ghosts
  would not follow me"). A victim's ghost (or a story ghost) that followed you into a room it is not from comes back there
  after a Quick Load or a Load only with its files: Refined reads them again at the load, and every ghost Refined lets into
  a room must have its files there. v3.60 let such a ghost in without them, and the game crashed (2026-11-28, 18:02:55). A
  ghost that cannot get its files keeps its pursuit and comes through a later door. Under Enemy Pursuit Relentless a ghost
  you knocked down keeps pursuing you; the game keeps a ghost knocked to 0 HP down for 10 to 20 minutes, and a downed ghost
  that follows you into another room waited out that down unseen. Now it gets up to follow you after 20 seconds in your
  room (hidden `[Gameplay] FollowDownWait`; 0 = the game's own wait). In its own room a downed ghost still lies down as the
  game says. The log names every following ghost at each door: came in, lay down, on its way, or never in the room.
- **Pinned copies stay pinned** (v3.62.0; the user's v3.61 QA 21; Gameplay > Enemies > Enemy Copies). A ghost copy you pin
  with a Sword of Obedience stays pinned with its Sword: when you leave the room and come back, also when its original is
  not in that room (a copy made beside a victim that followed you, a copy whose original went elsewhere), after leaving the
  world and coming back, and after a Quick Save / Quick Load or a Load Game (Refined keeps the pinned copies of each save in
  `save\SH4Refined_pins.dat`, next to the followers' file; the game's save is unchanged). Its home room does not make it
  again while it lies pinned elsewhere. The game holds at most 18 Sword pins: a copy pinned beyond that gets no pin from
  the game and is not kept (the log says so). Every pinned copy that is not kept gets one log line with the reason. Hidden
  `[Gameplay] PinnedCopiesStay=0` = v3.61.
- **The copies of ghosts draw their types too** (v3.62.0; issue 7; Randomizer > Enemies). With Enemies = Same World / All
  Worlds, the copies Enemy Copies makes of a victim's ghost or a story ghost (Cynthia's ghost, Jasper, Andrew, Richard) draw
  their own types like the monsters' copies (the same seed and Reroll); the ghost itself never changes. A drawn type whose
  files cannot be loaded keeps the ghost's type; a pinned copy keeps the type it was pinned as; a copy made later beside a
  victim in another room takes the same draw when its files are there. Hidden `[Randomizer] GhostCopies=0` = v3.61.
- **Wandering monsters** (v3.62.0; the user's v3.61 improvement 1). The circling and the walking into walls are mostly the
  game's own steering, the same at every frame rate: a wandering Gum Head always veers to the same side and turns at only
  60 degrees a second, so a crawl of 400-550 units a second can circle a goal that lies off to its side; a Twin Victim whose
  path through the room fails walks straight on; randomized types and moved spawn spots make this more common. What SH4
  Refined changes: **followers face you** (a monster that follows you through a door is turned to face you as it comes in,
  so its own eyes find you); **the wander watch** (every wandering Gum Head and Twin Victim is watched: no headway to its
  goal for 2.5 s, or a failing path, is logged, one summary line per room visit, and a stuck Gum Head is sent on to a new
  goal by its own next step); **five frame-rate fixes** (the Gum Head's idle fidget, two poses of the victims' ghosts'
  approach, the Wheelchair's two rocking idles: five random checks made every tick now hold their 30 Hz chance at 60 / 120
  / 180; exe sites 0x49AAC1 / 0x4B093F / 0x4B0A1F / 0x4CACF3 / 0x4CAD3A, the compare's constant pointer, all or none).
  Hidden `[Gameplay] WanderWatch` / `WanderUnstick` / `WanderTrace` / `FollowFace`, `[Window] RateRolls`.
- **Enemy Pursuit and followers across saves** (v3.50.0; Option 5 > Enemies, `[Gameplay] EnemyPursuit`; a new row under
  Enemies Follow): how long the enemies that follow you keep track of you. **Relentless**: as v3.38 - v3.49: once a
  monster spots you in a room it follows through your next door however far away it is, and every pursuer pursues you
  for the whole world visit. **Normal** (default): a monster follows you through a door only if it sensed you (came near
  you, saw you, or was hit) in the last 10 s of play before you went through. A pursuer lying down when you leave (you
  downed it and ran) stays behind. A pursuer that does not catch up with you for 2 doors in a row stays where it is.
  Ghosts sense you through walls (every ghost in the room still pursues), but a downed ghost stays behind too.
  **Forgetful**: as Normal with 4 s and 1 door. An enemy that lost track of you stays in its room and lives by the
  game's own AI; it can spot you again. **Followers survive a save and its load**: the pursuers, the followers on their
  way through your last door, the victims' ghosts with you, and the copies that followed you come back after you load
  that save (Load Game, Quick Load, the death Continue), in the room where they were when you saved. Refined keeps this
  in its own file `save\SH4Refined_follow.dat` (the game's save files are unchanged; the last 64 saves with followers
  are kept). A save made before v3.50, or without followers, loads as before. Exe sites 0x4FC1A4 / 0x4FC6ED (the
  snapshot's EnemyManagerSave / EnemyManagerLoad calls), byte-checked, all or nothing (hidden `[Gameplay]
  FollowSaveFile=0` leaves both stock). **Limits:** a follower whose monster the Randomizer changed is left out of a
  save by the Randomizer's save filter (as in v3.49): after the load it is back at its own placement as placed and does
  not pursue; a copy that followed you comes back with the state it had when it came into the room (a standing monster
  copy: its place and health at the save); the ghost copies' kept states in their own rooms are still dropped at a load
  (they come back fresh); only the last 64 saves that had followers keep them, an older one loads as before; the side
  file is matched by the save's content: two saves made at the same moment share one entry (they hold the same state).
  **Inside the room too** (v3.51.0; v3.50's rules acted only at doors: a monster or a victim's ghost that had spotted
  you chased you for as long as you stayed in the room). With Normal or Forgetful, **monsters** (Hummer, Gum Head,
  Sniffer Dog, Twin Victim, Wall Man; their copies too) that are chasing you and have not sensed you for **10 s**
  (Forgetful **4 s**) give up and go back to their own routine: the Hummer flies off to wander, the Gum Head stands or
  crawls about, the Sniffer Dog gives up the way it does on its own and wanders (its own short cool-down before it can
  sniff you out again), the Twin Victim wanders, the Wall Man sinks back into its wall. "Sensed" = you are within its
  sense range with nothing in between (a line test against the room's walls), or close to it, or you hit it. One that
  lies down while you walk out of its senses forgets you at once. With Forgetful it also ignores you for 3 s after
  giving up, unless you hit it or come within 500 units. Afterwards it can notice you again by the game's own rules.
  **Victims' ghosts** sense you through walls, so they go by distance and time instead: one farther than **2500** units
  from you for **12 s**, or chasing you for **25 s** without touching you, gives up, floats back towards the spot it was
  made at and rests for **8 s**; a hit, or you within 400 units, ends the rest. After the rest (v3.52) it stays calm
  until it senses you again: you within 2000 units (the game's own sight range) with nothing between, or a hit, its
  touch, you within 400. **Forgetful (v3.52)** lets them go much sooner: a ghost gives up when it is farther than
  **1200** units for **3 s**, after **8 s** of chasing without touching you, or when you are **out of its sight for 3
  s** (a wall or other collision between you and it); it rests **15 s** and then stays calm until it senses you again
  within 1200 units (or a hit, its touch, you within 400). While resting or calm a ghost cannot dive into a wall to come
  out next to you: such a dive is set back to its idle float (on Normal too), and ghosts are never handed to the game's
  own rules by the quick re-notice guard. A calm ghost does not follow you through the next door. A ghost that Fade In's
  tar portal holds (below) is left alone until it is free: its timers start then. One that gave up and has not taken the
  chase up again does not follow you through your next door. **Relentless** is the game's own behaviour (nothing changes
  inside the room). Never touched: anything that holds you or is attacking (grabs, the Hummer's latch, bites), enemies
  lying down, pinned ghosts (the Sword), bosses, the story ghosts (Cynthia, Jasper, Andrew, Richard, Walter), event
  spawns, the Tremer (it never chases: it only bursts when you are near). Description lines: "Normal: unseen 10 s, they
  quit, in rooms too." / "Forgetful: unseen 4 s, they quit, in rooms too." Hidden `[Gameplay] PursuitInRoom=0` = v3.50
  (doors only). No exe patch: only stock functions are called. **Limits (v3.51.0):** not run in the game yet: the
  per-family states come from the decompilation (matched code for most; the Twin Victim's wander, the dog's hunt and the
  ghost's homing are read from unmatched code); the victims of types 0x0C v1 / 0x0D v1 (they run Cynthia's and Jasper's
  code) keep the v3.50 door rules; Gum Heads on a wall perch and the floor Wall Man keep the game's own chase; a dive
  that has already reached its wall node (its portal open) cannot be set back and still ends the rest (rare); the
  set-back writes the idle float's step after EnemySetAiState (matched code, no live run yet); a calm ghost floats
  towards its spot without its idle poses; the sight test is one straight line (glass or thin props may read as a wall);
  the sense test has no view cone (a monster gives up a little later than the game would, never earlier); if the game
  keeps noticing a monster right after it gave up (twice), Refined leaves that one to the game for the room visit
  (logged; never a ghost since v3.52).
- **The randomizer's victims follow too** (v3.58.0). With the randomizer's Enemies on Same World or All Worlds a monster's
  placement can become a victim's ghost. Such a victim now follows you through doors (Door Chase Victims or Both) and is
  judged by Pursuit inside the room exactly as the game's own victims are (the male victim 0B; the 0C / 0D victims chase
  by the game's own rules in the room, as the stock ones). v3.56 / v3.57 left them out ("of no following kind"). A copy
  of Extra Enemies drawn as a victim's ghost follows by the ghosts' rule as well (and gets a bar only once it is drawn).
  The log now says, at the next door, what became of the ghosts that followed you into a room (came in, still arriving
  through the walls, never in the room).
- **Ghost Teleport** (v3.43.0; Option 5 > Special, `[Gameplay] GhostTeleport`, default Off): press Run + Action together
  to warp like ghost Richard (his sound, his see-through fade: 0.5 s out, the warp, 0.5 s in) behind an enemy, or ahead
  the way you face. v3.49.0: **keep both held to keep warping**: the next warp starts as soon as you have faded back in;
  no cooldown (the hidden `GhostTeleportCooldown` is 0 now, was 3 s). A warp never takes you across or into the trigger
  zone of a story event the game would still play when you walk there (a cut-scene box, a walk-in trigger): such a spot
  is refused and nearer spots are tried; it never starts while a door, a room change, an interaction or a screen fade is
  under way. No exe patch. **Limits:** a zone whose own condition would not fire it is kept out of all the same (more
  refusals, never fewer); a room that keeps the screen partly faded in play would refuse every warp (none known; the log
  says "the screen is fading"); while held, Run makes her run during each fade-out and the next spot is searched from
  where she is then; No Clip can still walk around an event trigger through walls. v3.50.0: **behind the enemy you
  face**: the standing enemy nearest your facing inside +-35 degrees, from up to 5000 units (was the nearest one within
  2500, wherever it stood); never another enemy (if no spot behind it is free, no warp). With no enemy in that cone the
  warp goes **ahead, through walls**: past a wall, a turnstile, a fence, a counter or a gap in the floor, onto the
  nearest spot behind it where you can stand (the game's floor, room for your body and head, inside the room, not into
  the next room, not across or into a story event's trigger) and that a route of the room reaches (its floor is reached
  from one of the room's doors, or from a place you stood in this room). Nothing in the way: up to 800 units ahead as
  before. During the fade-out a press of Action no longer opens an examine message that calls the warp off. Row
  description (Off): "Warp behind the enemy you face, or ahead through walls." **Limits (v3.50.0):** the floor map holds
  one floor per 60 u cell: where two floors lie over each other, a spot on the one reached later is refused (never
  accepted wrongly); a spot past a wall that only a locked door or a scripted event leads to still counts as reached
  when the door's point is on that side; a barrier lower than 60 u is stepped over by the floor map (the player climbs
  40 u stairs), and a thin rail between 60 and 110 u above the floor with nothing below it may let the map pass under
  it; after a warp through a wall your companion (Eileen, Cynthia) stays on her side until she finds a way or a door
  takes you both; the first through-wall try in a big room may take a few milliseconds more while the floor map is built
  (up to 3000 cells at the press, 600 a tick through the fade-out, 3000 more at the warp); a mouse left click during the
  fade-out can still open an examine (only the pad / key presses are taken back). **Only enemies in the open**
  (v3.51.0): the enemy she faces counts only when nothing of the room stands between her and it: a wall, a prop, a
  turnstile, a counter, a fence or a window is "collision in the way". An enemy seen only through collision, one inside
  a wall, or a victim / story ghost coming through a wall (its own wall portal open) is skipped: she warps behind the
  next enemy in the cone that she has a clear line to, and with none she makes the normal warp ahead (through the wall
  onto playable floor, or up to the wall), exactly as with no enemy in front of her. Hidden
  `GhostTeleportBehindCollision=1` gives v3.50's rule back. **Limits (v3.51.0):** the test is one straight line from her
  chest to the enemy's chest (and, on one level, a low line 60 u above the floor for turnstiles and counters); on
  another level (stairs, a raised floor, more than 40 u up or down) only the chest line is tested, so a low rail between
  her and an enemy on another level does not count; characters never block the line (an enemy behind another enemy still
  counts); a ghost counts as "in its wall" while its own wall portal is open (opening, or up to about a second after it
  came out), even if part of its body is already in the room. **Every landing is proven** (v3.52.0): behind the enemy
  she faces, ahead the way she faces and through a wall, every landing spot passes the same test by the player's own
  collision and walking rules. Her body (three spheres from her knees to her head) must touch no wall or prop there, and
  the room's floor map must reach the spot. v3.43 - v3.51 tested only the floor and a line of sight for the warps behind
  an enemy and ahead, so a spot 20 u from a wall could put her body inside it (the user's v3.51 QA: stuck in a Water
  Prison wall). **Freed from a wall:** for one second after every warp her body is watched; if it stays inside collision
  for 0.15 s, she is moved to the nearest proven floor cell within 480 u. A warp that starts while she is stuck inside a
  wall and finds no other landing moves her to that cell too. No new row or ini key. **Limits (v3.52.0):** in a room
  without a solid map (tree2), or if another mod changed the collision functions, no landing can be proven and every
  warp there is refused ("the landing cannot be proven"); spots near walls are refused more often (her body needs about
  70 u of clearance); the floor map is built at the first warp of a room visit of any kind (about 10 - 25 ms once);
  being freed is checked only after a warp (up to three seconds while she stays stuck): stuck at another time, warp
  again or use No Clip; the move keeps her facing and picks a cell at least 70 u from every enemy. Ghost Teleport's body
  proof (the room's tree2 collision) and Enemy Pursuit's line test (the mover line 0x454000) are separate tests and both
  stay.
  **A clean fade** (v3.58.0): the see-through fade showed dark lines (her lashes and the edges of her hair as dark
  strips, lines along the seams of her neck, shoulders and waist). The fade used ghost Richard's own draw on her model,
  which gives every texel the fade's transparency (the cut-out parts of her lash and hair textures drew as dark strips)
  and writes no depth (every layer of her model blended: the overlaps where her body parts meet and the hair over the
  scalp showed twice). Now her body and weapon are drawn after the room's other characters, on a depth pre-pass, with
  one blend of her nearest surface and the texture's own transparency (the game's pixel shader 5): no strips, no seams,
  and an enemy behind her stays visible through her. Her real-time shadow leaves half way through the fade-out and comes
  back half way through the fade-in (the rule of Reveal Method's fade). **Under Thermal** her heat body fades with her
  (a see-through heat body at her opacity, one layer; it was solid at full heat over a half-gone body); **under Spirit
  Vision** her soul fire fades out with her and comes back at the landing (it stood in the air where she vanished);
  Night Vision and the other filters work on the finished picture and need nothing more. One exe call is hooked for it
  (0x4EF905, the call to the actor models' draw, byte-checked). Hidden `[Gameplay] GhostTeleportFadeDraw`: 2 Clean (the
  default), 1 one pass (no strips, the layers stay), 0 v3.57's look. **Limits (v3.58.0):** while she fades, particles
  and effects drawn behind her (fog sprites, sparks, blood mist) are hidden inside her outline instead of showing
  through her, as behind her solid body (enemies and the room are not: they are drawn before her); her shadow cannot
  fade by degrees (one stencil mask holds every shadow), so it goes at half; under Spirit Vision the embers her soul
  fire had already thrown fly on for a moment after she vanishes; `GhostTeleportFadeDraw` 2 needs the start (with 0 or 1
  at the start, a 2 set later draws one pass until the game is started again).
  **Across heights** (v3.59.0): the user asked for warps "on the Z axis pretty far. Enough to transcend or descend those
  circular stair cases or the building world stairs." With no enemy she faces, the floor the way she faces decides: when
  it rises (she faces up the stairs: two steps or more within 400 u) she warps **up a level**, when it falls **down a
  level**, when it is flat the warp is exactly v3.58's. The landing is the farthest floor in height within the reach
  (hidden `[Gameplay] GhostTeleportHeight`, 1700 u: one turn of the spiral staircase and a full storey of the Building
  World stairwell, measured in the game's own map files), within the warp's reach ahead of her (800 u) or straight above
  / below her. Every landing is proven as before (her body free, the game's own floor and room to stand, the room's box,
  door lines and walk-in event zones, on the room's floor map) and must be floor she can walk to from where she stands;
  the warp passes the floors between, as it passes walls. For this the room's floor map now keeps every floor over a
  spot (the spiral's coils, the stairwell's storeys; it kept only the first one) and which of them are walkable from
  each other. Hold Run + Action to climb or descend storey after storey. No new row; Henry and Playable Eileen alike.
  **Onto the stairs** (v3.60.0): the user found that "some stairs are very narrow, and this prevents easy teleportation.
  Allow teleporting to stairs too!" Before, a warp landed only on floor at her own height (within 40 u) or on a whole other
  storey; a step one riser up was neither, and the game's "room to stand" test never fit a tread. Now, with no enemy she
  faces and no storey to warp to, she walks the way she faces in her mind, 20 u at a time by her own walking rules, up to
  the warp's reach (800 u), ending at a wall, a railing, a drop or a door, and lands on the farthest step she reached, her
  feet on the step. A step is proven like any landing (her body free, the game's own floor under her feet, room to stand on
  the tread: the game's 0x458F00 with a step of 10, the room's box, door lines and walk-in event zones, the floor map).
  Facing a railing beside a flight, the warp through walls takes the nearest step past it (at most 400 u up or down,
  walkable from where she stands). Steep flights are on the floor map now too. Flat floors and the storey warps are as in
  v3.59 (a storey still goes first on a long flight). Hidden `[Gameplay] GhostTeleportStairs=0` = v3.59. No exe patch.
  **Down over an edge** (v3.61.0; the user's QA of v3.60: "hard to Z teleport downwards"): facing a railing, a low wall or
  the edge of an upper floor with a lower floor beyond it now warps her down a level, past the edge, the way facing a
  falling flight always did. It needs a void past the edge over a floor 150 u or more below hers that she can see over (her
  chest line clear); a solid wall is no edge. The landing is proven as every level landing (the game's floor ray and
  collision, her body, the room's door lines, walkable from where she stands): never into the floor or under the room. If
  her own floor goes on again within 300 u past the void (a gap she may want to cross), the warps across go first and the
  warp down only when they find nothing. Hidden `[Gameplay] GhostTeleportEdge=0` = v3.60.
- **Randomizer** (v3.48.0, first part; Options > Option 5 Gameplay > Randomizer, a folder under Special;
  `[Randomizer]`): randomizes the **item and weapon pickups** lying in the worlds, from one seed kept in SH4Refined.ini.
  Every change applies **at the next room load** (the next door). Nothing goes into your saves: a save made with the
  Randomizer loads fine without it, and a pickup you took stays taken. **Items**: Off (the game's own pickups),
  **Shuffle** (the items of each world visit trade spots: the same number of each item and weapon as the game gives) or
  **Random** (each spot draws an item as Supply Drops does: common ammo and Nutrition Drinks, less often Medical Kits
  and Holy Candles, now and then Saint Medallions, Ampoules, Silver Bullets and Swords of Obedience; about one spot in
  25 a weapon, and a spot that held a weapon a weapon every other time); default Random. **Specials** (v3.56.0; was Keep
  Specials, turned round): **Off** = Holy Candles, Saint Medallions and Swords of Obedience stay where the game puts
  them (their spots and items leave the pool), **On** (default) = they are drawn with the rest. The specials are exactly
  these three; weapons belong to Items (Henry's weapons that lie on their own move with Items whatever Specials says);
  key items, memos and files, and every pickup that runs an event of its own never move, with any setting. **Room 302
  Items** (v3.56.0): Room 302's own pickups, independent of Items: **Off** (the game's pickups), **Shuffle** (Room 302's
  own pickups swap spots) or **Random** (default: each of its spots draws an item). **Reroll** (v3.56.0,
  `Reroll`): when Random draws again. **By Room** (default): a new draw each time you enter a room. **By World**: one
  draw for a whole visit of a world, and a new one when you enter that world again (through the hole, or when the story
  moves you there); Room 302 is a world of its own here. Shuffle always makes one new arrangement per world visit (a
  room keeps its items while you stay in that world). **A load is never a visit:** a Quick Load, the Extra Menu's Load
  Game, the title's Load and Continue after a death never count as entering a room or a world, so loading a save made in
  a room shows the same untaken items again, and a sneaky Quick Save / Quick Load cannot reroll anything; a save of
  another world, loaded this session after you were in that world, takes back that world's last visit; a world not
  visited since the game started gets "the seed's own" draw, the same for every load (the world-visit rule is the one
  Enemies Return uses, `src/worldvisit.inc`: a load is the game's own signal, its enemy manager reset by every save's
  apply). **The seed**: the number every choice comes from, shown in small grey type under the Randomizer page's
  description (only while a Randomizer row is on). It has no row of its own any more (v3.56.0: no Seed / New Seed rows).
  Set another one in `[Randomizer] Seed` to replay a run; 0 or missing rolls a new one at the next start. **A pickup
  looks like what it gives:** the model on the ground, the "Take the ...?" prompt and what lands in the inventory all
  follow the new item (the model comes from the item, the prompt and the gift from the item's own pickup script; a
  weapon spot gets the matching pickup record for its new item). **Weapons:** Henry's weapons that lie on their own (27
  spots, among them the weapon row of the Subway's first room) join the pool, and any spot may now hold a weapon. Random
  never draws a weapon you already have (the game would not show it) and never the same weapon twice in a room. The
  Pistol and the Steel Pipe of Room 302, the Torch, the Chainsaw of a New Game+ in the Forest and every other weapon
  pickup that runs an event of its own stay where they are; the Steel Pipe, the Spade, the Cutter Knife and the
  Stun Gun never move (their models load only in their own rooms); no story event needs a weapon. **Never randomized:**
  key items, memos and files, Eileen's weapons, broken golf clubs, and every pickup that runs an event of its own (22
  scripted consumables among them). The pool: the 137 plain pickups (pistol bullets 46, Nutrition Drink 40, Holy Candle
  16, Medical Kit 12, Saint Medallion 8, revolver bullets 5, Ampoule 4, Sword of Obedience 4, silver bullets 2; 18 of
  them in Room 302) and the 27 weapon spots. No exe code patched: the room script's item and pickup-record words are
  patched and restored around the room's build (the room-load hook 0x4F0AF8 that Enemy Copies uses). v3.49.0 adds
  monsters, Eileen's outfit and ghost spots (the next bullets; v3.56.0: Enemies and Spawn Site). **Limits:** changes
  apply at the next door, never in the room you stand in; with Reroll By Room, leaving a room and coming back
  rerolls its Random items (a load does not); the visit counts live in memory: after a restart a loaded save shows its
  world's "seed's own" draw until you next enter a world; weapons can come **early**: the Chainsaw (or another strong
  weapon) can lie in one of the first worlds' spots, which makes the game easier (there is no separate weapons switch
  yet: Specials does not hold weapons back, only Items Off does); Random gives no guarantee of any item (a world may get
  fewer Swords of Obedience than ghosts to pin, the log says so for each world visit, or more healing than the game
  gives; Shuffle keeps each world visit's own counts); Random does not ask which guns you have for ammo (Revolver or
  Silver Bullets can lie in a world before you own the gun); Shuffle can move a weapon you already own onto another
  spot, which then shows nothing (as the game does with a weapon you have); a model can look odd where the game placed a
  small item (a Chainsaw where a box of bullets lay in a drawer); if another mod changes the room-load site 0x4F0AF8 the
  rows say "Not available" and nothing is randomized, and a script word that is not the stock value (another mod) is
  left alone.
- **Randomizer: Enemies** (v3.49.0 as Monsters; v3.50.0 All Worlds and saves; v3.56.0 renamed Enemies, with the victims'
  ghosts; Options > Gameplay > Randomizer > Enemies, `[Randomizer] Enemies`): **Off**, **Same World** (default) or **All
  Worlds**. At every room load of the monster worlds each monster of the room's script rolls its own type (a mix per
  monster, any strength), from the same seed as the items. **Same World**: among the monster types **and the victims'
  ghosts** this world places (both of its visits) or this room has loaded; **All Worlds**: among every monster type and
  every victim's ghost of any world. The files of a type the room does not hold are loaded at the room load (at most 16
  extra files a room, 30 MB of file memory kept free; a type whose files do not fit stays as placed). **The victims'
  ghosts** (v3.56.0): a monster may become one of the game's six victim ghosts (the four male victims, type 0B, and the
  two victims 0C v1 and 0D v1). It is then the game's own victim ghost: it floats, passes walls, the Sword of Obedience
  pins it, it is never killed (no kill, no ending's kill rank), and it may follow you through the rooms of its world the
  way the game's victims do (never into another world). Two of them are kept out until the story allows them: a male
  victim's ghost never appears in the **Water Prison** before you have its first secret-number memo (the game's own code
  marks that memo as found when such a ghost appears there: story flag 2D3), and the **old man's ghost** (0D v1) never
  appears before you have met him in the **Forest** (its appearance sets the Forest's flag 23B). Which ghosts each world
  places itself: the Subway three (0B two looks, 0C v1), the Forest four (0B three looks, 0D v1), the Building three (0B
  two looks, 0D v1), the Apartment three (0B, 0C v1, 0D v1), stage 8 one (0B); the Water Prison and the Hospital none
  (with Same World their monsters roll among monsters only). **Never** a target: the story ghosts (Cynthia, Jasper,
  Andrew, Richard: their creates and routines run story events), the Patient, Walter, Wall Men, Wheelchairs, mm (its
  files exist only for its own rooms). **The victims themselves keep their own ghosts** (each victim exists once per
  world and is placed in several rooms); Spawn Site moves them. Everything else of Monsters stays as it was: games
  played from saves roll too (the game's own records adopted), the Subway's first Sniffer Dogs roll once their cut-scene
  is over, a roll of the monster's own type rolls once more (hidden `MonsterRollAgain`), the bone / enemy-list /
  hit-shape budgets, a walker (or a ghost) at a Hummer's spot on the floor under it, nothing randomized written into a
  save (a monster made a ghost is left out of the save as every randomized monster), off while the cheat table's Enemy
  Randomizer is on. **Reroll** applies: By Room (default) = the room's monsters roll again at every room entry;
  By World = a monster's record keeps its type for the world visit (as v3.55's Change Each Visit Off); a load never
  rolls them again. **This Room** is gone (v3.56.0): an ini value This Room or This World reads as Same World.
  **Limits:** a ghost outside its own world may be silent (the game's sound tables are per world; logged once per type
  and world); a room whose monsters became ghosts cannot be cleared by killing; Enemy Copies makes no copies of a
  monster made a ghost, and Enemies Follow / Enemy Pursuit leave it to the game's own ghost rules.
- **Randomizer: the dead stay dead; Extra Enemies' copies randomized** (v3.58.0; the user's v3.56 QA item 12).
  - **The dead stay dead.** A reroll redraws *what* stands where, never *whether* the dead are back: Enemies Return alone
    decides that (Off: the game's own rule; By Room: back at each room entry; By World: back when you enter the world
    again; a load is never an entry). A monster lying dead in its room keeps the type it died as until Enemies Return
    brings it back, then it is drawn anew. One killed for good by the game (its kill bit) stays as placed and is never
    made. A body whose type cannot be made in the room any more (its files, Enemies Off) stays dead, its placement empty. A
    save keeps a randomized body dead too: after a load it is not shown and does not stand (the save keeps it as the
    game's own kill bit). Items work as before: a picked-up item stays picked up, whatever the reroll draws for its spot.
  - **Extra Enemies' copies are randomized too.** With Enemies Same World or All Worlds every copy of a randomized room's
    monster draws its own type by the same rules and seed (Same World: the world's types; All Worlds: any; never a Tremer,
    which Enemy Copies does not copy; the victims' ghosts by the story rule; Gum Heads only with a crash guard: Playable Eileen's, or since v3.90.0 Refined's own).
    Their files are loaded with the room; a type whose files do not fit leaves that copy its original's type. With Spawn
    Site On each copy stands at a site of its own. Copies of an enemy the Randomizer leaves alone (bosses, story and event
    enemies) are copies of their own type. A killed copy stays dead by the same Enemies Return rule, whatever it was drawn
    as. Copies still come at the next room load (the Options lines no longer say "Next room.").
  - **Copies never crowd out real enemies' records.** The game keeps 64 enemy records for the monsters left in rooms you
    left. A room's copies are made only while its exit can still write every real enemy's record without taking a record
    of this world (the game's own first choice, an old world's left-over record, may go): else that room gets fewer copies
    (the log says so). Hidden `[Gameplay] CopyRecordGuard` (1; 2 = free slots only, 0 = v3.57).
  - **Stages with no pickup models** (v3.58.0, MN358): a stage that loads no pickup model files (item_model.bin /
    wp_model.bin are not both in the world's file list: the story interludes, stages 10 and 11 in the v3.57 log) keeps its
    pickups as they are by design: v3.58.0 logs a plain line once per stage a session (v3.48 - v3.57 wrote an ANOMALY
    line); `tools\logcheck.py` reports it under the randomizer line as "left alone by design" and does not count either
    form as an anomaly.
- **Randomizer: Eileen Outfit** (v3.49.0; v3.50.0 every outfit, a draw per room, ghost spots you can see; Options >
  Option 5 Gameplay > Randomizer). **Eileen Outfit**: Off or **Random** (default). Random dresses **companion Eileen**
  in an outfit drawn at random among **every** outfit the game has for her: her Dress and the **Nurse** outfit (v3.50.0:
  no unlock needed any more; there is no third companion outfit). With **Reroll By Room** (the default) she gets
  a new draw at **every room load** of her world (the first room of a world visit keeps the draw made as the world
  loaded; never more than two rooms in a row in the same outfit, so you see her change); with Reroll By World one
  draw per world visit, the same for this seed. The switch happens as the room is built (the game rebuilds her model in
  every room): she is never left invisible, and in a room whose files hold only one of her models she wears that one.
  **The final fight** keeps the outfit of its world visit (no draws in the room-by-room walk to Walter). Her cutscene,
  peephole and door-viewer models follow as they follow your own choice (`[EileenOutfit] Cutscenes`). A choice
  in the floating menu (Her Outfit) holds until the next world visit (no room draws meanwhile). Off (or a world
  without her) puts back the outfit you set (`[EileenOutfit] Outfit`, or the floating menu); the Randomizer never writes
  that key. Needs the outfit engine (`[EileenOutfit] Enabled 1`, the default). **With Playable Eileen:** the player's
  own outfit belongs to Playable Eileen; this row changes the companion only. The v3.49 - v3.55 **Ghosts** row is
  **Spawn Site** since v3.56.0 (the next bullet). No exe code patched. **Limits:** only two companion outfits exist
  (Dress, Nurse): a room draw is a coin with a cap of two rooms in a row alike; in the rooms whose own file list brings
  her model (6:43 in the Apartment World; 7:10 and 2:55 have it from the world list too) she wears the model that room
  loads, and Random puts the set outfit back there (as v3.49); a save made while Random dresses her as the Nurse records
  "Nurse worn" as your own choice Nurse does; Random keeps both outfit models in memory in her worlds (about 0.7 MB).
- **Randomizer: Spawn Site** (v3.49.0 as Ghosts Spots; v3.56.0 Spawn Site for every enemy; Options > Gameplay >
  Randomizer > Spawn Site, `[Randomizer] SpawnSite`): **Off** or **On** (default). On: every monster and victim ghost a
  room places starts at a random site of its room, drawn again as the Randomizer's Reroll rule says (a load never
  draws new sites). **Monsters** stand on floor you can walk to: a map of the room's floor is flooded at the room load
  from its doors and from where you come in, by the player's own walking rules (Ghost Teleport's floor map); a site is
  never inside a wall or a prop, has room to stand, and is at least 800 units from where you come in and 400 from every
  door (monsters do not wait at the door); sites are 250 apart. A Hummer flies at its own height above its site, a
  monster Enemies made a ghost takes a ghost's site. **Ghosts** (the victims, 0B / 0C v1 / 0D v1) start anywhere inside
  the room's bounds (its collision box) in x, y and z: on any storey of the room, at their own height above the floor
  there, never inside geometry, at least 600 units from where you come in (never inside you) and from another ghost's
  place. A monster or victim the game remembers in this room (its record, from your last visit or your save) starts at
  its site too; one you knocked down or pinned stays where it lies. With **Enemies**, a monster's new type is rolled
  first and the site follows that type. **Kept as placed:** Wall Men, bosses and boss rooms, Wheelchairs, the story
  ghosts, event monsters before their event (the Subway's first dogs before their cut-scene), a Tremer that keeps its
  room box, a monster whose record is in another room (it is not made here), Room 302 and the final stages. Enemy Copies
  stand beside their moved original; a monster that follows you through a door arrives at the door as before. No exe
  code patched; nothing new in saves (a record moved with its site is saved where it stands, as any monster that walked
  there). **Limits:** a room without collision data has no floor map (its monsters keep their spots, logged once); the
  floor map takes at most 40 ms at a room load (a few ms in the rooms measured by Ghost Teleport); a big monster can
  stand in a narrow corridor of the room; a ghost site inside the room's box but outside its walls (an L-shaped room)
  comes through the wall, as the game's victims do. The old `[Randomizer] Ghosts` value is read once (Spots = On) and
  written as SpawnSite.
- **Blood Colour** (v3.25.0): Option 3's Blood Colour has 10 values: Red, Green, Purple (the game's, unchanged), Yellow,
  Orange, Pink, Blue, Cyan, White, Black. They tint the blood spray, the drops' floor splashes and the pools under dead
  enemies (the game's own three blood effects; bloody textures and haunting blood are not part of the option). The
  value is saved in the game's own settings like the stock one: a save made with a new colour shows a wrong colour /
  label in the game without SH4 Refined until Blood Colour is set again there.
- **Screen Effects** (v3.15.0, revised in v3.16.0): in Options > Option 3, Left / Right on Noise Effect still
  switch the game's noise Off / On; Enter fades to a Screen Effects page (Subtitle Style opens the same way, like
  Button Config): Noise Strength (Low, Normal = the game's, High, Very High: the game's own grain and dust), Noise Type
  (Stock, Fine, Coarse, Film, VHS, Scan Roll; the Rain of v3.26.0, rain on glass, drops that refract the scene and catch the
  light, some sliding down at random angles in jerks and leaving thin water trails that break into beads, is a Lens Effect since v3.93.0), Noise Colour (Stock, Mono, Full Colour, Red, Green, Blue, Amber,
  Sepia: combines with every type) and Filter; the grain and the filter preview live on that page, over your own
  `SH4Refined\custom\preview\preview.dds` picture if there is one (the first pause in gameplay saves one automatically; nothing is shipped).
  Filters: None, CRT, Vivid, Sepia, Old Film (animated: sparse dust and scratches, burnt edges, a slow soft brightness drift; v3.23.0: the picture no longer
  shakes; v3.77.0: no more brightness flicker), Night Vision (green, soft
  corners, lights flare), Night Vision Mono (greyscale, lights flare), Thermal Vision (named Thermal before v3.59.0; v3.22.0: a cold world of navy, blue and
  cyan where lamps are never hot, and every living body (you, your companions, enemies, the trapped Cynthia behind the
  Subway train door) glowing red, orange, yellow and white over it, with warm fading footprints; v3.23.0: bodies are
  solid and hidden behind walls, doors and each other as in the normal picture (v3.24.0: also you with the camera close,
  and no cold / hot flicker); dead enemies cool slowly
  (v3.21.0); ghosts and victims give off no heat and are invisible), Spirit Vision (v3.17.0, was Ghost Vision: a black
  world of edge lines; ghosts glow through walls (v3.23.0 white; v3.26.0 blood-rooted: a pale core bleeding into
  crimson, a crimson aura on the body, and blood seeping, dripping and falling to the floor where the veins grow;
  `SpiritGhost=White` gives the white look back); v3.22.0: hauntings reach out with dark, wet veins that crawl onto
  walls and floors and hold on with sucker mouths, pulse as they feed, snap and re-grow, and latch onto you, coiling round
  your limbs, when you come close (the Saint Medallion makes them let go in a shower of gold sparks); v3.23.0: the veins
  grow out of the ghost's own body, are outlined by a dark crimson glow so they read on the black world, let go of anchors a
  wall now hides, up to four latch onto you, and when a ghost is knocked down they pull back into its lying body and grow
  out again over the last seconds before it rises (a ghost pinned by the Sword of Obedience keeps none); wall blood portals
  glow; Holy Candles pulse a wide gold glow slowly with a fast thin ring that travels further; the Saint Medallion glows at
  your chest while you wear it; Eileen's curse fit shows its sickly area; living monsters carry an ember-coloured soul fire
  at the heart that dies down slowly after death, Walter a large red one, you a white-gold one that shrinks as your health
  falls (v3.23.0: current / max HP), people (escort Eileen, also through the Room 302 peephole, Cynthia, the trapped
  Cynthia and other living people) a white-gold one (v3.24.0), ghosts and wheelchairs none) and Vignette. Each filter has a fixed strength. Filters show in gameplay, real-time cutscenes (row Cut-scenes:
  On / Off, v3.22.0) and under interaction text (the text stays on top, unfiltered). v3.22.0: the picture the game freezes
  for the pause menu, the item ring, the map and Options is taken with the filter on, so they show the filtered scene with
  its auras, soul fires and heat (menus stay clean); the item ring's description darkens only its own box. On the Screen
  Effects page the filter covers only the preview picture (the scene you paused in, when opened from a pause), the text
  sits on dark panels with a black outline (v3.22.0; v3.23.0: the outline no longer pushes rows and values off the page).
  v3.28.0, Spirit Vision: the crimson haunting tendrils of ghosts, the possessed companion Eileen and the wheelchairs all
  grow from one round black heart at the source's chest (a beating crimson rim; v3.29.0: an opaque black-hole fill), and
  the soul fires are living flames (flicker, rising embers, smaller as health falls, a flare and wild lashing when hit,
  guttering out like a real fire at death; companions' fires never go out). v3.29.0, Thermal: no more blue flicker on
  bodies in rooms that keep the 3D depth (Building World 2nd).
  Kept in `[ScreenEffects]`.
- **Thermal Vision** (v3.59.0; Effects > Filter). The filter is called **Thermal Vision** (the ini word stays `Thermal`).
  **Walls hide heat:** in rooms with lights the game's light grid (drawn after the 3D scene) wrote its own depth over the
  whole screen, so a body behind a wall, a door or furniture still glowed through it (rooms without such lights, like
  Building World 2nd's alley, were always right). While Thermal Vision is on, the grid now draws with the game's own "no
  depth write" switch (exe site 0x4EFBDC, byte-checked; hidden `[ScreenEffects] ThermalTrueDepth`), so the scene's depth
  stays and a monster round the corner shows no heat until it comes into view; half behind a door, only its visible half
  is hot. Death Presence, Echo Doubles and After Shock stop at walls under it the same way. **Footprints by who walks:**
  Henry leaves boot soles (heel, the arch cut in on the inside, the ball, the toe), Eileen her heeled shoes (a narrow sole
  and the heel's dot behind it); Playable Eileen's live model switch changes the next prints (read from the body's hip
  bones). Left and right prints mirror each other, point along the walk and fade over 6 s; furniture, doors and walls hide
  them as they hide the bodies. Escort Eileen and Cynthia leave heels, Walter boots, the walking monsters the old ovals.
- **Thermal Vision and Spirit Vision, v3.60.0.** **Footprints last twice as long** (12 s; a ring of 256 prints) and **every
  monster leaves prints of what it walks on**, placed where its foot, hand or paw comes down (read from its bones): Gum
  Heads bare feet with five toes, the Twin Victim the palms and fingers of the great hands it walks on, Sniffer Dogs four
  paws, Walter and the Patient shoes, the Tremer a smear of its belly, the Wheelchair its two wheel tracks; Hummers, the
  victims' ghosts and the hanging final boss leave none (a type whose bones do not fit falls back to the stride rule,
  logged). **The heat stays exactly on the bodies:** the heat body is drawn on the very pose the game drew (Playable
  Eileen's breast and hair motion is no longer stepped twice, the blink is kept), so it no longer shimmers beside her and no
  part turns blue, also in a pause or a prompt (hidden `[ScreenEffects] ThermalPoseKeep`). **The final boss:** the ropes,
  hooks and rings that hold the hanging Conjoined Bodies are metal and rope, only faintly warm; its flesh stays hot (hidden
  `ThermalBossMetal`). Under Spirit Vision its blood-red soul fire is on its body (bone 10, where the spears go), no longer
  on the blood-pool contraption below it. Spirit Vision's count line is written at most 6 times a room visit, with one
  summary per room (the logs were 530 - 820 KB an hour).
- **Thermal Vision's prints, v3.61.0.** **Footprints drawn as the body part:** every heat print now looks like what made
  it: a bare foot shows its heel, the outer arch, the ball and five toes; a shoe (Henry, Walter, the Patient) a treaded sole
  and a separate heel; Eileen's heeled shoes a narrow sole and the heel's tip; a Sniffer Dog's paw its pad, four toe pads
  and four claws; a Twin Victim's hand its palm, the finger joints and the thumb; the Tremer's belly a streaked smear its
  body's width; a wheelchair two treaded tracks. Left and right prints mirror, each turns with its step (feet a little
  toes-out), and its size follows the monster. Each part is hottest in its middle on Thermal Vision's palette (orange to
  yellow) and cooler at its rim (red, purple); as a print ages its rim fades first and its middle cools before it goes
  (12 s). Each print is one small textured quad from an atlas the mod draws once at run time (no art files; hidden
  `[ScreenEffects] ThermalPrintShapes=0` = v3.60's shapes). **Prints where the foot or hand is:** a print made at a step
  lies under the foot, paw or hand that is down at that moment (the player: the ankle that is down; a monster: its lowest
  contact bone), not on a line beside the walker (hidden `ThermalPrintAnchor=0` = v3.60). **No flash at the unpause:**
  closing the pause no longer draws the filter a second time over the paused picture for one frame (under Thermal Vision
  the heat bodies turned pale for that frame; under the other filters the picture flashed doubly filtered).
- **Thermal Vision's prints, v3.62.0.** **Footprints behind see-through models**: footprints now show behind fences,
  railings and glass, as Item Shine does since v3.60. A print used to be hidden whenever the game's collision stood between
  the camera and it, and a fence's or a railing's collision hull blocks the view test even where you can see through it.
  Now the picture decides: whatever is drawn in front (a fence's wires, a wall, a door, furniture, a body) covers the print
  pixel by pixel, and the gaps show it. Solid walls still hide prints. The pause picture and the Effects page's Thermal
  preview show the same prints. **Footprints pause with the game**: the prints' 12 s fade now runs only in play and
  real-time cut-scenes. It stops in the pause, the map, the item screens, memos, Options, the save screens and the examine
  text, so after a pause every print is as fresh as when you paused. Loading a save (Load Game, Quick Load, Continue), the
  end of a session and a new stage (Room 302 and a world) clear the old prints. Hidden
  `[ScreenEffects] ThermalPrintSeeThrough` / `ThermalPrintPause`.
- **Spirit Vision: the hearts filled** (v3.61.0; the user, 2026-11-28: "fill in the hole of the victims red/black aura").
  A haunting victim's heart, where its tendrils start, is filled with dark red matter veined in black, its middle glowing
  with each heartbeat; no black hole and no thin red ring (Blood and White alike). Hidden `[ScreenEffects]
  SpiritHeartFill=0` = v3.60's black disc and rim ring.
- **The Saint Medallion and the Holy Candle under Spirit Vision, v3.62.0** (the user's v3.61 QA, improvements 3 and 4).
  **The Saint Medallion** is a holy ward round you while you wear it:
  - a seal of light on the floor at your feet: two rings with a band of runes turning slowly, an eight-pointed star turning
    the other way, and a faint pool of light;
  - two tilted sigil rings round your body (waist and shoulders), turning in opposite directions while their tilt drifts;
  - soft gold-white rays that wax and wane round the medallion on your chest;
  - motes of light drifting up past you in slow spirals.

  All of it breathes with one slow pulse (4.8 s). When the medallion holds a haunting off, the ward flares: brighter,
  turning faster, longer rays, and shock rings pushed out across the floor. In Room 302's first-person view only the floor
  seal and the motes show (the camera is at your head).

  **A Holy Candle** is a fixed holy flame in an ethereal mist:
  - a warm pillar of light rising from it, with the light flowing upward;
  - a glowing, flickering flame;
  - sparks rising and cooling from white to orange to red;
  - a soft floor mist spreading out in all directions to the candle's reach (400 units: where its protection ends), in
    three drifting layers: amber to rose near the floor, rose to violet above it, violet to pale blue on top. Its pattern
    flows outward, it breathes, puffs of it rise and drift away, and it parts round you as you walk through it. Its edge
    is soft and wandering: there is no ring.

  The pillar shortens as the candle burns down. **When a ghost comes into its reach**, the pillar dances and bends as if
  disturbed and the flame lashes. Flames and embers fly wildly out of the mist, spiral up far higher than the sparks and
  fade. The mist churns, rises and warms. Warm and saturated, with no lines or runes, it never looks like the medallion's
  white-gold ward.

  **Thermal Vision:** a placed candle's flame is hot (white and yellow at the flame, heat rising and wavering above it).
  Like the footprints, walls hide it. The medallion adds no heat: your body is already hot. Under None, the colour filters
  and the Night Visions, both stay as the game draws them.

  Bounded: at most 4,000 triangles a frame for all holy light together. The ward takes about 1,100 (1,350 while it
  flares) and a candle about 825. Every candle keeps at least its low detail: with many candles, or when the effect
  budget is deep, the farther ones get fewer segments. The motes and sparks follow the budget's spark level.

  Hidden `[ScreenEffects] HolyLook=0` gives v3.61's look back (a gold glow, halos, a thin ring and orbs);
  `HolyHeat=0` turns the candles' heat off.

- **The Spirit Vision key** (v3.62.0; the user's v3.61 QA, improvement 5). In play, **G** (or both strafe buttons
  together: LB + RB on a pad, Q + E on the keyboard, as bound in Buttons) flash-fades the world into Spirit Vision: a
  white-gold wash swells from the middle of the screen (0.14 s), Spirit Vision comes in at its peak, then the wash falls
  away over 0.6 s while a shimmering ring of light runs out to the corners and the plain world drains out of the spirit
  world. The same press runs it backwards into your own Filter. The flash takes the colour of the looks it joins (Night
  Vision's green, Thermal's white-hot, Spirit Vision's pale blue). Gameplay > Powers: **Spirit Key** (a folder in
  v3.64.0; its rows are **Spirit Key** Off / On, **Duration** (Off = until pressed again, 10 / 20 / 30 / 60 s: it fades
  back by itself) and **Cooldown** (Off / 5 / 10 / 30 / 60 s; a press meanwhile shows "Spirit Vision rests: N s"). Only
  in play (never in a menu, a pause, a message, a cut-scene, a movie or the Game Over screen); every clock counts play
  time only. A cut-scene, the end of a session, a load, the title menu, Options opening or Spirit Key Off end it at once
  (no flash). Your Filter is never changed in the ini: Options shows and keeps your own. With Filter = Spirit Vision the
  key says so and does nothing. No exe patch (three reads byte-checked: 0x554230, 0x4F82C0, 0x407010). Hidden:
  `[Gameplay] SpiritKeyBind` (G; F1-F12, A-Z, 0-9 or None), `SpiritKeyPad` (1; 0 = no strafe chord). A key that is
  Refined's or the cheat table's (F5, F6, F7, F9, F10, F11, F12) or that you bind in Buttons is not used (logged); the
  strafe chord still works. The holy light (above) fades with Spirit Vision when the key fades it.
- **No Filter on the Game Over screen** (v3.60.0; Effects > Filter). The Filter (every value, the four special filters
  included) is not drawn on the Game Over screen, nor on the ending's results and its save screen (the game state machine's
  end state, [0x1236D54] = 2); it comes back with play or the title menu. The death fade before Game Over already ends on
  black under every filter. Hidden `[ScreenEffects] GameOverFilter=1` = v3.59.
- **The special filters never go below High** (v3.60.0; Effects > Filter Strength). Under Night Vision, Night Mono, Thermal
  Vision and Spirit Vision, Low and Medium act as High (the game, the Effects pages' preview, the pause picture, the enemy
  bars' looks): the row shows the strength in use (High or Ultra) and its arrows pick only High and Ultra; High's line reads
  "High: special filters use High or Ultra."; your stored Low or Medium is kept for the other filters, and pressing an arrow
  on the row while a special filter is on stores the value you pick. Hidden `[ScreenEffects] FilterStrengthFloor=0` = v3.59. (v3.83.0: the six special filters, with Memo Sketch, always use Ultra and the row is locked; the same hidden key turns this off.)
- **Item Shine through see-through models** (v3.60.0; Gameplay > Items > Item Shine). The game's wall test for the shine
  is collision, not sight, so an item behind a collision hull with no drawn surface (the subway escalator's collision over
  its handrail, glass, railings) was hidden while in plain view. Now such an item is tested against the scene's own depth
  before the light grid (a stencil mark, bit 0x80, at Depth of Field's frame hook 0x4EFBCA, which is always in place, Depth
  of Field on or off; cleared again after the shine) and shines where no drawn surface is in front of it: a drawn wall,
  door, pillar or body still hides it, pixel by pixel. Hidden `[Items] ShineSeeThrough=0` = v3.59.
- **The Effects page's preview shows every filter** (v3.56.0; Options > Effects). From a pause, Thermal now shows the
  paused scene's living bodies hot (dead ones cooling red, the footprints) over its cold world, and Spirit Vision the
  ghosts glowing through the walls, the soul fires, the haunting auras, portals and veins over its edge world: in the
  frame the pause picture is taken, each look's own parts are drawn once and kept on the GPU beside the picture (nothing
  read back; the pause picture itself is unchanged). The pause menu shows them too when the filter was changed in
  Options. With no paused game (the title menu) the page shows SH4 Refined's own small scene instead of the F7 picture,
  which may hold nobody: a dim room with a window, a lamp, a door and a cabinet, a standing figure and a ghost half
  behind the cabinet, all drawn by Refined (no game art). Thermal shows the figure hot with fading footprints (the ghost
  is cold: unseen), Spirit Vision the ghost glowing through the cabinet and the figure's living soul fire; CRT, Vivid,
  Sepia, Old Film, the night visions, Vignette, Film Grain, Bloom (the window and the lamp), Colour Grading, Depth of
  Field and the Otherworld Lens all work on it. The scene is drawn only while the page is open (a few draws).
  `PreviewScene=Picture` keeps the F7 picture first (and the Filter row's " F7 in play: new preview." sentence);
  `PreviewLayers=0` turns the pause layers off. The capture frame's extra draws never count as a late frame for the
  effect budget or the rate guard. Not in the previews: Death Presence, Echo and After Shock (the Powers' own looks); a
  pause taken under Thermal has no ghosts in its Spirit Vision preview (Thermal hid them from that frame).
- **Preview Off / Stock / Live** (v3.58.0; Options > Effects > Preview). What the Effects pages (Effects, Film Grain >,
  Depth of Field >, Shadows >) show behind them:
  - **Off**: no preview at all; a plain black background on every preview page (v3.77.0; before, the game's own menu
    background; also no split preview on the Shadows page). The filters still apply in play.
  - **Stock** (shown as **On** since v3.77.0; the ini still writes `Stock` and reads `On` too): always the stock picture, on the title menu and in a pause (a pause shows the picture, not the paused
    scene). The filter is drawn over the picture: Thermal shows its cold heat palette over the whole picture and Spirit
    Vision its edge world (a picture holds no bodies to heat and no ghosts to glow).
  - **Live** (default): the stock picture on the title menu; in a pause the paused scene with Thermal's hot bodies and
    Spirit Vision's ghosts and soul fires (as v3.56.0). Room 302's pause is a pause too.
  - The stock picture is the file `SH4Refined_preview_stock.dds` in `SH4Refined\data\preview\` (the installer places the user's F7
    picture of 2026-11-26 there; it is never inside winmm.dll). F7 never overwrites it. Without the file: Live shows the
    F7 picture `preview.dds` on the title menu, else SH4 Refined's own drawn scene (v3.56.0); Stock shows the drawn scene.
    F7 in play still saves `preview.dds`; the Filter row's second line "Press F7 in play for a new preview." shows only
    where F7 changes what the page shows (Live, outside a pause, no stock picture).
  - The Shadows page keeps its rule with every Preview value: with Shadows Off its split preview shows no real-time
    shadow (unless the paused room is one the game keeps them in), and with Preview Off there is no split preview.
- **Environment and Fog have their own preview rule** (v3.86.0). These two pages show the picture plain, and a special
  filter only on a row that changes how it looks. The Fog rows and Darkness show on the shipped picture. Under Live, a
  pause also shows changes of Fog (and of Depth of Field on its own page) when the scene's depth was kept. See "Details for v3.86.0".
- **F7 keeps Thermal Vision's heat and Spirit Vision's flames with its picture** (v3.59.0). A picture holds no bodies, so
  until now Thermal over the stock picture showed only its cold palette and Spirit Vision only its edge world. F7
  (PreviewKey) now also saves, beside its picture, the two layers a pause keeps for the Effects page: `preview.heat` (the
  living bodies redrawn hot, their footprints) and `preview.spirit` (ghost glow, auras, portals, the soul fires), both at
  the picture's size, lossless (runs of black and the lit pixels; typically a few hundred KB each). The picture is taken one
  frame after the press (that frame's bodies are collected for the layers); a picture with nothing hot or no soul in view
  leaves that layer out. The picture's DDS header carries a stamp that its layers carry too, so layers are only ever laid
  over the picture they were taken with.
- **The stock picture uses its layers** (v3.59.0). The Effects pages lay a picture's own layer over it under Thermal Vision
  and Spirit Vision, as they lay a pause's: the stock picture `SH4Refined_preview_stock.dds` with
  `SH4Refined_preview_stock.heat` / `.spirit` (Preview Stock, and the title menu under Live), and F7's `preview.dds` with
  `preview.heat` / `.spirit` (Live without the stock picture). The layer is loaded when the page asks for it and released
  when the page closes. Night Vision, Night Mono and the other filters show their look over the picture (no layer).
  **How to make the stock picture's layers** (once, after installing v3.59.0): (1) in play, with Eileen in view where you
  like the picture, press **F7** (the save sound); `SH4Refined\custom\preview\` then holds `preview.dds`, `preview.heat` and
  `preview.spirit`, and the log says `F7's look layers for preview.dds: heat saved preview.heat (...); spirit saved
  preview.spirit (...)`; (2) optional check: `py -3 -I tools\pvlayer_check.py "<game folder>\SH4Refined\custom\preview\preview.dds" --expect both`;
  (3) the next install promotes the set to stock (`preview.dds` -> `SH4Refined_preview_stock.dds`, `preview.heat` ->
  `SH4Refined_preview_stock.heat`, `preview.spirit` -> `SH4Refined_preview_stock.spirit`, copied together: the stamp pairs
  them). F7 never overwrites the stock picture or its layers by itself. Until then the current stock picture (taken with
  v3.58, no stamp) shows Thermal Vision's palette and Spirit Vision's edges only.
- **F7 makes your own preview picture** (v3.60.0; the user's QA of v3.59: "does not seem to replace our stock image").
  F7 (PreviewKey) no longer writes PreviewImage: it saves your own set, `SH4Refined_preview_mine.dds` with
  `SH4Refined_preview_mine.heat` / `.spirit` (Thermal's hot bodies and Spirit Vision's flames of that frame, as v3.59),
  and from then on **Preview Stock** (and the title menu under **Live**, and the Shadows page's still picture) shows your
  picture with its layers, at once and after a restart. The shot is taken at the press (one frame later, as v3.59) and
  put in place when you **let go** of the key: the save sound, then the notice "Preview picture saved". **Hold F7 about 2
  seconds** to go back to the shipped picture: your set is moved aside to `SH4Refined_preview_mine_old.*` (one backup;
  rename it back to restore it) and the notice says "Shipped preview picture back". Deleting
  `SH4Refined_preview_mine.dds` in `SH4Refined\custom\preview\` does the same (seen at the next opening of the Effects page).
- **The shipped picture stays the fallback** (v3.60.0). `SH4Refined_preview_stock.dds` (and its layers) is never written
  by the game; Stock shows it while you have no picture of your own, or when yours fails its checks (a damaged or cut-short
  file: one log line). A layer file of another shot is never laid over your picture (the stamp of v3.59).
- **Effects > Preview says which picture Stock shows** (v3.60.0): "Stock: your picture; hold F7 for the shipped one." /
  "Stock: the shipped picture; press F7 for yours." / "Stock: no picture file; Refined's own scene."; Live with your
  picture: "Live: your picture; a pause shows its scene." The Filter row's "Press F7 in play for a new preview." now shows
  wherever F7 changes the page (Stock and Live outside a pause's own scene).
- **Your v3.59 F7 shot carries over** (v3.60.0, once). At the first start of v3.60, if `preview.dds` is an F7 picture with
  its stamped layers (taken with v3.59) and you have no set yet, it is copied to `SH4Refined_preview_mine.*` (one log line;
  `preview.dds` itself stays). The hidden marker `[ScreenEffects] PreviewMineV=360` keeps it from running again. The
  first-pause capture (PreviewCapture) still writes only PreviewImage (`preview.dds`), never your set or the shipped
  picture.
- **A new shipped preview picture** (v3.61.0; the user's QA of v3.60: "Make my new stock screenshot the shipped picture as
  it includes a victim in the background and Eileen up front"). `SH4Refined_preview_stock.dds` is now the user's own F7
  shot of 2026-11-28 17:33 (the subway, Eileen up front, a victim behind her), shipped with its layers for the first time:
  `SH4Refined_preview_stock.heat` (Thermal Vision's heat), `.spirit` (Spirit Vision's glow, veins and fires) and `.cold`
  (below). The install never touches your own `SH4Refined_preview_mine.*` set.
- **Thermal Vision hides the preview's ghosts, as in play** (v3.61.0; issue 6). In play Thermal skips a ghost's draw, so
  the wall behind it shows; a picture holds the ghost's own pixels, and the Effects page's Thermal drew them as a cold
  figure. Now a picture carries a **cold layer** (`<picture>.cold`): the pixels where its ghosts stood, filled in from the
  background around them. Under Thermal Vision the Effects page lays it over the picture before the filter, so the victim
  is gone and the wall shows, as in play. Spirit Vision, Night Vision and Night Mono are unchanged. F7 makes the `.cold`
  file with its picture whenever a ghost is in view (no ghost, no file); a pause (Preview Live) fills its ghosts in when
  its Effects page first shows Thermal (once a pause, about 40 ms); your own F7 picture taken before v3.61 has no `.cold`:
  when it is the same shot as the shipped picture (the stamp decides), the shipped `.cold` serves it.
- **F7 says when the game's shadows are off** (v3.61.0; issue 7). The picture is taken after the game draws its real-time
  shadows, so they are in it whenever the game draws them; the user's 17:33 shot was taken with Effects > Shadows >
  Shadows Off, so the shipped picture has none. F7's notice now reads "Preview picture saved (Shadows Off)" in that case,
  and the log says whether the shot holds real-time shadows. For a picture with shadows: turn Shadows On and press F7 again.
- **Shadows in the preview picture** (v3.62.0; the user's v3.61 QA 14 / issue 1). A still preview picture (the stock
  picture, yours from F7, PreviewImage) now shows its people's shadows on the floor even when it was taken with Shadows
  Off: they are cast from the picture's heat layer (each body's silhouette and feet), with the light above and behind the
  camera, on every Effects page and on Effects > Shadows. They follow Effects > Shadows live: Shadows Off hides them, Edge
  (Stock / Soft) and Darkness change them at once, drawn by the same composite as the game's shadows in play, before Depth
  of Field and the filter (so they look right under Thermal, Spirit Vision, Night Vision and Night Mono). A picture F7 took
  while the game drew its own shadows records that in its file ("PVSH" in the DDS header), and gets no second one. The
  paused scene (Preview Live) shows the game's own shadows, as before.
- **Depth of Field in the preview** (v3.62.0; QA 16). With Depth of Field = Cut-scenes the Effects and Film Grain pages
  show no blur on the gameplay picture (play has none); the Depth of Field page still demonstrates it ("Cut-scenes: only in
  cut-scenes; shown here as one.").
- **The Shadows page shows a still picture alone** (v3.59.0): whenever its backdrop is a still picture (Preview On (Stock)
  anywhere; Preview Live at the title menu, or in a pause whose frame drew no shadow) the page shows that picture alone,
  as the Effects page picks it (no split line, no drawn figure; v3.58 drew a figure's split shadow over the picture's
  Eileen). The split demonstration (the game's own shadow left of the line, the chosen Edge / Darkness right) stays over a
  live paused game with Preview Live. The Darkness row says "Left of the line: 100 %." only while the split shows.
- **Filter Strength Low / Medium / High / Ultra** (v3.58.0; Options > Effects > Filter Strength, grey with Filter None;
  v3.15.0's row back with Ultra). High is the filters' look since v3.16.0, unchanged. Low and Medium lay the plain
  picture of the same frame back over the filter (35 % / 65 % of the filter's change); Thermal's hot bodies and Spirit
  Vision's ghosts, auras, portals and soul fires are drawn after that at full strength, so both stay readable at Low.
  Ultra takes each look's own amounts 1.35 times further (saturation, contrast, brightness, the tone, CRT's fringe,
  scanlines and grille, vignettes, grain, Old Film's brightness drift, Vivid's sharpening, Night Vision's bloom); Thermal and
  Spirit Vision are already the whole picture and draw as High. The Effects page's preview shows it live.
- **Effects > Depth of Field >** (v3.58.0): Depth of Field and its strength moved into a folder (rows Depth of Field,
  Strength), as Film Grain > and Shadows >, with the preview behind it. The Effects page now holds 11 rows: Film Grain >,
  Filter, Filter Strength, Cut-scene Filter, Bloom, Colour Grade, Otherworld Lens, Depth of Field >, Shadows >, Preview,
  Exit.
- **Depth of Field: Ultra, a gentler Medium / High, Spirit Vision sharp** (v3.59.0; Effects > Depth of Field > Strength).
  Strength now has four values: Low, Medium, High and Ultra. Medium and High are a bit gentler than in v3.58 (the blur
  behind you starts a little further away and stops a step lower: about 76 % and 80 % of v3.58's blur); **Ultra** is
  v3.58's High, exactly. Your stored value is kept as it reads; if it was Medium or High, the log notes once that it is now
  a bit gentler (choose Ultra for v3.58's High). **Spirit Vision stays sharp:** in every frame where Spirit Vision draws,
  Depth of Field draws nothing (play, cut-scenes and the Effects page's preview): Spirit Vision builds its whole world from
  the picture, and a blurred picture gave faded lines and false contour rings; its ghosts, auras, veins, soul fires and
  portals were never blurred, and stay sharp. Under the other special filters Depth of Field blurs the scene as set, and
  each filter's overlays stay sharp (Thermal Vision's hot bodies, the Night Visions' grain and vignette, Item Shine).
  Hidden `[ScreenEffects] DofSpirit=1` = v3.58's order.
- **Thermal in the preview** (v3.58.0): the heat layer the pause keeps for the Effects page draws the bodies' outside
  again. v3.56.0 redrew them without writing depth, so a body the game's close-camera fade drew without depth of its own
  (the player, e.g. Playable Eileen in the shoulder camera) showed its far, inner faces. Thermal in play was right (it
  has written that depth since v3.24.0). Ghost Teleport's faded heat body keeps its own depth pre-pass there too.
- **Depth of Field eases in** (v3.47.0; the Screen Effects page's Depth of Field / DoF Strength rows). The blur no
  longer starts with an edge: from the sharp area around the player it fades in over a short distance, a quarter of a
  blur step at a time, and fades the same way into each stronger blur farther away and into the near blur in front of
  the player, at Low, Medium and High. The fades are centred where v3.46's hard steps were, so the overall amount of
  blur is about the same. The Screen Effects page's preview shows the same fade (the paused scene, any strength chosen
  on the page, and the sample picture from the title). **Limits:** an in-between step is a mix of two blur sizes (25 /
  50 / 75 %), not a true intermediate blur, so a faint double image is possible at a strong edge; without the blend
  shader (a device that cannot make it; logged once) the blur steps by whole levels again, each at the middle of its
  fade; the fade length is fixed per strength (no setting).
- **Depth of Field keeps working with a close camera** (v3.52.0). Until v3.51 the depth of field switched off whenever
  the player stood nearer than 150 units to the camera, because that was taken for a first-person view. In the worlds a
  third-person camera often comes that close (the Subway World's narrow rooms, a companion filling the frame), so the
  blur vanished in those shots. Now only the game's real first-person views skip it: Room 302's own camera (the game
  runs its first-person camera only there) and the views of another place (peepholes, the wall hole, the door scope,
  windows). With a close camera the focus stays on the player, the background blurs as usual, and nothing between the
  player and the camera is blurred; the pause preview of such a shot shows the same. **Limits:** the focus is the
  player's position, at least 200 units away; a companion or object right behind the player stays sharp at Low and
  Medium and may get a light blur at High; a cut-scene's own focus is used only when it is farther than 150 units.
- **Depth of Field: the preview's depth** (v3.61.0; the user's QA of v3.60, issue 5). A still picture behind the Effects
  page has no depth of its own. Your F7 picture, the shipped stock picture and PreviewImage now take it from their heat
  layer (the bodies F7 saves beside every picture): the largest body (you) stays sharp, the floor at your feet eases away
  from you and everything behind you blurs with the strength you chose; other bodies blur by where they stand. A picture
  without a heat layer treats a person-sized shape in the middle as the subject. A paused game under Preview Live uses the
  paused scene's real depth, as before. Up to v3.60 a still picture used a fixed floor plane, which blurred a player
  standing close to the camera and kept the room behind her sharp.
- **Depth of Field on other graphics cards** (v3.61.0; issue 11, an RTX 5080 tester). Once per room, depth of field checks
  that the game's depth is really there; that check copies a few pixels back from the graphics card. On some cards and
  drivers (one RTX 5080 under dgVoodoo2's Direct3D 11) that copy returns only zeros, and every room was turned off. The
  check now draws known test pixels with it; if they do not come back as drawn, the copy is not trusted: depth of field is
  drawn in every room without the check (as with the hidden `DofProbe=0`), and the log says so once. The shadows' and the
  colour grade's pixel checks use the same test (test patches read back first): on such a card they are not run ("read-back
  unreliable", one log line) instead of writing FAILED and an anomaly in every room. The log now also says, without verbose
  logging, the back buffer's and the depth buffer's formats, each room the check turns off and a room where depth of field
  was asked for but has not been drawn yet, with the reasons. A 16-bit back buffer works now. A Room 302 cut-scene through
  the player's eyes counts as first person.
- **Bloom: Off / Low / Medium / High / Ultra** (v3.52.0; the Screen Effects page). The levels are recalibrated so that
  each step is clearly stronger than the one below (about 1.5 times the glow each). Low now glows a little more than the
  old High did, Medium as much as the old Very High, High about 1.6 times the old Very High, and Ultra is a strong haze
  around every light. A value saved by v3.43 - v3.51 is read once with its old meaning and rewritten: Low stays Low,
  High becomes Medium, Very High becomes High (at least as strong as before). The Screen Effects preview shows every
  level. **Limits:** Ultra brightens large bright areas (a window, a lit doorway) to almost white (High is the strongest
  level that keeps them readable); the Bloom description stays within 68 characters (the game's text buffer).
- **Otherworld Lens: when it shows** (v3.52.0). The lens fades in while the game registers a haunting in the room: a
  ghost (Cynthia, the victims' ghosts, Jasper, Andrew DeSalvo, the Wheelchair), the companion Eileen's curse once it
  shows, or one of Room 302's hauntings. Its strength there is now 70 % (was 40 %, hard to see in SH4's dark corners;
  hidden `[ScreenEffects] LensBase`) and rises to full when the player is halfway into a ghost's aura. The preview on
  the Screen Effects page shows full strength, as before. The row's description says when it shows; a per-room log line
  says how long and how strong it showed (written when the player leaves a room, so the last room has none).
- **Shadow Edge and Shadow Darkness cover every shadow the game draws** (v3.49.0; Option 3 > Realtime Shadow, Enter: the
  Shadows page, `[Shadows]`). Silent Hill 4 has one kind of real-time shadow: stencil shadow volumes, cast by every
  model that has a shadow file, all joined into one screen mask and laid over the picture by one composite. That mask is
  what Soft blurs and what Darkness lightens, so both cover every real-time shadow: the player and the weapon in hand
  (the Sword of Obedience, held or pinned, too), Eileen and Cynthia, every enemy, ghosts, Room 302's hauntings, the
  final boss room's spears, the Water Prison's turning prison, and the figures of events and in-engine cut-scenes (the
  user's v3.48 log: 78,982 composites over 12 room lines, every one soft). New in v3.49: the **Tremers' (the leeches')
  wall shadows** are a ribbon the game draws outside the mask; **Shadow Darkness now applies to them too** (`[Shadows]
  TremerShadows=1`, hook 0x45F4CA). **Limits:** Soft cannot blur the Tremers' wall shadows (their edge is their
  texture's); the shadows of furniture, doors, props and items, in Room 302 and in the worlds, are painted into the room
  textures and stay as painted (texture work: SH4 HD Textures); items and doors have no shadow file, so they cast no
  real-time shadow; with Option 3's Realtime Shadow Off the game casts real-time shadows only in its short room
  whitelist; the type-1 enemy's "shadow on the surface" sprite is drawn with the normal alpha blend in a lit colour (not
  a darkening shadow) and is left alone. Movies are pictures. v3.52.0: **Shadow Darkness runs from light to dark**: 25 /
  40 / 55 / 70 / 85 / 100 %, Left lighter and Right darker (from 100 %, Right wraps round to 25 %, like every Options
  row); the ini keeps the percentage, so an old `[Shadows] Darkness` value reads as before, and the page's split preview
  follows the row. v3.120.0: **125 % and 150 %** make shadows darker than the game's, for Henry and Eileen alike. While
  Playable Eileen up to v1.61.0 is installed the row still ends at 100 %, because that mod already makes the shadows
  darker by itself (its `[Lighting] ShadowDarkness`), and nothing changes there. **Room 4:1F (stage 4 room 0x1F, Water Prison, room 31) has no real-time shadow at all**, with or
  without Refined: the game's own composite (0x55F660) sets the darkness there to 0, and cut-scene 0x43 does the same,
  so the mask is empty and the v3.51 log's "0 soft" in that room was nothing drawn, not a hard edge. Everywhere else
  every real-time shadow is soft. The log now gives a reason for every composite that is not soft (the room line ends
  with "not soft: H hard (reasons), Z with no darkness"; the first of each reason in a room is logged once), and
  `tools\logcheck.py` lists the rooms with a hard share. Room 4:1F and cut-scene 0x43 stay without real-time shadows, as
  in the game.
- **Shadows Off is the game's Off** (v3.58.0; Effects > Shadows > Shadows). **Off** is the game's own Off, at once (the
  game reads the switch every frame): no real-time shadows, except in the few rooms the game keeps them in: Room 302's
  living room (outside cut-scenes), the Water Prison (24 of its rooms) and Hospital World rooms 1 and 1F. The Tremers'
  wall shadows stay too (they are the enemy's own look; the game never hides them). Shadows baked into the room textures
  are pictures and stay. Refined follows it: the soft edge and the Darkness only touch shadows the game draws; the
  Shadows page's preview shows the game's Off (the paused scene without its shadow, no split line; from the title no
  figure's shadow); Echo Doubles' ground discs go with Off as well. The log says Shadows On / Off at the start and at each
  change. (This corrects the v3.49 note above: the game's "short room whitelist" is most of the Water Prison, Room 302's
  living room and two Hospital rooms.)
- **Vibration strength** (v3.14.0): Options > Option 2's Vibration row has Off / Low / Medium / High. Low is the
  game's own strength (GOG's controller wrapper drives the motors at about 13 % of their range), Medium about 50 %,
  High 100 %. Off and On are still the game's own byte, so saves are unchanged; the level is `[Input] Vibration`.
- **Omni-Directional Movement** (v3.46.0 as "Stick Movement"; v3.47.0: Options > Option 2 (Control), above Exit;
  v3.48.0: renamed, Off / On; `[Input] OmniMove`): the left stick walks at any angle instead of the game's 8 directions.
  **Off** (the default) is the game's own movement, byte for byte (nothing is written); **On**: any angle, and a lighter
  push walks slower (0.6 to 1 of the full walk: 0.6 is the walk clip's own floor, so the feet never slide; a full push
  is the full walk, the same speed every way: the stock diagonal was 8 % faster). On is v3.47.0's Analog; v3.46.0 /
  v3.47.0's Direction (full speed at any angle) is gone, and an ini that still says Direction, Analog or 2 reads as On
  (the first start writes it back once as On and logs it). With Playable Eileen v1.24.0 or later her walk / run follow
  the push too (Refined's export `SH4R_StickAmount`, see "For other tools"; she answers through her export
  `SH4PE_StickAmountOn`, and with an older version, or her `[Movement] StickAnalog=0`, the row's line says "Eileen keeps
  her own speed"). Hidden `[Input] OmniDeadZone` (0.30, round; the game's own +-300 of +-1000). It applies at once and
  only in gameplay: the title, Options, pauses, overlays (map, items, memos, save screens, code pads) and cut-scenes keep
  the game's input, so every menu navigates as before. Weapon raised, the steps go at a free angle through the game's
  own clip choice (no 45-degree snap). The engine was analog all along: one hook after the game builds its stick floats
  (0x5543C0, the call of 0x553D20) writes the real stick vector into `gPad.stick[0].x / y`; the raw axes come from a
  second GetDeviceState on the game's pad or from the poll's own AxisEvent calls (0x407B15 / 0x407B28), whichever a
  self-check against the game's direction bits confirms in the first second of stick use (the game's floats stay until
  then). Room 302 (first person): its readers of the stick (the walk / turn builder 0x52EEE0, 0x52E0B0) get the same
  vector; with Playable Eileen's `[Room302] PadAnalog=1` (its default) its own analog walk (0.24 dead band, from its raw
  copy) still sets forward / sideways in the move, and Refined's vector keeps the turn (when X turns). **Limits:** the
  keyboard stays 8-way (keys set the same direction bits; the stick wins while it is pushed); movement must be on the
  left stick (or the sticks swapped, then GetDeviceState only); D-pad / button movement leaves it off (logged, and the
  row says so); the weapon-raised steps need a push of about 0.83 (the game's forward > 0.9 gate), and without Playable
  Eileen no ready-stance step passes that gate at 60 fps or more (an older issue; PE scales the gate); the first ~0.7 s
  of stick use in a session stays 8-way (the self-check); with `[Window] AspectMenu=0` (no Refined Options pages) there
  is no row: `[Input] OmniMove` still applies, also edited while the game runs; the label "Omni-Directional Movement"
  is 286 canvas px wide (font 0), ending at x 326 of the value arrow's 344 (the stock Spanish "Movimiento Primera
  persona" on this page is 288); Refined's texts are English in every language, and in French (language 2) the game
  draws Option 2's rows from the 6th on one line lower, so its 8th row (Exit) comes close to the description line; the
  row's Eileen line reflects Playable Eileen's answer as Options opened (and at the stick's self-check), not a Playable
  Eileen ini edit made while Options is open. A GetDeviceState failure while the game window is not in front (a focus
  loss) is a verbose log line, not an anomaly (v3.47.0). v3.48.0: with Direction gone, a v3.46 /
  v3.47 player who chose Direction now walks slower at a light push (a full push walks as Direction did; there is no
  full-speed-at-any-angle choice any more, the user's request); an `OmniMove=Analog` / `Direction` typed into the ini
  while the game runs reads as On at once, and the file keeps the old word until the next start writes On (no write
  while the file may be open in an editor).
- **Analog look** (v3.49.0, hidden `[Input] OmniLook`, default `Room302`): while Omni-Directional Movement is On, the
  right stick turns Room 302's first-person view with its real push and angle: a light push turns slowly, a full
  push as fast as before, and a quick flick from one side to the other keeps turning. The game itself reads the right
  stick as an on / off switch (nothing below 30 % of a push, full speed above it, a push near 30 % stutters), and
  after a direct flick across the middle its stick reading stayed centred until the stick passed the middle again (the
  game's "reversal latch"; Playable Eileen v1.24.2 fixes the latch only while she is On, so vanilla Henry had it: the
  user's "worse for Henry"). `All` makes the look analog in every stage (the third-person and over-the-shoulder look
  too); `Off` keeps the game's own 8-way look. A look key held (I / J / K / L) keeps the game's look; the mouse still
  wins in the frames it moves. Also fixed: in Room 302 with First Person Movement set to turn on X, walking forward
  with the left stick no longer silences the right stick's turn. No new exe patch: the same hook after the game's
  stick floats (0x5543C0) writes `gPad.stick[1]` (0x1236C54 / 0x1236C58) from the same GetDeviceState read, after
  its own self-check against the game's look bits. **Limits:** only while Omni-Directional Movement is On with
  GetDeviceState as its confirmed source (else, at a GetDeviceState failure or while the self-check is pending, the
  game's own 8-way look stays; the first ~40 frames of look use in a session are the game's own look); the analog
  dead zone is fixed at 0.20 of a full push; `All`: the third-person builder's flick test (0x52F260: |right x| > 0.8)
  needs a fuller push than the game's on / off stick; Room 302's own pitch limits and the fixed angle a tick stay.
- **Lock-On Walk** (v3.59.0; Gameplay > Combat, `[Gameplay] LockOnWalk`, default On): walk with your weapon raised at a
  monster. In the game a step in the ready stance needs a full push of the stick (the move amount must pass 0.9), so a
  light analog push or the moments right after a camera change only turned the player to the target (up to v3.95.1 also a
  full push at 60+ fps without Playable Eileen; since v3.96.0 a full push steps at every frame rate, as at 30, and a dodge
  goes to the side you push). On: any push walks, with every weapon (Henry's and Eileen's), with the game's own step clips (forward, back,
  sideways while facing the target), the step scaled to the frame rate (exe site 0x534C23, byte-checked). Off: the game's
  rule. Room 302's first-person view is not affected.
- **Lock-On Walk while attacking** (v3.60.0; Gameplay > Combat > Lock-On Walk On; the user: "go ahead and make walking while
  attacking possible in this setting"). A light swing (and its combo) or a shot now goes on while you walk: the attack keeps
  the upper body, the ready stance's step clips walk the legs under it (forward, back and to the sides while facing the
  target; the game's own upper / lower mix), at the attack's own pace, with every weapon (Henry's and Eileen's). Attacks
  that move the body themselves keep their own motion: charged swings (the axe's lunge, Eileen's charged lunges, the chain's
  barrage), the stomp on a downed monster and the dodges. The paper-cutting knife and the two wine bottles still stand while
  they swing (their swing is a blend of two clips that cannot take the walking legs). Walking past a swing's "next attack"
  point ends the swing into the ready stance (the game's own rule for a pushed stick). Exe site 0x534C2A (the attack's
  standstill copy, byte-checked; beside v3.59's 0x534C23, the bytes do not overlap). Hidden `[Gameplay] LockOnWalkAttacks=0`
  = v3.59's Lock-On Walk.
- **Lock-On Walk while attacking, each attack on its own** (v3.61.0; QA 16, 17:42 on 2026-11-28). An attack that had to stop
  walking (its weapon went into a wall, and the game pushed the player back) no longer stops the walk in the attacks after
  it. v3.60 could lose walking-while-attacking for several swings after one swing next to a wall, until an attack began
  from a standstill. The swing into the wall itself still stops walking for the rest of that swing.
- **Analog control after camera changes** (v3.59.0; no row; Omni-Directional Movement and the Shoulder camera): after a
  room start, a camera cut or a fast camera swing the game keeps the player's controls on the old camera for up to 2.8 s
  and then blends them to the new one; with the 8-way stick every direction change ended that at once, with the analog
  stick it held, and the blend slowed and turned the player with no input ("as if something is trying to take over"). Now,
  with Omni-Directional Movement On or the Shoulder camera's view, the old frame is let go as soon as the stick turns 15
  degrees (or is pushed from centre, or let go), and under the Shoulder camera the hidden stock camera's swings no longer
  start it at all (exe site 0x502794, the latch 0x502040's call, byte-checked). A held direction through a fixed-camera cut
  still keeps going the same way. Hidden `[Input] OmniLatch=0` = the game's latch (its episodes still logged at level 2).
- **Subtitle Style** (v3.13.0): in Options > Option 3, Left / Right on Subtitles still switch them Off / On; Enter
  opens a Subtitle Style page: Size (Small, Normal, Large, Huge; long lines are fitted to the screen), Colour (White,
  Yellow, Cyan, Green, Grey), Edge (Shadow, None, Outline, Outline+Shadow) and Box (None, Translucent, Solid), with a
  preview line at the real subtitle position; Back returns. They apply at once to cutscene, in-game and movie
  subtitles; the defaults are the game's own look. Kept in `[Subtitles]`.
- **GOG display fit** (`[Window] FitWrapper`, v1.3): GOG's DirectX wrapper draws the picture at the game's own size
  (as `dxcfg.ini display=application`, `presentation=windowed`), so every size is sharp and undistorted, and the
  mouse is scaled to the window. dxcfg.ini itself is not changed.
- **Controller crash fix** (`[Input] ControllerCrashFix`): GOG's input wrapper `dinput8.dll` could crash when a
  controller (a DualSense in particular) connects; its HID reads are kept off thread stacks.
- **Controller hot-plug** (v3.61.0, `[Input] PadHotPlug`, default 1). A controller plugged in or switched on while the game
  runs now works within about a second, with no restart. The game itself opens one pad, once, at its start (with no pad
  then, GOG's controller wrapper gives it a stand-in "Virtual Gamepad" that may never pick up the real pad). SH4 Refined
  watches the pad list (every half second and whenever Windows reports a device change) and opens a new pad the way the
  game's start does, so GOG's button layout, the Vibration levels and Button Config's names apply to it too. Unplug the pad
  and plug it back: it works again. With two pads, the one in use keeps control and the other is ignored until the first is
  gone. Keyboard and mouse are never touched. `PadHotPlug=0` = the game's pad from its start only.
- **Where a fault happened** (v3.59.0). Every fault Refined's guards catch (and every other error exception in the game) is
  logged with its code, address and module: `fault watch: C0000005 access violation (read of 0000000C) at
  d3d9.dll+0007843A ...: inside Direct3D or the graphics driver`. So a fault inside dgVoodoo's d3d9.dll or the graphics
  driver is told from one inside SH4 Refined. 24 lines a session, then counted; the session's end line sums them by module.
  The warm-up's and the shadow composite's own lines name the place too. Hidden `[Log] FaultWhere=0` = off.
- **The Direct3D stop** (v3.59.0). Two faults within a second inside Direct3D / the driver (or in Refined's own Direct3D
  work) turn Refined's own Direct3D work off for the session: the warm-up, Shadow Edge, Depth of Field, the post effects,
  Echo Doubles, After Shock, Death Presence, Fade In and the model glow. Each goes off through its own fail-closed path, as
  after a fault of its own. The game draws on. One ANOMALY line says so. Hidden `[Graphics] D3DFaultStop=0` = only logged.
- **The level music stays paused in the Submenu's Storage Chest, Save Game and Load Game** (v3.51.0; pause menu >
  Submenu). The pause menu silences the level music and the world's sounds; opening one of these three from the
  Submenu used to bring the music back for a moment at full volume and then keep it playing quietly for as long as the list
  or the chest was open. Now the pause's silence goes on, as when the game's own pause menu opens its map or memo list.
  The menu sounds (cursor, select, the notebook) play as before. Back in the pause menu (Cancel, or the chest / save
  menu closed): still silent. Resume: the music comes back once, as after any pause. Picking a save in Load Game: the
  screen fades to black in silence and stays silent (v3.99.0; before, the music of the room you left came back behind the
  black screen) until the loaded room runs and starts its own music, as after a Quick Load. Hidden
  `[ExtraMenu] PauseSound=0` = v3.50. No exe patch. **Limits:** sounds that the game's own pause menu leaves playing
  also play on in the three menus; with `QuickLoadInPause=0` the old room's music still comes back behind the black screen
  for about half a second after you pick a save (as up to v3.98.0); until v3.51 the Extra Menu's
  Quick Load closed the pause first (as since v3.7): the music and the world resumed for a moment before the quick save
  loaded (v3.52: below).
- **Quick Load from the pause** (v3.52.0; pause menu > Quick Load, until v3.118.0 in the Extra Menu). It now loads from inside the pause: the
  world stays frozen and the level music stays paused while the screen fades to black (16 frames, about a quarter of a
  second at 60 fps), then the quick save loads. The loaded room starts with its own music, faded in once its first frame
  has run (through the game's own 0x56E960(-1), so the Sound page's Night Mode and Mono apply; a 30 s watchdog gives the
  sound back if no loaded room is seen running). Before v3.52 the pause closed first, so the game ran and the music
  played for a moment before the load. The Quick Load key (F9) works in play as before; while the pause is up the quick
  keys are refused, as before (use the pause menu's row there). If the pause is not settled yet, a message is up, or
  `[ExtraMenu] QuickLoadInPause=0` / `Seamless=0`, the row uses the old way. The log names the path of every quick load.
  No exe patch. **Limits (v3.52.0):** behind the black screen the old room takes one game tick into its door leave and
  runs the leave's 16 frames, as at every door (nothing from it is kept; Henry gets no input there); the loaded room's
  music fades in the way the game brings it back after any menu (from 20 % to full in about 0.4 s); if a cut-scene
  starts on the loaded room's very first frame, its own end brings the music back; with `PauseSound=0` the music also
  plays quietly during the fade; since v3.99.0 the Submenu's Load Game leaves the pause the same silent way.
- **Save Banks: the Bank row** (v3.47.0; Save Banks since v3.8.0, `[SaveBanks]`): above the save and load lists, "Bank
  N" is centred over the list and drawn in the Menu Font (Options > Option 1 > Menu Font; the stock serif with Stock),
  like the list's rows. The "Q/E L1/R1:" hint is gone (the keys still work). Point the mouse at the row (or press Up on
  the first slot) and the blue bar with the arrows appears; the left arrow goes to the previous bank, the right arrow
  to the next (clicking "Bank N" itself also goes to the next bank, as before). An arrow is drawn only where a bank
  is; clicking where a missing arrow would be buzzes, like Q at bank 1. A click on the Bank row never loads or saves
  the highlighted slot: if the list had the cursor, the click selects the Bank row. Keys and pad (v3.47.0): Q / E /
  L1 / R1 switch anywhere in the list, Left / Right on the row, the mouse wheel on the row, Down or Enter back to the
  list; v3.48.0 adds the 10-bank jumps and the held repeats (next bullet). **Limits:** the label's width is known only in game (logged at the first draw; an ANOMALY if wider than the
  128-unit bar); the arrows show only while the row is selected (the mouse on it, or Up from the first slot), as in
  the game's own A Brand-new Fear selector; the ":" and the save count's digits below the list ("Number of Saves :14")
  are the game's own special glyphs (drawn without the Latin escape by the stock list): they keep the old look with
  any Menu Font.
- **Save Banks: the Bank row's controls** (v3.48.0; the Load / Save list). Highlight "Bank N" above the list (Up from
  the first slot, or point at it with the mouse); then:

| | 1 bank back / on | 10 banks back / on |
|---|---|---|
| Keyboard | Left / Right arrow | Q / E |
| Xbox pad | D-pad Left / Right | LB / RB |
| PlayStation pad | D-pad Left / Right | L1 / R1 |
| Nintendo pad | D-pad Left / Right | L / R |
| Mouse | the left / right blue arrow (click "Bank N" = the next bank), the wheel | - |

  Holding a key, a pad button or the left mouse button on a blue arrow repeats, faster the longer you hold (after half
  a second 7.5, then 15, then 30 banks a second). A jump of 10 stops at the first / last bank (from bank 4, Q goes to
  bank 1); the buzzer sounds only when you are already there. Moving the mouse off the arrow or letting go stops the
  repeat. A click or hold on the row never loads or saves a slot. The triggers (LT / RT, L2 / R2, ZL / ZR) do nothing
  on the row. While a slot of the list is highlighted, Q / E and the shoulders still change the bank by 1, and Left /
  Right page the list as in the stock game. The pad buttons are those of GOG's controller layer (the game's own
  `dinput8.dll`), which gives every Xbox, PlayStation and Nintendo pad the same button order (the shoulders are buttons
  4 / 5; no XInput). The log writes one line per settled bank change (`save banks: bank 3 -> 27 in the load list
  (...)`) instead of one per step (v3.47.0: 558 lines in 2:40 of play). **Limits:** a pad that GOG's layer does not
  list keeps its own button numbers (buttons 4 / 5 may not be its shoulders); the left stick also steps the bank on the
  row (it is part of the game's menu directions); a bank change made less than a second before the game is closed is
  not logged (the bank itself is saved at once).
- **Save Banks: the blue list bar** (v3.49.0; the Load / Save list, `[SaveBanks] ListBar`). The highlighted save
  slot's bar is the game's blue menu bar, the one the stock game draws behind a selected game-mode / difficulty row
  (and the Bank row's bar), instead of the game's solid yellow list bar, so the Menu Font text stays readable over the
  red background. Same size, place, pulse and blending as the stock bar; only its colour changes (11 bytes of the
  game's list-bar code at 0x56FDCF, checked against the stock bytes first). `ListBar=Yellow` keeps the game's yellow.
  Also with Save Banks Off. The Bank row was blue already.
- **The mouse pointer stays on the Bank row** (v3.49.0). With "Bank N" highlighted the pointer no longer disappears
  (v3.47 / v3.48: it vanished whenever the row had the cursor, and came back when the mouse left the row). As in the
  rest of the list it still hides after a few seconds without mouse input (the game's own 180-frame rule).
  **Limits:** the bar is drawn with the game's own blending for these bars (as the game's blue mode rows on the same
  red screen), not a solid opaque blue (a brighter or opaque blue would be a later, draw-time step); ListBar is read at
  the start only (no Options row); if another tool has changed the bytes at 0x56FDCF the bar stays yellow (logged).

It is a stand-alone `winmm.dll`: the game loads it from its own folder, and it passes every Windows Multimedia call on
to the real `winmm.dll` in `C:\Windows\SysWOW64`. It needs no loader and no other mod. The game exe stays stock.

Split out of the Playable Eileen plugin (its windowed mode up to v0.81) and merged with the SH4Windowed.asi mod.

## Where your files are (v3.66.0; the folders as of v3.76.0)

From v3.66.0 SH4 Refined keeps its own files in one folder, `SH4Refined\` in the game folder (the first start moves or copies them there; nothing is deleted). Details: "New in v3.66.0" below.

| File | Now | Before |
|---|---|---|
| Settings | `SH4Refined\SH4Refined.ini` | `SH4Refined.ini` in the game folder (copied once; the old one is kept, unused) |
| Log | `SH4Refined\logs\SH4Refined.log`, `.prev.log` and the other session logs in `SH4Refined\logs\` | the game folder, `logs\` |
| Older session logs | `SH4Refined\logs\moved-from-root\` (kept; never pruned) | `logs\` |
| v2.1's SH4Refined.log / .prev.log | `SH4Refined\logs\legacy\` (now kept; v3.65 and older deleted them) | the game folder |
| Your F7 preview pictures, `preview.dds` | `SH4Refined\custom\preview\` | the game folder |
| The shipped preview picture, menu fonts, renderer variants | `SH4Refined\data\preview\`, `SH4Refined\data\fonts\`, `SH4Refined\data\dgVoodoo\` (the older places `SH4Refined\preview\`, `fonts\`, `dgVoodoo\` and the game folder's old copies are still read when the new ones are missing) | the game folder, `fonts\`, `dgVoodoo_variants\` |
| `SH4Refined.muted` (Background Mute) | `SH4Refined\data\` | the game folder |
| InterpDiag files | `SH4Refined\logs\diag\` | the game folder |
| Wide Art pictures (`<key>.dds`, `manifest.tsv`) | `SH4Refined\data\widescreen\` | the same folder (shipped in the release's `Install` folder, now in the zip's `Game folder files\`) |
| Wide Art census dump (hidden `WideArtDump`) | `SH4Refined\logs\widescreen_dump\` | new |
| Unchanged | `winmm.dll`, `d3d9.dll`, `dgVoodoo.conf`, `save\`, `textures\`, `SH4PlayableEileen.ini` | |

- Playable Eileen v1.26.1 and later reads `SH4Refined\SH4Refined.ini` (older builds read the game folder's copy, which
  is no longer updated).
- If `SH4Refined\SH4Refined.ini` is empty or has no `[Window]`, it is renamed `SH4Refined.ini.invalid-<date>-<time>`
  (kept) and a good one is used or made.
- Going back to v3.65 or older: they read the game folder's old `SH4Refined.ini` (from before the update; newer changes
  are not in it) and write their logs there.

## Details for v4.9.0 (new, not yet tested in game; the last tested version is v4.6.0)

- **Separate downloads.** SH4 Refined now comes in parts: **Base** (the mod itself), **Tools** (SH4 Content Manager and SH4 Texture Studio), **Playable Eileen** and **HD Textures**. Base alone is enough to play, and it is much smaller than the one big zip of before.
- **The installer has a tick for each part.** A part that does not lie beside the installer is downloaded only when you tick it, and every download is checked. Without the internet on that PC: put the zips of the parts beside the unpacked Base folder.
- **Add, update or take out one part by itself:** run `Install SH4 Refined.cmd` again and choose "Add or remove parts". Base can go and come back too; your settings, saves and your own content stay.
- **Check for updates** in the installer's window asks GitHub for the newest versions of the parts you have, shows them line by line and updates the ones you tick. `Update SH4 Refined.cmd` in the game folder does the same in a text window. Nothing is looked up before you ask for it.
- **Repair** puts missing files of Base, Tools and HD Textures back in one run, and names files that something else has changed.
- **HD Textures (new, optional):** 686 pictures, redrawn in high resolution: Room 302 and the first part of the subway; more rooms follow. 2.6 GB to download in 2 zips, about 2.5 GB in the game folder on Windows 10 and newer (Windows keeps them squeezed; the game reads them as before). Not ticked for a new install. Pictures of other mods and of Playable Eileen are left alone.
- **Updating from v4.8.0 or older** with `Update SH4 Refined.cmd` brings Base only, once. Your Tools and Playable Eileen stay as they are; from then on the new updater looks after all parts.
- The game itself plays as in v4.8.0: no option changed.

## Details for v4.8.0 (released 2027-01-02; not yet tested in game)

- **The maps in HD.** The lines are drawn anew at four times the size, on a new sheet of old paper. Every room, door and mark stays where it was.
- **The memos in HD:** the paper, the pages of the Scrap Book and the notes behind the words.
- **The menu backgrounds in HD:** title, saves, storage chest, game over, telephone and keypads, painted anew with the game's own light and colours. With Wide Art the sides are HD too. The results screen stays as it was.
- **The item pictures in HD:** on the belt, in the item menu and in the storage chest.
- **A few pictures are the game's own, made sharper, not painted anew,** because new paint changed what they show: the dolls, the placards, the talisman, the town and the game over screen among them.
- **You choose, kind by kind:** Options > Display > Wide Screen > HD Pictures has a row each for Maps, Memos, Menu Backgrounds and Item Pictures (the floating menu has them too). HD is the setting for everybody, also after an update; Original brings the game's own picture back at once (for the menu backgrounds also the moving background of the Options).
- **Your own mods go first:** a picture that a texture pack or your custom content replaces stays as it is.
- **Low Mist stays on its own floor:** the mist of an upper floor thins out before the edge and no longer shows in bands on the ledge below it, and the mist over uneven ground is steadier while the camera turns.
- **The download is larger:** the HD pictures take about 120 MB in the zip and about 560 MB in the game folder.
- **Playable Eileen 1.67.0:** X always takes what you scrolled to in the belt before it strikes, the downward blow hits ghosts on the floor while they fall, crawl or get up, and her curse marks no longer go away while a ghost fades in out of view.
- **The seven menu languages** have all the new texts.

## Details for v4.7.0 (released 2027-01-02; not yet tested in game)

- **Floors stay.** With See Through Walls on Wide, a floor could turn black when you looked down on it from the stairs (the Subway), the steps above you could go black too, and the floor of the train conductor's cabin could vanish. Now only walls, ceilings and objects fade. What you can step on stays. Only a floor that would hide your head and chest may still turn half see-through.
- **Darkness is a bar now:** 0 to 100 %, in steps of 5. The old levels are still there, and look exactly as they did: Low is 20 %, Medium 40 %, High 60 %, Ultra 80 %, Pitch Black 100 %. Your setting is taken over.
- **The Lantern has two bars.** The Lantern itself is On or Off. **Lantern Range** goes from 2 to 12 metres; the old Short is 4 m and the old Long is 7 m, and your setting is taken over. **Lantern Brightness** goes from 25 to 200 %; above about 115 % the light reaches further instead of getting brighter near you. With Lantern Shadows on, a long range costs some graphics power.
- **The game's own health bar in HD.** With HUD Style on Stock, the bar and the charge dial are drawn anew at your screen's own resolution: sharp, in the same place and at the same size. Size, Opacity, the colours, Charge Ring and Regen Effect now work for it too. You find the switch under Options > Display > Wide Screen > HD Pictures > **Health Bar**; Original brings the game's own picture back.
- **Charge Effect** (Options > HUD > Colours) makes the Stock health bar show how far you have charged a blow: Glowing Frame, Lit Marks, Surge, Hot Metal, or Off. New players start with Glowing Frame; after an update it is Off.
- **The seven menu languages** have all the new texts.
- **SH4 Texture Studio 1.27.1:** where the game lays a shadow over a floor or wall, your paint now lands on the surface below it. A brush preset keeps the tool you chose.

## Details for v4.6.0 (tested in game 2027-01-01)

- **Paint that stays where you paint it.** SH4 Texture Studio 1.27.0 is in the package. Most textures of the game are used at many places, so a stain on one wall used to show on other walls too. Now it shows only where you put it: on walls, floors, ceilings and loose things, with every tool, as large as you like. The switch **Paint** in the brush panel says "stays here" or "repeats"; it starts on "stays here", and in Room 302 on "repeats". **Put in game** brings such paint in as a mod of its own, called "Texture Studio", which is listed with your other mods. Glass and other see-through parts still repeat. Paint from older versions stays as it is.
- **Your paint is safer.** In older versions of Texture Studio, painting or pressing Undo while a room was still loading could wipe older paint. Now it waits that moment and says so.

## Details for v4.5.0 (released 2027-01-01; tested in game)

- **Paint on the building in the Forest.** The big building in two rooms of the Forest World, and its ruin on the second visit, could not show the spots you painted on them with SH4 Texture Studio. Now they do. The paint is there under Thermal Vision, Spirit Vision, Night Vision, Night Mono and in fog, like the wall it lies on.
- **Curse ring after a switch to Eileen.** With Hide Gauge on, the ring stayed hidden after a live switch from Henry to Eileen until her curse reached the next stage. Now it shows itself for a few seconds right after the switch.
- **"Blood Colour" in your language.** With a menu language on, this one name on the Gameplay page stayed in the game's own language. Now it is translated like the others.
- **SH4 Content Manager 0.16.2.** With several mods and nothing chosen yet, it shows all of them as on, as the game loads them. Before, the first click could switch the others off.

## Details for v4.4.0 (released 2027-01-01; tested in game)

- **Painted spots on loose things.** What you paint with SH4 Texture Studio on a fridge, a cupboard, a lamp or another thing that stands in a room by itself now shows in the game. Until now only paint on the room's own walls and floors did.
- The paint is as bright as the thing it lies on, moves with it, and is gone while the thing is not there. Thermal Vision, Spirit Vision, Night Vision, Night Mono and See Through Walls treat it as a part of the thing.

## Details for v4.3.0 (released 2027-01-01; tested in game)

- **The menus in seven languages.** SH4 Refined's own menus now come in Dutch, French, German, Italian, Portuguese, Russian and Spanish. Choose one under **Interface > Menu Words**; it acts at once. They stay English until you do.
- **First drafts**, written and checked by AI programs and not yet read by native speakers. Corrections are welcome.
- The floating menu (F8) stays English, and the rows Resolution, Brightness, Gamma, Vibration, Language, Blood Colour, Subtitles and Exit keep the game's own language.
- **Your texts are safe:** an update replaces a translation only while it is still the one the installer put there. A text you changed stays, and a language you took out stays out.
- **Custom Content > Packs** no longer lists folders that hold only a menu translation: those are chosen under Menu Words.
- **SH4 Content Manager 0.16.1** is in the package: it can write Russian and Bulgarian translations and knows mods with painted spots.

## Details for v4.2.0 (released 2027-01-01; tested in game)

- **Cyrillic letters.** A translation of SH4 Refined's own words can now be in Russian or Bulgarian. Choose it under **Interface > Menu Words**; it acts at once, in all four menu fonts.
- Options, the pause menu and SH4 Refined's notices show the letters. Without such a translation nothing changes.
- **Limits:** letters that only Ukrainian, Belarusian, Serbian or Macedonian have are missing; a text with one of them stays English. The editor inside the game and the notice line of the open floating menu stay English with a Cyrillic translation. The game's own texts keep the game's own languages.

## Details for v4.1.0 (released 2027-01-01; tested in game)

- **Painted spots.** A content pack can now hold single painted spots: a bloodstain, a poster or a mark on one place of a wall or floor, instead of on every place that uses the same picture. SH4 Texture Studio puts them into the game from its version 1.27.0 on (the 1.26.0 in this package cannot do it yet); pick the mod under **Custom Content > Packs** or in SH4 Content Manager and enter the room again.
- They look like a part of the wall: lit like it, with Darkness, fog and the special visions, and gone with it under See Through Walls.
- **Live preview:** a spot that you paint over in SH4 Texture Studio (from 1.27.0 on) changes in the running game at once.
- **Limits:** 64 spots a room, pictures up to 2048 x 2048. Two rooms of the Forest World have a second room model; spots on that one are not shown. `PaintedSpots=0` under `[Textures]` in `SH4Refined.ini` switches all of them off.
- **For makers of packs:** the guide in `SH4Refined\data\custom_example` explains painted spots, and its chapter about place lists is up to date again.

## Details for v4.0.0 (released 2027-01-01; tested in game)

- **Playable Eileen is part of SH4 Refined now.** One download, one installer. A new installation puts her in too and starts as Henry; change `Henry` to `Eileen` in the title menu, or in Options > Gameplay > Player.
- **You have both already?** The update takes her along and keeps your settings. **You have SH4 Refined without her?** The update leaves her out; to add her, start `Install SH4 Refined.cmd` and choose "Add or remove parts".
- **Removing:** "Remove everything" takes both out and puts the game's own files back.
- **Chances: always 100 %.** On World Items, Eileen's weapons are a part of the 100 % now, like every other item; before, they came on top and the numbers did not add up. The window shows the total (red until it is 100 %) and what her weapons make up. World Items and Enemy Spawns take your numbers only at exactly 100 %: nothing is evened out behind your back any more. The last step up stops where 100 % is full. Another rarity no longer changes a number of World Items.
- **Chances: a warning on leaving.** With changes you did not apply, the first Back (or Esc) stays on the page and says so; the second one leaves and undoes them.
- **Lantern light on every wall:** some walls and floors stayed black in the lantern's light with Lantern Shadows on, such as the left wall of Room 302's hallway. They are lit now.
- **Henry's coat:** with Henry at your side, his outfit row has Default and Coat.
- **Glitch subtitles:** the letters and their black outline stay together at every Subtitle Size.

## Details for v3.123.0 (released 2026-12-31; tested in game)

- **The installer has a window.** Double-click `Install SH4 Refined.cmd` as before: it finds the game, shows the parts (SH4 Refined, Playable Eileen, Direct3D 11 and 12, the tools) and installs what you tick. Started again it updates, repairs, adds or removes parts, or takes everything out. Your saves and settings are not touched.
- **The text installer is still there:** type anything after the name, for example `Install SH4 Refined.cmd -Text`. It also comes by itself when Windows cannot show the window.
- **The outfit row follows your companion** (needs Playable Eileen v1.63.0): with Henry at your side it shows what he wears, with Eileen at your side her outfit.
- **Low Mist** thins out softly where a room ends over the dark, instead of ending in steps (a few rooms of the Water Prison, Apartment and Hospital Worlds and of the apartments later on; one view in the Apartment World still shows a step).
- **New tools in the package:** SH4 Content Manager 0.10.0 saves your whole setup as one small file you can share (it names the mods, it does not hold them). SH4 Texture Studio 1.20.0 has a tidier window and an up-to-date picture guide; its AI coach is gone (a key saved for it is deleted at the next start).

## Details for v3.122.0 (released 2026-12-31; tested in game)

- **The ghosts of your own packs no longer wait for the story.** Cynthia, Jasper and Richard now stand where you put them from the start of the game, in every world. The Randomizer keeps its own setting for this ("Any Time").
- **Andrew is there too**, the tenth ghost of the editor in the game (New enemy). Like the others he never dies: only a **Sword of Obedience** holds him. Pinning him does not give the reward of the game's own Andrew and does not move the story on.
- **What stays:** a ghost of yours stays out of rooms where the story shows the real person (your Cynthia also while the living Cynthia walks with you), where the game has its own ghost of that person, and out of a boss's room. One of each in a room.
- **A pack with Andrew needs v3.122.0.** An older version leaves out all the new things of such a pack.
- **Shadows start as dark as in the original game.** Effects > Shadows > Darkness now begins at 100 % for new players (it was 85 %). If you already play with SH4 Refined, your own value stays.
- **A half removed Playable Eileen is noticed.** If only her `dsound.dll` was taken away, the game crashes later in the story. The game now says so once when you start to play ("Part of Playable Eileen is missing. Reinstall her."), and the installer says it too, with the way to put it right.
- **SH4 Content Manager 0.9.4** comes with this version (was 0.9.3): it knows all ten ghosts, Andrew too.

## Details for v3.121.0 (released 2026-12-31; tested in game)

- **Three more ghosts for your own packs.** The editor in the game (New enemy) now also offers the ghosts of **Cynthia, Jasper and Richard**. Like the six of v3.120.0 they never die: only a **Sword of Obedience** holds them, on both visits and after saving and loading, until you pull it out.
- **They follow the story of your save game.** Each one comes only after the game itself has come to that ghost. Until then the editor's panel says why nobody is there. The Randomizer's setting "Any Time" changes nothing here.
- **Rooms they stay out of:** where the story shows the real person, where the game has its own ghost of that person, and a boss's room. On Easy also the three rooms of the Water Prison that the game keeps free of ghosts. Cynthia is not in Subway World 2:3 and in no room 20; Richard is not in 5:3, and in the rest of Building World only once his ghost has left his room.
- **One of each in a room.** If the Randomizer has put the same ghost there already, or it followed you in, yours waits for the next time.
- **A pack with one of the three needs v3.121.0.** An older version leaves out all the new things of such a pack.

## Details for v3.120.0 (released 2026-12-31; tested in game)

- **Six ghosts for your own packs.** The editor in the game (New enemy) now also offers the ghosts of six victims: Victim 01, 04, 10, 12, 13 and 14. As in the game, a ghost never dies: beaten down it gets up again, and only a **Sword of Obedience** holds it. It then lies there every time you come back, on both visits and after saving and loading, until you pull the Sword out.
- **When they wait for the story:** the ghosts in the Water Prison come once the game's own have appeared there, and Victim 04 comes once you have met that ghost. Until then the editor's panel says why one is not there. Victim 13 is not offered in one room of the Subway World (2:3), because the game does not always let that ghost in there.
- **"Play it" and the Swords:** Swords you use on your new ghosts while trying out a room come back to your belt when you leave it. If the belt is full, the Sword stays in the floor and you can pull it out.
- **A pack with a ghost needs v3.120.0.** An older version leaves out all the new things of such a pack.
- **Shadows can be darker than in the game.** Effects > Shadows > Darkness has two new steps, **125 %** and **150 %**, for Henry and Eileen alike. While Playable Eileen v1.61.0 or older is installed the row still ends at 100 %, because that mod already makes the shadows darker by itself. Nothing changes there, and your setting stays as it is.
- **The submachine gun casts a shadow** when Eileen carries it. In the original game it has none. With Playable Eileen installed, that mod already does this.

## Details for v3.119.0 (released 2026-12-31; tested in game)

- **Night Mode works now, and at once.** Before, it only looked at the volume the game had set and changed almost nothing (4 of 996 sounds in one evening). It now knows how loud each sound really is: with High, shots are about 13 dB quieter and footsteps about 3 dB louder (measured in the running game); Low does about half of that. A change is heard immediately, also in the Options, and Off gives back exactly the game's own volumes. If you use High already, expect shots to be clearly quieter than before.
- **Voice Volume, Stereo Width, Sound Mode and Headphones** also take hold at once, on sounds that are already playing.
- **Room Reverb** was working, but only for sounds that started after you switched it, and never in menus, for music, voices or films: there you could not hear it. Now sounds that are playing get it too, and changing the row plays one sample sound with the echo. It is the game's own echo and stays quiet: after a shot in the Subway World it starts about 25 dB below the shot and fades within a second (measured in the running game). In Room 302 it can hardly be heard.
- **Room Reverb: Strong** is a new choice beside Off and On: the same echo, louder and longer. The echo of a shot is about 10 dB louder than with On and rings longer; the shot itself is as good as unchanged (measured in the running game).
- **Chances: Apply.** On Item Drops, World Items and Enemy Spawns only the number under the cursor changes now; no other number moves. The page shows the sum. A step above 100 % is refused with the game's error sound: lower another number first. Nothing counts until you choose Apply; what is missing to 100 % is then shared among the entries you did not touch. Leaving without Apply keeps the old numbers.
- **Chances: easier to read.** The word "Press" no longer lies over the graph, and the backgrounds are much darker.
- **Chances: new default numbers** for items, enemies and drops. They are what a new install starts with and what Reset This Page gives. Settings you have changed stay as they are; lists you never touched follow the new numbers. The ten presets give what they gave before.
- **Effects pages: the picture behind the menu stays visible.** With Darkness above Medium it went black, and Medium was nearly black already. The still picture is now dimmed much less, and you can tell every step from the next; the game itself stays as dark as you set it. With Preview = Live your paused scene stays when you carry a light. Without one (above Medium), or when you pick Thermal or a night vision there, the still picture is shown instead.
- **Interface > Pause Menu:** the row Eileen is gone.
- **The pause menu** is in a new order: Resume, Submenu, Options, **Quick Save, Quick Load**, Map, Scrap Book, Quit To Title. The Extra Menu is called **Submenu** and has Save Game, Load Game, Floating Menu, Storage Chest and **Camera Settings** (was Camera). Eileen's outfit is no longer there: choose it in the floating menu, tab Eileen.
- **Floating menu, Items: Med Kits per Find** (1 to 99), like Drinks and Ampoules per Find.
- **Floating menu, Eileen, while Henry is her companion:** Companion Outfit shows his own outfit (only Default so far) instead of hers, and Never Cursed is grey, because it is about her. It keeps its value.
- **Mute Henry and Henry Line Volume are gone** from the menus, now that Eileen has her own voice. If Mute Henry was On, it is set to Off.
- **SH4 Content Manager 0.9.3** comes with this version (was 0.9.1).

## Details for v3.118.0 (released 2026-12-31; tested in game)

- **Paint this.** In the editor in the game, point at a wall, a floor or a thing and press P, or take the line "Paint what is in the middle" at the end of its panel. SH4 Texture Studio then goes to the same room, looks at the same place and has the picture that is there ready for painting. With a controller you use the line in the panel; it takes the middle of the picture.
- **It needs the next version of SH4 Texture Studio.** The one in this package (1.19.5) cannot do it yet. Until a newer one is there, the line is grey and says so, and the key P does nothing but tell you.
- Nothing is painted or changed in the game by this: SH4 Refined only writes down where you are looking (`game_view.ini`, beside the other files that the two programs share). With `[Textures] Poke=0`, or without SH4 Texture Studio, the line is not there at all.

## Details for v3.117.0 (released 2026-12-30; tested in game)

- **Several mods at once.** Until now one pack was on at a time. Now a whole list of them can be on together, and the first one wins: `[Content] Packs=My Edit 1|Blue Memos|HD Fonts` in `SH4Refined\SH4Refined.ini`. Where two mods change the same enemy, pickup, door or picture, the upper one counts; everything else of the lower one still works. Of settings, and of new enemies and pickups, only the first mod that has some counts. The new SH4 Content Manager makes this list for you with switches; you can also write it by hand.
- **The row Packs** (Options > Gameplay > Custom Content) shows such a list as "My Mods (3)". One step takes a single pack instead, one step back brings the list again.
- **The editor in the game** works beside other mods. It goes on with your own mod wherever it stands in the list, "Play it" shows exactly what you will get, and what you save goes to the top of the list while the other mods stay on. "Save under another name" takes the place of the mod you started from.
- **SH4 Content Manager 0.9.1 comes with it** (was 0.8.3), rebuilt as one page: every mod is a cover with a switch, you drag them into order, and it shows which one wins where two change the same thing. Adding a mod, sharing one, replacing a picture and making a font are in the same place, and every step can be undone. The page for cheats files is gone, because SH4 Refined reads none any more; your files stay. Its picture guide is new too.
- **For makers of packs:** a pack made in the editor now says in its `pack.ini` which version of SH4 Refined it needs, which one made it, and when.
- **Getting ready for Playable Eileen v1.60.0:** Eileen's slow healing moves into SH4 Refined, as one row, Eileen's Regen, On or Off (floating menu, tab Player, and her page in the Options). It keeps the speed and the wait that you have set in her file. With her versions up to v1.59.0 nothing changes: her own three rows stay, and ours is not there. The repair of a quick flick of a stick, which both mods have, will then be left to SH4 Refined too.

## Details for v3.116.0 (released 2026-12-30; tested in game)

- **A quick flick of a stick works at once.** Throw a stick from one side straight to the other and the stock game holds both sides for a moment: it reads the stick as centred until you let go of it. That is repaired for both sticks, every room, Henry and Eileen. You notice it with Analog Movement off; with it on, walking never had this fault. Playable Eileen has had the same repair for a long time and keeps it for now; without her mod it was missing.
- **The editor in the game:** the name and the note beside a thing near the lower edge of the picture no longer lie under the message there, and with a Wall Man chosen the line at the bottom only names the keys that do something for him (he has no height and no turn of his own).

## Details for v3.115.0 (released 2026-12-30; tested in game)

- **Four more kinds of enemies in the editor:** Wall Man, Wheelchair, Thief Gum Head and Tremer (editor in the game: N, New enemy, then the row Kind). There are eleven kinds now.
- **The Wall Man hangs on a wall.** Move him and he goes to the nearest flat, free wall and looks into the room; where there is none close by he turns red, and let go he is back at his old place.
- **The Wheelchair rolls only where the game has a way for it:** room 5:17 (Building World) and room 7:32 (Hospital World). The Tremer cannot be in room 2:3, the Wall Man not in room 8:10. The row Kind leaves out what a room does not take.
- **The Thief Gum Head steals as the game's own does:** one thing at a time, never a key item, never the weapon in your hand. Kill it and the thing lies there; what it still has when you enter Room 302 comes back the game's way.
- They take damage, die, drop things and stay gone like the other new enemies. A pack with one of the new kinds needs v3.115.0: an older SH4 Refined leaves out all new enemies and pickups of such a pack and says so in its log.
- **Playable Eileen's settings without the floating menu.** With `[Menu] Enabled=0` the pause menu's Extra Menu has a row "Eileen's Settings" now: one page with all her settings and nothing else. Her rows in Options > Gameplay > Player and Play As on the title menu are there then too.
- **The page Custom Content > Cheats is gone,** as v3.114.0 announced. The editor in the game does its work (floating menu, Travel, Editor). A `cheats.ini` in a pack or in `custom\cheats` is not read any more and does no harm; the log names it once.
- Repaired: with `[Menu] Enabled=0` a kept Invisible Body (Keep Cheats) still worked. No cheat is loaded then any more.

## Details for v3.114.0 (released 2026-12-30; tested in game)

- **Turn things with a ring (editor in the game).** What you chose has a ring around it, with an arrow that shows where it looks. Drag the ring and the thing turns; hold Ctrl for steps of 15 degrees; Esc or the right mouse button puts it back. R and T still turn it.
- **Your packs get the name you type.** The first "Save as a pack" asks for a name, "My Edit 1" and so on is there already; Enter keeps it. "Save under another name" makes a second pack. If you have a pack of that name, you can add your changes to it. With a controller the proposed name is taken; another one needs a keyboard.
- **The editor opens in Room 302.** You can fly through the flat and look at everything in it. Nearly all of it belongs to the story and stays; only nine pickups can be changed: the help after failed tries, and the pistol bullets of One Weapon Mode.
- **Translators can translate the editor too:** its words and the names of its rooms and things are in the word files now. (The other pages of the floating menu stay English.)
- **A crash of the original game is mended.** When more than five events wanted to start in the same moment, the game wrote over its own memory and ended. It could happen in Room 302 after jumps between worlds (Travel, the editor) before the intro was over. Now all of them start.
- **With Playable Eileen and HUD Style Stock,** the played Eileen's curse ring is drawn by SH4 Refined too, beside the game's own health gauge, so it follows the vision filters like the rest of the HUD.
- A new Playable Eileen beside older SH4 Refined settings now starts with the HUD of a new install (HUD Style Glass) instead of the game's own.
- **For makers of packs: the page Custom Content > Cheats goes with the next version.** The editor in the game does its work now: enemy health, speed and damage, doors, pickups. A `cheats.ini` in a pack is not read any more from then on.
- F5 (Play it) works while the editor's panel is open too.
- Not seen yet: the ring and the name window with a real controller, a changed pickup of Room 302 in One Weapon Mode, and the ring from close to the floor.

## Details for v3.113.0 (released 2026-12-30; tested in game)

- **New enemies and pickups in the editor.** Floating menu (F8), Travel, Editor, then N (controller: Y, the two top lines): "New enemy" and "New pickup" put something into the room that was never there. It hangs on your mouse or stick until you put it down; an arrow on the floor shows where it looks. Seven enemies (Sniffer Dog, Tough Sniffer Dog, Hummer, Gum Head, Twin Victim, Whitestool, Bottom) and nine pickups (bullets, Silver Bullets, Holy Candle, Sword of Obedience, Saint Medallion, Nutrition Drink, Ampoule, Portable Medical Kit). F5 plays it at once, "Save as a pack" keeps it.
- Up to 8 new enemies and 8 new pickups in a room, 256 in a pack. What you kill or take is remembered in your save game; what you left alive stands there again, healthy. "Enemies Return" brings the killed ones back. They leave Supply Drops like other enemies of their kind. Another pack starts anew.
- Some rooms take no new enemies because their story needs them as they are, and Room 302 takes nothing new. The line in the list is grey then and says why.
- Packs carry them in one more small text file, `places\new.things.txt`; the README describes it, so that other programs can write it too.
- **Enemy Copies cost nothing any more in a full world.** The game remembers at most 64 enemies that you met. When that list was full, a copy could push out one of the game's own: a wounded enemy came back healthy. It is put back now.
- **Settings that belong together stand together in the floating menu.** Ghost Teleport is on Combat, under Powers (it was on Player). With Playable Eileen installed, both curse rings stand side by side on HUD: Curse Meter, Meter Place and Meter Size are the ring of the Eileen you play, Companion Meter is the ring of the one at your side. Eileen's own regeneration stands below Regeneration on Player. Drop Rate stands once, on Random.
- Not seen yet: the new things with a real controller, and in the ending's ranking of a whole play-through.

## Details for v3.112.0 (released 2026-12-30; tested in game)

- **Title Menu** (new row, Options > Interface): what SH4 Refined adds to the title screen. "Full" as before: the word under the logo and the line that chooses who you play. "No Word" leaves the word away. "Stock" is the title menu as the game made it. It changes at once, also when you open the Options from the title.
- **No hand in the peephole any more.** With First Person Hands on, the hand stayed in the picture while you looked through the peephole of Room 302's front door or through the hole in the wall. It is hidden now for as long as you look, for Henry and for Eileen.
- **Lantern Shadows** (new row, Options > Effects > Environment, below Lantern; Off at first): walls, furniture and figures really stop the lantern's light. With Off it can shine through thin walls, as up to now. It needs Darkness and the Lantern, and takes some more work from the graphics card. Until now it was a hidden line of the settings file.
- **The editor** knows 82 more names in the first visit to the Subway: "Examine King Line entrance" instead of "Examine point 12". They come from the SH4 Unreal project.
- **One installer for both mods.** `Install SH4 Refined.cmd` now looks up the newest version of [Playable Eileen](https://github.com/Gear2ndGandalf/sh4-playable-eileen), the separate mod that lets you play as Eileen Galvin, and asks whether to download and install it too. Enter leaves it out. The download is checked before it is used; without a connection SH4 Refined installs as always.
- v3.101.1 to v3.107.0 are now marked as tested in the game.

## Details for v3.111.0 (released 2026-12-30; tested in game)

- **An editor inside the game.** Floating menu (F8), page Travel, the first row "Editor". The game stands still while you fly through the room and change what is in it: move and turn enemies and things, take enemies out, choose what a pickup holds, change the health, speed and damage of a kind of enemy, lock or open doors. Mouse and keyboard or a controller; the line at the bottom names the keys.
- **Play it** (F5) loads the room again with your changes, so that you can try them at once. **Save as a pack** makes a content pack of them ("My Edit 1", 2, ...) and puts it in use; copy its folder to share it. A pack made by somebody else is never written over.
- B makes the picture in the editor brighter (twice, four, eight times), H flies back to where you began, Ctrl+Z and Ctrl+Y undo and do again.
- What it cannot do yet: Room 302, key items, new things. An enemy that the story may wait for stays. A door that you lock may be one you need: the editor warns, and Travel gets you out.
- Seen in a real fight since (2026-12-31, our own copy): a Sniffer Dog with damage x3 bit for about 40 health instead of 12 to 13, and with damage 0 for nothing; Hummers flew faster at speed x2 and slower at x0.3. A dog's speed cannot be changed (the game never reads that number), as the editor says. Not seen yet: the editor with a real controller. The Cheats page of Custom Content stays until the editor can do what it does.
- `[Menu] Editor=0` in `SH4Refined.ini` takes the row away. See "The editor in the game" in the README.

## Details for v3.110.0 (released 2026-12-30; tested in game)

- **Packs can do more than move things.** The place list of a content pack may now also: take an enemy out of a room (not one that the story may wait for), change what an ordinary pickup holds, change the health, speed and damage of a kind of enemy, and lock a door for good or open one that was locked. This is the ground for the editor that will come into the game itself.
- A file with anything else in it is still refused as a whole, and the log says which line and why. With the pack off, everything is as before. A pack can lock a door that you need: Travel in the floating menu gets you out. See "Place lists" in the README.
- The Randomizer works beside such packs: what a pack took out or chose is left alone. Supply Drops looks at the changed health and damage.

## Details for v3.109.0 (released 2026-12-30; tested in game)

**Low Mist**
- In the Forest World it follows the ground: it climbs the hills instead of ending in a level line, and no longer hangs in the air above trees and rocks.
- The red or grey flecks on the round wall of the Water Prison's roof are gone, and beside the void there the mist ends more smoothly.
- In the Building World it no longer breaks in a jagged edge between two floors.

**Fog and Depth of Field**
- Both were missing for the whole stay in some small rooms, when you came in with every wall close to you. They are there now.

**See Through Walls**
- Walls and floors that fade keep the lantern's light, with your shadow and the room's shadows on them. Before, a wall that began to fade turned black for a moment, and the picture flickered.
- The camera no longer sinks under the ground when it looks up at you from past a wall, so the floor under your feet stays, and the lantern's shadows no longer flicker there.
- In small rooms, such as the Hospital's, the walls, the floor and the furniture no longer fade together as one piece.
- A fading wall right in front of the camera thins out instead of lying over the picture.
- Still open: on open stairs the camera can still go below the steps, and the game's own lamp shadows are missing on what fades.

**Menus**
- Options: on every page the blue rows, which open another page, now stand at the top.
- Title menu: with Playable Eileen installed, the row shows only the name, Henry or Eileen. Left and Right change it, as before.

## Details for v3.108.0 (released 2026-12-29; tested in game)

**Henry at Eileen's side, in the menus**
- With Playable Eileen v1.55.0 or later: a new row Companion under Play As, in Options > Gameplay > Player and on the page Eileen of the floating menu. It says who walks with you while you play Eileen: Eileen or Henry. The change comes with the next door.
- While Henry walks with you, the page Eileen names him: His Health, He Is Unhurt, He Follows. "He Is Unhurt" works for him.
- His weapon keeps its shadow on dark floors, as Eileen's does.
- Without Playable Eileen, or with an older version of it, nothing changes.

## Details for v3.107.0 (tested in game)

**The randomizer's presets in the floating menu**
- The page Random starts with Preset, Load Preset and Drop Rate. Pick a preset with Left and Right (nothing changes yet), then choose Load Preset and confirm. The menu says how many settings changed.
- Your own presets stand in the same list, under the names you gave them.
- The menu and Options > Gameplay > Randomizer > Chances share one choice: what you pick in one place is picked in the other.
- "Supply Drops" on the page Items is now called Drop Rate, as in the Options. It is one setting, shown on both pages.

**For makers of content packs**
- The guide in `SH4Refined\data\custom_example` now explains place lists (the folder "places" of a pack).

## Details for v3.106.0 (tested in game)

**Randomizer: new Chances pages**
- Three pages instead of the old lists: Item Drops (what enemies leave), World Items (what lies in the rooms) and Enemy Spawns (which enemies appear).
- Beside the rows stands a window with a picture of the item or enemy you are setting, how often it comes ("1 in 38 kills") and a pie chart of everything else. It follows every change at once, and small arrows show what went up or down.
- On Item Drops you pick an item, set its rarity, pick an enemy (or all of them) and set the chance directly. What you add is taken from "nothing", so the other items keep their chances. On World Items and Enemy Spawns the others share the rest.
- Steps of 0.5 %, finer below 1 %. Reset This Item and Reset This Page put the defaults back. (v3.119.0: nothing counts before you press Apply; see the page tables below.)
- Gone: Fine Tune, copy and paste, the steps for all weapons and all victims, and the other chart styles. Your saved chances and presets stay as they are.
- One Weapon Mode and Weapon Limits moved from Randomizer to Chances.
- Your own presets can be renamed: F2 on Save Preset, type the name, Enter.

**Random Music works now**
- In the versions before, most worlds had no music at all while Random Music was On. Now each world really plays another world's music, and switching it or rolling a new seed changes the music at once.

**New: Random Sounds**
- Enemies and things sound like others of their kind. "Everything" also takes Henry's voice, steps and the menus. Spoken lines stay, and so do Playable Eileen's voice and weapons.
- Both are in the floating menu and on Options > Gameplay > Randomizer.

## Details for v3.105.0 (tested in game)

Built and tested offline, then played.

**Playable Eileen: her own weapons in the item randomizer**
- With Items on, Eileen's Bag, the Submachine Gun, the Nightstick, the Riding Crop and the Chain can now lie anywhere in the world, and each one is laid out for you at least once in a game (walk past it, and it lies again in a later world). The chain also keeps its own place in the Forest World.
- The places where the game itself lays her weapons now join in: anything may lie there.
- They appear while you play as Eileen and do not have the weapon yet. Playing as Henry changes nothing.
- Item Types and the chances list them, each with its own share. Enemies can drop them too, as rarely as Henry's weapons of the same rarity (Items must be on). She never gets one she already has.
- Needs Playable Eileen v1.53.0 or newer, which comes out next. With an older one everything stays as it was.

**For makers of content packs**
- A pack can now move things in the rooms: a place list from the room editor, in the pack's folder "places". It is used while the pack is the one in use, and switching the pack off puts everything back at once.
- A list that would change anything but places and turns is refused as a whole, and the log says why.
- Enemies placed by a pack stay there with Spawn Site on; the randomizer still chooses which enemy it is.

## Details for v3.104.0 (tested in game)

Built and tested offline, then played.

**Play As: enemies and other people**
- New section at the end of the page Enemies in the floating menu: play as an enemy or person in this room, or as any of 17 kinds of beings (28 looks). You walk and strike as that being, and the others can strike you.
- "Here in this room" takes over one that stands near you. "All beings" brings one of your choice behind the next door. A being that cannot be had now is grey, with the reason.
- "What You Can Do" names the buttons of that being: a ghost goes through walls, a Gum Head can drop from the ceiling, and you can go to the room behind a door. Rows below it: Strength, Enemies Hunt You, Can Hurt Eileen (On or Off).
- Back to Henry: the row on the page, Backspace, or RB + B on the pad. A load, a cutscene, Room 302 or the being's defeat gives you back too. Henry's health and belt are as before.
- Saving, the phone and F5 are refused while a being is played. Ghost Teleport and No Clip rest, and Stand Still, Invisible Body and Hit Each Other are grey.
- Works beside Playable Eileen: you come back as whoever you were.

**Fixed**
- Travel and F9 could crash the game if Henry was defeated in the very moment the room change began. He can no longer be hurt while the change is under way; in the new room everything is as before.
## Details for v3.103.0 (tested in game)

Built and tested offline, then played.

**Chances**
- Item Rarity > Item: the items now come rarity by rarity: all Common ones, then Uncommon, Rare, Legendary, Mythic and Any Kill. The line below says where you are, for example "Rare: 3 of 8." An item whose rarity you just changed is left from its old place, so you can change a whole group one after the other.
- Save Preset: save what is set on the Chances page as your own preset, up to five of them. They follow the built-in ones in the Preset row. Each is a file in `SH4Refined\presets` (`My Preset 1.ini` to `My Preset 5.ini`) that you can share. Press F2 on a saved slot to give it a name of your own (up to 13 letters, digits, spaces, `.` and `-`): Enter keeps it, Esc leaves the old one. Updates and uninstalling leave these files alone. If you go back to v3.102.0 or older, that version moves them to `SH4Refined\logs\retired\presets`.
- The built-in presets now differ in Door Chase. Vanilla and Generous: nobody follows. Casual and Hunted: only monsters. Scarce and Haunted: only victims. Classic, Balanced, Brutal and Nightmare: both.
- A number you changed just before you loaded a preset is now saved first, so Undo gives it back.
- Fixed: "Press Enter again" on the Chances pages (loading a preset, Reset This Enemy, pasting in Fine Tune) only took the second press within a quarter of a second. Now you have the six seconds it was meant to give.
- Fixed: a change on Item Rarity was written to `SH4Refined.ini` only when you left the page. Now it is written half a second later.

**Title menu**
- With Playable Eileen installed, the title menu has the line Play As: Henry or Eileen. Left and Right choose, and your choice counts for the next New Game or Load. New hidden key `[Interface] TitlePlayAs` (0 = no line).
- Below the game's logo stands "Refined", or "Refined Eileen" while you play as Eileen. New hidden key `[Interface] TitleWord` (0 = no word). With a logo picture of your own, no word is drawn.

**Playable Eileen**
- With Playable Eileen v1.50.0 or newer, English messages and subtitles that speak of Henry can name Eileen while you play as her. The words come from her mod. Its key `[General] Texts=0` gives the game's own back.

**Options menu**
- The wavy background is replaced by a still 4K picture: Room 302's door with its chains, seen from inside, and somebody outside. It fills wide screens too, up to 32:9.
## Details for v3.102.0 (tested in game)

Built and tested offline, then played.

**Cheats with Playable Eileen**
- Player Size, Endless Candles and Regeneration now work with Playable Eileen too, On or Off. Before, their rows were grey while she was installed.
- Player Size also sizes her hair, her clothes and the weapon in her hand. In Room 302 and in cutscenes everyone has the normal size, as before. It changes the looks only: reach and hits stay the same.
- Regeneration works beside her own slow healing. You get the faster of the two, never both added up. Off leaves only hers, and the line below the row says so.
- One-Hit Kill, Damage Dealt, Dark Pact and Life Steal now count for the shots of her submachine gun.

**Lantern and Darkness**
- The lantern now also lights the parts of a wall that are painted almost black, most of all in the nightmare at the start in Room 302. This belongs to the lantern with shadows (`LanternPass=1`). New key `[ScreenEffects] LanternLift` (0 to 3, default 1.5; 0 = as before). In that nightmare it counts twice.
- The lantern's shadows no longer flicker for one picture when you leave the pause menu, the inventory, the map or a text, when you open the floating menu, or after a cutscene.
- See Through Walls: an opened wall stays open behind the pause menu.

**Cutscenes**
- Voice Volume now sets how loud cutscenes and films are, with all their sound: speech, music and noises are one track there. Before, they followed Music Volume. Only two films that hold nothing but music, one of them the credits, still follow Music Volume.
- Fog now also shows in Room 302's cutscenes when In Cutscenes is On.
- Cutscene Filter is now in the floating menu too (Picture), and its line says what it covers. With it Off, a look through Room 302's windows, peephole or wall hole keeps your filter. Also with it Off, cutscenes are no longer nearly black with Infrared Vision, or greyer than normal with Thermal and the night visions.

**Floating menu**
- Move the menu with the right stick. It stays inside the picture and remembers its place. Click the right stick to put it back.

**Revolver**
- The two texts when you find the Revolver before Richard's scene no longer give the scene away. After it, the game's own text is back.

**Installing**
- One installer for both mods: put the Playable Eileen zip beside SH4 Refined's installer, and it offers to install or update her as well. Without her zip it works as before.

## Details for v3.101.1 (tested in game)

Built and tested offline, then played.

**Darkness in cutscenes**
- Cutscenes are no longer black with the Darkness row at Pitch Black. Their shots are often out of reach of your own light, so whole scenes went by with only the subtitles to see. A cutscene is now never darker than Low, also at Medium, High and Ultra. As soon as you play again, it is as dark as you chose.

## Details for v3.101.0 (tested in game)

Built and tested offline, then played.

**HD textures and memory**
- `[Textures] Pool=1` (HD pictures in video memory only) now also works with dgVoodoo2, where it was ignored before. In Room 302 with a 4096 texture pack that leaves about 500 MB more of the game's 2 GB free. The default stays 0; set it in `SH4Refined.ini` if you use a large texture pack.
- When memory runs short, HD pictures load at half or quarter size, or the game's own picture is used, instead of risking a crash. While there is room, nothing changes. With `Pool=0` beside dgVoodoo2 memory often runs short in Room 302, so a large pack may look softer there than before; `Pool=1` avoids that. The hidden key `[Textures] KeepFreeMB` says how much stays free; 0 turns it off.
- After a change of resolution or display mode that fails at first, the HD pictures come back with the next try, and no picture stays black.

## Details for v3.100.1 (tested in game)

Built and tested offline, then played.

**Fixed**
- A fault of the original game: files it keeps in memory could be damaged when it moved them. It showed as black spikes or bars on characters, or broken bits of a room, after several scenes or rooms in a row. The repair works with Henry and with Playable Eileen.
- After meeting Cynthia in the Subway World, a later enemy could be mistaken for her. Under Spirit Vision it kept a person's soul fire that never went out, under Thermal Vision it never cooled after its death, and Fade In left it out. It also caused a caught fault when the pause menu opened.

## Details for v3.100.0 (tested in game)

Built and tested offline, then played.

**Henry's Hand (Room 302)**
- New row Henry's Hand under Room 302 > Henry's Body, off by default: in first person in Room 302, Henry reaches for doors and for the things you use, and a door opens when his hand is there.
- With a Playable Eileen older than v1.45 installed, the row is grey.

**Focus Radius (depth of field)**
- New row Options > Effects > Depth of Field > Focus Radius (Narrow / Normal / Wide), also in the floating menu under Picture: how much stays sharp around you with the game's far cameras (not the Shoulder camera). Normal is what you had.

## Details for v3.99.0 (tested in game)

Built and tested offline, then played.

**Lens Effects with anti-aliasing**
- With anti-aliasing on (2x, 4x or 8x), Breath was not drawn at all, and Rain, Frost and Cracks did not bend the picture behind the glass. Now all four look the same as without anti-aliasing.

**Shadows**
- Your shadow no longer disappears on floors the original game marks as shade, for example in the long passage of the Subway World. You, Eileen and monsters keep it there in 22 rooms, the shadow your lantern throws included. `[Shadows] GapLight=0` brings the original game's way back.

**Menus**
- Hold the left mouse button on the arrows of Music, SFX and Voice Volume (Options > Sound) to keep changing them.
- Load Game from the pause menu stays silent until the loaded room starts. Before, the music of the room you left came back behind the black screen.

**Ghosts**
- Ghosts that follow you no longer come unseen into a small Subway World room and the Building World's elevator. They wait outside.
- With Enemies randomized, the copy of a story ghost no longer comes back as the ghost itself instead of its random type.

**With Playable Eileen v1.46.0 or newer**
- Her street scene in endings 1 and 2 plays in daylight, whatever your Darkness is set to. After the scene your Darkness is back at once.

## Details for v3.98.0 (tested in game)

Built and tested offline, then played. The second step of joining SH4 Refined and Playable Eileen.

**Eileen in Room 302** (with Playable Eileen v1.45.0 or newer, while you play her)
- Her reaching hand is SH4 Refined's now: her right hand goes out to the doors and things you use, and a door waits for it, as before.
- Her walk is SH4 Refined's too: a soft start and stop, and the left stick at any angle and push, as before.
- Four new rows in Options > Controls > Room 302 > Eileen's Body: Arm Reach, Arm Reach Near, Arm Reach Delay and Analog Walk. Your values from `SH4PlayableEileen.ini` are taken over once; that file is not changed. The row Arm Reach in the floating menu's Eileen tab is gone, because it stands here now.
- If her outfit changes while a door waits for her hand, the door opens at once. Before, it waited on with the new body.

**Prepared for her next version**
- SH4 Refined can draw her curse meter and her selection colours in the belt and the item box exactly as she does. Playable Eileen v1.45.0 still draws them herself, so nothing changes yet.

Without Playable Eileen, with an older version of it, or while you play Henry, nothing changes.

## Details for v3.97.0 (tested in game)

Built and tested offline, then played. The first step of joining SH4 Refined and Playable Eileen.

**Playable Eileen's settings in SH4 Refined's menus** (with Playable Eileen v1.45.0 or newer)
- Floating menu, tab Eileen: Play As, her look, her rules while you play her, how she is at your side, her scenes, her HUD and her Room 302 settings, each under its own heading. Skip Scenes, Skip Movies and Skip Peepholes stand in the Settings tab under Cutscenes.
- Options > Gameplay > Player: Play As, a page Eileen (Outfit, Blood, Condition, Grace Period, Eileen, Eileen In Scenes, Eileen In Endings, Fits) and the three Skip rows. Like every other row there, a change is kept with Yes and forgotten with No.
- Her own settings window and its pause row are gone while SH4 Refined shows her settings, and come back when it cannot, for example with the floating menu switched off.
- Every setting is still kept in `SH4PlayableEileen.ini`. A row that SH4 Refined has already, such as the health display, is shown once only.
- A row that cannot be used now says why, and Play As says when it waits for a safe moment.
- Packs can translate her words in Options, like all others there.

Without Playable Eileen, or with an older version of it, nothing changes.

## Details for v3.96.0 (tested in game)

Built and tested offline, then played. Two repairs for high frame rates.

**Camera Feel (with Playable Eileen)**
- The lean and the nod of the camera in Eileen's first-person view in Room 302 are now as strong at every frame rate as at 60 fps. The formula is the one Playable Eileen uses since its v1.44.0.

**Steps and dodges (without Playable Eileen)**
- With Lock-On Walk Off, Henry steps again with his weapon raised at 60, 120 and 180 fps. Up to v3.95.1 a full push only turned him, because the game compares one tick's push of the stick with a value made for 30 fps.
- A dodge goes to the side you push at every frame rate. Up to v3.95.1 a light push at 60 fps, a half push at 120 fps and even a full push at 180 fps always gave the step back.
- A full push of the stick during a held attack acts as it does at 30 fps.
- With Playable Eileen installed nothing changes: it has the same repair, and SH4 Refined leaves these places to it.

## Details for v3.95.1 (tested in game)

Built and tested offline, then played. Repairs after the play of v3.94.0 and v3.95.0.

**Lantern**
- The Lantern now hangs before you instead of at your side: your face is about twice as bright, and the room stays as bright as it was. In cutscenes it hangs in the same place.
- It keeps out of walls, weapons and other people, and follows faster when you turn.
- The shadows from the Lantern's own light (`[ScreenEffects] LanternPass=1`) have slightly soft edges when Shadow Edge is on Soft. This needs the Direct3D 11 or 12 renderer; with the Stock renderer they stay hard.

**Shadows**
- Your shadow no longer vanishes between two lamps: where no lamp of the room reaches you or a monster, the nearest one throws the shadow. The original game has such gaps in 26 room lightings, for example in the Subway World and in Room 302. `[Shadows] GapLight=0` brings the original way back.

**Low Mist**
- No more black strips beside walls where a room has a gap, as at the ends of the Subway's corridors.
- Mist on stairs, landings and platforms stays on its floor: no more bands on walls, patches on steps, or mist hanging in the air beside a platform.

**See Through Walls**
- The living red walls in the Subway World open too, even while they move.

**Good to know**
- With the Lantern's own light, a wall or the side of a piece of furniture that is almost exactly in line with the flame can light up a step too early.
- Low Mist still lies on real landings of stairs, and there it can be seen from below as a small band.

## Details for v3.95.0 (tested in game)

**Menu Words: translations of SH4 Refined's own words** (v3.95.0). A new row, Interface > Menu Words, next to Language, offers English and every installed pack that holds a `text\refined.txt` file. The choice is its own: it works together with any art pack, switching the active pack does not change it, and it acts at once. It translates SH4 Refined's words in Options, the pause menu and its notices; the game's own words stay as the Language row has them, the floating menu stays English in this version, and a few texts may still show in English. Letters of the western European languages show as written; Polish, Czech, Turkish, Hungarian, Romanian and similar special letters show as plain letters; Russian and Bulgarian show in their own letters since v4.2.0 (see "Cyrillic letters" below); Greek and Japanese do not work yet. Since v3.114.0 it also translates the editor inside the game, with the names of rooms and things in a section of their own at the end of the list (keep `{0}` to `{5}` in its bottom lines: they stand for the controller's buttons; packs' names, files and logs stay English). A half-finished file is fine. How to write one: `SH4Refined\data\custom_example\README.txt`, section 8.

**Seven languages come with SH4 Refined** (v4.3.0): Dutch, French, German, Italian, Portuguese, Russian and Spanish, 2,244 texts each, made by the SH4 Content Manager project. The installer puts them into `SH4Refined\custom\` as seven folders (`German Menus` and so on, each with `pack.ini` and `text\refined.txt`); the menus stay English until you choose one under Menu Words.
- **First drafts:** written and checked by AI programs, not yet read by native speakers. Corrections are welcome.
- **What stays as it is:** the floating menu (F8) is in English, and the rows Resolution, Brightness, Gamma, Vibration, Language, Blood Colour, Subtitles and Exit keep the game's own language.
- **Your changes are safe.** The installer writes down what it put there (`SH4Refined\data\install\languages.install.csv`). An update replaces a text only while it is still that one; a text you changed, a folder of that name that was yours before, and a language you took out stay as they are. Uninstalling takes the unchanged ones along. Without them: `Install SH4 Refined.cmd -NoLanguages`.
- **A folder that holds nothing but a translation** (`text\refined.txt`, `pack.ini`, a cover) is no longer offered in the row Packs and no longer counts as a mod that is on there: it is chosen under Menu Words only. One that your own list `[Content] Packs` names stays in it. The log says how many there are: `custom: 7 folder(s) hold only a menu translation`.

**Cyrillic letters** (v4.2.0). When the translation chosen under Menu Words has Cyrillic letters, SH4 Refined draws them in Options, the pause menu and its notices, in every Menu Font, and takes its hands off again as soon as another language is chosen. The capital and small letters from A to Ya and Yo are there (Russian, Bulgarian). The game's own texts keep the game's own languages.
- **How:** letters that look like a Latin one (A, B, E, K ...) use it; the other 46 are drawn by SH4 Refined in places of the game's font that no text of the game uses. The pictures are in `SH4Refined\data\fonts\EBGaramond.sh4cyr` and `CormorantGaramond.sh4cyr` (with the fonts' free licence). Stock and Crimson Text take EB Garamond's.
- **Limits:** letters that only Ukrainian, Belarusian, Serbian or Macedonian have are missing; a text with one of them stays English. The editor in the game and the notice line of the open floating menu stay English with a Cyrillic translation, because their small letters have no Cyrillic ones.
- **In the log:** `font: the Cyrillic letters are ready`. If another mod changed the game's two font functions (00556BC0, 00556960), the log says so and such texts stay English.

## Details for v3.94.0 (tested in game)

Built and tested offline, then played.

**Eileen's body in Room 302 (with Playable Eileen)**
- When you play as Eileen in Room 302 and look down, SH4 Refined can now show her own body: chest, arms and legs, and her walk as you move. Her head and hair stay out of view.
- New page Options > Controls > Room 302 > Eileen's Body: Show Body, Hide Head, Eye Height, Camera Ahead and Camera Feel. Your values from Playable Eileen are taken over once; its own file is not changed.
- It needs a coming version of Playable Eileen that hands her body to SH4 Refined. With the versions out today nothing changes: Playable Eileen shows her as before, and the new rows are grey.
- Henry's body is unchanged.

**Voice Volume covers more**
- Voice Volume now also lowers the talks in Room 302 and the other rooms, what Eileen says on the way, the clean radio pieces, the cassette, the diary read aloud, the whispers in the walls and the child's voice. So far it lowered only the voices of Henry and Eileen in play.
- Full cutscenes and the films stay as they are: their speech is mixed with the music in one track, so it cannot be lowered alone. The same goes for telephone calls and the radio under static.

## Details for v3.93.1 (tested in game)

Built and tested offline, then played. Repairs after the first play of v3.93.0.

**Lantern (Darkness at Pitch Black)**
- You are no longer a black shape beside your own lantern: its shadow falls on the room, not on the people in it.
- The lantern is held further out, about an arm's length to the side and in front (since v3.95.1 it hangs before you). Your shadow is much narrower and more of the room is lit.
- In cutscenes people and doors are lit where they really stand; so far they stayed black.
- In cutscenes the light reaches further when the camera looks at somebody far from the one who carries it, as in the first meeting with Cynthia. In a few shots the carrier stands too far away; those stay dark.
- The experimental light of its own (`[ScreenEffects] LanternPass=1`) works with dgVoodoo2 now. So far it switched itself off after a second, and it costs much less time.

**Low Mist**
- Mist on a roof or an upper floor can be seen from below, as a band over its edge.
- Mist no longer hangs in the empty sky or lies on machines, and it covers the whole floor around cars and other things. More than half of the rooms have a better map of where mist lies.
- The line where the water ends, outside the Water Prison, no longer shows with Low Mist and the other fogs.

**See Through Walls**
- The very faint trace of a wall that hides you (since v3.91.3) never appeared with dgVoodoo2: the wall went completely. It appears now. If you like it better without, set `[Camera] SeeThroughFaint=0`.
- With the Stock renderer, room parts could be drawn wrong after a wall had faded. Repaired.

**Lens Strength** reads Low, Medium, High (it was Low, Normal, High). A saved "Normal" is read as Medium and looks the same; presets and packs with the old word keep working.

**Good to know**
- The floor close to the lantern is up to 3 percent brighter than before.
- Seen very steeply from below, the end of a mist band can look slightly wavy.

## Details for v3.93.0 (tested in game)

Built and tested offline, then played.

**Lens Effect (new row in Options > Effects > Film Grain, and in the floating menu)**
- Something on the glass in front of you. Pick one: Off, Rain, Frost, Breath or Cracks. It goes together with any film grain, or with none.
- **Frost:** ice crystals creep in from the edges of the screen, in about 20 seconds. When you run they draw back in a few seconds. They grow differently in every room.
- **Breath:** your breath fogs the lower left corner of the glass and dries again, with fine drops that stay a little longer. Calm it comes every three to four seconds, hurt or running every two.
- **Cracks:** nothing while you are healthy. The more health you lose, the further dark veins and fine cracks grow in from the edges, beating with your heart. When you heal they draw back slowly.
- **Lens Strength** (the row below): Low, Medium or High.
- The middle of the screen stays free. Night Vision, Night Mono and Memo Sketch show the glass in their own way, in Thermal Vision breath and veins are warm, and Spirit Vision shows none of it.
- The preview on the page shows the effect you picked.

**Rain has moved**
- Rain was a Grain Type; now it is a Lens Effect, so you can have it with any grain. If you had Rain, you keep it: your setting is read once as Lens Effect Rain with Fine grain, and Noise Strength gives its strength. Presets and packs with Rain keep working.

**Good to know**
- A Lens Effect does not need the game's own Film Grain switch. If you had Rain as the Grain Type but Film Grain Off, you saw no rain so far; now you see it (set Lens Effect to Off if you do not want it).
- Rain no longer takes the Grain Colour.
- New settings keys: `[ScreenEffects] LensEffect` (Off, Rain, Frost, Breath, Cracks) and `[ScreenEffects] LensStrength` (Low, Medium, High; "Normal" of v3.93.0 is read as Medium). Lens Effect is Off by default.
- There is no public v3.92.


## Details for v3.91.3 (tested in game)

Built and tested offline (unit tests with the game's own shadow code, real rooms), then played. Three new settings keys, no new row in Options. The first three points repair what the first look at v3.91.2 showed.

- **You can be seen in Pitch Black.** One lamp at the hip lights only what faces it, so from behind you were black. The Lantern's light now also comes back from floor and walls: a soft light in its colour, from all sides, that goes up and down with the flame. Others who stand in the light get half of it. Torch and candles do the same in Pitch Black. Lantern off: as dark as before.
- **A clean black sky.** The empty background is now darkened before the room is drawn, and no longer after everything else. So far buildings no longer keep the light of the drifting dust as a cloudy shape while the sky beside them is black, and black instead of grey shows where a wall is gone.
- **A wall that hides you stays there, very faint.** See Through Walls still fades it as a whole, from corner to corner, but a quarter of it stays to be seen. Small things (crates, railings, pipes) go completely. `[Camera] SeeThroughFaint` sets how much stays, in percent (0 to 60; 0 = it goes completely, as in v3.91.2).
- **Shadows change softly from lamp to lamp.** When the light on you or a monster changes, the old shadow fades out while the new one fades in, in 0.4 seconds. It used to jump from one side to the other. `[Shadows] LightFade` sets the time in milliseconds; 0 brings the jump back. In a cut to another picture, at a door and after a load the shadow still changes at once.
- **The Lantern can have a light of its own (experimental, off by default).** With `[ScreenEffects] LanternPass=1` every point of a room is lit by itself, and walls, furniture and figures stop the light and throw hard shadows. The light no longer shines through thin walls. It costs graphics power, most of all in the Hospital World.

**Good to know**
- With the Lantern's own light on, doors and loose things are lit but throw no shadow; fences and leaves throw none either. Cutscenes keep the simpler light. Things that See Through Walls fades away get no light from it.
- If the graphics card refuses a step of it, the Lantern goes back to the simpler light by itself, and the log says so.


## Details for v3.91.2 (first played 2026-12-26)

Built and tested offline (unit tests, drawn test pictures of real rooms), then played. v3.91.2 repairs what the play of v3.91.1 showed. No setting is added or changed.

- **Low Mist lies in the world.** Every floor, landing and roof has its own mist, all at the same time, and it no longer follows you. Stairs stay clear, also the long spiral of the Water Prison. Mist on a roof ends at the edge of the roof. Rolling Fog, Rust Haze and Ground Fog follow the same rule for the part that lies on the ground.
- **Our fogs hide the edge of the world.** With a fog of ours on, the end of the water outside the Water Prison no longer shows, and far houses in the Building World no longer stand out bright against the black sky. The same goes for the Subway platforms and other rooms that are open to nothing. With Darkness on, the bright sky outside the Water Prison grows dark too while a fog is on.
- **See Through Walls takes whole objects.** A pillar, a crate, a railing with its posts or a wall from corner to corner, with its posters, trim and doors, fades as one. There are no blocky pieces and there is no oval. Small takes only what hides you; Wide also takes what hides the place round you. Behind a whole wall you may see black: nothing is built there.
- **Lantern:** Short now lights about 4 metres and Long about 7 (2.4 and 3.7 before). Close to you it is not brighter than before. It also burns in cutscenes in which your character appears, and goes out softly in the others.
- **The floating menu opens over the game's text:** while someone speaks or the radio plays, over an examined thing, a question, a memo or an item text. The text and its sound wait and go on when you close the menu.

**Good to know**
- The light of the Lantern still passes through thin walls. With the longer reach you will notice it more, most of all in the Building World.
- Mist needs a floor you could stand on. The street far below the roofs, and the depth under the walkway of the Water Prison, have none. In rooms that are all stairs (the escalator of the Subway World, the spiral at the foot of the Water Prison) Low Mist hardly shows.
- The floating menu still does not open in a cutscene, over the save menu, the chest, a key pad or the scrapbook, or while you dial the telephone.


## Details for v3.91.1 (first played 2026-12-26; what was found then is repaired in v3.91.2)

Built and tested offline (unit tests, drawn test pictures of real rooms), then played. v3.91.1 repairs what the first play of v3.91.0 showed. No setting changes.

- **See Through Walls** now opens only what really hides you, and all of it. Until v3.91.0 everything in front of one straight cut through you went: at slanted views pieces of walls and objects stayed solid beside you, and far walls that the cut also met disappeared, so that you could look out of the map. Now the mod asks for each part of the picture what stands between the camera and the place you are in. Walls that you see from the camera's side stay.
- The opening comes at once (within about a tenth of a second) and covers you whole. The fine dots are only at its rim.
- The camera may still stand behind a wall. In rooms with open sky you see the sky, as you do from where you stand.
- The first moments after a door the walls stay whole while the mod reads the new room. If a room cannot be read, the camera keeps in front of walls there, as with Off.
- **Lantern:** it no longer stays dark after a door. It could go out for the rest of the session when a door was passed at the wrong moment. The same guard now protects the darkness of the rooms and the ground mist.
- **Low Mist** and the other fogs keep their soft look when Eileen fires her submachine gun. Its muzzle flash left the fog drawn in flat pieces.
- **Bar Place** (floating menu, HUD) has a sample now: the bars over the figures, or listed in the corner.

## Details for v3.91.0 (first played 2026-12-26; the faults found then are repaired in v3.91.1)

Built and tested offline (unit tests, the build and drawn test pictures), then played. v3.91.0 brings a true Darkness, a longer and re-sorted floating menu, 13 new cheats and a HUD Look row.

**Darkness**
- The Darkness row (Options > Effects > Environment, and the floating menu's Picture tab) is now a true darkness: what no lamp, candle or window lights sinks towards black. It has six values: **Off**, Low, Medium, High, Ultra and Pitch Black. Off is the game's own picture.

- **Pitch Black** takes away all light of the rooms: no lamps, no windows, no daylight, and no Bloom. Only your own light is left: a placed Holy Candle, a burning Torch, the flash of a stun gun or of Eileen's shots, and the new Lantern.
- People, monsters, the weapon in your hand and items on the floor go as dark as the room. They light up in a lamp's pool of light or in your own light.
- The glow of lamps, the far haze and every fog dim with the room.
- Blood, stains, water, dust and smoke no longer glow in Pitch Black. They show only where your own light falls. On Low to Ultra they look as in the game.
- The street and car lamps outside the window of Room 302 dim on every step.

**Lantern** (new)
- A small warm flame for dark rooms, before you since v3.95.1 so that your face is lit (at your side before). The row is Options > Effects > Environment > Lantern, and under Darkness in the floating menu's Picture tab: **Off**, Short or Long (since v3.91.2 about 4 and 7 metres; 2.4 and 3.7 before). The settings key is `[ScreenEffects] Lantern`.
- The row is grey while Darkness is Off. Since v3.91.2 the lantern also burns in cutscenes in which your character appears; in others it goes out. It does not burn under Thermal Vision, Infrared Vision, Night Vision and Night Mono. Monsters do not notice it.
- Its light passes through thin walls. Since v3.91.3 it can have a light of its own that walls stop: `[ScreenEffects] LanternPass=1` (experimental, off by default).
- Your shadow falls away from it, also with Realtime Shadow Off. In Pitch Black, others near you throw their shadows from it too.
- Your own light (Lantern, Holy Candle, Torch) reaches the floor evenly at Pitch Black and near you, also where a floor is built of very large pieces (Subway, Forest). Doors and loose things are lit a little more coarsely.

**Repaired**
- **Low Mist and Ground Fog** no longer climb stairs with you. Walk up a stair and you come out of the mist. A real upper floor has its own mist. In the Forest the mist still follows the ground, but more calmly. It also keeps its height and body when the camera is near the floor and looks up; before, it became a flat strip there. Rolling Fog, Rust Haze and Ground Fog follow the same rule.
- **See Through Walls** now works like the one in the Cheat Table. Parts of a room no longer vanish or flicker, there is no dark oval, and it opens wide only when something is really in the way. Doors and furniture open too. With the camera behind a wall, black can show beside or above you, as in the table. Small opens half as wide as Wide.

**Tools in the package:** SH4 Content Manager 0.8.3 (was 0.8.1).

- Lamps and windows dim with the room and keep only a small pool of light. A placed Holy Candle or a burning Torch lights its surroundings fully.
- Cutscenes are as dark as play. Thermal Vision, Infrared Vision, Night Vision and Night Mono are not darkened. Menus and the HUD are not darkened.
- Your old choice is carried over: Low becomes Low, High becomes **Medium**, Pitch Black becomes Ultra. The picture will look different from before. The settings key is `[ScreenEffects] DarkLevel`; the old key `Darkness` counts only while there is no `DarkLevel`; it is never written.
- The row is grey with `PostEffects=0` in the settings file, or after an error.
- In Options, the preview on the Environment page shows a still picture with the darkness. A picture you took yourself with F7 while Darkness was on looks darkened twice there.
- Not looked at one by one: how each step and the lantern look in the different worlds, and what they cost in speed.

**The floating menu**
- It has **13 tabs**: Player, Combat, Items, Enemies, Random, Camera, Picture, Fog, HUD, Sound, Travel, Eileen, Settings. Combat, Random, Fog and Sound are new. Many rows moved; their names and settings are the same. The menu says so once at its first opening.
- Settings that were only in Options are now in the menu too, for example extra and returning enemies, Obscure Victims, more Randomizer rows, Wall Zoom, grain type and colour, music and effects volume, and subtitles.
- **Menu Size** is a new row (Auto, 100 %, 125 %, 150 %). The window changes size at once.
- Voice Volume is a round dial. Colour names are written in their own colour. On small pictures and at 125 % or 150 % the tabs are shorter, so that all of them stay inside the window.
- All rows are listed in "Details for v3.87.0".

**13 new cheats** (Off, or the normal value, is the game's own behaviour)

| Row (tab) | What it does, and its limits |
|---|---|
| Safe Room 302 (Player) | Hauntings in Room 302 do no damage. |
| Hold to Fire (Combat) | Pistol and revolver keep firing while you hold aim and attack. An empty gun clicks once. |
| Drinks per Find, Ampoules per Find, Med Kits per Find (Items) | 1 to 99 from one find, and the Storage Chest hands out the same number. Large saved stacks stay. |
| Hit Each Other (Enemies) | Enemies' blows hurt other enemies. Not in boss fights. |
| Enemy Size (Enemies) | Half to double size for ordinary monsters. |
| Defeat All (Enemies) | Every enemy in the room falls. Bosses and story ghosts stay. |
| Random Music (Random) | Each world plays another world's music. |
| Random Sounds (Random) | Enemies and things sound like others of their kind. |
| Game Cam Distance (Camera) | The game's own cameras stand nearer or farther. Not with the shoulder camera. |
| Hide HUD (HUD) | Health, belt and icons are not drawn. |
| Choose Ending (Settings) | Picks the ending. Your save is copied first. Not played to the end with it. |
| Unlock Extras (Settings) | Nurse outfit, second outfit and All Weapons. Your save is copied first. |
| Copy My Save (Settings) | Keeps up to 10 copies of your save file. |

Keep Cheats keeps the values of these rows, as of the older cheats. A quick load no longer takes All Weapons away once it is unlocked.

**HUD**
- **HUD Look** changes style, colours, opacity and belt cursor colours together: **Own**, Clean, Classic, Blood or Night. Own brings your own settings back.
- **Weapon Cursor** and **Item Cursor** choose the colour of the belt's cursor for weapons and for items.
- The HUD sample shows what the chosen row changes at once: a charge, the healing or a curse.

**Word order**
- Rows with an Off or None choice list it first, then the middle settings, then the full one: Curse Meter, Cutscene Filter, Wall Zoom, Subtitle Edge, Weapon Limits and Enemy Pursuit. The pause menu's Camera row reads Game, Shoulder. Your settings stay as they were.

**Not looked at one by one:** all of the above, among it Hold to Fire at high frame rates, big enemies in narrow places, Defeat All on every kind of enemy, and Hit Each Other in a full room.

## Details for v3.90.0 (tested in game 2026-12-26)

Built and tested offline (unit tests, the build and drawn test pictures), then played on 2026-12-26: it works. Two faults were found: Low Mist climbs the stairs with you, and See Through Walls can make parts of a room flicker or draw a dark oval round you (until then set it to Off); v3.91.0 repairs both. v3.90.0 repairs what the first test of v3.89.0 found, repairs a crash of the original game, and tidies the HUD rows and the floating menu.

**Fog**
- **Low Mist is smooth.** The hard lines on walls, ceilings and beams are gone, and so is the cloud pattern that looked like a decal. The mist lies on the floor with a soft top edge. The air above it is clear at every Density, also at Ultra.
- **Ash looks like ash.** A few thin, dark flakes tumble, drift sideways and sometimes rise in the smoke. The pale flakes that looked like snow are gone. High and Ultra have more flakes, and slightly larger ones.
- The previews in Options and in the floating menu show both the same way.

**Invisible Body**
- It no longer shows you or your weapon for a moment after a weapon change, a door, a load, a change of the player's model or a pause in Room 302.
- With Playable Eileen, it no longer makes her body start anew every few seconds.
- It hides Playable Eileen's own weapons too (purse, SMG, night stick, riding crop, chain).
- Switching it off gives everything back exactly as it was. Spirit Vision no longer leaves a soul fire where you became invisible. A shot still shows its muzzle flash.

**Gum Heads**
- A crash of the original game is repaired: a Gum Head that was following the call of a monster that had just vanished could close the game. If Playable Eileen's mod is loaded, its own repair is used.
- The Randomizer can now place Gum Heads without Playable Eileen too. **A seed you know can therefore place other monsters than before** if you play without Playable Eileen. With Playable Eileen nothing changes. `[Fixes] GumHeadGuard=0` brings the old placing back, but the crash as well.

**HUD and floating menu**
- **Charge Ring** now reads Off, Charging, On, and **Regen Effect** reads Off, Healing, On. Your settings stay as they were, and so do the words in the settings file.
- **The floating menu always has the Flat look,** whatever HUD Style you use. Its accent still follows Health Colour, and Thermal Vision, Spirit Vision, Night Vision and Night Mono still colour it. The samples inside it keep your HUD Style.
- **Red Remains no longer turns the HUD, health bars, toolbelt and menus grey.**
- With HUD Style Stock, the sample shows the game's own gauge with Playable Eileen switched on too. What you see in play has not changed.

## Details for v3.89.0 (tested in game 2026-12-26, as a part of v3.90.0)

Built and tested offline (unit tests, the build and drawn test pictures), then played on 2026-12-26: it works. v3.89.0 makes the fog new and opens the walls that stand between the shoulder camera and you.

**What changes by itself after an update.** Two things, all other settings keep their value:
- **See Through Walls starts at Wide,** also when you update. Off brings the old camera back.
- **A fog you had becomes Custom,** with the rows you had chosen for it. Its Density becomes the nearest of the four new steps, so it can look a little different: clearer near you, thicker farther away. A light fog (Low, Medium or High) also stays as light as it was until you choose a Density. Fog Off stays Off.

This happens once, at the first start. The old lines `Fog` and `FogDensity` stay in the settings file and are not read again. A preset of an older version is read by the same rule.

**The kinds of fog.** Options > Effects > Environment > Fog, and the page Picture of the floating menu:

| Fog | What it is |
|---|---|
| Off | no fog (normal) |
| Mist | a soft, even haze in the colour of the world you are in |
| Low Mist | lies on every floor of the world; stairs and the air above stay clear (v3.91.2) |
| Rolling Fog | thick banks drift past, with gaps |
| Smog | dirty yellow air; lamps glow far into it |
| Ash | dark smoke, and a few dark flakes adrift (v3.90.0; pale flakes before) |
| Rust Haze | red smoke that breathes, and embers |
| Black Fog | a darkness that swallows the lamps |
| Custom | your own fog, made with Complex Fog, Scatter, Wisps and Ground Fog |

**Density is a distance now,** the same for every kind. Past it nearly everything is hidden:

| Density | You see about |
|---|---|
| Low | 25 metres |
| Medium (normal) | 10 metres |
| High | 4 to 5 metres |
| Ultra | 1 to 2 metres |

It is counted from your character, not from the camera. A gap in the banks shows a little more. With Low Mist the air above its layer stays clear, also at Ultra.

**Colour** starts at By Type, the colour that belongs to the kind. Any other colour tints it. Custom has a colour of its own, without By Type.

**Only with Custom:** Complex Fog (Fog Style in the floating menu), Scatter, Wisps and Ground Fog. With the other kinds these rows are grey, because each kind brings its own.

**Nothing shines through thick fog.** Lamps, windows and far shadows are gone behind it, whatever colour filter, brightness or contrast you use. A lamp close behind you still glows.

**Ground Fog is repaired.** It lies on the floor and hides it, on slopes too (stairs stay clear since v3.91.2), and High no longer thins the fog in the distance.

**The special visions.** Night Vision, Night Mono, Thermal Vision and Spirit Vision show the fog in their own colour, thicker at a higher Density. They still see farther than you do without them, and far lamps show in them. Infrared Vision shows every Density at half strength. Memo Sketch has no fog, and Spirit Vision shows Custom only with Complex Fog On.

**See Through Walls.** Options > Controls > Camera > Steering, and the page Camera of the floating menu:

| Value | What it does |
|---|---|
| Off | the camera moves in at walls, as before |
| Small | what hides you fades away |
| Wide (normal) | what hides you fades away, and what hides the place round you |

- Since v3.91.2 whole objects go: a pillar, a crate, a railing with its posts, a wall from corner to corner with its posters, trim and doors. Nothing is cut in pieces.
- With Small and Wide the camera no longer has to move right up to your back at a wall. The wall lets it back to about half its distance, and what stands between the camera and you fades out so that you stay visible. It comes back a moment after it has stopped hiding you.
- Doors, furniture, and the floor and ceiling between the camera and you go too. What you stand on stays, and so do items and enemies.
- Behind a whole wall you may see black, or the sky: nothing is built there.
- Item Shine, the health bars of enemies and the footprints in Thermal Vision still show while the camera is behind a wall.
- In Spirit Vision and Memo Sketch an object goes in one step instead of fading.
- It works with SH4 Refined's shoulder camera only: not with the game's own cameras, in cut-scenes or in Room 302, and not while Playable Eileen's camera has the view.

**Known limits.**
- First person at Ultra: past about 2 metres the screen is one flat colour.
- A camera high above you at Ultra: the floor beside you stays visible.
- A light fog kept from before does not hide everything, and Ground Fog is lighter with it too.
- With In Cutscenes On the fog in a cut-scene is lighter, so lamps can show through it.
- On Rolling Fog, faint lines can show on far walls at Medium.

**What only the game can show.** The frame rate at Ultra, the most expensive Density, on slower graphics cards. If a room looks wrong, set See Through Walls to Off, or choose a lower Density.

**In the log.** `fog: the rows of v3.88 and earlier` stands there once, with what your fog became. `fog: Mist, Density Medium: first frame drawn` names each kind once a session. `camera: See Through Walls is new and starts at Wide` comes at the first start, `see through walls: first opening` at the first wall that opens. If the feature cannot run on your system, a line that begins with `see through walls` says why, and the camera behaves as with Off.

## Details for v3.88.0 (tested in game 2026-12-25)

Built and tested offline (unit tests, the build and drawn test pictures), then played on 2026-12-25: the repairs work. v3.88.0 repairs what the first test of v3.87.0 found and adds samples to the floating menu. No key is added to the settings file or taken out of it, and no value in it changes.

**The known faults of v3.87.0.** Three of the four are repaired here:
- **Journeys that did not start.** Travel, Give, the Storage Chest and the other actions of the menu wait until you stand free. They also waited for the item bar to be in sight, and gave up after five seconds. So at the beginning of the first Subway World, and wherever the bar was hidden, nothing happened. A hidden bar no longer holds them back.
- **Rows that jumped or fell back.** Once a second the mod reads the settings file. A value you had just changed with quick clicks was not in the file yet, so the older one came back. Now the menu's value stays, and it is the one that is saved. The mouse also has clearer rules, see below.
- **The fog that was gone for a moment** when a pause opens or closes. It now stands in full from the first picture. More under "Fog and effects" below.
- **Not repaired in v3.88.0: Ground Fog on High** thinned the fog in the distance. v3.89.0 repairs it.

**The mouse in the floating menu.**
- **The wheel scrolls** the page or list. Only over a round dial it turns the dial. Pressing the wheel does nothing any more; Del (Y on a pad) brings the normal value back.
- **A click on a choice goes to the next value.** Only its left arrow goes back. When Difficulty asks "Confirm again", a click on the question is the Yes and the left arrow steps back.
- A click on the number inside a dial no longer turns it. The item and room lists stay where they are after a click, and the chosen row stays in sight while you drag the scroll bar.

**Settings that did not hold in the menu.**
- **Frame Rate** can be changed again, **Her Weapon** keeps your choice, and a value of your own for **Side** stays in the list while the page is open.
- **Frame Rate, Death Presence, Echo Doubles, Echo Count, After Shock and Otherworld Lens** now do what their line says: they change when you close the menu. The choice is shown and saved at once.
- **No Clip** skips Fly while the shoulder camera is off, as Options does.
- **The camera view behind the menu** moves all the way to the new setting; before, it stopped a little short. If a wall cuts Side or Distance short, the menu says "A wall is in the way here" and keeps your setting. With the still picture (`[Menu] LivePicture=0`) this notice does not come.

**Words.** The menu says "Player" and "you" instead of "Henry", because you may be playing as Eileen: the page Player, Player Size, Ignore Player. The keys in the settings file keep their names (`[Menu] HenrySize`, `[Menu] IgnoreHenry`).

**Travel, Give and the chest.**
- **The screen says what an action waits for,** for example "Waiting: a scene is running", and at the end why it did not happen, for example "Not now: a scene is running". An open pause does not use up the five seconds.
- **With Cynthia at your side** the rooms of the Subway World that she cannot enter are grey: "Cynthia cannot go there". The game has no files for her in these rooms, and a journey there with her could crash it.
- **In the opening nightmare in Room 302** you cannot travel yet: "Not before Henry wakes up".
- A move to a kept place in the room you stand in no longer asks first. The save is still copied before it.
- An item you give yourself shows the item bar for a moment.
- A game that is loaded while an action waits drops the action.
- A journey chosen together with a setting that waits for the menu to close starts after the setting is in force.

**Samples.**
- **The box on the page HUD** follows the row you choose. Curse Meter shows its stages, Health Bars and Bar Opacity show three figures with health bars, and HUD Style Stock shows the game's own gauge. Every other row shows the health plus.
- If the window has no room for the box, for example at 125 % or in 4:3, it stands beside the window. Only when there is no room there either is it left out.
- **While you choose Subtitle Size or Subtitle Colour** (page Settings) a sample line stands beside the menu. It is drawn as subtitles are, with your Edge and Box, but without an Effect.
- **Options has the same samples:** Curse Meter on the page HUD, the Stock gauge on the pages HUD and Colours, and the three figures on the page Health Bars.

**Fog and effects.**
- The fog is there from the first picture after a pause, the item ring, the map, Options, a message, a cut-scene, a peephole or window view, Spirit Vision with Simple Fog, a door, Quick Load and Load.
- On the first visit to a room whose distances the mod cannot read, a veil of fog can show for about half a second while it thins out. Later visits do not have it.
- When a menu opens, the fog is no longer drawn a second time over the frozen picture. Opening the floating menu no longer doubles Bloom, Colour Grade, Otherworld Lens and Darkness for one frame.
- Otherworld Lens keeps its strength through a pause.
- Subtitles behind the menu keep the colours of Thermal Vision, Spirit Vision and the night visions, also when the menu stands over a still picture.

**The opening nightmare.** In the nightmare in Room 302 at the start of a new game you no longer see Henry's body when you look down: the man you play there is not Henry. The body is there from the moment Henry wakes up, as before. With Playable Eileen on, her body still shows in that scene until her mod is updated.

**In the log.** Lines that begin with `menu:` now name each action: asked, refused, waiting, started, dropped with the reason, arrived. `pause check:` (Log Detail Detailed) names what was drawn when a pause opened and closed. `henry's body: held back:` stands there once for the nightmare.

## Details for v3.87.0 (tested in game 2026-12-25)

Built and tested offline (unit tests, the build and drawn test pictures), then played on 2026-12-25. Known faults from that test: a journey from the Travel page did not start at the beginning of the first Subway World; changing a row with the mouse can jump or fall back to the value before; Ground Fog High thins the fog in the distance; the fog is gone for a moment when the pause opens or closes. v3.88.0 repairs all but Ground Fog High, v3.89.0 repairs that too. The controls, rows and help texts below are those of v3.91.0 (new, not yet tested in game). v3.87.0 adds one thing: **the floating menu**, a window over the paused game with pages of cheats and settings (thirteen tabs since v3.91.0). Everything of v3.86.0 is in it too.

**Read this first.**
- **The living picture.** Behind the menu you see the game itself, standing still, not a photo. It was new in v3.87.0 and has run in the game since. If anything looks wrong, set `[Menu] LivePicture=0` in `SH4Refined.ini`: then a still picture stands behind the menu, and the menu does the same as before. `[Menu] Enabled=0` turns the menu off completely. Both need a restart of the game.
- **Make a copy of your save folder** (`save` in the game folder) before you use the cheats and journeys for the first time. What changes a save is listed under "Your save" below.
- **At the first start nothing changes by itself.** Every cheat stands at its normal value, and no value in your settings file is changed. Only the new section `[Menu]` is added to it.

**How it opens.** Only while you play:
- the key **F8** (`[Menu] Key`),
- **Back (View) held for half a second** on a pad (`[Menu] PadHold`); a short press still does its usual job,
- **Pause > Submenu > Floating Menu**. From there it closes straight into play, not back into the pause.

With `[Menu] Enabled=0` all three are gone. If you have Playable Eileen, the row then reads **Eileen's Settings** and opens the same window with all of her settings on one page, and nothing else.

If F8 already has another use in your settings (Quick Save, Quick Load, the preview picture key or the Toggle Vision key), that use stays and the menu has no key; the log says so. The two other ways still work. F6, F7 and F12 cannot be the menu's key. Since v3.91.2 it also opens over the text of the game: while someone speaks or the radio plays, over an examined thing, a question, a memo or an item text; the text and its sound wait. In a cut-scene, at a door or while the game runs an event it does not open and says "Not during a scene", "Not right now" or "Not while the game runs an event".

**How it closes.** F8, B or Back, Esc, the cross in the corner, or a right click. The press that opened the menu does nothing in it, and the press that closed it does nothing in the game.

**The controls.**

| What | Pad | Keyboard | Mouse |
|---|---|---|---|
| Choose a row | d-pad or movement stick, up / down | Up / Down | point at it |
| Change a value | left / right | Left / Right | drag a dial or bar; turn the wheel over a round dial; click a choice (its left arrow goes back, anywhere else goes on) |
| Select, switch, Yes | A | Enter | click |
| Back to the normal value | Y | Del | - |
| Scroll a page or list | - | - | turn the wheel, or drag the scroll bar |
| Other tab | LB / RB | Q / E | click an icon at the left |
| Look past the window | hold X | hold H | - |
| Close, No | B or Back | Esc | right click |

In the long lists of items, Left and Right jump to the next group. Drag the window by its title; its place is kept after a restart. A change is written to `SH4Refined.ini` when you let go, not while you drag. Some rows ask first: "Confirm again" means yes, any other press means no; with the mouse a click on the question is the yes.

**When a change works.** The bottom line of the window says it for the chosen row: "Works at once", "When you close the menu", "In the next room" or "At the next start".
- **When you close the menu:** Enemy Size, Defeat All, Random Music, Game Cam Distance, Health Gauge, Item Icons, Weapon Cursor, Item Cursor, Item Stacks, Extended Toolbelt, Storage Chest, Death Presence, Fixed Cameras, Otherworld Lens, No Haunting Tint, Belt Colours, Examine Icon, Go to Place, Go Back, Her Weapon, Her Outfit, Frame Rate, Echo Doubles, Echo Count, After Shock. Also every item you take and every journey. The choice itself is shown and saved at once.
- **In the next room:** Enemy Health, She Follows, Random Enemies, Random Items, New Seed, Extra Enemies, Enemies Return, Room 302 Items, Spawn Site, One Weapon Mode, Weapon Limits, Random Outfit, Reroll.
- **At the next start:** Keep Cheats.

**The living picture, and what stands still.** While the menu is open the world stands: you, the enemies, Eileen, doors, Room 302's hauntings, and the time of everything that runs out (subtitles, footprints, After Shock, Echo Doubles, Death Presence, portals). The sound is held down as in a pause. The picture itself is alive: fog, Depth of Field, Bloom, filters, Darkness, shadows, health bars, the HUD and the camera change before your eyes while you turn a dial. Small things that carry no time, such as smoke and film grain, may go on moving. The flame of a placed Holy Candle holds one picture, but it may still flicker.
- The game's own health gauge, the belt, the examine icon and the red tint of a haunting are not shown while the menu is up. The plus of SH4 Refined (HUD Style other than Stock), the curse rings and the health bars stay.
- If the living picture cannot be used, or has an error, the menu shows a still picture instead by itself, and the log says why. Picture changes then show after you close the menu.
- In Room 302 the menu always opens over a still picture if the settings file has `[Window] HauntRate=0` or `[Window] FrameMode=1`, or if another mod has changed the game's code for the hauntings. SH4 Refined cannot stop the hauntings there while they are drawn.

**The look.** Since v3.90.0 the window always has the Flat look, and its accent follows Health Colour. Until v3.89.0 it followed HUD Style and the three HUD colours. Thermal Vision, Spirit Vision, Night Vision and Night Mono give it colours that suit them. The size is chosen by the height of the picture: 125 % below 720 lines, else 100 %. `[Menu] Size` sets it to 100, 125 or 150; since v3.91.0 the row Menu Size does it too.

**The thirteen tabs.** Player, Combat, Items, Enemies, Random, Camera, Picture, Fog, HUD, Sound, Travel, Eileen, Settings: 174 rows, 92 items and 212 rooms. The value in bold is the normal one, the one that the notch on a dial or bar shows and that Reset brings back. A row with "cheat" is one of the 33 rows that obey Keep Cheats. **A row with a key of another section is an existing setting of SH4 Refined,** the same one as in Options: it is saved as always and stays after a restart. Rows marked "kept with your next save" are the game's own settings. A line in slanted letters inside a table is a heading in the menu.

*Player*

| Row | What it does | Values | Works | Key |
|---|---|---|---|---|
| Damage Taken | How hard hits hurt you. 0: they do not. | 0 to 300 % in steps of 10, **100 %** | at once | `[Menu] DamageTaken`, cheat |
| Damage Dealt | How hard your hits are. | 10 to 1000 % in steps of 10, **100 %** | at once | `[Menu] DamageDealt`, cheat |
| Game Speed | Only while you play. V-Sync can hold it back above 100 %. | 25 to 200 % in steps of 5, **100 %** | at once | `[Menu] GameSpeed`, cheat |
| Health | Your health now. | 1 to your full health | at once |  |
| Heal Now | Fills your health. | (select it) | at once |  |
| Full Health | The most health you can have. Normal is 100. | 50 to 500 in steps of 10, **100** | at once | `[Menu] FullHealth`, cheat |
| Regeneration | Heals you slowly when unhurt. | **Off**, x1, x1.25, x2 | at once | `[Gameplay] Regen` |
| Eileen's Regen | Eileen heals slowly when unhurt. Needs Regeneration Off. Only with Playable Eileen v1.60.0 or newer. | Off, **On** | at once | `[Gameplay] EileenRegen` |
| Walk Speed | How fast you walk and run. | **Normal**, x1.25, x1.5, x2 | at once | `[Gameplay] MoveSpeed` |
| Player Size | Looks only. Normal in Room 302 and in cutscenes. | 30 to 300 % in steps of 5, **100 %** | at once | `[Menu] HenrySize`, cheat |
| Invisible Body | You are not drawn. Enemies still find you. | **Off**, On | at once | `[Menu] Invisible`, cheat |
| Safe Room 302 | Hauntings in Room 302 do not hurt you. | **Off**, On | at once | `[Menu] SafeRoom302`, cheat |
| No Clip | Walk through walls, except in Room 302. | **Off**, On, Fly | at once | `[Gameplay] NoClip` |

- **Full Health** above 100 never gets into a save: the game saves 100, and after a load the row's value comes back while it is on. Below 100 your health is lowered with it, also after a load.
- **Safe Room 302** stops the damage of hauntings in Room 302, nothing else.

*Combat*

| Row | What it does | Values | Works | Key |
|---|---|---|---|---|
| Pistol Magazine | Rounds in a magazine and in a box. A gun keeps its load. | 1 to 99, **12 / 10 / 8** on Easy / Normal / Hard | at once | `[Menu] PistolMagazine`, cheat |
| Revolver Load | Rounds in the revolver and in a box. A gun keeps its load. | 1 to 99, **6** | at once | `[Menu] RevolverLoad`, cheat |
| Rapid Fire | How fast the pistol and the revolver shoot. | 100 to 900 % in steps of 50, **100 %** | at once | `[Menu] RapidFire`, cheat |
| Hold to Fire | Hold aim and attack: pistol and revolver keep firing. | **Off**, On | at once | `[Menu] HoldToFire`, cheat |
| One-Hit Kill | Your hits kill monsters; ghosts fall. | **Off**, On | at once | `[Gameplay] OneHitKill` |
| Attack Speed | How fast you swing. Very fast blows can miss. | 25 to 250 % in steps of 5, **100 %** | at once | `[Menu] AttackSpeed`, cheat |
| Quick Charge | Charged swings fill faster. | **Off**, x1.5, x2, x3 | at once | `[Gameplay] QuickCharge` |
| Life Steal | Hits on monsters heal you. | **Off**, 5 %, 10 % | at once | `[Gameplay] LifeSteal` |
| Dark Pact | Hit harder, get hurt more. | **Off**, Pact, Blood | at once | `[Gameplay] DarkPact` |
| Grab Escape | Break free of grabs sooner. | **Normal**, Quick, Instant | at once | `[Gameplay] GrabBreaker` |
| Ammo Saver | Spares pistol and revolver rounds. | **Off**, Saver, Endless | at once | `[Gameplay] AmmoSaver` |
| Unbreakable | Wine Bottle and golf clubs never break. | **Off**, On | at once | `[Gameplay] Unbreakable` |
| *Powers* | | | | |
| Death Presence | A dark fog round you drains all life. | **Off**, Weak, Strong | on closing | `[Gameplay] DeathPresence` |
| Echo Doubles | Shadow copies of you fight beside you. | **Off**, Copy, Cast | on closing | `[Gameplay] Echo` |
| Echo Count | How many shadow doubles. | **1**, 2, 3 | on closing | `[Gameplay] EchoCount` |
| After Shock | Electric copies trail you and stun monsters. | **Off**, Short, Medium, Long | on closing | `[Gameplay] AfterImage` |
| Ghost Teleport | Run and Action together warp you. | **Off**, On | at once | `[Gameplay] GhostTeleport` |

- **Hold to Fire:** without it the game shoots when you let the attack button go. With it the pistol and the revolver keep firing while you hold aim and attack. An empty gun clicks once, then waits for a new press. Off is the game's own behaviour.

*Items*

| Row | What it does | Values | Works | Key |
|---|---|---|---|---|
| Endless Healing | Drinks, ampoules and kits are not used up. | **Off**, On | at once | `[Menu] EndlessHealing`, cheat |
| Endless Candles | Holy Candles are not used up. | **Off**, On | at once | `[Menu] EndlessCandles`, cheat |
| Endless Swords | Swords of Obedience are not used up. | **Off**, On | at once | `[Menu] EndlessSwords`, cheat |
| Nobody Steals | Nobody takes items away from you. | **Off**, On | at once | `[Menu] NobodySteals`, cheat |
| Medallion Lasts | How long the Saint Medallion lasts. | **Normal**, x2, x3, x4 | at once | `[Gameplay] MedallionDurability` |
| Drinks per Find | How many Nutrition Drinks one find gives. | 1 to 99, **1** | at once | `[Menu] DrinksPerFind`, cheat |
| Ampoules per Find | How many Ampoules one find gives. | 1 to 99, **1** | at once | `[Menu] AmpoulesPerFind`, cheat |
| Med Kits per Find | How many Portable Medical Kits one find gives. | 1 to 99, **1** | at once | `[Menu] MedKitsPerFind`, cheat |
| Item Stacks | Same items share a slot, up to 99. | Off, **On** | on closing | `[Gameplay] StackableItems` |
| Extended Toolbelt | How many items the belt holds. | **Off**, On | on closing | `[Gameplay] ExtendedToolbelt` |
| Item Shine | A shine shows where items lie. | **Off**, On | at once | `[Items] Shine` |
| Discard Broken | Use a broken club to throw it away. | Off, **On** | at once | `[Gameplay] DiscardBroken` |
| Storage Chest | Opens the chest. | (select it) | on closing |  |
| How Many | For the list below. Bullets come as boxes, not one by one. | 1 to 99, **1** | at once |  |

- **Drinks per Find, Ampoules per Find, Med Kits per Find:** the Storage Chest hands out the same number each time you take one. An item taken from the list below is still one. Large stacks that a save already holds stay, also after the row is set back to 1 and also without SH4 Refined. 1 is the game's own.

Below these rows stands the list to take from, in six groups: Healing, Ammunition, Weapons, Eileen's weapons, Other, Story items. See "Give" below.

*Enemies*

| Row | What it does | Values | Works | Key |
|---|---|---|---|---|
| Enemy Health | How much enemies can take. | 10 to 1000 % in steps of 10, **100 %** | next room | `[Menu] EnemyHealth`, cheat |
| Stand Still | Enemies stop. You cannot hurt them meanwhile. | **Off**, On | at once | `[Menu] StandStill`, cheat |
| Ignore Player | Enemies do not notice you. | **Off**, On | at once | `[Menu] IgnoreHenry`, cheat |
| Hit Each Other | Their blows hurt other enemies too. They still hunt you. | **Off**, On | at once | `[Menu] HitEachOther`, cheat |
| Enemy Size | How big enemies are. Their reach grows or shrinks too. | 50 to 200 % in steps of 5, **100 %** | on closing | `[Menu] EnemySize`, cheat |
| Door Chase | Who follows you through doors. | Off, Monsters, Victims, **Both** | at once | `[Gameplay] EnemyFollow` |
| Pursuit | How long they keep chasing. | Forgetful, **Normal**, Relentless | at once | `[Gameplay] EnemyPursuit` |
| Reveal Method | How monsters and ghosts arrive. | Off, Fade In, **Portal** | at once | `[Gameplay] FadeIn` |
| Extra Enemies | More of every monster and ghost. | **Off**, x2, x3, x4 | next room | `[Gameplay] EnemyCopies` |
| Enemies Return | When killed monsters come back. | Off, By Room, **By World** | next room | `[Gameplay] EnemyRevive` |
| Obscure Victims | Hides the victims' ghosts and their effects. | **Off**, On | at once | `[Gameplay] ObscureVictims` |
| Seen in Visions | What the Lens and Spirit Vision reveal. | Hidden, **Shown**, Ghostly | at once | `[Gameplay] ObscureReveal` |
| Defeat All | Enemies here fall as your kills, not bosses or story ghosts. | (select it, asks first) | on closing |  |

- **Stand Still** and **Ignore Player** are grey in a boss fight and pause while an enemy holds you. Ghosts of the story and enemies that are part of a place are not fooled by Ignore Player.
- **Hit Each Other:** grey during a boss fight, and it comes back by itself. Enemies still hunt you. Their blows on each other do not count for Damage Dealt, One-Hit Kill or Life Steal. Off is the game's own behaviour.
- **Enemy Size:** changes the size of ordinary monsters. Fixed ones, Tremers, story ghosts, Walter and the wall boss keep theirs. A big enemy may get stuck in narrow places (not tested). 100 % is the game's own.
- **Defeat All:** the enemies count as your kills. Bosses and story ghosts stay. Victims' ghosts only fall down for a while. Grey while Stand Still is on.

*Random*

| Row | What it does | Values | Works | Key |
|---|---|---|---|---|
| Preset | The randomizer's settings in one: the built-in presets and your own ones that exist, by their names. Picking loads nothing. | the preset picked in Options > Randomizer > Chances too | - |  |
| Load Preset | Loads the picked preset, as Options does; asks once more, and says how many settings changed. | (select it twice) | as from Options |  |
| Drop Rate | Whether kills leave items. | Off, x0.25, x0.5, **x1**, x2 | at once | `[Gameplay] SupplyDrops` |
| Random Items | Other items than usual in each room. | **Off**, Same World, All Worlds | next room | `[Randomizer] Items` |
| Random Enemies | Other enemies than usual in each room. | **Off**, Same World, All Worlds | next room | `[Randomizer] Enemies` |
| Room 302 Items | Room 302's own pickups in the draw. | **Off**, On | next room | `[Randomizer] IncludeRoom` |
| Spawn Site | Where each enemy starts in its room. | **Off**, On | next room | `[Randomizer] SpawnSite` |
| One Weapon Mode | Random weapons in One Weapon games. | **Off**, On | next room | `[Randomizer] OneWeaponWeapons` |
| Weapon Limits | Keeps each weapon to places where it works. | **Off**, Safe | next room | `[Randomizer] WeaponLimits` |
| Random Outfit | Companion Eileen's outfit. | **Off**, Random | next room | `[Randomizer] EileenOutfit` |
| Reroll | When to draw again. Retrying a load never does. | **Off**, By World, By Room | next room | `[Randomizer] Reroll` |
| Random Music | Each world plays another world's music. | **Off**, On | on closing | `[Menu] RandomMusic`, cheat |
| Random Sounds | Enemies and things sound like others of their kind. | **Off**, Enemies and World, Everything | at once | `[Menu] RandomSounds`, cheat |
| New Seed | Mixes the random items and enemies anew. | (select it) | next room |  |

- **Random Music:** each world plays the music of another world. New Seed deals them again. Off is the game's own music. Until v3.105.0 the row silenced the music instead (the game kept the music file of the world itself in memory); mended in v3.106.0.
- **Random Sounds:** a sound changes places only with sounds of its own group that are built alike and also run on, or also end. Everything also takes Henry's voice, steps, weapons, doors and menus. Speech and music stay, and so does the pain near a ghost under Enemies and World. Beside Playable Eileen her voice and weapons keep their own sounds. New Seed deals again; the same seed always gives the same sounds.

*Camera*

| Row | What it does | Values | Works | Key |
|---|---|---|---|---|
| Distance | How far behind you. 0 is first person. | 0 to 2000 in steps of 25, **800** | at once | `[Camera] Distance` |
| Height | Height above your feet. | 0 to 600 in steps of 10, **330** | at once | `[Camera] Height` |
| Camera FOV | View angle of the shoulder camera. | 20 to 120 degrees, **63** | at once | `[Camera] Fov` |
| Shoulder Camera | The game's cameras, or one over the shoulder. | **Off**, On | at once | `[Camera] Enable` |
| Side | Left or right of your shoulder. | Left 150 to Right 150 in steps of 25, **Centre** | at once | `[Camera] Side` |
| Look Down | Starting angle down, in degrees. | -68 to 68 degrees, **17** | at once | `[Camera] TiltDown` |
| Smoothing | How softly the camera follows. Low is softer. | 0.01 to 1, **0.2** | at once | `[Camera] Smoothing` |
| World FOV | View angle in the worlds, in degrees. | **Default**, 60 to 120 in steps of 5 | at once | `[Window] FOV` |
| Room 302 FOV | View angle in Room 302, in degrees. | **Default**, 100 to 120 in steps of 5 | at once | `[Window] FOVFirstPerson` |
| Fixed Cameras | Rooms' fixed angles take the view. | **Off**, On | on closing | `[Camera] FixedCameras` |
| No Run Zoom | The game's cameras do not zoom when you run. | **Off**, On | at once | `[Menu] NoRunZoom`, cheat |
| Game Cam Distance | How far the game's own following cameras stand. | 30 to 400 % in steps of 10, **100 %** | on closing | `[Menu] GameCamDistance`, cheat |
| *Walls* | | | | |
| See Through Walls | What stands between the camera and you fades away. | Off, Small, **Wide** | at once | `[Camera] SeeThrough` |
| Wall Zoom | Moves in instead of through walls. | Off, **On** | at once | `[Camera] WallZoom` |
| Wall Margin | Gap the camera keeps from walls. | 0 to 200 in steps of 10, **50** | at once | `[Camera] WallMargin` |
| *Steering* | | | | |
| Turn Speed | How fast the stick turns the camera. | 0 to 1, **0.1** | at once | `[Camera] TurnSpeed` |
| Tilt Speed | How fast the stick tilts the camera. | 0 to 1, **0.1** | at once | `[Camera] TiltSpeed` |
| Invert Sideways | Turns the view the other way. | **Off**, On | at once | `[Camera] InvertX` |
| Invert Up/Down | Tilts the view the other way. | **Off**, On | at once | `[Camera] InvertY` |
| Mouse Camera | The mouse turns the camera too. | Off, **On** | at once | `[Camera] MouseCamera` |
| Mouse Speed | How far the camera turns as the mouse moves. | 1 to 20, **6** | at once | `[Camera] MouseSensitivity` |

- **The notches.** The dials and bars of the camera run over the whole range the settings file allows, wider than in Options. The notch shows the normal value. On Distance, Height, Look Down, Turn Speed and Tilt Speed a thin line with a mark at each end shows the part that Options offers: Distance 0 to 1000, Height 150 to 400, Look Down 0 to 40, Turn Speed 0.02 to 0.3, Tilt Speed 0.02 to 0.3. Values outside it work, but the view can get odd.
- Most camera rows need the shoulder camera; without it they are grey.
- **Game Cam Distance** is for the game's own cameras only, so it is grey while the shoulder camera is on. 100 % is the game's own.

*Picture*

| Row | What it does | Values | Works | Key |
|---|---|---|---|---|
| Brightness | The notch is your Options setting. | 60 to 255, **the game's own** | at once | `[Menu] Brightness` |
| Contrast | The notch is your Options setting. | 40 to 255, **the game's own** | at once | `[Menu] Contrast` |
| Filter | A look for the whole scene. | **None**, Vivid, Vignette, Sepia, Red Remains, CRT, Old Film, Rust, Memo Sketch, Night Vision, Night Mono, Thermal Vision, Spirit Vision, Infrared Vision | at once | `[ScreenEffects] Filter` |
| Filter Strength | How far the filter takes the picture. | Low, Medium, **High**, Ultra | at once | `[ScreenEffects] FilterStrength` |
| Darkness | Unlit places go black. 100 %: only your light. | a bar, **0 %** to 100 %, in steps of 5 | at once | `[ScreenEffects] DarkLevel` |
| Lantern | A small flame you carry. Monsters do not notice it. | **Off**, On | at once | `[ScreenEffects] Lantern` |
| Lantern Range | How far the Lantern lights the ground. | a bar, 2 to 12 m, in steps of half a metre; **4 m** | at once | `[ScreenEffects] LanternRange` |
| Lantern Brightness | How bright the Lantern is. | a bar, 25 to 200 %, in steps of 5; **100 %** | at once | `[ScreenEffects] LanternBright` |
| Bloom | Bright lights glow. | **Off**, Low, Medium, High, Ultra | at once | `[ScreenEffects] Bloom` |
| Colour Grade | A colour mood for the scene. | **Off**, PS2, Otherworld, Apartment, Bleach | at once | `[ScreenEffects] Grading` |
| Depth of Field | Blur by distance while you play. | **Off**, Low, Medium, High, Ultra | at once | `[ScreenEffects] DofPlay` |
| Focus Radius | The sharp area round you with the game's far cameras (not the Shoulder camera). | Narrow, **Normal**, Wide | at once | `[ScreenEffects] FocusRadius` |
| Otherworld Lens | Near a ghost the picture bulges and darkens. | **Off**, On | on closing | `[ScreenEffects] Lens` |
| No Haunting Tint | Hauntings do not colour the picture. They still hurt. | **Off**, On | on closing | `[Menu] NoHauntTint`, cheat |
| *Shadows* | | | | |
| Shadow Edge | Hard or soft edges of the shadows. | **Stock**, Soft | at once | `[Shadows] Edge` |
| Shadow Darkness | How dark shadows are. | 25 %, 40 %, 55 %, 70 %, 85 %, **100 %**, 125 %, 150 % (up to 100 % beside Playable Eileen v1.61.0 or older) | at once | `[Shadows] Darkness` |
| *Film grain* | | | | |
| Noise Strength | How much grain. Normal is the game's. | Low, **Normal**, High, Ultra | at once | `[ScreenEffects] NoiseStrength` |
| Grain Type | The grain's look. Stock is the game's. | **Stock**, Fine, Coarse, Film, VHS, Scan Roll | at once | `[ScreenEffects] NoiseType` |
| Grain Colour | The grain's colour. Stock: each type's own. | **Stock**, Mono, Full Colour, Red, Green, Blue, Amber, Sepia | at once | `[ScreenEffects] NoiseColour` |
| Lens Effect | Something on the glass in front of you. | **Off**, Rain, Frost, Breath, Cracks | at once | `[ScreenEffects] LensEffect` |
| Lens Strength | How strong the Lens Effect is. | Low, **Medium**, High | at once | `[ScreenEffects] LensStrength` |
| Health Bar | The game's own health bar (HUD Style Stock). | **HD**, Original | at once | `[HDPictures] HealthBar` |
| Maps | The maps and the paper they lie on. | **HD**, Original | at once | `[HDPictures] Maps` |
| Memos | The memos and the pages of the Scrap Book. | **HD**, Original | at once | `[HDPictures] Memos` |
| Menu Backgrounds | Title, Options, saves and other menu pictures. Original also brings back the game's wavy Options picture. | **HD**, Original | at once | `[HDPictures] Menus` |
| Item Pictures | The items on the belt, in the menu and the box. | **HD**, Original | at once | `[HDPictures] Icons` |

- The notch of **Brightness** and **Contrast** is your setting in the game's Options; on the notch the game's own value is used again. Under Thermal Vision, Spirit Vision and the night visions the game's own values are used.
- **Darkness** is described in "Details for v3.91.0".

*Fog*

| Row | What it does | Values | Works | Key |
|---|---|---|---|---|
| Fog | What kind of fog lies over the world. | **Off**, Mist, Low Mist, Rolling Fog, Smog, Ash, Rust Haze, Black Fog, Custom | at once | `[ScreenEffects] FogType` |
| Fog Density | How far you can see in the fog. | Low, **Medium**, High, Ultra | at once | `[ScreenEffects] FogWeight` |
| Fog Colour | The fog's colour. | **By Type**, World, Grey, White, Black, Brown, Green, Blue, Red | at once | `[ScreenEffects] FogTint`; for Custom `[ScreenEffects] FogColour` (**World**) |
| Fog Scatter | Lamps light the fog round them. | **Off**, Low, High | at once | `[ScreenEffects] FogScatter` |
| Fog Style | Drifting banks in the fog. | **Simple**, Complex | at once | `[ScreenEffects] FogStyle` |
| Fog Wisps | Fog drifting close to the camera. | Off, **Low**, High | at once | `[ScreenEffects] FogWisps` |
| Ground Fog | The fog lies thicker near the floor. | Off, **Low**, High | at once | `[ScreenEffects] FogGround` |
| Game's Own Fog | The fog the game itself puts in some rooms. | Off, **On** | at once | `[Menu] GameFog`, cheat |

*HUD*

| Row | What it does | Values | Works | Key |
|---|---|---|---|---|
| HUD Size | How big the health and the rings are. | 50 to 200 % in steps of 25, **100 %** | at once | `[HUD] Size` |
| HUD Opacity | How solid the HUD is. | 10 to 100 % in steps of 10, **100 %** | at once | `[HUD] Opacity` |
| Bar Opacity | How solid the enemies' health bars are. | 10 to 100 % in steps of 10, **100 %** | at once | `[Gameplay] HealthBarOpacity` |
| HUD Look | Style, colours and opacity at once. Own = your own. | **Own**, Clean, Classic, Blood, Night | at once | `[HUD] Look` |
| HUD Style | The look of the HUD. | Stock, **Glass**, Grunge, Abstract, Flat | at once | `[HUD] Style` |
| Health Colour | The colour of your health. | **Pink**, Cyan, Gold, Red, Green, Silver | at once | `[HUD] Colour` |
| Outline Colour | The colour of the HUD's outline. | **Pink**, Cyan, Gold, Red, Green, Silver | at once | `[HUD] ColourLine` |
| Ring Colour | The colour of the charge ring. | **Pink**, Cyan, Gold, Red, Green, Silver | at once | `[HUD] ColourRing` |
| Charge Ring | When the ring for charged swings shows. | Off, Charging, **On** | at once | `[HUD] ChargeRing` |
| Charge Effect | What the health bar does while you charge. | Off, **Glowing Frame**, Lit Marks, Surge, Hot Metal | at once | `[HUD] StockCharge` |
| Regen Effect | A soft pulse while your health comes back. | Off, **Healing**, On | at once | `[HUD] RegenEffect` |
| Curse Meter | A ring for Eileen's curse. With Playable Eileen it is called Companion Meter: see below. | Off, With Curse, **Always** | at once | `[Gameplay] CurseMeter` |
| Health Gauge | Auto Hide shows it when needed. Kept with your next save. | Always, **Auto Hide** | on closing | kept with your next save |
| Item Icons | The item icons on screen. Kept with your next save. | Always, **Auto Hide** | on closing | kept with your next save |
| Belt Colours | The Toolbelt's frames by kind of item. | Stock, **By Type** | on closing | `[HUD] BeltColours` |
| Weapon Cursor | The belt cursor's colour on a weapon. | Pink, Cyan, Gold, Red, Green, Silver, **White**, Blue | on closing | `[HUD] WeaponCursor` |
| Item Cursor | The belt cursor's colour on an item. | Pink, Cyan, Gold, Red, Green, Silver, White, **Blue** | on closing | `[HUD] ItemCursor` |
| Examine Icon | What shows when you can look at something. | Eye, **Hand** | on closing | `[HUD] ExamineIcon` |
| Hide HUD | Health, belt and icons are not drawn. For pictures. | **Off**, On | at once | `[Menu] HideHud`, cheat |
| *Enemies' bars* | | | | |
| Health Bars | Health bars for monsters. | **Off**, Target, All | at once | `[Gameplay] EnemyHealthBars` |
| Bar Place | Where the enemies' health bars are drawn. | **Enemy**, HUD | at once | `[Gameplay] HealthBarPlacement` |

- A box at the top of this page shows a sample of what the chosen row changes: the stages of Curse Meter, three figures with health bars for Health Bars, Bar Opacity and Bar Place (since v3.91.1), the game's own gauge with HUD Style Stock, and a moving health plus for the other rows. Charge Ring and Ring Colour show a charge, Regen Effect the healing, Curse Meter a curse, and the two cursor rows the belt's cursor. If the window has no room for it, the box stands beside the window; if there is no room there either, it is left out. With the living picture the real plus follows the rows too.
- **HUD Look** sets style, colours, opacity and the two cursor colours together. **Own** brings your own settings back. If you change one of those rows by hand under a look, what you see becomes your Own. Size, Charge Ring, Regen Effect, Belt Colours and Examine Icon are never changed by a look. A look does not switch Belt Colours on.
- **Hide HUD** is for taking pictures: health, belt and icons are not drawn. Off is the game's own behaviour.

*Sound*

| Row | What it does | Values | Works | Key |
|---|---|---|---|---|
| Music Volume | Music volume. Kept with your next save. | 0 to 100 % in steps of 10, **100 %** | at once | kept with your next save |
| SFX Volume | Effects volume. Kept with your next save. | 0 to 100 % in steps of 10, **100 %** | at once | kept with your next save |
| Voice Volume | Voices, radio and cutscenes with all their sound. | 0 to 100 % in steps of 10, **100 %** | at once | `[Sound] VoiceVolume` |
| Sound Output | How sound reaches your speakers. | Mono, **Stereo**, Headphones, Surround | at once | `[Sound] Mode` |
| Night Mode | Quieter loud parts, louder quiet ones. | **Off**, Low, High | at once | `[Sound] NightMode` |
| Stereo Width | How far sounds spread left and right. | 0 to 100 % in steps of 10, **100 %** | at once | `[Sound] Width` |
| Room Reverb | The game's own room echo, off in the PC port. | Off, **On**, Strong | at once | `[Sound] Reverb` |
| *Subtitles* | | | | |
| Subtitles | Subtitles on or off. Kept with your next save. | Off, **On** | at once | kept with your next save |
| Subtitle Size | Text size; long lines are fitted. | Small, **Normal**, Large, Huge | at once | `[Subtitles] Size` |
| Subtitle Colour | The colour of the subtitles. | **White**, Yellow, Cyan, Green, Red, Pink, Orange, Amber, Ice Blue | at once | `[Subtitles] Colour` |
| Subtitle Edge | Shadow or outline round the letters. | None, **Shadow**, Outline, Both | at once | `[Subtitles] Edge` |
| Subtitle Box | A dark box behind the line. | **None**, Translucent, Solid | at once | `[Subtitles] Box` |

- Music Volume and SFX Volume act at once. Voice Volume is a round dial since v3.91.0. Since v3.102.0 a cutscene or film follows Voice Volume with all its sound; Music Volume and SFX Volume do not change it. While Subtitle Size, Colour or another subtitle row is chosen, a sample line stands beside the menu.

*Travel*

| Row | What it does | Values | Works | Key |
|---|---|---|---|---|
| Place | Which of the five places the next two rows mean. | 1, 2, 3, 4, 5 | at once |  |
| Remember Here | Keeps this spot as the chosen place. | (select it) | at once |  |
| Go to Place | Brings you to the chosen place. Asks first, unless you are in its room. | (select it) | on closing |  |
| Go Back | Brings you to where you were before the last journey. Asks first, unless you are in that room. | (select it) | on closing |  |
| World | Whose rooms are listed below. | the ten worlds | at once |  |

Below stand the rooms of the chosen world. See "Travel" below.

*Eileen* (the Eileen who walks with you)

| Row | What it does | Values | Works | Key |
|---|---|---|---|---|
| Her Health | Eileen's health now. | 1 to her full health | at once |  |
| Her Curse | How cursed Eileen is now. It changes by itself. | 0 to 100 % | at once |  |
| She Is Unhurt | Eileen's health is filled all the time. | **Off**, On | at once | `[Menu] EileenUnhurt`, cheat |
| She Is Uncursed | Her curse goes away and does not come back. | **Off**, On | at once | `[Menu] EileenUncursed`, cheat |
| She Follows | Eileen comes along even when she is far away. | **Off**, On | next room | `[Menu] EileenFollows`, cheat |
| Her Weapon | What Eileen holds. She takes it when she is free. | None, Purse, Nightstick, Riding Crop, Chain, Submachine Gun | on closing |  |
| Her Outfit | Default: the game decides. The Randomizer can overrule it. | **Default**, Dress, Nurse | on closing | `[EileenOutfit] Outfit` |

v3.119.0: while Henry is her companion (Playable Eileen, row Companion), the row Companion Outfit is about him. With Playable Eileen before v1.63.0 he has one outfit, so it shows Default and cannot be changed; from v1.63.0 on her own row Henry's Outfit stands there instead (v3.123.0). What you chose for Eileen stays and is there again with her. Never Cursed is grey then and keeps its value. Mute Henry and Henry Line Volume are not shown any more; if Mute Henry was still On, it is set Off once in Playable Eileen's settings.

**With Playable Eileen v1.45.0 or newer (v3.97.0)** this tab also holds the settings of Playable Eileen herself, and the tab Settings ends with *Cutscenes* (Skip Scenes and its two rows). They stand under headings: Play As, Her Look, When You Play Her, At Your Side (our own rows first), In Scenes and Room 302. Since v3.113.0 what belongs to one of our own settings stands beside it: on the tab HUD, Curse Meter, Meter Place and Meter Size are the ring of the Eileen you play, and our own row below them is called Companion Meter, the ring of the one at your side; on the tab Player, Eileen's Regen, Her Regen Rate and Her Regen Delay stand below Regeneration (from Playable Eileen v1.60.0 on it is one row, Eileen's Regen, Off or On: SH4 Refined does this healing then and keeps the choice in its own ini). Every change of her rows is made and saved by Playable Eileen, in her file `SH4PlayableEileen.ini`; SH4 Refined writes nothing of it (Eileen's Regen from her v1.60.0 on is our own row and is saved in `SH4Refined.ini`). What each row does is written in Playable Eileen's own guide. **Custom** means that her ini holds something no word of the row stands for; Left or Right picks a word. A grey row says why ("Only while you play Eileen"). A setting SH4 Refined already has is not shown twice: while you play Eileen her own Her Weapon, Invulnerable and Never Cursed stand in place of our Her Weapon, She Is Unhurt and She Is Uncursed (one of the last two that is on stays, so that you can turn it off); while you play Henry it is the other way round. Her Outfit is then called **Companion Outfit**, because her own row Outfit is what the played Eileen wears. While SH4 Refined shows the settings, Playable Eileen's own menu does not; when SH4 Refined cannot show them (the menu is off, or nothing opens it), her menu has them as before. Without Playable Eileen, or with an older one, nothing changes.

*Settings*

| Row | What it does | Values | Works | Key |
|---|---|---|---|---|
| Menu Size | Size of this window. Auto: larger below 720 lines. | **Auto**, 100 %, 125 %, 150 % | at once | `[Menu] Size` |
| Frame Rate | More is smoother. Above 60 needs a fast PC. | **30**, 60, 120, 180 | on closing | `[Window] FrameRate` |
| Difficulty | Health and items now; enemies next room. | Easy, Normal, Hard | at once |  |
| Keep Cheats | This menu's cheats stay on at the next start. | **Off**, On | next start | `[Menu] KeepCheats` |
| *Controls* | | | | |
| Vibration | Pad rumble. Low is the game's. Off: kept at your next save. | Off, **Low**, Medium, High | at once | `[Input] Vibration` |
| Lock-On Walk | Walk with your weapon raised, even while attacking. | Off, **On** | at once | `[Gameplay] LockOnWalk` |
| Map Shortcut | Scrap Book button on the Map opens the Scrap Book. | Off, **On** | at once | `[Input] MapShortcut` |
| Default Speed | Walk or run when you move. Kept with your next save. | **Walk**, Run | at once | kept with your next save |
| Analog Movement | Walk at any angle with the left stick. | Off, **On** | at once | `[Input] OmniMove` |
| *Vision key* | | | | |
| Toggle Vision | A key switches to a special vision and back. | **Off**, Night Vision, Night Mono, Thermal Vision, Spirit Vision, Infrared Vision | at once | `[Gameplay] SpiritKey` |
| Vision Duration | How long the key's vision lasts, from its next use. | Off, 10 s, 20 s, **30 s**, 60 s | at once | `[Gameplay] SpiritDuration` |
| Vision Cooldown | Rest before the key works again. | Off, 5 s, **10 s**, 30 s, 60 s | at once | `[Gameplay] SpiritCooldown` |
| *Story and save* | | | | |
| Choose Ending | Set it before the last fight ends. Your save counts it. | **As Played**, Escape, Mother, Eileen's Death, 21 Sacraments | at once | `[Menu] ChooseEnding`, cheat |
| Unlock Extras | Nurse and second outfit, All Weapons. Copies the save first. | (select it, asks first) | at once |  |
| Copy My Save | Keeps a copy of your save file next to it. | (select it) | at once |  |

- **Menu Size** is first, so that the pointer can find it again after the window changed size.
- **Choose Ending:** set it before the last fight ends; your save counts that ending. Your save is copied first; if no copy can be made it stays As Played. As Played is the game's own. The endings have not been played through to the end with it.
- **Unlock Extras** unlocks the nurse outfit, the second outfit and All Weapons. Your save is copied first. Save the game to keep them.
- **Copy My Save** makes a copy of your save file in the `save` folder, named `sh4_copy_<date>_<time>.sav`. At most 10 are kept; nothing is ever deleted or written over.

**Give.** Choose How Many, then an item: the menu closes and you get it. Everything can be given again, as often as you like. "How Many" counts pickups: bullets come as boxes. If the belt is full, it stops and says "Belt is full". Your real one still lies in its room. A story item asks first, because it can open the way too early.

These are left out of the list, and why:

| Left out | Why |
|---|---|
| The 12 broken golf clubs (Driver, 3-Wood, 3-Iron to 9-Iron, Pitching Wedge, Sand Wedge, Putter) | Broken they are useless and cannot be held. The whole clubs are in the list, and the Broken Wine Bottle too, because it is a weapon. |
| Four of the six Red Papers | The game never hands them out. The two real ones are in the list. |
| The second Cake Candles | The game never hands them out. The real ones are in the list. |
| The five Channelling Stones | The game never hands them out. |
| Spear of the Holy Mother | The final battle gives it to you and takes it away by itself. |
| Five leftovers without a name | The game's own text has no name for them. |
| Memos | They are no belt items, only marks in the story. |

**Travel.** 212 rooms in ten worlds. The list opens on the world you are in. Every journey asks first, because the story does not follow; only a move inside the room you stand in does not. **Remember Here** keeps the spot you stand on as one of five places (kept after a restart); **Go to Place** brings you there; **Go Back** brings you to where you were before the last journey (until you quit the game). A place cannot be kept while you fall, fly, go through a door or are held.

The question depends on the room, also for Go to Place and Go Back:

| The question begins with | When |
|---|---|
| "Skipped scenes can block the story." | The usual question. |
| "The story may not be ready there." | Your story has not reached that world, or not yet its second visit, or the room belongs to a later part of the story. Scenes, items and keys can be missing. |
| "This world's last scene plays at once." | The room of a world's last scene, as long as that scene has not played: Station office (once you have the placard), Wish House: Jasper's room, Death chamber, Behind the door 207, Room 303 (Eileen). The scene ends the world and sends you to Room 302. The one in Room 303 (Eileen) begins the second half of the story. |
| "This plays a scene and leads to the story's end." | The room before the final fight. No journey leads back from there. |

The first three end with "The save is copied." or, for a room that is not ready, "The save is copied first." Without a save file they end with "You have no save yet." The menu knows where your story has been, not which keys you hold, so any journey can leave a gap in the story.

**When something has to wait.** A journey, an item, Heal Now and the Storage Chest start when the menu has closed and you stand free. If they have to wait, the screen says for what ("Waiting: a scene is running"). After five seconds they are dropped, and the screen says why ("Not now: a scene is running").

**Keep Cheats** (page Settings, normally Off). Off: the 34 rows marked "cheat" start at their normal values at every start of the game, whatever the settings file says. On: they come back as you left them. Brightness, Contrast and the five places always stay. The existing settings of SH4 Refined are not part of it: One-Hit Kill, for example, stays On until you turn it off.

**Your save.** Some rows change what your next save holds. **Before such a step SH4 Refined copies your save file** into the `save` folder as `sh4_backup_<date>_<time>.sav`. With Save Banks it copies the file of the bank in use.
- **Each state of the save file is copied once.** If you have saved since the last copy, the next such step makes a new one. If the newest copy is already the same as your save, no second one is made. A second copy within the same second gets a letter after the time.
- **No copy, no step.** For a journey or a story item the copy is made at your Yes, before the menu closes. If a copy cannot be made, the step is refused, nothing is changed and you see "Refused: no copy of the save could be made". After a refused journey or story item the menu stays open.
- **If you have no save file yet,** there is nothing to copy, and the step goes on.
- The copies are never deleted (less than a megabyte each); delete old ones yourself.

A copy is made before:
- every journey (a room, Go to Place, Go Back),
- every story item,
- Full Health above 100 (as a safety net; the save itself keeps 100),
- a change of Difficulty,
- Unlock Extras and Choose Ending,
- Her Health, Her Curse, Her Weapon, She Is Unhurt and She Is Uncursed.

No copy is made for other items, Health and Heal Now, although they are in your next save too. The copy holds your last save: what you played since then is not in it, and quick saves are not copied. So keep a copy of the whole `save` folder of your own.

**When a row is grey.** The bottom line says why:

| Row | Grey when | It says |
|---|---|---|
| Camera page, all but Shoulder Camera, World FOV, Room 302 FOV, No Run Zoom and Game Cam Distance | the shoulder camera is off | Needs the Shoulder camera. |
| Game Cam Distance | the shoulder camera is on | Only for the game's cameras. |
| Wall Margin | Wall Zoom is Off | Needs Wall Zoom on. |
| Lantern | Darkness is Off | Turn Darkness on first. |
| Lens Strength | Lens Effect is Off | Needs Lens Effect on. |
| Hit Each Other | a boss fight | Not in a boss fight |
| Defeat All | Stand Still is on, or no enemy is there | Not while they stand still / Nobody here to defeat |
| Seen in Visions | Obscure Victims is Off | Needs Obscure Victims on. |
| Vision Duration, Vision Cooldown | Toggle Vision is Off | Needs Toggle Vision on. |
| Weapon Cursor, Item Cursor | Belt Colours is Stock | Belt Colours is Stock. |
| Drinks per Find, Ampoules per Find, Med Kits per Find | the crash guard for large stacks is not in | Stack guards are not in |
| Unlock Extras | all three are unlocked | Already unlocked |
| Copy My Save | there is no save file, or 10 copies exist | No save file yet / 10 copies kept: delete one first |
| Mouse Speed | Mouse Camera is off | Needs Mouse Camera on. |
| Fog Density, Fog Colour | Fog is Off | Needs Fog on. |
| Fog Scatter, Fog Style, Fog Wisps, Ground Fog | Fog is not Custom | Only with Custom. |
| Filter Strength | no filter, or a special filter | Needs a Filter other than None. / Ultra: locked for this special filter. |
| HUD Size, HUD Opacity, the three colours, Charge Ring, Regen Effect | HUD Style is Stock and Health Bar is Original | Needs Health Bar HD. |
| Bar Opacity, Bar Place | Health Bars are off | Needs Health Bars on. |
| Echo Count | Echo Doubles are off | Needs Echo Doubles on. |
| Shadow Edge, Shadow Darkness / Noise Strength | the game's Shadows / Film Grain are off | Needs Shadows on. / Needs Film Grain on. |
| Player Size | you are in Room 302 | Not in Room 302 |
| Stand Still, Ignore Player | a boss fight | Not in a boss fight |
| Every weapon of the list | a One Weapon game | Not in One Weapon Mode. |
| An item | no room on the belt | Belt is full |
| A room | you stand in it; or Eileen is with you and the game has no Eileen there | You are here / Eileen cannot go there |
| Rooms, Go to Place, Go Back | the opening nightmare in Room 302; or Cynthia is with you and the game has no Cynthia there | Not before Henry wakes up / Cynthia cannot go there |
| Items, rooms and places | the final battle, the tunnel between the worlds, the Wall Man fight and its room, a moving elevator | Not here / Not from here |
| Go to Place / Go Back | nothing is kept / no journey was made | Empty / No journey yet |
| Heal Now | your health is full | Health is full |
| Her Health, Her Curse, She Is Unhurt, Her Weapon | Eileen is not with you | Eileen is not here |

A row can also be grey because another mod holds its place in the game ("Used by another mod") or after an error ("Stopped after an error"). Eileen goes along on a journey. With her you cannot go to Apartment World, nor to the Subway, Forest, Water Prison and Building Worlds as they are on the first visit: the game has no Eileen there.

**With Playable Eileen beside it.** The menu works for Henry and for her: the page Player is about the character you play.
- Every cheat works with her too, and also while she is Off (since v3.102.0; Player Size, Endless Candles and Regeneration were grey before).
- **Player Size** sizes her with her hair, her clothes and the weapon in her hand, also her own ones (bag, submachine gun, nightstick, riding crop, chain).
- **Regeneration** works beside her own healing: you get the faster of the two, never both added up. Off leaves only hers, and the line below the row says so.
- **One-Hit Kill**, **Damage Dealt**, **Dark Pact** and **Life Steal** also count for the shots of her submachine gun (since v3.102.0). **Rapid Fire** does not: it is for the pistol and the revolver.
- **The camera rows** are grey if her plugin still runs its own camera: "Playable Eileen's camera menu has it."
- Her hair, clothes and weapon have movement of their own. In the standing picture they may settle or tremble a little.

**Every key of `[Menu]`.** The keys of the first group are in the settings file. The others appear there only when you change their row, or when you write them in yourself. They are read at the start of the game.

| Key | Normal value | What it is |
|---|---|---|
| `[Menu] Enabled` | 1 | The menu. 0 = off: no key, no cheats. With Playable Eileen, Pause > Submenu then has the row Eileen's Settings, which opens her settings alone. |
| `[Menu] Key` | F8 | The key that opens and closes it: F1 to F12, a Windows key code, or Off. |
| `[Menu] PadHold` | 1 | Back (View) held for half a second opens it on a pad. 0 = off. |
| `[Menu] Size` | 0 | Size of the window: 100, 125 or 150 (%). 0 = 125 on a picture of less than 720 lines, else 100. |
| `[Menu] PosX` | 1000 | Place of the window: 0 = left edge, 1000 = right edge. Dragging the window changes it. |
| `[Menu] PosY` | 500 | Place of the window: 0 = top edge, 1000 = bottom edge. |
| `[Menu] KeepCheats` | 0 | 1 = the cheats below come back at the next start. |
| `[Menu] LivePicture` | (absent) 1 | Hidden. 0 = always a still picture behind the menu. |
| `[Menu] TabsSeen` | (absent) 0 | v3.91.0, hidden: 1 = the notice about the menu's new tabs has been shown. |
| `[Menu] SafeRoom302` | (absent) 0 | v3.91.0, Safe Room 302: 1 = hauntings in Room 302 do not hurt you, 0 = off. |
| `[Menu] DrinksPerFind` | (absent) 1 | v3.91.0, Drinks per Find: 1 to 99 Nutrition Drinks from one find. |
| `[Menu] AmpoulesPerFind` | (absent) 1 | v3.91.0, Ampoules per Find: 1 to 99 Ampoules from one find. |
| `[Menu] MedKitsPerFind` | (absent) 1 | v3.119.0, Med Kits per Find: 1 to 99 Portable Medical Kits from one find. |
| `[Menu] HideHud` | (absent) 0 | v3.91.0, Hide HUD: 1 = health, belt and icons are not drawn, 0 = off. |
| `[Menu] RandomMusic` | (absent) 0 | v3.91.0, Random Music: 1 = each world plays another world's music, 0 = off. |
| `[Menu] RandomSounds` | (absent) 0 | v3.106.0, Random Sounds: 1 = enemies and world, 2 = everything, 0 = off. |
| `[Menu] ChooseEnding` | (absent) 0 | v3.91.0, Choose Ending: 0 = as played, 1 = Escape, 2 = Mother, 3 = Eileen's Death, 4 = 21 Sacraments. |
| `[Menu] HoldToFire` | (absent) 0 | v3.91.0, Hold to Fire: 1 = pistol and revolver keep firing while aim and attack are held, 0 = off. |
| `[Menu] HitEachOther` | (absent) 0 | v3.91.0, Hit Each Other: 1 = enemies' blows hurt other enemies too (not in boss fights), 0 = off. |
| `[Menu] EnemySize` | (absent) 100 | v3.91.0, Enemy Size: 50 to 200 (%). |
| `[Menu] GameCamDistance` | (absent) 100 | v3.91.0, Game Cam Distance: 30 to 400 (%), the game's own following cameras. |
| `[Menu] DamageTaken` | (absent) 100 | Damage Taken: 0 to 300 (%). |
| `[Menu] DamageDealt` | (absent) 100 | Damage Dealt: 10 to 1000 (%). |
| `[Menu] GameSpeed` | (absent) 100 | Game Speed: 25 to 200 (%). |
| `[Menu] FullHealth` | (absent) 100 | Full Health: 50 to 500 (points; a save never holds more than 100). |
| `[Menu] AttackSpeed` | (absent) 100 | Attack Speed: 25 to 250 (%). |
| `[Menu] HenrySize` | (absent) 100 | Player Size: 30 to 300 (%). |
| `[Menu] Invisible` | (absent) 0 | Invisible Body: 1 = on, 0 = off. |
| `[Menu] PistolMagazine` | (absent) 0 | Pistol Magazine: 1 to 99 rounds; 0 = the game's own number. |
| `[Menu] RevolverLoad` | (absent) 0 | Revolver Load: 1 to 99 rounds; 0 = the game's own number. |
| `[Menu] RapidFire` | (absent) 100 | Rapid Fire: 100 to 900 (%). |
| `[Menu] EndlessHealing` | (absent) 0 | Endless Healing: 1 = on, 0 = off. |
| `[Menu] EndlessCandles` | (absent) 0 | Endless Candles: 1 = on, 0 = off. |
| `[Menu] EndlessSwords` | (absent) 0 | Endless Swords: 1 = on, 0 = off. |
| `[Menu] NobodySteals` | (absent) 0 | Nobody Steals: 1 = on, 0 = off. |
| `[Menu] EnemyHealth` | (absent) 100 | Enemy Health: 10 to 1000 (%). |
| `[Menu] StandStill` | (absent) 0 | Stand Still: 1 = on, 0 = off. |
| `[Menu] IgnoreHenry` | (absent) 0 | Ignore Player: 1 = on, 0 = off. |
| `[Menu] NoRunZoom` | (absent) 0 | No Run Zoom: 1 = on, 0 = off. |
| `[Menu] Brightness` | (absent) 0 | Brightness: 60 to 255; 0 = the game's own. Not a cheat: it always stays. |
| `[Menu] Contrast` | (absent) 0 | Contrast: 40 to 255; 0 = the game's own. Not a cheat: it always stays. |
| `[ScreenEffects] FogCeiling` | (absent) 0 | Hidden. 25, 50 or 75: the most a light fog of v3.88 and earlier hides, kept when it became Custom. Choosing a Fog Density removes it. |
| `[Menu] GameFog` | (absent) 1 | Game's Own Fog: 1 = the game's fog as it is, 0 = off. |
| `[Menu] NoHauntTint` | (absent) 0 | No Haunting Tint: 1 = on, 0 = off. |
| `[Menu] EileenUnhurt` | (absent) 0 | She Is Unhurt: 1 = on, 0 = off. |
| `[Menu] EileenUncursed` | (absent) 0 | She Is Uncursed: 1 = on, 0 = off. |
| `[Menu] EileenFollows` | (absent) 0 | She Follows: 1 = on, 0 = off. |
| `[Menu] Place1` to `[Menu] Place5` | (absent) | The five places of the page Travel, written by Remember Here. |

**Limits.**
- After an error in the menu itself it closes, the game goes on, and the menu stays away until the next start ("The menu is off until you restart the game"). After an error in a cheat all new cheats go back to normal until the next start.
- At the moment of opening, enemies' health bars can be missing for an instant.
- Some rooms play a scene when you arrive by a journey. The question warns of those we found in the game's code; there may be more.
- Game Speed above 100 % can be held back by V-Sync. The menu, scenes and loading always run at normal speed.
- With Attack Speed very high, blows can miss.
- With Stand Still on, enemies that appear later in a room may stand in an odd pose.
- With Game's Own Fog, a cut-scene can bring the change into disorder until the next room.
- With HUD Size 200 % on a 4:3 screen the plus may lie under the window. Drag the window away.
- With the hidden `[HUD] StyleModule=0` the menu cannot be drawn, so it does not open. It says "The menu is off: StyleModule is 0 in SH4Refined.ini", and its row in the pause is grey. Set the key to 1 and restart the game.

## Details for v3.86.0 (tested in game 2026-12-25, as part of v3.87.0)

Built and tested offline (unit tests, the build and drawn test pictures), then played. v3.86.0 is the HUD round: SH4 Refined can draw your health itself, for Henry and for Eileen. It also repairs the lamps in the fog, stops Bloom from turning pale fog white, and makes the preview pages show fog and darkness.

**What you see at the first start.** No value in your settings file is changed.
- **You already use SH4 Refined, and there is no Playable Eileen:** the HUD stays as it was. HUD Style is Stock, Belt Colours is Stock, Examine Icon is Eye. All ten HUD rows are written to your ini as a new section `[HUD]`.
- **You already use SH4 Refined, and Playable Eileen's settings file has no HUD Style in it** (her versions from v1.58.0 on leave the HUD to SH4 Refined): the HUD rows start as in a new install, HUD Style Glass (v3.114.0).
- **You already use SH4 Refined and have a Playable Eileen settings file (`SH4PlayableEileen.ini`) with her HUD settings in it:** they (style, colours, size, opacity, brightness, place, rings, belt colours, hand icon) are copied once into Refined's `[HUD]` section. Size and Opacity go to the nearest step of the new rows. Henry gets the same look too, with her belt colours and her examine icon. Her file is only read, never written.
- **The copy happens once.** After it, the rows on Refined's HUD page decide how the plus looks, and a later change in her file does not come over.
- **New install:** HUD Style Glass, all three colours Pink, Belt Colours By Type, Examine Icon Hand. If Playable Eileen is already set up, her HUD settings are taken over instead; if her file has none, you get Glass in Pink.
- **An old `[Gameplay] CurseMeter=On`** (v3.41 or older) was read as Off in v3.85.0 and is read as Always now. The word in the file stays.

**The health plus.** With HUD Style Glass, Grunge, Abstract or Flat, a plus in the corner shows your health in place of the game's gauge, with a ring round it for your charged attack. It is the look you may know from Playable Eileen. It lights up when you are hit or drink something that heals, drips while your health comes back bit by bit, and beats like a heart below a quarter of your health.
- Only one health gauge shows at a time. If the plus cannot be drawn, the game's own gauge (or Playable Eileen's plus) takes its place in the same frame. After an error in the new HUD this stays so until you restart the game.
- The plus follows the game's rules for the gauge. It hides wherever the game hides its own gauge, for example in cut-scenes. A paused picture shows the plus only where the game's gauge would be in it. Interface > Health Gauge, Auto Hide fades the plus too, but it does not fade while you hold a charge.
- **With today's Playable Eileen beside Refined:** the plus is Refined's when HUD Style is not Stock. She still draws her own curse ring, belt colours and hand icon, by her own settings, while you play as Eileen. So Refined's Belt Colours and Examine Icon work for Henry only, and Curse Meter Off does not hide her own ring. With HUD Style Stock her own HUD setting decides, as before.

**New page Interface > HUD.** Health Bars and Curse Meter moved here from Interface; their settings are kept.

| Row | Values (new install in bold) | Key |
|---|---|---|
| HUD Style | Stock, **Glass**, Grunge, Abstract, Flat | `[HUD] Style` |
| Colours > | opens HUD > Colours | |
| Size | 50 % to 200 % in steps of 25, **100 %** | `[HUD] Size` |
| Opacity | **100 %** down to 10 % (Right raises it) | `[HUD] Opacity` |
| Charge Ring | Off, Charging, **On** (v3.90.0; before: Always, Charging, Off) | `[HUD] ChargeRing` |
| Regen Effect | Off, **Healing**, On (v3.90.0; before: Off, On, Always) | `[HUD] RegenEffect` |
| Curse Meter | Off, **Always**, With Curse | `[Gameplay] CurseMeter` |
| Examine Icon | Eye, **Hand** | `[HUD] ExamineIcon` |
| Health Bars > | opens HUD > Health Bars (was Interface > Health Bars) | |

**New page HUD > Colours.** Health, Outline and Ring are three separate colours; each word is drawn in its own colour.

| Row | Values (new install in bold) | Key |
|---|---|---|
| Health | **Pink**, Cyan, Gold, Red, Green, Silver | `[HUD] Colour` |
| Outline | **Pink**, Cyan, Gold, Red, Green, Silver | `[HUD] ColourLine` |
| Ring | **Pink**, Cyan, Gold, Red, Green, Silver | `[HUD] ColourRing` |
| Charge Effect (v4.7.0) | Off, **Glowing Frame**, Lit Marks, Surge, Hot Metal | `[HUD] StockCharge` |
| Belt Colours | Stock, **By Type** | `[HUD] BeltColours` |

- With HUD Style Stock, seven rows are grey ("Needs a HUD Style."): Size, Opacity, Charge Ring, Regen Effect, Health, Outline and Ring. (Since v4.7.0 only while Health Bar is Original, and the line says "Needs Health Bar HD."; with HD these seven rows set the game's own bar, with values and keys of their own: `[HUD] StockColour`, `StockColourLine`, `StockColourRing`, `StockSize`, `StockOpacity`, `StockChargeRing`, `StockRegenEffect`.) Curse Meter, Examine Icon, Belt Colours and Health Bars work without the plus.
- Both pages show a moving sample of the plus in your present style and colours: it is hit, heals and charges. Size makes the sample smaller or larger, but not to its real size in play. The special filters do not colour it. With HUD Style Stock the sample is the game's own gauge (since v3.88.0; since v3.90.0 also with Playable Eileen switched on).
- **Curse Meter > With Curse** shows companion Eileen's ring only while her curse is above zero.
- **Belt Colours > By Type** makes the belt's cursor white on weapons and blue on items.
- **Examine Icon > Hand** shows a hand instead of the eye in Room 302. It works for Henry and without Playable Eileen.
- Hidden keys, ini only: `[HUD] X` and `Y` (24, 24: the place of the plus), `Brightness` (70), `Pulse` (1), `WeaponColour` (FFFFFF) and `ItemColour` (3C8CFF: the two belt colours), `CurseX`, `CurseY` and `CurseSize` (452, 42, 100: only for a player's curse ring that Refined draws; today's Playable Eileen draws hers herself, so they do nothing yet), `StyleModule` (1; 0 = the new HUD drawing is off and the game's gauge stays).

**The HUD under the special filters.** Under Thermal Vision, Spirit Vision, Night Vision, Night Mono, Infrared Vision and Memo Sketch (until v3.89.0 also Red Remains), the belt, item and weapon icons, counts, prompts, subtitles and curse rings now take the filter's colours, in play only. This also works with HUD Style Stock. Menus, the pause, movies and loading screens keep their normal colours. The plus has a look of its own under each of these filters, in the filter's colours and not in the ones you chose. Red Remains, like Rust, leaves the HUD in its own colours (v3.90.0).

**Fog and lamps.**
- **Lamps far away now fade into the fog,** each at its own distance. Before, they shone through, most of all in Black fog. The dimming that v3.84.0 described never ran; now it does. A lamp near you stays clear.
- **Scatter Low and High now work,** as a soft glow round nearby lamps. In v3.84.0 to v3.85.0 they did nothing. If your Scatter is already Low or High, you will see the glow now; the default is Off.
- **Stun shocks** and **Spirit Vision's portals** far away fade with the fog too.
- **Bloom holds back on pale fog.** White, Grey and the pale World colours (Forest, Hospital, Apartment, Building and Water Prison) no longer glow by themselves, so thick fog with Bloom does not turn the screen white. Lamps in the fog still glow. Subway's dark World colour and Black, Brown, Green, Blue and Red look exactly as before. `[ScreenEffects] BloomSkyGuard=0` (default 1) brings the old Bloom back, on pale fog and on bright skies.

**Darkness.** Thermal Vision now ignores Darkness in play, as Night Vision, Night Mono and Infrared Vision already did. Spirit Vision is still darkened.

**The preview pages.**
- **Environment and Fog show the picture plain,** without your filter, Bloom, Depth of Field, grain or lens. A special filter comes back only on a row that changes how it looks: the Fog rows for Night Vision, Night Mono, Infrared Vision and Thermal Vision (for Spirit Vision only with Complex Fog On), Scatter and Wisps for the two night visions and Infrared Vision, Darkness for Spirit Vision. The Colour row is always plain, because the special filters have their own fog colour.
- **The Fog rows now show on the shipped preview picture:** Fog, Density, Colour, Complex Fog, Scatter, Wisps and Ground Fog, with the same strength as in play. Darkness shows as soon as you change it.
- **Wisps are faint on the page.** The page shows play's own strength; Low is hard to see in a still picture, High (twice as strong as in v3.85.0) shows a little better. Wisps are easier to see in motion, and with Colour Black they stay faint.
- **Preview Live (a pause) shows changes of Fog and Depth of Field too,** on the scene you paused in. Fog Off really shows the scene without fog. If the depth of the scene could not be kept (for example when memory is low), the row says "Not shown: no depth was kept in this pause." In Room 302 and in rooms without fog the Fog rows say "Not available in this room." This picture is taken before the game's own colour filter and before the grain, so it can look a little cleaner than play.
- **F7 keeps the depth with your own picture,** so the Fog rows show on it, if you took it with Fog Off. Fog or blur that is already in a picture stays in it: the message then is "Preview picture saved (with its fog)" or "(with its blur)", and the rows say "Not shown: this picture has its own fog." or "Not shown: this picture has its own blur." So set Fog and Depth of Field to Off before you press F7. A picture you took with an older version has no depth, and the Fog rows do nothing on it: take a new one.

**Also changed.** The words Rare and Legendary on the Chances pages now have their right colours (blue and yellow).

**Limits.**
- Nothing here has been seen in the game yet. The looks were judged on pictures drawn by our own tools.
- At 15 % health and below, the liquid in the plus is dark, but clearly brighter than in Playable Eileen's own HUD, where it is almost black. The heartbeat glow is the second sign to watch.
- In a small room, things of middle brightness can lose their glow in pale fog; real lamps keep it.
- A room lit only by far lamps can look too dark in thick fog.
- When you change Fog or Depth of Field in a pause, the page changes to a smaller copy of the scene (at most 1280x720) without the film grain. On a large screen it can look a little softer. The picture behind the pause menu itself keeps the fog it had.
- On the preview picture, Black fog at Low and Medium is hard to tell from no fog, because the picture is dark.
- The Fog rows need the new file `SH4Refined_preview_stock.depth` in `SH4Refined\data\preview\`. The installer puts it there; if you copy only `winmm.dll`, the page shows no fog on the picture.
- With `[Window] Menus43=0` (hidden), the special filters do not colour the belt, prompts and subtitles, and the hand icon is off.

## Details for v3.85.0 (tested in game)

Built and tested offline (unit tests and the build gates) before its release. v3.85.0 is the randomizer round: how a drop is rolled, new default rarity classes and shares, five rarity colours, ten presets, and a one-time reset of the Chances numbers.

**One-time reset (read this first).** At the first start of v3.85.0 every number on the Chances pages is reset once, for every player, to the new defaults: `[DropTable]` (the five numbers of every enemy), `[DropFine]` (the hand-set chances per enemy and item), `[DropRarity]` (every item back to its default rarity), `[SupplyWeights]` (the item shares, and `ClassTilt` where it was written), `[RandomizerItems]` and `[RandomizerEnemies]`. Kept as they are: the switches and choices (`[Randomizer]` Items, Enemies, Include Room, Spawn Site, Reroll, Seed and the rest, Drop Rate = `[Gameplay] SupplyDrops`, Extra Enemies, Door Chase, Pursuit, Enemies Return), every other section and every other line of the file. Before anything is changed the whole old file is copied to `SH4Refined.ini.before_v3.85_reset` (next to `SH4Refined.ini`, never overwritten); the first Chances row you look at then says "Chances reset to the new defaults; old ini kept." for a few seconds; the log has a line with the copy's path. A hidden marker `[Randomizer] ChancesReset=385` is written in the same step, so the reset happens once and never again (also not with v3.85.1 and later). To get your old numbers back: close the game, copy the `.before_v3.85_reset` file over `SH4Refined.ini` (or copy only the sections you want); it is not reset again, because the copy already exists. Packs' `settings.ini` files and preset texts are not rewritten. A new install, or a file whose Chances sections already are the defaults, only gets the marker (no copy, no message). If the ini cannot be written at that start (read-only, cannot be copied), nothing is changed and the reset is tried at the next start.

**Drops for the same kill are not the same as in v3.84.** The roll changed (below), so a kill that gave one item in v3.84 may give another item, or none, now; a save's earlier rolls are not repeated.

**How a drop is rolled (the per-item model).** An enemy has five chances per kill: Common, Uncommon, Rare, Legendary, Mythic (its `[DropTable]` row; Drop Rate scales them). Every item has a class. An item's chance is its class's chance times its part of that class: its share divided by the shares of the class's default members, so a share only sets the split inside a class. An item you move to another class gets an equal part there (one over the number of items that class holds by default). The class's slice is the sum of its members, so moving an item to a rarer class does not change the other items' chances: the chance it frees goes to No Drop. The same goes for an item that cannot drop (a weapon you already own, the Pistol and the Torch, a One Weapon game's limits): its part goes to No Drop and nothing else rises; the graphs show it dimmed, at 0. Weapons marked Any Kill keep their own share of all drops. One function rolls the game's drop and draws the graphs, so what the pie shows is what the game rolls. A hand-set `[DropFine]` chance still replaces the item's number. A row of five numbers that adds up to more than 100 % is scaled down to 100 %; a hand-set `[SupplyWeights]` list that was normalised in v3.84 is no longer renormalised (a Drink at 91 % of the list now means a Drink far above its class mates).

**New default classes.** **Mythic** Silver Bullets, Saint Medallion, Sword of Obedience (no weapon is Mythic); **Legendary** Pickaxe of Despair, Ampoule, Spade, Richard's Revolver, Rusty Axe; **Rare** Holy Candle, Driver, 3-Iron, Aluminium Bat, 3-Wood, 4-Iron, 7-Iron, 8-Iron, Sand Wedge, Pitching Wedge; **Uncommon** Medical Kit, Revolver Bullets, Chainsaw, Stun Gun, 5-Iron, 6-Iron, 9-Iron, Putter, Bug Spray, Pistol, Torch (the last two never drop); **Common** Nutrition Drink, Pistol Bullets, Steel Pipe, Paper Knife, Wine Bottle. Against v3.84: Holy Candle is Rare (was Uncommon), Stun Gun Uncommon (was Rare), Spade, Rusty Axe and Richard's Revolver Legendary (were Rare), the Aluminium Bat, Driver, 3-Wood, 3-Iron and 4-Iron Rare (were Uncommon), the 5-, 6- and 9-Iron, the Putter, the Pistol and the Torch Uncommon, the 7- and 8-Iron and the wedges Rare (were Common). The `[DropTable]` rows (the five numbers of each enemy) are unchanged, so every enemy's five chances still add up to 25 % of its kills at Drop Rate x1. That is before the items that cannot drop are taken out: the Pistol and the Torch never drop and a weapon you already own cannot drop, and a roll that lands on one of them gives no drop. So an item really drops on about 24.8 % of kills at Normal (x1) with no weapon owned, a little less as you collect weapons.

**New default shares.** Nutrition Drink and Pistol Bullets 9.18 % each, Ampoule 24.69, Holy Candle 23.49, Medical Kit and Revolver Bullets 6.79 each, Silver Bullets, Saint Medallion and Sword of Obedience 4.96 each, every weapon 0.20 % (25 weapons, 5.00 % of the shares), 100 % in all. In play, with no weapon owned yet, the weapons that can drop (all but the Pistol and the Torch) come on about 1.24 % of kills, which is 5 % of the drops actually made (1 in 20): about one weapon per 80 kills at Drop Rate x1, one per 40 at x2. Each weapon you collect can no longer drop, so the weapons' part falls as you collect them. On the average kill at x1 a Nutrition Drink or Pistol Bullets drops 7.74 % (1 in 13), a Medical Kit or Revolver Bullets 2.80 % (1 in 36), the Holy Candle 1.90 % (1 in 53), the Ampoule 0.39 % (1 in 255), each of the three Mythic items 0.072 % (1 in 1,395); a Common weapon is 1 in 593 kills, an Uncommon one 1 in 1,211, a Rare one 1 in 6,183, a Legendary one 1 in 31,469. Per item the chance falls class by class (Common, Uncommon, Rare, Legendary, Mythic); the one exception is the named enemies' row (Cynthia, Jasper, Andrew, Richard), where the only Rare supply, the Holy Candle, drops 4.64 % against 3.53 % for a Medical Kit. v3.84's figures for comparison: weapons 6.78 % of kills (27.5 % of the drops). The full table is `staging/v385in/CAL_NUMBERS.md`.

**Rarity colours.** Common white, Uncommon green, Rare blue, Legendary yellow, Mythic purple; Any Kill weapons light pink; No Drop a clearly darker grey. They colour the pies, strips, bars, tiles and legends of Item Rarity, Enemy Drops and Fine Tune, the class word in the Rarity rows (also under the cursor), and the five letters C U R L M in the Enemy Drops title. Not on pickups in the game, not on other pages' graphs. The palette is separated for the common colour-vision types. The menu is not drawn through Thermal Vision, Spirit Vision, Night Vision or Night Mono, so the colours need no work there.

**Item Rarity.** Share shows the item's part of its rarity's chance per kill (a Nutrition Drink 48.42 % of Common at the defaults; the stored `[SupplyWeights]` number is its share of the whole list, 9.18 %). All Weapons shows the weapons' drop chance per average kill, together, at the Drop Rate in use, with owned weapons and the Pistol and Torch left out (1.24 % at the defaults and x1). A hint line under the Pie reads "Pie: all enemies averaged. One enemy: Enemy Drops." A weapon you own is not Can Drop: it shows dimmed in the graph on Item Rarity and on Enemy Drops, and its part is No Drop.

**Ten presets.** In this order: Vanilla (the game as it was: no drops, nobody follows), Generous (1 in 2 drops, better finds, more healing), Casual (1 in 4 drops; monsters follow but give up soon, and stay dead), Classic (SH4 Refined's numbers up to v3.118.0; they were the defaults until then), Scarce (1 in 8 drops and less healing; only victims follow you), Balanced (twice the enemies, the same drops from each), Hunted (x2 monsters that never give up, back in each room; victims do not follow), Haunted (far more victims' ghosts, and only they follow you; 1 in 8 drops), Brutal (x3 enemies, more ghosts, poor finds, 1 in 8 drops), Nightmare (x4 random enemies, mostly ghosts; 1 in 16 drops). The four of v3.84 keep their names (Classic, Scarce, Brutal, Generous), so a preset you used keeps its name, but its numbers are the new ones. The table under the Preset row has twelve lines now (it also shows Victims, Door Chase, Pursuit and Difficulty; the Pursuit cell reads HUNTING for Relentless). Every preset keeps every enemy row at 25 % of kills at Drop Rate x1 (Vanilla turns drops off); a preset changes the class mix inside that. Difficulty is only a suggestion line (Any, Easy, Normal, Hard). Nightmare is the only preset that touches the Randomizer switches: it sets Enemies to Same World, and only when Enemies is Off.

**Old three-number rows.** A `[DropTable]` row with three numbers (a pack's `settings.ini`, an old preset text) keeps its three numbers; its Legendary and Mythic read at that enemy's default (as far as the row stays within 100 %); nothing is rewritten. A five-number row with 0, 0 stays 0, 0. A pack or preset text that carries v3.84's default shares or rows reads as the new defaults.

**Not changed:** the rows of `[DropTable]`, the ini keys and their words (one hidden key added: `[Randomizer] ChancesReset`), Fog, the HUD, every other page. `cm\drop_vectors.json` of the Content Manager was not regenerated for this build.

**Known limits.** First numbers, judged offline only: how the twelve-line preset table reads at small text, the HUNTING cell, the class colours under the cursor, the reset message's timing, and a weapon about every 80 kills.

## Details for v3.84.1 (tested in game)

Built and tested offline (unit tests and the build gates), not yet tried in the game. v3.84.1 reworks the fog again, after three screenshots of v3.84.0 (a dark disc round the player on lower settings, item sparkles shining through thick fog, a hard cut-out round the player with the head missing). **No ini key is added or changed and no value is rewritten:** the same Fog settings draw a different picture than in v3.84.0.

**What is different**
- **No cut-out round the player.** At normal camera distance she carries the same light haze as the ground beside her, at most about a quarter at the thickest settings (less at lower ones). With a far camera (a fixed far view) the fog on her rises gradually, to about half at the thickest settings. There is no clear outline any more, so no missing head and no jagged feet.
- **The fog follows the player's distance slowly,** so it does not pump or breathe when the camera zooms or you walk toward a wall; a cut to a far camera does not make it pop.
- **The fog thickens smoothly behind the player at every setting**, with no clear ring and no flat wall. **Density** is now how quickly the fog thickens behind the player (Low slowly .. Closest quickly); **Fog** is still how thick it finally gets.
- **The game's lamp glow near the player is no longer darkened by the fog**; only the glow far away sinks into it. With Fog Off the lamps glow as in the stock game.
- **Item sparkles fade into the fog**: they are deliberately muted in fog beyond what the distance alone gives (a sparkle by the player stays clearly visible at the lower settings and dims at the thick ones), shrink to a soft glow and are gone far away.
- **Refined's Echo doubles, After Shock and Death Presence effects fade into the fog too**; an Echo double becomes see-through in fog.
- **Weaker graphics cards** draw the fog in 24 slices instead of the full count (the picture is the same; the check is banding, see the live checks).
- **Scatter** no longer bleaches lit fog to white: lit fog stays a coloured haze (Low a little, High more; Off still lets no lamp glow show through).
- **Complex Fog** drifts in two slow layers (the second at half speed, crossing the first).
- Under the special filters (Thermal Vision, Spirit Vision, Night Vision, Night Mono) the same curve is used, each with its own strength as before.

**Not changed, and limits.** The game's own candle and torch flares are not changed: whether the fog covers them is a live check, not a claim. The After Shock glow on stunned enemies and Fade In's tar portals are not changed either. With the Playable Eileen hair fix, the soft edge of her hair may fog slightly more than the rest of her. The numbers (how hazy the player is, how fast each Density thickens) are first values judged in offline stills only.

The fog of today is described in "Details for v3.89.0": v3.89.0 replaced the fog of this chapter and the next.

The fog paragraphs of "Details for v3.84.0" below describe v3.84.0's fog (the clear box round the character, the density's start distance); the page list of rows is unchanged.

## Details for v3.84.0 (tested in game)

Built and tested offline (unit tests and the build gates), not yet tried in the game. The fog is reworked. **Nothing in your `SH4Refined.ini` is rewritten and no stored word changes.** Six keys are new: `FogWisps` (Low), `FogGround` (Low), `FogCutscenes` (Off), `[Camera] MouseCamera` (On), `[Camera] MouseSensitivity` (6) and `[Gameplay] ObscureReveal` (Shown); two are hidden: `FogDebug` and `[Options] MouseHold`. An existing `SH4Refined.ini` gets the six new keys added at their defaults the first time they are read (no existing value changes). The second batch (mouse, Seen in Visions, health bars, the randomizer menu and the rarity classes) is described after the fog.

**What changes for you after the update**
- If you already use Fog, you now also get **Wisps** and **Ground Fog**, both at Low. To get the old look back, set Effects > Environment > Fog > Wisps and Ground Fog to Off.
- If you use **Scatter Low or High**, the picture is different: the fog itself is lit by the lamps now, instead of a glow laid over it.
- If you use **Complex Fog On**, the picture is different too: it is denser, with thick and thin banks, and the floor-hugging look is now Ground Fog's job.
- New defaults you get without any ini rewrite: the pie chart on the four graph pages (a stored `Bars` or a missing key reads as Pie; any other style you chose stays); the recalibrated drop table and supply shares (a value equal to an old default reads as the new one, a hand-set value stays); **Seen in Visions = Shown**; **Mouse Camera On** (Sensitivity 6).
- With Fog Off nothing changes (the lamps glow as in the stock game). Fog Low at Density Low looks about as before apart from the two new extras; the thicker densities begin closer to the camera (below). With Fog on and Scatter Off, the lamps' own glow no longer shows through the fog (below).

**Effects > Environment > Fog** is one page with eight rows (they are grey while Fog is Off):
- **Fog** (Off / Low / Medium / High / Ultra / Thick): how thick the fog gets far away.
- **Density** (Low / Medium / High / Very High / Closest): how close to you it begins. The thick densities begin much nearer: Closest now begins right at the camera (a few steps in front of it) and reaches its full thickness within about six character heights, so a thick fog is no longer clear until it is behind your character.
- **Colour**: World (each world's own tint), Grey, White, Black, Brown, Green, Blue or Red.
- **Complex Fog** (Off / On): the fog drifts in banks that are thicker in some places and thinner in others, and it adds density (about 0.7 to 1.3 times the plain fog, never above the next level's thickness).
- **Scatter** (Off / Low / High): lamps light the fog. With Scatter Low or High the fog glows round a lamp (Low a little, High brightly). With **Scatter Off no lamp glow shows through the fog at all**: the game's own glow round lamps is dimmed by the fog, so a black fog with a lamp behind it stays black. With Fog Off the lamps glow exactly as in the stock game.
- **Wisps** (Off / Low / High): soft puffs of fog drift past close to the camera, between you and the middle distance, never over your character. Low is about 20 puffs, High about 40 (half as many on a weak graphics setting). From v3.86.0 on, High is twice as strong.
- **Ground Fog** (Off / Low / High): the fog lies thicker near the floor. Low is a little thicker up to your knees, High pools on the floor up to your waist and is clearer above. It is measured from your character's feet.
- **In Cutscenes** (Off / On): Off = fog only while you play (as before). On = the fog also shows in cut-scenes, kept away from the close-up faces: it begins at least about 3.5 character heights away, lighter than in play. Since v3.102.0 also in Room 302's cutscenes that are filmed from outside; a view through your own eyes stays free of fog.

**Who stays clear.** Only the character you control (Henry, or playable Eileen) is kept clear of the fog, even right in front of the camera. The companion and enemies fog like the room.

**Looking up.** An open ceiling or sky now fogs like the room's far wall, so looking up is as foggy as looking level (it used to jump to full fog, which made the fog look close only when you looked up).

**Special filters.** Night Vision and Night Mono: a pale phosphor haze, lamp light in the fog at 0.6. Thermal Vision: a cold, dark fog, no lamp light, wisps nearly black and faint. Infrared Vision: a dark grey fog at half strength. Spirit Vision and Memo Sketch: no Refined fog as before (so no wisps and no lamp light; Complex Fog still draws under Spirit Vision).

**Known limits (first guess, to be tuned from live screenshots).** The clear zone round your character is a box with a depth band, not her outline, so a small clear patch of floor beside her feet may show in thick fog. Lamp light in the fog has no depth: the fog in front of a lamp is lit as much as the fog behind it, and on a very wide window the lit patches may sit a little sideways from their lamps. Complex Fog's banks are not lit by lamps. Ground Fog is measured from your character's feet, so on stairs or a lower floor seen from above the pooling sits at her height. There is no dither: a smooth wall can show faint steps in thick fog. In Cutscenes only guards faces by distance. The wisps may cross another character's face in a cut-scene close-up.

**The second batch of v3.84.0 (what you will see)**

- **Mouse hold.** Holding the left mouse button on a cycle arrow now repeats like a held pad direction on every row where the pad repeats (Chances numbers and shares, Item Rarity All Weapons, Enemy Drops Chance, Fine Tune Chance, weight rows, number rows such as World FOV or Opacity, Mouse Sensitivity): a click is one step, held, the first repeat comes after about 0.4 s and it speeds up like the pad. Pickers and action rows still step once a click. **Known limit:** Voice Volume and the game's own BGM / SE bars still need one click per step with the mouse. Hidden key `[Options] MouseHold=0` turns it off.
- **Opacity.** Interface > Health Bars > Opacity: Right now raises the value (it lowered it before).
- **Health bars on the HUD.** With Placement HUD each bar keeps the row it first got; killing an enemy leaves its row empty instead of moving the others, and a new enemy takes the first free row. Rows restart when you change room, open a menu or change Health Bars / Placement.
- **Mouse Camera** (Controls > Camera > Steering, default On) and **Mouse Sensitivity** (1 to 20, default 6): the mouse turns and tilts the camera while you play; I / J / K / L and the stick still work. It is not active in the pause, menus, cut-scenes, Room 302's first person or while the game window is behind another one.
- **Seen in Visions** (Gameplay > Enemies, Hidden / Shown / Ghostly, default Shown, grey while Obscure Victims is Off): what an obscured victim looks like under the Otherworld Lens and Spirit Vision. Shown = as with Obscure Victims Off; Ghostly = a faint see-through shape only; Hidden = unseen as in v3.83.0. Thermal Vision keeps them unseen; Night Vision and Night Mono reveal nothing by themselves.
- **Randomizer menu.** The pie chart is the default graph; Fine Tune shows a second, zoomed pie (captions OVERVIEW and ZOOMED VIEW; the strip is captioned ZOOMED VIEW); Item Filter is All Items / Can Drop / Can't Drop; the Item row shows the name alone; the Rarity row's line reads "Set [Item] to [Rarity] class."; the Silver, Pistol and Revolver Bullets are never grey and always can drop; the Enemy Drops graph title is no longer cut (L and M show). The enemy names are now Sniffer, Tough Sniffer, Bottom (and Twin Victim as before): these are the names you chose; nothing here confirms any of them as the game's official name, and the ini keys are unchanged.
- **Rarity classes and drop chances.** New classes: Mythic Silver Bullets, Saint Medallion, Sword of Obedience; Legendary Pickaxe of Despair, Ampoule; Rare Richard's Revolver, Rusty Axe, Spade, Stun Gun; Chainsaw and Revolver Bullets Uncommon. Weapons are now about 5 % of the drops of a weak enemy (they were about 15 %), healing and pistol ammo drop about three times as often. How rare: a Mythic item about 1 in 6,000 weak kills (1 in 300 Walter downs), any Legendary item 1 in 1,000, any Mythic item 1 in 2,000. The class chances of the drop table are recalibrated (see Settings rows); a table row or supply list equal to an old default reads as the new one, a hand-set one stays; nothing is rewritten in your ini.

**The hidden key FogDebug (for finding why the fog looks wrong).** Close the game, open `SH4Refined\SH4Refined.ini`, find the `[ScreenEffects]` section, add the line `FogDebug=1` and start the game (the key is read at the start; it is not in the menu, and `FogDebug=0` or removing the line turns it off). With Fog on, every one of the fog's depth slices is drawn in its own colour instead of the fog colour: red is the nearest slice, then orange, yellow, green, cyan, blue, violet and magenta for the farthest (16 steps), each half see-through. A part of the picture without a colour has no fog on it; your character shows no colour; wisps and the lamp light are off. Take a screenshot level and one looking up, in a corridor and in a large room, and send them with `SH4Refined.log`: the log gets one line starting `fog debug:` for every room, with your character's depth, where the fog begins and ends, the slice count, the depth probe and the hole guard.

## Details for v3.83.0 (tested in game)

Built and tested offline (unit tests and the build gates), not yet tried in the game. Your ini values are not changed: no key is renamed and no stored word is rewritten, so Fog Style keeps `Simple` / `Complex` and Enemy Health keeps `Off` / `Locked Target` / `All Near` in `SH4Refined.ini`; only what the menu shows has new names.

**Gameplay > Randomizer > Chances > Enemy Drops.**
- The Drop Rate scale is new: for every enemy you did not tune by hand, No Drop is 93.75 % at x0.25, 87.5 % at x0.5, 75 % at x1 and 50 % at x2 (it was 88 % at x1). So enemies drop items more often than before for everyone who did not hand-tune the table. Drop Rate has one more level: Off, x0.25 (ini word `Very Rare`), x0.5 (`Rare`), x1 (`Normal`), x2 (`Abundant`). The default stays x1.
- A `[DropTable]` row you set by hand stays exactly as you set it. A row still equal to the old default of its own enemy counts as never touched and is read as the new default (nothing is written until you edit a row; the log says how many rows were read this way). A row equal to another enemy's old default counts as hand-set and is kept.
- The Enemy Drops and Item Rarity graphs, with Graph = Pie, now show a second pie beside the first: the first is as before (with No Drop), the second shows only the drops, rescaled to 100 %, with one shared legend. Fine Tune still shows one pie.

**Holding Left or Right on a number row** (Fine Tune, Enemy Drops, Item and Enemy Spawns shares, Item Rarity, World FOV, list rows) feels the same on every row: a tap is exactly one step, the first repeat comes after 0.4 s, it starts slow and speeds up smoothly, and the top speed is 25 % of the row a second (0 to 100 % in about seven seconds). A pause starts a new hold slow again. Holding into the end of a row buzzes once, and reversing works at once.

**Mouse.** A click on the label of a Preset, Tuning, pack or combo row no longer lands on the left arrow: the label's click area ends where the arrow begins, so a click on the arrow steps the value without "Press Enter again".

**Gameplay > Enemies.** New row Obscure Victims, Off / On, default Off. On hides the victims' ghosts (the victims, Cynthia, Jasper, Andrew and Richard) at any distance and in any state: body, shadow, flames, health bar, glow and the strands that trail them. Their sounds, grabs and damage stay, and so do cut-scenes, Room 302 hauntings and the game's own wall portals. Richard's and the Patient's echo afterimage may still show. New key `[Gameplay] ObscureVictims`.

**Randomizer: Jasper in any room.** Jasper's flame file is now loaded together with him, so the randomizer can make him in any room (v3.82.1 kept him out of rooms where the game had not loaded it). If the file cannot be read, he stays as placed, as in v3.82.1. The log says when the flame file was loaded for a room.

**Interface.** "Enemy Health" is now the folder "Health Bars >" (Interface > Health Bars) with three rows: Health Bars (Off / Target / All; the ini words stay `Off` / `Locked Target` / `All Near`), Opacity (100 % default, down to 10 % in steps of 10; new key `[Gameplay] HealthBarOpacity`) and Placement (Enemy by default, or HUD; new key `[Gameplay] HealthBarPlacement`). Placement HUD lists the bars at the right edge of the screen, at most four, your lock-on target first, then the nearest; a monster behind the camera is not listed. Opacity and Placement are grey while Health Bars is Off.

**Effects.**
- The page "Setup" is now "Environment" (Effects > Environment). The five fog rows moved there from Depth of Field, which keeps In Play, In Cutscenes and Back. Environment has Fog, Complex Fog, Fog Density, Fog Colour, Fog Scatter, Darkness, Vision Duration, Vision Cooldown, Cutscene Filter, Preview and Back.
- "Fog Style" is now shown as "Complex Fog", Off / On (Off = `Simple`, On = `Complex` in the ini, as before).
- The six special filters (Night Vision, Night Mono, Thermal Vision, Spirit Vision, Infrared Vision and Memo Sketch) always run at Ultra. The Filter Strength row shows Ultra with "Ultra: locked for this special filter." and does not change while one of them is on; your stored strength is kept and applies again to the other filters. The hidden `FilterStrengthFloor=0` turns this off.
- Memo Sketch: the paper no longer shows a blotchy grid, no Refined fog is drawn under it, and dark edges get a stronger lift so more outlines show far away. Lit near walls may lose some mid-grey outlines.
- Rust: the enemy health bars use the stock look again (Red Remains keeps Night Mono's look).

## Details for v3.82.0 (tested in game)

**v3.82.1 (2026-12-19)** fixes a crash: with Ghosts Appear Any Time (or after his death in Story), the randomizer could make Jasper in a room where his flames' textures are not loaded (the game loads them in only a few rooms), and the game crashed as he faded in. Jasper is now made only where his flame textures are loaded; anywhere else the enemy stays as placed. Enemy copies and ghosts following you use the same test. Nothing in `SH4Refined.ini` changes.

Fine Tune gets three new rows, Effects > Setup shows the preview picture, and the Otherworld Lens preview shows the ghost the way the game does. Nothing is added to `SH4Refined.ini`; the new Fine Tune rows are not stored.

**Fine Tune (Gameplay > Randomizer > Chances > Enemy Drops > Fine Tune)** now has eight rows: Enemy, Item Filter, Item, Chance, Reset Item, Tuning, Reset This Enemy, Back. The graph below keeps its size and all five styles.

- **Enemy** picks the enemy to tune right on the page (the same enemy as Enemy Drops; you no longer go back there). The value shows how many items you set by hand, for example "Hummer (3 set)"; for a long name only the name shows, and the line under the rows always says "3 items set by hand." (or "No items set by hand.").
- **Item Filter** (All Items, Can Drop, Can't Drop; v3.84: Can't Drop replaces Set by Hand) decides which items the Item row steps through. Can Drop = items that can drop from this enemy at Drop Rate x1 (so with Drop Rate Off no item passes); Can't Drop = every other item. The Pistol, Revolver and Silver Bullets are never grey and always can drop (v3.84), whether or not you own the gun. When you change the filter or the enemy, Item moves on to the next item that passes. When no item passes, Item is grey with "No item passes the filter." and a refused step buzzes. It starts at All Items and is not stored.
- **Tuning** (Copy, Paste Here, Paste to Family; Enter acts) copies this enemy's five drop numbers and its hand-set chances, and pastes them on another enemy. Paste Here puts them on the enemy shown; if that would replace hand-set chances it asks first ("Enter again: replaces N hand-set chances."). Paste to Family pastes on every enemy of the same family (the enemy you copied from included) and always asks first ("Enter again: paste to the 5 Weak enemies."); the second Enter must come within 6 seconds. A family is the enemy's drop class, four lists: **Weak** (Hummer, Sniffer Dog, Tough Sniffer Dog, Tremer, Wheelchair), **Strong** (Twin Victim, Tough Twin Victim, Gum Head, Thief Gum Head), **Ghost** (Jimmy, Steve, Eric, Peter, Sharon, Toby) and **Named** (Cynthia, Jasper, Andrew, Richard); only the 21 enemies of the Enemy list count (WallMan, WallMan2, WallMan3, Wheelchair2 and Patient are never in a family). Walter and Whitestool have no family ("No family."). It is grey while nothing is copied ("Nothing copied yet.") and Paste Here is grey on the same enemy ("Same enemy: nothing to paste."). A paste counts as a hand edit: the enemy turns yellow, Save keeps it, and leaving with No undoes it. If a pasted number or cell cannot hold the value it is trimmed, and the result line says "N trimmed.".
- A step that Item refuses now buzzes.

**Effects > Setup** shows the Effects preview background (the picture the Effects page shows: Preview On or Live); under Preview Off it is plain black like Effects. Going from Effects to Setup and back does not reload or fade the picture again, so Preview and Darkness can be seen where they are set.

**Otherworld Lens preview.** With the lens On over the stock preview picture, the lens now sits on the ghost in the picture (it used to sit on Henry), and she stays unseen while the lens is weak and fades and flickers in as it grows, as in play (an 8 second cycle). It follows the window shape (4:3, 16:9, 21:9). Under Night Vision, Night Mono and Infrared Vision she fades in the vision's colours; under Thermal Vision she stays hidden; under Spirit Vision her glow comes and goes with her and the rest of the picture is unchanged. With the lens Off the picture shows her as before.

Limits: your own preview pictures (F7 shots and PreviewImage) without a "cold" layer keep the lens at its fixed spot, with no fade. If a picture holds several ghosts the lens aims at the middle of them. A Live pause shows the paused frame as the game drew it (the lens where it was in play, no fade). The Spirit Vision glow of a ghost is cut as a rectangle around her. Nothing of this was run in the game yet.

## Details for v3.81.0 (tested in game)

**v3.81.1 (2026-12-19)** fixes two menu faults of v3.81.0: the Options text pool was full (256 texts), so the Gameplay tab and several description lines showed the Monitor row's grey line (the pool holds 368 now, `tools\ol4_budget.py` counts every pooled text in the suite, and a text that cannot be placed shows empty); and Fog / Fog Density showed empty values for Thick, Very High and Closest (their words were missing from `dof.inc`'s tables).

**Infrared Vision.** The filter once called Infrared Film is now Infrared Vision, one of the special visions: last in the Filter list, offered by Toggle Vision, and the special visions' Filter Strength floor applies. The ini still says `Infrared Film` for the Filter and `Infrared Vision` for Toggle Vision; `Infrared Vision` typed into the Filter by hand also works. It is a near-infrared scope: a grey-white picture, cloth, skin and plants bright, water and glass dark, a lamp's cone toward the corners. Its fog is a lighter dark grey with no Fog Scatter and a lamp: what is near you stays lit and the picture falls into black farther away (also with Fog Off). After Shock, Death Presence and Echo Doubles use their night-vision look, enemy health bars have their own infrared look, and Item Shine is a bigger, brighter white glint.

**Vision glow and Bloom.** Night Vision, Night Mono and Infrared Vision have their own blinding glow: lamps, windows and daylight flare through the goggles (green under Night Vision, white under Night Mono and Infrared Vision). It works with Bloom Off; with Bloom on it adds the Bloom level's strength up to a limit. The goggles adjust like real ones: the glare builds in about half a second and fades over about two seconds. If the glow cannot be drawn, the old highlight flare is used under Night Vision and Night Mono.

**Fog.** Fog has a new level Thick; Fog Density has Very High and Closest; Fog Style (shown Complex Fog, Off / On, since v3.83.0) is Simple or Complex (Complex: drifting, uneven layers in the style of Silent Hill 2, following Fog, Fog Density and Fog Colour). Fog Scatter is easier to see. Fixed: the fog ending in a hard line in the One Truth room. Your old Fog and Fog Density settings look exactly as before.

**Darkness.** Effects > Setup > Darkness (Off, Low, High, Pitch Black; `[ScreenEffects] Darkness`; default Off) takes the game's lights away. Bloom's glow goes down with the light. The HUD and menus are never darkened; in a cut-scene the darkness fades out over half a second. Night Vision, Night Mono and Infrared Vision see through it; Thermal and Spirit Vision keep it around the bodies and glows they show.

**Difficulty.** Gameplay > Combat > Difficulty (Easy, Normal, Hard) changes the running game: pick with Left / Right, then Enter; leaving without Enter changes nothing. Damage you take, healing, pickup ammo, which items lie in the room, and enemy damage and speed change at once; an enemy's health changes from its next appearance. It is stored in your save, not in `SH4Refined.ini`; the ending's rank uses the level in force at the ending. Greyed on the title screen.

**Chances.** All Ghosts is now All Victims; By Share is now Any Kill (ini word `Weapon`); Follow Rarity is now Reset Item; Reset This Enemy asks twice (Enter, then Enter within 6 seconds). Fine Tune shows headers (HEAL, AMMO, CHARMS, WEAPONS), real chance per kill in the rarity colour and a bright outline on cells you set; the Chance line gives "1 in N". Holding Left / Right on a Chance cell repeats and speeds up. After loading a preset the table compares YOURS with the preset at once. Descriptions on the Chances pages are one line. Known limit: the All Victims description is shortened to fit.

**Hold to repeat.** Number and percentage rows (World FOV, Room 302 FOV, Stereo Width, Shadow Darkness, Vision Duration and Cooldown, the Room 302 and Henry's Body sliders) keep moving while you hold Left / Right: one step, then eight a second after 0.4 s, sixteen after 1.2 s. They stop at the ends instead of wrapping (a buzz once); named choices still wrap. The value arrows stay put while you scroll names on the Chances pages (the same place on all six); they are fixed per page, not at one position across all menus.

**Rust, Memo Sketch, Red Remains.** Rust is redesigned: the picture itself corrodes, rust-brown creeping from edges and crevices into dark surfaces, while lamps and lit areas stay clean. Memo Sketch at Ultra is High's look made stronger (heavier lines, lighter paper with grain). Red Remains has stronger reds with a faint glow and a heartbeat pulse that quickens as your health falls. Enemy health bars: pencil and ink under Memo Sketch; Night Mono's amplifier look under Red Remains and Rust. Item Shine is an ink star under Memo Sketch.

**Otherworld Lens.** With the lens On, every ghost is unseen while far away; from about 1100 units it flickers and fades in, fully visible at 450, and fades out as you move away. A ghost that rushes you is solid before it reaches you. Its shadow, health bar, Spirit Vision glow and blood aura appear with its body. Cut-scenes show ghosts as usual; under Thermal Vision ghosts stay hidden as before.

**Ghosts Appear > Any Time** now also places Andrew in the random spawns (Refined checks Andrew's game code first and leaves him out if another mod changed it). Honest limit: enemy eyes shining back under the night visions are not built.

## New in v3.80.0 (tested in game)

A new Gameplay menu around drops and rarities, a Toggle Vision key, four new filters, distance fog and a redone Otherworld Lens. Not yet tested in the game.

**Gameplay menu.** Medallion is on Combat; Supply Drops is the Drop Rate row of Chances > Enemy Drops (the key `[Gameplay] SupplyDrops` and its words
are unchanged); Ghosts Appear is on Enemy Spawns; One Weapon Mode and Weapon Limits are one row each on Randomizer. The old weight pages are removed
(Randomizer > Item Types and Enemy Types, Items > Supply Weights, each with its group pages); the Chances pages are Enemy Drops (Drop Rate, Enemy,
Rarity, Chance, Graph, Fine Tune), Item Rarity, Item Spawns and Enemy Spawns. Saved settings still load: the records `[RandomizerItems]`,
`[RandomizerEnemies]` and `[SupplyWeights]` are unchanged.

**Five rarities.** Drops know Common, Uncommon, Rare, Legendary and Mythic, and since v3.84.0 every item, weapons included, holds one of these five classes by default (the weapons band, an item held "Any Kill", v3.81.0, was By Share, stays a choice for a weapon you move there; no item is held there by default). Since v3.84.0 Legendary and Mythic hold items by default (Mythic: Silver Bullets, Saint Medallion, Sword of Obedience; Legendary: Pickaxe of Despair, Ampoule). An ini or preset that still holds an old default of the drop table or the supply shares reads as the v3.84.0 defaults (hand-set values stay exactly; see Settings rows).

| Setting | Meaning |
|---|---|
| `[DropRarity] <Item>=...` | Common, Uncommon, Rare, Legendary, Mythic or Weapon (a weapon only). Sparse: only the items that differ from their default are written; a missing line is the default. |
| `[DropTable] <Enemy>=a, b, c` or `a, b, c, d, e` | three numbers (common, uncommon, rare) as before, or five (common, uncommon, rare, legendary, mythic), each 0 to 100 %. A three-number line stays as it is; a line is written with five only when legendary or mythic is above 0. |

**Presets.** Chances shows an overview table of the eight things a preset can change (Drop Rate, Enemy Drops, Item Rarity, Item Spawns, Enemy Spawns,
Extra Enemies, Enemies Return, Randomizer): now beside what the chosen preset would make of it; after the load, Before and Now. The four built-in
presets set the five drop numbers and the default rarities and no longer carry the eight Randomizer switch keys (their `[Randomizer]` lines, Items,
IncludeRoom, Enemies, SpawnSite, EileenOutfit, Reroll, OneWeaponWeapons and WeaponLimits, are gone); old preset and pack files that have them still load and
apply them.

**Toggle Vision.** The Spirit Key is now Effects > Toggle Vision: `[Gameplay] SpiritKey` = Off, Night Vision, Night Vision Mono, Thermal or Spirit Vision
(the old On reads as Spirit Vision). Vision Duration and Vision Cooldown (`SpiritDuration`, `SpiritCooldown`), Cutscene Filter and Preview are on the new
Effects > Setup page.

**Filters.** Fourteen: None, CRT, Vivid, Sepia, Old Film, Night Vision, Night Vision Mono, Thermal, Spirit Vision, Vignette, Red Remains, Infrared Film,
Otherworld Rust, Memo Sketch (the last four are new; the list shows them in kinds).

**Fog.** Effects > Depth of Field (since v3.83.0 Effects > Environment) has `[ScreenEffects] Fog` (Off, Low, Medium, High, Ultra, Thick (v3.81.0); Off), `FogDensity` (Low, Medium, High, Very High and Closest (v3.81.0); Medium), `FogStyle` (Simple, Complex; v3.81.0), `FogColour`
(World, Grey, White, Black, Brown, Green, Blue, Red; World) and `FogScatter` (Off, Low, High; Off). Play only; no fog in Room 302's first-person view,
in a room whose depth cannot be read, or under Spirit Vision.

**Otherworld Lens.** It reacts to the nearest ghost's distance (bulge, red / blue split and dark edges, from about 1500 units to full at 300) and works in play
only. The hidden `LensBase` and `LensOtherworld` are retired and never rewritten; `LensAlways` now applies in play only.

## New in v3.78.0 (tested in game)

Every enemy has its own drop table with a fine tune per item, and the new Gameplay > Randomizer > Chances pages edit the shares and drops
with five graph styles (Bars, Pie, Strip, Tiles, Odds) and four ready-made presets (Classic, Scarce, Brutal, Generous).

## Folders since v3.76.0 (tested in game)

`SH4Refined\` in the game folder now holds six items: `SH4Refined.ini` (your settings), `SH4 Content Manager.lnk` (the way into the Content Manager), `custom\` (your packs, pictures, fonts and cheats, and `custom\preview\` for your F7 pictures), `Tools\` (SH4 Content Manager, SH4 Texture Studio, Test Live Preview, Update and Uninstall), `data\` (what the mod ships or records and you never open: the wide art, fonts, renderer variants, the stock preview picture, `custom_example\`, `preset_keys.txt`, the mute marker and `install\` with the installer's records) and `logs\` (every log, report and dump, and `logs\retired\` for files the mod put aside). The game reads the old places too (the new place first) and writes the log line "old layout files found: run the installer to tidy them" once. The installer tidies an older install: it moves the shipped folders and the two tools, and the game itself moves its logs, mute marker, F7 pictures and dumps; nothing is overwritten or deleted, and a file that cannot be moved stays where it is and is still read. When `SH4Refined\` cannot be written, the game still reads the shipped fonts, wide art, stock preview picture and Texture Studio folder from it. Going back to v3.75.0: your settings, `custom\`, saves and session logs are found as before; the fonts, stock wide art, renderer variants and stock preview picture are not at the old places, so v3.75.0 uses the default font, stretches the menu pictures, greys the Renderer row and draws no stock preview (nothing crashes; run the v3.75.0 installer to put its own copies back); the tools under `Tools\` run, but the live preview needs `[Textures] PokeDir` set to the Texture Studio folder, or the tool moved back; and the v3.75.0 installer treats the folder as hand-installed, so uninstall v3.76.0 first for a clean go back.

## New in v3.75.0 (tested in game)

A round of fixes after a full audit of v3.74.0: the Randomizer keeps your seed over a load and rolls more enemies, a number
of crashes and hangs are closed, the settings file is read more kindly, data cheats are held to the game's own memory, and
the words in the README, the ini file and the Options menu match what the game does.

**Enemy Randomizer (a trial: new in this version, each part can be turned off)**

- **Roll Now and a Seed you set win over a loaded save.** Until now loading a save brought back the seed it was saved with.
  Roll Now, or a Seed you change in the ini while the game runs, now pins the seed: a load keeps it (the save takes it at its
  next save) until a New Game rolls a fresh one. Hidden key `[Randomizer] SeedPinned` (0 = as v3.74.0).
- **By World changes when you come back from a load.** A load into a world you have not visited since the game started now
  begins a visit of its own, so By World draws anew there (it kept the seed's own draw before and looked dead). Every entry
  into a world is a visit, through the hole and back too. A retry in the same world (Quick Load, Continue) still never draws again.
- **The Subway's first three Sniffer Dogs and the hanging Hummers and Tremers now roll too.** The dogs roll at every room
  load and before their cut-scene (one drawn as a Sniffer Dog sleeps until the cut-scene as placed, any other type is made
  awake). Hummers and Tremers on a wall, tree or ceiling roll as well: one drawn as its own type keeps its spot, a Hummer drawn
  for a Tremer flies at the spot, any other type stands on the floor under it, or the placement stays as placed when no floor is
  found. Hidden keys `[Randomizer] EventDogs` and `Hanging` (1 each; 0 = as v3.74.0). Still never changed: story, boss and event
  monsters, the story ghosts, Walter, Wall Men, Wheelchairs and the Patient.

**Fixes that prevent crashes or hangs**

- A fault while Custom Content starts up now keeps it off for the whole session; before, an Options exit or a pack row could
  switch it back on and run the faulty code again.
- Turning Menu Aspect off (`[Window] AspectMenu=0`), or one Options site failing, no longer takes four unrelated features down with it.
- The Shadows page's preview, when it faults, switches itself off for the session instead of leaking a reference every frame.
  With the Shadows hooks not installed, the drawn-shadow preview no longer builds a mask it cannot use. Texture Pool 1 under dgVoodoo2
  and an overlay buffer used past its lock are closed.
- A controller change no longer freezes Room 302 for a moment: the key `[Input] PadWatchThread` is now really written to a new ini and read.
- Bloom, Colour Grading and the Otherworld Lens are no longer drawn on the Game Over and results screens.

**Fixes**

- After Shock now has its look under Thermal and Spirit Vision (the stun and the copies), and stale sparks no longer show when it
  is switched Off then On.
- Switching the pause menu's Dress / Nurse no longer changes the cut-scene outfit setting; only Outfit changes.
- A grey Options row buzzes once per press instead of on every frame you hold the button.
- Frame Rate: a value that is not 30, 60, 120 or 180 (90, 45, a word) now runs at 30 and is logged once (it ran 60 before).
- Shadow Edge, Shadow Darkness and the Filter Strength rows are named in the log when the shadow hooks are lost.
- The voice list knows voice 274; Vsync follows dgVoodoo2's own setting: `[DirectX] ForceVerticalSync` (hidden) overrides it.

**Settings file**

- **Tolerant values.** A misspelt or empty value in a switch, number or word key (`EnemyFollow=Onn`, `Regen=`, `FollowKeepDoors=Alwys`)
  now keeps the current value and is logged once ("ini: [Section] Key=value not understood; keeping ...") instead of switching
  something off or on by accident. Yes / No / True / False are accepted wherever On / Off is. A `; comment` after a value is
  ignored (`Key=Off ; my note`), and a number followed by letters reads its digits (`30fps` = 30).
- **UTF-16 and UTF-8 with BOM.** An `SH4Refined.ini` saved as UTF-16 or UTF-8 with a BOM (Notepad can do this) is converted to
  plain UTF-8 at the start; the original is kept as `SH4Refined.ini.utf16.bak` (`.utf8bom.bak`). The backup is read back before
  the file is replaced, an older backup with other contents is kept (the new one is numbered, `.utf16.1.bak`), and when anything
  fails the file stays as it is and the log says why. Folders with non-English names
  in `[Textures] Folder` and `PokeDir` work.
- **`[Input] PadWatchThread`** (hidden, 1) is written into a new ini; 0 reads the controller list on the game thread.
- **Hidden keys list.** The README's Settings section now ends with a list of every hidden key the game reads that had no line before
  (section, key, default, one sentence); they have no Options row. New ini files no longer get `[Custom] Enabled` and `[Custom] Cheats`
  (nothing has read them since v3.74.0; an existing ini keeps them untouched).

**Custom content**

- **Pack rules.** Stepping the Packs row when no pack is on offer no longer writes a value into the ini.
- **Data cheats are held to the game's own memory.** A `ptr=` chain cheat may now only step through, and end in, the exe's data or the
  inside of a live block of the game's own heap. Refused from now on, each logged once per cheat with the reason: another heap, a
  freed block, a heap header, bytes past a block's end, the game's 64 MB arena, a thread's stack, Refined's own memory. Fixed
  addresses (`at=`) in the exe's data work as before. A pack author can no longer aim a cheat at memory the game does not own.
  **A limit:** the check walks at most 1024 entries of the game's heap per game tick (all chain cheats together), so a pointer-chain
  cheat whose block lies deeper in the heap than that does not apply; the log says so once. No shipped pack uses such a chain.

**Words**

- The ini file's help texts, the README and the Options texts name the pages as they are now (Gameplay > Powers, Controls > Camera, Interface > Start-Up ...), not the old
  "Option 4 / 5 / 6" pages. README defaults agree with the ini file: Movies, Cut-scene View and Menu Sides are FullWidth, Randomizer Items is Same World, Follow Max is 1 to 32 (32), Curse Meter is Off or
  Companion, Supply Drops is Off / Rare / Normal / Abundant, HUD Width is a hidden key. The README no longer contradicts itself on Your Cheats.
- Two audit scripts now gate a release: `tools\audit_keys.py --gate` and `tools\audit_rows.py --gate`.

**For modders**

- Findings fixed: B3-03, B3-01, B3-10, E3-08, B3-08, B2-01, B2-02, B2-04..B2-10, F-07 / A3-03 (data-cheat targets), C2-02, E1-01, E1-07, A2-04, A3-01, A1-02, B2-06, C2-01, D1-02, D5-05,
  D5-07, C3-08, E3-02..E3-04, D4-08, B3-06, A2-08; Randomizer: U-1 (EventDogs), U-2 (SeedPinned), U-4 (Hanging), the By World visit rule.
- New hidden keys: `[Randomizer] SeedPinned`, `EventDogs`, `Hanging`. `[Input] PadWatchThread` is now in the settings table. Removed from a new
  ini: `[Custom] Enabled`, `[Custom] Cheats`.
- `tools\audit_keys.py --gate` also fails on a key read but documented nowhere, a key documented but never read, and a key written but never read.

## New in v3.74.0

Your Content becomes Custom Content with one active pack, Voice Volume is fixed and drawn as a bar, and the depth of field
keeps its focus round the player when the camera is far away.

- **Custom Content (Options > Gameplay):** the page is now three rows. **Packs** chooses the one active pack (Off or a pack's
  name; a switch reloads at once). **Cheats** opens the active pack's cheats, each On or Off. **Back** leaves. Gone from the
  game: Your Content, Your Cheats, the per-pack On / Off rows, More Packs, Presets and Reload Now. Only the active pack loads:
  its pictures, textures, fonts and cheats.
- **Pack settings:** a pack may carry a `settings.ini` (the old preset format). Choosing the pack applies those Options
  settings; choosing another pack or Off puts your own values back first. Packs take over the job of presets.
- **Your loose files on the first start:** until a pack has been chosen once, the loose files in `custom\` keep loading as in
  v3.73.0, so a working setup is not lost. After the first choice (Off included) only the active pack loads. SH4 Content Manager
  0.7.1 offers "Make a pack from my loose files" for this.
- **Voice Volume fixed:** some voice lines ignored the row in v3.73.0 (the game sets their volume at a second place); they now
  follow it. The row is drawn as a bar like Music and SFX Volume, in steps of 10 %.
- **Focus Radius (depth of field):** with a far camera the blur is now measured from the player instead of the camera's focus
  depth alone, so the player and what is close to them stay sharp. On by default; `[ScreenEffects] DofRadius=0` turns it off.
  No Options row yet. Not used with the Shoulder camera.
- **Live preview (SH4 Texture Studio):** a texture shared by several maps now shows the painted version after the next room
  load instead of waiting for a restart.
- **New ini keys:** `[Content] Pack` (the active pack's folder name; empty = Off), `[ScreenEffects] DofRadius` (default 1),
  `DofRadiusInner` / `DofRadiusOuter` (0 = the Normal preset). `[Custom] Enabled` and `[Custom] Cheats` are no longer read.
- **Tools in the package:** SH4 Texture Studio 1.19.4 (was 1.19.2) and SH4 Content Manager 0.7.1 (was 0.5.0: packs you can
  build from your pictures, fonts, textures, cheats and settings). `SH4Refined\data\preset_keys.txt` lists the settings a pack
  may carry.

| Ini key | Default | What it does |
|---|---|---|
| `[Content] Packs` | (missing) | v3.117.0: the mods that are on, `a\|b\|c`, the first one wins; see "Several mods at once". Written together with `Pack`. |
| `[Content] Pack` | (missing) | v3.117.0: the first name of `Packs`. v3.74.0: the folder name of the active pack in `SH4Refined\custom\` (case ignored). Empty = Off. While the key is missing, the loose files load as in v3.73.0 and the first pack that was on in `load_order.txt` is active. Written by the Packs row (Options left with Yes) and by SH4 Content Manager. |
| `[ScreenEffects] DofRadius` | 1 | v3.74.0, hidden: 1 = with a far camera the depth of field is measured from the player (the Focus Radius); 0 = the depth rule alone, as v3.73.0. |
| `[ScreenEffects] DofRadiusInner` / `DofRadiusOuter` | 0 | v3.74.0, hidden: the sharp radius and the radius of the deepest blur; 0 = the Normal preset (130 / 420). |
| `[Textures] PokeRemake` | 1 | v3.74.0, hidden: 1 = a live-preview texture the game keeps loaded is made again after a room load; 0 = as v3.73.0 (it waits for a restart). |
| `[Sound] VoiceTrace` | 0 | v3.74.0, hidden diagnostic: 1 = one log line per voice clip and place where Voice Volume is applied. |
| `[Custom] Enabled`, `[Custom] Cheats` | - | No longer read from v3.74.0 (their rows are gone); left in the ini untouched. |

## New in v3.73.0

Four additions: a Voice Volume row, own pickup texts for the Pistol and the Torch, switches for your content packs, and presets.
Not yet tested in the game.

- **Voice Volume (Options > Sound).** A new row after SFX Volume, 0 to 100 %, steps of 5, default 100 %. Hold Left or Right to repeat (v3.77.0), like Music and SFX Volume. It lowers the voices
  of Henry and Eileen in play (Playable Eileen on or off); cut-scenes, music, footsteps, doors, hits, monsters and the ambience stay
  as they are. At 100 % the voices play as in v3.72.2. With Night Mode on, the voice is lowered after Night Mode. "No" at the
  Options exit puts the value back. An ini value that is not a number from 0 to 100 gives 100.
- **Pickup texts for the Pistol and the Torch.** Both now have their own pickup question ("There's a pistol here. Take it?",
  "There's a torch here. Take it?", then "You got the Pistol." / "You got the Torch."; the wording is a draft). With Weapon Limits
  on Safe their rows in Item Types and Supply Weights are no longer grey, so they can be given a share (both start at 0 %).
  Safe clears the Torch only where Refined's own safety net runs; where it does not, the Torch row stays grey with "No pickup
  message for it yet." Weapon Limits Off works as in v3.72.2.
- **Pack rows (Options > Gameplay > Your Content).** Each pack in the custom folder gets a row, On or Off, with a help line (the
  pack's description, else its version, author, file count and conflicts). Five packs are shown on the page, the rest on a
  "More Packs" page (15 in all). A folder whose name starts with `_` shows "Off (folder)" and cannot be switched. **Reload Now**
  reads the folder again without a restart. With Your Content Off the pack rows are grey. A switched row is yellow and is asked
  about at the Options exit like other changed rows; "No" switches it back. The switch writes On / Off into `custom\load_order.txt`
  (a "-Name" line = off), the same file SH4 Content Manager uses.
- **Presets (Options > Gameplay > Your Content > Presets).** Pick a preset to load its settings into `SH4Refined.ini`: what can
  change live does at once, the rest at the next start; the help line says how many. **Undo Last Preset** puts back what the last
  loaded preset changed (only one step; loading another preset replaces it). **Save as Preset** saves the current settings as
  "My preset N" in `SH4Refined\presets\` (since v3.76.0 the game puts that folder aside in `SH4Refined\logs\retired\presets\`; since v3.103.0 the folder is in use again and stays while it holds a `My Preset 1.ini` .. `My Preset 5.ini`). Presets are `.ini` files from that folder and, with Your Content On, from `custom\presets\`
  and each pack's `presets\` folder; 17 are listed, more than 7 go on a "More Presets" page. Sound device and window monitor are
  never part of a preset.

| Ini key | Default | What it does |
|---|---|---|
| `[Sound] VoiceVolume` | 100 | v3.73.0: the volume of Henry's and Eileen's voices in play, 0 to 100 %, written by the Voice Volume row in steps of 10. 100 = as v3.72.2. Since v3.94.0 also the spoken lines in play: Eileen's lines on the way, people who talk in the rooms, the diary, the whispers, the radio and the cassette. Since v3.102.0 also the cutscenes and films: speech, music and noises are one track there, so the whole track goes with Voice Volume, and Music Volume no longer lowers it. The credits and the short film with music alone stay with Music Volume; telephone calls stay as they are. |

## New in v3.72.2

The Wall Boss room's walls get their own depth for the depth of field. Not yet tested in the game.

- **Depth of field in the Wall Boss room (Building World, second visit).** The walls above the drapes still stayed sharp beside
  blurred drapes in v3.72.1: the game draws them without depth, and v3.72.1 gave all such pixels one depth for the whole room,
  which cannot stand for walls from near to far. Refined now keeps the room's no-depth part of the scene as the game draws it and
  draws it once more, depth only, before the depth of field marks the picture, so every wall pixel gets its own depth and blurs
  as far as it really is. Only pixels that had no depth at all get one (glass or gauze in front of real geometry does not), the
  game's picture is not changed, and rooms with open sky are left alone. A fault turns this off for the session (one log line)
  and v3.72.1's room depth carries on. The log says `the walls' depth fill draws` once per room (and, with verbose logging,
  `no-depth pixels N % -> M % with the walls' own depth`).
- **A room is "open air" only with real distance in view.** Since v3.71 one single sample beyond 7000 units in the room's entry
  check (576 samples) made a room "open air", and its no-depth pixels then took the strongest blur: the hard line at the top of
  the Wall Boss room's drapes, which came and went with the view the room was entered with. A room now counts as open air only
  when at least 2 % of the samples lie that far. In the logs kept from earlier versions (520 entry checks, 80 rooms) this changes
  63 checks: 40 had no pixel without depth (nothing to see), 23 are closed rooms that now get their walls' depth (the Wall Boss
  room among them); the two rooms with real distance stay open air.
- The fill also runs in a closed room whose entry view showed no pixel without depth, so walls that come into view at the next
  turn are covered too.
- **Depth of Field on other graphics cards** (v3.77.0): on graphics cards whose read back gives zeros (seen on NVIDIA under
  dgVoodoo2 Direct3D 11), the Wall Boss room (One Truth) now gets the walls' own depth again, so the high walls above the
  drapes blur with the room instead of staying sharp. Other cards and other rooms are unchanged. Hidden key `DofHoleFillUnprobed`
  (below) turns this off.

| Hidden ini key | Default | What it does |
|---|---|---|
| `[ScreenEffects] DofHoleFill` | 1 | v3.72.2: the walls' own depth. 1 = Auto (closed rooms); 2 = every probed room with pixels without depth; 0 = off (v3.72.1; the exe is not patched: needs a restart to turn on again). |
| `[ScreenEffects] DofHoleFillRef` | 64 | v3.72.2: 1 .. 255, the alpha a texel needs to give its depth (higher = soft edges left out). Read again at every Options exit. |
| `[ScreenEffects] DofHoleFillUnprobed` | 1 | v3.77.0: when the graphics card's read back cannot be trusted (some NVIDIA cards under dgVoodoo2's Direct3D 11 return zeros, so rooms are drawn without the depth check), the walls' own depth is still drawn in the Wall Boss room ("One Truth"), a room known to need it. 0 = as v3.76.0 (no walls' depth without the check). Read again at every Options exit. |
| `[ScreenEffects] DofView` | 0 | v3.72.2, a test aid: 1 = the depth of field's steps as colours over the picture (far blue -> red, near green); 2 = the pixels without depth in magenta, those the walls' depth reached in cyan (the blur is not drawn). One log line a second while on. Read again at every Options exit. |

## New in v3.72.1

A fix for v3.72.0's depth of field in the Wall Boss room. Not yet tested in the game.

- **Depth of field in the Wall Boss room (Building World, second visit).** Parts of that room's walls are drawn without depth.
  v3.71.0 blurred them as far as possible, v3.72.0 kept them sharp; both left a hard line in some camera: over the shoulder the
  real drapes round them are far and blurred (v3.72.0's sharp walls stood out), from the game's high camera the walls stayed sharp
  among blurred drapes. In a closed room these pixels now take the depth of the room's walls (the farthest real depth the room's
  probe measured, moved with the camera's distance to the player), so they blur like the drapes beside them in every camera. The
  log's room line says `no-depth pixels N %: as the room's walls (a closed room; v3.72.1), depth D at focus F`.
  `[ScreenEffects] DofHoles` = 1 Auto (0 = v3.71.0's strongest blur, 2 = always sharp as v3.72.0).

## New in v3.72.0

Custom content no longer stops the game from starting (0xc0000142), the Wall Boss fight can no longer be skipped at 60 fps and more, no hard blur line over the Wall Boss room's drapes, a start-up
that survives its own faults (error 0xc0000142), custom content with non-English names, and three Options fixes. Not yet tested in
the game.

### Fixes
- **Your content stopped the game from starting (error 0xc0000142).** In v3.70.0 to v3.71.0 any file in `SH4Refined\custom\`
  (a picture in `custom\widescreen`, a texture, a pack) made the start-up scan that writes `logs\custom_report.txt` use a loop
  count before it was set; it read past its list and faulted while Windows was still loading the game, which shows as
  0xc0000142. Fixed (with a test that runs the real scan on such files). On v3.70 / v3.71, set `[Custom] Enabled=0` or move the
  files out of `custom\` until you update.
- **Wall Boss (Building World, second visit): the fight could be skipped.** The room counts frames and, at frame 30, opens the
  exit when no enemy is in reach. At 60 fps and more frame 30 came during the entrance movie, before the heads count as enemies,
  so the exit opened at once. Refined now holds that count until the real head is killed; the exit then opens as before. A save
  made after such a skip (exit open, head alive) is repaired when you enter the room: the exit locks until the fight is won.
  Hidden `[Gameplay] WallBossGuard` = 1 (0 = off).
- **Depth of Field: the hard line over the Wall Boss room's drapes.** The wall above the drapes writes no depth, so it was blurred
  as if it were far away. In a closed room such pixels now stay sharp; rooms with open sky keep their blurred sky. Hidden
  `[ScreenEffects] DofHoles` = 1 Auto (0 = v3.71.0, 2 = always sharp).
- **Display > Frame Pacing was always grey.** The row looked at the rate in force, which is 30 in every menu; it now looks at the
  rate play will run at.
- **Options tab strip: a tab three places away faded to black.** Every click on another top page now slides like a near one.
- **Effects previews fade** in and out over 0.25 s instead of popping. Hidden `[ScreenEffects] PreviewFade` = 250 (ms; 0 = pop). v3.77.0: the leave-fade also runs with a filter on (Night Vision, Night Mono, Thermal and Spirit Vision still switch at once), and switching Preview between Off, On and Live is instant.
- **Custom content with Cyrillic or other non-English names** (pack folders, `load_order.txt`, font names, `[Textures] MenuFont`
  written by Content Manager in UTF-8) is now read correctly on every Windows language. Names of up to 64 bytes; Content Manager's
  temporary files (`*.cmtmp`, `_cmtmp_*`) are skipped.

| Hidden ini key | Default | What it does |
|---|---|---|
| `[Gameplay] WallBossGuard` | 1 | v3.72.0: holds the Wall Boss room's frame count until the real head dies; repairs a skipped fight's save. 0 = off. |
| `[ScreenEffects] DofHoles` | 1 | v3.72.1: pixels without depth in a closed room take the walls' depth (1 Auto); 0 = v3.71.0 (strongest blur); 2 = always sharp (v3.72.0). |
| `[ScreenEffects] PreviewFade` | 250 | v3.72.0: the Effects preview fade time in ms; 0 = pop. |

### Troubleshooting: the game does not start (error 0xc0000142)
The game closes at once with "The application was unable to start correctly (0xc0000142)". Try, in this order:
1. Install the **Microsoft Visual C++ 2015-2022 Redistributable (x86)** (the 32-bit one, even on 64-bit Windows). GOG's `d3d8.dll` needs it.
2. Start without Refined: rename `winmm.dll` in the game folder (for example to `winmm.dll.off`). If the game starts, Refined is involved; if not, the cause is elsewhere.
3. Start without dgVoodoo: move `d3d9.dll` and `dgVoodoo.conf` out of the game folder.
4. Check the install path: a very long path, or one with letters your Windows language cannot show, is a known trouble. Try the game in a short folder such as `C:\Games\SH4`.
5. If it still fails, send `SH4Refined\logs\winmm_start.txt` (it says how far Refined got: "attach reached", then "init done" or "init faulted ...") and `SH4Refined\logs\SH4Refined.log` if it exists. When the folder is not writable, the same file is `winmm_start.txt` in your temp folder (`%TEMP%`).
Refined now keeps going (forwarding only, no changes to the game) when its own start-up faults, and the log's first lines say where the marker is, the ANSI code page and whether the path is plain ASCII.

### Live preview diagnostic
- `Test Live Preview.cmd` reads the overlay keys the game lists in `session.ini` (`[Overlay]`) and stops, saying why, when the probe texture already holds an earlier or deferred preview.
- The log's start line now says the 1.5 ms is a step target: the first step of a frame always runs, and the measured worst step and the first-step overrun are in the session line.

## New in v3.71.0

A smoother depth-of-field fade, separate Depth of Field settings for play and cutscenes, a Live preview that no longer hitches on big
textures, a controller check in the log, and newer tools with Getting started guides. Not yet tested in the game.

### Depth of Field
- **The hard line where the blur starts is gone.** Each blur step is now drawn as 4 sub-steps through a fine 4 x 4 dither, so the
  blur fades in over the depth instead of starting on one row of pixels (seen in the Wall Boss room, Building World, second visit,
  with the Game camera). Hidden `[ScreenEffects] DofFeather` = 4 (1 = v3.70.1's hard steps, 2 .. 8). The pause preview keeps hard steps.
- **In Play and In Cutscenes** (draft words) replace the Depth of Field and Strength rows on Effects > Depth of Field:

| Row | Values (default in bold) | ini |
|---|---|---|
| In Play | **Off**, Low, Medium, High, Ultra | `[ScreenEffects] DofPlay` |
| In Cutscenes | **Off**, Low, Medium, High, Ultra | `[ScreenEffects] DofCutscene` |

  Your old setting is migrated once (Cut-scenes: In Cutscenes only, with your strength; Always: both; Off: both Off). The old
  `DepthOfField` and `DofStrength` stay in the ini and follow the new rows, so going back to v3.70.1 keeps your look.

### Live preview
- A big texture from Texture Studio is copied in row bands over several frames (the smallest mip first, the full size last), at most
  1.5 ms a frame, one texture at a time in request order. The log says how many frames each took.
- `Test Live Preview.cmd` stops early, saying so, when Texture Studio has a live preview on the probe texture.

### Controller troubleshooting
- The log (`SH4Refined.log`) now lists GOG's `dinput8.dll` (size, md5, version) and whether `goginput.ini` has a section for each
  pad (read once, the files are only read). If it says **"GOG's controller layer is not the current one: repair the install (GOG
  Galaxy > Manage installation > Verify / Repair), then Button Config > Default"**, do that.

### The tools
- **SH4 Texture Studio 1.19.1** and **SH4 Content Manager 0.3.2** (were 1.18.2 and 0.2.1), each with a **Getting started** guide
  (`GETTING_STARTED.html`) beside it. The installer installs the guides, replaces them on update and removes them on uninstall. The
  picture guides may ship without some pictures. A newer tool you already have is kept (`-ReplaceTools` forces the package's).

| Hidden ini key | Default | What it does |
|---|---|---|
| `[ScreenEffects] DofFeather` | 4 | v3.71.0: sub-steps a slice in the depth fade (a 4 x 4 dither); 1 = v3.70.1's hard steps; 2 .. 8. |
| `[ScreenEffects] FogDebug` | 0 | v3.84.0, a diagnostic: 1 draws each of the fog's depth slices in its own hue (red near .. magenta far, half alpha, Simple and Complex alike) instead of the fog colour, and writes one `fog debug:` log line a room (her view depth, planned start and top depth, slice count, depth probe, hole guard, level, density, style). Not in the menu; no effect while Fog is Off.

## New in v3.70.1

A fix release: the Room 302 hauntings and Jasper's footsteps at 60 fps and above, gentler depth of field with a far focus,
clearer Wide Screen settings, the changed-row highlight on every row, and a quicker, safer Live preview test. Not yet tested
in the game.

### Fixes
- **Room 302's hauntings at 60 fps and above** (the window, picture, phone, clock, TV, babies, fridge and the other haunting
  effects) ran faster than at 30. They now step 30 times a second at any frame rate, and the sofa's and the picture's fades
  follow (hidden `[Window] HauntRate=0` = v3.70).
- **Jasper's footsteps** in Forest World (first visit) no longer double or triple, or play while he stands, at 60 fps and above.
- **Depth of field with a far focus** (for example the Wall Boss room in Building World, second visit, with its fixed high
  camera): above a focus distance of 1500 the sharp area grows with the distance, near and far, so the room around you stays
  sharp; the blur steps are spread a little wider there. Normal third-person distances are unchanged. When the GPU budget
  sheds depth of field it now keeps every other eased step (**half steps**) instead of whole levels, so no hard band lines
  appear. Hidden `[ScreenEffects] DofDeepFocus=0` = v3.70's band rule.
- **The changed-from-default yellow** now also shows on Movies, Log Detail, Your Content, Your Cheats, Frame Pacing, Weapon
  Limits and Ghosts Appear.

### Display > Wide Screen (clearer names; the user and the Options Layout session)
| Row (was) | Values (default in bold) | ini |
|---|---|---|
| **Cutscenes** (Cut-scene View) | Original (new) / Zoom (was No Bars) / **Full Width** | `[Window] CutsceneView` = `Original` / `Zoom` / `FullWidth` |
| **Movies** | Original / Zoom / **Full Width** (was Zoom) | `[Window] Movies` = `Original` / `Zoom` / `FullWidth` |
| **Menus** (Menu Sides) | Wide Art / Black / **Full Width** (new) | `[Window] MenuSides` = `WideArt` / `Black` / `FullWidth` |
- **Original** shows the in-game cutscene's 4:3 frame in the middle with the game's own black bars, exactly as the game shows it.
- **Zoom** is the old No Bars: the game's black bars dropped, the picture filling 16:9 (side bars at 21:9 and 32:9).
- **Black Bars is gone.** An ini with the old words keeps its look where it still exists: `Vanilla` / `1` reads as Zoom, `Wide`
  / `0` (Black Bars) reads as Full Width; the ini is rewritten once with the new word.
- **Menus Full Width** enlarges the title, Options and Button Config backdrop to fill the width (top and bottom cut). Every
  other menu screen (map, memos, the save / load list, close-ups, the item box, Game Over, results, the opening pictures) keeps
  Wide Art, because enlarging it would cut its text; the log says so once per picture.
- **The new defaults apply to new installs only** (and to an ini without the key): a setting you already chose is kept.
- On a 4:3 screen all three rows are grey ("Only for wide screens."): every value looks like the game there.
- The menus now spell "cutscene" one way (Cutscene Filter; Depth of Field's value Cutscenes). The ini words do not change.

### Live preview test (`SH4Refined\Tools\Test Live Preview.cmd`)
- It shares `PokeDir\request.lock` with SH4 Texture Studio (1.19.0 and later), so the two never send to the game at the same
  time. If Texture Studio is sending, the test waits up to 5 seconds, then stops and says so.
- It starts with a plain "Testing the live preview..." line; the "close Texture Studio first" warning shows only when it
  really refuses. It picks a small texture that is on screen now (256 to 1024 pixels), says "Building the test texture...",
  and refuses a texture above 2048 pixels (stand in a lit room and run it again). The whole test takes about 15 seconds
  (v3.70.0 lost about 40 seconds checking Texture Studio's ports one by one).
- With `[Textures] PokeSwap=0` (the default), a Live preview texture of a different size waits for the next room load, and
  so does putting the original back.

### The tools
- SH4 Texture Studio 1.18.2 and SH4 Content Manager 0.2.1 as in v3.70.0. The installer no longer replaces a **newer** tool
  you already have with the package's older one: it keeps it and says so (`-ReplaceTools` forces the package's version).

| Hidden ini key | Default | What it does |
|---|---|---|
| `[Window] HauntRate` | 1 | v3.70.1, FrameMode 0: 1 = Room 302's haunting tasks step 30 times a second; 0 = v3.70 (every frame). |
| `[ScreenEffects] DofDeepFocus` | 1 | v3.70.1: 1 = the sharp area grows above a focus of 1500; 0 = v3.70's band rule at every focus. |

## New in v3.70.0

The tools join the mod: **SH4 Texture Studio** 1.18.2 and **SH4 Content Manager** 0.2.1 ship inside the package, Texture Studio's Live preview has a receiver in
the game, the three story ghosts can appear at any time, there is an even-pacing option for 60 fps and above, and a controller freeze in Room 302
is fixed. Not yet installed or tested in the game.

### The tools in the package
- **SH4 Texture Studio** is installed in `SH4Refined\Tools\Texture Studio\` and **SH4 Content Manager** in `SH4Refined\Tools\Content Manager\`. Both are
  preview builds, not yet tested with this version; Content Manager 0.2.1 is the version in this package.
- The installer and updates replace only the programs. Everything the tools keep for you (Texture Studio's `app\data\`, Content Manager's
  `data\` and settings) is never touched by an install, an update or an uninstall; an uninstall asks first and the default is No. The installer
  stops if the game, Texture Studio or Content Manager is running.
- **Live preview.** Texture Studio can show a texture you are painting in the running game. The game side is `[Textures] Poke` (default 1;
  `PokeDir` empty = `SH4Refined\Tools\Texture Studio\app\data\poke`). It starts only when `SH4Refined\Tools\Texture Studio\` exists or `PokeDir` is set,
  never touches the game's own files and refuses Playable Eileen's textures (the log says `refused:excluded`). `Poke=0` turns it all off.
- **Paint this (v3.118.0, in the editor in the game).** Two more small files in the same folder: `game_view.ini`, written by the game when you ask for it
  (room, eye, direction, the point you look at, and the numbers of the textures that are loaded), and `studio.ini`, written by Texture Studio versions that
  can read the first one. No other file is written, and nothing is sent anywhere.
- **Test the Live preview first.** With the game running (load a save) and Texture Studio **closed**, run `SH4Refined\Tools\Test Live Preview.cmd`.
  It puts a checkerboard on one texture for about ten seconds, then puts the texture back, and writes `SH4Refined\logs\live_preview_test.txt`
  (PASS or FAIL for each step; it shows your game folder path, so remove that line before you post it). Then open Texture Studio and use Live. The
  test replaces a Texture Studio overlay of that texture until Texture Studio sends again, which is why it runs first.
- **Handshake files** for the tools: `SH4Refined\logs\refined_session.ini` (the game's state, refreshed every 5 seconds, removed at a clean exit)
  and `SH4Refined\logs\custom_report.txt` (one line per file in `custom\` and per cheat: used, ignored, refused or lost to another layer). The
  tools read them; you do not need to.

### Ghosts Appear (Enemy Types > Story Ghosts)
**Story** (default) is as before: Cynthia, Jasper and Richard can be drawn only after their own death in the story, and Andrew only after the Water
Prison. **Any Time** lifts those limits for Cynthia, Jasper and Richard, so they can also appear before they die. **Andrew never** appears early
in either setting. The room plans keep their other rules. Applies at the next room load. If Cynthia cannot be allowed (Playable Eileen's patch is
missing), the row says "Any Time: Jasper and Richard before they die."

### Frame Pacing (Display)
**Off** (default) is the game's own timing. **Even** holds each picture so it stays on screen the same number of refreshes (60 fps on a 180 Hz screen:
3 each), for steadier motion when you turn; it adds about 1 ms of input lag. It works only in play (not in menus, pauses, cut-scenes or movies) above
30 fps with true frames; the row is grey otherwise. The pacing diagnostic (`[Log] PaceDiag`) counted refreshes wrongly in v3.69 and is fixed.

### Controller freeze fixed
Plugging in or switching off a controller froze Room 302 for about 383 ms. The controller list is now read on a helper thread. `[Input] PadWatchThread=0`
(hidden) goes back to the old read.

### Ini rows and history
See the Settings table (`[Window] FramePacing`, `[Randomizer] StoryGhosts`, `[Textures] Poke` / `PokeDir`, `[Input] PadWatchThread`, `[Log] PaceDiag`).
The Cheats `kind=patch` is still not available.

#### History line
- v3.70.0 (tested in game): see the History section.

## New in v3.69.1

A crash fix, and the Effects preview's stock picture is now the user's new one. Not yet installed or tested in the game.

- **Crash fixed:** with `[Textures] Pool=1` (HD replacements in video memory), changing the resolution or display mode during a
  game could free a replaced texture that the game had moved with its file (for example, the weapon models Weapon Limits Off
  loads in every room). The game then crashed the next time that model was drawn (a Paper-Cutting Knife pickup in the Subway in the
  report). SH4 Refined now follows these textures wherever the game moves them and keeps them through a reset. A texture the reset
  still releases is made again at its next draw.
- Weapon Limits Off reads each weapon file once per room (it read the Steel Pipe and Knife files twice).
- The shipped stock picture (`SH4Refined_preview_stock.dds`) is read from `SH4Refined\data\preview\`, where the package installs
  it, else from the game folder. The log says which.

#### History line
- v3.69.1 (crash fix): Pool=1 replacements kept through device resets after the game moved their files (crash 2026-12-03 01:07:04);
  weapon files read once a room; the stock picture read from `SH4Refined\preview\` first.

## New in v3.69.0

Fixes from a play test, plus two new things: **Weapon Limits** and **your own data cheats**. Two new Options folders:
**Display > Wide Screen** and **Gameplay > Your Content**. Not yet installed or tested in the game.

### The Options folders
#### History line
- v3.69.0 (Options pages): **Display > Wide Screen** holds **Cut-scene View**, the new **Movies** row and **Menu Sides**
  (Cut-scene View and Menu Sides were Display rows). Display is down to 10 rows. **Gameplay > Your Content** is now a folder: its
  first row is the **Your Content** switch (the same key as before, `[Custom] Enabled`), then the new **Your Cheats**
  Off / On (`[Custom] Cheats`, default Off), which is grey with "Needs Your Content on." while Your Content is Off. With the
  hidden `[Options] StockMoves=0` the Wide Screen folder sits on Sound (Display is full there). Back on both pages says where it goes.

#### Movies (Display > Wide Screen)
The game's movies are 640 x 480 files with black bars built into the picture (the real picture is about 1.82:1). `[Window] Movies`:
**Original** (the 4:3 frame in the middle, as v3.68 showed it), **Zoom** (the default: each movie is scaled until its own black
bars leave the screen, centred on that movie's picture, which does not sit in the middle of the frame in every file; at 16:10 and
16:9 a little of the sides is cut, at 21:9 and 32:9 the picture keeps its shape with black sides) and **Full Width** (the screen's
width, top and bottom cut, centred on the picture too). The old words Pillarbox and Fill still work in the ini. The title movie
stays 4:3 in every value. If the game's code is not the expected one, the row buzzes ("Not available in this game") and the movies
stay Original.

| Row | Values | ini |
|---|---|---|
| Movies | Original, Zoom, **Full Width** | `[Window] Movies` = `Original`, `Zoom`, `FullWidth` |
| Your Cheats (gone in v3.74.0) | - | `[Custom] Cheats` (no longer read) |

### Weapon Limits
`[Randomizer] WeaponLimits` (Gameplay > Randomizer > Item Types and Gameplay > Items > Supply Weights: one setting, a row on
both pages after One Weapon Mode). **Off** (the default since v3.79) lets every weapon be drawn and dropped (it may crash).
**Safe** is v3.68: only the weapons proven to work are placed and dropped. What Off does:

- The Pistol and the Torch get a Refined pickup script and two texts, so they can lie at plain spots and drop.
- The Steel Pipe, Knife, Stun Gun and Spade have their model files loaded at the room load when a draw needs them (a refusal
  keeps the spot's own item and says why in the log).
- The weapon spots with a story key (the bathroom's pipe in Room 302, the Pistol, the Forest Torch, Richard's Revolver, the
  Stun Gun, Spade and Knife spots, the Subway's Steel Pipe) join the Item Types pool with a copy of their record that keeps the
  key; the bathroom's weapon is reserved in Room 302. These spots only ever get a weapon (never a supply item): when no weapon
  fits, the spot keeps its own item.
- Two safety nets set a story flag when a draw made that weapon yours first: 0x5EB (the hole opens) and 0x21D (Walter's
  ambushes). They run in Safe too, whatever Supply Drops does, and read the bathroom's weapon again after every New Game and load.
  The Steel Pipe guard of the two pages is gone in Off; owned, One Weapon and Same World rules still apply.
- Every forced weapon is logged (`weapon limits: ...`). Off lifts the weapon rows' "no pickup message", "too few rooms" and pipe
  greys, not "Already yours" or One Weapon.

| Row | Values | ini |
|---|---|---|
| Weapon Limits (Item Types, Supply Weights) | Safe, **Off** | `[Randomizer] WeaponLimits` = `Safe` / `Off` |

### Your own data cheats (`cheats.ini`)
Gone since v3.115.0: a `cheats.ini` in `custom\cheats\` or in a pack is not read any more, and the page Custom Content > Cheats is gone with it.
Use the editor in the game instead (enemy health, speed and damage, doors, pickups) and save the changes as a pack; see "The editor in the game".
A `cheats.ini` does no harm where it lies: the log names it once a session. `cheats` stays a reserved folder name, never a pack.

### Fixes and effects from the play test
#### History line
- v3.69.0 (subtitles, hole scenes, fps tail): **Subtitle outline:** the first letter's outline no longer draws zero copies (the
  type-3 list in use is read as the game does). **Room 302's hole scenes:** no bars at No Bars / Full Width (Black Bars / 4:3 keep
  them; one log line per scene). **fps tail table:** the 180 fps animation timing of the ghost scenes in 6:24 and 8:24 was 6 times
  off and now matches 30 and 60 fps, and the stage 11 fly-by's fall is right at 180 too.
- v3.69.0 (render order): **Ghost Teleport:** the fade is drawn after Depth of Field (hidden `[Gameplay] GhostTeleportFadeAfterDof` 0 = v3.68's
  order), and the DoF probe waits while a fade is live. **Echo:** drawn after Death Presence, After Shock and Fade In (hidden
  `[Gameplay] EchoDrawLate` 0 = the old place; the floor fog under a shadow's feet now lies under the shadow), and Depth Fix leaves her body
  out under 50 % opacity. **Grain:** drawn after these effects, before the filter (hidden `[ScreenEffects] NoiseLate` 0 = before).
- v3.69.0 (frame rate guard): at a high rate the effect budget sheds **Depth of Field levels** (whole levels, far side only, off), then
  the **Otherworld lens** (its own step, also in a room where Depth of Field is off), before the rate guard lowers the rate, one step
  at a time, each kept only if frames get at least 3 % shorter
  (hidden `[Graphics] EffectBudgetGpu` 0 = off). The rate guard holds while Spirit Vision's key runs and for 3 seconds after a room
  change. The DoF probe reads back only its 576 samples. A pacing diagnostic logs refreshes per picture (`[Log] PaceDiag` 0 = off; one line
  a room at Log Detail 2, a line a second at 3); nothing is changed in how frames are presented.
- v3.69.0 (ambient streams): a block pair of an ambient prop stream (gameplay, not story cut-scenes or any other track) whose largest bone move is over
  40 units, scale step over 0.25 or turn over 30 degrees is held at t = 0 instead of blended, so the props do not flash once per loop at
  60+ fps. On by default; hidden `[Window] AmbientStreamBlend` 0 = every ambient pair at t = 0 (the stock 30 Hz steps). Every hold is logged
  (`ambient stream: ...`, Log Detail 2; a summary per room and stream).

#### Settings (hidden keys, ini only; not written)
| Key | Default | What |
|---|---|---|
| `[Window] CutsceneWindowBars` | Off | (v3.66.0) Off = no bars in Room 302's window story looks, and from v3.69.0 in its hole scenes too (at No Bars / Full Width); Game = the game's own bars. |
| `[Gameplay] GhostTeleportFadeAfterDof` | 1 | The teleport fade after Depth of Field; 0 = v3.68's order. |
| `[Gameplay] EchoDrawLate` | 1 | Echo bodies after the other effects; 0 = v3.68's place. |
| `[ScreenEffects] NoiseLate` | 1 | Grain after the effects; 0 = v3.68's place. |
| `[Graphics] EffectBudgetGpu` | 1 | The GPU shed ladder; 0 = the rate guard alone. |
| `[Log] PaceDiag` | 1 | The pacing diagnostic lines; 0 = off. |
| `[Window] AmbientStreamBlend` | 1 | Hold jumping ambient pairs at t = 0; 0 = hold every ambient pair. |

#### Known limits
- Everything here was built and tested natively only; the game was not run. What only the game shows is listed in `staging/v369/BUILD_NOTES_P1.md` .. `P5.md`.
- Weapon Limits Off may crash; the Torch is the likeliest cause (its hand and flame models).

## New in v3.68.0

Finer weight steps on the weight rows, your own content in `SH4Refined\custom\`, and two new Gameplay rows (Your
Content, Log Detail). Not yet installed or tested in the game.

### Finer weight steps
#### History line
- v3.68.0 (weight steps): every weight row (Gameplay > Randomizer > Item Types and Enemy Types, Gameplay > Items >
  Supply Weights: 89 rows) now moves by **0.1 % a tap** (it was 1 %). Hold Left / Right to speed up: 0.1 % steps for the
  first 2.4 s, then 1 % steps, and from 3.6 s 5 % steps; 0 % to 100 % still takes about 4 seconds, the same at 30, 60,
  120 and 180 fps. A fast hold stops on whole percents ("23.0 %", not "22.8 %"). The mouse works the same: a click on an
  arrow is a tap, holding the button on an arrow speeds up.
- v3.68.0 (grey reasons): three grey rows say why in plainer words (below).

#### What changes for you
- A tap moves the shown value by exactly 0.1 %, so the small shipped shares can be set again: the rare Supply Weights
  (Ampoule, Silver Bullets, Saint Medallion, Sword) ship at 0.1 %, the Item Types weapons at 0.2 %, the story ghosts at
  0.8 %. With 1 % taps a Right from 0 jumped straight to 1.0 %, ten times the shipped rare share; now it gives 0.1 %.
- One tap used to be 1 %; now it is 0.1 %. To move 1 %, tap ten times or hold Left / Right for about 1.3 s.
- Going back to where the row started puts every share of the list back exactly as it was: when the cursor comes to a
  row, the shares are remembered, and stepping back until the row shows its starting value restores them all (a fast hold
  passing that value stops on it once).
- Left from 0.1 % turns an entry off (0 %), Right from 0 % turns it on at 0.1 %. The last entry on still refuses ("At
  least one must stay above 0 %.").
- When only a few small entries are allowed in the place you are editing (for example Supply Weights with only the 0.1 %
  rare items allowed), a 0.1 % step cannot exist; a tap then moves to the next value the list can show (0.2 % to 2.5 %),
  as before.
- If another mod has changed the game's held-direction check (0x5542A0), the pad and keys step once a press; that press
  is 1 % (as in v3.67), the mouse arrows still step 0.1 % and repeat while held. The log says which.
- Nothing changes in `SH4Refined.ini`: the shares are written as before (percents with up to two decimals), and v3.67
  reads every value v3.68 writes, so going back to v3.67 keeps your weights.

#### Why the other three % rows keep their steps
- **Sound > Stereo Width** (10 % steps): the panning tables are whole numbers; 0.1 % of width cannot be heard; v3.67 would
  read a "50.5" in the ini as a mistake and reset it to 100 %.
- **Effects > Shadows > Darkness** (25 / 40 / 55 / 70 / 85 / 100 / 125 / 150 %): values chosen from your feedback; the darkness is
  drawn as a 1/255 step (0.39 %), so 0.1 % cannot be drawn.
- **Gameplay > Combat > Life Steal** (Off / 5 % / 10 %): 0.1 % of the damage you deal is a few hundredths of a health
  point. Finer Life Steal would be a new choice list, not a smaller step.

#### Grey reasons reworded
Plainer words for three grey reasons:

| Grey row | v3.67.0 | v3.68.0 |
|---|---|---|
| Pistol, Torch (Supply Weights and Item Types) | "No pickup text for it yet." | "No pickup message for it yet." |
| Steel Pipe, Cutter Knife, Stun Gun, Spade (Item Types) | "Its model loads in few rooms." | "Its model is in too few rooms." |
| Steel Pipe before Room 302's bathroom pipe (Supply Weights and Item Types) | "Not before Room 302's pipe." | "Not before the bathroom pipe." |

#### Known limits
- Not yet tested in the game: the feel of the hold at 30 / 60 / 120 / 180 fps and with the mouse is the game's to show.
- With a tiny entry on (under 0.05 %, shown as 0.1 %), the list takes that 0.1 % from its largest share, so the largest
  row can show 0.1 to 0.3 % less than a whole percent after a fast hold (as in v3.65 to v3.67).

### Your own content
#### History line
- v3.68.0 (your own content): pictures and fonts you add in `SH4Refined\custom\` always win over SH4 Refined's own files
  and the game's, and updates never touch them. Loose files there are the top layer; every other folder is a pack
  (`load_order.txt` sets which pack wins, a folder starting with `_` is off, `pack.txt` names it in the log). Wide Art
  files there may keep the game's picture in the middle (sides only, 1x), leave the middle transparent (the game's picture
  is put in: share without the game's own pixels) or paint a new middle (your picture replaces the game's at every
  shape, 4:3 too). 2x files (2732 x 1024) for sharper pictures; a 2x file always replaces the whole picture, middle
  included. `custom\textures\` replaces any game texture (also with
  `[Textures] Pack=0`), with the game's stock wide sides kept under a replaced memo. `custom\fonts\` sheets come before
  SH4 Refined's. Leaving Options reads the folder again (an edited memo shows when you open it again). The hidden
  `[Custom] Dump=1` writes each picture you open, a paint template and SH4 Refined's wide picture into
  `SH4Refined\logs\custom_dump\`. A bad file is skipped (the log says why) and the next one down is used. The how-to:
  "Adding your own content" below and `SH4Refined\data\custom_example\README.txt`.

#### The installer
- `SH4Refined\custom\` and `SH4Refined\logs\` (with `custom_dump\`, `widescreen_dump\` and `diag\`, and the same three folders at their old place in `SH4Refined\`) are protected: no package row may name them.
  Install and update make an empty `custom\` and say what is in it; uninstall asks about your own content, the dumps and
  `diag\` (default No) and never follows a junction there. The how-to ships as `SH4Refined\custom_example\` (text only).
- No new game-exe byte.

#### Settings (`[Custom] Enabled` is the row Gameplay > Your Content: "Two new Gameplay rows" below; the others hidden, ini only)
| Key | Default | What |
|---|---|---|
| `[Custom] Enabled` | 1 | Options: Gameplay > Your Content. 0 = no file of `SH4Refined\custom\` is read, and the dump stops too. The row switches at once; an edit of the file is read again at every Options exit. |
| `[Custom] Dump` | 0 | 1 = (with Your Content On) each full-screen picture you open is written once a start to `SH4Refined\logs\custom_dump\` (original, template, SH4 Refined's wide picture, `index.tsv`). |
| `[Custom] MaxMB` | 256 | Custom textures alive at once (MB, 16 .. 1024): Wide Art pictures and bank textures made from `custom\` while the game holds them (a texture the game releases leaves the count; an Options exit does not reset it). Past it the next layer (SH4 Refined's or the game's picture) is used this time (logged) and the file is tried again at its next load. |
| `[Custom] StockSidesUnder` | 1 | 0 = black sides beside a picture replaced through `textures\` (1 = SH4 Refined's wide sides under it). |
| `[Custom] Folder` | `SH4Refined\custom` | Another folder (relative to the game folder, or a full path). |

#### Known limits
- Not yet tested in the game. What only the game can show: a memo replaced at 4:3 / 16:9 / 21:9, a pack order
  conflict, the re-read at the Options exit, the dump.
- An own-centre picture replaces the game's 4:3 picture the next time the game loads that picture (a memo: when it is
  opened again). If `custom\` held no texture or Wide Art file at the start, or Your Content was Off at the start, the
  texture hooks are not in place: the 4:3 part and `custom\textures\` need one restart (the log says which); custom Wide
  Art at wide shapes works at once. With Your Content Off and `[Textures] Pack=0` the hooks hash nothing (no cost per
  texture).
- A file refused for itself (its header, size, format or shape) is skipped until you change the file. A refusal
  for the moment (past `[Custom] MaxMB`, out of memory, the texture could not be made, the file could not be read) only
  skips it this time: it is tried again at the picture's or texture's next load. A Wide Art file refused for its wide
  picture can still give the 4:3 picture, and the other way round.
- Windows' 260-character path limit: a custom folder, pack or file whose full path is longer than 260 characters is
  skipped (the log says "custom: <name>: the path is longer than Windows' 260 characters: skipped", once per name) and
  the rest still loads. Use a shorter pack or file name (or a shorter `[Custom] Folder`). Long-path names are not read.
- `[Custom] MaxMB` counts every custom texture alive. If SH4 Refined cannot get memory to keep track of one more, no more
  custom bank textures are made until it can (logged; the stock art shows), so the cap holds. The Route C table (the stock
  sides under a replaced picture) holds 1024 live replaced textures; past that the oldest lose their sides (logged once).
- Textures already in a room stay until the game loads them again (a room entered again). Custom textures are always
  handled by SH4 Refined's texture manager (`[Textures] Pool=1` only applies to the `[Textures] Folder`).
- The title / Options / Load Game backdrops with a picture replaced through `textures\` get black sides (SH4 Refined's
  wide sides under them are built for sprites only: memos, letters, the map, Game Over ...).
- Wide Art files must be uncompressed 32-bit with alpha (DXT is not taken for Wide Art); `pack.tsv` (another centre
  position) is not read yet: the middle is always at (width - original) / 2. A `names.tsv` of names for pictures
  without stock Wide Art is not shipped: those are named by key only.
- The `[Textures] Folder` (HD pack) is still listed once at the first texture load; only `custom\` is read again at the
  Options exit.
- A Load Game also re-reads `custom\` (the same game call as the Options exit).

### Two new Gameplay rows
#### History line
- v3.68.0 (two Gameplay rows): Gameplay gets two rows after Blood Colour, before About, **Your Content** Off / **On** (`[Custom] Enabled`: your own pictures, textures and fonts in `SH4Refined\custom\`
  on or off) and **Log Detail** Normal / **Detailed** / Every Step / Deep (`[Log] Level` 1 .. 4, a hidden key until now:
  how much the log records, for bug reports). Both switch at once. Gameplay now holds 11 rows, the most a page holds.

#### The rows
| Row | Values (default bold) | Line of each value | ini |
|---|---|---|---|
| Your Content | Off / **On** | "Off: only Refined's and the game's files." / "On: your files win over Refined's and the game's." | `[Custom] Enabled` 0 / 1 |
| Log Detail | Normal / **Detailed** / Every Step / Deep | "Normal: the main events only." / "Detailed: more on what each feature does." / "Every Step: each decision; a much larger log." / "Deep: also samples each second; for bug hunts." | `[Log] Level` 1 / 2 / 3 / 4 |

#### What happens when you switch
- **Your Content Off**: from that moment no file of `SH4Refined\custom\` is used for anything new; at the next frame the
  folder's list is emptied, custom Wide Art pictures go back to SH4 Refined's (or the game's) and the menu font is read
  again from SH4 Refined's fonts. Textures the game already made from `custom\textures\` (or an own-centre memo at 4:3)
  stay until the game loads them again: open the memo again, or enter the room again.
- **Your Content On**: `custom\` is read again at the next frame; Wide Art and the font use it at once, textures from the
  game's next load of them. If `custom\` held no texture or Wide Art file when the game started, or Your Content was Off
  when the game started, the texture hooks are not in place: custom textures and own-centre pictures at 4:3 need one
  restart (the log says which).
- **Log Detail**: the new level holds from the next log line (Every Step and Deep: the 128 MB cap, every rate limit x10,
  the Randomizer's per-draw lines; Deep also the per-second samples). The log says `log: level N (...; was M; Options,
  live)`. `[Log] Keep` (how many sessions' logs are kept, default 8) stays an ini key, not a row.
- Both are written to `SH4Refined.ini` at once, and "No" when you leave Options puts both back. A new `SH4Refined.ini`
  lists `[Custom] Enabled` and `[Log] Level` with their comments. If the file cannot be written, the row's value holds
  until the game closes (the log says so).

#### Known limits
- Not tested in the game: the two rows drawn, a switch while a custom memo or the Options backdrop shows (a frame or two
  of black sides while its art is read again), the menu font read again after a switch.

## New in v3.67.0

More weapons can be given a chance in Supply Weights and Item Types. Not yet installed or tested in the game.

### Weapons in Supply Weights and Item Types
#### History line
- v3.67.0 (weapons): Richard's Revolver, the Rusty Axe, the Pickaxe of Despair and the Chainsaw now drop when you give
  them a share in Gameplay > Items > Supply Weights, and the item randomizer (Item Types) now also puts them at ordinary
  item spots, not only at a weapon's own spot. The Spade drops too, in the few rooms that load its model. The pickup says
  what the game says at that weapon's own spot (the Revolver: "This is the gun Richard was using...") and gives the
  weapon. The game had no pickup message for these five outside their own spots (it would have offered a Holy Candle),
  so their rows were grey; SH4 Refined now answers the game's pickup-message lookup (0x4F4790) for these five weapons only,
  with the game's own messages for them; every other item is the game's. Checked against the stock exe at every start:
  if anything differs, nothing changes and the rows stay grey (the log says so).
- v3.67.0 (Steel Pipe): a Steel Pipe never drops before you have taken the pipe in Room 302's bathroom (it would hide
  that pipe and the hole would never open). Its Supply Weights row says so while it applies.
- v3.67.0 (grey reasons): the grey rows say why in plainer words: "No pickup text for it yet." (Pistol, Torch), "Its model
  loads in few rooms." (Item Types: Steel Pipe, Cutter Knife, Stun Gun, Spade), "Its model isn't loaded here." (Supply
  Weights, a weapon whose model this room does not load), "Not before Room 302's pipe." (the Steel Pipe), "Not found in
  this world." (Same World), "No pickup script for it." (a weapon the game has no pickup message for).

#### Settings rows (no new key; the existing rows now work for these weapons)
| Weapon | Supply Weights (`[SupplyWeights]`) | Item Types (`[RandomizerItems]`) |
|---|---|---|
| Richard's Revolver (`Revolver`) | v3.66: grey "Never drops." -> drops | v3.66: weapon spots only -> any item spot |
| Rusty Axe (`Axe`) | v3.66: grey "Never drops." -> drops | v3.66: weapon spots only -> any item spot |
| Pickaxe of Despair (`Pickaxe`) | v3.66: grey "Never drops." -> drops | v3.66: weapon spots only -> any item spot |
| Chainsaw (`Chainsaw`) | v3.66: grey "Never drops." -> drops | v3.66: weapon spots only -> any item spot |
| Spade (`Spade`) | v3.66: grey "Never drops." -> drops where its model is loaded | still grey: "Its model loads in few rooms." |
| Steel Pipe (`SteelPipe`) | drops where its model is loaded, now only after Room 302's bathroom pipe | still grey: "Its model loads in few rooms." |
| Cutter Knife, Stun Gun | unchanged (drop where their model is loaded) | still grey: "Its model loads in few rooms." |
| Pistol, Torch | still grey: "No pickup text for it yet." | still grey: "No pickup text for it yet." |

The shipped shares are unchanged (each of these weapons 0 % in Supply Weights; the Revolver, Rusty Axe, Pickaxe and
Chainsaw 0.2 % in Item Types as before). In Supply Weights nothing changes until you raise a share; in Item Types those
four can now also land at an ordinary item spot at their small share (with Items on), not only at a weapon spot, so an
early Chainsaw or Revolver is a little more likely than in v3.66. Set a share to 0 % to keep one out. A weapon you already own is never
placed or dropped; One Weapon games with One Weapon Mode Off keep every weapon out; in All Weapons games the Subway's
weapon row and Room 302's refills stay the game's.

#### Known limits
- The Pistol and the Torch stay grey in both lists: the game has no pickup text for them outside their story spots. A
  later version will add SH4 Refined's own.
- The Spade, Steel Pipe, Cutter Knife and Stun Gun are not placed by Item Types yet: their models are loaded only in a few
  rooms (a pickup without its model would crash). Whether the randomizer can know that early enough is still to be checked.
- Taking a random copy of a weapon first hides that weapon's own spot later (the game hides a pickup of a weapon you own),
  as before for the other weapons. For Richard's Revolver this includes his revolver in the second visits; nothing else in
  the game depends on it.
- The Revolver's pickup text is the game's own ("This is the gun Richard was using...") wherever it lies, also before
  you meet Richard.
- If another mod changes the game's pickup-message lookup, the five stay as in v3.66 (grey in Supply Weights, weapon spots
  only in Item Types) and the log says why.
- Not yet tested in the game.

## New in v3.66.0

Companions at 60+ fps, Cut-scene View Full Width, the Map's prompts and Scrap Book shortcut, one `SH4Refined\` folder,
About and new-user defaults. Not yet tested in the game.

### Companions at 60+ fps
#### History line
- v3.66.0 (companions): at 60 / 120 / 180 fps you no longer clip through companion Eileen, and she can be pushed again. Her shove (she
  stumbles away with a cry when you run into her) started only when you moved more than 15 units in one frame: a run is
  22 units a frame at 30 but 11 / 5.5 / 3.7 at 60 / 120 / 180, so a run never shoved her and you stood inside her. The
  test is now 15 x 30 / N (0x448221), and her knock-down speed ramps (0x4482E4 / 0x448378 / 0x4483ED / 0x4484C8) and
  Cynthia's back-off ramp (0x4ECB42) add their per-frame change x 30 / N, so the slide is as long as at 30 (hidden
  [Window] CompanionShoveRate). With CompanionGate=1 a companion's 30 Hz push-apart is now spread over the frames until her
  next one instead of being cut to 30 / N of itself (0x4499F4 / 0x4ECFE6; hidden [Window] CompanionPushCarry): you no longer
  walk through her there either. At 30 everything is the game's own behavior bit for bit.

#### Settings (all hidden, ini only; read directly, never written)
| Section | Key | Values | Default | What |
|---|---|---|---|---|
| Window | CompanionShoveRate | 0 / 1 | 1 | 1 = Eileen can be shoved at 60 / 120 / 180 fps as at 30 (a run no longer passes through her; the companions' knock-down and back-off slides are as long as at 30); 0 = v3.65's behavior (a run at 60+ never shoves her) |
| Window | CompanionPushCarry | 0 / 1 | 1 | 1 = with CompanionGate=1, a companion's push on the player is spread over the frames, so you cannot walk through her; 0 = v3.65's behavior (the player's per-frame limit keeps only 30 / N of it). No effect with CompanionGate=0 or at 30 |

#### Known limits
- Playable Eileen on (the player is Eileen): the companion still passes through the player at any frame rate.
  Playable Eileen's own body is read as a monster by the companion's contact check; the next Playable Eileen version
  will fix it.
- When she is busy (an idle variant, a talk, an attack, a flinch), her back is to a wall, or in stage 7 room 12, the game
  never shoves her: she only drifts away and holds you at her edge, as at 30.
- During the first second of a run the per-frame sample can cross the threshold up to 1/30 s earlier or later than at
  30; a steady run and a walk decide exactly as at 30.
- Monsters with EntityGate=1 push the player the same 30 Hz way (0x46C2F0 -> 0x5307B0); not carried in this version.

### Cut-scenes
#### History line

- v3.66.0 (cut-scenes): Display > Cut-scene View gains **Full Width** (ini `FullWidth`): the cut-scene fills the screen's
  width at every shape and the top and bottom are cut instead; no black sides (the numbers are in Known limits). Room
  302's four story looks out of the window no longer draw the black bars
  at a wide shape (No Bars / Full Width; Black Bars and 4:3 keep them). The first chained-door peephole scene (d_050) and
  the first look through the hole (d_055) are framed like every other cut-scene (no bars, the 4:3 width) before their
  mask views. The three memory flashes (scenes 22 / 23 / 24) cover the cut-scene picture instead of a 4:3 box (with
  Black Bars they fill the width under the bars).

#### Settings rows

| Page | Row | Values | Ini key, values, default |
|---|---|---|---|
| Display | Cut-scene View | No Bars / Black Bars / **Full Width** (new) | `[Window] CutsceneView` = `Vanilla` (No Bars, default) / `Wide` (Black Bars) / `FullWidth` (new); `1` / `0` read too; the old word `Fill` still means No Bars |

Hidden keys (not in the written ini):

| Key | Values (default first) | What |
|---|---|---|
| `[Window] CutsceneWindowBars` | `Off` / `Game` | Room 302's window story looks: no bars at a wide shape (Off) or the game's bars |
| `[Window] CutscenePeepLeadIn` | `1` / `0` | d_050 / d_055 framed as story cut-scenes (1) or as views (0: Hor+ with bars, v3.65) |
| `[Window] CutsceneFlash` | `Zoom` / `Off` | the memory flashes at the picture's own scale (Zoom) or the 4:3 box (Off, v3.65) |

#### Known limits

- Full Width at 21:9 / 32:9 cuts the top and bottom of every shot (32:9 about half the vanilla picture's height): heads,
  hands or falling objects near the frame's edge can leave the screen. No Bars stays the default.
- Films (FMV) stay 4:3 with black sides in every Cut-scene View.
- A window story look without bars shows the rows the bars hid (the free look-out shows them too).
- d_050 / d_055 still run at the views' frame rate rule and Depth of Field / Death Presence / Spirit Vision still treat
  them as views (they read the game's peeping flag); only their framing changed.
- Without Menus43 (`[Window] Menus43=0`) the memory flashes keep the stretched full-screen look they always had there.

### Water Prison, Quick Save / Load, Bloom, Wide Art
#### History line
- v3.66.0 (Water Prison, Quick Save, Bloom, Wide Art): Water Prison peepholes keep their round soft hole in wide shapes
  (black only beyond the mask, no hard 4:3 box); Quick Save / Quick Load are no longer refused after any Yes / No message
  (the Water Prison peep, a door question); Bloom no longer whitens bright skies (the Water Prison walkway): only what is
  brighter than the sky glows; Wide Art reads DXT originals (the map, Scrap Book tray, key / code pads, the dark code-pad
  memo once their art is in the pack), shows the scene beside see-through pages (cordmz, rinjin) instead of black, keeps
  the title / Options / Load Game art loaded (no black flash when Options reopens), and has a hidden census dump
  (WideArtDump).

#### Settings (all hidden; none in the Options menu)
| ini key | values | default | what |
|---|---|---|---|
| `[Window] PrisonPeepRound` | 1 / 0 | 1 | 0 = v3.65's 4:3 black sides beside the Water Prison peep mask |
| `[ScreenEffects] BloomSkyGuard` | 1 / 0 | 1 | 0 = v3.65's bloom over bright skies, and over pale fog as in v3.85 |
| `[Window] WideArtDump` | 0 / 1 | 0 | 1 = write every full-screen picture drawn without Wide Art once per key to `SH4Refined\logs\widescreen_dump\` (`<key>.dds` + `dump.tsv`) |

#### Known limits
- The bloom sky guard reads the fog color: rooms with bright fog (the Forest, an open roof, a white flash) glow less
  too (by design; one log line per room). A sky drawn as a bright textured model brighter than its fog is not guarded.
- Wide Art shows the scene beside see-through pages only for the two pages with the art keys `cordmz` and `rinjin`
  (the keys are the picture names in `SH4Refined\data\widescreen\`); any other art keeps black under it.
- The 3 umbilical-cord flashes are not drawn with Wide Art (they zoom with the scene: the cut-scenes item).
- The census dump needs MenuSides=WideArt, MenuPillars=1 and a wide shape (it hooks the Wide Art paths).

### Input and the Map
#### History line

- v3.66.0 (Button Config): Button Config's changes work at once while you edit (keys and pad buttons).
- v3.66.0 (menu guard): the menus can no longer be locked out: Up, Down, Left, Right, Enter and Cancel always keep a pad
  button and a key (a button you bind elsewhere stays shared with them). A hand-edited input.ini with a menu action left
  blank is repaired in memory; Button Config shows the repair in yellow and Exit saves it. In menus, A / B, the D-pad,
  the left stick, LB / RB, Return, Escape, the arrows and Q / E always confirm, go back, move and turn pages, unless you
  bound that control to something the screen also uses.
- v3.66.0 (the Map): the Map shows the console's prompts with your pad's buttons ("[A] Zoom in/out", "[Y] To Scrap
  Book"), and the Scrap Book button on the Map opens the Scrap Book; the Map button there goes back ("[RS Click] To
  Map"; RS Click is a click of the right stick). New row Controls > Map Shortcut.

#### Settings rows

| Page | Row | Values (default) | Ini key |
|---|---|---|---|
| Controls | Map Shortcut | Off / **On** | `[Input] MapShortcut` (1 / 0; also On / Off) |

Hidden (no Options row, listed in the ini with a comment):

| Ini key | Default | Meaning |
|---|---|---|
| `[Input] LiveBindings` | 1 | 0 = Button Config applies only when you leave it (the game's own). |
| `[Input] MenuGuard` | 1 | 0 = no guard: menu rows may lose every button, no repair, no forced menu controls. |

`[Input] PadGlyphs` (existing) now also picks glyphs or words for the Map's prompts.

#### Known limits

- The forced menu controls work whenever SH4 Refined's input hook is on (it is, whether Analog Movement is On or Off).
  Without it Button Config is still live and guarded.
- A control bound to an action the current screen reads is not forced (no double trigger): in the pause screens every
  action counts, so there A / B do exactly what you bound them to.
- With Default Control type 2 or 3 the menus' "back" is Item or Action, which the guard does not lock.
- The Map's prompts are English (as Button Config's names). Without a glyph (PadGlyphs=0, a pad GOG does not remap, no
  pad, or a button without a glyph) the zoom line is the game's own and the others are words.
- A Map / Scrap Book button shared with a button that closes the screen first (Cancel, or each other) hides its line;
  closing wins, as in the game.

### Files, log levels, About, new-user defaults
#### History line

- v3.66.0 (files): SH4 Refined keeps its own files in one folder, `SH4Refined\` in the game folder: `SH4Refined.ini`,
  `SH4Refined.log`, `logs\`, `preview\` (your F7 pictures), `fonts\`, `dgVoodoo\` (was `dgVoodoo_variants\`),
  `widescreen\`, `widescreen_dump\` and `diag\`. The first start moves your logs, the mute marker and your F7 pictures
  there (never over a file of the same name, never deleting anything) and COPIES `SH4Refined.ini` (checked byte for
  byte); the old ini stays in the game folder for older versions but is no longer read. If `SH4Refined\` cannot be
  written, everything stays in the game folder as before and the log says why.
- v3.66.0 (About): Gameplay > About shows the version and thanks the QA testers Perfect End Strange, Lexzeyfer, Prime
  and EliParker28.
- v3.66.0 (log level, defaults): `[Log] Level=3` now logs every decision (Level 4 = the old per-second samples). A new
  install starts with Analog Movement On, the Curse Meter On and the EB Garamond menu font (existing settings never
  change).

#### Where your files are

See "Where your files are (v3.66.0)" above (the table).

#### Settings rows

| Page | Row | Values | Default | Ini key |
|---|---|---|---|---|
| Gameplay (last before Exit) | About | (none: the version and the QA testers) | | (none) |
| Controls | Analog Movement | Off / On | **On for a new install** (Off before) | `[Input] OmniMove` |
| Interface | Curse Meter | Off / On | **On for a new install** (Off before) | `[Gameplay] CurseMeter` (On = Companion) |
| Interface | Menu Font | Stock / EB Garamond / Cormorant / Crimson / Custom | **EB Garamond for a new install** (Stock before) | `[Textures] MenuFont` |

An existing `SH4Refined.ini` keeps every value; a key missing from it is added with the OLD default.

Hidden: `[Log] Level` 1 normal, 2 verbose (default), **3 trace = every decision** (the verbose cap 128 MB instead of
32 MB, every kind of log line allowed ten times as often, the Randomizer's per-draw lines), **4 deep** = Level 3 + the per-second samples
(frame / perf / echo / omni / latch, No Clip's Fly per tick; what Level 3 was up to v3.65). For a long test playthrough:
`[Log] Level=3`, `Keep=99`. `[ScreenEffects] PreviewImage`: a bare name is looked up in `SH4Refined\preview\` (then the
game folder); a path with a folder is relative to the game folder as before.

#### Credits

Thanks to our QA testers Perfect End Strange, Lexzeyfer, Prime and EliParker28. The log's third line names them too
("credits: ..."), and Gameplay > About shows their names in the game.

#### Known limits

- The first start's moves need `SH4Refined\` writable (a real write is tried at every start). In a read-only game folder
  (Program Files without administrator rights, Controlled Folder Access) everything stays in the game folder.
- If `SH4Refined\SH4Refined.ini` is broken AND cannot be renamed (a read-only folder), Refined reads the game folder's ini
  while Playable Eileen reads the broken one: the log says so (ANOMALY "files: compatibility"); repair or remove it.
- The old session logs moved into `SH4Refined\logs\moved-from-root\` are kept for good (delete them by hand if wanted).
- `[Log] Level=4` writes about 5 to 11 MB an hour (Fly cheat: much more); Level 3 about 1 to 2 MB an hour.

## New in v3.65.0 (the Randomizer round: Item Types, Enemy Types and Supply Weights, Reroll as a second layer, Roll Now and a seed per New Game, One Weapon Mode, Unbreakable, Discard Broken)

Not yet installed or tested in game.

### Randomizer settings, weight storage, Roll Now and the New Game seed

#### What changed

- Randomizer settings: Items is Off / Same World / All Worlds (v3.64's Shuffle reads as Same World, Random as All
  Worlds, rewritten once; default Same World); Room 302 Items became Include Room Off / On (v3.64's Room302 read once:
  Shuffle / Random -> On); Special Items is retired (Candles, Medallions and Swords are Item Types weights; the old key is
  read once and removed); Reroll gains Off (one draw per seed, with your weights exactly; By Room stays the default; By World / By
  Room now also redraw the type weights around yours, 0 % stays 0 %); One Weapon Mode (`OneWeaponWeapons`, Off: a One
  Weapon game keeps weapons out of the item draw and the drops); Roll Now (a new seed at once) and a fresh seed at every
  New Game (never at a load); the seed line reads "Seed n, new each New Game". The weights of Item Types, Enemy Types
  and Supply Weights are kept in `[RandomizerItems]`, `[RandomizerEnemies]`, `[SupplyWeights]` (one key per entry, the
  share in percent; any other numbers are read as ratios), written once when an edit settles. (The Roll Weights rows of v3.65 to v3.77.0 were removed in v3.77.1: a
  careful set of shares could be lost by one press.)

#### Settings rows

| Row (page) | Ini key | Values | Default |
|---|---|---|---|
| Items (Gameplay > Randomizer) | `[Randomizer] Items` | Off, Same World, All Worlds (also World, All, 0 / 1 / 2; v3.64's Shuffle / Random rewritten once) | Same World |
| Include Room (Gameplay > Randomizer) | `[Randomizer] IncludeRoom` | Off, On (also 0 / 1, No / Yes). Greys and acts Off with Items Off | On |
| Reroll (Gameplay > Randomizer) | `[Randomizer] Reroll` | Off, By World, By Room | By Room |
| Roll Now (Gameplay > Randomizer) | `[Randomizer] Seed` (written) | action: a new seed now | - |
| One Weapon Mode (Chances; v3.106.0) | `[Randomizer] OneWeaponWeapons` | Off, On (also 0 / 1, No / Yes) | Off |
| Weapon Limits (Chances; v3.106.0; v3.69; default Off since v3.79) | `[Randomizer] WeaponLimits` | Safe, Off | Off |
| the weight rows | `[RandomizerItems]` (39 keys: Drink .. Torch; since v3.105.0 also Eileen's EileensBag .. Chain), `[RandomizerEnemies]` (21: Hummer .. Walter), `[SupplyWeights]` (the same 39) | a share in percent, two decimals; any non-negative numbers are ratios (scaled to 100); missing key = its default; all 0 = the defaults | see DESIGN.md section 2 |
| Unbreakable (Gameplay > Combat) | `[Gameplay] Unbreakable` | Off, On | Off |
| Discard Broken (Gameplay > Items) | `[Gameplay] DiscardBroken` | Off, On | On |

Removed keys (read once, then removed from the file): `[Randomizer] Specials` and v3.55's `KeepSpecials`, `[Randomizer]
Room302` (into IncludeRoom). Pre-release weight keys (only if a hand-made section has them): `Mush` (= Whitestool),
`Victims` (split equally over the six victims), `SnifferDog` / `TwinVictim` / `GumHead` without their `2` key (split half
/ half): split exactly and written back once.

Hidden keys (not written by Refined): `[Randomizer] RerollSpread=3` (1 to 100: how far By World / By Room move the
weights; 1 = not at all), `WeaponSpotShare=50` (0 to 100: how often a weapon spot keeps a weapon), `Trace=0` (1: a log
line per draw), `NewGameSeed=1` (0: a New Game keeps the seed in the file, for a shared seed; this also switches the per-save seeds off), `SaveSeed=1` (0: saves keep no seed), `WheelchairSubway=0` (1: the Wheelchair may be drawn in Subway rooms 0 / 1); `[SupplyWeights]
ClassTilt=1` (0: one draw over the whole list instead of v3.64's classes; kept when the menu writes the section).

#### Known limits

- The weight sections are written by the menu as a whole (WritePrivateProfileSectionA): a line in them with a key that
  is no entry is not kept, except `ClassTilt` (logged at the read); a comment line of Refined's own heads each section.
- A New Game's seed is rolled at the game's first room load; with `NewGameSeed=0` the file's seed stays.
- The game mode (One Weapon) is read only in a game; at the title the weapon rows never grey for it.
- An edit is written about half a second after it settles; Options closing writes it at once. An edit of the last half
  second before the game is closed from inside Options (Alt+F4) can be lost.

### Supply Weights

#### What changed

- **Supply Weights** (Gameplay > Items > Supply Weights): your shares now choose what Supply Drops gives, weapons included;
  how often something drops is unchanged. Stronger foes still lean to the rarer groups. A weapon drops only if it is not
  yours yet, can be picked up as itself, and is loaded in that world; never in One Weapon games unless One Weapon Mode is On.
  A lying weapon drop disappears once you own that weapon. Left at the defaults, drops are exactly v3.64's. A Randomizer
  story ghost (Cynthia, Jasper, Andrew, Richard as a random enemy) drops like a victim's ghost, not like the story one.

#### Settings rows

| Ini key | Values | Default | Notes |
|---|---|---|---|
| `[SupplyWeights]` Drink .. Torch (34) | a share in percent each (ratios allowed) | v3.85.0: Nutrition Drink, Pistol Bullets 9.18 % each; Ampoule 24.69; Holy Candle 23.49; Medical Kit, Revolver Bullets 6.79 each; Silver Bullets, Saint Medallion, Sword of Obedience 4.96 each; every weapon 0.20 % (25 weapons = 5.00 % of the shares; the weapons that can drop are about 5 % of the drops made while none is owned); 100 % in all; the first start of v3.85.0 resets the list once (see Details for v3.85.0). v3.84: Drink, Pistol Bullets 35.34 % each; Kit 3.6; Candle, Revolver Bullets 2.4; Ampoule, Pickaxe 0.2; Silver Bullets, Medallion, Sword 0.1; each Common weapon 0.94, Uncommon weapon 0.8, Rare weapon 0.6 (weapons 20.42 %: about 5 % of kills on a weak enemy at x1); a list equal to v3.84's, v3.79's or v3.64's defaults reads as v3.85's (the file is not changed; v3.85.0: a share only sets the split inside its rarity, and a hand-set list is no longer renormalised). v3.79: Drink, Pistol, Revolver Bullets 12.96 % each; Kit 1.14; Candle 0.57; Ampoule, Silver Bullets, Medallion, Sword 0.04; each weapon that is not a golf club 4.17 % of a monster's drops (0.50 % of kills on a 12 % row), each golf club 0.42 % (0.05 % of kills) (weapons 59.25 %); v3.64's mix was 31.81 / 2.78 / 1.39 / 0.10 with no weapon | Stored and written by the menu. Never rerolled. |
| `[SupplyWeights] ClassTilt` (hidden) | 1 / 0 | 1 | 1 = the group by the foe's class first, then the item; 0 = one draw over the whole list for every foe. |
| `[DropTable]` Hummer .. Walter (21) and WallMan, WallMan2, WallMan3, Wheelchair2, Patient (5) | three numbers, `common, uncommon, rare`, or (v3.80.0) five, `common, uncommon, rare, legendary, mythic`, each 0 to 100 (a percent, up to three decimals; `,` or `;` between them) | the table of v3.84.0 (unchanged in v3.85.0), five numbers a row, 25 % of kills at x1 for every enemy but Whitestool: Hummer, Sniffer Dog, Tremer, Wheelchair, Wall Man `21.25, 3, 0.6, 0.1, 0.05`; Twin Victim, Gum Head, tough Wall Man `17.575, 6, 1.2, 0.15, 0.075`; the six Victims and the Patient `15.025, 8, 1.6, 0.25, 0.125`; Cynthia, Jasper, Andrew, Richard `10.5, 8, 5, 1, 0.5`; Walter `11, 8, 3.5, 1.5, 1`; Whitestool `0, 0, 0, 0, 0` (v3.83.0: `23.854, 1.042, 0.104` and so on, and v3.82.1 and before 12 % in all: `11.45, 0.5, 0.05`) | One row per enemy: its chance per kill (or full ghost down) of a common, an uncommon and a rare item on Drop Rate x1 (x0.25, x0.5 and x2 scale them). v3.83.0 and v3.84.0: a row still equal to its own enemy's old default (v3.82.1 and before, or v3.83.0's) is read as the new default; every other row is kept exactly. Supply Weights choose the item inside the group as before. A row that adds up to more than 100 is scaled down to 100 (said once in the log); a row that is not three or five numbers keeps its default; v3.85.0: a three-number line keeps its three numbers and reads Legendary and Mythic at that enemy's default (as far as the row stays within 100 %), nothing is rewritten, a five-number line with 0, 0 stays 0, 0; the first start of v3.85.0 resets every `[DropTable]` row to five default numbers (once, old file kept); the built-in presets always carry five (said once). (Before v3.85.0: a three-number line read as legendary 0, mythic 0.) The five rows after Walter are not on any page: they are read from the file only and written only when changed. A row equal to its default and Supply Weights at their defaults draw exactly as v3.77.1. Read at start and when the ini changes. |
| `[DropFine]` `<Enemy>.<Item>` (sparse, up to 34 per enemy) | one number 0 to 100 (a percent per kill on Normal, up to three decimals) | no keys | Optional: sets one item's chance for one enemy by hand, for example `Hummer.Drink = 6`. Every other item of that enemy keeps what its three numbers and Supply Weights give it, so only that item and the enemy's total change; the total never goes above 100 (everything is scaled down). Enemy names are the `[DropTable]` keys, item names the `[SupplyWeights]` keys. Items that never drop (Pistol, Torch) ignore a value. A preset or pack file that has a `[DropTable]` or a `[DropFine]` section replaces the whole `[DropFine]` (an empty one removes it); a file with neither leaves it alone; Undo Last Preset brings it back. |

#### Known limits

- Never drops (no pickup script in the game): Pistol, Richard's Revolver, Spade, Rusty Axe, Pickaxe of Despair, Torch,
  Chainsaw; their rows are grey "Never drops.". (v3.67.0: the Revolver, Spade, Rusty Axe, Pickaxe and Chainsaw drop; the
  Pistol and Torch say "No pickup text for it yet.")
- Steel Pipe, Cutter Knife and Stun Gun drop only where their model is loaded (a few rooms); elsewhere their rows are
  grey and their share goes to the others.
- If you set every share that could drop right now to 0 % (for example everything on owned weapons), nothing drops; the
  log says "nothing is eligible".
- One weapon of a kind lies at a time; a weapon drop never makes way for a newer drop at the lying cap, and still fades after
  2 minutes.

### Item Types in the item randomizer

#### What changed

- Item Types: the item randomizer draws each pickup by your Item Types weights (34 entries: supplies and every
  weapon). Items Same World draws only from the world's own stock items, All Worlds from all of them; untouched weights with
  All Worlds and Reroll Spread 1 give exactly v3.64's Random items. A weapon spot keeps a weapon about half the time (hidden
  [Randomizer] WeaponSpotShare=50). Weapons you already own are never placed (both Items settings). One Weapon games: the Subway's
  one-choice weapon row is never randomized; with One Weapon Mode Off no weapon is placed and weapon spots stay as the game
  has them. Include Room decides Room 302. A new seed at each New Game. Shuffle and Special Items are gone.

#### Settings rows (no new key; the draw reads these)

| Ini key | Values | Default | Notes |
|---|---|---|---|
| `[Randomizer] Items` | Same World | Options: Gameplay > Randomizer > Items. v3.48.0; v3.65.0: Off, Same World or All Worlds (or 0, 1, 2; World, All): Same World draws each pickup from this world's own stock items, All Worlds from every world's (by the Item Types weights); v3.64's Shuffle is rewritten once as Same World, Random as All Worlds (logged). Read again while the game runs (an edit applies at the next door); an unknown value is read as the default and logged. |
| `[Randomizer] IncludeRoom` | Off / On | On | On = Room 302 drawn with the Items mode |
| `[Randomizer] WeaponSpotShare` (hidden) | 0..100 | 50 | % of weapon-spot draws made among the eligible weapons |
| `[Randomizer] OneWeaponWeapons` | Off / On | Off | Off in a One Weapon game = no weapon placed, weapon spots stock |
| `[RandomizerItems]` | 39 shares (34 up to v3.104.0) | the shipped shares (new in v3.119.0 where the section is missing) | Item Types page |
| `[Randomizer] EileenWeaponTest` (hidden, a test key) | `item@stage:room:bit`, up to five with commas | (absent) | v3.105.0: lays one of Eileen's weapons at a given spot, for example `80@7:4:1` (only while Playable Eileen is played and the weapon is still to be found) |

#### Known limits

- Same World no longer keeps a world's exact item counts (v3.64's Shuffle did); it draws from the world's set by weight.
- The Item Types page's Same World greys show the set of the last stage the randomizer drew in (after a save's load: until
  the first room load, the previous stage's set).
- An entry at 0 % never appears (zeroing Swords of Obedience removes them).
- A weapon you own (even broken, in the chest or dropped) is never placed again in that game.

### Enemy Types

#### What changed
- Enemy Types: 21 types each with its own share (Monsters incl. Tough Sniffer Dog, Tough Twin Victim, Gum Head and
  Thief Gum Head, Whitestool, the Wheelchair; six victims; Story Ghosts Cynthia, Jasper, Andrew, Richard, Walter). The
  v3.64 mix (every v3.64 type alike, the six new ones 0) draws exactly as v3.64 did; any other mix draws by its shares.
  The six risky types only where the game allows them (story flags, their own worlds, a path / nav file, one a room,
  never as a copy, never where the stock game already places one); random story ghosts never roam to another room and
  never pursue; a room with a random Walter makes no copies. The Wheelchair stays out until the Subway check (hidden
  `[Randomizer] WheelchairSubway=1`).

#### Settings rows
| Ini key | Values | Default | Notes |
|---|---|---|---|
| `[Randomizer] WheelchairSubway` (hidden) | `0` / `1` | `0` | 1 = the Wheelchair may be drawn in Subway rooms 0 / 1 (its path table is there; no stock chair: not yet checked in game). With 0 its Enemy Types row is grey "No room for it yet." |

(The 21 `[RandomizerEnemies]` keys are the Enemy Types rows.)

#### Known limits
- The Wheelchair is never drawn as shipped (its only path rooms with a source are the Subway's, behind the hidden key).
- Walter only in stages 2 / 3 / 4 / 8 and only in rooms with a nav file; random story ghosts only after their story
  flags (Cynthia 130 + 13E, Andrew 665 + 2E4 and in the Water Prison 2DC, Richard 3BF and never Building room 3), never
  in the Water Prison's three ghost-gate rooms below Normal.
- A random story ghost or Walter never dies (the Sword pins the ghosts): a room weighted to them does not clear.
- The menu shows the shares with every room eligible; a room's own guards are logged, not shown.

### Unbreakable and Discard Broken

#### What changed

- Two new Gameplay rows. **Unbreakable** (Combat, after Ammo Saver; Off by default): the Wine Bottle and the
  golf clubs never wear or break (the game's wear lookup returns no wear while On; the Saint Medallion
  keeps wearing; a club already broken stays broken, a worn one keeps its condition). **Discard Broken** (Items, after
  Item Stacks; On by default): using a broken golf club on the belt, which the game refuses without a word, opens the
  game's own Yes/No box "It's broken. Discard?" with No first; Yes removes it (one of a stack), as a used Nutrition
  Drink is removed. In the worlds and in Room 302. The Broken Wine Bottle still stabs, so it never
  asks. The Special origin page's arrays are sized from one constant (GP_SPECIAL_ROWS, 10 rows + Back).

#### Settings rows

| ini key | values | default | Options |
|---|---|---|---|
| `[Gameplay] Unbreakable` | Off / On (also 0 / 1, No / Yes) | Off | Gameplay > Combat > Unbreakable |
| `[Gameplay] DiscardBroken` | Off / On (also 0 / 1, No / Yes) | On | Gameplay > Items > Discard Broken |

Comments Refined writes above the two keys in SH4Refined.ini:
- `Unbreakable`: "Unbreakable (Options > Gameplay > Combat, under Ammo Saver): On = the Wine Bottle and golf clubs never
  wear or break (a club already broken stays broken; the Saint Medallion still wears); Off = as the game."
- `DiscardBroken`: "Discard Broken (Options > Gameplay > Items, under Item Stacks): On = using a broken golf club on the
  belt asks \"It's broken. Discard?\" (No first; Yes removes it); Off = as the game (nothing happens)."

#### Known limits

- A club broken before Unbreakable was turned On stays broken; a worn club is not repaired.
- Discard Broken asks only for the 12 broken golf clubs, not for the Broken Wine Bottle (a working weapon). It does not
  ask during an event, a cut-scene, the hole crawl to Room 302, or while a message is on the screen; use the club again.
- After discarding the broken club that broke in Henry's hand, the broken club may stay in his hand until another weapon
  is equipped (cosmetic; game check).
- An edit of either key in SH4Refined.ini while the game runs applies at the next start (the Options rows apply at once).

### The Options pages

#### What changed

- v3.65.0 (menus): Options gains 16 pages (38 in all): Gameplay > Randomizer > Item Types (One Weapon Mode, five group
  folders, Roll Weights) and Enemy Types (Monsters, Victims, Story Ghosts, Roll Weights), Gameplay > Items > Supply Weights
  (One Weapon Mode, five group folders), and their 13 group pages with one weight row per item or enemy (89 rows). A
  weight shows its share with one decimal ("6.6 %"); Left / Right step it, holding speeds up (the same at 30, 60, 120 and
  180 fps), and the other shares on the list move with it. A grey weight shows 0 % and says why first. The Randomizer
  page gains Item Types >, Include Room (was Room 302 Items), Enemy Types > and Roll Now; Special Items is gone. Combat
  gains Unbreakable, Items gains Discard Broken and Supply Weights >.

#### Settings rows

No new ini key. The rows this page set places, and the key each one writes:

| Page | Row | Ini key (owner) |
|---|---|---|
| Gameplay > Randomizer | Item Types > / Enemy Types > | (folders) |
| Gameplay > Randomizer | Include Room | `[Randomizer] IncludeRoom` |
| Gameplay > Randomizer | Roll Now | `[Randomizer] Seed` |
| Gameplay > Randomizer | Chances > | (folder; v3.78) |
| Randomizer > Chances (v3.106.0) | One Weapon Mode | `[Randomizer] OneWeaponWeapons`  |
| Item Types > (5 groups) | 34 weights | `[RandomizerItems] Drink ... Torch` |
| Enemy Types > (3 groups) | 21 weights | `[RandomizerEnemies] Hummer ... Walter` |
| Supply Weights > (5 groups) | 34 weights | `[SupplyWeights] Drink ... Torch` |
| Gameplay > Combat | Unbreakable | `[Gameplay] Unbreakable` |
| Gameplay > Items | Discard Broken | `[Gameplay] DiscardBroken` |

Hidden: none new. `[Options] Look=0` keeps the weight rows' hold repeat and settle (they do not depend on the look).

#### Known limits

- A weight row shows its share as its only value (two copies of one text, so both arrows can show); whether the game draws
  both arrows on such a row, and the value box's width, are checked in game.
- Holding Left / Right speeds up only where the game's held-direction call is the game's or Playable Eileen's (as the
  pause Extra Menu's camera rows); otherwise each press steps once. The mouse repeats while its left button is held on
  the cursor row's arrow.
- Roll Now acts on Enter; a click on their label does nothing (they are not folder rows).

### Menu text and grey reasons

- (v3.67.0 rewords them: "Not found in this world." and "Its model isn't loaded here.")
- The grey reasons "Same World: not in this world." (Item Types / Enemy Types, Same World) and "Cannot drop in this
  world." (Supply Weights, a weapon whose model is not loaded) are the final words.
- The session end also writes the Supply Weights, Unbreakable and Discard Broken lines; one "in a game" rule (the
  engine's top mode 6) serves the game mode, the Item Types and the Supply Weights greys.
- Not in v3.65.0: the About row and new-user defaults.

### Fix round 1

- **Andrew** (Enemy Types) may be drawn in room 0x28 before the Water Prison's flag 2E4, as the game's own gate allows
  (it needs 665 and 2E4 or room 0x28; the Water Prison's 2DC rule stays).
- **No exe bytes in the dll:** Walter's room point-file check reads the stock table through its length and MD5 (no
  copy of the 120 bytes any more); the same rooms as before.
- **Discard Broken on toolbelt page 2:** the page shown is always the belt's ten pockets (a flip swaps page 2 in), so
  the club removed is the one used; a page flip between the use and the box now drops the request.
- **All Weapons games (game mode 2):** the Subway's 11-weapon row is never drawn away (as in One Weapon games), and
  Room 302's refill pickups stay the game's (a drawn item there came back at every room load).
- **Story ghosts:** a random Cynthia, Jasper, Andrew, Richard or Walter is never drawn into a room whose cut-scenes or
  event actors show the real one (Walter also not where Walter Jr is shown); a story ghost never walks into a room
  where one of its kind already stands; a random Jasper only after his ghost's flag (0x236), a random Richard only after
  the Building World is completed (his death): no ghost of someone still alive.
- **A seed per save:** each save keeps the seed it was made with (`save\SH4Refined_seeds.dat`); loading it puts that
  seed back, so an older playthrough's save draws from its own seed. A New Game's seed is rolled even when the item
  randomizer is off for the session.
- The Options and Settings tables below show v3.65.0's rows.

### Fix round 2

- **A seed per save slot:** the seed is kept per save slot as well as per saved game (the slot of the save list and its
  Save Banks bank, or Quick Save's own slot), so two slots saved from the same moment with different seeds (save, Roll
  Now, save again in another slot) each load their own seed. Seeds kept by the earlier v3.65 builds are still read.
- **Discard Broken with Stackable Items:** Yes on a stack of broken clubs discards one club; the rest stays in the slot
  and the slot's count now shows the new number at once (it removed one before too, but the count drawn changed only
  later). The last club of a slot still rises and fades as before; with Stackable Items Off nothing changes.

## New in v3.64.0 (the v3.63.3 feedback: pinned copies, ghost copies, Depth of Field previews, no stock bytes, Options
reorganised, black sides, the Sniffer Dog, the Water Prison camera)

Not yet installed or tested in game (every v3.64 part is built and tested offline only).

### README text for CP364 (v3.64.0)

#### History line
- CP364: pinned ghost copies that followed you come back pinned after a Quick Save / Quick Load made in their
  room (the save's pinned record goes on the follow ledger's entry; hidden `[Gameplay] PinnedCopiesLoad`), and a pinned copy
  is no longer made standing when all 64 enemy records are in use (it waits for a later visit, logged); the copies of story
  ghosts and victims (Cynthia, Jasper, Andrew, Richard, the victims' ghosts) now draw randomized types with Randomizer >
  Enemies on (EN362's plan never ran: it tested the enemy manager before the room's script, where it is never on; every
  early return of the plan is now logged).

#### Settings rows (ini only, hidden)
| ini key | values | default | meaning |
|---|---|---|---|
| `[Gameplay] PinnedCopiesLoad` | 1 / 0 | 1 | 1 = a copy that followed you and lay pinned at a save comes back pinned after its load; a pinned copy waits while the 64 enemy records are all in use. 0 = v3.63.3. Needs `PinnedCopiesStay=1`. |
| `[Randomizer] GhostCopies` (v3.62, unchanged) | 1 / 0 | 1 | 1 = the copies of victims' and story ghosts draw their own types (now in effect); 0 = their original's type (= v3.63.3). |

#### Known limits
- A pinned copy needs one free enemy record for a moment to be made pinned; while all 64 are in use it is not made (it shows
  at a later visit, its Sword stays).
- A pinned copy whose Sword's pin is not in the loaded save comes back standing (the game's own rule for pins).
- Andrew (stage 4 before story flag 2DC) and Richard in room 5:3 still get no copies at all (story rules since v3.31).
- A drawn type whose files do not fit keeps its original's type for that copy (logged), as the monsters' copies do.
- The plan reads a drawn type's files only when they leave room for the followers the room still makes after its script
  (wanderers, copies that followed you, pinned copies of the room; the room's file limit); else that copy keeps its
  original's type (`ghost copies: room S:R: ... files are not read: the room's N follower(s) still need ...`), so a
  follower is no longer refused for files the plan took.

### README text from DP364 (for the merge)

#### History line (v3.64.0)
- Depth of Field = Cut-scenes no longer blurs any Options preview, Effects > Depth of Field included (v3.62 kept
  the blur on that page as a demonstration, and that page is where it was seen); its line now reads "Cut-scenes: only in
  cut-scenes, not the preview." Cut-scenes in play is unchanged. (DP364)

#### Settings rows
- No visible setting changes. `[ScreenEffects] DepthOfField` keeps its values (Off / Cut-scenes / Always, default Off).
- Hidden: `[ScreenEffects] DofCutDemo` = 0 / 1, default 0. 1 brings back v3.62's demonstration: Cut-scenes blurs the
  preview on Effects > Depth of Field (the start log says so).

#### Known limits
- With Cut-scenes, the Depth of Field page shows no blur, so Strength can be previewed only with Always.

### README text from HS364 (w3_hash)

#### History line (v3.64.0)

- **No game code in the source or the dll (HS364):** the byte checks that carried long stretches of the game's own
  code (Fade In's check of the see-through enemy draw 0x45C880, the whole 214-byte function; two of the larger hit
  pool's and one of the Mono stream fold's checks; the Realtime Shadow test's two 83-byte lists) now keep only the
  length and the MD5 of the stock bytes (`src\stockhash_sim.h`). A changed exe still fails them the same way. One aob
  of the toolbelt script copy in `tools\inv337` has four address bytes as `?? ?? ?? ??`. New `tools\stock_copy_scan.py`
  finds any copy of 63+ stock bytes in the source, the tests and the tools.

#### Settings

No ini key, value or default changes.

#### Known limits

- `test\inventory_rdata.h` (the exe's item tables, made by `tools\inv337_gen.py` for `test\inventory_test.c`) still
  holds 512 stock bytes; it stays out of the public tree as before.
- `tools\stock_copy_scan.py` puts byte checks together only where the source writes them by address
  (`{ 0xVA, { bytes }, n }` or `0xVA ... "\x.."`); a patch's original bytes kept in a plain array are scanned as a
  stream of the file, not by address.

### README text for OL364 (the merge writes it into README.md)

#### History line

- v3.64.0 OL364: the Options reorganised (all eight audit proposals taken):
  both fields of view on Controls (World FOV, Room 302 FOV); Controls > Camera's switch is Camera Mode; Spirit Key, Duration
  and Cooldown in their own folder, Gameplay > Powers > Spirit Key; Medallion moved to Gameplay > Items; Subtitles on
  Interface moves below Start-Up, and Film Grain, Depth of Field and Shadows on Effects move below Preview (Effects now
  starts with Filter); Stereo Width sits under
  Sound Mode; Display's Wide Sides is now Menu Sides; Room 302's First Person Body is Show Body; a fifth monitor reads
  Fifth; 22 lines reworded and the colour values' lines that only repeated the value removed. Curse Meter's On
  line says Eileen (was "her"). No ini key or word changes.

#### Settings rows (changed names; ini keys, values and defaults unchanged)

| Where now | Row | Ini key | Values | Default |
|---|---|---|---|---|
| Controls | World FOV (was Controls > Camera > Field of View) | [Window] FOV | Default, 60 .. 120 | Default |
| Controls | Room 302 FOV (was Controls > Room 302 > Field of View) | [Window] FOVFirstPerson | Default, 100 .. 120 | Default |
| Controls > Camera | Camera Mode (was Camera) | [Camera] Enable | Game (0) / Shoulder (1) | as before |
| Display | Menu Sides (was Wide Sides) | [Window] MenuSides | Wide Art (WideArt) / Black | Wide Art |
| Room 302 > Henry's Body | Show Body (was First Person Body) | as before (Playable Eileen's) | Off / On | On |
| Gameplay > Items | Medallion (was Gameplay > Player) | as before | as before | as before |
| Gameplay > Powers > Spirit Key | Spirit Key, Duration (was Spirit Duration), Cooldown (was Spirit Cooldown) | [Gameplay] SpiritKey / SpiritDuration / SpiritCooldown | as before | as before |

#### Known limits

- No page id is left for another folder page without raising the page limit (the Spirit Key page took the last).
- Subtitles > Colour, Film Grain > Grain Colour and Blood Colour show the row's line for the plain colours (by design);
  Subtitles: White and Ice Blue; Grain Colour: Stock, Mono, Full Colour and Sepia; Blood Colour: Red keep their own lines.

### README text for WS364 (v3.64.0)

#### History line

- **WS364**: with Menu Sides = Black, switching Options tabs no longer shows the sliding
  page over the black side strips: the strips now use the same 4:3 clip Wide Art uses, for the rest of the frame
  (title, every Options page, Button Config; from the title and from the pause; every shape). Wide Art unchanged; a
  picture without its Wide Art (black strips) gets the clip too.

#### Settings rows

No row changes. One hidden ini key (not written to the ini):

| Key | Values | Default | Meaning |
|---|---|---|---|
| `[Window] BlackSidesClip` | 1 / 0 | 1 | 1: what the game draws past the 4:3 box after a backdrop with black side strips (the Options page slide) is cut at the box. 0: v3.63.3's behaviour (it shows over the strips). |

#### Known limits

- The Effects pages with their preview picture have no grid backdrop (the preview is full width): a tab switch there
  slides over the preview, with Black and Wide Art alike (as before).
- The Load Game screen and the full-screen pictures with the black menu sides (memos, item box, map ...) are unchanged.

### README text for SN364 (the merge adds it to README.md)

#### History line
- SN364: Sniffer Dogs at 120 / 180 fps no longer stop every quarter second, whip about or spin on the spot: their
  "blocked" test (0x48DA6D), their turn (0x48D560 from 0x48EED3 / 0x4901B0 / 0x49241C) and their circling offset
  (0x48D3FA / 0x48D40A) follow the frame rate (hidden [Window] DogRate); a dog following you through a door now really faces
  you (hidden [Gameplay] FollowFaceDog); the dog watch logs a dog spinning on the spot (hidden [Gameplay] DogWatch).
- Its bark rolls (0x48DE3A / 0x48DEA3 / 0x48DEE0, Normal / Hard) and its growl's end (0x48FE31) follow the
  rate too: at 60 / 120 / 180 a dog barks, lunges and ends a growl as often a second as at 30 (it barked and lunged 4 / 6
  times as often at 120 / 180). Easy still never barks.

#### Settings (all hidden, ini only)
| Section | Key | Values | Default | What |
|---|---|---|---|---|
| Window | DogRate | 0 / 1 | 1 | 1 = the Sniffer Dog's blocked test, turn step, circling step and bark / growl rolls follow the rate (at 60 / 120 / 180); 0 = v3.63's 30 Hz values |
| Gameplay | DogWatch | 0 / 1 | 1 | 1 = log a Sniffer Dog that turns 540 deg or more in 2.5 s while moving under 300 u (log only) |
| Gameplay | FollowFaceDog | 0 / 1 | 1 | 1 = a dog that follows you through a door now turns to face you (0: it turned back at once) |

#### Known limits
- The bark and lunge chances follow the rate; the spine and head look still turn at their 30 Hz step.
- A dog's lunge after a bark (state 17, difficulty Hard and above) runs straight on until it is near you (stock): a Ghost
  Teleport away during it leaves it running.

### README text for v3.64.0 (OC364, w7_otscam)

#### History line
- v3.64 OC364: the over-the-shoulder camera passes the invisible edge wall of the Water Prison's outside (stage 4
  room 0x1F, the outer stairs round the tower): the eye stays out in the open air instead of being pulled in; the
  tower's wall, the stairs, floors and the CeilingLimit still hold it. Hidden `[Camera] OpenAir` (1; 0 = as v3.63.3).
  The camera's wall-zoom log line now says when the CeilingLimit, not a wall, holds the eye.
- Only the edge's own invisible planes are passed (railings and real walls at the edge hold the eye again),
  and the camera no longer zooms in with a jump where the walkway meets the ground at the tower's foot.

#### Settings (hidden; not in the menu, not written to the ini)
| Section | Key | Values | Default |
|---|---|---|---|
| [Camera] | OpenAir | 1 = the Water Prison's outside (4:1F) lets the eye pass its invisible edge wall; 0 = walls hold it everywhere (v3.63.3) | 1 |
| [Camera] | PitPass | v3.77.1: 1 = the Wall Boss room (11:7) lets the over-the-shoulder eye pass the pit's invisible block (it is cast again from where it leaves the block, so the outer walls still hold it); 0 = as v3.77.0 | 1 |

#### The rooms
- Stage 4 room 0x1F (`data\mz31.bin`): the Water Prison's outside, the outer stairs and walkway round the tower. The
  only room with the rule. Its collision turns solid at about 2560 u from the tower's axis (x 0, z -2320) with no model
  there: a ring of 40 vertical planes 2552 u from the axis. A wall is passed only when it is one of those planes and
  the eye leaves the walkway through it, while the player is on the walkway or on the ground at the tower's foot within
  2600 u.
- Not included: stage 4 room 0x20 (`mz32.bin`) also has some walls without a model (52 of 480 test views), but it has a
  roof over all of it (not the outside). Every other Water Prison room has none worth a rule.

#### Known limits
- The rule is fixed to that room's shape (the tower's axis and the walkway's edge); the tower's foot keeps
  its own walls (only the edge's invisible planes are passed there).
- No view of the offline test lets the boom through a railing or a wall any more; in
  about 0.1 % of the freed views the boom grazes the edge's own lip (20 to 23 u from it).
- CeilingLimit (450 above the feet) still caps the eye's height outdoors (it keeps it under the flight above).

### MERGE (v3.64.0)

- One text-id block MSG_V64 (MSG_V63 + 112, MSG_END = MSG_V64 + 112); none of the seven parts uses an id.
- Depth of Field > Cut-scenes keeps DP364's line ("Cut-scenes: only in cut-scenes, not the preview."), not the Options
  Layout pass 2's D5 ("...; this page shows it."), which DP364 made untrue.
- The hidden keys of this round (`[Gameplay] PinnedCopiesLoad`, `[ScreenEffects] DofCutDemo`, `[Window] BlackSidesClip`,
  `[Window] DogRate`, `[Gameplay] DogWatch`, `[Gameplay] FollowFaceDog`, `[Camera] OpenAir`) are read directly and never
  written to the ini.
- The Options tables further down ("Options pages", "Screen words and ini words", the Settings paths) show v3.64.0's row
  names; "Old name -> new name (v3.64.0)" lists what changed.

## New in v3.63.3 (the v3.63.2 QA: the window's reach, HUD Width hidden, the radio, a tester's crash)

### README text for v3.63.3 (HW3633: HUD Width hidden)

#### History line (v3.63.3)

- **Interface > HUD Width is hidden** (QA 8 of v3.63.2: "Go ahead and hide this feature. It's okay to leave HUD width as
  4:3 by default."). The row is gone (Interface back to 10 rows); `[Window] HudWidth` stays as a hidden key (4:3 by
  default; 16:9 / Full still read) and is no longer added to the ini. Once (marker `[Window] HudWidthV=3633`) a 16:9 / Full
  that v3.63's row wrote goes back to 4:3 with a log line; after that a value written there by hand is kept. (HW3633)

#### Settings rows (replace v3.63.0's HudWidth rows)

| `[Window] HudWidth` | (absent) 4:3 | v3.63.0 (HW363); hidden since v3.63.3 (HW3633): where the health gauge and charge, Room 302's eye and the curse rings sit in wide shapes: 4:3 (the 4:3 middle, as the menus), 16:9 (the edges of a centred 16:9 box) or Full (the screen's edges); also 0 / 1 / 2. No Options row; not added to the ini. An unknown word reads as 4:3 (logged). |
| `[Window] HudWidthV` | (written) 3633 | v3.63.3, hidden marker: written once; before it a HudWidth of 16:9 / Full (v3.63's row) becomes 4:3 with a log line. |

- In the Options table (README "Interface" rows): remove the row `| HUD Width | **4:3**, 16:9, Full | [Window] HudWidth | ... |`.
- In the "Settings" key table: the `[Window] HudWidth` row's "Options: Interface > HUD Width" becomes "hidden (v3.63.3)".

#### Known limits

- None new. The HUD box code stays in (hudbox.inc) for the hidden key; with 4:3 it moves nothing, as before v3.63.

### README text for v3.63.3 (WP3633: the street's reach behind Room 302's window)

#### History line (v3.63.3)

- **Room 302's window look-out no longer shows past the street at the pan ends** (QA 5 of v3.63.2: "the pan both right
  and left pan the street a little too far so we are seeing outside the level"). Stretch Panes puts the window's post at
  the screen's edge at every shape, so on a wide screen the opening reached as far out as the screen does while the
  street still turned the stock 47.5 degrees: at 32:9 the street showed 93.6 degrees off the window's axis where 4:3
  shows 66.4 (pitch 0). Now the street turns k x 47.5 degrees at the pan ends, k the largest that keeps everything it
  shows (every yaw, pitch and side) within what 4:3 shows at its own pan ends: 16:10 +-42.7, 16:9 +-39.8, 21:9 +-31.1,
  32:9 +-18.5 degrees. The window frame's pan is unchanged (one post at each screen edge at the ends). A story look out
  of the window (fixed angle, 20 / 40 degree lens) keeps its angle unless it would show more; then it is held at the
  nearest angle that does not (only the ambulance scene: 16:9 47.5 -> 43.1, 32:9 -> 22.5 degrees). One exe site, 0x54BDAA (`fld [edi]; fmul
  [5C5DB4]`, 8 bytes: the yaw becomes the street's angle), byte-checked; at 4:3 the game's own product, bit for bit.
  Hidden `[Window] WindowViewReach` = Match (default) / Full (v3.63.2). (WP3633)

#### Settings rows

| `[Window] WindowViewReach` | (absent) Match | v3.63.3, hidden: Match = the street behind Room 302's window turns only as far as keeps it within what 4:3 shows at its pan ends (16:10 +-42.7, 16:9 +-39.8, 21:9 +-31.1, 32:9 +-18.5 degrees; stock +-47.5); the frame's pan unchanged; a story look held inside it only if it would show more. Full = v3.63.2 (the stock turn: with Stretch panes the street shows past the level at the pan ends). Also 4:3 / 1 = Match, 0 = Full; an unknown word = Match (logged). Only with the wide look-out at the stock pan (WindowViewPan Stretch or Full; with Full's drawn-on post the rule changes nothing). |

#### Known limits

- At a wide shape the street turns less than the frame pans, so near the pan ends the frame slides a little faster
  than the street (as when leaning to look out of a real window); at 4:3 nothing changes.
- The reach is matched to what 4:3 shows, not to the street model's real edge (not measured): if the model ends exactly
  at 4:3's view, a wide screen now shows exactly up to it.
- The post's opaque width (43.7 canvas units) is the stock texture's; an HD frame texture with a narrower opaque post
  would show the street up to 0.3 degrees farther.
- `[Window] WindowViewPan=Frame` (v3.61's held pan) is left as it was (not matched).

### README text for v3.63.3 RD3633 (the merge places it)

#### History line

- **v3.63.3 (RD3633):** Room 302's radio plays its whole broadcast at 60 / 120 / 180 fps. The game timed a broadcast's
  subtitles, and its end, by a stream clock that counted one 30 Hz tick per frame, so at a high frame rate the radio
  stopped after 1/2, 1/4 or 1/6 of the broadcast. The clock now counts real time at every rate. It is the stock count at
  30 fps and with FrameMode 1.

#### Settings rows

| ini key | values | default | notes |
|---|---|---|---|
| `[Window] StreamClockRate` (hidden) | 1 / 0 | 1 | 1 = the stream clock follows real time (v3.63.3); 0 = v3.63.2 (it counts frames: the radio is cut short at high rates). FrameMode 0 only. |

#### Known limits

- When the game itself runs slow (frames late), the clock counts game time, the same as the stock game at 30. The
  subtitles and the clock stay together.
- The radio's switch-off guard (5 frames) and the wait before the next broadcast (10 frames) still count frames. They are
  0.03 s and 0.06 s at 180, which nobody can hear.

### README text for v3.63.3 GF3633 (the merge places it)

#### History line

- **v3.63.3 (GF3633):** no more crash when a Randomizer ghost drifts into the next room. A tester reported: "In the
  Water Prison, entered a cell with no enemies (just the little translucent shadows that slither on the floor) and
  crashed again." The Randomizer (All Worlds) had rolled a ghost into the room before and loaded its files for that room
  only. Ghosts roam on their own: the game's own arrival brought it into a neighbouring room of the same area, where its
  files were not loaded, and the game crashed on its first update (0x45D6F6). v3.61 checked the files only for a ghost
  that follows you; now every ghost the game's arrival brings into your room comes only with its files there (else it
  stays in its own room). Same address as v3.60's Quick Load crash.

#### Settings rows

| ini key | values | default | notes |
|---|---|---|---|
| `[Gameplay] GhostArriveFiles` (hidden) | 1 / 0 | 1 | 1 = a ghost the game's own arrival brings into your room comes only with its files there (v3.63.3); 0 = v3.63.2 (only ghosts that follow you are checked). |

#### Known limits

- A ghost the Randomizer placed in one room no longer drifts into a neighbouring room that lacks its files; it waits in
  its own room. With Enemies Follow Victims it still follows you through doors (its files are read at the door).
- The "slithering shadows" of the Water Prison are the stock floor creatures; they were not the cause and are unchanged.

### SI3633: Specials -> Special Items

- The Randomizer row "Specials" is now called "Special Items" (the user, 2026-11-30: "so people know what Specials means"); the ini key `[Randomizer] Specials` and its values are unchanged.

## New in v3.63.1 (fixes to v3.63.0: Wide Art drawn; the light bottom line of the menu backdrop)

### README text for v3.63.1 WF363 (Wide Art never drew)

#### History line

- v3.63.1 WF363 (not yet installed): **Wide Art now draws.** In v3.63.0 no picture ever got its Wide Art: every
  picture kept black sides even with the full 38-picture pack in place (the user, 2026-11-29: "The Wall Art is not
  being applied for any of the wide screen aspects"). SH4 Refined looked for a picture's pixels in the wrong place;
  it now finds them where the game itself takes them (the picture's bank record), so the title, Options / Button
  Config, Load Game and the other pictures of the pack show their Wide Art. A picture that still gets none says in
  the log exactly which check failed.

#### Settings rows (changed)

None. (Display > Wide Sides = Wide Art / Black, `[Window] WideArtFolder` and `[Window] WideArtClip` are unchanged.)

#### Known limits

- A picture that an HD texture pack replaces ([Textures] Pack) is drawn from the stock picture's Wide Art while
  Wide Art shows (the pack's art is made from the stock picture). None of the 38 pictures has an HD replacement today.
- A picture whose bank record holds several textures needs the texture the game bound to tell which one is drawn;
  none of the 38 has more than one.

### README text from w9_edges (PX363), v3.63.1

#### History line

- v3.63.1 (PX363): the light one-pixel line along the bottom of the title / Options / Button Config backdrop and the
  title's Load Game picture is gone (at every shape; it showed most at 21:9 / 32:9, where the picture ends above black).
  Those two pictures are drawn as a batch out of a 512 x 512 texture whose rows below the picture are white (Options),
  grey (Load Game) or red-brown (title); the last screen row blended a third of that row in, and the black sides beside
  the 4:3 picture, drawn from the same batch, turned a third see-through there. Their bottom edge is now drawn half a
  texel inside the picture, as the game's own sprite draw does for every other picture. No exe byte; hidden
  `[Window] PictureEdgeFix=0` gives v3.63.0's drawing back.

#### Settings rows

| ini key | values | default | notes |
|---|---|---|---|
| `[Window] PictureEdgeFix` (hidden) | 1 / 0 | 1 | 1: the backdrop's and the Load Game picture's edges inside their texture are drawn half a texel in (no light bottom row). 0: as v3.63.0. Not written into the ini. |

#### Known limits

- The fix lives in Menus43's flush hook: with `[Window] Menus43=0` the game's own drawing (and its fainter line at
  sizes above 896 rows) stays.
- Borderless at a shape other than the monitor's: GOG's wrapper fits the picture (dxcfg `aspect=enabled`,
  `scaling=fit`). For 35 of 180 (size, monitor) pairs the fitted picture's top / bottom (or left / right) edge falls
  between two pixels (for example 21:9 3440x1440 or 3840x1600 on a 16:9 monitor, 16:9 854x480 / 1366x768, every 32:9
  size on a 3440x1440 monitor): that one edge row is a blend of the picture and black, a little darker, never lighter.
  It is the wrapper's rounding, not Refined's; the sizes whose shape is exactly the monitor's (or 32:9 / 16:10 / 4:3 on a
  16:9 monitor) land on whole pixels.

## New in v3.63.0 (the v3.62 QA round: bug fixes and the aspect stages the user approved)

Each part's own README text, pasted as its worker wrote it (v3.63 MERGE). **Not yet installed or tested in game.**
Where two parts touch the same setting the later one wins: WA363 (built on WS363) makes **Wide Art** the default of
`[Window] MenuSides` and the Wide Sides row live again (Wide Art / Black, the menus only); WS363's "Black, grey and inert"
row text below is what WA363 replaced. `[Window] CutsceneSides` stays Black (WS363). One migration: v3.62's own
`Ambient` moves once, MenuSides to WideArt and CutsceneSides to Black (marker `[Window] WideSidesV=363`); an Ambient
written by hand afterwards is kept.

### ES363 (w2_escalator): the escalator in the first cut-scene

No code: the escalator's bottom curve (`demo\sb.sh4` entry 31, object 0x25D) is a model drawn with No Bars' lens shift
while its landing (the room) was not: the same cause as FT363, fixed by FT363's hooks.

### FT363 (w1_feet): cut-scene feet and stage 1c

### README text from w1_feet (FT363) for v3.63.0

#### History line (for the v3.63.0 entry)
**FT363** the characters' feet no longer sink into the floor in cut-scenes with Cut-scene View No Bars: No Bars' lens
shift (v3.61) reached the bodies and effects but not the rooms, props and the game's shadows, which the game builds
through CameraBuildCullProjection 0x41D240 (the bodies stood 36 px below their floor at 1440 lines with the game's bars);
its two calls 0x4229E5 / 0x424AF3 now copy the camera's own shift in (all or nothing; hidden [Window] CutsceneShift =
All / Off, Off = no lens shift at all; `ws363_test`). **FT363 stage 1c** (the aspect research, approved): outside
cut-scene crops the view frustum (CameraBuildFrustum 0x41CC30, which ignores the zoom) is built as wide as the drawn view
in wide shapes (fov' = 2 atan(tan(fov / 2) / zoom), the camera's fov put back; WS361's hook 0x41D111, no new site): no
frustum narrower than the picture at 16:10 .. 32:9, FrameMode 0 or 1 (hidden [Window] FrustumWide, 1; 0 = v3.62).

#### Settings (hidden keys table)
| Key | Values (default first) | What |
|---|---|---|
| `[Window] CutsceneShift` | (absent) **All**, Off (also 1 / 0, On / None) | v3.63.0, hidden: All = No Bars' lens shift in every projection of a cut-scene (bodies, effects, rooms, props, the game's shadows; 0x4229E5 / 0x424AF3 hooked). Off = no lens shift at all: everything unshifted alike (the picture sits as the rooms showed it in v3.62: at 16:9 the top 5 vanilla rows cut, 12 rows below the bottom bar shown). The sites not stock: as Off. |

| `[Window] FrustumWide` | (absent) **1**, 0 | v3.63.0, hidden (stage 1c): 1 = outside cut-scene crops the view frustum is built as wide as the drawn view (1 / zoom across and down); 0 = the game's frustum (v3.62). Needs the cut-scene camera hooks (CutsceneViewPatch=1). |

#### Patch sites (for the sites list)
- 0x4229E5 `E8 56 A8 FF FF` (0x422940, the rigid models' matrices: call 41D240, div 7) -> call WsCullProjRoom.
- 0x424AF3 `E8 48 87 FF FF` (ShadowPrepare 0x424A30: call 41D240, div 1.9) -> call WsCullProjShadow.
- Checked, not patched: 0x41D240 (CameraBuildCullProjection, 15 bytes), 0x41D200 (CameraGetProjectionBPtr, 18 bytes).

#### Log lines
- start: `widescreen: cut-scene lens shift: All ([Window] CutsceneShift=All): ... (004229E5 / 00424AF3 hooked)` /
  `... Off ([Window] CutsceneShift=Off) ...` / `widescreen: unexpected bytes at XXXXXXXX (...): the cut-scene lens shift
  is off ...` / `widescreen: the cut-scene lens shift could not be installed ...`.
- each cut-scene crop with a shift, at its end: `widescreen: cut-scene lens shift +0.000 .. +0.051: N room / prop and M
  shadow projection(s) took the bodies' shift`; `ANOMALY widescreen: a cut-scene had a lens shift but no room / prop
  projection took it ...` if N = 0.

- start (1c): `widescreen: the view frustum outside cut-scene crops: widened by 1 / zoom ... ([Window] FrustumWide=1;
  0041D111)`; once, at the first widened frustum: `widescreen: the view frustum widened to the drawn view (zoom Z: built
  with fov F rad for the camera's f)`.

#### Known limits
- With All, the rooms of a bars scene sit lower by the shift than in v3.61 / v3.62 (the picture is now exactly the
  vanilla one between the bars, as WS361 designed it); never seen in game before v3.63.
- Only the game can show the result; the cause and the fix are proven from the decompilation and the native test.
- 1c: no reader of the frustum's planes / corners (cam+0x120 / +0x1A0) was found statically; the models (0x4280E0)
  and map pieces (0x422E40) cull by their projection matrices, which already follow the zoom. So 1c may change nothing
  visible; the walk along a wall at 32:9 with FrameMode=0 decides whether any edge pop-in was there.

### HB363 (w3_henry): Henry's body in Room 302

### README text for v3.63.0 (HB363, w3_henry)

#### History line
- **v3.63.0 (HB363):** Henry's first-person body in Room 302 no longer flickers or vanishes while he walks, and Room 302
  no longer flickers with it. The "scene camera" check compared the camera being drawn with the newest camera handed on,
  but the game draws the one handed on a frame earlier (its camera task runs before the player task), so every frame his
  eye moved more than 1 unit the body was hidden and the near plane jumped between 12 and 50. The check now accepts any
  of the last four cameras handed on, as Playable Eileen does for Eileen. Both hosts (through Playable Eileen 1.26+ and
  Refined's own sites), every frame rate. The Room 302 visit line in SH4Refined.log now also says which camera was drawn
  and how often the near plane changed.

#### Settings rows changed
None (no ini key, value or default changes; no Options words).

#### Known limits
- A peephole, door viewer or event shot that begins its camera in a later task group than the player's is seen one
  frame later (as in v3.62).

### WP363 (w5_window): Stretch Panes

### README text for WP363 (v3.63.0, w5_window)

#### History line (for the v3.63.0 entry)
**WP363** Room 302's window look-out at the full pan with one post at each end (QA 5, "Stretch Panes"): past 4:3 the
window frame is drawn wider, only its plain glass middle widened (texels 56 .. 184 of 256) and its posts moved out, so
at both stock pan ends one post sits at the screen edge; no repeated post, no black, nothing opaque stretched (16:9 1199,
21:9 1426 / 1438, 32:9 1881 canvas units, stock 1024). No exe byte: the glass and post batches are rewritten in
Menus43's flush hook (0x564210) by return address (0x54C897; 0x54C9A3 / 0x54CA77 / 0x54CB3D / 0x54CBF3) while the
look-out's draw hook (0x54CC10) arms it, behind texture (md5 key) and geometry checks; any failure gives v3.62's drawn-on
post for that frame. Hidden `[Window] WindowViewPan` = Stretch (new default) / Full / Frame.

#### Changed settings row
| `[Window] WindowViewPan` | (absent) Stretch | v3.63.0, hidden: Stretch = Room 302's window look-out pans the stock +-1 at every shape, the frame drawn wider (only the glass's plain middle) so one post sits at each screen edge at the pan ends; Full = v3.62's look (the frame's post drawn on beyond its end); Frame = v3.61's pan held inside the frame. Also 2 / 1 / 0. Needs WindowViewWide=1 and Menus43=1. |

#### Known limits
- At 4:3 (or narrower) nothing changes (the stock frame).
- The window is wider than at 4:3 (1.17x at 16:9, 1.84x at 32:9); its glass smudge is spread over the wider middle
  (a plain 22 % smudge, no visible stretch).
- A modded `tw_cars.bin` (other frame textures) or a frame drawn off-screen gets v3.62's drawn-on post (logged).
- With Menus43=0 the frame is stretched full width as before (the wide look-out is off).

### HW363 (w6_hud): HUD Width

### README text for v3.63 (HW363: HUD Width)

#### History line (v3.63.0)

- **HUD Width** (Options > Interface > HUD Width; aspect research stage 4, the user's choice): on a wide screen the HUD
  can stay in the 4:3 middle (4:3, the default: as before), sit at the edges of a centred 16:9 box (16:9) or at the
  screen's edges (Full). The health gauge and charge pie, Room 302's eye icon, Refined's curse rings and Playable
  Eileen's health plus and ring move out at their own size; the item belt, text, the quick save note and subtitles stay
  centred; menus, memos, maps and full-screen pictures stay 4:3. At 16:10 / 16:9 the 16:9 box is the whole screen. No
  exe byte: it runs inside the Menus43 sprite / flush hooks and the HUD call 0x4EFBFD. (HW363)

#### Settings rows

| Section | Key | Values | Default | What |
|---|---|---|---|---|
| [Window] | HudWidth | 4:3, 16:9, Full (also 0 / 1 / 2, 43, 169) | 4:3 | Options > Interface > HUD Width: where the HUD's side pieces sit in shapes wider than 4:3. An unknown word reads as 4:3 (logged). The row is gone since v3.63.3: the key is hidden and not added. |

#### Known limits

- Playable Eileen's curse ring places its centre by the 2D squeeze, so with 16:9 / Full it spreads outward rather than
  hugging the screen's edge (at 32:9 Full it sits about 160 canvas units from the right edge); Refined's small ring stays
  beside it. A later Playable Eileen can anchor it to the edge (spec in staging/v363_feedback/w6_hud/BUILD_NOTES.md).
- Playable Eileen's plus follows the box only with its `[HUD] Aspect=Auto` (the default); with a fixed Aspect it keeps
  the 4:3 place (logged), since moving it would widen it.
- Needs Menus43 (`[Window] Menus43=1`, the default); without it the HUD is stretched as the game draws it and the row is
  grey.

### WS363 (w4_wide): Wide Sides on the Options pages

### README text for v3.63 WS363 (Wide Sides)

#### History line

- v3.63.0 WS363: Wide Sides on the Options menu (QA 3 / QA 6). The title / Options / Button Config backdrop and the
  Load Game screen now get both sides at every shape (16:10 .. 32:9), the pause's Options included: v3.62 measured
  those pictures before the game's flush added its screen offset, so it drew no left side and its right side off the
  screen, and the paused room showed beside the 4:3 Options picture. By the user's decision of 2026-11-29 (the aspect
  research), every side is now plain black until a picture has its own Wide Art (a later round): Wide Sides defaults
  to Black for menus and cut-scenes, v3.62's Ambient default in an ini moves to Black once, Ambient stays a hidden
  value. The Display > Wide Sides row stays, grey on Black ("Black: plain black; Wide Art comes with its pack.").

#### Settings rows (changed)

| Key | Values | Default |
|---|---|---|
| `[Window] MenuSides` | `Black` / `Ambient` (hidden: v3.62's mirrored, darkened edge); `0` / `1` read too | **Black** (was Ambient; v3.70.1: FullWidth) |
| `[Window] CutsceneSides` | `Black` / `Ambient` (hidden: v3.62's mirrored, blurred, darkened edge); `0` / `1`, `Off` / `On` read too | **Black** (was Ambient) |
| `[Window] WideSidesV` | hidden marker, written `363` once: before it, `Ambient` in either key (v3.62 wrote it itself) becomes `Black` with a log line; after it, `Ambient` is kept | (written by v3.63) |

Unchanged: hidden `[Window] MenuBackdrop` (Sides / Stretch), `[Window] MenuPillars`.

#### Known limits

- The sides are black: the hard edge at the 4:3 picture stays until per-picture Wide Art exists (aspect research,
  stage 2).
- The black strips beside the title / Options grid fade with the grid's own alpha (as v3.62 designed); while the
  Options backdrop fades in or out from the pause, the paused room can show through them for those frames.
- Films keep Menus43's black sides; peepholes keep their mask.

### WA363 (w7_wideart): Wide Art

### README text for v3.63 WA363 (Wide Art)

#### History line

- v3.63 WA363: **Wide Art.** Full-screen pictures can now continue into the sides of a wide screen with more of
  their own art (the 4:3 picture untouched in the middle, the new art beside it, drawn as one picture: no seam, no
  stretch, no mirror, no blur). The art ships with the mod in `SH4Refined\data\widescreen\` (one file per picture, named
  by the picture's texture key, plus `manifest.tsv`); the first picture is the Options / Button Config hallway. A
  picture without its Wide Art keeps plain black sides; cut-scenes keep black sides. Display > Wide Sides is live
  again: Wide Art (default) / Black. While Wide Art shows, the menu is clipped to its 4:3 box so nothing drawn past
  it shows over the art.

#### Settings rows (changed)

| Key | Values | Default | Notes |
|---|---|---|---|
| `[Window] MenuSides` | `WideArt`, `Black` (also `Ambient`, hidden; `2` / `0` / `1`) | `WideArt` (v3.70.1: FullWidth) | Options > Display > Wide Sides. v3.62's own `Ambient` moves to `WideArt` once (marker `[Window] WideSidesV=363`). |
| `[Window] CutsceneSides` | `Black` (also `Ambient`, hidden) | `Black` | No longer written by the Wide Sides row: cut-scenes stay black. |
| `[Window] WideArtFolder` (hidden) | a folder, relative to the game folder or a full path | `SH4Refined\data\widescreen` | Where the Wide Art pack is read from. |
| `[Window] WideArtClip` (hidden) | `1` / `0` | `1` | The 4:3 clip of the menu while Wide Art shows. |

#### Known limits

- Wide Art ships for 38 pictures (2026-11-29): the title, Options / Button Config, Game Over, the save screen, the item
  box, the Konami logos, the dial and phone, the town, the shirt and 26 memos, letters and books. The results screens,
  the opening collage and the overlay layers keep black sides until a later art pass.
- The art covers up to 32:9 (S 2.67); a wider shape gets black sides for that picture.
- The first time a picture is seen its art is read in the background: its sides are black for a frame or two.
- Up to three Wide Art textures are kept (4 MB each, plus Direct3D's system copy); one not shown for 30 s is let go.
- The art is derived from the game's own pictures (outpainted with the middle locked); it is not part of the game.

## Options pages (v3.55.0)

The Options layout plan (`staging/options_layout/PLAN.md`) is complete: rounds R1 - R4 (v3.53.0, v3.54.0) and R5 + R6
(v3.55.0) put every row on its plan page, the game's own rows too. No ini key, written value or save byte changes.

The page cycle (Q / E, the page arrows, or a click on a name in the strip under the title): **Display, Controls,
Interface, Sound, Effects, Gameplay**. A `>` row is a folder (blue, with a triangle): Enter, or a mouse click anywhere
on the row (its name, the triangle, the value column), opens its page (v3.56.0; Enter only before); Brightness, Gamma
and Buttons open the game's own screens the same way. Back (Enter or a click on it, Cancel, or a page key) goes back to
the row that opened it. Controls > Camera > Steering is the one third level. No page has more than 10 rows (Effects 11 since v3.58.0). Every value
has its own line under the rows ("Value: what it does."; v3.56.0); a value that is a number (sizes, degrees, distances,
percentages) shows the row's line, which names its scale.

A hidden `[Options] StockMoves=0` (not written to the ini) puts the game's own rows back on their v3.54.0 places
(the sound three on Display, the first-person three on Controls, the Subtitles / Film Grain / Shadows switches and
Blood Colour on Interface; Renderer on Effects, Menu Font and Start-Up in Interface > Menus).

### The settings, page by page

Values: the default in bold, the ini word in brackets where the screen word differs. "Was" = where the row was in
v3.51 - v3.53 (the plan's "Today" column, under its old name).

#### Display (top page 1)

| Row | Values | ini / save | Was |
|---|---|---|---|
| Resolution | 640x480, **1024x768**, 1280x960, 1600x1200, 2048x1536, 2880x2160 | cfg+0x20 (stock) | Option 1 > Resolution |
| Aspect Ratio | **4:3**, 16:10, 16:9, 21:9, 32:9 | cfg+0x21 (shape + 1) | Option 4 > Aspect Ratio |
| Display Mode | **Windowed**, Borderless | [Window] Borderless; cfg+0x22 | Option 4 > Display Mode |
| Monitor | **Main**, Second, Third, Fourth, Fifth (v3.64.0; was Display 5; the ini keeps the device name) | [Window] Monitor / MonitorName / MonitorPath; cfg+0x23 | Option 4 > Monitor (v3.62.0: always shown, grey with one monitor) |
| Frame Rate | **30**, 60, 120, 180 | [Window] FrameRate | Option 4 > Frame Rate |
| Frame Pacing | **Off**, Even (v3.70.0) | [Window] FramePacing | (new in v3.70.0; Even holds only in play above 30 fps; grey ("Needs a Frame Rate above 30 in true frames.") otherwise) |
| Renderer | **Direct3D 11**, Direct3D 12, Stock, Custom, Unavailable | dgVoodoo.conf (copied from SH4Refined\data\dgVoodoo at Exit Yes) | Option 4 > Renderer |
| Wide Screen > | opens **Display > Wide Screen** (v3.70.1: Cutscenes, Movies, Menus; v3.69.0: Cut-scene View, Movies, Menu Sides) | | (new in v3.69.0; with `[Options] StockMoves=0` on Sound, after Renderer) |
| Brightness > | the game's screen | cfg+0x10 / +0x15 | Option 1 > Brightness |
| Gamma > | the game's screen | cfg+0x1C | Option 1 > Gamma |
| Exit | | | the game's Exit |

#### Display > Wide Screen (v3.69.0)

| Row | Values | ini / save | Was |
|---|---|---|---|
| Cutscenes | Original (ini `Original`), Zoom (ini `Zoom`; `Vanilla` read), **Full Width** (ini `FullWidth`; `Wide` read) | [Window] CutsceneView | Display > Cut-scene View (new in v3.61.0 as Vanilla Frame / Wide + Bars) |
| Movies | Original, Zoom, **Full Width** (v3.70.1; was Zoom) | [Window] Movies (Original / Zoom / FullWidth; Pillarbox / Fill read too) | (new in v3.69.0) |
| Menus | Wide Art (ini `WideArt`), Black, **Full Width** (ini `FullWidth`, v3.70.1) | [Window] MenuSides (v3.63.0: the menus only; cut-scenes keep [Window] CutsceneSides, Black) | (new in v3.62.0 as Wide Sides, renamed Menu Sides in v3.64.0; with `[Options] StockMoves=0` on Sound, after Cut-scene View; v3.63.0 Wide Art, WA363) |
| HD Pictures > | opens Wide Screen > HD Pictures (v4.7.0; v4.8.0: + the last four): Health Bar, Maps, Memos, Menu Backgrounds, Item Pictures, each **HD**, Original | [HDPictures] HealthBar, [HDPictures] Maps, [HDPictures] Memos, [HDPictures] Menus, [HDPictures] Icons | (new) |
| Back | | | |

#### Controls (top page 2)

| Row | Values | ini / save | Was |
|---|---|---|---|
| Default Speed | **Walk** (ini `0`), Run (ini `1`) | cfg+0x18 | Option 2 > Default Control |
| Vibration | Off, **Low**, Medium, High | cfg+0x0B + [Input] Vibration | Option 2 > Vibration |
| Analog Movement | **Off**, On | [Input] OmniMove | Option 2 > Omni-Directional Movement |
| World FOV | **Default**, 60, 65, 70, 75, 80, 85, 90, 95, 100, 105, 110, 115, 120 | [Window] FOV (0 = Default) | Option 4 > 3rd Person FOV (v3.64.0: was Controls > Camera > Field of View) |
| Room 302 FOV | **Default**, 100, 105, 110, 115, 120 | [Window] FOVFirstPerson | Option 4 > 1st Person FOV (v3.64.0: was Controls > Room 302 > Field of View) |
| Buttons > | the game's screen |  | Option 2 > Button Config |
| Camera > | opens **Controls > Camera** | | Option 6 > Camera + pause Extra Menu > Camera |
| Room 302 > | opens **Controls > Room 302** | | Option 4 > Room 302 + Option 2 first-person rows |
| Exit | | | the game's Exit |

#### Controls > Camera

| Row | Values | ini / save | Was |
|---|---|---|---|
| Camera Mode | **Game** (ini `0`), Shoulder (ini `1`) | [Camera] Enable | Option 6 > Camera (v3.64.0: was Camera) |
| Distance | **800** | [Camera] Distance (0-1000 step 25) | pause > Extra Menu > Camera > Distance |
| Side | Left 150, Left 25, **Centre**, Right 25, Right 150 | [Camera] Side (steps of 25) | pause > Camera > Side |
| Height | **330** | [Camera] Height (150-400 step 10) | pause > Camera > Height |
| Tilt Down | **17** | [Camera] TiltDown (0-40) | pause > Camera > Tilt down |
| Fixed Angles | **Off**, On | [Camera] FixedCameras | pause > Camera > Fixed cameras |
| Steering > | opens **Controls > Camera > Steering** | | pause > Camera (rows 5-10) |
| Back | | | "Back to Controls." |

#### Controls > Camera > Steering

| Row | Values | ini / save | Was |
|---|---|---|---|
| Turn Speed | **0.1** | [Camera] TurnSpeed (0.02-0.3) | pause > Camera > Turn speed |
| Tilt Speed | **0.1** | [Camera] TiltSpeed (0.02-0.3) | pause > Camera > Tilt speed |
| Invert Turn | **Off**, On | [Camera] InvertX | pause > Camera > Horizontal invert |
| Invert Tilt | **Off**, On | [Camera] InvertY | pause > Camera > Vertical invert |
| Mouse Camera | Off, **On** | [Camera] MouseCamera | (new in v3.84.0; the mouse turns and tilts the camera as well as I / J / K / L and the stick; grey with the other Steering rows when the camera is not ours) |
| Mouse Sensitivity | 1 .. 20, **6** | [Camera] MouseSensitivity | (new in v3.84.0; shows its number; grey while Mouse Camera is Off, "Needs Mouse Camera on."; a held arrow repeats) |
| See Through Walls | Off, Small, **Wide** | [Camera] SeeThrough | (new in v3.89.0; what stands between the shoulder camera and you fades away, since v3.91.2 as whole objects; since v4.7.0 a floor or stair you can step on stays; grey with the other Steering rows when the camera is not ours) |
| Wall Zoom | Off, **On** | [Camera] WallZoom | pause > Camera > Wall zoom |
| Wall Margin | **50** | [Camera] WallMargin (0-200 step 10) | pause > Camera > Wall margin |
| Back | | | "Back to Camera." |

#### Controls > Room 302

| Row | Values | ini / save | Was |
|---|---|---|---|
| Look Down | Game, 60, 65, 70, 75, 80, **85** | [Room302] LookDownLimit | Option 4 > Room 302 > Look Down |
| Look Up | Game, 35, 45, 60, 70, 80, **85** | [Room302] LookUpLimit | Option 4 > Room 302 > Look Up |
| Look Smoothing | Off, 0.5, **1**, 1.5, 2 | [Room302] LookFeel | Option 4 > Room 302 > Look Feel |
| Invert Look | **Off** (ini `Normal`), On (ini `Reverse`) | cfg+0x16 | Option 2 > First Person Camera |
| Head Bob | Off, Slight, **Full** (ini `On`) | cfg+0x08 | Option 2 > Head Motion |
| Turn or Strafe | **Turn** (ini `Rotate`), Strafe (ini `Sideways`) | cfg+0x17 | Option 2 > First Person Movement |
| Walk Speed | 0.5, **0.65**, Game, 1.2 | [Room302] WalkSpeed | Option 4 > Room 302 > Walk Speed |
| Henry's Body > | the page below | | (new in v3.62.0) |
| Eileen's Body > | the page below Henry's (with Playable Eileen only) | | (new in v3.94.0) |
| Back | | | "Back to Controls." |

#### Controls > Room 302 > Henry's Body (v3.62.0)

| Row | Values | ini / save | Was |
|---|---|---|---|
| Show Body | Off, **On** | [Room302] HenryBody (0 / 1) | (new; v3.64.0: was First Person Body) |
| Hide Head | Off, **On** | [Room302] HenryHideHead (0 / 1) | (new) |
| Eye Height | Game (300), 312, 322, **332**, 342, 352 | [Room302] HenryEyeHeight (0 = the game's) | (new) |
| Camera Ahead | **0**, 5, 10, 15, 20, 30, 40 | [Room302] HenryBodyBack | (new) |
| Body Down | -10, -5, **0**, 5, 10, 20 | [Room302] HenryBodyDown | (new) |
| Near Clip | Game (50), 4, 8, **12**, 20, 30 | [Room302] HenryNearClip (0 = the game's) | (new) |
| Henry's Hand (v3.100.0) | **Off**, On | [Room302] HenryReach (0 / 1) | (new) |
| Back | | | "Back to Room 302." |

With Playable Eileen older than 1.26 the rows are grey ("Needs Playable Eileen 1.26 or later.").

#### Controls > Room 302 > Eileen's Body (v3.94.0)

| Row | Values | ini / save | Was |
|---|---|---|---|
| Show Body | Off, **On** | [Room302] EileenBody (0 / 1) | Playable Eileen's Show Body |
| Hide Head | Off, **On** | [Room302] EileenHideHead (0 / 1) | Playable Eileen's Hide Head |
| Eye Height | Game (300), 282, 292, 302, 312, **322**, 332, 342, 352, 360 | [Room302] EileenEyeHeight (0 = the game's) | Playable Eileen's Eye Height |
| Camera Ahead | **0**, 5, 10, 15, 20, 30, 40 | [Room302] EileenCameraAhead | Playable Eileen's Camera Ahead |
| Camera Feel | 0, 0.25, 0.5, 0.75, **1**, 1.25, 1.5, 1.75, 2 | [Room302] EileenFeel | Playable Eileen's Camera Feel |
| Arm Reach | Off, **On** | [Room302] ArmReach (0 / 1) | Playable Eileen's Arm Reach (v3.98.0, with Playable Eileen v1.45.0 or newer) |
| Arm Reach Near | 0, 0.2, **0.35**, 0.5, 0.75, 1 | [Room302] ArmReachNear | Playable Eileen's [Room302] ArmReachNear (v3.98.0) |
| Arm Reach Delay | 0, 0.2, 0.35, **0.5**, 1, 1.5 | [Room302] ArmReachDelay | Playable Eileen's [Room302] ArmReachDelay (v3.98.0) |
| Analog Walk (v3.98.0) | Off, **On** | [Room302] EileenPadAnalog (0 / 1) | Playable Eileen's [Room302] PadAnalog (no row) |
| Back | | | "Back to Room 302." |

A value from the ini between the listed ones is kept; the row shows the nearest one, and the first press goes to the next.
The page is there only with Playable Eileen.

#### Interface (top page 3)

| Row | Values | ini / save | Was |
|---|---|---|---|
| Language | **English** | cfg+0x11 | Option 3 > Language |
| Menu Words | **English**, then each installed pack with `text\refined.txt` | `[Options] MenuWords` | (new in v3.95.0) |
| Health Gauge | Always (ini `Off`), **Auto Hide** (ini `On`) | cfg+0x09 | Option 3 > Hide Gauge |
| Item Icons | Always (ini `Off`), **Auto Hide** (ini `On`) | cfg+0x0A | Option 3 > Hide Icon |
| HUD > | opens **Interface > HUD** | | (new in v3.86.0; Health Bars > and Curse Meter moved into it) |
| HUD Width | **4:3**, 16:9, Full | [Window] HudWidth | (new in v3.63.0, HW363; the row is gone since v3.63.3; with `[Options] StockMoves=0` in Menus after Start-Up) |
| Menu Font | **Stock**, EB Garamond, Cormorant (ini `CormorantGaramond`), Crimson (ini `CrimsonText`), Custom | [Textures] MenuFont | Option 1 > Menu Font |
| Title Menu | **Full**, No Word, Stock | [Interface] TitleMenu | (new in v3.112.0; with `[Options] StockMoves=0` in Menus, before Start-Up; without Playable Eileen only Full and Stock) |
| Start-Up | Full, **Skip Logos**, Fast | [Window] Opening | Option 4 > Opening |
| Subtitles > | opens **Interface > Subtitles** | | Option 3 > Subtitles (+ Enter: Subtitle Style) (v3.64.0: moved down, after Start-Up) |
| Pause Menu > | opens **Interface > Pause Menu** | | Option 6 (Extra Menu) rows 0-6 |
| Exit | | | the game's Exit |

#### Interface > HUD (v3.86.0)

The defaults are a new install's. An `SH4Refined.ini` without `[HUD]` keeps the look it had: Stock, Stock belt colours, Eye
(or takes the HUD settings of Playable Eileen's ini over once, for Henry too; her ini is only read, never written). A new
install beside a set-up Playable Eileen takes hers over as well.
Size, Opacity, Charge Ring and Regen Effect are grey with HUD Style Stock while Health Bar is Original ("Needs Health Bar HD."); before v4.7.0 they were always grey with Stock.

| Row | Values | ini / save | Was |
|---|---|---|---|
| HUD Look (v3.91.0) | **Own**, Clean, Classic, Blood, Night | [HUD] Look | (new) |
| HUD Style | Stock, **Glass**, Grunge, Abstract, Flat | [HUD] Style | Playable Eileen pause menu > HUD > Style |
| Colours > | opens **HUD > Colours** | | |
| Size | 50 %, 75 %, **100 %**, 125 %, 150 %, 175 %, 200 % | [HUD] Size | (Playable Eileen) |
| Opacity | **100 %**, 90 % .. 10 % | [HUD] Opacity | (Playable Eileen; Right raises the value) |
| Charge Ring | Off, Charging, **On** (v3.90.0; before: Always, Charging, Off) | [HUD] ChargeRing | (Playable Eileen's Chain Ring; Off is new) |
| Regen Effect | Off, **Healing**, On (v3.90.0; before: Off, On, Always) | [HUD] RegenEffect | (Playable Eileen) |
| Curse Meter | Off, With Curse, **Always** | [Gameplay] CurseMeter | Interface > Curse Meter (On is Always now; the ini's old `Companion` reads on) |
| Examine Icon | Eye, **Hand** | [HUD] ExamineIcon | (Playable Eileen's Room 302 Icon) |
| Health Bars > | opens **HUD > Health Bars** | | Interface > Health Bars |
| Back | | | |

#### HUD > Colours (v3.86.0)

Health, Outline and Ring show each word in its own colour, and are grey with HUD Style Stock while Health Bar is Original (before v4.7.0 always with Stock).

| Row | Values | ini / save | Was |
|---|---|---|---|
| Health | **Pink**, Cyan, Gold, Red, Green, Silver | [HUD] Colour | (Playable Eileen) |
| Outline | **Pink**, Cyan, Gold, Red, Green, Silver | [HUD] ColourLine | (Playable Eileen) |
| Ring | **Pink**, Cyan, Gold, Red, Green, Silver | [HUD] ColourRing | (Playable Eileen) |
| Belt Colours | Stock, **By Type** | [HUD] BeltColours | (Playable Eileen) |
| Weapon Cursor (v3.91.0) | Pink, Cyan, Gold, Red, Green, Silver, **White**, Blue (grey while Belt Colours is Stock) | [HUD] WeaponCursor | (new) |
| Item Cursor (v3.91.0) | Pink, Cyan, Gold, Red, Green, Silver, White, **Blue** (grey while Belt Colours is Stock) | [HUD] ItemCursor | (new) |
| Back | | | |

#### HUD > Health Bars

| Row | Values | ini / save | Was |
|---|---|---|---|
| Health Bars | **Off**, Target (ini `Locked Target`), All (ini `All Near`) | [Gameplay] EnemyHealthBars | Interface > Enemy Health (v3.83.0: All Near shows as All; the ini words stay) |
| Opacity | **100 %**, 90 % .. 10 % (ini `100` .. `10`) | [Gameplay] HealthBarOpacity | (new in v3.83.0; grey while Health Bars is Off; v3.84.0: Right raises the value, Left lowers it; before, Right lowered it) |
| Placement | **Enemy**, HUD | [Gameplay] HealthBarPlacement | (new in v3.83.0; grey while Health Bars is Off; v3.84.0: with HUD each bar keeps its row until you leave the room, open a menu or change Health Bars / Placement; a death leaves a gap, a new enemy takes the first free row) |
| Back | | | |

#### Interface > Subtitles

| Row | Values | ini / save | Was |
|---|---|---|---|
| Subtitles | Off (ini `0`), **On** (ini `1`) | cfg+0x12 | Option 3 > Subtitles (stock On / Off) |
| Size | Small, **Normal**, Large, Huge | [Subtitles] Size | Subtitle Style > Size |
| Colour | **White**, Yellow, Cyan, Green, Red, Pink, Orange, Amber, Ice Blue | [Subtitles] Colour | Subtitle Style > Colour |
| Edge | None, **Shadow**, Outline, Both (ini `Outline+Shadow`) | [Subtitles] Edge | Subtitle Style > Edge |
| Box | **None**, Translucent, Solid | [Subtitles] Box | Subtitle Style > Box |
| Appear | **None**, Typewriter, Fade In, Wave, Glitch, Blood Drip, Embers | [Subtitles] Effect | Subtitle Style > Effect |
| Vanish | **None**, Fade Out, Burn Out, Paper Peel | [Subtitles] Exit | Subtitle Style > Exit |
| Back | | | "Back to Interface." |

#### Interface > Pause Menu

| Row | Values | ini / save | Was |
|---|---|---|---|
| Save Game | Hidden (ini `0`), **Shown** (ini `1`) | [ExtraMenu] Save | Option 6 > Save Game |
| Load Game | Hidden (ini `0`), **Shown** (ini `1`) | [ExtraMenu] Load | Option 6 > Load Game |
| Storage Chest | Hidden (ini `0`), **Shown** (ini `1`) | [ExtraMenu] Chest | Option 6 > Storage Chest |
| Quick Save | Hidden (ini `0`), **Shown** (ini `1`) | [ExtraMenu] QuickSave | Option 6 > Quick Save |
| Quick Load | Hidden (ini `0`), **Shown** (ini `1`) | [ExtraMenu] QuickLoad | Option 6 > Quick Load |
| (no row since v3.119.0) Eileen | Hidden (ini `0`), **Shown** (ini `1`) | [ExtraMenu] Eileen | Option 6 > Eileen Outfit (v3.55.0: Eileen Outfit) |
| Save Banks | Off, **On** | [SaveBanks] Enabled | Option 6 > Save Banks |
| Back | | | "Back to Interface." |

v3.119.0: the pause menu's Extra Menu is called **Submenu**. The pause menu: Resume, Submenu, Options, **Quick Save, Quick Load**, Map, Scrap Book, Quit To Title. The Submenu: Save Game, Load Game, Floating Menu, Storage Chest, **Camera Settings** (was Camera), Back. The row Eileen (her outfit) is gone from it, also with `[ExtraMenu] Eileen=1`; her outfit is in the floating menu, tab Eileen (Her Outfit, or Companion Outfit with Playable Eileen).

v3.87.0: the Submenu has the row Floating Menu. It has no switch here; `[Menu] Enabled=0` takes it away together with the menu.

v3.88.0: samples in Options: Curse Meter on the page HUD, the game's own gauge with HUD Style Stock on the pages HUD and Colours, and three figures with health bars on the page Health Bars.

#### Sound (top page 4)

| Row | Values | ini / save | Was |
|---|---|---|---|
| Sound Mode | Mono, **Stereo**, Headphones, Surround | cfg+0x0C (stock 0/1/2) + [Sound] Mode | Option 1 > Sound (+ v3.52's mode) |
| Stereo Width | **100 %**, 90 %, ..., 0 % | [Sound] Width (0..100, steps of 10) | v3.52 Option 1 > Sound > Stereo Width (v3.64.0: now under Sound Mode) |
| Music Volume | **10** | cfg+0x0D | Option 1 > BGM Volume |
| SFX Volume | **10** | cfg+0x0E | Option 1 > SE Volume |
| Room Reverb | Off, **On**, Strong | [Sound] Reverb | v3.52 Option 1 > Sound > Room Reverb |
| Night Mode | **Off**, Low, High | [Sound] NightMode | v3.52 Option 1 > Sound > Night Mode |
| Background | **Mute**, Play | [Sound] Background | (new in v3.56.0) |
| Audio Device | **Default**, each sound device by a short name (listed at run time) | [Sound] Device ({GUID} or Default) + DeviceName | (new in v3.60.0) |
| Exit | | | the game's Exit |

#### Effects (top page 5)

| Row | Values | ini / save | Was |
|---|---|---|---|
| Filter | **None**, Vivid, Vignette, Sepia, Red Remains, CRT, Old Film, Rust (ini `Otherworld Rust`), Memo Sketch, Night Vision, Night Mono (ini `Night Vision Mono`), Thermal Vision (ini `Thermal`), Spirit Vision, Infrared Vision (ini `Infrared Film`) | [ScreenEffects] Filter | Screen Effects > Filter (v3.80.0: 14 filters in kinds; Red Remains, Infrared Film, Rust and Memo Sketch are new; v3.81.0: Infrared Film is now Infrared Vision, a special vision, last in the list; an old `Infrared Film` ini keeps working and is never rewritten) |
| Filter Strength | Low, Medium, **High**, Ultra (v3.83.0: the six special filters always use Ultra; the row then shows Ultra, is locked and the ini is untouched) | [ScreenEffects] FilterStrength (+ FilterStrengthV) | (new in v3.58.0; v3.15's Screen Effects > Filter Strength) |
| Toggle Vision | **Off**, Night Vision, Night Mono (ini `Night Vision Mono`), Thermal Vision (ini `Thermal`), Spirit Vision, Infrared Vision (v3.81.0; ini `Infrared Vision`) | [Gameplay] SpiritKey (the old On reads as Spirit Vision) | (v3.80.0: was Spirit Key on Gameplay > Powers > Spirit Key) |
| Bloom | **Off**, Low, Medium, High, Ultra | [ScreenEffects] Bloom | Screen Effects > Bloom (v3.81.0: Night Vision, Night Mono and Infrared Vision have their own glow that adds to Bloom and works with Bloom Off) |
| Colour Grade | **Off**, PS2, Otherworld, Apartment, Bleach | [ScreenEffects] Grading | Screen Effects > Colour Grading |
| Otherworld Lens | **Off**, On | [ScreenEffects] Lens | Screen Effects > Otherworld Lens (v3.80.0: reacts to the nearest ghost's distance; v3.81.0: with the lens On every ghost is unseen while far away and fades in as you come near, see "Details for v3.81.0"; v3.82.0: the preview shows the lens on the ghost in the picture) |
| Film Grain > | opens **Effects > Film Grain** | | Option 3 > Noise Effect (+ Enter: Screen Effects rows 0-2) |
| Depth of Field > | opens **Effects > Depth of Field** (v3.83.0: the Fog rows moved to Environment) | | v3.58.0 (was the rows Depth of Field and Blur Strength) |
| Shadows > | opens **Effects > Shadows** | | Option 3 > Realtime Shadow (+ Enter: Shadows page) |
| Environment > | opens **Effects > Environment** | | (new in v3.80.0 as Setup; renamed in v3.83.0) |
| Exit | | | the game's Exit |

#### Effects > Environment (v3.80.0 as Setup; renamed in v3.83.0)

| Row | Values | ini / save | Was |
|---|---|---|---|
| Fog > (v3.84.0) | opens **Effects > Environment > Fog** | | (the five fog rows moved there from this page) |
| Darkness (v3.81.0; new in v3.91.0; a bar since v4.7.0) | **0 %** to 100 % in steps of 5 (0, 20, 40, 60, 80, 100 % are the old Off, Low, Medium, High, Ultra, Pitch Black) | `[ScreenEffects] DarkLevel` | (the old key `Darkness` counts only while there is no `DarkLevel`; it is never written; not the Shadows page's Shadow Darkness; not under Thermal Vision, Night Vision, Night Mono and Infrared Vision) |
| Lantern (v3.91.0) | **Off**, On (grey while Darkness is Off; the old Short and Long are read as On with 4 and 7 m) | `[ScreenEffects] Lantern` | (new) |
| Lantern Range (v4.7.0) | 2 to 12 m in steps of 0.5, **4 m** (grey while Darkness or Lantern is Off) | `[ScreenEffects] LanternRange` | (new) |
| Lantern Brightness (v4.7.0) | 25 to 200 % in steps of 5, **100 %** (grey while Darkness or Lantern is Off) | `[ScreenEffects] LanternBright` | (new) |
| Lantern Shadows (v3.112.0) | **Off**, On (walls, furniture and figures stop the Lantern's light; costs graphics power; grey while Darkness or Lantern is Off, and when it gave up for this session) | `[ScreenEffects] LanternPass` | (new; a hidden key since v3.91.3) |
| Vision Duration | Off, 10 s, 20 s, **30 s**, 60 s (grey with "Needs Toggle Vision on." while Toggle Vision is Off) | [Gameplay] SpiritDuration (Off / 10 / 20 / 30 / 60) | Gameplay > Powers > Spirit Key > Duration |
| Vision Cooldown | Off, 5 s, **10 s**, 30 s, 60 s (grey the same way) | [Gameplay] SpiritCooldown (Off / 5 / 10 / 30 / 60) | Gameplay > Powers > Spirit Key > Cooldown |
| Cutscene Filter | Off, **On** | [ScreenEffects] Cutscenes | Effects > Cut-scene Filter |
| Preview | Off, On (ini `Stock`), **Live** | [ScreenEffects] Preview | Effects > Preview |
| Back | | | "Back to Effects." |

#### Effects > Environment > Fog (v3.84.0; made new in v3.89.0)

| Row | Values | ini / save | Was |
|---|---|---|---|
| Fog (v3.80.0; the kinds v3.89.0) | **Off**, Mist, Low Mist, Rolling Fog, Smog, Ash, Rust Haze, Black Fog, Custom | `[ScreenEffects] FogType` | (until v3.88.0: Off, Low, Medium, High, Ultra, Thick in `[ScreenEffects] Fog`; what you had becomes Custom once, Off stays Off) |
| Density (v3.84.0; was Fog Density) | Low, **Medium**, High, Ultra | `[ScreenEffects] FogWeight` | (grey while Fog is Off; v3.89.0: how far you can see past the character: about 25, 10, 4 to 5, or 1 to 2 metres; until v3.88.0: Low, Medium, High, Very High, Closest in `[ScreenEffects] FogDensity`) |
| Colour (v3.84.0; was Fog Colour) | **By Type**, World, Grey, White, Black, Brown, Green, Blue, Red | `[ScreenEffects] FogTint`; for Custom `[ScreenEffects] FogColour` (**World**) | (grey while Fog is Off; v3.89.0: By Type is the kind's own colour; Custom has its own colour, without By Type) |
| Complex Fog (v3.83.0; was Fog Style, v3.81.0) | **Off**, On | `[ScreenEffects] FogStyle` (Off = `Simple`, On = `Complex`; the ini words are unchanged) | (v3.89.0: grey unless Fog is Custom; v3.84.1: drifts in two slow layers) |
| Scatter (v3.84.0; was Fog Scatter) | **Off**, Low, High | `[ScreenEffects] FogScatter` | (v3.89.0: grey unless Fog is Custom; v3.86.0: Low and High work now, a soft glow round nearby lamps; they did nothing in v3.84.0 to v3.85.0; v3.84.0: Low / High light the fog from the nearby lamps, Off dims the game's lamp glow under the fog; v3.84.1: lit fog is never bleached to white; none of it under Thermal, Spirit or Infrared Vision, though Complex Fog still draws under Spirit Vision; no Refined fog is drawn under Memo Sketch since v3.83.0) |
| Wisps (v3.84.0) | Off, **Low**, High | `[ScreenEffects] FogWisps` | (new; v3.89.0: grey unless Fog is Custom; 20 puffs at Low, 40 at High) |
| Ground Fog (v3.84.0) | Off, **Low**, High | `[ScreenEffects] FogGround` | (new; v3.89.0: grey unless Fog is Custom, and it no longer thins the fog in the distance; Low: thicker up to your knees, High: pooled up to your waist) |
| In Cutscenes (v3.84.0) | **Off**, On | `[ScreenEffects] FogCutscenes` | (new; grey while Fog is Off; On draws the fog in cut-scenes too, a quarter lighter and never over close-up faces) |
| Back | | | |

Since v3.82.0 this page (then called Setup) shows the Effects preview background (Preview On or Live; plain black under Preview Off).

v3.86.0: Environment and Fog show the picture plain, without your filter, Bloom, Depth of Field, grain or lens. A special filter comes back only on a row that changes how it looks. All Fog rows but In Cutscenes show on the shipped picture with play's own strength, so Wisps are faint there (they are easier to see in motion). A picture without a `.depth` file beside it shows no fog.

#### Effects > Depth of Field (v3.58.0)

| Row | Values | ini / save | Was |
|---|---|---|---|
| In Play (v3.71.0; was Depth of Field + Strength) | **Off**, Low, Medium, High, Ultra | [ScreenEffects] DofPlay (DepthOfField / DofStrength kept in step) | Effects > Depth of Field (Screen Effects > Depth of Field) |
| Focus Radius (v3.100.0) | Narrow, **Normal**, Wide | [ScreenEffects] FocusRadius | (new; grey while In Play is Off; far cameras of the game only, not the Shoulder camera) |
| In Cutscenes (v3.71.0) | **Off**, Low, Medium, High, Ultra | [ScreenEffects] DofCutscene (DepthOfField / DofStrength kept in step) | (new) |
| Back | | | "Back to Effects." |

#### Effects > Film Grain

| Row | Values | ini / save | Was |
|---|---|---|---|
| Film Grain | Off (ini `0`), **On** (ini `1`) | cfg+0x14 | Option 3 > Noise Effect (stock On / Off) |
| Strength | Low, **Normal**, High, Ultra (ini `Very High`; v3.57: Very High) | [ScreenEffects] NoiseStrength | Screen Effects > Noise Strength |
| Grain Type | **Stock**, Fine, Coarse, Film, VHS, Scan Roll | [ScreenEffects] NoiseType | Screen Effects > Noise Type |
| Grain Colour | **Stock**, Mono, Full Colour, Red, Green, Blue, Amber, Sepia | [ScreenEffects] NoiseColour | Screen Effects > Noise Colour |
| Lens Effect | **Off**, Rain, Frost, Breath, Cracks | [ScreenEffects] LensEffect | new (Rain: Screen Effects > Noise Type) |
| Lens Strength | Low, **Medium**, High | [ScreenEffects] LensStrength | new |
| Back | | | "Back to Effects." |

#### Effects > Shadows

| Row | Values | ini / save | Was |
|---|---|---|---|
| Shadows | Off (ini `0`; the game keeps a few rooms' shadows), **On** (ini `1`) | cfg+0x19 | Option 3 > Realtime Shadow (stock On / Off) |
| Edge | **Stock**, Soft | [Shadows] Edge | Shadows > Shadow Edge |
| Darkness | 25 %, 40 %, 55 %, 70 %, 85 %, **100 %**, 125 %, 150 % | [Shadows] Darkness | Shadows > Shadow Darkness |
| Back | | | "Back to Effects." |

#### Gameplay (top page 6)

| Row | Values | ini / save | Was |
|---|---|---|---|
| Player > | opens **Gameplay > Player** | | Option 5 > Player (part) |
| Combat > | opens **Gameplay > Combat** | | Option 5 > Player (part) |
| Items > | opens **Gameplay > Items** | | Option 5 top rows |
| Enemies > | opens **Gameplay > Enemies** | | Option 5 > Enemies |
| Powers > | opens **Gameplay > Powers** | | Option 5 > Special |
| Randomizer > | opens **Gameplay > Randomizer** | | Option 5 > Randomizer |
| Your Content > | opens **Gameplay > Your Content** (v3.69.0) | | (v3.68.0: the Your Content switch row, now the folder's first row) |
| Blood Colour | **Red**, Green, Purple, Yellow, Orange, Pink, Blue, Cyan, White, Black | cfg+0x13 | Option 3 > Blood Colour |
| Log Detail | Normal, **Detailed**, Every Step, Deep | [Log] Level (1 .. 4) | (new in v3.68.0; a hidden key since v3.33.0) |
| About | (none: the version and the QA testers) | | (new in v3.66.0) |
| Exit | | | the game's Exit |

#### Gameplay > Your Content (v3.69.0)

| Row | Values | ini / save | Was |
|---|---|---|---|
| Your Content | Off, **On** | [Custom] Enabled | Gameplay > Your Content (v3.68.0; a hidden key before) |
| Your Cheats (gone since v3.74.0; `cheats.ini` is not read since v3.115.0) | - | [Custom] Cheats (no longer read) | (new in v3.69.0) |
| Back | | | |

#### Gameplay > Player

| Row | Values | ini / save | Was |
|---|---|---|---|
| Move Speed | **Normal**, x1.25, x1.5, x2 | [Gameplay] MoveSpeed | Option 5 > Player > Movement Speed |
| Regeneration | **Off**, x1, x1.25, x2 | [Gameplay] Regen | Option 5 > Player > Regeneration |
| Grab Escape | **Stock**, Quick, Instant | [Gameplay] GrabBreaker | Option 5 > Player > Grab Breaker |
| No Clip | **Off**, On, Fly | [Gameplay] NoClip | Option 5 > No Clip |
| Back | | | "Back to Gameplay." |

With **Playable Eileen** installed (a version that offers its settings to SH4 Refined; v3.97.0) the page also has her
main settings: **Play As**, the folder **Eileen** (Outfit, Blood, Condition, Grace Period, Eileen, Eileen In Scenes,
Eileen In Endings, Fits), **Skip Scenes**, **Skip Movies** and **Skip Peepholes**. They are the same settings as in the
floating menu and are kept in her own ini, not in SH4Refined.ini. A change counts at once and turns the row yellow; at
the exit question Yes keeps it and No puts the old settings back. A grey row says why in the line under the rows (Skip
Movies needs Skip Scenes On). "Custom" means a value set by hand in her ini that is none of the row's own; Left or Right
picks one of the row's. Without Playable Eileen the page is as it always was.

The page Eileen also has **Eileen's Regen** (Off, **On**; `[Gameplay] EileenRegen`, v3.117.0), only with Playable Eileen v1.60.0 or
newer. It is SH4 Refined's own row, the same switch as in the floating menu (tab Player), so it is there with `[Menu] Enabled=0`
too. It is grey as Henry and while Regeneration is on. Yes keeps a change, No puts it back.

#### Gameplay > Combat

| Row | Values | ini / save | Was |
|---|---|---|---|
| Difficulty (v3.81.0) | Easy, Normal, Hard (first row; changes the difficulty of the game you are playing: pick, then Enter; greyed on the title screen) | (not stored in the ini: the level is part of your save game) | (new) |
| One-Hit Kill | **Off**, On | [Gameplay] OneHitKill | Option 5 > Player > One-Hit Kill |
| Dark Pact | **Off**, Pact, Blood | [Gameplay] DarkPact | Option 5 > Player > Dark Pact |
| Quick Charge | **Off**, x1.5 (ini `1.5x`), x2 (ini `2x`), x3 (ini `3x`) | [Gameplay] QuickCharge | Option 5 > Player > Quick Charge |
| Life Steal | **Off**, 5 % (ini `5`), 10 % (ini `10`) | [Gameplay] LifeSteal | Option 5 > Player > Life Steal |
| Ammo Saver | **Off**, Saver, Endless | [Gameplay] AmmoSaver | Option 5 > Player > Ammo Saver (v3.79.0: the first value is Off; was Normal, which still reads) |
| Unbreakable | **Off**, On | [Gameplay] Unbreakable | (new in v3.65.0) |
| Medallion | **Normal**, x2, x3, x4 | [Gameplay] MedallionDurability | (v3.80.0: was Gameplay > Items > Medallion; Option 5 > Player > Medallion Durability before) |
| Lock-On Walk | Off, **On** | [Gameplay] LockOnWalk | (new in v3.59.0) |
| Back | | | "Back to Gameplay." |

#### Gameplay > Items

| Row | Values | ini / save | Was |
|---|---|---|---|
| Item Shine | **Off**, On | [Items] Shine | Option 5 > Item Shine |
| Toolbelt | **10 Items** (ini `Off`), 20 Items (ini `On`) | [Gameplay] ExtendedToolbelt | Option 5 > Extended Toolbelt |
| Item Stacks | Off, **On** | [Gameplay] StackableItems | Option 5 > Stackable Items |
| Discard Broken | Off, **On** | [Gameplay] DiscardBroken | (new in v3.65.0) |
| Back | | | "Back to Gameplay." |

(v3.80.0: Supply Drops is the Drop Rate row of Chances > Enemy Drops, Medallion is on Combat, and the Supply Weights folder is gone: its shares are
Item Rarity > Share.)

#### Gameplay > Enemies

| Row | Values | ini / save | Was |
|---|---|---|---|
| Extra Enemies | **Off**, x2, x3, x4 | [Gameplay] EnemyCopies | Option 5 > Enemies > Enemy Copies |
| Door Chase | **Off**, Monsters, Victims, Both (ini `Monsters + Victims`) | [Gameplay] EnemyFollow | Option 5 > Enemies > Enemies Follow |
| Pursuit | Forgetful, **Normal**, Relentless | [Gameplay] EnemyPursuit | Option 5 > Enemies > Enemy Pursuit |
| Enemies Return | **Off**, By Room, By World | [Gameplay] EnemyRevive | Option 5 > Enemies > Revive Enemies (v3.55: Off / On) |
| Reveal Method | Off, Fade In (ini `Fade`), **Portal** (ini `Fade + Portal`) | [Gameplay] FadeIn | Option 5 > Enemies > Fade In (v3.57: Fade In, values Off / Fade / Portal) |
| Obscure Victims | **Off**, On | [Gameplay] ObscureVictims | (new in v3.83.0) |
| Seen in Visions | Hidden, **Shown**, Ghostly | [Gameplay] ObscureReveal | (new in v3.84.0; greyed while Obscure Victims is Off) |
| Back | | | "Back to Gameplay." |

#### Gameplay > Powers

| Row | Values | ini / save | Was |
|---|---|---|---|
| Death Presence | **Off**, Weak, Strong | [Gameplay] DeathPresence | Option 5 > Special > Death Presence |
| After Shock | **Off**, Short, Medium, Long | [Gameplay] AfterImage | Option 5 > Special > After Shock |
| Echo Doubles | **Off**, Copy (ini `Shadow Copy`), Cast (ini `Shadow Cast`) | [Gameplay] Echo | Option 5 > Special > Echo Doubles |
| Echo Count | **1**, 2, 3 | [Gameplay] EchoCount | Option 5 > Special > Echo Count |
| Ghost Teleport | **Off**, On | [Gameplay] GhostTeleport | Option 5 > Special > Ghost Teleport |
| Back | | | "Back to Gameplay." |

(v3.80.0: the Spirit Key folder is gone from Powers; its rows are Toggle Vision on Effects and Vision Duration and Vision Cooldown on Effects > Environment (Setup until v3.83.0).)

#### Gameplay > Randomizer (v3.80.0)

| Row | Values | ini / save | Was |
|---|---|---|---|
| Items | **Off**, Same World, All Worlds | [Randomizer] Items | Randomizer > Items (v3.48 - v3.64: Off / Shuffle / Random) |
| Include Room | **Off**, On | [Randomizer] IncludeRoom (was Room302: Off / Out / No / 0 -> Off, the others -> On, read once) | Room 302 Items (v3.56 - v3.64: Off / Shuffle / Random) |
| Enemies | **Off**, Same World, All Worlds | [Randomizer] Enemies | Randomizer > Monsters (v3.56.0: renamed; This Room gone) |
| Spawn Site | **Off**, On | [Randomizer] SpawnSite | Randomizer > Ghosts (v3.56.0: renamed; Spots = On; monsters too) |
| Eileen Outfit | **Off**, Random | [Randomizer] EileenOutfit | Randomizer > Eileen Outfit |
| Reroll | **Off**, By World, By Room | [Randomizer] Reroll (was PerVisit: On -> By Room, Off -> By World, migrated once) | Randomizer > Change Each Visit (v3.56 - v3.64: By Room / By World) |
| One Weapon Mode | **Off**, On | [Randomizer] OneWeaponWeapons | (v3.80.0: one row; was on Item Types and on Supply Weights) |
| Weapon Limits | **Off**, Safe | [Randomizer] WeaponLimits | (v3.80.0: one row; was on Item Types and on Supply Weights) |
| Random Music | **Off**, On | [Menu] RandomMusic (the floating menu's Random Music, one setting) | (new on this page in v3.106.0) |
| Random Sounds | **Off**, Enemies and World, Everything | [Menu] RandomSounds (the floating menu's Random Sounds, one setting) | (new on this page in v3.106.0) |
| Chances > | opens **Gameplay > Randomizer > Chances** (presets and every drop and spawn chance) |  | (new in v3.78.0) |
| Roll Now | (action) A new seed now; each New Game gets one too. |  | (new in v3.65.0) |
| Back | | | "Back to Gameplay." |

The seed is drawn in small type under the page's description (`[Randomizer] Seed`; v3.56.0: no Seed / New Seed rows). v3.65.0: Roll Now writes a new one, and every New Game rolls one at its first room load. Each save keeps the seed it was made with (`save\SH4Refined_seeds.dat`); loading it puts that seed back. Special Items (v3.56 - v3.64) is gone: Holy Candles, Saint Medallions and Swords of Obedience are Item Types weights now (the key `[Randomizer] Specials` is read once and removed).

#### Gameplay > Randomizer > Chances (v3.80.0)

Every drop and spawn setting lives here, on three pages (v3.106.0): Item Drops, World Items and Enemy Spawns. They edit the records the older pages
edited (Enemy Drops, Fine Tune, Item Rarity, Item Spawns; before v3.80.0 Item Types, Enemy Types and Supply Weights), so saved settings load as before and every chance stays what it was. The Preset row loads one of ten built-in
presets (v3.103.0: and up to five of your own after them, see Save Preset; v3.85.0: Vanilla, Generous, Casual, Classic, Scarce, Balanced, Hunted, Haunted, Brutal, Nightmare; the four of v3.84 keep their names): Left / Right picks the name and a table of eleven lines under the rows shows the things a preset can change
(Drop Rate, Item Drops, Item Rarity, World Items, Enemy Spawns (monsters : victims), Extra Enemies, Door Chase, Pursuit, Enemies Return, Difficulty, Randomizer): what you have now beside what the
chosen preset would make of it, changed lines marked and bright. Enter arms the row ("Enter again loads <Preset>"), Enter again within six
seconds loads it, and the table then shows Before and Now. Since v3.80.0 the presets set the five drop numbers of every enemy and give every
item back its default rarity; they no longer carry the eight Randomizer switch keys (Items, Include Room, Enemies, Spawn Site, Eileen Outfit,
Reroll, OneWeaponWeapons, WeaponLimits), which keep your choice (v3.85.0: Nightmare sets Enemies to Same World, but only when Enemies is Off). A preset or pack with a `[DropRarity]` section replaces your whole rarity
allocation (Undo puts the old one back); one without the section leaves it alone. Old preset and pack files that still carry the switch keys load and
apply them as before (the table lists them under Randomizer). The previous values are kept in `SH4Refined\data\presets_undo.ini`. To share your own
drop design, put it in a pack's `settings.ini`, which can carry `[DropTable]`, `[DropFine]` and `[DropRarity]`, or give away one of your own presets (below).

**Your own presets (v3.103.0).** Save Preset writes what the ten presets set (Drop Rate, the drop table, the shares, Extra Enemies, Enemies
Return, Door Chase, Pursuit), your rarities and hand-set chances, and the Randomizer page's switches (Items, Include Room, Enemies, Spawn Site, Reroll,
OneWeaponWeapons, WeaponLimits, StoryGhosts). The seed and the difficulty are not in it. Loading one sets every one of them
as it was, also a switch a built-in preset would leave alone. Each is one text file, `SH4Refined\presets\My Preset 1.ini` to `My Preset 5.ini`, in the form of a pack's
`settings.ini`: a file put there under one of these names shows up in the Preset row, and only the settings named here are taken from it.
`Name=` under `[Preset]` gives it a name of its own (13 characters: letters, digits, space, `.` and `-`); saving into the slot again keeps
the name. **Naming one in the menu (v3.106.0):** right after a save the name can be typed, and F2 on Save Preset opens it again for a slot that holds a preset.
The letters come from your own keyboard layout; Backspace deletes, Enter keeps the name, Esc leaves the old one, an empty name is "My Preset N" again. While
you type, no key reaches the game or a hotkey. Typing also ends, with the old name kept, when the window loses the focus, the page is left, or the pad or a mouse
button is used; a save made with the pad doesn't open it. Only the `Name=` line of the file changes. A file that is empty, cut short, 64 KB or larger, or not a preset is shown as one that can't be read, and nothing of it is loaded. When a
save or a load fails, everything stays as it was.

**Door Chase in the presets (v3.103.0).** Vanilla and Generous: Off. Casual and Hunted: Monsters. Scarce and Haunted: Victims. Classic, Balanced, Brutal
and Nightmare: Monsters + Victims. Settings you have now are not touched by this; load the preset again to get it.

| Row | Values | ini / save | Was |
|---|---|---|---|
| Preset | Vanilla, Generous, Casual, Classic, Scarce, Balanced, Hunted, Haunted, Brutal, Nightmare (v3.85.0: ten; v3.119.0: Classic = the numbers up to v3.118.0, no longer the defaults: those come back with Reset This Page), then your own that exist: My Preset 1 .. My Preset 5 (v3.103.0); Enter, then Enter again, loads it | (not stored: the row keeps the last name for this visit) | (new in v3.78.0; four presets until v3.84) |
| Save Preset | **My Preset 1**, My Preset 2, My Preset 3, My Preset 4, My Preset 5; the line under the row says what the slot holds (empty, or when it was saved); Enter, then Enter again within six seconds, saves what is set now; F2 on a saved slot renames it with the keyboard (v3.106.0) | `SH4Refined\presets\My Preset 1.ini` .. `My Preset 5.ini` | (new in v3.103.0) |
| Item Drops > | opens **Gameplay > Randomizer > Chances > Item Drops** |  | (v3.106.0; was Enemy Drops, Fine Tune and Item Rarity) |
| World Items > | opens **Gameplay > Randomizer > Chances > World Items** (grey while Items is Off) |  | (v3.106.0; was Item Spawns) |
| Enemy Spawns > | opens **Gameplay > Randomizer > Chances > Enemy Spawns** (grey while Enemies is Off) |  | (new in v3.78.0) |
| One Weapon Mode | **Off**, On | `[Randomizer] OneWeaponWeapons` | (v3.106.0: was on the Randomizer page) |
| Weapon Limits | Safe, **Off** | `[Randomizer] WeaponLimits` | (v3.106.0: was on the Randomizer page) |
| Back | | | "Back to Randomizer." |

**The Chance rows (v3.106.0).** On all three pages Left / Right moves the Chance to the next step: 0.5 % apart, and below 1 % the steps are 0.5, 0.25, 0.1,
0.05 and 0 %. The number the row had when you opened the page is a step too, so you can always go back to it. Hold = faster. What the row shows is
what the game uses. A window at the right shows the page as it is now: a pie by rarity (Enemy Spawns: by kind), the item or enemy you picked as its own
slice, the numbers with an arrow where they went up or down since you opened the page, and the odds in plain words ("1 in 38 kills").

**Item Rarity.** Each item has one rarity, the same on Item Drops and World Items: Common, Uncommon, Rare, Legendary or Mythic; a weapon may also be Any
Kill (ini `Weapon`: the weapons' part of a kill, the old behaviour). Changing it on one page changes its chance on both: in the drops it gets the chance
its new rarity gives (a chance you set by hand stays), in the world the usual share of that rarity's items. Only items that differ from their default are
written, as `[DropRarity] <Item>=Common|Uncommon|Rare|Legendary|Mythic|Weapon` (a missing line = the item's default; an unknown word, or Weapon on a
supply, counts as the default and is logged).

v3.85.0 default classes (scored by five measures with power counted double; the three holy items are the rarest on purpose): **Mythic** Silver Bullets, Saint Medallion, Sword of Obedience (no weapon is Mythic); **Legendary** Pickaxe of Despair, Ampoule, Spade, Richard's Revolver, Rusty Axe; **Rare** Holy Candle, Driver, 3-Iron, Aluminium Bat, 3-Wood, 4-Iron, 7-Iron, 8-Iron, Sand Wedge, Pitching Wedge; **Uncommon** Medical Kit, Revolver Bullets, Chainsaw, Stun Gun, 5-Iron, 6-Iron, 9-Iron, Putter, Bug Spray, Pistol and Torch (the last two never drop); **Common** Nutrition Drink, Pistol Bullets, Steel Pipe, Paper Knife, Wine Bottle. Every item of a class has that class's per-item chance (its share over the shares of the class's default members); an item moved to another class takes the equal part there, and the chance it frees goes to No Drop. Average kill at Drop Rate x1: Nutrition Drink and Pistol Bullets 7.74 % each, Medical Kit and Revolver Bullets 2.80 %, Holy Candle 1.90 %, Ampoule 0.39 %, each Mythic item 0.072 % (1 in 1,395); with no weapon owned, the weapons that can drop are about 1.41 % of kills (about one weapon per 71 kills, falling as you collect weapons; a Common weapon 1 in 593, Uncommon 1 in 1,211, Rare 1 in 6,183, Legendary 1 in 31,469). The Silver, Pistol and Revolver Bullets are never grey and always can drop, whether or not you own the gun. A weapon you own cannot drop: it shows dimmed and its part goes to No Drop.

#### Gameplay > Randomizer > Chances > Item Drops (v3.106.0)

What a killed enemy leaves. A chance you raise comes out of "drops nothing", a chance you lower goes back to it, and the other items stay as they are.
Everything is shown at the Drop Rate you picked. No enemy can pass 100 %: such a step is refused with the error sound, and the line under the rows says why.

**Apply (v3.119.0, on all three pages).** What you change is a draft: the window and the "1 in N" line follow it, but the game and the settings file take it
only when you press Enter on Apply. Leaving the page (Back, Esc, a right click, closing Options) throws the draft away; the line under the rows says so while
something is not applied. Reset This Page asks first and then counts at once, and so does loading a preset.

| Row | Values | ini / save | Was |
|---|---|---|---|
| Drop Rate | Off, x0.25 (ini `Very Rare`; v3.83.0), x0.5 (ini `Rare`), **x1** (ini `Normal`), x2 (ini `Abundant`) | `[Gameplay] SupplyDrops` (key and words kept) | (v3.80.0: was Supply Drops on Gameplay > Items; v3.119.0: at x1 a kill leaves something 35 % (Hummer, dogs, Gum Head), 42 % (Twin Victim, Wheelchair, Tremer), 47 % (victims' ghosts) or 50 % (Cynthia, Jasper, Andrew, Richard, Walter) of the time, x2 doubles that; with numbers from before v3.119.0 25 % for all) |
| Item | the 39 items and weapons, rarity by rarity (wraps); an item that can't drop now is grey with its reason | (not stored) | (was Item Rarity > Item and Fine Tune > Item) |
| Rarity | **Common**, Uncommon, Rare, Legendary, Mythic, weapons also Any Kill | `[DropRarity] <Item>` | (was on Item Rarity) |
| Enemy | **All Enemies**, then the 21 enemies (wraps) | (not stored) | (All Enemies is new in v3.106.0) |
| Chance | how often one kill leaves the item; `*` = set by hand. All Enemies: the average of the 20 enemies that can die, and a step moves all of them by one factor. Grey at Drop Rate Off and for Whitestool ("Never dies."). At most 25 % at x0.25 and 50 % at x0.5 | `[DropFine]` | (was Fine Tune > Chance, at x1 only) |
| Reset This Item | (action) its default rarity and chances, in the draft; grey when it is at its default | `[DropRarity]`, `[DropFine]` | (was Fine Tune > Reset Item) |
| Apply | (action) uses the numbers you set here; the error sound when nothing changed | `[DropFine]`, `[DropRarity]` | (new in v3.119.0) |
| Reset This Page | (action) the default drops of every enemy, rarities and shares; asks first: Enter again within 6 seconds. Drop Rate stays | `[DropTable]`, `[DropFine]`, `[DropRarity]`, `[SupplyWeights]` | (was Reset This Enemy and Item Rarity > Reset This Page) |
| Back | | | "Back to Chances." |

The five numbers per enemy in `[DropTable]` and the shares in `[SupplyWeights]` have no rows of their own any more; they are read, and presets set them, as before.

#### Gameplay > Randomizer > Chances > World Items (v3.106.0)

What a pickup in the world becomes. The chances of all items add up to 100 %, Eileen's five weapons among them while she is played (v4.0.0; before, they came on
top). A step changes that one number (v3.119.0); the line under the rows and TOTAL in the window show the sum. To raise one item you first lower another: a step
up ends where 100 % is full. Below 100 % the pie shows a gap, TOTAL is red and Apply is grey: it takes exactly 100 %, and nothing is shared out (v4.0.0). Leaving
with numbers that are not applied: the first Back, Esc or page key stays and warns, the second one undoes them (v4.0.0; on Item Drops and Enemy Spawns, too).

| Row | Values | ini / save | Was |
|---|---|---|---|
| Item | the 39 items and weapons, rarity by rarity (wraps); grey with its reason when it can't be found now | (not stored) | (new in v3.78.0) |
| Rarity | the same rarity as on Item Drops | `[DropRarity] <Item>` | (new in v3.106.0) |
| Chance | how often a pickup is this item | `[RandomizerItems]` | (was Share, in 0.1 % steps) |
| Reset This Item | (action) its default rarity and its default chance here, in the draft; refused when there is no room for it under 100 % | `[DropRarity]`, `[RandomizerItems]` | (new in v3.106.0) |
| Apply | (action) uses the numbers you set here; the total must be 100 % | `[RandomizerItems]`, `[DropRarity]` | (new in v3.119.0) |
| Reset This Page | (action) the default chances and rarities; asks first | `[RandomizerItems]`, `[DropRarity]` | (new in v3.78.0) |
| Back | | | "Back to Chances." |

#### Gameplay > Randomizer > Chances > Enemy Spawns (v3.78.0; v3.106.0)

Which enemy a spawn becomes. The 21 chances add up to 100 %, by the same rule as World Items (Apply takes exactly 100 %). The window shows Monsters, Victims and Story
Ghosts, and the ratio monsters : victims.

| Row | Values | ini / save | Was |
|---|---|---|---|
| Enemy | the 21 enemies (wraps) | (not stored) | (new in v3.78.0) |
| Chance | how often a spawn is this enemy | `[RandomizerEnemies]` | (was Share, in 0.1 % steps) |
| Ghosts Appear | **Story** (ini `0`), Any Time (ini `1`; v3.81.0: Andrew too) | `[Randomizer] StoryGhosts` | (v3.80.0: was on Enemy Types > Story Ghosts) |
| Apply | (action) uses the numbers you set here; the total must be 100 % | `[RandomizerEnemies]` | (new in v3.119.0) |
| Reset This Page | (action) the default chances; asks first | `[RandomizerEnemies]` | (new in v3.78.0) |
| Back | | | "Back to Chances." |

Gone since v3.106.0: the pages Item Rarity and Fine Tune, the rows All Weapons, All Victims, Item Filter, Tuning (copy and paste) and Graph. The four keys that kept
the graph styles (GraphDrops, GraphItems, GraphEnemies, GraphRarity) are not read any more; their lines may stay in the ini.

The pages **Gameplay > Randomizer > Item Types** (and its five group pages), **Enemy Types** (and Monsters, Victims, Story Ghosts) and **Gameplay > Items >
Supply Weights** (and its five group pages) were removed in v3.80.0. Their records (`[RandomizerItems]`, `[RandomizerEnemies]`, `[SupplyWeights]`)
stay in the ini; World Items and Enemy Spawns edit the first two; the v3.65.0 to v3.77.0 sections of this file describe the old pages.

### Old name -> new name (v3.64.0)

Options pass 2 and Options audit 1 (OL364). No ini key, value or default changes; the ini words stay (Monitor keeps the
device name, Camera Mode's ini words stay 0 / 1, MenuSides stays WideArt / Black).

| Was (v3.63.3) | Now (v3.64.0) |
|---|---|
| Controls > Camera > Field of View | **Controls > World FOV** |
| Controls > Room 302 > Field of View | **Controls > Room 302 FOV** |
| Controls > Camera > Camera | **Controls > Camera > Camera Mode** |
| Display > Wide Sides | **Display > Menu Sides** (grey line: "Not available this start. See SH4Refined.log.") |
| Display > Monitor: Display 5 | **Fifth** |
| Controls > Room 302 > Henry's Body > First Person Body | **Show Body** |
| Gameplay > Player > Medallion | **Gameplay > Items > Medallion** |
| Gameplay > Powers > Spirit Key, Spirit Duration, Spirit Cooldown | **Gameplay > Powers > Spirit Key >** (a folder) with **Spirit Key, Duration, Cooldown**, Back to Powers. |
| Interface: Subtitles > (second row) | **Subtitles >** after Start-Up, next to Pause Menu > |
| Effects: Film Grain > (first row), Depth of Field >, Shadows > before Filter | **Effects starts with Filter**; Preview, then **Film Grain >, Depth of Field >, Shadows >** |
| Sound: Stereo Width after SFX Volume | **Stereo Width** under Sound Mode |
| Interface > Curse Meter, On | "On: a ring shows Eileen's curse." (was "her") |
| Subtitles > Colour, Effects > Film Grain > Grain Colour, Gameplay > Blood Colour | the plain colours show the row's line (no line of their own) |

### Old place -> new place (v3.55.0)

Every row: where it was before the plan (Option N > Row, v3.51 - v3.53), where v3.54.0 had it, and where it is now.
"pause > Camera" is the pause Extra Menu's Camera page (it keeps its rows, now with these names).

| Was (v3.51 - v3.53) | v3.54.0 (where it differs) | Now (v3.55.0) |
|---|---|---|
| Option 1 > Resolution | the same | **Display > Resolution** |
| Option 4 > Aspect Ratio | the same | **Display > Aspect Ratio** |
| Option 4 > Display Mode | the same | **Display > Display Mode** |
| Option 4 > Monitor | the same | **Display > Monitor** |
| Option 4 > Frame Rate | the same | **Display > Frame Rate** |
| Option 4 > Renderer | Effects > Renderer | **Display > Renderer** |
| Option 1 > Brightness | the same | **Display > Brightness >** |
| Option 1 > Gamma | the same | **Display > Gamma >** |
| Option 2 > Button Config | the same | **Controls > Buttons >** |
| Option 2 > Default Control | the same | **Controls > Default Speed** |
| Option 2 > Vibration | the same | **Controls > Vibration** |
| Option 2 > Omni-Directional Movement | the same | **Controls > Analog Movement** |
| Option 6 > Camera + pause Extra Menu > Camera | the same | **Controls > Camera >** |
| Option 4 > Room 302 + Option 2 first-person rows | the same | **Controls > Room 302 >** |
| Option 4 > 3rd Person FOV | the same | **Controls > Camera > Field of View** |
| Option 6 > Camera | the same | **Controls > Camera > Camera** |
| pause > Extra Menu > Camera > Distance | the same | **Controls > Camera > Distance** |
| pause > Camera > Side | the same | **Controls > Camera > Side** |
| pause > Camera > Height | the same | **Controls > Camera > Height** |
| pause > Camera > Tilt down | the same | **Controls > Camera > Tilt Down** |
| pause > Camera > Fixed cameras | the same | **Controls > Camera > Fixed Angles** |
| pause > Camera (rows 5-10) | the same | **Controls > Camera > Steering >** |
| pause > Camera > Turn speed | the same | **Controls > Camera > Steering > Turn Speed** |
| pause > Camera > Tilt speed | the same | **Controls > Camera > Steering > Tilt Speed** |
| pause > Camera > Horizontal invert | the same | **Controls > Camera > Steering > Invert Turn** |
| pause > Camera > Vertical invert | the same | **Controls > Camera > Steering > Invert Tilt** |
| pause > Camera > Wall zoom | the same | **Controls > Camera > Steering > Wall Zoom** |
| pause > Camera > Wall margin | the same | **Controls > Camera > Steering > Wall Margin** |
| Option 4 > 1st Person FOV | the same | **Controls > Room 302 > Field of View** |
| Option 4 > Room 302 > Look Down | the same | **Controls > Room 302 > Look Down** |
| Option 4 > Room 302 > Look Up | the same | **Controls > Room 302 > Look Up** |
| Option 4 > Room 302 > Look Feel | the same | **Controls > Room 302 > Look Smoothing** |
| Option 2 > First Person Camera | Controls > Invert Look | **Controls > Room 302 > Invert Look** |
| Option 2 > Head Motion | Controls > Head Bob | **Controls > Room 302 > Head Bob** |
| Option 2 > First Person Movement | Controls > Left / Right | **Controls > Room 302 > Turn or Strafe** |
| Option 4 > Room 302 > Walk Speed | the same | **Controls > Room 302 > Walk Speed** |
| Option 3 > Language | the same | **Interface > Language** |
| Option 3 > Subtitles (+ Enter: Subtitle Style) | Interface > Subtitles (On / Off, Enter: the page) | **Interface > Subtitles >** |
| Option 3 > Hide Gauge | the same | **Interface > Health Gauge** |
| Option 3 > Hide Icon | the same | **Interface > Item Icons** |
| Option 5 > Enemies > Enemy Health Bars | the same | **Interface > HUD > Health Bars** (v3.86.0; v3.83.0: Interface > Health Bars; before, Interface > Enemy Health) |
| Option 5 > Curse Meter | the same | **Interface > Curse Meter** |
| Option 1 > Menu Font | Interface > Menus > Menu Font | **Interface > Menu Font** |
| Option 4 > Opening | Interface > Menus > Start-Up | **Interface > Start-Up** |
| Option 6 (Extra Menu) rows 0-6 | Interface > Menus | **Interface > Pause Menu >** |
| Option 3 > Subtitles (stock On / Off) | Interface > Subtitles (its On / Off) | **Interface > Subtitles > Subtitles** |
| Subtitle Style > Size | the same | **Interface > Subtitles > Size** |
| Subtitle Style > Colour | the same | **Interface > Subtitles > Colour** |
| Subtitle Style > Edge | the same | **Interface > Subtitles > Edge** |
| Subtitle Style > Box | the same | **Interface > Subtitles > Box** |
| Subtitle Style > Effect | the same | **Interface > Subtitles > Appear** |
| Subtitle Style > Exit | the same | **Interface > Subtitles > Vanish** |
| Option 6 > Storage Chest | the same | **Interface > Pause Menu > Storage Chest** |
| Option 6 > Save Game | the same | **Interface > Pause Menu > Save Game** |
| Option 6 > Load Game | the same | **Interface > Pause Menu > Load Game** |
| Option 6 > Quick Save | the same | **Interface > Pause Menu > Quick Save** |
| Option 6 > Quick Load | the same | **Interface > Pause Menu > Quick Load** |
| Option 6 > Eileen Outfit | the same | **Interface > Pause Menu > Eileen** (v3.55.0 "Eileen Outfit") |
| Option 6 > Save Banks | the same | **Interface > Pause Menu > Save Banks** |
| Option 1 > Sound (+ v3.52's mode) | Display > Sound Mode | **Sound > Sound Mode** |
| Option 1 > BGM Volume | Display > BGM Volume | **Sound > Music Volume** |
| Option 1 > SE Volume | Display > SE Volume | **Sound > SFX Volume** |
| v3.52 Option 1 > Sound > Stereo Width | the same | **Sound > Stereo Width** |
| v3.52 Option 1 > Sound > Room Reverb | the same | **Sound > Room Reverb** |
| v3.52 Option 1 > Sound > Night Mode | the same | **Sound > Night Mode** |
| Option 3 > Noise Effect (+ Enter: Screen Effects rows 0-2) | the same | **Effects > Film Grain >** |
| Screen Effects > Filter | the same | **Effects > Filter** |
| Screen Effects > Cut-scenes | the same | **Effects > Cut-scene Filter** |
| Screen Effects > Bloom | the same | **Effects > Bloom** |
| Screen Effects > Colour Grading | the same | **Effects > Colour Grade** |
| Screen Effects > Otherworld Lens | the same | **Effects > Otherworld Lens** |
| Screen Effects > Depth of Field | the same | **Effects > Depth of Field** |
| Screen Effects > DoF Strength | the same | **Effects > Blur Strength** |
| Option 3 > Realtime Shadow (+ Enter: Shadows page) | the same | **Effects > Shadows >** |
| Option 3 > Noise Effect (stock On / Off) | Interface > Film Grain | **Effects > Film Grain > Film Grain** |
| Screen Effects > Noise Strength | the same | **Effects > Film Grain > Strength** |
| Screen Effects > Noise Type | the same | **Effects > Film Grain > Grain Type** |
| Screen Effects > Noise Colour | the same | **Effects > Film Grain > Grain Colour** |
| Option 3 > Realtime Shadow (stock On / Off) | Interface > Shadows | **Effects > Shadows > Shadows** |
| Shadows > Shadow Edge | the same | **Effects > Shadows > Edge** |
| Shadows > Shadow Darkness | the same | **Effects > Shadows > Darkness** |
| Option 5 > Player (part) | the same | **Gameplay > Player >** |
| Option 5 > Player (part) | the same | **Gameplay > Combat >** |
| Option 5 top rows | the same | **Gameplay > Items >** |
| Option 5 > Enemies | the same | **Gameplay > Enemies >** |
| Option 5 > Special | the same | **Gameplay > Powers >** |
| Option 5 > Randomizer | the same | **Gameplay > Randomizer >** |
| Option 3 > Blood Colour | Interface > Blood Colour | **Gameplay > Blood Colour** |
| Option 5 > Player > Movement Speed | the same | **Gameplay > Player > Move Speed** |
| Option 5 > Player > Regeneration | the same | **Gameplay > Player > Regeneration** |
| Option 5 > Player > Medallion Durability | the same | **Gameplay > Player > Medallion** |
| Option 5 > Player > Grab Breaker | the same | **Gameplay > Player > Grab Escape** |
| Option 5 > No Clip | the same | **Gameplay > Player > No Clip** |
| Option 5 > Player > One-Hit Kill | the same | **Gameplay > Combat > One-Hit Kill** |
| Option 5 > Player > Dark Pact | the same | **Gameplay > Combat > Dark Pact** |
| Option 5 > Player > Quick Charge | the same | **Gameplay > Combat > Quick Charge** |
| Option 5 > Player > Life Steal | the same | **Gameplay > Combat > Life Steal** |
| Option 5 > Player > Ammo Saver | the same | **Gameplay > Combat > Ammo Saver** |
| Option 5 > Item Shine | the same | **Gameplay > Items > Item Shine** |
| Option 5 > Extended Toolbelt | the same | **Gameplay > Items > Toolbelt** |
| Option 5 > Stackable Items | the same | **Gameplay > Items > Item Stacks** |
| Option 5 > Enemies > Supply Drops | the same | **Gameplay > Items > Supply Drops** |
| Option 5 > Enemies > Enemy Copies | the same | **Gameplay > Enemies > Extra Enemies** |
| Option 5 > Enemies > Enemies Follow | the same | **Gameplay > Enemies > Door Chase** |
| Option 5 > Enemies > Enemy Pursuit | the same | **Gameplay > Enemies > Pursuit** |
| Option 5 > Enemies > Revive Enemies | the same | **Gameplay > Enemies > Enemies Return** |
| Option 5 > Enemies > Fade In | the same | **Gameplay > Enemies > Fade In** |
| Option 5 > Special > Death Presence | the same | **Gameplay > Powers > Death Presence** |
| Option 5 > Special > After Shock | the same | **Gameplay > Powers > After Shock** |
| Option 5 > Special > Echo Doubles | the same | **Gameplay > Powers > Echo Doubles** |
| Option 5 > Special > Echo Count | the same | **Gameplay > Powers > Echo Count** |
| Option 5 > Special > Ghost Teleport | the same | **Gameplay > Powers > Ghost Teleport** |
| Randomizer > Items | the same | **Gameplay > Randomizer > Items** |
| Randomizer > Keep Specials | the same | **Gameplay > Randomizer > Specials** (v3.56.0: turned round) |
| Randomizer > Room 302 | the same | **Gameplay > Randomizer > Room 302 Items** |
| Randomizer > Monsters | the same | **Gameplay > Randomizer > Enemies** (v3.56.0) |
| Randomizer > Ghosts | the same | **Gameplay > Randomizer > Spawn Site** (v3.56.0) |
| Randomizer > Eileen Outfit | the same | **Gameplay > Randomizer > Eileen Outfit** |
| Randomizer > Change Each Visit | the same | **Gameplay > Randomizer > Reroll** |
| (new in v3.56.0) | - | **Sound > Background** |

v3.56.0: the Seed and New Seed rows are gone (the seed in small type under the Randomizer page's description); the pause
Extra Menu's own row reads **Eileen** with its outfit after it ("Eileen Default", "Eileen Dress", "Eileen Nurse"; v3.55.0
"Eileen Outfit Default"). The Randomizer's row **Eileen Outfit** keeps its name.

### Old name -> new name (v3.56.0)

| Where | v3.55.0 | v3.56.0 | ini |
|---|---|---|---|
| Interface > Pause Menu | Eileen Outfit | **Eileen** | `[ExtraMenu] Eileen` (unchanged) |
| pause > Extra Menu | Eileen Outfit Default / Dress / Nurse | **Eileen** Default / Dress / Nurse | - |
| Display > Renderer's lines | "Direct3D 11 through dgVoodoo2 (default). Next start." ... | "Direct3D 11: dgVoodoo2, the default. Next start.", "Stock: ...", "Custom: ...", "Unavailable: ..." | - |
| Gameplay > Blood Colour's lines | "Makes blood colour yellow." | "Yellow: yellow blood." (Red / Green / Purple have lines too) | - |
| Gameplay > Enemies | Enemies Return: Off / On | Enemies Return: Off / **By Room** / **By World** (On = By Room) | `[Gameplay] EnemyRevive` (On read once as By Room, written back) |
| Gameplay > Randomizer | Keep Specials (Off / On) | **Specials** (Off / On, turned round: Off = they stay) | `KeepSpecials` -> `Specials` (once) |
| Gameplay > Randomizer | Room 302 Items (Stay / Change) | Room 302 Items (**Off** / **Shuffle** / **Random**) | `Room302` In -> the Items value, Out -> Off (once) |
| Gameplay > Randomizer | Monsters: Off / This Room / This World / All Worlds | **Enemies**: Off / Same World / All Worlds | `Monsters` -> `Enemies` (This Room, This World -> Same World) |
| Gameplay > Randomizer | Ghosts: Off / Spots | **Spawn Site**: Off / On | `Ghosts` -> `SpawnSite` (Spots -> On) |
| Gameplay > Randomizer | Reroll Visits (Off / On) | Reroll Visits (**By Room** / **By World**) | `PerVisit` -> `Reroll` (On -> By Room, Off -> By World) |
| Gameplay > Randomizer | Seed (its number), New Seed | (gone: the seed in small type under the description) | `Seed` (unchanged) |
| Gameplay > Randomizer | "Next room." at the end of each line | (gone) | - |
| Sound | - | **Background** (Mute / Play) | `[Sound] Background` (new) |

Every value has its own line now (MN356: 142 values in 48 rows, the Randomizer page and Enemies Return by their owners); a
number keeps the row's line. The Options layout plan's copy of these changes: `staging/v356_feedback/merge356_tools/LAYOUT_CHANGES.md`.

### Old name -> new name (v3.57.0)

Options pass 1 (the Options Layout session's review of every row, `staging/options_layout/ASSESSMENT.md`): no row moves,
no ini key or written value changes. Three names change; 48 rows change only their descriptions (the conventions N1 - N3,
D1 - D9 of the assessment: one short line, "as in the game", "you", no seconds or symbols where words do, one name for
one thing).

| Where | v3.56.0 | v3.57.0 | ini |
|---|---|---|---|
| Controls > Room 302 | Left / Right (Turn / Strafe) | **Turn or Strafe** (Turn / Strafe); line "What left and right do." | cfg+0x17 Rotate / Sideways (unchanged) |
| Gameplay > Combat > Quick Charge | Off / 1.5x / 2x / 3x | Off / **x1.5** / **x2** / **x3** (as Move Speed, Medallion, Regeneration) | `[Gameplay] QuickCharge` Off / 1.5x / 2x / 3x (unchanged) |
| Gameplay > Randomizer | Reroll Visits (By Room / By World) | **Reroll** (By Room / By World); line "When to draw again. Loading a save never does." | `[Randomizer] Reroll` (unchanged) |
| Gameplay > Player (folder) | "Speed, healing, escapes, damage and ammo." (the old Option 5 folder record) | "Speed, healing and escapes." (Combat has its own folder) | - |
| Display > Frame Rate > 120 / 180 | "shown only with HighFrameRates=1." (v3.77.0: offered by default; HighFrameRates=0 hides them) | "120: experimental; needs a fast PC." / "180: ..." | - |
| state lines | "Not available ... (see SH4Refined.log)." | "Not available ... . See SH4Refined.log." (16 such lines, the Filter's F-key sentence " Press F7 in play for a new preview.") | - |

### Old name -> new name (v3.62.0)

The user's v3.61 QA (`staging/v362_feedback/USER_FEEDBACK_v361.md`). No ini key changes its words (Cut-scene View's ini
words stay Vanilla / Wide; nothing migrates).

| Where | v3.61.0 | v3.62.0 | ini |
|---|---|---|---|
| Display > Cut-scene View | Vanilla Frame | **No Bars** | `[Window] CutsceneView` Vanilla (unchanged) |
| Display > Cut-scene View | Wide + Bars | **Black Bars** | `[Window] CutsceneView` Wide (unchanged) |
| Display | (none) | **Wide Sides** (Ambient / Black), after Cut-scene View (Display: 10 -> 11 rows; with `[Options] StockMoves=0` on Sound after Cut-scene View) | `[Window] CutsceneSides` and `[Window] MenuSides` (new) |
| Display > Monitor | shown only with two or more monitors | always shown; grey with one ("Only one monitor is connected now.") | unchanged |
| Controls > Room 302 | (none) | **Henry's Body >** folder row (Room 302: 9 -> 10 rows) and its page (6 rows + Back) | `[Room302] Henry*` (new) |
| Gameplay > Powers | (none) | **Spirit Key**, **Spirit Duration**, **Spirit Cooldown** (Powers: 6 -> 9 rows) | `[Gameplay] SpiritKey` / `SpiritDuration` / `SpiritCooldown` (new) |
| Effects > Depth of Field > Cut-scenes | "Cut-scenes: only in cut-scenes." | "Cut-scenes: only in cut-scenes; shown here as one." | unchanged |

The Options layout plan's copy of this change: `staging/v362_feedback/merge362_tools/LAYOUT_CHANGES.md`.
### Old name -> new name (v3.61.0)

The user's v3.60 QA (`staging/v361_feedback/USER_FEEDBACK_v360.md`). No ini key changes its words; one row is new, no row or
value is renamed or re-worded.

| Where | v3.60.0 | v3.61.0 | ini |
|---|---|---|---|
| Display | (none) | **Cut-scene View** (Vanilla Frame / Wide + Bars), after Frame Rate (Display: 9 -> 10 rows; with `[Options] StockMoves=0` on Sound after Renderer: 7 -> 8) | `[Window] CutsceneView` Vanilla / Wide (new) |

The Options layout plan's copy of this change: `staging/v361_feedback/merge361_tools/LAYOUT_CHANGES.md`.
### Old name -> new name (v3.60.0)

The user's v3.59 QA (`staging/v360_feedback/USER_FEEDBACK_v359.md`). No ini key changes its words; one row is new, no row or
value is renamed; five lines are re-worded.

| Where | v3.59.0 | v3.60.0 | ini |
|---|---|---|---|
| Sound | (none) | **Audio Device** (Default / each device by a short name), after Background (Sound: 8 -> 9 rows) | `[Sound] Device` + `DeviceName` (new) |
| Effects > Filter Strength, Low's line | "Low: a light touch; heat and ghosts stay clear." | "Low: a light touch. Special filters use High." (v3.83.0: "Special filters use Ultra.") | - |
| Effects > Filter Strength, Medium's line | "Medium: about two thirds of the filter." | "Medium: two thirds. Special filters use High." (v3.83.0: "Special filters use Ultra.") | - |
| Effects > Filter Strength, High under a special filter | (the High line) | "High: special filters use High or Ultra." (a state line; v3.83.0: a special filter shows Ultra with "Ultra: locked for this special filter.") | - |
| Effects > Preview, Stock's line | "Stock: the stock picture, also in a pause." | "Stock: your F7 picture, else the shipped one." (the row shows "Stock: your picture; hold F7 for the shipped one." / "Stock: the shipped picture; press F7 for yours."; Live with yours: "Live: your picture; a pause shows its scene.") | - |
| Gameplay > Combat > Lock-On Walk, description | "Walk with your weapon raised at a monster." | "Walk with your weapon raised, even while attacking." | - |
| Gameplay > Combat > Lock-On Walk, On's line | "On: any push walks, with every weapon." | "On: any push walks, also while you swing or shoot." | `[Gameplay] LockOnWalk` Off / On (unchanged) |

The Options layout plan's copy of these changes: `staging/v360_feedback/merge360_tools/LAYOUT_CHANGES.md`.
### Old name -> new name (v3.59.0)

The user's v3.58 QA (`staging/v359_feedback/USER_FEEDBACK_v358.md`). No ini key changes its words; one row is new, one
value is renamed, one value is new.

| Where | v3.58.0 | v3.59.0 | ini |
|---|---|---|---|
| Effects > Filter, value | Thermal | **Thermal Vision** (the one value of 14 characters: it fits the Effects value box at every Menu Font, arrows 329 / 500) | `[ScreenEffects] Filter` Thermal (unchanged) |
| Effects > Filter, Thermal's line | "Thermal: a heat camera." | "Thermal Vision: a heat camera." | - |
| Effects > Filter Strength, Ultra's line | "Ultra: stronger; Thermal and Spirit Vision as High." | "Ultra: stronger; heat and ghosts as at High." | - |
| Effects > Depth of Field > Strength | Low / Medium / High | Low / Medium / High / **Ultra** ("Ultra: the strongest blur, near and far."; Medium and High a bit gentler) | `[ScreenEffects] DofStrength` + Ultra (the stored words read as before) |
| Gameplay > Combat | (none) | **Lock-On Walk** (Off / On), after Ammo Saver (Combat: 6 -> 7 rows) | `[Gameplay] LockOnWalk` (new) |

The Options layout plan's copy of these changes: `staging/v359_feedback/merge359_tools/LAYOUT_CHANGES.md`.
### Old name -> new name (v3.58.0)

The user's v3.57 QA (`staging/v358_feedback/USER_FEEDBACK_v357.md`). No ini key changes its words; two rows are new, two
rows move into a new folder.

| Where | v3.57.0 | v3.58.0 | ini |
|---|---|---|---|
| Gameplay > Enemies | Fade In: Off / Fade / Portal | **Reveal Method**: Off / **Fade In** / Portal | `[Gameplay] FadeIn` Off / Fade / Fade + Portal (unchanged; a typed `Fade In` reads as Fade) |
| Effects > Film Grain | Strength: ... / Very High | Strength: ... / **Ultra** | `[ScreenEffects] NoiseStrength` Very High (unchanged; a typed `Ultra` reads as Very High) |
| Gameplay > Enemies | Extra Enemies: "... Next room." in every line | no "Next room." (the copies still come at the next room load) | - |
| Gameplay > Items | Item Stacks On: "On: pickups, gifts and the chest stack." | "On: supplies, ammo and items stack up to 99." | - |
| Effects > Shadows | Shadows Off: "Off: no real-time shadows." | "Off: none (the game keeps them in a few rooms)." | cfg+0x19 (unchanged) |
| Effects | Depth of Field | Effects > **Depth of Field >** > Depth of Field (the row moved into the folder; same values, same line) | `[ScreenEffects] DepthOfField` (unchanged) |
| Effects | Blur Strength | Effects > Depth of Field > **Strength** (line "How strong the blur is."; values and their lines unchanged) | `[ScreenEffects] DofStrength` (unchanged) |
| Effects | (none) | **Depth of Field >** (a folder row: "Blur by distance, and how strong.") | - |
| Effects | (none) | **Filter Strength** (Low / Medium / High / Ultra) | `[ScreenEffects] FilterStrength` (new, + the marker `FilterStrengthV`) |
| Effects | (none) | **Preview** (Off / On / Live; ini Stock) | `[ScreenEffects] Preview` (new) |
| hidden | `[ScreenEffects] PreviewScene` | `[ScreenEffects] Preview` (migrated once) | Scene / Picture -> Live |

With the hidden `[Options] StockMoves=0` (v3.54's interim layout) Renderer now sits on the Sound page instead of Effects
(Effects is full at 11). Every Options value arrow now stands in one value box per page (MN358, above). The Options
layout plan's copy of these changes: `staging/v358_feedback/merge358_tools/LAYOUT_CHANGES.md`.

### Known limits (v3.63.0)

- Not yet installed or tested in game (every v3.63 part is built and tested offline only).
- Each part's own known limits are in "New in v3.63.0" above (FT363: 1c may change nothing visible; WP363: the window is wider than at 4:3; HW363: Playable Eileen's ring spreads by the box; WS363 / WA363: only the Options / Button Config hallway has Wide Art so far, the 4:3 clip cannot be proven offline (`WideArtClip=0` is the fallback)).
- HUD Width and Wide Art share Menus43's hooks: the 4:3 clip is on only in a frame that drew Wide Art, after it; the HUD (drawn earlier in the frame, only in play) is never clipped by it.

### Known limits (v3.62.0)

- Not yet installed or tested in game (every v3.62 part is built and tested offline only).
- **Wide Sides (WS362 / MN362):** the ambient cut-scene sides need the game's frame copy (0x4036E0) three times per
  cut-scene frame at 21:9 / 32:9 (any failure draws black sides for that frame); a bright object at the very edge of the
  picture glows faintly into the side. The menus' sides are copies of the game's own sprites; during the Options page slide
  a thin seam can show for a moment. Films (FMV), loading screens, logos, the credits and the ending's typewriter screens
  keep their black sides; peepholes and the door scope keep their black mask by design.
- **The window look-out (WS362):** the drawn-on post repeats the post's own grain (mirrored tiles); at 32:9 and a full pan
  it spans about a third of the screen's width on one side.
- **Camera changes (FR362):** the lead-in still extrapolates the old shot by up to one 30 Hz frame; a hitch at a camera
  change is caught up by the stream clock at up to 3x for a moment (unchanged); Playable Eileen's own cut-scene body (its
  foot lock and hand pose) is outside Refined. Why only Henry was reported on the stairs is not proven: the stairs fix
  applies to whichever body the player wears.
- **Thermal prints (TS362):** frames without the scene's depth keep the old collision rule; a see-through surface the game
  draws with a depth write over its whole area still covers the prints; an FMV between scenes clears them.
- **Bars behind bodies (HB362):** a monster pressed right against your back (within about 85 units) keeps its whole bar;
  parts drawn without depth (some hair, glass) do not hide a bar; a bar held at the view's top edge is never hidden; needs
  a depth-stencil with 8 stencil bits (D24S8), else the bars draw over everything (logged).
- **Preview shadows (PV362):** the light is fixed (above, behind and a little right of the camera); only bodies in the
  picture's heat layer cast; a picture taken before v3.62 with Shadows On would get a second, drawn shadow (take it again
  with F7).
- **The Spirit Vision key (SK362):** the flash's ring is centred on the screen; if Filter Strength's plain copy cannot be
  made the switch is under the flash only; the cheat table's blink script also reads LB + RB (`SpiritKeyPad=0` if both are
  used); no sound with the flash.
- **Wandering monsters (AI362):** the circling and wall walking are the game's own AI (the Twin Victim is only logged, the
  Gum Head still veers one way, 0x0B's circling around you is stock); facing you does not make a follower chase.
- **Pinned copies (EN362):** no more than 18 copies and ghosts can lie pinned in all (the game's pins); a save made with
  v3.61 or earlier holds no pinned copies; a pinned copy that does not fit in its room now waits for a later visit; a late
  copy takes its drawn type only when that type's files are already in the room.
- **Monitors (DS362):** the Direct3D adapter is chosen once at start; changing the monitor or the display set in
  Borderless makes one device reset; the pause picture fix shows the old picture cropped (16:9 on 32:9: the middle half of
  its height).
- **Henry's body (HY362):** no walk start clip, no camera feel, no shadow, no arm reach; with Playable Eileen its own bank
  load for Henry happens on every Room 302 visit as Henry while its HandOver is 1 (about 6 MB); the eye sits a little ahead
  of his neck (Camera Ahead / Eye Height tune it).
- **The holy light (HL362):** see its feature text; not seen in the game yet (the sizes come from the mock-ups).
### Known limits (v3.61.0)

- Not yet installed or tested in game (every v3.61 part is built and tested offline only).
- **Background Mute (SD361):** with FrontUnmuteAll=1, a mute you set on the game in the Volume Mixer before the game went
  behind other windows is undone when the game is in front again (mute it again while the game is behind, or set
  FrontUnmuteAll=0). An unmute waits for its device: a headset that never comes back this session keeps its session
  muted in Windows (the next start that sees it unmutes it; 30 days at most). A device that flaps (gone and back within
  3 s after a move) waits 2 s of quiet. The open thread is let go after 8 s if a driver never returns; the sound then
  stays where it was until the next device change.
- **Room 302 (R3361):** Henry has no first-person body yet (every game site the body needs belongs to Playable Eileen
  whenever it is installed, also while it is switched to Henry; planned with Playable Eileen for the next round).
  Refined reads Playable Eileen's switch from its ini file: for up to half a second after an edit by hand the two can
  differ.
- **Frame rate (FR361):** the lead-in extrapolates one 30 Hz frame of the old shot: a camera or actor that stops exactly
  at the cut overshoots by one frame's motion for at most 1/30 s. Why Eileen looked fine on the stairs is not proven
  (the fix applies to both). Movie subtitles and message boxes have no time on screen: the Typewriter uses the speech
  pace (letters / 15 s, at least 1.5 s).
- **Controllers (CT361):** an unplugged pad stays the game's pad until a pad is listed again (keyboard and mouse go on);
  at most 8 pad switches a session; reading the pad list after a change costs a few milliseconds (once or a few times per
  plug); it needs Omni-Directional Movement's hook (0x5543C0) in (it is with the stock exe, the row itself may be Off).
- **Ghosts (EF361):** a ghost whose files cannot be loaded after a load (the file arena's 30 MB reserve, 16 extra files a
  room) is not in the room after that load; it comes through a later door. FollowDownWait counts the time its arrival
  placeholder waits in the room you are in (leaving the room starts it again); it acts only on a ghost that follows you.
  The arm-guard ANOMALY now reads "a ghost's arm hold ... was skipped".
- **Ghost Teleport and Spirit Vision (GX361):** the edge needs the room's floor map to hold the floor below (finished within
  the first press of a room; before that the press works as v3.60); a gap whose far side is within 300 u past the void
  prefers the warp across. The filled disc is dark on Spirit Vision's dark world: it shows where it covers the edge lines
  and by its tendrils and threads.
- **Thermal prints (TS361):** the monsters' own contact detection did not fire in the user's v3.60 play; v3.61 places each
  stride print under the limb that is lowest at that step, and its log line says why the detection did not fire. Prints
  are Thermal Vision only and lie flat on the walker's floor height (as before).
- **Depth of Field (DF361):** a still picture's depth is a rule, not a measurement (a wall right beside the subject at her
  depth blurs as background; the floor is assumed level at her feet); a picture taken before v3.59 (no heat layer) uses
  the middle of the picture as its subject; on a card whose read back lies, rooms whose depth really is flat are drawn too.
- **Preview (PV361):** the cold layer fills a ghost in from the wall, floor and light around it: a large ghost right in front
  of the camera leaves a soft patch where it stood. The shipped `.cold` was made from the shot's spirit layer (the victim's
  figure only; a haunting that is scenery stays under Thermal, as in play). A pause taken under a live Thermal Vision has
  no ghost in its picture: nothing to fill in. F7's shadow line comes from Refined's shadow hook (without it: "not known").
- **Cut-scenes (WS361):** 21:9 and 32:9 cut-scenes have black sides (the vanilla picture is about 1.82:1; 32:9's are
  wide). The frame follows the story cut-scenes' camera (game phase 1): a scripted camera shot inside play keeps the play
  camera's width. If the game shows or hides its bars in the middle of a scene, the frame changes with them at that moment.
  A cut-scene that starts while the window look-out or a peephole is up keeps those views' own width until they end.
- **Window look-out (WS361):** at 32:9 no side-to-side pan; the scripted look of the first key event is held inside the
  frame too; without Menus43 (`[Window] Menus43=0`) the window frame is already stretched full width: the wide look-out is
  off.
### Known limits (v3.60.0)

- Not yet installed or tested in game (every v3.60 part is built and tested offline only).
- **F7 (PV360):** the shot is put in place when F7 is let go; if the game closes while F7 is still held, the old set stays
  (the unfinished files are removed at the next start). The hold is timed by the clock: holding F7 into a pause or a
  cut-scene still counts. The notices need `[QuickSave] Feedback` on (the default) and show in play; the log always has the
  line. A damaged picture of yours is skipped for the rest of the session (the shipped one shows). `_mine_old.*` keeps one
  backup: a second hold replaces it.
- **Filters (FQ360):** Item Shine's see-through test needs Depth of Field's frame hook (0x4EFBCA) and a stencil buffer;
  without them items behind collision stay hidden, as v3.59 (logged). A lingering shine (an item taken while it flashes)
  behind collision is not tested again. The floor stores the value you pick on the row while a special filter is on; the
  ordinary filters then use it too. Noise Type / film grain and Bloom / Colour Grading / Otherworld Lens are separate rows
  and keep their own rules at the end of a session. The escalator's exact polygon is not identified (a live check).
- **Thermal / Spirit Vision (TS360):** the prints' bone tables are for the stock models; another model of a type gets the
  stride rule with the type's shape (logged). A gait whose limbs barely lift (under 7 u) prints by the stride rule after 4
  steps. The cold parts are found by a rule on the Bodies' own model (texture slot 0, every v < 0.40); a replaced model
  keeps the boss hot ("NOT matched" in the log). Only the Conjoined Bodies is split into metal and flesh. Henry's shimmer
  is explained only in part.
- **Enemy bars (HB360):** judged on mockups made from the dll's own triangles, not yet seen in game. The heartbeat's tempo
  changes in steps (at 50 % and 25 % health). Taller bars over a crowd (up to 8) overlap a little more. The curse ring is
  not themed.
- **Pinned ghosts (EN360):** if a pinned ghost's files cannot be loaded it is missing for that visit (its Sword stays); the
  game tries every tick, logged once a visit. After a Quick Load a pinned ghost *copy* comes back standing (copies' states
  are not saved); a pinned ghost copy goes home at a world change and its Sword stays. The texture guard covers the three
  bank loaders that share the loop; the fourth (0x417900) is stock. The 0x41DA0D collision-tree faults at room changes
  are reported only (no gate).
- **Spirit Vision's portal (FI360):** the gate is seen only offline (the code's own triangles); depth tests, the real edge
  world and the cost at 180 fps only in the game. The legs hang a little stiffer while the body fades in (0.6 s).
- **Ghost Teleport onto the stairs (GT360):** a storey warp still goes first when she faces up or down a long flight; the
  landing is the farthest step she could walk to within the warp's reach (hold Run + Action to climb step after step); a
  flight under about 140 u between walls is never a landing; through a railing only steps, never a flat floor at another
  height; a companion stays where she was. Steps vs ramps of the real stairs are proven only in game.
- **Lock-On Walk while attacking (CT360):** a swing that twists or steps at the hips may look stiff at the waist while
  walking; a change of direction blends the pose for the swing's crossfade (0.1 - 0.15 s), one change per 0.12 s at most.
  The knife, the wine bottle, the broken bottle (and the stun gun on Eileen's bottle route) keep the standstill; an attack
  clip this mod does not know (a new Playable Eileen move) stands too.
- **The sound follows the device (SD360):** tested only offline (the live headset test is the user's QA). When the old
  device is already gone, a sound that was playing goes on from where its timeline is (up to a few seconds skipped). Films
  play on Windows' default even with a chosen Audio Device. With a per-app output set in Windows and Default, the log names
  the console default. A sound whose buffer cannot be made on the new device stays silent until it ends (an ANOMALY line).
  The row lists at most 9 devices.
- **Followers (EF360):** a ghost copy lying down when you saved stands up after the load; the room's own copies are made
  again at their copy spots (copies are never saved); a victim at its own placement keeps its HP / down state by the game's
  own roll; followers still on their way when you saved come through the door again without their distance delay;
  distances are straight lines (plus height), not paths.
### Known limits (v3.59.0)

- Not yet installed or tested in game (every v3.59 part is built and tested offline only).
- **F7 layers (PV359):** the current stock picture (2026-11-26, taken with v3.58) has no stamp and no layers: a new F7 shot
  is needed. F7's press costs about 40 - 70 ms once at 2560 x 1440 (the picture and two layers read back from the GPU).
  The picture is taken one frame after the press; if the game pauses or a cut-scene begins in that frame, nothing is taken
  (the log says "press F7 again"). The layers hold what Thermal Vision / Spirit Vision draw per body in that frame: the
  powers' own looks, Item Shine and the HUD are not in them. The Shadows page demonstrates Edge / Darkness only over a
  live paused game (Preview Live, a pause whose frame drew a shadow); from the title menu it shows the picture alone.
- **Depth of Field (DF359):** under Spirit Vision at Filter Strength Low / Medium the plain picture mixed back in is sharp
  too (Depth of Field is off for the whole frame). A Medium or High chosen in v3.58 now looks a little softer; Ultra gives
  v3.58's High back, v3.58's Medium has no exact twin. If v3.58 or older reads a v3.59 ini with Ultra, it uses Medium
  (logged as not a value).
- **Thermal Vision (TV359):** only the light grid is known to overwrite the depth (static reverse engineering): a room whose
  line says "HEAT SEEN THROUGH WALLS" with the grid's depth kept would have another overwriter (report the room). A pause
  taken under Thermal Vision keeps its Spirit Vision preview layer from a frame with the true depth: its haunting auras
  look dimmer in that preview. A pause taken under another filter and previewed as Thermal Vision may show heat through
  walls in that preview only. Footprints are placed every 40 units of walking at a fixed distance from the walking line
  (not from the feet's bones), their shape and size fixed per body; the title-menu preview scene's footprints stay ovals.
- **Filter looks on the bars (FT359):** judged on procedural renders (`staging/v359_feedback/w4_themes/renders/`); a
  filter changed during a pause shows its bar look at once when play resumes (no blend); the curse ring is not themed.
- **Enemies (EN359):** bar heights come from each model's standing pose (a head bent forward may leave the bar a little
  high, never lower than in v3.58; with the camera so close that a head's top is above the picture, the bar stays at the
  picture's top edge). A pinned Randomizer victim is still lost in a room the Randomizer leaves as placed (Enemies Off, a
  full room) and across a save (the Sword's pin stays). Followers come back only from a save made with v3.59, while the
  side file has its entry, and only into free enemy slots (64 of 64 used: one is left out, logged). An older Refined
  reading the v3.59 side file stops at the first entry that holds randomized followers.
- **Reveal Method's portal (FI359):** the victim's wait uses its AI state 9 steps 3 .. 5 from the decompilation (the
  verbose "arrives" line logs every arrival's AI state, step and animation); the floor is taken under the body's centre (a
  steep slope under the portal's side can still meet a lower corner); under Spirit Vision the ghost's own 32 strands are
  covered by the edge world (Refined's 8 sticky strands show); the story ghosts (Cynthia, Jasper, Andrew, Richard) get the
  floor fit but no wait / lift.
- **Ghost Teleport across heights (GT359):** up or down is chosen by the floor the way she faces, not by the camera: on
  flat floor below a balcony she warps flat (face the stairs to go up). The landing is the farthest floor in height within
  the reach, so on the spiral staircase she lands a little past one turn; `GhostTeleportHeight=1300` gives exactly one turn
  there. A standing enemy she faces still wins over the stairs. A companion stays on the storey she left. The first warp
  in a many-storey room builds a bigger floor map (a few more milliseconds once a room visit). In a room without a solid
  map there is no landing at all (as v3.52).
- **Cut-scenes and views at the gameplay rate (FR359):** effects shared with gameplay are as fast at N as they already are
  in gameplay (the film grain's flicker, scratches and picture jumps; the candle flipbook of scene 0x41; one swirl in scene
  0x11; the grain fades back faster in the about 20 scenes that zero it). At 180, fades sized 0x80 / fps take their v2.0
  floor (a 0.27 s window fade takes 0.71 s, as everywhere at 180). The cut thresholds (per 1/30 s: a camera move over
  150 u, or over 40 u at 4 x its last move, a turn over 12 degrees, a view-angle change over 8 %, an actor jump over 250 u)
  are proven on paper: a real camera move faster than that shows 1/30 s of stock-looking motion, a tiny jump-cut below
  them one blended picture; verbose logs name every held cut. The window view's lamp-dimming chance at 180 is 1/1024 a
  frame (stock-exact would be 1.33 / 1024).
- **Controls (CT359):** the control loss's cause is inferred from the code; the episode lines confirm it in the next play
  (an episode that "held ... let go by its time ran out" under the Shoulder camera with Omni On is the old symptom).
  Lock-On Walk steps at the ready stance's one speed: a light push walks as fast as a full one. A slight stick move after a
  fixed-camera cut switches to the new camera (as the 8-way stick did).
- **Sound and faults (SD359):** after the sound device goes away the game stays silent until it is restarted, even when
  the device comes back (DirectSound does not come back in-process). With Playable Eileen a 2D / 3D sound started on a lost
  device is skipped by PE's guard; without PE it is Refined's silent stand-in. A sound buffer made before the device went
  away keeps DirectSound's own error codes. The fault watch notes first-chance faults of every thread, also ones another
  module handles itself (the line says where, not who caught it). The Direct3D stop leaves the screen filter pass, the HUD
  bars, Item Shine, the menus and the preview on (each has its own guard). Following a new sound device live is not built.
### Known limits (v3.58.0)

- Not yet installed or tested in game (every v3.58 part is built and tested offline only).
- **Background Mute after an exit behind other windows (SD358, SD358-001):** Windows remembers only "muted", not who muted
  it. SH4Refined.muted names the sessions Refined muted, and the next start unmutes those if they are still muted: a mute
  made on the same session by something else after the game ended (Windows' Volume Mixer does not list a game that is not
  running; another mixer program or an edit of Windows' settings could) is undone at that start too. A session whose
  identity cannot be read is never muted by Refined (so it can never be left muted by it). Between the start of the game and
  its first frame (about a second) a mute left by the last exit is still on. A sound session on a device that is not there at
  the next start stays named (and muted) until a start finds it, 30 days at most; the log names it.
- **SH4Refined.muted cannot be written (SD358-002):** it is written whole to a temporary file and then put in place; if that
  fails (a full disk, a read-only game folder), the old one stays and Refined does not mute a session it could not name: that
  session's sound goes on behind other windows (logged, at most 3 lines; sounds that start later follow DirectSound's own
  focus rule). If the rewrite fails right after you changed a muted session in the Volume Mixer, the next start may still
  unmute that one. (v3.58 SD358-003: a failed rewrite is tried again at each later pass, every 2 s behind other windows and
  at the next focus change; the same holds when a rewrite after an unmute fails and you mute that session in the Volume Mixer
  before a rewrite works, then the game is killed.)
- **A mute that was not confirmed (SD358-003):** each entry of SH4Refined.muted is written as "pending" before Refined mutes
  the session and rewritten as "muted" once the mute worked; only a "muted" entry unmutes at the next start, so a failed mute
  can never undo a mute you make later. If the mute worked but no rewrite reached the file before the game was killed, the
  next start leaves that session muted and the log says so ("pending ... if the game stays silent, unmute it in the Windows
  Volume Mixer"): unmute the game there.
- **Value box (MN358):** a value whose text changes with the value (a number row) and turns out wider than the page's measure
  grows the box once (logged); the page keeps the wider box until it is shown again. Without the themed layout (it failed to
  build) or with one of the four old hooks not stock, the old arrows (logged).
- **Preview / Filter Strength (PV358):** Thermal and Spirit Vision over the stock picture (title menu, or Stock in a pause) show
  only their palette / edge world: a picture has no bodies or ghosts to redraw (their hot bodies / ghosts show over a pause's
  own scene with Live). Filter Strength Low / Medium copies the frame once a frame while a filter is on (one more full-screen
  target of the screen's size: 14.1 MB at 2560x1440, released when the strength goes back to High / Ultra or the Filter to
  None, and at every device reset); if the copy fails 3 times the filter shows at High for the session (logged). Ultra draws
  Thermal and Spirit Vision as High. In the frame a pause picture is taken, the preview's heat layer writes the bodies'
  depth (as live Thermal does): sprites behind a close-camera-faded player may be hidden by her in that one frozen picture.
  With Preview Off the Shadows page shows no split preview; its Darkness row then says "How dark shadows are.".
- **Randomizer (RZ358):** Enemies Return Off: a randomized body that went through a save and a load stays dead even after you
  leave that world through its hole and come back (the game itself would bring it back there). After a load a randomized
  body is not shown (it stays dead); its bodies of the stock type are shown as before. A Tremer still stands again at its
  room's next visit 4 times in 10 when killed with Enemies Return Off (the game's own coin flip at its death; By World keeps
  every Tremer's body). A victim ghost pinned by the Sword keeps its pin through rerolls; a pinned randomized ghost is left
  out of a save as before. With Spawn Site On copies stand away from their originals (sites keep 800 from where you
  arrive). A drawn copy type needs its files: at most 16 extra files a room (shared with the placements and Enemies
  Follow); copies of types that do not fit keep their original's type. A randomized body without a kill index (none in the
  stock game) whose type cannot be made in its room would stand again; logged.
- **Enemies (EN358):** a ghost that is completely see-through (inside a wall) has no bar until it is drawn again. A followed
  victim the randomizer drew is not in a save (as every retyped monster since v3.49): after a load in another room it is
  gone from there. Walter's revive bar is read from the GOG v7 code (two byte checks); if they differ (another mod), only
  his health bar shows while he is down (logged once). In-room Pursuit (Normal / Forgetful) acts on the male victim 0B only,
  as before; 0C / 0D victims chase by the game's rules.
- **Reveal Method's portal (FI358):** built and tested offline only (the layouts on `staging/v358_feedback/w5_portal/portal_sheet.svg`,
  the rules in the native test): the look in the game, the stacking of the overlapping pieces' layers and the strands'
  thickness are first judged by the user. The game skips a whole grid piece when any of its points is off the screen (its
  own rule), so near the screen's edge a big portal loses some of its outer pieces. The cost on the graphics card is not
  measured (the log's "portal draw" is the processor's time); the own limit guards that time only. Thermal hides ghosts,
  so a ghost that arrives while Thermal is on has no portal (as before); a portal already open stays and reads as a cold
  dark stain. Under Spirit Vision the tar shows as dark outlines. With 8 portals open at once a ninth arrival fades in
  without a portal (as before; a portal whose strands still hold is never taken over).
- **Ghost Teleport (GT358):** particles and effects drawn after the actor models and behind her (fog sprites, sparks, blood
  mist) are hidden inside her outline while she fades; her real-time shadow goes and comes at half opacity; under Spirit
  Vision the embers already thrown by her soul fire fly on for a moment. `GhostTeleportFadeDraw=1` gives the one pass look
  (no pre-pass) for comparison.
- **Shadows / effect budget (GX358):** stock Off keeps the real-time shadows of Room 302's living room, most of the Water
  Prison and Hospital rooms 1 / 1F, and the Tremers' wall shadows everywhere (as the unmodded game does). Powers turned on
  together build up over 0.5 - 6 s (thinned first, then back); on a PC that holds the rate with every power the build-up is
  all that shows. A power whose own drawing costs under 0.03 ms a frame is not seen starting (then v3.56's rules apply).
  The guard can now step after about a second of clear slow motion once the budget is out of options: a heavy stretch can
  cost 180 for 10 minutes (the retry and the two-steps lock are v3.56's).
- **Sound (SD358):** the session mute was not run in the game in this round; the log says which way Mute works. 3D sounds
  started at 0 begin at the game's -96.5 dB (inaudible) until their next volume update (Play3D's own first SetVolume
  0x40A021 is not hooked). Unmuting the game in the mixer while it is behind other windows under Mute: Refined mutes it again
  within 2 s.
### Known limits (v3.56.0)

- Not yet installed or tested in game (every v3.56 part is built and tested offline only).
- **Folder click (MN356):** a click on a folder row's name (or on a row other than the cursor's) needs the menu mouse hooks of
  `[Window] Menus43=1` (the default); with `Menus43=0` a click on the cursor row's triangle or value column still opens it. A
  click while a page slides or fades, or while a page-strip click waits, is not taken (the log says so; the page strip uses
  the same rule): click again once the page is still.
- **Value lines (MN356):** a value line comes from the plan's words when the row's own code has none for that value; a value
  whose word is not the plan's (a number, a sixth monitor) keeps the row's line and the log names it once. The Film Grain and
  Shadows switches now show Refined's own "Off" / "On" (the same words) so their lines are found.
- **Sound (SD356):** the sound still stays on the device the game started with: connect the headset (or set it as Windows'
  default) before starting the game, or restart the game after the change; Refined says when a restart is needed. Background
  Play acts on sounds that start after the change; the FMVs (DirectShow) keep their own focus rule. The keep-awake signal
  cannot help when the silence has another cause (a Bluetooth headset switching to its hands-free profile); a headset that
  treats a -72 dBFS 45 Hz tone as silence may still fall asleep: raise `[Sound] KeepAwakeLevel` (up to 64) or use Background
  Play. With `[Sound] Enabled=0` none of this runs.
- **Frame rate (FR356):** the guard looks only at gameplay frames above 60 fps in FrameMode 0 (FrameMode 1 has its own
  `InterpAutoLower`); a step down lasts at least 10 minutes even if the slow scene was short, then one try at a room change;
  the Options row still shows the rate you chose while the guard holds a lower one (the log says which rate runs); Walter's
  arm-gun flash in the final fight is still 4 ticks long; the final room's ending fade (and every fade sized `0x80 / fps`) is
  1.5x quick at 180 only.
- **Powers (PW356):** the 30 % was chosen on an offline sheet (`tools/ots_fade_preview.py`): `[Gameplay] AfterImageOtsFade`
  changes it without a new build; a copy right at the camera is dimmed too; a tested step's verdict can be fooled when the
  scene changes within its 1.5 s; a PC that can never hold the rate sees a short thinning of the sparks at most every 20 - 120 s
  while the budget tests (the rate guard is the cure there); Ghost Teleport has nothing to thin; the Effects page's preview
  right after a thinned stretch can show Death Presence's trail fire thinner until play resumes.
- **Effects preview (PV356):** the pause layers need the pause picture on the GPU: the first pause that saves `preview.dds`
  and a pause whose frame F7 is saving keep no layers (logged); Death Presence, Echo and After Shock are not in the previews; a
  body another effect hid in the pause frame has no heat there; a pause taken while Thermal is live has no ghosts in its
  Spirit Vision preview; the title scene's ghost has no hauntings / portals of its own.
- **Randomizer items (RI356):** the visit counts are memory only: after a restart, a loaded save shows "the seed's own" draw
  of its world until you next enter a world (the same draw for every load, never a fresh one); a save of world A loaded while
  you are in world B takes back A's last visit of this session (if you entered A again after saving, that newer visit);
  without the subtitle hooks (another mod on 0x559B64 / 0x559D34) the seed line is drawn at full size (logged), without the
  description hook (`[Window] DescFit=0`) it is not drawn; Eileen Outfit keeps its own per-world counter: a load can still
  change the companion's outfit (cosmetic).
- **Enemies / Spawn Site (RE356):** a monster made a ghost may follow you through its world by the game's own ghost rule (not
  one of Refined's followers, copies or pursuers); a ghost outside its own world may be silent; the floor map takes up to
  40 ms at a room load.
- **Enemies Return (ER356):** By World's released event dogs of Subway room 2:2 (after their event): a load before you reach
  2:2 forgets their "stand again awake" mark and they come in their event mode; By World judges a Randomizer placement by its
  stock type at the world entry; killed copies (Enemy Copies) are never saved (a title load's world reset forgets them); the
  world-visit rule reads the game's own enemy manager (0xFD0BA4): a mod that wrote it would make a load look like a room change.

### Known limits (v3.55.0)

- Not yet installed or tested in game.
- Music Volume / SFX Volume: their bars are drawn by their record through one patch of the game's row draw
  (0x525672, 6 bytes, byte-checked). If another mod changed those bytes, the two rows keep the names BGM Volume /
  SE Volume (still on Sound, still bars) and the log says why.
- The Subtitles, Film Grain and Shadows switches (row 0 of their folders) also flip on Enter, as the game's own
  On / Off rows do.
- Clicking a name in the page strip needs the menu mouse hooks of `[Window] Menus43=1` (the default); with
  `Menus43=0` the strip is not clickable (Q / E and the arrows still work). A page in the same slot as the one shown
  (Display / Sound, Controls / Effects, Interface / Gameplay) or a click on a folder page goes through the fade, as a
  folder does; the others slide.
- Wall Zoom lists On before Off (the camera's own value order, as in the pause menu).
- Without the Options sub-screen fade (see the log) there are no folders, so the layout falls back to v3.54.0's
  places (as `StockMoves=0`).


## Options names (v3.53.0)

### Old name -> new name (v3.53.0)

| Where (today) | Old | New |
|---|---|---|
| Option 1 | page "Option 1 (Video&Sound)" | **Display** |
| Option 1 | Sound (Monaural / Stereo / Headphones / Surround (3D)) | **Sound Mode** (Mono / Stereo / Headphones / **Surround**) |
| Option 1 > Sound page | "Back to Option 1." | "Back to Display." |
| Option 2 | page "Option 2 (Control)" | **Controls** |
| Option 2 | Button Config | **Buttons** |
| Option 2 | Default Control | **Default Speed** (Walk / Run) |
| Option 2 | Head Motion (Off / Slight / On) | **Head Bob** (Off / Slight / **Full**) |
| Option 2 | First Person Movement (Rotate / Sideways) | **Left / Right** (**Turn** / **Strafe**) |
| Option 2 | First Person Camera (Normal / Reverse) | **Invert Look** (**Off** / **On**) |
| Option 2 | Omni-Directional Movement | **Analog Movement** |
| Option 3 | page "Option 3 (Others)" | **Interface** |
| Option 3 | Noise Effect | **Film Grain** |
| Option 3 | Hide Gauge (Off / On) | **Health Gauge** (**Always** / **Auto Hide**) |
| Option 3 | Hide Icon (Off / On) | **Item Icons** (**Always** / **Auto Hide**) |
| Option 3 | Realtime Shadow | **Shadows** |
| Subtitle Style | page "Subtitle Style" | **Subtitles** |
| Subtitle Style | Effect / Exit | **Appear** / **Vanish** |
| Subtitle Style | Edge: Outline+Shadow | Edge: **Both** |
| Screen Effects | page "Screen Effects" | **Effects** |
| Screen Effects | Noise Strength / Noise Type / Noise Colour | **Grain Strength** / **Grain Type** / **Grain Colour** |
| Screen Effects | Cut-scenes | **Cut-scene Filter** |
| Screen Effects | Filter: Night Vision Mono | Filter: **Night Mono** |
| Screen Effects | Colour Grading | **Colour Grade** |
| Screen Effects | DoF Strength | **Blur Strength** |
| Shadows | Shadow Edge / Shadow Darkness | **Edge** / **Darkness** |
| Option 4 | page "Option 4 (Presentation)" | **Presentation** |
| Option 4 | Monitor: Main Display / Secondary / Tertiary / Quaternary Display | **Main** / **Second** / **Third** / **Fourth** |
| Option 4 | Opening | **Start-Up** |
| Option 4 > Room 302 | page "Presentation: Room 302" | **Room 302** |
| Option 4 > Room 302 | Look Feel | **Look Smoothing** |
| Option 4 > Room 302 | Back: "Back to Option 5 (Gameplay)." (a text bug) | "Back to Presentation." |
| Option 5 | page "Option 5 (Gameplay)" | **Gameplay** |
| Option 5 | Extended Toolbelt (Off / On) | **Toolbelt** (**10 Items** / **20 Items**) |
| Option 5 | Stackable Items | **Item Stacks** |
| Option 5 | Special (folder) | **Powers** |
| Player | Movement Speed | **Move Speed** |
| Player | Medallion Durability | **Medallion** |
| Player | Grab Breaker | **Grab Escape** |
| Enemies | Enemy Copies | **Extra Enemies** |
| Enemies | Enemies Follow (Monsters + Victims) | **Door Chase** (**Both**) |
| Enemies | Enemy Pursuit | **Pursuit** |
| Enemies | Enemy Health Bars (Locked Target) | **Enemy Health** (**Target**) (v3.83.0: Interface > Health Bars > Health Bars, Target) |
| Enemies | Revive Enemies | **Enemies Return** |
| Enemies | Fade In: Fade + Portal | Fade In: **Portal** |
| Special | Echo Doubles: Shadow Copy / Shadow Cast | Echo Doubles: **Copy** / **Cast** |
| Randomizer | Room 302 (Out / In) | **Room 302 Items** (**Stay** / **Change**) |
| Randomizer | Change Each Visit | **Reroll Visits** |
| Randomizer | "Next door." | "Next room." |
| Option 6 | page "Option 6 (Extra Menu)" | **Pause Menu** |
| Option 6 | Storage Chest ... Eileen Outfit: Off / On | **Hidden** / **Shown** |
| Option 6 | Camera: OTS / Game / Playable Eileen | Camera: **Shoulder** / Game / **Eileen** |
| Option 6 | (the unused Save Bank row's texts) | gone (Q / E in the save list choose the bank) |

### Screen words and ini words (the ini is unchanged)

| Row: screen word | ini value written |
|---|---|
| Monitor: Fifth (v3.64.0) | `[Window] Monitor` the device name (the row's screen word only) |
| Quick Charge: x1.5 / x2 / x3 | `[Gameplay] QuickCharge` 1.5x / 2x / 3x |
| Camera Mode: Game / Shoulder | `[Camera] Enable` 0 / 1 |
| Toolbelt: 10 Items / 20 Items | `[Gameplay] ExtendedToolbelt` Off / On |
| Door Chase: Both | `[Gameplay] EnemyFollow` Monsters + Victims |
| Enemy Health: Target (v3.83.0: Health Bars: Target) | `[Gameplay] EnemyHealthBars` Locked Target |
| Echo Doubles: Copy / Cast | `[Gameplay] Echo` Shadow Copy / Shadow Cast |
| Reveal Method: Fade In / Portal | `[Gameplay] FadeIn` Fade / Fade + Portal |
| Film Grain > Strength: Ultra | `[ScreenEffects] NoiseStrength` Very High |
| Room 302 Items: Stay / Change | `[Randomizer] Room302` Out / In |
| Edge (Subtitles): Both | `[Subtitles] Edge` Outline+Shadow |
| Filter: Night Mono | `[ScreenEffects] Filter` Night Vision Mono |
| Filter: Thermal Vision (v3.59.0) | `[ScreenEffects] Filter` Thermal |
| Menu Font: Cormorant / Crimson | `[Textures] MenuFont` CormorantGaramond / CrimsonText |
| Pause Menu rows: Hidden / Shown | `[ExtraMenu] *` 0 / 1 |
| Sound Mode: Surround | `[Sound] Mode` Surround |
| Health Gauge / Item Icons: Always / Auto Hide; Head Bob: Full; Turn or Strafe: Turn / Strafe; Invert Look: Off / On | the game's own Options bytes (cfg+0x09 / 0x0A / 0x08 / 0x17 / 0x16), unchanged |

The settings table (`## Settings`) keeps its keys; only the "(Options > ...)" paths in its descriptions change, by the
old -> new table above (for example `[Gameplay] MoveSpeed`: "Options > Gameplay > Player > Move Speed").

## Adding your own content

(v3.68.0) Your own pictures and fonts go in `SH4Refined\custom\` in the game folder. The installer makes it, empty.
SH4 Refined only reads it (never a write, a move or a delete; the dump goes to `SH4Refined\logs\custom_dump\`); updates never touch it; an uninstall asks first (default
No). The same how-to is shipped as `SH4Refined\custom_example\README.txt` (with `load_order_example.txt`).

### The folder and the order
```
SH4Refined\custom\
  widescreen\  textures\  fonts\  spots\   your own loose files: the TOP layer
  load_order.txt                     optional: pack folder names, top line wins; "-Name" = off; "#" = a note
  Perfect End Strange Memos\         a pack = any other folder, with the same kind folders inside
    pack.txt                         optional: name=, author=, version=, url=, description= (logged)
    widescreen\5b12cc95feadefc9.dds
    places\new.things.txt            optional (v3.113.0): new enemies and pickups, see "New enemies and pickups in a pack"
    spots\rl00a.spot                 optional (v4.1.0): paint on single spots of a room, see "Painted spots"
    places\my rooms.patch.txt        optional (v3.105.0): moves enemies and things of the rooms (v3.110.0: and more), see "Place lists"
  _Old Experiments\                  a folder starting with "_" is off
```
For each picture on its own: the mods that are on, in their order (see "Several mods at once" below), then SH4 Refined's own files,
then the game. As long as no pack has ever been chosen: your loose files, then the packs in `load_order.txt` order, then the other
packs A..Z. A file that cannot be used is logged once and the next one down is used (every
file a picture has is a fallback, however many). Two
layers with the same picture: the higher one is used, the log names both. `widescreen`, `textures`, `fonts`, `presets`
`preview` and `spots` are kind names, never packs; one level of packs (no packs inside packs); at most 31 packs.

### Several mods at once (v3.117.0)
```
[Content]
Packs=My Edit 1|Blue Memos|HD Fonts
Pack=My Edit 1
```
`Packs` in `SH4Refined\SH4Refined.ini` is the list of the mods that are on: names of folders in `custom\`, a `|` between them, 31 at most.
**The first one wins.** Empty = all off. A folder that is not there is passed over (the log names it), the others work. A mod in the list
is on even if `load_order.txt` has a "-" before its name. `Pack` always holds the first name, for older versions of SH4 Refined; if you
write the list by hand, write both. If the two do not fit together, only `Pack` counts: then an older program wrote it last.

What happens when two mods want the same:

| | Which one counts |
|---|---|
| Pictures, Wide Art, fonts | for each picture the first mod that has it |
| Place lists | the first mod for each thing: an enemy, a pickup, a door, the numbers of one kind of enemy. Everything else in the lower mod's lists still works |
| `settings.ini` | only that of the first mod that has one |
| New enemies and pickups (`new.things.txt`) | only those of the first mod that has some |

- **Options > Gameplay > Custom Content > Packs** shows the list as **My Mods (n)**, between Off and the single packs. A step to a single
  pack puts that one alone in the list's place; a step back brings the list again, and No at the exit of the Options puts everything back.
- **The list is made** in SH4 Content Manager (0.9.0 or later, in this package), by hand in the ini with the game closed, or by the editor in the game:
  what you save there goes to the front, and the others stay on behind it.

### Names
`<16 hex digits of the key>[any text].dds` (`5b12cc95feadefc9 - my memo v2.dds`), or a stock name below
(`shiromemo.dds`). The key is the first 16 hex digits of the MD5 of the game's original picture as stored in its bank, the
same key as `[Textures] Pack` and SH4 Texture Studio. Find it in the table below, in the log (`wide art: <key> (<name>)
ready`, or `menus wide: ... no Wide Art (<key> is not in the pack ...)`), in the dump's file names, or for world textures
with `[Textures] LogTextures=1`.

### Wide Art files (`widescreen\`): three kinds, found from the middle
| Middle of the file | Kind | What you see |
|---|---|---|
| exactly the game's picture (1x files only) | **locked** | your sides, the game's picture |
| fully transparent (alpha 0) | **fill** | your sides; the game's picture is put in at load (the file holds none of the game's own pixels: best for sharing) |
| anything else | **own centre** | your picture replaces the game's at every shape: wide shapes draw your whole file, 4:3 (and Menu Sides = Black) shows its middle; a 2x file is always this kind, because a 2x file never counts as locked |

- Size for a 512 x 512 picture (every memo and menu): height 512 (or 1024 for 2x), width over 512 (1024 at 2x). 1366
  covers every shape up to 32:9; 683 is enough for 16:9, about 920 for 21:9. The middle 512 columns start at
  (width - 512) / 2 (427 for 1366). Rows 448..511 are never shown. One texel is about 7 : 6 wide on screen: a
  square-pixel drawing must be squeezed to 85.7 % width.
- DDS, uncompressed B8G8R8A8 (32-bit with alpha), no mipmaps (they are ignored). A file in RGBA order is swapped on load.
  At most 32 MB a file, 1x or 2x. A 2x file always replaces the whole picture, middle included: keep the middle at 1x
  if you only want new sides.
- `textures\<key>.dds` (DXT1 / 3 / 5 or 32-bit, any size, mipmaps) replaces a texture at its own shape. A replaced memo
  keeps SH4 Refined's wide sides under it in wide shapes (`[Custom] StockSidesUnder=0`: black); the title / Options /
  Load Game backdrops get black sides beside a replaced picture.
- `fonts\<name>.sh4font` with `[Textures] MenuFont=<name>` (the row shows "Custom"); keep the OFL licence text with it.

### Painted spots (`spots\`, v4.1.0): paint on one place of a wall
A picture of the game is used on many walls, so a repainted one shows at all of them. A painted spot shows at one place only: a stain, a
poster, a mark. SH4 Texture Studio makes the files; do not write or change them by hand.
- **Files:** `spots\<room file>.spot` (`rl00a.spot` belongs to `rl00a.bin`), and beside it one picture for each spot, `<key>.dds` (DXT5; the
  key begins with `5b07`). They lie in the folder `spots` of a pack. Your own loose folder `custom\spots\` counts only as long as no pack was ever
  chosen, like the other loose files.
- **Several packs:** the spots of all packs that are on are shown; where two lie on the same place, the upper pack's is on top.
- **On loose things too** (v4.4.0): a fridge, a cupboard, a lamp, a picture on the wall that the game draws by itself. The paint shows only while the thing is there, and moves with it.
- **How it looks:** a spot is lit like the wall or thing it lies on, in Darkness too, lies under fog and mist, and goes away with its wall or thing under See Through
  Walls. Thermal Vision, Spirit Vision, Night Vision and Night Mono treat it as a part of the wall.
- **When it shows:** at the next entry into the room. With Live preview in SH4 Texture Studio, a repainted spot shows at once.
- **Limits:** 64 spots a room, a picture up to 2048 x 2048, and the pictures count in `[Custom] MaxMB`. A file that was made for another version
  of the room, or that is damaged, is left out whole; the log says why (`painted spots: ...`). Two rooms of the Forest World have a second room
  model (`fr50`, `fr51`, `fr52`); spots on that one are not shown.
- **Off:** the pack is the switch. `[Textures] PaintedSpots=0` in `SH4Refined\SH4Refined.ini` takes all spots away, also while the game runs.

### The editor in the game (v3.111.0)
Fly through the room you are in and change what is in it: put in new enemies and pickups (v3.113.0), move and turn enemies and things,
take enemies out, choose what a pickup holds, change the health, speed and damage of a kind of enemy, lock or open doors. Try it at
once, then save it as a pack of your own.

- **Open it:** the floating menu (F8), page Travel, the first row **Editor**. The game stands still behind it. It cannot be opened
  on the way through a hole, while a message is up, in a cutscene, or when `[Menu] LivePicture=0`. `[Menu] Editor=0` in `SH4Refined.ini` takes the
  row away.
- **The signs:** a triangle is an enemy, a disc a pickup, a tall box a door, a lozenge everything else. Dim signs cannot be changed;
  the panel says why. A white dot in a sign means changed. A plus in a sign, with a ring and an arrow on the floor, is a new thing of
  yours that is not in the room yet: the ring shows how much room it needs, the arrow where it looks.

| | Keyboard and mouse | Controller |
|---|---|---|
| Look, fly | right mouse button held: look; W A S D: fly; E / Q: up / down; Shift: faster; wheel: speed | right stick: look; left stick: fly; triggers: down, up; left stick pressed: faster |
| Choose | click a sign; Tab: the next one; L: the list, Enter flies there | aim the cross, A; Y: the list |
| Something new | N: "New enemy" and "New pickup" are the two top lines of the list | Y: the list, the two top lines |
| Move | drag it over the floor; arrow keys: small steps; Page Up / Down: height | X: take hold, left stick, triggers: height, A: put down |
| Turn | drag the ring round the chosen thing (Ctrl: steps of 15 degrees; Esc or the right button: back); or R, T | hold it: right stick; LB / RB: a step |
| Change it | Enter: the panel; Tab: the other page (all enemies of its kind) | D-pad: the panel; LB / RB: the other page |
| Undo, again | Ctrl+Z, Ctrl+Y | nothing chosen: D-pad left, right |
| More light | B: twice, four, eight times as bright, off | nothing chosen: X |
| Paint this (v3.118.0) | P: the place under the mouse | D-pad: the panel, the line "Paint what is in the middle" |
| Back to where you began | H | right stick pressed |
| Play it | F5 | Menu |
| Leave | Esc | B |

(Buttons as on an Xbox controller; the line at the bottom shows your own controller's names.)
- **Play it** closes the menu and loads the room again with your changes in it. Enemies that you killed there stand up for the trial. What
  you pick up stays picked up. The trial ends when you leave the room, open the editor again or choose a pack; your changes stay in the editor until you save them or close the game.
- **The ring (v3.114.0).** The chosen thing has a ring on the floor with an arrow that shows where it looks. It lights up under the pointer:
  drag it round, and the thing turns with it. From very low down, drag it sideways. Something that cannot be turned has no ring; its panel
  says why. A sign under the pointer goes before the ring.
- **Save as a pack** asks for a name the first time (v3.114.0). "My Edit 1" (then 2, 3, ...) stands there already: Enter or A keeps it, or
  type your own, up to 32 letters. Another name needs a keyboard; there are no letters on the screen. Esc or B saves nothing, and your
  changes stay in the editor. The pack is the folder of that name in `SH4Refined\custom`, and it is in use from then on, before all other mods
  that are on (v3.117.0; they stay on). Only if another mod has new enemies or pickups and yours has some too, those of the other one are
  off, and the message says so.
  - While your own pack is in use, the editor goes on with it and saves into it without asking (with several mods on: the first one that is
    yours). **Save under another name** below it makes a second pack that takes its place; the first one stays as it was last saved, and is off.
  - **You have a pack with this name already?** "Add to it" puts your changes into that pack; where both changed the same thing, yours count.
    "Another name" lets you type again.
  - A pack made by somebody else, or one of yours whose files you changed by hand, is never written over: you are asked for another name.
- **To share it,** copy the folder. To rename it later, change `name=` in its `pack.ini`. The files are the place lists described below.
- **Paint this (v3.118.0).** Hands the place you look at to SH4 Texture Studio: the same room, seen from where you are, with the picture that
  is there ready for painting. P takes the place under the mouse; the line in the panel, a controller, and P while the right mouse button is held
  take the middle of the picture. If the Studio is open, it goes there at once; if not, it goes there when you open it.
  - **It needs a version of SH4 Texture Studio that can do this,** the next one after 1.19.5. Until that one is installed and was opened once,
    the line is grey ("Needs a newer SH4 Texture Studio"), and P only tells you so.
  - Nothing in the game changes by it. The line is not there without SH4 Texture Studio or with `[Textures] Poke=0`.
- **New enemies and pickups (v3.113.0).** Choose what it is; it then hangs on your mouse or stick over the floor. Put it down, turn it, "Play
  it". Enemies: Sniffer Dog, Tough Sniffer Dog, Hummer, Gum Head, Twin Victim, Whitestool, Bottom; since v3.115.0 also Thief Gum Head, Tremer,
  Wall Man and Wheelchair, since v3.120.0 six ghosts: Victim 01, 12, 10, 14, 13 and 04,
  since v3.121.0 also the ghosts of Cynthia, Jasper and Richard, since v3.122.0 Andrew. Pickups: the two kinds of bullets,
  Silver Bullets, Holy Candle, Sword of Obedience, Saint Medallion, Nutrition Drink, Ampoule, Portable Medical Kit. No weapons and no key items.
  - Up to 8 new enemies and 8 new pickups in a room, 256 in a pack. Some rooms take no new enemies, because their story needs them as they
    are, and Room 302 takes nothing new; the line in the list is grey then and says why.
  - **Wall Man:** he hangs on a flat, free wall and looks straight away from it. Choose him in the panel close to a wall; when you move him he
    goes along that wall, or to the next one that is near. He cannot be turned or put higher. Too far from a wall he is passed over, and you are told.
    In a room that lacks the picture of the stain on his wall he is not made, and the panel says so.
  - **Wheelchair:** only in two rooms, 5:17 (Building World) and 7:32 (Hospital World): it needs a way to roll along, and the game has one there. In
    the Hospital World the story takes all Wheelchairs away at some point, yours too. **Tremer:** not in 2:3 (Subway World). The panel leaves out what a room does not take.
  - **The ghosts (v3.120.0):** as in the game a ghost never dies. Beaten down it gets up again, and when you come back to the room it stands at its place.
    Only a **Sword of Obedience** holds it: it then lies there each time you come back, on both visits, and after saving and loading, until you pull the
    Sword out. The game has room for 18 Swords at once; when all are used, one more is lost and the ghost gets up (that is the game's own flaw).
    - Since v3.122.0 no ghost waits for the story: each stands there from the start of a game, also in the Water Prison, and the story does not
      notice it. **Victim 13:** not in 2:3 (Subway World).
    - "Play it": the Swords you use on your new ghosts come back to your belt when you leave the room. If the belt is full, the Sword stays in the floor
      and you can pull it out. A save made during the trial keeps the Sword in the floor. With Endless Swords on none was used up, so none comes back.
    - Two ghosts in rooms with the same number in two worlds need different places in the list. The editor takes care of that; if an enemy that is
      there already cannot become a ghost for this reason, it says so: add a new enemy for it.
  - **Cynthia, Jasper, Richard (v3.121.0) and Andrew (v3.122.0):** ghosts like the six, with the same Sword of Obedience. Since v3.122.0 they are there at
    any time of the story, also before that person has died, whatever the Randomizer's Ghosts Appear says. Some places stay without them:
    - Cynthia's ghost is not there while the living Cynthia is with you or in that room (Subway World, first visit).
    - Not in a room where the story shows the real person, where the game has its own ghost of that person, or in a boss's room. On Easy not in
      the three rooms of the Water Prison that the game keeps free of ghosts then (4:3, 4:13, 4:23). Cynthia: not in 2:3 and in no room 20. Richard: not in 5:3.
    - A Sword of Obedience in your Andrew holds him and does nothing else: the scene in the Water Prison and what it gives you come from the game's own Andrew.
    - If another mod has changed the game's code for Cynthia or Andrew, that one still waits for the story, and the panel says so.
    - A room takes only one Cynthia, one Jasper, one Richard and one Andrew, over both visits. If one is there already when you come in (from the Randomizer or
      following you), yours waits for the next time.
  - **Thief Gum Head:** steals one thing from you, as the game's own do: also a weapon, but not the one in your hand and no key item. It drops
    it when it goes down; what it still has comes back the way the game does it, in Room 302.
  - In the panel: another kind, on which visit it is there (both, only the first, only the second), take it away.
  - **Killed or taken is remembered in your save game.** What you left alive stands at its place again, healthy, when you come back. "Enemies
    Return" brings the killed ones back as it does the game's own. (A Whitestool can grow again while you stay in the room, as the
    game's own do; once you leave, it is gone.) A Supply Drop comes from each, once. With the pack off they are gone;
    with the pack on again it is as you left it. Another pack starts anew.
  - An enemy is not made when you would arrive within an arm's length of it, or when the room is full; the panel and the log say why.
  - The Randomizer, Enemy Copies and Enemies Follow leave them alone: what you put there is what you get.
- **Room 302 (v3.114.0).** You fly out of the eyes, your body is not drawn meanwhile, and leaving puts the view back where it was. The room shows
  its things, but nearly all of them belong to the story and stay: the panel says why. What can be moved, turned and changed are nine pickups that
  the game itself puts out only now and then: three in the living room (help after failed tries) and six in the laundry room (One Weapon Mode with
  the pistol). The doors stay as they are. "Play it" is there once Henry has woken up.
- **What it cannot do yet:** change key items, change what the story moves by itself. An enemy that the
  story may wait for cannot be taken out. A door that you lock may be one you need: the editor warns, and Travel gets you out.
- A changed pickup looks like the old item in the editor; "Play it" shows the new one. An enemy placed inside a wall or without a floor is
  refused, with the reason.

### New enemies and pickups in a pack (`places\new.things.txt`, v3.113.0)
One small text file in the pack's folder `places`, written by the editor in the game. Any other program may write it too:

    sh4things 1
    id 5E1A0911
    # anything you like to note
    enemy 2 5 1 0 10 0 -8120 0 455 90
    item 2 5 1 0 8 -8010 0 530 0
    end 5 C28746D7A9E66347

- `id`: 8 hex digits that name the pack's things in the save games; draw them at random once and keep them. Not 0.
- `enemy <world> <room> <slot> <visit> <type> <look> <x> <y> <z> <turn>`; `item <world> <room> <slot> <visit> <item> <x> <y> <z> <turn>`.
- World 2 to 8 and the room as the game counts them; slot 1 to 8 of each sort in a room; visit 0 both, 1 the first, 2 the second.
- Type and look: 2 0 Whitestool, 3 0 Hummer, 7 0 Gum Head, 8 0 Twin Victim, 8 1 Bottom, 10 0 Sniffer Dog, 10 1 Tough Sniffer Dog.
  Since v3.115.0 also 5 0 Wall Man, 6 0 Wheelchair (only in 5 17 and 7 32), 7 1 Thief Gum Head, 9 0 Tremer (not in 2 3). A version before that refuses
  the whole file when one of these is in it: none of the pack's new things are there, the pack's other files work.
  Since v3.120.0 also the ghosts 11 0 Victim 01, 11 1 Victim 12, 11 2 Victim 10, 11 3 Victim 14, 12 1 Victim 13 (not in 2 3), 13 1 Victim 04. Two
  ghosts with the same room number and slot in different worlds are refused with the whole file: give one of them another slot. A version before v3.120.0 refuses
  a file with a ghost.
  Since v3.121.0 also the ghosts 12 0 Cynthia (not in 2 3), 13 0 Jasper, 15 0 Richard: at most one of each in a room, whatever the visits, or the whole file is
  refused. A pack with one of them says `requires=3.121.0`; a version before that refuses the file.
  Since v3.122.0 also 14 0 Andrew, by the same rule; a pack with him says `requires=3.122.0`.
- A Wall Man's place is on the wall, 200 above the floor before it (y smaller by 200), and his turn looks straight away from the wall.
- Item: 1 Pistol Bullets, 2 Revolver Bullets, 3 Silver Bullets, 4 Holy Candle, 5 Sword of Obedience, 8 Saint Medallion, 9 Nutrition Drink, 10 Ampoule, 11 Portable Medical Kit.
- Places are the game's units (188 are about 1 m), y grows downward. Turn in degrees: 0 looks along +z, 90 along +x.
- Whole numbers, one blank between words, lines end with a line feed only. Enemies before items, then by world, room and slot.
- `end <number of lines before it> <sum of everything before it>` (FNV-1a, 64 bit, 16 hex digits). At most 512 lines and 64 KB. One bad line refuses
  the whole file; the log says which and why (`new things: ...`). A higher number behind `sh4things` means a newer version made it.
- One pack at a time can have new things; with several packs in use those of the first one that has some are made.

### Place lists (`places\`, v3.105.0): enemies and things of the rooms at other places
A pack may hold files `places\<any name>.patch.txt` (64 in all mods that are on; before v3.117.0: 8), made by the editor in the game or by SH4 Unreal's editor (its `patch.txt`, renamed). Each one gives
new places and turns to enemies, items and other things that a room holds.
- **To use one:** put the file into the pack's folder `places`, choose the pack in Options > Gameplay > Custom Content > Packs, leave
  the Options, then enter the room again. A changed file is read at the next Options exit. There is no key and no row: the pack is
  the switch. Loose files (without a pack) are not read.
- **What it may do:** change the place (x, y, z) and the turn of things that stand in the game's room tables, and since v3.110.0 the
  four things under "More than places" below. A file that changes anything else, was made for another exe, is cut or no longer
  fits its own sum is refused whole; the log says which line and why (`places: ...`). Limits: 2 MB, 40000 lines, places within 100000, turns
  within 100 radians. The game's own file is never changed.
- **Off or another pack:** the game's own places are back at once, seen at the next entry into the room.
- **The game's rules still hold:** an enemy that you killed stays dead, and one that you have met and left alive may stand where you
  left it (your save remembers it).
- **With the Randomizer:** Spawn Site leaves what a pack placed where the pack put it; Enemies may still change who stands there.
  An enemy that a pack took out stays out, with Enemies, Spawn Site and Enemy Copies too. A pickup whose item a pack chose keeps that
  item; all others are drawn as always. One of Playable Eileen's weapons that the Randomizer promises never lies on a pickup that a
  pack moved or changed.

#### More than places (v3.110.0)
The file has the same form: one line a change, `<address> <length> <new bytes> <old bytes>` in hex, lowest byte first, addresses
ascending. The last line counts the lines before it and carries their sum (FNV-1a, 64 bit): it finds a cut or a mistyped file, it
does not say who made it. The game's bytes must stand there as the file says, and the file is judged by its result: if one line is not
allowed, nothing of the file is used. SH4 Refined before v3.110.0 refuses such a file whole, so put plain moves into a file of
their own (`1 places.patch.txt`) and the rest into a second one (`2 more.patch.txt`). Two files of one pack must not change the same thing; of two packs the upper one counts.

| What | Allowed | Seen |
|---|---|---|
| An enemy is not there | the number behind command 12 of an enemy in the room table becomes 0; not for enemies that the game may wait for | at the next entry into the room |
| What a pickup holds | only pickups without a record of their own (bullets, drinks, candles ..; no weapons, no key items); new item 1 to 5 or 8 to 11 | at the next entry into the room |
| Health, speed and damage of an enemy kind | the table at `005B8D80`, per kind and look, for Easy, Normal and Hard; health 1 to 100000, speed and damage 0 to 10 times the game's own | health at the enemy's birth, speed and damage at once |
| Door locks | a row of a lock table must end as "locked for good" or as "always open" | at once |

- **Taken out:** nothing is written into your save; without the pack the enemy is back. A file is refused if it takes out Walter, One
  Truth, the helper, Andrew's ghost in the Water Prison World (it gives a key), or any enemy but a ghost that has a story flag, a shared
  number or an event mode, because the game may wait for it.
- **Pickups:** 1 Pistol Bullets, 2 Revolver Bullets, 3 Silver Bullets, 4 Holy Candle, 5 Sword of Obedience, 8 Saint Medallion, 9 Nutrition
  Drink, 10 Ampoule, 11 Portable Medical Kit. Some pickups stand in the list of both visits to a world and are the same pickup: change both to
  the same item, or the file is refused. One that you have already taken stays taken.
- **Enemy numbers** count for every enemy of that kind and look. Not every number does something: Gum Heads, Wall Men and Twin
  Victims take their damage from another table, and some kinds, dogs among them, go as fast as their animation. **Enemy Health in the floating menu
  multiplies on top of the pack's health.** Supply Drops looks at the new health and damage: a stronger enemy may drop better things.
- **Locks:** "locked for good" is type 4 with the message `00618B40`, both together (type 3 with `00618B28` or `00618B40` is fine too).
  The type alone would crash the game at the door, so half a pair is refused. "Always open" is type 5 with the first, third and fifth
  argument 0. A door that never opens in the game cannot be opened (often there is no room behind it). 22 doorways hold two or three doors
  for different parts of the story: they can only be locked, all of them together. A pack can lock you in: floating menu > Travel
  gets you out. The story does not notice a door that a pack opened.

An enemy that is not there:
```
sh4patch 1
exe 2793472 4e657c292036af18
# the dog of the ticket hall (Subway World) is not there
00680008 04 00000000 1F000000
end 4 7ec644ecd5939340
```
Another item in a pickup (both halves of the world):
```
sh4patch 1
exe 2793472 4e657c292036af18
# Blocked street exit (Subway World), both halves: a Portable Medical Kit for the Pistol Bullets
00680904 04 0B000000 01000000
00685044 04 0B000000 01000000
end 5 7d75282dcbeed558
```
An enemy kind with other numbers:
```
sh4patch 1
exe 2793472 4e657c292036af18
# Sniffer Dog, first look, Normal: health 120 to 240, damage 10 to 15
005B9988 04 00007043 0000F042
005B999C 04 00007041 00002041
end 5 b454dbcefb349517
```
A door locked for good:
```
sh4patch 1
exe 2793472 4e657c292036af18
# the later Ticket hall to the Station office (Subway World): locked for good
00633D04 04 04000000 01000000
00633D08 04 408B6100 4F080000
end 5 4be2eaae2e225a46
```
The same door always open:
```
sh4patch 1
exe 2793472 4e657c292036af18
# the same door always open
00633D04 04 05000000 01000000
00633D08 04 00000000 4F080000
00633D10 04 00000000 F88A6100
00633D18 04 00000000 40BC6200
end 7 ef2d24ea44781b4d
```

### The memo, step by step (Perfect End Strange's white memo)
1. The white memo is `shiromemo`, key `5b12cc95feadefc9`.
2. Copy `SH4Refined\data\widescreen\5b12cc95feadefc9.dds` (1366 x 512), or set `[Custom] Dump=1`, open the memo, and take
   `SH4Refined\logs\custom_dump\5b12cc95feadefc9 shiromemo template.dds` (transparent sides, the memo in the middle; also
   `... original.dds`, `... wide.dds` and `index.tsv`, which lists key, name, where, width, height, format, stock wide
   art, template width, stage, room and time). A dump file that is already there is never replaced: delete the old
   dump before you dump again. At most 256 pictures a start, none over 1024 x 1024. Set `Dump=0` again afterwards.
3. Paint, keeping the size (1366 x 512, or 2732 x 1024 for 2x). At 1x: the sides only (keep the middle as it is), or
   the middle too (your own memo), or clear the middle (fill: share it without the game's picture). A 2x file always
   replaces the whole picture, middle included: keep the middle at 1x if you only want new sides, and paint the middle
   at 1x or 2x to replace the memo itself.
4. Save as DDS B8G8R8A8, no mipmaps, as `SH4Refined\custom\widescreen\5b12cc95feadefc9.dds` (or in your pack's
   `widescreen\`).
5. Start the game, or open Options and leave them (the folder is read again), and open the memo (open it again if it was
   already shown). If `custom\` held no Wide Art or texture file when the game started, or Your Content was Off then,
   a memo at 4:3 and everything in `custom\textures\` show after one restart (the log says so); your sides at wide shapes
   show at once. `SH4Refined.log`'s
   `custom:` lines say what was used (`custom: shiromemo (5b12cc95feadefc9) from "your own files" ...: own centre ...`),
   what was not and why (`... not used: <why>: the next layer is used`) and any conflict.

### Stock names and keys (the 45 pictures with SH4 Refined Wide Art, GOG v7 English)
| Name (stock file name) | Key | Notes |
|---|---|---|
| `1stlet` | `41c351b3b55b9117` | memo / letter / document |
| `barmem` | `446280f9c1ab8428` | memo / letter / document |
| `bookred` | `1fddfbba9e9c17f2` | memo / letter / document |
| `childenv` | `190526e8b8fbd660` | memo / letter / document |
| `codepad_dark_mz38` | `6add275928449ed8` | dark code pad (DXT) |
| `codepad_mz38` | `1fc591bab1830da6` | code pad (DXT) |
| `cordmz` | `9c4aa3cee7cc87d6` | see-through memo |
| `dial` | `640c9d93a2a1b177` | memo / letter / document |
| `dialred` | `1ece3de0268f2ebd` | memo / letter / document |
| `dialred2` | `3f6ea19c2866a115` | memo / letter / document |
| `dialred3` | `a443b9fff435098f` | memo / letter / document |
| `dokubou` | `026d01cc2ea7c148` | memo / letter / document |
| `gameover` | `da5dd1a1a982c2a1` | Game Over |
| `hiseki` | `e5e694dbe35cf7d9` | memo / letter / document |
| `itembox` | `f614bc9374f7a0cc` | item box |
| `keypad_bd14` | `f4e1ef245d604db6` | key pad (DXT) |
| `kirehashi` | `87d120e937526318` | memo / letter / document |
| `konami0` | `5396e96e8727de1e` | opening logo |
| `konami1` | `1246170dd37e9d43` | opening logo |
| `kyoten` | `fbd19506b28aeb9d` | memo / letter / document |
| `letjos` | `c0743f7fb14ba7f3` | memo / letter / document |
| `lovlet` | `b7ca63cb0e36aed6` | memo / letter / document |
| `map_bg` | `2fa80955ef5651ca` | the map paper (DXT) |
| `mzrepo` | `b1170f658aec8bde` | memo / letter / document |
| `nursemem` | `cd6acfd388daa9f8` | memo / letter / document |
| `omoide` | `31b5de942610c6d9` | memo / letter / document |
| `option` | `a42d8d319a17db0b` | Options backdrop |
| `papa` | `9ce5f93718860947` | memo / letter / document |
| `pict` | `7ff16dc692987dc2` | memo / letter / document |
| `redenv` | `c9ad9179cf791127` | memo / letter / document |
| `redscp` | `5216266445d7bbf3` | memo / letter / document |
| `redscp2` | `54abc43c46c18118` | memo / letter / document |
| `rinjin` | `e691568cc26b5065` | see-through slab |
| `save` | `dc61497f877c08b4` | Load Game / save screen |
| `shiromemo` | `5b12cc95feadefc9` | memo / letter / document |
| `shirt` | `ea82b058503c1989` | memo / letter / document |
| `spdial` | `88b8a59ddb8b41e2` | memo / letter / document |
| `spdial2` | `26f9931edc6fabe5` | memo / letter / document |
| `spmem` | `72b4c931b1ffc7f5` | memo / letter / document |
| `spscp` | `37643f9d43623395` | memo / letter / document |
| `title` | `038ac0584929d18d` | title screen |
| `town` | `733831c44ecf6d2b` | memo / letter / document |
| `tray` | `40858121974fd14c` | Scrap Book tray (DXT) |
| `wish` | `1c4a648d7cd723b7` | memo / letter / document |
| `yakememo` | `ba5786392bc3cab5` | memo / letter / document |

(DXT) is the game's own format for that picture; your Wide Art file must still be uncompressed 32-bit. A Wide Art file
wider than 4096 texels is refused; at most 256 custom keys without SH4 Refined art; a pack folder name over 63 letters
is not read; `load_order.txt` uses its first 64 lines.

Other full-screen pictures (the results screen `1695c4b0e19b55e9`, the opening collage `d9428796adc73226`, ...) take
custom Wide Art too, named by key; the dump's `index.tsv` lists every picture you open.

## Install

Close the game, then copy `winmm.dll` into the game folder (the folder with `SILENT HILL 4.exe`, for example
`C:\Program Files (x86)\GOG Galaxy\Games\Silent Hill 4`).
v3.66.0: the release zip has an installer: unpack the whole zip and run `Install SH4 Refined.cmd` (`Install-SH4Refined.cmd` before v3.76.0; `-WhatIf` shows the plan
and changes nothing; `-NoRenderer` leaves out the optional dgVoodoo2 renderer). It checks every file, backs up any file it
replaces into `SH4Refined\data\install\original\<date-time>\` (a `winmm.dll` or `d3d9.dll` of another mod is replaced only with a
warning) and lists what it did in `SH4Refined\data\install\install.manifest.csv`. It also moves SH4 Refined's own old copies of its
files (from before v3.66.0) out of the game folder into `SH4Refined\data\install\original\<date-time>\root\`; your own files stay.
By hand instead: copy everything inside the zip's
`Game folder files\` into the game folder (and, for the renderer, the two files in `Optional - Renderer (dgVoodoo2)\`;
if you already have a `dgVoodoo.conf` in the game folder, keep it: do not copy that one file over your own, and back it up
first if unsure).

- On the first start it makes the folder `SH4Refined\` in the game folder and writes `SH4Refined\SH4Refined.ini` there. If `SH4PlayableEileen.ini` has a `[Window]` section,
  your values from there are copied (else those of `scripts\SH4Windowed.ini`, else the defaults).
- With **Playable Eileen**: use plugin **v0.82 or later** (v0.82 no longer has its own windowed mode and moves its old
  `[Window]` section out of `SH4PlayableEileen.ini` once `SH4Refined\SH4Refined.ini` holds those values; a copy of the file before
  that is kept as `SH4PlayableEileen.ini.before_winsplit`). Next to plugin v0.81 or older this mod stays inactive (the
  log says so), because that plugin windows the game itself.
- With **SH4Windowed.asi** (Ultimate ASI Loader): remove `scripts\SH4Windowed.asi` first; this mod does the same and stays
  inactive while that one is loaded.
- `dxcfg.ini` (GOG's display settings) is not changed. With `FitWrapper=1` the mod answers its `display=` and
  `presentation=` lines itself (application, windowed). Note: `display=` only knows `desktop`, `application` or an
  exact mode like `1600x1200@60`; a value such as `1280x960` without `@60` means the desktop.
- The shipped preview picture goes into `SH4Refined\data\preview\` (`SH4Refined\preview\` before v3.76.0): `SH4Refined_preview_stock.dds` with its layers
  `SH4Refined_preview_stock.heat`, `.spirit` and (v3.61.0) `.cold`, the four together (the zip's
  `files\Game folder files\SH4Refined\data\preview\`; the repository's `packaging\game\SH4Refined\data\preview\`; before v3.66.0 the
  release's `Install` folder, beside `winmm.dll`).
  They never replace your own `SH4Refined_preview_mine*` set (F7's).
- v3.63.0: the **Wide Art pack** goes into the game folder as the folder `SH4Refined\data\widescreen\` (before v3.76.0: `SH4Refined\widescreen\`; `manifest.tsv` and one
  `<key>.dds` per picture; the zip's `Game folder files\` folder holds it as `SH4Refined\widescreen\`, the repository's
  `packaging\game\` since v3.66.0, the release's `Install` folder before). Without it (or partly
  there) every picture without its art gets plain black sides. `tools\wideart_pack.py check <folder> --data <game>\data`
  checks a pack.
- v3.66.0: SH4 Refined's own files live in the folder `SH4Refined\` in the game folder (`SH4Refined.ini`, the logs,
  your F7 pictures, `fonts\`, `dgVoodoo\`, `widescreen\`, `diag\`): see "Where your files are (v3.66.0)". The
  first start copies the ini and moves the rest; an unwritable folder keeps everything in the game folder.

## Uninstall

Close the game. **Installed with the installer (v3.66.0 and later): run `SH4Refined\Tools\Uninstall SH4 Refined.cmd`** (or `Install SH4 Refined.cmd -Uninstall` from the
release zip; `-Uninstall -WhatIf` first shows the plan and changes nothing). It sends the files it installed to the
Recycle Bin (only while their md5 is still the one it installed), **puts back the files it replaced** (another mod's
`winmm.dll` or `d3d9.dll`, kept in `SH4Refined\data\install\original\<date-time>\`), leaves a `dgVoodoo.conf` that was there before,
asks before removing your settings, logs and F7 pictures, and never touches `save\`.
By hand (a copy installed by hand, or without the zip), in this order: (1) delete `winmm.dll` from the game folder (and
the optional renderer's `d3d9.dll` and `dgVoodoo.conf` if they came with SH4 Refined); (2) if `SH4Refined\data\install\original\`
exists, copy back into the game folder the files the installer replaced: each `<date-time>\` folder there holds them in
their game-folder places, for example another mod's `winmm.dll` or `d3d9.dll` (`SH4Refined\data\install\install.manifest.csv` lists
them as "replaced"); (3) only then delete the folder `SH4Refined\` (the ini, the logs, your F7 pictures, the other files
SH4 Refined writes and those backups are there; the game folder keeps only copies older versions used).
The game then keeps its stock window behaviour, the way GOG's DirectX wrapper sets it up (`dxcfg.ini`, `presentation=`):
it can minimise or pause when it loses focus again. Nothing else was changed on disk.
Files SH4 Refined itself writes (v3.62.0's list; since v3.66.0 they are all inside `SH4Refined\`, older versions wrote
them in the game folder: delete those copies too for a clean uninstall): `SH4Refined.ini` /
`SH4Refined.ini`, `SH4Refined.log` / `SH4Refined.prev.log`, `SH4Refined.muted`, `preview.dds` (+ `.heat` / `.spirit`:
the first pause's capture, PreviewImage), **your own preview picture `SH4Refined_preview_mine.dds` / `.heat` / `.spirit` / `.cold`**
(F7; `.cold` v3.61.0, with a ghost in view; `SH4Refined_preview_mine_new.*` while F7 is held, `SH4Refined_preview_mine_old.*`
(`_mine_old.cold` too) after a 2 s hold), and
`save\SH4Refined_follow.dat` (the followers' side file), `save\SH4Refined_pins.dat` (v3.62.0: the Sword-pinned ghost copies
of each save). The shipped `SH4Refined_preview_stock.dds` (+ `.heat` / `.spirit` /
`.cold`, v3.61.0: the user's F7 set of 2026-11-28 17:33 with its layers)
comes with the installer and is never written by the game; so does the v3.63.0 Wide Art pack `SH4Refined\data\widescreen\` (delete the folder too for a clean uninstall). **Never ship, overwrite or delete `SH4Refined_preview_mine*`
in an install** (the user's own picture); a release copies it into the repo as the new stock (`_mine.*` -> `_stock.*`, the
four together: the stamp pairs them).

## Settings (`SH4Refined\SH4Refined.ini`, read at game start)

The in-game Options menu wins: every setting it shows is written to this file the moment you change it (Display Mode and
Monitor when you leave Options with Yes), and "No" writes the old value back. The file is read when the game starts;
only `[Items]` is read again while the game runs, and only an edit you make to the file yourself changes anything then.

v3.75.0: a value the game does not understand (a misspelt word, an empty value) keeps the current value and is logged once
(`ini: [Section] Key=value not understood; keeping ...`); Yes / No / True / False read as On / Off. A UTF-16 or UTF-8-with-BOM
`SH4Refined.ini` (Notepad can save one) is converted to plain UTF-8 at the start; the original stays as
`SH4Refined.ini.utf16.bak` (`.utf8bom.bak`) and the log says so.

| Key | Default | Meaning |
|---|---|---|
| `[Window] Enable` | 1 | Windowed mode. 0 = the game keeps its own window (as GOG's dxcfg.ini sets it up). |
| `Width`, `Height` | 0, 0 | Client size in pixels; 0 = automatic (three quarters of the screen height). v1.9: new installs default to 0 (784x588 before; tiny on high-DPI screens). |
| `Resizable` | 1 | Window edges can be dragged. |
| `KeepActiveOnAltTab` | 1 | The game keeps running and never minimises when you switch window. |
| `CaptureMouse` | 1 | Cursor hidden and kept inside the window while the game is in front. |
| `SnapToStandard` | 1 | Drag-resizing snaps to standard heights in the picture's shape. |
| `NoMinimize` | 1 | The game's own minimise-on-focus-loss check is switched off (exe fix `no_minimize`, 0x415040). |
| `Borderless` | 0 | Options: Display > Display Mode. Whole screen without a frame instead of a window (v1.5; Options > Display Mode and Alt+Enter change it). |
| `Monitor` | 0 | Options: Display > Monitor (v3.64.0: the fifth screen reads Fifth, was Display 5). Screen for the game (v1.7; Options > Monitor changes it). 0 = the main screen; `2` = `\\.\DISPLAY2`. Not used with `Enable=0`. |
| `MonitorName`, `MonitorPath` | (empty) | Options: Display > Monitor. Written by the mod: the screen's own name and device path, so it is found again if Windows renumbers the screens. To pick a screen by hand, set `Monitor` to its number. |
| `Menus43` | 1 | Menus, text, HUD and movies 4:3 in the middle in wide shapes (v1.4); full-screen fills full width (v1.6). |
| `MenuPillars` | 1 | Black sides beside full-screen pictures (memos, Scrap Book, item box, map) in wide shapes (v1.8). Needs `Menus43=1`. |
| `FOV` | 0 | Options: Controls > World FOV (v3.64.0; was Controls > Camera > Field of View). v3.3: the THIRD-PERSON field of view (was Option 4 > 3rd Person FOV; all worlds, the world rig's setter call 0x50629D, Playable Eileen's over-the-shoulder Fov included), in degrees, 60-120 in steps of 5, 0 = the game's own; saved and applied at once: the horizontal angle of the usual third-person camera (63 deg vertical) at the picture's shape; every camera scales by the same factor. v1.9's `FieldOfView` (percent) is converted once (at 16:9). Cutscenes keep theirs. |
| `FOVFirstPerson` | (FOV) | Options: Controls > Room 302 FOV (v3.64.0; was Controls > Room 302 > Field of View). v3.3: the FIRST-PERSON field of view (was Option 4 > 1st Person FOV; Room 302, the setter calls 0x500829 / 0x500B9E); its degrees are the side-to-side angle of Room 302's own 55 deg (vertical) camera. Added once as a copy of `FOV`, so an update changes nothing until a new angle is picked. v3.3.5: Default or 100-120 in steps of 5; an older value is moved once (below 95 -> 0, the game's own; 95 -> 100; above 120 -> 120). While Room 302's window or peephole views run (or the view turns to them) the game's own angle is used, eased in and out over 0.3 s. |
| `[Items] Shine` | 0 | Options: Gameplay > Items > Item Shine. v3.3 (v3.3.5: renamed from `Sparkle`): a shine on items and memos lying in the worlds (was Option 5 > Item Shine). Only items the player can see and take (the game's own enabled bit); not in Room 302. It keeps going through pickups and stays, frozen, in the paused picture. An old `Sparkle*` key in the file is converted to its `Shine*` name (also while the game runs). |
| `[Items] ShineSeeThrough` | (absent) 1 | v3.60.0, hidden: 1 = an item whose collision ray is blocked but no drawn surface hides it (a see-through model: the subway escalator's hull, glass, railings) is tested against the scene's depth (a stencil mark, bit 0x80, at Depth of Field's frame hook 0x4EFBCA, cleared after the shine) and shines where nothing drawn is in front; 0 = v3.59: an item behind any collision is hidden. |
| `[Gameplay] MoveSpeed` | Normal | Options: Gameplay > Player > Move Speed. v3.25.0 (was Option 5 > Player > Movement Speed): Normal, x1.25, x1.5 or x2; her walk / run travel and animation, and Room 302's walk. x2 may pass through thin walls. |
| `[Gameplay] MedallionDurability` | Normal | Options: Gameplay > Combat > Medallion (v3.80.0; Gameplay > Items from v3.64.0, Gameplay > Player before). v3.25.0 (was Option 5 > Player): Normal, x2, x3 or x4: the Saint Medallion wears that many times slower against ghosts (worlds and Room 302). |
| `[Gameplay] OneHitKill` | Off | Options: Gameplay > Combat > One-Hit Kill. v3.25.0 (was Option 5 > Enemies): On = your hits kill monsters at once and knock ghosts down; Walter, the Conjoined Bodies and the Wall boss as normal. |
| `[Gameplay] DeathPresence` | Off | Options: Gameplay > Powers > Death Presence. v3.27.0 (was Option 5 > Special): Off, Weak (radius 300, 2-8 % of max health a second) or Strong (400, 5-20 %): the black-violet fog that drains every being round you. |
| `[Gameplay] AfterImage` | Off | Options: Gameplay > Powers > After Shock. v3.29.0 (was Option 5 > Special, After Shock since v3.30.0): Off, Short, Medium or Long (3 / 5 / 8 copies; v3.29's On reads as Medium). Hidden, not written: `AfterImageSound` 1, `AfterImageDryRun` 1 = look only (no hits), `AfterImageSkip` enemy types (hex) never stunned; `AfterImageTrail` is retired (v3.30.0). |
| `[Gameplay] AfterImageOtsFade` | (absent) 30 | v3.56.0, hidden: in the over-the-shoulder camera, the light (in percent, 0 - 100) an After Shock copy keeps when it sits right over the player between her and the camera; copies beside or behind her are not dimmed. 100 = v3.55 (no fade). |
| `[Gameplay] Echo` | Off | Options: Gameplay > Powers > Echo Doubles. v3.29.0 (was Option 5 > Special, Echo Doubles since v3.30.0): Off, Shadow Copy or Shadow Cast (v3.29's Shadow, Twin and Mirror read as Shadow Copy). Hidden: `EchoDamage` percent, `EchoSide`, `EchoColour`, `EchoDepth`, `EchoRim` (see the default ini's comment). |
| `[Gameplay] EchoCount` | 1 | Options: Gameplay > Powers > Echo Count. v3.30.0 (was Option 5 > Special > Echo Count): 1, 2 or 3 shadows. |
| `[Gameplay] EnemyCopies` | Off | Options: Gameplay > Enemies > Extra Enemies. v3.29.0 (was Option 5 > Enemies): Off, x2, x3 or x4 monsters and victims per room. The bone pool grows to 4096 records at the next New Game or load; crowded rooms get fewer copies. Hidden: `BonePool` Auto (or a record count). |
| `[Gameplay] CopyRecordGuard` | (absent) 1 | v3.58.0, hidden: Extra Enemies' copies and the 64 enemy records. 1 = copies only while the room's exit keeps every real record of this world (an old world's left-over record may go, the game's own first choice); 2 = only while it needs no real record at all (free slots only); 0 = as v3.57 (no test). Any other value: 1. |
| `[Gameplay] PinnedGhostsStay` | (absent) 1 | v3.59.0, hidden: 1 = a ghost pinned by the Sword in a room the game's ghost rule refuses is made pinned there again (site 0x465123, byte-checked, rollback); 0 = the game's own gate. |
| `[Gameplay] GhostArmGuard` | (absent) 1 | v3.60.0, hidden: 1 = exe site 0x482A38 (GhostArmUpdate's pinned branch, byte-checked): a pinned ghost's arm hold without an IK handle is let go, never read; 0 = stock. (`PinnedGhostsStay=0` also turns off v3.60's room-load file pass for pinned ghosts and the ledger copies made pinned.) |
| `[Gameplay] EnemyFollow` | Monsters + Victims | Options: Gameplay > Enemies > Door Chase. v3.29.0 (was Option 5 > Enemies): Off, Monsters, Victims (v3.49.0 as Victims Only; v3.50.0: renamed, `Victims Only` still reads, logged once) or Monsters + Victims follow you through doors. Victims: the victim ghosts (the story ghosts too while `FollowStoryGhosts` is 1, their copies while `FollowCopies` is 1) follow, no monster or monster copy does; the old values read as before. Hidden: `FollowMax` 1-32 (32; v3.34.0 raised it from 1-3 (3) to 1-8 (6), later to 32), `FollowCopies` 1 (v3.34.0: copies follow too; 0 = v3.33), `FollowDelay` seconds 0-30 (3), `FollowRange` units 200-3000 (800). |
| `[Gameplay] EnemyPursuit` | Normal | Options: Gameplay > Enemies > Pursuit. v3.50.0 (was Option 5 > Enemies > Enemy Pursuit): Relentless (v3.49: once spotted, followed through every door), Normal (a monster follows through a door only if it sensed you in the last 10 s; a downed pursuer stays; 2 doors without catching up and it stays) or Forgetful (4 s, 1 door). Ghosts sense you through walls; a downed ghost stays behind. |
| `[Gameplay] FollowSaveFile` | (absent) 1 | v3.50.0, hidden: 1 = the followers survive a save and its load (side file `save\SH4Refined_follow.dat`, the last 64 saves with followers; hooks 0x4FC1A4 / 0x4FC6ED); 0 = both hooks stay stock (followers are not kept across saves). |
| `[Gameplay] FollowSenseRange` | (absent) 2500 | v3.60.0, hidden: the door chase's sense range for monsters in units (distance across the floor + `FollowHeightWeight` x the height difference), Normal; x1.6 Relentless, x0.72 Forgetful; 500 .. 20000; 0 = no range (v3.59). Another floor never follows (not ghosts). |
| `[Gameplay] FollowSenseRangeGhosts` | (absent) 3750 | v3.60.0, hidden: the same for the victims' ghosts (they pass through floors); 0 = every ghost in the room follows (v3.38 - v3.59). |
| `[Gameplay] FollowDelayPer1000` | (absent) 1.5 | v3.60.0, hidden: 0 .. 10 s more per 1000 units of a follower's distance (0 = v3.59's delays). |
| `[Gameplay] FollowDelayCap` | (absent) 9 | v3.60.0, hidden: 0 .. 30 s, the most a distance adds. |
| `[Gameplay] FollowHeightWeight` | (absent) 2 | v3.60.0, hidden: 0 .. 10, how much a height difference counts in the distance. |
| `[Gameplay] FollowDownWait` | (absent) 20 | v3.61.0, hidden: seconds a following ghost that lies down waits in your room before it gets up (at full HP); 0 = the game's own wait (10 - 20 min at 0 HP); at most 600; missing, below 0 or not a number = 20. |
| `[Gameplay] SpiritKey` | Off | Options: Effects > Toggle Vision (v3.80.0; was Gameplay > Powers > Spirit Key > Spirit Key, v3.62.0). Off, Night Vision, Night Vision Mono, Thermal, Spirit Vision or Infrared Vision (v3.81.0): the key (SpiritKeyBind, and both strafe buttons) flash-fades the world into that vision and back; Off = no key. The old word On reads as Spirit Vision. |
| `[Gameplay] SpiritDuration` | 30 | Options: Effects > Environment (Setup until v3.83.0) > Vision Duration (v3.80.0; was Gameplay > Powers > Spirit Key > Duration): Off (until pressed again) / 10 / 20 / 30 / 60 seconds of play; another number reads as the nearest. |
| `[Gameplay] SpiritCooldown` | 10 | Options: Effects > Environment (Setup until v3.83.0) > Vision Cooldown (v3.80.0; was Gameplay > Powers > Spirit Key > Cooldown): Off / 5 / 10 / 30 / 60 seconds of play before the key works again. |
| `[Gameplay] SpiritKeyBind` | (absent) G | v3.62.0, hidden: the Spirit Vision key: F1-F12, A-Z, 0-9 or None; a key Refined, the cheat table or your Buttons use is refused (logged). |
| `[Gameplay] SpiritKeyPad` | (absent) 1 | v3.62.0, hidden: 1 = both strafe buttons together (within 150 ms) work as the key too; 0 = not (the cheat table's blink script also reads LB + RB). |
| `[Gameplay] WanderWatch` | (absent) 1 | v3.62.0, hidden: the wander watch and its log lines (0: nothing read, nothing written). |
| `[Gameplay] WanderUnstick` | (absent) 1 | v3.62.0, hidden: a stuck or circling wandering Gum Head picks a new goal (needs WanderWatch 1). |
| `[Fixes] GumHeadGuard` | (absent) 1 | v3.90.0, hidden, read at start: 1 = the Gum Head crash guard (a Gum Head that follows the call of a monster that is gone no longer crashes the game; Playable Eileen's own guard goes first), and Gum Heads may be rolled by the Randomizer without Playable Eileen; 0 = as v3.89. |
| `[Fixes] KeptFileGuard` | (absent) 1 | v3.100.1, hidden, read at start: 1 = a file the game keeps in memory is no longer damaged when the game moves it over an older one (the stock game writes zeros into it: black spikes and bars on a model, holes in a room; Playable Eileen v1.47.0+ has the same repair, whoever starts first does it); 0 = as v3.100.0. |
| `[Fixes] EventListGuard` | (absent) 1 | v3.114.0, hidden, read at start: 1 = up to thirteen events may start in the same moment (the stock game has room for five, a sixth ends it with a crash: Room 302 after jumps between worlds before the intro is over); with five or fewer nothing is different; 0 = as v3.113.0. |
| `[Fixes] StickFlick` | (absent) 1 | v3.116.0, hidden, read at start: 1 = a stick thrown quickly from one side to the other works at once (the stock game holds both sides then and reads the stick as centred until you let go), both sticks, Henry and Eileen; Playable Eileen (up to v1.59.0) has the same repair and keeps it: beside her SH4 Refined's goes in only when she leaves the place alone; 0 = SH4 Refined's repair is off: the game's own code, or Playable Eileen's. |
| `[Gameplay] WanderTrace` | (absent) 1 | v3.62.0, hidden: up to 2 wanderers a room traced every 0.5 s for 15 s (verbose log, 300 lines a session). |
| `[Gameplay] FollowFace` | (absent) 1 | v3.62.0, hidden: a monster follower faces you as it comes through the door. |
| `[Gameplay] PinnedCopiesStay` | (absent) 1 | v3.62.0, hidden: 1 = Sword-pinned ghost copies stay pinned (without their original in the room, across a world change, and a save's load through `save\SH4Refined_pins.dat`); 0 = v3.61 (no side file). |
| `[Gameplay] PursuitInRoom` | (absent) 1 | v3.51.0, hidden: 1 = Enemy Pursuit Normal / Forgetful also acts inside the room (monsters give up after 10 / 4 s unsensed; victims' ghosts when far 2500 / 1200 u for 12 / 3 s or after a 25 / 8 s chase without touching you, Forgetful also 3 s out of their sight; rest 8 / 15 s, then calm until they sense you again within 2000 / 1200 u, v3.52); 0 = v3.50: the door rules only. |
| `[Gameplay] HealthBarOpacity` | 100 | Options: Interface > HUD > Health Bars > Opacity (v3.83.0): 100 (solid) down to 10, in steps of 10; grey while Health Bars is Off. v3.84.0: Right raises the value (+10), Left lowers it; the stored word is unchanged. |
| `[Gameplay] HealthBarPlacement` | Enemy | Options: Interface > HUD > Health Bars > Placement (v3.83.0): Enemy (over each monster) or HUD (a list at the right edge: at most 4 bars, your lock-on target first, then the nearest; v3.84.0: each bar keeps the row it first got, a death leaves its row empty and a new enemy takes the first free row); grey while Health Bars is Off. |
| `[Gameplay] EnemyHealthBars` | Off | Options: Interface > HUD > Health Bars > Health Bars (v3.83.0; shown Off / Target / All; was Interface > Enemy Health). v3.29.0 (was Option 5 > Enemies): Off, Locked Target (your target and monsters hurt in the last 4 s) or All Near (also every monster within 1500 units). |
| `[Gameplay] SupplyDrops` | Normal | Options: Gameplay > Randomizer > Chances > Item Drops > Drop Rate (v3.80.0: shown as Off, x0.5, x1, x2 for Off, Rare, Normal, Abundant; v3.83.0: + x0.25 = `Very Rare` and a new scale, No Drop 93.75 / 87.5 / 75 / 50 %; the key and the ini words are unchanged; was Gameplay > Items > Supply Drops). v3.29.0 (was Option 5 > Enemies): Off, Rare, Normal or Abundant (Generous reads as Abundant): items left by killed monsters; rare items from the four named ghosts and the stalker Walter. Drops lying in the world fade after 120 s; a save keeps up to 32 drop records (the game's first, then our newest). Hidden `SupplyDropsSeed=Fixed` (v3.30.0): v3.29's fixed rolls per kill instead of a new seed each load. |
| `[Gameplay] EnemyRevive` | By World | Options: Gameplay > Enemies > Enemies Return. `Off` / `By Room` / `By World` (v3.56.0; was Off / On: v3.30 - v3.55's `On` reads as `By Room` and is written back once, logged). By Room = a room's killed monsters and copies stand again each time you enter it; By World = they stay dead for the world visit and stand again when you enter the world again. A load is never a room change or a world entry. Hidden: `ReviveEventDogs` 1 (v3.34.0: a story room's released event dogs, e.g. Subway 2:2 after their event, revive awake; 0 = v3.33); `ReturnTremers` 1 (v3.56.0: By World keeps a killed Tremer's body, exe site 0x48ACE5; 0 = the site stays stock and Tremers keep the game's coin flip). |
| `[Gameplay] FadeIn` | Fade + Portal | Options: Gameplay > Enemies > Reveal Method (v3.58.0; was Fade In). v3.50.0 (was Option 5 > Enemies > Fade In): Off, Fade or Fade + Portal (the screen shows Off / Fade In / Portal; also read: Fade In, Portal, On / 1 = Fade + Portal, 0 = Off; an unknown text is read as Fade + Portal and logged). Fade: a monster or victim seen for the first time in a room visit fades in over `FadeInSeconds`, drawn by the game's see-through enemy draw 0x45C880 (no exe patch). Fade + Portal: a ghost arriving after the room's first 1.5 s also gets a portal behind it (v3.50.0 a blood-red vortex; v3.51.0 it tears free of a tar portal: the game's own wall portal look, drips and strands; held 2.5 s, no grab meanwhile). Read again while the game runs. Hidden: `FadeInSeconds` 0.8 (0.2 to 3). |
| `[Gameplay] ObscureVictims` | Off | Options: Gameplay > Enemies > Obscure Victims (v3.83.0): Off / On (also 0 / 1, No / Yes). On = the victims' ghosts (victims, Cynthia, Jasper, Andrew, Richard) are unseen at any distance (Seen in Visions decides what the Otherworld Lens and Spirit Vision show) and in any state: no body, shadow, flames, bone trail, health bar or Spirit / Night Vision glow. Their sounds, grabs and damage stay; cut-scenes, Room 302 hauntings and the game's wall portals show as in the game. |
| `[Gameplay] ObscureReveal` | Shown | Options: Gameplay > Enemies > Seen in Visions (v3.84.0; greyed while Obscure Victims is Off): Hidden / Shown / Ghostly (also 0 / 1 / 2). What an obscured victim looks like while the Otherworld Lens is on or Spirit Vision is the filter (Filter row or Spirit Key). Hidden = unseen as in v3.83. Shown = as with Obscure Victims Off (under the Lens its own distance rule applies: unseen beyond 1100 units, revealed nearer). Ghostly = only a faint see-through shape (about 30 %, glow 35 %); no shadow, health bar, trail or fire. Night Vision, Night Mono, Infrared Film and Memo Sketch reveal nothing by themselves; Thermal Vision keeps them unseen. |
| `[Gameplay] FadeInPortalDraw` | (absent) Auto | v3.51.0, hidden: Auto = the game's own wall-portal draw when its textures are loaded, else Refined's own tar portal; Refined = always Refined's own; Vortex = v3.50's blood-red vortex and no hold (also read: Game / 1, Own / 2, 0 / Blood). An unknown text reads as Auto (logged). |
| `[Gameplay] FadeInHold` | (absent) 1 | v3.51.0, hidden: 1 = a ghost coming out of a tar portal is held (40 % speed for 1.5 s, full by 2.5 s, no grab / attack until then); 0 = it acts at once (the portal and strands stay). |
| `[Gameplay] FadeInStrandSeconds` | (absent) 3.0 | v3.58.0, hidden: how long (0 - 6 s) Reveal Method's tar strands hold on to an arriving ghost after it is fully in; the portal stays open as long. 0 = v3.57's timeline (the strands snap between 1.5 and 2.5 s, the portal closes from 2.5 s). Not a number: 3.0, logged. |
| `[Gameplay] FadeInPortalPieces` | (absent) 9 | v3.58.0, hidden: how many smaller portals (0 - 9) are laid around the first to make the whole about 1.24 x the arriving body's height. 0 = v3.57's single portal. |
| `[Gameplay] FadeInStrands` | (absent) 16 | v3.58.0, hidden: Refined's sticky tar strands (0 - 24) on an arriving ghost; half as many beside a victim's or Cynthia's own 32. 0 = none of Refined's (Jasper, Andrew and Richard then have no strands). |
| `[Gameplay] FadeInSpiritLook` | (absent) 1 | v3.59.0, hidden: 1 = under Spirit Vision Reveal Method's portals and the game's own wall portals are a spirit gate (v3.60.0; v3.59: spirit-blue tar) in Spirit Vision's pass; 0 = v3.58 (the crimson vortex for the game's wall portals, nothing for Reveal Method's). v3.61.0: 1 = the filled dark disc (its tendrils and the victims' threads rising out of it), 2 = v3.60's open gate, 0 = v3.58's vortex (any other number: 1). |
| `[Gameplay] AmmoSaver` | Off | Options: Gameplay > Combat > Ammo Saver. v3.29.0 (was Option 5 > Player): Off, Saver (every other pistol / revolver shot free) or Endless. v3.79.0: the first value is Off (was Normal; `Normal` still reads as Off). Not Playable Eileen's SMG. |
| `[Gameplay] LockOnWalk` | On | Options: Gameplay > Combat > Lock-On Walk (v3.59.0). Off / On (also 0 / 1). On = any push of the stick walks in the ready stance with every weapon (exe site 0x534C23: the move amount raised to a full push's for the step and its clip, the step scaled to the frame rate); Off = the game's rule. Unknown text = On (logged once). Read again while the game runs. |
| `[Gameplay] LockOnWalkAttacks` | (absent) 1 | v3.60.0, hidden: 1 = with Lock-On Walk On, light swings, combos and shots walk too (exe site 0x534C2A, byte-checked; charged swings, stomps, dodges and two-clip swings keep their own motion); 0 = v3.59's Lock-On Walk. Also Off / On; an unknown text = 1 (logged once). Read again while the game runs. |
| `[Gameplay] DarkPact` | Off | Options: Gameplay > Combat > Dark Pact. v3.29.0 (was Option 5 > Player): Off, Pact (your hits and the damage you take x1.5) or Blood (x2). Playable Eileen's SMG hits are not scaled. |
| `[Gameplay] GrabBreaker` | Normal | Options: Gameplay > Player > Grab Escape. v3.29.0 (was Option 5 > Player): Normal (v3.79.0; was Stock, which still reads as Normal), Quick (half the hold) or Instant (free after 0.1 s; the grab's first damage stays) against ghost and Sniffer Dog grabs. |
| `[Gameplay] QuickCharge` | Off | Options: Gameplay > Combat > Quick Charge. v3.43.0 (was Option 5 > Player, replaces Tireless): 1.5x / 2x / 3x faster charged attacks (Henry and Playable Eileen). The old `Tireless` key is removed once. |
| `[Gameplay] GhostTeleport` | Off | Options: Gameplay > Powers > Ghost Teleport. v3.43.0 (was Option 5 > Special); v3.44.0: Run + Action together (within 80 ms, either order) -> Richard's 0.5 s fade out, the warp, the fade in; a refused try leaves Action to the game (hidden GhostTeleportRange / Cooldown / Sound); v3.49.0: hold both to keep warping (the next warp as soon as she has faded in); hidden `GhostTeleportCooldown` 0 (was 3; 0 or 0.5-30 s, an old explicit value still applies); never across or into a walk-in event zone the game would still fire, never during a door, a room change, an interaction or a screen fade; v3.50.0: behind the standing enemy she faces (inside `GhostTeleportCone`, from `GhostTeleportRange`), never another one; with none in the cone ahead through walls onto floor a route of the room reaches. |
| `[Gameplay] GhostTeleportRange` | (absent) 5000 | hidden; v3.50.0: 500 .. 12000 u (was 2500, max 6000): how far the faced enemy may be; an old explicit value still applies. |
| `[Gameplay] GhostTeleportCone` | (absent) 35 | v3.50.0, hidden: 10 .. 90 degrees, the cone around her facing; two enemies within 5 degrees: the nearer. |
| `[Gameplay] GhostTeleportThroughWalls` | (absent) 1 | v3.50.0, hidden: 0 = v3.49's warp ahead only (never past a wall). |
| `[Gameplay] GhostTeleportBehindCollision` | (absent) 0 | v3.51.0, hidden: 0 = never warp behind an enemy with collision between you and it (a wall, a prop, a turnstile, a ghost in its wall: the next enemy in the cone in the open, else the warp ahead); 1 = v3.50's rule (also behind an enemy seen through a wall). Read again with the ini. |
| `[Gameplay] GhostTeleportForward` | (absent) 800 | hidden; 0, 300 .. 2000 u: the warp ahead's reach when nothing is in the way (0 = off); v3.50.0: also the reach of the through-wall search. |
| `[Gameplay] GhostTeleportFadeDraw` | (absent) 2 | v3.58.0, hidden: the see-through fade's draw. 2 = Clean: her body and weapon drawn after the actor models on a depth pre-pass with one blend through the game's pixel shader 5 (no dark strips, no seam lines; the call 0x4EF905 hooked at the start); 1 = one pass in place with pixel shader 5 (no strips; her layers still blend); 0 = v3.57 (pixel shader 4: the strips and seams; no filter part fades with her, her shadow always drawn). Anything else reads as 2 (logged once). Read again with the ini (2 takes effect only if it was 2 at the start). |
| `[Gameplay] GhostTeleportHeight` | (absent) 1700 | v3.59.0, hidden: how far (in height) a warp may go up or down a level when she faces up or down the stairs: 0 = off (one level, as v3.58: the floor map keeps one floor a spot), 400 .. 4000 u. Missing, negative or not a number: 1700 (logged). Read again with the ini (the room's floor map is built again when it turns on or off). |
| `[Gameplay] GhostTeleportStairs` | (absent) 1 | v3.60.0, hidden: 1 = a step or a ramp is a landing (the walk onto the stairs, through a railing onto a step within 400 u, room to stand 10 u on a step, the floor map climbs steep flights); 0 = the landings of v3.59 exactly. Missing or not a number: 1. Read again with the ini (the room's floor map is built again when it changes). |
| `[Gameplay] GhostTeleportEdge` | (absent) 1 | v3.61.0, hidden: 1 = facing an edge (a railing, a low wall, a ledge) over a lower floor warps her down a level past it; 0 = v3.60 (down only facing a falling flight). |
| `[ScreenEffects] DepthOfField` | Off | Options: Effects > Depth of Field. v3.43.0: Off / Cut-scenes / Always (+ `DofStrength`); v3.44.0: its rows are on the Screen Effects page (was Option 3 > Noise Effect, Enter); Hide Icon is stock again. v3.45.0: `DofStrength` Low (new, gentler) / Medium (default; = v3.44's Low) / High (0 / 1 / 2); a v3.43 / v3.44 value is migrated once (Low / 0 -> Medium, High / 1 -> High; hidden marker `DofStrengthV=345`). v3.47.0: the blur eases in at every strength (quarter-level steps, no edge where it starts). |
| `[ScreenEffects] DofStrength` | Medium | Options: Effects > Depth of Field > Strength. Low, Medium, High, Ultra (also 0 .. 3). v3.59.0: + Ultra (= v3.58's High); Medium and High a bit gentler (about 76 % / 80 % of v3.58's blur); the stored word is kept as it reads. v3.79.0: High is about half way between Medium and Ultra (its blur width was 80 % of Ultra's; Low, Medium and Ultra unchanged). |
| `[ScreenEffects] DofStrengthV` | (written by the mod) | v3.59.0 marker: 359. 345 (v3.45 .. v3.58): the value is kept, noted once in the log, and the marker raised to 359. Below 345: the legacy rule. |
| `[ScreenEffects] DofSpirit` | (absent) 0 | v3.59.0, hidden: 1 = v3.58's order: the blur is drawn under Spirit Vision too (its world built from the blurred frame). 0 = no Depth of Field in a frame Spirit Vision draws. |
| `[ScreenEffects] DofFeather` | (absent) 4 | v3.71.0, hidden: sub-steps a slice in the depth fade (a 4 x 4 dither over each step's depth gap); 1 = v3.70.1's hard steps; 2 .. 8; the GPU ladder's half-step levels draw 2. |
| `[ScreenEffects] DofHoleFill` | (absent) 1 | v3.72.2, hidden: the walls' own depth (the no-depth list of the room drawn again depth-only before the marking, exe site 0x422CF0, byte-checked); 1 = Auto (closed rooms), 2 = every probed room with holes, 0 = off (v3.72.1, not patched). |
| `[ScreenEffects] DofHoleFillRef` | (absent) 64 | v3.72.2, hidden: 1 .. 255, the redraw's alpha test (GREATEREQUAL). |
| `[ScreenEffects] DofHoleFillUnprobed` | (absent) 1 | v3.77.0, hidden: the Wall Boss room's walls' depth is drawn even when the graphics card's read back cannot be trusted (NVIDIA under dgVoodoo2 Direct3D 11 can return zeros); 0 = as v3.76.0. Read again at every Options exit. |
| `[ScreenEffects] DofView` | (absent) 0 | v3.72.2, hidden test aid: 1 = the stencil codes as colours, 2 = the no-depth masks before / after the fill (no blur); a log line a second. |
| `[ScreenEffects] Bloom` | Off | Options: Effects > Bloom. v3.81.0: the night visions' own glow adds to Bloom and works with Bloom Off. v3.43.0: Off / Low / High; v3.44.0: + Very High. v3.52.0: Off / Low / Medium / High / Ultra (also 0 - 4), recalibrated; a v3.43 - v3.51 value is migrated once (Low -> Low, High -> Medium, Very High -> High; hidden marker `BloomV=352`, written by Refined). v3.79.0: Low, Medium and High glow more, rising toward the unchanged Ultra (Low about half of Ultra's glow, Medium 0.6, High 0.8; same passes and cost). |
| `[ScreenEffects] FogType` | Off | Options: Effects > Environment > Fog (v3.89.0). The kind of fog: Off, Mist, Low Mist, Rolling Fog, Smog, Ash, Rust Haze, Black Fog or Custom (your own, made with FogStyle, FogScatter, FogWisps and FogGround). In play only, unless FogCutscenes is On. No fog in Room 302's first-person view, in a room whose depth cannot be read, or under Memo Sketch; Spirit Vision draws Custom only with FogStyle Complex. |
| `[ScreenEffects] FogWeight` | Medium | Options: Effects > Environment > Fog > Density (v3.89.0). How far you can see past the character, for every kind: Low (about 25 metres), Medium (10), High (4 to 5) or Ultra (1 to 2). Acts only while Fog is on. |
| `[ScreenEffects] FogTint` | By Type | Options: Effects > Environment > Fog > Colour, for every kind but Custom (v3.89.0). By Type (the colour that belongs to the kind), World, Grey, White, Black, Brown, Green, Blue or Red. |
| `[ScreenEffects] Fog` | (retired) | v3.80.0 to v3.88.0: Off, Low, Medium, High, Ultra or Thick. Read once, when FogType is missing: any value but Off becomes Custom, and Low, Medium and High keep their lighter fog through the hidden FogCeiling (25, 50, 75). The line stays in the file and is not read again. |
| `[ScreenEffects] FogDensity` | (retired) | v3.80.0 to v3.88.0: Low, Medium, High, Very High or Closest. Read once together with Fog: the nearest of the four new steps goes into FogWeight. The line stays in the file and is not read again. |
| `[ScreenEffects] FogColour` | World | Options: Effects > Environment > Fog > Colour (v3.80.0; on Depth of Field until v3.82.1). World (each world's own tint), Grey, White, Black, Brown, Green, Blue or Red. v3.89.0: the colour of Custom only (the other kinds: FogTint). |
| `[ScreenEffects] FogStyle` | Simple | Options: Effects > Environment > Fog > Complex Fog (v3.81.0 as Fog Style on Depth of Field; shown Off / On since v3.83.0, the ini words stay). Simple (Off, the plain fog) or Complex (On: drifting banks, thicker in places; v3.84.0: it adds density, and the floor-hugging look is Ground Fog's; v3.84.1: it drifts in two slow layers). v3.89.0: acts only while Fog is Custom. |
| `[ScreenEffects] DarkLevel` | Off | Darkness (Options > Effects > Environment > Darkness): what no lamp, candle or window lights sinks towards black: a percent in steps of 5 (since v4.7.0), or the old words Off (0%), Low (20%), Medium (40%), High (60%), Ultra (80%) or Pitch Black (100%: no light of the rooms and no Bloom, only your own light). Cutscenes are never darker than Low (v3.101.1). Not under Night Vision, Night Mono, Thermal or Infrared Vision. |
| `[ScreenEffects] Lantern` | Off | Lantern (Options > Effects > Environment > Lantern, v3.91.0): a small flame before you (at your side until v3.95.0): Off or On. The old words still count: Short is On with 4 metres, Long is On with 7, as long as there is no LanternRange. It burns only while Darkness is on, in cutscenes too where your character is in the scene. Monsters do not notice it. |
| `[ScreenEffects] LanternRange` | 4 | Options > Effects > Environment > Lantern Range (v4.7.0): how far the Lantern lights, in metres: 2 to 12 in steps of 0.5. Far is dearer with Lantern Shadows on. |
| `[ScreenEffects] LanternBright` | 100 | Options > Effects > Environment > Lantern Brightness (v4.7.0): how bright the Lantern is, in percent: 25 to 200 in steps of 5. Near the flame it is never brighter than full light; above about 115 the light goes further instead. |
| `[ScreenEffects] LanternFlicker` | 100 | How much the Lantern flickers, 0 to 100 percent. 0 is a calm light. |
| `[ScreenEffects] LanternShadow` | 1 | 1: the Lantern throws your shadow, also with Realtime Shadow Off. 0: the shadows stay the game's. |
| `[ScreenEffects] LanternPass` | 0 | Options: Effects > Environment > Lantern Shadows (v3.112.0; a hidden key since v3.91.3). 1 (On): the Lantern gets a light of its own: every point is lit by itself, and walls, furniture and figures stop the light and throw shadows (hard ones; a little soft since v3.95.1 with Shadow Edge on Soft, see LanternSoftPx). Costs graphics power, most in the Hospital World. Doors and loose things throw none; cutscenes and Spirit Vision keep the simpler light. 0 (Off): the simpler light, which passes through thin walls. A change acts at once. |
| `[ScreenEffects] LanternLift` | 1.5 | v3.102.0, no Options row, only with `LanternPass=1`: how much more the Lantern lights the parts of a room's pictures that are painted very dark (Room 302's nightmare at the start): 0 to 3, 0 = as before v3.102.0. In the nightmare at the start it counts twice (3 at most). Black stays black, and pictures that are bright by themselves do not change. Not under Spirit Vision, Memo Sketch and Rust; Thermal, Infrared, Night Vision and Night Mono have no lantern. |
| `[ScreenEffects] LanternSoftPx` | 3 | v3.95.1: how soft the edges of the shadows from the Lantern's own light are, in pixels of a picture 720 lines high (0 to 12; it grows with the screen). Only with Shadow Edge on Soft and dgVoodoo2 (Renderer: Direct3D 11 or 12). 0 is a hard edge. |
| `[ScreenEffects] Darkness` | (old) | v3.81 .. v3.90: counts only while there is no DarkLevel (Low -> Low, High -> Medium, Pitch Black -> Ultra); never written. |
| `[ScreenEffects] FogScatter` | Off | Options: Effects > Environment > Fog > Scatter (v3.80.0; on Depth of Field until v3.82.1). v3.84.0: Off (no lamp glow shows through the fog: the game's glow round lamps is dimmed by the fog), Low or High (the fog itself is lit by the nearby lamps: Low a little, High brightly; 0.6 under Night Vision and Night Mono, none under Thermal, Spirit or Infrared Vision; Complex Fog's banks are not lit; v3.84.1: lit fog is capped so it never bleaches to white, and the glow near the player is no longer darkened). v3.89.0: acts only while Fog is Custom. |
| `[ScreenEffects] FogWisps` | Low | Options: Effects > Environment > Fog > Wisps (v3.84.0). Off, Low or High: soft puffs of fog drift past close to the camera (20 at Low, 40 at High), never over your character; none in cut-scenes. v3.89.0: acts only while Fog is Custom. A new key: a missing key is added as Low. |
| `[ScreenEffects] FogGround` | Low | Options: Effects > Environment > Fog > Ground Fog (v3.84.0). Off, Low or High: the fog lies thicker near the floor (Low a little, up to your knees; High pooled, up to your waist, clearer above). v3.89.0: acts only while Fog is Custom. A new key: a missing key is added as Low. |
| `[ScreenEffects] FogCutscenes` | Off | Options: Effects > Environment > Fog > In Cutscenes (v3.84.0). Off (the fog shows only while you play, as before) or On (it also shows in cut-scenes, no nearer than 600 view units, a quarter lighter, so close-up faces stay clean). Acts only while Fog is on. A new key: a missing key is added as Off. |
| `[ScreenEffects] FocusRadius` | Normal | Options: Effects > Depth of Field > Focus Radius (v3.100.0). Narrow, Normal or Wide: how much stays sharp round you with the game's far cameras. The hidden `DofRadiusInner` / `DofRadiusOuter`, when not 0, win over it. |
| `[ScreenEffects] Lens` | Off | Options: Effects > Otherworld Lens. Off or On. v3.80.0: near a ghost the picture bulges around it, the colours split red / blue and the edges darken, all growing as the nearest ghost comes closer (from about 1500 units, full at 300); in play only (it fades out in cut-scenes, the pause and menus); half the colour split under Night Vision and Night Mono, none under Thermal Vision, the bulge under Spirit Vision too. |
| `[ScreenEffects] LensBase` / `LensOtherworld` | (retired) | v3.80.0: no longer read for the lens (v3.52.0 to v3.79.0: the lens strength while a haunting was registered / a faint lens in every Otherworld stage); a present key is left in the file, logged once, and never rewritten. |
| `[Textures] MenuFont` | Stock (EBGaramond for a new install, v3.66.0; an ini that lacks the key keeps Stock) | Options: Interface > Menu Font. v3.43.0: Stock / EBGaramond / CormorantGaramond / CrimsonText (the sheets in `SH4Refined\data\fonts\`, OFL; `SH4Refined\fonts\` and the game folder's `fonts\` are still read when a sheet is missing there); v3.44.0: also the Menu Font row on Option 1 (live switch). |
| `[Gameplay] LifeSteal` | Off | Options: Gameplay > Combat > Life Steal. v3.29.0 (was Option 5 > Player): Off, 5 or 10 (% of your damage to monsters, at most 10 % of max health a hit; not ghosts, Walter or the Wall boss). |
| `[Gameplay] Regen` | Off | Options: Gameplay > Player > Regeneration. v3.47.0 (was Option 5 > Player > Regeneration): Off, x1, x1.25 or x2 (15 / 18.75 / 30 % of max health a minute after RegenDelay s unhurt, up to full; On reads as x1, anything else as Off). Henry, and Playable Eileen; while her own regeneration is on, only what hers lacks to the chosen speed (v3.102.0; before, the row was grey Off then). The first start of v3.47 copies Playable Eileen's `[Defense] Regen` / `RegenRate` (a standard rate; else Off). Applies at once, also when edited while the game runs. |
| `[Gameplay] RegenDelay` | 30 | v3.47.0, no Options row: seconds without healing after any damage, 10 to 120. The first start of v3.47 copies Playable Eileen's `[Defense] RegenDelay`. |
| `[Gameplay] EileenRegen` | Auto | v3.117.0, the menu's row Eileen's Regen (tab Player, right under Regeneration) and Options: Gameplay > Player > Eileen > Eileen's Regen, only with Playable Eileen v1.60.0 or newer: while you play her and Regeneration is Off she heals slowly up to full health, never in Room 302. On, Off, or Auto = as `SH4PlayableEileen.ini` says (`[Defense] Regen`, On when it says nothing). Changing the row writes this key and the next two; her file is only read. |
| `[Gameplay] EileenRegenRate` | Auto | v3.117.0, no row: Eileen's Regen, percent of max health a minute, 0 to 15. Auto = her `[Defense] RegenRate`, 5 when it says nothing. |
| `[Gameplay] EileenRegenDelay` | Auto | v3.117.0, no row: Eileen's Regen, seconds without healing after any damage, 30 to 120. Auto = her `[Defense] RegenDelay`, 60 when it says nothing. |
| `[Gameplay] CurseMeter` | Off (Always for a new install, v3.66.0; an ini that lacks the key keeps Off) | Options: Interface > HUD > Curse Meter. v3.29.0; v3.86.0: Off, With Curse or Always (companion Eileen's ring only while her curse is above zero). Older values are not rewritten: Companion, Both and On read as Always, Player as Off. |
| `[HUD] Style` | Glass | Options: Interface > HUD > HUD Style (v3.86.0). Stock (the game's own gauge), Glass, Grunge, Abstract or Flat: a health plus with a charge ring, for Henry and for Eileen. An ini without any `[HUD]` key gets Playable Eileen's HUD settings once, or Stock when there are none; a word that is none of these reads as Glass and is not rewritten. |
| `[HUD] Colour` | Pink | Options: Interface > HUD > Colours > Health (v3.86.0). Pink, Cyan, Gold, Red, Green or Silver. |
| `[HUD] ColourLine` | Pink | Options: Interface > HUD > Colours > Outline (v3.86.0). The same six. |
| `[HUD] ColourRing` | Pink | Options: Interface > HUD > Colours > Ring (v3.86.0). The same six. |
| `[HUD] Size` | 100 % | Options: Interface > HUD > Size (v3.86.0). 50 % to 200 % in steps of 25; a plain number is read too, to the nearest step. |
| `[HUD] Opacity` | 100 % | Options: Interface > HUD > Opacity (v3.86.0). 100 % down to 10 % in steps of 10; a plain number is read too. |
| `[HUD] ChargeRing` | Always | Options: Interface > HUD > Charge Ring (v3.86.0). Always (the row reads On), Charging (only while you charge) or Off. |
| `[HUD] RegenEffect` | On | Options: Interface > HUD > Regen Effect (v3.86.0). Off, On (a drip while you heal; the row reads Healing) or Always (the row reads On). |
| `[HUD] BeltColours` | By Type | Options: Interface > HUD > Colours > Belt Colours (v3.86.0). Stock (the game's own cursor colour) or By Type. An ini that lacks the key keeps Stock. |
| `[HUD] ExamineIcon` | Hand | Options: Interface > HUD > Examine Icon (v3.86.0). Eye (the game's own) or Hand. An ini that lacks the key keeps Eye. |
| `[HUD] X` / `Y` | (absent) 24 / 24 | v3.86.0, hidden: the place of the health plus, in units of 1/448 of the screen's height from the top left (Playable Eileen's units). |
| `[HUD] Brightness` | (absent) 70 | v3.86.0, hidden: 20 to 100 (%). |
| `[HUD] Pulse` | (absent) 1 | v3.86.0, hidden: 0 = the health plus does not pulse. |
| `[HUD] CurseX` / `CurseY` | (absent) 452 / 42 | v3.86.0, hidden: the middle of the player's curse ring on the 512 x 448 canvas, when Refined draws that ring (today's Playable Eileen draws her own). |
| `[HUD] CurseSize` | (absent) 100 | v3.86.0, hidden: 50 to 200 (%), the size of your own curse ring. |
| `[HUD] Look` | (absent) Own | v3.91.0, HUD Look: Own (the values of the other HUD keys), Clean, Classic, Blood or Night. A look lies over HUD Style, the three colours, HUD Opacity and the two cursor colours; those keys keep your own values. |
| `[HUD] WeaponCursor` / `ItemCursor` | (absent) White / Blue | v3.91.0: the belt cursor's colour on a weapon and on an item: Pink, Cyan, Gold, Red, Green, Silver, White or Blue. Without them the older WeaponColour / ItemColour count. |
| `[HUD] StyleModule` | (absent) 1 | v3.86.0, hidden: 0 = the drawing module behind HUD Style is off for the session: the HUD stays stock and the floating menu cannot open. Read at start. |
| `[HUD] WeaponColour` / `ItemColour` | (absent) FFFFFF / 3C8CFF | v3.86.0, hidden: the two cursor colours of Belt Colours By Type, as RRGGBB. |
| `[Randomizer] Items` | Off | Options: Gameplay > Randomizer > Items. v3.48.0 (was Option 5 > Randomizer > Items); v3.65.0: Off, Same World or All Worlds (or 0, 1, 2; v3.64's Shuffle reads as Same World, Random as All Worlds): the item and weapon pickups' mode. Read again while the game runs (an edit applies at the next door); an unknown value is read as the default and logged. |
| `[Randomizer] Specials` | (retired) | v3.65.0: gone. Holy Candles, Saint Medallions and Swords of Obedience are Item Types weights; the key (and v3.55's `KeepSpecials`) is read once, logged and removed. Key items never move. |
| `[Randomizer] IncludeRoom` | Off | Options: Gameplay > Randomizer > Include Room (v3.65.0; was Room 302 Items, `[Randomizer] Room302` Off / Shuffle / Random, read once: Off / Out / No / 0 -> Off, the others -> On, the old key removed): Off / On (or 0 / 1, No / Yes): On = Room 302's own pickups are drawn with the Items mode; grey and acting Off while Items is Off. In All Weapons games Room 302's refill pickups stay as the game has them. |
| `[Randomizer] Enemies` | Off | Options: Gameplay > Randomizer > Enemies. v3.56.0 (was `[Randomizer] Monsters`, read once, written as Enemies and the old key removed, one log line; its This Room and This World read as Same World): Off, Same World, All Worlds (or 0, 2, 3; World, All): each monster of a room's script rolls its own type among the monster types and victims' ghosts of this world (or this room's loaded ones), or of every world (their files loaded at the room load). The game's own records of stock monsters (a save's) roll too. Read again while the game runs; an unknown value is read as the default and logged; Seed and the Reroll row are shared with the items. Hidden `MonsterSaveFilter` 1, `MonsterRollAgain` 1 (unchanged). v3.75.0: the Subway's first three Sniffer Dogs (room 2:2, the cut-scene dogs) roll at every room load and before their cut-scene (drawn as a Sniffer Dog one sleeps until the cut-scene as placed, any other type is made awake; hidden `EventDogs` 1, 0 = v3.74.0: only once story flag 130 is set), and Hummers and Tremers on a wall, tree or ceiling roll too (hidden `Hanging` 1, 0 = they stay as placed): one drawn as its own type keeps its spot, a Hummer drawn for a Tremer flies at the spot, any other type stands on the floor under it, or the placement stays when no floor is found. Both are read at the start. Still never changed: story, boss and event monsters, the story ghosts, Walter, Wall Men, Wheelchairs, mm and the Patient. |
| `[Randomizer] EileenOutfit` | Off | Options: Gameplay > Randomizer > Eileen Outfit. v3.49.0, v3.50.0 (was Option 5 > Randomizer > Eileen Outfit): Off / Random (or 0 / 1); Random: companion Eileen wears Dress or Nurse (every outfit, no unlock), a new draw at every room load of her world with Reroll By Room (one per world visit with By World; v3.56.0); the final fight keeps its outfit; an Extra Menu choice holds until the next world visit; Off puts `[EileenOutfit] Outfit` back. With Playable Eileen only the companion changes. |
| `[Randomizer] SpawnSite` | Off | Options: Gameplay > Randomizer > Spawn Site. v3.56.0 (was `[Randomizer] Ghosts` Off / Spots, read once, written as SpawnSite, Spots = On, the old key removed): Off / On (or 0 / 1, Spots): every monster and victim ghost of a room starts at a random site of the room (monsters on floor you can walk to, 800 from where you come in, 400 from a door; ghosts anywhere in the room's box, 600 from you and from another ghost); their records in the room move with them, a downed or pinned one stays. |
| `[Randomizer] Reroll` | Off | Options: Gameplay > Randomizer > Reroll. v3.56.0 (was `PerVisit`: On -> By Room, Off -> By World, read once); v3.65.0: Off, By World, By Room. Off = one draw per seed, with your weights exactly; By World / By Room = new weights around yours (0 % stays 0 %) and a new draw each world visit / each room entry (items, Enemies' types, Spawn Site's sites). v3.75.0: every entry into a world is a visit (through the hole and back too), and a load into a world not visited since the game started begins a visit of its own, so By World draws anew there; a retry (Quick Load, Continue, a load in the world you are in) never draws again. |
| `[Randomizer] Seed` | 0 | v3.48.0: the seed every choice comes from (1 .. 4294967295): the same seed gives the same items; 0 or missing: a new one is rolled at the next start and written. Shown in small type under the Randomizer page's description. v3.65.0: Options > Gameplay > Randomizer > Roll Now writes a new one; every New Game rolls a fresh one at its first room load (never a load; hidden `NewGameSeed=0` keeps the file's seed and turns the per-save seeds off); each save keeps its seed in `save\SH4Refined_seeds.dat` (the last 256 saves, also per save slot and bank or Quick Save slot) and loading that save (Load, Continue, Quick Load) puts it back and writes it here (a save without an entry keeps the seed in force; hidden `SaveSeed=0` = neither; hidden `NewGameSeed=0` also turns the per-save seeds off). v3.75.0: Roll Now, or a Seed you change in the ini while the game runs, pins the seed: a load then keeps the seed in force instead of the save's (the loaded save takes it at its next save) until a New Game rolls a fresh one; hidden `SeedPinned` (0; Refined writes it: 1 = pinned, 0 = a load brings back the save's seed as in v3.74.0). A Seed edited while the game is closed does not pin; write `SeedPinned=1` in the same edit. |
| `[Randomizer] OneWeaponWeapons` | Off | Options: Gameplay > Randomizer > One Weapon Mode (v3.80.0: one row; v3.65.0 to v3.79.0 two rows on Item Types and Supply Weights): Off / On (or 0 / 1, No / Yes). Only a One Weapon game reads it: Off = no weapon is drawn or dropped and weapon spots keep the game's weapon; On = weapons are drawn and dropped as in other games. The Subway's one-choice weapon row is never drawn in One Weapon and All Weapons games. |
| `[DropRarity]` Drink .. Torch | (no lines: every item at its default rarity; v3.85.0: the classes listed under Item Drops) | v3.80.0: `<Item>=Common` / `Uncommon` / `Rare` / `Legendary` / `Mythic` / `Weapon` (the weapons band; weapons only). Sparse: a missing line is the item's default, and only items that differ are written; an unknown word, or Weapon on a supply, counts as the default (logged). Read at start and when the ini changes; a preset or pack with the section replaces your whole allocation. v3.84.0: every item without a line moved to its new default class; a line you set stays. v3.85.0: new default classes again, and the first start resets the section once (every line removed; the old file is kept as `SH4Refined.ini.before_v3.85_reset`). |
| `[RandomizerItems]` Drink .. Torch | (the shipped shares) | **v3.119.0:** a file without this section has new shares: Drink 17.80, Pistol Bullets 17.77, Kit, Revolver Bullets, Steel Pipe, Knife and Wine Bottle 5.78 each, Driver 4.17, Candle 3.17, Pistol 2.61, Bug Spray and Torch 2.60, Stun Gun 2.00, the other big weapons, Ampoule, Silver Bullets and Medallion 1.57, Sword and the 5-, 6-, 9-Iron and Putter 0.50, the other clubs 0.25; Eileen's Bag 4.00, Submachine Gun 1.00, Nightstick, Riding Crop and Chain 2.00. In a file that has the section, a missing line still means the number from before (below). Options: Gameplay > Randomizer > Chances > World Items (v3.80.0; the Item Types pages are gone). v3.65.0: 34 keys, one per item and weapon (Drink, Ampoule, Kit, PistolAmmo, RevolverAmmo, SilverAmmo, Candle, Medallion, Sword, SteelPipe, Knife, Bat, WineBottle, Spade, Axe, Pickaxe, Chainsaw, Driver, Wood3, Iron3 .. Iron9, PitchingWedge, SandWedge, Putter, Pistol, Revolver, StunGun, BugSpray, Torch), the share in percent (two decimals; any non-negative numbers read as ratios; all 0 = the defaults). **v3.105.0:** five more keys at the end, Playable Eileen's own weapons: `EileensBag` 1.00, `SubmachineGun` 0.25, `Nightstick` 0.75, `RidingCrop` 0.75, `Chain` 0.50 (against 1.00 for each of Henry's weapons and 0.25 for a golf club; they lie on top of the 100 % of the other 34 and count only while you play Eileen with a Playable Eileen that has SH4PE_WeaponsToFind, v1.53.0; a file without them keeps its numbers). Each of the five that is not at 0 % lies somewhere at least once a game, and again in every later world until you have it; her own spots can then hold anything. Written once an edit settles (half a second) and when Options closes. Shipped: v3.64's Random mix (Drink, Pistol and Revolver Bullets 21.2 % each, Kit 13.1 %, Candle 6.5 %, Ampoule / Silver Bullets / Medallion / Sword 3.1 %, each placeable weapon 0.2 %). |
| `[RandomizerEnemies]` Hummer .. Walter | (the shipped shares) | Options: Gameplay > Randomizer > Chances > Enemy Spawns (v3.80.0; the Enemy Types pages are gone). v3.65.0: 21 keys (Hummer, SnifferDog, SnifferDog2, TwinVictim, TwinVictim2, GumHead, GumHead2, Tremer, Wheelchair, Whitestool, Victim01, 04, 10, 12, 13, 14, Cynthia, Jasper, Andrew, Richard, Walter), as above. Shipped: each monster about 6.5 %, the Wheelchair 1.2 % (grey and 0 % until the hidden `WheelchairSubway=1`), each victim 6.0 %, each story ghost and Walter 0.8 %. The six risky types only where the game allows them (story flags, their worlds, never where the story shows the real one, one of a kind in a room). |
| `[SupplyWeights]` Drink .. Torch | (the shipped shares) | Options: Gameplay > Randomizer > Chances: no row since v3.106.0; its part of its rarity's chance (v3.80.0: Item Rarity > Share; the Supply Weights pages are gone). v3.65.0: the same keys as `[RandomizerItems]` (39 since v3.105.0; Eileen's five are 0 by default: they do not drop unless you raise them, and then only while you play her): what a Supply Drop gives (how often something drops is Supply Drops'). Shipped: v3.64's mix (Drink, Pistol and Revolver Bullets 31.8 % each, Kit 2.8 %, Candle 1.4 %, the four rare 0.1 %, weapons 0). Never rerolled. Hidden `ClassTilt=1` (0: one draw over the whole list for every foe). v3.85.0: shipped = the list in the Settings table above; reset once at the first start of v3.85.0. |
| `[Gameplay] Unbreakable` | Off | Options: Gameplay > Combat > Unbreakable (v3.65.0): Off / On (or 0 / 1, No / Yes): On = the Wine Bottle and the golf clubs never wear or break (a club already broken stays broken; the Saint Medallion still wears). |
| `[Gameplay] DiscardBroken` | On | Options: Gameplay > Items > Discard Broken (v3.65.0): Off / On: On = using a broken golf club on the belt (either page) opens the game's Yes/No box "It's broken. Discard?" (No first); Yes removes one. Worlds and Room 302. The Broken Wine Bottle still stabs: it never asks. |
| `[Randomizer] RerollSpread`, `WeaponSpotShare`, `Trace`, `NewGameSeed`, `SaveSeed`, `WheelchairSubway` | (absent) 3, 50, 0, 1, 1, 0 | v3.65.0, hidden: RerollSpread 1 .. 100 (how far By World / By Room move the weights; 1 = not at all); WeaponSpotShare 0 .. 100 (% of weapon-spot draws made among the weapons); Trace 1 = a log line per draw; NewGameSeed 0 = a New Game keeps the file's seed (for a shared seed; this also switches the per-save seeds off); SaveSeed 0 = saves keep no seed; WheelchairSubway 1 = the Wheelchair may be drawn in Subway rooms 0 / 1. |
| `[Randomizer] GhostCopies` | (absent) 1 | v3.62.0, hidden: 1 = the copies of victims' and story ghosts draw their own types under Randomizer Enemies (the ghost itself never changes); 0 = v3.61 (they keep the ghost's type). |
| `[Items] ShineMemos` / `ShineRange` / `ShineThroughWalls` | 1 / 3000 / 0 | v3.3: memos shine too; how far (game units, 500-20000); 1 = also through walls. |
| `[Items] ShineBodies` / `ShineDepthTest` / `ShineEvery` / `ShineFor` | 1 / 0 / 7 / 2 | v3.3.3: characters in front hide the shine (v3.3.5: companions too); v3.3.2's depth-buffer test (experimental, it hid everything); seconds between an item's flashes; how long a flash lasts. |
| `[Textures] Pool` | 0 | Where `[Textures] Pack` replacements are kept (v3.4.0). 0 = MANAGED: Direct3D 9 keeps a system-memory copy of each one inside the game's 2 GB address space. 1 = DEFAULT: video memory only, uploaded through a temporary staging texture (in Room 302 with a 4096 pack about 500 MB less); after a device reset (resolution / display mode / aspect change, a lost device) each one is filled again from its .dds. v3.101.0: also with dgVoodoo2 (a `d3d9.dll` in the game folder), where it was ignored since v3.75.0. A refused creation falls back to MANAGED, then to the game's own picture. When a reset fails because the device was lost again, the pictures wait for the next try; after any other failure the game's own pictures are used and Pool is off for the session. `custom\` textures are always MANAGED. Read at game start. |
| `[Textures] KeepFreeMB` | (absent) 64, or 192 with `Pool=0` beside dgVoodoo2 | v3.101.0, hidden, read at start: how much of the 2 GB address space must stay free in one piece while an HD picture is loaded (0 .. 512; 0 = never looked at, as before). With less room a picture is loaded at half or a quarter of its size (from the file's own smaller levels), else the game's own picture is used; the log says it in one line a room, and the next load of the room tries again. 64 = two of the 32 MB blocks dgVoodoo2 and the display driver take while textures are loaded. With `Pool=0` dgVoodoo2 also takes about 128 MB in one piece for a second after a change of room, so 192 stays free there (136 for a picture, or a smaller level of it, of up to about 1024 x 1024). |
| `FrameRate` | 30 | Options: Display > Frame Rate. The gameplay rate, 30, 60, 120 or 180 (v3.31.0: 120 / 180 only with the hidden `[Window] HighFrameRates=1`; v3.77.0: offered by default, see `HighFrameRates`; with `HighFrameRates=0` a saved 120 / 180 runs as 60; v3.75.0: any other value, 90 or 45 or a word, runs at 30 and is logged once) (was Option 4 > Frame Rate, applied when gameplay resumes). v2.1 FrameMode 1: the DISPLAY rate (in-between pictures, capped at the monitor refresh); the logic stays 30. FrameMode 0: the v2.0 logic-rate engine (front end, menus and v2.1 cutscenes at 30; 168 per-tick constants, animations, fades, springs and the entity gate follow the rate). |
| `HighFrameRates` | 1 | v3.77.0: 1 (the default) = Options > Display > Frame Rate also offers 120 and 180 (experimental: they need a fast PC); 0 hides them (a saved FrameRate of 120 or 180 then runs as 60). The default rate stays 30. A missing key is added as 1; an explicit 0 stays 0. |
| `FrameMode` | 0 | v3.0 default 0 = true frame rate (the logic runs at FrameRate; tables + hooks of research `framerate/v5/`). 1 = v2.1 frame interpolation (`interp.c`, research `framerate/v3/interpolation.md`): the game runs at its own 30, each frame's D3D8 calls are recorded and replayed with blended vertex-shader constants. |
| `InterpAutoLower` | 1 | v2.1, FrameMode 1: lower the display rate when the game's own ticks stretch (retried after 1-8 min). 0 = never. |
| `InterpCullMargin` / `InterpPacing` / `InterpMatrixRule` / `InterpDiag` | 25 / 1 / 1 / 0 | v2.2, not written to the default ini: view-culling margin in percent (0 = off); 0 = the v2.1 spacing rule; 0 = the v2.1 per-row jump rule; 1 = pacing file + frame dumps, 2 = frame dumps on Ctrl+F12 (`interp_diag.inc`). |
| `SmoothCutscenes` | 0 | v2.1, FrameMode 1: also interpolate real-time cutscenes (phase [0xFD5C20]==1). 0 = cutscenes at 30 (the user's wish). |
| `EntityGate` / `CompanionGate` / `EntitySmooth` | 0 / 0 / 1 | FrameMode 0 only: monster / companion task updates run on 30 Hz ticks (hook 0x553877), drawn at in-between positions (research `framerate/v3/entity_speed.md`). v3.0: the two keys are independent; monsters default to the true rate (v5 audit: their movement is dt-scaled); v3.1: companions default to the true rate too (21 hooks, section "v3.1 COMPANIONS"). The haunting cache 0x5390CE only with EntityGate=1. |
| `RateProbe` | 0 | v3.0, hidden, FrameMode 0: 1 = the loop stays at 30 ticks/s while the engine is told FrameRate (everything rate-aware runs in slow motion; per-tick leftovers at normal speed). A diagnostic. |
| `RateGuard` | (absent) 1 | v3.56.0, hidden, read at start, FrameMode 0 only: 1 = above 60 fps, when the play frames' mean over 3 s is over 1.15 x the frame time in 2 windows in a row, gameplay steps down 180 -> 120 -> 60 (the effect budget sheds first; the guard waits for it only while it can still shed). After 10 minutes of clean play at the lower rate the next room change tries the higher rate again; a rate it stepped down from twice stays off for the rest of the session. 0 = off (v3.55.0: a rate the PC cannot hold runs the game in slow motion). FrameRate itself never changes. |
| `[Window] CutsceneRate` | (absent) 1 | v3.59.0, hidden, FrameMode 0: 1 = story cut-scenes at the gameplay rate (the game's blend of the 30 Hz stream, cuts snapped at 0x5609FB, the stream clock on real time at 0x560A6E); 0 = at 30, as v2.1 - v3.58. FrameMode 1 is unchanged (`SmoothCutscenes` decides). |
| `[Window] ViewRate` | (absent) 1 | v3.59.0, hidden, FrameMode 0: 1 = Room 302's window, peephole, door-scope and hole views at the gameplay rate (the window view's 48 constants and 6 caves); 0 = at 30. |
| `[Window] CutsceneCutSnap` / `CutsceneClock` | (absent) 1 / 1 | v3.59.0, hidden diagnostics: 0 turns the camera-cut snap / the real-time stream clock off, and the scenes that need it stay at 30. |
| `[Window] CutsceneView` | FullWidth | Options: Display > Wide Screen > Cut-scene View (v3.61.0; v3.62.0 screen words No Bars / Black Bars). Vanilla (No Bars, was Vanilla Frame) = at a shape wider than 4:3 a real-time cut-scene shows the picture vanilla shows between its black bars (the 4:3 width, 329 of 448 rows), as large as the screen allows, no bars (the sides at 21:9 / 32:9 by Wide Sides); Wide (Black Bars, was Wide + Bars) = v3.60 (wider than 4:3, the game's bars). Also 1 / 0; the screen words (both sets) read too. |
| `[Window] Movies` | FullWidth | Options: Display > Wide Screen > Movies (v3.69.0): Original (also Pillarbox, 4:3, 0) = the 4:3 frame in the middle; Zoom (1) = the movie files' baked bars leave the screen; FullWidth (also Full Width, Fill, 2) = the screen's width, top and bottom cut. The title movie stays 4:3. |
| `[Window] CutsceneSides` | Black | The cut-scene sides (v3.62.0; v3.63.0 default Black, no longer written by the Wide Sides row): Black = plain black beside a real-time cut-scene narrower than the screen; Ambient (hidden) = v3.62's mirrored, blurred and darkened edge. Also 1 / 0, On / Off. v3.62's own Ambient moves to Black once (WideSidesV). |
| `[Window] MenuSides` | FullWidth | Options: Display > Wide Screen > Menu Sides (v3.62.0 as Wide Sides; v3.64.0 Menu Sides; v3.63.0 WA363): FullWidth (the default of a new ini; v3.70.1) = the title / Options / Button Config backdrop enlarged to the full width, top and bottom cut, every other picture as WideArt; WideArt = each full-screen picture's own wider art from the Wide Art pack (`SH4Refined\data\widescreen\`), black where a picture has none; Black = plain black sides; Ambient (hidden) = v3.62's mirrored, darkened edge. Also 2 / 0 / 1. Needs MenuPillars=1. v3.62's own Ambient moves to WideArt once (WideSidesV). |
| `[Window] HudWidth` | 4:3 | Hidden since v3.63.3 (the Options row Interface > HUD Width is gone; the key is not added to a new ini) (v3.63.0, HW363): where the health gauge and charge, Room 302's eye and the curse rings sit in wide shapes: 4:3 (the 4:3 middle, as before), 16:9 (the edges of a centred 16:9 box) or Full (the screen's edges). The item belt, text and subtitles stay centred. Also 0 / 1 / 2, 43, 169. Needs Menus43. |
| `[Window] WideSidesV` | (written) 363 | v3.63.0, hidden marker: written once by v3.63; before it, Ambient in MenuSides / CutsceneSides (v3.62's own default) moves to WideArt / Black with a log line; after it, Ambient is kept. |
| `[Window] WideArtFolder` | (absent) SH4Refined\data\widescreen | v3.63.0, hidden (WA363): the Wide Art pack's folder, relative to the game folder or a full path. |
| `[Custom] Enabled` | 1 | Options: Gameplay > Your Content (v3.68.0): 1 = your own content in `SH4Refined\custom\` wins over SH4 Refined's files and the game's; 0 = none of it is read. The row switches at once (every custom lookup off, the folder read again at the next frame; textures already made stay until the game loads them again); an edit of the file is read again at every Options exit. See "Adding your own content". |
| `[Custom] Cheats` | (retired) | v3.74.0: no longer read; the Your Cheats row is gone, since v3.115.0 the Cheats page too. A new ini no longer gets the key; an existing one keeps it untouched. See "Your own data cheats". |
| `[Custom] Dump` / `MaxMB` / `StockSidesUnder` / `Folder` | (absent) 0 / 256 / 1 / SH4Refined\custom | v3.68.0, hidden: the dump to `SH4Refined\logs\custom_dump\`; the custom textures' MB alive at once (16 .. 1024); SH4 Refined's wide sides under a picture replaced through `textures\` (0 = black); another folder. See "Adding your own content". |
| `[Window] FramePacing` | Off | Options: Display > Frame Pacing (v3.70.0): 0 / Off = the game's own timing; 1 / Even (also On) = each picture is held so it stays on screen the same number of refreshes. Works only in play above 30 fps with true frames; anything else is read as Off (the log says so). Hidden fine-tuning: `PacingPhaseMs` (3.0), `PacingNudgeUs` (50), `PacingMarginUs` (250), `PacingLock` (1). |
| `[Randomizer] StoryGhosts` | 0 | Options: Gameplay > Randomizer > Chances > Enemy Spawns > Ghosts Appear (v3.80.0; Enemy Types > Story Ghosts from v3.70.0): 0 / Story = Cynthia, Jasper and Richard only after their story death; 1 / Any Time = also before it (since v3.81.0 Andrew too). Read at the start, by the ini poll and by the row; applies at the next room load. |
| `[Textures] PaintedSpots` | 1 | v4.1.0: 1 = paint on single spots (the folder `spots` of your packs) is shown; 0 = not. No menu row; read again while the game runs. See "Painted spots". |
| `[Textures] Poke` | 1 | v3.70.0: 1 = SH4 Texture Studio's Live preview can show a texture in the running game (a watcher thread starts only when `SH4Refined\Tools\Texture Studio\` (or the old `SH4Refined\Texture Studio\`) exists or `PokeDir` is set); 0 = no thread, no file access. |
| `[Textures] PokeDir` | (empty) | v3.70.0: the folder the receiver watches; empty = `SH4Refined\Tools\Texture Studio\app\data\poke` (the old `SH4Refined\Texture Studio\app\data\poke` when only that folder exists). An explicit folder always wins. Hidden: `PokeMaxMB` (256), `PokeSwap` (0). |
| `[Input] PadWatchThread` | 1 | v3.70.0, hidden: 1 = the controller list is read on a helper thread (no freeze when a pad is plugged in or out); 0 = v3.69's read on the game thread. |
| `[Log] PaceDiag` | 1 | v3.70.0: the pacing diagnostic lines (rewritten: it now counts refreshes per picture correctly); 0 = off. |
| `[Window] WideArtClip` | (absent) 1 | v3.63.0, hidden (WA363): 1 = while Wide Art shows, the menu is clipped to its 4:3 box (nothing drawn past it shows over the art); 0 = no clip (the fallback if menu text goes missing with Wide Art). |
| `[Window] MenuBackdrop` | (absent) Sides | v3.62.0, hidden: the title / Options / Button Config background: Sides = 4:3 with MenuSides' sides; Stretch = v3.61's full-width stretch. Also 1 / 0. |
| `[Window] WindowViewPan` | (absent) Stretch | v3.62.0, hidden (v3.63.0 WP363: Stretch the new default): Stretch = Room 302's window look-out pans the stock +-1 at every shape, the frame drawn wider (only the glass's plain middle) so one post sits at each screen edge at the pan ends; Full = v3.62's look (the frame's post drawn on beyond its end); Frame = v3.61's pan held inside the frame. Also 2 / 1 / 0. Needs WindowViewWide=1 and Menus43=1. |
| `[Window] CutsceneShift` | (absent) All | v3.63.0, hidden (FT363): All = No Bars' lens shift in every projection of a cut-scene (bodies, effects, rooms, props, the game's shadows; 0x4229E5 / 0x424AF3 hooked); Off = no lens shift at all (everything unshifted alike). Also 1 / 0, On / None. The sites not stock: as Off. |
| `[Window] FrustumWide` | (absent) 1 | v3.63.0, hidden (FT363 stage 1c): 1 = outside cut-scene crops the view frustum is built as wide as the drawn view (1 / zoom across and down); 0 = the game's frustum (v3.62). Needs CutsceneViewPatch=1. |
| `[Window] PauseShapeFix` | (absent) 1 | v3.62.0, hidden: 1 = the frozen pause picture is redrawn in the shape it was taken in after a size change in the pause; 0 = the game's own stretch. |
| `[Window] CutsceneCutFirst` | (absent) 1 | v3.62.0, hidden: 1 = a camera-change pair is handled from its first picture (the game draws it from t = -0.01); 0 = v3.61 (from t > 0). |
| `[Window] CutsceneCutRel` | (absent) 1 | v3.62.0, hidden: 1 = a character put elsewhere is also found by its own motion (over 60 u and 6x its move the frame before) and held to the cut; 0 = v3.61 (over 250 u only). |
| `[Window] StairsRunRate` | (absent) 1 | v3.62.0, hidden: 1 = the body's height follows the steps at the 30 Hz speed while running (0x534E78); 0 = v3.61. |
| `[Window] RateRolls` | (absent) 1 | v3.62.0, hidden: 1 = five per-tick random checks the frame-rate tail missed hold their 30 Hz chance (FrameMode 0; 0x49AAC1 / 0x4B093F / 0x4B0A1F / 0x4CACF3 / 0x4CAD3A); 0 = stock. |
| `[Window] CutsceneNoBars` | (absent) Pillars | v3.61.0, hidden: a cut-scene the game shows without bars under Vanilla Frame: Pillars = its whole 4:3 frame with black sides; Fill = the 4:3 width, cropped top and bottom. |
| `[Window] CutsceneViewPatch` | (absent) 1 | v3.61.0, hidden: 0 = the cut-scene hooks are not installed (v3.60's look; the Cut-scene View row then buzzes). |
| `[Window] CutsceneCutLead` | (absent) 1 | v3.61.0, hidden, FrameMode 0: 1 = the old shot moves on up to a camera cut (one 30 Hz step of its own motion); 0 = v3.59 - v3.60's hold. |
| `[Window] StairsHeightRate` | (absent) 1 | v3.61.0, hidden, FrameMode 0: 1 = the body-height smoother's gain follows the frame rate (exe site 0x530CAA); 0 = v3.60. |
| `[Window] HauntRate` | (absent) 1 | v3.70.1, hidden, FrameMode 0: 1 = the Room 302 haunting tasks (window, picture, phone, clock, TV, babies, fridge ...) step 30 times a second at any frame rate, with their sofa / picture draw callbacks (exe sites 0x54A6E6, 0x549978, 0x5499A5); 0 = v3.70 (they run every tick, twice as fast at 60). With 0, and with FrameMode 1, the floating menu (v3.87.0) opens over a still picture in Room 302. |
| `Menus43Log` | 0 | Diagnostic (v1.6): the log names each new full-width 2D draw once, with what the mod did with it. |
| `AspectMenu` | 1 | Aspect Ratio row in Options, six sizes per shape, 3D view from the real size (v1.3). 0 = the stock Options pages: none of Refined's rows or pages; every setting from this ini. |
| `[Options] Look` | (absent) 1 | v3.53.0, hidden, read only: 0 = v3.52's Options look (no page strip, folder triangles, "Parent > Page" titles or the new grey rows); the words of v3.53 stay. |
| `[Options] StockMoves` | (absent) 1 | v3.55.0, hidden, read only: 0 = the game's own rows on their v3.54.0 places (the sound three on Display, the first-person three on Controls, the Subtitles / Film Grain / Shadows switches and Blood Colour on Interface, Renderer on Effects, Menu Font and Start-Up in Interface > Menus) and no patch at 0x525672. |
| `[Options] FolderClick` | (absent) 1 | v3.56.0, hidden, read only: 1 = a mouse click anywhere on a folder row (name, triangle, value column; Brightness / Gamma / Buttons; Back; StockMoves=0's Subtitles combo on its name) opens it; 0 = v3.55.0 (folders open on Enter only). |
| `[Options] MouseHold` | (absent) 1 | v3.84.0, hidden, read only: 1 = holding the left mouse button on an Options row's left / right arrow repeats like a held pad direction on every row that repeats with the pad (Chances / Enemy Drops / Fine Tune numbers, weight and Share rows, number rows such as Opacity or World FOV, since v3.99.0 the Music, SFX and Voice Volume bars; exe site 0x525E41, byte-checked); 0 = a click steps once (v3.83.0). Off with `FolderClick=0` too. |
| `[Options] ValueBox` | (absent) 1 | v3.58.0, hidden, read at start: 1 = each Options page's values centred in one box, both value arrows at its edges on every row and for every value, the mouse rects with them (the volume bars' arrows too: exe sites 0x5256B6 / 0x5256E2) and the pause Extra Menu > Camera page's ">" at one place; 0 = v3.57.0's arrows (each row its own place, a long value moves the column, Resolution's +20). |
| `[Interface] TitleMenu` | Full | Options: Interface > Title Menu (v3.112.0). Full = the word Refined (or Refined Eileen) under the title's logo and, with Playable Eileen, the line with who you play. No Word = the line alone: no word under the logo, Playable Eileen's own neither. Stock = the title menu as the game made it. Without Playable Eileen there is no such line: Full and Stock are offered, and No Word counts as Stock. Any other word counts as Full. The title shows a change as soon as you leave Options. With `TitleWord=0` or `TitlePlayAs=0` the row is about the part that is left; with neither part it is grey. |
| `[Interface] TitleWord` | (absent) 1 | v3.103.0, hidden, read at start: 1 = the word Refined under the title's logo, or Refined Eileen when you play as Eileen. 0 = nothing of ours there; Playable Eileen shows her own word, as before. With a logo picture of your own (Your Content) no word is drawn. |
| `[Interface] TitlePlayAs` | (absent) 1 | v3.103.0, hidden, read at start: 1 = the row with the name of who you play (Henry or Eileen; Left and Right change it) in the title menu, between Load and Options, when Playable Eileen is installed. Since v3.109.0 it shows the name alone. 0 = no such row. |
| `[Options] MenuWords` | (empty) | Options: Interface > Menu Words (v3.95.0). The folder name of the pack in `SH4Refined\custom\` whose `text\refined.txt` gives SH4 Refined's words (not the name the row shows); empty = English. A named pack that is gone: English, the value stays, one log line. Presets and a pack's `settings.ini` do not carry it. |
| `FitWrapper` | 1 | GOG's wrapper draws at the game's size in a window; mouse scaled to the window (v1.3). |
| `[EileenOutfit] Enabled` / `Outfit` / `Instant` / `Cutscenes` | 1 / -1 / 1 / 1 | v3.9.0: the companion Eileen's outfit (-1 Default, 0 Dress, 1 Nurse; the floating menu's row Her Outfit writes it), put on at once while she walks with you, and whether cutscene / peephole files follow it. |
| `[SaveBanks] Enabled` / `Bank` | 1 / 1 | Options: Interface > Pause Menu > Save Banks. v3.8.0: Save Banks on / off and the bank the lists open on (1 = sh4.sav, 2-99 = sh4_bankN.sav); Q / E / L1 / R1 and (v3.47.0) the mouse on the Bank row's arrows write `Bank`; v3.48.0, on the Bank row: Left / Right and the D-pad 1 bank, Q / E and the pad's shoulders 10 banks (not the triggers), held keys, buttons and mouse arrows repeat (no new key). |
| `[SaveBanks] ListBar` | Blue | v3.49.0: the save and load lists' highlight bar: Blue (the game's blue menu bar) or Yellow (the game's own list bar); also 1 / 0, any case; anything else = Blue (logged). Read at the start (the `[SaveBanks]` comment: Enabled and Bank apply at once, ListBar at the next start). |
| `[ExtraMenu] Enabled` / `Chest` / `Save` / `Load` / `QuickSave` / `QuickLoad` / `Eileen` | 1 each | Options: Interface > Pause Menu. v3.7.0: the pause menu's Submenu (Enabled needs a restart) and its rows (was Option 6); v3.119.0: Quick Save and Quick Load stand in the pause menu itself, `Eileen` is not used any more. |
| `[ExtraMenu] PauseSound` | (absent) 1 | v3.51.0, hidden: 1 = the level music and the world's sounds stay paused in the Submenu's Storage Chest / Save Game / Load Game, as in the pause menu; 0 = v3.50 (the music plays at 20 % in them). Read at the start; only with the default `Seamless=1`. |
| `[ExtraMenu] QuickLoadInPause` | (absent) 1 | v3.52.0, hidden: 1 = the pause menu's Quick Load runs inside the pause (the world frozen, the music paused until the loaded room starts); 0 = v3.51 (the pause closes first). Needs `[ExtraMenu] Seamless=1`. |
| `[ExtraMenu] StockShadow` | (absent) 0 | v3.56.0, hidden, read only: 0 = the pause list (Submenu, its Camera Settings page, the top level) draws each row once with its letters' own shadow; 1 = v3.55.0 (the game's second shadow copy of every row at +2, +2, which shows as a dark double under bright parts of the picture). |
| `[QuickSave] Enabled` / `SaveKey` / `LoadKey` / `Folder` / `Feedback` | 1 / F5 / F9 / save\quick / 1 | v3.6.0: Quick Save / Quick Load keys (F1-F12 or a Windows key code; not with Ctrl / Alt / Shift), the folder of qs1-3.bin, the on-screen line. |
| `[Menu] Enabled` | 1 | v3.87.0: the floating menu over the paused game. 0 = no key, no cheats; with Playable Eileen, Pause > Submenu then has the row Eileen's Settings, which opens her settings alone (v3.115.0). |
| `[Menu] Key` / `PadHold` | F8 / 1 | The key that opens and closes it (F1-F12, a Windows key code, Off; no key if Quick Save, Quick Load, the preview picture key or the Toggle Vision key has it, or for F6, F7, F12); Back (View) held for half a second on a pad. |
| `[Menu] Size` / `PosX` / `PosY` | 0 / 1000 / 500 | Window size 100, 125 or 150 percent (0 = 125 on a picture of less than 720 lines, else 100); its place, 0 to 1000 of the free way (written when it was dragged by its title, or moved with the right stick; a click of the right stick puts it back to 1000 / 500: since v3.102.0). |
| `[Menu] KeepCheats` | 0 | 1 = the menu's cheats (the next line) stay on at the next start; 0 = they start at their normal values, whatever the ini says. |
| `[Menu] FullHealth` `DamageTaken` `DamageDealt` `AttackSpeed` `GameSpeed` `HenrySize` `RapidFire` `EnemyHealth` / `PistolMagazine` `RevolverLoad` / `Invisible` `EndlessHealing` `EndlessCandles` `EndlessSwords` `NobodySteals` `StandStill` `IgnoreHenry` `NoRunZoom` `NoHauntTint` `EileenUnhurt` `EileenUncursed` `EileenFollows` / `GameFog` | (absent) 100 / 0 / 0 / 1 | The menu's cheats: percent / rounds, 0 = the game's own number / 0 or 1 / 0 = the game's own fog off. Written only when a row is changed in the menu. |
| `[Menu] Brightness` `Contrast` | (absent) 0 | The Picture page's two dials (60 to 255, 40 to 255); 0 = the game's own level. No cheat: they stay. |
| `[Menu] Place1` .. `Place5` | (absent) | The five remembered places of the Travel page (written by Remember Here). |
| `[Menu] Editor` | (absent) 1 | v3.111.0: 0 = the row Editor is not on the Travel page (see "The editor in the game"). |
| `[Menu] LivePicture` | (absent) 1 | Hidden key. 0 = the menu always stands over the frozen photo. |
| `[Saves] WorldTitles` | 1 | v3.5.2: a save made in a world is titled after that world (and its 2nd visit) instead of the last return to Room 302. 0 = the game's own titles. |
| `[Input] PadNames` | Auto | Options: Controls > Buttons. v3.10.0: pad button names in Options > Button Config: Auto (from the connected pad), Xbox, PlayStation, Nintendo or Generic. |
| `[Graphics] VSync` / `AntiAliasing` / `Anisotropic` | (not used) | v3.12.0 - v3.38: the Option 4 rows. v3.39.0: gone; GOG Galaxy > Manage > DirectX Settings (`dxcfg.exe`) sets them in `dxcfg.ini`. A value that is not Default is named once in the log at start. |
| `[Graphics] PerfOverlay` | (absent) 0 | v3.37.0 the Option 4 > Performance row; v3.39.0 a hidden key: 1 = the corner readout (fps, frame ms, 1 % low of the last 5 s, Refined's ms a frame, address space). The log gets a `perf:` summary every 5 minutes whether it shows or not. |
| `[Graphics] EffectBudgetHighRate` | (absent) 1 | v3.56.0, hidden: the effect budget's high frame-rate rules at 120 fps and more (late from 1.06 x the frame, the spark levels first, tested steps when the powers' cost is not measurable). 0 = v3.55's rules at every rate. |
| `[Graphics] EffectBudgetQuick` | (absent) 1 | v3.58.0, hidden: 1 = two or more powers starting within a second at a high frame rate take the effect budget's start step (the deepest level at once, one level back each 0.5 s while frames hold), far-late frames step 0.25 s apart, and the rate guard judges the last 1 s while the budget has nothing left to shed; 0 = v3.56's budget and rate guard (no start step, no quick step, the guard's 3 s windows only). |
| `[Graphics] D3DFaultStop` | (absent) 1 | v3.59.0, hidden: 1 = two faults within a second inside Direct3D / the graphics driver or Refined's own Direct3D work stop Refined's Direct3D work for the session (warm-up, Shadow Edge, Depth of Field, post effects, Echo Doubles, After Shock, Death Presence, Fade In, the model glow); 0 = only logged. |
| `[Log] Level` | 2 | Options: Gameplay > Log Detail (v3.68.0; a hidden key from v3.33.0 to v3.67.0): how much `SH4Refined.log` records, for bug reports: 1 Normal (the main events only), 2 Detailed (more on what each feature does), 3 Every Step (each decision; the verbose cap 128 MB instead of 32 MB, rate limits x10, the Randomizer's per-draw lines), 4 Deep (+ the per-second samples). The row switches at once (one log line says the new level). Hidden `[Log] Keep` (absent) 8: how many sessions' logs `SH4Refined\logs\` keeps (0 = `logs\` is left as it is). |
| `[Log] FaultWhere` | (absent) 1 | v3.59.0, hidden: 1 = the fault watch: every error exception (code, address, module, thread) is logged from the frame end, 24 lines a session, then counted (the session's end line by module); 0 = off (and no Direct3D stop). |
| `[Shadows] Edge` | Stock | Options: Effects > Shadows > Edge. v3.40.0 Stock / Soft / Softer; v3.41.0 Stock / Soft (Soft and Softer read as Soft). Option 3 > Realtime Shadow, Enter: the Shadows page with a split-view preview. Hidden `SoftPx` (default 12, the edge in px at 720 lines, scaled with the height). v3.49.0: the text says what it covers: every real-time shadow (the player, companions, enemies, ghosts, Room 302's hauntings, event and cut-scene figures); shadows painted into the room textures are not changed. |
| `[Window] WindowView43` | (absent) 1 | v3.41.0, hidden: Room 302's window views keep the 4:3 view with black sides at wide aspects; 0 = full width (v3.40). |
| `[Window] WindowViewWide` | (absent) 1 | v3.61.0, hidden: 1 = Room 302's window look-out fills a wide screen, its pan held inside the window frame (16:10 +-0.80, 16:9 +-0.66, 21:9 +-0.22, 32:9 none: black beyond the frame); 0 = the window views follow WindowView43 (v3.41: 4:3 with black sides). Needs Menus43. |
| `[Window] PixelAlign2D` | (absent) 1 | v3.42.0, hidden: the 2D canvas half a pixel up / left so the first column / row are covered (0 = v3.41). |
| `[Shadows] Darkness` | 100 | v3.122.0: a new player starts at 100 (85 before; a value in the ini stays). Options: Effects > Shadows > Darkness. v3.42.0: 100 / 85 / 70 / 55 (% of the shadow's darkness after Playable Eileen's ShadowDarkness), the Shadows page's Darkness row; v3.49.0: every real-time shadow and the Tremers' wall shadows; v3.52.0: the row runs 25 / 40 / 55 / 70 / 85 / 100 (Left lighter, Right darker); the ini value is unchanged. v3.120.0: + 125 and 150 (any 0 to 150 here), for Henry and Eileen alike; beside Playable Eileen up to v1.61.0, which has its own ShadowDarkness, at most 100. |
| `[Shadows] TremerShadows` | 1 | v3.49.0: 1 = Shadow Darkness also applies to the Tremers' wall shadows (the alpha of their subtractive ribbon x the Darkness; hook 0x45F4CA). 0 = the game's own. Needs a game restart. A missing key is added with 1. |
| `[Shadows] LightFade` | 400 | v3.91.3: how long a figure's shadow takes to change from one lamp to another, in milliseconds (0 to 2000): the old shadow fades out while the new one fades in. 0 = the shadow jumps, as in the original game. No options row. Needs a game restart. |
| `[Shadows] GapLight` | (absent) 1 | v3.95.1, hidden: 1 = where no lamp of the room reaches a figure, the nearest one throws its shadow; 0 = no shadow there, as in the original game. v3.99.0: 1 also keeps the shadow on floors the game marks as shade, the lantern's too. No options row. Needs a game restart. |
| `[Sound] Mode` | (absent: from the save) Stereo | Options: Sound > Sound Mode. v3.52.0 (was Option 1 > Sound): Mono / Stereo / Headphones / Surround (also Monaural, Dolby, Dolby Digital). Missing = taken once from the save's Option 1 Sound (0 Mono, 1 Stereo, 2 Surround); the save keeps the game's own 0 / 1 / 2. |
| `[Sound] Width` | 100 | Options: Sound > Stereo Width. v3.52.0 (the Sound page's Stereo Width): 0 .. 100 %, any value here; the row steps by 10. |
| `[Sound] Reverb` | On | Options: Sound > Room Reverb. v3.52.0 (the Sound page's Room Reverb): On / Off (also 1, 0): the game's own Waves Reverb and area presets. v3.119.0: Strong (also 2): the same presets with 7 dB more echo (at most -5 dB) and 1.5 times its time. |
| `[Sound] NightMode` | Off | Options: Sound > Night Mode. v3.52.0 (the Sound page's Night Mode): Off / Low / High (also 0, 1, 2): range compression of the volumes the game sets (Low 0.7, High 0.5 around -20 dB). |
| `[Sound] Background` | Mute | Options: Sound > Background. v3.56.0: Mute / Play (also 0, 1). Mute = the game's own: its sounds are silent while another window is in front. Play = the game's sound buffers get DirectSound's global focus (the four one-byte sites 0x4095FE / 0x409B02 / 0x40A14C / 0x40A723): the game stays audible behind other windows; sounds that start after a change follow it. Anything else reads as Mute (logged). A missing key is added with Mute. v3.58.0: Mute mutes the game's sound sessions in Windows (every sound at once, the ones already playing too, the keep-awake tone included; hidden `SessionMute`), and the buffer sites carry the global focus in both modes while that works. |
| `[Sound] KeepAwake` | (absent) 1 | v3.56.0, hidden: 1 = an inaudible keep-awake signal of Refined's own (a looping 45 Hz tone, global focus) plays under the game's sound for the whole session, so the sound device and a wireless headset never get a silent stream (no lost seconds after Alt+Tab). 0 = none. |
| `[Sound] KeepAwakeLevel` | (absent) 8 | v3.56.0, hidden: the keep-awake tone's amplitude, 0 .. 64 of 32767 (8 = -72 dBFS, 64 = -54 dBFS; 0 = digital silence: keeps the stream open only). Raise it if a headset still falls asleep; anything else reads as 8 (logged). |
| `[Sound] DeviceWatch` | (absent) 1 | v3.56.0, hidden: 1 = log the device the game plays on and every change of Windows' default sound device (and show "New sound device: restart the game to use it." on Sound Mode's line while the default is another device). 0 = off. |
| `[Sound] ZeroSilent` | (absent) 1 | v3.58.0, hidden: 1 = Volume 0 is silent (the volume hooks give DirectSound -10000 for the game's own 0, plus the exe site 0x40B2E7 for Room 302's fading stream 0x2774); 0 = the game's own (-60 dB; -40 dB with Night Mode High). |
| `[Sound] SessionMute` | (absent) 1 | v3.58.0, hidden: 1 = Background Mute by Windows' sound sessions of the game (every output device; only Refined's own mutes undone; the marker file `SH4Refined.muted` lets the next start unmute a mute left by an exit behind other windows); 0 = v3.56's Mute (the buffers' focus flag, sounds that start from then on). |
| `[Sound] LostDeviceGuard` | (absent) 1 | v3.59.0, hidden: 1 = a sound buffer DirectSound cannot make (the sound device gone, a headset switched off) becomes a silent stand-in of Refined's instead of the stock crash (exe sites 0x40A1DE PlayMusic, 0x40A797 the streams; 0x409691 Play2D / 0x409BC5 Play3D unless Playable Eileen's own guard holds them); the game plays on without sound until a restart. 0 = the stock behaviour. |
| `[Sound] Device` | Default | Options: Sound > Audio Device (v3.60.0). Default (Windows' default output, followed) or a device's {GUID}: the game plays on that device; while it is absent, on Windows' default (it moves back when the device returns). The row writes it. |
| `[Sound] DeviceName` | (empty) | v3.60.0: the Audio Device's name as Windows lists it (the log, and the row while the device is not connected). Written with Device. |
| `[Sound] FollowDevice` | (absent) 1 | v3.60.0, hidden: 1 = the sound follows the device live (a device gone, Windows' default changed with Default, a pick in the row): DirectSound made again at a frame end after the settle time, all or nothing, every buffer re-made; 0 = v3.59: the game stays on its start device (the Audio Device applies at the next start). |
| `[Sound] FollowSettle` | (absent) 500 | v3.61.0: 500 (was 2000 in v3.60.0; an ini that names a value keeps it). Hidden: 250 .. 10000 ms of quiet after a device notification before the sound moves; a device picked in Audio Device moves after 250 ms; a device that flaps (back within 3 s) waits 2000. |
| `[Sound] FollowOpenThread` | (absent) 1 | v3.61.0, hidden: 1 = the new device is opened off the game thread (the buffers still move at a frame end of the game thread); 0 = on the game thread, as v3.60. |
| `[Sound] FrontUnmuteAll` | (absent) 1 | v3.61.0, hidden: 1 = in front again, every muted sound session of the game is unmuted on every device (except one you muted again in the Volume Mixer while the game was behind); 0 = only the sessions Refined muted (v3.60's rule; a mute Windows gave back to a returning device is still Refined's and still unmuted). |
| `[Sound] AudioDevice` | (absent) 1 | v3.60.0, hidden: 0 = no Audio Device: the start site 0x40C10C (DirectSoundCreate8) stays stock, the row offers nothing (Off this session). |
| `[Sound] Enabled` | (absent) 1 | v3.52.0, hidden: 0 = the game's own sound and Sound row (no Refined sound site). |
| `[Sound] PanLaw` | (absent) Smooth | v3.52.0, hidden: Stock = the game's own steep pan (Width and the Headphones floor do nothing). Read at the start. |
| `[Sound] HeadphonesFloor` | (absent) 9 | v3.52.0, hidden: 6 .. 12 dB, how far down the other ear may go in Headphones. Read at the start. |
| `[Sound] MonoFold` | (absent) 1 | v3.52.0, hidden: 0 = the game's own Monaural (stereo streams keep their left channel, the music stays stereo). Read at the start. |
| `[Window] EdgeCoverLog` | (absent) 1 | v3.41.0, hidden: in Borderless, log (once a second at most, class names only) any window above the game that covers a thin strip of its edges. |
| `[Window] Opening` | Skip Logos | Options: Interface > Start-Up. v3.39.0 (was Option 4 > Opening, the next start): Full (the game's own logos, notice, first-start movie and title intro), Skip Logos (straight to the title) or Fast (also no first-start movie, the short title intro). Also read: Stock / 0, Skip / 1, Straight to Menu / 2. |
| `[Room302] LookDownLimit` | 85 (first start: Playable Eileen's) | Options: Controls > Room 302 > Look Down. v3.50.0 (was Option 4 > Room 302 > Look Down): 0 (the game's 50), 60, 65, 70, 75, 80, 85 degrees; Henry and Eileen alike. While Playable Eileen keeps Room 302 (up to v1.24.4) the rows are grey and these wait. |
| `[Room302] LookUpLimit` | 85 (first start: Playable Eileen's) | Options: Controls > Room 302 > Look Up. v3.50.0 (Look Up): 0 (the game's 25), 35, 45, 60, 70, 80, 85 degrees. |
| `[Room302] LookFeel` | 1 (first start: Playable Eileen's Feel) | Options: Controls > Room 302 > Look Smoothing. v3.50.0 (Look Feel): 0 (Off, the game's own look), 0.5, 1, 1.5, 2: the turns and tilts ease in and out. |
| `[Room302] WalkSpeed` | 0.65 (first start: Playable Eileen's) | Options: Controls > Room 302 > Walk Speed. v3.50.0 (Walk Speed): 0.5, 0.55, 0.6, 0.65, 0.7, 0.75, 0.8, 0.9, 1 (the game's), 1.1, 1.2, times the game's (and Movement Speed). A value off the list is read as the nearest one (logged once). |
| `[Room302] HenryBody` | 1 | Options: Controls > Room 302 > Henry's Body > Show Body (v3.62.0 as First Person Body): 1 = Henry's first-person body in Room 302 (drawn by Refined: through Playable Eileen 1.26's sites while it is Off, or on its own without Playable Eileen); 0 = none. Added once with its default. |
| `[Room302] HenryHideHead` | 1 | Hide Head (v3.62.0): 1 = his head is folded out of the view. |
| `[Room302] HenryEyeHeight` | 332 | Eye Height (v3.62.0): 0 (the game's 300), 312, 322, 332, 342, 352; another value reads as the nearest (logged once). |
| `[Room302] HenryBodyBack` | 0 | Camera Ahead (v3.62.0): 0, 5, 10, 15, 20, 30, 40. |
| `[Room302] HenryBodyDown` | 0 | Body Down (v3.62.0): -10, -5, 0, 5, 10, 20. |
| `[Room302] HenryNearClip` | 12 | Near Clip (v3.62.0): 0 (the game's 50), 4, 8, 12, 20, 30. While his reaching hand is out (Henry's Hand, v3.100.0) it is 12 at most, or the hand would be cut away at doors. |
| `[Room302] HenryReach` | 0 | Henry's Hand (v3.100.0): 1 = in Room 302 his right hand goes out to doors and to things you use, and a door opens when the hand has arrived (half a second at most); 0 = the game's. Works without Playable Eileen; with it, version 1.45 or newer is needed (else the row is grey). |
| `[Room302] EileenBody` | 1 | Eileen's Body > Show Body (v3.94.0): 1 = her first-person body in Room 302, 0 = none. Like all `Eileen*` keys: taken once from Playable Eileen's ini when she is first drawn by SH4 Refined. |
| `[Room302] EileenHideHead` | 1 | Hide Head (v3.94.0): 1 = her head and hair are kept out of view. |
| `[Room302] EileenEyeHeight` | 322 | Eye Height (v3.94.0): 0 (the game's 300), or 200 to 400; the menu offers 282 to 360. |
| `[Room302] EileenCameraAhead` | 0 | Camera Ahead (v3.94.0): -40 to 80; the menu offers 0 to 40. A wall stops it. |
| `[Room302] EileenFeel` | 1 | Camera Feel (v3.94.0): 0 (none) to 2. |
| `[Room302] ArmReach` | 1 | Arm Reach (v3.98.0): 1 = her right hand reaches for a door or a thing in Room 302 and the door waits for it, 0 = off. Taken once from Playable Eileen's ini, like the two below. |
| `[Room302] ArmReachNear` | 0.35 | Arm Reach Near (v3.98.0): how far her hand rises near a thing before you press, 0 to 1. |
| `[Room302] ArmReachDelay` | 0.5 | Arm Reach Delay (v3.98.0): the most seconds a door or a menu waits for her hand, 0 (no wait) to 1.5. |
| `[Room302] EileenPadAnalog` | 1 | Analog Walk (v3.98.0): 1 = the left stick walks her at any angle and push, 0 = 8 ways. Used with Playable Eileen 1.45 or newer; taken once from its `[Room302] PadAnalog`. |
| `[Room302] EileenHeadFollow` | 0.75 | No menu row: share of her head's step motion the view takes, 0 to 1. |
| `[Room302] EileenBodyDown` | 0 | No menu row: lowers her body, -40 to 60. |
| `[Room302] EileenNearClip` | 5 | No menu row: nearest distance drawn while her body shows: 0 (the game's 50), or 2 to 50. |
| `[Room302] EileenWalkPlayback` | 1 | No menu row: speed of her walk animation, 0.1 to 3. |
| `[Room302] EileenSideStep` | 1 | No menu row: 1 = her own wide side steps, 0 = the stance side steps. |
| `[Subtitles] Size` | Normal | Options: Interface > Subtitles > Size. v3.13.0: subtitle size: Small, Normal (the game's), Large or Huge (long lines fitted). was Option 3 > Subtitles (Enter). |
| `[Subtitles] Colour` | White | Options: Interface > Subtitles > Colour. v3.19.0: White (the game's), Yellow, Cyan, Green, Red, Pink, Orange, Amber or Ice Blue (an old Grey reads as Red). |
| `[Subtitles] Effect` / `Exit` | None / None | Options: Interface > Subtitles > Appear / Vanish. Effect None, Typewriter (with a cursor), Fade In (the whole line; fades out too when Exit is None), Wave, Glitch (blocks with colour fringes), Blood Drip, Embers (v3.21.0: Tremble reads as None, Flicker as Blood Drip); Exit None, Fade Out, Burn Out, Paper Peel (was Option 3 > Subtitles). |
| `[Subtitles] Edge` | Shadow | Options: Interface > Subtitles > Edge. v3.13.0: Shadow (the game's), None, Outline or Outline+Shadow. |
| `[Subtitles] Box` | None | Options: Interface > Subtitles > Box. v3.13.0: None (the game's), Translucent or Solid dark box behind the subtitle. |
| `[ScreenEffects] NoiseStrength` | Normal | Options: Effects > Film Grain > Strength. v3.15.0: the game's grain / dust: Low (x0.5), Normal (the game's), High (x1.5) or Very High (x2; the screen shows Ultra, v3.58.0; Ultra typed by hand reads as Very High). was Option 3 > Noise Effect (Enter). |
| `[ScreenEffects] NoiseType` | Stock | Options: Effects > Film Grain > Grain Type. v3.18.0: Stock (the game's), Fine, Coarse, Film (grain and dust), VHS (line noise) or Scan Roll (a band rolling over the screen now and then). Rain (drops on the lens), a Grain Type up to v3.91.3, is a Lens Effect now: an ini, a preset or a pack that says Rain is read once as Fine with `LensEffect=Rain`, its strength from NoiseStrength. v3.16.0's Colour reads as Fine + Noise Colour Full Colour. |
| `[ScreenEffects] NoiseColour` | Stock | Options: Effects > Film Grain > Grain Colour. v3.18.0: Stock (each type's own), Mono, Full Colour, Red, Green, Blue, Amber or Sepia. |
| `[ScreenEffects] LensEffect` | Off | Options: Effects > Film Grain > Lens Effect. v3.93.0: something on the glass in front of the picture, with any film grain or none: Off, Rain (drops), Frost (ice creeps in from the edges and draws back while you run), Breath (it fogs a corner, faster when hurt or running) or Cracks (dark veins that grow as your health drops). Never in Spirit Vision; Rain also not under Memo Sketch. |
| `[ScreenEffects] LensStrength` | Medium | Options: Effects > Film Grain > Lens Strength. Low, Medium or High (v3.93.0 said Normal for Medium; it is read as Medium). |
| `[ScreenEffects] PreviewImage` | preview.dds | v3.18.0: your own picture behind the Screen Effects page (DDS DXT1/3/5 or 32-bit); v3.66.0: a bare name is looked up in `SH4Refined\custom\preview\` (then the old `SH4Refined\preview\`, then the game folder), a path with a folder is relative to the game folder. v3.58.0: a `PreviewImage` that names the stock picture `SH4Refined_preview_stock.dds` is never written by F7 or the first-pause capture (logged once). |
| `[ScreenEffects] PreviewCapture` | 1 | v3.18.0: 1 = the first gameplay pause saves that clean picture as PreviewImage when the file does not exist; 0 = off. |
| `[ScreenEffects] Filter` | None | Options: Effects > Filter. None, CRT, Vivid, Sepia, Old Film, Night Vision, Night Vision Mono, Thermal (shown as Thermal Vision since v3.59.0), Spirit Vision (v3.17.0; `Ghost Vision` still reads as it), Vignette, and (v3.80.0) Red Remains, Infrared Film (shown as Infrared Vision since v3.81.0; the ini word stays), Otherworld Rust (shown as Rust) and Memo Sketch: 14 words, shown in kinds (None; Vivid, Vignette, Sepia, Red Remains, Infrared Film; CRT, Old Film, Rust, Memo Sketch; the four special visions). v3.18.0: Noir removed (reads as Night Vision Mono); v3.15.0's High Contrast / Otherworld read as None. |
| `[ScreenEffects] FilterStrength` | High | Options: Effects > Filter Strength. v3.58.0: Low, Medium, High, Ultra (also 0 .. 3): Low / Medium lay the plain picture back over the filter (35 / 65 % of its change; the hot bodies and ghosts stay full), High = the filters' look of v3.16 - v3.57, Ultra = each look's own amounts x 1.35 (Thermal and Spirit Vision as High). v3.83.0: the six special filters always run at Ultra whatever is stored; the stored value is kept for the other filters. Grey with Filter None. Read only with the marker `FilterStrengthV=358` beside it: v3.15.0 wrote this key too (Low / Medium / High) and v3.16.0 stopped reading it, so an old value without the marker is read once as High and rewritten with the marker (logged: `FilterStrength=Medium is v3.15's ...: now High`). |
| `[ScreenEffects] FilterStrengthV` | 358 | v3.58.0, hidden, written: the marker above (do not edit). |
| `[ScreenEffects] FilterStrengthFloor` | (absent) 1 | v3.60.0, hidden: 1 = under Night Vision, Night Mono, Thermal Vision and Spirit Vision Low / Medium act as High (the game, the preview, the pause picture, the bar looks; the row shows the strength in use and picks High / Ultra; the stored value stays for the other filters); 0 = v3.59: Low / Medium for every filter. |
| `[ScreenEffects] GameOverFilter` | (absent) 0 | v3.60.0, hidden: 0 = no Filter on the Game Over screen, the ending's results and its save screen (it comes back with play or the title menu); 1 = v3.59: the Filter draws there. |
| `[ScreenEffects] ThermalGhost` | (empty) | v3.16.0: more enemy types (hex, e.g. `08` Twin Victim) that Thermal hides and Ghost Vision shows. Ghosts 0B-0F are included already. Read at start. |
| `[ScreenEffects] ThermalNotGhost` | (empty) | v3.16.0: ghost types (0B-0F) treated as warm instead. Read at start. |
| `[ScreenEffects] ThermalCoolSeconds` | 30 | v3.21.0: seconds a dead enemy takes to cool in Thermal (0 = at once, up to 600). Read at start. |
| `[ScreenEffects] SoulFadeSeconds` | 6 | v3.21.0: seconds a dead enemy's soul fire takes to die down in Spirit Vision (0 = at once, up to 600). Read at start. v3.28.0: default 10 -> 6 for the new going-out sequence (an existing ini keeps its value; the v3.29.0 install set the user's to 6). |
| `[ScreenEffects] ThermalCold` | (empty) | v3.16.0: enemy types Thermal draws without the heat boost (e.g. `03` Hummer). Read at start. |
| `[ScreenEffects] Cutscenes` | On | Options: Effects > Cut-scene Filter. v3.22.0 (Screen Effects page row Cut-scenes): On = the filter also runs in real-time cut-scenes; Off = only in play (our Noise Type / Colour layer too; movies are never filtered). |
| `[ScreenEffects] ThermalHeat` | 1 | v3.22.0: 1 = Thermal draws the world cold (navy - blue - cyan) and redraws living bodies in heat colours; 0 = the v3.21 brightness-based look (ambient boost). Read at start. |
| `[ScreenEffects] SpiritGhost` | Blood | v3.26.0: Spirit Vision ghosts. Blood = a pale core bleeding into crimson with a crimson aura and blood at the vein roots; White = the v3.23.0 white glow (no aura or blood). Read at start. |
| `[ScreenEffects] SpiritHeartFill` | (absent) 1 | v3.61.0, hidden: 1 = Spirit Vision's haunting hearts filled dark red / black (mottled, a beating glow, no rim ring; Blood and White alike); 0 = v3.60's black disc and rim ring. |
| `[ScreenEffects] SoulNone` | 06 | v3.22.0: enemy types (hex) without a soul fire in Spirit Vision (06 = Wheelchair); the ghosts 0B-0F never have one. Read at start. |
| `[ScreenEffects] PreviewKey` | F7 | v3.60.0: makes the current clean gameplay frame **your own preview picture** `SH4Refined_preview_mine.dds` (+ `.heat` / `.spirit`) in `SH4Refined\custom\preview\`, put in place when the key is let go (the shot waits as `SH4Refined_preview_mine_new.*`); held 2 s: your set is moved aside (`_mine_old.*`) and the shipped picture shows again. F7 no longer writes PreviewImage. v3.59.0: also saves `<picture>.heat` and `<picture>.spirit` beside the picture (Thermal Vision's hot bodies and Spirit Vision's flames for the Effects page), taken one frame after the press. v3.22.0: a key (F1-F12 or a virtual-key number) that saves the current clean gameplay frame (the stock save sound confirms it). None = off. v3.39.0: F7 is the default (was None) for an ini without the key; a `PreviewKey=None` already in the ini stays None (write F7 there to use the key). F7: no key of Refined, Playable Eileen or the cheat table; F8 sits next to Quick Load's F9. The Filter row's description names the key where F7 changes what the page shows. F7 never writes the shipped stock picture `SH4Refined_preview_stock.dds`. v3.61.0: also `SH4Refined_preview_mine.cold` (the ghosts filled in, for Thermal Vision's preview) when a ghost is in view; the notice says "(Shadows Off)" when the game's real-time shadows were off for the shot. |
| `[ScreenEffects] PreviewMineV` | (written once) 360 | v3.60.0, hidden marker: v3.59's F7 set in PreviewImage was looked at (and copied to your set `SH4Refined_preview_mine.*`, if it was one). Delete it to run the copy again (only while you have no set). |
| `[ScreenEffects] Preview` | Live | Options: Effects > Preview. v3.58.0: Off, Stock, Live (also 0 / 1 / 2); v3.77.0: Stock is shown as On, the ini still writes Stock and reads On too: what the Effects pages (Effects, Film Grain, Depth of Field, Shadows) show behind them. Off = nothing (v3.77.0: a plain black background; before, the game's own menu background; no split preview on the Shadows page); Stock = "the stock picture", also in a pause; Live = the stock picture on the title menu, the paused scene with its heat and spirit layers in a pause. v3.60.0: "the stock picture" is your own F7 picture `SH4Refined_preview_mine.dds` while it is usable, else the shipped `SH4Refined_preview_stock.dds` (a file in `SH4Refined\data\preview\` since v3.76.0, in `SH4Refined\preview\` from v3.66.0, the game folder before; never in the dll, never written by the game). Without either: Live shows PreviewImage on the title menu, else SH4 Refined's own scene; Stock the scene (one log line). |
| `[ScreenEffects] PreviewScene` | - | Removed in v3.58.0: an ini with `PreviewScene` (Scene or Picture) and no `Preview` gets `Preview=Live` once and the old key is removed (logged: `PreviewScene=... is now Preview=Live`). v3.56.0 - v3.57.0: what the Effects page shows with no paused game (the title menu): Scene = SH4 Refined's own room with a figure and a ghost, made for every filter (Thermal's heat and footprints, Spirit Vision's ghost glow and soul fire); Picture = PreviewImage first (as before v3.56.0), then the scene. While it is Scene the Filter row's description no longer names the PreviewKey (F7 still saves PreviewImage: Picture and the Shadows page use it). |
| `[ScreenEffects] PreviewLayers` | 1 | v3.59.0: 0 also keeps F7 from saving layers (the picture alone, as v3.58). v3.56.0: 1 = every pause keeps Thermal's hot bodies and Spirit Vision's ghosts, soul fires and haunting auras for the Effects page opened from it (two render targets of the screen's size, 28 MB at 2560x1440, kept between pauses like the Shadows page's); 0 = off (the page shows their palette / edge world only, as before v3.56.0). v3.61.0: 0 also means a pause keeps no ghosts for Thermal's preview (a picture's `.cold` file still works). |
| `[ScreenEffects] ThermalDepthBias` | (absent) 0.3 | v3.24.0, hidden key: how much nearer (per mille, 0..1; 0 = off) Thermal's heat colours are drawn, so they never lose a near-tie with the body's own surface (cold / hot flicker). Higher values may let a body show through a surface right in front of it. v3.29.0: also applied to c12, the clip-z row of the skinned shader family (bodies; c9 is the rigid family's), and values up to 10 are accepted as a logged test value. |
| `[ScreenEffects] ThermalRedrawDepth` | (absent) 1 | v3.29.0, hidden test key: 0 = Thermal's heat redraw ignores the depth buffer (bodies show through walls); settles whether anything but the stock draw wins the depth test over a body. |
| `[ScreenEffects] ThermalTrueDepth` | (absent) 1 | v3.59.0, hidden: 1 = while Thermal Vision is on, the game's light grid (0x4EFBDC) draws without writing depth, so walls, doors and furniture hide the heat bodies and the footprints in every room; 0 = v3.58's look (heat seen through walls in rooms with lights). Logged at the start. Read at start. |
| `[ScreenEffects] ThermalPoseKeep` | (absent) 1 | v3.60.0, hidden: 1 = the heat redraw draws each body on the pose the game drew this frame (no second skeleton build, the face morph kept); 0 = v3.59's redraw (Playable Eileen's springs and hair stepped again: heat beside the body, blue patches). Read at the start, logged. |
| `[ScreenEffects] ThermalBossMetal` | (absent) 1 | v3.60.0, hidden: 1 = the final boss's ropes, hooks and rings (the Conjoined Bodies' parts on texture slot 0's top quarter) are drawn faintly warm under Thermal Vision; 0 = v3.59 (as hot as its flesh). Read at the start, logged. |
| `[ScreenEffects] ThermalPrintShapes` | (absent) 1 | v3.61.0, hidden: 1 = Thermal Vision's prints drawn as the body part that made them (a run-time atlas); 0 = v3.60's shapes. |
| `[ScreenEffects] ThermalPrintAnchor` | (absent) 1 | v3.61.0, hidden: 1 = a stride print lies under the foot / hand that is down; 0 = v3.60's line beside the walker. |
| `[ScreenEffects] ThermalPrintSeeThrough` | (absent) 1 | v3.62.0, hidden: 1 = prints behind collision alone are drawn and the scene's depth hides them; 0 = collision hides them, as v3.61. |
| `[ScreenEffects] ThermalPrintPause` | (absent) 1 | v3.62.0, hidden: 1 = the prints' fade runs only in play (and real-time cut-scenes); 0 = on the real clock, the pause included, as v3.61 (the clear on loads stays). |
| `[ScreenEffects] BarBodies` | (absent) 1 | v3.62.0, hidden: 1 = enemy bars are hidden behind the player and the companions (stencil bits 0x40 / 0x20 / 0x10 at 0x4EFBCA); 0 = v3.61 (bars over everything). |
| `[ScreenEffects] HolyLook` | 1 / 0 | 1 | Hidden. v3.62.0: 1 = the Saint Medallion's ward and the Holy Candle's pillar, sparks and reach ring under Spirit Vision; 0 = v3.61's gold glow, halos, thin ring and orbs. Missing or not a number = 1. Read at start. |
| `[ScreenEffects] HolyHeat` | 1 / 0 | 1 | Hidden. v3.62.0: 1 = a placed Holy Candle's flame is hot under Thermal Vision (depth-tested: walls hide it); 0 = no candle heat. Missing or not a number = 1. Read at start. |
| `[ScreenEffects] FilterThemes` | (absent) 1 | v3.59.0, hidden: 1 = the enemy bars, revive bars and the Sword's seal take the look of the special filter the scene draws (Thermal Vision, Spirit Vision, Night Vision, Night Mono), mixed by Filter Strength; no victim bar under Thermal Vision; Ghost Teleport's soul fire spirit blue in its fade under Spirit Vision. 0 = v3.58's looks. Read at the start. |
| `[ScreenEffects] BarLook` | (absent) 1 | v3.60.0, hidden: 1 = the v3.60 enemy bars (taller, creepier; their own look under each special filter at every Filter Strength); 0 = v3.59's bars in full (their size, place and filter looks; `FilterThemes` as before). `FilterThemes=0` with `BarLook=1` gives the new base look under every filter (the victims' bars come back under Thermal Vision). Read at the start. |
| `[ScreenEffects] DeathPresenceDepth` | (absent) 1 | v3.27.3, hidden: 1 = Death Presence's depth is the one the game stores (z = P22 + P32 / w); 0 = v3.27.2's x 1/128 (for comparison). |
| `[ScreenEffects] DeathPresenceProbe` | (absent) 0 | v3.27.2, hidden diagnostic: 1 = nine floor squares at depth scales x 0.25 .. x 4; 2 = a depth-contour map (12 full-screen quads at w = 100 x 1.35^k); 3 = the contours with x 1/128. |
| `[Input] Vibration` | Low | Options: Controls > Vibration. v3.14.0: rumble strength when Option 2 > Vibration is on: Low (the game's own), Medium or High. Scales GOG's controller wrapper's motor command (DualSense / DualShock 4 / Xbox over HID; capped at 100 when an Xbox pad is driven over HID). |
| `[Input] PadGlyphs` | 1 | v3.11.0: 1 = Button Config shows pad buttons as glyphs (Kenney Input Prompts, CC0) for Xbox, PlayStation and Nintendo pads; 0 = the v3.10.0 names. Generic pads, numbered buttons and PlayStation's Create / Share / Options keep names. |
| `[Input] ControllerCrashFix` | 1 | Controller-connect crash fix for GOG's dinput8.dll. |
| `[Input] PadHotPlug` | 1 | v3.61.0: 1 = a controller plugged in or switched on while the game runs works within about a second (the pad in use keeps control; one pad at a time); 0 = the game's pad from its start only. |
| `[Input] OmniMove` | Off (On for a new install, v3.66.0; an ini that lacks the key keeps Off) | Options: Controls > Analog Movement. v3.46.0, v3.47.0 on Option 2 (Control), v3.48.0 Option 2 (Control) > Omni-Directional Movement: Off (the game's 8 directions) or On (any angle, the speed follows the push, 0.6-1; Playable Eileen v1.24.0 and later follows it too); also 0 / 1. v3.46 / v3.47's Direction, Analog and 2 read as On (written back once as On); anything else reads as Off. Applies at once, also when edited while the game runs. Gameplay only; the keyboard stays 8-way; needs movement on the left stick (or the sticks swapped). |
| `[Input] OmniDeadZone` | 0.30 | v3.46.0, no Options row: Omni-Directional Movement's round dead zone, 0.05-0.90 of a full push (0.30 = the game's own +-300); inside it the game's own input stays (above 0.30 a push the game would still read is stopped). Read again while the game runs. |
| `[Input] OmniLook` | Room302 | v3.49.0, no Options row: the right stick's look while Omni-Directional Movement is On: `Room302` (Room 302's first-person view turns with the stick's push, any angle), `All` (every stage), `Off` (the game's 8-way look); also 0 / 1 / 2. Needs the look on the right stick (or the sticks swapped). Applies at once (also edited while the game runs). |
| `[Input] OmniLatch` | (absent) 1 | v3.59.0, hidden: 1 = with Omni-Directional Movement On or the Shoulder camera's view, the game's control-direction latch (0x502040, call 0x502794) lets go at 15 degrees of stick (or a push from centre, or a let-go), and under the Shoulder camera the stock rig's look rate no longer latches; 0 (also Off / Stock) = the game's own latch (its episodes still logged at level 2). Read again while the game runs. |
| `[Graphics] TextureLockGuard` | (absent) 1 | v3.60.0, hidden: 1 = the three bank texture loaders' lock calls (0x42AB31 / 0x42AC84 / 0x42AD51) and their unlocks (0x42AB4E / 0x42ACA1 / 0x42AD6E, byte-checked, all or nothing): a failed lock (a lost display device: a monitor unplugged) gets a scratch block instead of a write through a garbage pointer; 0 = stock. |
| `[Camera] Distance` / `Side` / `Height` / `TiltDown` | 800 / 0 / 330 / 17 | The shoulder camera (Options > Controls > Camera; the pause menu's Submenu > Camera Settings sets them): how far behind (0 - 2000), the sideways offset (-500 - 500), the height (0 - 600) and the start tilt in degrees. |
| `[Camera] FixedCameras` | 0 | 1 = the game's fixed room camera zones take the view; 0 keeps the shoulder camera. |
| `[Camera] MouseCamera` | On | Options: Controls > Camera > Steering > Mouse Camera (v3.84.0): Off / On (also 0 / 1, No / Yes). On = the mouse turns and tilts the shoulder camera while you play (the game's own mouse movement, summed every frame, so the same turn at any frame rate); the camera keys I / J / K / L and the right stick still work beside it, and Invert Turn / Invert Tilt apply to the mouse too. Not in the pause, menus, cut-scenes, Room 302's first person or while Playable Eileen's camera has the view; not while the game window is behind another one. The pointer is confined as [Window] CaptureMouse says (with CaptureMouse=0 in a window, the pointer can leave the window while you turn). A new key: a missing key is added as On. |
| `[Camera] MouseSensitivity` | 6 | Options: Controls > Camera > Steering > Mouse Sensitivity (v3.84.0): 1 to 20, how far the camera turns for each mouse count, 0.011 degrees a count per step (6 = 0.066 degrees, about 53 degrees an inch at 800 DPI). Grey while Mouse Camera is Off. |
| `[Camera] TurnSpeed` / `TiltSpeed` | 0.1 / 0.1 | How fast the camera keys or the right stick turn / tilt the view (0 - 1). |
| `[Camera] InvertX` / `InvertY` | 0 / 0 | 1 = turns / tilts the other way. |
| `[Camera] SeeThrough` | Wide | Options: Controls > Camera > Steering > See Through Walls (v3.89.0): Off, Small or Wide (also 0 / 1 / 2). What stands between the shoulder camera and you fades away as whole objects (since v3.91.2); a wall stays there very faint (since v3.91.3, `SeeThroughFaint`), and a wall lets the camera back to about half its distance. Doors, furniture, floor and ceiling go too, items and enemies never. The living red walls of the Subway World open too (since v3.95.1). Small: only what hides you; Wide: also what hides the place round you. Off = the camera moves in at walls, as before. A new key: a missing key is added as Wide, also after an update. Does nothing with [Window] FrameMode=1 or while another camera has the view. |
| `[Camera] SeeThroughFaint` | (absent) 25 | v3.91.3, hidden: how much of a wall that hides you stays to be seen, in percent (0 to 60); 0 = it goes completely, as in v3.91.2. Walls, floors, ceilings and things as large as a wall; small things always go completely, and so does everything in Spirit Vision and Memo Sketch. |
| `[Camera] WallZoom` / `WallMargin` | 1 / 50 | 1 = the camera moves in instead of going through walls; the distance it keeps from walls (0 - 200). |
| `[Camera] Smoothing` / `ZoomIn` / `ZoomOut` / `StairSmoothing` / `CeilingLimit` / `Follow` / `Fov` | 0.2 / 0.25 / 0.06 / 0.25 / 450 / 0 / 63 | How fast the view follows a turn (0.01 - 1); how fast it moves in / back out near a wall (0 - 1); the stair height smoothing (0 off, 0.15 heavy, 0.4 light); the highest camera point near walls (0 = no limit); 1 = the view turns with the player; the field of view (20 - 120; any other value except 0 reads as 63; 0 = the game's). |
| `[Gameplay] StackableItems` | On | Options: Gameplay > Items > Item Stacks: the same items stack on the toolbelt, up to 99 an entry. Needs the stack guards (hidden `StackGuards`). |

### Hidden keys (no Options row; most are not written to a new ini)

Every key the game reads that is named nowhere else in this file. Edit them by hand; the defaults apply when a key is missing.

| Key | Default | Meaning |
|---|---|---|
| `[ScreenEffects] DofLog` | 0 | 1 = the depth of field logs up to 120 lines of detail. |
| `[ScreenEffects] DofPreview` | 1 | 0 = the Depth of Field page shows no preview. |
| `[ScreenEffects] PostEffects` | 1 | 0 = no Bloom, Colour Grading or Otherworld Lens rows and no draws. |
| `[ScreenEffects] LensAlways` | 0 | Tests: 1 = the Otherworld Lens always on at full strength, in play only (v3.80.0; before, everywhere). |
| `[ScreenEffects] PanelShade` | 30 | The shade behind the Screen Effects text in percent (0 = none, at most 80). |
| `[Gameplay] GhostDrops` / `AnyKills` / `DropAge` | 1 / 1 / 1 | Supply Drops: 0 = ghosts never roll a drop / only your own kills roll / drops never fade. |
| `[Gameplay] EchoAura` / `EchoMorphKeep` | 1 / 1 | Echo Doubles: 0 = no flame, eyes, smoke and ground-shadow sprites / a redraw does not keep the game's face morph. |
| `[Gameplay] FollowKeepDoors` | Always | Enemies Follow: how many doors a pursuer keeps following (Always or 0 - 32). |
| `[Gameplay] FollowRangeVictims` | 1500 | Read and logged, no effect since v3.38 (every ghost in the room follows). |
| `[Gameplay] LateCopies` | 1 | 1 = victims that come in later get copies beside them. |
| `[Gameplay] StackGuards` | 1 | 0 = the three stack guards stay out and Stackable Items is unavailable. |
| `[Gameplay] GhostTeleportSound` | 1 | 0 = the Ghost Teleport warp is silent. |
| `[Items] SparkleMemos` / `SparkleThroughWalls` | - | Old names (v3.3): read once, taken over by `ShineMemos` / `ShineThroughWalls` and removed. |
| `[Randomizer] SeedPinned` | 0 | 1 = a load keeps the seed in force instead of the save's seed. Refined writes it (Roll Now, a Seed changed while the game runs: 1; a New Game's fresh seed: 0). |
| `[Randomizer] EventDogs` / `Hanging` | 1 / 1 | 0 = v3.74.0: the Subway's first Sniffer Dogs roll only after their cut-scene / hanging Hummers and Tremers do not roll. Read at the start. |

`[Input] PadWatchThread` (1; 0 = the controller list is read on the game thread) is in the table above.

`SH4Refined\logs\SH4Refined.log` (previous run: `SH4Refined\logs\SH4Refined.prev.log`; older sessions in `SH4Refined\logs\`) says what was applied.

## For other tools

The export `SH4WM_Patches` lists every range of the game image this mod changed: `{ u32 magic 'SHWM' (0x4D574853),
u32 version 1, u32 count, { u32 va, u32 len } item[512] }` (512 since v2.0, 64 before; the exe fixes, hooks, the frame-rate table's sites and the exe's patched import slots), the same
layout as Playable Eileen's `SH4PE_Patches`. The cheat table's `restoreGameCode()` leaves those bytes alone.

v3.47.0: `float __cdecl SH4R_StickAmount(void)` (ordinal 199, by name) = Omni-Directional Movement's push this frame
(v3.47.0's Stick Movement), for Playable Eileen: 0 = Off or it cannot act (behave as before), 1 = On in a frame whose
stick vector is not Refined's (the self-check pending, the dead zone, menus, pauses, cut-scenes, the keyboard), 0.6..1 =
the push written this frame. v3.48.0 keeps the meaning (On = v3.47.0's Analog; Direction, which always gave 1, is gone).
Set once per InputPollPad on the game thread (before the game's logic of that frame); any thread may read it. Playable
Eileen can answer with its export `int __cdecl SH4PE_StickAmountOn(void)` (1 = she scales her walk / run by it).
Contract: `staging/v347_feedback/w1_control/CONTRACT_analog_pe.md`.

v3.50.0: `SH4R_Room302` (ordinal 200, DATA, by name): the Room 302 hand-over block Playable Eileen reads (56 bytes,
R3Export in `src/r302_sim.h`: which mod owns Room 302's look and walk, the values); Playable Eileen answers with its
export `SH4PE_Room302Yield` (from PE v1.25.0). Contract: `staging/v350_feedback/w6_room302/R302_CONTRACT.md`.

v3.62.0: `SH4R_Room302Body` (ordinal 201, DATA, by name): Henry's first-person body table Playable Eileen 1.26+ calls
while it is Off ('R3HB', version 1, 52 bytes: six callbacks and three values; `src/hbody_sim.h` HyTable); `SH4R_Room302`'s
offer is 7 (look + walk + bit 4, Henry's body). Contract: Playable Eileen's `staging/s66_hbody/HBODY_CONTRACT.md`.

v3.99.0: `int SH4R_Daylight` (ordinal 205, DATA, by name) = 1: this mod reads Playable Eileen's export `int __cdecl SH4PE_Daylight(void)`.
While that gives 1 (her street scene in daylight) the Darkness is not drawn (rooms, sky, figures, fogs, lantern), at once at both ends; the
player's setting stays. No export, or a fault in it: the Darkness as chosen.
v3.87.0, the floating menu and `SH4WM_Patches`: at the start it adds nothing. The first opening with the living picture lists `0062BD08` (4 bytes of data: the
game's list of steps while it is paused; stock `0062BCF0`, back at every closing), and each of the menu's cheats lists its places when it is first turned on:
`0053030A` `00543683` `005402A1` `0054072B` `004635C0` `0052E9BF` `0053AD7A` `0053ADAE` `004EF890` `00432D60` `0055E3C0` `00501570` `0043FB87` `0043E790`
`00449F54` `0044FCAA` `004FC1E0` `005BF15C` `005BF160` `00696CC8`. Turned off again, the game's own bytes are back; the entry stays in the list. With Playable Eileen loaded (v3.102.0),
`0055C794` (a call of hers: the bones of a model) when Player Size first leaves 100 %: ours goes in front of hers, calls hers first, and stays until the game ends. In the log: lines
that begin with `floating menu:` (the window, the living picture) and `menu:` (the cheats, gifts and journeys). The save file is copied as `save\sh4_backup_<date>_<time>.sav`
before a journey, a story item, a Full Health above 100, a change of Difficulty or of Eileen's values: once for each state of the save file (bank, time, size); a second copy within the
same second gets a letter after the time. No copy = the action is refused (a journey or story item is not even queued).

## Build

`build.cmd` (Visual Studio 2022, x86, static CRT) -> `out\winmm.dll`. `src\winmm.def` and `src\winmm_exports.inc` are
generated from the real `SysWOW64\winmm.dll` by `tools\gen_exports.py` (193 exports at their own ordinals, one of them
NONAME; no data or forwarded exports); `tools\check_exports.py` compares the built dll with the real one.
`test\run_tests.py` builds two test programs and runs the offline checks (forwarding, window behaviour, settings
import, coexistence with the plugin in both load orders); results in `test\results.txt`.

## Ultrawide notes (v1.6)

- The 3D view keeps the original vertical view and gets wider sideways (Hor+). The game's fixed and event cameras were
  framed for 4:3, so at 21:9 and especially 32:9 you can see past the edges of some sets (unbuilt geometry, characters
  waiting off-screen). Menus, text and the HUD stay 4:3 in the middle.
- A window cannot be larger than the monitor: on a 16:9 monitor a 21:9 or 32:9 window is fitted to the monitor's width
  (smaller, same shape); Borderless shows the picture letterboxed.
- A save made at 21:9 / 32:9 also loads in v1.3 .. v1.5 and in the stock game (they read the shape as 4:3 / 16:9).

## History

- v1.0 (2026-10-26): split out of Playable Eileen; windowed mode, resizing, Alt+Tab, mouse capture, controller fix.
- v1.2: 4:3 sizes for the wide Options entries. v1.3: Aspect Ratio row, Hor+ 3D, window takes the picture's shape,
  FitWrapper. v1.4: 4:3 menus in wide shapes (Menus43). v1.4.1: export `SH4WM_Scale2D`, a save load keeps size and
  shape. v1.5: Display Mode row (Windowed / Borderless), Alt+Enter. Old sources in `history\`.
- v1.6 (2026-11-01): full-screen darkening and black fills full width in wide shapes (item examine screen first),
  `Menus43Log`, the 21:9 and 32:9 shapes; the Resolution arrow moves by the label's length.
- v1.7 (2026-11-01): Monitor row and `Monitor` / `MonitorName` / `MonitorPath`; the Display Mode row's right arrow
  no longer moves between Windowed and Borderless.
- v1.8 (2026-11-02): black sides beside full-screen pictures in wide shapes (memo reader, Scrap Book and the like),
  `MenuPillars`.
- v1.9 (2026-11-03, laptop rig): Field of View row (`FieldOfView`, hook on the FOV setter 0x4F70A0) and an
  experimental Frame Rate row (`FrameRate`: engine rate [0x5D5248] at 0x403169, main-loop step store 0x414F0E,
  animation rate 0x414E09 / 0x418C9C). Audit fixes (`research\audit_2026-11-03\window_mod_audit.md`): a failed device
  reset is retried quietly and falls back to the last size that worked after 10 tries (INT-1); the GOG wrapper probe runs
  under SEH (INT-5); `GetCurrentThreadStackLimits` is looked up at run time, so Windows 7 can load the dll (CMP-5);
  new installs default to an automatic window size (CMP-4).
- v2.0 (2026-11-03, laptop rig, overnight): Field of View in degrees (`FOV`, applies at once, also in Room 302, whose
  camera sets its angle only when it starts). Frame rate engine: a governor at the frame end (0x415202) runs the front
  end and in-game menus (mode [0x1236D4C] != 6, overlay sub-mode, game phase [0xFD5C20] == 2) at 30 and gameplay at the
  chosen rate, live; the animation advance (0x4184DC / 0x4192B5 / 0x41848E) is scaled by 30 / rate with the tick
  counter spreading the remainder; `fps_tail_table.h` (generated by `tools/gen_tail.py` from
  `research/framerate/v2/fps_tail.json`) rewrites 163 per-tick constants + one magic division at every switch; hooks
  B1 (fade speed floor 0x565CB0) and B2 (spring helper 0x4216D0); key repeat 0x4F85A0. Alt+Enter inside Options also
  updates the Options backup. `SH4WM_Patches` holds 512 items. Reviews: `research/framerate/v2/review_wm20.md`.
- v2.1 (2026-11-04, laptop rig): renamed SH4 Refined. Frame interpolation (FrameMode=1, default; `interp.c` +
  clean-room `interp_pair.inc`, `cleanroom/SPEC.md`; method from sh4vita, see THIRD-PARTY-NOTICES). FrameMode 0
  extras: cutscenes (phase 1) at 30, phase-setter hooks 0x4EFB70/0x4EFB1E/0x4EFB69 (chest fade), 5 new tail rows
  (eye/hand pulse 0x4F4D4D, its fade, movie fade 0x412C3B), the entity tick gate (0x553877, haunting 0x5390CE).
  Save / title-Load screens get black sides (sprite return 0x4CCD2A, flush return 0x570584). Research and reviews:
  `research/framerate/v3/` (web_research, entity_speed, menus_cutscenes_poi, save_menu_pillarbox, interpolation,
  review_v21). Tests: `test/` (interp, 48 checks) and `cleanroom/` (pairing, 128 checks).
- v2.1.1 (2026-11-04, laptop rig): files named SH4Refined.ini / SH4Refined.log / SH4Refined.prev.log; the old
  SH4WindowMod.* ones are moved on the first start (`file_names.inc`; the old log becomes the previous log when it is
  the newer one). Live: the laptop's ini moved with every value (FrameRate 60, FOV 120). Nothing else changed.
- v2.2 (2026-11-04 night, laptop rig; research `research/framerate/v4/` culling.md + live_2026-11-04.md):
  even pacing (the rest of the tick split by k - 1, not k: v2.1 bunched the two pictures after every hitch while its
  phase decayed; measured 16.67 / 16.66 ms, every picture in its own refresh), matrix jump rule (`ClassifyMatrix`:
  3- and 4-register uploads judged as a whole; v2.1 kept items and bones at tick T during camera turns = sliding),
  view-culling margin (0x42814B model outcode, 0x422B40 map cull matrix; 25 % / 12 %), diagnostics
  (`interp_diag.inc`). Hidden keys: InterpPacing=0, InterpMatrixRule=0, InterpCullMargin=<percent>, InterpDiag=1|2.
  Tests: test_interp 48, test_matrix 12, test_names 24, clean-room test_pair 128.
- v3.0 (2026-11-05, laptop rig; research `research/framerate/v5/`: web_true60, true60_monsters, true60_misc,
  true60_companions, live_2026-11-05): **true frame rate** is the default (FrameMode=0). The per-tick table
  (`fps_tail_table.h`, from `tools/gen_true60.py` + `tools/gen_tail.py`) grows to 352 rows (+184: monsters 24, HUD /
  lens 3, companions 120, events 37; i16 operands, 16-byte originals); `true60_fixed.h`: 22 player clip-frame ->
  seconds calls redirected from 0x55AE60 (1/fps) to a constant 1/30 (hit, combo, item-use windows opened N/30 late)
  and 4 `fps == 30 ? 28 : ...` branches forced to the 30 path; hooks: ghost hover damping 0x483DAC (damp^(30/N)),
  health gauge pulse 0x50E3D0, Holy Candle flame 0x53FCDA, look-icon echoes 0x4F4EF8 (30 Hz steps via g_gateTick).
  EntityGate (monsters, default 0) and CompanionGate (companions, 1) are independent; hkHaunt only with EntityGate.
  Hidden `RateProbe`. Live: logic 60.0 ticks/s, 59 position updates a second, pause menu 30 <-> 60, 352/352 rows and
  every hook installed. Walk 5.6 % / run 2.9 % slow at 60 come from Playable Eileen's forced walk amount (+ one
  1.5*dt ramp step), a PE-side fix. Tests: test_interp 48, test_matrix 12, test_names 24.
- v3.1 (2026-11-05, laptop rig): **companions at the true rate** (CompanionGate default 0). Section "v3.1 COMPANIONS"
  (`CompanionInstall`, after True60Install): 21 hooks from `research/framerate/v5/true60_companions.md` section 2:
  H1 walk integrator loads x g_cs (0x441B24 / 0x441B56 / 0x441631), H2 heading step wrapper on 6 calls of 0x421B30
  (0x4ECE57 with g_ck2 = 2(1 - 0.5^s), its step also halves per tick), H4 haunting damage to Eileen x g_cs before
  0x43EB70 (0x43FBF8; PE's entry hook still runs), H5 GateDec: 11 integer timers subtract g_compTick instead of 1
  (0x446900, 0x446D48, 0x446E7B, 0x447020, 0x44957A, 0x449624, 0x44CC9A, 0x44CD27, 0x44D085, 0x44D133, 0x44D147).
  The audit's 22nd site (0x44AF6A) is the alternative to the table rows 0x4470FD / 0x447201 and is not used.
  g_cs / g_ck2 are set by TailWrite / TailApply (`CompanionRate`): 30/N with the N table, 1 at 30, at rates not in
  the table and inside a gated update; g_compTick = g_gateTick with the N table, else 1 (GateAdvance). Every site is
  checked against the GOG v7 bytes (no branch target inside any of them). Live: 21/21 installed, hook code and
  return pointers verified in the running game; at 60 in gameplay g_cs 0.5, g_ck2 0.5858. Companion movement not
  measured yet (no laptop save with a companion). Playable Eileen v1.03.3 at 60: walk 175.5, run 663.0 u/s (= 30).
- v3.2 (2026-11-05, laptop rig): two fixes from the user's 180 play-test, section "v3.2 WEAPON ROPES + CUTSCENE
  STREAM" (`RopeStreamInstall`, after CompanionInstall). (1) Eileen's weapon rope step 0x443EB0 (purse = type 1 / item 0x80, 0x4443B0, 3 nodes, damp 0.95, sag 5; chain = type 4 / 0x84,
  0x4448B0, 8 nodes, damp 0.9, sag 4; both set up by 0x443DF0): Verlet `x' = x + d (x - x_prev) + g (0,1,0)` per
  30 Hz tick with no table row, so at N the rope fell (N/30)^2 as hard (36x at 180) and lost its swing N/30 as fast
  (user report: "gravity constantly pulling them to the ground"). Hooks 0x443EF9 (damp [ctx+2A4h] -> d^g_cs, cached
  powf) and 0x443F3D (sag [node+34h] x g_cs2 = g_cs^2). The riding crop
  (type 3, 0x444A00) already had table rows. (2) The cutscene stream clock: 0x560A6E adds [0x12E7C50] per tick to the demo stream time [demo+E0h]; its only writer
  0x5600B0 sets it to 30 / fps once, from 0x4F1D00 (scene load, 40+ callers), one tick BEFORE 0x4CCBF0 enters
  phase 1, where the governor runs 30. Loaded at N, played at 30: characters at 30/N speed while the camera kept its
  schedule and swung to the next character on time (user report at 180). Hook 0x560A6E: 30 / [0x5D5248] each tick,
  rounded to a float like the stock variable (the stock value at any steady rate; also right for the phase-0
  in-world scenes and across a rate change). The rest of 0x4F1D00's call tree reads no rate (scanned 4 deep). g_cs2 is set with g_cs in CompanionRate.
  Sites checked against GOG v7 bytes, no branch target inside, no Playable Eileen patch on them.
- v3.22.0 (2026-11-16, main rig; installed md5 a0b809fc; seen in game 2026-11-16: Thermal heat, pause / ring / Item Shine filters, gameplay subtitles, candles / medallion / soul fires confirmed; regressions and requests in `staging/feedback_v323/`): **The user's 17-item v3.21 test list.** Thermal v2: the old "heat" was a brighter model ambient mapped by brightness (lamps hot, dark enemies cold); now the world palette is cold-only and every living body is redrawn after it through the ghost-glow draw-call override in a heat mode (Z test relaxed to -EQUAL, no Z write, a ps.1.1 heat shader, per-body heat for the death cool-down), footprints drawn warm after the palette, the trapped Cynthia heated also in phase 1 with a first-entry gate log (`ThermalHeat=0` = the old look). Overlays: the scene filter now also runs in the capture frame, so the game's frozen picture (pause, quit prompt, item ring, map, Options fade) holds the filter with all its 3D layers; overlays over it add nothing (menus clean, no Options flash); a filter changed in Options during a pause re-filters the clean pause picture at frame start (0x55AE31 / 0x55AE44). The ring description's dim (0x50EE30) is limited to the description box (DimDraw). Item Shine is drawn before the filter. New Screen Effects row Cut-scenes (On / Off). Options: submenu rows bright blue / deep blue under the cursor instead of arrows (label call 0x525553); on the Screen Effects page dark panels and a black text outline (shadow-string sites 0x523A3A / 0x52418D / 0x5259C3, glyph-budget checked). Subtitle effects run on gameplay dialogue (the event poll re-starts the same line every tick; L4 continues it; exits wait two empty frames). Spirit Vision: haunting veins (src/svveins.inc: tendrils anchored by collision ray casts, sucker blots, pulses, snap / re-grow, latching coils on the player's bones, medallion let-go); candles R 400 with a slow pulse plus a fast thin ring; the medallion at the chest bone whenever worn; warm soul fires, none for SoulNone types (06), the player white-gold, Walter large red. The Screen Effects page shows the paused scene when opened from a pause; `PreviewKey` saves a clean frame as the picture. Review: plan approved by Codex (round 5); code inspections 2 of 2 used, the second left three item-9 findings open (4 latch strands, re-anchor when a wall blocks a strand, art grade 6 / 6). Plan / reviews / renders: `staging/feedback_v322/`.
- v3.23.0 (2026-11-16, main rig; md5 6d5c2eae; installed 2026-11-16 with the game closed, not yet seen in game): **The user's 18-item v3.22.0 test list.** Screen Effects page (items 1 / 4 / 5): the game's text queue holds 800 glyphs a frame (5570B0 drops the rest silently) and v3.22's outline queued every string 10 times, so the Filter value, Cut-scenes, Back and the description fell off; the outline is now drawn in the glyph pass (the shadow quad hook D1 0x559B64) as extra quads, never queued, under one shared vertex reserve (`SubSpare`: every extra copy, menu or subtitle, leaves 12 vertices for each glyph still to come). Blue submenu rows keep their blue during the cursor's arrival flash (5239A0's flash path redrawn in blue, item 6). Thermal (items 7 / 8): the heat redraw ran in the 2D scene slot with Z off; now Z test on (reversed Z, GREATEREQUAL), no Z write, living bodies unblended (solid); the Z states found are logged once. Old Film without the frame weave (item 10). Spirit Vision: ghosts glow white (item 3); the player's soul fire scales with current / max HP (item 16); veins root on the ghost's own bones (0x52AEB5 model, `[model+0xC0]` matrices; no bones this frame = no tendrils, item 15); a downed ghost's veins retract and regrow over the last 2.5 s of a running get-up countdown (class 9), none while pinned (item 17, the user's choice); the vein art gets a crimson additive halo under a dark body, brighter rim / line, more pulses (item 2), up to 4 latched strands (V322-R1), anchors re-checked for line of sight and re-anchored behind a new wall (V322-R2). Review: plan approved by Codex in round 5 of 5 (6 findings, all accepted); code inspections 2 of 2: the first found one halo-reserve issue (fixed), the second APPROVED with the vein art graded 7 / 7 (v3.22: 6 / 6), closing v3.22's open V322-R1 / R2 / R3. Rollback: the author's backup archive (a0b809fc). Plan / reviews / renders: `staging/feedback_v323/`.
- v3.24.0 (2026-11-16, main rig; md5 8d2ee44f; installed 2026-11-16 with the game closed; confirmed in game by the user 2026-11-16): **The user's v3.23.0 feedback** (the Screen Effects page, the vein auras and Old Film confirmed). Thermal: living bodies are redrawn with Z write on and before the cooling ones, so the player stays solid when the game's close-camera fade leaves no depth for her (item 1); a small depth bias for the heat redraw (the view-projection's z row c9 x 1.0003 during the redraw, restored after; `ThermalDepthBias`) against the cold / hot flicker reported after a quick save / load (item 4), with a log line if two bodies are drawn at the same spot. Spirit Vision: a white-gold soul fire for people: escort Eileen and Cynthia as companions, the trapped Cynthia (0x4EE376) and other living non-enemy models (items 2 / 3); the Room 302 peephole Eileen through a new hook on the scene-character draw 0x52AF34 (char id 0x133 / 0x12E while the peeping flag [0xFD5BE8] is set), souls only in that view. Review: plan approved by Codex in round 3 (one BLOCKED round for missing evidence, answered with `re_evidence.md`; 2 findings accepted); code inspections 2 of 2: the first asked for the bias tolerance to be stated and bounded (now in the criterion, key capped at 1 per mille), the second APPROVED. Rollback: the author's backup archive (6d5c2eae). Plan / reviews / evidence: `staging/feedback_v324/`.
- v3.26.0 (2026-11-16, main rig; md5 2da13fb5; installed 2026-11-16 with the game closed; user-verified in game 2026-11-16: ghosts and rain "look good"): **Special mods round 1 of 5.** Spirit Vision ghosts are blood-rooted (`[ScreenEffects] SpiritGhost`, Blood default / White): a ps.1.1 ramp in the ghost redraw from a deep crimson (dark texels) to a pale rose white (bright texels), a crimson aura of soft sprites on the bones of the 8 nearest ghosts (limb ends brighter), and at every vein root a wound that seeps, drips down the body and drops blood that falls and leaves fading floor blots (one ray cast per drop from the veins' remaining budget; a pause-aware blood clock by frame continuity). Noise Type Rain is rain on glass (src/rain_sim.h + src/rain.inc): a fixed 120 Hz simulation on integer QPC ticks (bit-identical at any frame rate, native test test/rain_sim_test.c), drops that refract a checked copy of the frame (inverted, minified), rims / glints / caustics in the 2x-modulate layer, an additive glint for dark rooms, stick-slip sliders at random angles that merge and leave thinning trails that bead, micro-drops they wipe away; separate gameplay / Options-preview states. Review: plan approved by Codex in round 7 (5 + 2 granted; 23 findings accepted); code inspections 5 (1 + 4 granted, 17 findings accepted; the last 3 fixes uninspected by the user's choice). Rollback: the author's backup archive (67f4b799). Plan / reviews / renders: `staging/v326_sv_rain/`.
- v3.27.0 (2026-11-17, main rig, session 15b; md5 462d7085; installed 2026-11-17 with the game closed; tested in game by the user 2026-11-17: the gameplay works (damage per type at the stated rates, a fog kill runs its own death, a downed ghost held, Eileen haunted), the flat art did not read in 3D): **Death Presence** (special mods round 2 of 5). Option 5 gets a **Special** page (hidden page LP_SPECIAL = 11, a copy of Button Config's record 0x654D88) with `[Gameplay] DeathPresence` Off / Weak / Strong: a black-violet fog round the player that drains every being in it on a pure, frame-rate-independent ramp (`src/dp_sim.h`, native test `test/dp_sim_test.c`), monsters die their own death at 0, ghosts are held down while inside, bosses and excluded types take nothing, companion Eileen takes a full haunting (HP + curse), Cynthia recoils, Room 302 hauntings clear slowly, enemies hesitate at the edge (one exe site 0x462987). Procedural textures only. Review: plan approved by Codex in round 5; code inspections 6 (2 + 4 granted by the user; 6, 6, 3, 4, 2, 3 findings, all edge cases after the third; the last three fixes uninspected). Rollback: the author's backup archive (2da13fb5). Plan / reviews / RE: `staging/v327_death_presence/`.
- v3.27.1 (2026-11-17, main rig, session 16b; md5 867e8828; installed 2026-11-17 17:22 with the game closed; tested by the user the same evening: the swirls good, the effects vanished at a distance): **Death Presence in 3D.** A thin floor pool plus soft camera-facing smoke puffs filling a dome to hip height (depth-sorted, churning), a black halo and violet tendrils round her body, a stain on every victim that lingers after it leaves the fog (3 s half-life, `DpStainStep`), filter looks (Spirit Vision violet aura, Thermal cold void, night vision dark hole), companion Eileen's haunting at 1/4 of the enemy rate and a back-off so she keeps out of the fog, Cynthia's restart redirect on her follow test (0x4EBD16). Art judged by Codex from `tools/fog_preview.py` renders. Review: plan approved in round 9 (5 + 4 granted); inspections 4 (2 + 2 granted), the last 4-line fix uninspected. Lesson: an error grep hid a "not recognized" build failure, so build with the full path and check the dll's timestamp / md5. Rollback: `Mod Backups\winmm.dll.v3.27.0.before_v3.27.1` (462d7085). Plan / reviews: `staging/v3271_dp_art/`.
- v3.27.2 (2026-11-17, main rig, sessions 16b / 17b; md5 f8d340f1; installed 2026-11-17 20:28 with the game closed; tested by the user: still cut off at a distance and "halfway underground"): **Death Presence depth, cloak of death, filter looks.** The fog's sprites take the camera's own projection 0x12E3ED0 instead of 0xF4E760 (suspected of holding the last model's projection; the room log then showed both equal everywhere, and the real cause was the 1/128 depth factor, fixed in v3.27.3); the floor pool reaches her feet; the black outline only from toes to shoulders (head and upper chest free), smooth, with a hem that frays into the pool and trails behind her; Spirit Vision brighter, Thermal black, night vision pitch black with green-white filaments; companion Eileen's fit in the ghosts' crimson. Hidden `[ScreenEffects] DeathPresenceProbe=1` (floor squares at nine depth scales). Review: plan approved in round 4; inspection 2 APPROVED. Rollback: `Mod Backups\winmm.dll.v3.27.1.before_v3.27.2` (867e8828). Plan / reviews: `staging/v3272_dp_fix/`.
- v3.27.3 (2026-11-17, main rig, session 17b; md5 b84102e0; installed 2026-11-17 22:27 with the game closed; **confirmed in game by the user**: "looks very good across the board", the fog shows at a distance and in Building World 2nd stage 5 room 4): **the exact depth.** Death Presence's sprites, ribbons, pool discs and the probe are depth-tested at the depth the 3D pass really stores, z = P22 + P32 / w (P = the camera projection 0x12E3ED0, w = view depth), **without** v3.17's x 1/128 (fitted at one distance; no shader, matrix or wrapper step scales z: `staging/v3273_depth/re_depth.md`); floor puffs take the depth of a point half their radius nearer; from a steep top-down camera the cloak fades where it would cover her head / chest. Spirit Vision: the crimson tendrils start with dark blood clots instead of a flat edge; the fog brighter there. Hidden `DeathPresenceDepth=0` (the old x 1/128), `DeathPresenceProbe=2 / 3` (depth contour maps). Spirit Vision's own draws keep their calibrated 1/128. Review: plan approved in round 1; inspection 1 APPROVED. Rollback: `Mod Backups\winmm.dll.v3.27.2.before_v3.27.3` (f8d340f1). Plan / RE: `staging/v3273_depth/`.
- v3.28.0 (2026-11-18, main rig, session 17b; md5 ae3b58cc; installed 2026-11-18 02:46 with the game closed; **confirmed in game by the user**: the spirit flames "look great", the floor pool and the top-down halo fixed, fog visible at a distance): **Spirit Vision black heart, living spirit fires, black-fire trail.** Spirit Vision: every crimson haunting tendril of ghosts, the possessed companion Eileen (`SvEileenBones`) and the wheelchairs grows from one round black heart at the chest (corona, rim light, a lub-dub every 1.3 s running out along the roots; the mid-tendril blood shapes and root clots removed); soul fires are living flames (`src/spiritfire.inc`, `spiritfire_sim.h`, native test `test/sf_sim_test.c`: a 28-frame flame atlas baked once, three layers, embers, size from health, a flare and lashing on a hit, a guttering death; companions never go out); `SoulFadeSeconds` default 10 -> 6. Death Presence: a pronounced black fiery trail (v8c), the floor pool snaps to her after a room change or a jump of more than 150 u, wrapped beings fade in over 4 s. Built by Opus sub-agents in sandboxes (`a_tendrils`, `b_fire`, `c_trail`), merged by Claude. Review: plan approved in round 3 (round 2 asked for art changes); inspection 1 APPROVED. Rollback: `Mod Backups\winmm.dll.v3.27.3.before_v3.28.0` (b84102e0). Plan / designs / renders: `staging/v328_spirit/`.
- v3.29.0 (2026-11-18, main rig, session 17b; md5 B0D0225C; installed 2026-11-18 08:01 with `staging/v329_merge/install_v329.ps1`, the game closed; **installed, tested in game**): **six gameplay features, all Off by default**, built by Opus sub-agents in sandboxes and merged one at a time by an Opus merge agent (`MERGE_NOTES.md`): After-image "Volt Trail" and Echo double (Special page), Enemy Copies and Enemies Follow (4 exe sites 0x4F0AF8, 0x450DB0, 0x419830, 0x486199; bone pool 4096), Enemy Health Bars and Supply Drops (Enemies page; drops through the game's helper 0x463150, a saved counter in unused bytes 0xFD0B98, at least 16 of 32 pickup slots kept free), the player combat pack Ammo Saver / Dark Pact / Grab Breaker / Tireless / Life Steal (sites 0x53DFAA / 0x53DFC6, 0x52D0E8, 0x53EE36, 0x5386BC; the 0x44F605 hit stub chains One-Hit Kill and the pack) and the Curse Meter (Player page). Each feature's design and the user's live checklist: `staging/special_mods/{r3_afterimage, r4_echo, r5_enemies, player_cheats/p1_combat, p2_hud, p3_drops}/PLAN.md`. Also the user's v3.28.0 feedback: the Death Presence trail violet / purple and thinner (x 0.6), the Spirit Vision heart's black fill opaque, `SoulFadeSeconds=6` written into the user's ini by the install script, and Thermal's depth bias also on **c12** (the skinned shader family's clip-z row: bodies flickered blue in stage 5 room 4 because v3.24.0 biased only c9, the rigid family's; `staging/v3291_feedback/thermal/RE_THERMAL.md`), with hidden `ThermalDepthBias` up to 10 and `ThermalRedrawDepth=0` for tests. SH4WM_VERSION says 3.29.0 again (v3.28.0 still reported 3.27.2). Review: plan approved in round 6 (5 + 1 granted); inspections 3 (2 + 1 granted; the last found only a stale md5 in the plan). Rollback: `Mod Backups\winmm.dll.v3.28.0.before_v3.29.0` (ae3b58cc). Plan / reviews: `staging/v329_merge/`.
- v3.30.0 (2026-11-18, main rig, session 18b; md5 46D1396F; installed 2026-11-18 20:23 with `staging/v330_feedback/install_v330.ps1`, the game closed; **installed, tested in game**): **the user's v3.29.0 feedback** (special and player mods confirmed, enemy mods partly). Built by four Opus sub-agents in sandboxes and merged by an Opus merge agent (`staging/v330_feedback/merge/MERGE_NOTES.md`). **Echo Doubles**: Off / Shadow Copy (per-shadow random delay 0.15-0.6 s re-rolled every 2-6 s, eased) / Shadow Cast (while she attacks, each shadow dissolves and reforms beside an enemy on her floor within 1500 u, from a random side, and strikes; 75 / 60 / 50 % damage per shadow), new row **Echo Count** 1-3 (`EchoCount`), a shadow-soldier look (near-black body, violet rim and eyes, black-violet flames, smoke teleports), the 44 ms first-draw hitch pre-warmed; old Shadow / Twin / Mirror read as Shadow Copy. **After Shock** (was After-image): Off / Short 3 / Medium 5 / Long 8 copies (old On = Medium), one contact decision per enemy a tick, a frame guard. Henry audit: no Henry-specific fault; fixed for both bodies: a live body switch with an equal bone count (After Shock and Echo key the pose on the model file and skeleton) and a stun writing hp+0x1C (a double hit in one swing). **Supply Drops**: a session seed re-rolled at game start, New Game, every load (the load flag [0xFD5A74]) and quick load (`SupplyDropsSeed=Fixed` = v3.29). **Enemy Copies**: the bone pool grows to 4096 at the next room change (new site 0x4F0A5A, the bone reset in RoomLoadSetMark) because an in-game load never passes the world reset; reasons logged per missing copy. **Enemies Follow**: event dogs and risen Hummers follow; a temporary kill bit keeps a follower's home placement empty (no duplicate). **Revive Enemies** (new Enemies row, `EnemyRevive`): killed monsters and copies stand again on room re-entry (types 02 03 07 08 09 0A; never bosses, Walter, Wall Men, Wheelchairs, ghosts or story rooms; a follower's body revives only if its home placement qualifies); revived kills count for the rank. **Health bars**: ghost-true (a knock-down is the stagger gauge running out; rising heals 50 % / max/(n+3): `w4_hud/RE_GHOST_HEALTH.md`), a violet revive bar, sealed by the Sword of Obedience (shown 4 s after the pin in Locked Target), bevel look with a damage chip. **Curse Meter**: the ring of thorns. Review: plan approved by Codex in round 1; inspections 4 (2 + 2 granted by the user; 3, 2 and 1 findings, all fixed; the 4th APPROVED). Rollback: `Mod Backups\winmm.dll.v3.29.0.before_v3.30.0` (B0D0225C). Plan / reviews / renders: `staging/v330_feedback/`.
- v3.53.0 (2026-11-26, main rig, SH4 Refined Session 22; the Options layout rounds R1 + R2: two sandbox workers (W2 OL1 the words, then W3 OL2 the look) merged in that order by the merge agent, `staging/v353_layout/merge353_tools/MERGE_NOTES.md`; md5 5BDAC7F771A1C802C10073801358B616 (out_v353; merge E9ECCF75; Codex APPROVED on inspection 1) (merge353 out_m); **not yet installed or tested in game**): the plan `staging/options_layout/PLAN.md` (approved by the user). **OL1 the words:** every Options page, row, value and line in the plan's words on the rows where they are (`src/ol_words.h` generated from the plan's `layout_data.py`; page names Display, Controls, Interface, Presentation, Gameplay, Pause Menu; stock rows renamed through Refined's copies of their records; BGM / SE Volume keep their labels until R5; the Camera value reads "Eileen"; the Randomizer lines keep "Next room."); Room 302's Back line fixed, the Renderer 16-bit and Bloom lines no longer cut off, the unused Save Bank texts gone; the ini unchanged (screen words mapped). **OL2 the look:** the page strip, blue triangles on folder rows, "Parent > Page" titles, the dependent rows grey and inert with the reason first (the pause Camera rows too), the glyph lines; hidden `[Options] Look`; no strip clicks yet, the value arrows stay white on a grey row. **Merge:** the grey line is one line of at most 52 characters and one drawn line (the reason, then the row's own line, else the reason alone), the reasons and crumbs read OL1's names, titles are taken whole, value-less rows are not measured for arrows; one MSG_V53 block (OL1 V53 + 0 .. 89, 400 .. 409, 420; OL2 + 512 .. 551); no new exe site; 199 exports as v3.52.0.
- v3.54.0 (2026-11-26, main rig, SH4 Refined Session 22; the Options layout rounds R3 + R4, one sandbox worker (tag OL34), `staging/v354_layout/BUILD_NOTES.md`; md5 E364E634B47A8563A2D6E09CBA5F4E1A (out_v354; sandbox F0E2EB04; Codex APPROVED on inspection 1); **not yet installed or tested in game**): **R3** Option 5 becomes Gameplay with Player / Combat / Items / Enemies / Powers / Randomizer (Curse Meter and Enemy Health to Interface, Supply Drops to Items). **R4** the cycle Display, Controls, Interface, Sound, Effects, Gameplay: Option 4's rows to Display (Aspect Ratio, Display Mode, Monitor, Frame Rate) and Controls > Camera / Room 302 (the Fields of View, Room 302's rows); Option 6 becomes Interface > Menus with Menu Font and Start-Up; Controls > Camera holds the pause camera's settings (Camera, Distance, Side, Height, Tilt Down, Fixed Angles) and Steering the rest (the third level); Screen Effects becomes the top page Effects with Film Grain > and Shadows > (and Renderer, a PLAN section 4 fallback); v3.52's Sound page is top page 3 (Exit; Sound Mode lost its Enter); the hidden pages renumbered to PLAN section 6 (LP_MAX 22), every one on REQ_OPEN / REQ_BACK; the stock pages' special cases off on every rebuilt page (g_stockView 7), a stock row turns yellow by its own cfg byte wherever it sits; the stock pages' rows at their own pitch (10 / 11 rows). The stock rows stay until R5. Every ini key and written word as before; one MSG_V54 block; no new exe site; 199 exports.
- v3.55.0 (2026-11-26, main rig, SH4 Refined Session 22; the Options layout rounds R5 + R6, one sandbox worker (tag OL56), `staging/v355_layout/BUILD_NOTES.md`; md5 8C47349317D20CF203439562A55FD73C (out_v355; sandbox 25652C38, then Codex fixes OL56-001 / OL56-002; inspection 2 APPROVED); **installed 2026-11-26 17:12** (over v3.52.0; rollback `Mod Backups/winmm.dll.v3.52.0.before_v3.55.0`); **user QA 2026-11-26: items 1-11 pass** (requests and issues for v3.56: `staging/v356_feedback/USER_FEEDBACK_v355.md`); contains v3.53.0 and v3.54.0, which were never installed on their own): **R5** the stock rows on their plan pages (all R0-approved): Sound Mode, Music Volume, Effects Volume on Sound (the bar by the record's input: one exe patch at 0x525672, byte-checked, rolled back on failure, in SH4WM_Patches); Invert Look, Head Bob, Left / Right in Controls > Room 302; the Subtitles / Film Grain / Shadows switches row 0 of their folders (the three are pure folders now); Blood Colour on Gameplay; Renderer back on Display, Menu Font and Start-Up on Interface, Interface > Pause Menu again; every page at the plan's count (10 rows at most); a moved row keeps its cfg byte, its yellow and its "No"; hidden `[Options] StockMoves=0` = v3.54.0's places. **R6** the pause Extra Menu's "Eileen Outfit", its Camera page in the Options names (Tilt Down, Turn Speed, Invert Turn, Wall Zoom, Fixed Angles, Shoulder ...); a click on a page strip name opens that page (a slide, or the fade for the page in the same slot or from a folder page; needs Menus43); this README's pages, old -> new table and Settings notes in the new places. Every ini key and written word as before; one MSG_V55 block; one new exe site (0x525672); 199 exports.
- v3.56.0 (2026-11-26, main rig, SH4 Refined Session 22; eight sandbox workers (W8 SD356, W7 FR356, W5 PW356, W6 PV356, W1 MN356, W2 RI356, W4 ER356, W3 RE356) merged in that order by the merge agent, `staging/v356_feedback/merge356_tools/MERGE_NOTES.md`; md5 F31C4152FCB574373186BC0BDBFB0EE2 (out_v356; the merge out_m was C6A46D09 before the Codex fixes); Codex: inspection 1 REVISE (SD356-001: Background all four buffer sites or none), inspection 2 REVISE (SD356-002: the page protection and the rollback checked, a mix it cannot undo turns Background off for the session), both fixed, `staging/v356_feedback/PLAN-REVIEW-LOG.md`; **installed 2026-11-26 21:32** (over v3.55.0; rollback `Mod Backups/winmm.dll.v3.55.0.before_v3.56.0`), **play-tested 2026-11-27 with v3.57.0 (QA `staging/v356_feedback/QA_v356.md`: items 1-3, 6-11 pass; 4 / 5 the preview to change, 12 Reroll against Enemies Return, 13 a few slow seconds with powers together: the v3.58 round `staging/v358_feedback/`)**; QA `staging/v356_feedback/QA_v356.md`): the user's v3.55 QA and requests (`staging/v356_feedback/USER_FEEDBACK_v355.md`). **SD356 Sound**: an inaudible keep-awake signal (a 45 Hz tone at -72 dBFS) for the whole session, so a wireless headset is awake after Alt+Tab (hidden `[Sound] KeepAwake` / `KeepAwakeLevel`); Sound > Background Mute / Play (four one-byte exe sites 0x4095FE / 0x409B02 / 0x40A14C / 0x40A723: the buffers' global focus); a device watch says when a new sound device needs a restart (hidden `DeviceWatch`; following it live is not built). **FR356 Frame rate**: the final fight's contraption and the spear spot follow the rate (three sites 0x4E4CCE / 0x542529 / 0x54253F, byte-checked, all or none); the rate guard steps gameplay 180 -> 120 -> 60 when the play frames cannot hold the rate (hidden `[Window] RateGuard`; back up after 10 minutes clean at a room change, a rate left twice stays off for the session). **PW356 Powers**: After Shock dims the copies that cover the player in the Shoulder camera (30 %, hidden `AfterImageOtsFade`); at 120 fps and more the effect budget acts from 1.06 x the frame with two spark levels first (v3.55's levels 1 - 9 are 3 - 11) and tested blind steps (hidden `[Graphics] EffectBudgetHighRate`). **PV356 Effects preview**: from a pause, Thermal's heat and Spirit Vision's ghosts and soul fires (two GPU layers, the clean pause picture drawn back); with no paused game Refined's own preview scene, no game art (`[ScreenEffects] PreviewScene`, `PreviewLayers`). **MN356 Menus**: a mouse click opens a folder row (hidden `[Options] FolderClick`); every value its own line (`src/vlines.inc`, MSG_V56 + 0 .. 15); the pause row is "Eileen" again and each pause row is drawn once (hidden `[ExtraMenu] StockShadow`). **RI356 Randomizer items**: Specials (turned round), Room 302 Items Off / Shuffle / Random, Reroll Visits By Room / By World, no Seed / New Seed rows (the seed in small type), no "Next room."; v3.55's KeepSpecials / Room302 / PerVisit migrated once. **ER356 Enemies Return** Off / By Room / By World (By Room = v3.55's On; the Tremer site 0x48ACE5, hidden `ReturnTremers`). **RE356 Randomizer enemies**: Enemies Off / Same World / All Worlds with the victims' ghosts (Monsters migrated), Spawn Site Off / On for every enemy (Ghosts migrated). **The merge**: ONE world-visit rule for Reroll Visits, Enemies Return, Enemies and Spawn Site (`src/worldvisit_sim.h` / `worldvisit.inc`: a load is the game's own signal, gEnemyManager.stage -2 after every save's apply, proven to cover Quick Load, Load Game, the title's Load and Continue; one WvOnRoomLoad call per room load; tests `worldvisit_test` 369 305 + `worldvisit_visits_test` 33); the rate guard waits for the effect budget only while it can still shed; a pause capture is never a late frame for either; the page strip and the folder click share one mid-slide refusal; Randomizer > Eileen Outfit Off got its own line. One MSG_V56 block (MN356 V56 + 0 .. 15, SD356 + 112 .. 115); eight new exe sites (above), all in SH4WM_Patches; 199 exports; no save format change.
- v3.57.0 (2026-11-26, main rig, SH4 Refined Session 22; Options pass 1, one sandbox worker (tag OLP1), `staging/v357_olp1/BUILD_NOTES.md`; md5 C65DE6A69484847330EC52F747B726F7 (out_v357); Codex inspection 1 REVISE (OLP1-REV-001: a README settings row still said Reroll Visits; fixed, README only, not re-inspected), `staging/v357_olp1/PLAN-REVIEW-LOG.md`; **installed 2026-11-26 22:16** (over v3.56.0, which was not played first; rollback `Mod Backups/winmm.dll.v3.56.0.before_v3.57.0`), **play-tested 2026-11-27: items 1-7 pass (QA `staging/v357_olp1/QA_v357.md`)**; QA `staging/v357_olp1/QA_v357.md`): the Options Layout session's pass 1 (`staging/options_layout/ASSESSMENT.md`, Codex-reviewed there): 48 rows' descriptions in the conventions N1 - N3 / D1 - D9, three renames (Room 302 Left / Right -> **Turn or Strafe**, Quick Charge 1.5x / 2x / 3x -> **x1.5 / x2 / x3** with the ini still 1.5x / 2x / 3x, Randomizer Reroll Visits -> **Reroll**), the Frame Rate 120 / 180 lines ("experimental; needs a fast PC."), the 16 state lines outside the plan ("... See SH4Refined.log.", the Filter's " Press F7 in play for a new preview." as a second line), the old Option 5 Player folder record's line "Speed, healing and escapes." (Codex OLP1-002); Regeneration x1's line and Ghost Teleport's cooldown line say "seconds"; no row moves, no ini key or written value changes, no exe site.
- v3.58.0 (2026-11-27, main rig, SH4 Refined Session 22; eight sandbox workers (W8 SD358, W7 GX358, W6 GT358, W5 FI358, W4 EN358, W3 RZ358, W2 PV358, W1 MN358) merged in that order by the merge agent, `staging/v358_feedback/merge358_tools/MERGE_NOTES.md`; md5 FBF82500CB507CFA742792E8FB5AA38A (out_v358; the merge out_m was 00FA14DD before the Codex fixes); Codex: inspection 1 REVISE (SD358-001: a stale mute marker could clear a mute the user set in Windows; fixed: the marker lists the sessions Refined muted), inspection 2 REVISE (SD358-002: the marker write was not checked; fixed: written to a temp file, verified, then moved over, and no mute unless recorded), inspection 3 granted by the user REVISE (SD358-003: a failed mute whose marker cleanup also failed left a name that could undo a later user mute at the next start; fixed: entries are pending until the mute is confirmed, only confirmed ones are unmuted at a start, failed writes retried; not re-inspected), `staging/v358_feedback/PLAN-REVIEW-LOG.md`; **installed 2026-11-27 09:14 over v3.57.0 (rollback `Mod Backups/*before_v3.58.0`; lock 09:13, released 09:14); play-tested 2026-11-27: all 17 items pass, remarks answered by v3.59**): the user's v3.56 / v3.57 QA (`staging/v358_feedback/USER_FEEDBACK_v357.md`). **SD358 Sound**: Background Mute mutes every sound at once behind other windows (Windows' sound session of the game, on every output device, the keep-awake tone included; only Refined's own mutes are undone; a next start unmutes a mute left by an exit behind other windows, the file `SH4Refined.muted`; WM_CLOSE unmutes first; hidden `[Sound] SessionMute`); Music / Effects Volume 0 is silent (the game's attenuation floor of -60 dB, -40 dB with Night Mode High, is gone for its 0; Room 302's stream 0x2774 no longer fades itself back up from 0: new site 0x40B2E7; hidden `ZeroSilent`). **GX358 Graphics**: Shadows Off is the game's Off at once (the game keeps a few rooms' shadows, as stock); the Shadows page's preview and Echo Doubles' ground discs follow it; powers starting together at 120 / 180 take the effect budget's start step (then fill back in), far-late frames step 0.25 s apart, the rate guard judges the last second when the budget has nothing left (hidden `[Graphics] EffectBudgetQuick`). **GT358 Ghost Teleport**: the fade's dark lines gone (her stock draw builds the pose only; after the actor models, call 0x4EF905, her body and weapon get a depth pre-pass and one blend through the game's pixel shader 5); Thermal's heat body and Spirit Vision's soul fire fade with her, her shadow from half opacity (hidden `[Gameplay] GhostTeleportFadeDraw`). **FI358 Reveal Method's portal**: sized to the arriving body (1.24 x its height from the first portal and up to 9 smaller ones plus two blot sets, nothing stretched), Refined's sticky strands (16; 8 beside a ghost's own) hold 3 s after it is in, the portal open until then; Jasper / Andrew / Richard get strands again (hidden `FadeInStrandSeconds` / `FadeInPortalPieces` / `FadeInStrands`). **EN358 Enemies**: victims the randomizer drew follow through doors and are judged by Pursuit; a per-door line of the followed ghosts; no health bar for an enemy the game does not draw yet (the Subway's event dogs before story flag 0x130), the bar fades in with the body; Walter downed keeps his bar and gets a revive bar from the game's own down timer. **RZ358 Randomizer**: the reroll no longer brings killed enemies back at a room change (bodies keep the type they died as, kill bits and saves keep them dead, Enemies Return alone decides); Extra Enemies' copies draw their own types (their files loaded, their own sites with Spawn Site; hidden `[Gameplay] CopyRecordGuard`). **PV358 Effects**: Effects > Preview Off / Stock / Live (`[ScreenEffects] Preview`, default Live; the stock picture `SH4Refined_preview_stock.dds` is a file in the game folder, never in the dll, never written by F7; v3.56's hidden PreviewScene migrated once); Effects > Filter Strength Low / Medium / High / Ultra (default High = v3.16 - v3.57's look; v3.15's unread value read once as High through the marker `FilterStrengthV`); Depth of Field and Blur Strength in the folder Effects > Depth of Field > (Effects 11 rows); the preview's Thermal heat layer writes the bodies' depth again. **MN358 Options**: one value box per page (values centred, both arrows at its edges on every row and value, the mouse rects with them, the volume bars' arrows through sites 0x5256B6 / 0x5256E2, the right-arrow rect's width set on the long-value path that v3.19 - v3.57 left stale, the pause Camera page's ">" at one place; hidden `[Options] ValueBox`); Fade In -> Reveal Method (Fade -> Fade In), Film Grain Strength Very High -> Ultra (the ini words unchanged), no "Next room." in Extra Enemies' lines, Item Stacks On's line; the randomizer's no-pickup-model stage line is a plain line. **MERGE**: the heat redraw keeps PV358's depth write and GT358's pre-pass; FiInit keeps FI358's keys and MN358's label; one MSG_V58 block (PV358 V58 + 16 .. 28); 199 exports; four new exe sites, none overlapping another, Playable Eileen's hooks or the cheat table; run_tests.py's 17 known FAIL lines unchanged.
- v3.59.0 (2026-11-28, main rig, SH4 Refined Session 22; ten sandbox workers (W10 SD359, W9 CT359, W8 FR359, W7 GT359, W6 FI359, W5 EN359, W4 FT359, W3 TV359, W2 DF359, W1 PV359) merged in that order by the merge agent, `staging/v359_feedback/merge359_tools/MERGE_NOTES.md`; md5 D2CEAEEA49E9448E2C4A6E1E75ED5786 (out_v359; the merge out_m was 3E41F4F6 before the Codex fixes); Codex: inspection 1 REVISE (TV359-001: the Thermal light-grid hook could leave the game's no-depth-write byte set after an exception; fixed with __try / __finally), inspection 2 REVISE (FR359-001: a cut-scene hitch over 0.25 s left the scene behind real time for good; fixed: the lost time is kept and caught up at most 3 steps a tick, reset only on a real break; not re-inspected, the budget spent), `staging/v359_feedback/PLAN-REVIEW-LOG.md`; **installed 2026-11-28 01:36 over v3.58.0 (rollback `Mod Backups/*before_v3.59.0`; lock 01:36, released 01:36), tested in game**): the user's QA of v3.58 (`staging/v359_feedback/USER_FEEDBACK_v358.md`). **PV359** F7 saves the heat and spirit layers with its picture (stamped), the Effects pages lay a picture's own layers under Thermal Vision / Spirit Vision, the Shadows page shows a still picture alone; **DF359** Depth of Field Ultra (= v3.58's High), Medium / High a bit gentler, no blur in a frame Spirit Vision draws; **TV359** Thermal is named Thermal Vision (ini word Thermal), walls hide heat (the light grid 0x4EFBDC with the game's no-depth-write byte), Henry's boots / Eileen's heels as footprints; **FT359** the enemy bars wear each special filter's look, no victim bar under Thermal Vision, the soul fire spirit blue in Ghost Teleport's fade; **EN359** bars above each enemy type's head (the Twins), Walter's long down keeps his bars, the Sword's pinned victim stays (0x465123), randomized followers survive a Quick Load; **FI359** Reveal Method's portal on the floor, the victim out at its own height, spirit-blue tar portals under Spirit Vision, Thermal-hidden ghosts arrive once; **GT359** Ghost Teleport up and down stairs (1700 u); **FR359** cut-scenes and Room 302's views at the gameplay rate (cuts snapped at 0x5609FB, speech in sync, the window view converted); **CT359** Lock-On Walk (Gameplay > Combat, 0x534C23) and the analog control loss fixed (the latch 0x502794); **SD359** a lost sound device no longer crashes the game (0x40A1DE / 0x40A797; Play2D / Play3D unless Playable Eileen guards them), the fault watch and the Direct3D stop. The merge: one Thermal Vision hide rule for bodies, bars and portals; the effect budget's quick go-ahead only in gameplay; `[Input] OmniLatch` read directly and `[Gameplay] LockOnWalk` in the default ini; one MSG_V59 block; 199 exports.
- v3.60.0 (2026-11-28, main rig, SH4 Refined Session 22; ten sandbox workers (W10 EF360, W9 SD360, W8 CT360, W7 GT360, W6 FI360, W5 EN360, W4 HB360, W3 TS360, W2 FQ360, W1 PV360) merged in that order by the merge agent, `staging/v360_feedback/merge360_tools/MERGE_NOTES.md`; out_v360 md5 EAB60E0305D29C34D23D642FCB599647; Codex inspections 1 / 2 REVISE: V360-001 (a Relentless pursuer never follows from another floor) and V360-004 (F7 held never deletes a file it could not move aside) fixed, V360-002 hardened (the stand-in swaps check SdbMake), V360-003 rejected (a false positive), the last fixes not re-inspected; **installed 2026-11-28 13:57 over v3.59.0 (rollback `Mod Backups/*before_v3.60.0`), tested in game**): the user's QA of v3.59 (`staging/v360_feedback/USER_FEEDBACK_v359.md`) and the log check (`LOGCHECK_v359.md`). **PV360** F7 makes your own preview picture `SH4Refined_preview_mine.dds` / `.heat` / `.spirit` (put in place on release; Stock, Live's title menu and the Shadows page show it; held 2 s = the shipped picture back, the set kept as `_mine_old.*`; v3.59's F7 set copied once, marker `PreviewMineV=360`; the game never writes `SH4Refined_preview_stock.dds`). **FQ360** no Filter on the Game Over screen, the results and the end save (hidden GameOverFilter); the special filters never below High (hidden FilterStrengthFloor); Item Shine through see-through models (a stencil mark at 0x4EFBCA; hidden ShineSeeThrough). **TS360** footprints 12 s (ring 256), each monster's prints from its bones, the heat redraw on the drawn pose (hidden ThermalPoseKeep), the Conjoined Bodies' metal faintly warm (hidden ThermalBossMetal), its soul fire on bone 10, Spirit Vision's count line bounded per room. **HB360** taller, creepier enemy bars, a built look per special filter (hidden BarLook). **EN360** a pinned ghost's files loaded at the room load (the 10:40 crash), a pinned ghost copy made pinned again, Reroll By Room keeps a pinned copy's type, the arm guard 0x482A38 (hidden GhostArmGuard), the bank texture lock guard (0x42AB31 / 0x42AC84 / 0x42AD51 + unlocks; the 09:35 crash; hidden TextureLockGuard). **FI360** Spirit Vision's portal gate (also the game's wall portals), the arriving victim's legs settle, the game's portal textures checked each frame (0x42AAC8). **GT360** Ghost Teleport onto the stairs (hidden GhostTeleportStairs). **CT360** Lock-On Walk while attacking (0x534C2A; hidden LockOnWalkAttacks). **SD360** the sound follows the device, Sound > Audio Device (0x40C10C; hidden FollowDevice / FollowSettle / AudioDevice). **EF360** followers keep their places and facing through a load, Spawn Site leaves a save's records where they were, the door chase by distance (five hidden Follow* keys). One MSG_V60 block (FQ360 V60 + 16, SD360 V60 + 128 .. 139; PV360 MSG_V58 + 29 .. 31); 199 exports.
- v3.61.0 (2026-11-28, main rig, SH4 Refined Session 22; ten sandbox workers (W10 SD361, W9 R3361, W7 FR361, W6 CT361, W5 EF361, W4 GX361, W3 TS361, W2 DF361, W1 PV361, W8 WS361) merged in that order by the merge agent, `staging/v361_feedback/merge361_tools/MERGE_NOTES.md`; merge out_m md5 7B6A95C6BF89476F0721C8966823820F; **not yet installed or tested in game**): the user's QA of v3.60 (`staging/v361_feedback/USER_FEEDBACK_v360.md`) and the log check (`LOGCHECK_v360.md`). **SD361** Background Mute follows the sound device (an unmute that missed a headset is done when it is back; in front again every session of the game is unmuted; hidden FrontUnmuteAll), the device follow in 0.5 s, the open off the game thread (hidden FollowOpenThread; FollowSettle 500). **R3361** Room 302: Refined's redraws of the first-person body (Thermal's heat body, the heat layers, the depth restore) fold the head as Playable Eileen's HideHead does. **FR361** cut-scenes lead the old shot into each camera cut (hidden CutsceneCutLead), the body-height smoother on stairs follows the rate (0x530CAA, hidden StairsHeightRate), the Typewriter paced by each line's time on screen. **CT361** controller hot-plug (`[Input] PadHotPlug`), Lock-On Walk judges each attack on its own. **EF361** the 18:03 crash fixed (a ghost let into a room needs its files: the restore loads them, every admission checks them), a following downed ghost gets up after 20 s (hidden FollowDownWait). **GX361** Ghost Teleport down over the edge she faces (hidden GhostTeleportEdge), Spirit Vision's portal a filled dark disc (FadeInSpiritLook 1; 2 = v3.60), the hauntings' hearts filled (hidden SpiritHeartFill). **TS361** Thermal prints drawn as the body part from a run-time atlas (hidden ThermalPrintShapes), under the limb that is down (hidden ThermalPrintAnchor), no doubly filtered frame at the unpause. **DF361** a still picture's depth from its heat layer, the depth probe's read-back test patches (a lying read back: drawn unprobed), the surfaces logged, 16-bit back buffers. **PV361** the shipped preview picture = the user's F7 set of 17:33 with `.heat` / `.spirit` / `.cold`, the cold layer hides the preview's ghosts under Thermal, F7 says "(Shadows Off)". **WS361** widescreen cut-scenes show the game's own bar-to-bar picture as large as the screen allows, without the bars and without anything beside the 4:3 frame (Display > Cut-scene View: Vanilla Frame / Wide + Bars; MSG_V61 + 112 .. 117; sites 0x4EF867 / 0x4EF7E7 / 0x41D111 / 0x4EFC65, 0x4EFC56 without Menus43), Room 302's window look-out fills the screen, its pan held inside the window frame (0x54BC13 / 0x54BB0B, hidden WindowViewWide). **MERGE** one MSG_V61 block; the depth probe's read-back test also before the shadows' and the grade's pixel checks (a lying read back: not run, one line, no ANOMALY). **Codex** (gpt-6-luna high, 2 inspections): V361-002 the DoF surface check forgotten at a device reset (DF361-001), V361-003 the cinema bars part of the cut-scene all-or-nothing set (WS361-001); PV361-001 rejected (the mask grows by PVC_EDGE; test line 827). Real build out_v361 md5 B1134AC885CA627521874D5A0BC39D9A (2,542,592 bytes); installed 2026-11-28 20:44 over v3.60.0 (install_v361.ps1, with the new shipped preview set; rollback `Mod Backups/winmm.dll.v3.60.0.before_v3.61.0`), tested in game.
- v3.62.0 (2026-11-28, main rig, SH4 Refined Session 22; twelve sandbox workers (W11 DS362, W3 FR362, W5 TS362, W6 HB362, W4 PV362, W10 SK362, W7 AI362, W8 EN362, W12 HY362, W2 MN362, W1 WS362, W9 HL362) merged in that order by the merge agent, `staging/v362_feedback/merge362_tools/MERGE_NOTES.md`; merge out_m md5 869CB35E1ED564985339301CD1DB858E; **not yet installed or tested in game**): the user's QA of v3.61 (`staging/v362_feedback/USER_FEEDBACK_v361.md`), the log check (`LOGCHECK_v361.md`) and the queued Henry body. **WS362** ultrawide cut-scenes no longer sit in a black box (ambient sides: the picture's own edge, mirrored, blurred, darkened), Cut-scene View's values No Bars / Black Bars, Room 302's window look-out pans the full 4:3 range at every shape (its post drawn on past the frame; hidden WindowViewPan), no false 004EFC56 start check. **MN362** wide menus: ambient sides beside every full-screen picture, the title / Options backdrop 4:3 with sides (hidden MenuBackdrop). **MERGE** one Display row Wide Sides (Ambient / Black) writes both CutsceneSides and MenuSides. **FR362** cut-scene camera changes clean at 60 / 120 / 180 (512 channels, the pair from its first picture, the relative hold; hidden CutsceneCutFirst / CutsceneCutRel), Henry on stairs at 120 / 180 (0x534E78, hidden StairsRunRate). **PV362** the preview picture's drawn shadows (from its heat layer; F7 records "PVSH"), Depth of Field Cut-scenes no blur on the Effects pages. **TS362** Thermal prints behind see-through models and paused with the game (hidden ThermalPrintSeeThrough / ThermalPrintPause). **HB362** enemy bars hidden behind the player and the companions (stencil 0x40 / 0x20 / 0x10; hidden BarBodies). **AI362** followers face you, the wander watch and unstick, five per-tick rolls follow the rate (hidden RateRolls and four Wander / Follow keys). **EN362** pinned copies stay pinned (`save\SH4Refined_pins.dat`; hidden PinnedCopiesStay), ghosts' copies draw their types (hidden GhostCopies). **HL362** the Saint Medallion's holy ward and the Holy Candle under Spirit Vision, the candle hot under Thermal (hidden HolyLook / HolyHeat). **SK362** the Spirit Vision key (G or both strafes; Gameplay > Powers: Spirit Key / Duration / Cooldown; MSG_V62 + 144 .. 159). **DS362** the Monitor row follows monitors plugged in or out (always shown, grey with one), the pause picture keeps its shape (hidden PauseShapeFix), the session end line at WM_CLOSE / WM_ENDSESSION. **HY362** Henry's first-person body in Room 302 (Controls > Room 302 > Henry's Body; export SH4R_Room302Body @201; ten sites only without Playable Eileen). One MSG_V62 block (WS362 V62 + 0 .. 6, SK362 V62 + 144 .. 159). **Codex** (gpt-6-luna high; a meticulous review in four inspections: three themed, then theme A again with the fixes): V362-001 / -005 a save without pinned copies replaces an older side-file entry with an empty one (EN362-001, D-001), V362-002 / -004 release(3) and a stage-list forget touch nothing of the game's, the near-plane claim forgotten (HY362-001, D-002), V362-003 the Spirit Key ends at a save load or a movie (SK362-001); A-001 rejected (a review-mirror artifact), PV362-001 a known limit (the drawn shadow's fixed light; the scene's light queued). Real build out_v362 md5 4AF447F95BE86488F34AED44B586DF63 (2,712,576 bytes); installed 2026-11-29 00:56 over v3.61.0 (install_v362.ps1; rollback `Mod Backups/winmm.dll.v3.61.0.before_v3.62.0`); play-tested by the user 2026-11-29 08:02-09:01: most items passed; sunk feet in cut-scenes, the escalator piece, Henry's Room 302 body flicker and Wide Sides on the Options page failed (fixed in v3.63.0); QA 12 / 19 / 20 queued.
- v3.63.0 (2026-11-29, main rig, SH4 Refined Session 23; seven sandbox workers (W3 HB363, W1 FT363, W5 WP363, W6 HW363, W4 WS363, W7 WA363 on W4; W2 ES363 no code) merged in that order by the merge agent, `staging/v363_feedback/merge363_tools/MERGE_NOTES.md`; merge out_m md5 9D04CDCF57F98AAE548B8A9B59A47FA2; **not yet installed or tested in game**): the user's QA of v3.62 (`staging/v363_feedback/USER_FEEDBACK_v362.md`), the log check (`LOGCHECK_v362.md`) and the aspect research's approved stages. **FT363** bodies no longer sink into the floor in No Bars cut-scenes (0x4229E5 / 0x424AF3: the camera's lens shift for rooms, props and shadows; hidden CutsceneShift), stage 1c the frustum as wide as the drawn view (hidden FrustumWide). **ES363** the escalator: the same cause. **HB363** Henry's Room 302 body no longer flickers while he walks (a 4-entry camera push ring). **WP363** Room 302's window: Stretch Panes (hidden WindowViewPan=Stretch, the new default). **HW363** Interface > HUD Width (4:3 / 16:9 / Full; the HUD hook now calls the game's HUD). **WS363** the Options / Load Game sides on both sides at every shape (MwBatchCentre), CutsceneSides Black. **WA363** Wide Art for the menus' pictures (`SH4Refined\widescreen\`; Wide Sides = Wide Art / Black; hidden WideArtClip / WideArtFolder). **MERGE** one MSG_V63 block (V62 + 192, END V63 + 112), one migration (v3.62's automatic Ambient: MenuSides -> WideArt, CutsceneSides -> Black, marker WideSidesV=363), the fade-in "same enemy" line's own LogQuota; v3.62's Options words kept (the Options Layout pass 2 stays queued). Codex: one batched inspection, REVISE with 1 finding (V363-001: a Wide Art texture leaked on a Direct3D device change; fixed and proofread). Real build out_v363 md5 E8370D133233950593D9004593FD592B (2,746,880 bytes) + the Wide Art pack (`widescreen\`: the Options backdrop); installed 2026-11-29 11:00 over v3.62.0 (install_v363.ps1; rollback `Mod Backups/winmm.dll.v3.62.0.before_v3.63.0`), tested in game.
- v3.63.1 (2026-11-29, main rig, SH4 Refined Session 23; two sandbox workers (W8 WF363, W9 PX363) merged by the session, `staging/v363_feedback/merge3631/`): **WF363** Wide Art now draws (v3.63.0 read the menu picture's SgTexHeader +0x0C, always 0, as its Direct3D part; the part is now found through its bank record as 0x42ABD0 / 0x42ACD0 do); **PX363** the light one-pixel line at the bottom of the title / Options / Button Config backdrop and the Load Game picture (batch flush 0x564210 samples texel row 448 of the 512 x 512 texture; the edge now half a texel in; hidden `[Window] PictureEdgeFix`); Codex: one inspection, V3631-001 fixed (the inset only with one batch slot in use); out_v3631 md5 2AD41962888DBD6E351916FA595E9CC1; installed 2026-11-29 over v3.63.0 (install_v3631.ps1; rollback `Mod Backups/winmm.dll.v3.63.0.before_v3.63.1`), tested in game.
- v3.63.2 (2026-11-29, main rig, SH4 Refined Session 23; one sandbox worker (W10 LW363), `staging/v363_feedback/w10_lockwalk/`): **Lock-On Walk smooth for Henry** (the frame-rate table already rewrites the ready-stance step 0x5C5BF4 for 60 / 120 / 180; Lock-On Walk scaled it a second time on the raised frames only, so Henry with Playable Eileen Off flipped 68..273 u/s at 120 Hz; now scaled only while it still reads the 30 Hz 9.1); Codex: one inspection, V3632-001 (logcheck judged attack-walk speeds that include the playback scale) fixed; out_v3632 md5 BC80E44F4F50F9CB9A058700C13020E9; installed 2026-11-29 over v3.63.1 (install_v3632.ps1; rollback `Mod Backups/winmm.dll.v3.63.1.before_v3.63.2`), tested in game.
- v3.63.3 (2026-11-30, main rig, SH4 Refined Session 23; three sandbox workers (W2 RD3633, W3 GF3633, W1 WP3633 + HW3633) merged by the session, `staging/v3633_feedback/merge3633/`): **WP3633** the window street turns k x 47.5 deg (0x54BDAA; 0.389 at 32:9) so it never shows more than 4:3 (hidden WindowViewReach); **HW3633** the HUD Width row hidden (HudWidth 4:3, a user's value reset once, marker HudWidthV=3633); **RD3633** the Room 302 radio's stream clock advances 30 / rate a tick (0x410937; hidden StreamClockRate); **GF3633** a tester's Water Prison crash (a Randomizer-rolled ghost arrived by the game's own arrival in a room without its files: 0x45D6F6): the arrival hook refuses any ghost without its files (hidden [Gameplay] GhostArriveFiles); **SI3633** Specials -> Special Items; the Wide Art save / item box pictures redrawn; Codex: one close inspection, V3633-001 fixed (a fault in the ghost files check fails closed); out_v3633 md5 0B9993E60EA069344B20CD6F16EBB2D2; installed 2026-11-30 over v3.63.2 (staging/v3633_feedback/install_v3633.ps1; rollback `Mod Backups/winmm.dll.v3.63.2.before_v3.63.3`, the two old pictures in `Mod Backups/widescreen.before_v3.63.3`), tested in game.
- v3.64.0 (2026-12-01, main rig, SH4 Refined Session 24; seven parts (HS364, WS364, DP364, OC364, CP364, SN364, OL364) merged in that order; **not yet installed or tested in game**): the v3.63.3 feedback round and the log check. **CP364** pinned ghost copies come back pinned after a Quick Save / Load and wait while all 64 enemy records are in use (hidden PinnedCopiesLoad); story ghosts' copies really randomized. **DP364** DoF Cut-scenes blurs no Options preview (hidden DofCutDemo). **HS364** no stock exe bytes in the source or the dll (length + MD5 checks; tools\stock_copy_scan.py). **OL364** Options reorganised (new page Gameplay > Powers > Spirit Key; World / Room 302 FOV on Controls; Camera Mode; Menu Sides; Show Body; Medallion on Items; Monitor Fifth) and the Curse Meter's line says Eileen. **WS364** the sliding Options pages clipped beside black sides too (hidden BlackSidesClip). **SN364** the Sniffer Dog at 60 / 120 / 180 (0x48DA6D / 0x48D3FA / 0x48D40A / 0x48EED3 / 0x4901B0 / 0x49241C; hidden DogRate), the dog watch, a dog follower's own yaw. **OC364** the Shoulder camera passes the Water Prison's invisible outer wall in 4:1F (hidden [Camera] OpenAir). **MERGE** one MSG_V64 block (no id used); no conflict in any three-way merge.
- v3.65.0 (2026-12-01; not yet installed or tested in game; fix rounds 1 to 3 built offline): the Randomizer round. **Item Types:** every pickup is drawn by its weight (34 entries, supplies and every weapon); Items is Off / Same World / All Worlds, Include Room, Reroll Off / By World / By Room, Roll Now, a fresh seed at every New Game, One Weapon Mode, and the weights in `[RandomizerItems]` / `[RandomizerEnemies]` / `[SupplyWeights]` with Roll Weights. **Enemy Types:** 21 weights (the six new types guarded: the story ghosts, Walter, the Wheelchair grey until checked). **Supply Weights:** 34 entries, weapons drop too; v3.64's drops are kept exactly at the defaults. **Unbreakable** (Gameplay > Combat) and **Discard Broken** (the game's "It's broken. Discard?" box). **Menus:** 38 Options pages (16 new), weight rows with one decimal and a hold repeat, action rows, grey reasons. **Fix round 1:** Andrew in room 0x28 by the game's own gate; Discard on toolbelt page 2; in All Weapons games the Subway row and Room 302's refills are never drawn; story ghosts never in rooms whose events show the real one, never two of a kind in a room, Jasper and Richard only after their deaths; a seed per save (`save\SH4Refined_seeds.dat`); the New Game seed before every early return. **Fix round 2:** the seed of each save is kept per save slot (the list's slot and bank, Quick Save's slot); Discard Broken on a stack of broken clubs takes one and the slot's count is redrawn at once.
- v3.66.0 (2026-12-02, main rig, SH4 Refined Session 24; round 2 of the v3.65 proposals, merged on v3.65.0, `staging/v365_next/merge366_tools/MERGE_NOTES.md`; **not yet installed or tested in game**). **Companions** companion Eileen can be pushed again at 60 / 120 / 180 fps (the shove threshold 0x448221 and the ramps x 30 / N; the gated push-apart carried over the frames; hidden CompanionShoveRate / CompanionPushCarry). **Cut-scenes** Cut-scene View Full Width; Room 302's window story looks without bars; the d_050 / d_055 peep lead-ins framed as cut-scenes; the memory flashes zoomed to the picture. **Water Prison, Quick Save, Bloom, Wide Art** the Water Prison peep keeps its round hole at wide shapes; Quick Save / Load no longer refused after a Yes / No message; Bloom no longer whitens bright skies; Wide Art reads DXT originals, see-through sides for cordmz / rinjin, pinned title / Options / Load arts, a hidden census dump. **Input and the Map** Button Config's changes work at once; the menu guard and repair (pad and keyboard); the Map's glyph prompts and the Scrap Book shortcut (Controls > Map Shortcut). **Files, log levels, About** the `SH4Refined\` folder (ini copied, logs / previews / mute marker moved, nothing deleted), `[Log] Level` 3 = decisions / 4 = samples, Gameplay > About with the QA testers, new-user defaults (Analog Movement On, Curse Meter On, EB Garamond).
- v3.67.0 (2026-12-02, main rig, SH4 Refined Session 25; one sandbox build on v3.66.0, `staging/v367_weapons/BUILD_NOTES.md` (research `staging/v367_weapons/RESEARCH.md`, step 1 + the Steel Pipe guard + the grey reasons); **not yet installed or tested in game**): the user's "weapons are locked in the randomizer and supply drops". **Weapons** Richard's Revolver, the Rusty Axe, the Pickaxe of Despair and the Chainsaw drop (Supply Weights) and lie at any item spot the randomizer fills (Item Types); the Spade drops where its model is loaded: an always-on hook of the game's pickup-message lookup ItemGetPickupScript (0x4F4790; 50 bytes checked by length + MD5, each of the five stock bank-1 scripts checked; fail closed) answers only the five ids its table lacks. **Steel Pipe** never dropped or placed before Room 302's bathroom pipe (story flag 0x5EB). **Grey reasons** "No pickup text for it yet." (Pistol, Torch), "Its model loads in few rooms.", "Its model isn't loaded here.", "Not before Room 302's pipe.", "Not found in this world.", "No pickup script for it." (MSG_V65 + 30 / 31, no new id block). One new exe site (0x4F4790, 6 bytes); exports unchanged.
- v3.68.0 (2026-12-02, main rig, SH4 Refined Session 25; build notes in `staging/v368/MERGE_NOTES_368.md`; **not yet installed or tested in game**): the user's "allow all percentages to scroll by 0.1" and "allow users to easily add their own content". **Weight steps** the 89 weight rows step 0.1 % a tap (10 bp of effective share on whole tenths, the row's reference shares an extra stop, also when a 1 % / 5 % hold step would cross them); the hold by time: 0.1 % steps to 2.4 s, 1 % to 3.6 s, then 5 % (0 -> 100 % in 3.94 s), at most 250 tenths a frame; the grow loop 1000; 1 % a pad press when 0x5542A0 is not stock (the mouse 0.1 %). Stereo Width, Shadow Darkness and Life Steal unchanged. No ini or display change (v3.67 reads every value). **Grey reasons** "No pickup message for it yet.", "Its model is in too few rooms.", "Not before the bathroom pipe." (plainer words). **Your own content** `SH4Refined\custom\` (loose files + packs, `load_order.txt`, `_` off, `pack.txt`) looked up before the stock Wide Art, `[Textures] Folder` and the fonts; Wide Art locked / fill / own centre (1x, 2x; the own centre also at 4:3 through the texture hooks, now also with `[Textures] Pack=0`), the stock sides under a picture replaced through `textures\` (sprites), the re-read at every Options exit, `[Custom] Enabled` (the Your Content row below) and hidden `Dump / MaxMB / StockSidesUnder / Folder`, the dump to `SH4Refined\custom_dump\`; the installer protects `custom\`, `custom_dump\`, `widescreen_dump\` (and, from the merge, `diag\`), makes `custom\`, ships `custom_example\`; no new exe byte. **Two Gameplay rows** Your Content (Off / On, `[Custom] Enabled`: every custom lookup off at once, the folder read again at the next frame) and Log Detail (Normal / Detailed / Every Step / Deep, `[Log] Level`, at once; `[Log] Keep` stays ini-only) after Blood Colour (Gameplay 11 rows; 38 pages, 291 rows; texts `MSG_V66 + 96 .. 105`); both keys in `kIniKeys`. No new exe site; exports unchanged.
- v4.9.0 (2027-01-02; new, not yet tested in game; the last tested version is v4.6.0): Separate downloads (Base, Tools, Playable Eileen, HD Textures) and an installer that puts in, updates and takes out each part by itself.
- v4.8.0 (2027-01-02; new, not yet tested in game; the last tested version is v4.6.0): The maps, the memos, the menu backgrounds and the item pictures in HD, painted anew; Low Mist stays on its own floor; Playable Eileen 1.67.0.
- v4.7.0 (2027-01-02; new, not yet tested in game; the last tested version is v4.6.0): Floors that stay with See Through Walls; bars for Darkness and the Lantern; the health bar in HD with charge effects.
- v4.6.0 (2027-01-01; tested in game 2027-01-01): Paint that stays where you paint it (SH4 Texture Studio 1.27.0).
- v4.5.0 (2027-01-01; tested in game): Paint on the building in the Forest; the curse ring after a switch to Eileen.
- v4.4.0 (2027-01-01; tested in game): Painted spots on loose things.
- v4.3.0 (2027-01-01; tested in game): The menus in seven languages.
- v4.2.0 (2027-01-01; tested in game): Cyrillic letters in the menus.
- v4.1.0 (2027-01-01; tested in game): Painted spots: paint on one single place of a wall.
- v4.0.0 (2027-01-01; tested in game): Playable Eileen is part of SH4 Refined.
- v3.123.0 (2026-12-31; tested in game): the installer has a window; the outfit row follows your companion; Low Mist ends softly over the dark.
- v3.122.0 (2026-12-31; tested in game): story ghosts for your own packs at any time, and Andrew as the tenth; shadows start as dark as in the game.
- v3.121.0 (2026-12-31; tested in game): the ghosts of Cynthia, Jasper and Richard for your own packs.
- v3.120.0 (2026-12-31; tested in game): ghosts of six victims for your own packs, shadows up to 150 %, a shadow for the submachine gun.
- v3.119.0 (2026-12-31; tested in game): sound that answers at once, Chances pages with Apply, a picture behind the Effects pages that stays visible.
- v3.118.0 (2026-12-30; tested in game): Paint this: from the editor in the game to SH4 Texture Studio.
- v3.117.0 (2026-12-30; tested in game): Several mods at once.
- v3.116.0 (2026-12-30; tested in game): A quick flick of a stick works at once.
- v3.115.0 (2026-12-30; tested in game): Four more kinds of enemies in the editor, Playable Eileen's settings without the floating menu.
- v3.114.0 (2026-12-30; tested in game): The editor inside the game finished, and a crash of the original game mended.
- v3.113.0 (2026-12-30; tested in game): New enemies and pickups in the editor inside the game.
- v3.112.0 (2026-12-30; tested in game): A row for the title menu, no hand in the peephole, Lantern Shadows.
- v3.111.0 (2026-12-30; tested in game): An editor inside the game.
- v3.110.0 (2026-12-29; tested in game): Packs may change enemies, pickups and doors.
- v3.109.0 (2026-12-29; tested in game): Low Mist and See Through Walls mended, Options tidied.
- v3.108.0 (2026-12-29; tested in game): the row Companion for Playable Eileen v1.55.0 or later.
- v3.107.0 (2026-12-29; tested in game): the randomizer's presets in the floating menu.
- v3.106.0 (2026-12-29; tested in game): new Chances pages with pictures and pie charts, Random Music repaired, Random Sounds.
- v3.105.0 (2026-12-29; tested in game): Eileen's own weapons in the item randomizer, and content packs can move things in the rooms.
- v3.104.0 (2026-12-29; tested in game): Play As: act as an enemy or another person from the floating menu.
- v3.103.0 (2026-12-28; tested in game): Items grouped by rarity, five presets of your own, Henry or Eileen on the title menu, and a still 4K picture behind the Options.
- v3.102.0 (2026-12-28; tested in game): All cheats work with Playable Eileen, the lantern lights dark walls without flickering shadows, Voice Volume rules cutscenes, and one installer for both mods.
- v3.101.1 (2026-12-28; tested in game): Cutscenes are never darker than Low, so they are no longer black with Darkness at Pitch Black.
- v3.101.0 (2026-12-28; tested in game): HD textures leave about 500 MB more memory free in Room 302 with dgVoodoo2 when `[Textures] Pool=1` is set, and pictures load smaller instead of risking a crash when memory runs short.
- v3.100.1 (2026-12-28; tested in game): Files the game keeps in memory are no longer damaged when it moves them (black spikes or bars on characters, broken bits of a room), and an enemy is no longer mistaken for Cynthia after the Subway World.
- v3.100.0 (2026-12-28; tested in game): Henry can reach for doors and things in Room 302 (new row Henry's Hand, off by default), and the depth of field has a Focus Radius choice.
- v3.99.0 (2026-12-28; tested in game): Lens Effects work with anti-aliasing, your shadow stays on floors the game marks as shade, the volume bars follow a held mouse button, and Load Game is silent until the room starts.
- v3.98.0 (2026-12-28; tested in game): with Playable Eileen v1.45.0 or newer, Eileen's reaching hand and her walk in Room 302 run in SH4 Refined and feel as before, with four new rows on the page Eileen's Body.
- v3.97.0 (2026-12-28; tested in game): with Playable Eileen v1.45.0 or newer, all her settings stand in SH4 Refined's own menus: the floating menu's Eileen tab, and Options > Gameplay > Player.
- v3.96.0 (2026-12-27; tested in game): Camera Feel in Eileen's first-person view of Room 302 is the same at every frame rate; without Playable Eileen, Henry steps in his ready stance at 60, 120 and 180 fps too when Lock-On Walk is Off, and a dodge goes to the side you push.
- v3.95.1 (2026-12-27; tested in game): repairs after the play of v3.94.0 and v3.95.0: the Lantern hangs before you, so that your face is lit, and its own shadows have slightly soft edges; your shadow no longer vanishes between two lamps; Low Mist leaves no black strips beside walls and stays on its floor; See Through Walls opens the living red walls of the Subway World too.
- v3.95.0 (2026-12-27; tested in game): SH4 Refined's own menu words can be translated: Interface > Menu Words offers English and every installed pack with a translation, beside any art pack; a list of every text for translators ships beside the custom content guide.
- v3.94.0 (2026-12-27; tested in game): Eileen's own body when you look down in Room 302 (needs a coming Playable Eileen; nothing changes with the versions out today), with its page Eileen's Body; Voice Volume also lowers the talks in the rooms, Eileen's lines on the way, the clean radio pieces, the cassette and the whispers.
- v3.93.1 (2026-12-27; tested in game): repairs after the first play of v3.93.0: you are no longer black beside your own Lantern, which is held further out; people and doors in cutscenes are lit; Low Mist is seen from below, lies on real floors only and hides the end of the water; the faint wall of See Through Walls appears with dgVoodoo2; Lens Strength reads Low, Medium, High.
- v3.93.0 (2026-12-27; tested in game): a Lens Effect, something on the glass in front of you: Rain (it was a Grain Type before), Frost that creeps in and draws back while you run, Breath that fogs a corner, or Cracks that grow as your health drops (Options > Effects > Film Grain, off by default).
- v3.91.3 (2026-12-27; tested in game): you are no longer black from behind in Pitch Black with the Lantern on, far things no longer stand out against the black sky, a wall that hides you stays there very faint, shadows change softly from one lamp to the next, and the Lantern can have a light of its own that walls stop (experimental, off by default: [ScreenEffects] LanternPass).
- v3.91.2 (2026-12-26; first played 2026-12-26): repairs after the play of v3.91.1 (`staging/v3912in/NOTES_*.md`). Low Mist, Rolling Fog, Rust Haze and Ground Fog ask a map of the room's floors where mist lies (`src/fogfloor_sim.h`, `src/fogfield_sim.h`) instead of one level plane under the player; in rooms under open sky, or open to nothing, our fogs also cover the clear colour and close at the far end (`kFogSky` in `src/fog_sim.h`); See Through Walls sorts the triangles of a room into whole objects (`src/walls_group.h`, `src/walls_show.h`) and hooks the two draw calls 0x4246A2 / 0x4247E6 instead of 0x42490E / 0x424915; the Lantern reaches 750 / 1300 units and burns in cutscenes; the floating menu opens over the game's text boxes.
- v3.91.1 (2026-12-26; first played 2026-12-26): repairs after the first play of v3.91.0 (`staging/v3911in/NOTES_3911.md`). See Through Walls asks our copy of the room's triangles what hides her (`src/walls_see.h`, `src/walls_world.inc`) instead of cutting along one endless plane; the Lantern, the Darkness and the ground fog wait while a room is read in; the fog sets its own SHADEMODE (the submachine gun's flash leaves flat shading); a sample for Bar Place.
- v3.91.0 (2026-12-26; first played 2026-12-26): the true Darkness for rooms and props (`[ScreenEffects] DarkLevel`), the floating menu with 13 tabs and 170 rows, 13 new cheats, HUD Look with Weapon and Item Cursor, Off listed first; Pitch Black, people, items and fog in the Darkness, the Lantern; Low Mist on stairs and See Through Walls repaired; SH4 Content Manager 0.8.3 (`staging/v391in/NOTES_*.md`).
- v3.90.0 (2026-12-26; tested in game 2026-12-26): repairs after the first test of v3.89.0, and small HUD wishes (`staging/v390in/NOTES_FOG.md`, `NOTES_BODY.md`, `NOTES_GUM.md`, `NOTES_HUD.md`, changelog `staging/v390in/CHANGELOG_390.md`). Low Mist without view-facing lines or a cloud pattern, clear above its layer; Ash with dark flakes. Invisible Body: the two bits of the model are taken at each actor's draw (0x52AEB5) and given back before the next step, the hidden body is still posed, and the game's companion weapon in the player's hand is hidden too. `[Fixes] GumHeadGuard` (hidden, 1): the poster lookup 0x49B70A and the position getter 0x45C3C0 are guarded, or left to Playable Eileen, decided at the first frame when she is loaded; the randomizer may then make Gum Heads. Charge Ring Off / Charging / On and Regen Effect Off / Healing / On (ini words unchanged), the floating menu always Flat, Red Remains themes nothing, the gauge as the Stock sample with Playable Eileen on.
- v3.89.0 (2026-12-25; tested in game 2026-12-26, as a part of v3.90.0): the fog made new, see-through walls (`staging/v388in/NOTES_FA.md`, `NOTES_FB.md`, `NOTES_W.md`, changelog `staging/v389in/CHANGELOG_389.md`). Fog is a kind now (`[ScreenEffects] FogType`: Mist, Low Mist, Rolling Fog, Smog, Ash, Rust Haze, Black Fog, Custom), Density a distance (`FogWeight`: 95 % hidden about 25, 10, 4.5 or 1.5 m past the player), Colour By Type or a tint (`FogTint`); a closing layer lets no lamp through; Ground Fog lies on the floor and thins nothing; the four special visions follow the Density. The old Fog and FogDensity become Custom and the nearest Density once (hidden `FogCeiling` for a light fog). `[Camera] SeeThrough` (Off, Small, Wide; Wide for everybody): the shoulder camera may stand behind an upright wall, which opens round the player; Item Shine, enemy health bars and Thermal Vision's footprints test their sight from the opening.
- v3.88.0 (2026-12-25; tested in game 2026-12-25): repairs and samples (`staging/v388in/NOTES_*.md`, changelog `staging/v388in/CHANGELOG_388.md`). The menu's journeys, gifts and Storage Chest also work while the item bar is hidden and say what they wait for; rooms Cynthia cannot enter and all journeys in the opening nightmare are grey; a changed row stays changed (the ini polls wait for the menu); new mouse rules (the wheel scrolls and turns only the round dials, a click goes on, only the left arrow goes back, pressing the wheel does nothing); six rows really change when the menu closes; the page Henry is called Player. Samples for Curse Meter, Health Bars, the Stock gauge and the subtitles, also in Options. The fog stands in full from the first picture after a pause, a scene, a door or a load. No first-person body in the opening nightmare. No key or default changed. Open there: Ground Fog High thinned the fog in the distance (v3.89.0 repairs it).
- v3.87.0 (2026-12-25; tested in game 2026-12-25): **the floating menu** (`staging/v386in/NOTES_M*.md`, changelog `staging/v386in/CHANGELOG_387_FINAL.md`). A window over the paused game with nine pages (Henry, Items, Enemies, Camera, Picture, HUD, Travel, Eileen, Settings), 123 rows, 92 items to take and 212 rooms to go to; opened by F8, Back held for half a second or Pause > Extra Menu > Floating Menu; for pad, keyboard and mouse. Behind it the game's own picture lives while the world stands (never run in the real game yet; hidden `[Menu] LivePicture=0` = a still picture). 23 new cheats (damage, speed, size and full health, endless items, magazines, enemies that stand still or do not notice you, Eileen), all at their normal values, off again at the next start unless Keep Cheats is on; five remembered places; camera dials over the whole range of the ini with the Options range marked; the look follows the HUD. The save file is copied as `save\sh4_backup_<date>_<time>.sav` before a journey, a story item, Full Health above 100, a change of Difficulty or of Eileen's values, once for each state of the save; no copy = the step is refused. Journeys warn of rooms the story is not ready for and of a world's last scene. New section `[Menu]`; no other key or default changed.
- v3.86.0 (2026-12-25; tested in game 2026-12-25, as part of v3.87.0): the HUD round (`staging/v386in/NOTES_*.md`, changelog `staging/v386in/CHANGELOG_386_FINAL.md`). **New pages Interface > HUD and HUD > Colours** (ten keys in the new section `[HUD]`; Health Bars and Curse Meter moved there): a health plus with a charge ring in four styles for Henry and for Eileen; Playable Eileen's HUD settings are taken over once, read-only (in a new install too); an existing install without them keeps Stock, a new one gets Glass in Pink; today's Playable Eileen keeps her own curse ring, belt colours and hand. Belt Colours By Type, Examine Icon Hand, Curse Meter With Curse. The belt, icons, counts, prompts, subtitles and curse rings take the special filters' colours in play. **Fog:** far lamps fade into it lamp by lamp and Scatter works (the hook of v3.84.0 never went in), stun shocks and Spirit Vision's portals fade with it. **Bloom** holds back on pale fog, the World colour included. **Thermal Vision** ignores Darkness. **Previews:** Environment and Fog are plain, the Fog rows show on the shipped picture (new file `SH4Refined_preview_stock.depth`), a pause under Live keeps the scene from before its fog with its depth, so Fog and Depth of Field can change on it, and F7 keeps the depth too. The words Rare and Legendary have their right colours; `SH4WM_Patches` holds 2048 ranges.
- v3.85.0 (2026-12-21; tested in game): the randomizer round (`staging/v385in/NOTES_*.md`, changelog `staging/v385in/CHANGELOG_385_FINAL.md`). **At the first start every number on the Chances pages is reset once to the new defaults, for every player (switches kept; the old ini is kept as `SH4Refined.ini.before_v3.85_reset`).** A per-item drop model (an item's chance = its class's chance x its part of the class; a moved or unobtainable item's chance goes to No Drop; one roll for the game and the graphs; drops for the same kill differ from v3.84), new default classes and shares (with no weapon owned, weapons about 5 % of the drops made, about one per 80 kills, fewer as you collect them), five rarity colours with a darker No Drop grey and a hint line, owned weapons dimmed on the graphs, ten presets (Vanilla, Generous, Casual, Classic, Scarce, Balanced, Hunted, Haunted, Brutal, Nightmare) and a twelve-line preset table, an old three-number `[DropTable]` row in a pack's `settings.ini` or an old preset text now reads Legendary and Mythic at that enemy's defaults.
- v3.84.1 (2026-12-20; tested in game): the fog reworked again (`staging/v3841in/NOTES_CORE.md`, changelog `staging/v3841in/CHANGELOG_3841_FINAL.md`). No cut-out round the player (she carries a light haze, at most about a quarter at normal camera distance and about half with far cameras; the fog follows her distance slowly, no pumping), Echo doubles, After Shock and Death Presence fade into the fog, weaker graphics cards get 24 slices, the fog thickens smoothly behind the player at every setting with no clear ring (Density = how quickly), the lamp glow near the player is no longer darkened, item sparkles and Refined's other scene effects fade into the fog, Scatter no longer bleaches lit fog to white, Complex Fog drifts in two layers. No ini key is added or changed and no value is rewritten; the same settings draw a different picture. The game's own candle and torch flares are not changed.
- v3.84.0 (2026-12-20; tested in game): the fog rework, built and tested offline only (`staging/v384/NOTES_MERGE.md`, changelog `staging/v384/CHANGELOG_384_FINAL.md`). Effects > Environment > Fog is one page (Fog, Density, Colour, Complex Fog, Scatter, Wisps, Ground Fog, In Cutscenes). The fog begins at the density's own distance and only the controlled character stays clear (a stencil mask); an open ceiling fogs like the far wall; Complex Fog adds density; Scatter Low / High light the fog from the game's light grid (new hook site 0x433F2E, `jmp 433C70` in the grid driver) and Scatter Off dims the game's lamp glow under the fog; near wisps; Ground Fog; fog in cut-scenes (default Off); the hidden key FogDebug. New ini keys FogWisps, FogGround (both Low) and FogCutscenes (Off); no existing value is rewritten. Second batch: the mouse holds a cycle arrow like a held pad direction (hidden `[Options] MouseHold`), Opacity's Right raises, HUD health bars keep their row, Mouse Camera (On) and Mouse Sensitivity (6), Seen in Visions (Shown), the randomizer menu (pie default, a second Fine Tune pie, Item Filter All / Can Drop / Can't Drop, bullets never grey, Sniffer / Tough Sniffer / Bottom) and the recalibrated rarity classes and drop chances (new keys MouseCamera, MouseSensitivity, ObscureReveal are added to an existing ini).
- v3.83.0 (2026-12-20; tested in game): built and tested offline only. Drop Rate scale x25/12 (No Drop 93.75 / 87.5 / 75 / 50 % at x0.25 / x0.5 / x1 / x2; Drop Rate gets x0.25 = `Very Rare`; a `[DropTable]` row still at the old default reads as the new default, hand-set rows stay exact) and a second, drops-only pie on Enemy Drops and Item Rarity; one hold-repeat rule for every value row (first repeat 0.4 s, top speed 25 % of the row a second) and the label click no longer hits the left arrow; Jasper's flame file F000F0BF is loaded with him so he can be made in any room; Gameplay > Enemies > Obscure Victims (`[Gameplay] ObscureVictims`, Off); Interface > Health Bars (Opacity `HealthBarOpacity`, Placement `HealthBarPlacement`; `EnemyHealthBars` words kept); Effects > Setup renamed Environment with the fog rows moved in from Depth of Field, Fog Style shown as Complex Fog (`FogStyle` words kept); the six special filters always at Ultra; Memo Sketch paper, fog and edges; Rust's bars stock. Layout gates: 257 rows, 184 keys.
- v3.82.1 (2026-12-19; tested in game): a crash fix: Jasper is made only in rooms where his flame textures are loaded (made elsewhere, for example in the Subway with Ghosts Appear Any Time, the game crashed as he faded in); anywhere else the enemy stays as placed, and enemy copies and following ghosts use the same test.
- v3.82.0 (2026-12-19; tested in game): Fine Tune. **Fine Tune** now has eight rows: Enemy (picks the enemy there and shows how many items you set by hand), Item Filter (All Items, Can Drop, Set by Hand) and Tuning (Copy, Paste Here, Paste to Family; big pastes ask twice). **Effects > Setup** shows the Effects preview background. **Otherworld Lens preview**: the lens sits on the ghost in the stock picture and she fades in and out as in play. No new ini key.
- v3.81.1 (2026-12-19; tested in game): two menu faults of v3.81.0: the Options text pool (256 texts) was full, so the Gameplay tab and several description lines showed the Monitor row's grey line (the pool holds 368 now and a text that cannot be placed shows empty); Fog and Fog Density showed empty values for Thick, Very High and Closest.
- v3.81.0 (2026-12-19; tested in game): Infrared Vision (the filter once called Infrared Film, now a special vision), the night visions' own glow, fog (Thick; Very High and Closest; Fog Style Simple or Complex; easier Scatter), Effects > Setup > Darkness, Gameplay > Combat > Difficulty (Easy, Normal, Hard, stored in your save), Chances (All Victims, Any Kill, Reset Item, Reset This Enemy asks twice, Fine Tune headers and outlines), hold to repeat on number rows, redesigned Rust, stronger Memo Sketch and Red Remains, a redone Otherworld Lens veil (ghosts unseen while far away), and Ghosts Appear > Any Time includes Andrew.
- v3.80.0 (2026-12-17; tested in game): the Gameplay menu around drops and rarities, a Toggle Vision key, four new filters, distance fog and a redone Otherworld Lens. **Gameplay** the Item Types, Enemy Types and Supply Weights pages are gone (Chances holds every drop and spawn setting; Medallion is on Combat, Supply Drops is Drop Rate on Enemy Drops, Ghosts Appear is on Enemy Spawns, One Weapon Mode and Weapon Limits are on Randomizer); five rarities (Common, Uncommon, Rare, Legendary, Mythic) plus the weapons band; Chances > Item Rarity; `[DropRarity] <Item>` (sparse), `[DropTable]` lines of three or five numbers, `[Randomizer] GraphRarity`; the preset overview table; the four built-in presets no longer carry the eight Randomizer switch keys (old preset and pack files that have them still load). **Effects** Spirit Key is Toggle Vision (`[Gameplay] SpiritKey` = Off / Night Vision / Night Vision Mono / Thermal / Spirit Vision; On reads as Spirit Vision) with the Effects > Setup folder; fourteen filters (new: Red Remains, Infrared Film, Otherworld Rust, Memo Sketch); `[ScreenEffects] Fog`, `FogDensity`, `FogColour`, `FogScatter`; the Otherworld Lens reacts to the nearest ghost's distance (`LensBase` and `LensOtherworld` retired, `LensAlways` play-only). Existing ini values never change.
- v3.77.1 (2026-12-16; tested in game): the two Roll Weights rows (Randomizer > Item Types, Enemy Types) are removed, and in the Wall Boss room the over-the-shoulder camera is no longer held by the pit's invisible block (hidden `[Camera] PitPass`, 1; 0 = as v3.77.0).
- v3.77.0 (2026-12-16; tested in game): Options: every page keeps its blue folders in one block, Effects Volume is now SFX Volume, Voice Volume repeats when held, Preview is Off (plain black) / On / Live and switches at once, the preview leave-fade also runs with a filter, 120 and 180 fps are offered by default (`HighFrameRates`), Old Film is calmer, Depth of Field gets the Wall Boss room's walls' depth on NVIDIA under dgVoodoo2 (`DofHoleFillUnprobed`), a Twin Victim diagnostic log line, and a progress bar in the installer.
- v3.76.0 (2026-12-12; tested in game): the folders of `SH4Refined\` are six items (settings, the Content Manager shortcut, `custom\`, `Tools\`, `data\`, `logs\`), see "Folders since v3.76.0".
- v3.70.0 (2026-12-03, Texture Poke receiver, tools handshake files, Ghosts Appear, Frame Pacing, pad watch off the game thread; tested in game):
  `[Textures] Poke` / `PokeDir` (Texture Studio's Live preview), `logs\refined_session.ini` and `logs\custom_report.txt` for the tools,
  Enemy Types > Story Ghosts > **Ghosts Appear** (`[Randomizer] StoryGhosts`), Display > **Frame Pacing** (`[Window] FramePacing`),
  `[Input] PadWatchThread` (the Room 302 freezes when a controller is plugged in or out), the pacing diagnostic fixed, and SH4 Texture Studio and
  SH4 Content Manager inside the package.
- v3.69.1 (crash fix): Pool=1 replacements kept through device resets after the game moved their files; weapon files read once a room; the stock
  picture read from `SH4Refined\preview\` first.
- v3.69.0 (2026-12-02, main rig, SH4 Refined Session 25; five parts (P1 presentation, P2 render + pacing, P3 ambient blend, P4 weapons, P5 data cheats) on v3.68.0, merged with the Options Layout session's v369 words, `staging/v369/MERGE_NOTES_369.md`; **not yet installed or tested in game**): the user's 2026-12-02 evening play test. **Subtitles** the first letter's outline (SubVerts reads the type-3 list in use). **Room 302** the hole scenes show no bars at No Bars / Full Width. **Movies** a new row Original / Zoom (default) / Full Width in the new folder Display > Wide Screen, with Cut-scene View and Menu Sides (page 38; ini `[Window] Movies`; one exe site 0x412E0F; the title movie stays 4:3). **fps tail table** the 180 fps rows 0x4E17EC / 0x4E5397 (3.4722e-05) and 0x4E743E (-0.0556) fixed. **Render order** the Ghost Teleport fade after Depth of Field, Echo after Death Presence / After Shock / Fade In, grain after the effects, Depth Fix leaves a see-through body out (hidden keys GhostTeleportFadeAfterDof / EchoDrawLate / NoiseLate). **Frame rate guard** a GPU shed ladder (Depth of Field levels, the Otherworld lens) before the rate drops, a hold while Spirit Vision's key runs and 3 s after a room change, the DoF probe reads 576 samples, a pacing diagnostic (`[Log] PaceDiag`). **Ambient streams** the jumping block pairs of ambient props are held at t = 0 (`[Window] AmbientStreamBlend`). **Weapon Limits** Safe / Off on Item Types and Supply Weights (`[Randomizer] WeaponLimits`). **Your cheats** `custom\cheats\cheats.ini` (kinds value / freeze at .data / .bss addresses or checked pointer chains; patch refused until v3.70) and the Gameplay > Your Content folder (page 39) with the Your Content switch and the new Your Cheats row (`[Custom] Cheats`, default Off, grey while Your Content is Off). LP_MAX 38 -> 40; page-title ids MSG_V66 + 124 / 125; no other new text block.
- v3.52.0 (2026-11-26, main rig, SH4 Refined Session 22; seven sandbox workers (W4 SH352, W7 EP352, W2 HB352, W5 TP352, W6 QL352, W3 FX352, W1 SND352) merged in that order by the merge agent, `staging/v352_feedback/merge352_tools/MERGE_NOTES.md`; md5 9AC9B22AB768C125565D24FB5D985018 (out_v352; merge D270E181, then Codex fix SND352-001; Codex APPROVED on inspection 2); **installed 2026-11-26 12:20**; **user QA 2026-11-26: items 1-5, 8-10 pass** (6 the Otherworld Lens not noticed though the log shows it drawn at 70 %; 7 the turnstile floor shadows are baked into the textures, not a real-time shadow); rollback the author's backup archive): the user's v3.51 QA (`staging/v352_feedback/USER_FEEDBACK_v351.md`). **SH352 Shadows** (D5, D8): the Darkness row runs 25 -> 100 % (Left lighter), the ini unchanged; 4:1F and cut-scene 0x43 have no real-time shadow in the game (0x55F660 sets the darkness to 0); a reason logged for every composite that is not soft. **EP352 Enemy Pursuit** (QA 2): Forgetful's victims' ghosts give up at 1200 u for 3 s, after 8 s, or 3 s out of sight; after the rest a ghost stays calm until it senses you again (Normal 2000 u, Forgetful 1200 u); dives into a wall set back, ghosts never handed to the game by the quick guard. **HB352 Enemy Health Bars** (D1, D2): only for enemies the game draws in this room; a boss's bar at any distance, at the top edge for a tall body. **TP352 Ghost Teleport** (D4): every landing proven by her body and the floor map; freed from a wall after a warp. **QL352 Quick Load from the pause** (Q2): a fade to black inside the pause, the music paused until the loaded room runs (hidden `[ExtraMenu] QuickLoadInPause`). **FX352 Screen Effects** (D3, D6, D7): Depth of Field with a close third-person camera (only Room 302's first-person view and the views of another place skip it); Bloom Off / Low / Medium / High / Ultra, migrated once; the Otherworld Lens at 70 % (hidden `LensBase`). **SND352 Sound** (Q1): Option 1 > Sound Mono / Stereo / Headphones / Surround (`[Sound] Mode`), the Sound page (Stereo Width, Room Reverb, Night Mode), a smooth pan law, the Mono fold, the Options "No" discard fixed; eleven exe sites in four groups. **Merge rule:** the Sound mode keeper waits while Quick Load from the pause holds the sound, and the music comes back through the game's own path (Night Mode and Mono still apply). Text ids: the MSG_V52 block (V52 29907, MSG_END 29971; SND352 V52 + 0 .. 18, the rest unused); exports unchanged (199).
- v3.51.0 (2026-11-25, main rig, SH4 Refined Session 22; five sandbox workers (W5 MU351, W4 SN351, W1 TP351, W2 EP351, W3 PT351) merged in that order by the merge agent, `staging/v351_feedback/merge351_tools/MERGE_NOTES.md`; md5 F4D0E4860A15A08170F34AE5F6233BB2 (out_v351; merge 850861C1, then Codex fixes TP351-001 / PT351-001 / PT351-002); **installed 2026-11-26 00:31**; **user QA 2026-11-26: items 1-5 pass** (Forgetful victims still hard to shake: v3.52); rollback the author's backup archive): the user's v3.50 QA (`staging/v351_feedback/USER_FEEDBACK_v350.md`). **W5 MU351, the level music in the load list** (QA item 11): the Extra Menu's Storage Chest / Save Game / Load Game no longer bring the level music back (v3.32 - v3.50 called the game's "resume sound" and then its "overlay" pause: full volume for a moment, then 20 %); the pause's own silence goes on (hidden `[ExtraMenu] PauseSound`; `test/pausesound_test.c` 132 checks). **W4 SN351, the first Sniffers** (QA item 4): Subway room 2:2's three event dogs (and their copies) were no source placement; they roll once story flag 130 is set (238 sources, was 235), else stay as placed; a roll of the placement's own type rolls once more (hidden `[Randomizer] MonsterRollAgain`); the native test replays the user's 23 logged rolls exactly (`test/rzmon_sim_test.c` 1 130). **W1 TP351, Ghost Teleport and collision** (QA item 2): never behind an enemy on the other side of collision (a wall, a prop, a turnstile, a ghost in its wall): the next enemy in the cone in the open, else the warp ahead (hidden `GhostTeleportBehindCollision`; `test/gt_sim_test.c` 226). **W2 EP351, Enemy Pursuit inside the room** (QA item 9 failed: v3.50 acted only at doors): chasing monsters give up after 10 / 4 s out of their senses and go back to their own routine by the game's own AI states; victims' ghosts give up when far (2500 / 1500 for 12 / 6 s) or after a 25 / 12 s chase without touching you, then rest 8 / 15 s; one that gave up does not follow through the next door (hidden `PursuitInRoom`; `test/pursuit_room_test.c`). **W3 PT351, the tar portal** (QA item 7): Fade + Portal's portal is the game's own wall portal look (its draws 0x4868B0 / 0x486E80 from Refined's blocks after the game's pass 2, phase 0's step list entry 0x62BC98) with the ghost's own strands; the arriving ghost is held 2.5 s (40 % speed, no grab; hidden `FadeInPortalDraw` / `FadeInHold`; `test/fadein_sim_test.c` 314). **Merge:** a ghost in the tar portal's hold is not judged by Enemy Pursuit (its timers start when the hold ends; it never sets the state of, withdraws the requests of or moves a held ghost; `test/pursuit_room_test.c` TestPortalHold). Text ids: MSG_V51 = MSG_V50 + 64, MSG_END = MSG_V51 + 32 (none used). New exe site: none in code; one data site 0x62BC98 (4 bytes, byte-checked, put back on a failed write; data, so not in SH4WM_Patches, as EntityGate's 0x62BC94 / 0x62BCB0). Exports unchanged (199). No save format change. Tests: 45 native tests, logcheck_test, fontlib_test, check_exports pass; run_tests.py: the known 17 FAIL lines only.
- v3.50.0 (2026-11-25, main rig, SH4 Refined Session 22; six sandbox workers (W2 RM350, W3 RL350, W6 R302, W1 TP350, W5 EF350, W4 FI350) merged in that order by the merge agent, `staging/v350_feedback/merge350_tools/MERGE_NOTES.md`; md5 B3185A0C0E6BB5AB22C56FD2BC535400 (out_v350; merge E9AA41AB, then Codex fixes TP350-001 / FI350-001); **installed 2026-11-25 18:28; user QA 2026-11-25: items 1-8 and 10 pass, 9 Enemy Pursuit fails (acts only at doors; fixed in v3.51)**): the user's v3.49 QA (`staging/v350_feedback/USER_FEEDBACK_v349.md`). **W2 RM350, Randomizer Monsters** (QA items 4 / 5, "Monster randomizer does not work"; queue "monsters from all worlds"): a game played from saves holds the game's own enemy record of every room the save visited, and v3.49's RZ349-SAVE-001 rule kept every placement with a record SH4 Refined had not written as placed, also a record of the stock monster (the user's log: 7 room loads, 1 of 15 placements changed); now the game's own record of the stock monster in its room is adopted (rolled like a fresh placement, deleted when the roll gives another type, Refined's from then on), records of another type Refined did not write keep RZ349-SAVE-001's protection; new value **All Worlds**; the room line counts the adopted records and why each placement kept its stock type (`test/rzmon_sim_test.c` 1 100 checks). **W3 RL350, Randomizer looks** (QA item 6 "change per room, remove the unlock limiter", item 7): **Eileen Outfit** draws among every companion outfit (no Nurse unlock) and, with Change Each Visit On, again at every room load of her world (at most two rooms in a row alike; the final fight keeps its outfit), through the outfit engine's room-load path; **Ghosts Spots** now shows: v3.49 could swap two victims, moved most 400-600 units, and the game restored a victim from its own record half the time (EnemyGhostReconcile 0x482590); now 800 + away when the room allows, never at another ghost's place, and a standing record of the victim in the room moves with it (pinned / down ones stay) (`test/rzlooks_sim_test.c` 11 101). **W6 R302, Room 302 for Henry and Eileen** (QA item 9): Options > Option 4 > Room 302 (Look Down, Look Up, Look Feel, Walk Speed), taken over from Playable Eileen's Room 302 (its look limits, exact pitch clamp and look easing: sites 0x52DF74 / 0x52DCC6 / 0x52DD14; its walk speed through Movement Speed's own Room 302 operands); inert (rows grey) while Playable Eileen has no SH4PE_Room302Yield export (v1.24.4; PE v1.25.0 accepted `staging/v350_feedback/w6_room302/R302_CONTRACT.md`); new export SH4R_Room302 (@200); seeded from SH4PlayableEileen.ini [Room302] (`test/r302_sim_test.c` 137). **W1 TP350, Ghost Teleport through walls** (QA item 2, A1-A3): the warp ahead looks along her facing and +-10 / +-20 degrees, every 40 u, past the first thing she could not walk straight to, for the nearest standable spot whose floor a route of the room reaches (a flood of the room's floor by the player's own walking rules from its doors and her standing places, built once a room visit: Subway room 2:9's whole map is 2648 cells, 3.8 ms natively); behind the enemy she faces only (inside +-35 degrees), from twice as far (5000 u); the fade-out owns the Action button (v3.49's log: 7 warps called off by an examine); a quota per refusal kind, one line per room visit (`test/gt_sim_test.c` 202). **W5 EF350, Enemies** (C1, C4, C5): Enemies Follow "Victims Only" renamed Victims; Enemy Pursuit Relentless / Normal (default) / Forgetful (enemies lose track of you: out of their senses 10 / 4 s when you leave, downed when you leave, 2 / 1 doors without catching up); followers survive saves and loads (side file save\SH4Refined_follow.dat keyed by the save's enemy block; hooks 0x4FC1A4 / 0x4FC6ED, `[Gameplay] FollowSaveFile`); a load no longer reports a follower that came in after the save as "lost between the rooms" (`test/pursuit_sim_test.c` 88). **W4 FI350, Fade In** (C2, C3): a new Enemies row, `[Gameplay] FadeIn` Off / Fade / Fade + Portal (default): every enemy actor is remembered at its first visible draw of a room visit and one that may fade is drawn by the game's own see-through enemy draw 0x45C880 instead of ModelDraw over 0.8 s (the existing 0x52AEB5 / 0x52AF95 hooks, through a wrapper `ThermDrawFi`; the shadow joins at half in; the arriving victim's placeholder -> ghost take-over keeps the fade); Fade + Portal draws a procedural crimson vortex for each ghost that arrives after the room's first 1.5 s, in the scene pass with the exact depth; never bosses, Wall Men, mm, Wheelchairs, the Patient, Walter, event spawns, dead bodies, cut-scenes or a ghost from the game's own portal (`test/fadein_sim_test.c` 243). The Enemies page: Enemy Copies, Enemies Follow, Enemy Pursuit, Enemy Health Bars, Supply Drops, Revive Enemies, Fade In, Back (8 rows); Option 4 gets the Room 302 folder row (10 rows). Text ids: MSG_V50 = MSG_RZ1 + 32, MSG_END = MSG_V50 + 64 (FI350 V50 + 8 .. 15, EF350 V50 + 16 .. 23, R302 V50 + 32 .. 61; RM350 RZ1 + 5 / + 6). New exe sites: 0x4FC1A4, 0x4FC6ED (5 bytes each, byte-checked, in SH4WM_Patches, on no Playable Eileen hook or cheat table span); R302's three only when Playable Eileen yields. New export SH4R_Room302 (ordinal 200, DATA; 199 exports). No save format change. Tests: 43 native tests, logcheck_test, fontlib_test, check_exports pass; run_tests.py: the known 17 FAIL lines only.
- v3.49.0 (2026-11-25, main rig, SH4 Refined Session 22; seven sandbox workers (W2 GT349, W6 SH349, W1 SB349, W7 LK349, W5 EF349, W3 RZ349, W4 RZ349L) merged in that order by the merge agent, `staging/v349_feedback/merge349_tools/MERGE_NOTES.md`; Codex: 2 inspections (GT349-001 a warp out of an unfired trigger zone, RZ349-SAVE-001 the save filter's provenance; both fixed, the second fix not re-inspected); installed 2026-11-25 13:53, md5 5D6E6A53780FB0C595A4EAF0EB476883; user QA 2026-11-25: 1-3, 8-10 pass; Monsters / saves / Ghosts fixed in v3.50): the user's v3.48 QA (7 / 7 passed, one crash; `staging/v349_feedback/USER_FEEDBACK_v348.md`) and the queued items. **The v3.48 crash** (C0000005 at 0x43E775 in Subway room 2:3, `staging/v349_feedback/w2_teleport/CRASH_ANALYSIS.md`): a Ghost Teleport in room 2:2 jumped over the stock cut-scene trigger of event 00A ("Creatures I", story flag 0x130), so Cynthia's companion task survived and the washroom door recreated it in room 2:3, which does not hold her files, and her first animation tick read a NULL clip (Refined's cause; Playable Eileen not involved). **W2 GT349, Ghost Teleport** ("keep holding the combo to teleport continuously", "no 3 second cooldown"): held Run + Action warps again as soon as she has faded in; the hidden cooldown defaults to 0 (an old explicit value still applies); a warp's path may not cross or end in a walk-in event zone the game would still fire (the room's event list 0x13D8200, box / cylinder / sphere), and no warp (or the fade is called off) while a door is in use, a room change is pending, a script holds the player, an interaction event runs or the screen fades; logcheck reads the live chord lines again (`test/gt_sim_test.c` 152 checks). **W6 SH349, soft shadows for the whole game** (addition E2): every real-time shadow (every caster's stencil volume) meets in the one mask Soft and Darkness change since v3.40 / v3.42, so all were covered; the Tremers' wall shadow, a subtractive ribbon outside the mask, now gets the Darkness (hook 0x45F4CA, `[Shadows] TremerShadows` 1); baked shadows stay as painted; the ini texts say "every real-time shadow" (`test/shadows_sim_test.c` 438 140 checks, new `test/shribbon_test.c` 225). **W1 SB349, the save list** (QA item 2): the Load / Save list's cursor bar is the game's blue menu bar (the colour instructions of 56FDA0 at 0x56FDCF rewritten into 56FCC0 style 0's, 11 bytes, byte-checked; `[SaveBanks] ListBar` Blue / Yellow), and the pointer no longer vanishes on the Bank row (Save Banks now calls InputMouseCursorUnhide 0x405890 on the frames it skips the list's input 0x570F30; no patch site) (`test/savebanks_sim_test.c` 94). **W7 LK349, Room 302's right stick** (addition E3): `[Input] OmniLook` Room302 (default) / All / Off writes the analog right stick into gPad.stick[1] after its own self-check (the 0x5543C0 hook; no new site), so the game's on / off look and its reversal latch (the "sticky" look, worse as vanilla Henry under Playable Eileen v1.24.2) no longer reach Room 302's view; with X turns a forward walk no longer silences the right stick's turn; Playable Eileen's part (its v1.24.3 PadAxis gate) is written down for its session (`test/omni_sim_test.c` 245). **W5 EF349, Enemies Follow Victims Only** (addition E1): values 0 Off / 1 Monsters / 2 Victims Only / 3 Monsters + Victims (in memory; the ini keeps the names, old inis read unchanged); only the ghosts' path follows, monsters' pursuits end and monsters left elsewhere go home at the next room load (`test/enemies_sim_test.c` 287). **W3 RZ349, Randomizer Monsters** (spec C): `[Randomizer] Monsters` Off / This Room / This World (default): each source placement (235 of 783: Whitestool, Hummer, Gum Head (with Playable Eileen's crash guard), Twin Victim, Tremer, Sniffer Dog) rolls its own type at the room load through the same patch-and-restore stack (type / mode / y words), This World loading the files; never story / boss / event monsters or ghosts; saves never hold a randomized monster (the save filter re-aims `call 42BBB0` at 0x465468); off while the cheat table's 7700 is on (`src/rzmon.inc`, `src/rzmon_sim.h`, `test/rzmon_sim_test.c` 938, `tools/rzmon_scan.py`). **W4 RZ349L, Randomizer Eileen Outfit and Ghosts** (spec D): `[Randomizer] EileenOutfit` Off / Random (companion Eileen among the save's unlocked outfits, per world visit, through the outfit engine; with Playable Eileen the companion only) and `Ghosts` Off / Spots (victim ghosts at another valid spot of their room: their position words patched and restored at the same stack level, after the Monsters); no exe code patched (`src/rzlooks.inc`, `src/rzlooks_sim.h`, `test/rzlooks_sim_test.c` 6 661, `tools/rzl_scan.py`). The Randomizer page: Items, Keep Specials, Room 302, Change Each Visit, Monsters, Eileen Outfit, Ghosts, Seed, New Seed, Back (10 of 11 rows). Text ids: MSG_RZ1 = MSG_RZ0 + 32, MSG_END = MSG_RZ1 + 32 (RZ349: RZ0 + 28 .. 29 and RZ1 + 0 .. 4; RZ349L: RZ1 + 16 .. 23). New exe sites: 0x56FDCF (11 bytes), 0x45F4CA (5), 0x465468 (5), all byte-checked, in SH4WM_Patches, none on a Playable Eileen hook or a cheat table span. No new export (198; 199 = SH4R_StickAmount as v3.48.0), no save format change. Tests: 40 native tests, logcheck_test, fontlib_test, check_exports pass; run_tests.py: the known 17 FAIL lines only.
- v3.48.0 (2026-11-25, main rig, SH4 Refined Session 22; three sandbox workers (W1 OM348, W2 SB348, W3 RZ348) merged by the merge agent, w2 and w3 in two rounds (round 2: the user's changes after the first merge, `staging/v348_feedback/merge348_tools/MERGE_NOTES.md`); Codex: 2 inspections, 3 findings fixed (RZ-001 taken slots, RZ-002 the patch stack with `__finally`, RZ-003 the visit counter), the second APPROVED; installed 2026-11-25 07:32, md5 8CF8CD92BB2BE0EA147BE43530907E20; tested in game): the user's v3.47 QA (7 / 7 passed; `staging/v348_feedback/USER_FEEDBACK_v347.md`) and the first queued item. **W1 OM348, Omni-Directional Movement** ("Rename Stick Movement to Omni-Directional Movement. Parameters should be Off/On. On = Analog ... So remove Direction please."): the Option 2 row "Stick Movement" is "Omni-Directional Movement", Off / On; On = v3.47's Analog in every respect (the 0x5543C0 hook, the self-check, the dead zone, `SH4R_StickAmount` 0.6..1, Room 302 / Playable Eileen's rules); Direction removed. `[Input] OmniMove` reads Off / On, 0 / 1 (any case, spaces around it); v3.46 / v3.47's Direction / Analog / 2 read as On and the first start that finds one writes it back once as On (`omni: [Input] OmniMove=... (v3.46 / v3.47) is On now ...`); anything else = Off, logged once. The label measured with the game's font metrics: 286 canvas px (font 0), inside the value arrow at x 344; logs and logcheck say "omni-directional movement" and still read v3.46 / v3.47 logs (`test/omni_sim_test.c` 180 checks; plan `staging/v348_feedback/w1_omni/PLAN.md`). **W2 SB348, the Bank row's batch scroll and mouse hold** ("batch scroll by 10 using Q/E ... RB/LB ...", "holding down the blue arrows with our mouse"; round 2: "I mistakenly said L1/L2 for PlayStation when I meant L1/R1"): on the highlighted Bank row Left / Right and the D-pad step 1 bank, Q / E and the shoulders (buttons 4 / 5: LB / RB, L1 / R1, L / R) 10 banks, clamped at the first / last bank; the triggers do nothing there (round 1's trigger reading, buttons 6 / 7 and the Z axis, removed: no device call left in Save Banks); keys, buttons and the left mouse button held on a blue arrow repeat with the row's accelerating repeat (`kSbRep`); on a slot Q / E / L1 / R1 stay 1 bank; no XInput, no new ini key, no exe patch; the per-step `save banks: bank N` line is verbose and quota-limited in the lists (Option 6's row keeps it) and one normal line per settled change (`bank 3 -> 27 ...`), logcheck's bank summary counts both (`test/savebanks_sim_test.c` 77 checks; plan `staging/v348_feedback/w2_banks/PLAN.md`). **W3 RZ348, the Randomizer, first part** (queue item 1, `staging/research_randomizer/REPORT.md`): a "Randomizer" folder on Option 5 under Special (page LP_RANDO 14) with Seed, New Seed, Items Off / Shuffle / Random, Keep Specials, Room 302, Change Each Visit (`[Randomizer]`, defaults Random / Off / In / PerVisit On / Seed 0 = rolled once at the first start and written, the user's answers); the 137 plain item pickups and (round 2: "allow weapons to be randomized too") Henry's 27 lone weapon pickups are randomized at each room load through the wrapped scene-script runner (EnmWrap, the call 52CA00 at 0x4F0AF8): patch-and-restore of their item words and (weapon spots) pickup-record words, so the model, the prompt and the gift follow the new item (round 2: "it should look like the item we are picking up"); Random never draws an owned weapon or one weapon twice in a room; with Change Each Visit (round 2: "a room should give different items on every visit") Random rerolls a room's untaken spots at every room visit and Shuffle at every world visit (an in-memory visit counter), else deterministic from (seed, stage, room, taken bit); nothing saved, no exe code patched (`src/rando_sim.h`, `src/randomizer.inc`, `test/rando_sim_test.c` 339 382 checks, `tools/rz_scan.py`; plan `staging/v348_feedback/w3_rando/PLAN.md`). Text ids: MSG_RZ0 = MSG_SB0 + 16, MSG_END = MSG_RZ0 + 32 (28 of 32 used); MSG_OM0 9 of 16. No new export (199 = SH4R_StickAmount as v3.47.0), no new exe patch site, no save format change. Tests: 37 native tests, logcheck_test, fontlib_test, check_exports pass.
- v3.47.0 (2026-11-24, main rig, SH4 Refined Session 22; five sandbox workers (W5 PX347, W2 DF347, W3 SB347, W1 CT347, W4 RG347) merged by the merge agent, `staging/v347_feedback/merge347_tools/MERGE_NOTES.md`; Codex: 3 inspections, 2 findings fixed, the third APPROVED; installed 2026-11-24, md5 1B913F7C4F2C6FB981EB5168224365C7, tested in game): the user's v3.46 QA (`staging/v347_feedback/USER_FEEDBACK_v346.md`). **W5 PX347, the pixel checks** (the v3.46 log: every check failed once the read back worked under dgVoodoo2): the check was wrong, not the shaders: the test draw samples half a texel left of the texel centres on that backend (KB 194's half-pixel rule), and v3.44's 2-texel cells mixed each cell with its neighbour (every logged value = the shader's sim on that mix, within 1 level / 0.002 alpha). The checks now use 4 cells of 8 x 4 texels read at their centres, read the source back too (a Clear that did not land is named, the shader judged on what it held) and log the measured offset (`pixel check alignment (...)`); no look change (`test/px_model.h`; plan `staging/v347_feedback/w5_pxcheck/PLAN.md`). **W2 DF347, the depth of field eases in** ("the DoF should be eased into, but currently has a hard starting point"): every blur level is reached through four thin depth slices a quarter level apart (centred on v3.46's steps); the composite blends the next blur level over the one below at 25 / 50 / 75 % (bloom's proven up-step shader); far and near are drawn one after the other; the pause's depth map is strength-free, so the page's preview follows any strength. Draws a frame: Low 19 / Medium 27 / High 43 (were 6 / 8 / 12; about +0.05 to +0.15 ms). The log's first-frame line says "eased in"; logcheck reports it (plan `staging/v347_feedback/w2_dof/PLAN.md`). **W3 SB347, the Bank row** in the Menu Font: the label is drawn as `\hBank N` (the list's own escape for Latin glyphs; v3.8 .. v3.46 drew plain ASCII = the game's special monospace glyphs, which the HD font page cannot redraw); "Q/E L1/R1:" removed; the row centred over the list (bar 192..320, arrows 158..178 / 334..354); the mouse's hover box covers bar + arrows (v3.46: the bar alone, so moving onto an arrow dropped the row and the click then confirmed the list's slot); left arrow = previous bank, right arrow / bar = next, through the Q / E path and sounds; a click on the row while the list has the cursor selects the row instead of confirming a slot (`src/savebanks_sim.h`, `test/savebanks_sim_test.c`; one more byte-checked call, 0x5587F0 the text width; plan `staging/v347_feedback/w3_banks/PLAN.md`). **W1 CT347, Stick Movement on Option 2 (Control)** ("Move this to Option 2 (Control)", "I'd like Analog to work with Playable Eileen too!"): above Exit (row 7 of 8; a copy of Option 2's table, with Refined's Vibration levels when they are in; the stock 32-pixel rows), the Player page without it; Exit's change dialog / "No" / the yellow row / the live ini as before (PadChanged now asks OmChanged). New export **SH4R_StickAmount** (@199) = this frame's Analog push for Playable Eileen (0 Off / cannot act, 1 full, 0.6..1 Analog); Refined reads PE's proposed `SH4PE_StickAmountOn` for the row's line ("Eileen keeps her own speed" until then); contract for PE's session: `staging/v347_feedback/w1_control/CONTRACT_analog_pe.md`. GetDeviceState failures while the game window is not in front (the user's three anomalies when the taskbar came over the game, hr 8007001E) are one verbose focus-loss line per episode; failures with the game in front stay an anomaly (plan `staging/v347_feedback/w1_control/PLAN.md`). **W4 RG347, Refined's own Regeneration** (queue item 6 and the contract with Playable Eileen v1.23.2, `SH4PlayableEileen/staging/s59_regen/REGEN_CONTRACT.md`): Option 5 > Player > Regeneration Off / x1 / x1.25 / x2 (`[Gameplay] Regen`, hidden `RegenDelay`; seeded once from SH4PlayableEileen.ini), PE's rates and rules, its own aura check (0x10A3320 / 0x10A2EE0), dt = 1 / the tick rate; Refined heals Henry and Eileen with PE's own off (`SH4PE_RegenActive() == 0`), the row grey Off while PE's own is on, v3.46's front end with an older PE; the row is always on the Player page now (with Stick Movement gone: 10 rows with or without Playable Eileen). No exe patch: the 0x4EF982 tick and PlayerHealAmount 0x52D1D0 (byte-checked); Life Steal: 0x52D1D0 directly unless PE's guard acts (`test/regen_sim_test.c`; plan `staging/v347_feedback/w4_regen/PLAN.md`). Text ids: the v3.47 chain MSG_OM0 = MSG_FN0 + 16 (11 of 16), MSG_RG0 = MSG_OM0 + 16 (6 of 16), MSG_SB0 = MSG_RG0 + 16 (reserved, unused), MSG_END = MSG_SB0 + 16. No new exe patch site, no save format change. Tests: 36 native tests, logcheck_test, fontlib_test, check_exports (199 = SH4R_StickAmount) pass.
- v3.46.0 (2026-11-24, main rig, SH4 Refined Session 22; built in a sandbox by worker W1 OM346; Codex: 6 inspections, 5 findings fixed, the sixth APPROVED; installed 2026-11-24, md5 1614EA6916F02D552F7A20F67D637629, tested in game): **Stick Movement** (the user's queue item 2: 360-degree movement; the user's answers of 2026-11-24): Option 5 > Player > Stick Movement Off / Direction / Analog below Movement Speed (`[Input] OmniMove`, default Off, live; hidden `OmniDeadZone=0.30`). One hook at 0x5543C0 (InputPollPad's call of InputNormalizeSticks 0x553D20) writes the real left-stick vector into gPad.stick[0].x / y (0x1236C44 / 0x1236C48) in gameplay only, |v| <= 1; strength / angle (the menus' direction bits) are never touched. Raw axes: GetDeviceState on the game's joystick or the AxisEvent call sites 0x407B15 / 0x407B28 (captured, then on to whatever 0x406F50 holds: Playable Eileen's PadAxis), picked and watched by a self-check against the game's own direction bits. The three sites are one byte-checked set with rollback (SH4WM_Patches), free of cheat-table spans (ct_conflicts --span) and Playable Eileen's 271 parsed patch ranges. Texts: a new MSG_OM0 block (11 of 16 ids). Logs: install, mode changes, bindings, `omni: self-check ...`, rate-limited anomalies; logcheck's "stick movement" line. Tests: `test/omni_sim_test.c`. Plan: `staging/v346_feedback/w1_omni/PLAN.md`.
- v3.45.0 (2026-11-24, main rig, SH4 Refined Session 21; md5 19D10073; installed 2026-11-24 with `staging/v345_feedback/install_v345.ps1`, the game closed; not yet tested): the first items of the user's queue (`staging/QUEUE.md` 5, 7, 8, 9); two Opus workers, merged by the host. **Texts:** Movement Speed's description says "the player" (Henry or Eileen). **Depth of field strength** Low (new, gentler: half-size blur only, from 2.2x the player's depth) / Medium (= v3.44's Low) / High; the user's v3.44 Low migrates to Medium once (marker `[ScreenEffects] DofStrengthV=345`; a failed ini write never changes the meaning of what is on disk). **GPU read back** (the pixel checks, the depth probe) through a lockable render target first (v3.43's pause-picture route that worked under dgVoodoo2 Direct3D 11), then the image surface; one log line names the working path, or turns the checks off ("not probed: no read back" once per room); a transient failure retries the room's probe (3 tries). **Log:** the items settings line only when a value changes. Three Codex inspections, 6 findings fixed (`PLAN-REVIEW-LOG.md`). Rollback: `Mod Backups\winmm.dll.v3.44.0.before_v3.45.0` (351B559A); real tree `*_v3.44.0.*.bak`. QA list: `staging/v345_feedback/QA_v345.md`.
- v3.44.0 (2026-11-23, main rig, SH4 Refined Sessions 20 / 21; md5 351B559A; installed 2026-11-23 00:13 with `staging/v344_feedback/install_v344.ps1`, the game closed; it also set `[Textures] MenuFont=EBGaramond` (the user's choice); **user-verified 2026-11-23: all 10 QA items pass**; the user's next requests: `staging/QUEUE.md`): the fixes from the user's v3.43 QA (`staging/v344_feedback/USER_FEEDBACK_v343.md`); four Opus workers, merged by the host. **Shaders rebuilt from proven ps.1.1 forms:** the soft-shadow composite and the colour grade used the `1-x` source modifier, which GOG's d3d8 translator accepts and then draws as no shader (soft shadows pitch black at any Darkness, grading unchanged); a start-up lint (`RfShaderLint`) checks all 23 shaders in use and a pixel check reads a test draw back (hidden `[ScreenEffects] PixelCheck`); Bloom Very High. **Depth of field in play:** its matrix was not 16-byte aligned for the game's SSE helper (every call faulted); its rows moved onto the Screen Effects page, previews lighter. **Ghost Teleport:** Run + Action, Richard's sound and see-through fade (0.5 s out, warp, 0.5 s in), a forward warp with no enemy near; refusals leave Action to the game; a menu-held press never pairs. **Menu Font** row on Option 1 (live switch); Renderer no longer offers Direct3D 11 (16-bit) (a live 16-bit conf is replaced by Direct3D 11 at start). Font tool: per-glyph budgets for untrusted fonts (`test/fontlib_test.py`). Six Codex inspections: 7 findings fixed, 3 by design (`PLAN-REVIEW-LOG.md`). Rollback: `Mod Backups\winmm.dll.v3.43.0.before_v3.44.0` (89E1ED15) + `SH4Refined.ini.before_v3.44.0`; real tree `*_v3.43.0.*.bak`. QA list: `staging/v344_feedback/QA_v344.md`.
- v3.43.0 (2026-11-22, main rig, SH4 Refined Session 20; md5 89E1ED15; installed 2026-11-22 with `staging/v343_feedback/install_v343.ps1` (the dll + a new `fonts\` folder), the game closed; **QA'd by the user 2026-11-22: Ghost Teleport, Quick Charge, bloom, lens pass; Darkness, colour grading and depth of field in play do not show -> v3.44**): the user's orders after the v3.42 QA (`staging/v343_feedback/USER_FEEDBACK_v342.md`); six Opus workers and an Opus merge agent. **Ghost Teleport** (Option 5 > Special; `[Gameplay] GhostTeleport`, default Off): hold Run standing still 0.4 s -> behind the nearest standing enemy within 2500 u, on a spot validated like Enemies Follow's and inside this room (its collision box and door lines; refused when the room's edges are not fully known), 3 s cooldown, Richard's warp sound + Echo smoke; no exe patch. **Quick Charge** 1.5x / 2x / 3x replaces Tireless (Option 5 > Player; 0x544D6E in the charge-rate function 0x544D40; Playable Eileen's melee charges scale through it; export `SH4R_QuickCharge`; a stale `Tireless=` line is removed once). **Depth of field** (Option 3 > Hide Icon, Enter: its page with a split preview; `[ScreenEffects] DepthOfField` Off / Cut-scenes / Always, `DofStrength` Low / High): depth slices in the stencil before the light grid (hook 0x4EFBCA), a once-per-room depth probe. **Bloom / Colour Grading (PS2, Otherworld, Apartment, Bleach) / Otherworld Lens** rows on the Screen Effects page (post.inc; bloom reset hook 0x402DF4). **HD font** (`[Textures] MenuFont` = Stock / EBGaramond / CormorantGaramond / CrimsonText, ini only, read at start): OFL glyph sheets drawn into the game's glyph cache (hook 0x5567F0); all game text. **Darkness** 100 / 85 / 70 / 55 / 40 / 25 % (the in-play value is read back and logged). Five Codex inspections (10 findings, all fixed: 7 in Ghost Teleport, fault-path restores in DoF / post, fonts packaging). Rollback: `Mod Backups\winmm.dll.v3.42.0.before_v3.43.0` (55365F2D), the inis / save\ `*before_v3.43.0`, delete `fonts\`. QA list: `staging/v343_feedback/QA_v343.md`.
- v3.42.0 (2026-11-22, main rig, SH4 Refined Session 20; md5 55365F2D; installed 2026-11-22 with `staging/v342_feedback/install_v342.ps1`, the game closed; **user-verified in game 2026-11-22: all pass except the shadow Darkness in play (the preview lightens, play does not) -> v3.43**): the user's v3.41 QA (`staging/v342_feedback/USER_FEEDBACK_v341.md`). **2D pixel alignment** (EG342): the game's 2D canvas edges sat exactly on pixel centres (clip +-1), so column 0 / row 0 dropped out through GOG's wrapper and dgVoodoo and the world showed through as a 1 px line in menus, memos, peepholes and the window view; Apply2D now shifts the 2D constants half a pixel up / left and BlackSides draws black quads past the screen edges (hidden `[Window] PixelAlign2D=1`). **Death Presence off in Room 302** (stages 1 and 0x0A; hidden `[ScreenEffects] DeathPresenceRoom302=1`). **Curse Meter = Off / On** (On = companion Eileen's ring; Refined never draws the player's ring, Playable Eileen v1.23.1 does; old On / Player -> Off, Both / Companion -> On). **Shadow Darkness** row on the Shadows page (100 / 85 / 70 / 55 %, default 85, `[Shadows] Darkness`, after Playable Eileen's ShadowDarkness; Stock and Soft; tints kept). **Echo Doubles / After Shock hidden in peep views** (the Death Presence gate's signals; drawing only). Codex: inspection 1 APPROVED. Rollback: `Mod Backups\winmm.dll.v3.41.0.before_v3.42.0` (F6723E0C) and the inis / save\ `*before_v3.42.0`. QA list: `staging/v342_feedback/QA_v342.md`.
- v3.41.0 (2026-11-22, main rig, SH4 Refined Session 20; md5 F6723E0C; installed 2026-11-22 11:20 with `staging/v341_feedback/install_v341.ps1`, the game closed; **user-verified in game 2026-11-22: all 10 QA items pass**): the user's v3.40 QA and later issues (`staging/v341_feedback/USER_FEEDBACK_v340.md`, screenshots in `user_screens\`). Five Opus sub-agents in sandboxes, merged by the host. **Shadow Edge = Stock / Soft** (SH341): Soft is 12 px at 720 lines (24 at 1440p, twice v3.40's Softer; old Soft / Softer read as it; hidden `SoftPx`, `SofterPx` gone), built so no draw stretches more than 2x (down in 2x steps, a Kawase blur at the smallest level, up in 2x steps; the v3.40 blocks came from one 4x bilinear stretch), a core curve keeps the inside as dark as Stock. **No pause hitch:** the Screen Effects page's pause picture stays a GPU copy (the 20-40 ms read back at every pause since v3.22 is gone; F7 still reads back), the Shadows preview's targets are kept across pauses and released before Reset / on a new device / when the address space is low. **Ghost copies** (EN341): where the game's room rule (0x464880) refuses ghosts, a ghost copy (types 0B / 0C / 0F) is made without its record at full HP, as the game's own ghosts are (the 4 ANOMALY lines of the v3.40 run); a pinned / downed one stays in the ledger. **Window views 4:3** (VW341): an inline hook at 0x54CC10 (the window views' draw) adds black sides at wide aspects (hidden `[Window] WindowView43=1`); BlackSides' rounding exact (a 1 px column of world showed at 6.8 % of sizes, e.g. 1366x768); Borderless placement checked; an edge-cover diagnostic logs which window covers a strip of the game's edges (hidden `EdgeCoverLog=1`; the user's thin edge lines are not drawn by the game, Refined or GOG's wrapper). **Death Presence gate** (DP341): hidden while the room geometry is off ([0xFD6C78] = 0: peepholes, door scope, wall hole, window views, Water Prison peeps), while peeping or a warp is pending; after a room change it waits until the player is still 0.30 s and re-anchors (the wisps stood in walkways). **Curse ring hand-over** (CM341): with Playable Eileen v1.23.1's `SH4PE_DrawsPlayerCurse()` = 1, Refined draws no player ring (Player greyed, Both = companion only, her ring kept off PE's); older PE: as before. Three Codex inspections (2 + 3 findings fixed; the third APPROVED). Rollback: `Mod Backups\winmm.dll.v3.40.0.before_v3.41.0` (F0C64B8C) and the inis / save\ `*before_v3.41.0`. QA list: `staging/v341_feedback/QA_v341.md`.
- v3.40.0 (2026-11-22, main rig, SH4 Refined Session 19; md5 F0C64B8C; installed 2026-11-22 with `staging/v340_feedback/install_v340.ps1`, the game closed; **installed; QA'd by the user 2026-11-22: preview, Reset, Stock pass; Soft / Softer too blocky -> v3.41.0**): the user's v3.39 list (`staging/v340_feedback/USER_FEEDBACK_v339.md`). **Shadow Edge** (`[Shadows] Edge` = Stock / Soft / Softer, default Stock): the stencil shadow mask (ShadowCompositeDraw 0x55F660) is downsampled 1-3 times with a 4-tap ps.1.1 box and drawn back once (A = x + x(1-x): the inside as dark as stock, Playable Eileen's ShadowDarkness included); hooks 0x55FE43 and 0x402E0D (render targets released before Reset); Soft about 3 px / Softer 6 px of edge at 720 lines, scaled; a hidden Shadows page (Enter on Option 3's Realtime Shadow) with a split-view preview of the paused scene (or a figure over preview.dds from the title). **Logs:** the previous session's log copied to `logs\` as "SH4Refined <date> <time> v<ver>.log", the newest 8 kept (hidden `[Log] Keep`), only files with Refined's own log header ever counted or deleted; logcheck.py prints a per-session / per-renderer table. **graphics\install** (merged from SH4 Graphics Plus): install_dgvoodoo.ps1 defaults to d3d11_flipdiscard (`-Variant`). Two Codex inspections (3 log-rotation findings fixed; the second APPROVED). Rollback: `Mod Backups\winmm.dll.v3.39.0.before_v3.40.0` (6319A907) and the inis / save\ `*before_v3.40.0`. QA list: `staging/v340_feedback/QA_v340.md`.
- v3.39.0 (2026-11-22, main rig, SH4 Refined Session 19; md5 6319A907; installed 2026-11-22 with `staging/v339_feedback/install_v339.ps1`, the game closed; **installed; QA'd by the user 2026-11-22: all 6 pass**): the user's v3.38.1 feedback (`staging/v339_feedback/USER_FEEDBACK_v3381.md`). Option 4 loses V-Sync / Anti-Aliasing / Anisotropic Filtering (GOG's Galaxy "DirectX Settings" tool, dxcfg.exe, sets them; old `[Graphics]` values are logged and ignored) and Performance (hidden `[Graphics] PerfOverlay=1`; the `perf:` log lines stay). New **Renderer** row (Direct3D 11 / Direct3D 11 (16-bit) / Direct3D 12 / Stock): swaps in SH4 Graphics Plus's pinned dgVoodoo configs from `dgVoodoo_variants\` by its manifest (md5s and the allowed d3d9.dll pins read from it), via dgVoodoo.conf.new + ReplaceFileA, at the next start; Custom / unavailable states greyed; renderer.inc reviewed by Graphics Plus. New **Opening** row (`[Window] Opening` = Full / Skip Logos (default) / Fast): no KONAMI / KCET logos and notice (0x42CD6A), Fast also no first-start movie (0x42CDA2) and the short title intro (0x42CDAB). `[ScreenEffects] PreviewKey` defaults to F7 when absent (the installer set this user's None to F7). Five Codex inspections (all findings fixed, one rejected with evidence). Rollback: `Mod Backups\winmm.dll.v3.38.1.before_v3.39.0` (BF12CA9A) and the inis / save\ `*before_v3.39.0`. QA list: `staging/v339_feedback/QA_v339.md`.
- v3.38.1 (2026-11-21, main rig, SH4 Refined Session 19; md5 BF12CA9A; installed 2026-11-21 14:41 with `staging/v338_feedback/hf3381/install_v3381.ps1`, the game closed; **installed; QA'd by the user 2026-11-21: "Everything looks good!"**): HF3381, the user's v3.38.0 QA ("the curse meter does not auto hide"): Hide Gauge's own 5 s timer was woken by every 0.4 % drift of the curse fill and of the target notch / next mark, so it never ran out; now only events wake it (the meter appearing, a stage crossed, a mark appearing, the left-alone glyph appearing or its danger changing, the lock changing); a move still brightens the meter. Codex APPROVED (no findings). Rollback: `Mod Backups\winmm.dll.v3.38.0.before_v3.38.1` (72E5F47F) and the inis / save\ `*before_v3.38.1`.
- v3.38.0 (2026-11-21, main rig, SH4 Refined Session 19; md5 72E5F47F; installed 2026-11-21 12:11 with `staging/v338_feedback/install_v338.ps1`, the game closed; **installed; QA'd by the user 2026-11-21: everything works but the curse meter's fade (v3.38.1); one crash at 14:07 in the sound path through Playable Eileen's dsound.dll**): the user's v3.37 feedback (`staging/v338_feedback/USER_FEEDBACK_v337.md`). Three Opus sub-agents in sandboxes, merged by the host. **Curse Meter:** both rings readable on dark backgrounds (backing, bone hairlines, lighter track, brighter fill / thorns; companion Eileen's target notch, next-spawn mark and left-alone glyph no longer halved while she is away; rest strength 0.70), "PLAYER" under the player's ring and "EILEEN" under the Companion-mode ring (the stroke font gained a Y), fading with the vanilla Option 3 Hide Gauge (0x1091AD9; an own 5 s + 1 s timer, woken by stage / mark / glyph / lock changes, held while Possessed). **Performance readout:** moves below the health HUD (Playable Eileen's [HUD] box or the stock gauge) when they would overlap. **Enemies Follow:** no timing give-ups; pursuits last the world visit (32 followers, a 128-entry copies' ledger), admitted only while the room has space (records, tasks, actors, bones, hit shapes 24 free, IK 64 free; unknown counts wait); a monster that came near, was hit / hit you or saw you follows at any distance; every ghost in the room follows; the story ghosts and their copies follow (Andrew not in stage 4 before 0x2DC; Richard / the Patient not at room 5:3 before 0x3BF); Wheelchairs out of Copies and Follow (a wandered one goes home); `DownKeep` defaults to 0 (the game's own downs: a hit halves the countdown; no bar dip). **Supply Drops:** Off / Rare / Normal / Abundant (Rare x0.5, Abundant x2; "Generous" reads as Abundant) with the user's class table (Normal: weak 11.45 / 0.5 / 0.05 %, strong 9.9 / 2 / 0.1, ghost 7.75 / 4 / 0.25, named ghost 5 / 4 / 3, Walter 7 / 4 / 1 % common / uncommon / rare), one draw per kill / full down, no falloff on repeated ghost downs, shares common 1:1:1, Medical Kit 2 : Holy Candle 1, rare (Saint Medallion, Ampoule, Silver Bullets, Sword of Obedience) 1:1:1:1, the owned-gun rule kept, rare drops never made way for (`staging/v338_feedback/w3_drops/DROP_LIST_v338.md`). Menus and the title stay at 30 fps (researched: 60 would double their animations and the paused play time). Review: five Codex inspections (6 real findings in Follow fixed, 2 shown not to apply), the fifth APPROVED. 28 native tests pass. Rollback: `Mod Backups\winmm.dll.v3.37.0.before_v3.38.0` (1325CC95) and the inis / save\ `*before_v3.38.0`. QA list: `staging/v338_feedback/QA_v338.md` (12 items).
- v3.37.0 (2026-11-21, main rig, SH4 Refined Session 19; md5 1325CC95; installed 2026-11-21 08:14 with `staging/v337_feedback/install_v337.ps1`, the game closed; **installed; QA'd by the user 2026-11-21: No Clip Fly, Extended Toolbelt, Stackable Items, the pause Camera page and the Performance readout work**): the user's 12 requests after the v3.36.1 run (`staging/v337_feedback/USER_FEEDBACK_v3361.md`). Three Opus sub-agents in sandboxes, merged by the host. **Options:** Option 5 = No Clip, Curse Meter, Extended Toolbelt, Stackable Items, Item Shine, Player >, Enemies >, Special >, Exit (row positions recorded, not fixed); One-Hit Kill tops Player; the highlight keeps the remembered row at a page switch (OptionsPage +0x30 and 0x1092238 + 4*slot). **Drops:** 64 anywhere / 10 a room / 16 pool records kept free; pickups and fades free a place at once; drop numbers renumbered before the 12-bit wrap. **No Clip Fly:** its own speed (2.5x run when running, 1x run when walking, hidden `NoClipFlySpeed`), stick read via 0x4F8610 / 0x4F8660, stops in < 0.1 s. **Curse Meter:** Haunted from FitsFrom whatever PE's Fits says (it had vanished with Fits=0), first stage "Clear", "On" shown as "Player", Player / Both greyed and skipped without PE. **Extended Toolbelt** (CT 7310 v6) and **Stackable Items** (CT 7360 v3) ported as live Option 5 rows (`tools/inv337_gen.py` -> `src/inventory_cave.inc`, 46 byte-checked sites, all-or-nothing): the attack bug fixed (page-2 weapons, PE's 80h..84h included, no longer count as broken: 0x544D80 / 0x5387EB / 0x53DACE); Off moves the weapon in hand to page 1 and the rest of page 2 into the Storage Chest (stays On when it does not fit); the stack guards (0x463607 steal cap, 0x4F6A30, 0x4F5DB2) always in. Turn the cheat table's 7310 / 7360 off with Refined's on. **Pause > Extra Menu > Camera:** the 12 camera settings (changes show on resume: the pause picture is frozen); Option 6 Camera is a plain OTS / Game switch. **Presentation:** a Performance overlay row (fps, frame ms, 1 % low, Refined ms, memory) and the Direct3D chain in Display Mode's description. Review: one batched Codex inspection, also of v3.36.1 TL3361 (INV337-001 medium fixed: a Toolbelt / Stackable Off checks every site before restoring any; the re-inspection APPROVED). 28 native tests pass. Rollback: `Mod Backups\winmm.dll.v3.36.1.before_v3.37.0` (8D51ED9E) and the inis / save\ `*before_v3.37.0`. QA list: `staging/v337_feedback/QA_v337.md` (17 items).
- v3.36.1 (2026-11-20, main rig, SH4 Refined Session 19; md5 8D51ED9E; installed 2026-11-20 21:40 with `staging/v336_feedback/install_v3361.ps1`, the game closed; **installed; QA'd clean by the user 2026-11-21, 1 h 39 min of play, copies x4 and Follow**): Enemy Copies / Enemies Follow may use all of the task pool's slots (keep 40 free of all 400; v3.36.0 kept 40 free of the first 300) when Playable Eileen is v1.20.1+ (it reads the live slot count 0x553A72) or not loaded; an older or unreadable PE keeps the reserve; hidden `[Gameplay] CopiesAllTasks=0` always keeps it; one start-up line says which. Tag `v3.36.1 TL3361`; pools test 648 ok, all native tests pass. The user said "lift it now"; Codex reviews it in the next batch. Rollback: `Mod Backups\winmm.dll.v3.36.0.before_v3.36.1` (AFCA16CE).
- v3.36.0 (2026-11-20, main rig, SH4 Refined Session 19; md5 AFCA16CE; installed 2026-11-20 20:53 with `staging/v336_feedback/install_v336.ps1`, the game closed; **installed, tested in game**): **the bigger game pools** (the read-only audit `staging/pool_audit/REPORT.md`; the user chose its top four). Two Opus sub-agents in sandboxes, merged by the host. **Task pool** 300 -> 400 slots in place, into the draw packet buffer behind it (10 constants, only before the exe's init; every Refined task walker uses the live count; hidden `[Gameplay] TaskPool=400`, max 448); Enemy Copies / Follow keep their 260-task limit until Playable Eileen reads the live count (0x553A72). **IK pool** 160 -> 512 (hidden `IkPool`). **Hit shapes** 100 -> 356 (a block in this dll linked after the game's shapes at every rebuild; hidden `HitPool=356`, 0 = stock) and a stomp on a body with no shape no longer crashes (0x544B11). **Enemy records**: a full table evicts Enemy Copies' records before real monsters' (hidden `CopyEvictFirst=1`). Per-room `pools:`, `hit shapes:` and `enemy records:` log lines. Review: one batched Codex inspection, also of the v3.35.1 hotfix (IK-001 medium fixed: the IK functions are checked before the counts are written; the re-inspection APPROVED). Rollback: `Mod Backups\winmm.dll.v3.35.1.before_v3.36.0` (F17B4D37). QA list: `staging/v336_feedback/QA_v336.md` (and `staging/v335_feedback/QA_v335.md`).
- v3.35.1 (2026-11-20, main rig, SH4 Refined Session 19; md5 F17B4D37; installed 2026-11-20 20:30 with `staging/v335_feedback/install_v3351.ps1`, the game closed; **installed, tested in game**): **hotfix**. v3.35.0's pursuing-victim check read a ghost's HP through the game's EnemyHpGet 0x44FD30, which faults on a victim the game has just re-made after it followed you (no HP block yet: fld [NULL] at 0x44FD3A); the fault turned Enemy Copies, Enemies Follow and Revive off for the session (the user: "copies not working", "ghost only followed me once"). Now a safe read of the HP block (work +0x34; none = not down). Tag `v3.35.1 HF3351`; enemies test 186 ok, all 23 native tests pass. Codex reviews it in the v3.36 batch (the user's choice). Rollback: `Mod Backups\winmm.dll.v3.35.0.before_v3.35.1` (CF339CB1).
- v3.35.0 (2026-11-20, main rig, SH4 Refined Session 19; md5 CF339CB1; installed 2026-11-20 20:07 with `staging/v335_feedback/install_v335.ps1`, the game closed; **installed, tested in game**): **the user's v3.34.0 QA**. Four Opus sub-agents in sandboxes, merged by the host. **Ghosts**: a victim that followed or roamed in (mode word 4) follows again; victims are taken from 1500 and keep pursuing at later doors until downed, pinned, a load, the world left or 3 doors missed; a victim arriving after the room load gets its Enemy Copies; every full down of a ghost or ghost copy rolls a Supply Drop (5 % Normal / 10 % Generous, less for the same ghost again); a hit never shortens a downed ghost's revive countdown. **Supply Drops**: anyone's kills roll (Eileen, Echo shadows, After Shock, monsters; never cutscene / story removals); no world-visit budget; every drop fades 120 s of play after it lands (age in its record, saved; blinks its last 15 s), caps 10 anywhere / 4 a room; Item Shine shines through any enemy lying down. **Pickup pool**: the game's 32 dynamic pickup records move to 128 in Refined's dll (saves still hold 32: pin Swords, the game's records, then drops newest first) and a full pool no longer crashes (guard at 0x4F3F74 / 0x4F429C; hidden `[Gameplay] PickupPool=128`, 0 = stock pool, the guard always on). **Effects**: After Shock's blue glow is gone (arcs stay); every effect is made ready at a room's first frame (a bug threw away Echo's warm-up); an auto frame budget (6 ms at 60 fps; hidden `[Graphics] EffectBudget=1`, `EffectBudgetMs=6`) thins Echo, After Shock's copies and Death Presence's fog when a frame runs over and brings them back after 3 s calm; the log names every frame's top costs. **Curse Meter**: a target notch on companion Eileen's ring (hidden while PE's LockCurse holds it), a next-spawn mark and a 'left alone' sign; the stage name uses the small ring's compact stroke font. Start-up: PE's accepted hooks are no failed byte check. Review: one batched Codex inspection (run 1 refused as too large; run 2 one finding, rejected: the globals are declared in gameplay.inc). Rollback: `Mod Backups\winmm.dll.v3.34.0.before_v3.35.0` (1DE57EE5). QA list: `staging/v335_feedback/QA_v335.md`.
- v3.34.0 (2026-11-20, main rig, SH4 Refined Session 19; md5 1DE57EE5; installed 2026-11-20 14:22 with `staging/v334_feedback/install_v334.ps1`, the game closed; **user QA'd items 1-5 on 2026-11-20**: the Extra Menu, Supply Drops and the outfit row are back): **the user's v3.33.0 QA**. Three Opus sub-agents in sandboxes, merged by the host. **Playable Eileen coexistence**: PE hooks 0x5736D0 / 0x553AA0 / 0x4F55E0, functions Refined only calls; v3.33 refused them when PE patched first and left the Extra Menu, Supply Drops and the Eileen outfit out; Refined now calls through PE's hooks (a jmp into PE's dsound.dll listed in its SH4PE_Patches). **Echo** under Spirit Vision: dark specters (near-black, smoky, faint cold rim, pale eyes). **After Shock**: the cloak's lit outline strips are gone; it fades out at her edges. **No Clip**: a placed companion's feet land at once (the foot IK targets 0xFCE020 / 0xFCE070 move with her). **Enemies**: Revive brings back a story room's released event dogs (Subway 2:2 after their event; hidden `ReviveEventDogs=0`); Enemies Follow takes copies too (hidden `FollowCopies=0`), FollowMax 6 (1-8), a followed copy lives on in its new room; a wanderer is put on the floor (the log's "type 00" was a log bug). Review: one batched Codex inspection (run 1 blocked for missing PE / decompilation evidence, run 2 two low findings fixed: Echo's warm-up of the specter pass, README limits). Rollback: `Mod Backups\winmm.dll.v3.33.0.before_v3.34.0` (87CC3EEC). QA list: `staging/v334_feedback/QA_v334.md`.
- v3.33.0 (2026-11-20, main rig, SH4 Refined Session 19; md5 87CC3EEC; installed 2026-11-20 02:13 with `staging/v333_feedback/install_v333.ps1`, the game closed; **user QA'd 2026-11-20**: most items pass; the Extra Menu and Supply Drops were left out by a start-up race with Playable Eileen's hooks, fixed in v3.34.0): **the user's v3.32.0 QA**. Seven Opus sub-agents in sandboxes plus an Opus merge agent (`staging/v333_feedback/merge/MERGE_NOTES.md`). **Log**: levels (`[Log] Level` 1 normal, 2 verbose = default during QA, 3 trace), `ANOMALY:` lines for states a feature should never reach, a session header, room / load / session summaries, `tools/logcheck.py` to read it. **Echo**: with a weapon out every calm shadow stays see-through (the draw budget dropped shadows 2 / 3's depth pass); under Thermal / Spirit Vision / Night Vision every shadow is see-through in the filter's theme. **After Shock**: copies in line again (hidden `AfterImageFan` 0; 1..200 = the v3.32 fan); the orbs are one skin-tight electric cloak, the lightning kept. **No Clip** Off / On / Fly: On passes through everything horizontally while floors and stairs carry her (stairs fixed); Fly (only with an OTS camera) moves where the camera looks; companions are placed beside her ~2 s after a wall blocks them. **OTS camera** moved in from Playable Eileen (`camera.inc`; Option 6 > Camera replaces Save Bank; 19 `[Camera]` keys imported once from PE; Refined defers to PE's camera while PE still hooks 0x4F7080). **Menus**: Quick Save / Quick Load no longer flicker grey (music streams were counted as busy file reads); value arrows never overlap long values. **Enemies**: the first Sniffers (event dogs) are copied (hidden `CopyEventDogs=0`); Enemies Follow loads a follower's files in the next room when memory allows (hidden `FollowLoadFiles=0`); Supply Drops roll fresh on every life of a revived monster, every roll logged. New exe sites 0x4F7080, 0x50629D, 0x4CEA5A, 0x4CEA76 (camera), 0x525802 (grey Fly). Review: plan approved by Codex in round 2 (camera load order fixed); inspections 2 (follower file list and drop-life table fixed; two findings rejected on evidence). Rollback: `Mod Backups\winmm.dll.v3.32.0.before_v3.33.0` (69FC7296). QA list: `staging/v333_feedback/QA_v333.md`.
- v3.32.0 (2026-11-19, main rig, SH4 Refined Sessions 18-19; md5 69FC7296; installed 2026-11-19 22:29 with `staging/v332_feedback/install_v332.ps1`, the game closed; user-verified in game 2026-11-20: 14 of 16 pass, No Clip a soft pass (stairs, props), the companion warp failed for Eileen; fixes in v3.33.0): **the user's v3.31.0 QA**. Six Opus sub-agents in sandboxes plus an Opus merge agent (`staging/v332_feedback/merge/MERGE_NOTES.md`). **Echo**: calm shadows stand 1.5x farther and see-through, solid while you strike; no crouch / reach leak on pickups (stairs); a tight coat of black flames with purple wisps, softer eyes. **After Shock**: visible from behind (copies fan sideways on the view axis; hidden `AfterImageFan`), no broken trail (copies spaced along the travelled path), a speed-driven aura. **Drops**: copies roll Supply Drops like their type (a session ledger, reset only on a world reset or a load; hidden `CopyDrops=0`). **Curse Meter** value Both (a small EILEEN ring beside yours; grey with LOCKED while PE's `[Ghost] LockCurse=1`). **Item Shine** through downed ghosts (hidden `[Items] ShineThroughDowned=0`). **No Clip** (Special row, `[Gameplay] NoClip`, Off by default): walls, doors and props pass, floors and stairs carry her (props under 60 are stepped onto), stock collision near walk-in exits / grabs / Room 302, companions placed beside her after 3 s blocked. **Pickup** under a downed ghost within 3 s of attacking it (exe 0x53890B; hidden `[Gameplay] DownedPickup=0`). **Extra Menu** opens / closes in place from the pause, the world frozen (hidden `[ExtraMenu] Seamless=0`). **Options descriptions** fit 4:3 (wrap, tighter, else shortened; hidden `[Window] DescFit=0`). Review: plan approved by Codex in round 2; inspections 3 (2 + 1 granted; findings: copy ledger reset, DescFit switch fixed; No Clip low-prop probe kept by design; a review-sheet caption). Rollback: `Mod Backups\winmm.dll.v3.31.0.before_v3.32.0` (D32623EB). QA list: `staging/v332_feedback/QA_v332.md`.
- v3.31.0 (2026-11-18, main rig, session 18b; md5 D32623EB; installed 2026-11-18 23:39 with `staging/v331_feedback/install_v331.ps1`, the game closed; user-verified in game 2026-11-19 (all pass, Henry skipped)): **the user's v3.30.0 feedback** ("Marvelous work!"). Built by three Opus sub-agents in sandboxes plus a frame-rate change by Claude, merged by an Opus merge agent (`staging/v331_feedback/merge/MERGE_NOTES.md`). **Echo Doubles**: while you place a Holy Candle or pick up an item the shadows replay your last attack at a nearby enemy (else they stand idle); one large black flame per shadow (8 sprites, was ~62); the eyes follow the head; a per-shadow anchor heading, so spins and idle turns no longer swing them round you; cost cut (3 body redraws a frame instead of 9, no face-morph re-upload per redraw, a guard reacting to one slow frame; v3.30 logged 10-22 ms spikes with 3 shadows at 180). **Enemy Copies**: downed / pinned ghost copies come back as they were (kept by Refined, never saved; copies also made beside a downed original), flying Hummers' copies keep their height, and the four story ghosts (Cynthia, Jasper, Andrew, Richard) are copied too (never Andrew in stage 4 before his pin event or Richard in room 5:3; copies kept out of saves through 0x465438 and out of the rare drops; hidden `CopyStoryGhosts=0`). **Depth**: in rooms where the game's light grid (0x4EFBDC -> 0x433C70) overwrites the depth buffer, the player, her weapon and the companions are redrawn depth-only before Death Presence and Echo draw, so those effects no longer cover you (hidden `[ScreenEffects] PlayerDepthRestore=0`). **Frame Rate**: Options offers 30 / 60; 120 / 180 need the hidden `[Window] HighFrameRates=1` (a saved 120 / 180 runs as 60). Review: plan approved by Codex in round 2; inspections 6 (2 + 4 granted by the user; 1, 2, 1, 1, 1 code findings and one docs finding, all fixed). Rollback: `Mod Backups\winmm.dll.v3.30.0.before_v3.31.0` (46D1396F). Plan / reviews / renders: `staging/v331_feedback/`.
- v3.25.0 (2026-11-16, main rig, session 13b; md5 67f4b799; installed 2026-11-16 with the game closed; **confirmed in game by the user 2026-11-16**: glyphs, blood colours, revert, movement, medallion, regen; One-Hit Kill with melee and the vanilla guns, not with Playable Eileen's SMG (accepted)): **The user's list after v3.24.0.** (1) Button Config: a DualSense's Create / Options buttons show glyphs (Options = three bars, Create = a drawn pill with three rays, both in the PlayStation disc style; the user approved the preview); DualShock 4 / 3 keep their words (DS3's Options button now reads "Start"); with PadNames=PlayStation forced, the Sony model is still detected. (2) Blood Colour: 10 values through the game's three blood readers (splash switch 0x43008E, burst switch 0x430AC3, pool colour tables via 0x4777C4 / 0x4777EE; Red / Green / Purple unchanged), a bounded getter / input for an edited save's value, and a fallback that keeps a saved colour at 0..2 whenever the readers or the 10-value row are not in. (3) Option 5: Player / Enemies hidden pages (generalised page requests) with Movement Speed (0x534BEB travel step, 0x5352C2 playback, Room 302's 10.5 operands), Medallion Durability (wear calls 0x53AB76 / 0x53AB92), Regeneration (Playable Eileen's own ini keys, only while it is loaded) and One-Hit Kill (the hit-record site 0x44F605, the player's attack object 0x10A4FE0 only). `[Gameplay]` is read again while the game runs. All sites free of cheat-table AOBs (ct_conflicts 0) and Playable Eileen patches, each feature installed all-or-nothing with rollback. Review: plan approved by Codex in round 6 (11 findings, all taken; one extra round granted by the user); code inspected 7 times by fresh Codex sessions (the user asked for 5 extra), the last with no code finding. Rollback: the author's backup archive (8d2ee44f). Plan / reviews / RE: `staging/feedback_v325/`. Special mods (Dark Fog Aura, After-image stun as by the Stun Gun, Echo double, Enemy multiplier x2) are planned for later rounds.
- v3.21.0 (2026-11-15, main rig; md5 d160447d; seen in game 2026-11-15 (the user's 17-item list)): **The user's v3.20 test feedback, two lists.** (1) Option 1's submenu arrows ride with their page during a page turn (they used the rest rect; now + the page draw's slide offset, 0x525990 arg 5). (2) The Screen Effects preview filter runs at the page backdrop (0x526A53) under the page text, so the text stays readable under every filter (Spirit Vision outlined it); gate: the committed page or the running slide's target. (3) Spirit Vision auras rebuilt as soft camera-facing sprites from a procedural atlas: hauntings crackle with red / black veins, dark mist, fluttering ash and embers, slow blood blobs; candles and the medallion pulse a gold glow with floating orbs; no columns, floor rings or spheres; a near-camera fade (Room 302's candle no longer fills the screen). (4 / 5) Dead enemies (the game's EnemyIsDead 0x45BB90) cool in Thermal over `ThermalCoolSeconds` (30) and lose their soul fire over `SoulFadeSeconds` (10), with a few embers. (6) The trapped Cynthia behind the Subway train door (event record 0x62A6FC, her own draw call at 0x4EE376, before the hooked model loop) is hot in Thermal. Subtitles: Fade In fades the whole line in (and out when Exit is None); Tremble removed; Glitch cuts letters into shifting, stretched blocks with red / blue fringes; Flicker replaced by Blood Drip (letters soak red from the bottom, drips run down); Typewriter slower (14 letters / s) with a cursor. Plan / reviews / notes: `staging/feedback_v321/`.
- v3.20.0 (2026-11-15, main rig; installed md5 b3e5ca79; Typewriter, Wave, Embers, Paper Peel, Burn Out seen in game): **Animated subtitles.** Two rows on the Subtitle Style page: **Effect** (None, Typewriter, Fade In, Tremble, Wave, Glitch, Flicker, Embers) and **Exit** (None, Fade Out, Burn Out, Paper Peel); `[Subtitles] Effect` / `Exit`. Per-letter animation at the existing glyph hooks (shadow, glyph and movie triangles), embers through the game's rect queue, exits replayed from a copy of the ended line (string, place, colour, alpha) at the 0x4EFBFD hook, a pause-aware clock (movies on real time), the page preview on a 4 s cycle. Plan / notes / reviews: `staging/subtitles_v320/`.
- v3.19.0 (2026-11-15, main rig; installed md5 6b90a64b; arrows, long values, monitor names and the Grey conversion seen in game): **Subtitle colours, monitor names, submenu arrows.** Subtitle Colour: White, Yellow, Cyan, Green, Red (replaces Grey; an old Colour=Grey reads as Red), Pink, Orange, Amber, Ice Blue. Option 4 Monitor: the primary first, then by Windows' display number, named Main / Secondary / Tertiary / Quaternary Display. The game's own right arrow (0x523620) follows the labels of Brightness, Gamma, Button Config, Subtitles and Noise Effect (rows that open a sub-screen), placed with the game's text metrics (font [0x1261B98], widths at +0x10, kerning at +0xF0, letter spacing [0x1261C20]); their descriptions no longer say "press Enter". Values longer than 14 characters (the monitor names, Night Vision Mono) move their column left like the game's Dolby Digital row (hooks 0x52570E draw, 0x525CE3 mouse rects) so both arrows stay inside the menu and clickable. Plan / build notes / reviews: `staging/menus_v319/`.
- v3.18.0 (2026-11-15, main rig; installed md5 1953bcc4; pause filter, auto-capture, page backdrop, Rain, Scan Roll, colours and the night-vision highlights seen in game): **Screen Effects v3.** Noise Colour row (a one-constant-per-instruction ps.1.1 that keeps the darkening neutral and pushes the brightening toward the colour; Stock type + a colour draws a replica of the game's grid); Noise Types Scan Roll and Rain; the grain previews on the Screen Effects page (level 48 x strength; 0x567040 only after 0x5736D0(0xF000F1DF)); `preview.dds` behind that page through a hook at 0x526A53 that skips the Options hallway picture (0x524010, texture F000F1E8) while ours is drawn, and an auto-capture of the clean pause picture ([0x13DC3A0] read back before the filter: an image surface, else a lockable non-multisampled render target under MSAA; `Interp_OwnBegin/End` keep interpolation out); the filter stays behind the pause / Extra / Playable Eileen menus and the quit prompt (overlay snapshot after 0x4F8BA0 in QsTick, whose dispatcher is now always installed); Noir removed; the night visions add a highlight pass. Plan / RE / build notes / reviews: `staging/screen_effects_v3/`.
- v3.17.1 (2026-11-15, main rig; installed md5 6315d713; footprints checked in game): **Spirit Vision / Thermal fixes from play testing.** Aura columns are drawn for every damage source, also when the player is above or below it (only the floor rim keeps the +-400 rule). Thermal: any non-enemy model with a full skeleton (30+ bones: story characters such as Cynthia seen behind the train door) is hot; Gum Heads, Twin Victims, Sniffer Dogs (small paws) and Walter leave footprints. Footprints are now drawn before the frame's first character model, without the depth test (live: the game's depth buffer cannot be matched for floor decals, as Item Shine found in v3.3.2), so every character covers them and the camera angle no longer culls them; prints behind a collision wall are skipped (segment test 0x561CD0). Spirit Vision's depth now uses the camera's own projection (cam+0xA0 = 0x12E3ED0) x 1/128 and pulls its floor rims along the camera ray. Notes: `staging/spirit_vision/BUILD_NOTES.md`.
- v3.17.0 (2026-11-15, main rig; installed md5 ad24fc73; Thermal heat / footprints and the depth test seen in game; real ghost columns, portals, candles, medallion, Eileen's fit and soul flames not yet seen live): **Spirit Vision + Thermal living heat.** Ghost Vision is renamed Spirit Vision. Damage areas (snapshot 0x10A1EC0) are tracked from frame to frame and drawn as 3-shell swirling columns, centred on the source +-400 (the damage test's height; Room 302: feet up 350) with a floor rim; a downed ghost (class work+0x3C 9 / 0x0A) previews its area from its get-up countdown and grows it back over 1.8 s. Wall blood portals (task update 0x487650, no model) get a vortex in the wall plane; Holy Candles (holy snapshot 0x10A28E0) a gold sphere of their 400 reach, fading with the burn; medallion-repelled sources (rate 0) turn gold and a ward flares on the player; Eileen's fit source (R 800 at her point, state 0x13) is bile-coloured; living enemies get a soul flame at the chest bone (`[obj+0xC0] + 0x40 b`). At most 16 columns, 8 portals and 8 candles a frame. **Depth:** the depth buffer is valid and reversed at 0x4EFBFD; live probes showed GvXform's w is the view depth (fit against the view matrix 0xF4E720) and the stored depth matches the projection with the near plane / 128, so hidden parts draw dim (ZFUNC LESS) and visible parts full (GREATEREQUAL); hidden `[ScreenEffects] SpiritTest` 1-3 are the probes. Thermal: the player and the companions are hot; footprints every 40 units fade over 6 s. The ghost sprite fallback now sits at chest height (was knee height). Plan / RE / build notes / reviews: `staging/spirit_vision/`.
- v3.16.0 (2026-11-15, main rig; installed md5 191376a3; all filters rendered in game; ghost glow / damage rings and Thermal ghost hiding not yet seen live): **Screen Effects v2.** The hidden Subtitle Style / Screen Effects pages open and close with the stock sub-screen fade (row input returns 4 -> state 5, hook 0x526CD2; Cancel 0x5261B4; page keys act as Back). Filter Strength, High Contrast and Otherworld removed; each filter has one fixed strength. The filter now runs as a scene pass at 0x4EFBFD (inside the Item Shine hook, before Item Shine, the HUD and text), so interaction subtitles and the HUD draw on top unfiltered; the gameplay gate is mode [0x1236D4C] == 6 and sub-mode [0x1236D50] == 2 (the RE's 1 was wrong, found live); capture frames are still filtered after the post pass at 0x55AC29. New: animated Old Film, Noir, Night Vision (soft vignette), Night Vision Mono, Thermal (ghosts 0x0B-0x0F skipped at the model draw 0x52AEB5 / shadow 0x52AF95, wall ghosts and Room 302 hauntings pre-draw 0x5473A0, enemy ambient boost at 0x4273A6, Jasper's flame emitters at 0x47DFC3; gameplay only, cutscenes get the palette), Ghost Vision (lift / edge / grade ps.1.1 passes; ghosts collected at 0x52AEB5 and redrawn through 0x55C650 with a glow shader through a draw-call override at 0x4292EF / 0x429338, sprite fallback; damage areas from the snapshot at 0x10A1EC0 drawn as rings with the Item Shine projection), and a Noise Type row (Stock, Fine, Coarse, Colour, Film, VHS). Live ps.1.1 findings through GOG's wrapper: `_x4` with r0.a tricks and `texreg2gb` silently draw black / nothing, as do two-constant instructions; only tex / dp3 / sub / mul(_x2) / add(_sat) / mad / lrp with one constant each are proven. Ghost Vision tuned live (threshold 0.20, lift 0.35) to drop wall-texture speckle. Plan / RE / build notes / reviews: `staging/screen_effects_v2/`.
- v3.15.0 (2026-11-15, main rig; installed md5 d12c0969; all 9 filters verified in game): **Screen Effects page.** Enter on Option 3's Noise Effect row slides to a hidden page (the Subtitle Style pattern). Noise Strength scales the level the game passes to its grain grid and dust (0x432FBE / 0x432F9E -> 0x567040); filters are drawn right after the game's own full-screen post pass (0x55A260, called at 0x55AC24, which stays stock: it uses the stack slot above its arguments as scratch, found when a C wrapper drew black frames; the hook is a naked stub at 0x55AC29): the game's frame copy 0x4036E0, one hand-assembled ps.1.1 colour pass (grayscale / tint / saturation / contrast) and multiply-blended vignette / scanline textures, all device state saved and restored; gated to gameplay / real-time cutscenes and the page's own preview (same-frame stamp). Live finding: GOG's shader translator silently drew nothing for a ps.1.1 instruction that reads two constant registers (`mad_x2_sat r0, r0, c4, c5`, accepted by CreatePixelShader); split into two one-constant instructions. Phase 1: separate noise styles (TV static, VHS, chromatic jitter) are a later step. Plan / RE / build notes / reviews: `staging/screen_effects/`.
- v3.14.0 (2026-11-14, main rig; installed md5 581dc1e1; tested in game by log and by the user on a DualSense (all levels good); Codex plan approved, inspection finding rejected with evidence): **Vibration strength.** The PC game rumbles on / off only (one constant-force effect); GOG's dinput8.dll emulates it by sending `SendForceFeedbackCommand(0x80000000 | v << 8 | v)` (v = 32 / 33, every 100 ms) to its own device, written straight into the pads' motor bytes (13 % of the range). Refined hooks that vtable slot (22) on the game's DirectInput devices and scales both motor bytes for Medium (x 128 / 33) and High (x 255 / 33), keeping the 32 / 33 alternation; Option 2's Vibration row is a copy with four values (Off = cfg+0x0B 0; the level in the ini; yellow / prompt / No like the other rows). The DirectInput8Create hook now also installs with Enable=0 (the non-exclusive change stays Enable=1). Hidden test key: `[Input] VibrationTest=1`, F10 in gameplay plays the game's rumble 1. Logged live: Low `80002121`, Medium `80008080`, High `8000FFFF`; the 0.4 s rumble lasts 0.5 s at 180 fps (lengths are right). Plan / RE / reviews: `staging/vibration/`.
- v3.13.0 (2026-11-14, main rig; installed md5 94a162a0; tested in game; Codex plan + code approved): **Subtitle Style submenu.** Enter on Option 3's stock Subtitles row slides to a hidden Subtitle Style page (the stock Options handler's unused "slide mode 2", started by a row input returning 1; Back and the page keys return); Option 3's table is a copy whose Subtitles row also opens it (Left / Right unchanged). Subtitles are restyled at the message window's four layout calls (0x50C114, 0x50C0F7 state 8, 0x50B230, 0x50B324: colour, a box in the renderer's own rect queue, the glyph range recorded) and the glyph pass's quad calls (0x559B64 shadow, 0x559D34 glyph, 0x559C94 / 0x559CAE movie triangles: scaled around the block's bottom centre, outline ring with a vertex-budget guard); stale ranges are dropped by comparing their first / last glyph entries. All `E8 rel32` call rewrites; stock settings draw byte-for-byte as the game. Hidden test key: `[Subtitles] Test=1` shows a two-line subtitle on F11 in gameplay. Plan / RE / reviews / live shots: `staging/subtitles/`.
- v3.12.0 (2026-11-14, main rig; installed md5 8627e8c6; tested in game): **Option 4 V-Sync, Anti-Aliasing and Anisotropic Filtering rows; V-Sync-aware rate cap.** The three rows answer GOG's dxcfg.ini keys (`[general] vsync`, `[enhancements] antialiasing` / `anisotropic`) through the existing hook on the wrapper's GetPrivateProfileStringW; Default passes the real value through. Changed rows are yellow and make the exit ask; "Yes" applies V-Sync and anisotropic with one device reset (the wrapper re-reads its config at every Reset) and saves Anti-Aliasing for the next start (in-game test: switching MSAA by a Reset during play crashed GOG's wrapper at the next pause, ori_d3d8.dll+11E41), "No" keeps everything. Tested in game (live checks in `staging/graphics_rows/PLAN-REVIEW-LOG.md`): pass-through at Default, yellow / prompt / No / Yes, wrapper values read back, AA Off vs 8x edges, pauses after a Reset, AA at next start. With V-Sync in force (the row, or Default with dxcfg.ini `vsync=enabled`) gameplay is capped at the game monitor's refresh in windowed / borderless too (was: full screen only), in both frame modes; interp.c's own refresh cap is replaced by that one. Plan / reviews / live checks: `staging/graphics_rows/`.
- v3.11.0 (2026-11-14, main rig; installed md5 08a8181e; tested in game: Auto with a DualSense -> PlayStation, Xbox, Nintendo, PadGlyphs=0): **Button Config shows pad glyphs.** The pad column draws button glyphs of the detected family (Xbox, PlayStation, Nintendo; Kenney "Input Prompts" 1.5A, CC0) through the game's own inline-icon path: the icon table (0x5C5E98) is copied into the dll with 32 new icons (0x20..0x3F; six readers repointed) whose cells lie in the empty bottom half of the icon atlas (fontdata_ex.bin entry 0), written with LockRect at mip levels 0..3 only where that half is still empty or ours (a texture pack's art there is left alone and names are shown). The PC port never linked that atlas to its texture (every inline icon drew untextured); Refined links it when the record is exactly the stock one. Glyphs are 24 texels in 32-texel cells so they fit the row pitch; PlayStation Create / Share / Options and numbered buttons stay text. `[Input] PadGlyphs` (1). Art bake: `tools/gen_glyphs.py` (pure Python, deterministic) -> `src/glyphs_data.h`. Plan / reviews: `staging/button_glyphs/`.
- v3.10.0 (2026-11-14, main rig; installed md5 3fe0572c; tested in game): **Button Config shows readable pad names.** Option 2 > Button Config named pad bindings "Button04", "Ana Y-", "Pov U"; the row draw's table reader (0x51784B) now points at Refined's names for the connected pad family (`[Input] PadNames` = Auto / Xbox / PlayStation / Nintendo / Generic; Auto = Raw Input pads that GOG's goginput.ini remaps, or XInput; mixed families -> Generic). Also fixed: buttons 16-30 were labelled one too high and button 31 read "Move Forward"; the pad column moved from x 394 to 376 so long names fit; the screen's "Default" now sets GOG's own pad layout (it used old PS2-adapter values). Glyph icons are a later step. Plan / RE / reviews: `staging/button_config/`.
- v3.9.0 (2026-11-14, main rig; installed md5 bdc848a4; user-confirmed in game): **Eileen's outfit engine is built in.** The cheat table's Eileen Outfit v4 (entry 7100) is translated into `src/eileenoutfit.inc` at the same 9 sites (file-id remap 0x57342F / 0x5733F0, world list 0x4F3490, room loader 0x4F3514, model build 0x445BDB, her task 0x44ADE0, cutscene ids 0x4F1C16, cloth 0x4F2100, slot load 0x4FC62A); Playable Eileen's stage-list stubs at 0x4F3496 coexist as with the table. The Extra Menu's Eileen row (Default / Dress / Nurse) now works without Cheat Engine. The walking companion changes at once (`Instant`); room-scene Eileens (e.g. the Hospital bed, stage 7 room 10) change at the next room load. `[EileenOutfit]` keys. The table's 7100 stays off when Refined owns it (backup `SILENT HILL 4.CT.bak-before-refined-outfit`). Plan / reviews: `staging/eileen_outfit/`.
- v3.8.0 (2026-11-14, main rig; installed md5 307648cf, tested in game without Cheat Engine): **Save Banks are built in.** The cheat table's Save Banks v7 (entry 6040) is translated into `src/savebanks.inc` at the same 8 sites (save path 0x407D2D, catalog read 0x56F158 / 0x4FBEB0, catalog write guard 0x4FBDC0, list input 0x570F30, list draw 0x56FF20, list bar 0x56FDA0, delete 0x56F440). Bank 1 = `save\sh4.sav`, bank N = `save\sh4_bankN.sav` (same files as the table). Save and load lists show "Q/E L1/R1: Bank N"; Q / E / L1 / R1 switch at once. Before the first delete in a bank its file is copied to `save\backup\<file>.<YYYYMMDD-HHMMSS-mmm>`. Option 6 gets Save Banks (Off / On) and Save Bank (1-99, "-" while Off); both apply at once and follow the v3.5.1 rules. Not ported: the table's extra delete inputs (the save list's own Del still deletes). The cheat table stays off for 6040 / 6041 when Refined owns banks (table backup `SILENT HILL 4.CT.bak-before-refined-savebanks`). Plan / reviews / test: `staging/save_banks/`.
- v3.7.0 (2026-11-14, main rig; installed md5 6a6422b3, tested in game without Cheat Engine): **the pause menu's Extra Menu is built in; Option 6 (Extra Menu) switches its rows.** The cheat table's Pause Menu+ v11 (entry 6017) is translated into `src/extramenu.inc` at the same 8 sites (pause draw 0x4F8A30, mouse 0x4F8F2E / 0x4F8F5D, Down 0x4F8FAC, confirm 0x4F8FE9, cancel 0x4F8EC1 / 0x4F8ED3, item box 0x512235); its engine runs in the 0x4EF982 dispatcher shared with Quick Save. Rows: Storage Chest, Save Game, Load Game, Quick Save (Refined's disk quick save, inside the pause), Quick Load, Eileen outfit (only while the cheat table's Eileen Outfit hands its API through the new export `SH4R_Extra`), Back; the Playable Eileen row through its SH4PE_Menu export. Option 6 rows follow the v3.5.1 rules. `[ExtraMenu]` keys. The cheat table now recognises Refined: Pause Menu+ and its row switches stay off quietly (table backup `SILENT HILL 4.CT.bak-before-refined-extramenu`). Save Banks stay in the table (Stage B). Plan / RE / reviews: `staging/extra_menu/`.
- v3.6.0 (2026-11-14, main rig; installed md5 3d86a6a4, tested in game): **Quick Save (F5) / Quick Load (F9), kept after a restart.** The game's own snapshot (0x4FC0E0, a full save-slot image) is written with a 64-byte header to `save\quick\qs1..3.bin`: three rotating slots, a new save replaces an invalid or the oldest one, written to a temp file and renamed, "Quick saved" shown only when the file is on disk. F9 loads the newest valid one through the title-Load path (the cheat table's sa_restart, ported). Guards refuse menus / overlays, cutscenes, interactions, doors, fades, file loads, message boxes, death, Henry busy, the Building World elevator ride, the final stage 9, the hole tunnel, the Wall Man fight room (stage 0x0B room 7), the Subway Wall Men room, Room 302 views. Not with Ctrl / Alt / Shift (the cheat table's Teleport moved to Ctrl+F5 / Ctrl+F9). Hook: 0x4EF982 (first call of the game tick); keys polled from the HUD hook. `[QuickSave]` keys. After a quick load the title's Continue resumes the loaded game. Plan / RE / reviews: `staging/quick_save/`.
- v3.5.2 (2026-11-14, main rig; installed md5 8a2dcfc5, tested in game): **save titles name the world the save was made in.** The user: saving outside Room 302 named the save after the last world ("every save after the Apartment World is Return from Apartment World"). The slot title is a code picked at save time by 0x4D03C0, which only looks at how Henry last came back to Room 302; the hook on its only call (0x56F76F) asks the game's own 0x4D02E0 with the current stage [0xFD5A90] / room [0xFD5A94] in a world (stages 2-8, 11) and keeps the stock answer in Room 302, the hole tunnel, the final stage or anywhere without a title. In game: a save at stage 11 room 5 is "Return from Below Building World" (stock: "Return from Apartment World"); a Room 302 save keeps its stock title. `[Saves] WorldTitles=0` turns it off. Existing slots keep their titles until saved again. Plan / RE / review: `staging/save_names/`.
- v3.5.1 (2026-11-14, main rig; tested in game with v3.5.2): **all Refined rows behave like vanilla rows.** 1st / 3rd Person FOV, Frame Rate and Item Shine are compared with their values when Options opened: yellow when changed, the exit asks "Do you want to change the options?", Yes keeps, No puts them back (ini included; hook on the discard's `call 524320` at 0x526B8D). An Item Shine change typed into the ini from outside while Options is open becomes the new baseline.
- v3.5.0 (2026-11-14, main rig, session 9b; installed md5 79d6b9b7, agent-tested in game: `staging/options_pages/live/RESULTS.md`): **Options 4 (Presentation) and 5 (Gameplay); Options 1-3 stock again.** The user: move our settings out of the stock pages. Option 1 / 2 / 3 show the stock rows only (Resolution keeps its six sizes per shape: row 0's value table 0x654CCC). New Option 4 (Presentation): Display Mode, Monitor, Aspect Ratio, 1st Person FOV, 3rd Person FOV, Frame Rate (renamed from FOV First / Third Person). Option 5 (Gameplay): Item Shine. Option 6 (Extra Menus) is defined but not in the page cycle until it has rows. The menu object only has 3 page widgets, so the pages are virtual: logical page L in physical slot L mod 3, the target slot refilled just before each slide (free 5521E0, init 5521B0, rects 5525D0); hooks 525B7A (switch), 526439 (slide commit), 5262B2 (mode-2 guard), 523E4B (init: stock pages, Option 1); the 13 stock page checks read `g_stockView` (7 on the new pages). Aspect / Display Mode / Monitor changes still raise the exit dialog through the Resolution row's change test (523AA0). Changed rows are coloured per page (the row draw's call to 523AA0 is answered for the page in that slot; found in the in-game test). Ini keys unchanged. Plan, reviews and proof: `staging/options_pages/` (claudex-loop: plan APPROVED by Codex in round 4; two fresh Codex inspections, 2 low findings fixed, 1 rejected with disassembly evidence).
- v3.4.0 (2026-11-10, main rig): **`[Textures] Pool`.** 8x replacement textures (11-22 MB each) were MANAGED, so each also cost its full size in the 2 GB address space (913 MB peak in the user's log). `Pool=1` creates them in D3DPOOL_DEFAULT (SYSTEMMEM staging texture + UpdateTexture, staging released) and registers them in the game's own object list as 0x417480 does; `Pool=0` (default) is v3.3.5. Device reset (static RE, `staging/texpool/REPORT.md`): the game's only Reset is 0x402CD0 (lost device from the main tick 0x41507E, size / mode re-apply from 0x4149B5); before it, 0x417680 Releases every DEFAULT texture in its lists 0xED5774 / 0xED57B4 and erases the node but leaves the record's pointer, and GOG's wrapper (ori_d3d8.dll 1.0.0.6361) remakes the D3D9 side of every DEFAULT texture that is still alive, empty. Hooks at 0x402E17 (an extra reference on each live DEFAULT replacement over the game's release) and 0x402E2E (after Reset: list nodes back, every texture refilled from its file; on failure a MANAGED copy of the file, else the stock texture from the bank record, so no record points at a released texture; after a failed Reset all of them become MANAGED and Pool is off for the session). The summary line names the pool; each reset logs a `textures: device reset N:` line. Not yet seen in game.
- v3.3.5 (2026-11-10, main rig): **Item Shine; pickups, pause, companions; FOV First Person 100-120; Room 302 views.** (1) "Item Sparkle" is called "Item Shine" in Options, the ini and here; the keys are `[Items] Shine*`, and an old `Sparkle*` key is converted once (at start, and when the ini changes while the game runs; the old key wins, so a rollback to v3.3.4 and back keeps the last value). New ini files also get the `[Items]` comments. (2) Pickups: taking an item runs the generic pickup event in game phase 0 with the HUD gate closed (0x4D06EF -> 0x4F5090, types 4 and 7), the "got it" message box, and only then the taken bit (0x4D1180 -> 0x4F3A90 at 0x4D11B9). v3.3.4 stopped at the closed HUD gate, so every shine vanished mid-flash at the press. Phase 0 now draws whatever the gate says, and an item that disappears while it flashes finishes that flash where it lay. (3) Pause: an overlay request closes the HUD gate and the same frame is copied as the paused picture (0x4F9151 -> 0x55A160(1); frame end 0x55ABF0 -> 0x55A5C0; each overlay frame draws the copy, 0x55AE20 -> 0x55A8C0). That frame is now drawn with the shine, so it stays visible in the paused picture, frozen; the shine clock stops in phase 2 and play goes on from the same point of each flash. (4) The companions Eileen ([0xFCE6B4]) and Cynthia ([0xFD5A50]) are not in the 0x45E760 list the body test used (`ShineDepthTest` stays off): they now hide the shine like the player and monsters (position [[task+0x408]+0x18]+0x10, skipped while hidden, +0xE4 bit 2). (5) FOV First Person offers Default, 100, 105, 110, 115, 120 (older values moved once, see the table). (6) Room 302: while the window look-out (event record 0x69843C), the window examine text (0x61C3FC), the door scope (0x61B790), the story peepholes (0x61B6B8 / 0x61B86C) or the blocked hole (0x61CBF4) run, found in the running event list 0xFD198C or as the look-at target being turned to ([0x13D7B14], [0x13D7B08]), the first-person angle eases to the game's own and back. Static finding: the look-out and peephole views set their own render camera and angle every frame (0x54BE40: 45 deg at 0x54C002; door scope 60 deg at 0x4D848B), so FOV First Person reaches only the views that keep the first-person camera (the turn, the examine text); Hor+ in wide shapes still shows more at the sides of those own-camera views at any FOV setting. No new hook: the guard runs from the HUD call hook 0x4EFBFD. Not yet seen in game.
- v3.3.4 (2026-11-09, main rig): **sparkle self-check.** v3.3.3 still drew no sparkle in the user's session (stage 5 room 18: the items that were flashing were all counted off screen). Every `items:` log line is now followed by `items: check:`, which gives the viewport, where Eileen's chest projects, the counts too far / between flashes / behind the camera, and each item's screen spot, distance and w. The full Room 302 AI texture pack (598 keys, 4x) is installed.
- v3.3.3 (2026-11-09, main rig): **sparkles draw again; characters in front hide them.** The user: "Items are currently failing to sparkle at all with setting On. Even with SparkleDepthTest=0." The log shows the whole session ran with `SparkleDepthTest=1` (the ini was edited after the game closed): v3.3.2's depth-buffer test hid every sparkle (inferred depth mapping or buffer state wrong). It is now off by default and experimental. `SparkleBodies` (1) instead tests each sparkle against upright capsules (feet to 330 up, radius 45) of the player and every actor of the room list (0x45E760, position [[actor+0x408]+0x10]) that are nearer to the camera. `[Items]` is read again whenever SH4Refined.ini changes (checked once a second). The item log line also gives the frame's outcome (drawn, behind walls, behind characters, off screen), every 30 s while items are near.
- v3.3.2 (2026-11-09, main rig): **Item Sparkle hides behind Eileen and props, and flashes instead of shining.** The user (screenshot: sparkles drawn over Eileen): "prevent the effect from rendering through objects like Eileen" and "make it flash every ~7 seconds for about ~2 seconds". Each sparkle now carries the depth the game's world sprites get (projected GS z through the native 2D constants, c2.z = 1/2^24; the 3D pass projects with 0x41D510, the same screen matrix as 0x41D4C0) from a point 40 units toward the camera, and is drawn with ZENABLE / LESSEQUAL and no depth writes. Each item flashes on its own moment of a `SparkleEvery` (7 s) cycle for `SparkleFor` (2 s): a sine envelope, the star growing and turning a quarter. New keys `SparkleDepthTest` (1), `SparkleEvery`, `SparkleFor`.
- v3.3.1 (2026-11-09, main rig): **Item Sparkle crash fixed; its row moved to Options > Others.** The user: "Item sparkle crashes the game". v3.3.0 called IDirect3DDevice8 vtable 84 / 85 as Set / GetPixelShader; they are GetStreamSource / SetIndices (the pixel shader pair is 88 / 89, as `interp.c` lists). Handing SetIndices a stack address corrupted the game's vertex buffers: the crash at 0x415F0B (Lock through a freed VB of the ring 0xF3D9A8), right after the pass's own first fault. Fixed, and stream 0 is now saved and put back (D3D8 DrawPrimitiveUP clears it); the fault log names the address. The user: "Move item sparkle to the 3rd option (others) menu": page 2 gets a writable copy of its table (0x654E50) with Item Sparkle as row 7 and Exit at 8 (count 0x65503C / 0x655048, Exit row 0x65506C, tables 0x655060 / 0x65507C / 0x655088), rows 28 apart; page 0 is back to its v3.3.0 rows without it.
- v3.3.0 (2026-11-09, main rig): **FOV First Person / FOV Third Person, Item Sparkle, texture packs.** (1) The user: "Split Field of View option into FOV first person and FOV third person". The FOV setter 0x4F70A0 now looks at its caller: Room 302's first-person camera (0x500829 / 0x500B9E, 55 deg vertical) uses `FOVFirstPerson`, the world rig (0x50629D) `FOV`; two Options rows. `FOVFirstPerson` starts as a copy of `FOV`. (2) The user: a Resident-Evil-style sparkle on items in the world. `items.inc`: every frame of gameplay with the HUD allowed, the room's type-4 (item) and type-8 (memo) objects whose enabled bit is set (the game's own "visible and takeable" test: story flags, difficulty, taken bit, memo flag) get an additive star drawn with the game's device at the HUD call 0x4EFBFD, projected with the game's 0x55BF50 / 0x421820, hidden behind walls by the camera collision query 0x561CD0, faded beyond `SparkleRange`. Not in Room 302. Options > Others > Item Sparkle (v3.3.1); `[Items]` keys. Research: `staging/item_sparkle/RE.md`. (3) The `[Textures]` hook of the 3.2.4-texpack prototype is part of the release (off by default; `CModding/SH4HDTextures/texpack/REPORT.md`). In-game behaviour of (1) and (2) not yet seen.
- v3.2.4 (2026-11-09, main rig): **wall shadows and other world effects stay on the walls in wide shapes.** The user: with an Aspect Ratio above 4:3 "enemy wall decals like the ghost portals and leech shadows ... hover off the walls". These effects are projected on the CPU through the (Hor+) world camera (0x55BF50, 0x468560 and helpers) and drawn through the flush 0x564210 in shader space 0, which Menus43 draws with the 4:3 interface constants: every vertex was pulled toward the middle by 1 / S. 23 more flush call sites now use the game's own constants (section "v3.2.4 WORLD EFFECTS", each checked for `call 564210` at start): the Tremer wall shadow 0x45F3F5, the Water Prison type-01 ribbon 0x45F1C5, Wall Man quads 0x46064D / 0x4607A8, the Room 302 wall ghost 0x46185D / 0x461BB7, flames 0x460B04 / 0x460D66, eleven particle effects in 0x430000-0x43D000 (+ 0x4337BD's full-canvas strips), the SMG muzzle flash 0x445461 and event effect 0x54DAC3 / 0x54DEF1. 4:3 unchanged (S = 1); GOG's own 16:9 sizes and Menus43=0 never had the offset.
- v3.2.3 (2026-11-07, main rig): **Holy Candle crash at 60+ fps fixed.** Setting a candle down in a world crashed at 0x55C3B4. The placement handler (state 106, 0x540110) acts on the EXACT clip frame 28 (`cmp eax,edi; jne` at 0x54024D): it places the candle and frees the candle object 0x10A40B0. Clip time runs in 30 Hz frames, so at N fps frame 28 lasts N/30 ticks, and the second tick read the freed NULL object. A latched hook (hkCandlePlace, true-60 install) now fires the action once per placement and never with a NULL object. It is the only exact-frame test on a player clip in the exe (0x417F50 + cmp/je|jne scan); the four 30-fps target frames were already in kT60Bytes.
- v3.2.2 (2026-11-07, main rig): **Options > Monitor names screens by place.** The user has two screens and the row showed "Display 3": Windows numbered them DISPLAY2 / DISPLAY3 and the row used that GDI number. The list is now sorted left to right, the primary reads "Main Display" and the others "Display n" by place; the choice is still found by device path, and a hand-typed Monitor=n still means DISPLAYn.
- v3.2.1 (2026-11-06, main rig): **the weapon ropes step at 30 Hz.** The user at 60-180: the chain and purse teetered
  and spun from her idle and breathing. v3.2's d^s and g x s^2 are right, but the stock rope is calm mainly because the
  length projection after each Verlet step (0x443EB0) removes energy in proportion to the angle swept per tick, and
  that fades as dt shrinks (live at 180: chain tip 40 deg mean, 1225 u/s against the hand, with her standing still).
  `RopeCall` replaces the `call 0x443FF0` at 0x4445A3 (purse) and 0x4449DF (chain). Above 30 the stock solver runs only
  on 30 Hz gate ticks, with the stock constants, from the mod's copy of the rope. Every tick draws
  lerp(from, pos, g_gateAcc / rate) moved with the hand. The purse's wall push and its node-2 clamp are carried into
  the copy. hkRopeDamp / hkRopeSag are installed only with hidden `RopeStep30=0`. Simulated on the recorded hand path
  (Playable Eileen `Notes/session8/framerate_bugs.md`), the drawn rope at 60 / 120 / 180 matches stock 30 (chain 11.1
  deg / 247 u/s, purse 6.9 / 50). Merged on the main rig from the shared v3.2 source (v1.8 files in
  `history/main_rig_v1.8/`); the unmodified v3.2 rebuilds to the shipped code byte for byte.
