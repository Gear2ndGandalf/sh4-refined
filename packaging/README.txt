SH4 Refined v3.72.2 - for Silent Hill 4: The Room, GOG version (v7)
=======================================================================

INSTALL (5 steps)
1. Close the game.
2. Unpack this whole zip anywhere (for example your Downloads folder). Keep the folders together.
3. Double-click Install-SH4Refined.cmd. It finds the game, checks every file, backs up anything it replaces
   (to SH4Refined\original\ in the game folder) and copies SH4 Refined in. Two options, typed in a command prompt:
   - Install-SH4Refined.cmd -WhatIf       shows what it would do and changes nothing.
   - Install-SH4Refined.cmd -NoRenderer   installs without the optional dgVoodoo2 renderer.
4. Read what it prints at the end (any warning, and where your settings and log are), then press a key.
5. Start the game. The Options are on six pages (Display, Controls, Interface, Sound, Effects, Gameplay).

To update later: unpack the new zip and run its Install-SH4Refined.cmd. Your settings, logs and saves stay.
If you have a newer SH4 Texture Studio or Content Manager installed than this package carries, the installer keeps yours;
add -ReplaceTools to force this package's version (your data is never touched either way).

By hand instead: copy everything inside "Game folder files" into the Silent Hill 4 folder (the one with
SILENT HILL 4.exe). For the renderer, also copy d3d9.dll from "Optional - Renderer (dgVoodoo2)". Copy its
dgVoodoo.conf only if the game folder has none: if there is one already, keep yours (do not overwrite it; it holds
your renderer choice). The renderer works with either.

To remove SH4 Refined: Install-SH4Refined.cmd -Uninstall (your saves are never touched; it puts back any file it
replaced, such as another mod's winmm.dll or d3d9.dll). Removing it by hand instead: delete winmm.dll, copy back
what SH4Refined\original\ holds (the files the installer replaced), and only then delete the SH4Refined folder.

WHERE YOUR FILES ARE NOW
- Settings: SH4Refined\SH4Refined.ini     Log: SH4Refined\SH4Refined.log (older logs in SH4Refined\logs\)
- Coming from v3.65 or older: the first start copies your old SH4Refined.ini from the game folder into
  SH4Refined\ once. The old file is kept but no longer read: edit the one in SH4Refined\.
- Your F7 preview pictures move to SH4Refined\preview\. Your saves stay in save\.

YOUR OWN CONTENT
Put your own pictures, textures, fonts and packs in SH4Refined\custom\ (the installer makes that folder). They
always win over SH4 Refined's own files. Updates never touch that folder, and -Uninstall sends what is in it to
the Recycle Bin only if you answer yes. The step-by-step how-to is in SH4Refined\custom_example\README.txt.

TROUBLESHOOTING
- "needs administrator rights": the game folder is write-protected (for example under Program Files). Run the
  .cmd from an administrator command prompt, or copy the files by hand. The installer never elevates itself.
- "SILENT HILL 4.exe has md5 ...": SH4 Refined works only with the GOG version (v7) of the game.
- Something looks wrong in game: send SH4Refined\SH4Refined.log with your report. Playable Eileen needs v1.26.1
  or later.

winmm.dll md5: 8AEA12E9B05B1CF82D43870C6FB93A41
Full instructions: Docs\INSTALL.md. Changes: Docs\CHANGELOG.md. Credits and licenses: Docs\CREDITS.md,
Docs\THIRD-PARTY-NOTICES.txt.

Thank you to the QA testers: Perfect End Strange, Lexzeyfer, Prime and EliParker28.
SH4 Refined is by Gear2ndGandalf. Not affiliated with Konami or GOG.
