/*
 * Runs a test program in simavr (see run-sim.c): stdout goes to GPIOR0, one byte at a
 * time, and the result of main() to GPIOR1. Link with -Wl,--wrap=main.
 *
 * SPDX-License-Identifier: MIT
 */
#include <avr/io.h>
#include <stdio.h>

int __real_main(void);
int __wrap_main(void);

static int put(char c, FILE *stream)
{
    (void)stream;
    GPIOR0 = (uint8_t)c;
    return 0;
}

int __wrap_main(void)
{
    static FILE out;
    fdev_setup_stream(&out, put, NULL, _FDEV_SETUP_WRITE);
    stdout = &out;
    GPIOR1 = __real_main() != 0;
    return 0;
}
