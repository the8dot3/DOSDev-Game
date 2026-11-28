# Changes

## 0.1

2026-11-28. The first version.

- The game: a craft flying into the screen along a lane of stars, rocks
  in three sizes to steer round, energy cells to collect, eight levels
  of speed, one hit to end a run, and the best score kept in
  `STARLANE.SAV`.
- Three screens: the title, a run, game over. P pauses, F shows the
  frame time, M turns the sound off and on.
- Fixed time steps of 14 ms, so the game runs at the same speed on any
  PC; fixed-point numbers for all the rules.
- A fair generator: every row of rocks leaves a gap the craft can reach
  from the gap before. Hit boxes smaller than the pictures.
- Sound from the PC speaker, stepped by the game; silent through SDL3.
- Builds for the PC's hardware or through SDL3, from the same source.
- `make test`: the rules, the drawing, the sound and the save file
  checked on Linux; `make package`: `starlane-0.1.ddev`, a package for
  DOSDev.
- `STARLANE.TXT`, the manual; `TOUR.md`, the source read as a course.
