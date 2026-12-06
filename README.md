# Conveyor control in Structured Text

PLC program for a small conveyor line, written in Structured Text (IEC 61131-3). Parts enter the belt at an entry sensor, are carried to an end sensor and are picked up there. The program handles start and stop, a start warning, part counting for batches of ten, and three kinds of faults.

The program was translated to C with matiec, the open source IEC 61131-3 compiler that OpenPLC uses, and the unit tests run against that generated C code. The logic in the tests is therefore the logic of the `.st` file, not a second copy of it.

## Inputs and outputs

| Address | Name | Description |
| --- | --- | --- |
| %IX0.0 | start_pb | Start button (normally open) |
| %IX0.1 | stop_pb | Stop button, wired normally closed (signal is TRUE when not pressed) |
| %IX0.2 | estop_ok | Emergency stop circuit, wired normally closed (TRUE when healthy) |
| %IX0.3 | entry_sensor | Part enters the belt |
| %IX0.4 | end_sensor | Part is at the pick-up position |
| %IX0.5 | reset_pb | Reset button |
| %QX0.0 | motor | Conveyor motor contactor |
| %QX0.1 | lamp_green | Conveyor is running |
| %QX0.2 | lamp_red | Fault, flashing at 1 Hz |
| %QX0.3 | lamp_yellow | Start warning (flashing) or batch complete (steady) |

Stop and emergency stop are wired normally closed on purpose. A broken wire then looks like a pressed button and stops the machine instead of leaving it running.

## Behavior

- **Start:** Pressing start switches the yellow lamp to flashing for 3 seconds. After that the motor runs. The start button is ignored while stop is pressed, the emergency stop is active, a fault is present, or a batch is complete.
- **Stop:** Pressing stop switches the motor off. The conveyor does not restart by itself, start has to be pressed again.
- **Pick-up:** While the end sensor sees a part the motor stops. When the part is removed the motor continues.
- **Pick-up timeout:** If a part stays at the end sensor for more than 10 seconds, the pick-up fault is set.
- **Transit timeout:** After a part passes the entry sensor, it must reach the end sensor within 20 seconds of motor running time. Otherwise the transit fault is set. The timer only counts while the motor runs, so a stop does not trigger it.
- **Emergency stop:** Latches the emergency stop fault. Releasing the button is not enough, the fault has to be reset.
- **Faults:** The motor is off, the red lamp flashes and start is blocked. The reset button clears all faults, but not while the emergency stop is still pressed.
- **Batch:** Every part that arrives at the end sensor is counted. After 10 parts the motor stops and the yellow lamp stays on. Start is blocked until reset is pressed, which also sets the counter back to zero.

```mermaid
flowchart TD
    A[Idle] -->|start, no fault| B[Start warning, 3 s]
    B --> C[Running]
    C -->|part at end sensor| D[Waiting for pick-up]
    D -->|part removed| C
    D -->|more than 10 s| F[Fault]
    C -->|stop pressed| A
    C -->|10 parts counted| E[Batch complete]
    E -->|reset| A
    C -->|no arrival within 20 s| F
    C -->|emergency stop| F
    F -->|reset| A
```

## Project layout

```
src/
    conveyor.st           The PLC program
test/
    plc_harness.h         Runs the generated C code scan by scan
    test_conveyor.c       17 test cases, 443 checks
sim/
    trace_plc.c           Scenario run, writes a CSV file
    plot_plc.py           Draws the timing diagram
results/
    plc_trace.csv
    plc_timing_diagram.png
Makefile
docs/
    plc-requirements.md   Requirements and the tests that check them
.github/workflows/
    ci.yml                Runs the tests on every push
```

## Run

Requirements: gcc, make, Python 3 with matplotlib, and a build of matiec.

Build matiec once (needs bison, flex and cmake):

```
git clone https://github.com/beremiz/matiec.git ~/matiec
cd ~/matiec && mkdir build && cd build && cmake .. && make
```

Then in this folder:

```
make check
make test
make sim
```

If matiec is somewhere else, pass `MATIEC_DIR=/path/to/matiec`.

The program can also be loaded into the OpenPLC runtime by uploading `src/conveyor.st`.

## Tests

The test harness calls the generated scan function every 20 ms of simulated time, sets the input addresses and reads the output addresses. The tests cover:

- Power-up state, start delay, flashing start warning.
- Stop button behavior and start blocking.
- Pause and resume at the end sensor.
- Normal part flow without fault.
- Pick-up timeout and transit timeout, including that the transit timer pauses when the motor is stopped.
- Emergency stop latching, reset, and reset being refused while the emergency stop is pressed.
- Batch completion, start blocking, and counter restart after reset.
- The green lamp always matching the motor output.

## Scenario result

The scenario run shows four situations: normal parts, a part that never reaches the end sensor, an emergency stop, and a part that is not picked up.

![Timing diagram](results/plc_timing_diagram.png)

| Time | Event | Reaction |
| --- | --- | --- |
| 2 s | Start pressed | Yellow lamp flashes, motor on at 5 s |
| 12 s, 24 s, 36 s | Parts reach the end sensor | Motor pauses until each part is removed |
| 50 s | Part enters but never arrives | Transit fault at 70 s, motor off, red lamp flashes |
| 78 s, 82 s | Reset, then start | Motor on at 85 s |
| 100 s | Emergency stop | Motor off, fault stays after the button is released at 105 s |
| 107 s, 110 s | Reset, then start | Motor on at 113 s |
| 132 s | Part stays at the end sensor | Pick-up fault at 142 s |

## Limits

- Only one part is monitored in transit at a time. The parts must be fed with enough spacing, otherwise the transit timer follows only the first part.
- The program was checked with the matiec compiler and its generated code. It was not run on a physical PLC or on the OpenPLC runtime itself.

## Requirements and CI

`docs/plc-requirements.md` links every requirement to the tests that check it. The workflow in `.github/workflows/ci.yml` runs the tests on every push.
