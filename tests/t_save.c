/* t_save.c - checks SAVE.C: the best score, written and read back, and
 * every kind of bad file read as 0.
 *
 * Lesson: a file is outside the program's control. Someone can cut it
 * short, edit it, fill it with rubbish, or the disk can fill up while it
 * is written. Each of those is made here on purpose, and the program
 * must come through it with a best score of 0 or the old one, never a
 * wrong one. The test runs in a folder of its own (tests/run.sh).
 */
#include <limits.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include "check.h"
#include "../SAVE.H"

#define FILE_ "STARLANE.SAV"

static void put(const char *path, const void *bytes, size_t n)
{
    FILE *f = fopen(path, "wb");
    if (!f || fwrite(bytes, 1, n, f) != n || fclose(f)) {
        printf("can't write %s\n", path);
        exit(2);
    }
}

/* The whole file, into buf (which holds size bytes); its length, or -1. */
static long get(const char *path, char *buf, size_t size)
{
    FILE *f = fopen(path, "rb");
    long n;
    if (!f)
        return -1;
    n = (long)fread(buf, 1, size - 1, f);
    buf[n] = 0;
    fclose(f);
    return n;
}

/* The check, written out again from SAVE.C's description (Fletcher's
 * checksum over the digits), so that the test can make files whose check
 * is right, and so that a change to the sum in SAVE.C shows. */
static unsigned check_of(const char *digits)
{
    unsigned a = 0, b = 0;
    for (; *digits; digits++) {
        a = (a + (unsigned char)*digits) % 255;
        b = (b + a) % 255;
    }
    return b * 256 + a;
}

static int exists(const char *path)
{
    struct stat st;
    return stat(path, &st) == 0;
}

