# Mercenaries: Playground of Destruction, native on Linux

An unofficial native Linux port of *Mercenaries: Playground of Destruction*
(Pandemic Studios, 2005, original Xbox). The game's own x86 code is
recompiled to C on your computer from your copy of the game, and runs on
[AntBox](https://github.com/AntAir267/antbox), a shared Xbox toolkit. AntBox
replaces the Xbox kernel natively and draws through Vulkan.

**You need your own copy of the game.** This repository holds no game files and
no code generated from the game. Its `regen.sh` makes that code on your machine
from your own `default.xbe`.

## Download

The [releases page](https://github.com/AntAir267/mercenaries-native/releases) has an AppImage for Linux.
Run it and show it your own copy of the USA disc (an .iso or .xiso image, or a folder with the disc's
files). It builds the game from that on your computer, once, and starts it from then on. It's an early
alpha: the release notes say what has been tested and what hasn't.

## How far it is (2026-12-26)

**Early: only the start of the first level has been tested, by scripted runs. Nobody has played it
through by hand yet.**

What has been seen working in those runs:

- It boots to the title screen and the main menu, and goes from there into the first level.
- The mercenary stands up in the transport plane and walks. Lighting, textures and the characters
  look right in the pictures.
- Music, ambience and voice lines are in the recorded sound.
- It ran on AMD and NVIDIA graphics on Linux, and on a Steam Deck.

Added by the port:

- **QUIT GAME** on the main menu; A asks once more before it closes.
- Settings (Back + Start, or F1) for resolution, aspect ratio, frame pacing, anti-aliasing and
  texture filter, kept between runs. They are also in the game's own OPTIONS, under PC SETTINGS.
- Fixes for bugs found by Mercenaries Recompiled (see Credits): short sounds and voice lines that
  were dropped, a sound used after it was freed, a traffic list that could overflow, traffic totals
  kept from the last world, a lock when a voice line can't start, and a loading stall. The first two
  were seen happening here; the others are precautions. `MERC_RETAIL=1` turns these fixes off.

What has **not** been tested:

- Anything past the first minutes of the first level.
- Saving and loading, and longer play with a real controller or the keyboard.
- Windows. Linux is the only target so far.

Known problems:

- The sky and large walls behind the main menu show wavy banding. It isn't known yet whether
  that's a fault.

## Building

Linux with clang 20, CMake, Ninja, glslang, SDL2, OpenSSL, Vulkan headers and Python 3.

1. Unpack your disc image so that `default.xbe` and `DATAxbox/` sit in `game/` in this folder.
   Only the USA retail `default.xbe` is supported (SHA-256
   `aa08ea21d952ac35f49c02c7e2ed08aa25ad7535fbbbccc95636775f37be99d7`).
2. Fetch the toolkit beside this folder, at the commit this port is pinned to:

   ```bash
   git clone https://github.com/AntAir267/antbox ../antbox
   git -C ../antbox checkout "$(cat ANTBOX_PIN)"
   ```

3. Make the Python environment the recompiler uses:

   ```bash
   python3 -m venv .venv && .venv/bin/pip install capstone==5.0.9
   ```

4. Recompile the game (about 4 minutes; writes `src/game/recomp/gen/`, which git ignores) and build:

   ```bash
   ./regen.sh
   JOBS=8 ./build.sh
   ```

5. Run:

   ```bash
   bin/merc [--game-dir DIR] [--save-dir DIR] [--headless]
   ```

   Saves go to `~/.local/share/mercenaries-native/save` by default.

`tools/check.sh [BIN]` runs the scripted check. `tools/boot.sh NAME [SECS]` is a looser run that
writes a summary of what the log shows.

## Layout

| Path | What |
|---|---|
| `regen.sh` | default.xbe to C with AntBox's recompiler |
| `build.sh`, `CMakeLists.txt` | the build, against `../antbox` |
| `src/game/main.c` | start-up: memory map, kernel, runtime settings for this game |
| `src/game/recomp/recomp_hooks.c` | wrappers on the game's own functions |
| `src/game/game_fixes.c` | fixes for bugs in the game |
| `src/game/menu_quit.c`, `pc_settings.c` | QUIT GAME and the PC SETTINGS page |
| `src/game/recomp/recomp_manual.c` | hand-written replacements for functions (none yet) |
| `src/game/env/recomp_env_game.h` | this game's defaults for AntBox's runtime settings |
| `config/` | function starts the disassembler can't find by itself, and two waits that sleep instead of spinning |
| `tools/patch-gen.py` | the one fix that sits inside a generated function (`regen.sh` runs it) |
| `tools/` | the check and boot scripts |
| `tools/release/` | what the download is made from: its notes, settings and the list of the disc's files |

## Credits

- [Mercenaries Recompiled](https://github.com/KraftMacAndChee/Mercenaries-Recompiled) by Trenton
  Turner (KraftMacAndChee), MIT. It is a native Windows port of the same game on its own runtime,
  and was this port's starting point and reference: its documentation and findings, such as where
  the game keeps its Direct3D device. The bugs behind this
  port's own game fixes (`src/game/game_fixes.c`) were found there; the fixes here are written anew.
  More are to be carried over, with credit, as this port reaches the places they're needed.
- [AntBox](https://github.com/AntAir267/antbox), built on sp00nz's
  [xboxrecomp](https://github.com/sp00nznet/xboxrecomp) and xenophobentx's
  [`takedawn` branch](https://github.com/xenophobentx/xboxrecomp/tree/takedawn), and on
  [xemu](https://xemu.app)'s hardware research.
- *Mercenaries: Playground of Destruction* and its assets belong to their owners. This is an
  unofficial fan project.

## Licence

MIT (see `LICENSE`), for the files in this repository. The toolkit and the code it borrows keep
their own licences.
