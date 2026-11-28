/* WORLD.H - the game's rules, as the rest of the program sees them.
 *
 * Lesson: a header is a promise. MAIN.C (and HUD.C, to draw) calls
 * these functions and knows nothing else about the world, so the rules
 * can change without touching the loop or the pictures.
 *
 * The world knows nothing about the screen or the keyboard either: it
 * is given the keys as an Input, one step at a time. That is what lets
 * the tests play a run on Linux with keys from a script.
 *
 * The world in numbers. Everything is in world units, kept as Fixed
 * (FIXED.H: 256 to the unit). The viewer is at (0, 0, 0) and looks
 * along +z, into the screen. x grows to the right and y grows upwards.
 * A thing at (x, y, z) is drawn at x / z and y / z from the middle of
 * the screen, so the units only matter in proportion to each other.
 * With 128 pixels per unit of x / z (FOCAL, in DRAW.H, for the stars
 * and everything else), one unit at the craft's depth is 2 pixels.
 */
#ifndef WORLD_H
#define WORLD_H
#include "FIXED.H"

#define WORLD_STEP_MS 14   /* one step is 14 ms of game time: 71.4 a second (MAIN.C) */

/* Depths, along z. Rocks and cells appear at FAR_Z, come nearer every
 * step, and are gone once they are nearer than NEAR_Z, having flown
 * past the craft at CRAFT_Z, which never moves in z.
 *  - FAR_Z, 1024: 16 times the craft's depth, so a thing appears at a
 *    sixteenth of the size it has at the craft: a large rock as 3
 *    pixels. It is where the stars start, too.
 *  - CRAFT_Z, 64: near, so the craft is drawn large (2 pixels a unit),
 *    and far enough that the whole lane fits on the screen at its depth.
 *  - NEAR_Z, 16: a quarter of the craft's depth. A thing there is drawn
 *    4 times as large as at the craft; most are past the screen's edge. */
#define FAR_Z     fix_from_int(1024)
#define CRAFT_Z   fix_from_int(64)
#define NEAR_Z    fix_from_int(16)

/* The lane, in units: the craft's middle, and every object's, stays
 * within LANE_X of the middle across and LANE_Y up and down. At the
 * craft's depth that is 256 by 160 pixels, so the craft is still all
 * on the 320 by 200 screen at the lane's edges. The craft starts in
 * the middle across and low down, START_Y, as the design asks. */
#define LANE_X    64
#define LANE_Y    40
#define START_Y   (-24)

/* Sizes of the pictures, whole width (and height, for the square ones),
 * in units. The craft is flat, 32 by 16 pixels at its depth. The rocks
 * are half, once and one and a half times its width; a cell is small,
 * so it takes aim to collect. */
#define CRAFT_W   16
#define CRAFT_H   8
#define SMALL_W   8                   /* the three rocks */
#define MEDIUM_W  16
#define LARGE_W   24
#define CELL_W    8                   /* an energy cell */

/* Hit boxes: what collision uses, smaller than the pictures. A rock's
 * picture is round, and its corners are sky; the craft's wing tips are
 * thin. So a rock hits with the middle three quarters of its picture
 * (WORLD.C, hit_size), and the craft is hit only inside a box of 12 by
 * 6 units, three quarters of its picture each way, inside its wings. A
 * cell is collected with its whole picture: forgiving the other way. */
#define CRAFT_HIT_W  12
#define CRAFT_HIT_H  6

/* The craft's movement, in Fixed units a step. It eases in and out:
 * see ease() in WORLD.C. Full speed is 2 units a step, 143 a second:
 * across the lane in under a second. */
#define CRAFT_SPEED  (FIX_ONE * 2)
#define CRAFT_ACCEL  (FIX_ONE / 2)

/* Fairness (WORLD.C, corridor_move): rocks always leave a column of the
 * lane free, the corridor: CRAFT_W wide plus GAP_MARGIN units on each side,
 * 24 in all, with no rock's picture in it. The craft is safe from every
 * rock of a row while its middle is within CORRIDOR_SAFE units of the
 * corridor's (WORLD.C works it out from the hit boxes). From one row to
 * the next the corridor moves at most CORRIDOR_DRIFT units, which the
 * craft can always follow (WORLD.C says why). */
#define GAP_MARGIN      4
#define CORRIDOR_SAFE   7
#define CORRIDOR_DRIFT  8

/* The array of objects has MAX_OBJECTS places. In play at most 32 are
 * in use (8 rows of 4, at the top levels); tests/t_rules.c checks that,
 * and that even a level table made to fill it (the slowest speed with
 * the most rows) needs only 88. */
#define MAX_OBJECTS 96

/* Score: a cell is worth CELL_SCORE; one object in CELL_ODDS is a cell. */
#define CELL_SCORE  50
#define CELL_ODDS   8

/* The levels of speed: WORLD.C has the table. */
#define WORLD_LEVELS 8

/* The keys held during one step: 1 held, 0 not. */
typedef struct {
    int left, right, up, down;
} Input;

/* What drawing needs to know about the craft: where it is. */
typedef struct {
    Fixed x, y;
} Craft;

/* The four kinds of object. */
enum { ROCK_SMALL, ROCK_MEDIUM, ROCK_LARGE, CELL };

/* One rock or cell: its kind, its middle, and its width in Fixed (all
 * four are square). */
typedef struct {
    int kind;
    Fixed x, y, z, size;
} Object;

/* What happened in the last step that is worth a sound: these bits. */
#define EVENT_CELL   1      /* a cell was collected */
#define EVENT_LEVEL  2      /* the lane got faster */
#define EVENT_HIT    4      /* a rock hit the craft: the run is over */

void world_start(unsigned seed);      /* a new run, its random numbers from seed */
void world_step(const Input *in);     /* move the world on by one step */
int  world_over(void);                /* 1 once the run has ended */
long world_score(void);               /* the run's score so far (a long: see below) */
int  world_level(void);               /* 0 at the start, up to WORLD_LEVELS - 1 */
Fixed world_speed(void);              /* how far everything comes nearer each step */
int  world_events(void);              /* the EVENT_ bits of the last step */

const Craft *world_craft(void);       /* the craft, to read */
int  world_count(void);               /* how many objects there are */
/* The objects in the order to paint them: world_farthest(0) is the
 * farthest, world_farthest(world_count() - 1) the nearest. (WORLD.C
 * keeps its array the other way round, nearest first.) */
const Object *world_farthest(int i);
Fixed hit_size(const Object *o);      /* the width of o's hit box */

/* A long is 32 bits in DJGPP: up to 2147483647. A run scores at most
 * about 700 points a second (8 a step at the top level, 71.4 steps a
 * second, and the cells), so one run would have to last about 35 days
 * to go past it. */

#endif
