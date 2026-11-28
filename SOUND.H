/* SOUND.H - short tunes on the PC speaker, stepped by the game loop.
 *
 * SOUND.C says how the speaker works. The rest of the program sees only
 * this: start a tune, and call sound_step once a world step.
 */
#ifndef SOUND_H
#define SOUND_H

/* One note: a frequency in Hz (0 is a rest: silence) and how many world
 * steps it lasts (14 ms each). A tune is an array of notes ended by one
 * whose length is 0. */
typedef struct {
    int hz, steps;
} Note;

/* The game's tunes, by name: sound_play(tunes[TUNE_CELL]). */
enum { TUNE_CELL, TUNE_LEVEL, TUNE_HIT, TUNE_TICK, TUNES };
#define TUNE_NOTES 16                       /* room for each, with its end */
extern const Note tunes[TUNES][TUNE_NOTES];

void sound_init(void);              /* after gfx_open: see SOUND.C */
void sound_done(void);              /* silence, and undo sound_init; safe twice */
void sound_on(int enabled);         /* 0: silent now, and until sound_on(1) */
int  sound_enabled(void);
void sound_play(const Note *notes); /* start a tune, in place of any playing */
void sound_step(void);              /* a world step has passed */
void sound_pause(int paused);       /* 1: silence the note and hold the tune;
                                       0: go on from where it was */

/* The timer's count for a frequency: 1193182 / hz, rounded. 0 when hz
 * has no count from 2 to 65535 (below 19 Hz, for one): such a note is
 * played as a rest. */
unsigned sound_divisor(int hz);

#endif
