/* DRAW.C - perspective, and a sprite drawn at any size.
 *
 * Lesson 1: perspective. A thing at (x, y, z) in the world is drawn at
 *
 *     screen x = CENTRE_X + x * F / z        screen y = CENTRE_Y - y * F / z
 *
 * and a thing w units wide is drawn w * F / z pixels wide. Twice as far
 * away, half as far from the middle and half the size. This is the
 * wireframe cube's projection (DOSDev's gfx-wireframe example: W / 2 +
 * FOV * x / z), with whole numbers instead of floats, and used for the
 * size of a picture as well as for its place. (The minus: y grows
 * upwards in the world and downwards on the screen.)
 *
 * F, the focal length, is FOCAL = 128 pixels. The stars (STARS.C) use the
 * same F: one projection for everything, or the rocks and the stars
 * would not seem to be in the same space. The screen's edge is 160
 * pixels from the middle, so the view is a little wider than the cube's
 * (its FOV is 160).
 *
 * Why 128? The craft is at CRAFT_Z = 64 units and is CRAFT_W = 16 units
 * wide. In fixed point (FIXED.H, 256 to the unit) that is z = 16384 and
 * w = 4096, and
 *
 *     w * F / z = 4096 * 128 / 16384 = 32 pixels.
 *
 * The two 256s cancel (one in w, one in z), so the answer is in plain
 * pixels and needs no fix_div. 32 by 16 is the size of the craft's
 * picture: at the craft's depth everything is drawn 1:1, 2 pixels to the
 * unit, and every picture in SPRITES.C is drawn at its size there. A
 * rock at FAR_Z (1024) is 1/16 of that, and at NEAR_Z (16) 4 times it.
 *
 * The range: x * F must fit in 32 bits. The objects WORLD.C makes stay
 * within LANE_X (64) units of the middle across and LANE_Y (40) up and
 * down: 64 * 256 * 128 is 2097152, far inside 2^31.
 *
 * Lesson 2: drawing a picture at any size, by nearest pixel. For each
 * screen pixel, ask which picture pixel lands there, and copy it. The
 * middle of screen pixel i of a box b.w wide is at i + 1/2; in a
 * picture w pixels wide that is at (i + 1/2) * w / b.w. Going along a
 * row, that place moves by the same amount for each screen pixel: the
 * step, w / b.w, picture pixels per screen pixel. A 48-pixel rock drawn
 * 96 wide has a step of 0.5 (each picture pixel twice); drawn 24 wide,
 * a step of 2 (every other one). So the loop adds the step and never
 * multiplies or divides; the two divides that find the steps, across
 * and down, are done once per picture, not once per pixel.
 *
 * The step is kept in fixed point with 24 bits of fraction, not FIXED.H's
 * 8, because its error is added up once for each screen pixel of the
 * box: up to 192 times for anything WORLD.C makes, and 3072 times for a
 * rock 1 unit away. The step w / b.w rarely comes out even (48 / 7 is
 * 6.857...), so it is rounded up, and so is the half step it starts
 * with: every place the loop reaches is then at or just past the exact
 * one, never short of it. That matters when the exact place is a whole
 * number, the border between two picture pixels: the exact sum says
 * the second, and a place a hair short would give the first. Just past
 * is harmless if the hair stays small. Each step adds less than 2^-24
 * of a pixel to it, so over a box b.w wide it stays under b.w / 2^24;
 * an exact place that is not on a border is at least 1 / (2 * b.w)
 * from the next one, and the last is w / (2 * b.w) from the picture's
 * end. For any box up to 2896 pixels wide the hair is the smaller, so
 * every pixel is the exact one and the last read is inside the picture.
 * (With 16 bits of fraction that holds only up to 181 pixels.) The proof
 * stops at 2896, and project() can give boxes up to 3072; past the
 * proof, tests/t_scale.c tries every length up to 4324 for every size
 * of picture Starlane has, and every pixel is still exact. It also
 * checks many sizes of the real pictures against the exact sum.
 *
 * The pictures must be under 86 pixels wide and high. u can reach a
 * picture's width and a half times 2^24 (the half step, then one step
 * more after the last pixel when the step is the whole picture), and
 * that must fit in 31 bits: 86 * 1.5 * 2^24 would not. The largest
 * picture is 48.
 */
#define SDL_MAIN_NOIMPL
#include "GFX.H"
#include "DRAW.H"

#define FRAC 24              /* bits of fraction in the sprite loop (lesson 2) */

long draw_pixels;

Canvas screen_canvas(void)
{
    Canvas c;
    c.pixels = gfx_pixels8;
    c.width = gfx_width;
    c.height = gfx_height;
    c.pitch = gfx_width;
    return c;
}

