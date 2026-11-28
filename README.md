# Starlane

A small arcade game for DOS, in 320x200 with 256 colours. You fly into
the screen along a lane of stars, steer around rocks and collect energy
cells; the lane gets faster, and one hit ends the run. It is written in
C99 for DJGPP, on DOSDev's graphics layer, and every file is written to
be read as a lesson: `TOUR.md` is the course.

This is version 0.1. `STARLANE.TXT` is the manual (keys, scoring,
levels, sound, the best score), `CHANGES.md` says what is in it, and
`docs/DESIGN.md` has the design and the plan it was built to.

## What it looks like

There is no screenshot yet. On a dark blue sky, white and pale blue
stars stream outwards from the middle; a grey-blue craft with red stripes
and a flickering engine flame sits low in the middle, while grey, lumpy
rocks and green energy cells grow out of the distance towards it, with
the score in white at the top left and the best in gold at the top right.

## Building

From Linux, with DOSDev's DJGPP cross compiler (`i586-pc-msdosdjgpp-gcc`)
on the PATH, as it is in DOSDev's Terminal (Tools > Terminal):

```sh
make              # STARLANE.EXE, drawing with the PC's own hardware (VGA)
make GFX=sdl3     # STARLANE.EXE, drawing through SDL3
make test         # the tests, on Linux with the system's GCC
make package      # starlane-0.1.ddev, the package for DOSDev
make clean        # removes what the build made
```

`make` does not notice a change of `GFX` on its command line: run
`make clean` before switching between the two.

The SDL3 build needs SDL3 for DOS in `LIBS/SDL3`. It isn't kept in git,
because each copy of a project in DOSDev has its own. DOSDev makes one
for every graphics project when SDL3 is there (its `sdl3-dos` module):
make any graphics project with New project, and copy its `LIBS` folder
into this one, so that `LIBS/SDL3/LIB/libSDL3.a` exists. The hardware
build needs nothing else.

In DOS, with DJGPP (DOSDev's Workbench): `BUILD`, or `BUILD SDL3`.

`STARLANE.EXE` needs a DPMI server, as every DJGPP program does:
CWSDPMI is on E:\BIN in DOSDev.

## As a DOSDev project

The folder is a DOSDev project as it is: `project.ini` says how it is
built (`make`, on Linux), what it makes (`STARLANE.EXE`) and how it runs.
Clone or copy it into `~/DOSDev/projects` under a DOS-sized name:

```sh
git clone <this repository> ~/DOSDev/projects/STARLANE
```

Then it is in DOSDev's Projects: F2 builds it, Enter runs it in the
Workbench, F7 changes its settings (*Runs as* a 386 or a 486, *Draws
through* the hardware or SDL3; SDL3 needs `LIBS`, above), F4 edits it.

## The package

`make package` builds `starlane-0.1.ddev` in DOSDev's package format
(DOSDev's `docs/PACKAGES.md`): a module `starlane` that puts
`STARLANE.EXE` in `E:\BIN`, so typing `STARLANE` in the Workbench starts
it, gives it an entry under Games in the DOS Toolkit, and puts the manual
in Docs and the source in Docs > sources. Add it with Modules > Add a
package. `tests/package.sh` checks it. `dist/` holds a built copy.

## Testing

```sh
make test
```

This runs `tests/run.sh` on Linux with the system's GCC, under the
address and undefined-behaviour sanitizers, and, when the package has
been built, `tests/package.sh`. It needs no DOS and no cross compiler.
`TOUR.md` ("The tests") says how the tests work and how to add one.
`TESTING.md` is the list of checks to make by hand, on a real desktop.

## The files, in reading order

Each file is one lesson. `TOUR.md` takes them in this order:

| File | Lesson |
| --- | --- |
| `FIXED.H` | Fixed-point numbers: fractions without floats |
| `RNG.H`, `RNG.C` | A random number generator you can read, and why a seed matters |
| `MAIN.C` | The game loop, fixed time steps, and the game as three states |
| `WORLD.H`, `WORLD.C` | The rules: the craft, the rocks, collision, fairness, score |
| `PALETTE.C` | 256 colours laid out so that shading is an addition |
| `SPRITES.H`, `SPRITES.C` | Pictures written as text, and hit boxes |
| `DRAW.H`, `DRAW.C` | Perspective, and a picture drawn at any size |
| `STARS.C` | A starfield: perspective with nothing but points |
| `FONT.C` | A font is more sprites |
| `HUD.C` | The painter's order, the score, and the screens |
| `SOUND.H`, `SOUND.C` | The PC speaker, from the ports up |
| `TUNES.C` | The tunes, as a table of notes |
| `SAVE.H`, `SAVE.C` | Writing and reading a small file safely |
| `tests/` | The rules replayed from a fixed seed; drawing checked pixel by pixel; `GFXHOST.C` and `SPKHOST.C` stand in for the screen and the speaker |
| `GFX.H`, `GFX.C` | DOSDev's graphics layer, unchanged |

## Licence

GPL version 2 or later: see `LICENSE`. `GFX.H`, `GFX.C`, the Makefile's
and `BUILD.BAT`'s starting point and `tests/GFXHOST.C` come from DOSDev,
whose templates are free for any use: `SHARED.md` lists them.
