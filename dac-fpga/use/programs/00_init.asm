; 00_init.asm - run once after every power-up.
; The AD5791s power up with their outputs clamped to ground (OPGND).
; 'set cr 0x2' writes the control register and releases the clamp, and
; the .dvsr/.dlay/.csup/.ldac lines put every channel's SPI timing at its fastest.

.program dc0
.dvsr 1
.dlay 1
.csup 1
.ldac 1
.repeat 1
    set cr 0x2

.program dc1
.dvsr 1
.dlay 1
.csup 1
.ldac 1
.repeat 1
    set cr 0x2

.program dc2
.dvsr 1
.dlay 1
.csup 1
.ldac 1
.repeat 1
    set cr 0x2

.program dc3
.dvsr 1
.dlay 1
.csup 1
.ldac 1
.repeat 1
    set cr 0x2

.program dc4
.dvsr 1
.dlay 1
.csup 1
.ldac 1
.repeat 1
    set cr 0x2

.program dc5
.dvsr 1
.dlay 1
.csup 1
.ldac 1
.repeat 1
    set cr 0x2

.program dc6
.dvsr 1
.dlay 1
.csup 1
.ldac 1
.repeat 1
    set cr 0x2

.program dc7
.dvsr 1
.dlay 1
.csup 1
.ldac 1
.repeat 1
    set cr 0x2

.program dc8
.dvsr 1
.dlay 1
.csup 1
.ldac 1
.repeat 1
    set cr 0x2

.program dc9
.dvsr 1
.dlay 1
.csup 1
.ldac 1
.repeat 1
    set cr 0x2

.program dc10
.dvsr 1
.dlay 1
.csup 1
.ldac 1
.repeat 1
    set cr 0x2

.program dc11
.dvsr 1
.dlay 1
.csup 1
.ldac 1
.repeat 1
    set cr 0x2

.program dc12
.dvsr 1
.dlay 1
.csup 1
.ldac 1
.repeat 1
    set cr 0x2

.program dc13
.dvsr 1
.dlay 1
.csup 1
.ldac 1
.repeat 1
    set cr 0x2

.program dc14
.dvsr 1
.dlay 1
.csup 1
.ldac 1
.repeat 1
    set cr 0x2

.program dc15
.dvsr 1
.dlay 1
.csup 1
.ldac 1
.repeat 1
    set cr 0x2

.program dc16
.dvsr 1
.dlay 1
.csup 1
.ldac 1
.repeat 1
    set cr 0x2

.program dc17
.dvsr 1
.dlay 1
.csup 1
.ldac 1
.repeat 1
    set cr 0x2

.program dc18
.dvsr 1
.dlay 1
.csup 1
.ldac 1
.repeat 1
    set cr 0x2

.program dc19
.dvsr 1
.dlay 1
.csup 1
.ldac 1
.repeat 1
    set cr 0x2

.program dc20
.dvsr 1
.dlay 1
.csup 1
.ldac 1
.repeat 1
    set cr 0x2

.program dc21
.dvsr 1
.dlay 1
.csup 1
.ldac 1
.repeat 1
    set cr 0x2

.program dc22
.dvsr 1
.dlay 1
.csup 1
.ldac 1
.repeat 1
    set cr 0x2

.program dc23
.dvsr 1
.dlay 1
.csup 1
.ldac 1
.repeat 1
    set cr 0x2
