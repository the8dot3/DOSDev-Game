/* t_scale.c - checks DRAW.C's sprite_draw at sizes that are not whole
 * multiples of the picture's.
 *
 * Lesson: a test of "nearest pixel" scaling needs the exact answer to
 * compare with. Screen pixel i of a box b.w wide has its middle at
 * i + 1/2; in the picture, w pixels across, that is (i + 1/2) * w / b.w,
 * and the picture pixel there is the whole part of it:
 *
 *     column (2i + 1) * w / (2 * b.w),   row (2j + 1) * h / (2 * b.h)
 *
 * worked out here with whole numbers, nothing added up. sprite_draw
 * gets there by adding a step, and the test checks every pixel of every
 * size against this sum. A step kept with too few bits of fraction, or
 * rounded the other way, reads the wrong pixel somewhere.
 */
#include <string.h>
#include "check.h"
#include "../DRAW.H"

#define W 320
#define H 200
static unsigned char pixels[W * H];
static const Canvas screen_ = { pixels, W, H, W };

/* 5 by 3, every pixel its own colour, so a wrong one shows: the last
 * row and the last column are unlike any other. */
static const char *const odd_rows[3] = { "abcde", "fghij", "klmno" };
static const unsigned char odd_ink[128] = {
    ['a'] = 1, ['b'] = 2, ['c'] = 3, ['d'] = 4, ['e'] = 5, ['f'] = 6, ['g'] = 7, ['h'] = 8,
    ['i'] = 9, ['j'] = 10, ['k'] = 11, ['l'] = 12, ['m'] = 13, ['n'] = 14, ['o'] = 15,
};
static const Sprite odd = { 5, 3, odd_rows, odd_ink };

/* Draw s in a box bw by bh at (x, y) and compare every pixel of the box
 * that is on the screen with the exact sum. 1 if all agree. */
static int exact(const Sprite *s, int x, int y, int bw, int bh)
{
    Box b;
    int i, j;
    memset(pixels, 0, sizeof pixels);
    b.x = x; b.y = y; b.w = bw; b.h = bh;
    sprite_draw(&screen_, s, b, 0);
    for (j = y < 0 ? -y : 0; j < bh && y + j < H; j++)          /* the rows on the screen */
        for (i = x < 0 ? -x : 0; i < bw && x + i < W; i++) {    /* ...and the columns */
            int c = (unsigned char)s->rows[(2 * j + 1) * s->h / (2 * bh)][(2 * i + 1) * s->w / (2 * bw)];
            if (pixels[(y + j) * W + x + i] != s->ink[c])
                return 0;
        }
    return 1;
}

/* A picture one row high (or one column wide) whose n pixels are all
 * different, to check every place along a row (or down a column). */
#define LONGEST 4324
static unsigned char line[LONGEST];
static char strip_row[49];
static const char *strip_rows[48];
static unsigned char strip_ink[128];

/* Every box from 1 to LONGEST pixels long, for a strip n pixels long,
 * across (down = 0) or down (down = 1): 1 if every pixel is exact. */
static int strip_exact(int n, int down)
{
    Sprite s;
    Canvas c;
    Box b = { 0, 0, 1, 1 };
    int i, len;
    for (i = 0; i < n; i++) {
        strip_row[i] = (char)('0' + i);           /* '0' to '_': 48 characters */
        strip_ink[(unsigned char)('0' + i)] = (unsigned char)(i + 1);
        strip_rows[i] = strip_row + i;            /* down: row i is character i */
    }
    strip_row[n] = 0;
    s.w = down ? 1 : n;
    s.h = down ? n : 1;
    s.rows = down ? strip_rows : (const char *const *)&strip_rows[0];
    s.ink = strip_ink;
    c.pixels = line;
    c.width = down ? 1 : LONGEST;
    c.height = down ? LONGEST : 1;
    c.pitch = down ? 1 : LONGEST;
    for (len = 1; len <= LONGEST; len++) {
        if (down) b.h = len; else b.w = len;
        sprite_draw(&c, &s, b, 0);
        for (i = 0; i < len; i++)
            if (line[i] != (2 * i + 1) * n / (2 * len) + 1)
                return 0;
    }
    return 1;
}

int main(void)
{
    static const int sizes[] = { 1, 2, 3, 5, 7, 13, 24, 31, 47, 48, 49, 64, 76, 96, 100, 143,
                                 160, 191, 192, 199 };
    int i, ok, n = (int)(sizeof sizes / sizeof sizes[0]);

    printf("Scaled pictures, pixel by pixel (DRAW.C)\n");
    for (ok = 1, i = 0; i < n; i++)
        ok = ok && exact(&rock_sprite[2], 0, 0, sizes[i] > W ? W : sizes[i], sizes[i] > H ? H : sizes[i]);
    CHECK("the large rock (48 by 48) at 20 sizes from 1 to 199: every pixel the nearest one", ok);
    for (ok = 1, i = 0; i < n; i++)
        ok = ok && exact(&odd, 3, 2, sizes[i], sizes[n - 1 - i]);
    CHECK("a 5 by 3 picture, every pixel its own, stretched unevenly (1 by 199 ... 199 by 1)", ok);
    for (ok = 1, i = 1; i <= 192; i++)
        ok = ok && exact(&craft_sprite[0], 0, 0, i, i / 2 + 1) && exact(&cell_sprite[1], 100, 50, i % 97 + 1, i);
    CHECK("the craft and the cell at every width from 1 to 192", ok);
    for (ok = 1, i = 193; i <= 3072; i += 7)
        ok = ok && exact(&odd, -i / 3, -i / 4, i, i);
    CHECK("...and boxes up to 3072 pixels (a rock 1 unit away), cut by the screen's edges", ok);
    /* DRAW.C's bound covers boxes up to 2896 pixels; project() can give
     * up to 3072. Every length up to 4324, across and down, for every
     * size Starlane's pictures have (the glyphs are 8 by 10): */
    ok = strip_exact(8, 0) && strip_exact(10, 1) && strip_exact(16, 0) && strip_exact(16, 1)
         && strip_exact(32, 0) && strip_exact(32, 1) && strip_exact(48, 0) && strip_exact(48, 1);
    CHECK("pictures 8, 10, 16, 32 and 48 pixels long, at every length from 1 to 4324, "
          "across and down: every pixel exact", ok);
    return check_done();
}
