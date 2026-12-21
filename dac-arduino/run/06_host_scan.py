#!/usr/bin/env python3
"""06 - a slow 2-D gate scan paced by the computer.

For scans where something must happen at every point (here a placeholder
`measure()`), the host sets both gates with one MCHAN per point and waits.
Each point takes one USB round trip (~1 ms) plus the settle time.
"""
import time
from sigdac import SigDAC, demo_args

ap = demo_args(__doc__)
ap.add_argument("--settle", type=float, default=0.01, help="wait after each point, s (default 0.01)")
args = ap.parse_args()


def measure():
    return 0.0          # replace with your instrument read-out


def linspace(a, b, n):
    return [a + (b - a) * k / (n - 1) for k in range(n)]


with SigDAC(args.port, dry_run=args.dry) as dac:
    data = []
    for vy in linspace(0.0, 0.5, 11):            # channel 2: slow axis
        row = []
        for vx in linspace(0.0, 0.5, 11):        # channel 1: fast axis
            dac.mchan({1: vx, 2: vy})
            time.sleep(0 if args.dry else args.settle)
            row.append(measure())
        data.append(row)
    dac.mchan({1: 0.0, 2: 0.0})
    print(f"scanned {len(data)} x {len(data[0])} points")
