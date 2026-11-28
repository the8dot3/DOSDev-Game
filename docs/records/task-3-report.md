# Task 3 report: the picture

## What was built

| File | Lines | What it is (its lesson) |
| --- | --- | --- |
| `PALETTE.C` | 91 | 32 designed colours, each at 8 levels of distance: shading and fading by adding to an index |
| `SPRITES.H` | 62 | The colour names, `Sprite` (w, h, rows, ink), the pictures and the font |
| `SPRITES.C` | 242 | Pictures as text: the craft (2 pictures), three rocks, the cell (2 pictures), with their inks |
| `FONT.C` | 219 | The digits and the letters of STARLANE, 8 x 10, in a white and a gold ink |
| `DRAW.H` | 60 | `Canvas`, `Box`, the projection's numbers, and every drawing function |
| `DRAW.C` | 161 | Perspective (`project`), dimming by depth (`depth_dim`), and `sprite_draw`: a picture at any size, clipped |
| `STARS.C` | 99 | The starfield, moved out of DRAW.C, now in the palette's levels and the shared projection |
| `HUD.C` | 197 | The scene in the painter's order, the score digits, the speed bar, and the four screens |
| `MAIN.C` | | `draw_step` in place of `stars_step`; `best` (0 until Task 4) and the `new_best` hook passed to the screens |
| `tests/t_draw.c`, `tests/t_hud.c` | 321, 207 | The drawing tests (below) |
| `tests/run.sh` | | Builds the two new tests; the C99 check and `t_main` now take every top-level `.C` but `GFX.C` |
| `README.md`, `WORLD.H`, `FIXED.H`, `RNG.H` | | Status, and comments that named DRAW.C for the stars or gave their range wrongly (1024 for 1280) |

Every file but MAIN.C that includes GFX.H (DRAW.C, HUD.C, PALETTE.C)
defines `SDL_MAIN_NOIMPL` first; the existing check in `make test` covers
them.

### The palette

32 colours, designed (names in SPRITES.H, values in PALETTE.C): the sky
(`C_SPACE`, a very dark blue, index 0), a warm grey rock ramp of 6, white
and a pale blue for stars and words, a cool metal ramp of 5 for the
craft, two canopy blues, a red stripe, a fire ramp of 5 (dull red to
white hot), a green-glass ramp of 4 for the cell, a gold ramp of 3 for
the title and the best, two blue-greys for the digits' lower rows, and
black for shadows.

