/* SOUND.C - the PC speaker, from the ports up.
 *
 * Lesson 1: the timer chip. Every PC has a timer chip, the Intel 8253
 * (the 8254 in later PCs), with three counters, called channels. Each is
 * fed 1,193,182 pulses a second: the PC's 14.31818 MHz crystal (chosen
 * for the colour TV signal of the first PCs) divided by 12. A channel
 * counts down from a number you give it, its divisor, and starts again;
 * in "mode 3" its output is high for the first half of the count and low
 * for the second: a square wave, divisor pulses long. Wired to the
 * speaker, it pushes the speaker's cone out while the output is high and
 * lets it fall back while it is low; 440 pushes a second move the air
 * 440 times a second, and that is a 440 Hz tone. It repeats
 *
 *     1,193,182 / divisor   times a second (Hz).
 *
 * Channel 0 is the PC's clock (the layer's gfx_ms reads it); channel 1
 * refreshed the first PCs' memory; channel 2 is the speaker's. For A
 * above middle C, 440 Hz:
 *
 *     1,193,182 / 440 = 2711.8, so the divisor is 2712
 *     (which plays 1,193,182 / 2712 = 439.96 Hz: close enough).
 *
 * The divisor is 16 bits, so it is at most 65535: the lowest note is
 * 1,193,182 / 65535 = 18.2 Hz, so 19 Hz in whole numbers. sound_divisor
 * refuses what does not fit (and a count under 2, which mode 3 can't
 * use), and a refused note is played as a rest.
 *
 * Lesson 2: ports. The processor talks to chips like the timer through
 * ports: numbered places it reads with the IN instruction and writes with
 * OUT (DJGPP's inportb and outportb, from <pc.h>). Three ports matter:
 *
 *   43h  the timer's command port. B6h is 10 11 011 0 in binary: channel
 *        2 (10), the divisor's low byte then its high byte (11), mode 3
 *        (011), counting in binary (0).
 *   42h  channel 2's divisor: the low byte, then the high byte.
 *   61h  a port of switches. Bit 0 lets channel 2 count (its "gate");
 *        bit 1 joins channel 2's output to the speaker. Set both to
 *        sound, clear both for silence. The other bits do other jobs, so
 *        61h is read first and only bits 0 and 1 are changed.
 *
 * Those writes are in spk_freq and spk_off, at the end, the only two
 * functions that use the speaker's ports. They do it through spk_out and
 * spk_in, a port write and a port read: on DOS the processor's OUT and
 * IN; in the Linux tests, tests/SPKHOST.C, which writes down what the
 * hardware would have been sent; through SDL3, nothing. So the same
 * writes are compiled in every build, and the tests check them. The
 * speaker can only be on or off, so every note is a square wave: a
 * harsh, buzzy sound. Short notes, not too high, sound best.
 *
 * Lesson 3: a tune with no waiting. A tune here is a list of notes, each
 * a frequency and a number of world steps. The game loop calls
 * sound_step once a world step, and that moves the tune on: there is no
 * delay loop anywhere, so the game never stops to play a note. The
 * game's steps are the clock, so a tune plays at the same speed on any
 * PC, as the world does.
 *
 * A tune can start in the middle of a step (a cell collected) or between
 * frames (Enter pressed on the title), and either way the next
 * sound_step comes soon after. If it counted, the first note would lose
 * a step: a one-step tick would be silenced at once. So sound_play marks
 * the tune as just started, and the first sound_step after it only
 * clears that mark: every note lasts its steps from the step after the
 * one it began in, whoever started it.
 *
 * Through SDL3 Starlane is silent. SDL3 does not drive the speaker: it
 * plays sound through a sound card, from samples a program makes (a
 * square wave would be a list of numbers, high then low), which is a
 * different lesson.
 *
 * Lesson 4, never leave it sounding, is at sound_init, below.
 */
#include <signal.h>
#include <stdlib.h>
#include "SOUND.H"

/* Three builds, one name each (lesson 2): */
#if defined(GFX_SDL3)
#define SPEAKER_NONE        /* through SDL3: no speaker */
#elif defined(__DJGPP__)
#define SPEAKER_PORTS       /* DOS: the timer's and the speaker's ports */
#else
#define SPEAKER_RECORDED    /* the Linux tests: tests/SPKHOST.C writes it down */
#endif

#define TIMER_HZ 1193182L   /* the pulses a second the timer is fed */

/* The hardware's functions, at the end: the speaker on and off, a port
 * write and read, and, for the tests, a note (0: off) and a step. */
static void spk_freq(int hz), spk_off(void), spk_out(int port, int value);
static void spk_note(int hz), spk_tick(void);
static int spk_in(int port);

/* The tunes are in TUNES.C: notes as data. */

static int enabled = 1;        /* the M key: 0 is silent */
static int paused;             /* 1: the tune is held, the speaker off */
static const Note *note;       /* the note playing, or 0: no tune */
static int left;               /* steps it has still to last */
static int fresh;              /* 1: started since the last step (lesson 3) */

unsigned sound_divisor(int hz)
{
    long d;
    if (hz <= 0)
        return 0;
    d = (TIMER_HZ + hz / 2) / hz;      /* + hz / 2: rounded, not cut */
    return d >= 2 && d <= 65535 ? (unsigned)d : 0;
}

/* Sound the note playing now, if there is one and we may. */
static void sound_note(void)
{
    if (!note || !enabled || paused)
        return;
    if (sound_divisor(note->hz))
        spk_freq(note->hz);
    else
        spk_off();                     /* a rest, or a note we refused */
}

