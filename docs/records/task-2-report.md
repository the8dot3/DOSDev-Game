# Task 2 report: the rules

## What was built

| File | What it is |
| --- | --- |
| `WORLD.H` | The world in numbers (named constants with units and reasons), `Input`, `Craft`, `Object`, the event bits, and the interface |
| `WORLD.C` | The rules: the level table, easing, the lane's limits, the queue of objects, collision by crossing, the fair generator, the score. No GFX.H, no drawing, no malloc |
| `MAIN.C` | The stars now come at `world_speed()` during a run; the comment on the arrows is brought up to date. The keys were already passed as an `Input`, and game over already shows `world_score()` |
| `tests/world.h` | What the two rule tests share: includes `WORLD.C`, and small helpers (`empty`, `put`, `crossed`, `hold`) |
| `tests/t_world.c` | Replays, the still craft and the dodge, cells, tunnelling, the craft's movement |
| `tests/t_rules.c` | Levels, score, fairness over 1000 seeds, the array's bound |
| `tests/t_main.c` | One more run of the whole loop: left alone, it ends by a hit |
| `tests/run.sh`, `README.md` | The two new tests; status, keys and testing brought up to date |

### The world in numbers

The viewer is at the origin and looks along +z; x is right, y is up. All
in world units, kept as `Fixed`. At 128 pixels per unit of x / z (the
stars' scale), one unit at the craft's depth is 2 pixels.

| Name | Value | Why |
| --- | --- | --- |
| `FAR_Z` | 1024 | Objects appear at 1/16 of their size at the craft (a large rock is 3 pixels); the stars start there too |
| `CRAFT_Z` | 64 | The craft is large (2 pixels a unit) and the whole lane still fits on screen at its depth |
| `NEAR_Z` | 16 | Objects are removed nearer than this, after flying past the craft |
| `LANE_X`, `LANE_Y` | 64, 40 | Limits of every middle: 256 by 160 pixels at the craft's depth, so the craft stays all on screen |
| `START_Y` | -24 | The craft starts low in the middle, as the design says |
| `CRAFT_W` x `CRAFT_H` | 16 x 8 | 32 by 16 pixels |
| `SMALL_W`, `MEDIUM_W`, `LARGE_W` | 8, 16, 24 | Rocks are square: 1/2, 1 and 1.5 craft widths |
| `CELL_W` | 8 | Small, so collecting one takes aim |
| `CRAFT_SPEED`, `CRAFT_ACCEL` | 2, 0.5 a step | Across the lane in under a second; full speed in 4 steps |
| `GAP_MARGIN`, `CORRIDOR_DRIFT` | 4, 8 | The fairness rule (below) |
| `MAX_OBJECTS` | 96 | 88 is the most ever in use |

The levels (one every 600 steps survived, 8.4 s; the last one after 4200
steps, 59 s):

| Level | From step | Speed (units a step) | Row every (steps) | Objects a row |
| --- | --- | --- | --- | --- |
| 0 | 0 | 4 | 40 | 2 |
| 1 | 600 | 5 | 34 | 2 |
| 2 | 1200 | 6 | 28 | 2 |
| 3 | 1800 | 7 | 24 | 3 |
| 4 | 2400 | 8 | 20 | 3 |
| 5 | 3000 | 9 | 17 | 3 |
| 6 | 3600 | 10 | 14 | 4 |
| 7 | 4200 | 11 | 12 | 4 |

### The rules, and the choices I made

- **Easing.** The craft's speed moves towards what the keys ask for
  (+2, -2 or 0 units a step) by 0.5 a step and no further. Held: 0.5,
  1, 1.5, 2. Let go: 1.5, 1, 0.5, 0, so it glides 3 units. Opposite
  keys ask for 0, so they cancel the way letting go does. At a lane
  limit the position is clamped and the speed set to 0, so the craft
  moves away at once when the other arrow is pressed.
- **The queue.** A plain array, nearest first. New rows join at the
  back; each step the array is rewritten in place, and objects past
  `NEAR_Z` and collected cells are not copied. Everything moves at the
  same speed and starts at `FAR_Z`, so the order holds with no sorting.
  `world_object(0)` is the farthest, so Task 3 paints from 0 upwards
  and nearer things cover farther ones.
- **Collision.** An object is tested in the one step in which it
  crosses the craft's depth (at or beyond `CRAFT_Z` before the step,
  nearer after). The test compares the two rectangles in world units on
  the craft's plane, with strict `<`, so edges that touch do not count.
  Every object crosses exactly once, so the speed does not matter. A
  rock sets `over` and `EVENT_HIT`; a cell adds 50, sets `EVENT_CELL`,
  and is removed.
