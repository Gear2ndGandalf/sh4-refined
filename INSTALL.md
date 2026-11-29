# Installing SH4 Refined

You need **Silent Hill 4: The Room from GOG** (GOG v7, `SILENT HILL 4.exe` md5 `15a85581eca3d0664089c440b0acada1`).
GOG Galaxy installs it to `C:\Program Files (x86)\GOG Galaxy\Games\Silent Hill 4` unless you chose another folder.

## What is in `Install\`

| File | What it is | Needed? |
|---|---|---|
| `winmm.dll` | SH4 Refined v3.63.0 (md5 `E8370D133233950593D9004593FD592B`; not yet play-tested) | yes |
| `fonts\` | the HD menu font sheets (EB Garamond, Cormorant Garamond, Crimson Text) and their OFL licences | for the Menu Font row |
| `SH4Refined_preview_stock.dds` / `.heat` / `.spirit` / `.cold` | the picture behind the Effects pages (Effects > Preview Stock, and on the title menu): the author's own in-game screenshot (F7) of Eileen with a victim behind her, and its three layers: Thermal Vision's heat, Spirit Vision's glow and fires, and the picture without its ghost for Thermal Vision (`.cold`) | for the Effects preview |
| `SH4Refined\widescreen\` | the Wide Art pack (v3.63.0): `manifest.tsv` and one `.dds` per picture; 38 pictures (title, Options, Game Over, save, memos and more), widened so a wide screen shows more of it instead of black sides (Display > Wide Sides: Wide Art) | for Wide Art |
| `d3d9.dll` | dgVoodoo2 2.87.6 by Dege, its `MS\x86\D3D9.dll`, unchanged (md5 `CAA75C55D9B3121D17433BD3B38C7BB2`) | optional renderer |
| `dgVoodoo.conf` | dgVoodoo2 settings for SH4 ("Direct3D 11", the default) | with `d3d9.dll` |
| `dgVoodoo_variants\` | the settings the Renderer row switches between (Direct3D 11, Direct3D 11 16-bit, Direct3D 12, Stock) and `manifest.csv` with their md5s | with `d3d9.dll` |

**Not included, because they belong to the game:** GOG's `d3d8.dll` and `ori_d3d8.dll` (GOG's DirectX 8 wrapper),
`dinput8.dll`, `dxcfg.exe` / `dxcfg.ini` and every other file of the game. Keep them as GOG installed them; SH4
Refined and dgVoodoo2 work on top of them.

## Install

1. Close the game.
2. Copy everything inside `Install\` into the Silent Hill 4 folder (the folder with `SILENT HILL 4.exe`). Say yes to
   replace.
   - Without the dgVoodoo2 renderer (Steam Deck / Linux, an older graphics card, or your own dgVoodoo2 setup): copy only
     `winmm.dll`, the `fonts` and `SH4Refined` folders and the four `SH4Refined_preview_stock` files.
3. Start the game. On the first start SH4 Refined writes `SH4Refined.ini` (all settings) and `SH4Refined.log`.
   The rows are on six Options pages: Display, Controls, Interface, Sound, Effects and Gameplay (the strip under the
   title names them; click one to go there). Blue rows with an arrow open a folder (for example Effects > Shadows).

Notes:
- If you used **SH4Windowed.asi** (with Ultimate ASI Loader), remove `scripts\SH4Windowed.asi` first; SH4 Refined
  does the same and stays inactive while that one is loaded. Its `scripts\SH4Windowed.ini` values are imported once.
- With **Playable Eileen**, use plugin v0.82 or later (older versions have their own windowed mode, and SH4 Refined
  then stays inactive). v1.24.0 or later follows Omni-Directional Movement.
- V-Sync, anti-aliasing and anisotropic filtering are set in GOG's own tool (GOG Galaxy > Manage > DirectX Settings);
  SH4 Refined does not change `dxcfg.ini`.
- A Renderer change applies at the next game start. The row is greyed out when `d3d9.dll` or the variants are missing.

## Files SH4 Refined writes

- `SH4Refined.ini`, `SH4Refined.log`, `SH4Refined.prev.log` next to the game.
- `preview.dds`: the paused scene for the Effects pages (saved at the first pause in gameplay).
- `SH4Refined_preview_mine.dds` / `.heat` / `.spirit` / `.cold`: your own preview picture, saved with F7 (Preview Stock
  shows it; hold F7 2 s to go back to the shipped picture, which keeps your set as `SH4Refined_preview_mine_old.*`). The
  game never writes the `SH4Refined_preview_stock` files, so an update never replaces your picture.
- Quick saves in `save\quick\` (`qs1.bin` .. `qs3.bin`); Save Banks 2 to 99 as `sh4_bankN.sav` (bank 1 is
  the game's own `sh4.sav`).
- The Renderer row copies one file of `dgVoodoo_variants\` over `dgVoodoo.conf` (written as `dgVoodoo.conf.new` first
  and checked); it never touches `d3d9.dll`.

## Uninstall

1. Close the game.
2. Delete `winmm.dll`, the `fonts` folder, the `SH4Refined\widescreen` folder and the `SH4Refined_preview_stock` files (`.dds`, `.heat`, `.spirit`, `.cold`). If you installed the renderer, also delete `d3d9.dll`, `dgVoodoo.conf`
   and the `dgVoodoo_variants` folder.
3. If you like, delete `SH4Refined.ini`, `SH4Refined.log`, `SH4Refined.prev.log`, `preview.dds`, `SH4Refined_preview_mine*`, `save\SH4Refined_pins.dat` and (if present) `SH4Refined.muted`.

Your saves stay and load in the stock game. Two things to know: a Blood Colour other than Red / Green / Purple shows
a wrong colour in the stock game until you set Blood Colour there again; saves in Save Banks 2 and up and the quick
saves are only reachable with SH4 Refined.

## Updating

Close the game and copy the new `Install\` over the old files. Your `SH4Refined.ini` is kept.
