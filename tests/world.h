/* world.h - what the two tests of the rules share (t_world.c, t_rules.c).
 *
 * WORLD.C is included here, not linked, so a test can set up a scene in
 * the world's own static variables: one cell in front of the craft, the
 * top speed, no new rows. A test that does this checks the rules, not
 * the generator.
 *
 * The numbers the tests expect (the level table, the score rule) are
 * written out in the tests again, not read from WORLD.C, so that a slip
 * in WORLD.C's table shows.
 */
#ifndef TESTS_WORLD_H
#define TESTS_WORLD_H
#include <string.h>
#include "check.h"
#include "../WORLD.C"

static const Input NONE = { 0, 0, 0, 0 };

/* A run with nothing in it and no rows to come. */
static inline void empty(void)
{
    world_start(1);
    count = 0;
    wait = 1000000;
}

/* An object at (x, y) in whole units and z in Fixed, put at the back of
 * the queue: so put them nearest first. */
static inline void put(int kind, int x, int y, Fixed z)
{
    Object *o = &objects[count++];
    o->kind = kind;
    o->x = fix_from_int(x);
    o->y = fix_from_int(y);
    o->z = z;
    o->size = fix_from_int(kind == CELL ? CELL_W : kind == ROCK_LARGE ? LARGE_W
                           : kind == ROCK_MEDIUM ? MEDIUM_W : SMALL_W);
}

/* 1 if o crossed the craft's depth in the step just run: it was at or
 * beyond CRAFT_Z before, and is nearer now. */
static inline int crossed(const Object *o)
{
    return o->z < CRAFT_Z && o->z + speed >= CRAFT_Z;
}

/* n steps with the same keys held. (inline: a test that uses none of
 * these helpers is then not warned about them.) */
static inline void hold(Input in, int n)
{
    while (n-- > 0)
        world_step(&in);
}

#endif
