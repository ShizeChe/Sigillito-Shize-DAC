#!/usr/bin/env python3
"""03 - a triggered 1-D sweep: channel 1 from -1 V to +1 V in 21 points, 100 us each.

The sweep is stored in the firmware and runs on each trigger: an edge on the
trigger input, or a software trigger (*TRG) as here. After the sweep the
channel returns to its start voltage, ready for the next trigger.
"""
import time
from sigdac import SigDAC, demo_args

ap = demo_args(__doc__)
ap.add_argument("--external", action="store_true",
                help="wait for edges on the trigger input instead of sending *TRG")
args = ap.parse_args()
with SigDAC(args.port, dry_run=args.dry) as dac:
    dac.write("SETSWEEP 1,-1,1,21,100")      # channel, start V, stop V, points, dwell per point (us)
    dac.write("TRIGGERSWEEP 1")              # arm; this disables every other triggered mode
    if args.external:
        input("Armed. Send triggers, then press Enter to stop... ")
    else:
        for _ in range(5):
            dac.trigger()
            time.sleep(0.05)
    dac.write("TRIGGERSWEEP 0")
    dac.setvolt(1, 0.0)
