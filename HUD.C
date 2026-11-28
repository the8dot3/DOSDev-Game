/* HUD.C - the scene in the painter's order, the score, and the screens.
 *
 * Lesson 1: the painter's order. A painter does the sky first, then the
 * far hills, then the near trees, each over what is behind it. Drawing
 * far things first and near things last does the same: whatever is
 * nearer is drawn later, so it covers what is behind it, and nothing
 * has to work out what is hidden. world_farthest(0) is the farthest
 * object and the rest come nearer in turn (WORLD.C keeps them in that
 * order as they are made, because all move at the same speed), so one
 * pass from 0 up is the painter's order, with no sorting.
 *
 * The craft is one more thing in that order, at its depth, CRAFT_Z. It
 * is drawn when the pass reaches the first object nearer than it: a
 * rock that has flown past the craft without hitting it is nearer to
 * you, and is drawn over it. Then the score, last of all, over
 * everything.
 *
 * Lesson 2: a heads-up display (HUD) is drawn in screen pixels, not in
 * the world: the score stays put while the world moves behind it.
 *
 * The layer's frame-time readout (F) is drawn by gfx_show over the top
 * 10 rows, on the left, after we have drawn the frame. So the score and
 * the best are drawn from row 12 down, where the readout never reaches.
 */
#define SDL_MAIN_NOIMPL
#include <stdio.h>
#include <string.h>
#include "GFX.H"
#include "WORLD.H"
#include "DRAW.H"

#define HUD_Y    12     /* the top of the score: below the readout */
#define FLICKER  3      /* world steps each picture of the flame lasts */
#define PULSE    20     /* ...and each picture of a cell */

/* The pictures' clock: world steps drawn so far. It only moves when the
 * world does (draw_step), so a paused game is a still picture. */
static long beats;
static int flash;              /* 1 during the crash: the craft flashes */

void draw_start(void)
{
    palette_load();
    stars_start();
}

void draw_step(Fixed speed)
{
    stars_step(speed);
    beats++;
}

/* The objects and the craft, far to near (lesson 1). Each object's
 * picture is chosen by its kind and drawn in its box, dimmed by its
 * depth; the craft is always at CRAFT_Z, so it is always drawn 1:1. */
static void craft_draw(const Canvas *c, long beat)
{
    const Craft *cr = world_craft();
    Box b;
    if (flash && beat / 4 % 2)
        return;                /* hidden, half of the time */
    if (project(cr->x, cr->y, CRAFT_Z, fix_from_int(CRAFT_W), fix_from_int(CRAFT_H), &b))
        sprite_draw(c, &craft_sprite[beat / FLICKER % 2], b, depth_dim(CRAFT_Z));
}

void scene_draw(const Canvas *c, long beat)
{
    int i, n = world_count(), craft_done = 0;
    Box b;
    for (i = 0; i < n; i++) {
        const Object *o = world_farthest(i);
        if (!craft_done && o->z < CRAFT_Z) {
            craft_draw(c, beat);
            craft_done = 1;
        }
        if (project(o->x, o->y, o->z, o->size, o->size, &b))
            sprite_draw(c, o->kind == CELL ? &cell_sprite[beat / PULSE % 2] : &rock_sprite[o->kind],
                        b, depth_dim(o->z));
    }
    if (!craft_done)
        craft_draw(c, beat);
}

/* n in the font's digits, top left at (x, y), each glyph scale times
 * its size. A long has at most 19 digits (20 places with the 0 that
 * ends a string). Below 0 is drawn as 0: a score is never negative. */
int number_draw(const Canvas *c, int x, int y, long n, int scale, const unsigned char *ink)
{
    char digits[24];
    Sprite g;
    Box b;
    int i;
    snprintf(digits, sizeof digits, "%ld", n < 0 ? 0L : n);
    b.y = y;
    b.w = GLYPH_W * scale;
    b.h = GLYPH_H * scale;
    for (i = 0; digits[i]; i++) {
        font_glyph(digits[i], ink, &g);
        b.x = x + i * b.w;
        sprite_draw(c, &g, b, 0);
    }
    return i * b.w;
}

int number_width(long n, int scale)
{
    char digits[24];
    snprintf(digits, sizeof digits, "%ld", n < 0 ? 0L : n);
    return (int)strlen(digits) * GLYPH_W * scale;
}

/* Words in the layer's font, centred across the screen, with a black
 * shadow one pixel down and right so they read on top of stars. */
