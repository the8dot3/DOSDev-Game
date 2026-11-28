/* WORLD.C - the rules: the craft, the rocks and cells, collision, score.
 *
 * Lesson: a game's rules are plain sums, done once a step. Each step
 * the craft moves by the keys held, every object comes nearer by the
 * same amount, anything that reaches the craft's depth is checked
 * against it, and now and then a new row of objects appears far away.
 * There is no drawing here and no GFX.H, so the tests run these rules
 * on Linux exactly as the game runs them on DOS.
 *
 * The objects are a queue in a plain array. A new row joins at the
 * back (the far end, FAR_Z); objects leave from the front once they
 * have flown past; a collected cell leaves from wherever it is, and
 * the ones behind it move up. Since every object moves at the same
 * speed and starts at the same depth, an object that came later is
 * always farther away: the array stays in order, nearest first, with
 * no sorting. That matters for drawing, which paints far things first
 * so that near things cover them: world_farthest(0) is the farthest, and
 * counting up from it is the order to paint in. And no malloc: the
 * array is all there is, and tests/t_rules.c shows it never fills.
 */
#include "RNG.H"
#include "WORLD.H"

/* The levels. Every 600 steps survived (8.4 seconds) the lane gets
 * faster, and the rows come more often and hold more, until the last
 * level, reached after a minute. A row comes every interval steps, so
 * within a level rows start speed * interval units apart: 160 at the
 * start, never less than 132 (the last level), and they keep that
 * distance, as all move together. Across a level change it is no less:
 * the wait for the next row was set at the old, slower level, and some
 * of it is run at the new speed, so the gap only grows (a row made just
 * before the last level is at least 140 behind the one before). At 11
 * units a step, the fastest, a gap of 132 takes 12 steps to close, and
 * 140 takes 12.7: so two rows reach the craft at least 12 steps apart.
 * The fairness rule (row_new) counts on that. */
typedef struct {
    long from;        /* steps survived when this level starts */
    Fixed speed;      /* units everything comes nearer each step */
    int interval;     /* steps from one row to the next */
    int per_row;      /* objects in a row */
} Level;

static const Level levels[WORLD_LEVELS] = {
    {    0, FIX_ONE * 4,  40, 2 },
    {  600, FIX_ONE * 5,  34, 2 },
    { 1200, FIX_ONE * 6,  28, 2 },
    { 1800, FIX_ONE * 7,  24, 3 },
    { 2400, FIX_ONE * 8,  20, 3 },
    { 3000, FIX_ONE * 9,  17, 3 },
    { 3600, FIX_ONE * 10, 14, 4 },
    { 4200, FIX_ONE * 11, 12, 4 },
};

static const int widths[4] = { SMALL_W, MEDIUM_W, LARGE_W, CELL_W };   /* by kind */

/* The world. static: only this file can change it. */
static Craft craft;
static Fixed vx, vy;                     /* the craft's speed, in units a step */
static Object objects[MAX_OBJECTS];      /* nearest first: see the top */
static int count;                        /* how many of them are in use */
static long steps, score;                /* steps survived, and the score */
static int level, over, events;
static Fixed speed;                      /* the level's pace, copied out of */
static int interval, per_row;            /* levels[] (the tests change them) */
static int wait;                         /* steps until the next row */
static int corridor;                     /* the free column's middle, in units */

static void set_level(int n)
{
    level = n;
    speed = levels[n].speed;
    interval = levels[n].interval;
    per_row = levels[n].per_row;
}

/* Easing. The craft's speed moves towards the speed the keys ask for
 * (want: CRAFT_SPEED one way or the other, or 0 with no key or both) by
 * CRAFT_ACCEL a step, and stops there, without going past it. A key
 * held for 4 steps, then let go for 3 (speed v and place x, in units):
 *
 *     step   1    2    3    4    5    6    7
 *     v     0.5  1    1.5  2    1.5  1    0.5   (then 0)
 *     x     0.5  1.5  3    5    6.5  7.5  8
 *
 * So full speed after 4 steps (56 ms), and it glides 3 units more and
 * stops. Both keys ask for 0, so they stop it as letting go does. Small,
 * quick changes of speed like these feel smooth, and a tap still moves
 * it a little. */
static Fixed ease(Fixed v, int minus, int plus)
{
    Fixed want = (plus - minus) * CRAFT_SPEED;
    if (v < want) {
        v += CRAFT_ACCEL;              /* faster to the right... */
        if (v > want)
            v = want;                  /* ...but not past what was asked */
    } else if (v > want) {
        v -= CRAFT_ACCEL;
        if (v < want)
            v = want;
    }
    return v;
}

