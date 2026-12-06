# Requirements: Conveyor PLC

Each requirement is linked to the tests that check it.

| ID | Topic | Requirement | Tests |
| --- | --- | --- | --- |
| R01 | Power-up | All outputs are off after power-up. | `test_outputs_are_off_after_power_up` |
| R02 | Start warning | After the start button the yellow lamp flashes for 3 s and then the motor runs. | `test_motor_starts_after_warning_delay`<br>`test_yellow_lamp_flashes_during_start_delay` |
| R03 | Stop | The stop button switches the motor off and the conveyor does not restart by itself. Start is ignored while stop is pressed. | `test_stop_button_stops_and_does_not_restart`<br>`test_start_ignored_while_stop_pressed` |
| R04 | Pick-up pause | The motor pauses while a part is at the end sensor and continues when it is removed. | `test_motor_pauses_at_end_sensor_and_resumes` |
| R05 | Normal flow | Parts that arrive in time cause no fault. | `test_normal_part_flow_causes_no_fault` |
| R06 | Pick-up timeout | A part that stays at the end sensor for more than 10 s causes a fault. | `test_pickup_timeout_raises_fault` |
| R07 | Transit timeout | A part that does not reach the end sensor within 20 s of motor running time causes a fault. The timer does not count while the motor is stopped. | `test_transit_timeout_raises_fault`<br>`test_transit_timer_runs_only_while_motor_runs` |
| R08 | Emergency stop | The emergency stop latches a fault that stays after the button is released, and start is blocked. | `test_emergency_stop_latches_fault` |
| R09 | Reset | Reset clears the faults, but not while the emergency stop is still active. | `test_reset_clears_fault_and_allows_restart`<br>`test_reset_does_not_clear_fault_while_estop_pressed` |
| R10 | Batch | After 10 parts the conveyor stops, start is blocked, and reset restarts the counter. | `test_batch_complete_stops_conveyor`<br>`test_batch_blocks_start_until_reset`<br>`test_batch_counter_restarts_after_reset` |
| R11 | Indication | The green lamp always matches the motor output. | `test_green_lamp_follows_motor` |

## Other properties

- The tests run against the C code that matiec generates from `src/conveyor.st`.
