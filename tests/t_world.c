/* t_world.c - checks WORLD.C: replays, the craft, collision.
 *
 * Lesson: rules with no screen in them are tested by playing them. A
 * seed and a script of keys make a run; the same seed and keys must
 * make the same run, so a number seen once (the step a still craft is
 * hit) can be written down here and checked from then on.
 */
#include "world.h"

/* Keys from a script that changes every 37 steps. */
static Input scripted(long s)
{
    Input in = NONE;
    switch ((s / 37) % 5) {
    case 0: in.left = 1; break;
    case 1: in.up = 1; break;
    case 2: in.right = 1; in.down = 1; break;
    case 3: in.left = 1; in.right = 1; break;
    }
    return in;
}

/* What a replay leaves behind, to compare. */
typedef struct {
    long score;
    int count;
    Craft craft;
    Object objects[MAX_OBJECTS];
} Snapshot;

static void replay(unsigned seed, long n, Snapshot *snap)
{
    long s;
    Input in;
    world_start(seed);
    for (s = 0; s < n; s++) {
        in = scripted(s);
        world_step(&in);
    }
    memset(snap, 0, sizeof *snap);
    snap->score = world_score();
    snap->count = world_count();
    snap->craft = *world_craft();
    for (s = 0; s < snap->count; s++)
        snap->objects[s] = *world_farthest((int)s);
}

/* The step at which a craft is hit, from seed, with keys from keys (or
 * none); 0 if it is not hit in limit steps. */
static long hit_step(unsigned seed, long limit, Input (*keys)(long))
{
    long s;
    Input in = NONE;
    world_start(seed);
    for (s = 1; s <= limit; s++) {
        if (keys)
            in = keys(s);
        world_step(&in);
        if (world_over())
            return s;
    }
    return 0;
}

/* Seed 1 hits a craft that never moves at step STILL_HIT. That number
 * was seen once and written down here. The dodge: hold right from step
 * DODGE_FROM for 12 steps, which moves the craft 24 units to the right
 * (5 while it speeds up, 16 at full speed, 3 gliding to a stop). */
#define STILL_HIT  402
#define DODGE_FROM 380
static Input dodge(long s)
{
    Input in = NONE;
    in.right = s >= DODGE_FROM && s < DODGE_FROM + 12;
    return in;
}