- **Fairness: the corridor.** Rocks always leave a column of the lane
  free from top to bottom, 24 units wide (the craft's 16 plus 4 on each
  side). Each row moves its middle by a random -8 to +8 units, kept
  inside the lane. Rows start at least 132 units apart (the smallest
  speed x interval in the table) and keep that distance, since all move
  together. Nothing moves faster than 11 a step, so rows reach the
  craft at least 12 steps apart. In 8 steps the craft can move 8 units
  and stop. So a player who is in the corridor when one row passes can
  be in it when the next one does. A rock's middle is picked from the
  whole units on either side of the corridor, all equally likely. The
  first corridor is anywhere in the lane; that row takes 240 steps to
  arrive.
- **Score.** Each step survived adds the level's number plus 1 (1 a
  step at first, 8 at the top level). The step with the hit scores
  nothing. Cells add 50. All kept in a `long`. After a hit,
  `world_step` does nothing.
- **Events.** `world_events()` returns the bits for the last step:
  `EVENT_CELL`, `EVENT_LEVEL` (on the step a new level starts),
  `EVENT_HIT`. They are cleared at the start of each step.
- **Interface.** Task 1's four functions are unchanged. I added
  `world_level`, `world_speed`, `world_events`, `world_craft`
  (`Craft`: x and y only), `world_count` and `world_object(i)`
  (`Object`: kind, x, y, z, size).

## Tests and results

`make test`: **99 passed, 0 failed** (64 from Task 1, plus 35 new), in
about 13 s. `t_rules` takes about 12 s of that.

- **Replays:** seed 7 with scripted keys, twice, for 3000 steps gives
  the same score, craft and objects, byte for byte. Seed 8 differs.
- **Still craft:** with seed 1, a craft that never moves is hit at step
  **402** (no point for that step, `EVENT_HIT` set, nothing changes
  after). Holding right for 12 steps from step 380 gets past step 402
  and lives 100 steps more.
- **Cells:** a cell in the craft's path adds exactly 50, on the 4th
  step as planned, and is removed. Cells just touching beside and above
  add nothing. A large rock just touching does not end the run.
- **No tunnelling:** at the top speed (11 units a step), a rock is hit
  in one step from every one of the 2816 starting depths between the
  craft's depth and 11 units beyond. From 1/256 unit beyond, it jumps
  almost 11 units past in that step and is still hit. A rock starting
  11 units and 1/256 beyond is hit on the second step. A rock already
  past is not tested.
- **The craft:** the exact easing positions; opposite keys cancel, both
  from still and when moving; each arrow held for 2000 steps stays
  inside the lane on every step and ends at the edge; the opposite
  arrow then moves it away by 0.5 at once, at all four edges.
- **Levels and score:** over 6000 steps, the level, the speed, the
  score and `EVENT_LEVEL` all match the table, which the test writes out
  again itself. The total is 31200. On a live run, the gap between rows
  and the objects per row match the table.
- **Fairness:** 1000 seeds x 20000 steps (the full number asked),
  5,083,664 rocks. No rock overlaps the corridor. The corridor never
  moves more than 8 between rows. Rows are at least 132 units apart.
  The craft really moves 8 units and stops in 8 steps. Separately, a
  search that never looks at the corridor finds a way through every
  run. It tracks every x position (every half unit) a simpler craft
  could be at: one that moves at most half a unit a step and treats
  every rock as the lane's full height. The runs keep going through
  hits (the test resets `over`), so they reach the top level.
- **The array:** forced to the worst case no level has (speed 4, a row
  every 12 steps, 4 a row) for 3000 steps, it peaks at exactly **88**
  live objects. That matches the bound worked out in the comment: 252
  steps of life / 12 + 1 = 22 rows x 4. 88 is under 96. The far-to-near
  order of `world_object` holds on every step.
