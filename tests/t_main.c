/* t_main.c - checks MAIN.C: the step bank on its own, then the whole
 * loop, run on Linux against the test back end (tests/GFXHOST.C).
 *
 * Lesson: a function with no screen in it (steps_due) is tested by
 * calling it. The loop around it is tested by running the program with
 * a script of keys and a clock that moves exactly 16 ms a frame, and
 * checking a number it leaves behind: the stub world's score, which is
 * the number of world steps run. The runs also check the best score:
 * the save file each leaves behind (in the test's own folder, since
 * starlane_main(0, 0) has no argv[0] to find a folder in), NEW BEST on
 * game over, and the note M shows.
 *
 * MAIN.C is included here, not linked, so its static functions can be
 * called. Its main() is renamed starlane_main() first, because this file
 * has the main() of its own.
 */
#include <string.h>
#include "check.h"
#define main starlane_main
#include "../MAIN.C"
#undef main

/* tests/GFXHOST.C, copied from DOSDev: the test back end. */
void gfxhost_keys(const char *script);   /* "N:KEY": KEY held in frame N */
const void *gfxhost_frame(int i);        /* frame i as shown, or 0 */
extern int gfxhost_closes;

/* How many frames the test back end has shown so far. */
static int frames_shown(void)
{
    int n = 0;
    while (gfxhost_frame(n))
        n++;
    return n;
}

/* How many pixels of frame i, in rows y to y + 7, are in colour c: for
 * words, which gfx_text draws 8 rows high in one colour. "NEW BEST" is
 * drawn at row 100 in C_CELL3, and the "Sound on" or "Sound off" note
 * at row NOTE_Y in C_TEXT2 (HUD.C); nothing else on those screens has
 * those colours on those rows (the stars are C_STAR and C_STARBLUE). */
static int words_lit(int i, int y, int c)
{
    const unsigned char *f = gfxhost_frame(i);
    int p, n = 0;
    for (p = y * 320; f && p < (y + 8) * 320; p++)
        n += f[p] == c;
    return n;
}

/* How many pixels of the title's BEST line (rows 122 to 131) in frame i
 * are gold: the word BEST and the best score's digits. */
static int gold(int i)
{
    const unsigned char *f = gfxhost_frame(i);
    int p, n = 0;
    for (p = 122 * 320; f && p < 132 * 320; p++)
        n += f[p] >= C_GOLD1 && f[p] <= C_GOLD3;
    return n;
}

/* How many pixels of the speed bar (rows BAR_Y to BAR_Y + 2) frame i has. */
static int bar_lit(int i)
{
    const unsigned char *f = gfxhost_frame(i);
    int p, n = 0;
    for (p = BAR_Y * 320; f && p < (BAR_Y + 3) * 320; p++)
        n += f[p] == C_GOLD2 || f[p] == C_GOLD3 || f[p] == C_ROCK2;
    return n;
}

/* The bytes of a file, into buf (size bytes at most, 0 at the end). */
static long file_bytes(const char *path, char *buf, size_t size)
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

/* How many pixels of frame i are stars farther than 128 units: white or
 * pale blue in a dimmed shade (PALETTE.C). No words or pictures on the
 * screens are ever dimmed, so these are stars and nothing else. */
static int stars_lit(int i)
{
    const unsigned char *f = gfxhost_frame(i);
    int p, n = 0;
    for (p = 0; f && p < 320 * 200; p++)
        n += f[p] >= COLOURS && (f[p] % COLOURS == C_STAR || f[p] % COLOURS == C_STARBLUE);
    return n;
}

