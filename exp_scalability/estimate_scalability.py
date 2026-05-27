#!/usr/bin/env python3
import csv
from pathlib import Path

SIZES = [64, 128]

out = Path(__file__).with_name("scalability.csv")
with out.open("w", newline="") as f:
    writer = csv.writer(f)
    writer.writerow(["Size", "InstrCount", "Source"])
    for n in SIZES:
        tiles_per_dim = n // 4
        tile_mmacs = tiles_per_dim * tiles_per_dim * tiles_per_dim
        instr = tile_mmacs * 13
        writer.writerow([n, instr, "Analytic fallback: 13 custom/loop instructions per 4x4x4 tile"])
