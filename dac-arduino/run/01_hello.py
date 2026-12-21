#!/usr/bin/env python3
"""01 - identify the instrument, set a few voltages, read them back."""
from sigdac import SigDAC, demo_args

args = demo_args(__doc__).parse_args()
with SigDAC(args.port, dry_run=args.dry) as dac:
    print("connected to:", dac.idn())

    for ch, v in [(1, 1.0), (2, -2.5), (3, 5.0), (4, 9.5)]:
        dac.setvolt(ch, v)

    for ch in (1, 2, 3, 4):
        print(f"channel {ch}: {dac.volt(ch):+.6f} V")

    for ch in (1, 2, 3, 4):        # back to 0 V
        dac.setvolt(ch, 0.0)
