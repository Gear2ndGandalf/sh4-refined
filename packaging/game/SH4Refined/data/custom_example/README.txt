SH4 Refined - adding your own content (v3.68.0 and later)
=========================================================

Your own pictures and fonts go in the folder SH4Refined\custom\ in the game folder (the folder with
SILENT HILL 4.exe). The installer makes it, empty. SH4 Refined only READS it: it never writes, moves or deletes
anything there (the dump, step 2, goes to SH4Refined\logs\custom_dump\). Updates never touch it, and an uninstall asks
first (the default answer is No). In the game, Options > Gameplay > Custom Content > Packs chooses the mod in use; Off = none.
Several mods at once: make the list in SH4 Content Manager (the first one wins).

What you put there always wins over SH4 Refined's own files, and those win over the game's. If one of your files
cannot be used, SH4 Refined says why in its log and uses the next one down (a pack below, then its own file, then
the game's), so a bad file never leaves a black picture.
A file refused for a passing reason (not enough memory, the MaxMB budget) is tried again the next time the picture or
texture is loaded. A bad file (its header, size or format) is skipped until you change it.

This folder (custom_example\) is only the how-to. It is replaced by every update. Nothing in it is ever loaded.


1. THE FOLDER
-------------
SH4Refined\custom\
    widescreen\        your own full-screen pictures (memos, letters, the title, Options and save screens, Game Over,
                       the map...): <key>.dds files, see below
    textures\          any game texture, replaced at the game's own (4:3) shape: <key>.dds files
    spots\             paint on single places of the rooms, made with SH4 Texture Studio (section 10)
    fonts\             menu font sheets: <name>.sh4font (choose them with [Textures] MenuFont=<name>)
    load_order.txt     optional: which pack wins (see load_order_example.txt next to this file)
    My Memo Pack\      a PACK: any other folder, with the same folders inside
        pack.txt       optional: name=, author=, version=, url=, description= (shown in the log)
        widescreen\5b12cc95feadefc9.dds
        text\refined.txt   optional: SH4 Refined's menu words in your language (section 8)
        places\my rooms.patch.txt   optional: enemies and things of the rooms at other places (section 9)
        spots\rl00a.spot            optional: paint on single places of a room (section 10)
    _Old Tests\        a folder whose name starts with "_" is OFF (rename it to switch a pack on or off)

Order, for each picture on its own (never a whole pack at once), as long as no mod was ever chosen in the row Packs or in
SH4 Content Manager (after that only the chosen mods load, in their order; loose files then do not):
    1. your loose files (custom\widescreen\, custom\textures\, custom\fonts\)
    2. the packs named in load_order.txt, top line first ("-Name" turns a pack off)
    3. the other packs, A..Z
    4. SH4 Refined's own files (SH4Refined\data\widescreen\, the [Textures] Folder, SH4Refined\data\fonts\)
    5. the game
Two packs with the same picture: the higher one is used and the log names both.


2. FILE NAMES
-------------
A picture is named by its KEY: the first 16 hex digits of the MD5 of the game's original picture, for example
5b12cc95feadefc9 for the white memo "shiromemo". After the key you may add any text:
    5b12cc95feadefc9.dds
    5b12cc95feadefc9 - my white memo v2.dds
Pictures that have SH4 Refined Wide Art may also be named by their stock name: shiromemo.dds.
A file that is not .dds, or whose name is neither a key nor a stock name, is listed once in the log as ignored.

How to find a picture's key:
    - the table of the stock names and keys in SH4 Refined's README (on the project's GitHub page, section "Adding
      your own content"; the README is not in the game folder);
    - the log (SH4Refined\logs\SH4Refined.log) when the picture is shown in a wide shape:
          wide art: 5b12cc95feadefc9 (shiromemo) ready ...
          menus wide: ... no Wide Art (1695c4b0e19b55e9 is not in the pack ...)
    - the dump (step 4 below) writes the key and the name into every file name;
    - for world textures (walls, items, posters): [Textures] LogTextures=1 in SH4Refined\SH4Refined.ini writes a log line
      for every texture the game loads, or use SH4 Texture Studio.


3. WIDE ART: THE THREE KINDS
----------------------------
A file in widescreen\ is the whole wide picture: the original 4:3 picture in the middle and new art on both sides.
SH4 Refined looks at the middle part and decides what the file is:
    LOCKED      (1x files only) the middle is exactly the game's picture: only your sides are new.
    FILL        the middle is fully transparent (alpha 0 everywhere): the game's own picture is put there when it is
                loaded. Your file then holds none of the game's pixels: the best way to share your art.
    OWN CENTRE  anything else: your picture REPLACES the game's one, at every shape. At 4:3 (or with Menu Sides =
                Black) the middle part of your file is shown instead of the game's picture.
