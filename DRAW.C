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
 * The range: x * F must fit in 32 bits. x is at most a few hundred units
 * (a few hundred thousand as Fixed), times 128: far inside 2^31.
 *
 * Lesson 2: drawing a picture at any size, by nearest pixel. For each
 * screen pixel, ask which picture pixel lands there, and copy it. Going
 * along a row, that source position moves by the same amount for each
 * screen pixel: the step, picture pixels per screen pixel. A 48-pixel
 * rock drawn 96 wide has a step of 0.5 (each picture pixel twice); drawn
 * 24 wide, a step of 2 (every other one). So the loop adds the step and
 * never multiplies or divides; the one divide that finds the step is
 * done once per picture, not once per pixel.
 *
 * The step is kept in fixed point with 16 bits of fraction, not FIXED.H's
 * 8. The step is added up to 320 times along a row, and its error with
 * it: 1/256 of a pixel, 320 times, is more than a whole pixel, so the
 * last column could be read from the wrong place, or past the picture's
 * end. 1/65536, 320 times, is under 1/200 of a pixel. The size of the
 * fraction is chosen by how often the error is added up.
 */
#define SDL_MAIN_NOIMPL
#include "GFX.H"
#include "DRAW.H"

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
 * keeps the sums below in range for anything), or less than a pixel.
 *
 * Every number here is Fixed and has one 256 in it; each division is
 * one Fixed by another, so the 256s cancel and the answers are pixels.
 * C's "/" cuts towards zero, the same on both sides of the middle, so a
 * scene that is the same on the left and the right is drawn that way. */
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
 * The positions in the picture, u across and v down, are in 16.16 fixed
 * point (65536 to a picture pixel). Each starts half a step in, so the
 * pixel taken is the one under the middle of each screen pixel; that
 * keeps the picture centred in its box and, at 1:1, takes picture pixel
 * i for screen pixel i exactly. The last one read is under the middle
 * of the last screen pixel: always inside the picture. */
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

    /* Picture pixels per screen pixel, the two divides of the drawing. */
    step_u = ((int32_t)s->w << 16) / b.w;
    step_v = ((int32_t)s->h << 16) / b.h;
    /* Where column x0 and row y0 fall in the picture: skip the columns
     * and rows cut off at the left and the top. (x0 - b.x) is less than
     * b.w, so these stay under s->w * 65536: no overflow. */
    u0 = step_u / 2 + (x0 - b.x) * step_u;
    v = step_v / 2 + (y0 - b.y) * step_v;
    draw_pixels += (long)(x1 - x0) * (y1 - y0);

    for (y = y0; y < y1; y++, v += step_v) {
        const char *src = s->rows[v >> 16];        /* the picture's row */
        unsigned char *dst = c->pixels + y * c->pitch + x0;
        unsigned char *end = dst + (x1 - x0);      /* one past the last */
        int32_t u = u0;
        for (; dst < end; dst++, u += step_u) {
            unsigned char colour = ink[(unsigned char)src[u >> 16]];
            if (colour)                             /* 0: see-through */
                *dst = (unsigned char)(colour + dim);
        }
    }
}
