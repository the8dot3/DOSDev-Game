/* TUNES.C - the game's tunes, as data: notes and how long they last.
 *
 * Lesson: a tune is a table. Each note is a frequency in Hz (0 is a
 * rest) and a number of world steps; a note whose length is 0 ends the
 * tune. SOUND.C plays them, a step at a time, so changing a tune is
 * changing numbers here, with nothing else to touch.
 *
 * C99 lets an array be filled by name: [TUNE_CELL] = { ... } puts that
 * tune in its place whatever order the names come in (SOUND.H).
 */
#include "SOUND.H"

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
     * notes of 4 steps. 52 steps (0.73 s): MAIN.C's crash, CRASH_STEPS,
     * lasts as long. */
    [TUNE_HIT]   = { { 659, 4 }, { 622, 4 }, { 587, 4 }, { 554, 4 }, { 523, 4 },
                     { 494, 4 }, { 466, 4 }, { 440, 4 }, { 415, 4 }, { 392, 4 },
                     { 370, 4 }, { 349, 4 }, { 330, 4 }, { 0, 0 } },
    /* Leaving the title: a tick, one step (14 ms) long. */
    [TUNE_TICK]  = { { 1568, 1 }, { 0, 0 } },
};