/* Move p by v, but not past limit either way. At the edge the speed
 * becomes 0: the craft stops there, rather than pressing on unseen and
 * taking steps to come back once the key is let go. */
static void move(Fixed *p, Fixed *v, int limit)
{
    *p += *v;
    if (*p > fix_from_int(limit)) {
        *p = fix_from_int(limit);
        *v = 0;
    } else if (*p < -fix_from_int(limit)) {
        *p = -fix_from_int(limit);
        *v = 0;
    }
}

static void craft_step(const Input *in)
{
    vx = ease(vx, in->left, in->right);
    vy = ease(vy, in->down, in->up);   /* y grows upwards */
    move(&craft.x, &vx, LANE_X);
    move(&craft.y, &vy, LANE_Y);
}

/* The width of an object's hit box (WORLD.H says why it is smaller
 * than the picture): a cell's whole picture, a rock's middle three
 * quarters. 8, 16 and 24 units give 6, 12 and 18. */
Fixed hit_size(const Object *o)
{
    return o->kind == CELL ? o->size : o->size * 3 / 4;
}

/* 1 if o, at the craft's depth, overlaps it. Both hit boxes are
 * rectangles on that plane; they overlap when their middles are nearer,
 * across and up, than half their two widths added. Twice the distance
 * is compared with the whole widths, which needs no dividing. Just
 * touching is not overlapping. For a small rock (6 units) and the craft
 * (12 by 6): it hits when its middle is less than 9 units across and 6
 * up or down from the craft's. */
static int touches(const Object *o)
{
    Fixed dx = o->x - craft.x, dy = o->y - craft.y, hit = hit_size(o);
    if (dx < 0) dx = -dx;
    if (dy < 0) dy = -dy;
    return 2 * dx < hit + fix_from_int(CRAFT_HIT_W)
        && 2 * dy < hit + fix_from_int(CRAFT_HIT_H);
}

/* Every object comes nearer by speed. One that crosses the craft's
 * depth in this step (at or beyond it before, nearer after) is tested.
 * Why "crosses" and not "is near"? At the top speed an object moves 11
 * units a step; a test for "within 1 unit of the craft's depth" would
 * let most objects jump over it unseen. Every object crosses once, so
 * every object is tested once, at any speed.
 *
 * The array is rewritten as it is read: kept counts the objects that
 * stay, and each is copied down to objects[kept]. Those that leave (a
 * collected cell, or anything past NEAR_Z) are simply not copied, and
 * the order of the rest is kept.
 *
 * Cells are counted as they are collected and scored after the loop,
 * and only if no rock hit in the same step: a step with a hit scores
 * nothing (world_step). */
static void objects_step(void)
{
    int i, kept = 0, crossing, cells = 0;
    for (i = 0; i < count; i++) {
        Object o = objects[i];
        crossing = o.z >= CRAFT_Z && o.z - speed < CRAFT_Z;
        o.z -= speed;
        if (crossing && touches(&o)) {
            if (o.kind == CELL) {
                cells++;
                continue;                 /* collected: not kept */
            }
            over = 1;
            events |= EVENT_HIT;
        }
        if (o.z >= NEAR_Z)
            objects[kept++] = o;
    }
    count = kept;
    if (cells && !over) {
        score += cells * CELL_SCORE;
        events |= EVENT_CELL;
    }
}

/* A new row at the far end, made fair.
 *
 * The rule: rocks always leave a column of the lane free, the corridor,
 * from top to bottom: CRAFT_W wide plus GAP_MARGIN on each side, 24
 * units, with no rock's picture in it. Up and down never matter, since
 * the corridor is the lane's full height. (Cells may be anywhere.)
 *
 * Where the craft is safe. A rock w wide has its middle at least 12 +
 * w / 2 from the corridor's middle, and its hit box is 3w / 4 wide, so
 * the box's edge is at least 12 + w / 8 away: 13 units for a small rock,
 * more for the others. The craft's box reaches CRAFT_HIT_W / 2 = 6 to
 * each side. So the craft is safe while its middle is within 13 - 6 =
 * 7 units of the corridor's middle: CORRIDOR_SAFE, the window.
 *
 * Why the craft can always follow. Each row moves the corridor at most
 * CORRIDOR_DRIFT (8) units, and rows reach the craft at least 12 steps
 * apart (see levels[]). Say the craft was in the window as one row
 * passed. The worst case is that it was at the window's left edge,
 * going left at full speed, and the next window is 8 units to the
 * right: its left edge is 8 units from where the craft is. Hold right,
 * and the craft's speed, step by step, is
 *
 *     -1.5  -1  -0.5  0  0.5  1  1.5  2  2  2  2     (units a step)
 *
 * which adds up to 8 in 11 steps: the craft is in the new window after
 * 11 steps, with the 12th to spare (it is still inside after 12). Any
 * other start is easier. So a player still in the window as one row
 * passes can always be in it when the next one does: the game never
 * builds a wall. The first row's corridor may be anywhere, but that row
 * takes 240 steps to come. tests/t_rules.c steers the real craft
 * through the worst case, and tests/t_fair.c plays 300 runs.
 *
 * A rock's middle is chosen from the whole units left of the corridor
 * and right of it, inside the lane, each as likely. For example, the
 * corridor at 20 and a medium rock (16 wide): its middle must be at
 * least 12 + 8 = 20 from 20, so at 0 or less (left: -64 to 0, 65
 * places) or at 40 or more (right: 40 to 64, 25 places). One number
 * from 0 to 89 picks one of the 90: 0 to 64 go left, 65 to 89 right.
 * The corridor is 24 wide and the lane 128, so at least one side always
 * has room, even for a large rock. */