Each colour is given 8 times: colour `c` at level `n` is index
`c + 32 n`, n eighths of the way to the sky. So 256 entries exactly, and
fading a thing with distance is adding `32 n` to every index in its
picture, never crossing into another colour. `depth_dim(z)` gives the
level: 0 up to 128 units away (so the craft is never dimmed), then one
level per 128 units, 7 from 896 on. The stars use the same levels (the
"space ramp": C_STAR's levels from the sky up to white).

### Pictures and inks

A `Sprite` is a width, a height, an array of strings and an `ink`: a
128-entry table (C99 designated initialisers, `['a'] = C_HULL1`) from
character to palette index. 0 means see-through: `C_SPACE` is index 0
and no picture paints the sky, so 0 is free for that, and `'.'` is always
see-through. One picture can have several inks: the font is drawn in
white for the score and gold for the best.

The light comes from the top left in every picture. The rocks were
worked out by a short Python script (a lumpy outline from a few sine
waves, sphere shading plus crater bowls, quantised to the digits 1-6),
chosen from several seeds by rendering them to PNG, and one detached
2-pixel island removed by hand. The craft, cell and font were drawn by
hand and checked the same way. I also rendered the four screens from the
host build to PNG to check them; they are not in the repository.

The pictures are at the end of this report.

### Perspective

`project(x, y, z, w, h, &box)`: `sx = 160 + x * 128 / z`,
`sy = 100 - y * 128 / z`, `box.w = w * 128 / z`, `box.h = h * 128 / z`,
all four Fixed / Fixed so the 256s cancel and the answers are pixels.
F = 128 is the stars' focal length from Task 1, kept so that stars and
rocks are one space. At CRAFT_Z (64) one unit is 2 pixels: the craft's
16 x 8 units are 32 x 16 pixels (`4096 * 128 / 16384 = 32`), which is the
size of its picture, so it is always drawn 1:1. DRAW.C's comment shows
this and relates it to the wireframe cube's `W / 2 + FOV * x / z`.
Nothing is drawn nearer than `MIN_Z` = 1 unit (the world removes objects
at 16), which also bounds the box to 3072 pixels and keeps every sum in
32 bits.

### Scaled drawing

`sprite_draw(canvas, sprite, box, dim)`: clip the box to the canvas once
(columns x0..x1, rows y0..y1; nothing if empty); two divides for the
steps (picture pixels per screen pixel, 16.16 fixed point); start half a
step in, plus the skipped columns and rows times the step; then two
loops that only add, load, look up, test for 0 and store. The comment
explains why 16 bits of fraction (8 bits, added 320 times, can be a whole
pixel off) and why the last pixel read is always inside the picture.
`s->ink` is copied to a local because a byte store may alias it: without
that GCC re-read it every pixel (checked in DJGPP's `-O2` assembly; the
inner loop is now 16 instructions for a painted pixel, 13 for a
see-through one).

### The order

HUD.C's `scene_draw` goes once through `world_object(0..n-1)`, far to
near, and draws the craft when it reaches the first object nearer than
CRAFT_Z (or after all of them). Then the HUD. The comment explains the
painter's order and why WORLD.C's queue needs no sorting.

### The screens

- **Title:** STARLANE in the gold glyphs at 4x, the craft at 1:1 with its
  flame flickering, "BEST" and the best (0, from MAIN.C, until Task 4),
  "Enter to fly, Esc to leave".
- **Playing:** the scene; the score top left and "BEST" with the best top
  right, both from row 12 down; an 8-piece speed bar at the bottom, lit
  up to the level.
- **Paused:** the same, with PAUSED and "P to go on".
- **Game over:** GAME OVER, the score at 2x, "NEW BEST" when `new_best`
  is 1 (MAIN.C passes 0: the hook for Task 4), the best, "Enter or Esc:
  the title".

Words are the layer's `gfx_text` with a black shadow one pixel down and
right. All screens are over the moving starfield.

The readout: GFX.C's `readout_show` draws it over the top 10 rows, from
the left, up to 312 pixels wide, after the frame is drawn. So the score
and the best start at row 12. (The craft at the lane's top edge reaches
row 12, and may pass under the score's digits in the top corners; the
HUD is drawn last, so the digits stay readable.)

### The animation clock

`draw_step(speed)` replaces `stars_step` in MAIN.C: it moves the stars
and counts a beat. The flame changes picture every 3 beats (about 24
times a second), the cell every 20 (3.6 times a second: a pulse about
twice a second).
Beats only advance with world steps, so a paused frame is still, which
`t_main`'s "paused frames are all the same" still checks.

## Tests and results

`make test`: **146 passed, 0 failed** (99 from Tasks 1-2, 47 new), in
about 15 s. Both cross builds with DJGPP 12.2.0 and `-Werror`: `make`
gives STARLANE.EXE (MZ, 288399 bytes), `make GFX=sdl3` 1962209 bytes. The
C99 `-pedantic` pass over all the game's files is clean.

New checks, `tests/t_draw.c` (24), drawing into a 320x200 canvas inside a
400x280 buffer whose 40-pixel border is filled with 0xEE:

- craft (both), rocks (all three), cell (both) and a gold glyph at 1:1
  match their text pixel for pixel; `'.'` leaves the background; dimmed
  by 3 levels every pixel is ink + 96; nothing else touched;
- the craft at CRAFT_Z projects to exactly 32 x 16;
- at 41 depths from 40 to 400, a solid test sprite drawn at z and 2z:
  width and height halve within a pixel, and the drawn middle is at
  `cx + x F / z`, `cy - y F / z` (within a pixel) at both depths;
- `depth_dim`: 0 at the craft, 7 levels at FAR_Z and beyond, never less
  when farther;
- clipping: 11 boxes off each edge and corner (one 520 x 400, larger than
  the screen) and large rocks at the lane's 4 edges from depth 64 to 16:
  the border untouched and the screen equal to the middle of the same
  drawing, unclipped, in a 960x600 buffer;
- wholly off each side, and far off: nothing drawn; width or height 0 or
  negative: nothing; zero world size, z = 0, z < 0 and z = 1/256: no box;
  a large rock at z = 1 unit (3072 pixels) draws safely and exactly; a
  large rock at the nearest depth, 16, is 192 pixels; a 48-pixel rock in
  1 pixel is its middle pixel; `draw_pixels` counts the clipped area;
- the painter's order through `scene_draw`: a nearer rock covers a
  farther one where they overlap and the farther one shows elsewhere; a
  rock past the craft covers it (over 100 of the craft's pixels); a rock
  behind it is covered (row 8 of the craft); the flame alternates.

`tests/t_hud.c` (23):

- every character of every picture (and all 17 glyphs in both inks) is
  `'.'` or has an ink from 1 to 31; rows are as long as the width; every
  colour is given (only the shadow is black); `font_glyph` has no picture
  for other characters;
- after `draw_start`, the shown palette has the 32 colours at 0-31, and
  each of the 7 levels a step nearer the sky's colour, for all 256;
- `number_draw` draws 0, 7, 1234567 and LONG_MAX (19 digits here) as
  their digits, found glyph by glyph, with the right width; 1234567 at
  2x in gold; a number off the right edge is cut, not wrapped;
- the screens: STARLANE at 4x; the words "Enter to fly, Esc to leave",
  PAUSED, "P to go on", GAME OVER, "Enter or Esc: the title" and NEW
  BEST found centred on some row, all in one colour; the score at the top
  left at row 10 or lower; the best top right in gold; no PAUSED when not
  paused; no NEW BEST when `new_best` is 0.

Test first: the two test files and the headers were written before the
code; the first run failed to build for the missing functions. After the
code, one check failed: the title's best was drawn in gold and the test
looked for white. I decided gold was right and changed the test.

To see that the tests catch real mistakes I broke the code on purpose
in scratch copies, 16 ways; in the end each broken version failed at
least one check: no left clip, no right clip, no top-row skip, no half step, y
flipped, no dimming, objects drawn near first, the palette levels
quartered, digits spaced by one, the HUD at row 4, z = 1/256 drawn,
see-through pixels painted, an ink missing, PAUSED not drawn, the craft
drawn first, the craft drawn last. One passed at first, and I made the
test stronger:

- **The craft drawn last** passed: the check for "a rock past the craft
  covers it" looked at the rock's middle pixel, which was not over the
  craft. It now compares every pixel of the near rock with the scene and
  requires over 100 of them inside the craft's box.

Before the mutations, reading the tests over, I had also given
`depth_dim` a check of its own (nothing tied it to the depths), and split
the halving and the middle, which shared one flag, into two checks.

### Work per frame

The sprite loops count the pixels they go over in `draw_pixels`. Over
200 seeds x 6000 steps (a craft weaving left and right), the worst frame
went over **50318** sprite pixels; the average was **3506**. On top of
that, every frame: the clear (one `memset`, 64000 bytes), at most 512 star
pixels, about 1300 pixels of digits and the bar, and the layer's copy to
the screen.

The worst possible: rows are at least 132 units apart, so only one row
of up to 4 objects can be nearer than 148 units. At z = 16 a large rock
is 192 x 192 = 36864 pixels; the rows behind at 148, 280, ... add 400,
100, 49, ... So at most 4 x 37472 + 512 (the craft) = **150400** sprite
pixels, which needs four large rocks in one row near the middle (the
corridor rule makes that impossible in play, so the true bound is
lower).

Per pixel: no divide or multiply in the loop; one multiply a row, two
divides a picture, two divides (and the projection's four) an object.

## Where I differed from the brief, and why

1. **Sprite sizes.** The brief asked for a craft about 24 x 16, rocks
   about 16, 24 and 32, a cell about 12. I drew every picture at the size
   its WORLD.H box has at the craft's depth with F = 128: craft 32 x 16,
   rocks 16, 32 and 48, cell 16. Then the craft is drawn 1:1 always,
   every object fills exactly the box collision uses (what you see is
   what hits), and each rock is 1:1 as it reaches the craft. With
   24 x 16 the craft would have been drawn 4 pixels narrower each side
   than it collides.
2. **F = 128, kept.** It is the stars' F, and one projection keeps the
   scene in one space. The brief's "sprite scaled by F/z" becomes "the
   picture fills `size * F / z`", which at the craft's depth is 1:1.
3. **The craft is not drawn after all the objects.** It is drawn at its
   place in the far-to-near pass. Objects that pass the craft without
   hitting it are nearer to the viewer, and drawing the craft last would
   put it over them. Still one pass and no sorting.
4. **Letters.** Only the eight letters of the title (7 pictures) are my
   own; every other word is `gfx_text` with a shadow. Reason in FONT.C:
   the score is read at a glance mid-run and the name is the showpiece;
   the other words are read once, and the layer's font is clear.
5. **Files.** DRAW.C would have passed 300 lines, so it is split into
   DRAW.C (perspective and scaling), STARS.C, HUD.C; the palette has its
   own file, PALETTE.C, as does the font, FONT.C. One header,
   SPRITES.H, covers the three picture files, and DRAW.H the three
   drawing files.
6. **Interface changes MAIN.C sees.** `stars_step` became `draw_step`
   (the stars plus the animation clock); `draw_title(best)`,
   `draw_playing(score, best, paused)`, `draw_over(score, best,
   new_best)`.
7. **Commit trailer.** RULES.md gives "Claude Fable 5.2"; this session's
   system reminder gives "Claude Opus 5.5" and says that the user's own
   instructions (CLAUDE.md or memory) take precedence. RULES.md was
   written by the controller, not by the user, so I used the session's
   lines. Tasks 1 and 2 used RULES.md's; the controller may want one
   rule for both.

## What needs a real DOS run

- The look, on both back ends: the palette on a real VGA (6 bits a
  channel: the darkest levels of dark colours may merge), the pictures at
  1:1 and scaled, the fade of far rocks, the flame's flicker (does it
  read as a flicker or as noise at 24 changes a second?), the cell's
  pulse, the title, the bar.
- **Speed, above all.** 35 frames a second as a 486 at 26800 cycles. The
  average frame goes over about 3500 sprite pixels, but a large rock
  passing close can bring a frame to 50000 (worst seen) and in theory
  150000, at 13 to 16 instructions a pixel. If those frames drop below
  35, the simplest fixes are to remove objects sooner (NEAR_Z 24 instead
  of 16 halves the largest area) or not to draw objects nearer than the
  craft once they are large.
- F shows the readout without hiding the score or the best.

## Concerns

- **Rocks are round, their boxes square.** Collision is by rectangles
  (WORLD.C), and the rock pictures leave their corners see-through, so a
  rock can hit the craft with a corner of its box that shows only sky.
  Small, but a player may notice it at the large rock's corners. A
  rule change (a smaller box for rocks, or a circle test) is Task 2's
  file; I did not change it.
- **Large near objects cost the most and are seen least**: most of a
  large rock at depth 16 is off the screen, yet it is still clipped
  pixel-exact. See above.
- **The craft at the top of the lane** passes under the score digits'
  rows (12 to 21); only in the top corners do they overlap.
- **Task 4:** `best` in MAIN.C is 0 and `draw_over`'s `new_best` is 0;
  the screens show them already.
- `t_draw.c` is 321 lines, a little over the 300 aimed for.

## The pictures

Characters: `.` is see-through everywhere. Craft: `a b c d w` metal from
dark to light, `q Q` canopy, `r` red stripe, `m R o y Y` fire from dull
red to white hot. Cell: `g t T W` glass from dark to glowing. Rocks: `1`
(darkest) to `6` (lit). Font: `@ # =` light, middle, dark rows, `,` the
black shadow; white or gold by the ink.

**The craft, 32 x 16 (the two pictures, side by side)**

```
...............wd...............   ...............wd...............
..............wQQc..............   ..............wQQc..............
.............wQwqqb.............   .............wQwqqb.............
............wdQqqqqb............   ............wdQqqqqb............
w..........wddcqqqbbc..........c   w..........wddcqqqbbc..........c
dw........wddddcbbbbbc........cb   dw........wddddcbbbbbc........cb
ddw......wdddddddcccccc......cbb   ddw......wdddddddcccccc......cbb
dddw...wwddddddddccccccbc...cbbb   dddw...wwddddddddccccccbc...cbbb
.dddwwwddrrddddddccccccrrbcccbb.   .dddwwwddrrddddddccccccrrbcccbb.
..cdddddddrrdddddcccccrrbbbbbb..   ..cdddddddrrdddddcccccrrbbbbbb..
...bbccccccccccccbbbbbbbbbbbaa..   ...bbccccccccccccbbbbbbbbbbbaa..
.....aabbbbbaammaabbaammaaaaa...   .....aabbbbbaammaabbaammaaaaa...
...........amRRmaaaamRRma.......   ...........amRRmaaaamRRma.......
............oyyo....oyyo........   ............RooR....RooR........
............yYYy....yYYy........   .............oo......oo.........
.............yy......yy.........   ................................
```

**The cell, 16 x 16 (the two pictures)**

```
................   .......W........
.......WT.......   .......WW.......
......WTTt......   ......WWWT......
.....WTTTtt.....   .....WWWWTT.....
....WTTTTttt....   ....WWWWWTTT....
...WTTTTTtttt...   ...WWWWWWTTTT...
..WTTTTTTttttt..   ..WWWWWWWTTTTT..
.WTTTTTTWtttttt.   WWWWWWWWWTTTTTTW
.tttttttTgggggg.   .TTTTTTTWtttttt.
..ttttttgggggg..   ..TTTTTTtttttt..
...tttttggggg...   ...TTTTTttttt...
....ttttgggg....   ....TTTTtttt....
.....tttggg.....   .....TTTttt.....
......ttgg......   ......TTtt......
.......tg.......   .......Tt.......
................   .......W........
```

**The small rock, 16 x 16, and the medium rock, 32 x 32**

```
......5544......   ................................
.....5665433....   ...........5555.................
....666654432...   ..........6566554...............
....6666543321..   .........666666554..............
...66665554321..   ........5666666554443332222.....
...66665611211..   .......666666665554433332221....
..566664613411..   .......666666665554444333221....
.455555442351...   ......66666666555544433332211...
.4455444334111..   .....6666666665555454433322111..
.4444443322111..   .....6666666665554611232222111..
.3333332222111..   ....66666666655555612342222111..
..233332221111..   ....66666666565554123456221111..
...22211111111..   ...556666666655544424561222111..
...1221111111...   ...5556666665555544345112211111.
....11111111....   ...4556556555554443221322211111.
................   ..455555556665444333332221111111
                   ..445555566115433333322212111111
                   .4444555511222233333222221111111
                   .444444552222332222222211111111.
                   .344444442234444222212211111111.
                   .334444342345552124322111111111.
                   .23333333345656123111111111111..
                   ..323333225666112111121111111...
                   ..22232331121112111123111111....
                   ...222222222222111123111111.....
                   ....121222222121111111111.......
                   .....111112111111111............
                   ......111111111111..............
                   .......1111111111...............
                   ........11111111................
                   ..........11111.................
                   ................................
```

**The large rock, 48 x 48**

```
................................................
..................5545..........................
................55555554........................
...............5656665544.......................
..............666666655544......................
.............566666656555543....................
............5666666666655544433233222222........
............66666666665555444333333322222.......
...........6666666666666555443433333222211......
..........566666666666555554444333333222211.....
.........5666666666666665555444443332322221.....
........566666666666656555554551223322221211....
........666666666666666655544511345232222111....
.......66666666666665565555461223562222221111...
.......66666666666665565555461234661222222111...
......566666666666565555555445234561222221111...
......666666633336555555555444344213222221111...
.....5566662333444454555554444422132222111111...
.....55566634444545445555444443333332221211111..
.....55565344455555545455444443333222222111111..
....4556554555566565355444443433323222221111111.
....4555554556666666355444434333332222221111111.
...44555544566666663354444343342322222221111111.
...445555445666666632444445555433322211111111111
..4455555544566666224444365544433222121111111111
..4445545553333322244444655111111121211111111111
.34444445545223222444445551111111121111111111111
.3444444444544444444343551111111122111111111111.
.3444444444444444444333441111122222211111111111.
.3344444444444444334433441111112223311111111111.
.2334334434444344333334431111122233311111111111.
..33334344444333333333332111212323441111111111..
..2333333333333333333323211112233445111111111...
..222333333333333255432221111223445111111111....
...2222332333323341111221111223345111111111.....
...222223232222231112311111122345111111111......
....212222222222312334111111111111111111........
.....1222222222222345511111111111111111.........
.......111222222221111111111111111111...........
........111112111211111111111111111.............
.........1111121112111111111....................
.........111111111111111111.....................
..........1111111111111111......................
...........11111111111111.......................
............111111111111........................
..............111111111.........................
.................11111..........................
................................................
```

**The font, 8 x 10 a glyph: 0 to 9, then S T A R L N E**

```
.@@@@@.. ...@@... .@@@@@.. .@@@@@.. ....@@.. @@@@@@@. ..@@@@.. @@@@@@@. .@@@@@..
@@,,,@@. ..@@@,.. @@,,,@@. @@,,,@@. ...@@@,. @@,,,,,, .@@,,,,. .,,,,@@, @@,,,@@.
@@,.@@@, .@@@@,.. .,,..@@, .,,..@@, ..@@@@,. @@,..... @@,,.... ....@@,, @@,..@@,
##,#.##, ..,##,.. ....##,, .....##, .##,##,. ######.. ######.. ....##,. ##,..##,
###.,##, ...##,.. ..###,,. ..####,, ##,,##,. .,,,,##. ##,,,##. ...##,,. .#####,,
##,,.##, ...##,.. .##,,,.. ...,,##. #######. .....##, ##,..##, ...##,.. ##,,,##.
==,..==, ...==,.. ==,,.... .....==, .,,,==,, .....==, ==,..==, ..==,,.. ==,..==,
==,..==, ...==,.. ==,..... ==...==, ....==,. ==...==, ==,..==, ..==,... ==,..==,
.=====,, .======. =======. .=====,, ....==,. .=====,, .=====,, ..==,... .=====,,
..,,,,,. ..,,,,,, .,,,,,,, ..,,,,,. .....,,. ..,,,,,. ..,,,,,. ...,,... ..,,,,,.

.@@@@@.. .@@@@@.. @@@@@@@. ..@@@... @@@@@@.. @@...... @@...@@. @@@@@@@.
@@,,,@@. @@,,,@@. @@@@@@@, .@@,@@.. @@,,,@@. @@,..... @@@..@@, @@,,,,,,
@@,..@@, @@,...,, .,@@@,,, @@,,.@@. @@,..@@, @@,..... @@@@.@@, @@,.....
##,..##, ##,..... ..###,.. ##,..##, ##,..##, ##,..... ##,####, ##,.....
.######, .#####.. ..###,.. ##,..##, ######,, ##,..... ##,.###, ######..
..,,,##, ..,,,##. ..###,.. #######, ##,##,,. ##,..... ##,..##, ##,,,,,.
.....==, .....==, ..===,.. ==,,,==, ==,.==.. ==,..... ==,..==, ==,.....
....==,, ==...==, ..===,.. ==,..==, ==,..==. ==,..... ==,..==, ==,.....
.====,,. .=====,, ..===,.. ==,..==, ==,..==, =======. ==,..==, =======.
..,,,,.. ..,,,,,. ...,,,.. .,,...,, .,,...,, .,,,,,,, .,,...,, .,,,,,,,

```
