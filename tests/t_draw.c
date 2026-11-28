/* t_draw.c - checks DRAW.C: a sprite at 1:1, perspective, clipping, and
 * the painter's order of HUD.C's scene.
 *
 * Lesson: drawing is tested by drawing into memory and reading the
 * pixels back. A canvas is only a pointer, a size and a pitch, so a test
 * can draw into a window inside a bigger buffer and check that the
 * border round it is untouched: that is how "nothing is written outside
 * the screen" becomes something a program can check.
 *
 * WORLD.C is included (by way of world.h), so a test can put objects
 * where it wants them, as t_world.c does.
 */
#include <stdlib.h>
#include "world.h"
#include "../DRAW.H"

#define W 320
#define H 200
#define G 40                                  /* the border's width */
#define GUARD 0xEE                            /* what the border is filled with */
#define BACK 0x77                             /* a background no ink uses */
#define BIG_W (3 * W)                         /* the reference: the screen in the */
#define BIG_H (3 * H)                         /* middle of a picture 3 times as big */

static unsigned char guarded[(W + 2 * G) * (H + 2 * G)];
static unsigned char big[BIG_W * BIG_H];
static const Canvas screen_ = { guarded + G * (W + 2 * G) + G, W, H, W + 2 * G };
static const Canvas big_ = { big, BIG_W, BIG_H, BIG_W };

/* A sprite with no see-through pixel, to measure sizes by. */
static const char *const solid_rows[4] = { "####", "####", "####", "####" };
static const unsigned char solid_ink[128] = { ['#'] = C_STAR };
static const Sprite solid = { 4, 4, solid_rows, solid_ink };

/* The border full of GUARD and the screen full of fill. */
static void clear(int fill)
{
    int y;
    memset(guarded, GUARD, sizeof guarded);
    for (y = 0; y < H; y++)
        memset(screen_.pixels + y * screen_.pitch, fill, W);
}

static int border_untouched(void)
{
    int x, y;
    for (y = 0; y < H + 2 * G; y++)
        for (x = 0; x < W + 2 * G; x++)
            if ((x < G || x >= G + W || y < G || y >= G + H)
                && guarded[y * (W + 2 * G) + x] != GUARD)
                return 0;
    return 1;
}

static int px(int x, int y) { return screen_.pixels[y * screen_.pitch + x]; }

/* How many screen pixels are not fill. */
static int drawn(int fill)
{
    int x, y, n = 0;
    for (y = 0; y < H; y++)
        for (x = 0; x < W; x++)
            n += px(x, y) != fill;
    return n;
}

/* The smallest box round the pixels that are not fill; 0 if none. */
static int extent(int fill, Box *b)
{
    int x, y, x0 = W, y0 = H, x1 = -1, y1 = -1;
    for (y = 0; y < H; y++)
        for (x = 0; x < W; x++)
            if (px(x, y) != fill) {
                if (x < x0) x0 = x;
                if (x > x1) x1 = x;
                if (y < y0) y0 = y;
                if (y > y1) y1 = y;
            }
    b->x = x0; b->y = y0; b->w = x1 - x0 + 1; b->h = y1 - y0 + 1;
    return x1 >= 0;
}

/* Sprite s at 1:1 matches its text: every character, and '.' left alone. */
static int matches_text(const Sprite *s, int x, int y, int dim)
{
    int i, j;
    for (j = 0; j < s->h; j++)
        for (i = 0; i < s->w; i++) {
            int c = (unsigned char)s->rows[j][i];
            int want = c == '.' ? BACK : s->ink[c] + dim;
            if (px(x + i, y + j) != want)
                return 0;
        }
    return 1;
}

/* Draw s in box b clipped, and again unclipped in the big picture with
 * the screen at its middle; 1 if the border is untouched and the screen
 * shows exactly the middle of the big picture. */
static int clips_exactly(const Sprite *s, Box b)
{
    Box moved = b;
    int y;
    clear(0);
    memset(big, 0, sizeof big);
    sprite_draw(&screen_, s, b, 0);
    moved.x += W;
    moved.y += H;
    sprite_draw(&big_, s, moved, 0);
    for (y = 0; y < H; y++)
        if (memcmp(screen_.pixels + y * screen_.pitch, big + (y + H) * BIG_W + W, W))
            return 0;
    return border_untouched();
}

