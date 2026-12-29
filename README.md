# SH4 Refined

**Current version: v3.101.0 (new, not yet tested in game; the last tested version is v3.90.0)**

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
- **Your own content.** Put your own pictures, textures and fonts in `SH4Refined\custom\`.

<p align="center"><img src="docs/images/screen_effects.png" alt="One scene with no filter, Night Vision, Thermal and Spirit Vision" width="100%"></p>

The same moment with no filter, Night Vision, Thermal and Spirit Vision. The ghost gives no heat, so Thermal does not
show it.

Every option is described in the [full README](docs/FULL_README.md).

## Install

1. Close the game. Download the zip from the [Releases page](https://github.com/Gear2ndGandalf/sh4-refined/releases)
   and unpack all of it.
2. Open the `SH4Refined-v<version>` folder and double-click `Install SH4 Refined.cmd`. It finds the game and backs up anything it replaces.
3. Start the game and open Options.

To update, do the same with the new zip, or run `SH4Refined\Tools\Update SH4 Refined.cmd` in the game folder. Your
settings and saves stay. To remove the mod, run `SH4Refined\Tools\Uninstall SH4 Refined.cmd` in the game folder. Installing by hand and the file list: [docs/INSTALL.md](docs/INSTALL.md).

**You need** Silent Hill 4: The Room from GOG (the December 2025 build) and Windows 10 or 11. Other versions of the
game are not supported: the mod checks the game first and leaves a feature off when something differs. The included
dgVoodoo2 renderer is optional and needs a Direct3D 11 graphics card.

## What's new

<!-- whats-new:start -->
**v3.101.0** makes HD pictures in video memory work with dgVoodoo2 too, and saves the game's memory when it runs short.

**HD textures and memory**
- `[Textures] Pool=1` (HD pictures in video memory only) now also works with dgVoodoo2, where it was ignored before. In Room 302 with a 4096 texture pack that leaves about 500 MB more of the game's 2 GB free. The default stays 0; set it in `SH4Refined.ini` if you use a large texture pack.
- When memory runs short, HD pictures load at half or quarter size, or the game's own picture is used, instead of risking a crash. While there is room, nothing changes. With `Pool=0` beside dgVoodoo2 memory often runs short in Room 302, so a large pack may look softer there than before; `Pool=1` avoids that. The hidden key `[Textures] KeepFreeMB` says how much stays free; 0 turns it off.
- After a change of resolution or display mode that fails at first, the HD pictures come back with the next try, and no picture stays black.
<!-- whats-new:end -->

Older versions are in the [changelog](CHANGELOG.md).

## Good to know

- Settings are in `SH4Refined\SH4Refined.ini`. The log is `SH4Refined\logs\SH4Refined.log`. Your saves stay in `save\`.
- Custom content: the how-to is `SH4Refined\data\custom_example\README.txt` in the zip. Choose a pack under
  Options > Gameplay > Custom Content.
- SH4 Refined works with or without the separate Playable Eileen mod.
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
