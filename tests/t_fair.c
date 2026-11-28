/* t_fair.c - a player that steers the real craft through real runs.
 *
 * Lesson: a promise such as "there is always a way through" is best
 * tested by trying to keep it. WORLD.C promises this much: a craft in
 * the corridor's window as one row passes can be in the next row's
 * window when that one passes. This player keeps to that promise and
 * nothing more. As each row is made it writes down where its corridor
 * is (a person cannot see the corridor, but can see the gap it leaves);
 * then, a step at a time, it presses only the arrows, as an Input to
 * world_step, to steer the real craft towards a place in the corridor
 * of the next row to come, and lets go when the craft would glide there.
 *
 * It plays every run twice, and each pass proves something else:
 *  - Down the middle of the corridor. Never hit, through every level:
 *    so the generator never builds a wall and the real craft can follow
 *    the corridor as far as it ever moves. (This pass would pass with
 *    hit boxes as large as the pictures, too: the middle is safe even
 *    then.)
 *  - 5 units from the middle, near the window's edge (CORRIDOR_SAFE is
 *    7). Never hit: so the window really is as wide as WORLD.C works it
 *    out from the hit boxes. With hit boxes as large as the pictures the
 *    window would be only 4 units, and this pass is hit.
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
#define EDGE 5                       /* the second pass: this far out from the middle */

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

/* Results of one pass over SEEDS runs. */
typedef struct {
    long hits, steps, top;
    Fixed worst, least;      /* farthest from, and nearest to, the corridor's middle */
} Pass;

/* SEEDS runs, each steered towards a place edge units from the middle
 * of the corridor of the next row to come: on its right in one run, on
 * its left in the next (or the other side, where that one is off the
 * lane). */
static Pass play(int edge)
{
    static Fixed row_z[KEPT];
    static int row_c[KEPT], row_side[KEPT];
    Pass r = { 0, 0, 0, 0, FIX_MAX };
    long s;
    int seed, rows, i, made;

    for (seed = 1; seed <= SEEDS; seed++) {
        world_start((unsigned)seed);
        rows = 0;
        for (s = 1; s <= STEPS && !world_over(); s++) {
            /* The rows already past the craft are forgotten. */
            while (rows > 0 && row_z[0] < CRAFT_Z) {
                memmove(row_z, row_z + 1, sizeof row_z[0] * (KEPT - 1));
                memmove(row_c, row_c + 1, sizeof row_c[0] * (KEPT - 1));
                memmove(row_side, row_side + 1, sizeof row_side[0] * (KEPT - 1));
                rows--;
            }
            {
                Input in = rows ? towards(fix_from_int(row_c[0] + row_side[0] * edge)) : NONE;
                world_step(&in);
            }
            for (i = 0; i < rows; i++)
                row_z[i] -= speed;
            for (made = 0, i = 0; i < count; i++)
                made |= objects[i].z == FAR_Z;
            if (made && rows < KEPT) {             /* a new row: its corridor */
                row_z[rows] = FAR_Z;
                row_side[rows] = seed % 2 ? -1 : 1;
                if (corridor + row_side[rows] * edge > LANE_X || corridor + row_side[rows] * edge < -LANE_X)
                    row_side[rows] = -row_side[rows];      /* that side is off the lane */
                row_c[rows++] = corridor;
            }
            /* How far the craft is from the corridor's middle as a row
             * passes. */
            if (rows && row_z[0] < CRAFT_Z) {
                Fixed off = craft.x - fix_from_int(row_c[0]);
                if (off < 0) off = -off;
                if (off > r.worst)
                    r.worst = off;
                if (off < r.least)
                    r.least = off;
            }
        }
        r.hits += world_over();
        r.steps += s - 1;
        r.top += world_level() == WORLD_LEVELS - 1;
    }
    return r;
}

int main(void)
{
    Pass r;

    printf("A player that follows the corridor with the real craft (t_fair.c)\n");
    r = play(0);
    printf("        (%ld steps played; at most %.2f units from the corridor's middle as a row passed)\n",
           r.steps, r.worst / 256.0);
    CHECK("down the middle: 300 runs of 6000 steps, through every level, steering only with the arrows: never hit",
          r.hits == 0);
    CHECK("...every run reached the top speed", r.top == SEEDS);
    CHECK("...and as each row passed the craft was inside its window (CORRIDOR_SAFE, 7 units)",
          r.worst <= fix_from_int(CORRIDOR_SAFE));

    r = play(EDGE);
    printf("        (%.2f to %.2f units from the corridor's middle as a row passed)\n",
           r.least / 256.0, r.worst / 256.0);
    CHECK("near the window's edge, 5 units out, on the right in one run and the left in the next: never hit",
          r.hits == 0 && r.top == SEEDS);
    CHECK("...and it really was out there: always 3 units or more from the middle, never past 7",
          r.least >= fix_from_int(3) && r.worst <= fix_from_int(CORRIDOR_SAFE));
    return check_done();
}
