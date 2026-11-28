/* RNG.C - a random number generator you can read, and why a seed matters.
 *
 * Lesson: a computer doesn't throw dice. A "random" number generator is
 * a small sum done over and over on a number called its state: each new
 * state is worked out from the last, and looks unrelated to it. Start
 * from the same state and you get the same numbers again. The number you
 * start from is the seed.
 *
 * That is a feature: Starlane seeds the generator once per run, so the
 * tests can give it a known seed and replay a run, rock for rock.
 *
 * The generator is xorshift, found by George Marsaglia (2003). It keeps
 * 32 bits and mixes them with three shifts and three exclusive-ors
 * (^: each bit of the answer is 1 where the two bits differ). With the
 * shifts 13, 17 and 5 it goes through every 32-bit number but 0 before
 * it repeats: 4294967295 numbers. That is plenty for a game, and quick:
 * no multiply and no divide.
 */
#include "RNG.H"

static uint32_t game_state = 1;   /* the game's own stream; never 0 */

/* One step of xorshift. x << 13 moves the bits 13 places towards the
 * top (the top 13 fall off), x >> 17 moves them towards the bottom.
 * Exclusive-or with a shifted copy of itself stirs every bit into its
 * neighbours. uint32_t keeps exactly 32 bits, so this gives the same
 * numbers in DJGPP and on Linux. */
uint32_t rng_next_from(uint32_t *state)
{
    uint32_t x = *state;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    *state = x;
    return x;
}

/* Two problems with using the seed as the state as it is:
 *  - 0 doesn't work: every shift of 0 is 0, so xorshift would give 0
 *    for ever.
 *  - Nearby seeds give nearby runs. From 1 and from 2 the first numbers
 *    of xorshift are 270369 and 540738: one is twice the other.
 * So the seed is mixed first, by a few multiplies and shifts that spread
 * every bit of it over all 32 (Chris Wellons's "lowbias32", 2018). The
 * mix gives a different state for every seed, and 0 only for seed 0,
 * which is given a fixed state instead. (That state is also what one
 * other seed, somewhere among the four billion, mixes to.) */
void rng_seed(unsigned seed)
{
    uint32_t x = (uint32_t)seed;
    x ^= x >> 16;
    x *= 0x7feb352du;
    x ^= x >> 15;
    x *= 0x846ca68bu;
    x ^= x >> 16;
    game_state = x != 0 ? x : 0x6d2b79f5u;
}

/* A number from lo to hi. The usual way, lo + x % count, is a little
 * unfair: 4294967296 isn't a multiple of most counts, so the first few
 * answers get one extra x each. For a count of 1000 that makes them
 * more likely by 1 in 4 million: nothing you would see in a game, but
 * it can be put right in two lines, so it is.
 *
 * The fix: take the largest multiple of count that is no more than
 * 4294967296. The x below it are fair: each answer comes from the same
 * number of them. The few x at or above it (4294967296 % count of them)
 * are the unfair part, so such an x is thrown away and another drawn.
 * In 32-bit unsigned sums, 4294967296 % count is "(0 - count) % count",
 * where 0 - count wraps round to 4294967296 - count. For a count of
 * 1000, 296 of the four billion are thrown away: a second draw is needed
 * about once in 14 million calls. For a count near 2^32 the unfair part
 * is large: tests/t_rng.c uses one of 3147483648, where without the fix
 * the first third of the answers would come up twice as often.
 *
 * Another fair-enough way is (x * count) >> 32, in 64 bits, with no
 * loop; we keep to 32-bit sums here, each one instruction on a 386. */
int rng_range_from(uint32_t *state, int lo, int hi)
{
    uint32_t count, unfair, x;
    if (hi <= lo)
        return lo;
    count = (uint32_t)hi - (uint32_t)lo + 1;   /* how many answers */
    if (count == 0)                            /* all 4294967296 of them */
        return (int)((int64_t)lo + rng_next_from(state));
    unfair = (0u - count) % count;
    do
        x = rng_next_from(state);
    while (x > UINT32_MAX - unfair);
    return (int)((int64_t)lo + x % count);
}

uint32_t rng_next(void)            { return rng_next_from(&game_state); }
int rng_range(int lo, int hi)      { return rng_range_from(&game_state, lo, hi); }
