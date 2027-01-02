# Building Third Degree Burns (Windows)

For developers. To play, use the
[release download](https://github.com/recomplicated/third-degree-burns/releases/latest):
it builds the game by itself. GitHub's "Source code" archives do not build: they
lack the submodule and the toolkit.

The game's `default.xbe` is translated to C with
[xboxrecomp](https://github.com/sp00nznet/xboxrecomp), on
[a fork of it](https://github.com/recomplicated/xboxrecomp), and drawn with its
Vulkan renderer. `.gitignore` keeps disc images, unpacked discs, generated C,
build output, saves and screenshots out of the repository: never force-add them.
`common/tools/release.py` makes the release zip.

## Steps

Requirements: Rust ([rustup](https://rustup.rs), with the Visual Studio C++
build tools it asks for), Python 3, Git for Windows (bash), and these next to
each other (the compiler, CMake and Ninja are downloaded in step 3):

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
2. Back in the `third-degree-burns` folder, generate the C (Git Bash): `./regen.sh --disasm`.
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

## Build times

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
