#!/usr/bin/env python3
import csv
import re
import sys
from pathlib import Path

LINE = re.compile(r"CYCLES\s+kernel=(\S+)\s+mode=(baseline|ext)\s+cycles=(\d+)")


def main():
    if len(sys.argv) != 3:
        raise SystemExit("usage: extract_cycle_log.py sim.log hw_speedup.csv")

    data = {}
    for line in Path(sys.argv[1]).read_text(errors="replace").splitlines():
        match = LINE.search(line)
        if match:
            kernel, mode, cycles = match.groups()
            data.setdefault(kernel, {})[mode] = int(cycles)

    with open(sys.argv[2], "w", newline="") as f:
        writer = csv.writer(f)
        writer.writerow(["Kernel", "CyclesBaseline", "CyclesExt", "HwSpeedup"])
        for kernel in sorted(data):
            baseline = data[kernel].get("baseline")
            ext = data[kernel].get("ext")
            if baseline is None or ext is None or ext == 0:
                writer.writerow([kernel, baseline or "NA", ext or "NA", "NA"])
            else:
                writer.writerow([kernel, baseline, ext, f"{baseline / ext:.3f}"])


if __name__ == "__main__":
    main()
