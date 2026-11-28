#!/bin/sh
# Starlane's tests, on Linux with the system's GCC: make test, or
#   sh tests/run.sh
#
# Each tests/t_*.c is a program: it is compiled with the game's files it
# needs, under the address and undefined-behaviour sanitizers, run, and
# its "ok" and "FAIL" lines counted. t_main.c runs the whole program, so
# it is built with GFX.C whose back end is swapped for tests/GFXHOST.C
# (DOSDev's test back end), the way DOSDev tests its graphics examples.
# t_world.c and t_rules.c include WORLD.C (by way of tests/world.h), so
# they can set up scenes in its variables; they need only RNG.C besides.
set -u
P="$(cd "$(dirname "$0")/.." && pwd)"; W="$(mktemp -d)"; trap 'rm -rf "$W"' EXIT
pass=0; failed=0
ok()  { pass=$((pass + 1)); echo "  ok    $*"; }
bad() { failed=$((failed + 1)); echo "  FAIL  $*"; }
CC="gcc -std=gnu99 -g -O1 -Wall -Wextra -Werror -fsanitize=address,undefined -fno-sanitize-recover=all -I$P -I$P/tests"

# test_c NAME FILES...: build tests/NAME.c with FILES, run it, count.
test_c() {
  name="$1"; shift
  if ! $CC -o "$W/$name" -x c "$P/tests/$name.c" "$@" -x none -lm > "$W/$name.log" 2>&1; then
    bad "$name.c builds with no warning"; sed 's/^/        /' "$W/$name.log"; return
  fi
  out="$(cd "$W" && timeout 60 "./$name" 2>&1)"; rc=$?
  echo "$out"
  pass=$((pass + $(printf '%s\n' "$out" | grep -c '^  ok ')))
  failed=$((failed + $(printf '%s\n' "$out" | grep -c '^  FAIL ')))
  [ "$rc" -le 1 ] || bad "$name ran to the end (it stopped with status $rc)"
}

echo "The layer and the build"
# GFX.H and GFX.C must stay DOSDev 0.17.2's, byte for byte (SHARED.md).
sums="e091b3f1a7ea90d56ac9559902f9574a8974e4babc4cc4f440c8be22bb4ac32f  GFX.H
0b48c265d961f650eeb53451b01ab74c528265784ad4e379d28920943a289336  GFX.C"
if (cd "$P" && printf '%s\n' "$sums" | sha256sum -c --quiet) > /dev/null 2>&1; then
  ok "GFX.H and GFX.C are DOSDev 0.17.2's, unchanged"
else
  bad "GFX.H and GFX.C are DOSDev 0.17.2's, unchanged"
fi
# The host GFX.C: the lines from "#if defined(GFX_SDL3)" to the
# "#endif /* GFX_SDL3 */" become one #include of the test back end.
awk '/^#if defined\(GFX_SDL3\)/ && !cut { cut = 1; done = 1; print "#include \"GFXHOST.C\""; next }
     cut && /^#endif \/\* GFX_SDL3 \*\// { cut = 0; next }
     !cut { print } END { exit !(done && !cut) }' "$P/GFX.C" > "$W/GFX.C" \
  && ok "GFX.C's back end can be swapped for the test one" \
  || bad "GFX.C's back end can be swapped for the test one"
if gcc -std=c99 -pedantic -Wall -Wextra -Werror -fsyntax-only -I"$P" -x c "$P/MAIN.C" "$P/RNG.C" "$P/WORLD.C" "$P/DRAW.C" > "$W/c99.log" 2>&1; then
  ok "the game's own files are plain C99, no warning"
else
  bad "the game's own files are plain C99, no warning"; sed 's/^/        /' "$W/c99.log"
fi

# Through SDL3, each file that includes GFX.H gets SDL3's main() unless
# it defines SDL_MAIN_NOIMPL first. MAIN.C alone may have it.
missing=""
for f in "$P"/*.C; do
  case "$(basename "$f")" in MAIN.C|GFX.C) continue ;; esac
  grep -q '#include "GFX.H"' "$f" || continue
  awk '/#define SDL_MAIN_NOIMPL/ { d = 1 } /#include "GFX.H"/ { exit !d }' "$f" || missing="$missing $(basename "$f")"
done
[ -z "$missing" ] && ok "every file but MAIN.C defines SDL_MAIN_NOIMPL before GFX.H" \
  || bad "every file but MAIN.C defines SDL_MAIN_NOIMPL before GFX.H (not:$missing)"
# DOS wants CR LF, and its command line holds 126 characters.
awk '!/\r$/ { bad = 1 } length($0) - 1 > 126 { bad = 1 } END { exit bad }' "$P/BUILD.BAT" \
  && ok "BUILD.BAT has DOS line ends, every line under 127 characters" \
  || bad "BUILD.BAT has DOS line ends, every line under 127 characters"

test_c t_fixed
test_c t_rng "$P/RNG.C"
test_c t_world "$P/RNG.C"
test_c t_rules "$P/RNG.C"
# GFXHOST.C is found beside the host GFX.C, in $W; GFX.H in the project.
cp "$P/tests/GFXHOST.C" "$W/"
test_c t_main "$W/GFX.C" "$P/RNG.C" "$P/WORLD.C" "$P/DRAW.C"

echo
echo "$pass passed, $failed failed"
[ "$failed" = 0 ]
