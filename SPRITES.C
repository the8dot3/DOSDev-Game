/* SPRITES.C - pictures written as text: the craft, three rocks, a cell.
 *
 * Lesson: a picture is a grid of numbers, and a grid of characters is
 * the easiest one to draw in a text editor. Each picture below is an
 * array of strings, one string a row, one character a pixel. A table,
 * its ink, says which palette colour each character is; '.' is
 * see-through, so the sky shows round the edges. Read the pictures with
 * your eyes half shut and you see them.
 *
 * Each picture is drawn at the size it has at the craft's depth, so
 * there it is drawn 1:1, pixel for pixel (DRAW.C says why that size).
 * Farther away DRAW.C shrinks it, nearer it grows.
 *
 * What you see is not quite what hits, on purpose. A rock is round, so
 * about a third of its square picture is see-through sky, most of it in
 * the corners; the craft's wing tips are a pixel or two thin. If the
 * whole squares collided, a rock could end a run with a corner that
 * shows only stars, and the player would feel cheated. So WORLD.C tests
 * a smaller hit box: the middle three quarters of a rock's picture each
 * way, and 24 by 12 of the craft's 32 by 16 pixels, inside its wings
 * (WORLD.H). Games nearly always make hit boxes smaller than what is
 * drawn, for this reason: a near miss that looks like a miss should be
 * one. A cell is collected with its whole picture: forgiving the other
 * way.
 *
 * The light comes from the top left, for every picture: the top left
 * edges are the light end of each ramp and the bottom right the dark
 * end. The rocks were first worked out as lit lumpy balls with craters
 * (a short script, outside the game), then the text was touched up by
 * hand. Their characters are the digits 1 (darkest) to 6 (lightest).
 */
#include "SPRITES.H"

/* The inks. An array of 128, one place for each ASCII code; the ones
 * named here get a colour and the rest are 0, which means see-through.
 * ['a'] = C_HULL1 is C99's way of filling in one place by its index. */
static const unsigned char craft_ink[128] = {
    ['a'] = C_HULL1, ['b'] = C_HULL2, ['c'] = C_HULL3, ['d'] = C_HULL4,
    ['w'] = C_HULLW, ['q'] = C_GLASS1, ['Q'] = C_GLASS2, ['r'] = C_STRIPE,
    ['m'] = C_FIRE1, ['R'] = C_FIRE2, ['o'] = C_FIRE3, ['y'] = C_FIRE4,
    ['Y'] = C_FIRE5,
};
static const unsigned char rock_ink[128] = {
    ['1'] = C_ROCK1, ['2'] = C_ROCK2, ['3'] = C_ROCK3,
    ['4'] = C_ROCK4, ['5'] = C_ROCK5, ['6'] = C_ROCK6,
};
static const unsigned char cell_ink[128] = {
    ['g'] = C_CELL1, ['t'] = C_CELL2, ['T'] = C_CELL3, ['W'] = C_CELL4,
};

/* The craft, 32 by 16, seen from behind: a canopy (q, Q), swept wings
 * with red stripes, and two engines underneath. Metal: a (dark) b c d
 * w (light). Fire: m (dull red) R o y Y (white hot). The two pictures
 * differ only in the bottom three rows: in turn, a long hot flame and a
 * short cooler one, which looks like a flicker. */
static const char *const craft_a[16] = {
    "...............wd...............",
    "..............wQQc..............",
    ".............wQwqqb.............",
    "............wdQqqqqb............",
    "w..........wddcqqqbbc..........c",
    "dw........wddddcbbbbbc........cb",
    "ddw......wdddddddcccccc......cbb",
    "dddw...wwddddddddccccccbc...cbbb",
    ".dddwwwddrrddddddccccccrrbcccbb.",
    "..cdddddddrrdddddcccccrrbbbbbb..",
    "...bbccccccccccccbbbbbbbbbbbaa..",
    ".....aabbbbbaammaabbaammaaaaa...",
    "...........amRRmaaaamRRma.......",
    "............oyyo....oyyo........",
    "............yYYy....yYYy........",
    ".............yy......yy.........",
};

static const char *const craft_b[16] = {
    "...............wd...............",
    "..............wQQc..............",
    ".............wQwqqb.............",
    "............wdQqqqqb............",
    "w..........wddcqqqbbc..........c",
    "dw........wddddcbbbbbc........cb",
    "ddw......wdddddddcccccc......cbb",
    "dddw...wwddddddddccccccbc...cbbb",
    ".dddwwwddrrddddddccccccrrbcccbb.",
    "..cdddddddrrdddddcccccrrbbbbbb..",
    "...bbccccccccccccbbbbbbbbbbbaa..",
    ".....aabbbbbaammaabbaammaaaaa...",
    "...........amRRmaaaamRRma.......",
    "............RooR....RooR........",
    ".............oo......oo.........",
    "................................",
};

/* An energy cell, 16 by 16: a cut gem seen point on, four faces, lit
 * from the top left. Glass: g (dark) t T W (glowing). The second
 * picture is every face a step brighter, with sparks at its points:
 * shown in turn, the cell pulses. */
