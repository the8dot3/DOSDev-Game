# Task 1 report: the frame and the clock

## What was built

| File | What it is |
| --- | --- |
| `GFX.H`, `GFX.C` | The layer, copied from DOSDev 0.17.2's `gfx-blank` template, byte for byte |
| `Makefile`, `BUILD.BAT` | The template's, adapted to build `STARLANE.EXE` from all the `.C` files in the top folder; `make test`; the `GFX = vga` switch and SDL3 part word for word |
| `FIXED.H` | `Fixed` (an `int32_t` scaled by 256), `FIX_ONE`, `FIX_INT_MIN/MAX`, `FIX_MAX`, `fix_from_int`, `fix_to_int` (rounds down), `fix_mul`, `fix_div` (64-bit middle step, cut towards zero), with worked examples |
| `RNG.H`, `RNG.C` | xorshift32 (13, 17, 5); `rng_seed(unsigned)`, `rng_next()`, `rng_range(lo, hi)`, plus `rng_next_from` / `rng_range_from` on a state of your own |
| `WORLD.H`, `WORLD.C` | The interface Task 2 fills (`Input`, `world_start`, `world_step`, `world_over`, `world_score`, `WORLD_STEP_MS`); the stub counts steps as the score |
| `DRAW.H`, `DRAW.C` | 128 stars in perspective (x / z, y / z, brighter and 2x2 when near), moved by `stars_step` in world steps; placeholder text for the three screens |
| `MAIN.C` | The loop: the keys, the step bank (`steps_due`), up to 5 world steps, one draw, `gfx_show`; the states TITLE, PLAYING, OVER (and LEAVE); P, F, Esc, Enter |
| `tests/` | `run.sh` (the runner), `check.h`, `t_fixed.c`, `t_rng.c`, `t_main.c`, and DOSDev's `GFXHOST.C`, unchanged |
| `.gitignore`, `.gitattributes`, `SHARED.md`, `README.md` | As asked |

Choices left to me:

- **Fixed point:** four operations and constants, no more. `fix_to_int`
  rounds down (towards minus infinity), so every whole number covers 256
  values; `fix_mul` and `fix_div` use an `int64_t` in the middle and cut
  towards zero. Range: whole numbers -8388608 to 8388607; any inputs work
  if the answer is in range. The stars use at most 1280 across and 1024 deep.
- **rng_range:** rejection sampling. Draws above the last whole multiple
  of the count are thrown away, so every answer is exactly as likely. It
  keeps to 32-bit sums and takes two lines; for a count of 1000 a second
  draw is needed about once in 14 million calls.
