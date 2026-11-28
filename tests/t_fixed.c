/* t_fixed.c - checks FIXED.H with numbers worked out by hand.
 *
 * Lesson: test with answers you know without the code. Each value below
 * is a real number times 256: 1.5 is 384, 2.25 is 576, 3.375 is 864.
 * The last checks sit at the edges of the range FIXED.H states, where a
 * careless multiply would overflow.
 */
#include "check.h"
#include "../FIXED.H"

int main(void)
{
    printf("Fixed point (FIXED.H)\n");

    CHECK("one is 256", FIX_ONE == 256);
    CHECK("3 becomes 768, and back", fix_from_int(3) == 768 && fix_to_int(768) == 3);
    CHECK("-3 becomes -768, and back", fix_from_int(-3) == -768 && fix_to_int(-768) == -3);
    CHECK("to_int drops the fraction: 3.99 is 3", fix_to_int(1023) == 3);
    CHECK("...and goes down for negatives: -0.004 is -1, -1.004 is -2",
          fix_to_int(-1) == -1 && fix_to_int(-256) == -1 && fix_to_int(-257) == -2);
    CHECK("...so every whole number covers 256 values (0 to 255 give 0)",
          fix_to_int(0) == 0 && fix_to_int(255) == 0 && fix_to_int(256) == 1);

    CHECK("1.5 * 2.25 = 3.375", fix_mul(384, 576) == 864);
    CHECK("-1.5 * 2.25 = -3.375", fix_mul(-384, 576) == -864);
    CHECK("-1.5 * -2.25 = 3.375", fix_mul(-384, -576) == 864);
    CHECK("1 * x = x", fix_mul(FIX_ONE, 12345) == 12345 && fix_mul(FIX_ONE, -12345) == -12345);
    CHECK("0.5 * 0.5 = 0.25", fix_mul(128, 128) == 64);
    CHECK("a product too small to show is 0, from either side",
          fix_mul(1, 1) == 0 && fix_mul(-1, 1) == 0);

    CHECK("7 / 2 = 3.5", fix_div(fix_from_int(7), fix_from_int(2)) == 896);
    CHECK("-7 / 2 = -3.5", fix_div(fix_from_int(-7), fix_from_int(2)) == -896);
    CHECK("7 / -2 = -3.5", fix_div(fix_from_int(7), fix_from_int(-2)) == -896);
    CHECK("1 / 3 = 0.33203125 (85/256), cut short, not rounded",
          fix_div(FIX_ONE, fix_from_int(3)) == 85);
    CHECK("-1 / 3 = -85/256: cut towards zero, so not -86",
          fix_div(-FIX_ONE, fix_from_int(3)) == -85);
    CHECK("3.5 / 2 = 1.75 (896 / 512 is 448, FIXED.H's example)", fix_div(896, 512) == 448);
    CHECK("3.375 / 1.5 = 2.25",fix_div(864, 384) == 576);
    CHECK("x / 1 = x", fix_div(-12345, FIX_ONE) == -12345);

    CHECK("the largest whole number, 8388607, fits and comes back",
          fix_from_int(FIX_INT_MAX) == 2147483392 && fix_to_int(fix_from_int(FIX_INT_MAX)) == FIX_INT_MAX);
    CHECK("the smallest, -8388608, fits and comes back",
          fix_from_int(FIX_INT_MIN) == INT32_MIN && fix_to_int(fix_from_int(FIX_INT_MIN)) == FIX_INT_MIN);
    CHECK("FIX_MAX is the largest value (8388607 and 255/256)",
          FIX_MAX == INT32_MAX && fix_to_int(FIX_MAX) == FIX_INT_MAX);
    CHECK("2896 * 2896 = 8386816, near the top (needs a 64-bit middle step)",
          fix_mul(fix_from_int(2896), fix_from_int(2896)) == fix_from_int(8386816));
    CHECK("-2896 * 2896 = -8386816, near the bottom",
          fix_mul(fix_from_int(-2896), fix_from_int(2896)) == fix_from_int(-8386816));
    CHECK("FIX_MAX * 1 = FIX_MAX", fix_mul(FIX_MAX, FIX_ONE) == FIX_MAX);
    CHECK("8000000 / 2 = 4000000 (x * 256 would overflow 32 bits)",
          fix_div(fix_from_int(8000000), fix_from_int(2)) == fix_from_int(4000000));
    CHECK("FIX_MAX / 1 = FIX_MAX", fix_div(FIX_MAX, FIX_ONE) == FIX_MAX);
    CHECK("1 / 256 is the smallest step above 0", fix_div(FIX_ONE, fix_from_int(256)) == 1);

    return check_done();
}
