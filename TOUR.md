# A tour of Starlane: the course

Starlane is small enough to read in a few evenings, and it was written to
be read. This tour takes its files one at a time, in the order that makes
each one easy: every lesson says what problem the file solves, how it
solves it, why that way and not another, shows the code that does it,
works the mathematics through with real numbers, and ends with exercises
that change the game.

It is written for someone new to programming who has looked at the six
graphics examples that come with DOSDev: above all the wireframe cube,
whose perspective Starlane uses for everything it draws, and the frame
buffer of `GFX.H`, which every picture here is drawn into. DOSDev's
`docs/GFX-TOUR.md` is the tour of that layer; this one starts where it
stops. Section 0 shows the parts of C the code uses, each with an
example from Starlane itself; read it first, or come back to it when a
line puzzles you.

**Line numbers** in this tour (`WORLD.C:158`) are those of commit
2eb2f59, the last commit that changed the program's source for 0.1; the
code is the same in every later commit of 0.1. Open the file beside the
tour and read the lines named.

Contents

0. [The C you will meet](#0-the-c-you-will-meet)
1. [FIXED.H: numbers with fractions, without floats](#1-fixedh-numbers-with-fractions-without-floats)
2. [RNG.C: random numbers you can repeat](#2-rngc-random-numbers-you-can-repeat)
3. [MAIN.C: the loop, the clock and the states](#3-mainc-the-loop-the-clock-and-the-states)
4. [WORLD.C: the rules](#4-worldc-the-rules)
5. [PALETTE.C and SPRITES.C: colours and pictures](#5-palettec-and-spritesc-colours-and-pictures)
6. [DRAW.C: perspective and a picture at any size](#6-drawc-perspective-and-a-picture-at-any-size)
7. [STARS.C, FONT.C and HUD.C, briefly](#7-starsc-fontc-and-hudc-briefly)
8. [SOUND.C: the PC speaker from the ports up](#8-soundc-the-pc-speaker-from-the-ports-up)
9. [SAVE.C: a small file, kept safely](#9-savec-a-small-file-kept-safely)
10. [The tests, and how to add one](#10-the-tests-and-how-to-add-one)
11. [What the reviews found](#11-what-the-reviews-found)
12. [Glossary](#12-glossary)

How the files fit together: `MAIN.C` runs the loop. Each frame it reads
the keys, moves the world (`WORLD.C`, which uses `FIXED.H` and `RNG.C`)
on by fixed steps, starts tunes (`SOUND.C`, playing `TUNES.C`), and draws a frame (`HUD.C`,
which uses `DRAW.C`, `STARS.C`, `SPRITES.C`, `FONT.C` and `PALETTE.C`)
into the layer's frame buffer (`GFX.C`). At the end of a run it keeps
the best score (`SAVE.C`). The rules never draw, and the drawing never
changes the rules: that split is what lets the rules be tested on Linux.


## 0. The C you will meet

Each piece of C below appears all through Starlane. One short example
of each, from the code, with what it means.

**`#include` and header guards.** A `.C` file is compiled on its own; to
use what another file offers, it includes that file's header, which
says what is there. `#include "FIXED.H"` pastes FIXED.H in at that
point. A header can end up included twice (WORLD.H includes FIXED.H,
and so does DRAW.H), so each one is wrapped in a guard (`FIXED.H:39`):

```c
#ifndef FIXED_H          /* the first time, FIXED_H is not defined... */
#define FIXED_H          /* ...so define it, and read the rest */
...
#endif                   /* a second time, everything in between is skipped */
```

**`#if`: one source, several builds.** The compiler can keep or skip
lines before it compiles them. `__DJGPP__` is defined only by the DOS
compiler, `GFX_SDL3` only by the SDL3 build, so SOUND.C picks its
speaker this way (`SOUND.C:77`):

```c
#if defined(GFX_SDL3)
#define SPEAKER_NONE        /* through SDL3: no speaker */
#elif defined(__DJGPP__)
#define SPEAKER_PORTS       /* DOS: the timer's and the speaker's ports */
#else
#define SPEAKER_RECORDED    /* the Linux tests: tests/SPKHOST.C writes it down */
#endif
```

**`struct`: several values as one.** The keys held in one step
(`WORLD.H:99`):

```c
typedef struct {
    int left, right, up, down;
} Input;
```

`in.left` is one of them; `Input in;` makes a variable holding all four.

**`typedef`: a new name for a type.** `typedef int32_t Fixed;`
(`FIXED.H:45`) lets the code say `Fixed x` where it means "a fixed-point
number", although the computer sees a 32-bit integer. The `Input` above
is a `typedef` too: a name for that struct.

**`enum`: names for numbers.** `enum { TITLE, PLAYING, CRASH, OVER,
LEAVE };` (`MAIN.C:71`) makes TITLE 0, PLAYING 1 and so on, so the code
can say `state == OVER` instead of `state == 3`.

**Pointers.** A pointer holds where a variable is, not its value. The
step bank is passed as `unsigned long *bank` (`MAIN.C:86`), so the
function can change the caller's bank: `*bank += ms;` adds to the
variable the pointer points to. `const Input *in` (`WORLD.C:271`) points
to keys the function may read but not change; `in->left` reads one
field through the pointer (it means `(*in).left`).

**`static`, two meanings.** At the top of a file, `static Craft craft;`
(`WORLD.C:51`) makes a variable only that file can see: the world's
state cannot be changed from anywhere but WORLD.C. Inside a function,
`static const char name[] = "STARLANE";` (`HUD.C:150`) is made once, when
the program starts, and kept between calls, instead of being made each
time the function runs.

**`static inline`.** `static inline Fixed fix_from_int(int n)`
(`FIXED.H:55`): a function small enough to live in a header. `static`
keeps each file's copy private, `inline` invites the compiler to put
its body where it is called, so it costs no call.

**Casts and exact-width types.** `int` is 32 bits in DJGPP, but C
promises less, so `<stdint.h>` gives types with a size in their name:
`int32_t` (exactly 32 bits, signed), `int64_t` (64), `uint32_t` (32,
never negative). A cast, a type in brackets, converts a value: in
`(int64_t)a * b` (`FIXED.H:83`) `a` is turned into 64 bits before the
multiply, so the product cannot overflow; `(Fixed)( ... )` turns the
answer back.

**`switch`.** Picks a branch by a value (`MAIN.C:133`):

```c
switch (state) {
case TITLE:
    ...              /* what keys do on the title */
    break;           /* leave the switch; without it, the next case runs too */
case PLAYING:
    ...
}
```

**Bit operators.** A number is a row of bits, and four operators work on
them: `&` (and: 1 where both are 1), `|` (or: 1 where either is), `<<`
and `>>` (shift the bits left or right, which is multiplying or dividing
by 2 for each place). The world's events are bits of one number
(`WORLD.H:119`): EVENT_CELL is 1 (binary 001), EVENT_LEVEL 2 (010),
EVENT_HIT 4 (100). `events |= EVENT_HIT` (`WORLD.C:166`) sets one bit;
`e & EVENT_HIT` (`MAIN.C:189`) is not 0 if that bit is set. A 16-bit
divisor goes to the timer as two bytes (`SOUND.C:280`): `d & 0xff` keeps
the low 8 bits, `d >> 8` brings the high 8 down.


## 1. FIXED.H: numbers with fractions, without floats

**The problem.** The craft moves half a unit a step when it starts; a
rock is 1.5 craft widths; the lane moves 4 units a step. The world needs
fractions. C has `float`, but a float's last bits can differ between
compilers and between a PC's floating-point unit and a library doing the
same sums in software, and a 386 may have no floating-point unit at all.
Starlane's tests replay a run on Linux and expect the same numbers the
game gets on DOS, bit for bit.

**The idea.** Agree on a scale, and keep every number as a whole number
of small parts. Starlane's scale is 256: the real number 1.5 is kept as
the integer 384, 0.25 as 64, -3 as -768. The type is a plain 32-bit
integer (`FIXED.H:45`, `typedef int32_t Fixed;`), so adding, subtracting
and comparing work exactly as they always do. Only four things need the
scale taken into account (`FIXED.H:55` to `FIXED.H:93`):

| Operation | What it does | Example |
| --- | --- | --- |
| `fix_from_int(n)` | n times 256 | 3 is 768 |
| `fix_to_int(f)` | f divided by 256, rounded down | 1023 (3.996) is 3; -1 (-0.004) is -1 |
| `fix_mul(a, b)` | a times b, divided by 256 once | 384 x 576 = 221184; / 256 = 864, so 1.5 x 2.25 = 3.375 |
| `fix_div(a, b)` | a times 256, divided by b | 896 x 256 / 512 = 448, so 3.5 / 2 = 1.75 |

Why each one is so:

- **Multiplying** two Fixed gives the scale twice: 1.5 x 2.25 kept as
  384 x 576 is 221184, which is 3.375 x 256 x 256. One 256 too many, so
  divide by 256 once. The product can need up to 62 bits before that
  divide, so it is worked out in 64 bits:

  ```c
  return (Fixed)((int64_t)a * b / FIX_ONE);          /* FIXED.H:83 */
  ```

- **Dividing** two Fixed cancels the scale: 896 / 512 is 1, and the
  fraction is lost with it. So the dividend is multiplied by 256 first
  (again in 64 bits): 896 x 256 / 512 = 448 = 1.75. C's `/` cuts towards
  zero, so `fix_div(-256, 768)`, which is -1 / 3, is -85 (-0.332), not
  -86: the tests check both 85 and -85.

- **Rounding to a whole number** goes down, towards minus infinity, not
  towards zero as C's `/` does (`FIXED.H:69` to `FIXED.H:74`). Cut
  towards zero, the whole number 0 would collect every value from -0.996
  to 0.996: twice as many as any other number, and on the screen a row
  of pixels that things stick to. Rounded down, every whole number gets
  exactly 256 values.

**Why 256?** A step of 1/256 (0.004 of a unit) is fine enough for smooth
movement, and leaves 23 bits for the whole part: Fixed holds whole
numbers from -8388608 to 8388607, and Starlane's largest numbers (stars
1280 units to the side) are far inside that. Dividing by 256 is a shift,
which the compiler uses where it gives the same answer.

**Exercises.**

1. Change `FIX_ONE` to 1024 (and the two constants under it). Run
   `make test`: which checks fail? For each, is it the code that is
   wrong now, or a test (or a comment) that took 256 for granted?
2. Write `fix_lerp(a, b, t)`, the value a fraction t of the way from a to
   b (t a Fixed from 0 to 1), using only the four operations, and a test
   for it in `tests/t_fixed.c` with three numbers you work out by hand.


## 2. RNG.C: random numbers you can repeat

**The problem.** Every run should be different, but a test must be able
to play one run again, rock for rock.

**The idea.** A computer's "random" numbers are a sum done over and over
on a number called the state: each new state is worked out from the
last and looks unrelated to it. Start from the same state, the seed, and
the same numbers follow. Starlane's generator is George Marsaglia's
xorshift (2003): three shifts and three exclusive-ors on 32 bits
(`RNG.C:28` to `RNG.C:36`):

```c
x ^= x << 13;          /* RNG.C:31 */
x ^= x >> 17;
x ^= x << 5;
```

With the shifts 13, 17 and 5 it passes through every 32-bit number but 0
before it repeats: 4294967295 numbers. 0 is a dead end (every shift of 0
is 0), so the state must never be 0; `rng_next` never returns 0.

**Seeds.** Two problems with using a seed as the state straight away: 0
does not work, and nearby seeds give nearby runs. From seed 1 and seed 2
xorshift's first numbers are 270369 and 540738, one exactly twice the
other. So `rng_seed` (`RNG.C:48`) first mixes the seed with a few
multiplies and shifts (Chris Wellons's "lowbias32") that spread each bit
over all 32. The game seeds each run with the clock (`MAIN.C:138`), and
a test with a number of its own. The starfield has a state of its own
(`STARS.C:34`) so that drawing stars never takes numbers from the
game's stream: a replay stays a replay however many stars there are.

**Fair ranges.** The game wants "a number from lo to hi", say 0 to 999.
The usual way is `lo + x % 1000`, which is slightly unfair: 4294967296
is not a multiple of 1000, so the first 296 answers can each be made one
more way than the rest (4294968 ways instead of 4294967). For a count of
1000 that makes them more likely by about 1 in 4.3 million: invisible.
For a count near 2^32 it is huge. `rng_range_from`
(`RNG.C:78`) throws away the few x that cause it and draws again:

```c
unfair = (0u - count) % count;           /* RNG.C:86: 2^32 % count */
do
    x = rng_next_from(state);
while (x > UINT32_MAX - unfair);         /* RNG.C:89 */
```

`0u - count` wraps round to 4294967296 - count, whose remainder by count
is the same as 4294967296's. For a count of 1000, 296 x of the four billion are
thrown away, so a second draw is needed about once in 14.5 million. The test of this (`tests/t_rng.c`) uses a
count of 3147483648 (-1000000000 to 2147483647): fair, the first
1147483648 answers come up 36% of the time; without the loop, 53%.

**Exercises.**

1. Seed the game with a fixed number in `MAIN.C:138` instead of the
   clock. Play twice without touching a key: the same rocks? Then press
   an arrow in one run: why does the rest of the run stay the same, rock
   for rock, even though the craft moved?
2. Replace xorshift with a different generator (a 32-bit linear
   congruential one: `x = x * 1664525 + 1013904223`). Which tests fail?
   Do the fairness tests in `t_rules.c` still pass, and should they?


## 3. MAIN.C: the loop, the clock and the states

**The problem.** A fast PC goes round a loop more often than a slow one.
If the world moved a set amount each frame, the game would run fast on
one and slow on the other.

**The loop.** `main` (`MAIN.C:204`) goes round once a frame: read the
keys pressed since the last frame and the arrows held now; measure how
long the last frame took; move the world on; draw one frame; show it.

**The time bank.** The time the last frame took goes into a bank. Each
14 ms in the bank buys one world step, and what is left stays for the
next frame (`MAIN.C:86` to `MAIN.C:96`):

```c
*bank += ms;
while (*bank >= WORLD_STEP_MS && steps < MAX_STEPS) {   /* MAIN.C:90 */
    *bank -= WORLD_STEP_MS;
    steps++;
}
*bank %= WORLD_STEP_MS;                                 /* MAIN.C:94 */
```

Every step is the same sum, so the world moves the same on any PC: 71.4
steps a second. The cap of 5 steps a frame is for stalls: after a
200 ms pause (a disk spinning up) the bank holds 14 steps, and running
them all with nothing drawn would look like a freeze, so 5 run and the
rest is dropped (`steps_due(&bank, 200)` gives 5 and leaves 4 ms).

**Why 14 ms?** The VGA shows 70 pictures a second, and the plan was a
step of 1/70 s, 14.29 ms. The clock counts whole milliseconds, and a
step of a whole number of them keeps the bank to one subtraction. An
exact 1/70 s was possible (bank milliseconds times 70, pay 1000 a step);
14 ms was a choice, and it costs 2%.

**A timeline.** Here is what the bank does at three frame rates (`ms`
is the frame's time as the whole-millisecond clock sees it, `steps` the
steps run, `bank` what is left):

```
70 frames a second (a frame every 14.29 ms)
  frame   1  2  3  4  5  6  7  8 ...
  ms     14 14 14 15 14 14 15 14     the clock's whole ms: 14 or 15
  steps   1  1  1  1  1  1  1  1     one step a frame...
  bank    0  0  0  1  1  1  2  2     ...and the extra ms pile up, so about
                                     once a second a frame runs 2 steps
  time  |--s--|--s--|--s--|--s--|--s--|--s--|--s--|   s: one 14 ms step

35 frames a second (28.57 ms)
  ms     28 29 28 29 28 29 29 28
  steps   2  2  2  2  2  2  2  2     two steps a frame, a third now and then
  bank    0  1  1  2  2  3  4  4
  time  |--s--s--|--s--s--|--s--s--|--s--s--|

20 frames a second (50 ms)
  ms     50 50 50 50 50 50 50
  steps   3  4  3  4  3  4  4        3 or 4: 25 steps in 7 frames (350 ms)
  bank    8  2 10  4 12  6  0
  time  |--s--s--s--|--s--s--s--s--|--s--s--s--|
```

At every rate the world gets 71.4 steps a second; only the number of
pictures changes. That is what "plays the same on a 386" means, and it
was seen in a real run: in DOSBox-X as a 486 (fixed 26800 cycles)
Starlane drew a frame every 14 ms, as a 386 (fixed 7800) every 28 ms,
and the two showed the same score at the same moment.

**The states.** The game is on one of three screens, the title, a run
and game over, with a short crash between a hit and game over; an
`enum` names them (`MAIN.C:71`):

```
TITLE    --Enter-->  PLAYING  --a rock-->  CRASH  --52 steps, or Esc-->  OVER
TITLE    --Esc-->    leave     PLAYING  --Esc-->  OVER
OVER     --Enter or Esc-->     TITLE
```

`on_key` (`MAIN.C:131`) decides what a key does in each state; `run_steps`
(`MAIN.C:178`) runs the frame's steps, and moves to CRASH when a step
reports a hit. In the crash the scene stays still, with the craft
flashing, for as long as the hit tune lasts (`CRASH_STEPS`, 52 steps,
`MAIN.C:65`), so the player sees what hit them; Enter waits, and Esc
goes straight to game over. P goes through one function, `set_paused`
(`MAIN.C:123`), which holds the world and tells SOUND.C to hold the tune
too. The world reports what happened in a step as bits
(`world_events`): a cell, a faster lane, a hit. They are read after
every step, not once a frame: with 3 steps in a frame, a cell collected
in the first would otherwise be missed.

**Outside the steps.** When a run ends with a new best, `run_over`
(`MAIN.C:101`) only marks it, and `keep_best` (`MAIN.C:114`) writes the
file after the frame's steps (`MAIN.C:254`). A slow disk then delays one
frame, not the world in the middle of a step.

**Exercises.**

1. Change `MAX_STEPS` to 1 and run the game as a 386 (F7, *Runs as*, in a
   project copy). Why does the game now run slower than the clock? Then
   set it to 50 and press P for ten seconds: why does the world not jump
   ahead when the pause ends (`MAIN.C:248`)?
2. Add another state, READY, between the title and a run: "Get ready"
   for one second, then PLAYING. Draw it with the playing screen and a
   line of words; which functions change?


## 4. WORLD.C: the rules

**The problem.** Everything the game decides: where the craft is, where
the rocks are, what hits, what scores, how fast the lane goes, and that
a way through always exists. And none of it may draw, so that tests can
play it.

**Coordinates.** The viewer is at (0, 0, 0) looking along +z, into the
screen; x is to the right, y is up (`WORLD.H:11` to `WORLD.H:17`). The
craft is always at depth `CRAFT_Z` = 64 and moves only across and up
and down, within `LANE_X` = 64 and `LANE_Y` = 40 units of the middle.
Rocks and cells appear at `FAR_Z` = 1024 and come nearer each step; past
`NEAR_Z` = 16 they are dropped. Everything is in Fixed.

**Easing.** The keys do not set the craft's speed; they set the speed it
moves towards, 2 units a step one way or the other, or 0, by 0.5 a step
(`ease`, `WORLD.C:83`). A key held for 4 steps and then let go
(`WORLD.C:75`):

| step | 1 | 2 | 3 | 4 | 5 | 6 | 7 |
| --- | --- | --- | --- | --- | --- | --- | --- |
| speed | 0.5 | 1 | 1.5 | 2 | 1.5 | 1 | 0.5 |
| place | 0.5 | 1.5 | 3 | 5 | 6.5 | 7.5 | 8 |

Full speed in 4 steps (56 ms), then a glide of 3 units. Small, quick
changes of speed feel smooth; a tap still moves it a little. At the
lane's edge the speed is set to 0 (`move`, `WORLD.C:101`), so the
opposite arrow moves the craft away at once.

**Rows and levels.** Objects come in rows: `row_new` (`WORLD.C:235`)
makes a row every `interval` steps, of `per_row` objects: it moves the
corridor, then places each object. The level
table (`WORLD.C:37` to `WORLD.C:45`) has a new level every 600 steps
(8.4 seconds):

| Level | From step | Speed (units a step) | Row every (steps) | Objects a row | Rows apart (units) |
| --- | --- | --- | --- | --- | --- |
| 0 | 0 | 4 | 40 | 2 | 160 |
| 1 | 600 | 5 | 34 | 2 | 170 |
| 2 | 1200 | 6 | 28 | 2 | 168 |
| 3 | 1800 | 7 | 24 | 3 | 168 |
| 4 | 2400 | 8 | 20 | 3 | 160 |
| 5 | 3000 | 9 | 17 | 3 | 153 |
| 6 | 3600 | 10 | 14 | 4 | 140 |
| 7 | 4200 | 11 | 12 | 4 | 132 |

All objects move at the same speed, so rows keep their distance. Across
a level change the gap can only grow (the wait was set at the slower
level). The smallest gap is 132 units, which at the top speed of 11
takes 12 steps to close: **rows reach the craft at least 12 steps
apart.** That number carries the fairness argument.

**Hit boxes smaller than pictures.** A rock's picture (section 5) is
square, but the rock in it is round: about a third of the square is
sky, most of it in the corners. If the squares collided, a rock could
end a run with a corner that shows only stars. So collision uses
smaller boxes (`WORLD.H:59` to `WORLD.H:66`, `hit_size` at
`WORLD.C:124`): the middle three quarters of a rock (6, 12 and 18 units
for pictures of 8, 16 and 24 units), and 12 by 6 units of the craft's 16
by 8, inside its wing tips. Nearly every game does this: a near miss
that looks like a miss should be one. A cell is collected with its
whole picture: forgiving the other way. The fairness argument below is
worked out with these boxes.

**The free column.** Every row leaves a column of the lane free from
top to bottom: the corridor, 24 units wide (the craft's 16 and 4 on each
side), with no rock's picture in it. Each row moves its middle by a
random -8 to +8 units (`corridor_move`, `WORLD.C:208`). A rock's middle
is picked from the whole units left and right of the corridor (`rock_x`,
`WORLD.C:221`); the comment above it, at `WORLD.C:213`, works one example (corridor at 20, a medium rock: 65
places on the left, 25 on the right, one number from 0 to 89).

**The fairness argument** (`WORLD.C:178` to `WORLD.C:205`). First, where
the craft is safe. A rock w wide has its middle at least 12 + w/2 from
the corridor's middle; its hit box is 3w/4 wide, so the box's edge is at
least 12 + w/8 away (13 units for a small rock). The craft's hit box
reaches 6 units to each side. So with its middle within 13 - 6 = 7
units of the corridor's middle, `CORRIDOR_SAFE`, the craft is safe from
the whole row.

Then, why it can always get from one such window to the next. Say the
craft was in the window as a row passed, and take the worst case: it was
at the window's left edge, going left at full speed, and the next
corridor is 8 units to the right, so the next window's left edge is 8
units away. Hold right. The craft's speed, step by step:

```
step    1     2    3     4    5    6    7    8   9  10  11  | 12
speed  -1.5  -1   -0.5   0   0.5   1   1.5   2   2   2   2  |  2
place  -1.5  -2.5 -3    -3  -2.5 -1.5  0    2   4   6   8  | 10
```

It covers the 8 units in 11 steps; the 12th is one to spare, and after
it the craft is still inside the window (10 units on, 2 into a window 14
wide). Any other start is easier. Rows are at least 12 steps apart, so
a craft in the window as one row passes can always be in the window
when the next one does: **the game never builds a wall.** The first row
can have its corridor anywhere, but it takes 240 steps to come.

What this does not promise: that any place is safe. A player who drifts
into another gap, far from the corridor, can have it closed by a later
row with the corridor too far to reach. The corridor is a promise of a
way, not of an easy one (see section 11).

**Collision at the crossing.** At the top speed an object moves 11 units
a step. A test for "within 1 unit of the craft's depth" would let most
rocks jump past unseen. So an object is tested in the one step in which
it crosses the craft's depth: at or beyond it before, nearer after
(`WORLD.C:158`):

```c
crossing = o.z >= CRAFT_Z && o.z - speed < CRAFT_Z;
```

Every object crosses exactly once, so every one is tested once, at any
speed. The test itself compares the two hit boxes, twice the distance
against the whole widths so nothing is divided (`touches`,
`WORLD.C:135`; `WORLD.C:140`). Just touching is not a hit. The craft
moves before the objects are tested (`world_step`, `WORLD.C:271`), so a
rock that touches only where the craft has just moved to does hit.

**The queue.** The objects are a plain array, nearest first. A new row
joins at the back; each step `objects_step` (`WORLD.C:153`) rewrites
the array in place, copying down the objects that stay and leaving out
those past `NEAR_Z` and the cells collected. Every object starts at the
same depth and moves at the same speed, so one made later is always
farther away: **the array stays sorted with no sorting.** Drawing needs
far to near, so `world_farthest(0)` (`WORLD.C:301`) is the last of the
array, the farthest. In play at most 32 objects are in flight (8 rows of
4 at the top levels); the array has 96 places.

**Score.** Each step survived is worth the level's number plus 1 (1 at
the start, 8 at the top) (`WORLD.C:288`); a cell is worth `CELL_SCORE`,
50, added only if no rock hit in the same step (`WORLD.C:172`). The
score is a `long`, 32 bits in DJGPP: about 35 days of one run.

**Exercises.**

1. A second kind of rock that drifts sideways: add `ROCK_DRIFT` with a
   speed across (`vx` in `Object`), move it in `objects_step`, and draw
   it with the small rock's picture. Does the fairness argument still
   hold? (It does not if a drifting rock can enter the corridor: decide
   how to keep it out, and add a check in `t_rules.c`.)
2. A shield that survives one hit: the first rock that touches removes
   the shield instead of ending the run. Which event bit do you add, and
   what does MAIN.C play for it?
3. A different level table: slower and longer, or 12 levels. Work out
   the least number of steps between two rows reaching the craft (the
   gap between rows divided by the speed). If it is under 11, the
   fairness argument breaks: `t_rules.c` checks that it is at least 12,
   and should tell you.


## 5. PALETTE.C and SPRITES.C: colours and pictures

**Ramps.** In 256-colour mode a pixel is an index into a table of 256
colours, which the program fills (`gfx_palette`). Starlane designs 32
colours and gives each one 8 times, in 8 shades of distance, each shade
an eighth of the way nearer the sky's colour (`PALETTE.C:87`):

```c
rgb[k] = from + (sky - from) * n / SHADES;
```

Colour c in shade n is index c + 32n. So fading a rock with distance is
adding 32n to every index of its picture: one addition a pixel, and no
colour ever runs into another's entries (shade 7 of colour 31 is 255,
the last index). Inside the 32 there are shorter ramps for shading: six
greys for the rocks, five metals for the craft, five fire colours, four
for the cells, three golds.

**Pictures as text.** Each picture in `SPRITES.C` is an array of strings,
one string a row, one character a pixel; a table of 128 entries, its
ink, gives each character a palette index, and `.` is see-through (index
0, the sky, which no picture paints). `['a'] = C_HULL1` is C99's way of
filling one entry of an array by its index. Each picture is drawn at its
size at the craft's depth, so there it is 1:1: the craft is 32 by 16,
the rocks 16, 32 and 48 square, the cell 16.

The pictures are larger than the boxes collision uses: lesson 4 says
why ("Hit boxes").

**Exercises.**

1. Make the craft bank when it moves: draw two more craft pictures,
   tilted left and right, and choose among the three in `HUD.C` by the
   sign of the craft's speed (`world_craft` gives only its place: add
   the speed to `Craft`).
2. Change the sky's colour (`C_SPACE` in `PALETTE.C`) to a deep purple.
   Why do the far rocks turn purple too?


## 6. DRAW.C: perspective and a picture at any size

**Perspective again.** A thing at (x, y, z) is drawn at
`CENTRE_X + x * F / z` across and `CENTRE_Y - y * F / z` down, and a
thing w wide is drawn `w * F / z` pixels wide: the wireframe cube's
`FOV * x / z`, with whole numbers, used for size as well as place
(`project`, `DRAW.C:104`; `DRAW.C:109`, `DRAW.C:113`). F, `FOCAL`, is
128. At the craft's depth:

```
w * F / z = 4096 * 128 / 16384 = 32 pixels        (16 units, at z = 64 units)
```

The two 256s of Fixed cancel (one in w, one in z), so the answer is
plain pixels. Every picture is drawn 1:1 at the craft's depth, 1/16 of
that at `FAR_Z` and 4 times at `NEAR_Z`.

**The scaled sprite loop.** For each screen pixel, take the picture pixel
under its middle. The middle of screen pixel i of a box b.w wide is at
(i + 1/2) x w / b.w in a picture w wide: the place moves by the same
step, w / b.w, from one screen pixel to the next. So the loop only adds
(`DRAW.C:179` to `DRAW.C:191`):

```c
for (; dst < end; dst++, u += step_u) {                 /* DRAW.C:184 */
    unsigned char colour = ink[src[u >> FRAC] & 127];   /* DRAW.C:187 */
    if (colour)                                         /* 0: see-through */
        *dst = (unsigned char)(colour + dim);
}
```

**The fixed-point step.** u is kept with 24 bits of fraction (`FRAC`):
2^24 to a picture pixel. The step, w / b.w, rarely comes out even, and
its error is added once for every screen pixel of the box. Starlane
rounds the step up, and the half step it starts from
(`DRAW.C:169` to `DRAW.C:176`):

```c
step_u = (((int32_t)s->w << FRAC) + b.w - 1) / b.w;     /* rounded up */
u0 = (step_u + 1) / 2 + (x0 - b.x) * step_u;
```

so every place the loop reaches is at or a hair past the exact one,
never short. That matters when the exact place is a whole number, the
border between two picture pixels: drawing the large rock 7 pixels wide,
screen pixel 3's middle is at 3.5 x 48 / 7 = 24 exactly, picture pixel
24; a place a hair short reads pixel 23. The hair is under b.w / 2^24 of
a pixel, and an exact place that is not on a border is at least
1 / (2 b.w) from one, so for any box up to 2896 pixels wide every pixel
is the exact one, and the last read is inside the picture. With 16 bits
of fraction this holds only up to 181 pixels. The proof stops at 2896,
and `project` can give boxes up to 3072 (a large rock 1 unit away); past
the proof, `tests/t_scale.c` tries every length from 1 to 4324, for
every size of picture Starlane has, and finds every pixel exact. It also
checks many sizes of the real pictures against the exact sum, worked out
with whole numbers: column `(2i + 1) * w / (2 * b.w)`. One more limit:
u can reach a picture's width and a half times 2^24, which must fit in
31 bits, so pictures must be under 86 pixels; the largest is 48.

**Clipping before the loop.** The box may be partly off the screen. Rather
than ask "is this pixel on the screen?" for every pixel, `sprite_draw`
works out once which columns and rows are on it (`DRAW.C:160` to
`DRAW.C:162`), starts u and v at the first of them, and the loops then
touch only those. The inner loop is 13 instructions for a painted pixel
and 11 for a see-through one in DJGPP's `-O2` output: no multiply, no
divide, no call, no test of the edges.

**The painter's order, with no sorting.** Far things are drawn first and
near ones over them. `scene_draw` (`HUD.C:66`) goes once from
`world_farthest(0)`, the farthest, to the nearest, which the queue already
keeps in order (section 4), and draws the craft when it reaches the
first object nearer than the craft (`HUD.C:72`): a rock that has flown
past the craft is drawn over it.

**The cost of a frame.** Every frame clears 64000 bytes, draws up to 128
stars, the scene and the score, and the layer copies the frame to the
screen. The sprite loops count the pixels they go over (`draw_pixels`).
Task 3 measured an average of about 3500 sprite pixels a frame, and the
reviewer's simulation of 2.88 million frames over all levels a largest
frame of about 77,000, with 30,000 or more in 0.09% of frames: rare, and
it comes from a large rock passing close, whose picture is up to 192
pixels square at `NEAR_Z`. In the real run in DOSBox-X, as a 486
Starlane held 14 ms a frame (70 a second, the VGA's own rate) and as a
386 28 ms (35 a second).

**Exercises.**

1. Change `FRAC` to 16 and run `make test`. Which sizes in
   `tests/t_scale.c` fail? Then round the step down instead of up
   (`/ b.w` without `+ b.w - 1`): which fail now, and why are they the
   sizes where `(2i + 1) * w` divides evenly by `2 * b.w`?
2. Draw far rocks (beyond 512 units) as a single dot of their middle
   colour instead of a scaled picture, and count `draw_pixels` before
   and after in a test.


## 7. STARS.C, FONT.C and HUD.C, briefly

**STARS.C** is perspective with nothing but points: 128 stars at random
(x, y, z), each step brought nearer by the lane's speed (`STARS.C:75`),
and drawn at x/z, y/z from the middle (`star_place`, `STARS.C:47`). A
star nearer than 128 units is 2 by 2, so stars seem to grow as they
pass; one that passes or leaves the screen starts again far away. The
stars have their own random state (`STARS.C:34`), so they never change
the game's numbers.

**FONT.C**: a font is more sprites. Seventeen 8 by 10 pictures (the
digits and the letters of STARLANE) in one array; `font_glyph`
(`FONT.C:209`) finds a character with `strchr` and points into the
array: no copy. The same pictures come in two inks, white for the score
and gold for the best. Every other word is the layer's `gfx_text`.

**HUD.C** draws the screens: the scene in the painter's order, the score
in screen pixels (a heads-up display stays put while the world moves),
the speed bar, and the title and game-over screens. The frame-time
readout (F) covers the top 10 rows, so the score starts at row 12. The
"Sound on" and "Sound off" note is at row 188 (`draw_note`, `HUD.C:223`),
below the craft's lowest place (rows 172 to 187) and above the speed
bar (197 to 199), so it hides nothing that matters.

**Exercise.** Keep the top five scores: draw them on the title (HUD.C),
keep them in `MAIN.C`, and store all five in the save file (section 9's
exercise).


## 8. SOUND.C: the PC speaker from the ports up

**The timer chip.** Every PC has an Intel 8253 or 8254 timer with three
channels. Each is fed 1,193,182 pulses a second: the PC's 14.31818 MHz
crystal divided by 12. A channel counts down from a number, its
divisor, and in mode 3 its output is high for the first half of the
count and low for the second: a square wave. Channel 2 is wired to the
speaker: the cone is pushed out while the output is high and falls back
while it is low, so 440 pushes a second are a 440 Hz tone.

**The divisor arithmetic.** For a frequency f the divisor is
1,193,182 / f, rounded (`sound_divisor`, `SOUND.C:101`; `SOUND.C:106`):

```
440 Hz:   1193182 / 440 = 2711.8, rounded: 2712   (plays 439.96 Hz)
the low and high bytes: 2712 = 10 x 256 + 152 = 0Ah, 98h
```

It must fit 16 bits, so at most 65535: the lowest note is 19 Hz. A
count under 2 does not work in mode 3. A frequency without a count from
2 to 65535 is refused, and played as a rest.

**Ports 43h, 42h and 61h.** The processor talks to the timer through
ports, read with IN and written with OUT. `spk_freq` (`SOUND.C:275`):

```c
spk_out(0x43, 0xb6);              /* SOUND.C:279: channel 2, low then high, mode 3 */
spk_out(0x42, (int)(d & 0xff));   /* the divisor's low byte */
spk_out(0x42, (int)(d >> 8));     /* ...and its high byte */
spk_out(0x61, spk_in(0x61) | 3);  /* SOUND.C:282: gate and speaker on */
```

B6h is 10 11 011 0 in binary: channel 2, low byte then high byte, mode
3, binary counting. Port 61h is a set of switches: bit 0 lets channel 2
count, bit 1 joins it to the speaker. Its other bits do other jobs, so
it is read first and only bits 0 and 1 changed; `spk_off`
(`SOUND.C:286`) clears them. `spk_out` and `spk_in` are the processor's
OUT and IN on DOS and nothing through SDL3; in the Linux tests they are
`tests/SPKHOST.C`, which SOUND.C includes in place of the ports and
which writes down each port write, so a test checks the very sequence
the hardware gets. Which of the three a build gets is chosen once, by
name, at `SOUND.C:77` (section 0, `#if`). The tunes themselves are data,
in `TUNES.C`: each note a frequency and a number of steps.

**Tunes driven by the game's steps.** A tune is a list of notes, each a
frequency and a number of world steps. `sound_step` (`SOUND.C:134`) is
called once a step and moves the tune on: no delay loop anywhere, so
the game never stops to play a note, and tunes keep time on any PC. A
tune can start in the middle of a step (a cell) or between frames
(Enter); `sound_play` marks it as just started (`SOUND.C:128`) and the
next `sound_step` only clears the mark (`SOUND.C:137`), so every note
lasts all of its steps, whoever started it. Without that, the title's
one-step tick was silenced at once.

**Silence on every way out.** A speaker switched on stays on after the
program has ended. So `sound_done` switches it off, and runs at every
way out: at the end of `main`; at exit, because `sound_init` gives it to
`atexit` (`SOUND.C:231`); and on Ctrl+C or a crash, through a signal
handler (`on_signal`, `SOUND.C:206`) that silences the speaker and then
hands the signal to the layer's handler, which puts the screen back. A
signal that was ignored before stays ignored (`SOUND.C:214`). Through
SDL3 Starlane is silent: SDL3 plays sound through a sound card, from
samples the program works out, which is a different lesson.

**Exercises.**

1. A tune of your own: write one for a new best in `tunes[]` (`TUNES.C`),
   and play it in `run_over` when `new_best` is 1. Keep its first note
   one no other tune starts with (`t_events.c` relies on that).
2. Make the hit tune fall by quarter-tones instead of semitones: 25
   notes of 2 steps through the same octave, each 1.0293 times lower (the
   24th root of 2).


## 9. SAVE.C: a small file, kept safely

**The check value.** The save file holds the score and, on a second
line, a check worked out from its digits: Fletcher's 16-bit checksum
(`check_of`, `SAVE.C:72`). Two sums go along the digits: a adds up the
characters, b adds up the values a has had, both kept below 255:

```
"10":  '1' is 49, '0' is 48
       a = 49,       b = 49
       a = 49 + 48 = 97,  b = 49 + 97 = 146
       check = b * 256 + a = 146 * 256 + 97 = 37473
```

Changing any digit changes a; swapping two leaves a alone but changes b,
because b counts how early each digit came. Reading is strict (digits
only, a line end after each number, nothing after), and anything wrong
is a best of 0. A check is not a lock: anyone who reads `SAVE.C` can
write the check for the score they like. It catches accidents.

**The temporary file and the rename.** Writing over the old file would
leave a moment when it is half old and half new; a crash or a full disk
then would lose the best. So `save_store` (`SAVE.C:198`) writes
`STARLANE.TMP` beside it, checks every write and the close, and only
then renames it to `STARLANE.SAV`. On Linux a rename replaces the old
file in one go; DOS's rename refuses a name that is taken. So when the
rename fails and the old file is there, the old file is removed
(`SAVE.C:223`) and the rename tried again (`SAVE.C:224`). From that
moment `STARLANE.TMP` holds the only copy of the new best, so it is
never removed after it. `save_load` (`SAVE.C:158`) completes the job:
if `STARLANE.SAV` is missing and a whole `STARLANE.TMP` is there, its
score is the best, and it is renamed (`SAVE.C:172`).

**What can still go wrong.** A disk that fails while `STARLANE.TMP` is
the only copy; a damaged `STARLANE.TMP` with `STARLANE.SAV` gone (the
best is then 0); someone who writes the check by hand. And on DOSDev's
E: drive, the file goes to the user's own copy of E: (the overlay), not
into the package: that is intended.

**Exercise.** Keep the top five scores in the file: five lines, and one
check over all of them. Extend `tests/t_save.c` first: five scores
round trip; a file with four lines is damaged; scores out of order are
damaged.


## 10. The tests, and how to add one

`make test` runs `tests/run.sh`, which builds each `tests/t_*.c` as a
Linux program with the system's GCC, under the address and undefined-
behaviour sanitizers (`tests/run.sh:24`), runs it, and counts its `ok`
and `FAIL` lines. A check is one line (`tests/check.h`):

```c
CHECK("a cell in the craft's path: nothing for 3 steps but the steps", world_score() == 3);
```

Three ideas make the game testable:

- **A fixed seed.** `world_start(seed)` gives the same run every time.
  A number seen once can be written down and checked from then on: with
  seed 1, a craft that never moves is hit at step 402 (`STILL_HIT`,
  `tests/t_world.c:69`).
- **Scripted keys.** The world takes the keys as an `Input` for each
  step, so a test can hold right for 12 steps from step 380 and see the
  craft dodge that rock. For the whole program, the test back end plays
  keys from a script: `gfxhost_keys("2:enter 102:esc 120:esc 122:esc")`
  (`tests/t_main.c:132`) presses Enter in frame 2, and so on.
- **The host back end.** `tests/GFXHOST.C`, DOSDev's stand-in for the
  layer's hardware, draws into memory and keeps every frame, with a
  clock that moves exactly 16 ms a frame. `run.sh` swaps it into a copy
  of `GFX.C`, so `MAIN.C` runs unchanged and a test reads the pixels.
  `tests/SPKHOST.C` does the same for the speaker: SOUND.C includes it in
  the test build, and it writes down every note and every port write.

Some tests include a game file (`#include "../WORLD.C"`, through
`tests/world.h`) to reach its static variables: put one rock exactly
where a test wants it. Others steer: `tests/t_fair.c` plays 300 runs to
the top speed with only the arrows, twice: down the middle of the
corridor, and 5 units out, near the window's edge, which would be hit if
the hit boxes were as large as the pictures; it is never hit.
`tests/t_rules.c` checks the generator over 1000 seeds of 20000 steps.

`tests/package.sh` is separate: `make package` runs it, to check the
package it has just made, and it is not part of `make test`, so a test
you add fails or passes for its own reason only.

**To add a test:** write `tests/t_name.c` with a `main` that makes its
checks and returns `check_done()`; add a `test_c t_name FILES` line to
`tests/run.sh` with the game files it needs; run `make test` and see it
fail for the reason you expect before you write the code that makes it
pass. Then break the code on purpose, once, and see the test catch it:
a test that cannot fail tests nothing (section 11 has examples).


## 11. What the reviews found

Every task of Starlane was reviewed by another reader, and the program
was run in real DOS. What they found is worth as much as the code: each
is a mistake that looks right.

**A fairness proof that was true but wrongly argued.** Task 2's comment
said: rows reach the craft at least 12 steps apart, and "in 8 steps the
craft can move 8 units and stop", so the craft can follow the corridor.
The conclusion was true, but the argument only held for a craft starting
from rest. A craft moving at full speed the wrong way needs 3 steps to
stop before it can come back. The reviewer searched every start and
found that 11 steps always suffice and 10 do not: the true argument is
the speed-by-step list in section 4, with one step to spare. And the
tests had checked the generator with a simpler, imaginary craft, never
the real one. Now `t_rules.c` steers the real craft from the worst
start, and `t_fair.c` plays real runs. The lesson: a proof's conclusion
being right does not make its steps right; test the worst case, not the
easy one.

**Half of the collision test that no test exercised.** `touches` takes
the distance up and down as `dy`, and makes it positive with
`if (dy < 0) dy = -dy;`. Deleting that line left every test green: no
test ever put an object below the craft. Half of a condition with no
test is a condition nobody knows works. The tests now put every kind of
object on every side of the craft, just touching and 1/256 of a unit
nearer.

**A scaling formula that no test checked.** Task 3's tests drew pictures
at 1:1, and halved and doubled, but never at sizes like 7 or 191, where
the step does not come out even. A version with too few bits of
fraction, and one with the step rounded the other way, both passed.
Writing the test the review asked for, which compares every pixel with
the exact sum, showed that the code itself was not exact: with 16 bits
of fraction and the step rounded down, a screen pixel whose middle fell
exactly on the border between two picture pixels took the first one,
not the second, at most sizes. The fix (24 bits, rounded up, section 6)
came from the test. The lesson: a test against an exact answer worked
out another way finds what a test of "about right" cannot.

**The worst-case frame that was called impossible.** Task 3's report
said four large rocks close in one row could cost 150,000 sprite pixels
in a frame, but that the corridor "makes that impossible in play". It
was not shown. The reviewer simulated 2.88 million frames over all
levels: the largest frame was about 77,000 pixels, and 30,000 or more
came in 0.09% of frames. So: rare, not impossible. Claims about what
cannot happen need a proof or a measurement, and "rare" is the honest
word for what was measured.

Others, smaller: the test of the random range's fairness used too small
a count to show any bias, so removing the fix left it green; the best
score could be lost entirely if a save failed between its two renames,
while the comment said it was kept; a one-step tune started by a key
lost its only step; and the first player written for `t_fair.c`, which
chose gaps from the rocks alone and ignored the corridor, was hit in a
few runs of a thousand, which is how section 4's "a way, not an easy
one" was found. The final review found more of the same kind: the
corridor-following player claimed it would catch hit boxes larger than
the rule allows, but down the middle of the corridor it could not (hence
its second pass, at the edge); the game-over screen replaced the scene
in the same frame as the hit, so the player never saw what hit them
(hence the crash state); and the source in the package could not build
its own package, because its changelog had another name there. Each was
a claim nobody had made fail.


## 12. Glossary

- **back end**: the part of the layer that reaches the screen: the PC's
  VGA hardware, or SDL3. Chosen by `GFX` in the Makefile.
- **bit operators**: `&` (and), `|` (or), `<<` and `>>` (shift left and
  right), working on each bit of a number (section 0).
- **bank** (time bank): the milliseconds measured but not yet spent on
  world steps (`MAIN.C`).
- **cast**: a type in brackets before a value, converting it:
  `(int64_t)a`.
- **check value**: a number worked out from data and stored with it, to
  tell if the data was changed (`SAVE.C`).
- **clipping**: working out which part of a picture is on the screen,
  so only that part is drawn.
- **corridor**: the column of the lane that a row of rocks leaves free;
  its **window** is where the craft's middle is safe (`WORLD.C`).
- **crossing**: the one step in which an object passes the craft's depth,
  when it is tested for a hit.
- **crash**: the state between a hit and game over: the scene still, the
  craft flashing, for the hit tune's 52 steps (`MAIN.C`).
- **divisor**: the count the timer chip counts down from; 1,193,182 /
  divisor is the tone's frequency.
- **DPMI server**: a program (CWSDPMI) that lets a 32-bit DJGPP program
  run in DOS.
- **easing**: changing a speed a little each step towards the one
  wanted, instead of at once.
- **enum**: names for a run of whole numbers: `enum { TITLE, PLAYING,
  ... }`.
- **exact-width types**: `int32_t`, `int64_t`, `uint32_t` and the like
  from `<stdint.h>`: integers of a size that is written in their name.
- **fixed point**: fractions kept as whole numbers of a fixed small
  part; here 1/256 (`FIXED.H`).
- **fixed step**: a step of game time that is always the same length,
  14 ms here, whatever the frame rate.
- **frame**: one picture drawn and shown; the loop goes round once a
  frame.
- **header guard**: `#ifndef NAME` / `#define NAME` ... `#endif` round a
  header, so that including it twice does no harm.
- **hit box**: the rectangle collision uses, smaller than the picture.
- **`#if`**: a line for the compiler's first pass, the preprocessor:
  keep or skip the lines up to `#endif`, so one source makes several
  builds.
- **ink**: a sprite's table from character to palette index.
- **level**: one of the lane's eight speeds (`WORLD.C`). Not a shade.
- **overlay**: in DOSDev, the folder where what a program writes on E:
  goes, so E: itself is never changed.
- **painter's order**: drawing far things first so near ones cover them.
- **palette**: the table of 256 colours a pixel's index points into.
- **pointer**: a variable holding where another one is: `*p` is that
  other variable, `p->x` a field of the struct it points to.
- **port**: a numbered place the processor reads and writes to talk to a
  chip (IN and OUT).
- **seed**: the number a random number generator starts from.
- **shade**: one of the palette's eight copies of each colour, each a
  step nearer the sky (`PALETTE.C`): far things are drawn in far shades.
- **signal**: the way C tells a program of Ctrl+C or a crash, so it can
  put things back before it ends.
- **sprite**: a small picture drawn on top of the scene.
- **state** (of the game): the screen it is on: title, playing, the
  crash, game over. (Of a generator: the number it works the next from.)
- **static**: at the top of a file, seen only in that file; inside a
  function, made once and kept between calls. **static inline**: a small
  function in a header, private to each file that includes it.
- **step** (of a sprite loop): how far the place in the picture moves for
  each screen pixel.
- **struct**: several values kept together as one, each with a name.
- **switch**: choosing one of several branches by a value, `case` by
  `case`.
- **typedef**: a new name for a type: `typedef int32_t Fixed;`.
- **xorshift**: a random number generator of shifts and exclusive-ors.
