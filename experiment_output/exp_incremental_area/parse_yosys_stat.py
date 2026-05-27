#!/usr/bin/env python3
import csv
import re
import sys
from pathlib import Path


CELL_RE = re.compile(r"^\s+([A-Za-z0-9_$_.]+)\s+(\d+)\s*$")


def config_from_path(path):
    name = Path(path).stem
    if name.startswith("CONFIG_"):
        return name
    return name.upper()


def parse(path):
    cells = {}
    for line in Path(path).read_text(errors="replace").splitlines():
        m = CELL_RE.match(line)
        if m:
            cells[m.group(1)] = cells.get(m.group(1), 0) + int(m.group(2))
    generic_cells = sum(cells.values())
    ff = sum(v for k, v in cells.items() if "dff" in k.lower() or k.startswith("$adff") or k.startswith("$dff"))
    return generic_cells, ff


def main():
    if len(sys.argv) < 3:
        raise SystemExit("usage: parse_yosys_stat.py out.csv CONFIG_*.log ...")
    rows = []
    for log in sys.argv[2:]:
        lut, ff = parse(log)
        rows.append({"Config": config_from_path(log), "LUT": lut, "FF": ff, "BRAM": 0, "DSP": 0})
    rows.sort(key=lambda r: ["CONFIG_BASELINE", "CONFIG_VEC", "CONFIG_MAT", "CONFIG_FULL"].index(r["Config"]))
    with open(sys.argv[1], "w", newline="") as f:
        writer = csv.DictWriter(f, fieldnames=["Config", "LUT", "FF", "BRAM", "DSP"])
        writer.writeheader()
        writer.writerows(rows)


if __name__ == "__main__":
    main()
