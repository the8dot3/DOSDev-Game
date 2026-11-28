/* WORLD.H - the game's rules, as MAIN.C sees them.
 *
 * Lesson: a header is a promise. MAIN.C calls these four functions and
 * knows nothing else about the world, so the world can be rewritten
 * without touching the loop. (WORLD.C is a stand-in for now: it counts
 * steps. The rules come next.)
 *
 * The world knows nothing about the screen or the keyboard either: it
 * is given the keys as an Input, one step at a time. That is what lets
 * the tests play a run on Linux with keys from a script.
 */
#ifndef WORLD_H
#define WORLD_H

/* The keys held during one step: 1 held, 0 not. */
typedef struct {
    int left, right, up, down;
} Input;

#define WORLD_STEP_MS 14   /* one step is 14 ms of game time (MAIN.C says why) */

void world_start(unsigned seed);      /* a new run, its random numbers from seed */
void world_step(const Input *in);     /* move the world on by one step */
int  world_over(void);                /* 1 once the run has ended */
long world_score(void);               /* the run's score so far */

#endif
