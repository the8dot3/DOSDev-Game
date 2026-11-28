/* SPKHOST.H - the Linux tests' speaker: what tests/SPKHOST.C writes down.
 *
 * SOUND.C, built for the tests, includes tests/SPKHOST.C in place of the
 * real ports (as tests/GFXHOST.C stands in for the layer's screen). Each
 * call that would reach the speaker is written down here, with how many
 * steps sound_step had counted then, and so is each port write.
 */
#ifndef SPKHOST_H
#define SPKHOST_H

typedef struct {
    long step;
    int hz;                           /* 0 for "speaker off" */
} SpkCall;
#define SPK_KEPT 4096
extern SpkCall spk_calls[SPK_KEPT];   /* the first SPK_KEPT calls */
extern int spk_count;                 /* calls so far: set it to 0 to start again */
extern long spk_steps;                /* sound_step calls so far */

/* ...and each port write that spk_freq and spk_off make, in order. */
typedef struct {
    int port, value;
} SpkPort;
extern SpkPort spk_ports[SPK_KEPT];
extern int spk_port_count;            /* writes so far: set it to 0 to start again */
extern unsigned char spk_port61;      /* port 61h as the tests' "hardware" holds it */
extern int spk_trace_fd;              /* when not -1, each write also goes to this file */

#endif
