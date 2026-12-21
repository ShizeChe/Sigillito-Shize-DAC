# DAC-FPGA RTL

SystemVerilog source for the DAC-FPGA controller. The design drives 24 AD5791
20-bit DACs. Each channel has its own sequencing core and SPI bus, so all
channels can update in parallel at intervals down to 960 ns. A host loads
programs over UART at 921600 baud. The target board is an Alchitry Au
(Xilinx Artix-7 `xc7a35tftg256-1`) running a 100 MHz system clock.

## Directory layout

```
rtl/
├── include/   dc.svh, launch.svh: shared parameters and the instruction format
├── src/       the design
│   ├── processor.sv          24 DC channels + launch controller
│   ├── dc.sv                 one channel: sequencer + core + control
│   ├── serial_sequencer.sv   512 x 72-bit instruction BRAM, PC, loop counters
│   ├── dc_core.sv            decode → iterate → SPI → hold pipeline
│   ├── dc_decode.sv          instruction field extraction
│   ├── dc_ctrl.sv            per-channel SPI divider and CS/LDAC timing
│   ├── dc_spi_master.sv      SPI master
│   ├── launch.sv             synchronous start of armed channels, external trigger
│   └── uart_regs.sv          UART ↔ 32-bit register file
├── lib/       generic blocks (UART, FIFO, BRAM, edge detector), plus the
│              behavioral AD5791/AD5541A models used only in simulation
├── synth/     FPGA top level, pin constraints, and the Vivado project script
├── sim/       interactive simulator (simulator.sv, socket DPI, Verdi layout)
└── tb/        unit testbenches
```

Naming convention: `i_` input, `o_` output, `w_` combinational wire, `r_` register.

## Synthesis (Vivado)

Tested with Vivado 2024.2. `synth/proj.tcl` creates a project named `pl` in
`synth/pl/` for `xc7a35tftg256-1`. It adds every source in `include/`, `src/`,
`lib/` and `synth/` together with `synth/io.xdc`, and it leaves out the
simulation-only DAC models.

**GUI.** Run the script, then use the Flow Navigator:

```bash
cd synth
vivado -source proj.tcl
```

Set `top` as the top module if Vivado hasn't already picked it. Then click
*Generate Bitstream*.

**Batch.** Run the script, then synthesize, implement and write the bitstream
in one go:

```bash
cd synth
vivado -mode tcl -source proj.tcl
```

At the `Vivado%` prompt:

```tcl
set_property top top [current_fileset]
launch_runs impl_1 -to_step write_bitstream -jobs 8
wait_on_run impl_1
exit
```

The bitstream is written to `synth/pl/pl.runs/impl_1/top.bit`. Program the
board with the Vivado Hardware Manager or the Alchitry Loader.

`synth/io.xdc` assigns the Alchitry Au header pins (banks A–D), the UART and
the clock and reset. `synth/io.sv` maps those header pins to the 24 channel SPI
buses, the trigger input (AUX3) and the marker outputs (AUX4–6) on the DAC
board. Edit these two files if you use a different carrier board.

## Interactive simulator (VCS + Verdi)

`sim/simulator.sv` instantiates the full system: the UART register file, the
processor, and 24 behavioral AD5791 models. A small DPI layer (`sim/cmd_dpi.c`)
opens a Unix socket at `/tmp/tb_cmd.sock`. You can then drive the simulation
from a second terminal with the same host software that talks to the real
board. Each byte is sent through a modeled UART at the hardware baud rate, so
the simulation exercises the real loading path.

Requirements: Synopsys VCS and Verdi. The flow was tested with V-2023.12.

### 1. Build and start the simulator

```bash
make simulator                          # compile with VCS → ./simulator
./simulator -gui=apex -do sim/wv.tcl &  # open in Verdi with a ready-made waveform layout
```

`sim/wv.tcl` sets up waveform groups for the UART, the launch controller, and
each of the 24 channels. Each channel group shows the sequencer, core, control
registers, and the DAC model's pins, registers and analog output (`VOUT`).

Start the simulation from Verdi with *Run* or by typing `run` in the console.
It prints `Waiting for command connection...` and blocks until a client
connects. To run without the GUI, use `./simulator` or `make run` instead.

### 2. Send a program

The assembler [`../use/squish.py`](../use/README.md) talks to the socket with `-s`. It assembles a
program, loads it over the simulated UART, and advances simulation time long
enough for the program to finish:

```bash
python3 ../use/squish.py -f ../use/programs/03_triggered_pulse.asm -s
```

Useful options in simulator mode:

| Option | Effect |
|---|---|
| `-s [SOCK]` | send to the simulator (default socket `/tmp/tb_cmd.sock`) |
| `-t '0 4ms 8ms'` | schedule external-trigger pulses at these times after loading (bare numbers are ns) |
| `--trig-width 200ns` | trigger pulse width (default 100 ns) |
| `--trig-level 0\|1` | hold the trigger at a static level |
| `--run 20ms` | override how long to simulate after loading |
| `-c` | clear the launch controller before loading |
| `-r dc3` / `-r launch` | read back a channel's or the launch controller's state |
| `-v` | print every register write and read |

The client can disconnect and reconnect at any time. The simulator keeps its
state and waits for the next connection, so you can load a program, look at
the waveforms, then send another program or more triggers.

### Socket protocol

The client sends one command per line:

| Line | Meaning |
|---|---|
| `0xHH` | send one byte to the FPGA through the simulated UART |
| `run <ns>` | advance simulation time by `<ns>` nanoseconds |
| `trig <t1> [<t2> ...] [w=<ns>]` | schedule trigger pulses at now + t1, now + t2, … (ns), width `w` (default 100 ns) |
| `trig level <0\|1>` | set the trigger input to a static level |

The simulator replies with one `0xXXXXXXXX` line for every 32-bit register the
FPGA sends back. This lets any client implement the register protocol
described in the programming manual.

## Unit testbenches

```bash
make dc_tb                 # one DC channel with an AD5791 model
make serial_sequencer_tb   # instruction memory and sequencer
make uart_regs_tb          # UART register interface
make run TARGET=dc_tb      # run a compiled testbench
make gui TARGET=dc_tb      # run it under Verdi (dumps inter.fsdb)
make list                  # list targets and sources
make clean                 # remove all build and simulation output
```

`tb/` also contains testbenches for the FIFO, UART, SPI master and launch
controller. They have no Makefile target yet. Compile them with `vcs` and the
same flags as the targets above.
