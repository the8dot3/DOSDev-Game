/* DRAW.H - putting the world on the screen.
 *
 * DRAW.C: a canvas, perspective, and a sprite drawn at any size.
 * STARS.C: the starfield. HUD.C: the scene, the score and the screens.
 *
 * MAIN.C needs only the last group: draw_start once, draw_step every
 * world step, and one draw_ function a frame, which draws a whole frame
 * into the layer's frame buffer for MAIN.C to show.
 */
#ifndef DRAW_H
#define DRAW_H
#include "FIXED.H"
#include "SPRITES.H"

/* Something to draw into: pixels, width by height, one palette index a
 * byte. pitch is how many bytes on the next row starts: the width, for
 * the screen. A canvas can be a window inside a bigger picture, with a
 * pitch larger than its width; the tests use that to put a border
 * round the screen and check that nothing is drawn on it. */
typedef struct {
    unsigned char *pixels;
    int width, height, pitch;
} Canvas;

/* A rectangle on the screen: its top left corner and its size. */
typedef struct {
    int x, y, w, h;
} Box;

/* The projection (DRAW.C says why these numbers). */
#define FOCAL     128             /* pixels per unit of x / z */
#define CENTRE_X  160             /* where the line of sight meets the screen */
#define CENTRE_Y  100
#define MIN_Z     fix_from_int(1) /* nearer than this, nothing is drawn */

Canvas screen_canvas(void);       /* the layer's frame buffer, after gfx_open */
int  project(Fixed x, Fixed y, Fixed z, Fixed w, Fixed h, Box *b);
int  depth_dim(Fixed z);          /* how much darker at depth z: 0 to 7 * COLOURS */
void sprite_draw(const Canvas *c, const Sprite *s, Box b, int dim);
extern long draw_pixels;          /* pixels the sprite loops went over: the work done */

/* STARS.C */
void stars_start(void);
void stars_step(Fixed speed);
void stars_draw(const Canvas *c);

/* HUD.C */
void draw_start(void);                 /* the palette and the stars (after gfx_open) */
void draw_step(Fixed speed);           /* a world step: the stars come by speed,
                                          and the animations' clock ticks */
void scene_draw(const Canvas *c, long beat);   /* the objects and the craft, far to near */
int  number_draw(const Canvas *c, int x, int y, long n, int scale,
                 const unsigned char *ink);   /* returns the width drawn */
int  number_width(long n, int scale);

void draw_title(long best);
void draw_playing(long score, long best, int paused);
void draw_crash(long score, long best);
void draw_over(long score, long best, int new_best);
void draw_note(const char *text);      /* a line of words over the screen */
#define NOTE_Y  188                    /* its row: below the craft's lowest */
#define BAR_Y   197                    /* the speed bar's first row, of 3 */

#endif
