/* t_events.c - checks that MAIN.C starts the right tune on the right
 * world step, however many steps run in one frame.
 *
 * Lesson: world_events() tells only what happened in the last step.
 * MAIN.C runs up to 5 steps a frame, so it must look after every step;
 * looking once a frame would miss a cell collected in the frame's first
 * step. This test plays a real run (WORLD.C, seed 298, the craft swung
 * left and right every 60 steps) twice: first a step at a time, writing
 * down the steps on which a cell was collected, the lane sped up, and
 * the rock hit; then through MAIN.C's run_steps, 5 steps (and then 3) a
 * call, as frames do. The speaker's record (SOUND.C's test build) must
 * show each tune's first note on exactly those steps.
 *
 * MAIN.C is included, with its main() renamed, as in t_main.c.
 */
#include <string.h>
#include "check.h"
#define main starlane_main
#include "../MAIN.C"
#include "SPKHOST.H"
#undef main

#define SEED 298
#define MOST 3000

/* The keys for step k (from 1): left for 60 steps, right for 60. */
static Input keys(long k)
{
    Input in = { 0, 0, 0, 0 };
    in.left = (int)(k / 60 % 2);
    in.right = !in.left;
    return in;
}

/* The tune each step should start (-1: none), a step at a time. */
static int want[MOST + 1];

/* The first note of each tune; the test needs each to be one that no
 * other tune's notes use, so that it marks the tune's start. */
static int starts(int hz)
{
    int t;
    for (t = 0; t < TUNES; t++)
        if (tunes[t][0].hz == hz)
            return t;
    return -1;
}

int main(void)
{
    long k, last = 0;
    int i, j, t, group, cells = 0, levels = 0, hits = 0, unique = 1, same;
    char msg[160];

    printf("Tunes on the steps of their events (MAIN.C, WORLD.C, SOUND.C)\n");
    for (t = 0; t < TUNES; t++)
        for (i = 0; i < TUNES; i++)
            for (j = 0; tunes[i][j].steps; j++)
                if ((i != t || j != 0) && tunes[i][j].hz == tunes[t][0].hz)
                    unique = 0;
    CHECK("each tune's first note is used nowhere else, so it marks the start", unique);

    /* 1. A step at a time, straight from the world. */
    world_start(SEED);
    for (k = 1; k <= MOST && !world_over(); k++) {
        Input in = keys(k);
        int e;
        world_step(&in);
        e = world_events();
        want[k] = e & EVENT_HIT ? TUNE_HIT : e & EVENT_LEVEL ? TUNE_LEVEL : e & EVENT_CELL ? TUNE_CELL : -1;
        cells += want[k] == TUNE_CELL;
        levels += want[k] == TUNE_LEVEL;
        hits += want[k] == TUNE_HIT;
        last = k;
    }
    snprintf(msg, sizeof msg, "the run: %d cells, %d level up, ended by a rock at step %ld",
             cells, levels, last);
    CHECK(msg, cells >= 1 && levels >= 1 && hits == 1 && want[last] == TUNE_HIT);
    CHECK("...with a cell on step 242 and the level on step 601, neither the last step of a frame",
          want[242] == TUNE_CELL && want[601] == TUNE_LEVEL);

    /* 2. Through run_steps, as frames of 5 and of 3 steps. */
    for (group = 5; group >= 3; group -= 2) {
        int state = PLAYING;
        world_start(SEED);
        sound_init();
        sound_on(1);
        best = 1L << 30;             /* no new best: nothing is written */
        spk_count = 0;
        spk_steps = 0;
        for (k = 0; state == PLAYING && k < MOST; k += group) {
            Input in = keys(k + 1);  /* the same for the whole frame: 60 is 5 x 12 and 3 x 20 */
            state = run_steps(state, group, &in);
        }
        for (same = 1, k = 1; k <= last; k++) {
            int found = -1;
            /* A tune started in step k is written down with the steps
             * counted before that step's sound_step: k - 1. */
            for (i = 0; i < spk_count && i < SPK_KEPT; i++)
                if (spk_calls[i].step == k - 1 && (t = starts(spk_calls[i].hz)) >= 0)
                    found = t;
            if (found != want[k]) {
                printf("        step %ld: tune %d started, %d wanted\n", k, found, want[k]);
                same = 0;
            }
        }
        snprintf(msg, sizeof msg, "%d steps a frame: every tune starts on its event's step, "
                 "and no other", group);
        CHECK(msg, same && spk_count < SPK_KEPT);
        CHECK("...and the run ended where it did, a step at a time", state == CRASH && world_over());
        sound_done();
    }

    /* 3. The best is written once, after the steps, not inside them. */
    world_start(SEED);
    sound_init();
    best = 0;
    save_path(save_file, sizeof save_file, 0);
    remove("STARLANE.SAV");
    {
        int state = PLAYING;
        Input in = { 0, 0, 0, 0 };
        for (k = 0; state == PLAYING && k < MOST; k += 5)
            state = run_steps(state, 5, &in);
        CHECK("a run that ends with a new best: run_steps writes no file, it only marks the best as due",
              state == CRASH && new_best && store_due && !fopen("STARLANE.SAV", "rb"));
        keep_best();
        CHECK("...and keep_best, after the steps, writes it once",
              save_load("STARLANE.SAV") == world_score() && !store_due);
    }

    /* 4. After a hit: the scene stays, the craft flashing, for as long
     * as the hit tune lasts; then game over. Enter does nothing then;
     * Esc goes straight to game over. */
    {
        int state = PLAYING, len = 0, ok = 1;
        Input in = { 0, 0, 0, 0 };
        for (i = 0; tunes[TUNE_HIT][i].steps; i++)
            len += tunes[TUNE_HIT][i].steps;
        world_start(SEED);
        best = 1L << 30;
        while (state == PLAYING)
            state = run_steps(state, 1, &in);
        for (i = 1; i < len; i++) {
            state = run_steps(state, 1, &in);
            ok = ok && state == CRASH;
        }
        CHECK("after a hit, the crash lasts as long as the hit tune (52 steps): still the scene 51 steps on",
              len == 52 && CRASH_STEPS == len && ok);
        state = run_steps(state, 1, &in);
        CHECK("...and game over comes on the 52nd step", state == OVER);
        CHECK("during the crash Enter does nothing, and Esc goes straight to game over",
              on_key(CRASH, GFX_ENTER, &ok) == CRASH && on_key(CRASH, GFX_ESC, &ok) == OVER);
    }
    sound_done();
    return check_done();
}
