; 07_chirp.asm - a square wave whose period grows by 2 us every cycle (t+).
;
; Each half period is a 1 us level followed by a wait that grows by 1 us per
; pass (idl ... t+1us), so the half period goes 2, 3, ..., 21 us over 20 passes.

.program dc0
.dvsr 1
.repeat 20
    lvl v=2 t=1us (mk)
    idl t=1us (t+1us)
    lvl v=-2 t=1us
    idl t=1us (t+1us)

.marker dc0 dc0 dc0
