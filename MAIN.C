/* MAIN.C - Starlane's game loop, its clock, and the game as three states.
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
 * milliseconds, so the step is rounded to 14: 71.4 steps a second, 2%
 * more. Nobody can see the difference; what matters is that it is fixed.
 *
 * At most 5 steps a frame: if the PC stalls (a disk spins up, a window
 * is dragged), the bank fills, and paying it all back at once would run
 * the world for many steps with nothing drawn, which looks like a freeze
 * and makes the next frame slower still. So the loop runs 5 and lets the
 * rest go: after a stall the game is a little behind the clock, not stuck.
 *
 * Lesson 3: states. The game is on one of three screens: the title, a
 * run being played, or game over. Each reads the keys in its own way and
 * draws its own picture. A variable says which one we are in, and a
 * key or an event moves it to another: that is a state machine.
 *
 *   TITLE   --Enter-->  PLAYING  --Esc, or the run ends-->  OVER
 *   TITLE   --Esc-->    leave    OVER  --Enter or Esc-->    TITLE
 *
 * Keys on every screen: F shows the frame time. While playing: P
 * pauses, and the arrows held are handed to the world each step as an
 * Input, to steer the craft.
 */
#include <stdio.h>
#include "GFX.H"
#include "FIXED.H"
#include "WORLD.H"
#include "DRAW.H"

#define MAX_STEPS   5                    /* world steps a frame, at most */
#define SKY_SPEED   (FIX_ONE * 3)        /* how fast the stars come, but in a run */

/* The states, as names for 0, 1, 2 and 3. LEAVE ends the loop. */
enum { TITLE, PLAYING, OVER, LEAVE };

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

/* What a key pressed does, which depends on the state we are in.
 * Returns the state to be in next. */
static int on_key(int state, int key, int *paused)
{
    switch (state) {
    case TITLE:
        if (key == GFX_ENTER) {
            /* A new run. Its seed is the clock: each run differs, and
             * a test can still give the world a seed of its own. */
            world_start((unsigned)gfx_ms());
            *paused = 0;
            return PLAYING;
        }
        if (key == GFX_ESC)
            return LEAVE;
        break;
    case PLAYING:
        if (key == 'P')
            *paused = !*paused;
        if (key == GFX_ESC) {
            *paused = 0;
            return OVER;
        }
        break;
    case OVER:
        if (key == GFX_ENTER || key == GFX_ESC)
            return TITLE;
        break;
    }
    return state;
}

int main(int argc, char *argv[])   /* in this form: SDL3 needs it */
{
    int state = TITLE, paused = 0, readout = 0, steps, key;
    unsigned long bank = 0, last, now;
    long best = 0;          /* the best score: Task 4 loads and saves it */
    Input in;
    (void)argc; (void)argv;

    /* Set up: 320x200 in 256 colours (depth 8), the palette and the stars. */
    if (!gfx_open(320, 200, 8)) {
        printf("STARLANE: %s\n", gfx_error());
        return 1;
    }
    draw_start();
    last = gfx_ms();

    while (state != LEAVE) {
        /* 1. Read the input. Keys pressed since the last frame, one at a
         * time, in order; then the keys held now, for the world. */
        while (state != LEAVE && (key = gfx_pressed()) != 0) {
            if (key == 'F')
                gfx_frame_time(readout = !readout);
            else
                state = on_key(state, key, &paused);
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

        /* 3. Move the world on, one fixed step at a time. The stars
         * move on every screen; the world only during a run. In a run
         * the stars come at the lane's speed, as the rocks do, so they
         * speed up with it. */
        while (steps-- > 0) {
            if (state == PLAYING) {
                world_step(&in);
                if (world_over())
                    state = OVER;
            }
            draw_step(state == PLAYING ? world_speed() : SKY_SPEED);
        }

        /* 4. Draw the frame for the state we are in, once, however
         * many steps ran; then show it. */
        if (state == TITLE)
            draw_title(best);
        else if (state == PLAYING)
            draw_playing(world_score(), best, paused);
        else
            draw_over(world_score(), best, 0);   /* 0: not a new best (Task 4) */
        gfx_show();
    }

    gfx_close();
    return 0;
}
