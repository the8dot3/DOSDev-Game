# Starlane: review findings to fix in the final wave (collected per task)

## Task 1 review (commit c74799b). Nothing critical.
IMPORTANT
1. rng_range's fairness (the lesson of RNG.C:59-73) has no test that can fail: removing the rejection loop leaves all tests green (t_rng.c:84-86 uses a count far too small to show bias). Add a test with a huge count (about 3.1e9, e.g. rng_range over lo = -1000000000 .. hi = INT_MAX): about 20,000 draws, count those below 2^32 - count; biased ~0.6, fair ~0.43. Also test rng_range(INT_MIN, INT_MAX) (the count == 0 branch, RNG.C:80-81).
2. The 14 ms step is explained as forced by a whole-millisecond clock (MAIN.C:18-21, WORLD.H:20); it is a choice (an exact 1/70 s step is possible by comparing bank*70 >= 1000). Say plainly that a whole number of milliseconds keeps the bank to one subtraction and that 14 ms is 71.4 steps a second; update docs/DESIGN.md "Time" to match.
3. FIXED.H:25-26 says stars are "at most 1024 units from the middle"; DRAW.C uses 1280 wide and 800 high. Make it true.
MINOR
4. RNG.H:17: rng_next returns 1 to 4294967295 (never 0). RNG.H:18: say what hi < lo gives. RNG.C:65-66: garbled sentence.
5. DRAW.C:51-52 cuts towards zero while FIXED.H:60-68 says that is wrong for screen positions: one comment line saying why it is harmless here, or floor.
6. DRAW.C:43: project also rejects the last row and column.
7. Tests that cannot fail or are missing: t_main.c:82-83 (lit > 50 satisfied by the text alone); no test of star placement (a star wrapping to the wrong row stays in the buffer); step bank: assert bank == 4 after 200 ms; a negative inexact fix_div (fix_div(-FIX_ONE, fix_from_int(3)) == -85); t_rng.c:55 "seeds 1 and 2 differ" passes for the unmixed generator.
8. The package (Task 5) must leave out dotfiles and docs/records (names are not 8.3). README.md:8-10 "the three screens work" must be true by release.

## Task 2 review (commit fd5ccc2). Nothing critical; rules sound.
IMPORTANT
9. The fairness comment is not the proof (WORLD.C:276-285, WORLD.H:65-68): "in 8 steps the craft can move 8 units and stop" holds only from rest. Replace with the real argument: rows reach the craft at least 12 steps apart; from the worst start (full speed the wrong way) the craft's speeds are -1.5, -1, -0.5, 0, 0.5, 1, 1.5, 2, 2, 2, 2: it covers the 8 units to the next window's near edge in 11 steps, and the 12th is spare (reviewer verified by exhaustive search: 11 steps suffice, 10 do not; drift up to 10 survives). Put the speed-by-step list in the comment.
10. Tests of fairness never steer the real craft (t_rules.c:94-106, 225-232: the search uses a different, simpler craft). Add: (a) the real craft at x=-4, vx=-2, hold right 12 steps, ends within the window (|x-8| <= 4), and the mirror; (b) a bot that reads world_object rows, aims at the middle of the free span using real world_step input, over many seeds, never hit.
11. "88 objects at most" (WORLD.H:72-73, t_rules.c:235-259) is reached only by a configuration no level has; real play peaks at 32 (8 rows of 4: 1008 units of flight / 132 between rows; measured). Say that; label or drop the forced test; assert most <= 32 in the fairness loop; test the cap guard at WORLD.C:303 (count = MAX_OBJECTS-1, row_new, under the sanitizer).
12. Test hole: no object is ever below the craft; deleting `if (dy < 0) dy = -dy;` (WORLD.C:235) passes. Add a cell at START_Y-8 (touching: no score), a large rock at START_Y-20 (safe), and a rock 1/256 unit short of touching on every side.
MINOR
13. WORLD.C:259-266: a cell touching in the same step as a rock hit still adds 50, while WORLD.C:339-342 says a hit step scores nothing: score cells only if not over after the loop.
14. Collision timing untested: swapping craft_step after objects_step passes; add a rock that touches only with the craft's new position.
15. No-tunnelling test covers one speed: loop over all levels' speeds, starting at CRAFT_Z + i for i < speed.
16. Magic numbers: CELL_SCORE (50), CELL_ODDS (1 in 8).
17. One comment in WORLD.H: a long is 32 bits on DOS, good for about 40 days of one run.
18. Lesson readability: the easing's nested ternary (WORLD.C:188-201) as if/else with a small table of v and x for 4 held and 3 released steps; one worked example in row_new (WORLD.C:292-323); "rows start speed x interval apart" is a lower bound across a level change (say why it holds: 140/11 = 12.7 steps is the least); score rule wording: points a step = level number + 1.

## Controller, after Task 3's real DOS run (fff7584): title, play and game over look right; 70 fps at fixed 26800 with few objects.
19. Rocks look round but collide as full squares, so a box corner showing only sky can hit. Make the hit box smaller than the picture (a stated fraction, e.g. the middle three quarters of a rock; the craft's box a little inside its wings), keep the fairness proof and tests true with the new sizes (they only get easier), and say in the lesson why games use forgiving hit boxes.
20. Measure in the final real DOS run: frame time with a large rock passing close, as a 486 (fixed 26800) and a 386 (fixed 7800); if below 35 fps as a 486 apply the report's named fixes.

## Task 3 review (commit fff7584). Nothing critical; no out-of-bounds found.
IMPORTANT
21. Scaled content at non-integer ratios is untested (DRAW.C:180-221, 104-109; tests/t_draw.c): mutants with an 8-bit-fraction step and with a rounded-up step both pass. Add a test scaling rock_sprite[2] (and a test sprite whose last row and column are unique) to ~20 sizes (1, 2, 7, 24, 47, 76, 100, 191, 192 ...) comparing each pixel with rows[(2*j+1)*h/(2*b.h)][(2*i+1)*w/(2*b.w)]; and say in the DRAW.C comment that the step is rounded down so the last read cannot pass the end.
22. Worst-case cost: the report's "impossible" is unproven. Reviewer's simulation (2.88M frames, all levels): max 77,385 sprite pixels a frame; >=30k in 0.09% of frames. Loop is ~12-13 instructions a pixel, no divide/multiply/call. Say "rare: measured max about 77k" wherever the claim appears (report, comments, tour); no code change unless the DOS run shows drops (fallbacks: NEAR_Z 24, or skip objects nearer than the craft once large).
23. SPRITES.C:12-13 "what you see is what hits" is false (36-39% of a rock's box is see-through): superseded by item 19 (smaller hit boxes): make the comment match whatever the final rule is.
MINOR
24. tests/t_hud.c:140-141 duplicate check; tests/t_draw.c:146 near-vacuous (compare the count with the number of non-'.' characters).
25. DRAW.C comment slips: :133-135 mirror claim "to within a pixel for odd widths"; :100 "one divide" is two; :106-108 the error falls short, not past the end; :107 "320 times" is at most 192; :92 lane objects stay within ±64; :69-70 "for anything" -> "for anything WORLD.C makes".
26. DRAW.C:216 the ink table has 128 entries indexed by unsigned char: mask with & 127 (free) or say why it is safe.
27. docs/DESIGN.md:104-105 file table is stale (PALETTE.C, STARS.C, FONT.C, HUD.C now exist): update.
