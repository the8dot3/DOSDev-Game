/* t_rules.c - checks WORLD.C over long runs: levels, score, fairness,
 * and the size of the array.
 *
 * Lesson: some promises are about every run, not one. "The generator
 * never builds a wall you cannot pass" cannot be shown by one replay;
 * it is checked over many seeds and many steps, two ways: the rule
 * WORLD.C states (rocks leave the corridor free, and the corridor moves
 * slowly), and, without looking at the corridor at all, a search for a
 * way through every row that a slow craft could follow.
 */
#include "world.h"

#define FAIR_SEEDS 1000
#define FAIR_STEPS 20000L

/* The level table, written out again: from the design and WORLD.C's
 * comment, not read from WORLD.C. */
static const int SPEED[8]    = { 4, 5, 6, 7, 8, 9, 10, 11 };     /* units a step */
static const int INTERVAL[8] = { 40, 34, 28, 24, 20, 17, 14, 12 };  /* steps a row */
static const int PER_ROW[8]  = { 2, 2, 2, 3, 3, 3, 4, 4 };        /* objects a row */

/* The level a step is played at: a level every 600 steps survived. */
static int level_of(long step)
{
    long n = (step - 1) / 600;
    return n > 7 ? 7 : (int)n;
}

/* How many objects appeared at the far end in the step just run. */
static int new_row(void)
{
    int i, n = 0;
    for (i = 0; i < count; i++)
        n += objects[i].z == FAR_Z;
    return n;
}

/* The search. Where could the craft's middle be, across the lane, and
 * still be alive? Positions every half unit, -LANE_X to LANE_X: 257 of
 * them, kept as bits (64 to a uint64_t). Each step the craft may move
 * half a unit either way, or stay; every rock crossing its depth rules
 * out the positions it covers, at any height, as if every rock filled
 * the lane from top to bottom. If no position is left, the run had a
 * wall in it.
 *
 * This is a simpler craft than the real one: slower over any distance
 * of 2 units or more, but able to turn at once. So the search checks
 * the generator without trusting its corridor; the real craft's side
 * of the promise is checked below with the real craft (and in
 * t_fair.c, by a player that steers it). */
#define CELLS (4 * LANE_X + 1)
#define WORDS ((CELLS + 63) / 64)
static uint64_t alive[WORDS];       /* bit i of the lot: position i */

static void search_start(void)
{
    memset(alive, 0, sizeof alive);
    alive[(2 * LANE_X) / 64] = (uint64_t)1 << (2 * LANE_X) % 64;   /* x = 0 */
}

/* One step of the search; returns 1 if any position is still alive.
 * A move of half a unit either way is a shift of one bit: each word
 * takes in its own bits moved up and down by one, and the end bit of
 * the words beside it. Bits past the last position are cleared. */
static int search_step(void)
{
    uint64_t next[WORDS];
    int i, j, any = 0;
    Fixed x, reach;
    for (i = 0; i < WORDS; i++)
        next[i] = alive[i] | alive[i] << 1 | alive[i] >> 1
                | (i > 0 ? alive[i - 1] >> 63 : 0) | (i + 1 < WORDS ? alive[i + 1] << 63 : 0);
    next[WORDS - 1] &= ((uint64_t)1 << (CELLS % 64)) - 1;    /* CELLS % 64 is 1 */
    for (j = 0; j < count; j++) {
        const Object *o = &objects[j];
        if (o->kind == CELL || !crossed(o))
            continue;
        reach = (hit_size(o) + fix_from_int(CRAFT_HIT_W)) / 2;   /* nearer than this: hit */
        for (i = 0; i < CELLS; i++) {
            x = (i - 2 * LANE_X) * (FIX_ONE / 2);
            if (x - o->x < reach && o->x - x < reach)
                next[i / 64] &= ~((uint64_t)1 << i % 64);
        }
    }
    for (i = 0; i < WORDS; i++)
        any |= (alive[i] = next[i]) != 0;
    return any;
}