A 2x file (2732 x 1024) is NEVER "locked": it always replaces the whole picture, middle included. So if you only want
new sides, keep the file at 1x; paint the middle at 1x or 2x only to replace the memo itself.

Size (for the 512 x 512 pictures, which is all of the memos and menus):
    - height: 512 (the original's), or 1024 for a 2x file (sharper on big screens). Rows 448 to 511 are never shown.
    - width: wider than 512 (1024 at 2x). 1366 covers every shape up to 32:9 (2732 at 2x); 683 is enough for 16:9,
      about 920 for 21:9. The middle 512 columns are always in the exact centre: they start at (width - 512) / 2,
      column 427 for 1366.
    - one texel is about 7:6 wide on screen. A drawing made with square pixels must be squeezed to 85.7 % of its width.
    - at most 32 MB a file; 1x or 2x only.

Format: DDS, uncompressed 32-bit WITH alpha, "B8G8R8A8" (A8R8G8B8), no mipmaps (mipmaps are ignored).
    Paint.NET: Save As > DDS > "B8G8R8A8 (Linear, A8R8G8B8)", mipmaps off.
    GIMP: Export As .dds > Compression None, Format RGBA8, Mipmaps none.
    (The exact menu words differ by version: the file must be 32-bit with alpha, no compression, no mipmaps.)
    A file saved in RGBA order is swapped on load (the log says so); DXT files are not taken for Wide Art, even where
    the README table marks a picture "(DXT)": that is the game's own format, your file is still uncompressed 32-bit.
    Limits: a file wider than 4096 texels is refused; a pack folder name over 63 letters is not read; load_order.txt
    uses its first 64 lines.

A picture in textures\ (any size, DXT1 / DXT3 / DXT5 or 32-bit, mipmaps allowed) replaces the game's texture at its
own 4:3 shape. For a picture that has SH4 Refined Wide Art, the stock wide sides are drawn under your replaced
picture in wide shapes ([Custom] StockSidesUnder=0 gives black sides instead). On the title, Options and Load Game
backdrops a replaced picture gets black sides in this version.
If custom\ held no texture and no Wide Art file when the game started (or [Custom] Enabled was 0 then), a file in
custom\textures\ shows after one restart (the log says so).


4. STEP BY STEP: PERFECT END STRANGE PAINTS THE WHITE MEMO
---------------------------------------------------------
(1) Find the key. The white memo is "shiromemo", key 5b12cc95feadefc9 (README table).

(2) Get a picture to paint on. Either
    - copy SH4Refined\data\widescreen\5b12cc95feadefc9.dds (SH4 Refined's own wide picture, 1366 x 512), or
    - use the dump: close the game, open SH4Refined\SH4Refined.ini in Notepad and add
          [Custom]
          Dump=1
      start the game and open the memo. SH4Refined\logs\custom_dump\ now holds:
          5b12cc95feadefc9 shiromemo original.dds   the 4:3 picture (512 x 512)
          5b12cc95feadefc9 shiromemo template.dds   1366 x 512: transparent sides, the picture in the middle
          5b12cc95feadefc9 shiromemo wide.dds       a copy of SH4 Refined's own wide picture
          index.tsv                                 one line per picture: key, name, where, width, height, format,
                                                    stock wide art (yes / no), template width, stage, room, time
      Every full-screen picture you open is dumped once per start, at most 256 a start (the title, Options and Load Game
      backdrops only in a wide shape with Menu Sides = Wide Art). A file that is already there is never overwritten:
      delete the old dump files before you dump again. Set Dump=0 again when you are done. Nothing is ever written in
      custom\. (The dump needs [Custom] Enabled=1.)

(3) Paint. Keep the size (1366 x 512).
    - sides only: paint left and right, keep the middle as it is (LOCKED), or clear the middle to full transparency
      (FILL: share it without the game's picture);
    - a new memo: paint the middle too (OWN CENTRE).
    A 2x file (2732 x 1024, sharper) is never "locked": it always replaces the whole picture, middle included. Keep
    the middle at 1x if you only want new sides; paint the middle at 1x or 2x to replace the memo itself.

(4) Save as DDS B8G8R8A8, no mipmaps, into
        SH4Refined\custom\widescreen\5b12cc95feadefc9.dds
    (or into your pack: SH4Refined\custom\Perfect End Strange Memos\widescreen\5b12cc95feadefc9.dds).
    The name may also be "shiromemo.dds" or "5b12cc95feadefc9 my memo.dds".

(5) Start the game and open the memo. (If the game is already running: open Options and leave them, which reads
    SH4Refined\custom\ again, then close the memo and open it again.) Then check SH4Refined\logs\SH4Refined.log for the
    lines starting with "custom:":
        custom: SH4Refined\custom\: 1 pack(s) (...) + your own files: 1 Wide Art key(s) ...
            (at every start and after every re-read)
        custom: shiromemo (5b12cc95feadefc9) from "your own files" (...): own centre (replaces the picture), 1x, ...
        custom: Wide Art SH4Refined\custom\widescreen\... (5b12cc95feadefc9) not used: <why>: the next layer is used
        custom: Wide Art shiromemo (5b12cc95feadefc9): "your own files" used; also in "HD Memos" (...)
    An own centre shows at 4:3 the next time the picture is loaded (open the memo again). If custom\ held no Wide Art
    or texture file when the game started, or [Custom] Enabled was 0 then, SH4 Refined cannot yet replace the game's own
    picture: a memo at 4:3, and everything in custom\textures\, show after one restart (the log says so). Your sides
    at wide shapes show at once. If you saved the file before starting the game, no restart is needed.


5. FONTS
--------
Put <name>.sh4font in custom\fonts\ (or a pack's fonts\) and set [Textures] MenuFont=<name> in
SH4Refined\SH4Refined.ini; the Menu Font row (Options > Interface) then shows "Custom". A sheet is made from any OFL
font with the tool tools\font\sh4font_make.py in the SH4 Refined download. A sheet in custom\ wins over
SH4Refined\data\fonts\ of the same name; a bad one is skipped (logged) and the next one is used.
Keep the font's OFL licence text next to the sheet when you share it.


6. SWITCHES (SH4Refined\SH4Refined.ini, section [Custom])
---------------------------------------------------------
    Enabled=1           0 = no file of custom\ is read (for troubleshooting). With 0 the dump does not run either.
    Dump=0              1 = write each full-screen picture you open into SH4Refined\logs\custom_dump\ (step 2; needs Enabled=1).
    MaxMB=256           the custom textures alive at once, in MB (16 .. 1024); past it the stock picture is used.
    StockSidesUnder=1   0 = black sides beside a picture you replaced through textures\.
    Folder=             another folder instead of SH4Refined\custom (a path from the game folder, or a full path).


7. SHARING A PACK
-----------------
Zip your pack folder (for example "Perfect End Strange Memos\" with its widescreen\ and pack.txt). Prefer FILL files
(a transparent middle): they hold none of the game's pixels. Say which game version it is for (GOG v7 English: another
language's memo is another picture with another key). Players unzip it into SH4Refined\custom\ and, if they like, list
it in load_order.txt.


8. MENU WORDS: TRANSLATING SH4 REFINED (v3.95.0 and later)
----------------------------------------------------------
A pack can give SH4 Refined's own words in another language: rows, values and help lines in Options, the pause menu
and the notices. The game's own words do not change (that is the Language row's job). In this version the floating
menu (F8) stays in English, and a few texts may still show in English.

WHERE THE FILE GOES
    SH4Refined\custom\<your pack>\text\refined.txt
Put it inside a pack folder, not straight into custom\. A pack may hold only this file (and a pack.txt or pack.ini):
then it is not in the row Packs (since v4.3.0). You choose it under Interface > Menu Words, beside any other mod.

SEVEN LANGUAGES ARE THERE ALREADY (since v4.3.0)
Dutch, French, German, Italian, Portuguese, Russian and Spanish come with SH4 Refined: the folders "Dutch Menus" to
"Spanish Menus" in custom\. They are first drafts: corrections are welcome. You can change the texts right there: an
update leaves a file alone once you changed it. A folder you delete stays away.

HOW TO WRITE IT
Start from refined_words_template.txt (next to this file): it lists every text with its key, its English, where it
appears and its best length. Copy it, save it as refined.txt, and save as UTF-8 (not UTF-16, which Notepad calls
"Unicode" or "UTF-16"). One text a line: KEY = your text. Lines that start with # are notes. Do not change the keys.

A worked example, five lines:
    # SH4 Refined words 3.95   language = Francais   author = Your name
    # Display / Aspect Ratio (label, best up to 18): Aspect Ratio
    DISPLAY_ASPECT_RATIO_L = Format d'image
    # 77 places, first Display / Frame Pacing (value, best up to 13): Off
    WORD_OFF = Non
The word after "language =" is the name the row shows (without it, the folder's name). WORD_OFF is shared: one
line changes "Off" in all its places.

A HALF-FINISHED FILE IS FINE
A key that is missing or left empty after "=" stays English. You can translate a few lines and try them.

THE % MARKS
Some texts hold marks such as %d, %s, %g or %%: the game puts a number or a name there, or draws a percent sign.
Your text must hold the same marks, written the same way, in the same order. If not, that line is not used and
English shows.

BEST LENGTHS
    row name (label)     18 letters
    value                13 letters
    help line            52 letters
    page title           28 letters
The template gives the figure for each line. A longer text is still used, but it may wrap or be cut short, so look at
it in the game. In Options and the pause menu a row name or value that is too wide ends in "...". A text over 250 letters
is not used.
The game draws at most 800 letters a frame (a letter with a shadow counts as two). On a very full page a much longer
language can reach that: the last lines, such as the help line, are then missing and the log says so. Shorten that
page's texts.

WHICH LETTERS SHOW
    - English, French, German, Spanish, Italian, Portuguese, Dutch and the Nordic languages: as you write them.
    - Polish, Czech, Turkish, Hungarian, Romanian and similar: their special letters show as the plain ones (an l with
      a stroke as l, an o with a double accent as o). The text can be read, but it is not spelled right.
    - Russian and Bulgarian (since v4.2.0): as you write them, in every menu font. Letters that only Ukrainian, Belarusian,
      Serbian or Macedonian have are missing: a line with one of them is not used and stays English.
    - Greek, Japanese: not yet. A line with such letters is not used.
    With a Cyrillic translation the editor in the game stays English: its small letters have no Cyrillic ones.
    In such a file a few signs are written in plain letters (a raised 2 as 2, one half as 1/2).
Curly quotes, long dashes and the one-character "..." are turned into plain ones.

CHOOSE IT IN THE GAME
Options > Interface > Menu Words. The row offers English and every installed pack that holds text\refined.txt. It
acts at once and works together with any art pack: changing the active pack does not change it. If the chosen pack is
removed, the words are English until it is back.

THE LOG (SH4Refined\logs\SH4Refined.log)
One line counts what was read: texts used, unknown keys, keys given twice, empty lines, lines that could not be read,
lines with letters that cannot be shown, wrong % marks, texts that are too long, and texts used but over the best
length. If a number is not what you expect, check those lines of your file. A chosen pack that is gone gets one log
line too. A file over 512 KB is not read.


9. PLACE LISTS: CHANGING WHAT IS IN THE ROOMS (v3.105.0 and later)
------------------------------------------------------------------
A pack can move and turn the enemies, items and other things of the rooms. Since v3.110.0 it can also take an enemy out,
change what a pickup holds, change the health, speed and damage of a kind of enemy, and lock or open doors. The lists are
made by the editor in the game (floating menu, page Travel, Editor, then "Save as a pack") or by SH4 Unreal's room
editor; do not write or change them by hand.

WHERE THE FILE GOES
    SH4Refined\custom\<your pack>\places\<any name>.patch.txt
Loose files (without a pack) are not read. New enemies and pickups stand in a file of their own, places\new.things.txt.

HOW TO USE IT
Choose the pack in Options > Gameplay > Custom Content > Packs, leave the Options, and enter the room again. With the
pack off, or another one chosen, the game's own places are back the next time you enter the room. The game's own
file is never changed.

GOOD TO KNOW
    - A list that would change anything else, that was made for another SILENT HILL 4.exe, or that is cut or edited is
      refused as a whole; the log says why (lines that start with "places:").
    - An enemy you killed stays dead. One you met and left alive may stand where you left it.
    - The Randomizer may still put another enemy at the new place.
    - Key items can be moved too. Try your list from the start of the room: an item out of reach can stop a game.


10. PAINTED SPOTS: PAINT ON ONE PLACE OF A WALL (v4.1.0 and later)
------------------------------------------------------------------
The game uses one picture on many walls, so a repainted one (textures\) shows at all of them. A painted spot shows at
one place only: a stain, a poster, a mark. SH4 Texture Studio makes the files; do not write or change them by hand.

WHERE THE FILES GO
    SH4Refined\custom\<your pack>\spots\rl00a.spot               one file for a room (here the room file rl00a.bin)
    SH4Refined\custom\<your pack>\spots\<key>.dds                one picture for each spot, in the same folder
To share a pack with spots, keep the whole folder spots\ together. The .spot file holds nothing of the game's own data;
a picture holds the piece of wall that was painted on, as every repainted texture does.

GOOD TO KNOW
    - Enter the room again to see a new spot. With Live preview in SH4 Texture Studio a repainted one shows at once.
    - The spots of all mods that are on are shown; where two lie on the same place, the upper mod's is on top.
    - Since v4.4.0 spots also show on the loose things of a room (a fridge, a cupboard, a lamp), while the thing is there.
    - At most 64 spots a room, pictures up to 2048 x 2048. They count in [Custom] MaxMB.
    - A file made for another version of the room, or a damaged one, is left out as a whole; the log says why (lines that
      start with "painted spots:").
    - [Textures] PaintedSpots=0 in SH4Refined\SH4Refined.ini takes all painted spots away, for finding faults.
