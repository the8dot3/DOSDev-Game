# Task 4 report: sound and the best score

## What was built

| File | Lines | What it is (its lesson) |
| --- | --- | --- |
| `SOUND.H` | 49 | `Note`, the tune names and table, the interface, and the test build's record |
| `SOUND.C` | 282 | The PC speaker from the ports up: the 8253/8254, its 1,193,182 Hz clock, channel 2, ports 43h, 42h and 61h, the divisor (440 Hz is 2712), tunes stepped by the game loop, and the speaker silenced on every way out |
| `SAVE.H` | 25 | `save_path`, `save_load`, `save_store`, and the test build's full-disk hook |
| `SAVE.C` | 174 | A file can lie: Fletcher's checksum, strict reading, and replacing a file only with a whole one (temporary name, close, rename) |
| `MAIN.C` | 232 (was 167) | `run_steps` (the step loop, with the events read after every step), `run_over` (the hit tone, the best compared and stored), M, P pausing the tune, the best loaded at start, `sound_init` after `gfx_open`, `sound_done` before `gfx_close`; lesson 4 in its header |
| `HUD.C`, `DRAW.H` | | `draw_note(text)`: "Sound on" / "Sound off" at row 176; the "Task 4" comments removed |
| `tests/t_sound.c`, `t_save.c`, `t_events.c` | 193, 177, 111 | New tests (below) |
| `tests/t_main.c`, `t_hud.c`, `run.sh` | | The best score, NEW BEST, M and the note in the loop runs; the title's best and the note on the screens; the three new tests built and run |
| `README.md` | | Status, M, a section on sound (silent through SDL3, and why) and one on the best score |

### The speaker

`spk_freq(hz)` and `spk_off()` are the only two functions that touch the
hardware, chosen at compile time:

