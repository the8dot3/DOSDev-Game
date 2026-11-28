@ECHO OFF
REM Starlane: built in DOS with DJGPP (in the Workbench). Adapted from
REM DOSDev's graphics template (free for any use; see SHARED.md).
REM BUILD draws with the PC's own hardware; BUILD SDL3 with SDL3, from LIBS.
IF "%1"=="SDL3" GOTO SDL3
IF "%1"=="sdl3" GOTO SDL3
gcc -Wall -g -O2 -oSTARLANE.EXE -x c *.C -x none -lm
GOTO END
:SDL3
IF NOT EXIST LIBS\SDL3\LIB\LIBSDL3.A GOTO NOLIB
gcc -Wall -g -O2 -DGFX_SDL3 -ILIBS/SDL3/INCLUDE -oSTARLANE.EXE -x c *.C -x none -LLIBS/SDL3/LIB -lSDL3 @LIBS/SDL3/LINK.RSP -lm
GOTO END
:NOLIB
ECHO LIBS/SDL3 is missing: copy LIBS from an SDL3 project, or build with BUILD alone.
:END