- **Seeding:** the seed is mixed (Wellons's lowbias32) before it becomes
  the state, because xorshift's first values from seeds 1 and 2 are
  270369 and 540738, one twice the other. The mix gives every seed its
  own state. Seed 0 would give state 0 (xorshift's dead state), so it
  gets a fixed state, which one other seed out of 2^32 also gets. RNG.C
  says so.
- **The starfield's random numbers** come from a separate state in
  DRAW.C. If the stars drew from the game's stream, a world replay in the
  tests and the same seed in the game would come out different.
- **Star count:** 128. Each star costs 2 divides a step and 2 a frame.
- **The bank:** `static int steps_due(unsigned long *bank, unsigned long ms)`
  in MAIN.C. Past the cap, whole steps left over are dropped and the part
  of a step is kept (`*bank %= WORLD_STEP_MS`).
- **Harness:** each test is a C program printing `ok` / `FAIL` lines,
  counted by `tests/run.sh`. All are built with
  `gcc -std=gnu99 -g -O1 -Wall -Wextra -Werror -fsanitize=address,undefined`,
  the same flags as DOSDev's `programs/palette/test.sh`. `t_main.c`
  includes `MAIN.C` with `main` renamed, so it can call `steps_due`
  directly. It then runs the whole program twice on DOSDev's host back
  end, which advances its clock 16 ms a frame.

## Tests and results

`make test`: **64 passed, 0 failed.** That covers the layer's SHA-256
sums, the back-end swap, a `-std=c99 -pedantic` pass over the game files,
the SDL_MAIN_NOIMPL guard and BUILD.BAT's line ends and lengths (5),
28 fixed-point checks, 13 generator checks, 8 step-bank checks and 10
loop checks.

- The step bank: 14, 28, 200 and 0 ms give 1, 2, 5 and 0 steps. 7 ms then
  7 ms gives 0 then 1. 20 ms leaves 6 in the bank. Seven frames of 16 ms
  give 8 steps. After a 200 ms stall, nothing is owed.
- The loop: a run from frame 2 to frame 101 lasts exactly 114 steps
  (1602 ms / 14). With frames 30 to 49 paused it lasts 91 steps, and the
  paused frames are identical. Esc from the title ends the program with
  0. The screen is closed once. The stars move between game-over frames.

The tests were written before the code. The fixed-point tests ran once
FIXED.H was written and passed on the first run. To check that they catch
real mistakes, I broke the code on purpose in scratch copies. Each of these
broken versions failed the checks aimed at it:

- `fix_to_int` cut towards zero;
- a 32-bit multiply (the sanitizer stopped it as an overflow);
- no cap on the step bank;
- no carry left in the bank;
- time banked while paused;
- a `rng_range` that misses its top value;
- a `rng_range` that is sometimes out of range;
- a missing SDL_MAIN_NOIMPL.

Two broken versions passed at first: stars that never moved, and a change
to the seed mix. Two tests were too weak, so I made them stronger:

- The stars check compared a title frame with a frame from the run, and
  the score text alone made them differ. It now compares two game-over
  frames.
- Every known-value seed was under 65536, which the first step of the mix
  leaves unchanged. Seed 0xdeadbeef now has a known value too.

The reference values for seeds 1, 0 and 0xdeadbeef came from the same
steps written in Python, apart from RNG.C.

Cross builds with DJGPP 12.2.0, both with `-Werror`:
- `make`: STARLANE.EXE builds (MZ, 243076 bytes).
- `make GFX=sdl3`, with LIBS/SDL3 copied from the sdl3-dos module:
  STARLANE.EXE builds (MZ, 1876338 bytes).

## Where I differed from the design, and why

1. **A step is 14 ms, not 1/70 s (14.29 ms).** The bank tests require
   14 ms to give one step and two 7 ms frames to give one between them.
   With exactly 1/70 s, 14 ms would give 0 steps. `gfx_ms` counts whole
   milliseconds, so the step is 14 ms: 71.4 steps a second, 2% more than
   70. It is still fixed, so the game plays the same on every PC.
   `WORLD_STEP_MS` is in WORLD.H, because the world's speeds are per step.
   MAIN.C explains this.
2. **No separate file for the bank.** It is a function in MAIN.C, because
   MAIN.C is the lesson on fixed steps. The test includes MAIN.C to call it.
3. **The title has no best score yet.** That comes with Task 4. The
   placeholder text says nothing about one.
4. **The Makefile compiles only the top folder.** The template compiles
   every `.C` file below it, which would pull in `tests/`.
5. **`-oSTARLANE.EXE` in BUILD.BAT.** With a space after `-o`, the SDL3
   line is 127 characters, one over DOS's 126.
6. **`make clean` also removes `STARLANE.exe`.** DJGPP's `stubify` writes
   this second file beside `STARLANE.EXE` on Linux. DOSDev's template
   does the same with `MAIN.exe`; that may be worth a note in DOSDev.
7. **Commit trailer:** I used the lines from docs/records/RULES.md
   ("Claude Fable 5.2"). The session reminder said the user's own
   instructions take precedence over its version.

## What needs a real DOS run

- Both back ends: the screen opens in mode 13h (or through SDL3), the
  stars stream outwards, and the text is readable.
- The keys: Enter starts a run; Esc ends the run, returns to the title
  and leaves; P pauses and resumes; F shows and hides the readout.
- Speed: 35 frames a second or better as a 486, and the same score rate
  (about 71 a second) as a 386, a 486 and a Pentium. The stub's score is
  the step count, so it shows this directly: after 10 s of play it
  should read about 714 on any speed.
- After leaving, the text screen and the keyboard work again.

## Concerns

- **SDL_MAIN_NOIMPL in every new file.** Through SDL3, `GFX.H` brings
  in SDL3's `main()` wherever it is included. DRAW.C first broke the SDL3
  link this way, and now defines `SDL_MAIN_NOIMPL` before including it.
  Any later file that includes `GFX.H` (SPRITES.C, SOUND.C) must do the
  same. `make test` checks this.
- **The score overlaps the readout.** The frame-time readout covers the
  top 10 rows from the left, where the score is drawn. That is fine for
  a tool that can be switched off; Task 3 may want the score lower.
- **Stars and world speed.** The stars run at a fixed 3 or 6 units a
  step. `stars_step` takes the speed as an argument, so Task 2 can tie
  it to the lane's speed.
- I could not measure the frame time as a 486. My estimate is that the
  64000-byte copy to the VGA dominates the frame; this needs the real run.
