# Starlane 0.1: design and plan

Written 2026-11-28 by Claude for Ardenne, who asked for a small game on the
DOSDev graphics layer and gave free rein on the details. Every choice here
is Claude's call and is listed at the end for review.

## What it is, and why

Starlane is a small original arcade game for DOS, 320x200 in 256 colours.
You fly a craft into the screen along a lane of stars. Rocks come towards
you; you steer around them and collect energy cells. The lane gets faster.
One hit ends the run, and the best score is kept.

It exists for three reasons:

1. To be fun for five minutes.
2. To teach what the six graphics examples do not: a game loop with steady
   timing, a program built as states (title, playing, game over), sprites,
   collision, random numbers, sound from the PC speaker, and saving a file.
3. To be a second real program shipped as a `.ddev` package.

It reuses one idea from the examples on purpose: perspective. Every object
has a position (x, y, z), and is drawn at (x/z, y/z) with a size that
shrinks as 1/z, exactly as the wireframe cube's corners are. A sprite game
that is really a 3D scene makes that lesson pay off twice.

## Goals

- Plays the same on any PC speed: the world moves in fixed steps of time,
  not once per frame.
- Every source file is one lesson and stays short enough to read in one
  sitting (aim: under 300 lines each, the layer excepted).
- The game's rules are plain C with no drawing in them, so they are tested
  on Linux with a fixed random seed.
- Runs on the PC's hardware (`GFX = vga`) and through SDL3 (`GFX = sdl3`)
  from the same source, like the examples.
- `TOUR.md` walks through the code as a course, one file per lesson, with
  exercises.

## Not in 0.1

Music, joystick, levels with their own layouts, enemies that shoot, a
second player, saved settings. Sound is the PC speaker only, and only on
the hardware back end.

## What you see and do

- **Title:** the name, the best score, "Enter to fly, Esc to leave", and
  the starfield moving behind it.
- **Playing:** the craft sits near the bottom middle and moves with the
  arrow keys inside the screen. Stars streak outwards from the centre.
  Rocks (three sizes) and energy cells appear far away and grow as they
  approach. Top left: score. Top right: best. A thin bar shows speed.
- **Score:** one point for every step survived at speed, 50 for a cell.
  Speed rises slowly with time, in steps, with a short tone at each step.
- **Hit:** a rock that reaches the craft's depth while overlapping it ends
  the run: a flash, a falling tone, then the game-over screen with the
  score, and "new best" if it is one.
- **Keys:** arrows move, P pauses, F shows the frame time (the layer's
  readout), M turns sound off and on, Esc leaves (from the title) or ends
  the run (while playing).

## How it is built

- C99 for DJGPP, the same compiler and flags as the examples (`-Wall -O2`),
  `.C` file names, compiled with `-x c`.
- `GFX.H`, `GFX.C`, `Makefile` rule for the back end and `BUILD.BAT` come
  from DOSDev's graphics templates (the layer is free for any use). The
  two layer files are kept identical to DOSDev 0.17.2's; `SHARED.md` says
  where they came from.
- Numbers: positions and speeds are fixed point (whole numbers scaled by
  256), not floats, so the rules give the same result on every machine
  and in the Linux tests, and so the tour can teach fixed point, which the
  examples only mention.
- Time: the loop measures how long the last frame took (`gfx_ms`), adds it
  to a bank, and runs the world one 14 ms step at a time until the bank
  is spent (at most 5 steps a frame, so a stall cannot freeze the game).
  Drawing happens once per frame. The step was planned as 1/70 s; 14 ms
  (71.4 steps a second) is a choice, made so that the bank of whole
  milliseconds is paid with one subtraction a step. An exact 1/70 s
  step was possible too (compare the bank times 70 with 1000).
- Random numbers: a small generator written in the source (xorshift), with
  a seed, so a test can replay a run exactly.
- Sprites are drawn in the source as text, one character a pixel, with a
  small table that maps characters to palette colours. Drawing a sprite
  scales it by nearest pixel to the size its depth gives.
- Draw order: far things first (the objects are kept sorted by depth as
  they are made, since they all move at the same speed).
- Collision: when an object's depth crosses the craft's, compare their
  two hit boxes, rectangles a little smaller than the pictures.
- Sound: the PC speaker through the timer's channel 2 (ports 42h, 43h and
  61h), driven from the game loop with a tiny list of (frequency, steps)
  notes. On the SDL3 back end the sound functions do nothing.
- The best score is kept in `STARLANE.SAV` beside the program: one number
  and a check value. A missing or damaged file means a best of 0; a file
  that cannot be written is not an error.

