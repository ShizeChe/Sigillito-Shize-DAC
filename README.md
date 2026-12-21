# Sigillito-Shize DACs

**A low-noise, low-drift, 24-channel voltage source for quantum devices.**

Gate-defined quantum dots and other semiconductor quantum devices need many
independent DC voltages that are quiet, stable for days, and also able to pulse
in sync. This repository contains two instruments built around the same
AD5791 20-bit DAC and analog output chain:

- **DAC-Arduino**: an Arduino Due drives all 24 channels over a shared SPI
  bus. Simple text commands over USB; built-in sweeps, pulse tables, and
  hardware triggering. Best for static biasing and gate sweeps.
- **DAC-FPGA**: an FPGA gives every channel its own SPI bus and its own
  sequencer. All 24 channels update in parallel every 960 ns, with
  clock-synchronous multichannel launch and a 67 ns trigger response.

Each instrument consists of a DAC enclosure and a separate linear power supply
enclosure, and provides 24 outputs at ±10 V with 20-bit resolution (19 µV LSB)
on individual BNC connectors and a DB-25.

<table>
<tr>
<td width="31%"><img src="docs/figures/rack_view.jpeg" alt="Rack-mounted DAC enclosure and power-supply enclosure"></td>
<td width="35%"><img src="docs/figures/dac-arduino-top.jpeg" alt="DAC-Arduino with lids removed"></td>
<td width="34%"><img src="docs/figures/dac-fpga-top.jpeg" alt="DAC-FPGA with lids removed"></td>
</tr>
<tr>
<td><sub>Rack-mounted DAC enclosure (top) and power-supply enclosure (bottom).</sub></td>
<td><sub><b>DAC-Arduino</b>, lids removed: power supply (left), 24-channel DAC board with Arduino Due (right).</sub></td>
<td><sub><b>DAC-FPGA</b>, lids removed: power supply (left), 24-channel DAC board with Alchitry Au FPGA (right).</sub></td>
</tr>
</table>

## Highlights

| | DAC-Arduino | DAC-FPGA |
|---|---|---|
| Channels, resolution | 24, 20 bit, ±10 V | 24, 20 bit, ±10 V |
| White noise floor | ≈ 12 nV/√Hz | ≈ 12 nV/√Hz |
| 0.1–10 Hz noise at 0 V | 94 nV rms | 128 nV rms |
| 0.1 Hz–100 kHz noise at 9 V | 7.3 µV rms (< 1 ppm) | 7.7 µV rms (< 1 ppm) |
| 24 h peak-to-peak at 5 V | 1.20 ppm (0.32 LSB) | 2.09 ppm (0.55 LSB) |
| Update interval, 1 / 24 channels | 29 µs / 384 µs | 960 ns / 960 ns |
| Settling to 0.1 %, 5 V step | ≈ 2 µs | ≈ 2 µs |
| Trigger to output | 4.3 µs | 67 ns (3.2 ns jitter) |
| Programming | text commands over USB | assembly programs, 512 instructions/channel |

## Results

### Output noise

<img src="docs/figures/noise_spectra.svg" alt="Noise spectra of DAC-Arduino and DAC-FPGA at 0, 5 and 9 V">

Output noise density at 0, 5 and 9 V, averaged over all 24 channels (orange:
DAC-Arduino, blue: DAC-FPGA; shading: 10th–90th percentile across channels;
grey: measurement floor; green: AD5791 datasheet). Both instruments reach the
same ≈ 12 nV/√Hz white floor at every voltage, and the 0.1–10 Hz noise at 0 V
is below the converter's own datasheet value. Even at 9 V the full-band noise
is below 1 ppm of the output, about 0.4 LSB rms.

### Long-term stability

<img src="docs/figures/stability_24h.svg" width="640" alt="24-hour drift of DAC-FPGA and DAC-Arduino at 5 V">

One channel at 5 V for 24 h, measured with an Agilent 3458A (10-minute
averages). Neither output moves by one LSB over the day: 6.0 µV peak to peak
on DAC-Arduino and 10.5 µV on DAC-FPGA.

### Synchronized waveforms (DAC-FPGA)

<img src="docs/figures/awg_4ch.svg" width="720" alt="Four DAC-FPGA channels playing synchronized waveforms">

Four DAC-FPGA channels used as an arbitrary waveform generator: each plays 512
one-microsecond samples from its own program, and all four start on the same
clock edge. [`dac-fpga/use/programs/05_awg.asm`](dac-fpga/use/programs/05_awg.asm)
is a ready-to-run program of the same kind.

