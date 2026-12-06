PROGRAM conveyor
  VAR
    start_pb AT %IX0.0 : BOOL;
    stop_pb AT %IX0.1 : BOOL;
    estop_ok AT %IX0.2 : BOOL;
    entry_sensor AT %IX0.3 : BOOL;
    end_sensor AT %IX0.4 : BOOL;
    reset_pb AT %IX0.5 : BOOL;
    motor AT %QX0.0 : BOOL;
    lamp_green AT %QX0.1 : BOOL;
    lamp_red AT %QX0.2 : BOOL;
    lamp_yellow AT %QX0.3 : BOOL;
  END_VAR
  VAR
    run_latch : BOOL := FALSE;
    fault_estop : BOOL := FALSE;
    fault_pickup : BOOL := FALSE;
    fault_transit : BOOL := FALSE;
    fault_any : BOOL := FALSE;
    batch_done : BOOL := FALSE;
    part_in_transit : BOOL := FALSE;
    blink : BOOL := FALSE;
    entry_edge : R_TRIG;
    end_edge : R_TRIG;
    start_delay : TON;
    pickup_timer : TON;
    transit_timer : TON;
    blink_timer : TON;
    part_counter : CTU;
  END_VAR

  entry_edge(CLK := entry_sensor);
  end_edge(CLK := end_sensor);

  blink_timer(IN := NOT blink_timer.Q, PT := T#500ms);
  IF blink_timer.Q THEN
    blink := NOT blink;
  END_IF;

  IF reset_pb AND estop_ok THEN
    fault_estop := FALSE;
    fault_pickup := FALSE;
    fault_transit := FALSE;
    part_in_transit := FALSE;
  END_IF;

  IF NOT estop_ok THEN
    fault_estop := TRUE;
  END_IF;

  pickup_timer(IN := run_latch AND end_sensor, PT := T#10s);
  IF pickup_timer.Q THEN
    fault_pickup := TRUE;
  END_IF;

  IF entry_edge.Q THEN
    part_in_transit := TRUE;
  END_IF;
  IF end_edge.Q THEN
    part_in_transit := FALSE;
  END_IF;
  transit_timer(IN := part_in_transit AND motor, PT := T#20s);
  IF transit_timer.Q THEN
    fault_transit := TRUE;
  END_IF;

  fault_any := fault_estop OR fault_pickup OR fault_transit;

  part_counter(CU := end_edge.Q, R := reset_pb AND batch_done, PV := 10);
  batch_done := part_counter.Q;

  IF start_pb AND stop_pb AND estop_ok AND NOT fault_any AND NOT batch_done THEN
    run_latch := TRUE;
  END_IF;
  IF NOT stop_pb OR NOT estop_ok OR fault_any OR batch_done THEN
    run_latch := FALSE;
  END_IF;

  start_delay(IN := run_latch, PT := T#3s);

  motor := start_delay.Q AND NOT end_sensor;
  lamp_green := motor;
  lamp_red := fault_any AND blink;
  lamp_yellow := (run_latch AND NOT start_delay.Q AND blink) OR batch_done;
END_PROGRAM

CONFIGURATION config0
  RESOURCE resource0 ON PLC
    TASK main_task(INTERVAL := T#20ms, PRIORITY := 0);
    PROGRAM conveyor_instance WITH main_task : conveyor;
  END_RESOURCE
END_CONFIGURATION