- **The loop:** a run left alone (seed 32, the clock at Enter) ends by a
  rock at step 1134 with 1666 points. Two Escs then reach the title and
  leave. Task 1's checks still pass unchanged: no object reaches the
  craft before step 241, so the 114- and 91-step runs score as before.

Test first: the tests were written against the interface and run first
against a skeleton `WORLD.C` that had all the variables but whose step
only counted. 21 checks failed (movement, collision, cells, levels, the
array) and the rest passed vacuously or already held. Then the rules
went in. I also broke the code on purpose, 18 ways, and each broken
version failed at least one check:

- collision by "near the depth" instead of crossing (8 failures);
- rocks ignoring the corridor;
- a corridor 8 narrower (the independent search caught it too);
- a drift of 40;
- no lane limit;
- no easing;
- a cell worth 49;
- a cell not removed;
- a flat score;
- a hit step scoring;
- no stop at the right or the left edge;
- objects never removed;
- a level at 700;
- a top interval of 13;
- up and down swapped;
- touching counting as a hit;
- `world_object` near first.

One broken version, no stop at the right edge, passed at first: the
check only tried the left edge. It now tries all four edges.

Cross builds with DJGPP 12.2.0 and `-Werror`: `make` gives STARLANE.EXE
(MZ, 252184 bytes) and `make GFX=sdl3` gives 1885818 bytes. The C99
`-pedantic` pass over the game files is clean.

## Where I differed from the design or the brief, and why

1. **Rows, not single objects.** Each spawn makes a row of 2 to 4
   objects at the same depth. My first tuning (1 to 3 a row, the
   corridor starting round the craft) let a craft that never moves live
   1285 steps (18 s) on average over 500 seeds. With 2 to 4 a row and
   the corridor starting anywhere, the average is 650 steps (9 s), with
   a range of 242 to 2479, and 309 of 500 seeds hit before the first
   level-up. That is why `MAX_OBJECTS` is 96.
2. **The design says "rectangles on the screen plane".** I compare them
   in world units on the craft's plane instead. At one depth that is
   the same test, scaled, and it needs no projection in the rules.
3. **A hit step still moves everything and may bring a row.** Only its
   point is withheld. This keeps the step simple, and the steps after
   do nothing.
4. **Commit trailer.** I used the lines from docs/records/RULES.md
   ("Claude Fable 5.2"), as Task 1 did. The session reminder names
   another model, but says the user's own instructions take precedence.

## What needs a real DOS run

- Nothing new can be seen yet: the objects are drawn in Task 3. What
  can be checked now is that the stars come faster at each level: about
  every 8.4 s, up to 11 units a step after a minute. The score should
  climb at about 71 a second at first and 143 after 8.4 s. With no
  keys, a run should end by itself, usually in under 10 s (the longest
  of 500 seeds took 35 s), and the game over screen should show its
  score.
- How the easing feels on the keyboard, once the craft is drawn.

## Concerns

- **Events and many steps a frame.** `world_events()` is cleared at the
  start of each step, and MAIN.C runs up to 5 steps a frame. Task 4
  must read it after every step, inside the step loop, not once a frame.
- **The corridor is unseen.** A player cannot see it. It makes sure a
  way exists, not that it is easy to find. A still craft inside it can
  be safe for a while (the 2479-step seed). The density numbers are
  first guesses for the real run to tune.
- **Hit steps fall on a grid.** Rows reach the craft only at set steps
  (40 apart at first), so different seeds often give the same hit step
  (seeds 0 and 1 both give 402). This is expected, not a fault of the
  generator.
- **Objects vanish at `NEAR_Z`.** One that passes near the middle of
  the screen is drawn 4 times its craft-depth size at z = 16, then is
  gone. Task 3 may want to clip it or fade it, or I can lower `NEAR_Z`.
  A smaller `NEAR_Z` raises the array's bound: (FAR_Z - NEAR_Z) / 4 /
  12 + 1 rows of 4.
- **Large rocks at the lane's top and bottom** are partly off the
  screen at the craft's depth (y 40 + 12 is 104 pixels from the
  middle). Drawing must clip, which Task 3 plans anyway.
- **Test time.** The fairness test is 12 of the suite's 13 s. Lowering
  `FAIR_STEPS` in `tests/t_rules.c` to 6000 would still cover every
  level and cut it to about 4 s.
