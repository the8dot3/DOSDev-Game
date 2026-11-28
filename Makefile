# Starlane, built from Linux with DOSDev's DJGPP cross compiler. Adapted
# from DOSDev's graphics template (free for any use; SHARED.md says what
# changed). In DOSDev's Terminal:
#   make              STARLANE.EXE, for the back end GFX names below
#   make GFX=sdl3     the same, through SDL3, for one build
#   make test         the tests, on Linux with the system's GCC (tests/run.sh)
#   make clean        removes STARLANE.EXE (and STARLANE.exe: see below)
#
# GFX chooses the back end GFX.C draws with:
#   vga   the PC's own hardware: VGA, or VESA for true colour. Needs nothing.
#   sdl3  SDL3, from this project's LIBS/SDL3 (GFX = SDL3 works too).
GFX = vga

# Every .C file in this folder (not its subfolders: tests/ holds Linux
# programs) is compiled, as C, into STARLANE.EXE. GCC takes .C for C++,
# so -x c says the source is C.
.RECIPEPREFIX = >
CC     = i586-pc-msdosdjgpp-gcc
CFLAGS = -Wall -g -O2 -I.
LDLIBS = -lm
SRC    = $(sort $(shell find . -maxdepth 1 -type f -iname '*.c' -printf '%P\n'))
HDR    = $(shell find . -maxdepth 1 -type f -iname '*.h' -printf '%P\n')

# For SDL3: its headers and library. LINK.RSP lists the other libraries
# it needs (it may be empty).
ifneq ($(filter sdl3 SDL3,$(GFX)),)
LIB    = LIBS/SDL3
CFLAGS += -DGFX_SDL3 -I$(LIB)/INCLUDE
LDLIBS = -L$(LIB)/LIB -lSDL3 @$(LIB)/LINK.RSP -lm
ifneq ($(MAKECMDGOALS),clean)
ifeq ($(wildcard $(LIB)/LIB/libSDL3.a),)
$(error LIBS/SDL3 is missing: copy LIBS from an SDL3 project, or set GFX = vga in the Makefile)
endif
endif
endif

STARLANE.EXE: $(SRC) $(HDR) Makefile
> $(CC) $(CFLAGS) -o STARLANE.EXE -x c $(SRC) -x none $(LDLIBS)

test:
> sh tests/run.sh

# The cross compiler's last step (stubify) also writes STARLANE.exe,
# with a small ".exe". In DOS the two names are one file; on Linux they
# are two, so clean removes both.
clean:
> rm -f STARLANE.EXE STARLANE.exe

.PHONY: test clean
