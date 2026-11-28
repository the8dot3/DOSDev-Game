/* SAVE.C - writing and reading a small file safely: the best score.
 *
 * Lesson 1: a file can lie. Between one run of the game and the next,
 * the save file is out of the program's hands. The PC can lose power
 * while it is written, so it is cut short; someone can edit it to give
 * themselves a better score; a disk error can fill it with rubbish. So
 * the file holds the score and, on a second line, a check value worked
 * out from the score's digits:
 *
 *     1234567
 *     39277
 *
 * Reading, the check is worked out again from the digits found. If the
 * two disagree, the file was damaged, and the best score is 0. A check
 * is not a lock: anyone who reads this file can work out the check for
 * the score they like. It catches accidents, and casual edits.
 *
 * The check is Fletcher's checksum (John Fletcher, 1982), the 16-bit
 * kind. Two sums go along the digits: a adds up the characters, and b
 * adds up the values a has had. Both are kept below 255 (the remainder
 * after dividing by 255). Changing any one digit changes a; swapping two
 * digits leaves a alone but changes b, because b counts how early each
 * digit came. The check is b * 256 + a. For "10": a = 49, then 97; b =
 * 49, then 146; the check is 146 * 256 + 97 = 37473.
 *
 * Reading is strict: the score is 1 to 19 digits, no sign, at most the
 * largest long; the check is digits; each line ends in a line feed
 * (after a carriage return or not: DOS writes text files with both);
 * nothing comes after. Anything else is a damaged file.
 *
 * Lesson 2: replace a file only with a whole one. Writing the new score
 * over the old file would make one moment, while it is written, when the
 * file is half old and half new, or empty; a crash or a full disk just
 * then would lose the best score. So the new file is written under
 * another name beside it, STARLANE.TMP, and closed. Only if every write
 * and the close succeeded is it renamed to STARLANE.SAV. (fclose can
 * fail too: it writes out what the C library was still holding, and a
 * full disk shows there.) If anything failed, the temporary file is
 * removed and the old one is left as it was.
 *
 * On Linux, rename puts the new file in place of the old one in one go.
 * DOS's own rename fails when the new name is already taken, so if the
 * rename fails, the old file is removed and the rename tried again (by
 * then the new file is safely closed). The worst case: the PC stops
 * between that remove and that rename. Then there is no STARLANE.SAV,
 * the next run's best is 0, and the new best is still whole in
 * STARLANE.TMP, which can be renamed by hand.
 */
#include <limits.h>
#include <stdio.h>
#include <string.h>
#include "SAVE.H"

#define NAME "STARLANE.SAV"
#define MOST 64              /* bytes a good file can have: 19 + 2 + 5 + 2, and room */

#if !defined(__DJGPP__)
long save_room = -1;         /* the tests' full disk (SAVE.H) */
#endif

/* Fletcher's checksum over the n characters at s (lesson 1). */
static unsigned check_of(const char *s, size_t n)
{
    unsigned a = 0, b = 0;
    while (n-- > 0) {
        a = (a + (unsigned char)*s++) % 255;
        b = (b + a) % 255;
    }
    return b * 256 + a;
}

/* Read a run of digits at *p as a number no larger than most, and a line
 * end after it. Moves *p past them. Returns 0 when there aren't any
 * digits, when the number is too large, or the line end is missing. */
static int number(const char **p, const char *end, unsigned long most, unsigned long *n)
{
    const char *s = *p;
    *n = 0;
    while (s < end && *s >= '0' && *s <= '9') {
        unsigned d = (unsigned)(*s++ - '0');
        if (*n > (most - d) / 10)      /* n * 10 + d would be over most */
            return 0;
        *n = *n * 10 + d;
    }
    if (s == *p)
        return 0;
    if (s < end && *s == '\r')
        s++;
    if (s >= end || *s++ != '\n')
        return 0;
    *p = s;
    return 1;
}

long save_load(const char *path)
{
    char buf[MOST];
    const char *p = buf, *end;
    unsigned long best, check;
    size_t n;
    FILE *f = fopen(path, "rb");   /* "b": the bytes as they are, CR and all */
    if (!f)
        return 0;
    n = fread(buf, 1, sizeof buf, f);
    fclose(f);
    if (n == sizeof buf)               /* longer than a good file can be */
        return 0;
    end = buf + n;
    if (!number(&p, end, LONG_MAX, &best))
        return 0;
    n = strspn(buf, "0123456789");     /* the score's digits, for the check */
    if (!number(&p, end, 65535, &check) || p != end || check != check_of(buf, n))
        return 0;
    return (long)best;
}

/* Write n bytes; 1 if all were written. In the tests, save_room makes
 * the disk fill up after that many bytes. */
static int put(FILE *f, const char *s, size_t n)
{
    size_t room = n;
#if !defined(__DJGPP__)
    if (save_room >= 0 && (long)room > save_room)
        room = (size_t)save_room;
#endif
    return fwrite(s, 1, room, f) == n;
}

int save_store(const char *path, long best)
{
    char tmp[260], digits[24], text[MOST];
    size_t i, stem = strlen(path);
    FILE *f;
    int ok;
    for (i = 0; path[i]; i++)          /* the last dot in the file's own name */
        if (path[i] == '.')
            stem = i;
        else if (path[i] == '/' || path[i] == '\\' || path[i] == ':')
            stem = strlen(path);
    if (best < 0 || stem + 5 > sizeof tmp)
        return -1;
    memcpy(tmp, path, stem);           /* the same name, ending .TMP */
    strcpy(tmp + stem, ".TMP");
    snprintf(digits, sizeof digits, "%ld", best);
    snprintf(text, sizeof text, "%s\n%u\n", digits, check_of(digits, strlen(digits)));

    if (!(f = fopen(tmp, "w")))        /* "w": text, so DOS gets CR LF */
        return -1;                     /* no such folder, or not allowed */
    ok = put(f, text, strlen(text));
    ok = fclose(f) == 0 && ok;         /* close it whatever happened */
    if (ok && rename(tmp, path) != 0) {
        remove(path);                  /* DOS: the name must be free (lesson 2) */
        ok = rename(tmp, path) == 0;
    }
    if (!ok) {
        remove(tmp);
        return -1;
    }
    return 0;
}

void save_path(char *out, size_t size, const char *argv0)
{
    const char *cut = 0, *s;
    size_t n;
    for (s = argv0; s && *s; s++)      /* the last \, / or : ends the folder */
        if (*s == '/' || *s == '\\' || *s == ':')
            cut = s + 1;
    n = cut ? (size_t)(cut - argv0) : 0;
    if (n + sizeof NAME > size)        /* no room: the current folder */
        n = 0;
    memcpy(out, argv0 ? argv0 : "", n);
    strcpy(out + n, NAME);
}
