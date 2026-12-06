#include <stdio.h>
#include "plc_harness.h"

static int failures = 0;
static int checks = 0;

#define CHECK(cond)                                                          \
    do {                                                                     \
        checks++;                                                            \
        if (!(cond)) {                                                       \
            failures++;                                                      \
            printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #cond);           \
        }                                                                    \
    } while (0)

static void start_conveyor(void) {
    press(IN_START, 200);
    plc_run_ms(3200);
}

static void feed_part(int transit_ms, int pickup_ms) {
    press(IN_ENTRY, 200);
    plc_run_ms(transit_ms);
    set_in(IN_END, 1);
    plc_run_ms(pickup_ms);
    set_in(IN_END, 0);
    plc_run_ms(200);
}

static int red_toggles_within(int ms) {
    int seen_on = 0;
    int seen_off = 0;
    for (int i = 0; i < ms / SCAN_MS; i++) {
        plc_scan();
        if (get_out(OUT_RED)) seen_on = 1; else seen_off = 1;
    }
    return seen_on && seen_off;
}

static void test_outputs_are_off_after_power_up(void) {
    plc_reset_runtime();
    plc_run_ms(1000);
    CHECK(!get_out(OUT_MOTOR));
    CHECK(!get_out(OUT_GREEN));
    CHECK(!get_out(OUT_RED));
    CHECK(!get_out(OUT_YELLOW));
}

static void test_motor_starts_after_warning_delay(void) {
    plc_reset_runtime();
    press(IN_START, 200);
    plc_run_ms(2600);
    CHECK(!get_out(OUT_MOTOR));
    plc_run_ms(600);
    CHECK(get_out(OUT_MOTOR));
    CHECK(get_out(OUT_GREEN));
}

static void test_yellow_lamp_flashes_during_start_delay(void) {
    plc_reset_runtime();
    press(IN_START, 200);
    int on = 0;
    int off = 0;
    for (int i = 0; i < 2000 / SCAN_MS; i++) {
        plc_scan();
        if (get_out(OUT_YELLOW)) on = 1; else off = 1;
    }
    CHECK(on && off);
}

static void test_stop_button_stops_and_does_not_restart(void) {
    plc_reset_runtime();
    start_conveyor();
    CHECK(get_out(OUT_MOTOR));
    set_in(IN_STOP, 0);
    plc_run_ms(100);
    CHECK(!get_out(OUT_MOTOR));
    set_in(IN_STOP, 1);
    plc_run_ms(4000);
    CHECK(!get_out(OUT_MOTOR));
}

static void test_start_ignored_while_stop_pressed(void) {
    plc_reset_runtime();
    set_in(IN_STOP, 0);
    press(IN_START, 200);
    plc_run_ms(4000);
    CHECK(!get_out(OUT_MOTOR));
}

static void test_motor_pauses_at_end_sensor_and_resumes(void) {
    plc_reset_runtime();
    start_conveyor();
    press(IN_ENTRY, 200);
    plc_run_ms(2000);
    set_in(IN_END, 1);
    plc_run_ms(100);
    CHECK(!get_out(OUT_MOTOR));
    plc_run_ms(3000);
    CHECK(!get_out(OUT_MOTOR));
    set_in(IN_END, 0);
    plc_run_ms(100);
    CHECK(get_out(OUT_MOTOR));
}

static void test_normal_part_flow_causes_no_fault(void) {
    plc_reset_runtime();
    start_conveyor();
    for (int i = 0; i < 3; i++) {
        feed_part(5000, 2000);
    }
    CHECK(get_out(OUT_MOTOR));
    CHECK(!red_toggles_within(2000));
}

static void test_pickup_timeout_raises_fault(void) {
    plc_reset_runtime();
    start_conveyor();
    set_in(IN_END, 1);
    plc_run_ms(9800);
    CHECK(!get_out(OUT_RED));
    plc_run_ms(400);
    CHECK(red_toggles_within(2000));
    CHECK(!get_out(OUT_MOTOR));
    set_in(IN_END, 0);
    plc_run_ms(500);
    CHECK(!get_out(OUT_MOTOR));
}

static void test_transit_timeout_raises_fault(void) {
    plc_reset_runtime();
    start_conveyor();
    press(IN_ENTRY, 200);
    plc_run_ms(19000);
    CHECK(get_out(OUT_MOTOR));
    plc_run_ms(1400);
    CHECK(!get_out(OUT_MOTOR));
    CHECK(red_toggles_within(2000));
}

