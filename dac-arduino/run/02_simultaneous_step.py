#!/usr/bin/env python3
"""02 - step 8 channels at the same instant with MCHAN, ten times.

MCHAN loads every listed channel first and then updates them all with one LDAC
pulse, so the outputs change together (the inter-channel skew is ~0.1 us).
Watch two channels on a scope: the edges line up.
"""
import time
from sigdac import SigDAC, demo_args

args = demo_args(__doc__).parse_args()
channels = range(1, 9)
with SigDAC(args.port, dry_run=args.dry) as dac:
    for k in range(10):
        level = 2.0 if k % 2 == 0 else -2.0
        dac.mchan({ch: level * (1 if ch % 2 else -1) for ch in channels})   # odd +, even -
        time.sleep(0.1)
    dac.mchan({ch: 0.0 for ch in channels})