static const char *const cell_a[16] = {
    "................",
    ".......WT.......",
    "......WTTt......",
    ".....WTTTtt.....",
    "....WTTTTttt....",
    "...WTTTTTtttt...",
    "..WTTTTTTttttt..",
    ".WTTTTTTWtttttt.",
    ".tttttttTgggggg.",
    "..ttttttgggggg..",
    "...tttttggggg...",
    "....ttttgggg....",
    ".....tttggg.....",
    "......ttgg......",
    ".......tg.......",
    "................",
};

static const char *const cell_b[16] = {
    ".......W........",
    ".......WW.......",
    "......WWWT......",
    ".....WWWWTT.....",
    "....WWWWWTTT....",
    "...WWWWWWTTTT...",
    "..WWWWWWWTTTTT..",
    "WWWWWWWWWTTTTTTW",
    ".TTTTTTTWtttttt.",
    "..TTTTTTtttttt..",
    "...TTTTTttttt...",
    "....TTTTtttt....",
    ".....TTTttt.....",
    "......TTtt......",
    ".......Tt.......",
    ".......W........",
};

/* The rocks, 16, 32 and 48 pixels: SMALL_W, MEDIUM_W and LARGE_W units
 * at 2 pixels a unit. Not round: a rock's edge wanders, and the bottom
 * right of each is a thin dark rim, where the light does not reach. */
static const char *const rock_s[16] = {
    "......5544......",
    ".....5665433....",
    "....666654432...",
    "....6666543321..",
    "...66665554321..",
    "...66665611211..",
    "..566664613411..",
    ".455555442351...",
    ".4455444334111..",
    ".4444443322111..",
    ".3333332222111..",
    "..233332221111..",
    "...22211111111..",
    "...1221111111...",
    "....11111111....",
    "................",
};

static const char *const rock_m[32] = {
    "................................",
    "...........5555.................",
    "..........6566554...............",
    ".........666666554..............",
    "........5666666554443332222.....",
    ".......666666665554433332221....",
    ".......666666665554444333221....",
    "......66666666555544433332211...",
    ".....6666666665555454433322111..",
    ".....6666666665554611232222111..",
    "....66666666655555612342222111..",
    "....66666666565554123456221111..",
    "...556666666655544424561222111..",
    "...5556666665555544345112211111.",
    "...4556556555554443221322211111.",
    "..455555556665444333332221111111",
    "..445555566115433333322212111111",
    ".4444555511222233333222221111111",
    ".444444552222332222222211111111.",
    ".344444442234444222212211111111.",
    ".334444342345552124322111111111.",
    ".23333333345656123111111111111..",
    "..323333225666112111121111111...",
    "..22232331121112111123111111....",
    "...222222222222111123111111.....",
    "....121222222121111111111.......",
    ".....111112111111111............",
    "......111111111111..............",
    ".......1111111111...............",
    "........11111111................",
    "..........11111.................",
    "................................",
};

static const char *const rock_l[48] = {
    "................................................",
    "..................5545..........................",
    "................55555554........................",
    "...............5656665544.......................",
    "..............666666655544......................",
    ".............566666656555543....................",
    "............5666666666655544433233222222........",
    "............66666666665555444333333322222.......",
    "...........6666666666666555443433333222211......",
    "..........566666666666555554444333333222211.....",
    ".........5666666666666665555444443332322221.....",
    "........566666666666656555554551223322221211....",
    "........666666666666666655544511345232222111....",
    ".......66666666666665565555461223562222221111...",
    ".......66666666666665565555461234661222222111...",
    "......566666666666565555555445234561222221111...",
    "......666666633336555555555444344213222221111...",
    ".....5566662333444454555554444422132222111111...",
    ".....55566634444545445555444443333332221211111..",
    ".....55565344455555545455444443333222222111111..",
    "....4556554555566565355444443433323222221111111.",
    "....4555554556666666355444434333332222221111111.",
    "...44555544566666663354444343342322222221111111.",
    "...445555445666666632444445555433322211111111111",
    "..4455555544566666224444365544433222121111111111",
    "..4445545553333322244444655111111121211111111111",
    ".34444445545223222444445551111111121111111111111",
    ".3444444444544444444343551111111122111111111111.",
    ".3444444444444444444333441111122222211111111111.",
    ".3344444444444444334433441111112223311111111111.",
    ".2334334434444344333334431111122233311111111111.",
    "..33334344444333333333332111212323441111111111..",
    "..2333333333333333333323211112233445111111111...",
    "..222333333333333255432221111223445111111111....",
    "...2222332333323341111221111223345111111111.....",
    "...222223232222231112311111122345111111111......",
    "....212222222222312334111111111111111111........",
    ".....1222222222222345511111111111111111.........",
    ".......111222222221111111111111111111...........",
    "........111112111211111111111111111.............",
    ".........1111121112111111111....................",
    ".........111111111111111111.....................",
    "..........1111111111111111......................",
    "...........11111111111111.......................",
    "............111111111111........................",
    "..............111111111.........................",
    ".................11111..........................",
    "................................................",
};

/* The pictures with their sizes and inks, for DRAW.C. */
const Sprite craft_sprite[2] = {
    { 32, 16, craft_a, craft_ink }, { 32, 16, craft_b, craft_ink },
};
const Sprite rock_sprite[3] = {
    { 16, 16, rock_s, rock_ink }, { 32, 32, rock_m, rock_ink }, { 48, 48, rock_l, rock_ink },
};
const Sprite cell_sprite[2] = {
    { 16, 16, cell_a, cell_ink }, { 16, 16, cell_b, cell_ink },
};
