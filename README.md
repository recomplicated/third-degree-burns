# Third Degree Burns

A native PC build of the original Xbox **Burnout 3: Takedown** (USA, Title
ID 4541005B), produced by statically recompiling the game's `default.xbe`
with [xboxrecomp](https://github.com/sp00nznet/xboxrecomp)
(with fixes, on [a fork](https://github.com/rtaranu/xboxrecomp)), drawing
with a Vulkan renderer.

Status: playable in-game.

It shares its toolkit fork, renderer and tools with my other Xbox
recompilations, through
[Static Cling](https://github.com/rtaranu/static-cling). It starts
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

## Building without developer tools

On 64-bit Windows 10 (1803 or later) or 11, drag your disc image onto
`setup.cmd`, or run `setup.cmd <image or unpacked disc folder>`. It downloads
a portable compiler (llvm-mingw), CMake, Ninja and the sources it needs into
`build-portable/`, checks and unpacks the disc, builds the game and writes
`Play.cmd`. Nothing is installed. Allow about 5 GB of disk. Measured
2026-12-15 on 16 logical cores, from an unpacked disc and without the
downloads: 3 min 26 s.

## Building (Windows)

Requirements: Visual Studio 2022 (C++ workload, CMake), Python 3 with
`capstone` (`pip install capstone`), Git for Windows (bash), and these next
to this folder:

```
workspace/
  third-degree-burns/           this repo and its submodule
  xboxrecomp/                   the toolkit: branch integration of the fork
  deps/vulkan/include/          Vulkan-Headers (headers only)
  deps/imgui/                   Dear ImGui v1.93.0, for the renderer's menu (F1) and panel (F10)
  extracted/bo3/                your own unpacked disc (default.xbe and data)
```

```
git clone https://github.com/rtaranu/third-degree-burns
git -C third-degree-burns submodule update --init
git clone -b integration https://github.com/rtaranu/xboxrecomp xboxrecomp
git clone https://github.com/KhronosGroup/Vulkan-Headers deps/vulkan
git clone -b v1.93.0 https://github.com/ocornut/imgui deps/imgui
git -C xboxrecomp checkout $(cat third-degree-burns/TOOLKIT_COMMIT)
```

- One submodule, `common/static-cling`:
  [Static Cling](https://github.com/rtaranu/static-cling), the regen script,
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
3. Configure, in a Developer PowerShell for VS 2022 (it has `cmake` on its
   PATH): `cmake -S . -B build -G "Visual Studio 17 2022" -A x64`
4. Build, in the same window: `cmake --build build --config Release --parallel 2`
5. Run: `bin\bo3.exe` (options: `--headless`, `--game-dir DIR` instead of
   `../extracted/bo3`, `--seconds N`)

Saves go to `saves\bo3`, an emulated Xbox hard disk.

The bring-up playbook is `common/static-cling/docs/playbook/README.md`.

### Build times

Measured 2026-12-10 on 16 logical cores, `XR_OPTIMIZE_HUGE` off, toolkit
ee580359, after a toolkit move that changed the translator: every step of
`regen.sh` ran, and every generated file and the toolkit runtime were
recompiled. 23,762 functions, 1,971,758 lines of C in 24 files.

| Step | Time |
|---|---|
| `./regen.sh` | 1 min 13 s |
| `cmake --build build --config Release --parallel` | 1 min 54 s |

## License

GPL-3.0 (`LICENSE`).
