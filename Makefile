MATIEC_DIR ?= $(HOME)/matiec
IEC2C ?= $(MATIEC_DIR)/build/bin/iec2c
IEC_LIB ?= $(MATIEC_DIR)/lib
CC ?= gcc
CFLAGS = -std=gnu99 -O1 -w

GEN = build/generated
INCLUDES = -I$(IEC_LIB)/C -I$(GEN)
GENERATED = $(GEN)/config0.c $(GEN)/resource0.c

all: test sim

$(GEN)/POUS.c: src/conveyor.st
	mkdir -p $(GEN)
	$(IEC2C) -I $(IEC_LIB) -T $(GEN) src/conveyor.st

build/test_conveyor: test/test_conveyor.c test/plc_harness.h $(GEN)/POUS.c
	$(CC) $(CFLAGS) $(INCLUDES) -o $@ test/test_conveyor.c $(GENERATED)

build/trace: sim/trace_plc.c test/plc_harness.h $(GEN)/POUS.c
	$(CC) $(CFLAGS) $(INCLUDES) -o $@ sim/trace_plc.c $(GENERATED)

check: $(GEN)/POUS.c
	@echo "conveyor.st compiled without errors"

test: build/test_conveyor
	./build/test_conveyor

sim: build/trace
	./build/trace > results/plc_trace.csv
	python3 sim/plot_plc.py results/plc_trace.csv results/plc_timing_diagram.png

clean:
	rm -rf build

.PHONY: all check test sim clean
