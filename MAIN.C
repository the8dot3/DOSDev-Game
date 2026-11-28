/* MAIN.C - Starlane's game loop, its clock, and the game as states.
 *
 * Lesson 1: the game loop. Every game is one loop that goes round once a
 * frame: read the keys, move the world on, draw it, show it. Read this
 * file's main() from top to bottom and you have seen all of Starlane;
 * the other files fill in the steps.
 *
 * Lesson 2: fixed time steps. A fast PC goes round the loop more often
 * than a slow one. If the world moved a set amount each frame, the game
 * would run fast on one and slow on the other. So the loop asks the
 * clock how long the last frame took and puts that time in a bank. Then
 * it moves the world in steps of exactly 14 ms of game time, as many as
 * the bank pays for, and keeps what is left over for the next frame. On
 * a fast PC most frames run one step or none; on a slow one, two or
 * three. Either way the world moves 71 steps a second, and every step is
 * the same sum, so a run plays the same on any PC (and in the tests).
 *
 * Why 14 ms? The VGA shows 70 pictures a second, and the plan was a step
 * of 1/70 s: 14.29 ms. The layer's clock (gfx_ms) counts whole
 * milliseconds. An exact 1/70 s step could still be had (bank the
 * milliseconds times 70 and pay 1000 for a step), but a step of a whole
 * number of milliseconds keeps the bank to one subtraction a step, with
 * nothing to explain. That is a choice, and it costs little: 14 ms is
 * 71.4 steps a second, 2% more than 70. Nobody can see the difference;
 * what matters is that it is fixed.
 *
 * At most 5 steps a frame: if the PC stalls (a disk spins up, a window
 * is dragged), the bank fills, and paying it all back at once would run
 * the world for many steps with nothing drawn, which looks like a freeze
 * and makes the next frame slower still. So the loop runs 5 and lets the
 * rest go: after a stall the game is a little behind the clock, not stuck.
 *
 * Lesson 3: states. The game is on one of three screens: the title, a
 * run being played, or game over, with a short crash between a hit and
 * game over. Each reads the keys in its own way and draws its own
 * picture. A variable says which one we are in, and a
 * key or an event moves it to another: that is a state machine.
 *
 *   TITLE   --Enter-->  PLAYING  --a rock-->  CRASH  --52 steps, or Esc-->  OVER
 *   TITLE   --Esc-->    leave    PLAYING  --Esc-->  OVER
 *   OVER    --Enter or Esc-->    TITLE
 *
 * Keys on every screen: F shows the frame time, M turns the sound off
 * and on. While playing: P pauses, and the arrows held are handed to the
 * world each step as an Input, to steer the craft.
 *
 * Lesson 4: events, and what a run leaves behind. The world says what
 * happened in each step (world_events: a cell, a faster lane, a hit),
 * and the loop answers with a tune (SOUND.C). When a run ends its score
 * is compared with the best, and a new best is kept in a file (SAVE.C),
 * so it is there the next time the game starts. The file is written
 * once, after the frame's steps, never in the middle of them: a slow
 * disk then delays one frame, not the world.
 */
#include <stdio.h>
#include "GFX.H"
#include "FIXED.H"
#include "WORLD.H"
#include "DRAW.H"
#include "SOUND.H"
#include "SAVE.H"

#define MAX_STEPS   5                    /* world steps a frame, at most */
#define SKY_SPEED   (FIX_ONE * 3)        /* how fast the stars come, except in a run */
#define CRASH_STEPS 52                   /* the crash lasts as long as the hit tune */
#define NOTE_MS     1000                 /* how long "Sound on" or "off" shows */

/* The states, as names for 0 to 4. LEAVE ends the loop. CRASH is the
 * moment after a hit: the scene stays, still, with the craft flashing,
 * for as long as the hit tune lasts, so the player sees what hit them. */
enum { TITLE, PLAYING, CRASH, OVER, LEAVE };
static int crash_left;                   /* steps of the crash still to come */

/* The best score, where it is kept, and whether the last run beat it. */
static long best;
static int new_best, store_due;          /* store_due: best not yet written */
static int paused;                       /* 1 while P holds a run still */
static char save_file[260];

/* The step bank. ms is the time since the last frame. It goes into the
 * bank; then each 14 ms in the bank buys one step, up to MAX_STEPS.
 * Returns how many steps to run now. Less than 14 ms stays in the bank:
 * two frames of 7 ms make one step between them. Past the cap, the whole
 * steps left are dropped and only the part of a step is kept (for any
 * frame under the cap, that is all there is anyway). */
static int steps_due(unsigned long *bank, unsigned long ms)
{
    int steps = 0;
    *bank += ms;
    while (*bank >= WORLD_STEP_MS && steps < MAX_STEPS) {
        *bank -= WORLD_STEP_MS;
        steps++;
    }
    *bank %= WORLD_STEP_MS;
    return steps;
}

/* A run has ended, by a rock or by Esc: the falling tone, in place of
 * any tune playing, and the score against the best. A new best is
 * marked to be stored, by keep_best, once the frame's steps are done. */
static void run_over(void)
{
    sound_play(tunes[TUNE_HIT]);
    new_best = world_score() > best;
    if (new_best) {
        best = world_score();
        store_due = 1;
    }
}

