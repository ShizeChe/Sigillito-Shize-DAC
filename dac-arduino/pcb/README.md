# DAC-Arduino board (KiCad)

This folder contains the 24-channel DAC board used in DAC-Arduino as a fully
routed KiCad 8 project, the version sent for fabrication on 28 December 2024.

```
pcb/
└── 3_DACBoard8ch/     KiCad 8 project (open 3_DACBoard8ch.kicad_pro)
```

## Board at a glance

| | |
|---|---|
| Size | 281 × 231 mm |
| Stack-up | 12 copper layers |
| Channels | 24, 20-bit, ±10 V |
| Controller | Arduino Due, mounted as a shield (`Arduino_Due_Shield` footprint) |

### Main parts

| Part | Qty | Function |
|---|---|---|
| AD5791BRUZ | 24 | 20-bit DAC, one per channel |
| AD8676 | 25 | dual op amp: DAC reference buffers (one per channel, board back side), reference distribution |
| AD8675ARZ | 24 | output buffer, one per channel |
| LTC6655-2.5 | 8 | 2.5 V precision voltage references |
| LT5400 | 2 | matched resistor networks for the reference circuit |
| VO0661T / VO0611T | 14 / 4 | optocouplers isolating the Arduino's digital lines from the analog section |

All 24 channels share one SPI bus (`SDIN`, `SCLK`) and one `LDAC` line. The
Arduino selects a channel with that channel's `SYNC` line, and a common LDAC
pulse updates all loaded channels at once.

## Opening and manufacturing

1. Open `3_DACBoard8ch/3_DACBoard8ch.kicad_pro` in KiCad 8 or newer. The
   schematic is a single sheet. Footprints are embedded in the board file and
   symbols in the schematic, so no extra libraries are needed.
2. Generate Gerbers and drill files from the PCB editor
   (*File → Fabrication Outputs*).

The firmware that runs on the Arduino Due is in [`../firmware`](../firmware).

## License

The board files are licensed under
[CC BY-NC-SA 4.0](LICENSE): free for academic and other noncommercial use,
with attribution, and shared under the same terms. Commercial use, including
manufacturing or selling boards, is not permitted.
