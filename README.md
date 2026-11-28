# Starlane

A small arcade game for DOS, in 320x200 with 256 colours. You fly into
the screen along a lane of stars, steer around rocks and collect energy
cells. It is written in C99 for DJGPP, on DOSDev's graphics layer, and
every file is written to be read as a lesson.

This is version 0.1, in progress: the loop, the clock, the three screens
and the starfield work; the rules, the pictures, sound and the best score
come next. `docs/DESIGN.md` has the design and the plan.

## Building

From Linux, with DOSDev's DJGPP cross compiler (`i586-pc-msdosdjgpp-gcc`)
on the PATH, as it is in DOSDev's Terminal:

```sh
make              # STARLANE.EXE, drawing with the PC's own hardware (VGA)
make GFX=sdl3     # STARLANE.EXE, drawing through SDL3
```

In DOS, with DJGPP (DOSDev's Workbench): `BUILD`, or `BUILD SDL3`.

The SDL3 build needs SDL3 for DOS in `LIBS/SDL3`. It isn't kept in git.
Copy the `LIBS` folder of any SDL3 or graphics project DOSDev has made
(DOSDev puts a copy of its SDL3 there), so that `LIBS/SDL3/LIB/libSDL3.a`
exists. The hardware build needs nothing else.

`STARLANE.EXE` needs a DPMI server, as every DJGPP program does:
CWSDPMI is on E: in DOSDev.

## Testing

```sh
make test
```

This runs `tests/run.sh` on Linux with the system's GCC, under the
address and undefined-behaviour sanitizers: fixed point, the random
number generator, the step bank, and the whole loop played on DOSDev's
in-memory test back end. It needs no DOS and no cross compiler.

## Keys

Enter starts a run from the title. Esc leaves from the title, and ends a
run while playing. P pauses. F shows the frame time.

## Licence

GPL version 2 or later: see `LICENSE`. `SHARED.md` lists the files that
came from DOSDev, and they are free for any use.
