# Installing SH4 Refined

You need **Silent Hill 4: The Room from GOG** (GOG v7, `SILENT HILL 4.exe` md5 `15a85581eca3d0664089c440b0acada1`).
GOG Galaxy installs it to `C:\Program Files (x86)\GOG Galaxy\Games\Silent Hill 4` unless you chose another folder.

From v4.9.0 SH4 Refined comes in parts, each a download of its own on the [Releases page](https://github.com/Gear2ndGandalf/sh4-refined/releases):

| Download | What it is | Needed? |
|---|---|---|
| **Base** (`SH4Refined-v<version>.zip`) | the mod, its installer and the menu languages | yes |
| **Tools** (`SH4Refined-Tools-v<version>.zip`) | SH4 Content Manager and SH4 Texture Studio, for your own pictures and packs | no |
| **Playable Eileen** (`Playable-Eileen-v<version>.zip`) | play the whole game as Eileen Galvin | no |
| **HD Textures** ([a release of its own](https://github.com/Gear2ndGandalf/sh4-refined/releases/tag/hd-textures-v1.0.0), 2 zips, 2.6 GB) | rooms redrawn in high resolution: Room 302 and the first part of the subway | no |

Download **Base**. Its installer fetches the other parts for you when you tick them. To install them without the internet on
that PC, put their zips beside the unpacked Base folder (no need to unpack them).

Download `SH4Refined-v<version>.zip` from the [Releases page](https://github.com/Gear2ndGandalf/sh4-refined/releases)
(from v3.66.0 the built `winmm.dll` is only there, not in the repository) and unpack the whole zip anywhere, for example
your Downloads folder. Keep its folders together.

## What is in the zip

The zip unpacks to one folder, `SH4Refined-v<version>\`, with three items:

| File or folder | What it is |
|---|---|
| `Install SH4 Refined.cmd` | the installer: double-click it |
| `README.txt` | the short install guide, with this version's `winmm.dll` md5 |
| `files\` | everything else, below |

Inside `files\`:

| File or folder | What it is |
|---|---|
| `SH4Refined-Setup.ps1` | the setup window (the `.cmd` opens it); it only asks and shows |
| `Install-SH4Refined.ps1` | the script that does the work, for the window and for the text mode |
| `payload.manifest.csv`, `known_md5.csv` | the md5 of every file of the package, and of every file SH4 Refined shipped before (the installer checks both) |
| `Game folder files\` | everything that goes into the Silent Hill 4 folder (table below) |
| `Optional - Renderer (dgVoodoo2)\` | `d3d9.dll` and `dgVoodoo.conf`, the optional renderer (table below) |
| `Menu languages\`, `languages.manifest.csv` | SH4 Refined's menus in seven languages, which the installer puts in `SH4Refined\custom\`, and the list it checks them with |
| `parts.json` | what the other parts are and how large, for the installer's window |
| `Docs\` | this file, `CHANGELOG.md`, `CREDITS.md`, `LICENSE`, `THIRD-PARTY-NOTICES.txt` |

`Game folder files\` (in the repository: `packaging\game\`, except `winmm.dll`):

| File | What it is | Needed? |
|---|---|---|
| `winmm.dll` | SH4 Refined itself (its md5 is in `README.txt` and `payload.manifest.csv`) | yes |
| `SH4Refined\data\fonts\` | the HD menu font sheets (EB Garamond, Cormorant Garamond, Crimson Text) and their OFL licences | for the Menu Font row |
| `SH4Refined\data\preview\SH4Refined_preview_stock.dds` / `.heat` / `.spirit` / `.cold` | the picture behind the Effects pages (Effects > Preview Stock, and on the title menu): the author's own in-game screenshot (F7) of Eileen with a victim behind her, and its three layers: Thermal Vision's heat, Spirit Vision's glow and fires, and the picture without its ghost for Thermal Vision (`.cold`) | for the Effects preview |
| `SH4Refined\data\widescreen\` | the Wide Art pack: `manifest.tsv` and one `.dds` per picture; 45 pictures (title, Options, Game Over, save, the Map, the Scrap Book tray, key and code pads, memos and more), widened so a wide screen shows more of it instead of black sides (Display > Wide Sides: Wide Art) | for Wide Art |
| `SH4Refined\data\dgVoodoo\` | the settings the Renderer row switches between (Direct3D 11, Direct3D 11 16-bit, Direct3D 12, Stock) and `manifest.csv` with their md5s | with the renderer |
| `SH4Refined\data\custom_example\` | the how-to for your own content (`README.txt`) and examples | no |
| `SH4Refined\Tools\` | SH4 Content Manager, SH4 Texture Studio, Test Live Preview, `Update SH4 Refined.cmd` and `Uninstall SH4 Refined.cmd` | no |

`Optional - Renderer (dgVoodoo2)\` (in the repository: `packaging\renderer\`):

| File | What it is |
|---|---|
| `d3d9.dll` | dgVoodoo2 2.87.6 by Dege, its `MS\x86\D3D9.dll`, unchanged (md5 `CAA75C55D9B3121D17433BD3B38C7BB2`) |
| `dgVoodoo.conf` | dgVoodoo2 settings for SH4 ("Direct3D 11", the default) |

**Not included, because they belong to the game:** GOG's `d3d8.dll` and `ori_d3d8.dll` (GOG's DirectX 8 wrapper),
`dinput8.dll`, `dxcfg.exe` / `dxcfg.ini` and every other file of the game. Keep them as GOG installed them; SH4
Refined and dgVoodoo2 work on top of them.

## Install with the installer

1. Close the game.
2. Double-click `Install SH4 Refined.cmd` in the unpacked zip. The setup window opens. It finds the game (GOG's entry in
   Windows, else the default GOG folder; "Change ..." picks another one) and shows the parts: Base, Direct3D 11 and 12
   (dgVoodoo2), Tools, Playable Eileen and HD Textures. A part that is not beside the installer is downloaded only when you tick it.
3. Choose **Install**. It checks `SILENT HILL 4.exe` and every file of the package, backs up every file it replaces to
   `SH4Refined\data\install\original\<date-time>\` in the game folder, copies SH4 Refined in, reads every file back and writes
   its records to `SH4Refined\data\install\` (what it installed, replaced or kept). If anything fails it undoes its copies. It
   never touches `save\`, `textures\` or your settings. The last page shows any warning; "Details" shows every line.
4. Start the game. The rows are on six Options pages: Display, Controls, Interface, Sound, Effects and Gameplay (the
   strip under the title names them; click one to go there). Blue rows with an arrow open a folder (for example
   Effects > Shadows).

Start the same file again later to check for updates, repair, add or remove parts, or remove everything.

**Without the window:** with anything typed after its name the installer works in a text window, as before v3.123.0. `-Text` does
only that. It also does so by itself when Windows cannot show the window.

Options, typed after the name in a command prompt (`Install SH4 Refined.cmd -WhatIf`):

| Option | What it does |
|---|---|
| `-WhatIf` | shows what it would do and changes nothing (also with `-Uninstall`) |
| `-NoRenderer` | leaves out the dgVoodoo2 renderer (`d3d9.dll`, `dgVoodoo.conf`, `SH4Refined\data\dgVoodoo\`); another mod's `d3d9.dll` stays |
| `-GameDir "<folder>"` | the Silent Hill 4 folder, when it is not found by itself (no backslash at the end) |
| `-Update` | replaces only missing files and SH4 Refined's own files (automatic when an earlier SH4 Refined is found) |
| `-TidyOldLayout` | moves (never deletes) the old copies of SH4 Refined's files that v3.65.0 and older kept in the game folder (`fonts\`, `dgVoodoo_variants\`, `SH4Refined_preview_stock.*`) into `SH4Refined\data\install\original\<date-time>\root\`; without it you are asked (default: no) |
| `-WithTools`, `-WithEileen`, `-WithHdTextures` | adds that part without a question (downloads it when it is not beside the installer) |
| `-NoTools`, `-NoEileen`, `-NoHdTextures` | leaves that part out without a question |
| `-NoBase` | only the parts you name; Base stays as it is |
| `-OnlyHdTextures` | only HD Textures |
| `-Uninstall` | removes SH4 Refined (see Uninstall); with `-ToolsOnly` or `-OnlyHdTextures` only that part |

Good to know:
- **Updating:** choose "Check for updates" in the installer's window, or run `SH4Refined\Tools\Update SH4 Refined.cmd` in the
  game folder: both ask GitHub for the newest versions of the parts you have. Or unpack the new zip and run its
  `Install SH4 Refined.cmd`. Coming from v4.8.0 or older, the first update brings Base only; the Tools and Playable Eileen
  stay as they are until the next check. A file is replaced only when it is missing or
  is a file SH4 Refined shipped (its md5 is in `known_md5.csv`); anything else is left alone and reported.
  `dgVoodoo.conf` is never replaced once it exists (it holds your Renderer choice).
- **Another mod's `winmm.dll` or `d3d9.dll`** (ReShade, DXVK and the like) is backed up and replaced on a fresh
  install, with a warning; `-Uninstall` puts it back. `-NoRenderer` keeps another `d3d9.dll`.
- **"needs administrator rights":** the game folder is write-protected (for example under Program Files). The
  button then says "Install as administrator", and Windows asks you once. You can also copy the files by hand.
- **"SILENT HILL 4.exe has md5 ...":** SH4 Refined works only with the GOG version (v7) of the game.

## Install by hand

1. Close the game.
2. Copy everything inside `files\Game folder files\` into the Silent Hill 4 folder (the folder with `SILENT HILL 4.exe`).
   Say yes to replace.
3. For the renderer, also copy `d3d9.dll` from `files\Optional - Renderer (dgVoodoo2)\`. Copy its `dgVoodoo.conf` only if
   the game folder has none: if there is one already, keep yours (it holds your renderer choice). Without the renderer
   (Steam Deck / Linux, an older graphics card, or your own dgVoodoo2 setup) leave both out.
4. For the menu languages, copy the folders inside `files\Menu languages\` into `SH4Refined\custom\` (leave out one that
   is there already: it may hold texts you changed).
5. Start the game.

Notes:
- If you used **SH4Windowed.asi** (with Ultimate ASI Loader), remove `scripts\SH4Windowed.asi` first; SH4 Refined
  does the same and stays inactive while that one is loaded. Its `scripts\SH4Windowed.ini` values are imported once.
- With **Playable Eileen**, use plugin v0.82 or later (older versions have their own windowed mode, and SH4 Refined
  then stays inactive). v1.24.0 or later follows Omni-Directional Movement; v1.26.1 or later reads
  `SH4Refined\SH4Refined.ini` (older versions read the game folder's old copy, which is no longer updated).
- V-Sync, anti-aliasing and anisotropic filtering are set in GOG's own tool (GOG Galaxy > Manage > DirectX Settings);
  SH4 Refined does not change `dxcfg.ini`.
- A Renderer change applies at the next game start. The row is greyed out when `d3d9.dll` or the variants are missing.

## Files SH4 Refined writes

From v3.76.0 `SH4Refined\` in the game folder holds six items: `SH4Refined.ini`, the `SH4 Content Manager.lnk`
shortcut, `custom\` (your own content, and the seven menu languages), `Tools\`, `data\` (SH4 Refined's own files) and `logs\`.

- `SH4Refined\SH4Refined.ini` (all settings); `SH4Refined\logs\` holds `SH4Refined.log`, `SH4Refined.prev.log`,
  `winmm_start.txt`, older session logs and the diagnostic dump folders (only when asked for).
- `SH4Refined\custom\preview\`: `preview.dds` (the paused scene for the Effects pages, saved at the first pause in
  gameplay) and `SH4Refined_preview_mine.dds` / `.heat` / `.spirit` / `.cold`, your own preview picture saved with F7
  (Preview Stock shows it; hold F7 2 s to go back to the shipped picture, which keeps your set as
  `SH4Refined_preview_mine_old.*`). The game never writes the `SH4Refined_preview_stock` files (in
  `SH4Refined\data\preview\`), so an update never replaces your picture.
- `SH4Refined\data\SH4Refined.muted` (Background Mute).
- The Renderer row copies one file of `SH4Refined\data\dgVoodoo\` over `dgVoodoo.conf` (written as `dgVoodoo.conf.new`
  first and checked); it never touches `d3d9.dll`.
- Quick saves in `save\quick\` (`qs1.bin` .. `qs3.bin`); Save Banks 2 to 99 as `save\sh4_bankN.sav` (bank 1 is the
  game's own `sh4.sav`); `save\SH4Refined_pins.dat`.
- The installer writes its records in `SH4Refined\data\install\` and its backups in `SH4Refined\data\install\original\`.

**Coming from v3.75.0 or older:** the installer and the game (at its first start) move SH4 Refined's files into the places above (fonts, widescreen,
preview, dgVoodoo and custom_example into `data\`, logs into `logs\`, your F7 pictures into `custom\preview\`, the tools
into `Tools\`) and lists what moved in `SH4Refined\data\install\layout.txt`. Nothing of yours is deleted or replaced.
The game still reads files at the old places too.

**Coming from v3.65.0 or older:** the first start copies your `SH4Refined.ini` from the game folder into
`SH4Refined\` once (checked byte for byte) and moves your logs, the mute marker and your F7 pictures there (never over
a file of the same name, never deleting anything). The old `SH4Refined.ini` stays in the game folder for older
versions but is no longer read: edit the one in `SH4Refined\`. If `SH4Refined\` cannot be written (a read-only game
folder), everything stays in the game folder as before and the log says why. Going back to v3.65.0 or older: they
read the game folder's old `SH4Refined.ini` (from before the update; newer changes are not in it).

## Menu languages

From v4.3.0 the installer puts SH4 Refined's menus in Dutch, French, German, Italian, Portuguese, Russian and Spanish into
`SH4Refined\custom\`, one folder each (`German Menus` and so on). The menus stay English until you choose one in the game:
Options > Interface > Menu Words. They are first drafts, written and checked by AI programs and not yet read by native
speakers; corrections are welcome. The floating menu (F8) stays English, and the rows Resolution, Brightness, Gamma,
Vibration, Language, Blood Colour, Subtitles and Exit keep the game's own language.

An update replaces a translation only while it is still the one the installer put there. A text you changed, a folder of
that name that was yours before, and a language you took out stay as they are. `Install SH4 Refined.cmd -NoLanguages` leaves
them all alone.

## HD Textures

Rooms of the game redrawn in high resolution: Room 302 and the first part of the subway; more follow. The pictures go into `textures\` in the game folder. Pictures
of other mods and of Playable Eileen there are left alone. On Windows 10 and newer, Windows keeps them squeezed, so they take
well under half of their size, and the game reads them as before. Where Windows cannot do that, they take their full size and
the installer says so. An update downloads only the zips with new or changed pictures. They need `Pack=1` under `[Textures]` in
`SH4Refined\SH4Refined.ini`: the installer sets it, or asks when you had switched it off.

## Uninstall

With the installer: close the game and run `SH4Refined\Tools\Uninstall SH4 Refined.cmd` in the game folder, or
`Install SH4 Refined.cmd -Uninstall` from the unpacked zip (`-Uninstall -WhatIf` first shows what it would do). It sends the files it installed to the Recycle Bin (only those
whose md5 still matches), puts back what it replaced (from `SH4Refined\data\install\original\`), leaves a `dgVoodoo.conf` that was
there before, asks before removing your settings, logs, preview pictures, sound markers and your own content, and never touches `save\`. The
menu languages go along while nobody changed them; a changed one counts as your own content.

By hand, in this order:
1. Close the game.
2. Delete `winmm.dll` (and `d3d9.dll` and `dgVoodoo.conf` if you installed the renderer).
3. Copy back what `SH4Refined\data\install\original\<date-time>\` holds (the files the installer replaced, such as another mod's
   `winmm.dll` or `d3d9.dll`), if anything.
4. Only then delete the `SH4Refined` folder (it holds your settings and logs too). From v3.65.0 or older there may also
   be `fonts\`, `dgVoodoo_variants\`, `SH4Refined_preview_stock.*`, `SH4Refined.ini` and logs in the game folder.

Your saves stay and load in the stock game. Two things to know: a Blood Colour other than Red / Green / Purple shows
a wrong colour in the stock game until you set Blood Colour there again; saves in Save Banks 2 and up and the quick
saves are only reachable with SH4 Refined.