int main(void)
{
    unsigned long bank;
    int a, b, i, base, same;
    char script[200], before[64], after[64];

    printf("The step bank (MAIN.C)\n");
    bank = 0;
    CHECK("14 ms is one step", steps_due(&bank, 14) == 1 && bank == 0);
    bank = 0;
    CHECK("28 ms is two", steps_due(&bank, 28) == 2 && bank == 0);
    bank = 0;
    CHECK("200 ms is five, not 14: the cap, with the 4 ms past a whole step kept (200 = 14 x 14 + 4)",
          steps_due(&bank, 200) == 5 && bank == 4);
    CHECK("...and the rest of a stall is dropped, not owed", steps_due(&bank, 0) == 0);
    bank = 0;
    CHECK("0 ms is none", steps_due(&bank, 0) == 0 && bank == 0);
    bank = 0;
    a = steps_due(&bank, 7);
    b = steps_due(&bank, 7);
    CHECK("7 ms then 7 ms: none, then one (the first 7 is kept)", a == 0 && b == 1 && bank == 0);
    bank = 0;
    a = steps_due(&bank, 20);
    CHECK("20 ms is one step, with 6 ms left in the bank", a == 1 && bank == 6);
    bank = 0;
    for (a = 0, i = 0; i < 7; i++)
        a += steps_due(&bank, 16);
    CHECK("seven frames of 16 ms are eight steps (112 ms)", a == 8 && bank == 0);

    printf("The loop (MAIN.C on the test back end, 16 ms a frame)\n");
    /* Frame 2: Enter starts a run. Frame 102: Esc ends it. Frame 120:
     * Esc goes from game over to the title. Frame 122: Esc leaves.
     * The run is frames 2 to 101: 100 frames, 1600 ms, plus 2 ms left
     * in the bank from the title: 1602 ms is 114 steps of 14 ms. */
    remove("STARLANE.SAV");      /* the test runs in a folder of its own */
    gfxhost_keys("2:enter 102:esc 120:esc 122:esc");
    CHECK("Esc from the title leaves, and the program ends with 0", starlane_main(0, 0) == 0);
    CHECK("...having shown one frame for each of frames 0 to 121", frames_shown() == 122);
    CHECK("...and closed the screen once", gfxhost_closes == 1);
    CHECK("the run lasted 114 world steps: 1602 ms / 14", world_score() == 114);
    CHECK("the title has stars on it (at least 40 far ones, of 128)", stars_lit(1) >= 40);
    CHECK("game over has them too", stars_lit(110) >= 40);
    CHECK("...and they move: frame 119 is not frame 103 (the words are the same)",
          memcmp(gfxhost_frame(103), gfxhost_frame(119), 64000) != 0);
    CHECK("with no save file the best was 0, so 114 is a new best: it is stored",
          save_load("STARLANE.SAV") == 114);
    CHECK("...and game over says NEW BEST", words_lit(110, 100, C_CELL3) > 20);

    /* The best is now 114. The file is written again by hand with DOS's
     * line ends (CR LF): save_store writes plain line ends on Linux, so
     * if the next run wrote the file, its bytes would change. */
    {
        long score = 0;
        unsigned check = 0;
        FILE *f;
        file_bytes("STARLANE.SAV", before, sizeof before);
        if (sscanf(before, "%ld\n%u", &score, &check) == 2 && (f = fopen("STARLANE.SAV", "wb"))) {
            fprintf(f, "%ld\r\n%u\r\n", score, check);
            fclose(f);
        }
    }
    file_bytes("STARLANE.SAV", before, sizeof before);
    CHECK("(the file reads as 114 in its CR LF form)", save_load("STARLANE.SAV") == 114
          && strstr(before, "\r\n"));

    /* The same, with P at frames 30 and 50: frames 30 to 49 are paused,
     * so 80 frames run: 1280 ms, plus the 2 from the title: 91 steps. */
    base = frames_shown();
    snprintf(script, sizeof script, "%d:m %d:enter %d:p %d:p %d:esc %d:m %d:esc %d:esc",
             base + 1, base + 2, base + 30, base + 50, base + 102, base + 103, base + 104, base + 106);
    gfxhost_keys(script);
    CHECK("a second time, with a pause: it ends with 0", starlane_main(0, 0) == 0);
    CHECK("...and the pause stopped the world: 91 steps, 1282 ms / 14", world_score() == 91);
    for (same = 1, i = base + 32; i < base + 49; i++)
        same = same && memcmp(gfxhost_frame(i), gfxhost_frame(base + 31), 64000) == 0;
    CHECK("...and the stars: the paused frames are all the same", same);
    CHECK("91 is not a new best: game over does not say NEW BEST",
          words_lit(base + 102, 100, C_CELL3) == 0);
    file_bytes("STARLANE.SAV", after, sizeof after);
    CHECK("...and the file is untouched, byte for byte", !strcmp(before, after));
    CHECK("M on the title shows a note at once", words_lit(base + 1, NOTE_Y, C_TEXT2) > 20);
    CHECK("...still there 58 frames (928 ms) later", words_lit(base + 59, NOTE_Y, C_TEXT2) > 20);
    CHECK("...gone after a second (frame 70: 1104 ms)", words_lit(base + 70, NOTE_Y, C_TEXT2) == 0);
    CHECK("M again on game over shows a note: a different one (on, not off)",
          words_lit(base + 103, NOTE_Y, C_TEXT2) > 20
          && words_lit(base + 103, NOTE_Y, C_TEXT2) != words_lit(base + 1, NOTE_Y, C_TEXT2));
    CHECK("...and sound is on again after the two", sound_enabled());

    /* A run left to itself: no arrows, so a rock ends it. Its seed is
     * the clock at Enter, which counts from gfx_open: 32 ms at frame 2,
     * as in the runs above. With seed 32 a craft that never moves is
     * hit at step 1134, with 1666 points (600 steps at 1 point and 533
     * at 2; the hit scores nothing): about frame 994. Then Esc at frame
     * 1100 goes from game over to the title, and Esc at 1102 leaves.
     * Had the run not ended by itself, the first Esc would end it, a
     * third would be needed, and world_over() would be 0. */
    base = frames_shown();
    snprintf(script, sizeof script, "%d:enter %d:esc %d:esc %d:esc",
             base + 2, base + 1100, base + 1102, base + 1104);
    gfxhost_keys(script);
    CHECK("a run with no arrows: it ends with 0", starlane_main(0, 0) == 0);
    CHECK("...the run was ended by a rock, with 1666 points, and two Escs were enough",
          world_over() && world_score() == 1666 && frames_shown() == base + 1102);
    CHECK("1666 beats 114: it is stored, and game over says NEW BEST",
          save_load("STARLANE.SAV") == 1666 && words_lit(base + 1050, 100, C_CELL3) > 20);
    /* The hit: the scene stays (the speed bar is lit, GAME OVER is not
     * there) for the crash, about 46 frames, then game over. */
    for (i = base + 900; i < base + 1100 && words_lit(i, 52, C_GOLD3) < 20; i++)
        ;
    CHECK("after the hit the scene stays: 30 frames before GAME OVER, the speed bar, and no GAME OVER",
          i < base + 1100 && words_lit(i - 30, 52, C_GOLD3) == 0 && bar_lit(i - 30) > 30 && bar_lit(i) == 0);
    {
        int shown = 0, hidden = 0, k, p, n;
        for (k = i - 40; k < i; k++) {
            const unsigned char *f = gfxhost_frame(k);
            for (n = 0, p = 0; p < 64000; p++)
                n += f[p] == C_HULLW;        /* the craft's edges: nothing else has it */
            shown += n > 5;
            hidden += n == 0;
        }
        CHECK("...with the craft flashing: shown in some frames of the crash, hidden in others",
              shown > 5 && hidden > 5);
    }
    snprintf(script, sizeof script, "%d:esc", frames_shown() + 1);
    gfxhost_keys(script);
    starlane_main(0, 0);
    CHECK("the next time, the title shows the best: more gold on its BEST line for 1666 than for 0",
          gold(frames_shown() - 1) > gold(1) + 50);

    return check_done();
}