int main(void)
{
    Snapshot a, b;
    Input in = NONE;
    long before;
    int i, lv, ok, ok2, hits, starts;
    /* x after each step, in Fixed: right held for 4 steps, then let go. */
    static const int eased[] = { 128, 384, 768, 1280, 1664, 1920, 2048, 2048, 2048 };

    printf("Replays (WORLD.C)\n");
    replay(7, 3000, &a);
    replay(7, 3000, &b);
    CHECK("seed 7 and the same keys, twice: the same score, craft and objects after 3000 steps",
          memcmp(&a, &b, sizeof a) == 0 && a.count > 0);
    replay(8, 3000, &b);
    CHECK("seed 8 and the same keys: the objects differ",
          a.count != b.count || memcmp(a.objects, b.objects, sizeof a.objects) != 0);

    printf("A craft that never moves, and one that dodges\n");
    CHECK("seed 1: a craft that never moves is hit at step 402", hit_step(1, 5000, 0) == STILL_HIT);
    CHECK("...and at that step the hit was told (EVENT_HIT), and no point added for it",
          (world_events() & EVENT_HIT) && world_score() == STILL_HIT - 1);
    before = world_score();
    world_step(&in);
    CHECK("...after which a step changes nothing", world_score() == before && world_over());
    CHECK("seed 1: holding right for 12 steps from step 380 gets past step 402, and 100 more",
          hit_step(1, STILL_HIT + 100, dodge) == 0);

    printf("Cells\n");
    empty();
    put(CELL, 0, START_Y, CRAFT_Z + 3 * speed);   /* in the craft's path */
    hold(NONE, 3);
    CHECK("a cell in the craft's path: nothing for 3 steps but the steps", world_score() == 3);
    hold(NONE, 1);
    CHECK("...then it crosses the craft's depth: exactly 50 more, and the 4th step's 1",
          world_score() == 3 + 1 + CELL_SCORE && CELL_SCORE == 50 && (world_events() & EVENT_CELL));
    CHECK("...and it is gone", world_count() == 0);
    empty();
    /* Beside: the middles are (CRAFT_HIT_W + CELL_W) / 2 = 10 apart
     * across, so the edges of the two boxes touch and do not overlap.
     * Above: (CRAFT_HIT_H + CELL_W) / 2 = 7 apart up and down, the same. */
    put(CELL, 10, START_Y, CRAFT_Z + 3 * speed);
    put(CELL, 0, START_Y + 7, CRAFT_Z + 3 * speed);
    hold(NONE, 6);
    CHECK("cells that pass beside and above the craft, just touching: nothing added",
          world_score() == 6 && world_events() == 0 && world_count() == 2);
    empty();
    put(CELL, 0, START_Y - 7, CRAFT_Z + 3 * speed);
    hold(NONE, 6);
    CHECK("...and below it: nothing added (the distance is measured both ways up and down)",
          world_score() == 6 && world_count() == 1);
    empty();
    put(ROCK_LARGE, -15, START_Y, CRAFT_Z + 3 * speed);
    hold(NONE, 6);
    CHECK("a large rock that passes beside it, just touching: the run goes on", !world_over());
    empty();
    put(ROCK_LARGE, 0, START_Y - 14, CRAFT_Z + 3 * speed);
    hold(NONE, 6);
    CHECK("a large rock 14 units below: the pictures overlap (by 2 units), the hit boxes do not",
          !world_over());

    printf("Hit boxes: touching is safe, 1/256 of a unit nearer is not\n");
    /* For each kind and each side, the object is put just touching the
     * craft's hit box, then 1/256 of a unit nearer: the first passes,
     * the second hits (or, for a cell, is collected). */
    for (ok = 1, ok2 = 1, i = 0; i < 4 * 4; i++) {
        static const int kinds[4] = { ROCK_SMALL, ROCK_MEDIUM, ROCK_LARGE, CELL };
        int kind = kinds[i / 4], side = i % 4, near;
        Fixed size = fix_from_int(kind == CELL ? CELL_W : kind == ROCK_LARGE ? LARGE_W
                                  : kind == ROCK_MEDIUM ? MEDIUM_W : SMALL_W);
        Fixed hit = kind == CELL ? size : size * 3 / 4;
        Fixed across = (hit + fix_from_int(CRAFT_HIT_W)) / 2, up = (hit + fix_from_int(CRAFT_HIT_H)) / 2;
        for (near = 0; near < 2; near++) {
            Object *o;
            empty();
            put(kind, 0, START_Y, CRAFT_Z + 1);
            o = &objects[0];
            if (side < 2)
                o->x += (side ? across : -across) + (side ? -near : near);
            else
                o->y += (side == 3 ? up : -up) + (side == 3 ? -near : near);
            world_step(&in);
            if (near)
                ok2 = ok2 && (kind == CELL ? world_score() == 1 + CELL_SCORE : world_over());
            else
                ok = ok && !world_over() && world_score() == 1;
        }
    }
    CHECK("every kind, on every side (left, right, below, above), just touching: nothing happens", ok);
    CHECK("...and 1/256 of a unit nearer: a rock hits, a cell is collected", ok2);
    CHECK("the hit boxes: the craft's 12 by 6 units (its picture 16 by 8), a rock's 3/4 of its picture",
          CRAFT_HIT_W == 12 && CRAFT_HIT_H == 6);

    printf("One step, in order\n");
    empty();
    put(ROCK_SMALL, 0, START_Y, CRAFT_Z + 3 * speed);
    put(CELL, 0, START_Y, CRAFT_Z + 3 * speed);
    hold(NONE, 4);
    CHECK("a rock and a cell crossing in the same step: the hit, and no 50 for the cell",
          world_over() && (world_events() & EVENT_HIT) && !(world_events() & EVENT_CELL)
          && world_score() == 3);
    /* The craft at full speed to the right: 2 units a step. A small rock
     * touches it when their middles are under 9 units apart. One 10.5
     * units to its right does not touch the craft where it was, but is
     * 8.5 from where it moves to, so it hits only if the craft moves
     * before the rocks are checked. */
    empty();
    vx = CRAFT_SPEED;
    put(ROCK_SMALL, 0, START_Y, CRAFT_Z + 1);
    objects[0].x = fix_from_int(10) + FIX_ONE / 2;
    in = NONE;
    in.right = 1;
    world_step(&in);
    CHECK("the craft moves first, then the rocks are checked: a rock that touches only its new place hits",
          world_over() && craft.x == fix_from_int(2));
    empty();
    vx = CRAFT_SPEED;
    put(ROCK_SMALL, 0, START_Y, CRAFT_Z + 1);
    objects[0].x = -fix_from_int(8) - FIX_ONE / 2;     /* 8.5 from the old place, 10.5 from the new */
    world_step(&in);
    CHECK("...and one that touched only its old place does not", !world_over());
    in = NONE;

    printf("No tunnelling, at every level's speed\n");
    /* Every depth a rock can start a step at and cross in it: from the
     * craft's own (CRAFT_Z + 0) to 1/256 short of the speed beyond. */
    for (ok = 1, starts = 0, lv = 0; lv < WORLD_LEVELS; lv++)
        for (i = 0; i < levels[lv].speed; i++, starts++) {
            empty();
            set_level(lv);
            put(ROCK_SMALL, 0, START_Y, CRAFT_Z + i);
            world_step(&in);
            ok = ok && world_over();
        }
    CHECK("the top speed is 11 units a step", levels[WORLD_LEVELS - 1].speed == fix_from_int(11));
    CHECK("at each level's speed (4 to 11), a rock starting at any of the 15360 depths "
          "within one step of the craft's is hit in that step", ok && starts == 15360);
    empty();
    set_level(WORLD_LEVELS - 1);
    put(ROCK_SMALL, 0, START_Y, CRAFT_Z + 1);   /* 1/256 of a unit beyond */
    world_step(&in);
    CHECK("...such as 1/256 of a unit beyond, which jumps to almost 11 units in front",
          world_over() && objects[0].z == CRAFT_Z + 1 - fix_from_int(11));
    empty();
    set_level(WORLD_LEVELS - 1);
    put(ROCK_SMALL, 0, START_Y, CRAFT_Z + fix_from_int(11) + 1);
    world_step(&in);
    hits = world_over();
    world_step(&in);
    CHECK("a rock 11 units and 1/256 beyond is hit on the second step, not the first",
          !hits && world_over());
    empty();
    put(ROCK_SMALL, 0, START_Y, CRAFT_Z - 1);
    hold(NONE, 20);
    CHECK("a rock already past the craft's depth is not tested", !world_over());

    printf("The craft\n");
    empty();
    in.right = 1;
    for (ok = 1, i = 0; i < 9; i++) {
        if (i == 4)
            in.right = 0;
        world_step(&in);
        ok = ok && craft.x == eased[i];
    }
    CHECK("eases in (0.5, 1, 1.5, 2 units a step) and out (1.5, 1, 0.5): 8 units in all", ok);
    empty();
    in = NONE;
    in.left = in.right = 1;
    hold(in, 50);
    CHECK("left and right together, from still: it doesn't move", craft.x == 0 && vx == 0);
    in = NONE;
    in.right = 1;
    hold(in, 10);
    before = craft.x;
    in.left = 1;
    hold(in, 10);
    CHECK("...and when moving: they ease it to a stop, as letting go would",
          craft.x == before + fix_from_int(3) && vx == 0);
    /* Each arrow in turn (left, right, up, down), held for 2000 steps;
     * then the opposite arrow for one step. edge is where it should
     * stop, and p is the craft's x or y, whichever that arrow moves. */
    for (ok = 1, ok2 = 1, i = 0; i < 4; i++) {
        Fixed edge = i < 2 ? fix_from_int(LANE_X) : fix_from_int(LANE_Y), *p;
        if (i == 0 || i == 3)
            edge = -edge;
        p = i < 2 ? &craft.x : &craft.y;
        empty();
        in = NONE;
        in.left = i == 0, in.right = i == 1, in.up = i == 2, in.down = i == 3;
        for (starts = 0; starts < 2000; starts++) {
            world_step(&in);
            ok = ok && craft.x >= -fix_from_int(LANE_X) && craft.x <= fix_from_int(LANE_X)
                    && craft.y >= -fix_from_int(LANE_Y) && craft.y <= fix_from_int(LANE_Y);
        }
        ok = ok && *p == edge;
        in = NONE;
        in.right = i == 0, in.left = i == 1, in.down = i == 2, in.up = i == 3;
        world_step(&in);
        ok2 = ok2 && *p == (edge > 0 ? edge - CRAFT_ACCEL : edge + CRAFT_ACCEL);
    }
    CHECK("each arrow held for 2000 steps: inside the lane every step, stopped at its edge", ok);
    CHECK("...and the opposite arrow moves it away at once: it stopped there, it doesn't press on", ok2);

    return check_done();
}
