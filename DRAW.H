/* DRAW.H - what DRAW.C draws: the starfield and the three screens.
 *
 * The stars move in world steps (stars_step), like everything that moves,
 * and are drawn once a frame by whichever draw_ function fits the state.
 * Each draw_ function draws a whole frame into the frame buffer; MAIN.C
 * then shows it.
 */
#ifndef DRAW_H
#define DRAW_H
#include "FIXED.H"

void draw_start(void);                    /* set up the stars (after gfx_open) */
void stars_step(Fixed speed);             /* every star comes nearer by speed */

void draw_title(void);
void draw_playing(long score, int paused);
void draw_over(long score);

#endif
