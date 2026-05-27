#!/usr/bin/env python3
import csv
import re
import sys
from pathlib import Path


PATTERNS = {
    "LUT": re.compile(r"\|\s*Slice LUTs\s*\|\s*(\d+)\s*\|"),
    "FF": re.compile(r"\|\s*Slice Registers\s*\|\s*(\d+)\s*\|"),
    "BRAM": re.compile(r"\|\s*Block RAM Tile\s*\|\s*(\d+)\s*\|"),
    "DSP": re.compile(r"\|\s*DSPs\s*\|\s*(\d+)\s*\|"),
}


def parse_report(path):
    text = Path(path).read_text(errors="replace")
    values = {}
    for key, pattern in PATTERNS.items():
        match = pattern.search(text)
        if not match:
            raise ValueError(f"missing {key} in {path}")
        values[key] = int(match.group(1))
    return values


def main():
    if len(sys.argv) < 4 or len(sys.argv[2:]) % 2 != 0:
        raise SystemExit("usage: parse_vivado_util.py out.csv CONFIG report.rpt [CONFIG report.rpt ...]")

    out = Path(sys.argv[1])
    pairs = sys.argv[2:]
    rows = []
    for config, report in zip(pairs[0::2], pairs[1::2]):
        values = parse_report(report)
        rows.append({"Config": config, **values})

    with out.open("w", newline="") as f:
        writer = csv.DictWriter(f, fieldnames=["Config", "LUT", "FF", "BRAM", "DSP"])
        writer.writeheader()
        writer.writerows(rows)


if __name__ == "__main__":
    main()
