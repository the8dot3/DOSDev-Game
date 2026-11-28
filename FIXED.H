/* FIXED.H - fixed-point numbers: fractions without floats.
 *
 * Lesson: a number with a fraction can be kept as a whole number if you
 * agree on a scale. Here the scale is 256: the real number 1.5 is kept
 * as 384 (1.5 * 256), 0.25 as 64, -3 as -768. The type is still an
 * integer, so adding, comparing and storing work as they always do; only
 * converting, multiplying and dividing need the scale taken into account.
 *
 * Why not float? Floats would work, but whole-number arithmetic gives the
 * same answer on every PC and in the Linux tests, bit for bit, and it is
 * quick on a 386, which may have no floating-point unit at all.
 *
 * Why 256? It gives a step of 1/256 (about 0.004), fine enough for
 * smooth movement, and dividing by 256 is a shift the compiler makes for
 * us. The code below writes "* 256" and "/ 256" so you can read it; the
 * compiler turns them into shifts where that gives the same answer.
 *
 * The range. A Fixed is 32 bits, signed: from -2147483648 to 2147483647.
 * Divided by 256, that is whole numbers from -8388608 (FIX_INT_MIN) to
 * 8388607 (FIX_INT_MAX), plus a fraction. Every Fixed in that range can
 * be added, multiplied and divided as long as the ANSWER stays in it too:
 * fix_mul and fix_div work through a 64-bit number in the middle, so the
 * step that would overflow 32 bits doesn't (see their comments). Adding
 * and subtracting are plain + and -, and also need the answer in range.
 * Starlane's numbers are far inside: the stars in STARS.C are at most
 * 1280 units from the middle across, 800 up or down, and 1024 deep.
 *
 * Worked examples (the tests in tests/t_fixed.c check every one):
 *   fix_from_int(3)  = 3 * 256              = 768
 *   fix_to_int(1023) = 1023 / 256, down     = 3          (3.996 -> 3)
 *   fix_to_int(-1)   = -1/256, down         = -1         (-0.004 -> -1)
 *   fix_mul(384, 576): 1.5 * 2.25
 *       384 * 576 = 221184, but that is 3.375 * 256 * 256: one 256 too
 *       many, so divide by 256 once:  221184 / 256 = 864 = 3.375
 *   fix_div(896, 512): 3.5 / 2
 *       896 / 512 = 1, the 256s cancelled and took the fraction with
 *       them. So multiply by 256 first: 896 * 256 / 512 = 448 = 1.75
 */
#ifndef FIXED_H
#define FIXED_H
#include <stdint.h>

/* int32_t is exactly 32 bits on every compiler that has it. "int" is 32
 * bits in DJGPP and on Linux too, but the name says what we rely on. */
typedef int32_t Fixed;

#define FIX_ONE      256          /* 1.0 */
#define FIX_INT_MAX  8388607      /* the largest whole number a Fixed holds */
#define FIX_INT_MIN  (-8388608)   /* the smallest */
#define FIX_MAX      INT32_MAX    /* the largest Fixed: 8388607 and 255/256 */

/* A whole number to Fixed: 3 becomes 768. n must be from FIX_INT_MIN to
 * FIX_INT_MAX. We multiply rather than shift (n << 8): shifting a
 * negative number left is undefined in C, multiplying it is not. */
static inline Fixed fix_from_int(int n)
{
    return (Fixed)(n * FIX_ONE);
}

/* Fixed to a whole number, rounding down (towards minus infinity):
 * 3.996 gives 3, and -0.004 gives -1.
 *
 * Why down, and not towards zero as C's "/" does? Towards zero, 0 would
 * collect everything from -0.996 to 0.996: twice as much as any other
 * whole number. On the screen that is a row or column of pixels that
 * things stick to. Rounding down gives each whole number the same 256
 * values. (C's ">>" on a negative number would round down too, on most
 * compilers, but C leaves it to the compiler; this way is certain.) */
static inline int fix_to_int(Fixed f)
{
    if (f >= 0)
        return f / FIX_ONE;
    return -(int)((-(int64_t)f + FIX_ONE - 1) / FIX_ONE);
}

/* a * b. The product of two Fixed has the scale twice (256 * 256), so it
 * is divided by 256 once. a * b can need up to 62 bits, which is why it
 * is worked out in an int64_t: 2896 * 2896, say, is 8386816 (in range),
 * but 741376 * 741376 in 32 bits would overflow long before the divide.
 * The answer is cut towards zero, so -a * b is exactly -(a * b). */
static inline Fixed fix_mul(Fixed a, Fixed b)
{
    return (Fixed)((int64_t)a * b / FIX_ONE);
}

/* a / b, b not 0 (dividing by 0 stops the program). Dividing two Fixed
 * cancels the scale, so a is multiplied by 256 first, in 64 bits: a can
 * be as large as FIX_MAX and a * 256 still fits. The answer is cut
 * towards zero, like C's "/": 1 / 3 is 85/256 (0.332), not 0.333. */
static inline Fixed fix_div(Fixed a, Fixed b)
{
    return (Fixed)((int64_t)a * FIX_ONE / b);
}

#endif
