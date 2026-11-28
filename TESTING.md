# Testing Starlane 0.1 by hand

`make test` checks the rules, the pictures, the sound and the save file
on Linux, but not how the game looks, sounds and feels, nor how fast it
runs on an old PC. These steps are for doing that on a real desktop:
Fedora with GNOME, and DOSDev 0.17 or later. Write down what you see at
each step marked **Note**; the list of what to send back is at the end.

## A. The package

1. Copy `dist/starlane-0.1.ddev` (or the one `make package` made) to the
   desktop computer.
2. Open DOSDev. Modules > Add a package, and pick the file. F3 on it
   first shows what is in it: the module `starlane`, version 0.1, *DOS
   programs*, giving E: and Docs. Add it.
   **Note:** any warning DOSDev gave.
3. Folders > Docs & sources: there is a `STARLANE` folder with
   `STARLANE.TXT` and `LICENSE`, and `sources/STARLANE` with the source.

## B. Starting it

4. Open the Workbench. Type `STARLANE` and press Enter, from D: (your
   projects) or any other folder. The title appears: STARLANE in large
   gold letters, the craft below it with its engine flickering, BEST 0,
   and "Enter to fly, Esc to leave", over moving stars.
   **Note:** anything that looks wrong: colours, letters, the craft.
5. Press Esc. You are back at the DOS prompt, in text mode, and the
   keyboard works.
6. In the DOS Toolkit, look for Starlane under Games. If it is there,
   Enter on it starts the game the same way (and Esc leaves it at a DOS
   prompt in E:\BIN). **Note:** whether it was there.

## C. Playing

7. Start it again and press Enter. A short tick sounds and a run starts:
   the craft low in the middle, rocks and green cells growing out of the
   distance, the score at the top left, BEST at the top right, the speed
   bar at the bottom.
8. Steer with the four arrows. The craft gathers speed and glides to a
   stop; it stays inside the screen. Fly through a cell: a rising blip,
   50 points more. Every 8.4 seconds the lane gets faster (two tones,
   and one more piece of the bar lights).
9. Press P: PAUSED, and everything stops, the tune too. P again goes on.
10. Press F: the frame time appears at the top left (ms a frame, the
    worst, frames a second). F again hides it. The score is not covered.
11. Press M: "Sound off" shows for a second near the bottom, below the
    craft even when the craft is at the bottom of the lane, and the game
    is silent. M again: "Sound on".
12. Let a rock hit you: a falling tone, and for as long as it lasts
    (about three quarters of a second) the scene stays still with the
    craft flashing, so you can see the rock that hit it; Enter does
    nothing then. Then GAME OVER with the score, NEW BEST (the first
    time), and the best. Enter goes to the title, which now shows the
    best. **Note:** did the hit look like a hit?
13. Press Esc during a run: it ends the run, as a hit would. Esc twice
    more leaves the game; nothing is left sounding.
14. Press Ctrl+C during a run, while a tone sounds: the game ends, DOS is
    back in text mode, and the speaker is silent.
    **Note:** after each of 13 and 14, whether any sound went on.
15. **Note,** in your own words, after a few runs:
    - Does it feel fair? When a rock hit you, did it look as if it
      touched the craft? Was there always a way through?
    - Is the speed right: the first level, the last (after a minute),
      and how fast the craft moves?
    - Is it fun for five minutes?
    - Are the tones pleasant, or grating? Which one, if any?

## D. The best score

16. Note your best, press Esc to leave, and type `STARLANE` again: the
    title shows the same best. Leave, and start it from another folder:
    still the same.
17. On Linux, in the Files app, look in your own copy of E:,
    `~/DOSDev/overlay/E/BIN`:
    `STARLANE.SAV` is there, two short lines. Delete it: the next start
    shows BEST 0.

## E. As an old PC

*Runs as* does not apply to a program started from the Workbench, so
for this the source is used as a project.

18. Copy the project into DOSDev's projects folder under a DOS-sized
    name, for example `~/DOSDev/projects/STARLANE` (from the package's
    Docs > sources, or a clone of the repository). It appears in
    Projects. Press F2 to build it.
19. F7, *Runs as*: about a 486DX2 at 66 MHz. Enter runs it. Press F and
    play a run to the third level or beyond. Watch the readout, above
    all when a large rock passes close to the craft.
    **Note:** ms a frame, the worst, and frames a second, as a 486.
20. The same as about a 386DX at 33 MHz.
    **Note:** the same three numbers, as a 386, and whether the game
    still plays at the same speed (the score climbs by about 71 a second
    at the first level), however few frames are drawn.
21. F7, *Runs as* full speed again; *Draws through*: SDL3 (it needs the
    project's `LIBS`, which a project made by DOSDev has: if it is
    missing, copy `LIBS` from any graphics project). Enter builds and
    runs it. It looks and plays the same, and is silent: no tones at
    all. **Note:** anything that differs, apart from the sound.

## What to send back

- DOSDev's version, and the notes from steps 2, 4, 6, 13, 14, 15, 19, 20
  and 21.
- Anything that looked wrong, with the step it was at.
- If you can, a photo or screenshot of the title and of a run.
