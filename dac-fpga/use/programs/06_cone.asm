; 06_cone.asm - a converging square wave built from two self-modifying levels.
;
; Each pass the high level drops by 0.5 V and the low level rises by 0.5 V, so
; the +-5 V square wave closes to +-0.5 V over 10 passes. Only two
; instructions are stored; v+ updates them in memory after every pass.

.program dc0
.dvsr 1
.repeat 10
    lvl v=5 t=5us (v+-0.5 mk)
    lvl v=-5 t=5us (v+0.5)

.marker dc0 dc0 dc0
