#ifndef HARNESS_H
#define HARNESS_H

#include "iec_types_all.h"
#include "iec_std_lib.h"

TIME __CURRENT_TIME;

extern unsigned long long common_ticktime__;
void config_init__(void);
void config_run__(unsigned long tick);

static BOOL io_in[6];
static BOOL io_out[4];

BOOL *__IX0_0 = &io_in[0];
BOOL *__IX0_1 = &io_in[1];
BOOL *__IX0_2 = &io_in[2];
BOOL *__IX0_3 = &io_in[3];
BOOL *__IX0_4 = &io_in[4];
BOOL *__IX0_5 = &io_in[5];
BOOL *__QX0_0 = &io_out[0];
BOOL *__QX0_1 = &io_out[1];
BOOL *__QX0_2 = &io_out[2];
BOOL *__QX0_3 = &io_out[3];

#define SCAN_MS 20

enum { IN_START, IN_STOP, IN_ESTOP_OK, IN_ENTRY, IN_END, IN_RESET };
enum { OUT_MOTOR, OUT_GREEN, OUT_RED, OUT_YELLOW };

static unsigned long plc_tick = 0;

static void plc_scan(void) {
    long long ns = (long long)plc_tick * (long long)common_ticktime__;
    __CURRENT_TIME.tv_sec = ns / 1000000000LL;
    __CURRENT_TIME.tv_nsec = (int32_t)(ns % 1000000000LL);
    config_run__(plc_tick);
    plc_tick++;
}

static void plc_run_ms(int ms) {
    for (int i = 0; i < ms / SCAN_MS; i++) {
        plc_scan();
    }
}

static void plc_reset_runtime(void) {
    for (int i = 0; i < 6; i++) io_in[i] = 0;
    for (int i = 0; i < 4; i++) io_out[i] = 0;
    plc_tick = 0;
    config_init__();
    io_in[IN_STOP] = 1;
    io_in[IN_ESTOP_OK] = 1;
}

static void set_in(int index, int value) { io_in[index] = value ? 1 : 0; }

static int get_out(int index) { return io_out[index] ? 1 : 0; }

static void press(int index, int ms) {
    set_in(index, 1);
    plc_run_ms(ms);
    set_in(index, 0);
}

#endif