void sound_play(const Note *notes)
{
    paused = 0;
    if (!enabled)
        return;
    note = notes;
    left = notes->steps;
    fresh = 1;
    if (!left)                         /* an empty tune */
        note = 0;
    sound_note();
}

void sound_step(void)
{
    spk_tick();                        /* the tests count the steps */
    if (fresh) {                       /* the step it started in: not counted */
        fresh = 0;
        return;
    }
    if (!note || paused || --left > 0)
        return;
    note++;                            /* the note's steps are used up */
    left = note->steps;
    if (left)
        sound_note();
    else {                             /* the end of the tune */
        note = 0;
        spk_off();
    }
}

void sound_pause(int on)
{
    if (on == paused)
        return;
    paused = on;
    if (paused && note && enabled)
        spk_off();
    else
        sound_note();                  /* the same note, for its steps left */
}

void sound_on(int on)
{
    enabled = on;
    if (!on) {                         /* silent now, and forget the tune */
        note = 0;
        fresh = 0;
        spk_off();
    }
}

int sound_enabled(void) { return enabled; }

/* Lesson 4: never leave it sounding. Once the speaker is switched on, it
 * sounds until it is switched off, even after the program has ended. So
 * sound_done switches it off, and runs on every way out.
 *
 * The layer (GFX.C) already puts the screen and the
 * keyboard back at exit and on the signals: SIGINT (Ctrl+C), SIGSEGV
 * (a bad pointer), SIGFPE (a division by 0) and SIGABRT (abort). It
 * does that with a handler that closes the screen and then ends the
 * program, without passing the signal on. So our handler must come
 * first, and chain to the layer's:
 *
 *  - sound_init is called after gfx_open. signal() hands back the
 *    handler that was there, the layer's, and we keep it.
 *  - On a signal, ours runs: it silences the speaker, puts the old
 *    handlers back (sound_done), and calls the layer's, which closes
 *    the screen and ends the program as it would have. We add SIGILL
 *    (an instruction the processor doesn't know), which the layer
 *    doesn't catch; for it, and wherever there was no handler function
 *    before us, the signal's default action follows: the program ends.
 *    If the signal was being ignored before us (SIG_IGN), it still is:
 *    the speaker is silenced and the program goes on.
 *  - At exit, functions given to atexit run last first: sound_done was
 *    given after gfx_close, so the speaker is silenced, then the screen
 *    closed.
 *  - MAIN.C calls sound_done, then gfx_close: the reverse of the set-up,
 *    so each puts back what it found. */
static const int signals[5] = { SIGINT, SIGSEGV, SIGFPE, SIGABRT, SIGILL };
static void (*old_handlers[5])(int);
static int handling, at_exit;

static void on_signal(int sig)
{
    void (*old)(int) = SIG_DFL;
    int i;
    for (i = 0; i < 5; i++)
        if (signals[i] == sig)
            old = old_handlers[i];
    sound_done();
    if (old == SIG_IGN)                /* ignored before us: still ignored */
        return;
    if (old != SIG_DFL && old != SIG_ERR) {
        old(sig);                      /* the layer's: it closes the screen */
        return;
    }
    signal(sig, SIG_DFL);
    raise(sig);
}

void sound_init(void)
{
    int i;
    note = 0;
    paused = fresh = 0;
    spk_off();                         /* whatever it was doing before us */
    if (!at_exit)
        at_exit = atexit(sound_done) == 0;
    if (!handling) {
        for (i = 0; i < 5; i++)
            old_handlers[i] = signal(signals[i], on_signal);
        handling = 1;
    }
}

void sound_done(void)
{
    int i;
    note = 0;
    paused = fresh = 0;
    spk_off();                         /* always: it costs a port read and a write */
    if (handling) {
        for (i = 0; i < 5; i++)
            if (old_handlers[i] != SIG_ERR)
                signal(signals[i], old_handlers[i]);
        handling = 0;
    }
}

/* ---- The hardware ------------------------------------------------------- */

/* A port write and a port read, one for each build (see lesson 2). */
#if defined(SPEAKER_NONE)
static void spk_out(int port, int value) { (void)port; (void)value; }
static int spk_in(int port) { (void)port; return 0; }
#elif defined(SPEAKER_PORTS)
#include <pc.h>                 /* DJGPP's outportb and inportb: OUT and IN */
static void spk_out(int port, int value)
{
    outportb((unsigned short)port, (unsigned char)value);
}
static int spk_in(int port) { return inportb((unsigned short)port); }
#else
#include "SPKHOST.C"            /* tests/: spk_out, spk_in, spk_note, spk_tick */
#endif
#if !defined(SPEAKER_RECORDED)
static void spk_note(int hz) { (void)hz; }
static void spk_tick(void) {}
#endif

/* The speaker on, at hz (lessons 1 and 2). */
static void spk_freq(int hz)
{
    unsigned d = sound_divisor(hz);
    spk_note(hz);
    spk_out(0x43, 0xb6);                       /* channel 2, low then high, mode 3 */
    spk_out(0x42, (int)(d & 0xff));            /* the divisor's low byte */
    spk_out(0x42, (int)(d >> 8));              /* ...and its high byte */
    spk_out(0x61, spk_in(0x61) | 3);           /* gate and speaker on, the rest kept */
}

/* The speaker off: bits 0 and 1 of port 61h cleared, the rest kept. */
static void spk_off(void)
{
    spk_note(0);
    spk_out(0x61, spk_in(0x61) & ~3);
}
