#!/bin/sh
# Checks the package "make package" made: starlane-VERSION.ddev, for
# DOSDev (Modules > Add a package). make package runs it.
#   sh tests/package.sh [FILE.ddev]
# It needs tar, gzip and sha256sum. Each check prints "ok" or "FAIL", as
# the other tests do.
set -u
P="$(cd "$(dirname "$0")/.." && pwd)"
VERSION="$(sed -n 's/^## \([0-9.]*\)$/\1/p' "$P/CHANGES.md" | head -n 1)"
PKG="${1:-$P/starlane-$VERSION.ddev}"
W="$(mktemp -d)"; trap 'rm -rf "$W"' EXIT
pass=0; failed=0
check() { # what command...
  what="$1"; shift
  if "$@"; then pass=$((pass + 1)); echo "  ok    $what"; else failed=$((failed + 1)); echo "  FAIL  $what"; fi
}
[ -f "$PKG" ] || { echo "package.sh: there's no $PKG (make package makes it)" >&2; exit 2; }

echo "The package ($(basename "$PKG"))"
# The version is the same everywhere it is written.
check "the version, $VERSION, is in the file's name" [ "$(basename "$PKG")" = "starlane-$VERSION.ddev" ]
check "STARLANE.TXT is for $VERSION" grep -q "^Version $VERSION\. " "$P/STARLANE.TXT"
check "README.md is for $VERSION" grep -q "^This is version $VERSION\b" "$P/README.md"
check "TESTING.md is for $VERSION" grep -q "^# Testing Starlane $VERSION by hand" "$P/TESTING.md"

# The archive: module.ini first, the checksums second, all in starlane/.
tar -tzf "$PKG" > "$W/list"
check "the first member is starlane/module.ini" [ "$(sed -n 1p "$W/list")" = starlane/module.ini ]
check "the second is starlane/package.sha256" [ "$(sed -n 2p "$W/list")" = starlane/package.sha256 ]
sed 1,2d "$W/list" > "$W/rest"
LC_ALL=C sort "$W/rest" > "$W/sorted"
check "the rest are in sorted order (a reproducible archive)" cmp -s "$W/rest" "$W/sorted"
out="$(awk '$0 !~ /^starlane\// || $0 ~ /(^|\/)\.\.(\/|$)/' "$W/list")"
check "every name stays inside starlane/ (not: $out)" [ -z "$out" ]
out="$(tar -tvzf "$PKG" | awk '{ c = substr($1, 1, 1) } c != "-" && c != "d"')"
check "only files and folders: no links or devices" [ -z "$out" ]
out="$(tar -tvzf "$PKG" | awk '$2 != "0/0" || ($1 != "-rw-r--r--" && $1 != "-rwxr-xr-x" && $1 != "drwxr-xr-x")')"
check "every member owned by 0/0, with mode 644, 755 or (folders) 755" [ -z "$out" ]
out="$(tar -tvzf "$PKG" | awk '{ print $4 " " $5 }' | sort -u)"
check "every member has the same time ($out)" [ "$(printf '%s\n' "$out" | wc -l)" -eq 1 ]
check "gzip kept no name or time of its own (gzip -n)" [ "$(od -An -tu1 -j4 -N4 "$PKG" | tr -d ' ')" = 0000 ]
# 8.3 names: every part of every path but the two that DOSDev itself
# names (module.ini, package.sha256); no dotfiles; no docs/records.
out="$(sed 's|^starlane/||; s|/$||' "$W/list" | grep -v '^module.ini$\|^package.sha256$' | tr '/' '\n' |
       grep -v '^$' | grep -Ev '^[^.]{1,8}(\.[^.]{1,3})?$' | sort -u | tr '\n' ' ')"
check "every name is 8.3, as DOS can show it (not: $out)" [ -z "$out" ]
check "no dotfiles, no docs/records, no LIBS, no dist" \
  sh -c "! grep -E '/\.|/records|/LIBS|/dist' '$W/list'"

mkdir "$W/x"; tar -xzf "$PKG" -C "$W/x"; M="$W/x/starlane"
check "the checksums match" sh -c "cd '$M' && sha256sum -c --quiet package.sha256 > /dev/null 2>&1"
(cd "$M" && find . -type f ! -name package.sha256 | sed 's|^\./||' | LC_ALL=C sort) > "$W/files"
sed 's/^[0-9a-f]*  //' "$M/package.sha256" | LC_ALL=C sort > "$W/listed"
check "package.sha256 lists every other file, and only those" cmp -s "$W/files" "$W/listed"

