# DAC-FPGA board (KiCad)

This folder contains the 24-channel DAC board used in DAC-FPGA as a fully
routed KiCad 9 project.

```
pcb/
└── dacboard/     KiCad 9 project (open dacboard.kicad_pro)
```

## Board at a glance

| | |
|---|---|
| Size | 273 × 186 mm |
| Stack-up | 14 copper layers, 1.6 mm |
| Channels | 24, 20-bit, ±10 V, each on its own SPI bus |
| Placement | Channels 1–12 on the front side, 13–24 on the back |
| FPGA connection | Alchitry Au headers (`alchitry_au_header`) |

### Main parts

| Part | Qty | Function | Schematic sheets |
|---|---|---|---|
| AD5791BRUZ | 24 | 20-bit DAC, one per channel | `dac1-6` … `dac19-24` |
| AD8676 | 25 | dual op amp: DAC reference buffers (per channel), reference distribution | `dac*`, `vref` |
| AD8675ARZ | 24 | output buffer, one per channel | `outbuf1-6` … `outbuf19-24` |
| ISO6761FQDWRQ1 | 24 | digital isolators between the FPGA and the DACs | `isolator1-6` … `isolator19-24` |
| LTC6655-2.5 | 8 | 2.5 V precision voltage references | `vref` |

## Schematic hierarchy

```
dacboard.kicad_sch
├── dac        → dac1-6, dac7-12, dac13-18, dac19-24     DACs and their reference buffers
├── outbuf     → outbuf1-6 … outbuf19-24                 output buffers
├── isolator   → isolator1-6 … isolator19-24             SPI isolation from the FPGA
├── vref       → voltage reference and distribution
└── header     → alchitry_au_header, output_header, zcu216_header
```

Each six-channel group repeats the same circuit, so the sheets are easiest to
read by opening one group (for example `dac1-6`) first.

## Opening and manufacturing

1. Open `dacboard/dacboard.kicad_pro` in KiCad 9 or newer. Every footprint is
   embedded in the board file and every symbol in the schematics, so no extra
   libraries are needed.
2. Generate Gerbers, drill files, and a BOM or position file from the PCB
   editor (*File → Fabrication Outputs*).

The pin mapping from the board's FPGA headers to the RTL is in
[`../rtl/synth/io.xdc`](../rtl/synth/io.xdc) and
[`../rtl/synth/io.sv`](../rtl/synth/io.sv).

## License

The board files are licensed under
[CC BY-NC-SA 4.0](LICENSE): free for academic and other noncommercial use,
with attribution, and shared under the same terms. Commercial use, including
manufacturing or selling boards, is not permitted.