### Trigger response

<table>
<tr>
<td width="50%"><img src="docs/figures/trigger_arduino.svg" alt="DAC-Arduino trigger response"></td>
<td width="50%"><img src="docs/figures/trigger_fpga.svg" alt="DAC-FPGA trigger response"></td>
</tr>
<tr>
<td><sub><b>DAC-Arduino:</b> the outputs start 4.3 µs after the trigger.</sub></td>
<td><sub><b>DAC-FPGA:</b> the marker follows the trigger after 67 ns (inset) with 3.2 ns jitter, set by the 100 MHz clock.</sub></td>
</tr>
</table>

Channel 1 steps to +5 V and channel 2 to −5 V on each trigger. Both instruments
settle to 0.1 % of a 5 V step in about 2 µs.

### Operating a spin qubit

<img src="docs/figures/qubit_summary.svg" alt="Rabi chevron, Ramsey and randomized benchmarking of a Si/SiGe spin qubit">

A single-electron spin qubit in an isotopically enriched <sup>28</sup>Si/SiGe
quantum dot, with every gate voltage (static bias and readout pulses) supplied
by DAC-Arduino. Left to right: Rabi chevron at 17.264 GHz, Ramsey
interferometry with T<sub>2</sub><sup>*</sup> = 5.8 ± 0.3 µs, and randomized
benchmarking with an average single-qubit Clifford fidelity of
**99.94 ± 0.03 %**.

<img src="docs/figures/charge_stability.svg" width="560" alt="Charge stability diagram and electron temperature fit">

Charge stability diagram and a single charge transition, giving an electron
temperature of 112 ± 15 mK.

These results used an earlier DAC-Arduino unit with higher output noise than
the instruments characterized above, so they are a conservative demonstration.

## Repository layout

```
├── dac-arduino/
│   ├── firmware/SigillitoDAC/   Arduino Due sketch (firmware v11): open, compile, upload
│   ├── run/                     Python (pyserial) helper and demos
│   └── pcb/                     DAC board, KiCad 8
├── dac-fpga/
│   ├── rtl/                     SystemVerilog design, Vivado project script, interactive simulator
│   ├── use/                     squish.py assembler/loader and example programs
│   └── pcb/                     DAC board, KiCad 9
├── frontpanel/                  front-panel board: 24 BNC + DB-25, KiCad 8
└── docs/figures/                images used in this README
```

## Getting started

**DAC-Arduino.** Open [`dac-arduino/firmware/SigillitoDAC/SigillitoDAC.ino`](dac-arduino/firmware/SigillitoDAC)
in the Arduino IDE, select *Arduino Due* with Arduino SAM Boards **1.6.12**,
and upload. Then talk to it from Python:

```bash
pip install pyserial
cd dac-arduino/run
python3 01_hello.py --port /dev/ttyACM0
```

See [`dac-arduino/run/README.md`](dac-arduino/run/README.md) for the demos and
the command set.

**DAC-FPGA.** Build the bitstream from [`dac-fpga/rtl`](dac-fpga/rtl) with
Vivado (or simulate it without hardware), then load programs with the
assembler:

```bash
cd dac-fpga/use
./squish.py -f programs/00_init.asm -x /dev/ttyUSB1          # once after power-up
./squish.py -f programs/02_two_channel.asm -x /dev/ttyUSB1
```

See [`dac-fpga/rtl/README.md`](dac-fpga/rtl/README.md) and
[`dac-fpga/use/README.md`](dac-fpga/use/README.md).

**Hardware.** Each board is a fully routed KiCad project; open the
`.kicad_pro` file and generate Gerbers from *File → Fabrication Outputs*.

## Citation

If you use these instruments or designs, please cite:

> S. Che, M. Pushp, J. Hess, M. Zhu, D. Constantinescu, S. W. Oh, G. Li, and
> A. Sigillito, "A low-noise, low-drift multichannel voltage source for quantum
> devices," manuscript in preparation (2026).

## License

Free for academic and other noncommercial use; commercial use is not permitted.

- Software, firmware and HDL: [PolyForm Noncommercial 1.0.0](LICENSE).
- PCB designs (`dac-arduino/pcb`, `dac-fpga/pcb`, `frontpanel`):
  [CC BY-NC-SA 4.0](dac-fpga/pcb/LICENSE).

Copyright © 2026 Shize Che and Anthony Sigillito.
