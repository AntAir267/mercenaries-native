# Mercenaries: Playground of Destruction 0.1.0-alpha

The first download: the original Xbox version of Mercenaries: Playground of Destruction (2005, USA) as a native Linux game
with Vulkan graphics. You need your own copy of the game; nothing of it is in this download.

**We don't know yet whether the game can be played through. As far as we know, nobody has played this version by hand.** Scripted
test runs get through the menus and into the start of the first level, and no further. If you play it, you are the first real
tester.

## Setting it up
You need a copy of the USA Xbox disc: a disc image (.iso or .xiso) or a folder with the disc's files. Other versions of the game
don't work; the setup checks the files and tells you.
1. Make the AppImage executable and run it.
2. Show it your copy. It checks the files, then builds the game on your computer. This happens once, needs no internet and took
   about 3.5 minutes on a fast desktop PC; a slower one takes longer.
3. After that, the same file starts the game.

Allow about 4 GB of free disk space. Everything is kept in ~/.local/share/mercenaries-native: the game, your saves and settings
(save/) and setup.log. If setup fails, please add setup.log to your report.

## What the tests have shown
- It starts and goes through the title screen and the main menu into the first level.
- The mercenary stands up in the transport plane and walks. Lighting, textures and the characters look right in the pictures.
- Music, ambience and voice lines are in the recorded sound.
- It ran on AMD and NVIDIA graphics and on a Steam Deck. On the Deck it held 60 frames a second at the
  original resolution, once the first level had loaded.
- PC SETTINGS in the game's OPTIONS and QUIT GAME on the main menu work, and settings are kept.
- Six bugs found by the Windows port Mercenaries Recompiled are fixed here too, among them short voice lines that were dropped.

## What nobody has tried
- **Anything past the first minutes of the first level**: the open world, vehicles, missions, contracts.
- Saving, and loading a save.
- How it plays with a real controller, or with the keyboard.
- Long sessions.

## What to test
- Playing from the start: how far you get, and what goes wrong.
- Saving, quitting, and loading the save.
- Your controller, including plugging one in while playing, and your graphics card.

## Known faults
- The sky and large walls behind the main menu show wavy banding. We don't know yet whether the original does this too.
- Short pauses can happen while the game loads from a slow disk.

## Settings
OPTIONS, PC SETTINGS in the game's own menu: resolution, aspect ratio, frame pacing, anti-aliasing and texture filter. The game
starts with the original's look. Back + Start, or F1, opens the full list. QUIT GAME is the last row of the main menu.

It needs a 64-bit Linux from 2024 or later (glibc 2.38) and a graphics driver with Vulkan 1.3. There is no Windows download.

Reports go to the issues page of the project. Please never attach game files.
