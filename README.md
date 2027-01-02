# SH4 Refined

**Current version: v4.9.0 (new, not yet tested in game; the last tested version is v4.6.0)**

<p align="center"><img src="docs/images/header.png" alt="SH4 Refined" width="100%"></p>

SH4 Refined is a fan-made mod for the GOG PC version of **Silent Hill 4: The Room**. It adds windowed and
widescreen modes, 60 fps, screen effects and a lot of gameplay options, all in the game's own Options menu.

It is one `winmm.dll` and one `SH4Refined\` folder in the game folder. The game's exe and data files are not changed.

**[Download the latest release](https://github.com/Gear2ndGandalf/sh4-refined/releases/latest)**

> Unofficial fan mod. Not affiliated with or endorsed by Konami or GOG. You need your own copy of the game.

## What it does

- **Window and widescreen.** Windowed or borderless, on any monitor, from 4:3 up to 32:9 with a wider 3D view.
- **60 fps.** A true 60 frames per second, or frame interpolation if you prefer.
- **Screen effects.** Noise, CRT, Old Film, Night Vision, Thermal and Spirit Vision, bloom, depth of field.
- **Softer shadows** and an **HD menu font**, with a tidier Options menu in six pages.
- **Better controls.** The left stick walks at any angle and speed. Button prompts match your pad.
- **Better sound.** Headphones and surround modes, room reverb, and the game no longer crashes when your
  headset switches off.
- **Gameplay options.** All optional: enemies that return or follow you, health bars, Ghost Teleport, Echo Doubles
  and many more.
- **Randomizer.** Items, weapons and enemies, with weights you set and a seed you can replay.
- **Quality of life.** Quick Save and Quick Load, up to 99 save banks, a pause menu with the item box.
- **Menus in eight languages.** English, Dutch, French, German, Italian, Portuguese, Russian and Spanish (the seven
  translations are first drafts; corrections are welcome).
- **Your own content.** Put your own pictures, textures and fonts in `SH4Refined\custom\`.

<p align="center"><img src="docs/images/screen_effects.png" alt="One scene with no filter, Night Vision, Thermal and Spirit Vision" width="100%"></p>

The same moment with no filter, Night Vision, Thermal and Spirit Vision. The ghost gives no heat, so Thermal does not
show it.

Every option is described in the [full README](docs/FULL_README.md).

## Install

1. Close the game. Download **Base** (`SH4Refined-v<version>.zip`) from the [Releases page](https://github.com/Gear2ndGandalf/sh4-refined/releases)
   and unpack all of it.
2. Open the `SH4Refined-v<version>` folder and double-click `Install SH4 Refined.cmd`. Its window finds the game and shows
   the parts: tick what you want and choose **Install**. Anything it replaces is backed up. The other parts are
   downloaded only when you tick them.
3. Start the game and open Options.

| Download | What it is | Needed? |
|---|---|---|
| **Base** (`SH4Refined-v<version>.zip`) | the mod, its installer and the menu languages | yes |
| **Tools** (`SH4Refined-Tools-v<version>.zip`) | SH4 Content Manager and SH4 Texture Studio, for your own pictures and packs | no |
| **Playable Eileen** (`Playable-Eileen-v<version>.zip`) | play the whole game as Eileen Galvin | no |
| **HD Textures** ([a release of its own](https://github.com/Gear2ndGandalf/sh4-refined/releases/tag/hd-textures-v1.0.0), 2 zips, 2.6 GB) | rooms redrawn in high resolution: Room 302 and the first part of the subway | no |

To update, run `Install SH4 Refined.cmd` again and choose "Check for updates", or run
`SH4Refined\Tools\Update SH4 Refined.cmd` in the game folder. Your settings and saves stay. Each part can be added or taken
out by itself. To remove the mod, run `SH4Refined\Tools\Uninstall SH4 Refined.cmd` in the game folder. Installing by hand and the file list: [docs/INSTALL.md](docs/INSTALL.md).

**You need** Silent Hill 4: The Room from GOG (the December 2025 build) and Windows 10 or 11. Other versions of the
game are not supported: the mod checks the game first and leaves a feature off when something differs. The included
dgVoodoo2 renderer is optional and needs a Direct3D 11 graphics card.

## What's new

<!-- whats-new:start -->
**v4.9.0**: separate downloads and an installer with a tick for each part. New, not yet tested in game.
- Base, Tools, HD Textures and Playable Eileen are downloads of their own; Base alone is enough to play.
- Add, update or take out each part by itself.
- The installer checks for updates when you ask it to.
- New and optional: Room 302 and the first part of the subway, redrawn in high resolution.
- The game itself plays as in v4.8.0.
<!-- whats-new:end -->

Older versions are in the [changelog](CHANGELOG.md).

## Good to know

- Settings are in `SH4Refined\SH4Refined.ini`. The log is `SH4Refined\logs\SH4Refined.log`. Your saves stay in `save\`.
- Custom content: the how-to is `SH4Refined\data\custom_example\README.txt` in the zip. Choose a pack under
  Options > Gameplay > Custom Content.
- Want to play as Eileen? [Playable Eileen](https://github.com/Gear2ndGandalf/sh4-playable-eileen) is a separate mod. SH4 Refined
  works with or without it, and its installer can download and install it for you (from v3.112.0).
- Building it yourself: Visual Studio 2022 with the C++ desktop tools, then `build.cmd`. Notes are in the
  [full README](docs/FULL_README.md#build).

## Credits

SH4 Refined is by Gear2ndGandalf, built with Claude Code (Anthropic) and reviewed with OpenAI Codex.

Thanks to Konami and Team Silent for the game, GOG for the PC release, Dege for dgVoodoo2, ThirteenAG, vallfrr,
Kenney, the authors of EB Garamond, Cormorant Garamond and Crimson Text, and the SH4 decompilation project.

Thank you to the QA testers: Perfect End Strange, Lexzeyfer, Prime and EliParker28.

The full list is in [CREDITS.md](CREDITS.md).

## Licence

SH4 Refined's own code and files are [MIT](LICENSE). Third-party files keep their own licences
([THIRD-PARTY-NOTICES.txt](THIRD-PARTY-NOTICES.txt)). Silent Hill is a trademark of Konami. The only pictures from the
game in this repository are the author's screenshot used as the backdrop of the Effects pages
(`packaging\game\SH4Refined\data\preview\`; the picture under What it does is made from it) and the Wide Art pack (`packaging\game\SH4Refined\data\widescreen\`), which holds 45
of the game's full-screen pictures widened for wide screens.
