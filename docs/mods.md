# How the mods were found

The mods are in `config/mods.ini`; the format and the launcher's Mods tab are
described in `common/docs/mods.md`. Addresses are the game's own (US release).
Burnout Revenge runs on a later version of the same engine: its list, with more
mods and the ways to look for them, is in
[Fourth Degree Burns](https://github.com/recomplicated/fourth-degree-burns/blob/main/docs/mods.md).

## Increased car detail distance (code mod)

1. Found by its numbers: Burnout Revenge sets 15, 30, 60, 20 and 80 when a
   race loads, and `sub_00017450` here sets the same five, at `0x4D61D8` to
   `0x4D61E8`.
2. Race cars (`sub_0018DE00`) have four models, changing at the first three;
   traffic (`sub_001A4710`) three, changing at the last two. Both multiply them
   by the camera's own factor (camera + 0x90) and compare squares. Traffic past
   another distance (`0x60E944`, squared) is not drawn: not changed.
3. `src/car_detail.c` multiplies them after `sub_00017450` by its value
   `distance` (3 by default; a change applies from the next race).
