; 01_dc_bias.asm - static voltages.
; A channel keeps the last value written after its program ends, so one lvl
; per channel is enough to set a DC bias. Channels without arm/srm start as
; soon as they are loaded; no .launch is needed.

.program dc0
.repeat 1
    lvl v=1.25 t=1us

.program dc1
.repeat 1
    lvl v=-2.5 t=1us

.program dc2
.repeat 1
    lvl v=5 t=1us

.program dc3
.repeat 1
    lvl v=-9.96 t=1us        ; the output range is +-9.96 V
