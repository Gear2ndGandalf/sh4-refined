SH4 Refined v4.9.0 - for Silent Hill 4: The Room, GOG version (v7)
=======================================================================

INSTALL (5 steps)
1. Close the game.
2. Unpack this whole zip anywhere (for example your Downloads folder). Keep "files" beside the installer.
3. Double-click Install SH4 Refined.cmd. Its window finds the game, shows the parts to choose from and, after you press
   Install, checks every file, backs up anything it replaces (to SH4Refined\data\install\original\ in the game folder)
   and copies SH4 Refined in. If the game folder is write-protected, the button says so and Windows asks you.
   A small black window waits in the task bar meanwhile: it belongs to the installer.
4. Read the last page (any warning stands there), then press Start the game, or Close.
5. Start the game. The Options are on six pages (Display, Controls, Interface, Sound, Effects, Gameplay).

TEXT MODE. Without the window: type an option behind the installer's name in a command prompt.
   - Install SH4 Refined.cmd -Text         installs in the text window and asks its questions there.
   - Install SH4 Refined.cmd -WhatIf       shows what it would do and changes nothing.
   - Install SH4 Refined.cmd -NoRenderer   installs without the optional dgVoodoo2 renderer.
   If the window cannot be shown on a PC, the installer goes on in text mode by itself. There it shows one progress bar
   line, unless the window is narrow, the output is saved to a file, or the environment variable SH4R_NOBAR is set.

THE PARTS
SH4 Refined comes in parts. Tick what you want; each can be added or taken out later (run Install SH4 Refined.cmd
again and choose "Add or remove parts").
- Base: the mod itself, with the seven menu languages and Direct3D 11 and 12. It is in this package.
- Tools: SH4 Content Manager and SH4 Texture Studio, for your own pictures and packs.
- HD Textures: the rooms of the game redrawn in high resolution, Room 302 first.
- Playable Eileen: play the whole game as Eileen Galvin.
What is not in this package is downloaded from this project's GitHub pages, and only when you tick it or say yes. Every
download is checked. If it breaks off or you stop it, HD Textures go on where they stopped the next time. Without the
internet on that PC: download the zip of the part from the release page, put it beside the unpacked SH4 Refined folder
(no need to unpack it) and run the installer. HD Textures come in more than one zip: put all of them there.
HD Textures go into textures\ in the game folder. Pictures of other mods and of Playable Eileen there are left alone.
On Windows 10 and newer, Windows keeps them squeezed, so they take well under half of their size; the game reads them
as before. Where Windows cannot do that, they take their full size and the installer says so.
Without Base, Tools and HD Textures do nothing in the game; Playable Eileen works, with the game's own menus and health bar.
Without questions, in text mode: -WithTools, -WithHdTextures, -WithEileen add a part, -NoTools, -NoHdTextures, -NoEileen
leave it out. -OnlyHdTextures installs only HD Textures, -NoBase only the parts you name; -Uninstall with -ToolsOnly or
-OnlyHdTextures takes out only that part.

UPDATES
Run Install SH4 Refined.cmd again and choose "Check for updates": it asks GitHub for the newest versions of what you have
in the game, shows them line by line and updates the ones you tick. SH4Refined\Tools\Update SH4 Refined.cmd in the game
folder does the same in a text window. Or unpack the new zip and run its Install SH4 Refined.cmd. Nothing is looked up
before you ask for it. Your settings, logs and saves stay, and a part you do not have is never added.
Coming from v3.75 or older: SH4 Refined's folder is tidied into six items (your settings, the Content Manager
shortcut, custom\, Tools\, data\, logs\). Nothing of yours is deleted or replaced; what moved is listed in
SH4Refined\data\install\layout.txt.
If you have a newer SH4 Texture Studio or Content Manager installed than this package carries, the installer keeps yours;
add -ReplaceTools to force this package's version (your data is never touched either way).

PLAYABLE EILEEN
Play the whole game as Eileen Galvin. Tick "Playable Eileen" to have her (when her zip is in this package, she is ticked
already); untick it to go without her. She goes in right after SH4 Refined, with her own installer. If her part fails, SH4 Refined is installed all the same and the
window says what happened. A new installation starts as Henry: go to "Henry" in the title menu and press left or right to
play as Eileen. In the game: Options, Gameplay, Player: who you play. You can change it at any time.
Update and Repair take her along when she is in the game. A game without her stays without her: to add her later, run
Install SH4 Refined.cmd again, choose "Add or remove parts" and tick her. Untick her there to take her out again.
A newer zip of her own (Playable-Eileen-v....zip) beside the unpacked SH4 Refined folder is used instead of the one inside
(a damaged one is left out, and the installer says so).
Her sharper skins need texture replacement (Pack=1 under [Textures] in SH4Refined\SH4Refined.ini). A new install has it
on by itself; if your settings have it off, the installer asks. Removing her leaves it on: without pictures it does
nothing, and you can set Pack=0 again with the game closed.
Without questions, in text mode: Install SH4 Refined.cmd -WithEileen, or -NoEileen to leave her out.

