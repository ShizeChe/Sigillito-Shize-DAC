; 02_two_channel.asm - two independent programs launched together
; (Listing 1 of the paper).
;
; dc0 plays two levels and a 10-point staircase, twice.
; dc1 repeats three times; each pass its second level rises by 0.5 V (v+)
; and its wait grows by 20 us (t+).
; Both wait at their (arm) instruction and change output on the same clock
; edge when .launch fires.

.program dc0
.dvsr 1
.repeat 2
    lvl v=3 t=20us (arm)
    lvl v=1.2 t=0.01ms
    swp v1=1.5 v2=3.5 n=10 dt=5us

.program dc1
.dvsr 1
.repeat 3
    lvl v=-2.3 t=12us (arm)
    lvl v=-3 t=15us (v+0.5)        ; -3.0, -2.5, -2.0 V on passes 1, 2, 3
    lvl v=-2 t=1us
    idl t=10us (t+20us)            ; 10, 30, 50 us
    lvl v=0 t=10us

.launch dc0 dc1
