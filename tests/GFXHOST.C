/* Test back end for GFX.C: draws into memory, on Linux. tests/test-gfx.sh
 * builds a copy of a template's GFX.C with its back end (the lines from
 * "#if defined(GFX_SDL3)" to the "#endif" marked GFX_SDL3) replaced by
 * this file, so everything else in GFX.C is tested as it is.
 *
 * It has the six functions each back end has, and for the tests (see
 * check.h): a key script, a frame count after which Esc is held, a copy
 * of every frame shown (and at depth 8 of the palette it was shown in), a clock that moves 16 ms a frame, a way to make
 * opening the mode fail, and counts of the times it was closed and a
 * colour register was set. */
#include <stdio.h>
#include <unistd.h>

#define HOST_KEPT (128L << 20)       /* bytes of frames kept, at most */
static int host_shown;               /* frames shown so far */
static int host_last = -1;           /* after this many, Esc (-1: never) */
static void *host_frames[100000];
static unsigned char *host_palettes[100000];
static unsigned char host_palette[256][3];   /* the palette as it is now */
static long host_kept_bytes;
static struct { int from, to, key; } host_script[64];
static int host_steps;
int gfxhost_width, gfxhost_height;  /* the size of the last frame shown */
const char *gfxhost_fail;            /* not 0: mode_open fails with this */
int gfxhost_closes;                  /* mode_close calls so far */
int gfxhost_palette_sets;            /* palette_set calls so far */
int gfxhost_close_fd = -1;           /* not -1: mode_close writes a 'c' to it */

void gfxhost_frames(int n) { host_last = n; }

const void *gfxhost_frame(int i)
{
    return i >= 0 && i < host_shown && i < 100000 ? host_frames[i] : 0;
}

const unsigned char *gfxhost_palette(int i)
{
    return i >= 0 && i < host_shown && i < 100000 ? host_palettes[i] : 0;
}

static int host_key_named(const char *name)
{
    static const struct { const char *name; int key; } names[] = {
        { "left", GFX_LEFT }, { "right", GFX_RIGHT }, { "up", GFX_UP }, { "down", GFX_DOWN },
        { "space", GFX_SPACE }, { "esc", GFX_ESC }, { "enter", GFX_ENTER },
    };
    unsigned i;
    for (i = 0; i < sizeof names / sizeof names[0]; i++)
        if (!strcmp(name, names[i].name))
            return names[i].key;
    if (name[0] && !name[1] && ((name[0] >= 'a' && name[0] <= 'z') || (name[0] >= '0' && name[0] <= '9')))
        return name[0] >= 'a' ? name[0] - 32 : name[0];
    fprintf(stderr, "gfxhost: no key called \"%s\"\n", name);
    exit(2);
}

/* "N:KEY" holds KEY during frame N (frames count from 0: frame N is the
 * one drawn after N calls of gfx_show); "N-M:KEY" from frame N to M.
 * Steps are separated by spaces. KEY: left right up down space esc
 * enter, or a letter or digit. */
void gfxhost_keys(const char *script)
{
    char name[16];
    int from, to, used;
    host_steps = 0;
    while (sscanf(script, " %d%n", &from, &used) == 1) {
        script += used;
        to = from;
        if (*script == '-' && sscanf(script + 1, "%d%n", &to, &used) == 1)
            script += used + 1;
        if (*script != ':' || sscanf(script + 1, "%15[a-z0-9]%n", name, &used) != 1 || host_steps == 64) {
            fprintf(stderr, "gfxhost: can't read the key script at \"%s\"\n", script);
            exit(2);
        }
        script += used + 1;
        host_script[host_steps].from = from;
        host_script[host_steps].to = to;
        host_script[host_steps++].key = host_key_named(name);
    }
}

static void frame_show(void)
{
    long size = (long)gfx_width * gfx_height * (depth / 8);
    if (host_shown < 100000 && host_kept_bytes + size <= HOST_KEPT
        && (host_frames[host_shown] = malloc(size)) != 0) {
        memcpy(host_frames[host_shown], gfx_pixels8 ? (void *)gfx_pixels8 : (void *)gfx_pixels32, size);
        host_kept_bytes += size;
        if (gfx_pixels8 && (host_palettes[host_shown] = malloc(sizeof host_palette)) != 0)
            memcpy(host_palettes[host_shown], host_palette, sizeof host_palette);
    }
    gfxhost_width = gfx_width;
    gfxhost_height = gfx_height;
    host_shown++;
    if (host_shown > (host_last < 0 ? 0 : host_last) + 10000) {
        fprintf(stderr, "gfxhost: %d frames, and the program hasn't left\n", host_shown);
        exit(3);
    }
}

static void palette_set(int index, int r, int g, int b)
{
    gfxhost_palette_sets++;
    host_palette[index][0] = (unsigned char)r;
    host_palette[index][1] = (unsigned char)g;
    host_palette[index][2] = (unsigned char)b;
}

/* The keys held for the next frame: those the script names for it, and
 * Esc once the frame count is reached. */
static void keys_read(void)
{
    unsigned char want[GFX_KEYS] = { 0 };
    int i;
    for (i = 0; i < host_steps; i++)
        if (host_shown >= host_script[i].from && host_shown <= host_script[i].to)
            want[host_script[i].key] = 1;
    if (host_last >= 0 && host_shown >= host_last)
        want[GFX_ESC] = 1;
    for (i = 1; i < GFX_KEYS; i++)
        if (want[i] != held[i])
            key_event(i, want[i]);
}

static const char *mode_open(int width, int height, int bits)
{
    (void)width; (void)height; (void)bits;
    if (gfxhost_fail)
        return gfxhost_fail;
    keys_read();                     /* the keys of frame 0 */
    return 0;
}

static unsigned long clock_ms(void) { return 16UL * host_shown; }

static void mode_close(void)
{
    gfxhost_closes++;
    if (gfxhost_close_fd >= 0 && write(gfxhost_close_fd, "c", 1) != 1)
        exit(4);
}