By hand instead (SH4 Refined only: Playable Eileen needs the installer): copy everything inside
files\"Game folder files" into the Silent Hill 4 folder (the one with SILENT HILL 4.exe). For the renderer, also copy d3d9.dll from files\"Optional - Renderer (dgVoodoo2)". Copy its
dgVoodoo.conf only if the game folder has none: if there is one already, keep yours (do not overwrite it; it holds
your renderer choice). The renderer works with either. For the menu languages, copy the folders inside
files\"Menu languages" into SH4Refined\custom\ (leave out one that is there already: it may hold texts you changed).

MENU LANGUAGES (in this package since v4.3.0)
SH4 Refined's menus also come in Dutch, French, German, Italian, Portuguese, Russian and Spanish. The installer puts them
in; the game stays in English until you choose one: Options, Interface, Menu Words.
They are first drafts, written and checked by AI programs and not yet read by native speakers. Corrections are welcome:
you can change any text in the SH4 Content Manager, and tell us about it on the GitHub page named below.
The floating menu (F8) stays English, and the rows Resolution, Brightness, Gamma, Vibration, Language, Blood Colour,
Subtitles and Exit keep the game's own language.
An update never replaces a text you changed, and a language you took out stays out. Removing SH4 Refined takes the
unchanged ones along. To go without them, in text mode: Install SH4 Refined.cmd -NoLanguages.

To remove SH4 Refined (and HD Textures and Playable Eileen, ticked there):
run Install SH4 Refined.cmd again and choose "Remove everything", or run
SH4Refined\Tools\Uninstall SH4 Refined.cmd in the game folder, which asks in a text window (your saves are
never touched; it puts back any file it replaced, such as another mod's winmm.dll or d3d9.dll). Removing it by hand
instead: delete winmm.dll, copy back what SH4Refined\data\install\original\ holds (the files the installer
replaced), and only then delete the SH4Refined folder.

WHERE YOUR FILES ARE NOW
- Settings: SH4Refined\SH4Refined.ini     Log: SH4Refined\logs\SH4Refined.log (older logs beside it)
- Coming from v3.65 or older: the first start copies your old SH4Refined.ini from the game folder into
  SH4Refined\ once. The old file is kept but no longer read: edit the one in SH4Refined\.
- Your F7 preview pictures move to SH4Refined\custom\preview\. Your saves stay in save\.
- The tools are in SH4Refined\Tools\ (SH4 Content Manager, SH4 Texture Studio); the shortcut
  "SH4 Content Manager" in SH4Refined\ opens the first.

YOUR OWN CONTENT
Put your own pictures, textures, fonts and packs in SH4Refined\custom\ (the installer makes that folder). They
always win over SH4 Refined's own files. Updates never touch what you put there, and -Uninstall sends it to the
Recycle Bin only if you answer yes. The one thing of ours in that folder is the seven menu languages (see above).
The step-by-step how-to is in SH4Refined\data\custom_example\README.txt.

TROUBLESHOOTING
- "needs administrator rights": the game folder is write-protected (for example under Program Files). The
  installer asks whether to start again as administrator; answer yes, or copy the files by hand.
- "SILENT HILL 4.exe has md5 ...": SH4 Refined works only with the GOG version (v7) of the game.
- Something looks wrong in game: send SH4Refined\logs\SH4Refined.log with your report. Playable Eileen needs v1.26.1
  or later.

IS THIS FILE SAFE?
winmm.dll is a file that Windows' own sound system also has. The game looks for a file of that name in its own folder
first and loads it, so a mod can sit there: SH4 Refined's winmm.dll passes every Windows sound call on to the real
one and adds the mod on top. Some antivirus programs warn about any such "stand-in" dll, because malware uses the same
trick, and an unsigned mod file can look the same to them. To check your download: the SHA-256 of the zip is on the
release page and in SHA256SUMS.txt. Compute yours with one PowerShell line and compare:
    Get-FileHash <path to the zip> -Algorithm SHA256
The same hash means your copy is identical to the published one. It cannot prove who published it: nothing can
prove where a file came from without a signature. The source and the other versions are on the releases page:
https://github.com/Gear2ndGandalf/sh4-refined/releases

winmm.dll md5: C4755F407FA6C687DE6B1728FCB16F4F
Full instructions: Docs\INSTALL.md. Changes: Docs\CHANGELOG.md. Credits and licenses: Docs\CREDITS.md,
Docs\THIRD-PARTY-NOTICES.txt.

Thank you to the QA testers: Perfect End Strange, Lexzeyfer, Prime and EliParker28.
SH4 Refined is by Gear2ndGandalf. Not affiliated with Konami or GOG.
