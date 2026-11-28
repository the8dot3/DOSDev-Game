/* SPRITES.H - the pictures, and the colours they are painted in.
 *
 * PALETTE.C makes the 256 colours, SPRITES.C draws the craft, the rocks
 * and the cell, FONT.C the digits and the title's letters. DRAW.C puts
 * them on the screen. Nothing here draws: these are numbers and text.
 */
#ifndef SPRITES_H
#define SPRITES_H

/* The 32 colours, in the order of PALETTE.C's table. Each is a name for
 * a palette index from 0 to 31. A ramp is a run of them from dark to
 * light: ROCK1 to ROCK6, HULL1 to HULLW, FIRE1 to FIRE5, and so on. */
enum {
    C_SPACE,                                        /* the sky behind it all */
    C_ROCK1, C_ROCK2, C_ROCK3, C_ROCK4, C_ROCK5, C_ROCK6,
    C_STAR, C_STARBLUE,                             /* C_STAR is white */
    C_HULL1, C_HULL2, C_HULL3, C_HULL4, C_HULLW,    /* the craft's metal */
    C_GLASS1, C_GLASS2, C_STRIPE,                   /* its canopy and paint */
    C_FIRE1, C_FIRE2, C_FIRE3, C_FIRE4, C_FIRE5,    /* its engines */
    C_CELL1, C_CELL2, C_CELL3, C_CELL4,             /* an energy cell */
    C_GOLD1, C_GOLD2, C_GOLD3,                      /* the title, and labels */
    C_TEXT2, C_TEXT3,                               /* the digits, under white */
    C_SHADOW,                                       /* black, under text */
    COLOURS                                         /* how many: 32 */
};

/* Each colour comes again 7 times, darker each time, towards C_SPACE:
 * see PALETTE.C. Shade 0 is the colour itself; shade n is at index
 * colour + n * COLOURS. So a thing is dimmed by adding to its index. */
#define SHADES 8

extern const unsigned char palette_rgb[COLOURS][3];
void palette_load(void);         /* hand all 256 colours to the layer */

/* A picture: w by h pixels, as h strings of w characters, row 0 at the
 * top. ink says what each character is: ink[c] is the palette index of
 * character c, or 0 for "see-through", as '.' always is. (C_SPACE is
 * index 0, and no picture needs to paint the sky, so 0 is free to mean
 * "nothing here".) The table has 128 places, one for each ASCII code. */
typedef struct {
    int w, h;
    const char *const *rows;
    const unsigned char *ink;
} Sprite;

/* SPRITES.C. Two pictures of the craft and of the cell, shown in turn:
 * the engines flicker and the cell pulses. The rocks are by size, in
 * WORLD.H's order: ROCK_SMALL, ROCK_MEDIUM, ROCK_LARGE. */
extern const Sprite craft_sprite[2];
extern const Sprite rock_sprite[3];
extern const Sprite cell_sprite[2];

/* FONT.C. The digits 0 to 9 and the letters of STARLANE, all the same
 * size, in white (font_white) or gold (font_gold): two inks for the same
 * pictures. font_glyph fills in *s with the picture of character c in
 * that ink, and returns 1; for a character it has no picture of, 0. */
#define GLYPH_W 8
#define GLYPH_H 10
extern const unsigned char font_white[128], font_gold[128];
int font_glyph(char c, const unsigned char *ink, Sprite *s);

#endif
