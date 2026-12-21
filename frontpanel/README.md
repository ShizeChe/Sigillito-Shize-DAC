# Front-panel board (KiCad)

The front-panel daughterboard carries the instrument's output connectors. It
mounts behind the front panel of the DAC enclosure and brings all 24 channels
from the DAC board to individual BNC connectors and a 25-pin D-sub connector.

This folder holds the fully routed KiCad 8 project, the version sent for
fabrication on 30 December 2024.

```
frontpanel/
└── Daughterboard/     KiCad 8 project (open Daughterboard.kicad_pro)
```

## Board at a glance

| | |
|---|---|
| Size | 404 × 72 mm |
| Stack-up | 10 copper layers |
| Outputs | 24 BNC (Amphenol 031-5539), one per channel |
| | DB-25 female, all channels on one connector |
| Input | 30-pin header (`DAC Signal In`) from the DAC board |
| Indicators | 4 LEDs (5 mm) with series resistors, driven through an 8-pin header |

The schematic is a single sheet.

## Opening and manufacturing

1. Open `Daughterboard/Daughterboard.kicad_pro` in KiCad 8 or newer. Footprints
   are embedded in the board file and symbols in the schematic, so no extra
   libraries are needed.
2. Generate Gerbers and drill files from the PCB editor
   (*File → Fabrication Outputs*).

The DAC boards themselves are in [`../dac-arduino/pcb`](../dac-arduino/pcb) and
[`../dac-fpga/pcb`](../dac-fpga/pcb).

## License

The board files are licensed under
[CC BY-NC-SA 4.0](LICENSE): free for academic and other noncommercial use,
with attribution, and shared under the same terms. Commercial use, including
manufacturing or selling boards, is not permitted.
