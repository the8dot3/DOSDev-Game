# Task 5 report: the fix wave, the package, the manual and the tour

Commits: 2d44ef3 (part A, the fix wave), a2f17ce (part B, the manual,
the package, the release files), fefdfda (part C, TOUR.md), and the
commit holding this report and `dist/`. Not pushed.

## Results

- `make test`: **275 passed, 0 failed** (223 at the start), then
  `tests/package.sh`: **28 passed, 0 failed**. About 24 s in all.
- Cross builds, DJGPP 12.2.0: `make` gives STARLANE.EXE (MZ, 344821
  bytes), `make GFX=sdl3` 2004464 bytes; no warnings in either (and the
  hardware build also with `-Wall -Wextra -Werror`). The C99
  `-pedantic` pass over the game's files is clean.
- `make package`: `starlane-0.1.ddev`, 205405 bytes, 55 files unpacked;
  two builds, and a build after `make clean`, gave the same bytes (SHA-256
  8f163fc1...93ae8). DOSDev's own command line, with HOME and DOSDEV_HOME
  in a scratch folder: `inspect` reads it (module starlane, version 0.1,
  *DOS programs*, "a DOSBox-X program in the DOS Toolkit, DOS tools on
  E:, docs", checksums yes); `check` on the unpacked folder says "ok,
  nothing to fix"; and `add` into that scratch DOSDev added it, after
  which `list` shows it under Games.

New test files: `t_fair.c` (a player steering the real craft),
`t_stars.c` (where stars land), `t_scale.c` (scaled pictures pixel by
pixel), `package.sh`. To see that the new tests can fail, I broke the code
on purpose, each time restored from a copy: no `dy` made positive (8
checks fail), craft and objects moved in the other order (2), cells
scored in a hit step (1), full-size hit boxes (4), no "just started" mark
in SOUND.C (7), the timer command byte changed (1), port 61h written
without reading it (1), SIG_IGN turned into the default (1), no atexit
(1), no SIGILL handler (1), the temporary file removed after the old one
(t_save stopped), no recovery from a lone STARLANE.TMP (1), and the
scaling step with 16 bits or rounded down (the new t_scale checks failed
against the old code before the fix). One mutant passed: dropping the
`buf[n] = 0` before `strspn` in SAVE.C (item 34). No test can catch it,
because a file that reaches that line always has a line end after the
score's digits, which stops `strspn` first; the line is kept as a
guard and the comment says so.

## Part A: the findings

### Review of tasks 1 to 3 and the DOS run (1 to 27)

1. **Fixed.** `t_rng.c`: 20000 draws of `rng_range(-1000000000,
   INT_MAX)` (a count of 3147483648); the answers below 147483648 must
   be 34.5% to 38.5%: fair is 36.5%, without the rejection loop 53%. (The
   review's 0.43 and 0.6 do not match my sums; the test uses mine, and
   either way the gap is large.) And `rng_range(INT_MIN, INT_MAX)` is
   checked to be `INT_MIN + rng_next()` from the same seed.
2. **Fixed.** MAIN.C, WORLD.H and DESIGN.md "Time" now say 14 ms is a
   choice: whole milliseconds keep the bank to one subtraction; an exact
   1/70 s step was possible; 71.4 steps a second.
3. **Fixed** (it was already 1280 since task 3): FIXED.H now says 1280
   across, 800 up or down, 1024 deep.
4. **Fixed.** RNG.H: 1 to 4294967295, never 0; hi below lo gives lo; a
   state of your own must not be 0. RNG.C's sentence rewritten.
5. **Fixed.** The code is now STARS.C's `star_place`: one comment says
   why cutting towards zero is harmless for stars.
6. **Already true** in STARS.C ("leaving a pixel's room on the right and
   below"); `t_stars.c` now tests it (a 2x2 star in the last column is
   not drawn, nothing wraps).
7. **Fixed.** The title and game-over checks now count far stars (dimmed
   star colours, which no text uses), not any lit pixel; `t_stars.c`
   checks a star's exact pixel, a near star's 2x2, and 3000 steps of
   stars on a screen with a border, untouched; `bank == 4` after 200 ms;
   `fix_div(-FIX_ONE, fix_from_int(3)) == -85`; "seeds 1 and 2 differ"
   replaced by "the first numbers of seeds 1 to 1000 are in the top half
   400 to 600 times" (unmixed, all are under 2^28).
8. **Fixed.** The package leaves out dotfiles, docs/records, LIBS and
   dist, and every name in it is 8.3 but the two DOSDev itself names
   (`module.ini`, `package.sha256`); CHANGELOG.md ships as CHANGES.md.
   README.md is rewritten for the release.
9. **Fixed.** WORLD.C's comment is now the real argument: where the
   craft is safe (within CORRIDOR_SAFE, 7, of the corridor's middle,
   worked out from the hit boxes), the worst start, and the speed-by-step
   list -1.5 -1 -0.5 0 0.5 1 1.5 2 2 2 2: 8 units in 11 steps, the 12th
   spare.
10. **Fixed, (b) differently.** (a) `t_rules.c` puts the real craft at
    the window's edge, -7, at full speed the wrong way, holds the other
    arrow 12 steps: outside the next window after 10, inside after 11
    and 12, both ways. It also checks the window itself: safe up to 7
    units from the corridor's middle (8 and 9 for medium and large
    rocks) and hit 1/256 further. (b) The bot first written as asked,
    choosing gaps from the rows alone, was hit in 4 to 21 runs of 1000
    however I tuned it. Each time it had drifted into another gap, far
    from the corridor, which a later row closed. That is not a wall, and
    the promise was never "any place is safe", so I did not force it.
    `t_fair.c` is instead a player that remembers each row's corridor as
    it is made and steers the real craft with real Input only, through
    300 runs of 6000 steps (every level): never hit, at most 2 units from
    the corridor's middle as a row passes. Its comment, the manual and
    the tour say plainly what this shows and what it does not.
