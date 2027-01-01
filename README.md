# Third Degree Burns

A native PC build of the original Xbox **Burnout 3: Takedown** (USA, Title
ID 4541005B), produced by statically recompiling the game's `default.xbe`
with [xboxrecomp](https://github.com/sp00nznet/xboxrecomp)
(with fixes, on [a fork](https://github.com/recomplicated/xboxrecomp)), drawing
with a Vulkan renderer.

Status: playable in-game.

It shares its toolkit fork, renderer and tools with my other Xbox
recompilations, through
[xboxrecomp-common](https://github.com/recomplicated/xboxrecomp-common). It starts
from what [sp00nznet/burnout3](https://github.com/sp00nznet/burnout3) (MIT),
the first port of this title to xboxrecomp, found: the entry point, D3D's
fence and swap counter, the seed functions and the boot defaults. That
repository's `docs/boot.md` tells how each was found.

An unofficial fan project, not affiliated with or endorsed by Electronic Arts
or Criterion Games. Burnout is a trademark of Electronic Arts Inc.

## No game data in this repository

This repository contains **only original code**. It contains no game
executables, assets, or recompiled code derived from them. Everyone builds from
their **own** disc. `.gitignore` excludes disc images, unpacked discs,
generated C, build output, saves and screenshots. Never force-add any of them.

## Playing: the release download

On 64-bit Windows 10 (1803 or later) or 11, unpack a release zip to its own
folder on an SSD, start `Burnout 3.exe` and choose your disc image (or drag it
onto the window). It unpacks the disc to `game-data/` and builds the game with the
compiler that is in the zip (llvm-mingw, with CMake and Ninja). From then on, the same `Burnout 3.exe` starts it.
Nothing is installed or downloaded. It takes about 3 minutes on a Core i7-4790 (2014)
with an SSD. Allow 5 GB of disk, 2.4 GB of it for the disc. `build/` can be
deleted afterwards. The emulated Xbox hard disk in
`saves/` says 5 GB, but its files are sparse and take up almost nothing
(a copy of them may take the full size).

It needs a graphics card with `VK_EXT_extended_dynamic_state3`: an NVIDIA GTX
900 series, an AMD RX 400 or newer, with a driver from 2023 or later. Tested on
an RTX 3080, an RX 480 and a Legion Go S.

**Linux, SteamOS and Bazzite:** have Steam with a Proton version installed
(Library, Tools), then start `setup-linux.sh` from the unpacked zip. It installs
the game with Proton and adds it to your Steam library. Tested on a PC with
Bazzite and a Legion Go S with SteamOS. The zip's `README.txt` has the details.

**Updates:** the launcher's Update button installs a new version and keeps your
saves and settings.

The game starts in fullscreen, at 2x resolution with 8x anisotropic filtering.
Change that in the launcher's Graphics tab, or in the game with Esc or
Back + Start.

**Upscaled textures** make roads, cars and signs clearer up close. Press Create
in the launcher's Textures tab; they are made on your PC from your copy of the
game and take 2 GB of disk. It takes about 1 minute on a GeForce RTX 3080, 5 on
a Radeon RX 480 and 7 on a Legion Go S (Z1 Extreme). F7 compares them while you
play.

Every movie can be skipped with a button. The original game doesn't allow that
for some of them, such as the training movies of about two minutes.

The launcher's **Mods** tab has changes to try, all off until you choose them:

- **Increased car detail distance.** The game swaps opponents and traffic for
  simpler models with distance. This keeps the detailed ones much farther off:
  three times as far by default, tunable in the game's settings menu.

GitHub's "Source code" archives do not build: they lack the submodule and
the toolkit. `common/tools/release.py` makes the release zip.

## Building (Windows)

Requirements: Rust ([rustup](https://rustup.rs), with the Visual Studio C++
build tools it asks for), Python 3, Git for Windows (bash), and these next to
this folder (the compiler, CMake and Ninja are downloaded in step 3):

```
workspace/
  third-degree-burns/           this repo and its submodule
  xboxrecomp/                   the toolkit: branch integration of the fork
  deps/vulkan/include/          Vulkan-Headers (headers only)
  deps/imgui/                   Dear ImGui v1.93.0, for the renderer's menu (Esc) and panel (F10)
  extracted/bo3/                your own unpacked disc (default.xbe and data)
```

```
git clone https://github.com/recomplicated/third-degree-burns
git -C third-degree-burns submodule update --init
git clone -b integration https://github.com/recomplicated/xboxrecomp xboxrecomp
git clone https://github.com/KhronosGroup/Vulkan-Headers deps/vulkan
git clone -b v1.93.0 https://github.com/ocornut/imgui deps/imgui
git -C xboxrecomp checkout $(cat third-degree-burns/TOOLKIT_COMMIT)
```

- One submodule, `common`:
  [xboxrecomp-common](https://github.com/recomplicated/xboxrecomp-common), the regen script,
  the CMake setup, the playbook and the debugging tools.
- The renderer is the toolkit's pushbuffer Vulkan renderer.
- `TOOLKIT_COMMIT` pins the toolkit commit; `regen.sh` refuses a different
  one and CMake warns. The last command above checks it out. After
  pulling this repository, run `git -C xboxrecomp fetch` and that command
  again.

Then:

1. Unpack your own disc image, from the `xboxrecomp` folder:
   `python -m tools.xiso unpack <your.iso> -o ../extracted/bo3`
2. Back in this folder, generate the C (Git Bash): `./regen.sh --disasm`.
   It runs Python as `py -3`; without the `py` launcher, set `PYTHON` to
   your `python.exe`.
3. Get the build tools, once: `python common/tools/build.py --get-tools`
   downloads llvm-mingw, CMake and Ninja, the versions the releases use, into
   `../deps`.
4. Build: `python common/tools/build.py`. The first build configures `build/`
   too.
5. Run: `bin\bo3.exe` (options: `--headless`, `--game-dir DIR` instead of
   `../extracted/bo3`, `--seconds N`)

Saves go to `saves\bo3`, an emulated Xbox hard disk. The game opens no console:
what it prints goes to `logs\bo3.log`, written afresh by each start, or to
wherever stderr is redirected.

The bring-up playbook is `common/docs/playbook/README.md`.

### Build times

Measured 2026-12-10 on 16 logical cores, `XR_OPTIMIZE_HUGE` off, toolkit
ee580359, after a toolkit move that changed the translator: every step of
`regen.sh` ran, and every generated file and the toolkit runtime were
recompiled. `regen.sh` was timed again on 2026-12-20 with `--disasm`, toolkit
159b8b19 (disassembler and translator in Rust). 23,762 functions, 1,971,758
lines of C in 24 files.

| Step | Time |
|---|---|
| `./regen.sh` | 28 s |
| `python common/tools/build.py`, everything (2026-12-22) | 41 s |

## License

GPL-3.0 (`LICENSE`).
