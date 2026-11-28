/* WORLD.C - a stand-in for the rules, so the loop can be seen working.
 *
 * Lesson: you can build a program from the outside in. The loop in
 * MAIN.C needs a world to step; this one keeps the promise WORLD.H makes
 * in the simplest way there is: its score is the number of steps it has
 * been given. Watching the score climb at 71 a second shows the fixed
 * step at work, on a fast PC or a slow one.
 *
 * The real rules (the craft, the rocks, collision) replace this file.
 */
#include "RNG.H"
#include "WORLD.H"

static long steps;   /* steps since world_start */

void world_start(unsigned seed)
{
    rng_seed(seed);
    steps = 0;
}

void world_step(const Input *in)
{
    (void)in;        /* no craft to steer yet */
    steps++;
}

int world_over(void)
{
    return 0;        /* a run here ends only by Esc */
}

long world_score(void)
{
    return steps;
}
