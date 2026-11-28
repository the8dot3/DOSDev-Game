/* check.h - the smallest test harness that does the job.
 *
 * Lesson: a test is a program that runs some code and checks what came
 * out. CHECK(what, condition) prints "  ok    what" when the condition is
 * true and "  FAIL  what" when it is not, and counts both. At the end,
 * check_done() gives 0 when nothing failed, so main can return it as
 * the program's exit status: 0 means success to the shell.
 *
 * tests/run.sh counts the ok and FAIL lines of every test program. The
 * shape is the one DOSDev's own tests use (its tests/gfx/check.h).
 */
#ifndef CHECK_H
#define CHECK_H
#include <stdio.h>

static int check_passed, check_failed;

/* A macro, not a function, so the condition can be any expression. The
 * fflush makes each line appear before a crash, if one follows. */
#define CHECK(what, cond)                                                  \
    ((cond) ? (check_passed++, printf("  ok    %s\n", what))              \
            : (check_failed++, printf("  FAIL  %s\n", what)),             \
     fflush(stdout))

static int check_done(void)
{
    (void)check_passed;
    return check_failed != 0;
}

#endif
