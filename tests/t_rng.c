/* t_rng.c - checks RNG.C: known values, repeats, and fair ranges.
 *
 * Lesson: a generator with a seed can be tested like any function. The
 * first values for seeds 1, 0 and 0xdeadbeef were worked out apart from
 * RNG.C (the same steps, written in Python), so a slip in RNG.C shows.
 */
#include <limits.h>
#include "check.h"
#include "../RNG.H"

int main(void)
{
    static const uint32_t seed1[5] = { 0x08a60c88u, 0xefda6a73u, 0xf01f3c19u, 0xe41eed37u, 0x0eba2c8bu };
    static const uint32_t seed0[3] = { 0x40aec71fu, 0x91e00c19u, 0x9c0fe128u };
    static const uint32_t big[3] = { 0x21e3e61fu, 0xf925396fu, 0x9f163b0bu };
    uint32_t a[100], state;
    long low = 0, high = 0;
    int i, same, inside, seen_lo, seen_hi, r;

    printf("Random numbers (RNG.C)\n");

    rng_seed(1);
    for (same = 1, i = 0; i < 5; i++)
        same = same && rng_next() == seed1[i];
    CHECK("seed 1 gives 0x08a60c88, 0xefda6a73, 0xf01f3c19, 0xe41eed37, 0x0eba2c8b", same);

    rng_seed(0);
    for (same = 1, i = 0; i < 3; i++)
        same = same && rng_next() == seed0[i];
    CHECK("seed 0 works too (xorshift can't start from 0, so it is changed)", same);

    rng_seed(0xdeadbeefu);
    for (same = 1, i = 0; i < 3; i++)
        same = same && rng_next() == big[i];
    CHECK("seed 0xdeadbeef gives 0x21e3e61f, 0xf925396f, 0x9f163b0b (every bit of a seed counts)", same);

    rng_seed(12345);
    for (i = 0; i < 100; i++)
        a[i] = rng_next();
    rng_seed(12345);
    for (same = 1, i = 0; i < 100; i++)
        same = same && rng_next() == a[i];
    CHECK("the same seed repeats the same 100 values", same);

    rng_seed(12346);
    for (same = 0, i = 0; i < 100; i++)
        same += rng_next() == a[i];
    CHECK("the next seed up gives different values (none of 100 in the same place)", same == 0);

    /* Without the mix, seed n's first number is xorshift of n itself:
     * for every seed up to 1000 that is under 2^28, so never in the top
     * half. Mixed, about half of them are. */
    for (high = 0, i = 1; i <= 1000; i++) {
        rng_seed((unsigned)i);
        high += rng_next() >= 0x80000000u;
    }
    CHECK("nearby seeds are unrelated: the first numbers of seeds 1 to 1000 are in the top half 400 to 600 times",
          high >= 400 && high <= 600);
    high = 0;

    state = 7;
    for (same = 1, i = 0; i < 5; i++) {
        uint32_t own = rng_next_from(&state);
        same = same && own != 0;
    }
    CHECK("a state of its own (rng_next_from) gives values of its own", same && state != 7);

    rng_seed(99);
    inside = 1; seen_lo = seen_hi = 0;
    for (i = 0; i < 100000; i++) {
        r = rng_range(-3, 3);
        inside = inside && r >= -3 && r <= 3;
        seen_lo |= r == -3;
        seen_hi |= r == 3;
    }
    CHECK("rng_range(-3, 3) stays from -3 to 3 over 100000 draws", inside);
    CHECK("...and gives both ends", seen_lo && seen_hi);

    inside = 1; seen_lo = seen_hi = 0;
    for (i = 0; i < 100000; i++) {
        r = rng_range(0, 999);
        inside = inside && r >= 0 && r <= 999;
        seen_lo |= r == 0;
        seen_hi |= r == 999;
        low += r < 500;
        high += r >= 500;
    }
    CHECK("rng_range(0, 999) stays from 0 to 999, both ends seen", inside && seen_lo && seen_hi);
    CHECK("...and the lower and upper halves come up about equally (within 2%)",
          low > 49000 && high > 49000);

    /* The fairness that RNG.C's rejection loop buys only shows with a
     * count near 2^32. From -1000000000 to INT_MAX there are 3147483648
     * answers, and 2^32 % count = 1147483648 of them would come up twice
     * as often with lo + x % count: the first 1147483648, the answers
     * below 147483648. Fair, they are 1147483648 / 3147483648 = 36% of
     * the draws; with the extra x, 2 * 1147483648 / 2^32 = 53%. */
    rng_seed(4);
    for (low = 0, i = 0; i < 20000; i++)
        low += rng_range(-1000000000, INT_MAX) < 147483648;
    CHECK("a huge range is fair: the answers 2^32 % count would favour come up 36%, not 53%",
          low > 6900 && low < 7700);
    rng_seed(5);
    r = rng_range(INT_MIN, INT_MAX);
    rng_seed(5);
    CHECK("the whole range of int (a count of 2^32, which wraps to 0) is lo + the next number",
          (int64_t)r - INT_MIN == (int64_t)rng_next());
    CHECK("a range of one value gives that value", rng_range(5, 5) == 5);
    CHECK("hi below lo gives lo", rng_range(5, 2) == 5);

    return check_done();
}
