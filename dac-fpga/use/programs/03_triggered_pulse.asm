; 03_triggered_pulse.asm - one pulse per external trigger.
;
; On each rising edge on the trigger input (AUX3), dc0 steps to +5 V and dc1
; to -5 V for 1 ms, then both return to 0 V. srm (sticky arm) makes both
; channels wait for a new launch on every pass; x5 allows five launches, one
; per trigger. The marker outputs (AUX4-6) follow dc0's pulse, which is handy
; for triggering a scope.
;
; Simulator: squish.py -f programs/03_triggered_pulse.asm -s -t '0 4ms 8ms 12ms 16ms'

.program dc0
.dvsr 1
.repeat 5
    lvl v=5 t=1ms (srm mk)
    lvl v=0 t=2ms

.program dc1
.dvsr 1
.repeat 5
    lvl v=-5 t=1ms (srm)
    lvl v=0 t=2ms

.marker dc0 dc0 dc0
.launch x5 dc0 dc1 (trig)
