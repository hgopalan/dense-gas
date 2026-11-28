#!/usr/bin/env python3
"""Check which plotfiles a run wrote, and the step and time of the last one.

    check_files.py <prefix> --steps N [N ...] [--last-time T [--rtol R]]

The current directory must hold exactly the plotfiles <prefix><step, five
digits> of the steps given, and nothing else: no log, no checkpoint, no
renamed plotfile. With --last-time, the time in the Header of the plotfile of
the last step must be T within R times T (default 1e-12). The Header holds the
time in the precision of the build, so T must be exact in single precision or
--rtol must allow for it.
"""
import argparse
import sys
from pathlib import Path


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument("prefix")
    p.add_argument("--steps", type=int, nargs="+", required=True)
    p.add_argument("--last-time", type=float)
    p.add_argument("--rtol", type=float, default=1e-12)
    a = p.parse_args()

    want = sorted(f"{a.prefix}{n:05d}" for n in a.steps)
    have = sorted(q.name for q in Path(".").iterdir())
    if have != want:
        sys.exit(f"FAIL: the run directory holds {have}, expected only {want}")
    for name in want:
        if not (Path(name) / "Header").is_file():
            sys.exit(f"FAIL: {name}/Header does not exist")
    if a.last_time is not None:
        last = f"{a.prefix}{max(a.steps):05d}"
        lines = (Path(last) / "Header").read_text().splitlines()
        ncomp = int(lines[1])
        time = float(lines[2 + ncomp + 1])
        if not abs(time - a.last_time) <= a.rtol * abs(a.last_time):
            sys.exit(f"FAIL: {last} is at time {time!r} s, expected {a.last_time!r} s")
    print(f"PASS: plotfiles {want}")


if __name__ == "__main__":
    main()
