# Using DAC-FPGA

This folder holds everything needed to program DAC-FPGA from a host computer:

- **`squish.py`**: the assembler and loader. It turns a short text program into
  sequencer instructions and sends them to the board over USB-UART, or to the
  RTL simulator (`../rtl/sim`).
- **`programs/`**: ready-to-run example programs, from a single DC bias to a
  travelling wave across all 24 channels.

Each of the 24 channels runs its own program from its own instruction memory.
All channels can update in parallel as often as every 960 ns, and a launch
controller starts groups of channels on the same clock edge, either at once or
on an external trigger.

## Requirements

- Python 3.9 or newer.
- [`pyserial`](https://pypi.org/project/pyserial/) to talk to the board
  (`pip install pyserial`). Assembling only, or using the simulator, needs
  nothing beyond the standard library.

The board appears as a USB serial port: `/dev/ttyUSB1` on Linux (the Alchitry
Au's second FTDI interface) or `COMx` on Windows. The link runs at 921600 baud,
which is the default.

## Quick start

```bash
cd use

# 1. Once after every power-up: release the AD5791 output clamps on all 24 channels
./squish.py -f programs/00_init.asm -x /dev/ttyUSB1

# 2. Load and run a program
./squish.py -f programs/02_two_channel.asm -x /dev/ttyUSB1

# 3. See what is loaded and whether channels are waiting for a launch
./squish.py -r dc0 -x /dev/ttyUSB1
./squish.py -r launch -x /dev/ttyUSB1
```

To check a program without hardware, assemble it to a file:

```bash
./squish.py -f programs/05_awg.asm -o dump.txt
```

## Example programs

| File | What it shows |
|---|---|
| `00_init.asm` | Power-up initialization: `set cr 0x2` on every channel and the fastest SPI timing. Run this first. |
| `01_dc_bias.asm` | Static voltages on four channels. A channel keeps its last value when its program ends. |
| `02_two_channel.asm` | Two independent programs launched together, with levels, a staircase, and self-modifying `v+`/`t+` steps (Listing 1 of the paper). |
| `03_triggered_pulse.asm` | ±5 V, 1 ms pulses on two channels, one per external trigger, with a scope marker. |
| `04_raster_2d.asm` | A 5 × 5 two-dimensional gate sweep. The fast and slow axes are re-synchronized at the start of every row. |
| `05_awg.asm` | Four-channel arbitrary waveforms: sine, inverted sine, Gaussian and inverted Gaussian, 512 samples at 1 MS/s. |
| `06_cone.asm` | A ±5 V square wave that closes to ±0.5 V, built from only two stored instructions. |
| `07_chirp.asm` | A square wave whose period grows every cycle (`t+`). |
| `08_wave_24ch.asm` | A 10 kHz sine on all 24 channels, each delayed by 1/24 of a period: a travelling wave across the instrument. |
| `gen_waveforms.py` | Regenerates `05_awg.asm` and `08_wave_24ch.asm`. Edit it to make your own sampled waveforms. |

Each file begins with comments that explain what it does and what to look for
on a scope.

## Writing programs

A file contains one `.program` block per channel, an optional `.launch` line
that starts channels together, and an optional `.marker` line.

```asm
; comments start with a semicolon
.program dc0                 ; channel 0..23
.dvsr 1                      ; SPI timing (optional; 1 = fastest)
.repeat 5                    ; run the program 5 times (1..1023)
    lvl v=5 t=1ms (srm mk)   ; 5 V for 1 ms; wait for a launch first; raise the marker
    lvl v=0 t=2ms

.program dc1
.repeat 5
    lvl v=-5 t=1ms (srm)
    lvl v=0 t=2ms

.marker dc0 dc0 dc0          ; AUX4..AUX6 follow dc0's marker bit
.launch x5 dc0 dc1 (trig)    ; launch dc0 and dc1 together, five times, on the trigger input
```

### Instructions

| Instruction | Effect |
|---|---|
| `lvl v=<V> t=<time>` | Set the output to `V` and hold it for `time`. |
| `swp v1=<V> v2=<V> n=<N> dt=<time>` | Staircase of `N` equal steps from `v1` toward `v2`, each held for `dt`. Uses one memory slot. |
| `idl t=<time>` | Hold the current output for `time` without writing the DAC. |
| `nop` | A zero-length `idl`, useful for carrying an option. |
| `set <reg> <hex>`, `get <reg>`, `ful ...` | Raw AD5791 register access (for example `set cr 0x2` in `00_init.asm`). |

Voltages are in volts, from −9.96 V to +9.96 V. Times accept `ns`, `us`, `ms`
and `s`, with a resolution of 10 ns.

### Options

Options go in parentheses at the end of an instruction, for example `(srm mk)`.

| Option | Effect |
|---|---|
| `arm` | Wait here for a launch, on the first pass only. |
| `srm` | Sticky arm: wait here for a launch on every pass. |
| `mk` | Raise this channel's marker bit while the instruction holds. |
| `v+<dV>` | Add `dV` volts to this level after every pass (\|dV\| ≤ 0.6225 V). |
| `t+<dt>` | Add `dt` to this `idl` after every pass (dt ≤ 655.35 µs). |

`v+` and `t+` rewrite the instruction in the board's memory. Running the same
program again therefore starts from the modified values; reload the file to
start over.

### Launching

`.launch [x<n>] dc<A> dc<B> ... [(trig)]` starts the listed channels on the same
clock edge. A range such as `dc0-23` also works.

- A launch fires when **exactly** the listed channels are waiting at an
  `arm`/`srm` instruction.
- With `(trig)`, the launch also waits for a rising edge on the trigger input
  (AUX3). Without it, the launch fires as soon as all channels are ready.
- `x<n>` is the number of launches: use `x1` with `arm`, and `x<repeat>` with
  `srm` on the first instruction.

`squish.py` checks these rules before sending. It refuses to send a program
that could never launch, for example a listed channel with no `arm`/`srm`, and
it warns when the number of launches doesn't match the program.

### Limits

| Quantity | Limit |
|---|---|
| Instructions per channel | 512 |
| `.repeat` | 1–1023 |
| Hold per instruction | 10 ns – 2.621 ms |
| Update interval | ≥ 960 ns (with `.dvsr 1`) |
| `swp` points / step | 2–256 points, ≤ 0.622 V per step |
| Output range, resolution | ±9.96 V, 19 µV (20 bit) |

For holds longer than 2.6 ms, repeat the same `lvl` several times. Don't chain
`idl` instructions: the hardware merges consecutive `idl`s into a single
counter, which then wraps around.

## Command-line reference

| Option | Effect |
|---|---|
| `-f FILE` | Assembly file to load. |
| `-x PORT` | Send to the board on this serial port. |
| `--baud N` | Baud rate (default 921600). |
| `-s [SOCK]` | Send to the RTL simulator instead (default socket `/tmp/tb_cmd.sock`). |
| `-r dc<N>` / `-r launch` | Read back a channel's memory and state, or the launch controller. |
| `-c` | Clear the launch controller (before loading, if `-f` is given). |
| `-d` | Drain: keep launching until no channel is waiting. This recovers from a stuck launch, and the waiting programs run to completion. |
| `-o FILE` / `-u FILE` / `-m DIR` | Write a register dump, the raw UART byte sequence, or `$readmemh` files instead of sending. |
| `-v` | Print every register write and read. |
| `-t TIMES`, `--trig-width T`, `--trig-level 0\|1`, `--run T` | Simulator only: inject trigger pulses, hold the trigger level, or set how long to simulate. |

## Running on the simulator

The same programs run on the RTL model, with no board needed. Build and start
the simulator as described in [`../rtl/README.md`](../rtl/README.md), then:

```bash
./squish.py -f programs/03_triggered_pulse.asm -s -t '0 4ms 8ms 12ms 16ms'
```

This loads the program over the simulated UART, sends five trigger pulses, and
runs long enough for all five pulses to play out in the waveform viewer.

## Troubleshooting

| Symptom | Likely cause |
|---|---|
| Output stays at 0 V after power-up | `00_init.asm` has not been run since power-up. |
| Program never starts | A channel in `.launch` has no `arm`/`srm`, a channel outside it is waiting, or `(trig)` is set and no trigger arrived. Use `-r launch` to check, then `-c` or `-d`. |
| Runs once, then ignores triggers | Plain `arm` instead of `srm`, or the launch count `x<n>` is too small. |
| Second run looks different from the first | `v+`/`t+` modified the program in memory. Reload it. |
| Updates slower than programmed | A hold shorter than 960 ns, or slow SPI settings (`.dvsr`) left over from an earlier program. |
