# Starlane, built from Linux with DOSDev's DJGPP cross compiler. Adapted
# from DOSDev's graphics template (free for any use; SHARED.md says what
# changed). In DOSDev's Terminal:
#   make              STARLANE.EXE, for the back end GFX names below
#   make GFX=sdl3     the same, through SDL3, for one build
#   make test         the tests, on Linux with the system's GCC (tests/run.sh),
#                     and the package's checks when it is there
#   make package      starlane-0.1.ddev, the package for DOSDev (Modules > Add
#                     a package), checked by tests/package.sh
#   make clean        removes STARLANE.EXE (and STARLANE.exe: see below)
#
# make GFX=sdl3 after a build for the hardware: run make clean first, as
# the name of the back end is not something make can see has changed.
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
> if [ -f $(DDEV) ]; then sh tests/package.sh; fi

# The cross compiler's last step (stubify) also writes STARLANE.exe,
# with a small ".exe". In DOS the two names are one file; on Linux they
# are two, so clean removes both.
clean:
> rm -f STARLANE.EXE STARLANE.exe
> rm -rf build

# ---- The package -----------------------------------------------------------
# The version is CHANGELOG.md's first entry ("## 0.1"); the files in the
# package carry the first date written in it.
VERSION := $(shell sed -n 's/^## \([0-9.]*\)$$/\1/p' CHANGELOG.md | head -n 1)
DATE    := $(shell grep -o -m 1 '[0-9]\{4\}-[0-9][0-9]-[0-9][0-9]' CHANGELOG.md | head -n 1)
DDEV    = starlane-$(VERSION).ddev
STRIP   = i586-pc-msdosdjgpp-strip
# The source, as the package's docs hold it: the names DOS can show (8.3).
# CHANGELOG.md is CHANGES.md there; dotfiles, docs/records, LIBS and
# dist are left out.
PKGSRC  = $(SRC) $(HDR) Makefile BUILD.BAT project.ini README.md SHARED.md LICENSE STARLANE.TXT \
          TESTING.md docs/DESIGN.md $(wildcard TOUR.md) $(wildcard tests/*)
PKGDIR  = build/ddev/starlane

# The .ddev, as DOSDev's docs/PACKAGES.md (section 7) makes one by hand: a
# gzip tar of one folder, starlane/, with module.ini first and
# package.sha256 (the SHA-256 of every other file) second. STARLANE.EXE
# goes on E:\BIN, so typing STARLANE in the Workbench starts it; the
# manual and licence in Docs, the source in Docs > sources; profile.in
# gives it an entry in the DOS Toolkit, under Games. The names are
# sorted, and owners, modes and times fixed, so two builds of the same
# files give the same bytes. The package holds STARLANE.EXE without its
# debugging information; if strip can't run, as it is, and make says so.
package: $(DDEV)
> sh tests/package.sh
> @echo "$(DDEV) is ready: add it with Modules > Add a package."

$(DDEV): STARLANE.EXE $(PKGSRC) CHANGELOG.md
> test "$(GFX)" = vga || { echo "make package: the package is built for the hardware (GFX = vga)"; exit 1; }
> rm -rf build/ddev $@
> mkdir -p $(PKGDIR)/drive-e/BIN $(PKGDIR)/docs/STARLANE $(PKGDIR)/docs/sources/STARLANE
> printf '%s\n' '[module]' 'format = 1' 'id = starlane' 'name = Starlane $(VERSION)' 'category = dos-programs' \
    'description = Starlane, a small arcade game: fly along a lane of stars, steer round rocks, collect cells. E:\BIN\STARLANE.EXE; type STARLANE in the Workbench.' \
    'version = $(VERSION)' 'origin = yours' 'order = 60' '' \
    '[dosbox]' 'profile = starlane' 'template = profile.in' 'group = Games' '' \
    '[package]' 'contents = full' 'license = GPL version 2 or later' > $(PKGDIR)/module.ini
> printf '%s\n' '# NAME: Starlane $(VERSION)' '# DESC: A small arcade game: steer round rocks along a lane of stars' '' \
    '[autoexec]' 'SET PATH=E:\BIN;E:\LINKS;Z:\;Z:\SYSTEM;Z:\BIN;Z:\DOS' 'E:' 'CD \BIN' 'STARLANE' > $(PKGDIR)/profile.in
> cp STARLANE.EXE $(PKGDIR)/drive-e/BIN/STARLANE.EXE
> if $(STRIP) $(PKGDIR)/drive-e/BIN/STARLANE.EXE 2>/dev/null; then :; else cp STARLANE.EXE $(PKGDIR)/drive-e/BIN/STARLANE.EXE; echo "strip did not run: the package holds STARLANE.EXE with its debugging information."; fi
> cp STARLANE.TXT LICENSE $(PKGDIR)/docs/STARLANE/
> tar -cf - $(PKGSRC) | (cd $(PKGDIR)/docs/sources/STARLANE && tar -xf -)
> cp CHANGELOG.md $(PKGDIR)/docs/sources/STARLANE/CHANGES.md
> cd build/ddev && find starlane -type d -exec chmod 755 {} + && find starlane -type f -exec chmod 644 {} + && find starlane -name '*.sh' -exec chmod 755 {} +
> cd $(PKGDIR) && find . -type f ! -name package.sha256 | sed 's|^\./||' | LC_ALL=C sort | xargs sha256sum > package.sha256
> cd build/ddev && { echo starlane/module.ini; echo starlane/package.sha256; find starlane ! -path starlane ! -path starlane/module.ini ! -path starlane/package.sha256 | LC_ALL=C sort; } > files.list
> cd build/ddev && tar --no-recursion --format=ustar --owner=0 --group=0 --numeric-owner --mtime='$(DATE) 00:00:00 UTC' -cf - -T files.list | gzip -n -9 > starlane.part
> mv build/ddev/starlane.part $@
> rm -rf build

.PHONY: test clean package
