# Running DAC-Arduino from Python

Small demos that drive DAC-Arduino over USB with
[pyserial](https://pypi.org/project/pyserial/). `sigdac.py` is a ~100-line
helper; each demo is a short script built on it.

## Setup

```bash
pip install pyserial
```

Connect the Arduino Due's **native USB** port (the one next to the reset button).
It appears as `/dev/ttyACM0` on Linux, `/dev/cu.usbmodem…` on macOS, or `COMx`
on Windows. Pass it with `--port`.

Every demo accepts `--dry`, which prints the commands instead of sending them:

```bash
python3 03_sweep.py --dry
```

## Demos

| Script | What it does |
|---|---|
| `01_hello.py` | Identify the instrument (`*IDN?`), set four channels, read them back. |
| `02_simultaneous_step.py` | Step 8 channels at the same instant with `MCHAN` (one common LDAC pulse). |
| `03_sweep.py` | Triggered 1-D sweep: channel 1, −1 → +1 V, 21 points of 100 µs. |
| `04_raster_2d.py` | Triggered 2-D raster: channel 4 inner (−1 → +1 V, 5 points), channel 5 outer (0 → 2.5 V, 3 points). |
| `05_pulse_table.py` | ±5 V, 1 ms pulse on channels 1 and 2 with marker 1, from the multi-channel pulse table (the paper's timing test). |
| `06_host_scan.py` | A slow 2-D scan paced by the computer, with a placeholder `measure()` at every point. |

`03`–`05` fire with software triggers (`*TRG`) by default. Add `--external` to
arm the waveform and wait for edges on the trigger input instead.

## Using `sigdac.py` in your own scripts

```python
from sigdac import SigDAC

with SigDAC("/dev/ttyACM0") as dac:
    print(dac.idn())
    dac.setvolt(3, 1.25)                  # one channel, updates immediately
    dac.mchan({1: 0.5, 2: -0.5})          # several channels, same instant
    print(dac.volt(3))                    # read back
    dac.write("SETSWEEP 1,-1,1,21,100")   # any firmware command
    dac.write("TRIGGERSWEEP 1")
    dac.trigger()                         # software trigger
```

`write()` raises `DACError` when the firmware answers with an error. Send
`HELP` to list every command the firmware understands:

```python
print("\n".join(dac.write("HELP")))
```

## Command reference (used in the demos)

| Command | Meaning |
|---|---|
| `SETVOLT ch V` | Set channel `ch` (1–24) to `V` volts. |
| `MCHAN ch,V,ch,V,…` | Load several channels, then update them together. |
| `CH ch` / `VOLT?` | Select a channel / read back its voltage. |
| `SETSWEEP ch,start,stop,points,dwell_us` + `TRIGGERSWEEP 1` | Triggered 1-D sweep. |
| `SET2DSWEEP chI,startI,stopI,ptsI,dwellI,chO,startO,stopO,ptsO,dwellO` + `TRIGGER2DSWEEP 1` | Triggered 2-D sweep. |
| `MCPTSTEPS n`, `SETPTMC row,step,value`, `TRIGGEREDPTMULTICHAN 1` | Multi-channel pulse table. Row 0 is the step dwell in µs, rows 1–24 the channel offsets in V, rows 25–28 markers 1–4. |
| `*TRG` | Software trigger. |

Enabling one triggered mode disables the others. Send `… 0` (for example
`TRIGGERSWEEP 0`) to disarm.