static int near1(int a, int b) { return a - b <= 1 && b - a <= 1; }

int main(void)
{
    Box b, e, e2;
    Sprite glyph;
    int ok, mid, i, k, z, sx, sy;
    long before;

    printf("A sprite at 1:1 (DRAW.C)\n");
    {
        const Sprite *all[] = { &craft_sprite[0], &craft_sprite[1], &rock_sprite[0],
                                &rock_sprite[1], &rock_sprite[2], &cell_sprite[0], &cell_sprite[1] };
        for (ok = 1, i = 0; i < 7; i++) {
            Box at = { 30, 20, all[i]->w, all[i]->h };
            clear(BACK);
            sprite_draw(&screen_, all[i], at, 0);
            ok = ok && matches_text(all[i], 30, 20, 0) && border_untouched();
        }
        CHECK("craft, rocks and cell at 1:1 match their text, '.' leaves the background", ok);
        font_glyph('7', font_gold, &glyph);
        b.x = 5; b.y = 6; b.w = GLYPH_W; b.h = GLYPH_H;
        clear(BACK);
        sprite_draw(&screen_, &glyph, b, 0);
        CHECK("...and a glyph, in gold", matches_text(&glyph, 5, 6, 0));
        b.x = 30; b.y = 20; b.w = rock_sprite[2].w; b.h = rock_sprite[2].h;
        clear(BACK);
        sprite_draw(&screen_, &rock_sprite[2], b, 3 * COLOURS);
        CHECK("dimmed 3 levels, each pixel is its ink plus 3 * COLOURS",
              matches_text(&rock_sprite[2], 30, 20, 3 * COLOURS));
        for (k = 0, i = 0; i < 48 * 48; i++)
            k += rock_sprite[2].rows[i / 48][i % 48] != '.';
        CHECK("...and nothing else is touched: as many pixels drawn as the picture has characters not '.'",
              drawn(BACK) == k && border_untouched());
    }

    printf("Perspective (DRAW.C)\n");
    CHECK("an object at the craft's depth, 16 by 8 units, is 32 by 16 pixels: 1:1",
          project(0, 0, CRAFT_Z, fix_from_int(CRAFT_W), fix_from_int(CRAFT_H), &b)
          && b.w == craft_sprite[0].w && b.h == craft_sprite[0].h);
    for (ok = 1, mid = 1, z = 40; z <= 400; z += 9) {
        Fixed x = fix_from_int(13), y = fix_from_int(-7), s = fix_from_int(16);
        clear(0);
        project(x, y, fix_from_int(z), s, s, &b);
        sprite_draw(&screen_, &solid, b, 0);
        extent(0, &e);
        clear(0);
        project(x, y, fix_from_int(2 * z), s, s, &b);
        sprite_draw(&screen_, &solid, b, 0);
        extent(0, &e2);
        ok = ok && near1(e2.w, e.w / 2) && near1(e2.h, e.h / 2);
        /* The middle of what was drawn is x + w / 2; doubled, to keep
         * the halves: 2x + w, against twice where the middle should be. */
        sx = CENTRE_X + 13 * FOCAL / z;
        sy = CENTRE_Y + 7 * FOCAL / z;
        mid = mid && near1(2 * e.x + e.w, 2 * sx) && near1(2 * e.y + e.h, 2 * sy);
        sx = CENTRE_X + 13 * FOCAL / (2 * z);
        sy = CENTRE_Y + 7 * FOCAL / (2 * z);
        mid = mid && near1(2 * e2.x + e2.w, 2 * sx) && near1(2 * e2.y + e2.h, 2 * sy);
    }
    CHECK("depth doubled: width and height halve (within a pixel), at 41 depths", ok);
    CHECK("...and the middle is at cx + x * F / z, cy - y * F / z, at both depths", mid);
    for (ok = 1, z = 1; z <= 2000; z++)
        ok = ok && depth_dim(fix_from_int(z)) >= depth_dim(fix_from_int(z - 1));
    CHECK("dimming: none at the craft, all 7 levels at FAR_Z, never less when farther",
          depth_dim(CRAFT_Z) == 0 && depth_dim(FAR_Z) == 7 * COLOURS && ok
          && depth_dim(fix_from_int(5000)) == 7 * COLOURS);
    CHECK("a large rock at the nearest depth (16) is 192 pixels",
          project(0, 0, NEAR_Z, fix_from_int(LARGE_W), fix_from_int(LARGE_W), &b) && b.w == 192);

    printf("Clipping (DRAW.C)\n");
    {
        static const Box cut[] = {
            { -20, 50, 48, 48 }, { 300, 50, 48, 48 }, { 100, -30, 48, 48 }, { 100, 170, 48, 48 },
            { -30, -30, 48, 48 }, { 290, 180, 48, 48 }, { -100, -100, 520, 400 },
            { -47, 10, 48, 48 }, { 319, 10, 48, 48 }, { 10, -47, 48, 48 }, { 10, 199, 48, 48 },
        };
        for (ok = 1, i = 0; i < (int)(sizeof cut / sizeof cut[0]); i++)
            ok = ok && clips_exactly(&rock_sprite[2], cut[i]);
        CHECK("partly off each edge and corner: the border untouched, the screen exactly "
              "the on-screen part of the unclipped drawing (11 boxes)", ok);
        for (ok = 1, i = 0; i < 4; i++) {
            Fixed x = fix_from_int(i == 0 ? -LANE_X : i == 1 ? LANE_X : 0);
            Fixed y = fix_from_int(i == 2 ? -LANE_Y : i == 3 ? LANE_Y : 0);
            for (z = 16; z <= 64; z += 4) {
                project(x, y, fix_from_int(z), fix_from_int(LARGE_W), fix_from_int(LARGE_W), &b);
                ok = ok && clips_exactly(&rock_sprite[2], b);
            }
        }
        CHECK("...and large rocks at the lane's four edges, from depth 64 to 16", ok);
    }
    {
        static const Box away[] = { { -48, 10, 48, 48 }, { 320, 10, 48, 48 },
                                    { 10, -48, 48, 48 }, { 10, 200, 48, 48 },
                                    { 5000, 5000, 48, 48 }, { -9000, 10, 8000, 48 } };
        for (ok = 1, i = 0; i < 6; i++) {
            clear(0);
            sprite_draw(&screen_, &rock_sprite[1], away[i], 0);
            ok = ok && drawn(0) == 0 && border_untouched();
        }
        CHECK("wholly off the screen on each side: nothing drawn", ok);
    }
    clear(0);
    b.x = 50; b.y = 50; b.w = 0; b.h = 30;
    sprite_draw(&screen_, &rock_sprite[1], b, 0);
    b.w = 30; b.h = 0;
    sprite_draw(&screen_, &rock_sprite[1], b, 0);
    b.w = -5; b.h = -5;
    sprite_draw(&screen_, &rock_sprite[1], b, 0);
    CHECK("zero or less wide or high: nothing drawn", drawn(0) == 0 && border_untouched());
    CHECK("zero size in the world projects to nothing",
          !project(0, 0, CRAFT_Z, 0, 0, &b) && !project(0, 0, FAR_Z * 2, FIX_ONE, FIX_ONE, &b));
    CHECK("behind the viewer, or at z = 0, or nearer than 1 unit: nothing",
          !project(0, 0, 0, FIX_ONE * 8, FIX_ONE * 8, &b)
          && !project(0, 0, -CRAFT_Z, FIX_ONE * 8, FIX_ONE * 8, &b)
          && !project(0, 0, 1, FIX_ONE * 8, FIX_ONE * 8, &b));
    CHECK("1 unit away a large rock is 3072 pixels wide, and draws safely",
          project(fix_from_int(3), 0, MIN_Z, fix_from_int(LARGE_W), fix_from_int(LARGE_W), &b)
          && b.w == 3072 && clips_exactly(&rock_sprite[2], b));
    b.x = 100; b.y = 100; b.w = 1; b.h = 1;
    clear(0);
    sprite_draw(&screen_, &rock_sprite[2], b, 0);
    CHECK("a 48-pixel rock drawn 1 pixel big is its middle pixel",
          drawn(0) == 1 && px(100, 100) == rock_sprite[2].ink[(unsigned char)rock_sprite[2].rows[24][24]]);
    before = draw_pixels;
    b.x = -10; b.y = -10; b.w = 30; b.h = 30;
    sprite_draw(&screen_, &rock_sprite[1], b, 0);
    CHECK("draw_pixels counts the pixels the loop went over (20 by 20 of a 30 by 30 cut)",
          draw_pixels - before == 400);

    printf("The painter's order (HUD.C)\n");
    /* A far rock and a near one in front of it, then the near one alone:
     * wherever the near one has a pixel, the scene shows that pixel. */
    empty();
    put(ROCK_LARGE, 4, 20, fix_from_int(100));   /* nearest first, as WORLD.C keeps them */
    put(ROCK_LARGE, 0, 20, fix_from_int(160));
    craft.x = fix_from_int(40);                  /* out of the way */
    clear(0);
    scene_draw(&screen_, 0);
    memcpy(big, screen_.pixels - G * screen_.pitch - G, sizeof guarded);
    clear(0);
    project(fix_from_int(4), fix_from_int(20), fix_from_int(100), fix_from_int(LARGE_W),
            fix_from_int(LARGE_W), &b);
    sprite_draw(&screen_, &rock_sprite[ROCK_LARGE], b, depth_dim(fix_from_int(100)));
    {
        const unsigned char *scene = big + G * screen_.pitch + G;
        int x, y, covered = 1, seen_far = 0;
        for (y = 0; y < H; y++)
            for (x = 0; x < W; x++) {
                int near = px(x, y), s = scene[y * screen_.pitch + x];
                if (near != 0 && s != near)
                    covered = 0;
                if (near == 0 && s != 0)
                    seen_far = 1;
            }
        CHECK("a nearer rock drawn after a farther one covers it where they overlap", covered);
        CHECK("...and the farther one shows where it does not", seen_far);
    }
    /* The craft is one more thing at its depth: a rock behind it is
     * covered by it, and a rock that has flown past it covers it. */
    empty();
    put(ROCK_LARGE, 0, START_Y, fix_from_int(40));    /* past the craft */
    put(ROCK_LARGE, 0, START_Y, fix_from_int(90));    /* behind it */
    clear(0);
    scene_draw(&screen_, 0);
    memcpy(big, screen_.pixels - G * screen_.pitch - G, sizeof guarded);
    clear(0);
    project(0, fix_from_int(START_Y), fix_from_int(40), fix_from_int(LARGE_W),
            fix_from_int(LARGE_W), &b);
    sprite_draw(&screen_, &rock_sprite[ROCK_LARGE], b, depth_dim(fix_from_int(40)));
    project(0, fix_from_int(START_Y), CRAFT_Z, fix_from_int(CRAFT_W), fix_from_int(CRAFT_H), &e);
    {
        const unsigned char *scene = big + G * screen_.pitch + G;
        int x, y, covered = 1, over_craft = 0;
        for (y = 0; y < H; y++)
            for (x = 0; x < W; x++)
                if (px(x, y) != 0) {
                    covered = covered && scene[y * screen_.pitch + x] == px(x, y);
                    over_craft += x >= e.x && x < e.x + e.w && y >= e.y && y < e.y + e.h;
                }
        CHECK("a rock nearer than the craft is drawn over it, where they overlap",
              covered && over_craft > 100);
    }
    empty();
    put(ROCK_LARGE, 0, START_Y, fix_from_int(90));
    clear(0);
    scene_draw(&screen_, 0);
    project(0, fix_from_int(START_Y), CRAFT_Z, fix_from_int(CRAFT_W), fix_from_int(CRAFT_H), &b);
    for (ok = 1, i = 0; i < craft_sprite[0].w; i++) {
        int c = (unsigned char)craft_sprite[0].rows[8][i];
        if (c != '.')
            ok = ok && px(b.x + i, b.y + 8) == craft_sprite[0].ink[c];
    }
    CHECK("a rock farther than the craft is covered by it (row 8 of the craft)", ok);
    /* The flame: some beat in the first 10 draws the other picture. */
    empty();
    clear(0);
    scene_draw(&screen_, 0);
    memcpy(big, screen_.pixels - G * screen_.pitch - G, sizeof guarded);
    for (ok = 0, i = 1; i < 10; i++) {
        clear(0);
        scene_draw(&screen_, i);
        ok = ok || memcmp(big, screen_.pixels - G * screen_.pitch - G, sizeof guarded) != 0;
    }
    CHECK("the engines flicker: the craft's two pictures take turns as the beat goes on", ok);
    CHECK("the border is untouched by whole scenes", border_untouched());

    return check_done();
}
