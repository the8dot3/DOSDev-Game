/* t_stars.c - checks STARS.C: each star lands on the pixel perspective
 * gives it, and none lands outside the screen.
 *
 * Lesson: to test a function that draws many random things, first put
 * one thing where you know the answer, and check that one pixel. Then
 * let the random ones run for a long time on a screen with a border
 * round it, and check that the border is never touched.
 *
 * STARS.C is included here, not linked, so the test can place a star
 * itself in the file's static array.
 */
#include <string.h>
#include "check.h"
#include "../STARS.C"

#define W 320
#define H 200
#define G 8                                   /* the border's width */
#define PITCH (W + 2 * G)
#define GUARD 0xEE

static unsigned char guarded[PITCH * (H + 2 * G)];
static const Canvas screen_ = { guarded + G * PITCH + G, W, H, PITCH };

static void clear(void)
{
    int y;
    memset(guarded, GUARD, sizeof guarded);
    for (y = 0; y < H; y++)
        memset(screen_.pixels + y * PITCH, 0, W);
}

static int border_untouched(void)
{
    int x, y;
    for (y = 0; y < H + 2 * G; y++)
        for (x = 0; x < PITCH; x++)
            if ((x < G || x >= G + W || y < G || y >= G + H) && guarded[y * PITCH + x] != GUARD)
                return 0;
    return 1;
}

static int px(int x, int y) { return screen_.pixels[y * PITCH + x]; }

static int drawn(void)
{
    int x, y, n = 0;
    for (y = 0; y < H; y++)
        for (x = 0; x < W; x++)
            n += px(x, y) != 0;
    return n;
}

/* All the stars far off to the side, where none is drawn, but star 0
 * (pale blue: 0 % 3 is 0) at (x, y, z) in whole units. */
static void one_star(int x, int y, int z)
{
    int i;
    for (i = 0; i < STARS; i++) {
        stars[i].x = fix_from_int(2000);      /* 410 pixels across: off the screen */
        stars[i].y = 0;
        stars[i].z = FAR;
    }
    stars[0].x = fix_from_int(x);
    stars[0].y = fix_from_int(y);
    stars[0].z = fix_from_int(z);
}

int main(void)
{
    int ok, i, sx, sy;

    printf("Where a star is drawn (STARS.C)\n");
    one_star(100, 50, 200);
    clear();
    stars_draw(&screen_);
    /* 160 + 100 * 128 / 200 = 224 across; 100 - 50 * 128 / 200 = 68 down. */
    CHECK("a star at (100, 50, 200) is one pixel at (224, 68): 160 + x * 128 / z, 100 - y * 128 / z",
          drawn() == 1 && px(224, 68) == C_STARBLUE + depth_dim(fix_from_int(200)));
    one_star(-30, -20, 100);
    clear();
    stars_draw(&screen_);
    /* 160 - 38.4 is 121.6, cut towards zero to 38: 122; 100 + 25.6: 125. */
    CHECK("a star nearer than 128 units is 2 by 2, its top left where perspective puts it",
          drawn() == 4 && px(122, 125) == C_STARBLUE && px(123, 125) == C_STARBLUE
          && px(122, 126) == C_STARBLUE && px(123, 126) == C_STARBLUE);
    /* x * 128 / 64 = 2x: x = 79 is column 318, x = 79.5 is 319. */
    one_star(79, 0, 64);
    clear();
    stars_draw(&screen_);
    CHECK("a 2 by 2 star in the second-last column is drawn whole", drawn() == 4 && px(319, 100));
    stars[0].x = fix_from_int(79) + FIX_ONE / 2;
    clear();
    stars_draw(&screen_);
    CHECK("...one in the last column, which has no room for it, is not drawn (and nothing wraps)",
          drawn() == 0 && border_untouched());
    CHECK("...and star_place says so", !star_place(&stars[0], &sx, &sy) && sx == 319);

    printf("Many stars, for a long time\n");
    stars_start();
    for (ok = 1, i = 0; i < 3000; i++) {
        stars_step(fix_from_int(1 + i % 11));
        clear();
        stars_draw(&screen_);
        ok = ok && border_untouched();
    }
    CHECK("3000 steps at speeds of 1 to 11 units: no star drawn outside the screen", ok);
    CHECK("...and they are still there to see", drawn() > 100);
    return check_done();
}
