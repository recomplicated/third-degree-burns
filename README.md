# Third Degree Burns

**Burnout 3: Takedown** for the original Xbox (USA), running natively on
Windows, and on Linux through Proton. You bring your own disc.

**[Download the latest release](https://github.com/recomplicated/third-degree-burns/releases/latest)**

- Widescreen, up to 5x resolution, antialiasing
- Upscaled textures, made on your PC
- Stereo or 5.1 sound
- Every movie can be skipped, even the long training ones

## What you need

- 64-bit Windows 10 (1803 or later) or 11, or Linux with Steam and Proton
- An NVIDIA GTX 900 series, AMD RX 400 or newer, with a driver from 2023 or later
- Your own Burnout 3 (USA) disc, as a disc image (.iso)
- 5 GB of free space, ideally on an SSD

## Installing

1. Unpack the release zip into a folder of its own.
2. Start `Burnout 3.exe` and choose your disc image. It builds the game in about
   3 minutes.
3. Press **Continue**, then **Play**. Next time, the same `Burnout 3.exe` starts it.

**Linux, SteamOS and Bazzite:** start `setup-linux.sh` instead. It adds the game
to your Steam library. Tested on a PC with Bazzite and a Legion Go S.

## Playing

- **Esc**, or **Back** + **Start** on the pad, opens the settings.
- For upscaled textures, press **Create** in the launcher's **Textures** tab. It
  takes 1 to 7 minutes and 2 GB. **F7** compares them in the game.
- The **Mods** tab has one mod so far: cars stay detailed farther away.
- The launcher's **Update** button keeps your saves and settings.
- Xbox Live doesn't work.

Something wrong? [Open an issue](https://github.com/recomplicated/third-degree-burns/issues)
with `logs\bo3.log`, or `logs\setup.log` if setup failed.

## More

- [Building it yourself](docs/building.md), for developers
- [How the mods work](docs/mods.md)

No game data here: this repository has only original code, and everyone builds
from their own disc.

Started from what [sp00nznet/burnout3](https://github.com/sp00nznet/burnout3)
found, and built with [xboxrecomp](https://github.com/sp00nznet/xboxrecomp).
GPL-3.0 (`LICENSE`).

An unofficial fan project, not affiliated with or endorsed by Electronic Arts or
Criterion Games. Burnout is a trademark of Electronic Arts Inc.
