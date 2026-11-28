/* t_hud.c - checks the palette, the pictures' inks, the score digits and
 * the screens (PALETTE.C, SPRITES.C, FONT.C, HUD.C), on the test back
 * end (tests/GFXHOST.C).
 *
 * Lesson: to check that a screen "says" something, draw what it should
 * say yourself and look for exactly those pixels. The digits are found
 * by matching each 8 by 10 cell against the font's pictures; the words
 * by drawing them with gfx_text on a blank frame and looking for that
 * pattern, in one colour, on the real one.
 */
#include <limits.h>
#include <string.h>
#include "check.h"
#include "../GFX.H"
#include "../WORLD.H"
#include "../DRAW.H"

void gfxhost_keys(const char *script);
const unsigned char *gfxhost_palette(int i);

#define W 320
#define H 200
static unsigned char frame[W * H];
static unsigned char pad[W * H];
static const Canvas pad_ = { pad, W, H, W };

/* 1 if the glyphs of text, in ink, at scale, have their top left corner
 * at (x, y) in pixels p: every pixel the glyphs paint is there. */
static int glyphs_at(const unsigned char *p, const char *text, int x, int y,
                     int scale, const unsigned char *ink)
{
    Sprite g;
    int i, j;
    for (; *text; text++, x += GLYPH_W * scale) {
        if (!font_glyph(*text, ink, &g) || x + GLYPH_W * scale > W || y + GLYPH_H * scale > H)
            return 0;
        for (j = 0; j < GLYPH_H * scale; j++)
            for (i = 0; i < GLYPH_W * scale; i++) {
                int c = (unsigned char)g.rows[j / scale][i / scale];
                if (c != '.' && p[(y + j) * W + x + i] != ink[c])
                    return 0;
            }
    }
    return 1;
}

/* Is the number n, as text, in p anywhere at this scale and ink? The
 * place it was found is put in *x and *y. */
static int number_found(const unsigned char *p, long n, int scale,
                        const unsigned char *ink, int *x, int *y)
{
    char text[32];
    snprintf(text, sizeof text, "%ld", n);
    for (*y = 0; *y + GLYPH_H * scale <= H; ++*y)
        for (*x = 0; *x + GLYPH_W * scale <= W; ++*x)
            if (glyphs_at(p, text, *x, *y, scale, ink))
                return 1;
    return 0;
}

/* Is text, as gfx_text draws it, centred across the frame at some row,
 * all in one colour (not the shadow's)? The frame is in frame[]. */
static int words_found(const char *text)
{
    static unsigned char mask[8][W];
    int x = (W - 8 * (int)strlen(text)) / 2, y, i, j, colour, same;
    memset(gfx_pixels8, 0, W * 8);
    gfx_text(x, 0, text, 1);
    for (j = 0; j < 8; j++)
        memcpy(mask[j], gfx_pixels8 + j * W, W);
    for (y = 0; y + 8 <= H; y++) {
        colour = -1;
        same = 1;
        for (j = 0; j < 8 && same; j++)
            for (i = 0; i < W && same; i++)
                if (mask[j][i]) {
                    if (colour < 0)
                        colour = frame[(y + j) * W + i];
                    same = frame[(y + j) * W + i] == colour;
                }
        if (same && colour > 0 && colour != C_SHADOW)
            return 1;
    }
    return 0;
}

static void keep(void) { memcpy(frame, gfx_pixels8, sizeof frame); }

/* Every character of s is '.' or has an ink from 1 to COLOURS - 1. */
static int rows_whole(const Sprite *s)
{
    int j;
    for (j = 0; j < s->h; j++)
        if ((int)strlen(s->rows[j]) != s->w)
            return 0;
    return 1;
}

static int inks_defined(const Sprite *s)
{
    int i, j;
    if (s->ink['.'] != 0)
        return 0;
    for (j = 0; j < s->h; j++) {
        for (i = 0; i < s->w && s->rows[j][i]; i++) {
            int c = (unsigned char)s->rows[j][i];
            if (c >= 128 || (c != '.' && (s->ink[c] < 1 || s->ink[c] >= COLOURS)))
                return 0;
        }
    }
    return 1;
}

