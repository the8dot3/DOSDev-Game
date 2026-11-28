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
    for (j = 0; j < bh; j++)
        for (i = 0; i < bw; i++) {
            int c = (unsigned char)s->rows[(2 * j + 1) * s->h / (2 * bh)][(2 * i + 1) * s->w / (2 * bw)];
            if (x + i < 0 || x + i >= W || y + j < 0 || y + j >= H)
                continue;
            if (pixels[(y + j) * W + x + i] != s->ink[c])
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
    return check_done();
}
