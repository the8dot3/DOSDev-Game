/* FONT.C - the digits and the title's letters: a font is more sprites.
 *
 * Lesson: a font is a set of small pictures, one for each character,
 * all the same size, drawn one after another. These are 8 by 10, in
 * the same text form as SPRITES.C, all in one array: glyph n is rows
 * n * 10 to n * 10 + 9. Asking for a character is finding where it is
 * in the string "0123456789STARLNE" (strchr) and pointing into the
 * array there. No copy of the picture is made.
 *
 * Why only these? The score is read at a glance in the middle of a run,
 * so it gets large, heavy digits; the name on the title is the one thing
 * drawn large. Every other word (the keys, PAUSED, GAME OVER) is drawn
 * with the layer's gfx_text: read once, at leisure, it only needs to be
 * clear, and the layer's 8 by 8 font already is. Fewer pictures here
 * means less to draw by hand and less to read.
 *
 * The strokes are 2 pixels thick. The top three rows are @ (the lightest
 * shade), the middle three #, the bottom three = (the darkest), which
 * reads as light falling from above. Each glyph has a shadow (,) one
 * pixel down and right of it: in black, it keeps the digits readable on
 * top of stars and rocks. The same pictures come in two inks, white and
 * gold, so the best score can look different from the score.
 */
#include <string.h>
#include "SPRITES.H"

const unsigned char font_white[128] = {
    ['@'] = C_STAR, ['#'] = C_TEXT2, ['='] = C_TEXT3, [','] = C_SHADOW,
};
const unsigned char font_gold[128] = {
    ['@'] = C_GOLD3, ['#'] = C_GOLD2, ['='] = C_GOLD1, [','] = C_SHADOW,
};

static const char chars[] = "0123456789STARLNE";   /* the glyphs, in order */

static const char *const sheet[17 * GLYPH_H] = {
    ".@@@@@..",   /* 0 */
    "@@,,,@@.",
    "@@,.@@@,",
    "##,#.##,",
    "###.,##,",
    "##,,.##,",
    "==,..==,",
    "==,..==,",
    ".=====,,",
    "..,,,,,.",
    "...@@...",   /* 1 */
    "..@@@,..",
    ".@@@@,..",
    "..,##,..",
    "...##,..",
    "...##,..",
    "...==,..",
    "...==,..",
    ".======.",
    "..,,,,,,",
    ".@@@@@..",   /* 2 */
    "@@,,,@@.",
    ".,,..@@,",
    "....##,,",
    "..###,,.",
    ".##,,,..",
    "==,,....",
    "==,.....",
    "=======.",
    ".,,,,,,,",
    ".@@@@@..",   /* 3 */
    "@@,,,@@.",
    ".,,..@@,",
    ".....##,",
    "..####,,",
    "...,,##.",
    ".....==,",
    "==...==,",
    ".=====,,",
    "..,,,,,.",
    "....@@..",   /* 4 */
    "...@@@,.",
    "..@@@@,.",
    ".##,##,.",
    "##,,##,.",
    "#######.",
    ".,,,==,,",
    "....==,.",
    "....==,.",
    ".....,,.",
    "@@@@@@@.",   /* 5 */
    "@@,,,,,,",
    "@@,.....",
    "######..",
    ".,,,,##.",
    ".....##,",
    ".....==,",
    "==...==,",
    ".=====,,",
    "..,,,,,.",
    "..@@@@..",   /* 6 */
    ".@@,,,,.",
    "@@,,....",
    "######..",
    "##,,,##.",
    "##,..##,",
    "==,..==,",
    "==,..==,",
    ".=====,,",
    "..,,,,,.",
    "@@@@@@@.",   /* 7 */
    ".,,,,@@,",
    "....@@,,",
    "....##,.",
    "...##,,.",
    "...##,..",
    "..==,,..",
    "..==,...",
    "..==,...",
    "...,,...",
    ".@@@@@..",   /* 8 */
    "@@,,,@@.",
    "@@,..@@,",
    "##,..##,",
    ".#####,,",
    "##,,,##.",
    "==,..==,",
    "==,..==,",
    ".=====,,",
    "..,,,,,.",
    ".@@@@@..",   /* 9 */
    "@@,,,@@.",
    "@@,..@@,",
    "##,..##,",
    ".######,",
    "..,,,##,",
    ".....==,",
    "....==,,",
    ".====,,.",
    "..,,,,..",
    ".@@@@@..",   /* S */
    "@@,,,@@.",
    "@@,...,,",
    "##,.....",
    ".#####..",
    "..,,,##.",
    ".....==,",
    "==...==,",
    ".=====,,",
    "..,,,,,.",
    "@@@@@@@.",   /* T */
    "@@@@@@@,",
    ".,@@@,,,",
    "..###,..",
    "..###,..",
    "..###,..",
    "..===,..",
    "..===,..",
    "..===,..",
    "...,,,..",
    "..@@@...",   /* A */
    ".@@,@@..",
    "@@,,.@@.",
    "##,..##,",
    "##,..##,",
    "#######,",
    "==,,,==,",
    "==,..==,",
    "==,..==,",
    ".,,...,,",
    "@@@@@@..",   /* R */
    "@@,,,@@.",
    "@@,..@@,",
    "##,..##,",
    "######,,",
    "##,##,,.",
    "==,.==..",
    "==,..==.",
    "==,..==,",
    ".,,...,,",
    "@@......",   /* L */
    "@@,.....",
    "@@,.....",
    "##,.....",
    "##,.....",
    "##,.....",
    "==,.....",
    "==,.....",
    "=======.",
    ".,,,,,,,",
    "@@...@@.",   /* N */
    "@@@..@@,",
    "@@@@.@@,",
    "##,####,",
    "##,.###,",
    "##,..##,",
    "==,..==,",
    "==,..==,",
    "==,..==,",
    ".,,...,,",
    "@@@@@@@.",   /* E */
    "@@,,,,,,",
    "@@,.....",
    "##,.....",
    "######..",
    "##,,,,,.",
    "==,.....",
    "==,.....",
    "=======.",
    ".,,,,,,,",
};

int font_glyph(char c, const unsigned char *ink, Sprite *s)
{
    const char *at = c ? strchr(chars, c) : 0;   /* strchr finds the 0 at the end too */
    if (!at)
        return 0;
    s->w = GLYPH_W;
    s->h = GLYPH_H;
    s->rows = sheet + (at - chars) * GLYPH_H;
    s->ink = ink;
    return 1;
}
