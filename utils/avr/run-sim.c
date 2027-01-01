/*
 * Runs an atmega2560 test program built with sim.c, and exits with its result.
 *
 *   cc -O2 -o run-sim utils/avr/run-sim.c -lsimavr -lelf
 *   ./run-sim sofabtest
 *
 * The chip gets 64 KB of RAM instead of 8: on AVR the constants of the tests are in RAM.
 *
 * SPDX-License-Identifier: MIT
 */
#include <simavr/sim_avr.h>
#include <simavr/sim_elf.h>
#include <simavr/sim_io.h>
#include <stdint.h>
#include <stdio.h>

#define GPIOR0 0x3E
#define GPIOR1 0x4A
#define MAX_CYCLES 20000000000ull

static int result = -1;

static void on_output(struct avr_t *avr, avr_io_addr_t addr, uint8_t v, void *param)
{
    (void)avr; (void)addr; (void)param;
    putchar(v);
}

static void on_result(struct avr_t *avr, avr_io_addr_t addr, uint8_t v, void *param)
{
    (void)avr; (void)addr; (void)param;
    result = v;
}

int main(int argc, char **argv)
{
    static elf_firmware_t firmware;
    if (argc != 2 || elf_read_firmware(argv[1], &firmware) != 0)
    {
        fprintf(stderr, "usage: %s <elf file>\n", argv[0]);
        return 2;
    }
    avr_t *avr = avr_make_mcu_by_name("atmega2560");
    if (!avr) { fprintf(stderr, "simavr does not know the atmega2560\n"); return 2; }
    avr->ramend = 0xffff;
    avr_init(avr);
    avr_load_firmware(avr, &firmware);
    avr_register_io_write(avr, GPIOR0, on_output, NULL);
    avr_register_io_write(avr, GPIOR1, on_result, NULL);

    int state = cpu_Running;
    while (result < 0 && state != cpu_Done && state != cpu_Crashed && avr->cycle < MAX_CYCLES)
        state = avr_run(avr);
    fflush(stdout);
    if (result < 0) { fprintf(stderr, "the program did not finish (state %d)\n", state); return 2; }
    return result;
}
