# SH4 Refined

**Current version: v3.91.0 (new, not yet tested in game; the last tested version is v3.90.0)**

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
**v3.91.0** brings a true Darkness with a Lantern, repairs See Through Walls and Low Mist, and adds a floating menu with 13 tabs and new cheats.

- Darkness is new: what no lamp, candle or window lights sinks towards black, people and items too. Its step Pitch Black takes away all the light of the rooms and the Bloom. If you had Darkness on, the picture will look different.
- The Lantern gives you a small light at your side while Darkness is on, and it throws your shadow.
- See Through Walls works like the one in the Cheat Table: no parts of a room vanish or flicker, and there is no dark oval.
- Low Mist no longer follows you up and down stairs, and no longer goes flat when a low camera looks up.
- The floating menu has a new layout with 13 tabs, a Menu Size row, and many settings that were only in Options.
- New optional cheats, such as Safe Room 302, Hold to Fire, Enemy Size and Choose Ending, and new HUD looks and cursor colours.
- Not yet tested in game. The last tested version is v3.90.0.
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