11. **Fixed.** WORLD.H says 32 in play; the fairness loop asserts at
    most 32 (and at least 28: measured 32); the forced 88 test is
    labelled "(no level has it)"; the guard in `row_new` is tested with
    one place left, under the sanitizer.
12. **Fixed.** Objects below the craft, a large rock whose picture
    overlaps but whose hit box does not, and every kind on every side
    just touching (safe) and 1/256 nearer (hit, or collected).
13. **Fixed.** Cells are counted in the loop and scored after it, only
    if no rock hit; tested.
14. **Fixed.** A rock that touches only the craft's new place hits, one
    that touched only its old place does not.
15. **Fixed.** Every level's speed, every start depth within one step:
    15360 cases.
16. **Fixed.** `CELL_SCORE` and `CELL_ODDS` in WORLD.H.
17. **Fixed.** WORLD.H: a long is 32 bits in DJGPP; at most about 700
    points a second, so about 35 days of one run (I worked it out: 8 a
    step at 71.4 steps a second plus the cells; the review's 40 days
    leaves the cells out).
18. **Fixed.** `ease` as if/else with a table of speed and place for 4
    steps held and 3 let go; a worked example in `row_new`; the levels
    comment says why the gap across a level change only grows (140/11 =
    12.7 steps, and 132/11 = 12 within the last level); the score rule
    reworded.
19. **Fixed.** Hit boxes: a rock's middle three quarters (6, 12, 18
    units), the craft 12 by 6 of its 16 by 8, a cell its whole picture.
    `hit_size()` in WORLD.C; `CRAFT_HIT_W`, `CRAFT_HIT_H` in WORLD.H. The
    generator is unchanged (pictures stay out of the corridor), so the
    window grew from 4 to 7 units and the proof got easier, as expected.
    **The recorded numbers did not move:** seed 1's still craft is still
    hit at step 402 and dodges as before, seed 32's run still ends at step
    1134 with 1666 points, and t_events' cell, level and hit are still at
    steps 242, 601 and 998. Those rocks were near the craft's middle.
    The numbers that did change are the touching distances in the tests
    (10 and 7 for a cell beside and above, 15 for a large rock).