static void words(int y, const char *text, int colour)
{
    int x = (gfx_width - 8 * (int)strlen(text)) / 2;
    gfx_text(x + 1, y + 1, text, C_SHADOW);
    gfx_text(x, y, text, colour);
}

/* The best score with its label: "BEST" in gold with a shadow, then the
 * number, left edge at x. The label is LABEL_W wide with its space, and
 * sits a row lower than the digits' top, as the digits' first row is
 * their lightest. */
#define LABEL_W 40
static void best_draw(const Canvas *c, int x, int y, long best)
{
    gfx_text(x + 1, y + 2, "BEST", C_SHADOW);
    gfx_text(x, y + 1, "BEST", C_GOLD3);
    number_draw(c, x + LABEL_W, y, best, 1, font_gold);
}

/* ...centred, at row y. */
static void best_line(const Canvas *c, int y, long best)
{
    best_draw(c, (gfx_width - LABEL_W - number_width(best, 1)) / 2, y, best);
}

/* A clear sky: one memset for all 64000 pixels, then the stars. */
static Canvas sky_draw(void)
{
    Canvas c = screen_canvas();
    memset(c.pixels, C_SPACE, (size_t)c.pitch * c.height);
    stars_draw(&c);
    return c;
}

void draw_title(long best)
{
    static const char name[] = "STARLANE";
    Canvas c = sky_draw();
    Sprite g;
    Box b = { 0, 36, GLYPH_W * 4, GLYPH_H * 4 };
    int i;
    for (i = 0; name[i]; i++) {
        font_glyph(name[i], font_gold, &g);
        b.x = (gfx_width - 8 * b.w) / 2 + i * b.w;
        sprite_draw(&c, &g, b, 0);
    }
    b.x = (gfx_width - craft_sprite[0].w) / 2;      /* the craft, 1:1, its flame */
    b.y = 92;                                       /* flickering */
    b.w = craft_sprite[0].w;
    b.h = craft_sprite[0].h;
    sprite_draw(&c, &craft_sprite[beats / FLICKER % 2], b, 0);
    best_line(&c, 122, best);
    words(156, "Enter to fly, Esc to leave", C_TEXT2);
}

/* The speed: a bar of 8 short pieces along the bottom, one for each
 * level, lit up to the level the lane is at. 3 rows of memset each. */
static void level_bar(const Canvas *c, int level)
{
    int i, y, x0 = (c->width - (WORLD_LEVELS * 14 - 2)) / 2;
    for (i = 0; i < WORLD_LEVELS; i++) {
        int ink = i < level ? C_GOLD2 : i == level ? C_GOLD3 : C_ROCK2;
        for (y = BAR_Y; y < BAR_Y + 3; y++)
            memset(c->pixels + y * c->pitch + x0 + i * 14, ink, 12);
    }
}

void draw_playing(long score, long best, int paused)
{
    Canvas c = sky_draw();
    scene_draw(&c, beats);
    number_draw(&c, 6, HUD_Y, score, 1, font_white);
    best_draw(&c, gfx_width - 6 - LABEL_W - number_width(best, 1), HUD_Y, best);
    level_bar(&c, world_level());
    if (paused) {
        words(88, "PAUSED", C_GOLD3);
        words(104, "P to go on", C_TEXT2);
    }
}

/* The moment after a hit: the scene as it was, still (the world does
 * not move after a hit, and MAIN.C stops the stars), with the craft
 * shown and hidden in turn, 4 beats each: a flash. */
void draw_crash(long score, long best)
{
    flash = 1;
    draw_playing(score, best, 0);
    flash = 0;
}

/* new_best: 1 when the run beat the best (MAIN.C keeps the best). */
void draw_over(long score, long best, int new_best)
{
    Canvas c = sky_draw();
    int w = number_width(score, 2);
    words(52, "GAME OVER", C_GOLD3);
    number_draw(&c, (gfx_width - w) / 2, 68, score, 2, font_white);
    if (new_best)
        words(100, "NEW BEST", C_CELL3);
    best_line(&c, 116, best);
    words(156, "Enter or Esc: the title", C_TEXT2);
}

/* A short note over any screen, such as "Sound off", at row NOTE_Y
 * (188). It must hide nothing that matters. The craft's lowest place is
 * 40 units below the middle, drawn at rows 172 to 187, so the note's 8
 * rows and their shadow (188 to 196) are below it, and the speed bar is
 * below them, at rows 197 to 199. Only the bottom of a rock passing low
 * can be under it, for that second. */
void draw_note(const char *text)
{
    words(NOTE_Y, text, C_TEXT2);
}