# module.ini and the DOS Toolkit's profile, word for word.
cat > "$W/want.ini" <<EOF
[module]
format = 1
id = starlane
name = Starlane $VERSION
category = dos-programs
description = Starlane, a small arcade game: fly along a lane of stars, steer round rocks, collect cells. E:\\BIN\\STARLANE.EXE; type STARLANE in the Workbench.
version = $VERSION
origin = yours
order = 60

[dosbox]
profile = starlane
template = profile.in
group = Games

[package]
contents = full
license = GPL version 2 or later
EOF
check "module.ini says what it should, line for line" cmp -s "$M/module.ini" "$W/want.ini"
cat > "$W/want.in" <<EOF
# NAME: Starlane $VERSION
# DESC: A small arcade game: steer round rocks along a lane of stars

[autoexec]
SET PATH=E:\\BIN;E:\\LINKS;Z:\\;Z:\\SYSTEM;Z:\\BIN;Z:\\DOS
E:
CD \\BIN
STARLANE
EOF
check "profile.in starts STARLANE from E:\\BIN, with E:\\BIN (and CWSDPMI) on the PATH" \
  cmp -s "$M/profile.in" "$W/want.in"

# What it holds, and that it is the repository's.
E="$M/drive-e/BIN/STARLANE.EXE"
check "STARLANE.EXE is on E:\\BIN (drive-e/BIN), and nothing else is on E:" \
  [ -f "$E" -a "$(find "$M/drive-e" -type f | wc -l)" -eq 1 ]
check "STARLANE.EXE is a DOS program (MZ)" [ "$(head -c 2 "$E")" = MZ ]
check "...built for the hardware, not SDL3 (no SDL in it)" sh -c "! grep -q 'SDL_Init' '$E'"
check "CWSDPMI is not in the package (DOSDev has it on E:\\BIN)" \
  sh -c "! grep -qi cwsdpmi '$W/list'"
check "the manual and the licence are in Docs (docs/STARLANE)" \
  sh -c "cmp -s '$M/docs/STARLANE/STARLANE.TXT' '$P/STARLANE.TXT' && cmp -s '$M/docs/STARLANE/LICENSE' '$P/LICENSE'"
S="$M/docs/sources/STARLANE"
bad=""
for f in $(cd "$P" && ls *.C *.H) Makefile BUILD.BAT project.ini README.md SHARED.md LICENSE STARLANE.TXT \
         CHANGES.md TESTING.md docs/DESIGN.md TOUR.md $(cd "$P" && ls tests/*); do
  cmp -s "$S/$f" "$P/$f" || bad="$bad $f"
done
check "the source in Docs > sources is the repository's, file for file (not:$bad)" [ -z "$bad" ]
n="$(find "$S" -type f | wc -l)"; want="$(cd "$P" && ls *.C *.H tests/* | wc -l)"
want=$((want + 11))
check "...and nothing else ($n files)" [ "$n" -eq "$want" ]
check "BUILD.BAT and STARLANE.TXT keep their CR LF line ends" \
  sh -c "grep -q \"\$(printf '\r')\$\" '$S/BUILD.BAT' && grep -q \"\$(printf '\r')\$\" '$S/STARLANE.TXT'"

# The manual: plain ASCII, 78 columns at most, CR LF.
check "STARLANE.TXT is plain ASCII, CR LF, at most 78 columns" \
  awk 'BEGIN { ok = 1 } !/\r$/ || length($0) - 1 > 78 || /[^\t\r -~]/ { ok = 0 } END { exit !ok }' "$P/STARLANE.TXT"

# The source in the package must be a project that works on its own: a
# copy of it passes its tests, and, with the cross compiler, builds the
# same package again, byte for byte. (Inside that copy, package.sh is
# told not to do this a second time.)
if [ -z "${STARLANE_INNER:-}" ]; then
  cp -r "$S" "$W/copy"
  check "a copy of the packaged source passes its own tests (make test there)" \
    sh -c "make -s -C '$W/copy' test > '$W/copy.log' 2>&1"
  if command -v i586-pc-msdosdjgpp-gcc > /dev/null 2>&1; then
    check "...and builds the same package again, byte for byte (make package there)" \
      sh -c "STARLANE_INNER=1 make -s -C '$W/copy' package > '$W/copy2.log' 2>&1 && cmp -s '$W/copy/starlane-$VERSION.ddev' '$PKG'"
  else
    echo "  (the cross compiler is not on the PATH: the copy's own package was not built)"
  fi
fi

echo
echo "package.sh: $pass passed, $failed failed"
[ "$failed" = 0 ]
