# Rules every task of Starlane follows

Read docs/DESIGN.md first: it is the design and the plan. These rules bind every task.

- Repository /home/user/dosdev-game, branch claude/charming-turing-ul7ctz. Commit after your task; do not push; never touch main. End commit messages with:
  Co-Authored-By: Claude Fable 5.2 <noreply@anthropic.com>
  Claude-Session: https://claude.ai/code/session_011Cs9dvaa1tAXasDg8v3bug
- Never modify /home/user/DOSDev, /home/user/dosdev-editor, /home/user/dosdev-shell.
- The layer: copy GFX.H, GFX.C, Makefile and BUILD.BAT from /home/user/DOSDev/program/share/project-templates/gfx-blank/ (read its README.TXT and docs/USER-GUIDE.md "Graphics projects" in /home/user/DOSDev for how the layer is used and built; tests/gfx/GFXHOST.C and tests/test-gfx.sh there show how the examples are tested on Linux with a stand-in back end, which you may copy and adapt, saying so in SHARED.md). GFX.H and GFX.C stay byte-identical to DOSDev's; never edit them.
- Test first: write the test, see it fail for the right reason, implement, see it pass. Game rules are tested on Linux with gcc (-Wall -Wextra, sanitizers as DOSDev's tests use). Run the whole suite and both cross builds (GFX=vga and GFX=sdl3) before reporting, and report honest numbers.
- Cross compiler: add to PATH  /tmp/claude-0/-home-user-DOSDev/db314bde-0947-54b3-8dbb-de6ffb551c7d/scratchpad/real/payload/modules/djgpp-cross/linux/bin  (i586-pc-msdosdjgpp-gcc; its ar does not run here; strip may fail: tolerate it). SDL3 for DOS, for the sdl3 build: copy /tmp/claude-0/-home-user-DOSDev/db314bde-0947-54b3-8dbb-de6ffb551c7d/scratchpad/real/payload/modules/sdl3-dos/libs/SDL3 into the project's LIBS/SDL3 as DOSDev does for a graphics project (LIBS/ is not committed; say how to get it in README).
- No DOSBox-X for you: the controller runs the game in real DOS on a virtual screen. Say in your report what needs that run.
- The owner is learning C from this code. Every file is one lesson: a header comment says what the file teaches; comments say why, in plain short sentences; no comment may be untrue; no marketing words; no emoji. Keep each file under about 300 lines (the layer excepted).
- Do not dispatch subagents. Write your report to docs/records/task-N-report.md (what you built, tests and results, where you differed from the design and why, what needs a real DOS run, concerns) and commit it with your work. Reply with only: status (DONE / DONE_WITH_CONCERNS / BLOCKED), commit ids, one line of test results, concerns.
