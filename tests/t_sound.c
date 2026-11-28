/* t_sound.c - checks SOUND.C: the tunes, stepped, as calls to the
 * speaker.
 *
 * Lesson: there is no speaker on Linux, so the test build of SOUND.C
 * writes down each call that would reach one (spk_freq and spk_off),
 * with the step it came at. A test plays a tune, steps it, and compares
 * what was written down with what should have been, call for call.
 */
#include <signal.h>
#include <string.h>
#include <stdlib.h>
#include <sys/wait.h>
#include <unistd.h>
#include "check.h"
#include "../SOUND.H"
#include "SPKHOST.H"

/* The calls written down since the last clear(), as text: "440@0
 * 660@2 off@5" is 440 Hz at step 0, 660 at step 2, off at step 5.
 * Steps are counted from clear(). */
static long base;
static char said[4096];

static void clear(void)
{
    spk_count = 0;
    base = spk_steps;
}

static const char *calls(void)
{
    int i, n = 0;
    said[0] = 0;
    for (i = 0; i < spk_count && i < SPK_KEPT && n < (int)sizeof said - 32; i++) {
        if (spk_calls[i].hz)
            n += snprintf(said + n, sizeof said - n, "%s%d@%ld", n ? " " : "",
                          spk_calls[i].hz, spk_calls[i].step - base);
        else
            n += snprintf(said + n, sizeof said - n, "%soff@%ld", n ? " " : "",
                          spk_calls[i].step - base);
    }
    return said;
}

static void steps(int n)
{
    while (n-- > 0)
        sound_step();
}

/* A stand-in for the layer's signal handler (GFX.C): it notes that it
 * ran, and whether the speaker was already off by then. */
static volatile int layer_ran, off_first;
static void layer_handler(int sig)
{
    (void)sig;
    layer_ran++;
    off_first = spk_count > 0 && spk_calls[spk_count - 1].hz == 0;
}

/* A child process that sounds a note and then ends, by a crash (SIGILL)
 * or by exit(), while the test build writes every port write it makes
 * into a pipe (spk_trace_fd). Its memory is gone when it ends; the
 * pipe's bytes are not. */
static int trace[2];
static const Note one[] = { { 440, 9 }, { 0, 0 } };

static pid_t child_with_trace(int crash)
{
    pid_t child;
    if (pipe(trace) != 0)
        return -1;
    child = fork();
    if (child == 0) {
        close(trace[0]);
        spk_trace_fd = trace[1];
        sound_done();                   /* as a new program: nothing set up yet */
        sound_init();
        sound_play(one);
        if (crash)
            raise(SIGILL);
        exit(0);                        /* sound_done is not called by hand */
    }
    close(trace[1]);
    return child;
}

/* 1 if the child's port writes sounded a note and the last of them
 * switched the speaker off. */
static int trace_ends_silent(void)
{
    unsigned char b[512];
    int n = 0, r, sounded = 0, last61 = -1, i;
    while (n < (int)sizeof b && (r = (int)read(trace[0], b + n, sizeof b - n)) > 0)
        n += r;
    close(trace[0]);
    for (i = 0; i + 1 < n; i += 2)
        if (b[i] == 0x61) {
            last61 = b[i + 1];
            sounded |= (last61 & 3) == 3;
        }
    return sounded && last61 >= 0 && (last61 & 3) == 0;
}

static const Note three[] = { { 440, 2 }, { 660, 3 }, { 880, 1 }, { 0, 0 } };
static const Note rest[]  = { { 440, 1 }, { 0, 2 }, { 440, 1 }, { 0, 0 } };
static const Note other[] = { { 523, 4 }, { 0, 0 } };
static const Note low[]   = { { 10, 2 }, { 440, 1 }, { 0, 0 } };