- `GFX_SDL3` (the layer's own switch): both do nothing. Through SDL3
  Starlane is silent; SOUND.C and README.md say why (SDL3 plays samples
  through a sound card, a different lesson).
- else `__DJGPP__` (the PC's hardware): `outportb(0x43, 0xB6)`, the
  divisor's low and high bytes to 42h, then 61h read and bits 0 and 1
  set; `spk_off` reads 61h and clears bits 0 and 1 only. I checked
  DJGPP's `-O2` assembly: these are inline `inb`/`outb` instructions.
- else (the Linux test build): each call is written down in
  `spk_calls[]` as {step, hz}, hz 0 for off, with `spk_steps`, the
  number of `sound_step` calls so far.

The layer itself only tells SDL3 from the hardware (`GFX_SDL3`); the
tests need a third case, and `__DJGPP__` is what the compiler itself
defines for DOS, so no build line had to change.

`sound_divisor(hz)` is `(1193182 + hz / 2) / hz` (rounded: 440 gives
2712, cutting would give 2711). **Decision: refused, not clamped.** A
frequency whose count is not 2 to 65535 gives 0 (below 19 Hz, or above
about 795 kHz; mode 3 cannot use a count of 1), and a refused note is
played as a rest. Clamping would play a wrong note.

Tunes, one table `tunes[TUNES][TUNE_NOTES]` with designated
initialisers by name (steps are 14 ms):

| Tune | Notes | Length |
| --- | --- | --- |
| `TUNE_CELL` | B5 988, E6 1319, B6 1976 (2, 2, 4 steps) | 8 steps, 0.11 s |
| `TUNE_LEVEL` | G5 784 (5), rest (1), C6 1047 (7) | 13 steps, 0.18 s |
| `TUNE_HIT` | E5 659 down by semitones to E4 330, 13 notes of 4 | 52 steps, 0.73 s |
| `TUNE_TICK` | G6 1568 (1) | 1 step, 14 ms |

Divisors used: 604 (1976 Hz) to 3616 (330 Hz), well inside 16 bits.

Semantics: `sound_play` sounds the first note at once and replaces any
tune; `sound_step` counts a step and moves to the next note when the
current one's steps are used up, and switches the speaker off at the
end. `sound_on(0)` silences at once and forgets the tune (so turning it
on again does not bring a stale note back); `sound_play` while off does
nothing. `sound_pause(1)` silences the note and holds the tune;
`sound_pause(0)` sounds the same note again for its steps left. No delay
or timing loop anywhere.

### Every way out

I read how GFX.C does it: `gfx_open` registers `gfx_close` with atexit
(once) and installs `on_signal` for SIGINT, SIGSEGV, SIGFPE, SIGABRT,
keeping the old handlers; its handler closes the screen and then ends the
program itself (exit(130) for SIGINT; SIG_DFL and raise for the rest).
It never passes the signal on. So the speaker's handler has to come
first and chain to the layer's:

- `sound_init` is called after `gfx_open`. It registers `sound_done`
  with atexit (once) and installs its handler for the same four signals
  plus SIGILL, keeping what `signal()` hands back (the layer's).
- On a signal: silence, put the old handlers back (`sound_done`), then
  call the old handler (the layer's, which closes the screen and ends the
  program as before). Where there was no handler function (SIGILL, or no
  layer), the default action follows.
- At exit, atexit runs last first: `sound_done` before `gfx_close`.
- MAIN.C calls `sound_done` then `gfx_close`, the reverse of the set-up,
  so each puts back what it found. SOUND.C explains this order and what
  would go wrong the other way round.

The layer is not changed (the SHA-256 check still passes).

### The save file

`STARLANE.SAV`, two lines, e.g. `1234567` and `39277`. The check is
Fletcher-16 over the score's digit characters (a = running sum, b = sum
of a's, both mod 255; check = b * 256 + a), explained with a worked
example ("10" gives 37473). It catches any one changed digit and any
swap; the comment says plainly it is not a lock.

Reading (`"rb"`) is strict: 1 or more digits up to `LONG_MAX` (overflow
checked before it happens), CR optional before each LF, the check digits
up to 65535, nothing after, and fewer than 64 bytes in all. Anything else
is 0.

Writing: the text goes to `STARLANE.TMP` beside it (same name, extension
swapped), opened `"w"` so DOS gets CR LF; every write and the `fclose`
must succeed (fclose is checked: a full disk can show there); then
`rename`. If that fails (DOS's rename will not replace an existing
file), the old file is removed and the rename tried again, by then with
the new file safely closed. On any failure the temporary file is removed
and -1 returned. Worst case, stated in SAVE.C: the PC stops between that
remove and that rename; then there is no `STARLANE.SAV` (next best is
0), and the new best is whole in `STARLANE.TMP`.

`save_path(out, size, argv0)`: the folder up to the last `\`, `/` or `:`
of argv[0], then `STARLANE.SAV`; the current folder when argv[0] is 0,
has no folder, or the path does not fit.

### Wiring

- At start: `save_path` from argv[0], `best = save_load`. Then
  `gfx_open`, `draw_start`, `sound_init`.
- `run_steps(state, steps, &in)` holds what was the step loop. Per step:
  `world_step` (in a run), read `world_events()`, `sound_step()`, then
  start the tune: HIT (through `run_over`) before LEVEL before CELL; then
  `draw_step`. Steps run (and tunes go on) on every screen, as the stars
  do.
- `run_over()`, on a hit or on Esc ending the run: the hit tune in place
  of any other, `new_best = score > best`, and on a new best
  `save_store` at once (its failure is ignored: the best stays in memory).
- Enter on the title plays the tick. P toggles `sound_pause`. M toggles
  `sound_on` on any screen and shows "Sound on" / "Sound off" for 1000 ms
  of `gfx_ms` (so the note also times out while paused).
- `draw_title(best)`, `draw_playing(score, best, paused)`,
  `draw_over(score, best, new_best)`.

## Tests and results

`make test`: **223 passed, 0 failed** (146 before this task; 77 new), in
about 16 s. Both cross builds with DJGPP 12.2.0 and `-Werror`: `make`
gives STARLANE.EXE (MZ, 339369 bytes), `make GFX=sdl3` 2000796 bytes.
The C99 `-pedantic` pass over the game's files (now with SOUND.C and
SAVE.C, through their Linux branch) is clean.

`tests/t_sound.c` (25), comparing the record as text such as
`440@0 660@2 880@5 off@6`:

- three notes of 2, 3, 1 steps give exactly `440@0 660@2 880@5 off@6`;
  a rest: `440@0 off@1 440@3 off@4`; a new tune after one step:
  `440@0 523@1 off@5`;
- `sound_on(0)` gives an off at once; nothing is recorded while off,
  played or stepped; turning it on again records nothing; a new tune
  then plays;
- pause and resume: `440@0 660@2 off@3 660@8 880@10 off@11`;
- `sound_done` records an off, a second one only another off, and the
  cut tune does not go on;
- signals: with a stand-in "layer" handler for SIGINT, `raise(SIGINT)`
  silences the speaker first, then runs that handler, which is put back
  in place; `sound_done` puts back what it found; a forked child that
  raises SIGILL while a note sounds still dies of SIGILL;
- `sound_divisor`: 440 is 2712; the lowest and highest frequencies in
  the table (found by the test, 330 and 1976) are within 2..65535; 19 Hz
  is 62799, 18 Hz is refused, 0 and negative refused, 1,000,000 refused;
  a refused note is played as a rest;
- every tune ends, the hit under a second and the others under a third.

`tests/t_save.c` (32), in the test's own temporary folder:

- round trips of 0, 1, 1234567 and LONG_MAX (9223372036854775807 on
  Linux), no temporary file left; the file is exactly the score, LF, its
  check (worked out again by the test's own copy of Fletcher's sum), LF;
  hand-written CR LF files are read;
- 0 for: a missing file; the file cut at every length from 0 (empty) to
  one byte short; every digit of the score changed to every other digit;
  two digits swapped; the check changed; the check one digit longer; a
  third line; a minus sign; 200 files of pseudo-random binary of 1 to 40
  bytes; LONG_MAX + 1 and a 29-digit number, each with a correct check;
  100000 digits;
- a folder that does not exist: -1, and nothing created; the disk full
  after 3 bytes and after 0 (the `save_room` hook): -1, the old file
  intact, no temporary file left; an old file replaced by a new one;
- `save_path` with `/`, `\`, a drive (`D:STARLANE.EXE`), no folder, no
  argv[0], and a folder too long for the space.

`tests/t_events.c` (7): the real WORLD.C, seed 298, the craft held left
then right every 60 steps. First a step at a time, writing down which
tune each step should start: a cell at step 242, the level at 601, the
rock at 998 (neither 242 nor 601 is the last step of a 5- or 3-step
frame). Then the same run through MAIN.C's `run_steps`, 5 steps a call
and then 3: for every step, the tune whose first note the record shows
starting there is exactly the one wanted (each tune's first note is
checked to be used nowhere else, so it marks the start).

`tests/t_main.c` (12 more): with no save file, the 114-point run is a
new best, is stored, and its game over shows NEW BEST (C_CELL3 pixels on
row 100); the file is then rewritten by hand with CR LF, and the 91-point
run leaves it byte for byte the same and shows no NEW BEST; M on the
title shows the note at once and 58 frames later, not after 70 frames
(1104 ms); M on game over shows a different note, and sound is on again;
the 1666-point run is stored with NEW BEST; the next start's title has
more gold on its BEST line than the first title had for 0.

`tests/t_hud.c`: the title's best checked as 1666 rather than 0, and
`draw_note("Sound off")` found centred.

Test first: the headers and the four test files were written before
SOUND.C, SAVE.C and the wiring; the first run failed to build for the
missing files and functions. After the code, two checks failed, both
mistakes in the tests: I had miscounted the steps in one sound check
(523 starts at step 21, not 11), and the title's gold check asked for
100 more pixels where three more digits give 89. I fixed the tests.

To see that the tests catch real mistakes I broke the code on purpose,
22 ways (each restored from a copy after), and each broken version failed at least one
check: events read once a frame, every run a new best, the best never
stored, the note always "Sound off", the best never loaded, `sound_on(0)`
keeping the tune, pause not silencing, the divisor cut instead of
rounded, no 16-bit refusal, notes a step too long, no off at a tune's
end, `sound_done` not silencing, no check on load, no overflow guard,
writing over the old file directly, the temporary file left after a
failure, a failed write ignored, the folder ignored in `save_path`, the
checksum's second sum dropped, the signal not passed to the old handler,
the speaker not silenced on a signal, and no default action after it.
The signal tests were added after the first round of breakages, when I
saw that nothing yet checked that part.

## Where I differed from the brief, and why

1. **Added to the interface:** `sound_pause(int)` (the brief asks that P
   silences and resumes the tune, which needs a call), `sound_divisor`
   (so the divisor is tested on Linux), `tunes[]` and the `TUNE_` names
   in SOUND.H, `save_path` in SAVE.C (the argv[0] rule, tested), and
   `draw_note` in HUD.C.
2. **`sound_step` comes before the event's tune is started**, not after.
   With the brief's order, a tune started in a step would be stepped in
   that same step, and its first note would last one step less than
   written. MAIN.C's comment says why.
3. **Esc ending a run plays the hit tone too**, since the brief says
   "ending a run ... plays the hit", and `run_over` serves both ways.
4. **The test build's switch is `__DJGPP__`.** The layer's `GFX_SDL3`
   tells SDL3 from the hardware; `__DJGPP__` (defined by the compiler)
   tells DOS from the Linux tests.
5. **Sound on or off is not saved**: each start has sound on (DESIGN.md
   leaves saved settings out of 0.1).
6. **Commit trailer:** as in Task 3, the session reminder's lines
   ("Claude Opus 5.5"), not RULES.md's ("Claude Fable 5.2").

## What needs a real DOS run

- The speaker, on the hardware build: the four tunes are heard, at the
  right pitch, short and not unpleasant; the same speed as a 386, a 486
  and a Pentium; P stops a tune and resumes it; M silences at once.
- Nothing left sounding: end a run during the hit tone and press Esc
  twice quickly; press Ctrl+C during a tune; both must leave DOS silent
  with the text screen and keyboard back. (A crash cannot easily be
  caused on purpose; the chaining is tested on Linux with `raise`.)
- Through SDL3: silent, and nothing else changed.
- The save file: `STARLANE.SAV` appears beside STARLANE.EXE, with CR LF;
  the best shows on the title next time; deleting or editing the file
  gives 0. On DOSDev's E: drive, whether that folder is writable (if
  not, the best is not kept between runs, without an error): Task 5's
  package should check this.
- What DJGPP's argv[0] looks like when started as `STARLANE` from E:
  (`save_path` takes `\`, `/` and `:` alike).

## Concerns

- **A disk write inside a frame.** A new best is stored the moment the
  run ends, inside the step loop. On a hard disk that is a few
  milliseconds; on a floppy it could stall a frame for a second (the
  5-step cap keeps the world from jumping). The game-over screen is
  still then, so it should not matter, but it is a stall.
- **The worst case of the save** (see above) can lose a best, though the
  new one survives in STARLANE.TMP. Reading STARLANE.TMP when the save
  is missing would close that gap; I left it as an exercise to keep the
  lesson short.
- **The note at row 176** can cover the craft when it is at the bottom
  of the lane, for that second.
- **SIGINT on DOS**: DJGPP raises it from its own keyboard handling,
  which the layer chains to; I could not run it. `t_sound` checks the
  chaining with `raise`.
- `t_draw.c` is still 321 lines (from Task 3).