20. **Not mine to do:** it needs the real DOS run (below).
21. **Fixed, and the code changed.** `t_scale.c` compares every pixel
    with `rows[(2j+1)h/(2 b.h)][(2i+1)w/(2 b.w)]`: the large rock at 20
    sizes from 1 to 199, a 5 by 3 picture with every pixel unique
    stretched unevenly, the craft and the cell at every width to 192,
    and boxes to 3072 cut by the screen's edge. The old code failed it:
    with 16 bits and the step rounded down, a screen pixel whose middle
    fell exactly on a border between picture pixels took the first
    (172 of the sizes 1 to 192 for the large rock). The step is now 8.24
    fixed point, rounded up, as is the half step: exact for every box up
    to 2896 pixels (and found exact up to 3072), and the last read can
    never pass the end. The review asked for a comment saying the step
    is rounded down; it is now rounded up, and DRAW.C says why, with the
    bound. Inner loop: 13 instructions for a painted pixel, 11 for a
    see-through one (DJGPP -O2), no more than before.
22. **Fixed where it appears.** No source comment claimed "impossible";
    the tour says "rare" with the reviewer's numbers (at most about
    77,000 sprite pixels a frame, 30,000 or more in 0.09% of 2.88 million
    frames). My own run (600,000 frames, a weaving craft, restarted after
    hits, so mostly early levels): mean 1631, largest 68352, 30,000 or
    more in 0.03%. Task 3's report is a record and is left as written;
    this is its correction. No code change.
23. **Fixed** with 19: SPRITES.C now says what you see is not quite what
    hits, and why games do that.
24. **Fixed.** t_hud.c's two checks are separate (inks; row lengths);
    t_draw.c's count must equal the picture's number of non-'.'
    characters.
25. **Fixed**, all six: the mirror holds to within a pixel for odd
    widths; two divides; the error paragraph rewritten (now about the
    rounded-up step); at most 192 for anything WORLD.C makes, 3072 at
    MIN_Z; lane objects within 64 and 40; "for anything WORLD.C makes".
26. **Fixed:** `& 127` on the index (it is one `and` instruction).
27. **Fixed:** DESIGN.md's file table lists every file.

### Review of task 4 (28 to 36)

28. **Fixed.** The old file is removed only when the first rename failed
    and the old file is there; after that the temporary file is never
    removed. Test hooks `save_rename_fails` and `save_close_fails`.
    Tests: first rename fails, old removed, second works; both fail: -1,
    the old gone, STARLANE.TMP whole; a rename failing with no old file:
    -1 and the temporary removed. Agrees with (c) below.
29. **Fixed in one place:** `sound_play` marks the tune just started and
    the next `sound_step` only clears the mark; MAIN.C's `run_steps` now
    starts an event's tune before `sound_step`, so events and keys
    behave the same. Tested: the one-step tick sounds through the
    frame's first step and stops after the next. (The test records'
    steps shifted by one: t_sound's and t_events' expectations were
    updated, with comments.)
30. **Fixed.** `spk_out(port, value)` and `spk_in(port)`, real on DOS,
    nothing through SDL3, recording in the test build (with a fake port
    61h); the real sequence is compiled in every build. Tests: 43h gets
    B6h, 42h 98h then 0Ah, 61h old | 3 with 0xAC's other bits kept;
    silence clears bits 0 and 1 and keeps the rest.
31. **Fixed.** A SIG_IGN handler stays ignored; tested.
32. **Fixed.** The child writes every port write into a pipe
    (`spk_trace_fd`); the parent checks that the last write to 61h
    cleared bits 0 and 1 after one had set them. Removing SIGILL from
    the handled signals now fails it.
33. **Fixed:** 10 digits on DOS, 19 on 64-bit Linux.
34. **Fixed:** `save_path` with a buffer smaller than the name gives an
    empty name and writes nothing past it (tested); `buf[n] = 0` before
    `strspn` (see above: no test can fail without it).