int main(void)
{
    static const long values[] = { 0, 1, 1234567, LONG_MAX };
    char good[64], bad[160], text[200], path[64], msg[160];
    long n, len, i;
    int d, all, round;
    unsigned seed = 1;

    printf("The round trip (SAVE.C)\n");
    for (i = 0; i < 4; i++) {
        round = save_store(FILE_, values[i]) == 0 && save_load(FILE_) == values[i];
        snprintf(msg, sizeof msg, "store then load gives back %ld", values[i]);
        CHECK(msg, round);
    }
    CHECK("...and leaves no temporary file behind", !exists("STARLANE.TMP"));
    save_store(FILE_, 1234567);
    len = get(FILE_, good, sizeof good);
    snprintf(text, sizeof text, "1234567\n%u\n", check_of("1234567"));
    CHECK("the file is text, two lines: the score, then its check", !strcmp(good, text));
    CHECK("a check written by hand, with DOS's line ends (CR LF), is read too",
          (put("crlf.sav", "0\r\n12336\r\n", 10), save_load("crlf.sav") == 0)
          && (put("crlf.sav", "1\r\n12593\r\n", 10), save_load("crlf.sav") == 1));

    printf("Bad files all give 0\n");
    remove("none.sav");
    CHECK("a missing file", save_load("none.sav") == 0);
    for (all = 1, n = 0; n < len; n++) {
        put("cut.sav", good, (size_t)n);
        all = all && save_load("cut.sav") == 0;
    }
    CHECK("the file cut short, at every length from 0 (empty) to one byte short", all);
    for (all = 1, n = 0; good[n] != '\n'; n++)
        for (d = '0'; d <= '9'; d++) {
            if (d == good[n])
                continue;
            memcpy(bad, good, (size_t)len);
            bad[n] = (char)d;
            put("edit.sav", bad, (size_t)len);
            all = all && save_load("edit.sav") == 0;
        }
    CHECK("any digit of the score changed to any other", all);
    memcpy(bad, good, (size_t)len);
    bad[1] = good[2];
    bad[2] = good[1];
    put("edit.sav", bad, (size_t)len);
    CHECK("two digits of the score swapped", save_load("edit.sav") == 0);
    memcpy(bad, good, (size_t)len);
    bad[len - 2] = bad[len - 2] == '9' ? '8' : bad[len - 2] + 1;
    put("edit.sav", bad, (size_t)len);
    CHECK("the check changed", save_load("edit.sav") == 0);
    snprintf(bad, sizeof bad, "%.*s7\n", (int)len - 1, good);   /* the check, one digit longer */
    put("edit.sav", bad, strlen(bad));
    CHECK("...or with a digit added", save_load("edit.sav") == 0);
    snprintf(bad, sizeof bad, "%sx\n", good);
    put("edit.sav", bad, strlen(bad));
    CHECK("a third line after the two", save_load("edit.sav") == 0);
    snprintf(bad, sizeof bad, "-%s", good);
    put("edit.sav", bad, strlen(bad));
    CHECK("a minus sign before the score", save_load("edit.sav") == 0);
    for (all = 1, round = 0; round < 200; round++) {
        for (n = 0; n < 40; n++) {
            seed = seed * 1103515245u + 12345u;
            text[n] = (char)(seed >> 16);
        }
        put("junk.sav", text, 1 + round % 40);
        all = all && save_load("junk.sav") == 0;
    }
    CHECK("200 files of binary rubbish, 1 to 40 bytes", all);
    /* Huge numbers with a check that is right for them: only the number
     * is wrong. The first is one more than any long. */
    snprintf(bad, sizeof bad, "%lu", (unsigned long)LONG_MAX + 1);
    snprintf(text, sizeof text, "%s\n%u\n", bad, check_of(bad));
    put("huge.sav", text, strlen(text));
    CHECK("one more than the largest long, even with its check right",
          save_load("huge.sav") == 0);
    strcpy(bad, "99999999999999999999999999999");
    snprintf(text, sizeof text, "%s\n%u\n", bad, check_of(bad));
    put("huge.sav", text, strlen(text));
    CHECK("a 29-digit number with its check right", save_load("huge.sav") == 0);
    {
        static char big[100000];
        memset(big, '1', sizeof big);
        put("huge.sav", big, sizeof big);
        CHECK("100000 digits", save_load("huge.sav") == 0);
    }

    printf("Writing fails safely\n");
    CHECK("a folder that does not exist: -1", save_store("no-such-folder/" FILE_, 50) == -1);
    CHECK("...and nothing is left behind", !exists("no-such-folder"));
    save_store(FILE_, 777);
    save_room = 3;                 /* the disk fills after "777" */
    round = save_store(FILE_, 123456);
    save_room = -1;
    CHECK("the disk full during the write: -1", round == -1);
    CHECK("...the old file is intact", save_load(FILE_) == 777);
    CHECK("...and the half-written temporary file is gone", !exists("STARLANE.TMP"));
    save_room = 0;
    round = save_store(FILE_, 9);
    save_room = -1;
    CHECK("the disk full before a byte is written: -1, and the old file intact",
          round == -1 && save_load(FILE_) == 777 && !exists("STARLANE.TMP"));
    CHECK("an old file is replaced by a new one", save_store(FILE_, 778) == 0 && save_load(FILE_) == 778);
    save_close_fails = 1;          /* the last of the data fails as the file is closed */
    round = save_store(FILE_, 1000);
    save_close_fails = 0;
    CHECK("the close fails (a full disk can show only there): -1, the old file intact, no temporary file",
          round == -1 && save_load(FILE_) == 778 && !exists("STARLANE.TMP"));

    printf("A rename that fails, and what is left (SAVE.C, lesson 2)\n");
    save_rename_fails = 1;         /* DOS: the name is taken, so the first rename fails */
    round = save_store(FILE_, 779);
    CHECK("the first rename fails because the old file is there: it is removed, the second works",
          round == 0 && save_load(FILE_) == 779 && !exists("STARLANE.TMP") && save_rename_fails == 0);
    save_rename_fails = 2;         /* both fail: as if the PC stopped between them */
    round = save_store(FILE_, 780);
    save_rename_fails = 0;
    CHECK("both renames fail: -1, the old file gone, and the new best kept whole in STARLANE.TMP",
          round == -1 && !exists(FILE_) && exists("STARLANE.TMP"));
    CHECK("...which the next load reads, and finishes the rename: 780, from STARLANE.SAV",
          save_load(FILE_) == 780 && exists(FILE_) && !exists("STARLANE.TMP") && save_load(FILE_) == 780);
    remove(FILE_);
    save_rename_fails = 1;         /* a rename that fails with no old file in the way */
    round = save_store(FILE_, 781);
    save_rename_fails = 0;
    CHECK("a rename that fails with no old file in the way: -1, and the temporary file removed",
          round == -1 && !exists(FILE_) && !exists("STARLANE.TMP"));
    put("STARLANE.TMP", "123\n4\n", 6);
    CHECK("a lone STARLANE.TMP that is damaged: 0, and it is left alone",
          save_load(FILE_) == 0 && !exists(FILE_) && exists("STARLANE.TMP"));
    save_store(FILE_, 782);
    snprintf(text, sizeof text, "990\n%u\n", check_of("990"));
    put("STARLANE.TMP", text, strlen(text));
    CHECK("STARLANE.SAV and a whole STARLANE.TMP both there: the .SAV is the best (782)",
          save_load(FILE_) == 782);
    remove("STARLANE.TMP");
    mkdir("a.b", 0777);
    CHECK("a folder with a dot in its name (a.b/): the temporary file is a.b/STARLANE.TMP",
          save_store("a.b/" FILE_, 42) == 0 && save_load("a.b/" FILE_) == 42 && !exists("a.b/STARLANE.TMP")
          && !exists("a.TMP"));
    memset(bad, '1', 64);
    put("long.sav", bad, 64);
    CHECK("a file of exactly 64 bytes, the buffer's size: 0", save_load("long.sav") == 0);
    snprintf(text, sizeof text, "%s\n%u\n", "1234567", check_of("1234567"));
    memset(bad, ' ', 64);
    memcpy(bad, text, strlen(text));
    put("long.sav", bad, 63);
    CHECK("...and one of 63 bytes with spaces after a good score: 0 (nothing may follow)",
          save_load("long.sav") == 0);

    printf("Where the file is (save_path)\n");
    save_path(path, sizeof path, "C:/GAMES/STARLANE.EXE");
    CHECK("beside C:/GAMES/STARLANE.EXE: C:/GAMES/STARLANE.SAV", !strcmp(path, "C:/GAMES/STARLANE.SAV"));
    save_path(path, sizeof path, "C:\\GAMES\\STARLANE.EXE");
    CHECK("with backslashes too", !strcmp(path, "C:\\GAMES\\STARLANE.SAV"));
    save_path(path, sizeof path, "D:STARLANE.EXE");
    CHECK("D:STARLANE.EXE: D:STARLANE.SAV", !strcmp(path, "D:STARLANE.SAV"));
    save_path(path, sizeof path, "STARLANE.EXE");
    CHECK("no folder in argv[0]: the current folder", !strcmp(path, FILE_));
    save_path(path, sizeof path, 0);
    CHECK("no argv[0] at all: the current folder", !strcmp(path, FILE_));
    save_path(path, 20, "C:/A/VERY/LONG/PATH/STARLANE.EXE");
    CHECK("a folder too long for the space: the current folder", !strcmp(path, FILE_));
    save_path(path, sizeof path, "C:\\GAMES.V2\\STARLANE.EXE");
    CHECK("a folder with a dot in its name: C:\\GAMES.V2\\STARLANE.SAV", !strcmp(path, "C:\\GAMES.V2\\STARLANE.SAV"));
    memset(path, 'x', sizeof path);
    save_path(path, 5, "C:/G/STARLANE.EXE");
    CHECK("a space too small for the name itself: an empty name, and nothing written past it",
          path[0] == 0 && path[5] == 'x');
    return check_done();
}
