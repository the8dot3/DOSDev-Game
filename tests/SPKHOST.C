/* SPKHOST.C - the speaker, for the Linux tests: nothing sounds, and
 * everything is written down (SPKHOST.H says what).
 *
 * SOUND.C includes this file in its test build, in place of the real
 * ports, so these functions are SOUND.C's own: spk_out and spk_in, a
 * port write and read; spk_note, told each note the speaker would sound
 * (0 for off); and spk_tick, told of each step. Port 61h is a byte the
 * tests can set, so they can see that its other bits are kept.
 */
#include <unistd.h>
#include "SPKHOST.H"

SpkCall spk_calls[SPK_KEPT];
int spk_count;
long spk_steps;
SpkPort spk_ports[SPK_KEPT];
int spk_port_count;
unsigned char spk_port61;
int spk_trace_fd = -1;

static void spk_note(int hz)
{
    if (spk_count >= 0 && spk_count < SPK_KEPT) {
        spk_calls[spk_count].step = spk_steps;
        spk_calls[spk_count].hz = hz;
    }
    spk_count++;
}

static void spk_tick(void) { spk_steps++; }

static void spk_out(int port, int value)
{
    unsigned char b[2];
    if (spk_port_count >= 0 && spk_port_count < SPK_KEPT) {
        spk_ports[spk_port_count].port = port;
        spk_ports[spk_port_count].value = value & 0xff;
    }
    spk_port_count++;
    if (port == 0x61)
        spk_port61 = (unsigned char)value;
    if (spk_trace_fd >= 0) {           /* for a test whose child may crash */
        b[0] = (unsigned char)port;
        b[1] = (unsigned char)value;
        if (write(spk_trace_fd, b, 2) != 2)
            spk_trace_fd = -1;
    }
}

static int spk_in(int port) { return port == 0x61 ? spk_port61 : 0xff; }