int main(void)
{
    static const char glyphs[] = "0123456789STARLNE";
    static const long numbers[] = { 0, 7, 1234567, LONG_MAX };
    const unsigned char *pal;
    Sprite g;
    int ok, i, c, k, x, y;

    printf("The palette and the inks (PALETTE.C, SPRITES.C, FONT.C)\n");
    {
        const Sprite *all[7] = { &craft_sprite[0], &craft_sprite[1], &cell_sprite[0], &cell_sprite[1],
                                 &rock_sprite[0], &rock_sprite[1], &rock_sprite[2] };
        int whole = 1;
        for (ok = 1, i = 0; i < 7; i++) {
            ok = ok && inks_defined(all[i]);
            whole = whole && rows_whole(all[i]);
        }
        for (i = 0; glyphs[i]; i++) {
            ok = ok && font_glyph(glyphs[i], font_white, &g) && inks_defined(&g)
                    && font_glyph(glyphs[i], font_gold, &g) && inks_defined(&g);
            whole = whole && rows_whole(&g) && g.w == GLYPH_W && g.h == GLYPH_H;
        }
        CHECK("every character of every picture is '.' or a colour from 1 to 31", ok);
        CHECK("...and the rows are as long as the picture is wide", whole);
    }
    for (ok = 1, c = 0; c < COLOURS; c++)
        ok = ok && (c == C_SHADOW || palette_rgb[c][0] + palette_rgb[c][1] + palette_rgb[c][2] > 0);
    CHECK("every colour in the table is given (only the shadow is black)", ok);
    CHECK("font_glyph has no picture of a character the screens do not draw",
          !font_glyph('Q', font_white, &g) && !font_glyph(' ', font_white, &g));

    if (!gfx_open(W, H, 8)) {
        CHECK("the test back end opens", 0);
        return check_done();
    }
    draw_start();
    gfx_show();
    pal = gfxhost_palette(0);
    for (ok = 1, c = 0; c < COLOURS; c++)
        for (k = 0; k < 3; k++) {
            int prev = palette_rgb[c][k], sky = palette_rgb[C_SPACE][k];
            ok = ok && pal[c * 3 + k] == prev;
            for (i = 1; i < SHADES; i++) {
                int v = pal[(c + i * COLOURS) * 3 + k];
                /* each shade is a step nearer the sky's colour */
                ok = ok && (sky >= prev ? v >= prev && v <= sky : v <= prev && v >= sky);
                prev = v;
            }
        }
    CHECK("all 256 entries: the 32 colours, then 7 shades each, nearer the sky each time", ok);

    printf("The score digits (HUD.C)\n");
    for (i = 0; i < 4; i++) {
        char what[80];
        memset(pad, 0, sizeof pad);
        k = number_draw(&pad_, 4, 30, numbers[i], 1, font_white);
        snprintf(what, sizeof what, "%ld is drawn as its digits, and is as wide as they are", numbers[i]);
        snprintf((char *)frame, 32, "%ld", numbers[i]);
        CHECK(what, glyphs_at(pad, (char *)frame, 4, 30, 1, font_white)
                    && k == (int)strlen((char *)frame) * GLYPH_W
                    && k == number_width(numbers[i], 1));
    }
    memset(pad, 0, sizeof pad);
    k = number_draw(&pad_, 10, 100, 1234567, 2, font_gold);
    CHECK("1234567 twice the size, in gold",
          glyphs_at(pad, "1234567", 10, 100, 2, font_gold) && k == 7 * GLYPH_W * 2);
    memset(pad, 0, sizeof pad);
    number_draw(&pad_, 300, 100, 1234567, 1, font_white);
    CHECK("a number running off the right edge is cut, not wrapped",
          glyphs_at(pad, "12", 300, 100, 1, font_white) && pad[101 * W + 2] == 0);

    printf("The screens (HUD.C)\n");
    draw_title(1666);
    keep();
    CHECK("the title: STARLANE, in gold, 4 times the font's size",
          glyphs_at(frame, "STARLANE", (W - 8 * GLYPH_W * 4) / 2, 36, 4, font_gold));
    CHECK("...\"Enter to fly, Esc to leave\"", words_found("Enter to fly, Esc to leave"));
    CHECK("...and the best score, in gold", number_found(frame, 1666, 1, font_gold, &x, &y));

    world_start(1);
    draw_playing(1234, 5678, 0);
    keep();
    CHECK("playing: the score at the top left",
          number_found(frame, 1234, 1, font_white, &x, &y) && x < 20 && y < 30);
    CHECK("...below the frame-time readout's 10 rows", y >= 10);
    CHECK("...the best at the top right, in gold",
          number_found(frame, 5678, 1, font_gold, &x, &y) && x > 250 && y >= 10 && y < 30);
    CHECK("...no PAUSED", !words_found("PAUSED"));
    draw_playing(1234, 5678, 1);
    keep();
    CHECK("paused: PAUSED, and the key to go on",
          words_found("PAUSED") && words_found("P to go on"));

    draw_over(4321, 9999, 0);
    keep();
    CHECK("game over: GAME OVER, and the score twice the size",
          words_found("GAME OVER") && number_found(frame, 4321, 2, font_white, &x, &y));
    CHECK("...the way back", words_found("Enter or Esc: the title"));
    CHECK("...and no NEW BEST when it is not one", !words_found("NEW BEST"));
    draw_over(9999, 9999, 1);
    keep();
    CHECK("NEW BEST when it is one", words_found("NEW BEST"));
    draw_note("Sound off");
    keep();
    CHECK("a note over the screen: \"Sound off\", centred", words_found("Sound off"));

    /* The note must cover nothing that matters: the craft, even at the
     * bottom of the lane, and the speed bar. The playing screen is drawn
     * with the craft held down to the lane's edge, then again with the
     * note on it; every pixel the note changed must be below the craft's
     * lowest row and above the bar. */
    {
        static unsigned char without[W * H];
        Input down = { 0, 0, 0, 1 };
        Box cb;
        int lowest, changed = 0, outside = 0;
        world_start(1);
        for (i = 0; i < 40; i++)
            world_step(&down);
        project(world_craft()->x, world_craft()->y, CRAFT_Z, fix_from_int(CRAFT_W),
                fix_from_int(CRAFT_H), &cb);
        lowest = cb.y + cb.h - 1;
        draw_playing(0, 0, 0);
        memcpy(without, gfx_pixels8, sizeof without);
        draw_note("Sound off");
        for (i = 0; i < W * H; i++)
            if (gfx_pixels8[i] != without[i]) {
                changed++;
                outside += i / W <= lowest || i / W >= BAR_Y;
            }
        CHECK("the note goes below the craft at its lowest (row 187) and above the speed bar",
              world_craft()->y == -fix_from_int(LANE_Y) && lowest == 187 && changed > 20 && outside == 0);
    }

    gfx_close();
    return check_done();
}
