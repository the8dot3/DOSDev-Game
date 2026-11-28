/* STARS.C - a starfield: perspective with nothing but points.
 *
 * Lesson: to draw a 3D point on a flat screen, divide by its depth. A
 * star is at x (across), y (up and down) and z (how far into the screen).
 * On the screen it is at x / z and y / z from the middle, times FOCAL
 * (DRAW.C says why 128). Twice as far away, half as far from the middle;
 * that is all perspective is. Move every star towards you (z gets
 * smaller) and they stream outwards from the middle, faster the nearer
 * they are, as stars do in films.
 *
 * Positions are Fixed (FIXED.H), so stars move by fractions of a unit
 * and still use whole-number sums. Their colour comes from the palette's
 * levels (PALETTE.C): white, or pale blue for one star in three, at the
 * level of distance DRAW.C's depth_dim gives, so far stars are faint.
 */
#include "RNG.H"
#include "DRAW.H"

/* 128 stars: enough to fill the sky. Each costs two divides a step and
 * two a frame, and a pixel or four: little beside clearing the 64000
 * pixels of the frame and showing them. */
#define STARS   128
#define FAR     fix_from_int(1024)        /* where stars start */
#define NEAR    fix_from_int(16)          /* nearer than this, start again */
#define WIDE    1280                      /* stars start up to this far left or right */
#define HIGH    800                       /* ...and up or down: the screen's shape */

typedef struct {
    Fixed x, y, z;
} Star;

static Star stars[STARS];
/* The stars' own random numbers (RNG.H says why they aren't the game's). */
static uint32_t sky = 2024;

/* Where star s is on the screen. Returns 0 if it is off the screen,
 * leaving a pixel's room on the right and below for a 2 by 2 star.
 *
 * x and z are both Fixed, so x / z has no 256 left in it: it is a plain
 * number, and the plain "/" of C is right. It cuts towards zero, which
 * FIXED.H warns gives the column and row through the middle twice the
 * share of positions. For stars that is harmless: they are single dots
 * in random places, each there for a step or two, and nothing has to
 * line up with them. The range: |x| is at most 1280
 * units, 1280 * 256 * FOCAL is 41943040, well inside 32 bits, so this
 * needs no 64-bit sums (fix_div would do them, slower on a 386). */
static int star_place(const Star *s, int *sx, int *sy)
{
    *sx = CENTRE_X + (int)(s->x * FOCAL / s->z);
    *sy = CENTRE_Y - (int)(s->y * FOCAL / s->z);   /* y goes up, rows go down */
    return *sx >= 0 && *sx < 2 * CENTRE_X - 1 && *sy >= 0 && *sy < 2 * CENTRE_Y - 1;
}

/* A new star, somewhere across the far end of the lane. */
static void star_new(Star *s, Fixed z)
{
    s->x = fix_from_int(rng_range_from(&sky, -WIDE, WIDE));
    s->y = fix_from_int(rng_range_from(&sky, -HIGH, HIGH));
    s->z = z;
}

void stars_start(void)
{
    int i;
    /* At first, at every depth, so the sky starts full, not as a wall. */
    for (i = 0; i < STARS; i++)
        star_new(&stars[i], rng_range_from(&sky, NEAR, FAR));
}

void stars_step(Fixed speed)
{
    int i, sx, sy;
    for (i = 0; i < STARS; i++) {
        Star *s = &stars[i];
        s->z -= speed;
        /* Past us, or gone off the edge: back to the far end. A little
         * randomness in the depth keeps them from arriving in rows. */
        if (s->z < NEAR || !star_place(s, &sx, &sy))
            star_new(s, FAR - rng_range_from(&sky, 0, fix_from_int(64)));
    }
}

/* Every star as a dot, and those nearer than 128 units as 2 by 2 pixels,
 * so they seem to grow as they pass. The canvas is the screen (or a test's
 * copy of its size): star_place has already kept them on it. */
void stars_draw(const Canvas *c)
{
    int i, sx, sy;
    unsigned char ink, *p;
    for (i = 0; i < STARS; i++) {
        const Star *s = &stars[i];
        if (!star_place(s, &sx, &sy))
            continue;
        ink = (unsigned char)((i % 3 ? C_STAR : C_STARBLUE) + depth_dim(s->z));
        p = c->pixels + sy * c->pitch + sx;
        p[0] = ink;
        if (s->z < fix_from_int(128)) {
            p[1] = ink;
            p[c->pitch] = ink;
            p[c->pitch + 1] = ink;
        }
    }
}
