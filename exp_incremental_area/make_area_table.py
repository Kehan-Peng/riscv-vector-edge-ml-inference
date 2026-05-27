#!/usr/bin/env python3
import csv
import sys
from pathlib import Path


def fmt(value):
    return "--" if value in ("", "NA", None) else str(value)


def main():
    if len(sys.argv) != 3:
        raise SystemExit("usage: make_area_table.py incremental_area.csv area_table.tex")

    rows = list(csv.DictReader(open(sys.argv[1], newline="")))
    baseline = next((r for r in rows if r["Config"] == "CONFIG_BASELINE"), None)
    out = Path(sys.argv[2])

    with out.open("w") as f:
        f.write("% Auto-generated or placeholder-compatible area table.\n")
        f.write("\\begin{tabular}{lrrrrrrrr}\n")
        f.write("\\toprule\n")
        f.write("Config & LUT & $\\Delta$LUT & FF & $\\Delta$FF & BRAM & $\\Delta$BRAM & DSP & $\\Delta$DSP \\\\\n")
        f.write("\\midrule\n")
        for r in rows:
            deltas = {}
            for key in ("LUT", "FF", "BRAM", "DSP"):
                if baseline and r[key] != "NA" and baseline[key] != "NA":
                    deltas[key] = str(int(r[key]) - int(baseline[key]))
                else:
                    deltas[key] = "--"
            f.write(
                f"{r['Config']} & {fmt(r['LUT'])} & {deltas['LUT']} & "
                f"{fmt(r['FF'])} & {deltas['FF']} & {fmt(r['BRAM'])} & {deltas['BRAM']} & "
                f"{fmt(r['DSP'])} & {deltas['DSP']} \\\\\n"
            )
        f.write("\\bottomrule\n")
        f.write("\\end{tabular}\n")


if __name__ == "__main__":
    main()
