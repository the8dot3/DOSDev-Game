# What Starlane shares with DOSDev

Starlane is built on DOSDev's graphics layer. These files came from
DOSDev 0.17.2. DOSDev's graphics templates are free for any use, so they
may be copied into a GPL program like this one.

| File | From DOSDev | Changed? |
| --- | --- | --- |
| `GFX.H` | `program/share/project-templates/gfx-blank/GFX.H` | No. Byte for byte the same. |
| `GFX.C` | `program/share/project-templates/gfx-blank/GFX.C` | No. Byte for byte the same. |
| `Makefile` | `program/share/project-templates/gfx-blank/Makefile` | Adapted (below). |
| `BUILD.BAT` | `program/share/project-templates/gfx-blank/BUILD.BAT` | Adapted (below). |
| `tests/GFXHOST.C` | `tests/gfx/GFXHOST.C` | No. Byte for byte the same. |

The layer files must stay unchanged: a fix belongs in DOSDev, and then
both files are copied again. `make test` checks their SHA-256 sums:

```
e091b3f1a7ea90d56ac9559902f9574a8974e4babc4cc4f440c8be22bb4ac32f  GFX.H
0b48c265d961f650eeb53451b01ab74c528265784ad4e379d28920943a289336  GFX.C
```

`.gitattributes` keeps git from changing their line ends.

## How the Makefile differs from the template's

- It builds `STARLANE.EXE`, not `MAIN.EXE`.
- It compiles the `.C` files in the project folder only, not in its
  subfolders, because `tests/` holds Linux test programs. (The template
  takes every `.C` file below the folder.)
- It has `make test`, which runs `tests/run.sh`.
- `make clean` also removes `STARLANE.exe`: the cross compiler's last
  step (`stubify`) writes that second file beside `STARLANE.EXE` on
  Linux, where the two names are not the same file.
- The `GFX = vga` line and the SDL3 part are the template's, word for word.

## How BUILD.BAT differs from the template's

- It builds `STARLANE.EXE`.
- It writes `-oSTARLANE.EXE`, with no space, because the SDL3 line would
  otherwise be 127 characters long, one more than DOS's command line holds.
  GCC reads `-oNAME` the same as `-o NAME`.

## The test back end

`tests/GFXHOST.C` is DOSDev's stand-in back end for the layer: it draws
into memory on Linux, plays keys from a script, keeps every frame shown,
and has a clock that moves 16 ms a frame. `tests/run.sh` builds a copy of
`GFX.C` with its back end swapped for this file, the way DOSDev's
`tests/test-gfx.sh` does, so the rest of `GFX.C` runs in the tests as it
is. `tests/check.h` is Starlane's own, in the shape of DOSDev's.
