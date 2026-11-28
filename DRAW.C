/* DRAW.C - perspective, by way of a starfield; and the three screens.
 *
 * Lesson: to draw a 3D point on a flat screen, divide by its depth. A
 * star is at x (across), y (up and down) and z (how far into the screen).
 * On the screen it is at x / z and y / z, from the middle. Twice as far
 * away, it is half as far from the middle; that is all perspective is.
 * Move every star towards you (z gets smaller) and they stream outwards
 * from the middle, faster the nearer they are, as stars do in films.
 *
 * Positions are Fixed (FIXED.H), so stars move by fractions of a unit
 * and still use whole-number sums. The picture is depth 8: each pixel is
 * a palette index, and the layer's palette starts as a grey ramp (0
 * black to 255 white), so a bigger index is a brighter star.
 */
/* Through SDL3, GFX.H brings in SDL3's own main(), which starts SDL and
 * then calls ours. Only MAIN.C may have it, so every other file that
 * includes GFX.H says so first, as GFX.C does. */
#define SDL_MAIN_NOIMPL
#include <stdio.h>
#include <string.h>
#include "GFX.H"
#include "RNG.H"
#include "DRAW.H"

/* 128 stars: enough to fill the sky. Each costs two divides a step and
 * two a frame, and a pixel or four: little beside clearing the 64000
 * pixels of the frame and showing them. */
#define STARS   128
#define FOCAL   128                       /* screen pixels per unit of x / z */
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

/* Where star s is on the screen. Returns 0 if it is off the screen.
 *
 * x and z are both Fixed, so x / z has no 256 left in it: it is a plain
 * number, and the plain "/" of C is right. The range: |x| is at most 1280
 * units, 1280 * 256 * FOCAL is 41943040, well inside 32 bits, so this
 * needs no 64-bit sums (fix_div would do them, slower on a 386). */
static int project(const Star *s, int *sx, int *sy)
{
    *sx = gfx_width / 2 + (int)(s->x * FOCAL / s->z);
    *sy = gfx_height / 2 - (int)(s->y * FOCAL / s->z);   /* y goes up, rows go down */
    return *sx >= 0 && *sx < gfx_width - 1 && *sy >= 0 && *sy < gfx_height - 1;
}

/* A new star, somewhere across the far end of the lane. */
static void star_new(Star *s, Fixed z)
{
    s->x = fix_from_int(rng_range_from(&sky, -WIDE, WIDE));
    s->y = fix_from_int(rng_range_from(&sky, -HIGH, HIGH));
    s->z = z;
}

void draw_start(void)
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
        if (s->z < NEAR || !project(s, &sx, &sy))
            star_new(s, FAR - rng_range_from(&sky, 0, fix_from_int(64)));
    }
}

/* Every star as a dot: the farthest dim (index 55, at z = FAR), the
 * nearest nearly white (255), and those nearer than 128 units 2 by 2
 * pixels, so they seem to grow as they pass. */
static void draw_stars(void)
{
    int i, sx, sy, grey;
    for (i = 0; i < STARS; i++) {
        const Star *s = &stars[i];
        if (!project(s, &sx, &sy))
            continue;
        grey = 255 - (int)(s->z / (FAR / 200));   /* 255 down to 55 */
        gfx_pixels8[sy * gfx_width + sx] = (unsigned char)grey;
        if (s->z < fix_from_int(128)) {   /* project left room for the 2 by 2 */
            gfx_pixels8[sy * gfx_width + sx + 1] = (unsigned char)grey;
            gfx_pixels8[(sy + 1) * gfx_width + sx] = (unsigned char)grey;
            gfx_pixels8[(sy + 1) * gfx_width + sx + 1] = (unsigned char)grey;
        }
    }
}

/* A clear sky: black, then the stars. */
static void sky_draw(void)
{
    memset(gfx_pixels8, 0, (size_t)gfx_width * gfx_height);
    draw_stars();
}

/* Text centred from left to right. Each character is 8 pixels wide. */
static void text_centre(int y, const char *text)
{
    gfx_text((gfx_width - 8 * (int)strlen(text)) / 2, y, text, 255);
}

/* The three screens. Their words are placeholders: the real screens
 * come with the pictures, and the best score with saving it. */
void draw_title(void)
{
    sky_draw();
    text_centre(70, "STARLANE");
    text_centre(120, "Enter to fly, Esc to leave");
}

void draw_playing(long score, int paused)
{
    char line[32];
    sky_draw();
    snprintf(line, sizeof line, "%ld", score);
    gfx_text(4, 4, line, 255);
    if (paused)
        text_centre(96, "Paused: P to go on");
}

void draw_over(long score)
{
    char line[32];
    sky_draw();
    text_centre(80, "Game over");
    snprintf(line, sizeof line, "Score %ld", score);
    text_centre(100, line);
    text_centre(130, "Enter or Esc: the title");
}
