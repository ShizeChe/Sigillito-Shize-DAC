; 04_raster_2d.asm - two-dimensional gate sweep (raster scan).
;
; dc0 is the fast axis: five 10 us steps from -1 V to +1 V.
; dc1 is the slow axis: 0, 0.5, 1.0, 1.5, 2.0 V, one value per row (v+0.5 per pass).
; Both use srm, and .launch x5 fires once per row, so every row starts on
; the same clock edge on both channels. The marker marks the start of each row.
;
; v+ rewrites dc1's level in memory after each pass, so reload the file to
; run the scan again from 0 V. A v+ step can be at most 0.6225 V; for larger
; row spacing write one lvl per row instead.

.program dc0
.dvsr 1
.repeat 5
    lvl v=-1 t=10us (srm mk)
    lvl v=-0.5 t=10us
    lvl v=0 t=10us
    lvl v=0.5 t=10us
    lvl v=1 t=10us

.program dc1
.dvsr 1
.repeat 5
    lvl v=0 t=50us (srm v+0.5)

.marker dc0 dc0 dc0
.launch x5 dc0 dc1
