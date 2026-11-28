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
 * Channel 0 is the PC's clock (DJGPP's uclock reads it, and the layer's
 * gfx_ms reads uclock). Channel 1 refreshed the memory of the first PCs.
 * Channel 2 is wired to the speaker. For A above middle C, 440 Hz:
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
 *        sound, clear both for silence. The other bits do other jobs
 *        (on an AT, bits 2 and 3 switch off the checks for memory and
 *        expansion-card errors), so 61h is read first and only bits 0
 *        and 1 are changed.
 *
 * Those writes are in spk_freq and spk_off, at the end, the only two
 * functions that use the speaker's ports. They do it through spk_out and
 * spk_in, a port write and a port read: on DOS those are the processor's
 * OUT and IN, in the Linux tests they write down what the hardware would
 * have been sent, and through SDL3 they do nothing. So the same sequence
 * of writes is compiled in every build, and the tests check it. The speaker can only be on or off,
 * so every note is a square wave: a harsh, buzzy sound. Short notes, not
 * too high, sound best.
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
 * different lesson. So under SDL3, spk_out and spk_in do nothing.
 *
 * Lesson 4: never leave it sounding. Once the speaker is switched on, it
 * sounds until it is switched off, even after the program has ended.
 * So sound_done switches it off, and runs on every way out: see the end
 * of this file.
 */
#include <signal.h>
#include <stdlib.h>
#include "SOUND.H"

#define TIMER_HZ 1193182L   /* the pulses a second the timer is fed */

static void spk_freq(int hz);   /* the speaker's two functions, at the end */
static void spk_off(void);

/* The tunes. A step is 14 ms, so 7 steps is about a tenth of a second.
 * The notes are from the scale (A is 440 Hz, and each semitone up is
 * 1.0595 times higher), in the speaker's middle range: lower ones buzz,
 * higher ones whistle. Each tune's first note is its own: the tests find
 * a tune's start by it. */
const Note tunes[TUNES][TUNE_NOTES] = {
    /* A cell: B, E, B, rising quickly, 8 steps (0.11 s). */
    [TUNE_CELL]  = { { 988, 2 }, { 1319, 2 }, { 1976, 4 }, { 0, 0 } },
    /* The lane speeds up: two tones, G then C, a step of silence between
     * them so they are heard as two. 13 steps (0.18 s). */
    [TUNE_LEVEL] = { { 784, 5 }, { 0, 1 }, { 1047, 7 }, { 0, 0 } },
    /* The hit: a fall by semitones through an octave, E down to E, 13
     * notes of 4 steps. 52 steps (0.73 s). */
    [TUNE_HIT]   = { { 659, 4 }, { 622, 4 }, { 587, 4 }, { 554, 4 }, { 523, 4 }, { 494, 4 },
                     { 466, 4 }, { 440, 4 }, { 415, 4 }, { 392, 4 }, { 370, 4 }, { 349, 4 },
                     { 330, 4 }, { 0, 0 } },
    /* Leaving the title: a tick, one step (14 ms) long. */
    [TUNE_TICK]  = { { 1568, 1 }, { 0, 0 } },
};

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
#if !defined(GFX_SDL3) && !defined(__DJGPP__)
    spk_steps++;                       /* the tests' count of steps (SOUND.H) */
#endif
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

/* Every way out. The layer (GFX.C) already puts the screen and the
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
 *  - MAIN.C calls sound_done, then gfx_close: the reverse of how they
 *    were set up, so each puts back what it found. (The other way round,
 *    gfx_close would put back the handlers from before gfx_open over
 *    ours, and sound_done would then put the layer's back after the
 *    layer had gone.) */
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
#if defined(GFX_SDL3)
/* SDL3: no speaker (see the top). */
static void spk_out(int port, int value) { (void)port; (void)value; }
static int spk_in(int port) { (void)port; return 0; }

#elif defined(__DJGPP__)
/* DOS, through DJGPP: the processor's OUT and IN instructions. */
#include <pc.h>
static void spk_out(int port, int value) { outportb((unsigned short)port, (unsigned char)value); }
static int spk_in(int port) { return inportb((unsigned short)port); }

#else
/* The Linux tests: write each call down (SOUND.H). Port 61h is a byte
 * the tests can set, so they see that its other bits are kept. */
#include <unistd.h>
SpkCall spk_calls[SPK_KEPT];
int spk_count;
long spk_steps;
SpkPort spk_ports[SPK_KEPT];
int spk_port_count;
unsigned char spk_port61;
int spk_trace_fd = -1;

static void spk_call(int hz)
{
    if (spk_count >= 0 && spk_count < SPK_KEPT) {
        spk_calls[spk_count].step = spk_steps;
        spk_calls[spk_count].hz = hz;
    }
    spk_count++;
}

static void spk_out(int port, int value)
{
    unsigned char b[2];
    if (spk_port_count >= 0 && spk_port_count < SPK_KEPT) {
        spk_ports[spk_port_count].port = port;
        spk_ports[spk_port_count].value = value & 0xff;
    }
    spk_port_count++;
    if (port == 0x61)
        spk_port61 = (unsigned char)value;
    if (spk_trace_fd >= 0) {           /* for a test whose child may crash */
        b[0] = (unsigned char)port;
        b[1] = (unsigned char)value;
        if (write(spk_trace_fd, b, 2) != 2)
            spk_trace_fd = -1;
    }
}

static int spk_in(int port) { return port == 0x61 ? spk_port61 : 0xff; }
#endif

/* The speaker on, at hz (lessons 1 and 2). */
static void spk_freq(int hz)
{
    unsigned d = sound_divisor(hz);
#if !defined(GFX_SDL3) && !defined(__DJGPP__)
    spk_call(hz);
#endif
    spk_out(0x43, 0xb6);                       /* channel 2, low then high, mode 3 */
    spk_out(0x42, (int)(d & 0xff));            /* the divisor's low byte */
    spk_out(0x42, (int)(d >> 8));              /* ...and its high byte */
    spk_out(0x61, spk_in(0x61) | 3);           /* gate and speaker on, the rest kept */
}

/* The speaker off: bits 0 and 1 of port 61h cleared, the rest kept. */
static void spk_off(void)
{
#if !defined(GFX_SDL3) && !defined(__DJGPP__)
    spk_call(0);
#endif
    spk_out(0x61, spk_in(0x61) & ~3);
}