### Files

| File | Lesson |
| --- | --- |
| `GFX.H`, `GFX.C` | The layer (from DOSDev, unchanged) |
| `MAIN.C` | The loop, fixed time steps, and the game as three states |
| `FIXED.H` | Fixed-point numbers: what they are and the four operations |
| `RNG.C` | A random number generator you can read, and why a seed matters |
| `WORLD.C`, `WORLD.H` | The rules: the craft, the objects, movement, spawning, collision, score. No drawing |
| `PALETTE.C` | 256 colours laid out so that shading is an addition |
| `SPRITES.C`, `SPRITES.H` | Pictures as text, and hit boxes smaller than pictures |
| `FONT.C` | The digits and the title's letters: a font is more sprites |
| `DRAW.C`, `DRAW.H` | Perspective, and scaling a sprite with a fixed-point step |
| `STARS.C` | The starfield: perspective with nothing but points |
| `HUD.C` | The painter's order, the score, and the screens |
| `SOUND.C`, `SOUND.H` | The PC speaker, from the ports up |
| `TUNES.C` | The tunes, as data |
| `SAVE.C`, `SAVE.H` | Writing and reading a small file safely |
| `tests/` | The rules replayed with a fixed seed; drawing checked against a host back end |
| `TOUR.md` | The course |

### Package

`make package` makes `starlane-0.1.ddev`: a module `starlane` that puts
`STARLANE.EXE` on E: so `STARLANE` starts it in the Workbench, and, if
DOSDev's module format allows it simply, gives it an entry of its own in
the DOS Toolkit. Its manual and source go to Docs.

## Plan

Five tasks, each built test-first by one agent and reviewed by another.

1. **The frame and the clock.** Repository layout, the layer copied in,
   `Makefile` (vga, sdl3, test, package later), `FIXED.H`, `RNG.C`,
   `MAIN.C` with the three states and the fixed-step loop, a starfield in
   `DRAW.C`, host tests for fixed point, the generator (known sequence for
   a seed) and the step bank (N ms in gives the right number of steps,
   capped at 5).
2. **The rules.** `WORLD.C`: craft movement with limits, spawning by the
   generator, movement towards the viewer, speed steps, collision, cells,
   score, end of run. Tests replay runs from fixed seeds and scripted
   keys: same seed and keys give the same score; a craft that never moves
   dies by a known step; a scripted dodge survives it; a cell adds 50.
3. **The picture.** `SPRITES.C` and `DRAW.C`: palette, craft, three rocks,
   a cell, digits; perspective placement and scaled drawing with clipping
   at the screen edges; far-to-near order; title and game-over screens.
   Tests draw known scenes into the host back end and check pixels: size
   halves when depth doubles, nothing is written outside the buffer for
   objects partly off screen, nearer covers farther.
4. **Sound and the best score.** `SOUND.C` (speaker on, off, a note list
   stepped by the loop; silent on SDL3) and `SAVE.C` (round trip, damaged
   file, unwritable folder). Wire the tones and the best score into the
   states. M toggles sound.
5. **Package, manual and tour.** `STARLANE.TXT`, `README.md`,
   `CHANGES.md`, `SHARED.md`, `LICENSE` (GPL 2 or later), `make
   package`, `TESTING.md` for Ardenne, and `TOUR.md`.

Then: a whole-project review, one fix wave, a run in real DOS on both back
ends at 386, 486 and Pentium speeds, and the package added to a real
DOSDev.

## Constraints

- GPL version 2 or later. No network, no dependencies beyond the layer and
  the C library. 8.3 names for files DOS sees; CRLF in `.BAT` and `.TXT`
  files meant for DOS.
- The screen mode, the keyboard interrupt and the speaker are always put
  back: the layer already restores the first two on every way out; the
  speaker is turned off on exit, on Ctrl+C and on a crash as well.
- Must stay playable (a steady 35 frames a second or better) as a 486 in
  DOSDev's "Runs as"; as a 386 it may be slower but must play at the same
  speed of the world.
- Wording in the game, the manual and the tour: plain, short sentences,
  no marketing words, every claim true of the code.

## Claude's calls, for Ardenne to review

1. The game itself: flying into the screen, dodging rocks, collecting
   cells. Chosen because it reuses the perspective lesson.
2. The name Starlane, and `STARLANE.EXE`.
3. Fixed point instead of floats for the rules.
4. One hit ends the run; no lives.
5. PC speaker sound only, silent through SDL3.
6. Sprites drawn as text in the source, not loaded from picture files.
7. A package you add, not something built into DOSDev.