/* Where a thing at (x, y, z), w by h units, is on the screen: the box b.
 * Returns 0 if there is nothing to draw: behind the viewer or too near
 * (z under MIN_Z: WORLD.C removes objects long before, at 16 units; this
 * keeps the sums below in range for anything WORLD.C makes), or less
 * than a pixel.
 *
 * Every number here is Fixed and has one 256 in it; each division is
 * one Fixed by another, so the 256s cancel and the answers are pixels.
 * C's "/" cuts towards zero, the same on both sides of the middle, so a
 * scene that is the same on the left and the right is drawn that way,
 * to within a pixel for boxes of an odd width (b->w / 2 leaves the
 * extra pixel on the right on both sides). */
int project(Fixed x, Fixed y, Fixed z, Fixed w, Fixed h, Box *b)
{
    int sx, sy;
    if (z < MIN_Z)
        return 0;
    b->w = w * FOCAL / z;
    b->h = h * FOCAL / z;
    if (b->w <= 0 || b->h <= 0)
        return 0;
    sx = CENTRE_X + x * FOCAL / z;
    sy = CENTRE_Y - y * FOCAL / z;
    b->x = sx - b->w / 2;
    b->y = sy - b->h / 2;
    return 1;
}

/* How much to add to a picture's indexes at depth z, to fade it into the
 * sky (PALETTE.C: level n is n * COLOURS further on). Up to 128 units
 * away, level 0; then one level more for each 128 units, up to 7 from
 * 896 units on. Things grow brighter as they come in, as they would
 * out of a haze. One divide an object, not one a pixel. */
int depth_dim(Fixed z)
{
    int level = fix_to_int(z) / 128;
    if (level < 0)
        level = 0;
    if (level > LEVELS - 1)
        level = LEVELS - 1;
    return level * COLOURS;
}

/* Picture s scaled to fill box b, every index plus dim, on canvas c.
 *
 * First the clipping, once for the whole picture: which columns and
 * rows of b are on the canvas. Then where the first of them starts in
 * the picture. Then the loops, which touch only pixels on the canvas,
 * so they never ask "is this one on the screen?".
 *
 * The positions in the picture, u across and v down, are in 8.24 fixed
 * point (2^24 to a picture pixel). Each starts half a step in, so the
 * pixel taken is the one under the middle of each screen pixel; that
 * keeps the picture centred in its box and, at 1:1, takes picture pixel
 * i for screen pixel i exactly. */
void sprite_draw(const Canvas *c, const Sprite *s, Box b, int dim)
{
    int x0, x1, y0, y1, y;
    int32_t step_u, step_v, u0, v;
    /* Copied into a variable of its own: the loop writes bytes, and C
     * lets a byte written through one pointer change any other, so
     * without this the compiler would read s->ink again for every pixel. */
    const unsigned char *ink = s->ink;

    if (b.w <= 0 || b.h <= 0)
        return;
    /* The part of the box on the canvas: columns x0 to x1 - 1, rows y0
     * to y1 - 1. If that is nothing, there is nothing to do. */
    x0 = b.x < 0 ? 0 : b.x;
    y0 = b.y < 0 ? 0 : b.y;
    x1 = b.x + b.w > c->width ? c->width : b.x + b.w;
    y1 = b.y + b.h > c->height ? c->height : b.y + b.h;
    if (x0 >= x1 || y0 >= y1)
        return;

    /* Picture pixels per screen pixel, the two divides of the drawing,
     * each rounded up (lesson 2): (a + b - 1) / b is a / b rounded up. */
    step_u = (((int32_t)s->w << FRAC) + b.w - 1) / b.w;
    step_v = (((int32_t)s->h << FRAC) + b.h - 1) / b.h;
    /* Where column x0 and row y0 fall in the picture: half a step in,
     * rounded up, then the columns and rows cut off at the left and the
     * top skipped. (x0 - b.x) is less than b.w, so these stay under
     * s->w * 2^24 plus a little: no overflow. */
    u0 = (step_u + 1) / 2 + (x0 - b.x) * step_u;
    v = (step_v + 1) / 2 + (y0 - b.y) * step_v;
    draw_pixels += (long)(x1 - x0) * (y1 - y0);

    for (y = y0; y < y1; y++, v += step_v) {
        const char *src = s->rows[v >> FRAC];      /* the picture's row */
        unsigned char *dst = c->pixels + y * c->pitch + x0;
        unsigned char *end = dst + (x1 - x0);      /* one past the last */
        int32_t u = u0;
        for (; dst < end; dst++, u += step_u) {
            /* & 127: the ink has 128 places, and a character above 127
             * (none is, tests/t_hud.c checks) must not read past them. */
            unsigned char colour = ink[src[u >> FRAC] & 127];
            if (colour)                             /* 0: see-through */
                *dst = (unsigned char)(colour + dim);
        }
    }
}
