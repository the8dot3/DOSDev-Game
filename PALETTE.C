/* PALETTE.C - 256 colours, laid out so that shading is arithmetic.
 *
 * Lesson: in 256-colour mode a pixel is not a colour but a number, an
 * index into a table of 256 colours, the palette. The program chooses
 * what each index looks like (gfx_palette), and that choice can do work
 * for you: put the colours in a useful order and many effects become
 * one addition to the index.
 *
 * The layout. Starlane designs 32 colours (the table below, and the
 * names in SPRITES.H). Each is given 8 times, at 8 levels of distance:
 *
 *   index   0 to  31   level 0: the 32 colours as designed
 *   index  32 to  63   level 1: each one an eighth of the way to the sky
 *   index  64 to  95   level 2: two eighths of the way
 *   ...
 *   index 224 to 255   level 7: seven eighths of the way: almost gone
 *
 * So colour c at level n is index c + n * 32, and every colour has a
 * ramp of 8 entries from itself down into the dark of space, 32 apart.
 * A rock far away is drawn with its own picture, each pixel's index
 * plus n * 32: one addition a pixel, and the whole rock fades towards
 * the sky. No colour ever runs into another one's entries: level 7 of
 * colour 31 is 255, the last index.
 *
 * Ramps inside the 32 work the same way, for shading. ROCK1 to ROCK6
 * run from dark to light, so the rock pictures (SPRITES.C) are drawn in
 * the digits 1 to 6: a lit side is high numbers, the side in shadow low.
 * The craft's metal, the engines' fire, the cell's glass and the gold
 * of the title each have a ramp of their own.
 *
 * The stars use the same ramps: a star far away is white at a far level,
 * which is a dim grey-blue; near, it is white. That is the space ramp:
 * the levels of C_STAR, from the sky up to white.
 */
#define SDL_MAIN_NOIMPL
#include "GFX.H"
#include "SPRITES.H"

/* The 32 colours: red, green and blue, each 0 to 255. (The VGA keeps 6
 * bits of each, 0 to 63; the layer divides by 4.) */
const unsigned char palette_rgb[COLOURS][3] = {
    {   4,   4,  16 },   /* C_SPACE: not black, a very dark blue */
    {  34,  30,  36 },   /* C_ROCK1: the rocks, a warm grey, darkest... */
    {  58,  52,  56 },
    {  86,  78,  78 },
    { 116, 106, 100 },
    { 150, 140, 128 },
    { 188, 178, 162 },   /* C_ROCK6: ...to the lit side */
    { 255, 255, 255 },   /* C_STAR: white, for stars and words */
    { 170, 190, 255 },   /* C_STARBLUE: one star in three is blue */
    {  40,  48,  72 },   /* C_HULL1: the craft, a cool blue-grey metal */
    {  72,  86, 120 },
    { 116, 134, 170 },
    { 170, 188, 220 },
    { 235, 240, 255 },   /* C_HULLW: where the light catches its edges */
    {  20,  70, 110 },   /* C_GLASS1: the canopy */
    {  90, 190, 230 },   /* C_GLASS2: the light on it */
    { 200,  40,  48 },   /* C_STRIPE: red paint on the wings */
    { 110,  20,  10 },   /* C_FIRE1: the engines, from a dull red... */
    { 200,  50,  10 },
    { 250, 120,  20 },
    { 255, 200,  60 },
    { 255, 250, 200 },   /* C_FIRE5: ...to the white heat of the middle */
    {  10,  80,  60 },   /* C_CELL1: an energy cell, green glass... */
    {  20, 170, 110 },
    {  60, 240, 170 },
    { 200, 255, 235 },   /* C_CELL4: ...glowing */
    { 150,  80,  10 },   /* C_GOLD1: the title, and the best score */
    { 230, 160,  30 },
    { 255, 230, 120 },
    { 200, 215, 240 },   /* C_TEXT2: the digits under the white */
    { 140, 160, 200 },   /* C_TEXT3: the digits' lowest rows */
    {   0,   0,   0 },   /* C_SHADOW: under words, so they read on stars */
};

/* All 256 entries. Level n is n eighths of the way from the colour to
 * the sky: colour + (sky - colour) * n / 8, for red, green and blue.
 * The sky's own entries stay the sky at every level. Only 256 of these
 * sums, once; drawing never works out a colour again. */
void palette_load(void)
{
    int c, n, k, rgb[3];
    for (n = 0; n < LEVELS; n++)
        for (c = 0; c < COLOURS; c++) {
            for (k = 0; k < 3; k++) {
                int from = palette_rgb[c][k], sky = palette_rgb[C_SPACE][k];
                rgb[k] = from + (sky - from) * n / LEVELS;
            }
            gfx_palette(c + n * COLOURS, rgb[0], rgb[1], rgb[2]);
        }
}
