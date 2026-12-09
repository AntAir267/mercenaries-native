# Mercenaries: Playground of Destruction, native on Linux

An unofficial native Linux port of *Mercenaries: Playground of Destruction*
(Pandemic Studios, 2005, original Xbox). The game's own x86 code is
recompiled to C on your computer from your copy of the game, and runs on
[AntBox](https://github.com/AntAir267/antbox), a shared Xbox toolkit. AntBox
replaces the Xbox kernel natively and draws through Vulkan.

**You need your own copy of the game.** This repository holds no game files and
no code generated from the game. Its `regen.sh` makes that code on your machine
from your own `default.xbe`.

## How far it is (2026-12-09)

**Very early: two days of work. Nobody has played it by hand yet.**

What has been seen working, in scripted runs with no window:

- It boots to the title screen and the main menu.
- A scripted controller goes through the menus' defaults into the first level, inside the
  transport plane.
- It presses the game's own "Y STAND UP" prompt, and the mercenary stands and walks.
- Lighting, textures and the character look right in the frame dumps.
- `tools/check.sh` is that route, 210 s with a pass/fail summary. It passed on an AMD integrated GPU
  (Linux, Mesa RADV).

What has **not** been tested:

- Playing in a window by hand, a real controller, or the keyboard.
- Sound: it plays (music streams, sound banks load), but nobody has listened to it.
- Anything past the first minutes of the first level, saves, and other GPUs (NVIDIA not yet).
- Windows. Linux is the only target so far.

Known problems:

- **On the AntBox release this repository pins (`ANTBOX_PIN`), the right half of the screen is
  smeared into horizontal streaks.** The game draws to a double-width antialiased surface, which
  that release doesn't handle. The fix is in AntBox's next release. The menu-to-gameplay run above
  was made on a development build of AntBox with that fix; it isn't public yet.
- With one emulated controller, the game's USB code can hang early in boot. This is an AntBox bug,
  fixed for its next release. Until then the port presents two emulated controllers. Every real
  controller still drives player 1, so you don't need two.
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
| `src/game/recomp/recomp_hooks.c` | wrappers on the game's own functions (one debug dump so far) |
| `src/game/recomp/recomp_manual.c` | hand-written replacements for functions (none yet) |
| `src/game/env/recomp_env_game.h` | this game's defaults for AntBox's runtime settings |
| `config/seed_functions.json` | function starts the disassembler can't find by itself |
| `tools/` | the check and boot scripts |

## Credits

- [Mercenaries Recompiled](https://github.com/KraftMacAndChee/Mercenaries-Recompiled) by Trenton
  Turner (KraftMacAndChee), MIT. It is a native Windows port of the same game on its own runtime,
  and was this port's starting point and reference: its documentation and findings, such as where
  the game keeps its Direct3D device. No code has been taken from it yet. Its many game fixes are
  to be carried over one by one, with credit, as this port reaches the places they're needed.
- [AntBox](https://github.com/AntAir267/antbox), built on sp00nz's
  [xboxrecomp](https://github.com/sp00nznet/xboxrecomp) and xenophobentx's
  [`takedawn` branch](https://github.com/xenophobentx/xboxrecomp/tree/takedawn), and on
  [xemu](https://xemu.app)'s hardware research.
- *Mercenaries: Playground of Destruction* and its assets belong to their owners. This is an
  unofficial fan project.

## Licence

MIT (see `LICENSE`), for the files in this repository. The toolkit and the code it borrows keep
their own licences.