int main(void)
{
    int i, j, lowest = 1 << 30, highest = 0, all_short = 1;
    char want[200];

    printf("The speaker (SOUND.C, test build)\n");
    sound_init();
    sound_on(1);
    CHECK("sound is on after sound_on(1)", sound_enabled());

    clear();
    sound_play(three);
    steps(8);
    /* A tune started between steps: the first step after it is the one
     * it started in, so each note lasts its steps after that one. */
    CHECK("three notes of 2, 3 and 1 steps: 440 at once, 660 after 3 steps, 880 after 6, off after 7",
          !strcmp(calls(), "440@0 660@3 880@6 off@7"));

    clear();
    sound_play(rest);
    steps(6);
    CHECK("a rest silences the speaker for its steps", !strcmp(calls(), "440@0 off@2 440@4 off@5"));

    clear();
    sound_play(three);
    steps(1);
    sound_play(other);
    steps(6);
    CHECK("a new tune replaces the old one at once, and lasts all its steps", !strcmp(calls(), "440@0 523@1 off@6"));

    clear();
    sound_play(three);
    steps(1);
    sound_on(0);
    CHECK("sound_on(0) silences at once", !strcmp(calls(), "440@0 off@1"));
    CHECK("...and sound_enabled() says so", !sound_enabled());
    sound_play(other);
    steps(10);
    CHECK("...and nothing sounds while off, played or stepped", !strcmp(calls(), "440@0 off@1"));
    sound_on(1);
    steps(10);
    CHECK("turning it on again does not bring back a stale note", !strcmp(calls(), "440@0 off@1"));
    sound_play(other);
    CHECK("...and a new tune plays", !strcmp(calls(), "440@0 off@1 523@21"));
    steps(4);

    clear();
    sound_play(three);
    steps(3);                 /* 660 has just begun, all 3 of its steps to go */
    sound_pause(1);
    steps(5);                 /* MAIN.C runs no steps while paused, but if it did */
    sound_pause(0);
    steps(3);
    CHECK("pause silences the note; resume sounds it again and goes on where it was",
          !strcmp(calls(), "440@0 660@3 off@3 660@8 880@11"));

    clear();
    sound_play(three);
    sound_done();
    CHECK("sound_done silences the speaker", spk_count == 2 && spk_calls[1].hz == 0);
    sound_done();
    CHECK("...and a second sound_done is harmless: one more off, nothing else",
          spk_count == 3 && spk_calls[2].hz == 0);
    steps(5);
    CHECK("...and the tune it cut does not go on", spk_count == 3);
    sound_init();

    printf("Every way out (SOUND.C's signal handlers)\n");
    sound_done();
    signal(SIGINT, layer_handler);      /* as gfx_open leaves it */
    sound_init();
    sound_play(three);
    layer_ran = 0;
    raise(SIGINT);                      /* Ctrl+C */
    CHECK("Ctrl+C: the speaker is silenced, then the handler that was there runs",
          layer_ran == 1 && off_first);
    CHECK("...and that handler is put back in its place",
          signal(SIGINT, SIG_DFL) == layer_handler);
    sound_init();
    sound_done();
    CHECK("sound_done puts back the handlers it found, as gfx_close does",
          signal(SIGINT, SIG_DFL) == SIG_DFL);
    signal(SIGINT, SIG_IGN);            /* a program started with Ctrl+C ignored */
    sound_init();
    sound_play(three);
    raise(SIGINT);
    CHECK("Ctrl+C when it was ignored before: the speaker is silenced, and the program goes on",
          spk_count > 0 && spk_calls[(spk_count - 1) % SPK_KEPT].hz == 0);
    CHECK("...and it is still ignored", signal(SIGINT, SIG_DFL) == SIG_IGN);
    sound_done();
    signal(SIGINT, SIG_DFL);
    {
        int status = 0;
        pid_t child = child_with_trace(1);
        CHECK("a crash (SIGILL, which the layer doesn't catch) still ends the program as a crash",
              child > 0 && waitpid(child, &status, 0) == child
              && WIFSIGNALED(status) && WTERMSIG(status) == SIGILL);
        CHECK("...and the speaker was silenced before it ended (61h's last write cleared bits 0 and 1)",
              trace_ends_silent());
        child = child_with_trace(0);
        CHECK("a program that calls exit() while a note sounds, without sound_done, ends normally",
              child > 0 && waitpid(child, &status, 0) == child
              && WIFEXITED(status) && WEXITSTATUS(status) == 0);
        CHECK("...and the speaker was silenced at exit (sound_init gave sound_done to atexit)",
              trace_ends_silent());
    }
    sound_init();

    printf("The timer's count (sound_divisor)\n");
    CHECK("440 Hz is 1193182 / 440 = 2711.8, rounded: 2712", sound_divisor(440) == 2712);
    for (i = 0; i < TUNES; i++)
        for (j = 0; tunes[i][j].steps; j++) {
            if (tunes[i][j].hz && tunes[i][j].hz < lowest)
                lowest = tunes[i][j].hz;
            if (tunes[i][j].hz > highest)
                highest = tunes[i][j].hz;
        }
    snprintf(want, sizeof want, "the lowest (%d Hz) and highest (%d Hz) used fit in 16 bits: %u and %u",
             lowest, highest, sound_divisor(lowest), sound_divisor(highest));
    CHECK(want, sound_divisor(lowest) >= 2 && sound_divisor(lowest) <= 65535
          && sound_divisor(highest) >= 2 && sound_divisor(highest) <= 65535);
    CHECK("19 Hz is the lowest that fits: 62799", sound_divisor(19) == 62799);
    CHECK("18 Hz would need 66288: refused (0)", sound_divisor(18) == 0);
    CHECK("0 Hz and below: refused", sound_divisor(0) == 0 && sound_divisor(-440) == 0);
    CHECK("too high for a count of 2: refused", sound_divisor(1000000) == 0);
    clear();
    sound_play(low);
    steps(4);
    CHECK("a refused note is played as a rest", !strcmp(calls(), "off@0 440@3 off@4"));

    /* The game's tick, one step long: started by a key, before the
     * frame's steps run, it must sound through one whole step. */
    clear();
    sound_play(tunes[TUNE_TICK]);
    steps(1);
    CHECK("the one-step tick, started by a key: still sounding after the frame's first step",
          !strcmp(calls(), "1568@0"));
    steps(1);
    CHECK("...and off after the next", !strcmp(calls(), "1568@0 off@2"));

    printf("The ports (SOUND.C's spk_freq and spk_off, as the hardware gets them)\n");
    spk_port61 = 0xac;                  /* other bits of port 61h set: they must stay */
    spk_port_count = 0;
    sound_play(three);
    CHECK("a note: 43h gets B6h, then 42h the divisor's low byte (98h) and high byte (0Ah), "
          "then 61h gets what it had, with bits 0 and 1 set",
          spk_port_count == 4 && spk_ports[0].port == 0x43 && spk_ports[0].value == 0xb6
          && spk_ports[1].port == 0x42 && spk_ports[1].value == (2712 & 0xff)
          && spk_ports[2].port == 0x42 && spk_ports[2].value == (2712 >> 8)
          && spk_ports[3].port == 0x61 && spk_ports[3].value == (0xac | 3));
    sound_on(0);
    CHECK("silence: 61h gets what it had with bits 0 and 1 cleared, the other bits kept",
          spk_port_count == 5 && spk_ports[4].port == 0x61 && spk_ports[4].value == 0xac
          && spk_port61 == 0xac);
    sound_on(1);

    printf("The tunes\n");
    for (i = 0; i < TUNES; i++) {
        int total = 0;
        for (j = 0; j < TUNE_NOTES && tunes[i][j].steps; j++)
            total += tunes[i][j].steps;
        all_short = all_short && j < TUNE_NOTES && total > 0
                    && total * 14 < (i == TUNE_HIT ? 1000 : 334);
    }
    CHECK("every tune ends, and lasts under a third of a second (the hit under a second)", all_short);

    sound_done();
    return check_done();
}
