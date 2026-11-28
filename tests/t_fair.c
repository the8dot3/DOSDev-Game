/* t_fair.c - a player that steers the real craft through real runs.
 *
 * Lesson: a promise such as "there is always a way through" is best
 * tested by trying to keep it. WORLD.C promises this much: a craft in
 * the corridor's window as one row passes can be in the next row's
 * window when that one passes. This player keeps to that promise and
 * nothing more. As each row is made it writes down where its corridor
 * is (a person cannot see the corridor, but can see the gap it leaves);
 * then, a step at a time, it presses only the arrows, as an Input to
 * world_step, to steer the real craft towards the corridor of the next
 * row to come, and lets go when the craft would glide there. If WORLD.C
 * ever built a wall, or the real craft were too slow to follow the
 * corridor, or a hit box were larger than the rule allows, it would be
 * hit.
 *
 * What it does not show: that any player is safe. One who wanders far
 * from the corridor, into another gap, can find that gap closed by a
 * later row and the corridor too far to reach. (An earlier version of
 * this player chose gaps from the rocks alone, and was hit in 4 runs
 * of 1000 for that reason.) The corridor is a promise of a way, not of
 * an easy one.
 */
#include "world.h"

#define SEEDS 300
#define STEPS 6000L
#define KEPT 16                      /* rows in flight: 8 at most in play */

/* How far the craft glides to a stop from speed v (v >= 0), letting
 * go: v - 0.5, v - 1, ... down to 0, added up. */
static Fixed glide(Fixed v)
{
    Fixed d = 0;
    while (v > 0) {
        v -= CRAFT_ACCEL;
        d += v;
    }
    return d;
}

/* The keys that steer the craft towards x, from where it is now. */
static Input towards(Fixed x)
{
    Input in = NONE;
    Fixed d = x - craft.x;
    if (d > 0)
        in.right = !(vx > 0 && glide(vx) >= d);
    else if (d < 0)
        in.left = !(vx < 0 && glide(-vx) >= -d);
    return in;
}

int main(void)
{
    static Fixed row_z[KEPT];
    static int row_c[KEPT];
    long s, hits = 0, steps = 0, top = 0, worst = 0;
    int seed, rows, i, made;

    printf("A player that follows the corridor with the real craft (t_fair.c)\n");
    for (seed = 1; seed <= SEEDS; seed++) {
        world_start((unsigned)seed);
        rows = 0;
        for (s = 1; s <= STEPS && !world_over(); s++) {
            /* The rows already past the craft are forgotten. */
            while (rows > 0 && row_z[0] < CRAFT_Z) {
                memmove(row_z, row_z + 1, sizeof row_z[0] * (KEPT - 1));
                memmove(row_c, row_c + 1, sizeof row_c[0] * (KEPT - 1));
                rows--;
            }
            {
                Input in = rows ? towards(fix_from_int(row_c[0])) : NONE;
                world_step(&in);
            }
            for (i = 0; i < rows; i++)
                row_z[i] -= speed;
            for (made = 0, i = 0; i < count; i++)
                made |= objects[i].z == FAR_Z;
            if (made && rows < KEPT) {             /* a new row: its corridor */
                row_z[rows] = FAR_Z;
                row_c[rows++] = corridor;
            }
            /* How far the craft is from the window as a row passes. */
            if (rows && row_z[0] < CRAFT_Z) {
                Fixed off = craft.x - fix_from_int(row_c[0]);
                if (off < 0) off = -off;
                if (off > worst)
                    worst = off;
            }
        }
        hits += world_over();
        steps += s - 1;
        top += world_level() == WORLD_LEVELS - 1;
    }
    printf("        (%ld steps played; at most %.2f units from the corridor's middle as a row passed)\n",
           steps, worst / 256.0);
    CHECK("300 runs of 6000 steps, through every level, steering only with the arrows: never hit",
          hits == 0);
    CHECK("...every run reached the top speed", top == SEEDS);
    CHECK("...and as each row passed the craft was inside its window (CORRIDOR_SAFE, 7 units)",
          worst <= fix_from_int(CORRIDOR_SAFE));
    return check_done();
}