static void test_transit_timer_runs_only_while_motor_runs(void) {
    plc_reset_runtime();
    start_conveyor();
    press(IN_ENTRY, 200);
    plc_run_ms(15000);
    set_in(IN_STOP, 0);
    plc_run_ms(30000);
    set_in(IN_STOP, 1);
    CHECK(!red_toggles_within(1000));
}

static void test_emergency_stop_latches_fault(void) {
    plc_reset_runtime();
    start_conveyor();
    set_in(IN_ESTOP_OK, 0);
    plc_run_ms(100);
    CHECK(!get_out(OUT_MOTOR));
    set_in(IN_ESTOP_OK, 1);
    plc_run_ms(500);
    CHECK(!get_out(OUT_MOTOR));
    CHECK(red_toggles_within(2000));
    press(IN_START, 200);
    plc_run_ms(4000);
    CHECK(!get_out(OUT_MOTOR));
}

static void test_reset_clears_fault_and_allows_restart(void) {
    plc_reset_runtime();
    start_conveyor();
    set_in(IN_ESTOP_OK, 0);
    plc_run_ms(200);
    set_in(IN_ESTOP_OK, 1);
    plc_run_ms(200);
    press(IN_RESET, 200);
    plc_run_ms(1000);
    CHECK(!red_toggles_within(2000));
    start_conveyor();
    CHECK(get_out(OUT_MOTOR));
}

static void test_reset_does_not_clear_fault_while_estop_pressed(void) {
    plc_reset_runtime();
    start_conveyor();
    set_in(IN_ESTOP_OK, 0);
    plc_run_ms(200);
    press(IN_RESET, 200);
    plc_run_ms(500);
    CHECK(red_toggles_within(2000));
}

static void test_batch_complete_stops_conveyor(void) {
    plc_reset_runtime();
    start_conveyor();
    for (int i = 0; i < 10; i++) {
        feed_part(3000, 1000);
    }
    plc_run_ms(500);
    CHECK(!get_out(OUT_MOTOR));
    CHECK(get_out(OUT_YELLOW));
    CHECK(!get_out(OUT_RED));
}

static void test_batch_blocks_start_until_reset(void) {
    plc_reset_runtime();
    start_conveyor();
    for (int i = 0; i < 10; i++) {
        feed_part(3000, 1000);
    }
    press(IN_START, 200);
    plc_run_ms(4000);
    CHECK(!get_out(OUT_MOTOR));
    CHECK(get_out(OUT_YELLOW));
    press(IN_RESET, 200);
    plc_run_ms(200);
    CHECK(!get_out(OUT_YELLOW));
    start_conveyor();
    CHECK(get_out(OUT_MOTOR));
}

static void test_batch_counter_restarts_after_reset(void) {
    plc_reset_runtime();
    start_conveyor();
    for (int i = 0; i < 10; i++) {
        feed_part(3000, 1000);
    }
    press(IN_RESET, 200);
    plc_run_ms(200);
    start_conveyor();
    for (int i = 0; i < 9; i++) {
        feed_part(3000, 1000);
    }
    plc_run_ms(500);
    CHECK(get_out(OUT_MOTOR));
    CHECK(!get_out(OUT_YELLOW));
    feed_part(3000, 1000);
    plc_run_ms(500);
    CHECK(!get_out(OUT_MOTOR));
    CHECK(get_out(OUT_YELLOW));
}

static void test_green_lamp_follows_motor(void) {
    plc_reset_runtime();
    for (int i = 0; i < 400; i++) {
        if (i == 10) set_in(IN_START, 1);
        if (i == 20) set_in(IN_START, 0);
        if (i == 250) set_in(IN_END, 1);
        if (i == 300) set_in(IN_END, 0);
        plc_scan();
        CHECK(get_out(OUT_GREEN) == get_out(OUT_MOTOR));
    }
}

int main(void) {
    test_outputs_are_off_after_power_up();
    test_motor_starts_after_warning_delay();
    test_yellow_lamp_flashes_during_start_delay();
    test_stop_button_stops_and_does_not_restart();
    test_start_ignored_while_stop_pressed();
    test_motor_pauses_at_end_sensor_and_resumes();
    test_normal_part_flow_causes_no_fault();
    test_pickup_timeout_raises_fault();
    test_transit_timeout_raises_fault();
    test_transit_timer_runs_only_while_motor_runs();
    test_emergency_stop_latches_fault();
    test_reset_clears_fault_and_allows_restart();
    test_reset_does_not_clear_fault_while_estop_pressed();
    test_batch_complete_stops_conveyor();
    test_batch_blocks_start_until_reset();
    test_batch_counter_restarts_after_reset();
    test_green_lamp_follows_motor();

    printf("%d checks, %d failures\n", checks, failures);
    return failures == 0 ? 0 : 1;
}