static void row_new(void)
{
    int i, kind, x, lo, hi, left, right, r, half = CRAFT_W / 2 + GAP_MARGIN;
    Object *o;

    corridor += rng_range(-CORRIDOR_DRIFT, CORRIDOR_DRIFT);
    if (corridor > LANE_X) corridor = LANE_X;
    if (corridor < -LANE_X) corridor = -LANE_X;

    /* count < MAX_OBJECTS is never false (tests/t_rules.c), but a
     * full array must not be written past, whatever the tests say. */
    for (i = 0; i < per_row && count < MAX_OBJECTS; i++) {
        /* One object in CELL_ODDS is a cell; the rest are rocks of any size. */
        kind = rng_range(0, CELL_ODDS - 1) == 0 ? CELL : rng_range(ROCK_SMALL, ROCK_LARGE);
        if (kind == CELL) {
            x = rng_range(-LANE_X, LANE_X);
        } else {
            hi = corridor - half - widths[kind] / 2;   /* left of the corridor: */
            left = hi >= -LANE_X ? hi + LANE_X + 1 : 0;   /* -LANE_X to hi */
            lo = corridor + half + widths[kind] / 2;   /* right: lo to LANE_X */
            right = lo <= LANE_X ? LANE_X - lo + 1 : 0;
            r = rng_range(0, left + right - 1);
            x = r < left ? -LANE_X + r : lo + (r - left);
        }
        o = &objects[count++];
        o->kind = kind;
        o->x = fix_from_int(x);
        o->y = fix_from_int(rng_range(-LANE_Y, LANE_Y));
        o->z = FAR_Z;
        o->size = fix_from_int(widths[kind]);
    }
}

void world_start(unsigned seed)
{
    rng_seed(seed);
    craft.x = 0;
    craft.y = fix_from_int(START_Y);
    vx = vy = 0;
    count = 0;
    steps = score = 0;
    over = events = 0;
    set_level(0);
    wait = 1;                  /* the first row comes at once */
    corridor = rng_range(-LANE_X, LANE_X);   /* anywhere: not always round the craft */
}

/* One step: the level, the craft, the objects, perhaps a new row, and
 * the score. A step in which a rock hits still moves everything and
 * may bring a row, as any step does, but it scores nothing; the steps
 * after it do nothing at all.
 *
 * The score rule: the points a step survived is worth are the level's
 * number plus 1: 1 a step at level 0, 8 at level 7, the top speed. So
 * the faster the lane, the more each step is worth. A cell adds
 * CELL_SCORE (50). */
void world_step(const Input *in)
{
    events = 0;
    if (over)
        return;
    if (level + 1 < WORLD_LEVELS && steps >= levels[level + 1].from) {
        set_level(level + 1);
        events |= EVENT_LEVEL;
    }
    craft_step(in);
    objects_step();
    if (--wait <= 0) {
        row_new();
        wait = interval;
    }
    if (!over) {
        steps++;
        score += level + 1;
    }
}

int world_over(void)            { return over; }
long world_score(void)          { return score; }
int world_level(void)           { return level; }
Fixed world_speed(void)         { return speed; }
int world_events(void)          { return events; }
const Craft *world_craft(void)  { return &craft; }
int world_count(void)           { return count; }

/* The array keeps the nearest first; drawing wants the farthest first,
 * so i counts from the back. */
const Object *world_farthest(int i)
{
    if (i < 0 || i >= count)
        return 0;
    return &objects[count - 1 - i];
}
