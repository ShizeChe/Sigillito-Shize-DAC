#!/usr/bin/env python3
"""04 - a triggered 2-D raster scan, as in the paper's DAC-Arduino example.

Channel 4 (inner axis) steps from -1 V to +1 V in 5 points; channel 5 (outer
axis) steps from 0 V to 2.5 V in 3 points. One trigger plays the whole raster.
"""
from sigdac import SigDAC, demo_args

args = demo_args(__doc__).parse_args()
with SigDAC(args.port, dry_run=args.dry) as dac:
    # inner: ch, start, stop, points, dwell (us); outer: ch, start, stop, points, dwell (us)
    dac.write("SET2DSWEEP 4,-1,1,5,50,5,0,2.5,3,50")
    dac.write("TRIGGER2DSWEEP 1")
    dac.trigger()
    dac.write("TRIGGER2DSWEEP 0", wait=0.1)
    dac.mchan({4: 0.0, 5: 0.0})
