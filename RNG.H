/* RNG.H - random numbers you can repeat: what RNG.C offers.
 *
 * The game's generator has one state, kept in RNG.C: rng_seed sets it,
 * and rng_next and rng_range move it on. The same seed always gives the
 * same numbers, so a test can replay a whole run.
 *
 * Something else that wants random numbers (the starfield, in STARS.C)
 * keeps a state of its own and passes it to the _from functions. Then
 * it doesn't take numbers from the game's stream, and a replay stays a
 * replay however many stars there are.
 */
#ifndef RNG_H
#define RNG_H
#include <stdint.h>

void     rng_seed(unsigned seed);        /* start the game's numbers from seed */
uint32_t rng_next(void);                 /* the next number, 1 to 4294967295 (never 0) */
int      rng_range(int lo, int hi);      /* a number from lo to hi, both included;
                                            hi below lo gives lo */

/* The same, on your own state, which must not start at 0 (xorshift
 * would give 0 for ever: RNG.C says why). */
uint32_t rng_next_from(uint32_t *state);
int      rng_range_from(uint32_t *state, int lo, int hi);

#endif
