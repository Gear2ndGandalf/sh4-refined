# Changelog

SH4 Refined's releases, newest first. Each version says whether it was play-tested. The ready-to-play zip of each
version is on the [Releases page](https://github.com/Gear2ndGandalf/sh4-refined/releases); every change in full, with
its ini keys and limits, is in the history of [docs/FULL_README.md](docs/FULL_README.md#history).

## v4.9.0 (new, not yet tested in game; the last tested version is v4.6.0)

- **Separate downloads.** SH4 Refined now comes in parts: **Base** (the mod itself), **Tools** (SH4 Content Manager and SH4 Texture Studio), **Playable Eileen** and **HD Textures**. Base alone is enough to play, and it is much smaller than the one big zip of before.
- **The installer has a tick for each part.** A part that does not lie beside the installer is downloaded only when you tick it, and every download is checked. Without the internet on that PC: put the zips of the parts beside the unpacked Base folder.
- **Add, update or take out one part by itself:** run `Install SH4 Refined.cmd` again and choose "Add or remove parts". Base can go and come back too; your settings, saves and your own content stay.
- **Check for updates** in the installer's window asks GitHub for the newest versions of the parts you have, shows them line by line and updates the ones you tick. `Update SH4 Refined.cmd` in the game folder does the same in a text window. Nothing is looked up before you ask for it.
- **Repair** puts missing files of Base, Tools and HD Textures back in one run, and names files that something else has changed.
- **HD Textures (new, optional):** 686 pictures, redrawn in high resolution: Room 302 and the first part of the subway; more rooms follow. 2.6 GB to download in 2 zips, about 2.5 GB in the game folder on Windows 10 and newer (Windows keeps them squeezed; the game reads them as before). Not ticked for a new install. Pictures of other mods and of Playable Eileen are left alone.
- **Updating from v4.8.0 or older** with `Update SH4 Refined.cmd` brings Base only, once. Your Tools and Playable Eileen stay as they are; from then on the new updater looks after all parts.
- The game itself plays as in v4.8.0: no option changed.

## v4.8.0 (new, not yet tested in game; the last tested version is v4.6.0)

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

## v4.7.0 (new, not yet tested in game; the last tested version is v4.6.0)

- **Floors stay.** With See Through Walls on Wide, a floor could turn black when you looked down on it from the stairs (the Subway), the steps above you could go black too, and the floor of the train conductor's cabin could vanish. Now only walls, ceilings and objects fade. What you can step on stays. Only a floor that would hide your head and chest may still turn half see-through.
- **Darkness is a bar now:** 0 to 100 %, in steps of 5. The old levels are still there, and look exactly as they did: Low is 20 %, Medium 40 %, High 60 %, Ultra 80 %, Pitch Black 100 %. Your setting is taken over.
- **The Lantern has two bars.** The Lantern itself is On or Off. **Lantern Range** goes from 2 to 12 metres; the old Short is 4 m and the old Long is 7 m, and your setting is taken over. **Lantern Brightness** goes from 25 to 200 %; above about 115 % the light reaches further instead of getting brighter near you. With Lantern Shadows on, a long range costs some graphics power.
- **The game's own health bar in HD.** With HUD Style on Stock, the bar and the charge dial are drawn anew at your screen's own resolution: sharp, in the same place and at the same size. Size, Opacity, the colours, Charge Ring and Regen Effect now work for it too. You find the switch under Options > Display > Wide Screen > HD Pictures > **Health Bar**; Original brings the game's own picture back.
- **Charge Effect** (Options > HUD > Colours) makes the Stock health bar show how far you have charged a blow: Glowing Frame, Lit Marks, Surge, Hot Metal, or Off. New players start with Glowing Frame; after an update it is Off.
- **The seven menu languages** have all the new texts.
- **SH4 Texture Studio 1.27.1:** where the game lays a shadow over a floor or wall, your paint now lands on the surface below it. A brush preset keeps the tool you chose.

## v4.6.0 (tested in game 2027-01-01)

- **Known fault.** With See Through Walls on Wide, a floor can turn black when you look down on it from the stairs, and the floor of a small cabin can vanish. Set to Off it does not happen; the next version mends it.
- **Paint that stays where you paint it.** SH4 Texture Studio 1.27.0 is in the package. Most textures of the game are used at many places, so a stain on one wall used to show on other walls too. Now it shows only where you put it: on walls, floors, ceilings and loose things, with every tool, as large as you like. The switch **Paint** in the brush panel says "stays here" or "repeats"; it starts on "stays here", and in Room 302 on "repeats". **Put in game** brings such paint in as a mod of its own, called "Texture Studio", which is listed with your other mods. Glass and other see-through parts still repeat. Paint from older versions stays as it is.
- **Your paint is safer.** In older versions of Texture Studio, painting or pressing Undo while a room was still loading could wipe older paint. Now it waits that moment and says so.

## v4.5.0 (tested in game)

- **Paint on the building in the Forest.** The big building in two rooms of the Forest World, and its ruin on the second visit, could not show the spots you painted on them with SH4 Texture Studio. Now they do. The paint is there under Thermal Vision, Spirit Vision, Night Vision, Night Mono and in fog, like the wall it lies on.
- **Curse ring after a switch to Eileen.** With Hide Gauge on, the ring stayed hidden after a live switch from Henry to Eileen until her curse reached the next stage. Now it shows itself for a few seconds right after the switch.
- **"Blood Colour" in your language.** With a menu language on, this one name on the Gameplay page stayed in the game's own language. Now it is translated like the others.
- **SH4 Content Manager 0.16.2.** With several mods and nothing chosen yet, it shows all of them as on, as the game loads them. Before, the first click could switch the others off.

## v4.4.0 (tested in game)

- **Painted spots on loose things.** What you paint with SH4 Texture Studio on a fridge, a cupboard, a lamp or another thing that stands in a room by itself now shows in the game. Until now only paint on the room's own walls and floors did.
- The paint is as bright as the thing it lies on, moves with it, and is gone while the thing is not there. Thermal Vision, Spirit Vision, Night Vision, Night Mono and See Through Walls treat it as a part of the thing.

## v4.3.0 (tested in game)

- **The menus in seven languages.** SH4 Refined's own menus now come in Dutch, French, German, Italian, Portuguese, Russian and Spanish. The installer puts them in. The menus stay English until you choose a language under **Interface > Menu Words**; it acts at once.
- **They are first drafts,** written and checked by AI programs and not yet read by native speakers. Corrections are welcome.
- **What stays as it is:** the floating menu (F8) is in English, and the rows Resolution, Brightness, Gamma, Vibration, Language, Blood Colour, Subtitles and Exit keep the game's own language.
- **Your texts are safe.** An update replaces a translation only while it is still the one the installer put there. A text you changed stays, a folder of the same name that was yours before stays, and a language you took out stays out. Uninstalling takes the unchanged ones along.
- **Custom Content > Packs** no longer lists folders that hold only a menu translation. Those are chosen under Menu Words.
- **SH4 Content Manager 0.16.1** is in the package: it can write Russian and Bulgarian translations, and it knows mods with painted spots.
- **Installer:** the last page says where to find the languages. In text mode, `-NoLanguages` leaves them out.

## v4.2.0 (tested in game)

- **Cyrillic letters in the menus.** A translation of SH4 Refined's own words can now be in Russian or Bulgarian. Choose the translation under **Interface > Menu Words**, as before; it acts at once.
- **In every menu font:** Stock, EB Garamond, Cormorant Garamond and Crimson Text. Options, the pause menu and SH4 Refined's notices show them.
- **Nothing changes without such a translation:** no letter, no width and no picture of the menus is different.
- **Limits:** letters that only Ukrainian, Belarusian, Serbian or Macedonian have are missing; a text with one of them stays English. With a Cyrillic translation the editor inside the game and the notice line of the open floating menu stay English. The game's own texts keep the game's own languages.
- **For translators:** the guide in `SH4Refined\data\custom_example`, section 8, says which letters show.

## v4.1.0 (tested in game)

- **Painted spots.** A content pack can now hold single painted spots: a bloodstain, a poster or a mark on one place of a wall or floor, instead of on every place that uses the same picture. SH4 Texture Studio puts them into the game from its version 1.27.0 on (the 1.26.0 in this package cannot do it yet). Switch the pack on in **Your Content** or in SH4 Content Manager and enter the room again.
- **They look like a part of the wall:** lit like it, under Darkness, fog and mist, seen right through Thermal Vision, Spirit Vision, Night Vision and Night Mono, and gone with the wall under See Through Walls.
- **Live preview:** a spot that you paint over in SH4 Texture Studio (from 1.27.0 on) changes in the running game at once.
- **Several packs:** the spots of all packs that are on are shown; where two lie on the same place, the upper pack's is on top.
- **Limits:** 64 spots a room, pictures up to 2048 x 2048. Two rooms of the Forest World have a second room model; spots on that one are not shown.
- **To switch all of them off:** `PaintedSpots=0` under `[Textures]` in `SH4Refined.ini`; it works while the game runs, too.
- **For makers of packs:** the guide in `SH4Refined\data\custom_example` explains painted spots, and its chapter about place lists is up to date again. `spots` is a folder of its own now, so no pack can have that name.
- Mended: the frames-per-second readout no longer keeps clear of a health sign of Eileen's that is not there any more.

## v4.0.0 (tested in game)

- **Playable Eileen is part of SH4 Refined.** One download, one installer. A new installation puts both in, and you start as Henry: to play as Eileen, change `Henry` to `Eileen` in the title menu, or in Options > Gameplay > Player. Take the tick away in the installer to go without her.
- **You have both already?** The update takes her along and keeps your settings, and you go on with whom you play now.
- **You have SH4 Refined without her?** The update leaves it that way. To add her, start `Install SH4 Refined.cmd`, choose "Add or remove parts" and tick her.
- **Remove everything** takes both out and puts the game's own files back. Your saves stay.
- **Playable Eileen 1.66.0** is the version in the package: Henry's coat for your companion Henry (the outfit row has Default and Coat), a new companion comes at once, without a door in between, Eileen has her own poses in four more scenes of the story, and the light of a submachine gun shot is softer on her own body.
- **SH4 Content Manager 0.15.0** is in the package: a newer version of a mod takes the place of the old one, what you change while the game runs is done once you close it, a large window shows the old and the new picture side by side, and "Write a language" puts the menus into your own words and saves them as a mod. All your mods can be saved in one file and brought back from it.
- **SH4 Texture Studio 1.26.0** is in the package: "Colour only" takes the painted light and shadow out of a texture, windows and leaves are see-through, light maps are in the program, and "Paint one spot" paints a single place. "Other states..." carries your paint into the other states of the same room, and "Edit in another program..." opens a texture in the paint program you like. Rooms look the way the game shows them: what the game keeps twice, such as a cell of the Water Prison dark and lit, is shown once, with a small switch to the other. Loose pieces such as the lift and its doors, the big clock's hands, newspapers and writing on the walls show their own textures, and the views out of Room 302's windows can be painted. The game cannot show such single spots yet; a coming version will.
- **Chances: always 100 %.** On World Items, Eileen's weapons are a part of the 100 % now, like every other item; before, they came on top and the numbers did not add up. The window shows the total (red until it is 100 %) and what her weapons make up. World Items and Enemy Spawns take your numbers only at exactly 100 %: nothing is evened out behind your back any more. The last step up stops where 100 % is full. Another rarity no longer changes a number of World Items.
- **Chances: a warning on leaving.** With changes you did not apply, the first Back (or Esc) stays on the page and says so; the second one leaves and undoes them.
- **Lantern light on every wall:** some walls and floors stayed black in the lantern's light with Lantern Shadows on, such as the left wall of Room 302's hallway. They are lit now.
- Mended: with the Glitch effect of the subtitles, the letters and their black outline came apart for a moment when Subtitle Size was not the normal one. They stay together at every size now.
- There is one zip from now on; the small zip without tools (`-core`) is gone.

## v3.123.0 (tested in game)

- **The installer has a window.** Double-click `Install SH4 Refined.cmd` as before: it finds the game, shows the parts (SH4 Refined, Playable Eileen, Direct3D 11 and 12, the tools) and installs what you tick. Started again it updates, repairs, adds or removes parts, or takes everything out. Your saves and settings are not touched.
- **The text installer is still there:** type anything after the name, for example `Install SH4 Refined.cmd -Text`. It also comes by itself when Windows cannot show the window.
- **The outfit row follows your companion** (needs Playable Eileen v1.63.0): with Henry at your side it shows what he wears, with Eileen at your side her outfit.
- **Low Mist** thins out softly where a room ends over the dark, instead of ending in steps (a few rooms of the Water Prison, Apartment and Hospital Worlds and of the apartments later on; one view in the Apartment World still shows a step).
- **New tools in the package:** SH4 Content Manager 0.10.0 saves your whole setup as one small file you can share (it names the mods, it does not hold them). SH4 Texture Studio 1.20.0 has a tidier window and an up-to-date picture guide; its AI coach is gone (a key saved for it is deleted at the next start).

## v3.122.0 (tested in game)

- **The ghosts of your own packs no longer wait for the story.** Cynthia, Jasper and Richard now stand where you put them from the start of the game, in every world. The Randomizer keeps its own setting for this ("Any Time").
- **Andrew is there too**, the tenth ghost of the editor in the game (New enemy). Like the others he never dies: only a **Sword of Obedience** holds him. Pinning him does not give the reward of the game's own Andrew and does not move the story on.
- **What stays:** a ghost of yours stays out of rooms where the story shows the real person (your Cynthia also while the living Cynthia walks with you), where the game has its own ghost of that person, and out of a boss's room. One of each in a room.
- **A pack with Andrew needs v3.122.0.** An older version leaves out all the new things of such a pack.
- **Shadows start as dark as in the original game.** Effects > Shadows > Darkness now begins at 100 % for new players (it was 85 %). If you already play with SH4 Refined, your own value stays.
- **A half removed Playable Eileen is noticed.** If only her `dsound.dll` was taken away, the game crashes later in the story. The game now says so once when you start to play ("Part of Playable Eileen is missing. Reinstall her."), and the installer says it too, with the way to put it right.
- **SH4 Content Manager 0.9.4** comes with this version (was 0.9.3): it knows all ten ghosts, Andrew too.

## v3.121.0 (tested in game)

- **Three more ghosts for your own packs.** The editor in the game (New enemy) now also offers the ghosts of **Cynthia, Jasper and Richard**. Like the six of v3.120.0 they never die: only a **Sword of Obedience** holds them, on both visits and after saving and loading, until you pull it out.
- **They follow the story of your save game.** Each one comes only after the game itself has come to that ghost. Until then the editor's panel says why nobody is there. The Randomizer's setting "Any Time" changes nothing here.
- **Rooms they stay out of:** where the story shows the real person, where the game has its own ghost of that person, and a boss's room. On Easy also the three rooms of the Water Prison that the game keeps free of ghosts. Cynthia is not in Subway World 2:3 and in no room 20; Richard is not in 5:3, and in the rest of Building World only once his ghost has left his room.
- **One of each in a room.** If the Randomizer has put the same ghost there already, or it followed you in, yours waits for the next time.
- **A pack with one of the three needs v3.121.0.** An older version leaves out all the new things of such a pack.

## v3.120.0 (tested in game)

- **Six ghosts for your own packs.** The editor in the game (New enemy) now also offers the ghosts of six victims: Victim 01, 04, 10, 12, 13 and 14. As in the game, a ghost never dies: beaten down it gets up again, and only a **Sword of Obedience** holds it. It then lies there every time you come back, on both visits and after saving and loading, until you pull the Sword out.
- **When they wait for the story:** the ghosts in the Water Prison come once the game's own have appeared there, and Victim 04 comes once you have met that ghost. Until then the editor's panel says why one is not there. Victim 13 is not offered in one room of the Subway World (2:3), because the game does not always let that ghost in there.
- **"Play it" and the Swords:** Swords you use on your new ghosts while trying out a room come back to your belt when you leave it. If the belt is full, the Sword stays in the floor and you can pull it out.
- **A pack with a ghost needs v3.120.0.** An older version leaves out all the new things of such a pack.
- **Shadows can be darker than in the game.** Effects > Shadows > Darkness has two new steps, **125 %** and **150 %**, for Henry and Eileen alike. While Playable Eileen v1.61.0 or older is installed the row still ends at 100 %, because that mod already makes the shadows darker by itself. Nothing changes there, and your setting stays as it is.
- **The submachine gun casts a shadow** when Eileen carries it. In the original game it has none. With Playable Eileen installed, that mod already does this.

## v3.119.0 (tested in game)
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

## v3.118.0 (tested in game)
- **Paint this.** In the editor in the game, point at a wall, a floor or a thing and press P, or take the line "Paint what is in the middle" at the end of its panel. SH4 Texture Studio then goes to the same room, looks at the same place and has the picture that is there ready for painting. With a controller you use the line in the panel; it takes the middle of the picture.
- **It needs the next version of SH4 Texture Studio.** The one in this package (1.19.5) cannot do it yet. Until a newer one is there, the line is grey and says so, and the key P does nothing but tell you.
- Nothing is painted or changed in the game by this: SH4 Refined only writes down where you are looking (`game_view.ini`, beside the other files that the two programs share). With `[Textures] Poke=0`, or without SH4 Texture Studio, the line is not there at all.

## v3.117.0 (tested in game)
- **Several mods at once.** Until now one pack was on at a time. Now a whole list of them can be on together, and the first one wins: `[Content] Packs=My Edit 1|Blue Memos|HD Fonts` in `SH4Refined\SH4Refined.ini`. Where two mods change the same enemy, pickup, door or picture, the upper one counts; everything else of the lower one still works. Of settings, and of new enemies and pickups, only the first mod that has some counts. The new SH4 Content Manager makes this list for you with switches; you can also write it by hand.
- **The row Packs** (Options > Gameplay > Custom Content) shows such a list as "My Mods (3)". One step takes a single pack instead, one step back brings the list again.
- **The editor in the game** works beside other mods. It goes on with your own mod wherever it stands in the list, "Play it" shows exactly what you will get, and what you save goes to the top of the list while the other mods stay on. "Save under another name" takes the place of the mod you started from.
- **SH4 Content Manager 0.9.1 comes with it** (was 0.8.3), rebuilt as one page: every mod is a cover with a switch, you drag them into order, and it shows which one wins where two change the same thing. Adding a mod, sharing one, replacing a picture and making a font are in the same place, and every step can be undone. The page for cheats files is gone, because SH4 Refined reads none any more; your files stay. Its picture guide is new too.
- **For makers of packs:** a pack made in the editor now says in its `pack.ini` which version of SH4 Refined it needs, which one made it, and when.
- **Getting ready for Playable Eileen v1.60.0:** Eileen's slow healing moves into SH4 Refined, as one row, Eileen's Regen, On or Off (floating menu, tab Player, and her page in the Options). It keeps the speed and the wait that you have set in her file. With her versions up to v1.59.0 nothing changes: her own three rows stay, and ours is not there. The repair of a quick flick of a stick, which both mods have, will then be left to SH4 Refined too.

## v3.116.0 (tested in game)
- **A quick flick of a stick works at once.** Throw a stick from one side straight to the other and the stock game holds both sides for a moment: it reads the stick as centred until you let go of it. That is repaired for both sticks, every room, Henry and Eileen. You notice it with Analog Movement off; with it on, walking never had this fault. Playable Eileen has had the same repair for a long time and keeps it for now; without her mod it was missing.
- **The editor in the game:** the name and the note beside a thing near the lower edge of the picture no longer lie under the message there, and with a Wall Man chosen the line at the bottom only names the keys that do something for him (he has no height and no turn of his own).

## v3.115.0 (tested in game)
- **Four more kinds of enemies in the editor:** Wall Man, Wheelchair, Thief Gum Head and Tremer (editor in the game: N, New enemy, then the row Kind). There are eleven kinds now.
- **The Wall Man hangs on a wall.** Move him and he goes to the nearest flat, free wall and looks into the room; where there is none close by he turns red, and let go he is back at his old place.
- **The Wheelchair rolls only where the game has a way for it:** room 5:17 (Building World) and room 7:32 (Hospital World). The Tremer cannot be in room 2:3, the Wall Man not in room 8:10. The row Kind leaves out what a room does not take.
- **The Thief Gum Head steals as the game's own does:** one thing at a time, never a key item, never the weapon in your hand. Kill it and the thing lies there; what it still has when you enter Room 302 comes back the game's way.
- They take damage, die, drop things and stay gone like the other new enemies. A pack with one of the new kinds needs v3.115.0: an older SH4 Refined leaves out all new enemies and pickups of such a pack and says so in its log.
- **Playable Eileen's settings without the floating menu.** With `[Menu] Enabled=0` the pause menu's Extra Menu has a row "Eileen's Settings" now: one page with all her settings and nothing else. Her rows in Options > Gameplay > Player and Play As on the title menu are there then too.
- **The page Custom Content > Cheats is gone,** as v3.114.0 announced. The editor in the game does its work (floating menu, Travel, Editor). A `cheats.ini` in a pack or in `custom\cheats` is not read any more and does no harm; the log names it once.
- Repaired: with `[Menu] Enabled=0` a kept Invisible Body (Keep Cheats) still worked. No cheat is loaded then any more.

## v3.114.0 (tested in game)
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

## v3.113.0 (tested in game)
- **New enemies and pickups in the editor.** Floating menu (F8), Travel, Editor, then N (controller: Y, the two top lines): "New enemy" and "New pickup" put something into the room that was never there. It hangs on your mouse or stick until you put it down; an arrow on the floor shows where it looks. Seven enemies (Sniffer Dog, Tough Sniffer Dog, Hummer, Gum Head, Twin Victim, Whitestool, Bottom) and nine pickups (bullets, Silver Bullets, Holy Candle, Sword of Obedience, Saint Medallion, Nutrition Drink, Ampoule, Portable Medical Kit). F5 plays it at once, "Save as a pack" keeps it.
- Up to 8 new enemies and 8 new pickups in a room, 256 in a pack. What you kill or take is remembered in your save game; what you left alive stands there again, healthy. "Enemies Return" brings the killed ones back. They leave Supply Drops like other enemies of their kind. Another pack starts anew.
- Some rooms take no new enemies because their story needs them as they are, and Room 302 takes nothing new. The line in the list is grey then and says why.
- Packs carry them in one more small text file, `places\new.things.txt`; the README describes it, so that other programs can write it too.
- **Enemy Copies cost nothing any more in a full world.** The game remembers at most 64 enemies that you met. When that list was full, a copy could push out one of the game's own: a wounded enemy came back healthy. It is put back now.
- **Settings that belong together stand together in the floating menu.** Ghost Teleport is on Combat, under Powers (it was on Player). With Playable Eileen installed, both curse rings stand side by side on HUD: Curse Meter, Meter Place and Meter Size are the ring of the Eileen you play, Companion Meter is the ring of the one at your side. Eileen's own regeneration stands below Regeneration on Player. Drop Rate stands once, on Random.
- Not seen yet: the new things with a real controller, and in the ending's ranking of a whole play-through.

## v3.112.0 (tested in game)
- **Title Menu** (new row, Options > Interface): what SH4 Refined adds to the title screen. "Full" as before: the word under the logo and the line that chooses who you play. "No Word" leaves the word away. "Stock" is the title menu as the game made it. It changes at once, also when you open the Options from the title.
- **No hand in the peephole any more.** With First Person Hands on, the hand stayed in the picture while you looked through the peephole of Room 302's front door or through the hole in the wall. It is hidden now for as long as you look, for Henry and for Eileen.
- **Lantern Shadows** (new row, Options > Effects > Environment, below Lantern; Off at first): walls, furniture and figures really stop the lantern's light. With Off it can shine through thin walls, as up to now. It needs Darkness and the Lantern, and takes some more work from the graphics card. Until now it was a hidden line of the settings file.
- **The editor** knows 82 more names in the first visit to the Subway: "Examine King Line entrance" instead of "Examine point 12". They come from the SH4 Unreal project.
- **One installer for both mods.** `Install SH4 Refined.cmd` now looks up the newest version of [Playable Eileen](https://github.com/Gear2ndGandalf/sh4-playable-eileen), the separate mod that lets you play as Eileen Galvin, and asks whether to download and install it too. Enter leaves it out. The download is checked before it is used; without a connection SH4 Refined installs as always.
- v3.101.1 to v3.107.0 are now marked as tested in the game.

## v3.111.0 (tested in game)
- **An editor inside the game.** Floating menu (F8), page Travel, the first row "Editor". The game stands still while you fly through the room and change what is in it: move and turn enemies and things, take enemies out, choose what a pickup holds, change the health, speed and damage of a kind of enemy, lock or open doors. Mouse and keyboard or a controller; the line at the bottom names the keys.
- **Play it** (F5) loads the room again with your changes, so that you can try them at once. **Save as a pack** makes a content pack of them ("My Edit 1", 2, ...) and puts it in use; copy its folder to share it. A pack made by somebody else is never written over.
- B makes the picture in the editor brighter (twice, four, eight times), H flies back to where you began, Ctrl+Z and Ctrl+Y undo and do again.
- What it cannot do yet: Room 302, key items, new things. An enemy that the story may wait for stays. A door that you lock may be one you need: the editor warns, and Travel gets you out.
- Not seen yet: changed speed and damage in a real fight (the game's own numbers were read back and are right), and the editor with a real controller. The Cheats page of Custom Content stays until the editor can do what it does.
- `[Menu] Editor=0` in `SH4Refined.ini` takes the row away. See "The editor in the game" in the README.

## v3.110.0 (tested in game)
- **Packs can do more than move things.** The place list of a content pack may now also: take an enemy out of a room (not one that the story may wait for), change what an ordinary pickup holds, change the health, speed and damage of a kind of enemy, and lock a door for good or open one that was locked. This is the ground for the editor that will come into the game itself.
- A file with anything else in it is still refused as a whole, and the log says which line and why. With the pack off, everything is as before. A pack can lock a door that you need: Travel in the floating menu gets you out. See "Place lists" in the README.
- The Randomizer works beside such packs: what a pack took out or chose is left alone. Supply Drops looks at the changed health and damage.

## v3.109.0 (tested in game)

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

## v3.108.0 (tested in game)

**Henry at Eileen's side, in the menus**
- With Playable Eileen v1.55.0 or later: a new row Companion under Play As, in Options > Gameplay > Player and on the page Eileen of the floating menu. It says who walks with you while you play Eileen: Eileen or Henry. The change comes with the next door.
- While Henry walks with you, the page Eileen names him: His Health, He Is Unhurt, He Follows. "He Is Unhurt" works for him.
- His weapon keeps its shadow on dark floors, as Eileen's does.
- Without Playable Eileen, or with an older version of it, nothing changes.

## v3.107.0 (tested in game)

**The randomizer's presets in the floating menu**
- The page Random starts with Preset, Load Preset and Drop Rate. Pick a preset with Left and Right (nothing changes yet), then choose Load Preset and confirm. The menu says how many settings changed.
- Your own presets stand in the same list, under the names you gave them.
- The menu and Options > Gameplay > Randomizer > Chances share one choice: what you pick in one place is picked in the other.
- "Supply Drops" on the page Items is now called Drop Rate, as in the Options. It is one setting, shown on both pages.

**For makers of content packs**
- The guide in `SH4Refined\data\custom_example` now explains place lists (the folder "places" of a pack).

## v3.106.0 (tested in game)

**Randomizer: new Chances pages**
- Three pages instead of the old lists: Item Drops (what enemies leave), World Items (what lies in the rooms) and Enemy Spawns (which enemies appear).
- Beside the rows stands a window with a picture of the item or enemy you are setting, how often it comes ("1 in 38 kills") and a pie chart of everything else. It follows every change at once, and small arrows show what went up or down.
- On Item Drops you pick an item, set its rarity, pick an enemy (or all of them) and set the chance directly. What you add is taken from "nothing", so the other items keep their chances. On World Items and Enemy Spawns the others share the rest.
- Steps of 0.5 %, finer below 1 %. Reset This Item and Reset This Page put the defaults back.
- Gone: Fine Tune, copy and paste, the steps for all weapons and all victims, and the other chart styles. Your saved chances and presets stay as they are.
- One Weapon Mode and Weapon Limits moved from Randomizer to Chances.
- Your own presets can be renamed: F2 on Save Preset, type the name, Enter.

**Random Music works now**
- In the versions before, most worlds had no music at all while Random Music was On. Now each world really plays another world's music, and switching it or rolling a new seed changes the music at once.

**New: Random Sounds**
- Enemies and things sound like others of their kind. "Everything" also takes Henry's voice, steps and the menus. Spoken lines stay, and so do Playable Eileen's voice and weapons.
- Both are in the floating menu and on Options > Gameplay > Randomizer.

## v3.105.0 (tested in game)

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

## v3.104.0 (tested in game)

**Play As: enemies and other people**
- New section at the end of the page Enemies in the floating menu: play as an enemy or person in this room, or as any of 17 kinds of beings (28 looks). You walk and strike as that being, and the others can strike you.
- "Here in this room" takes over one that stands near you. "All beings" brings one of your choice behind the next door. A being that cannot be had now is grey, with the reason.
- "What You Can Do" names the buttons of that being: a ghost goes through walls, a Gum Head can drop from the ceiling, and you can go to the room behind a door. Rows below it: Strength, Enemies Hunt You, Can Hurt Eileen (On or Off).
- Back to Henry: the row on the page, Backspace, or RB + B on the pad. A load, a cutscene, Room 302 or the being's defeat gives you back too. Henry's health and belt are as before.
- Saving, the phone and F5 are refused while a being is played. Ghost Teleport and No Clip rest, and Stand Still, Invisible Body and Hit Each Other are grey.
- Works beside Playable Eileen: you come back as whoever you were.

**Fixed**
- Travel and F9 could crash the game if Henry was defeated in the very moment the room change began. He can no longer be hurt while the change is under way; in the new room everything is as before.

## v3.103.0 (tested in game)

**Chances**
- Item Rarity > Item: the items now come rarity by rarity: all Common ones, then Uncommon, Rare, Legendary, Mythic and Any Kill. The line below says where you are, for example "Rare: 3 of 8." An item whose rarity you just changed is left from its old place, so you can change a whole group one after the other.
- Save Preset: save what is set on the Chances page as your own preset, up to five of them. They follow the built-in ones in the Preset row. Each is a file in `SH4Refined\presets` (`My Preset 1.ini` to `My Preset 5.ini`) that you can give a name (`[Preset] Name=`) or share. Updates and uninstalling leave these files alone. If you go back to v3.102.0 or older, that version moves them to `SH4Refined\logs\retired\presets`.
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

## v3.102.0 (tested in game)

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

## v3.101.1 (tested in game)

**Darkness in cutscenes**
- Cutscenes are no longer black with the Darkness row at Pitch Black. Their shots are often out of reach of your own light, so whole scenes went by with only the subtitles to see. A cutscene is now never darker than Low, also at Medium, High and Ultra. As soon as you play again, it is as dark as you chose.

## v3.101.0 (tested in game)

**HD textures and memory**
- `[Textures] Pool=1` (HD pictures in video memory only) now also works with dgVoodoo2, where it was ignored before. In Room 302 with a 4096 texture pack that leaves about 500 MB more of the game's 2 GB free. The default stays 0; set it in `SH4Refined.ini` if you use a large texture pack.
- When memory runs short, HD pictures load at half or quarter size, or the game's own picture is used, instead of risking a crash. While there is room, nothing changes. With `Pool=0` beside dgVoodoo2 memory often runs short in Room 302, so a large pack may look softer there than before; `Pool=1` avoids that. The hidden key `[Textures] KeepFreeMB` says how much stays free; 0 turns it off.
- After a change of resolution or display mode that fails at first, the HD pictures come back with the next try, and no picture stays black.

## v3.100.1 (tested in game)

**Fixed**
- A fault of the original game: files it keeps in memory could be damaged when it moved them. It showed as black spikes or bars on characters, or broken bits of a room, after several scenes or rooms in a row. The repair works with Henry and with Playable Eileen.
- After meeting Cynthia in the Subway World, a later enemy could be mistaken for her. Under Spirit Vision it kept a person's soul fire that never went out, under Thermal Vision it never cooled after its death, and Fade In left it out. It also caused a caught fault when the pause menu opened.

## v3.100.0 (tested in game)

**Henry's Hand (Room 302)**
- New row Henry's Hand under Room 302 > Henry's Body, off by default: in first person in Room 302, Henry reaches for doors and for the things you use, and a door opens when his hand is there.
- With a Playable Eileen older than v1.45 installed, the row is grey.

**Focus Radius (depth of field)**
- New row Options > Effects > Depth of Field > Focus Radius (Narrow / Normal / Wide), also in the floating menu under Picture: how much stays sharp around you with the game's far cameras (not the Shoulder camera). Normal is what you had.

## v3.99.0 (tested in game)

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

## v3.98.0 (tested in game)

The second step of joining SH4 Refined and Playable Eileen.

**Eileen in Room 302** (with Playable Eileen v1.45.0 or newer, while you play her)
- Her reaching hand is SH4 Refined's now: her right hand goes out to the doors and things you use, and a door waits for it, as before.
- Her walk is SH4 Refined's too: a soft start and stop, and the left stick at any angle and push, as before.
- Four new rows in Options > Controls > Room 302 > Eileen's Body: Arm Reach, Arm Reach Near, Arm Reach Delay and Analog Walk. Your values from `SH4PlayableEileen.ini` are taken over once; that file is not changed. The row Arm Reach in the floating menu's Eileen tab is gone, because it stands here now.
- If her outfit changes while a door waits for her hand, the door opens at once. Before, it waited on with the new body.

**Prepared for her next version**
- SH4 Refined can draw her curse meter and her selection colours in the belt and the item box exactly as she does. Playable Eileen v1.45.0 still draws them herself, so nothing changes yet.

Without Playable Eileen, with an older version of it, or while you play Henry, nothing changes.

## v3.97.0 (tested in game)

The first step of joining SH4 Refined and Playable Eileen.

**Playable Eileen's settings in SH4 Refined's menus** (with Playable Eileen v1.45.0 or newer)
- Floating menu, tab Eileen: Play As, her look, her rules while you play her, how she is at your side, her scenes, her HUD and her Room 302 settings, each under its own heading. Skip Scenes, Skip Movies and Skip Peepholes stand in the Settings tab under Cutscenes.
- Options > Gameplay > Player: Play As, a page Eileen (Outfit, Blood, Condition, Grace Period, Eileen, Eileen In Scenes, Eileen In Endings, Fits) and the three Skip rows. Like every other row there, a change is kept with Yes and forgotten with No.
- Her own settings window and its pause row are gone while SH4 Refined shows her settings, and come back when it cannot, for example with the floating menu switched off.
- Every setting is still kept in `SH4PlayableEileen.ini`. A row that SH4 Refined has already, such as the health display, is shown once only.
- A row that cannot be used now says why, and Play As says when it waits for a safe moment.
- Packs can translate her words in Options, like all others there.

Without Playable Eileen, or with an older version of it, nothing changes.

## v3.96.0 (tested in game)

Two repairs for high frame rates.

**Camera Feel (with Playable Eileen)**
- The lean and the nod of the camera in Eileen's first-person view in Room 302 are now as strong at every frame rate as at 60 fps. The formula is the one Playable Eileen uses since its v1.44.0.

**Steps and dodges (without Playable Eileen)**
- With Lock-On Walk Off, Henry steps again with his weapon raised at 60, 120 and 180 fps. Up to v3.95.1 a full push only turned him, because the game compares one tick's push of the stick with a value made for 30 fps.
- A dodge goes to the side you push at every frame rate. Up to v3.95.1 a light push at 60 fps, a half push at 120 fps and even a full push at 180 fps always gave the step back.
- A full push of the stick during a held attack acts as it does at 30 fps.
- With Playable Eileen installed nothing changes: it has the same repair, and SH4 Refined leaves these places to it.

## v3.95.1 (tested in game)

Repairs after the play of v3.94.0 and v3.95.0.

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

## v3.95.0 (tested in game)

**Menu Words: SH4 Refined's menus in your language**
- New row Options > Interface > Menu Words, next to Language: English, or any installed pack that brings a translation of SH4 Refined's own words. It acts at once.
- The choice stands on its own: a translation works together with any art pack, and changing the active pack does not change it.
- It covers the Options, the pause menu and the short notices. The game's own words follow the Language row as before. The floating menu stays in English in this version.
- Western European languages show as they are written. Polish, Czech, Turkish, Hungarian, Romanian and similar show with plain letters. Russian, Greek and Japanese do not work yet.
- No translation ships with this version: the row stands at English until you install one.

**For translators**
- `refined_words_template.txt`, beside the custom content guide in `SH4Refined\data\custom_example`, lists every text with its place and its best length. Section 8 of the guide says how to use it. A half-finished file works: what is missing stays English.

## v3.94.0 (tested in game)

**Eileen's body in Room 302 (with Playable Eileen)**
- When you play as Eileen in Room 302 and look down, SH4 Refined can now show her own body: chest, arms and legs, and her walk as you move. Her head and hair stay out of view.
- New page Options > Controls > Room 302 > Eileen's Body: Show Body, Hide Head, Eye Height, Camera Ahead and Camera Feel. Your values from Playable Eileen are taken over once; its own file is not changed.
- It needs a coming version of Playable Eileen that hands her body to SH4 Refined. With the versions out today nothing changes: Playable Eileen shows her as before, and the new rows are grey.
- Henry's body is unchanged.

**Voice Volume covers more**
- Voice Volume now also lowers the talks in Room 302 and the other rooms, what Eileen says on the way, the clean radio pieces, the cassette, the diary read aloud, the whispers in the walls and the child's voice. So far it lowered only the voices of Henry and Eileen in play.
- Full cutscenes and the films stay as they are: their speech is mixed with the music in one track, so it cannot be lowered alone. The same goes for telephone calls and the radio under static.

## v3.93.1 (tested in game)

Built and tested offline, then played. Repairs after the first play of v3.93.0.

**Lantern (Darkness at Pitch Black)**
- You are no longer a black shape beside your own lantern: its shadow falls on the room, not on the people in it.
- The lantern is held further out, about an arm's length to the side and in front. Your shadow is much narrower and more of the room is lit.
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

## v3.93.0 (tested in game)

Built and tested offline, then played.

**Lens Effect (new row in Options > Effects > Film Grain, and in the floating menu)**
- Something on the glass in front of you. Pick one: Off, Rain, Frost, Breath or Cracks. It goes together with any film grain, or with none.
- **Frost:** ice crystals creep in from the edges of the screen, in about 20 seconds. When you run they draw back in a few seconds. They grow differently in every room.
- **Breath:** your breath fogs the lower left corner of the glass and dries again, with fine drops that stay a little longer. Calm it comes every three to four seconds, hurt or running every two.
- **Cracks:** nothing while you are healthy. The more health you lose, the further dark veins and fine cracks grow in from the edges, beating with your heart. When you heal they draw back slowly.
- **Lens Strength** (the row below): Low, Normal or High.
- The middle of the screen stays free. Night Vision, Night Mono and Memo Sketch show the glass in their own way, in Thermal Vision breath and veins are warm, and Spirit Vision shows none of it.
- The preview on the page shows the effect you picked.

**Rain has moved**
- Rain was a Grain Type; now it is a Lens Effect, so you can have it with any grain. If you had Rain, you keep it: your setting is read once as Lens Effect Rain with Fine grain, and Noise Strength gives its strength. Presets and packs with Rain keep working.

**Good to know**
- A Lens Effect does not need the game's own Film Grain switch. If you had Rain as the Grain Type but Film Grain Off, you saw no rain so far; now you see it (set Lens Effect to Off if you do not want it).
- Rain no longer takes the Grain Colour.
- New settings keys: `[ScreenEffects] LensEffect` (Off, Rain, Frost, Breath, Cracks) and `[ScreenEffects] LensStrength` (Low, Normal, High). Lens Effect is Off by default.
- There is no public v3.92.

## v3.91.3 (tested in game)

Built and tested offline, then played. The first three points repair what the first look at v3.91.2 showed.

**Darkness**
- With Pitch Black and the Lantern on, you are no longer a black figure from behind. The Lantern's light now comes back softly from floor and walls and falls on you from all sides, and a little on others who stand in it. Torch and candles do the same. With the Lantern off you are as dark as before.
- Far buildings, posts and other things no longer stand out as cloudy shapes against a black sky. Where a wall is gone you now see black and no longer grey.

**See Through Walls**
- A wall that hides you no longer vanishes completely. It fades as a whole and stays there, very faint, so you see that a wall is there and still see yourself and the room behind it. Small things such as crates and railings still go completely. The settings key `[Camera] SeeThroughFaint` says how much of a wall stays, in percent (25; 0 = it goes completely, as in v3.91.2).

**Shadows**
- When the light on you or a monster changes from one lamp to another, the old shadow now fades out while the new one fades in, in under half a second. It used to jump. No row in Options; the settings key is `[Shadows] LightFade` (400 = milliseconds, 0 = as in the original game).

**Lantern (experimental, off by default)**
- The Lantern can have a light of its own: walls, furniture and figures stop its light and throw hard shadows, and it no longer shines through thin walls. Switch it on in `SH4Refined.ini` with `[ScreenEffects] LanternPass=1`. It costs graphics power and has not been seen in the game yet, so it stays off unless you ask for it.

**Good to know**
- With the Lantern's own light on, doors and loose things are lit but throw no shadow, fences and leaves throw none either, and cutscenes keep the simpler light.

## v3.91.2 (tested in game)

Built and tested offline, then played. It repairs what the play of v3.91.1 showed. No setting is added or changed.

**Fog**
- Low Mist now lies on the floors of the world: every floor, landing and roof has its own mist at the same time, and it no longer follows you. Stairs stay clear, also the long spiral of the Water Prison.
- Mist on a roof ends at the edge of the roof. It no longer cuts across the houses around it.
- Every kind of fog now hides the edge of the world: the end of the water outside the Water Prison no longer shows, and far houses in the Building World no longer stand out bright against the black sky. The same goes for the Subway platforms and other rooms that are open to nothing.
- With Darkness on, the bright sky outside the Water Prison grows dark too while a fog is on.

**See Through Walls**
- What stands between the camera and you now fades as a whole: a pillar, a crate, a railing with its posts, a wall from corner to corner. No more blocky pieces.
- Small takes only what hides you. Wide also takes what hides the place round you.
- Behind a whole wall you may see black: nothing is built there.

**Lantern**
- It lights further: Short about 4 metres, Long about 7. Close to you it is not brighter than before.
- It burns in cutscenes too, at the hip of your character. In scenes without them it goes out softly.

**Floating menu**
- It opens over the game's text: while someone speaks or the radio plays, over an examined thing, a question, a memo or an item text. The text and its sound wait until you close the menu.

**Good to know**
- The Lantern's light still passes through thin walls. With the longer reach you will notice it more, most of all in the Building World.
- Mist needs a floor you could stand on: the street far below the roofs has none. In rooms that are all stairs, such as the escalator of the Subway World, Low Mist hardly shows.
- The floating menu still does not open in a cutscene, over the save menu, the chest, a key pad or the scrapbook, or while you dial the telephone.

## v3.91.1 (tested in game)

Built and tested offline, then played. It repairs what the first play of v3.91.0 showed. No setting changes.

**Repaired**
- See Through Walls opens only what really hides you, and all of it: walls, objects, floors and ceilings between the camera and the place you are in. Slanted walls and objects no longer stay solid beside you.
- Far walls stay, and so does every wall you see from the camera's side: you no longer look out of the map.
- The opening comes at once, within about a tenth of a second. The fine dots are only at its rim.
- The Lantern no longer stays dark for the rest of the session after a door. The Darkness of the rooms and the ground mist have the same guard.
- Low Mist and the other fogs keep their soft look when Eileen fires her submachine gun.

**Floating menu**
- Bar Place (HUD) has a sample: the health bars over the figures, or listed in the corner.

**Good to know**
- For a moment after a door the walls stay whole, while the mod reads the new room.
- In rooms under open sky, or open to nothing, you see that behind an opened wall, as you do from where you stand.

## v3.91.0 (tested in game)

Built and tested offline, then played.

**Darkness**
- A new, true Darkness: what no lamp, candle or window lights sinks towards black. Off, Low, Medium, High, Ultra or Pitch Black.
- Lamps and windows dim along with it. A placed Holy Candle or a burning Torch lights its surroundings fully.
- Pitch Black: no light of the rooms and no Bloom. Only your own light is left: a Holy Candle, the Torch, the flash of a stun gun or of Eileen's shots, and the lantern.
- People, monsters, the weapon in your hand and items on the floor go as dark as the room.
- Lamp glows, haze and fog dim with the room. In Pitch Black, blood and marks on the floor and walls no longer glow.
- Cutscenes are as dark as play. Thermal, Infrared and the night visions are not darkened.

**Lantern**
- A small flame at your side while Darkness is on: Off, Short (about 2.4 metres) or Long (about 3.7). It throws your shadow. Monsters do not notice it.
- Your own light (Lantern, Holy Candle, Torch) reaches the floor evenly at Pitch Black and near you, also where a floor is built of very large pieces (Subway, Forest). Doors and loose things are lit a little more coarsely.

**Repaired**
- Low Mist and the other fogs on the floor no longer climb stairs with you.
- Low Mist keeps its body when the camera is near the floor and looks up. Before, it became a flat strip.
- See Through Walls works like the one in the Cheat Table: no more parts of a room vanishing or flickering, no dark oval, and it opens wide only when something is really in the way. Doors and furniture open too.

**Tools**
- SH4 Content Manager 0.8.3 is in the package (was 0.8.1).

**Floating menu**
- 13 tabs: new are Combat, Random, Fog and Sound. Many settings moved; their names are the same.
- Many settings that were only in Options are now in the menu too.
- New Menu Size row. Voice Volume is a dial. Colour names are written in their colour.
- The tabs stay inside the window on small pictures and at 125 % or 150 %.

**New cheats** (Off is the game's own behaviour)
- Safe Room 302, Hold to Fire, Hit Each Other, Enemy Size, Defeat All.
- Drinks per Find, Ampoules per Find, Random Music, Game Cam Distance, Hide HUD.
- Choose Ending, Unlock Extras, Copy My Save. Your save is copied before anything that changes what it records.

**HUD**
- New HUD Look: Own, Clean, Classic, Blood or Night. New Weapon Cursor and Item Cursor colours.
- The HUD sample shows what the chosen row changes at once.

**What changes by itself after an update**
- If you had Darkness on, you get the new one: Low stays Low, High becomes Medium, Pitch Black becomes Ultra. The picture will look different.
- Some choices are listed in a new order (Off or None first). Your settings stay as they were.
- The floating menu has a new layout.
- A quick load keeps All Weapons unlocked once it is unlocked.

## v3.90.0 (tested in game 2026-12-26)

Built and tested offline, then played on 2026-12-26: it works. Two faults were found: Low Mist climbs the stairs with you, and See Through Walls can make parts of a room flicker or draw a dark oval round you (until then set it to Off); v3.91.0 repairs both. This version repairs what the first test of v3.89.0 found, repairs a crash of the original game, and tidies the HUD rows and the floating menu.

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

**What changes by itself after an update**
- The words and the order of two HUD rows, the look of the floating menu, and the HUD under Red Remains, as above. All settings keep their value.

## v3.89.0 (tested in game 2026-12-26, as a part of v3.90.0)

Built and tested offline, then played on 2026-12-26: it works. It makes the fog new, and it opens walls that stand between the shoulder camera and you.

**What changes by itself after an update**
- **See Through Walls starts at Wide,** also for you. Off (Options > Controls > Camera > Steering) brings the old camera back.
- **A fog you had becomes Custom,** with its old rows and the nearest of the new densities. It can look a little different: clearer near you, thicker farther away. A light fog stays light until you choose a Density. Fog Off stays Off.
- All other settings keep their value.

**Fog**
- **Fog now has kinds:** Mist, Low Mist, Rolling Fog, Smog, Ash, Rust Haze and Black Fog, each with its own colour, movement and light.
- **Density is a distance.** At Low, Medium, High and Ultra you see about 25, 10, 4 to 5, or 1 to 2 metres past your character.
- **Colour** starts at By Type, the kind's own colour. Any other colour tints it.
- **Complex Fog, Scatter, Wisps and Ground Fog** work with Custom only. With the other kinds they are grey.
- **Nothing shines through thick fog any more.** Lamps, windows and far shadows are gone behind it, whatever colour filter, brightness or contrast you use.
- **Ground Fog is repaired.** It lies on the floor, on stairs and slopes too, and High no longer thins the fog in the distance.
- **You stay readable in thick fog,** also with a close camera.
- **Night Vision, Night Mono, Thermal Vision and Spirit Vision** show the fog by its Density. They still see farther than you do without them.

**See Through Walls** (Options > Controls > Camera > Steering, and the page Camera of the floating menu)
- When a wall or a pillar stands between the shoulder camera and you, it opens in a soft oval, so that you stay visible. The camera no longer has to move right up to your back.
- Choose Off, Small or Wide.
- Doors, items, enemies and floors never open. Item Shine and enemy health bars keep working while the camera is behind a wall.

**Known limits**
- First person at Ultra: past about 2 metres the screen is one flat colour.
- A camera high above you at Ultra: the floor beside you stays visible.
- See Through Walls works with SH4 Refined's shoulder camera only. It does nothing with the game's own cameras, in cut-scenes, in Room 302, or while Playable Eileen's camera has the view.
- Outdoors the sky could turn dark, or take the fog's colour, while the camera stands behind something solid. If you see that, set See Through Walls to Off.
- Ultra is the most expensive Density. How much it costs in the game has not been measured.

## v3.88.0 (tested in game 2026-12-25)

Built and tested offline, then played after the release: the repairs work. It repairs what the first test of v3.87.0 found, and adds samples to the floating menu. No value in your settings file is changed.

**Three of the four known faults of v3.87.0 are repaired**
- **Travel, Give and Storage Chest work while the item bar is hidden.** Before, they were dropped after five seconds unless you had just used the bar. So a journey you had chosen often did not start.
- **A setting you change in the menu stays changed.** Before, quick clicks could jump back to an older value once a second.
- **The fog no longer drops out for a moment** when a pause, the item ring, the map, Options or a message opens or closes. It is also there from the first picture after a cut-scene, a peephole or window view, a door, Quick Load and Load.
- **Still open:** Ground Fog on High thins the fog in the distance. A later version works on it. Until then use Low or Off.

**Floating menu**
- **New mouse rules.** The wheel scrolls, and turns a value only over a round dial. A click on a choice goes to the next value; only its left arrow goes back. Pressing the wheel does nothing any more: Del, or Y on a pad, brings the normal value back.
- Frame Rate can be changed again, and Her Weapon keeps your choice.
- Frame Rate, Death Presence, Echo Doubles, Echo Count, After Shock and Otherworld Lens now really change when you close the menu, as their line says.
- The camera view behind the menu moves all the way to the new setting. If a wall is in the way, the menu says so.
- A click on "Confirm again" confirms the Difficulty; the left arrow goes back.
- No Clip skips Fly while the shoulder camera is off, as Options does.
- A click on the number in a dial no longer changes it, and the lists no longer move under the pointer.
- The menu says "Player" and "you" instead of "Henry", since you may be playing as Eileen.

**Travel**
- When something has to wait, the screen says for what. If it cannot happen, it says why.
- With Cynthia at your side, rooms of the Subway World she cannot enter are grey. Travelling there with her could crash the game.
- In the opening nightmare in Room 302 you cannot travel until Henry has woken up.
- Going to a kept place in the room you stand in no longer asks first.
- An item you give yourself shows the item bar for a moment.

**Samples**
- The sample box on the page HUD follows the row you choose: the stages of Curse Meter, enemies with health bars, or the game's own gauge with HUD Style Stock. If the menu has no room for the box, it stands beside the menu.
- While you choose Subtitle Size or Subtitle Colour, a sample line shows how subtitles will look.
- Options has the same samples for Curse Meter, for the Stock gauge and on the page Health Bars.

**Also repaired**
- In the opening nightmare in Room 302 you no longer see Henry's body when you look down: the man you play there is not Henry. With Playable Eileen on, her body still shows there until her mod is updated.
- Opening a menu no longer draws the fog twice. Opening the floating menu no longer doubles Bloom, Colour Grade, Otherworld Lens and Darkness for one frame.
- Otherworld Lens keeps its strength through a pause.
- Subtitles behind the menu keep the colours of Thermal Vision, Spirit Vision and the night visions.

**Known limit.** On the first visit to a few rooms a veil of fog can show for about half a second while it thins out.

## v3.87.0 (tested in game 2026-12-25)

Built and tested offline, then played after the release. Known faults from that test: a journey from the Travel page did not start at the beginning of the first Subway World; changing a row with the mouse can jump or fall back to the value before; Ground Fog High thins the fog in the distance; the fog is gone for a moment when the pause opens or closes. A later version works on them. It is v3.86.0 plus one new thing: the floating menu.

**Read this first.**
- **The living picture has not run in the real game yet.** It is new: behind the menu the game's own picture stays alive while the world stands still. If anything looks wrong, set `[Menu] LivePicture=0` in `SH4Refined.ini`: you get a still picture instead. `[Menu] Enabled=0` turns the menu off. Then restart the game.
- **Make a copy of your save folder** before you use the cheats and journeys for the first time. SH4 Refined also copies the save file by itself, as `save\sh4_backup_<date>_<time>.sav`, before a journey, a story item, Full Health above 100 and a change of Difficulty or of Eileen's values. Each state of your save is copied once. If no copy can be made, the step is refused.
- **At the first start nothing changes by itself.** Every cheat stands at its normal value, and no value in your settings file is changed.
- **If you come from v3.85.0 or older,** the changes of v3.86.0 at the first start (the HUD) come with this version too. See v3.86.0 below.

**New: the floating menu**
- **Open it** in play with F8, with Back held for half a second, or from Pause > Extra Menu > Floating Menu. **Close it** with F8, B, Esc, the cross or a right click. It works with pad, keyboard and mouse, and you can drag it by its title.
- **Nine pages:** Henry, Items, Enemies, Camera, Picture, HUD, Travel, Eileen, Settings. Each row says what it does and when it works: at once, when you close the menu, in the next room or at the next start.
- **You see changes at once:** fog, Bloom, Depth of Field, filters, shadows, the HUD and the camera change behind the menu while you turn a dial. The world itself waits, Room 302's hauntings too.
- **The look** follows HUD Style and your HUD colours. With Stock the menu is drawn in Glass.
- **New cheats:** Damage Taken, Damage Dealt, Game Speed, Attack Speed, Full Health, Henry's Size, Invisible Body, magazine sizes, Rapid Fire, endless healing, candles and swords, Nobody Steals, Enemy Health, Stand Still, Ignore Henry, No Run Zoom, Game's Own Fog, No Haunting Tint, and Eileen unhurt, uncursed and always following.
- **Keep Cheats** (page Settings) is Off: the new cheats are back to normal at the next start. Turn it On to keep them. Settings that Options has too are saved as always.
- **Take any item, as often as you like:** 92 items. Story items ask first. Left out are the broken golf clubs, memos, the Spear of the Holy Mother and numbers the game never hands out; the README has the full list with the reasons.
- **Travel** to 212 rooms, keep five places of your own, and go back. Every journey asks first, because the story does not follow. The question also says when the story may not be ready for a room, and when a world's last scene plays at once.
- **Camera dials** run over the whole range of the settings file. A notch shows the normal value, a thin line the part that Options offers.

**With Playable Eileen:** the menu works beside it. Henry's Size and Endless Candles are grey while it is installed.

**What is not changed:** the randomizer and its numbers, and every key and value already in your ini. New is only the section `[Menu]`.

**Known limits.** Game Speed above 100 % can be held back by V-Sync. Some rooms play a scene when you arrive by a journey; the question warns of those we know. With `[Window] HauntRate=0` or `[Window] FrameMode=1` the menu shows a still picture in Room 302. In a boss fight Stand Still and Ignore Henry are grey. If F8 already has another use in your settings, the menu has no key; the two other ways still open it.

## v3.86.0 (tested in game 2026-12-25, as part of v3.87.0)

Built and tested offline, then played after the release as part of v3.87.0. It is the HUD round, with repairs to the fog, Bloom and the preview pages.

**Read this first: what changes for you at the first start.** No value in your settings file is changed.
- **Without Playable Eileen** your HUD stays as it was: HUD Style is Stock. Try the new looks in Options > Interface > HUD.
- **With a Playable Eileen settings file,** her HUD settings are copied once into SH4 Refined, and Henry gets the same look, with her belt colours and her examine icon. Her file is only read, never written. To go back to the game's gauge for Henry, set HUD Style to Stock.
- **With today's Playable Eileen** SH4 Refined draws the plus. She still draws her own curse ring, belt colours and hand by her own settings.
- **A new install** starts with HUD Style Glass in Pink. If Playable Eileen is already set up, it takes over her HUD settings instead.
- **If you come from v3.84.1 or older,** the one-time reset of the Chances numbers from v3.85.0 still happens at the first start; your old settings file is kept as `SH4Refined.ini.before_v3.85_reset`.

**New: the HUD**
- **HUD Style:** Stock, Glass, Grunge, Abstract or Flat. A health plus with a charge ring, for Henry and for Eileen, with light when you are hit or healed and a heartbeat at low health. The HUD pages show a moving sample of it.
- **New page Interface > HUD:** HUD Style, Colours, Size, Opacity, Charge Ring, Regen Effect, Curse Meter, Examine Icon and Health Bars. Health Bars and Curse Meter moved here from Interface and keep their settings.
- **New page HUD > Colours:** Health, Outline and Ring each have their own colour (Pink, Cyan, Gold, Red, Green, Silver), and Belt Colours.
- **Belt Colours, By Type:** the belt's cursor is white on weapons and blue on items.
- **Examine Icon, Hand:** a hand instead of the eye in Room 302, without Playable Eileen too.
- **Curse Meter, With Curse:** companion Eileen's ring shows only while she is cursed. An old `CurseMeter=On` from v3.41 or older now reads as Always (v3.85.0 read it as Off).
- **Special filters colour the HUD:** the belt, icons, counts, prompts, subtitles and curse rings take the colours of Thermal Vision, Spirit Vision, Night Vision, Night Mono, Infrared Vision, Memo Sketch and Red Remains, in play only. Menus, the pause, movies and loading screens stay as they are. The plus has its own look under each of them (Red Remains shares Night Mono's).

**Fixed and changed: fog, Bloom, Darkness**
- Lamps far away fade into the fog instead of shining through it. The dimming added in v3.84.0 never ran.
- Scatter Low and High work now, as a soft glow round nearby lamps. In v3.84.0 to v3.85.0 they did nothing.
- Stun shocks and Spirit Vision's portals fade with the fog.
- Bloom no longer turns pale fog white: White, Grey and the pale World colours. Lamps in the fog still glow. Dark fog colours look exactly as before.
- Thermal Vision ignores Darkness.

**Changed: the preview pages**
- Environment and Fog show the picture plain. A special filter shows only on a row that changes how it looks.
- Fog, Density, Colour, Complex Fog, Scatter, Wisps and Ground Fog now show on the shipped preview picture, and Darkness shows as soon as you change it. Wisps are faint there, as in play; they are easier to see in motion.
- Wisps High is twice as strong as before, so the drifting patches can be seen. Low stays as it was.
- Preview Live shows changes of Fog and Depth of Field on the scene you paused in; Fog Off really shows no fog. If it cannot, the row says why.
- F7 keeps the depth with your own preview picture, so the Fog rows show on it. Take a new picture for this, with Fog and Depth of Field set to Off: fog or blur that is already in a picture stays in it, and the page says so.

**Also fixed**
- Chances: the words Rare and Legendary have their right colours.
- Log: the list of changed places in the game's code has room for 2048 entries (512 before, and it was full).

**What is not changed:** the randomizer and its numbers, your saves, and every key and value already in your ini.

**Known limits.** The looks were judged on test pictures only. A room lit only by far lamps can look too dark in thick fog. If you copy only `winmm.dll` without the installer, the Fog rows do not show on the preview picture.

## v3.85.0 (tested in game 2026-12-25)

Built and tested offline (the build and the unit tests pass), then played after the release. Known fault: on the Options rows the words Rare and Legendary show the wrong colours (Rare looks orange, Legendary light blue); the graphs are right. A later version fixes it. It is the randomizer round: how a drop is rolled, new default classes and shares, rarity colours, ten presets.

**Read this first: a one-time reset.** At the first start of v3.85.0, every number on the Chances pages is reset once, for every player, to the new defaults: the five drop numbers of every enemy, the hand-set chances per enemy and item, every item's rarity, the item shares, Item Spawns and Enemy Spawns. **Your switches are kept** (Items, Enemies, Include Room, Spawn Site, Reroll, Seed, One Weapon Mode, Weapon Limits, Drop Rate, Extra Enemies, Door Chase, Pursuit, Enemies Return, graph styles) and so is every other setting in the file. Before it changes anything, v3.85.0 copies your whole old settings file to **`SH4Refined.ini.before_v3.85_reset`**, in the same folder as `SH4Refined.ini`; it never overwrites that copy. The first Chances row you open says "Chances reset to the new defaults; old ini kept." for a few seconds. The reset happens once: a hidden line `[Randomizer] ChancesReset=385` is written with it, so later starts (and v3.85.1 and later) leave your numbers alone.

**To get your old numbers back:** close the game and copy `SH4Refined.ini.before_v3.85_reset` over `SH4Refined.ini` (or copy only the sections you want back: `[DropTable]`, `[DropFine]`, `[DropRarity]`, `[SupplyWeights]`, `[RandomizerItems]`, `[RandomizerEnemies]`). It is not reset a second time. Note that the old numbers now play differently (see the next point). Packs' own `settings.ini` files and preset texts are not rewritten. If the file cannot be copied or written at that start, nothing is changed and the reset is tried at the next start.

**Drops for the same kill are not the same as in v3.84.** The roll itself changed, so a kill that gave one item in v3.84 may give another item, or none, in v3.85. Hand-set share lists also play differently: a share now only sets the split inside its rarity, and a list is no longer renormalised.

**The four old presets keep their names among the ten** (Classic, Scarce, Brutal, Generous), but their numbers are the new ones.

**What is new**
- **A per-item drop model.** An enemy's five chances (Common, Uncommon, Rare, Legendary, Mythic) are shared among the items of each class: an item's chance is its class's chance times its part of the class. Move an item to a rarer class and the others keep their chances; the chance it frees goes to No Drop. An item that cannot drop (a weapon you already own, the Pistol, the Torch) also gives its part to No Drop. The game and the graphs use the same roll, so the pie shows what the game rolls.
- **New default classes.** Mythic: Silver Bullets, Saint Medallion, Sword of Obedience. Legendary: Pickaxe of Despair, Ampoule, Spade, Richard's Revolver, Rusty Axe. Rare: Holy Candle, Driver, 3-Iron, Aluminium Bat, 3-Wood, 4-Iron, 7-Iron, 8-Iron, Sand Wedge, Pitching Wedge. Uncommon: Medical Kit, Revolver Bullets, Chainsaw, Stun Gun, 5-Iron, 6-Iron, 9-Iron, Putter, Bug Spray, Pistol, Torch. Common: Nutrition Drink, Pistol Bullets, Steel Pipe, Paper Knife, Wine Bottle. A rarer class means a rarer item.
- **Weapons are about 5 % of the drops made (1 in 20) while you own none:** about 1.24 % of kills, one weapon per 80 kills at Drop Rate x1, one per 40 at x2; each weapon you collect can no longer drop, so the figure falls as you collect them. Every enemy's chances still add up to 25 % of its kills at x1, but the Pistol and the Torch never drop and an owned weapon cannot drop (a roll that lands on one gives nothing), so an item really drops on about 24.8 % of kills at x1, a little less as you collect weapons.
- **Five rarity colours:** Common white, Uncommon green, Rare blue, Legendary yellow, Mythic purple; No Drop a darker grey; the class word in the menu rows, the legends and the letters in the Enemy Drops title are coloured too. Not on pickups in the game.
- **Item Rarity:** Share shows the item's part of its rarity's chance; All Weapons shows the weapons' chance per average kill together; a hint line under the pie says it is an average of all enemies (one enemy: Enemy Drops); an owned weapon is drawn dimmed, on Item Rarity and on Enemy Drops.
- **Ten presets, in this order:** Vanilla, Generous, Casual, Classic, Scarce, Balanced, Hunted, Haunted, Brutal, Nightmare. The table under the Preset row has twelve lines (new: Victims, Door Chase, Pursuit, Difficulty). Nightmare sets Enemies to Same World, but only when Enemies is Off.
- **Old three-number rows:** an old three-number `[DropTable]` row in a pack's `settings.ini` or in an old preset text keeps its three numbers and now reads Legendary and Mythic at that enemy's defaults (as far as the row stays within 100 %). A five-number row with 0, 0 stays 0, 0.

**What is not changed:** the ini keys and their words (one hidden key is added, `[Randomizer] ChancesReset`), the enemy drop rows' default numbers, Fog, the HUD and every other page.

**Known limits.** First numbers, judged offline only: how the twelve-line preset table reads at small text, the HUNTING cell, the class colours under the cursor, the reset message's timing, and how a weapon every 80 kills feels.

## v3.84.1 (tested in game 2026-12-25, as part of v3.85.0)

Built and tested offline (the build and the unit tests pass), then played after the release. Known fault: the game's distant lights still show through dark fog. It reworks the fog again, after your three screenshots of v3.84.0.

**No ini key is added or changed and no value is rewritten.** The same Fog settings now draw a different picture than in v3.84.0 (Fog, Density, Colour, Complex Fog, Scatter, Wisps, Ground Fog and In Cutscenes keep their words and their defaults).

**What is different**
- **No more cut-out round the player.** At normal camera distance she carries the same light haze as the ground beside her (at most about a quarter at the thickest settings, less at lower ones); with a far or fixed camera the fog on her rises gradually, to about half at the thickest settings. So there is no clear outline, no missing head and no jagged feet.
- **The fog follows the player's distance slowly:** no pumping when the camera zooms, no pop at a cut to a far camera.
- **The fog thickens smoothly behind the player at every setting**, with no clear ring and no flat wall. Density now means how quickly it thickens behind her (Low slowly, Closest quickly), Fog stays how thick it finally gets.
- **The game's lamp glow near the player is no longer darkened by the fog.** Only the glow far away sinks into it.
- **Item sparkles fade into the fog,** deliberately muted beyond what the distance alone gives: behind fog a sparkle dims and shrinks to a soft glow, and far away it is gone.
- **Refined's Echo doubles, After Shock and Death Presence effects fade into the fog;** an Echo double becomes see-through in fog.
- **Weaker graphics cards get 24 fog slices.**
- **Scatter no longer bleaches lit fog to white.** Lit fog stays a coloured haze (Low a little, High more).
- **Complex Fog drifts in two slow layers** instead of one.

**What is not changed:** the game's own candle and torch flares, the After Shock glow on stunned enemies and Fade In's tar portals are not touched. If they still show through thick fog, tell us (this is on the live check list, not claimed as fixed). With the Playable Eileen hair fix, the soft edge of her hair may fog slightly more than the rest of her.

**Known limits.** First tuning values, judged offline only: how thick the haze on the player is, and how quickly each Density thickens, may need a second round after you have looked at it in the game.

## v3.84.0 (tested in game)

Built and tested offline, then played (the build and the unit tests pass). It is the fog rework plus a second batch: mouse, Seen in Visions, HUD health bars, the randomizer menu and the rarity classes (below the fog part).

Your `SH4Refined.ini` is not rewritten and no stored word changes. Fog Style keeps `Simple` / `Complex` in the ini and every existing key keeps its meaning. **Six keys are new:** `FogWisps` (Low), `FogGround` (Low), `FogCutscenes` (Off), `MouseCamera` (On), `MouseSensitivity` (6) and `ObscureReveal` (Shown). An existing ini gets them added at those defaults the first time the game reads them; no value you already had changes. Two keys are hidden and not added: `FogDebug` (0) and `[Options] MouseHold` (1 when absent).

**What changes for you after the update**
- A player already using Fog now also gets **Wisps** and **Ground Fog** at Low. To turn them off: Effects > Environment > Fog > Wisps Off and Ground Fog Off.
- A player with **Scatter Low or High** gets a different picture: the fog itself is lit by the lamps (before, a glow was laid over it).
- A player with **Complex Fog On** gets a different picture: denser, in thick and thin banks (about 0.7 to 1.3 times the plain fog).
- With **Scatter Off** (and Fog on) no lamp glow shows through the fog any more.
- The thick densities begin closer to the camera; only the character you control stays clear.
- With Fog Off nothing changes.
- **New defaults for you, with no ini rewrite** (see the second batch): pie charts on the four graph pages, the recalibrated rarity classes and class chances (for everyone whose values equal an old default; hand-set values stay), Seen in Visions = Shown, Mouse Camera On.

**Effects > Environment > Fog** (a new page, eight rows: Fog, Density, Colour, Complex Fog, Scatter, Wisps, Ground Fog, In Cutscenes; all grey while Fog is Off)
- **Density.** The fog begins at the density's own distance (at least 100 view units from the camera), not behind your character, and its top comes sooner (Thick x Closest runs from 100 to about 1020). Density Closest now begins at the camera. Low x Low looks as before.
- **Who stays clear.** Only the character you control (Henry or playable Eileen) is kept clear of the fog, by a mask. The companion and enemies fog like the room.
- **Looking up.** An open ceiling or sky fogs like the room's far wall: looking up is as foggy as looking level.
- **Complex Fog (On)** adds density: drifting banks, thicker in places and thinner in others, never thicker than the next level's top. The floor-hugging look moved to Ground Fog.
- **Scatter.** Low / High: the fog is lit by the nearby lamps (the game's own light grid), Low a little, High brightly. Off: the game's glow round lamps is dimmed by the fog, so a lamp behind black fog shows no glow. Complex Fog's banks are not lamp-lit.
- **Wisps** (Off / Low / High, default Low): soft puffs of fog drift past close to the camera, 20 (Low) or 40 (High), never over your character.
- **Ground Fog** (Off / Low / High, default Low): the fog lies thicker near the floor (Low: a little, up to your knees; High: pooled, up to your waist, clearer above).
- **In Cutscenes** (Off / On, default Off): On draws the fog in cut-scenes too, no nearer than 600 view units and no nearer than 1.5 x the scene's own focus, a quarter lighter, so close-up faces stay clean.
- **FogDebug** (hidden, `[ScreenEffects] FogDebug=1`): each fog slice in its own hue and one `fog debug:` log line a room, to find why the fog looks wrong.
- Special filters: Night Vision / Night Mono pale phosphor haze and lamp light at 0.6; Thermal Vision a cold dark fog, no lamp light, wisps near black; Infrared Vision a dark grey fog at half strength; Spirit Vision and Memo Sketch draw no Refined fog (Complex Fog still draws under Spirit Vision).

**Game patch.** One new hook site, `0x433F2E` (5 bytes: `jmp 433C70` at the end of the light grid's driver 0x433F00 becomes a jump to the dll's own function, which copies the lamp light and then goes on to 0x433C70). It is byte-checked and installed the first frame the fog draws; if any check fails nothing is patched, one line is logged, and the grid stays the game's. The fog's own hook stays 0x4EFBCA.

**Known limits** (first-guess tuning; the numbers are one table each in `fog_sim.h`, `foglit_sim.h` and `fogwisp_sim.h`, to be set from live screenshots)
- The mask is a box with a depth band, not her outline: a clear patch of floor at her feet may show in thick fog.
- Lamp light has no depth (the game's grid keeps none): the fog in front of a lamp is lit as much as the fog behind it.
- Lit patches may sit sideways of their lamps on wide shapes (the grid assumes the 4:3 canvas).
- Complex Fog's banks are not lamp-lit (Scatter leaves them flat).
- Ground Fog is measured from her feet: on stairs or a lower floor seen from above the pooling sits at her height.
- No dither: a smooth wall can show faint steps in thick fog.
- Wisps are flat sprites (a wall crossing a big puff shows a hard edge) and may cross other characters' faces in a cut-scene close-up. Their GPU cost is estimated, not measured.
- Lit slices with Ground Fog use 12 vertex rows instead of 16 (the floor gradient is a little coarser).

## The second batch of v3.84.0

**Mouse**
- **Holding a cycle arrow.** Hold the left mouse button on a Left / Right arrow and the value repeats like a held controller direction: one step on the click, the first repeat after about 0.4 s, then faster. It works on the Chances numbers and shares (Item Rarity All Weapons, Enemy Drops Chance, Fine Tune Chance), the weight rows and the number rows (World FOV, Opacity, Mouse Sensitivity and so on). Pickers and action rows still step once a click. Sliding off the arrow stops it. The hidden `[Options] MouseHold=0` switches it off.
- **Known limit.** Voice Volume and the game's own BGM / SE bars still need one click per step with the mouse.
- **Opacity.** Interface > Health Bars > Opacity: Right now raises the value and Left lowers it (before, Right lowered it). The stored value is unchanged.

**Camera**
- **Mouse Camera** (Controls > Camera > Steering, Off / On, default On) lets the mouse turn and tilt the camera while you play; I / J / K / L and the stick still work, and Invert Turn / Invert Tilt apply to it. **Mouse Sensitivity** (1 to 20, default 6, shown as a number) sets how far it turns. It does not act in the pause, menus, cut-scenes, Room 302's first person, or while the game window is behind another one. Existing players get Mouse Camera On.

**Gameplay > Enemies**
- **Seen in Visions** (Hidden / Shown / Ghostly, default Shown; grey while Obscure Victims is Off): with Obscure Victims On, the Otherworld Lens and Spirit Vision now show the hidden victims. Shown: as if Obscure Victims were Off (under the Lens only the victims within its distance, about 1100 units). Ghostly: only a faint see-through shape (no shadow, bar or flames). Hidden: unseen as in v3.83.0. Thermal Vision keeps them unseen; Night Vision and Night Mono show nothing by themselves, with the Lens a Ghostly victim shows as a faint green or grey shape.

**Interface > Health Bars**
- With Placement HUD each bar keeps the row it first got. Killing an enemy leaves its row empty instead of moving the others up; a new enemy takes the first free row. Rows start again when you change room, open a menu, or change Health Bars or Placement.

**Gameplay > Randomizer (the menu)**
- The pie chart is the default graph on all four graph pages (Enemy Drops, Item Rarity, Item Spawns, Enemy Spawns). A stored `Bars` or a missing key now reads as Pie; Strip, Tiles, Odds and Pie stay as chosen; the bar chart is stored as `Strips` from now on. Your ini file is not changed. If you had the bar chart, pick it again.
- Fine Tune shows a second, zoomed pie as the other pages do. Pie captions are OVERVIEW and ZOOMED VIEW (were PER KILL and DROPS ONLY); the strip's second caption is ZOOMED VIEW (was ZOOM: THE ITEMS ALONE).
- Item Filter is All Items / Can Drop / Can't Drop (Set by Hand is gone: the other values already allowed it). The Item row shows the name alone ("Ampoule", not "Ampoule - Rare").
- The Rarity row's line says what it does: "Set Torch to Any Kill class."
- The Silver, Pistol and Revolver Bullets are never grey and always can drop, whether or not you own the gun.
- The Enemy Drops graph title is no longer cut off: all five class numbers (C U R L M) show.
- **Names.** The enemy picker now says **Sniffer**, **Tough Sniffer** and **Bottom** (Twin Victim as before). These are the names you chose; our notes do not confirm any of them as the game's official name. The ini keys are unchanged.

**Rarity classes and drop chances** (new defaults)
- **Mythic:** Silver Bullets, Saint Medallion, Sword of Obedience. **Legendary:** Pickaxe of Despair, Ampoule. **Rare:** Richard's Revolver, Rusty Axe, Spade, Stun Gun. **Chainsaw** and **Revolver Bullets** are Uncommon. The other items sit in Uncommon or Common by use and strength; no item is "Any Kill" by default.
- Weapons are now about 5 % of a weak enemy's drops (they were about 15 %); healing and pistol ammo drop about three times as often (Nutrition Drink and Pistol Bullets about 9 % of kills each on a weak enemy).
- **How rare:** the Saint Medallion (and Silver Bullets, Sword of Obedience) drops about once in 6,000 kills of a weak enemy, once in 300 downs of Walter. Any Mythic item: about 1 in 2,000 weak kills. Any Legendary item (Pickaxe, Ampoule): about 1 in 1,000, each of the two about 1 in 2,000. Each class is rarer than the one before it: a Common weapon 0.24 % a kill, Uncommon 0.17 %, Rare 0.15 %, Legendary 0.05 %, Mythic 0.017 % (weak enemy at Drop Rate x1). Stronger enemies drop the higher classes more often.
- The five class chances per enemy are recalibrated (a weak enemy: 21.25, 3, 0.6, 0.1, 0.05 %; a named ghost 10.5, 8, 5, 1, 0.5 %; every row still 25 % of kills at x1). A drop table row or Supply Weights list that equals an old default reads as the new one; a hand-set value stays exactly. Nothing is written into your ini because of this; a hand-set share still splits its own class.

**Game patch.** One more hook site: `0x525E41` (5 bytes: the call that answers "is the left mouse button down" in the Options row input), installed at the first Options frame, byte-checked; if any check fails nothing is patched and the mouse clicks once a step as before.

**Known limit of the second batch.** Voice Volume and the BGM / SE bars: one click per step (see Mouse). The Ghostly look, the camera's turn rate per mouse count and the second Fine Tune pie's layout are first guesses until seen in the game.

## v3.83.0 (tested in game 2026-12-20)

Built and tested offline (the build and the unit tests pass), but not yet tried in the game.

Your `SH4Refined.ini` is not rewritten and no stored word changes. Fog Style keeps `Simple` / `Complex` in the ini, Enemy Health keeps `Off` / `Locked Target` / `All Near`, and every existing key keeps its meaning. Only the names the menu shows have changed, plus the new rows below.

**Gameplay > Randomizer > Chances > Enemy Drops**
- New Drop Rate scale. For every enemy you did not tune by hand, No Drop is now 93.75 % at x0.25, 87.5 % at x0.5, 75 % at x1 and 50 % at x2 (x1 was 88 % before). This changes how often enemies drop items for everyone who did not hand-tune the table: at x1 a kill drops an item 25 % of the time, up from 12 %.
- Drop Rate has a new level, x0.25 (ini word `Very Rare`). The default stays x1.
- A table row you set by hand stays exact. A row still at the old default of its own enemy is read as the new default (nothing is written until you edit a row).
- Graph = Pie shows a second pie beside the first on Enemy Drops and Item Rarity: the first is as before, the second shows only the drops, rescaled to 100 %.

**Holding Left / Right on a value row.** One rule for every row: a tap is exactly one step, the first repeat comes after 0.4 s, it speeds up smoothly, and the top speed is 25 % of the row a second. A pause starts the next hold slow again, holding into an end buzzes once, and reversing works at once.

**Mouse.** Clicking the label of a Preset, Tuning, pack or combo row no longer hits the left arrow's area, so clicking the arrow steps the value.

**Gameplay > Enemies**
- New row Obscure Victims, Off / On, default Off. On hides the victims' ghosts (victims, Cynthia, Jasper, Andrew, Richard) at any distance: body, shadow, flames, health bar, glow and trail. Sounds, grabs, damage, cut-scenes and hauntings stay. Richard's and the Patient's echo afterimage may still show.

**Randomizer.** Jasper can now be made in any room: his flame file is loaded together with him. If it cannot be read he stays as placed, as in v3.82.1.

**Interface**
- "Enemy Health" is now a folder, Health Bars >, with three rows: Health Bars (Off / Target / All), Opacity (100 % by default, down to 10 %) and Placement (Enemy by default, or HUD: a list of up to four bars at the right edge, your target first). Opacity and Placement are grey while Health Bars is Off.

**Effects**
- "Setup" is now "Environment". The five fog rows moved there from Depth of Field, which keeps In Play, In Cutscenes and Back.
- "Fog Style" is now shown as "Complex Fog", Off / On.
- The six special filters (Night Vision, Night Mono, Thermal Vision, Spirit Vision, Infrared Vision, Memo Sketch) always run at Ultra. The Filter Strength row shows Ultra, locked, while one is on; your stored value is kept for the other filters.
- Memo Sketch: no blotchy paper grid, no Refined fog under it, a stronger lift for dark edges. Lit near walls may lose some mid-grey outlines.
- Rust: the enemy health bars use the stock look again.

## v3.82.1 (tested in game)

A crash fix for v3.82.0. Nothing else changes; no ini key is added or rewritten.

- The randomizer could make Jasper in a room where the game has not loaded the textures of his flames (it loads them in only a few rooms). The game then crashed as he faded in, for example in the Subway with Gameplay > Randomizer > Chances > Enemy Spawns > Ghosts Appear set to Any Time (after his death the same could happen with Story). Jasper is now made only in rooms where his flame textures are loaded; anywhere else that enemy stays as placed. Enemy copies, ghosts that follow you through a door and ghosts that come back to a room use the same test.
- The log's randomizer session summary counts how many times Jasper was kept out for this.

## v3.82.0 (tested in game)

Fine Tune gets three new rows, Effects > Setup shows the preview picture, and the Otherworld Lens preview behaves as in play. No new ini key.

### New
- **Fine Tune > Enemy**: pick the enemy on the page itself (the same enemy as Enemy Drops). The value shows how many items you set by hand, for example "Hummer (3 set)"; for long names the line under the rows says it.
- **Fine Tune > Item Filter**: All Items, Can Drop or Set by Hand decides which items the Item row steps through. When none passes, Item is grey ("No item passes the filter.").
- **Fine Tune > Tuning**: Copy an enemy's drop numbers and hand-set chances, then Paste Here or Paste to Family (Weak, Strong, Ghost or Named enemies). Pastes that would replace your hand-set chances, and every family paste, ask for a second Enter. A paste is a normal edit: it turns the enemy yellow, Save keeps it, and leaving with No undoes it.

### Changed
- Effects > Setup now shows the same preview picture as Effects (plain black with Preview Off), so Preview and Darkness can be seen where they are set. Moving between Effects and Setup does not reload or fade the picture again.
- Otherworld Lens preview: the lens sits on the ghost in the stock preview picture (it sat on Henry before), and she fades and flickers in and out with the lens, as in play. Night Vision, Night Mono and Infrared Vision show her in their colours; Thermal Vision keeps her hidden; under Spirit Vision her glow follows her.
- A step that the Item row refuses now buzzes.

### Known limits
- Your own preview pictures (F7 shots, PreviewImage) without a cold layer keep the lens at its fixed spot and show no fade.
- With several ghosts in one picture the lens aims at the middle of them.
- A Live pause shows the paused frame as the game drew it: the lens where it was in play, no fade.
- The Spirit Vision glow of the preview ghost is cut as a rectangle around her.
- Not yet run in the game.

## v3.81.1 (tested in game)

Two menu faults of v3.81.0 fixed. Nothing else changes; no ini key is added or rewritten.

- The Options menu ran out of room for its texts, and every text past the end showed the Monitor row's grey line ("Only one monitor is connected now."): the Gameplay tab's name and several description lines. The room is larger now, a text that could not be placed shows empty instead of another row's words, and a build check counts every menu text.
- Effects > Depth of Field: Fog shows the word Thick, and Fog Density the words Very High and Closest. v3.81.0 showed empty values there (the settings themselves worked).

## v3.81.0 (tested in game)

Chances made clearer, thicker and fancier fog, Infrared Vision as a special vision with glowing night visions, a Darkness setting, a Difficulty row that works in a running game, and an Otherworld Lens that hides far ghosts.

### Chances

- All Ghosts is now All Victims (its text names Cynthia, Jasper, Andrew, Richard and Walter). By Share is now Any Kill (the ini word stays `Weapon`). Follow Rarity is now Reset Item: it puts the item back to what its rarity gives, and is grey, with the reason, until you have set it by hand.
- Reset This Enemy asks first: press Enter, then Enter again within 6 seconds.
- Fine Tune has headers under the bars (HEAL, AMMO, CHARMS, WEAPONS), shows the real chance per kill in the rarity colour, and outlines the cells you set by hand. The Chance line says "1 in N". The Item row shows the rarity after the name.
- Holding Left / Right on a Chance cell repeats and speeds up on a long hold.
- After you load a preset, the table at once compares YOURS with the preset, line by line; a full match says so. Coming back from a child page no longer loses the table.
- The Enemy Drops and Item Rarity graphs follow Drop Rate. Greyed Share rows say why.
- Every description on the Chances pages is one line and no longer runs into the table or graph. Limit: this shortens the All Victims description.
- Ghosts Appear > Any Time now really brings Andrew into the random ghosts, with the same rules as the others (knocked down, pinned by a Sword, follows through doors). Pinning him in Water Prison before his story scene plays that story moment early. If another mod changed his game code, he stays out.

### Fog

- New Fog level Thick, and new Fog Density words Very High and Closest: fog that starts close around you. You are never fogged yourself. Your old settings look exactly as before.
- New Fog Style: Simple (as before) or Complex, drifting uneven layers of fog in the style of Silent Hill 2, thicker near the floor. It follows your Fog, Fog Density and Fog Colour. Spirit Vision shows faint pale layers with Complex; Simple still shows none there.
- Fog Scatter is easy to see now: lamps, windows and bright lights glow into the fog in its colour, stronger with thicker fog.
- Fixed: the fog ended in a hard horizontal line in the One Truth room.

### Filters and visions

- Infrared Film is now Infrared Vision, a special vision: last in the Filter list and offered by Toggle Vision. It is a near-infrared scope: grey-white picture, cloth, skin and plants bright, water and glass dark, wet things gleaming, a lamp's cone, a faint scanline. Its fog falls into black with distance. Old inis keep working and are never rewritten.
- Night Vision, Night Mono and Infrared Vision have their own blinding glow from lamps, windows and daylight; it works with Bloom Off and adds to Bloom when Bloom is on. The goggles adjust like real ones: glare builds in half a second and fades over two.
- Enemy health bars have their own look under Infrared Vision and Memo Sketch (pencil and ink), and Night Mono's look under Red Remains and Rust. Item Shine is a bigger white glint under Infrared Vision and an ink star under Memo Sketch.
- Rust is redesigned: the picture itself corrodes, rust-brown creeping from edges and crevices, lit areas stay clean.
- Memo Sketch at Ultra is High made stronger: heavier lines, lighter grainy paper.
- Red Remains has stronger reds with a faint glow and a heartbeat that quickens as your health falls.
- Limit: enemy eyes shining back under the night visions are not built.

### Darkness

- New Effects > Setup > Darkness: Off (the default), Low, High, Pitch Black. It takes the game's lights away; lamps and windows lose most. Bloom's glow goes down with its light.
- HUD, menus and cut-scenes are not darkened (it fades out in half a second in a cut-scene). Night Vision, Night Mono and Infrared Vision see through it; Thermal and Spirit Vision keep it.

### Gameplay

- New Gameplay > Combat > Difficulty (Easy, Normal, Hard): changes the game you are playing. Pick, then Enter. Damage taken, healing, pickup ammo, room items and enemy damage and speed change at once; enemy health changes when they next appear. It lives in your save, not the ini. Greyed on the title screen.
- Number and percentage rows (World FOV, Stereo Width, Shadow Darkness, Vision Duration and Cooldown, the Room 302 and Henry's Body sliders) keep moving while you hold Left / Right, and stop at the ends instead of wrapping.
- Limit: the value arrows stay in place while you scroll names on the Chances pages, but are fixed per page, not at one position across all menus.

### Otherworld Lens

- With the lens On, ghosts far away are unseen. From about 1100 units they flicker and fade in, fully visible at 450, and fade out as you leave. A ghost that rushes you is solid before it arrives. Its shadow, health bar and glows come with its body. Cut-scenes are unchanged; under Thermal Vision ghosts stay hidden as before.

### Fixes

- Fixed the fog line in the One Truth room (see Fog).
- Chances: the table no longer goes missing when you return from a child page.
- If the vision glow cannot be drawn, the old highlight flare is used under Night Vision and Night Mono.
- If anything goes wrong reading a ghost, the lens veil switches itself off for the session.
- This version is new and has not been tested in the game yet.

## v3.80.0 (tested in game)

A new Gameplay menu around drops and rarities, a Toggle Vision key, four new filters, distance fog and a redone Otherworld Lens.

### Gameplay

- The Options menu is re-ordered. Medallion is now on Combat. Supply Drops is the Drop Rate row of Enemy Drops. Ghosts Appear is on Enemy Spawns. One Weapon Mode and Weapon Limits are on Randomizer, one row each.
- The Item Types, Enemy Types and Supply Weights pages are gone; Chances now holds every drop and spawn setting: Enemy Drops, Item Rarity, Item Spawns and Enemy Spawns. Your saved settings still load.
- Drops now know five rarities: Common, Uncommon, Rare, Legendary and Mythic, and weapons keep their own band beside them. Enemy Drops has a Rarity row and one Chance row for the rarity you picked, instead of three number rows. The graph title shows all five numbers of the enemy, and the legend lists six groups.
- Chance is grey ("No item has this rarity.") while no item with a share above 0 holds the picked rarity. Legendary and Mythic start empty, so give an item that rarity first.
- New page Chances > Item Rarity: pick an item, set its rarity (a weapon can also be By Share, the old behaviour), its Share, or all 25 weapons' share together. The graph colours every item by its rarity. Reset This Page restores the default rarities and shares.
- The ini keeps only what you changed: a new `[DropRarity]` section lists the items you moved to another rarity (one line each; an item at its default has no line). `[DropTable]` lines may carry five numbers (common, uncommon, rare, legendary, mythic); a line with three numbers still works and stays as it is. A new key `[Randomizer] GraphRarity` stores the Item Rarity graph style. Every existing drop table, preset and ini plays exactly as in 3.79.
- Chances shows an overview table under its rows: the eight things a preset can change, what you have now beside what the chosen preset would make of it, changed lines marked. After Enter it says "Enter again loads <Preset>"; after the load it shows Before and Now.
- The four built-in presets no longer touch the Randomizer's switches (Items, Enemies, Reroll and the rest keep your choice). They set the five drop numbers and give every item back its default rarity. Classic is exactly the new-install settings. A preset or pack that has a `[DropRarity]` section replaces your whole rarity allocation, and Undo puts your old one back. Old presets and packs that still carry the Randomizer switches load and apply them as before.
- Fine Tune's "Follow Group" is now "Follow Rarity", and its graph title says again how likely any item is for that enemy. "Needs Supply Drops on." now reads "Needs Drop Rate on.". Item Rarity, Item Spawns and Enemy Spawns are grey, with their reason, while Drop Rate, Items or Enemies is Off. Saying No when you close Options puts back the rarities as well as the numbers.

### Effects

- Spirit Key is now Toggle Vision (Effects page): Off, Night Vision, Night Mono, Thermal Vision or Spirit Vision, and the key (G, or both strafe buttons) flashes into that vision and back. An old setting of On keeps working and counts as Spirit Vision. Vision Duration and Vision Cooldown, with Cutscene Filter and Preview, are on the new Effects > Setup page; the two timers are grey ("Needs Toggle Vision on.") while it is Off. Changing the Filter during a vision ends it.
- Fourteen filters, grouped by kind: None; Vivid, Vignette, Sepia, Red Remains, Infrared Film; CRT, Old Film, Rust, Memo Sketch; then the four special visions. Your saved Filter is kept.
- New filter Red Remains: the world turns grey and only reds keep their colour (blood, red doors, red lights); Ultra keeps richer reds and a colder grey. New filter Infrared Film: pale bright areas, dark skies and water, teal shadows. New filter Rust: rust stains and dried blood gather in the dark parts and toward the edges of the picture, like an old corroded pane. New filter Memo Sketch: the world as brown ink lines on old beige paper, like the memos in Room 302.
- New distance fog on Effects > Depth of Field: Fog (Off, Low, Medium, High, Ultra), Fog Density (how near it begins), Fog Colour (World gives each world its own tint, or Grey, White, Black, Brown, Green, Blue, Red) and Fog Scatter (lamps and bright things glow into the fog). It shows in play only, fades over half a second at cut-scenes and the pause, and never covers the player. There is no fog in Room 302's first-person view, in a room whose depth cannot be read, or under Spirit Vision; Night Vision, Night Mono and Thermal Vision give it their own look. The three rows under Fog are grey while Fog is Off.
- Otherworld Lens redone: near a ghost the picture bulges around the ghost, the colours split red and blue and the edges darken, all growing as the ghost comes closer (from about 1500 units, full when close). The lens works in play only and fades out in cut-scenes, the pause and menus. Night Vision and Night Mono keep half the colour split, Thermal Vision has none, and Spirit Vision now gets the bulge too. The Effects preview shows the lens on a ghost that comes and goes every 8 seconds.

### Fixes and notes

- The hidden keys `LensBase` and `LensOtherworld` no longer do anything and are never rewritten; `LensAlways` now applies in play only.
- Old inis, presets and Content Manager files stay readable; no existing ini value is changed.
- This version is new and has not been tested in the game yet.

## v3.79.0 (tested in game)

Fixes from the first live look at the Chances pages, new defaults for a new install, and stronger low Bloom levels.

- Chances: Left now lowers the Common, Uncommon and Rare chances and the Fine Tune cells (it only buzzed before); holding Left repeats and speeds up like Right, and the weapon / group share rows step the same both ways.
- Chances: the graph under Enemy Drops, Item Spawns and Enemy Spawns now belongs to its page. It fades in and out with the page and no longer shows over the Chances page while that fades in.
- Pistol and Torch now take part in enemy drops like every other item: their Fine Tune cells can be edited, are no longer greyed, are saved and loaded, and show in the graph like the rest. (A drop is still skipped when the game cannot show a pickup message for it.)
- Weapon Limits now starts at Off for a new install, so every weapon, including the Steel Pipe, Cutter Knife, Spade and Stun Gun, can be placed and dropped. The row stays; Safe is still there.
- Golf clubs you already own stay available to enemy drops and item spawns (they break); other weapons you own still stay out.
- New default weapon shares. Item Spawns: 1.00 % for each weapon that is not a golf club, 0.25 % for each golf club (16 % of the list in all). Enemy Drops: each weapon that is not a golf club drops on 0.5 % of kills from a default enemy, each golf club on 0.05 % (any weapon on about 7.1 % of kills). The other items shrink to make room.
- The four built-in presets (Classic, Scarce, Brutal, Generous) start from these defaults and carry Weapon Limits Off.
- The six victim ghosts show their first names in the menus and graphs: Jimmy (Victim 01), Steve (04), Eric (10), Peter (12), Sharon (13), Toby (14). Their ini keys do not change.
- New defaults for a new install (an existing SH4Refined.ini keeps every value it has; nothing is migrated):
  - Randomizer: Items Same World -> Off, Include Room On -> Off, Enemies Same World -> Off, Spawn Site On -> Off, Eileen Outfit Random -> Off, Reroll By Room -> Off.
  - Items: Item Shine On -> Off, Item Stacks Off -> On, Supply Drops Off -> Normal.
  - Enemies: Door Chase Off -> Both, Enemies Return Off -> By World.
  - Powers: Spirit Key On -> Off (every other power was already Off).
  - Unchanged because they already match: Move Speed Normal, Regeneration Off, No Clip Off, One-Hit Kill Off, Dark Pact Off, Quick Charge Off, Life Steal Off, Unbreakable Off, Lock-On Walk On, Toolbelt 10 Items, Discard Broken On, Medallion Normal, Extra Enemies Off, Pursuit Normal, Reveal Method Portal.
- Two value words renamed: Grab Escape "Stock" is now "Normal" and Ammo Saver "Normal" is now "Off". An ini that says Stock or Normal still works.
- Texts: Unbreakable and Discard Broken now say "clubs" / "a club"; Effects > Filter Strength > Ultra now says it goes beyond High.
- Depth of Field: High is now about half way between Medium and Ultra (it was nearly as strong as Ultra). Low, Medium and Ultra are unchanged.
- Bloom: Low, Medium and High glow more, rising toward the unchanged Ultra (Low about half of Ultra's glow, Medium 0.6, High 0.8), at the same cost.

## v3.78.0 (tested in game)

The Randomizer gets its own chance pages: what each enemy drops can be set per enemy, and even per item, the item and enemy
shares can be moved in whole groups, every table can be seen as a graph in five styles, and four presets load a whole
randomizer setup in one go.

## What changed for a player

**Enemy drops (Gameplay > Randomizer > Chances > Enemy Drops)**

- Every enemy of the Enemy Types list has its own drop row: the chance per kill of a common, an uncommon and a rare item (on
  Supply Drops Normal; Rare halves the numbers, Abundant doubles them). The rows start at exactly what the game used before
  (weak monsters 11.45 / 0.5 / 0.05 %, strong monsters 9.9 / 2 / 0.1 %, victims' ghosts 7.75 / 4 / 0.25 %, the named ghosts
  5 / 4 / 3 %, Walter 7 / 4 / 1 %). The page shows the enemy's "any item" chance and "1 kill in N". Whitestool never dies, so its
  numbers are greyed.
- An enemy's total cannot pass 100 %; the page stops there. After the Abundant factor the total is held to 100 % again.
- Five enemies that drop but are not in the Enemy Types list (Wall Man and its two stronger kinds, the second Wheelchair, the
  Patient) have rows in the ini only.

**Fine Tune (Enemy Drops > Fine Tune)**

- For one enemy any single item can be set by hand to a chance per kill (0.01 % steps). That item has exactly that chance; every other
  item keeps what the three numbers and Supply Weights give it, so setting one item moves nothing else. Items you set carry a star.
  "Follow Group" gives an item back to its group, "Reset This Enemy" clears the enemy's numbers and all its items.
- Pistol and Torch cannot drop (no pickup text yet); they are greyed with the reason.

**Chances pages and share rows (Gameplay > Randomizer > Chances)**

- A new Chances folder on the Randomizer page. Its share rows move a whole group in 0.5 % steps and refit the others by their own
  ratios: Ghost Share (Victims + Story Ghosts of Enemy Types), Healing Share (Drink + Ampoule + Kit), Ammo Share (the three ammo types)
  and Weapon Share (the 25 weapons). They edit the same records as the Item Types and Enemy Types pages, so both always agree.
- Item Spawns and Enemy Spawns pages show what a pickup spot or a monster becomes in the same picker-plus-graph shape.
- A Preset row loads one of the four built-in presets below: Left / Right picks the name, Enter asks "Press Enter again", a second
  Enter within six seconds loads it. Leaving the row or picking another name drops the question.

**Five graph styles**

- Every Chances table page can draw its numbers as Bars, Pie, Strip, Tiles or Odds (a text list: "Nutrition Drink 3.82 %  1 in 26").
  On Enemy Drops, Tiles shows the whole table at once: 21 enemies by 34 items. Hand-set items carry a dot; items that cannot drop are
  dimmed. Each page remembers its own style.
- The graph uses no text from the game's text queue, so the rows and descriptions keep all their room. It keeps its colours under
  Thermal, Spirit, Night Vision and Night Mono. If the graph ever fails to draw it switches itself off for the session and the page
  still works as rows.

**Four built-in presets**

Each preset sets every randomizer setting and nothing else (not the seed, the graph styles or Eileen's outfit): Items, Include Room,
Enemies, Spawn Site, Reroll, Weapon Limits, One Weapon Mode, Ghosts Appear, Supply Drops, Extra Enemies, Enemies Return, the three
weight lists and the whole drop table. Loading one replaces the other's settings completely and clears your hand-set drop items.

| Preset | What it does |
|---|---|
| Classic | everything at the shipped default (Supply Drops Off) |
| Scarce | Supply Drops Rare; every enemy's common number x0.6; nothing else changed from Classic |
| Brutal | Enemies All Worlds; the ghost share of Enemy Types raised to 50 %; Extra Enemies x2; Enemies Return By Room; Supply Drops Rare |
| Generous | Supply Drops Abundant; every enemy's rare number x2 and uncommon x1.5; the healing share of Item Types x1.5 |

The presets are built into the mod: no files are added to the game folder. The values a load replaced are kept in
`SH4Refined\data\presets_undo.ini`. To share your own drop design, put it in a pack's `settings.ini`.

**New ini sections and keys**

- `[DropTable]`: one key per enemy (`Hummer = 11.45, 0.5, 0.05`): common, uncommon, rare in percent, up to three decimals, 0 to 100.
  A row over 100 % in total is scaled down to 100 % and logged once; a bad row keeps its default. The five extra rows
  (`WallMan`, `WallMan2`, `WallMan3`, `Wheelchair2`, `Patient`) are written only when you change them.
- `[DropFine]`: `<Enemy>.<Item> = percent` (for example `Hummer.Drink = 6`), only for hand-set items.
- `[Randomizer] GraphDrops`, `GraphItems`, `GraphEnemies`: Bars, Pie, Strip, Tiles or Odds (default Bars).
- Presets and packs carry `[DropTable]` and `[DropFine]`; a file with either section replaces your whole `[DropFine]`.

## What stays the same

- An unedited drop table drops exactly as v3.77.1 did: same chances, same items, same draws for the same seed (tested for all 26 rows,
  three levels, both Supply Weights modes). Supply Weights, ClassTilt, the lying caps (64 anywhere, 10 a room) and the 2-minute fade
  are unchanged. The sixteen weight pages stay as they were.
- A story ghost the Randomizer turned into another type still rolls the ghost class of v3.77.1, whatever the table says.

## Technical list

- `droptable_sim.h` (pure): the 26 rows, 34 cells, the class defaults, `DtMasses` (the arithmetic `DropWtMasses` always had, now shared),
  `DtNominal` / `DtNominalRaw`, parse and format of both sections, the edit clamp. `dtstore.inc`: ini read, poll and whole-section
  write (500 ms settle), Options snapshot / discard. `drops.inc`: kill -> row (`DtRowOf`), `DropDecideFine` (a row with cells), the log
  names the row and its chances when edited (default rows log as before).
- `chances_sim.h` / `chances.inc`: share rows (`CnGroupStep`), pickers and number steps, the graph input. `graph_sim.h` / `graph.inc`:
  the five styles' geometry (pure) and the draw (untextured quads and triangles, the device state saved and restored, its own 5 x 7
  pixel font, a fault disables the graph for the session).
- Presets: `preset_sim.h` / `presets.inc` read `[DropFine]` as a whole section (`PsFile.fine`, undo through `[PresetUndoFine]`);
  223 preset keys (197 + the 26 drop rows). The four presets are generated by `test\presetgen_test.c` from the real headers into `src\chances_presets.h`.
- Layout: three new pages for Chances, Enemy Drops and Fine Tune (and two more for the spawn pages), the Randomizer page at 11 rows.
- Tests: `droptable_test`, `chances_test`, `graph_sim_test`, `presetgen_test` and additions to `preset_sim_test`, `layout_sim_test`.
- For the SH4 Content Manager: `cm\RANDOMIZER_MODEL.md` and `cm\drop_vectors.json` (77 cases) describe the format and the arithmetic.

## Not looked at one by one

- Everything above: the ini write and read of the two new sections and the poll, the preset load / undo of `[DropFine]`, the Chances
  pages (row steps, descriptions at their lower position, mouse), all five graph styles on every aspect ratio and under the special
  filters, the share rows against the weight pages, and the drop rates over a play-through (Supply Drops Rare / Normal / Abundant
  against the numbers on the page). Log: "supply drops: ... fine tune N" in the session line.

## v3.77.1 (tested in game)

Two small changes on top of v3.77.0: the Roll Weights rows are gone, and the over-the-shoulder camera is no longer held
back by the invisible block over the pit in the Wall Boss room.

## What changed for a player

**Options**

- Randomizer > Item Types and Randomizer > Enemy Types no longer have a "Roll Weights" row. One press could replace a
  carefully set list of shares with random ones. Roll Now (the seed) and Reroll stay as they were. Your shares in
  `[RandomizerItems]`, `[RandomizerEnemies]` and `[SupplyWeights]` are untouched; edit them in the weight rows or the ini.

**Camera**

- Wall Boss room (One Truth): the over-the-shoulder camera can zoom out from you across the pit. An invisible, model-less
  block over the hole used to hold the eye in. The eye now passes that block and is still held by the room's real walls,
  floor and ceiling. Other rooms are unchanged. Hidden key `[Camera] PitPass` (default 1; 0 = as v3.77.0; not written to the
  ini, not in the menu). Playable Eileen's own camera is not touched.

## Technical list

**Roll Weights removed**

- `randomizer.inc`: the two action rows, `RzRollList`, `RzInRollItems` / `RzInRollEnemies`, their descriptions and texts
  (`RZV_RI_*`, `RZV_RE_*`), `g_rzRowRollI` / `g_rzRowRollE` and their yellow-mark test; `RZ_ROWS_MAX` 10 -> 8.
- `layout_sim.h` / `layout.inc`: `OLS_RZ_ROLLITEMS`, `OLS_RZ_ROLLENEMIES` and their rows and input cases.
- `layout_data.py` (staging\options_layout\tools): both rows and the `roll` argument of `WEIGHTS`; `ol_words.h` regenerated
  with `gen_ol_words.py` (316 -> 314 rows, 4 texts and 2 word pairs less); PLAN.md and mockup.html regenerated.
- `wtstore.inc`: `WtRoll`, `g_wtRolls`; the session log line "weights: session: ..." loses its "N Roll Weights" count.
  `weights_sim.h`: `WtRollWeights` removed (nothing else used it).
- `v365_iface.h`, `menuclick.inc`: declarations and comments.
- `tools\logcheck.py`: the session line's Roll Weights count is optional (older logs still read); `test\logcheck_test.py`.
- Tests: `weights_sim_test.c` (`TestRoll` removed), `rzset_test.c` (vectors no longer made with `WtRollWeights`),
  `layout_sim_test.c` (the two rows out of the expected pages).

**Camera pit block**

- `camera_sim.h`: `CAM_PIT_*`, `CamPitRoom`, `CamPitIn`, `CamPitFace`, `CamPitExit`, `CamPitRule` (the whole rule over a ray,
  at most 2 queries).
- `camera.inc`: `CamGameQuery`, `CamRayGame` (pit branch), `CamFrame` (context, once-a-visit log lines), hidden key read
  `CamReadPitPass` (at start and at every ini read), log lines "camera: pit pass: ...".
- `test\camera_sim_test.c`: `TestPit` (faces with both signs, outer box, a face moved 3 u or tilted 3 deg, wrong room,
  exits that cross / end inside / miss / start inside, NaN, the whole eye with the pass on and off).

## Not looked at one by one

- Wall Boss room, over-the-shoulder camera: stand on the ring, turn the camera across the pit; the eye should zoom out
  past the hole (not stop at about 200 u) and never end up outside the room's walls. The room's collision file was
  matched by geometry (stage 0x0B room 7 = st07.bin), not seen in the game.
- Log (Log Level 2 or 3): "camera: [Camera] PitPass 1 (hidden)" at the start, "camera: pit pass: ..." once the first
  time the rule frees a ray, and a total when the visit ends.
- Randomizer > Item Types and Enemy Types: no Roll Weights row; the page's rows, Back and the cursor return are right.

## v3.77.0 (tested in game)

Options tidy-ups, a calmer Old Film, depth of field for one room on NVIDIA cards, a diagnostic for the stretched Twin
Victims, and a progress bar in the installer.

## What changed for a player

**Fixes**

- Depth of Field: on graphics cards whose read back gives zeros (seen on NVIDIA under dgVoodoo2 Direct3D 11), the Wall Boss
  room (One Truth) now gets the walls' own depth again. The high walls above the drapes blur with the room instead of
  staying sharp. Other cards and other rooms are unchanged. Hidden key `[ScreenEffects] DofHoleFillUnprobed` (default 1; 0 = as v3.76.0).
- Sound > Voice Volume: hold Left or Right to repeat, like Music and SFX Volume.
- The stretched Twin Victims some players saw in the Subway men's restroom: the cause is NOT found. By the author's decision
  nothing gates enemies (no guard on Twin Victims, in any room). Only a diagnostic log line was added (see Log).

**Options**

- Every Options page keeps its blue folders together in one block. Rows that moved: Display (Wide Screen after Renderer, then
  Brightness, Gamma), Controls (Buttons, Camera, Room 302 at the end), Gameplay (Custom Content right after Randomizer),
  Items (Supply Weights last), Randomizer (Item Types and Enemy Types after Reroll).
- Effects Volume is now called SFX Volume.
- Display > Frame Rate offers 120 and 180 by default (`[Window] HighFrameRates` = 1; 0 hides them). The default rate stays 30.
- Effects > Preview: Off, On, Live. "On" was called "Stock" (the ini still writes `Stock` and reads `On` too).
  Off now shows a plain black background on every preview page (it showed the game's menu background). Switching between
  the three values is instant.
- The preview picture now fades away when you leave the page also with a filter on (Night Vision, Night Mono, Thermal and
  Spirit Vision still switch at once).

**Effects**

- Old Film is calmer: the brightness no longer flickers 30 times a second, it drifts slowly (a cycle of about a second,
  about 0.6 %). Thinner grain, fewer and fainter dust specks, hairs and scratches. Tone and burnt edges are unchanged.
  There is no hidden key to get the old flicker back.

**Installer**

- One progress bar line while it checks and copies files (dark red bar, percentage, what it is doing). Off when the
  window is narrow, the output is redirected, or `SH4R_NOBAR` is set. The layout step prints one summary line; the full
  list stays in the report and in `SH4Refined\data\install\layout.txt`.

**Log**

- At Log Level 2 or higher (Gameplay > Log Detail) each Twin Victim seen in Subway room 2:3 writes one diagnostic line
  (variant, skeleton and animation state, bone pool, bodies in the room). No gameplay change.
- At Log Level 3 the Depth of Field radius marking writes one line per room ("the focus radius's marking: ...").

## Technical list

**M-build (Options, sandbox sb0)**

- `screenfx.inc` `FxBackdropC`: leave branch fades with plain filters (new `g_fxLeaving` keeps `FxBackdropFilter` over the
  fading picture); the four special filters (`PvPageDraw` layers wait for an opaque picture) still pop. New `FxBlackBackdrop`
  (PvBlack quad) for Preview Off on the Effects pages and the Shadows page. `pvfade_sim.h` `PvFadeValueSwitch` + `lastMode`.
- `preview.inc` / `preview_sim.h`: "On" screen word; `PvParseMode` also reads `On`; the writer stays `Stock`.
- `sound.inc` `SndVoiceIn`: `0x5542C0` -> `0x4F85A0` (InputMenuKeyRepeat).
- `layout_data.py` (staging\options_layout\tools), `layout_sim.h`, `ol_words.h` (generated), `gen_ol_words.py`: row order,
  SFX Volume, Preview words, Old Film line "Old Film: faded, burnt edges, dust and scratches."
- `sh4windowmod.c`: macro `OLW_SOUND_SFX_VOLUME_D`; `kIniKeys` rows `FrameRate` (text), new `HighFrameRates` (default 1, read by
  `IniInt`, no `kIniNewUser` row), `Preview` (text). Keys: `[Window] HighFrameRates`, `[ScreenEffects] Preview`.
- Tests: layout 7605, ol_words 47829, preview_sim, pvfade, volbar, sound, inikeys, inival and others: all 0 failed.
- Log texts that say "Effects Volume" were left (log-check tests match them).

**F-build (Old Film)**

- `screenfx.inc`: `OLDF_FLICKER` 0.035 -> 0.006, new `OLDF_FLICKER_HZ` 1.2, `OLDF_GRAIN` 0.12 -> 0.08, `OLDF_SPECKS` 0.90 -> 0.65,
  `OLDF_DUST_MAX` 3 -> 1, `OLDF_HAIR_P` 0.10 -> 0.03, `OLDF_SCRATCH_P` 0.18 -> 0.05; `FxConsts` uses `OfDrift`.
- New `oldfilm_sim.h` (`OfDrift`, smoothstep value noise), `test\oldfilm_test.c`, `test\build_oldfilm_test.cmd`
  (7 checks, 0 fails); `preview_sim_test.c` look row updated.

**D-build (Depth of Field)**

- `dof_sim.h`: `DOF_HF_UNPROBED_DEF`, `DofHfKnownClosed`, `DofHfUnprobedOk`, `DofHoleFillWhy` (new last argument).
- `dof.inc`: `g_dofHfUnprobed`, `DofHfRun`, `DofHfUnprobedReadIni` (read at start and at every Options exit), `DofRadMark`
  diagnostics, the verbose marking line. Key `[ScreenEffects] DofHoleFillUnprobed` (hidden, default 1).
- `test\dof_sim_test.c`: old calls with `, 0`, new cases.

**T-build (Twin Victim diagnostic)**

- `enemies.inc`: `EnmTwinDiag` (one call in `EnmTickC`'s play block for stage 2, room 3). Reads only; quota 200 lines.
  The hidden key `NakedTwinGuard` and its guards were removed again; rolls, pools, draws and door behaviour are as v3.76.0.

**I-build (installer)**

- `Install-SH4Refined.ps1`: bar functions (`Get-BarEnv`, `Test-BarOn`, `Get-BarFrame`, `Show-Bar`, `Hide-Bar`), bar calls in the
  package checks, tool copy, game-file copy and uninstall loops; `Add-LayoutLine` adds to the report only; one layout summary line.
  New `test_progress377.ps1` (30 passed). `README.txt` of the installer: one paragraph about the bar.

**Docs (this unit)**

- `README.md`: Options page tables (Display, Controls, Gameplay, Items, Randomizer), Preview values, Voice Volume, SFX Volume,
  Old Film, Frame Rate and the new `HighFrameRates` row, the `DofHoleFillUnprobed` rows, a history sentence for v3.77.0.
  The ini texts in `sh4windowmod.c` were checked and read well: no change.

## Not looked at one by one

- Leave fade with Vivid / Sepia / Old Film / CRT on: the picture fades over about 250 ms with the filter look held; with the
  four special filters the pop remains.
- Voice Volume: hold Left / Right: first step, short pause, then fast steps. Ends: no sound.
- Preview Off on Effects, Film Grain, Depth of Field and Shadows: plain black, no hallway; leaving returns the hallway.
- In a pause with Live: switching Preview Off / On / Live changes at once; opening still fades in, leaving still fades out.
- Display, Controls, Gameplay, Items, Randomizer: the blue rows form one block; the cursor and Back return to the right row.
- Delete `HighFrameRates` from the ini: it comes back as 1; Frame Rate shows 30 / 60 / 120 / 180, default 30.
- Depth of Field (NVIDIA laptop, Log Level 3): at the Wall Boss fight the high walls above the drapes blur with the room;
  the log has "the walls' depth fill draws (unprobed ...)". With `DofView=1` the figures are untinted and the walls red;
  `DofView=2` shows mostly cyan above the drapes.
- Old Film: the look (it may read as Sepia with burnt corners), at Medium, High and Ultra, in play and in the preview.
- Installer progress bar in a real console (conhost, Windows Terminal): colours, block glyphs, in-place redraw, blank-out
  before a text line. The installer's v3.76.0 test suite showed 3 failures only because the game was running; a re-run with the game closed is open.
- The Twin Victim diagnostic needs a capture of the stretched model and the Level 3 log, if it happens again.

## v3.76.0 (tested in game)

A tidy-up of the folders. Everything SH4 Refined keeps next to the game now sits in six items inside `SH4Refined\`, and the
game still finds your files at the old places, so nothing has to be moved by hand.

**The folders (layout 2)**

- `SH4Refined\` holds six items: `SH4Refined.ini`, `SH4 Content Manager.lnk`, `custom\`, `Tools\`, `data\`, `logs\`.
- `logs\`: every log, report and dump: `SH4Refined.log`, `SH4Refined.prev.log`, `winmm_start.txt`, `custom_dump\`,
  `widescreen_dump\`, `diag\`, and `retired\` (the settings-file copies the game put aside, and the old `presets\`).
- `data\`: what the mod ships or records and you never open: `widescreen\` (the stock wide art), `fonts\`, `dgVoodoo\`,
  `preview\` (the stock preview picture), `custom_example\`, `preset_keys.txt`, `SH4Refined.muted`, `presets_undo.ini`,
  and `install\` (the installer's records and its backups).
- `custom\preview\`: your F7 preview pictures.
- `Tools\`: SH4 Content Manager, SH4 Texture Studio, Test Live Preview, Update SH4 Refined, Uninstall SH4 Refined.
- The game reads the new place first and the old place second, so an older install, or a copy made by hand, works as it is.
  The log says once: "old layout files found: run the installer to tidy them".
- The game moves its own old files at the first start: logs, `winmm_start.txt`, settings-file copies and `presets\`, F7
  pictures, `presets_undo.ini`, the dump and diag folders. Nothing is replaced or deleted; when a file of the same name is
  already at the new place, the old one stays where it is and is still read.
- Fix in the root layout: when `SH4Refined\` cannot be written the game still reads the shipped fonts, wide art, stock
  preview picture and Texture Studio folder from it.
- Going back to v3.75.0: settings, `custom\`, saves and session logs are found as before. Fonts, stock wide art, renderer
  variants and the stock preview are not at the old places, so v3.75.0 uses the default font, stretches the menu pictures,
  greys the Renderer row and draws no stock preview (no crash; the v3.75.0 installer puts its copies back). The tools under
  `Tools\` run, but the live preview needs `[Textures] PokeDir` set, or the tool moved back. Uninstall v3.76.0 first for a clean go back.

**Installer and updater**

- The installer moves the shipped folders and the two tool folders to the places above, tidies the old copies in the game
  folder (to the Recycle Bin, only files it knows), and writes a record `SH4Refined\data\install\layout.txt`.
- It points the Content Manager shortcut and the desktop Texture Studio shortcut at the tools' new place.
- `Update SH4 Refined.cmd` and `Uninstall SH4 Refined.cmd` sit in `SH4Refined\Tools\`.
- A tool folder moves into `Tools\` only after its new build (Content Manager 0.8.0, Texture Studio 1.19.5) is installed and
  checked, never while the tool runs and never over a folder that is already there.
- Files from before v3.66 in the game folder and a root `SH4Refined.ini` are not deleted: after a yes / no question the
  installer moves them into `SH4Refined\data\install\original\`.
- The release has two zips: the full package, and `SH4Refined-v3.76.0-core.zip` without the two tools (for the updater,
  from v3.75.0 on).
- An old `WideArtFolder=SH4Refined\widescreen` in the settings whose folder is gone now means the default folder.

**Words**

- README: every place name follows the new layout; one paragraph "Folders since v3.76.0"; one sentence in the History.
  Older "New in v3.xx" and History entries keep the places of their own version.
- The ini file's comments (Menu Sides / Wide Art, Preview Image, Preview, Texture Poke, Menu Font) name the new places.
  Keys, defaults and value lists are unchanged.

### Technical list

**L1: reading and writing the places**

- Files: `ownpath_sim.h` (new), `ownfolder.inc`, `sh4windowmod.c`, `file_names.inc`, `logrotate.inc`, `handshake.inc`,
  `sound.inc`, `preview.inc`; tests `test\ownpath_test.c` (new), `test\build_ownpath_test.cmd` (new), `test\ownfolder_test.c`,
  `test\build_ownfolder_test.cmd` (comment).
- Functions: `OwnFind(id, leaf, out, n)` (new place first, old second; sets a bit in `g_ownOldSeen`), `OwnPathNew` (writes),
  `OwnRetiredFile(path, out, n)` (names in `logs\retired\`), `OwnMutedOldDrop` and `RenameLogNew` (the only delete / rename
  added: the mute marker's own old copy, the log's own rotation), `LrArchive(dir, logs, ...)` (the source folder is `dir`;
  LogRotate's `dir` stays `g_own`).

**L2: the readers of the shipped items and the dumps**

- Files: `ownpath_sim.h`, `ownfolder.inc`, `custom.inc`, `wideart.inc`, `renderer.inc`, `poke.inc`, `font.inc`,
  `sh4windowmod.c` (diag only); tests `ownpath_test.c` (section 8, +27 checks), `custom_scan_test.c`, `cheats_scan_test.c`,
  `hsscan_test.c`.
- Functions: `OwnNoteOld(id)`, `OwnFindDir`, `OwnWriteDir` (after `OwnFind`); `OWN_HAVE_OLDSEEN` lets `renderer.inc` (also built
  alone by `rend_test`) note an old place; `OwnPathPickRel` for the dgVoodoo places; the wide art default, the poke default
  (`Tools\Texture Studio` when it exists, else `Texture Studio`) and the three dump folders go through the table.
- Correction to the plan: `presets_undo.ini` is alive (the pack start-sync in `presets.inc` reads and writes it), so it goes to `data\`.

**L3: the moves**

- `OwnL3Layout2` (per-start statics `g_l3N`, `g_l3Names`, `g_l3Ret`, reset there) moves the dll's own old files at the first
  start; `OwnOldNote` probes by itself, so lazy sites need no extra call. `ownfolder_test` builds with the `Log`, `LogV`,
  `LogAnomaly`, `g_dir` stubs.

**Docs unit**

- `README.md`, the ini template's words in `src\sh4windowmod.c` (rows MenuSides, PreviewImage, Preview, PokeDir, MenuFont and
  the stock-picture line). No key, default or value list changed.

### Not looked at one by one

- Everything above: the dll's tests ran on fake folders only. Open live checks: a fresh install (`logs\` made, `custom_dump\`
  and `widescreen_dump\` under `logs\`); the v3.75 layout (fonts, wide art, Renderer row, live preview, one "old layout
  files found" line); the read-only `SH4Refined\` case; the move of the F7 pictures and the logs at the first start; the
  Content Manager and Texture Studio builds that read both layouts.

## v3.75.0 (tested in game)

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

## v3.74.0 (tested in game)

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
  follow it. The row is drawn as a bar like Music and Effects Volume, in steps of 10 %.
- **Focus Radius (depth of field):** with a far camera the blur is now measured from the player instead of the camera's focus
  depth alone, so the player and what is close to them stay sharp. On by default; `[ScreenEffects] DofRadius=0` turns it off.
  No Options row yet. Not used with the Shoulder camera.
- **Live preview (SH4 Texture Studio):** a texture shared by several maps now shows the painted version after the next room
  load instead of waiting for a restart.
- **New ini keys:** `[Content] Pack` (the active pack's folder name; empty = Off), `[ScreenEffects] DofRadius` (default 1),
  `DofRadiusInner` / `DofRadiusOuter` (0 = the Normal preset). `[Custom] Enabled` and `[Custom] Cheats` are no longer read.
- **Tools in the package:** SH4 Texture Studio 1.19.4 (was 1.19.2) and SH4 Content Manager 0.7.1 (was 0.5.0: packs you can
  build from your pictures, fonts, textures, cheats and settings). `SH4Refined\tools\preset_keys.txt` lists the settings a pack
  may carry.

## v3.73.0 (tested in game)

Four additions: a voice volume, pickup texts for two weapons, switches for your content packs, and presets.

- **Voice Volume:** a new row on Options > Sound, after Effects Volume, 0 to 100 % in steps of 5 (default 100 %). It lowers the
  voices of Henry and Eileen in play; cut-scenes, music and the other sounds stay as they are. At 100 % nothing changes.
- **Pickup texts for the Pistol and the Torch:** both now ask "Take it?" and say "You got ..." like the other weapons (the wording
  is a draft). With Weapon Limits on Safe, their rows in Item Types and Supply Weights are no longer grey; they start at 0 %.
  The Torch stays grey where Refined's safety net does not run.
- **Your content packs:** Options > Gameplay > Your Content now lists each pack with an On / Off row and a help line (five on the
  page, the rest on a More Packs page). Reload Now reads the folder again without a restart. A switched pack is marked yellow and
  asked about when you leave Options; "No" puts it back. The switch is kept in `custom\load_order.txt` (a "-Name" line = off).
- **Presets:** Your Content > Presets loads a set of settings from a file in one press. Undo Last Preset puts back what the last
  load changed, and Save as Preset stores your current settings as "My preset N". Settings that cannot change while playing apply
  at the next start; the help line says how many. The sound device and the window monitor are never part of a preset.
- **New ini key:** `[Sound] VoiceVolume` (default 100).
- **Tools in the package:** SH4 Texture Studio 1.19.2 (was 1.19.1) and SH4 Content Manager 0.5.0; both picture guides have new
  pictures for their first steps.

## v3.72.2 (tested in game 2026-12-05: the Wall Boss room's depth of field is fixed)

A second fix for the Wall Boss room's depth of field.

- **Depth of field in the Wall Boss room:** the walls above the drapes kept a hard blur line in v3.72.1. The game draws those
  walls without depth, and one depth for the whole room cannot stand for walls from near to far. Refined now draws the room's
  no-depth part of the scene once more, depth only, before the depth of field marks the picture, so every wall pixel gets its own
  depth and blurs as far as it really is. The game's picture is not changed; a fault turns this off for the session and v3.72.1's
  room depth carries on (hidden `[ScreenEffects] DofHoleFill` = 1; 0 = off, as v3.72.1; 2 = every room with pixels without
  depth).
- **A room is "open air" only with real distance in view:** since v3.71.0 one single far sample in the room's entry check made a
  room "open air", and its no-depth pixels then took the strongest blur: the hard line, which came and went with the view the
  room was entered with. A room now counts as open air only when at least 2 % of the samples lie that far.
- **Test aid:** hidden `[ScreenEffects] DofView` = 1 shows the blur steps as colours, 2 the pixels without depth.

## v3.72.1 (play-tested: the Wall Boss room's hard line stayed; fixed in v3.72.2)

A fix for v3.72.0.

- **Depth of field in the Wall Boss room:** parts of the room's walls have no depth; v3.72.0 kept them sharp, which left the hard
  line inverted over the shoulder and no blur on them from the game's high camera. In a closed room they now take the depth of the
  room's walls, so they blur like the drapes beside them in every camera (hidden `[ScreenEffects] DofHoles` = 1; 2 = v3.72.0's
  always sharp, 0 = v3.71.0).
- **Installer:** the `winmm.dll` of v3.71.0 and v3.72.0 is known as SH4 Refined's own again (the dll is release-only since
  v3.66, so the known list missed builds made outside the old build folders; an update from them kept it as another mod's file).

## v3.72.0 (tested in game)

A fix release on v3.71.0.

- **Your content stopped the game from starting (error 0xc0000142):** in v3.70.0 to v3.71.0 any file in `SH4Refined\custom\`
  (for example a title picture added with Content Manager) made the start-up scan that writes `logs\custom_report.txt` read
  past its list (a loop count used before it was set), and Windows stopped the game with 0xc0000142. Fixed, with a test.
- **Wall Boss (Building World, second visit):** at 60 fps and more the fight could be skipped: the room's frame count reached its
  "no enemy near" check during the entrance movie and opened the exit at once. The count is now held until the real head dies, and a
  save made after such a skip (exit open, head alive) is repaired when you enter the room (hidden `[Gameplay] WallBossGuard` = 1).
- **Depth of field:** no hard blur line on the Wall Boss room's drapes any more: in a closed room, pixels with no depth (the wall above
  the drapes) stay sharp; rooms with open sky keep their blurred sky (hidden `[ScreenEffects] DofHoles` = 1, 0 = v3.71.0).
- **Start-up:** if Refined's own start-up faults, the game now still starts (Refined undoes its changes and stays out of the way)
  instead of stopping with error 0xc0000142; `SH4Refined\winmm_start.txt` says how far it got. The README has a troubleshooting
  list for 0xc0000142, and the installer warns when the 32-bit Visual C++ runtime that GOG's `d3d8.dll` needs is missing.
- **Your content with non-English names:** pack folders, `load_order.txt`, font names and `[Textures] MenuFont` written in UTF-8 (for
  example Cyrillic names made by Content Manager) are read correctly on every Windows language.
- **Options:** Display > Frame Pacing is no longer always grey; a click on a tab three places away slides like a near one instead of
  fading to black; Effects previews fade in and out (hidden `[ScreenEffects] PreviewFade` = 250 ms, 0 = pop).
- **Tools in the package:** SH4 Content Manager 0.5.0 (a preview build: a "Game start check" on its Home page, and "Add a picture" offers trim / scale / cut / add rows for a size the game would refuse) and SH4 Texture
  Studio 1.19.1. Tool user data is never touched.
- Smaller: Test Live Preview refuses to test over a texture that has a live preview; the developer log checker finds crash dumps by
  date and time.

## v3.71.0 (tested in game)

A feature release on v3.70.1.

- **Depth of field:** the hard start line of the blur (the Wall Boss room) is gone: each blur step is drawn as 4 dithered sub-slices, so
  the blur fades in over the depth gap (hidden `[ScreenEffects] DofFeather` = 4; 1 = v3.70.1's hard steps).
- **Effects > Depth of Field** is now two rows, **In Play** and **In Cutscenes**, each Off / Low / Medium / High / Ultra (`[ScreenEffects]
  DofPlay`, `DofCutscene`), migrated once from the old keys, which stay in the ini so a rollback to v3.70.1 still reads them. The row
  words may change.
- **Live preview:** a big texture from Texture Studio (for example 4096 x 4096) is applied in row bands over several frames, no hitch.
- **Test Live Preview** stops early, saying so, when Texture Studio has a live preview on the probe texture.
- **Controller check (log only):** the log lists GOG's `dinput8.dll` and whether `goginput.ini` has a section for each pad, and says to
  repair the install when not.
- **Tools in the package:** SH4 Texture Studio 1.19.1 and SH4 Content Manager 0.3.2 (a preview build), each with a Getting started
  guide installed beside it. The guides lack a few pictures. Tool user data is never touched.
- Smaller: the developer log checker reports a log with no end line as "still running" / "exit unknown" / "crash" by evidence; handshake
  files read "unverified" past the 32-sheet font check cap, with the reason.

## v3.70.1 (tested in game)

A fix release on v3.70.0.

- **Fixes:** Room 302's haunting update tasks (window, picture, phone, dolls, TV, shadow figure, clock, fridge, wall crack, wall ghost,
  superintendent, shoes, faucet, sofa and the sofa's and picture's fades) step 30 times a second at 60 / 120 / 180 fps (hidden
  `[Window] HauntRate=0` = v3.70). Forest World (first visit): Jasper's step sound plays once per step at 60+ fps. Depth of field:
  above a focus of 1500 the sharp band widens near and far with the distance (the Wall Boss room), and the GPU ladder's level 1 keeps
  half steps (hidden `[ScreenEffects] DofDeepFocus=0` = v3.70). The changed-from-default yellow now shows on every row with no origin
  record (Movies, Log Detail, Your Content, Your Cheats, Frame Pacing, Weapon Limits, Ghosts Appear).
- **Display > Wide Screen:** Cutscenes (was Cut-scene View) is Original (new) / Zoom (was No Bars) / Full Width; Black Bars is removed (old
  `Wide` / `0` read as Full Width, `Vanilla` / `1` as Zoom; rewritten once). Movies default to Full Width. Menus (was Menu Sides) gains
  Full Width (the title, Options and Button Config backdrop). New defaults apply to new installs and inis without the key only. All
  three rows are grey at 4:3.
- **Test Live Preview** shares `PokeDir\request.lock` with SH4 Texture Studio 1.19.0 and later, shows a small drawn probe, refuses probes
  above 2048 px and runs in about 15 s (was about 50 s).
- **The installer keeps a newer installed tool** (Texture Studio, Content Manager) instead of putting the package's older copy over it;
  `-ReplaceTools` forces the package's version.
- Unchanged: SH4 Texture Studio 1.18.2 and SH4 Content Manager 0.2.1 in the package.

## v3.70.0 (tested in game)

- **SH4 Texture Studio and SH4 Content Manager now ship inside the package**, in `SH4Refined\Texture Studio\` and
  `SH4Refined\Content Manager\` (Texture Studio 1.18.2, Content Manager 0.2.1; both preview builds, untested with this version). Installs and updates
  replace only the programs; the data the tools keep is never touched, and an uninstall asks first.
- **Live preview for Texture Studio:** the game now accepts a texture from Texture Studio while it runs (`[Textures] Poke`, on by
  default; it starts only when the Texture Studio folder is there). To check it, run `SH4Refined\tools\Test Live Preview.cmd` with the game
  running and Texture Studio closed: a checkerboard shows on one texture for about ten seconds, then it is put back.
- **Handshake files for the tools:** `SH4Refined\logs\refined_session.ini` (the game's state) and `SH4Refined\logs\custom_report.txt`
  (what happened to each file in `custom\` and each cheat), so the tools can see the running game.
- **Enemy Types > Story Ghosts > Ghosts Appear (Story / Any Time):** Story (default) is as before. Any Time lets Cynthia, Jasper and
  Richard appear before they die in the story. Andrew never does.
- **Display > Frame Pacing (Off / Even):** Even holds each picture on screen the same number of refreshes for steadier motion at 60
  fps and above (about 1 ms more input lag). It works only in play above 30 fps; the row is grey otherwise. Off by default.
- **Controller freeze fixed:** plugging in or switching off a controller no longer freezes Room 302 for about 0.4 seconds.
- The pacing diagnostic in the log counted refreshes wrongly and is fixed.

## v3.69.1 (tested in game)

- **Crash fixed:** with HD textures kept in video memory (`[Textures] Pool=1`), changing the resolution or display mode, or
  alt-tabbing, during a game could crash it the next time a weapon model was drawn. SH4 Refined now keeps those textures
  through the change.
- **New stock picture** for the Effects preview (F7).
- Weapon Limits Off reads each weapon file once per room instead of twice.

## v3.69.0 (tested in game)

- **Display > Wide Screen:** a new folder holding Cut-scene View, Menu Sides and the new **Movies** row. The game's movies have
  black bars built into the picture; **Zoom** (the default) scales each movie until its own bars leave the screen, **Full
  Width** fills the screen's width (top and bottom cut), **Original** is the 4:3 frame as before. The title movie stays 4:3.
- **Weapon Limits (Safe / Off):** on the Item Types and Supply Weights pages. Safe (default) is as v3.68. Off is for testing and
  may crash: every weapon, including the Pistol, the Torch and the story weapons, can then be placed and dropped.
- **Your Cheats:** Gameplay > Your Content is now a folder with the Your Content switch and a new Your Cheats row (Off by
  default). Cheats you write in `SH4Refined\custom\cheats\cheats.ini` can set or hold values in the game's data. A wrong cheat
  can corrupt a save, which is why it is Off until you switch it on. The SH4 Content Manager, a separate app, is coming soon.
- **Fixes from a play test:** the first subtitle letter's outline draws again; Room 302's hole scenes have no black bars at
  No Bars / Full Width; the ghost scenes' timing at 180 fps matches 30 and 60 fps; the Ghost Teleport fade, the Echo and
  Grain are drawn after the other effects; at a high frame rate the effect budget sheds Depth of Field levels and the
  Otherworld lens before the frame-rate guard lowers the rate; ambient props no longer flash once per loop at 60+ fps.

## v3.68.0 (tested in game)

- **Finer weight rows:** every weight row (Item Types, Enemy Types, Supply Weights) now moves by 0.1 % a tap, so the small
  shipped shares (0.1 %, 0.2 %, 0.8 %) can be set exactly. Hold Left / Right to speed up: 0.1 % steps first, then 1 %, then
  5 %; 0 % to 100 % takes about 4 seconds at any frame rate. The mouse arrows work the same way.
- **Your own content:** pictures (any menu or memo), textures and fonts you put in `SH4Refined\custom\` always win over
  SH4 Refined's own files and the game's, and updates never touch them. Packs are other folders in it (a folder starting
  with `_` is off, `load_order.txt` sets which pack wins), and a dump writes the pictures you open, with a template to
  start from, to `SH4Refined\custom_dump\`. The installer makes `custom\` (empty); the how-to ships as
  `SH4Refined\custom_example\README.txt`.
- **Two new Gameplay rows:** Your Content (Off / On: all of the above at once) and Log Detail (how much the log records).
- **Clearer grey reasons:** "No pickup message for it yet.", "Its model is in too few rooms.", "Not before the bathroom pipe.".

## v3.67.0 (tested in game)

- **More weapons in Supply Weights and Item Types:** Richard's Revolver, the Rusty Axe, the Pickaxe of Despair and the
  Chainsaw now drop when you give them a share in Gameplay > Items > Supply Weights, and the item randomizer (Item
  Types) can also put them at ordinary item spots, not only at a weapon's own spot. The pickup shows the game's own
  text for that weapon. The shipped shares are unchanged (0 % in Supply Weights); set a share to 0 % to keep one out.
- **Spade:** drops (Supply Weights) in the few rooms that load its model.
- **Steel Pipe:** never drops before you have taken the pipe in Room 302's bathroom.
- **Clearer grey rows:** a row that cannot be used now says why in plain words (for example "Its model loads in few
  rooms.", "No pickup text for it yet.", "Not before Room 302's pipe.").
- **Still to come:** the Pistol and Torch, and Item Types placement of the Spade, Steel Pipe, Cutter Knife and Stun Gun.

## v3.66.0 (tested in game)

- **Companion Eileen at 60 fps and above:** you no longer walk through her, and running into her shoves her again as
  at 30 fps (her stumble and Cynthia's back-off are as long as at 30).
- **Cut-scenes:** Display > Cut-scene View gains Full Width (the picture fills the screen's width; the top and bottom
  are cut instead). Room 302's story looks out of the window have no black bars on wide screens; the first peephole
  scenes are framed like every other cut-scene; the three memory flashes fill the picture.
- **Water Prison:** the peepholes keep their round hole on wide screens (black only beyond it).
- **Quick Save / Quick Load** are no longer refused after a Yes / No message (a peephole, a door question).
- **Bloom** no longer whitens bright skies (the Water Prison walkway).
- **Wide Art:** 45 pictures (new: the Map, the Scrap Book tray, a key pad and two code pads); the scene shows beside
  see-through memo pages instead of black; no black flash when Options opens again.
- **Controls:** Button Config changes work at once; the menus always keep a pad button and a key for Up, Down, Left,
  Right, Enter and Cancel (a hand-edited input.ini that lost one is repaired); the Map shows your pad's button prompts,
  and Controls > Map Shortcut opens the Scrap Book from the Map and back.
- **One folder:** SH4 Refined keeps its files in `SH4Refined\` in the game folder (ini, logs, preview pictures, fonts,
  renderer variants, Wide Art). The first start copies your `SH4Refined.ini` there once and moves your logs and F7
  pictures; nothing is deleted.
- **Gameplay > About** shows the version and thanks the QA testers.
- **New-install defaults:** Analog Movement, the Curse Meter and the EB Garamond menu font start On for a new install
  (existing settings never change). Log Level 3 now logs every decision (Level 4 = the old per-second samples).
- **Installer:** the release zip has `Install-SH4Refined.cmd` (install, update, `-WhatIf`, `-NoRenderer`,
  `-Uninstall`). The repository's `Install\` folder is now `packaging\game\` (renderer files: `packaging\renderer\`),
  and the built `winmm.dll` is only on the Releases page.

## v3.65.0 (tested in game)

- The Randomizer rebuilt around weights: Item Types (34 items, every golf club its own weight), Enemy Types (21 enemies
  incl. the tough variants, each victim's ghost and, with guards, the story ghosts and Walter), Supply Weights for
  Supply Drops (weapons can drop too); Items Off / Same World / All Worlds, Include Room, Reroll Off / By World / By
  Room (By World / Room redraw the weights around yours; 0 % stays 0 %), Roll Now and a fresh seed every New Game
  (kept with each save), One Weapon Mode.
- New options: Unbreakable (the Wine Bottle and golf clubs never break) and Discard Broken (using a broken club asks
  "It's broken. Discard?").
- The title, Options and item box Wide Art are redrawn.

## v3.64.0 (tested in game)

- Ghosts pinned with the Sword come back pinned after a Quick Load.
- With Randomizer > Enemies on, the story ghosts' copies get random types.
- Depth of Field set to Cut-scenes never blurs the Options preview.
- The Options pages reworded and regrouped (a Spirit Key folder under Powers, both FOV rows on Controls, Menu Sides);
  with Menu Sides set to Black, the sliding Options pages stay inside 4:3.
- Sniffer Dogs no longer spin at 120 / 180 fps and bark at the same rate at any frame rate.
- The over-the-shoulder camera passes the Water Prison's invisible outdoor edge.
- Two more Wide Art pictures (40 in all); the QA testers in CREDITS.md.

## v3.63.3 (tested in game)

- Room 302's window no longer shows past the edge of the street at the pan's ends on wide screens.
- The HUD Width row is hidden (the HUD stays in the 4:3 middle).
- The Room 302 radio plays to its end at 60 fps and above.
- A crash in the Water Prison is fixed (a ghost the Randomizer rolled could walk into the next room without its model).
- The Randomizer's "Specials" row is now "Special Items"; the save screen's and item box's Wide Art are redrawn.

## v3.63.2 (tested in game)

- Lock-On Walk is smooth when you play as Henry at 60 fps and above (his step was slowed twice on some frames and not
  on others).

## v3.63.1 (tested in game)

- The Wide Art now really shows beside the menu pictures (v3.63.0 looked for each picture in the wrong place and always
  drew black).
- A thin light line along the bottom of the title / Options backdrop and the Load Game picture is gone.

## v3.63.0 (tested in game)

- Bodies no longer sink into the floor in No Bars cut-scenes, and the escalator scene is fixed.
- Henry's Room 302 body no longer flickers while he walks.
- The menus' sides are black or Wide Art (Display > Wide Sides; the art ships for 38 pictures).
- Room 302's window gets Stretch Panes; a new Interface > HUD Width row; a fix for things popping in at the screen's
  edges.

## v3.62.0 (play-tested 2026-11-29: most items passed)

- Henry's own first-person body in Room 302; soft "ambient" sides instead of black for ultrawide cut-scenes and every
  full-screen menu; Room 302's window with its full pan at every shape; the pause picture never stretched; the Monitor
  row follows monitors plugged in or out; clean cut-scene camera cuts and steady stairs for Henry at 60 to 180 fps.
- Drawn shadows in the Effects preview; heat prints through see-through models and paused in menus; enemy bars hidden
  behind your character; new Spirit Vision looks for the Saint Medallion and the Holy Candle; a Spirit Vision key with
  Duration and Cooldown; followers that face you at doors; pinned ghost copies kept across rooms, worlds and saves.
- Failed in the play test (fixed in v3.63.0): sunk feet in cut-scenes, the escalator, Henry's Room 302 body flicker
  and Wide Sides on the Options page.

## v3.61.0 (tested in game)

- A fix for a crash on a Quick Load with followers; widescreen cut-scenes as large as the screen allows (Display >
  Cut-scene View); Room 302's window look-out at full width; a controller plugged in while the game runs works at once.
- The Background mute follows a headset switched off and on; Lock-On Walk while attacking no longer stops after a
  swing into a wall; no stutter at cut-scene camera cuts; faster Typewriter subtitles; heat prints shaped like the feet,
  paws and hands that made them; a new shipped Effects preview picture; Depth of Field checks the graphics card first;
  Ghost Teleport down from a railing or ledge.

## v3.60.0 (tested in game)

- The game's sound follows a new sound device, and a Sound > Audio Device row; F7 makes your own Effects preview
  picture; no filter on the Game Over screen; longer heat trails; taller enemy bars with a look per special filter; a
  remade Spirit Vision portal; Ghost Teleport onto stairs; walking while attacking with Lock-On Walk.
- Fixes for a crash with Sword-pinned ghosts and for a crash when a monitor is unplugged on the Load screen.

## v3.59.0 (tested in game)

- The game no longer crashes when its sound device goes away (a stock bug); F7 also saves the Thermal and Spirit
  Vision layers; Depth of Field Ultra; Thermal Vision without heat through walls; themed health and revive bars;
  cut-scenes and Room 302's window views at the gameplay frame rate; Lock-On Walk.

## v3.58.0 (play-tested 2026-11-27: passed)

- An Effects > Preview row (Off / Stock / Live); Filter Strength Low to Ultra; a Depth of Field folder; Reveal Method
  (was Fade In) with a bigger portal; a clean Ghost Teleport fade; Music and Effects Volume 0 really silent; a
  Background Mute that mutes the whole game while it is behind. (The play test found a crash when the sound device is
  switched off: fixed in v3.59.0.)

## v3.57.0 (play-tested 2026-11-27)

- The Options menu reworded after a review of every row (clearer descriptions; no setting changes).

## v3.56.0 (play-tested 2026-11-27 with v3.57.0: passed, a few changes requested)

- Folder rows open with one click; every value has its own description; the Effects preview shows Thermal and Spirit
  Vision; Enemies Return By Room / By World; the randomizer's Specials, Room 302 Items, Enemies, Spawn Site and Reroll
  rows; the sound Background row.

## v3.55.0 (with v3.53.0 and v3.54.0; play-tested 2026-11-26: passed)

- The whole Options menu reorganised into six themed pages, the game's own rows included, with shorter names and
  descriptions, folders, greyed rows and a clickable page strip; no setting or save changes.

## v3.52.0 (play-tested 2026-11-26: passed)

- The sound options, Bloom levels, Depth of Field with a close camera, a stronger Otherworld Lens, health bars only
  for enemies really in the room, safer Ghost Teleport landings, Quick Load from the pause.

## v3.51.0 (play-tested 2026-11-26: passed)

- Enemy Pursuit works inside a room; Fade In's arriving ghosts get the game's own tar portal; the first Sniffer Dogs
  randomized once their scene has played.

## v3.50.0 (play-tested: everything but Enemy Pursuit passed)

- Ghost Teleport through walls and behind the enemy you face, a working monster randomizer in saved games (plus All
  Worlds), the outfit per room, Fade In, followers across saves, Enemy Pursuit and a Room 302 page.

## v3.49.0 (partly play-tested)

- Its save list, teleport, crash fix, Victims, Room 302 look and Tremer shadows passed.

## v3.48.0 (fully play-tested)

- The first version in this repository. To stay on it, take the repository as of the commit "SH4 Refined v3.48.0"
  (the `Install` folder there).
