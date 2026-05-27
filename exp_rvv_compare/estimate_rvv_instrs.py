#!/usr/bin/env python3
import csv
from pathlib import Path

VLEN_BITS = 128
N_BYTES = 1024

ROWS = [
    # Analytic fallback only: vsetvli + loads + op + store + loop overhead.
    ("vadd8", (N_BYTES // (VLEN_BITS // 8)) * 7, (N_BYTES // 4) * 4, "Analytic fallback; replace with Spike log-commits"),
    ("vabsdiff8", (N_BYTES // (VLEN_BITS // 8)) * 10, (N_BYTES // 4) * 4, "Analytic fallback; replace with Spike log-commits"),
    ("vcmpgt8", (N_BYTES // (VLEN_BITS // 8)) * 8, (N_BYTES // 4) * 4, "Analytic fallback; replace with Spike log-commits"),
    ("dot3", 9, 1, "Analytic fallback for one dot3; replace with Spike log-commits"),
    ("matmul4x4", 80, 5, "Analytic fallback for one 4x4 tile; replace with Spike log-commits"),
]

out = Path(__file__).with_name("rvv_estimated.csv")
with out.open("w", newline="") as f:
    writer = csv.writer(f)
    writer.writerow(["Kernel", "RVVInstrs", "CustomInstrs", "Ratio", "Source"])
    for kernel, rvv, custom, source in ROWS:
        writer.writerow([kernel, rvv, custom, f"{rvv / custom:.3f}", source])