int main(void)
{
    long s, sc, rows, min_gap = FAR_Z, last_z = 0, bad_rock, bad_drift, dead, total;
    long last_cross, min_steps = 1000000;
    int lv, i, ok, ok2, last_spawn, last_level, prev_cx, most, kind;
    Input in = NONE;

    printf("Levels and score (WORLD.C)\n");
    empty();
    for (ok = 1, ok2 = 1, sc = 0, s = 1; s <= 6000; s++) {
        world_step(&in);
        lv = level_of(s);
        sc += lv + 1;
        ok = ok && world_level() == lv && world_speed() == fix_from_int(SPEED[lv]);
        ok2 = ok2 && world_score() == sc
              && ((world_events() & EVENT_LEVEL) != 0) == (s > 1 && level_of(s) != level_of(s - 1));
    }
    CHECK("a level every 600 steps, speed 4 to 11 units a step, and no further after 4200 steps", ok);
    CHECK("each step survived scores the level's number plus 1; EVENT_LEVEL at each new level", ok2);
    CHECK("...so 6000 steps score 600 x (1 + 2 + ... + 8) + 1200 x 8 = 31200",
          world_score() == 31200);

    world_start(5);
    /* The craft is hit now and then, and kept going (over = 0); a step
     * with a hit is not survived, so the level is read from the world
     * here, not from level_of(). */
    for (ok = 1, ok2 = 1, rows = 0, last_spawn = 0, last_level = 0, s = 1; s <= 6000; s++) {
        world_step(&in);
        over = 0;
        if ((i = new_row()) == 0)
            continue;
        rows++;
        ok2 = ok2 && i == PER_ROW[world_level()];
        if (last_spawn)
            ok = ok && s - last_spawn == INTERVAL[last_level];
        last_spawn = (int)s;
        last_level = world_level();
    }
    CHECK("a new row every 40, 34, 28, 24, 20, 17, 14, then 12 steps, as the level was when the last came", ok && rows > 300);
    CHECK("...with 2, 2, 2, 3, 3, 3, 4, then 4 objects in it", ok2);

    printf("Fairness, over %d seeds of %ld steps\n", FAIR_SEEDS, FAIR_STEPS);
    bad_rock = bad_drift = dead = total = 0;
    most = 0;
    for (i = 1; i <= FAIR_SEEDS; i++) {
        world_start((unsigned)i);
        search_start();
        prev_cx = corridor;
        last_z = 0;                     /* no row yet: the first gap is huge */
        last_cross = 0;
        for (s = 1; s <= FAIR_STEPS; s++) {
            world_step(&in);
            over = 0;
            last_z -= speed;
            if (new_row()) {
                int j, half = CRAFT_W / 2 + GAP_MARGIN;
                for (j = 0; j < count; j++) {
                    const Object *o = &objects[j];
                    if (o->z != FAR_Z || o->kind == CELL)
                        continue;
                    total++;
                    bad_rock += o->x + o->size / 2 > fix_from_int(corridor - half)
                             && o->x - o->size / 2 < fix_from_int(corridor + half);
                }
                bad_drift += corridor - prev_cx > CORRIDOR_DRIFT || prev_cx - corridor > CORRIDOR_DRIFT;
                if (FAR_Z - last_z < min_gap)
                    min_gap = FAR_Z - last_z;
                prev_cx = corridor;
                last_z = FAR_Z;
            }
            /* The steps from one row reaching the craft to the next:
             * what the fairness argument counts on, at every speed. */
            {
                int j, crossed_now = 0;
                for (j = 0; j < count; j++)
                    crossed_now |= crossed(&objects[j]);
                if (crossed_now) {
                    if (last_cross && s - last_cross < min_steps)
                        min_steps = s - last_cross;
                    last_cross = s;
                }
            }
            if (world_count() > most)
                most = world_count();
            if (search_step() == 0) {
                dead++;
                break;
            }
        }
    }
    printf("        (%ld rocks made)\n", total);
    CHECK("no rock covers any part of the corridor (CRAFT_W + 2 * GAP_MARGIN wide, top to bottom)",
          bad_rock == 0 && total > 1000000);
    CHECK("the corridor moves at most CORRIDOR_DRIFT (8) units from one row to the next", bad_drift == 0);
    CHECK("the search, which never looks at the corridor, finds a way through every run", dead == 0);
    printf("        (at most %d objects at once)\n", most);
    CHECK("in real play no more than 32 objects are ever in flight (8 rows of 4 at the top level)",
          most <= 32 && most >= 28);

    printf("The fairness argument, with the real craft (WORLD.C, corridor_move)\n");
    /* The corridor at 0. A rock is put as near as rock_x may put it,
     * half + w / 2 from the corridor's middle; the craft's middle is
     * moved out from 0 until it is hit. It must be safe up to
     * CORRIDOR_SAFE (7) units for the small rock, and more for the
     * larger ones: their hit boxes are further inside their pictures. */
    for (ok = 1, kind = ROCK_SMALL; kind <= ROCK_LARGE; kind++) {
        Fixed edge = fix_from_int(CRAFT_W / 2 + GAP_MARGIN + widths[kind] / 2), x, safe = -1;
        for (x = 0; x <= fix_from_int(20) && safe < 0; x++) {
            empty();
            put(kind, 0, START_Y, CRAFT_Z + 1);
            objects[0].x = edge;
            craft.x = x;
            world_step(&in);
            if (world_over())
                safe = x - 1;
        }
        ok = ok && safe == fix_from_int(CORRIDOR_SAFE + (kind - ROCK_SMALL));
    }
    CHECK("the craft is safe in a row with its middle up to CORRIDOR_SAFE (7) units from the "
          "corridor's (8 for a medium rock, 9 for a large), and hit 1/256 further", ok);
    /* The worst start: at the window's left edge, at full speed to the
     * left, and the next corridor 8 units to the right. Held right, the
     * speeds are -1.5 -1 -0.5 0 0.5 1 1.5 2 2 2 2 (2): 8 units in 11
     * steps, so the 12th step is one to spare. */
    for (ok = 1, i = 0; i < 2; i++) {
        int sign = i ? -1 : 1, k;
        empty();
        craft.x = -sign * fix_from_int(CORRIDOR_SAFE);
        vx = -sign * CRAFT_SPEED;
        in = NONE;
        in.right = i == 0;
        in.left = i == 1;
        for (k = 1; k <= 12; k++) {
            Fixed off;
            world_step(&in);
            off = craft.x - sign * fix_from_int(CORRIDOR_DRIFT);
            if (off < 0) off = -off;
            ok = ok && (k == 10 ? off > fix_from_int(CORRIDOR_SAFE) : k < 11 || off <= fix_from_int(CORRIDOR_SAFE));
        }
    }
    in = NONE;
    CHECK("from the worst start the real craft reaches the next window in 11 steps, not 10, "
          "and is still in it at the 12th (both ways)", ok);
    printf("        (rows at least %ld units apart, and %ld steps)\n", min_gap / FIX_ONE, min_steps);
    CHECK("rows reach the craft at least 12 steps apart, at every level: the fairness argument's 11, and one spare",
          min_steps >= 12);

    printf("The array of objects\n");
    /* A bound for a configuration no level has, to show how much room
     * a level table could need (an exercise in TOUR.md changes it): the
     * worst case, the slowest speed (4 units a
     * step) with the most rows (one every 12 steps) of the most objects
     * (4). An object lives from z = 1024 until it is nearer than 16:
     * 1008 / 4 = 252 steps after it appears, it is at 16, still there.
     * So rows that appeared 0, 12, ... 252 steps ago are all alive:
     * 252 / 12 + 1 = 22 rows of 4, 88 objects, under MAX_OBJECTS (96).
     * (Cells the craft collects leave early, so it can be fewer.) */
    world_start(3);
    set_level(WORLD_LEVELS - 1);        /* the last level: no level up to undo this */
    speed = fix_from_int(4);
    interval = 12;
    per_row = 4;
    in = NONE;
    for (ok = 1, most = 0, s = 1; s <= 3000; s++) {
        world_step(&in);
        over = 0;
        if (world_count() > most)
            most = world_count();
        for (i = 0; i + 1 < world_count(); i++)
            ok = ok && world_farthest(i)->z >= world_farthest(i + 1)->z;
    }
    printf("        (at most %d objects)\n", most);
    CHECK("(no level has it) slowest speed, fastest rows: never more than 88 objects at once, and 88 < MAX_OBJECTS",
          most <= 88 && most >= 80 && 88 < MAX_OBJECTS);
    CHECK("...and world_farthest(0) to the last always go from far to near", ok);
    /* The guard in row_new: with one place left, a row of 4 takes it and
     * stops. Past the end the sanitizer would stop the test. */
    world_start(3);
    for (i = 0; i < MAX_OBJECTS - 1; i++)
        objects[i].z = FAR_Z;
    count = MAX_OBJECTS - 1;
    per_row = 4;
    row_new();
    CHECK("an array with one place left: a new row fills it, and writes no further", count == MAX_OBJECTS);

    return check_done();
}