/* Write the best, if a run has just set one. If it can't be written (a
 * full disk, a read-only folder), the game goes on with it in memory:
 * that is not the player's problem. */
static void keep_best(void)
{
    if (store_due)
        save_store(save_file, best);
    store_due = 0;
}

/* Pause or go on: the world (no time is banked while paused) and the
 * tune wait together. */
static void set_paused(int on)
{
    paused = on;
    sound_pause(on);
}

/* What a key pressed does, which depends on the state we are in.
 * Returns the state to be in next. */
static int on_key(int state, int key)
{
    switch (state) {
    case TITLE:
        if (key == GFX_ENTER) {
            /* A new run. Its seed is the clock: each run differs, and
             * a test can still give the world a seed of its own. */
            world_start((unsigned)gfx_ms());
            set_paused(0);
            sound_play(tunes[TUNE_TICK]);
            return PLAYING;
        }
        if (key == GFX_ESC)
            return LEAVE;
        break;
    case PLAYING:
        if (key == 'P')
            set_paused(!paused);
        if (key == GFX_ESC) {
            set_paused(0);
            run_over();
            return OVER;
        }
        break;
    case CRASH:                          /* Enter waits; Esc need not */
        if (key == GFX_ESC)
            return OVER;
        break;
    case OVER:
        if (key == GFX_ENTER || key == GFX_ESC)
            return TITLE;
        break;
    }
    return state;
}

/* Move everything on by steps world steps, in the state given; returns
 * the state after them. The world only moves during a run; the stars and
 * the tune on every screen. In a run the stars come at the lane's speed,
 * as the rocks do, so they speed up with it; in the crash they stop, and
 * the steps count it down.
 *
 * world_events() tells what happened in the last step only, so it is
 * read after each step, not once for the frame: with 3 steps in a
 * frame, a cell collected in the first would be missed. Then the tune
 * moves on by the step (sound_step); one this step started does not
 * count it (SOUND.C, lesson 3). */
static int run_steps(int state, int steps, const Input *in)
{
    int e;
    while (steps-- > 0) {
        e = 0;
        if (state == CRASH && --crash_left <= 0)
            state = OVER;                /* the hit tune has ended */
        if (state == PLAYING) {
            world_step(in);
            e = world_events();
        }
        if (e & EVENT_HIT) {
            run_over();
            state = CRASH;
            crash_left = CRASH_STEPS;
        } else if (e & EVENT_LEVEL) {
            sound_play(tunes[TUNE_LEVEL]);
        } else if (e & EVENT_CELL) {
            sound_play(tunes[TUNE_CELL]);
        }
        sound_step();
        draw_step(state == PLAYING ? world_speed() : state == CRASH ? 0 : SKY_SPEED);
    }
    return state;
}

int main(int argc, char *argv[])   /* in this form: SDL3 needs it */
{
    int state = TITLE, readout = 0, steps, key;
    unsigned long bank = 0, last, now, note_until = 0;
    Input in;

    /* The best score, from STARLANE.SAV beside the program. */
    save_path(save_file, sizeof save_file, argc > 0 && argv ? argv[0] : 0);
    best = save_load(save_file);
    new_best = store_due = paused = 0;

    /* Set up: 320x200 in 256 colours (depth 8), the palette and the
     * stars; then the speaker, after the screen (SOUND.C says why). */
    if (!gfx_open(320, 200, 8)) {
        printf("STARLANE: %s\n", gfx_error());
        return 1;
    }
    draw_start();
    sound_init();
    last = gfx_ms();

    while (state != LEAVE) {
        /* 1. Read the input. Keys pressed since the last frame, one at a
         * time, in order; then the keys held now, for the world. */
        while (state != LEAVE && (key = gfx_pressed()) != 0) {
            if (key == 'F') {
                gfx_frame_time(readout = !readout);
            } else if (key == 'M') {
                sound_on(!sound_enabled());
                note_until = gfx_ms() + NOTE_MS;
            } else {
                state = on_key(state, key);
            }
        }
        if (state == LEAVE)
            break;
        in.left  = gfx_key(GFX_LEFT);
        in.right = gfx_key(GFX_RIGHT);
        in.up    = gfx_key(GFX_UP);
        in.down  = gfx_key(GFX_DOWN);

        /* 2. Measure the last frame and bank it. While paused the time
         * still passes, but nothing is banked, so nothing moves. */
        now = gfx_ms();
        steps = steps_due(&bank, paused ? 0 : now - last);
        last = now;

        /* 3. Move the world on, one fixed step at a time; then, if a run
         * ended with a new best, write it, outside the steps. */
        state = run_steps(state, steps, &in);
        keep_best();

        /* 4. Draw the frame for the state we are in, once, however
         * many steps ran; then show it. */
        if (state == TITLE)
            draw_title(best);
        else if (state == PLAYING)
            draw_playing(world_score(), best, paused);
        else if (state == CRASH)
            draw_crash(world_score(), best);
        else
            draw_over(world_score(), best, new_best);
        if (now < note_until)
            draw_note(sound_enabled() ? "Sound on" : "Sound off");
        gfx_show();
    }

    sound_done();       /* the reverse of the set-up: the speaker, then the screen */
    gfx_close();
    return 0;
}
