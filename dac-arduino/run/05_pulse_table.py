#!/usr/bin/env python3
"""05 - a two-channel pulse with a scope marker, from the multi-channel pulse table.

On each trigger, channel 1 steps from 0 to +5 V and channel 2 from 0 to -5 V
for 1 ms, then both return to 0 V. Marker 1 is high during the pulse. This is
the program used for the timing measurements in the paper.

Pulse-table rows (SETPTMC row,step,value):
  row 0      dwell of each step in us
  rows 1-24  voltage offset of that channel from its present value, in V
  rows 25-28 markers 1-4 (0 or 1)
"""
import time
from sigdac import SigDAC, demo_args

ap = demo_args(__doc__)
ap.add_argument("--external", action="store_true",
                help="wait for edges on the trigger input instead of sending *TRG")
args = ap.parse_args()
with SigDAC(args.port, dry_run=args.dry) as dac:
    dac.mchan({1: 0.0, 2: 0.0})              # offsets are relative to these levels
    dac.write("ZEROPTMC")
    dac.write("MCPTSTEPS 2")
    # step 0: the pulse, 1 ms
    dac.write("SETPTMC 0,0,1000")
    dac.write("SETPTMC 1,0,5")
    dac.write("SETPTMC 2,0,-5")
    dac.write("SETPTMC 25,0,1")
    # step 1: back to the base level, marker low
    dac.write("SETPTMC 0,1,10")
    dac.write("TRIGGEREDPTMULTICHAN 1")
    if args.external:
        input("Armed. Send triggers (1 ms pulse per edge), then press Enter to stop... ")
    else:
        for _ in range(5):
            dac.trigger()
            time.sleep(0.01)
    dac.write("TRIGGEREDPTMULTICHAN 0")
