#include <stdio.h>
#include "../test/plc_harness.h"

typedef struct {
    double from;
    double to;
} Window;

static int inside(const Window *w, int count, double t) {
    for (int i = 0; i < count; i++) {
        if (t >= w[i].from && t < w[i].to) return 1;
    }
    return 0;
}

int main(void) {
    const Window start[] = {{2.0, 2.4}, {82.0, 82.4}, {110.0, 110.4}};
    const Window reset[] = {{78.0, 78.4}, {107.0, 107.4}};
    const Window estop_pressed[] = {{100.0, 105.0}};
    const Window entry[] = {{8.0, 8.4}, {20.0, 20.4}, {32.0, 32.4}, {50.0, 50.4},
                            {90.0, 90.4}, {118.0, 118.4}, {128.0, 128.4}};
    const Window end[] = {{12.0, 15.0}, {24.0, 26.0}, {36.0, 38.0},
                          {94.0, 96.0}, {122.0, 124.0}, {132.0, 160.0}};

    const double duration = 150.0;

    plc_reset_runtime();

    printf("time_s,start,estop_pressed,entry,end,reset,motor,green,red,yellow\n");
    for (int i = 0; i * SCAN_MS <= duration * 1000.0; i++) {
        double t = i * SCAN_MS / 1000.0;

        set_in(IN_START, inside(start, 3, t));
        set_in(IN_RESET, inside(reset, 2, t));
        set_in(IN_ESTOP_OK, !inside(estop_pressed, 1, t));
        set_in(IN_ENTRY, inside(entry, 7, t));
        set_in(IN_END, inside(end, 6, t));

        plc_scan();

        if (i % 5 == 0) {
            printf("%.2f,%d,%d,%d,%d,%d,%d,%d,%d,%d\n", t,
                   io_in[IN_START], !io_in[IN_ESTOP_OK], io_in[IN_ENTRY],
                   io_in[IN_END], io_in[IN_RESET], get_out(OUT_MOTOR),
                   get_out(OUT_GREEN), get_out(OUT_RED), get_out(OUT_YELLOW));
        }
    }
    return 0;
}
