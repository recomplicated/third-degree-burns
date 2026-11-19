# Third Degree Burns

A native PC build of the original Xbox **Burnout 3: Takedown** (USA, Title
ID 4541005B), produced by statically recompiling the game's `default.xbe`
with [xboxrecomp](https://github.com/sp00nznet/xboxrecomp)
(with fixes, on [a fork](https://github.com/rtaranu/xboxrecomp)), drawing
with a Vulkan renderer.

Status: playable. In a first 12-minute windowed session it booted through
the intro movies to the menus and played a few races on two tracks, on the
Vulkan renderer at the console's 60 fps. Split-screen, the other
modes and saving are not tried yet.

It shares its toolkit fork, renderer and tools with
[Shrapnel Prison](https://github.com/rtaranu/shrapnel-prison). It starts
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

## Building (Windows)

Requirements: Visual Studio 2022 (C++ workload, CMake), Python 3 with
`capstone`, Git for Windows (bash), and these next to this folder:

```
workspace/
  third-degree-burns/           this repo and its two submodules
  xboxrecomp/                   the toolkit: branch splintercell of the fork
  deps/vulkan/include/          Vulkan-Headers (headers only)
  deps/glslang-msvc/            glslang, built by common/d3d/tools/build-glslang.ps1
  deps/XbSymbolDatabase/        Cxbx-Reloaded's XDK signature tables (read as data)
  extracted/bo3/                your own unpacked disc (default.xbe and data)
```

```
git clone https://github.com/rtaranu/third-degree-burns
git -C third-degree-burns submodule update --init
git clone -b splintercell https://github.com/rtaranu/xboxrecomp xboxrecomp
git clone https://github.com/KhronosGroup/Vulkan-Headers deps/vulkan
git clone https://github.com/KhronosGroup/glslang deps/glslang-src
git clone https://github.com/Cxbx-Reloaded/XbSymbolDatabase deps/XbSymbolDatabase
```

- Two submodules, fetched by `git submodule update --init`. Don't add
  `--recursive`: that also pulls the sample projects of AMD's FSR, about
  2 GB. The renderer fetches the third-party code it needs itself, when
  CMake configures.
  - `common/d3d`: the Vulkan renderer,
    [xbox-d3d-vulkan](https://github.com/rtaranu/xbox-d3d-vulkan).
  - `common/static-cling`: [Static Cling](https://github.com/rtaranu/static-cling),
    the regen script, the CMake setup, the playbook and the debugging tools.
- `TOOLKIT_COMMIT` pins the toolkit commit; `regen.sh` refuses a different
  one and CMake warns.
- glslang: `powershell -File common\d3d\tools\build-glslang.ps1 -Deps ..\deps`
  (about 5 minutes; static MSVC build into `deps/glslang-msvc`).

Then:

1. Unpack your own disc image:
   `cd ../xboxrecomp && python -m tools.xiso unpack <your.iso> -o ../extracted/bo3`
2. Generate the C (Git Bash): `./regen.sh --disasm`. It runs Python as
   `py -3`; without the `py` launcher, set `PYTHON` to your `python.exe`.
3. Configure: `cmake -S . -B build -G "Visual Studio 17 2022" -A x64 -DXR_ABI_CHECK=ON`
4. Build: `cmake --build build --config Release --parallel 2`
5. Run: `bin\bo3.exe` (options: `--headless`, `--game-dir DIR` instead of
   `../extracted/bo3`, `--seconds N`)

Saves go to `saves\bo3`, an emulated Xbox hard disk.

The bring-up playbook is `common/static-cling/docs/recomp-playbook.md`.

## License

GPL-3.0 (`LICENSE`).