35. **Fixed:** the cone pushed out and falling back; 14.31818 MHz / 12.
36. **Fixed:** a folder with a dot (`C:\GAMES.V2\`, and a real `a.b/`
    folder for the temporary file); a file of exactly 64 bytes; an
    fclose failure; atexit (a child that calls `exit` while a note sounds
    ends silent).

### From task 4's report

- (a) **Fixed.** `run_over` only marks the best (`store_due`);
  `keep_best` writes it once, after the frame's steps. Tested in
  t_events: after `run_steps` ends a run with a new best, no file yet;
  after `keep_best`, the file holds the score.
- (b) **Fixed.** The note is at row 188, below the craft's lowest place
  (rows 172 to 187) and above the speed bar, moved to rows 197 to 199.
  Tested: with the craft held at the bottom of the lane, every pixel the
  note changes is below row 187 and above the bar.
- (c) **Fixed.** `save_load`: when STARLANE.SAV is missing and a whole
  STARLANE.TMP is there, its score, and the rename is finished. Tested:
  recovered and renamed; a damaged lone STARLANE.TMP gives 0 and is left;
  with both files the .SAV wins.

## Part B

- `STARLANE.TXT`: CR LF, plain ASCII, at most 78 columns (checked by
  package.sh): what it is, starting it, the keys, scoring and levels,
  sound, the two back ends and why SDL3 is silent, where the best is
  kept (and STARLANE.TMP), what 0.1 does not have, the licence.
- `README.md`: what it is, two sentences instead of a screenshot,
  building (make, make GFX=sdl3 with LIBS/SDL3 from any DOSDev graphics
  project, make test, make package; and that `make clean` is needed when
  switching `GFX` on the command line, which make cannot see), as a
  DOSDev project, the package, the files as lessons in reading order,
  the licence.
- `project.ini` (template gfx-blank, make, STARLANE.EXE, edit MAIN.C):
  cloning into `~/DOSDev/projects/STARLANE` makes it a project F2 builds.
  The folder must have a DOS-sized name; README says so.
- `CHANGELOG.md` (one entry, 0.1), `TESTING.md` (21 steps in five parts
  and what to send back).
- `make package` and `tests/package.sh`, after dosdev-shell's: a module
  `starlane` with `drive-e/BIN/STARLANE.EXE` (stripped), `docs/STARLANE`
  (manual, licence), `docs/sources/STARLANE` (the source, tests, project
  files, TOUR.md), and a `[dosbox]` section (profile `starlane`, template
  `profile.in`, group Games) whose autoexec puts E:\BIN on the PATH and
  runs STARLANE from E:\BIN, exactly as PACKAGES.md section 5 and
  DOSDev's own Add software write one; `dosdev check` passes it and a
  scratch `dosdev list` shows it under Games. The template is named
  `profile.in` rather than the default `profile.conf.in` to keep every
  name 8.3. No CWSDPMI. `make test` runs package.sh when the package is
  there; package.sh checks member order, sorted names, owner, modes,
  one time, gzip -n, no path leaving the folder, no links, 8.3 names, no
  dotfiles or records, the checksums and their list, module.ini and
  profile.in word for word, the EXE (MZ, the hardware build), the manual
  and licence, every source file against the repository, the count of
  files, CR LF kept, and the version in every document.
- `dist/`: `starlane-0.1.ddev`, `SHA256SUMS`, `ABOUT.md` (built from
  fefdfda). dist is in its own commit with this report, after part C, so
  that the package holds TOUR.md.

## Part C

`TOUR.md`, 830 lines: twelve sections, one lesson per file in reading
order (FIXED.H, RNG.C, MAIN.C with the timeline at 70, 35 and 20 frames
a second, WORLD.C with the level table, the easing table, the corridor,
the fairness argument with its speed-by-step list, collision at the
crossing and the sorted queue, PALETTE.C and SPRITES.C with hit boxes,
DRAW.C with the 8.24 step and the measured costs, STARS.C, FONT.C and
HUD.C briefly, SOUND.C, SAVE.C), each with exercises (all six the brief
named, and more), then the tests, what the reviews found (the four the
brief named and five smaller ones), and a glossary. Line numbers are of
a2f17ce (the source is the same at fefdfda and after); every one of its
79 file:line references was printed and checked against its line, and
the function names against the source, after the last edit.

## What needs a real DOS run

- Everything from task 4's list still stands: the tunes heard at the
  right pitch, not left sounding after Esc, Ctrl+C or a crash; the save
  file and its CR LF; what argv[0] looks like when started as STARLANE
  from E:\BIN.
- Item 20: frame times with a large rock passing close, as a 486 and as
  a 386 (TESTING.md steps 19 and 20). The sprite loop is no slower than
  before (13 instructions a painted pixel).
- The new hit boxes: do near misses now feel like misses, and does any
  hit look unfair?
- The tick on Enter: now one full step long (14 ms): audible?
- The note at row 188 and the bar moved down to rows 197 to 199: both
  readable at the screen's bottom edge on a real monitor.
- The package in a real DOSDev 0.17 or later: Modules > Add a package,
  STARLANE in the Workbench, Starlane under Games in the DOS Toolkit,
  and STARLANE.SAV landing in `~/DOSDev/overlay/E/BIN`.

## Concerns

- Three files are over the 300 lines aimed at: WORLD.C 323 (the
  fairness argument and the worked example), SOUND.C 341 (the port
  functions for three builds), tests/t_draw.c 324.
- The corridor-following player is a weaker test than a player who sees
  only rocks; the stronger promise is not true (item 10). The game is
  fair in the sense the code and the manual state, no more.
- While measuring frame costs I once ran a build command in the
  project folder by mistake and overwrote GFX.C with the test build's
  copy for a few minutes; I restored it from git at once, and the
  layer's SHA-256 check in `make test` passes. A background mutation run
  was going on at the time; its two results from those minutes were
  run again afterwards.
- Commit trailers use the session's lines ("Claude Opus 5.5"), as tasks
  3 and 4 did, not RULES.md's.

## Final fix pass

The whole-project review at bde8b20 (docs/records/final-review.md): five
Important, five Minor and five readability items, all fixed. Commits,
after 5b8a3b3 (the review): 35373b5 (Important and Minor), five
readability commits, one per item (59a62a8, a1909a4, ba58019, 62f1e63,
2eb2f59), 460ce0b (the tour and TESTING.md for the final code), and the
commit that rebuilds dist/ and adds this section. None amended, none
pushed.

Results: `make test` **283 passed, 0 failed**; `make package` then
package.sh **29 passed, 0 failed**. Cross builds clean: hardware
347902 bytes, SDL3 2007669 bytes. `starlane-0.1.ddev` is 213436 bytes,
58 files unpacked (SHA-256 03bbe784...ecccab). DOSDev's `inspect`,
`check` ("nothing to fix") and, in a scratch home, `add` all accept it.

1. **Fixed.** A new state, CRASH: after a hit the scene stays still with
   the craft flashing (4 beats shown, 4 hidden) for `CRASH_STEPS`, 52
   steps, as long as the hit tune; Enter does nothing, and Esc goes
   straight to game over; Esc during a run still goes straight there.
   Tests first: t_events checks 51 steps of CRASH after the hit step,
   OVER on the 52nd, CRASH_STEPS equal to the tune's length, and the
   keys; t_main finds GAME OVER in the 1666-point run and checks that 30
   frames before it the speed bar shows and GAME OVER does not, and that
   the craft is drawn in some crash frames and not in others. The stars
   stop during the crash.
2. **Fixed.** The changelog is CHANGES.md everywhere (git mv), so the
   shipped source reads its own version. package.sh now copies the
   packaged source, runs `make test` in the copy, and, with the cross
   compiler, `make package` there, which must give the same package byte
   for byte: it does. (An environment variable stops the copy's
   package.sh doing the same again.)
3. **Fixed.** `make test` runs only tests/run.sh; package.sh runs from
   `make package`. The tour says so.
4. **Fixed.** t_fair.c plays every run twice: down the middle, and 5
   units out (right in one run, left in the next, the other side where
   the lane ends). The second pass is never hit, and stays 3 to 7 units
   from the middle. With hit boxes as large as the pictures I confirmed
   by a temporary build that the second pass is hit (and the first is
   not, as the review said). The header says what each pass proves.
5. **Fixed.** TOUR.md section 0, "The C you will meet": an example from
   the code, with its line, for #include and header guards, #if builds,
   struct, typedef, enum, pointers (`*bank`, `const Input *in`), static
   at file level and in a function, static inline, casts and the
   exact-width types, switch, and the bit operators; the glossary has
   those terms (and crash, shade, level). Hit boxes are now explained in
   lesson 4, before the fairness argument; lesson 5 points to it.
6. **Fixed.** DRAW.C: pictures must be under 86 pixels (u reaches 1.5 w
   2^24), not 128; what holds past the proof's 2896 is said. t_scale.c
   now draws strips 8, 10, 16, 32 and 48 pixels long at every length
   from 1 to 4324, across and down, and every pixel is exact (the first
   failing length is 4325, for 32). Making t_scale's reference loop skip
   off-screen pixels took the whole file from 8 s to under 1 s.
7. **Fixed.** Lesson 2: the bias is about 1 in 4.3 million, a second
   draw once in 14.5 million. Lesson 8: 25 notes by quarter-tones.
8. **Fixed.** t_rules.c measures the steps between rows reaching the
   craft, at every level, and checks they are at least 12 (measured: 12,
   rows at least 132 units apart). A table with a faster top speed and
   too short an interval now fails it.
9. **Fixed.** STARLANE.TXT: the Sound paragraph reflowed; the best score
   at ~/DOSDev/overlay/E/BIN/STARLANE.SAV, kept when the package is
   removed and found again when it is added; a whole STARLANE.TMP beside
   a missing save is used. Also the crash, and the real DOS frame times.
10. **Fixed:** DESIGN.md's sentence, the Makefile's comment, README's
    "energy cells", SOUND.C's long line, "except in a run".
11. **Fixed.** SPEAKER_NONE, SPEAKER_PORTS, SPEAKER_RECORDED, chosen
    once; the recorder is tests/SPKHOST.C with tests/SPKHOST.H (SOUND.C
    includes it in the test build; the C99 check now has -I tests); the
    tunes moved to TUNES.C, a file of data with a short lesson of its
    own. SOUND.C is 290 lines.
12. **Fixed.** LEVELS is SHADES and depth_dim's level a shade, in the
    code, comments, tests and tour.
13. **Fixed.** world_object is world_farthest; WORLD.H says the order
    once.
14. **Fixed.** row_new is corridor_move, rock_x (with the worked example
    above it) and a short row_new; the random numbers are drawn in the
    same order, so seed 1 is still hit at step 402 and every replay is
    unchanged. WORLD.C is 306 lines (about 300).
15. **Fixed.** One `static int paused` in MAIN.C and `set_paused`, which
    also tells SOUND.C; on_key takes no pointer. HUD.C's `best_draw`
    draws the label and number once, with LABEL_W named. The only
    difference: Esc while paused now calls `sound_pause(0)` before the
    hit tune replaces the note, which sounds nothing that lasts.

The readability commits changed no test but names and the one call that
lost its pointer argument, and the count stayed at 283 through all five.

The tour's line numbers are now those of 2eb2f59, the last commit that
changed the source; every reference was printed against its line after
the last edit. The tour, the manual and TESTING.md quote the real DOS
results the controller gave: 14 ms a frame as a 486, 28 ms as a 386, the
same score at the same moment; the save written with CR LF and read
back; the package added to DOSDev 0.17, listed under Games, and STARLANE
starting from the Workbench.

Still for a real run: how the crash looks and feels, the new hit boxes,
the tick, and the note and the bar at the bottom of the screen.
tests/t_draw.c stays at 324 lines.
