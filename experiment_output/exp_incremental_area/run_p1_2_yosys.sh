#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
EXP="$ROOT/exp_incremental_area"
LOG="$EXP/command_logs"
mkdir -p "$LOG" "$EXP/yosys"

YOSYS="${YOSYS:-yosys}"

emit_script() {
  local cfg="$1"
  local defs="$2"
  local script="$EXP/yosys/${cfg}.ys"
  {
    echo "read_verilog -sv $defs hardware/RV.v"
    echo "hierarchy -top RV"
    echo "proc; opt; memory -nomap; opt"
    echo "clean"
    echo "stat"
  } > "$script"
}

emit_script CONFIG_BASELINE ""
emit_script CONFIG_VEC "-D PACKED_VEC"
emit_script CONFIG_MAT "-D MATRIX_EXT"
emit_script CONFIG_FULL "-D PACKED_VEC -D MATRIX_EXT"

for cfg in CONFIG_BASELINE CONFIG_VEC CONFIG_MAT CONFIG_FULL; do
  "$YOSYS" -s "$EXP/yosys/${cfg}.ys" 2>&1 | tee "$EXP/yosys/${cfg}.log" "$LOG/050_yosys_${cfg}.log"
done

python3 "$EXP/parse_yosys_stat.py" "$EXP/yosys_area.csv" "$EXP/yosys"/CONFIG_*.log \
  2>&1 | tee "$LOG/060_parse_yosys_area.log"
python3 "$EXP/make_area_table.py" "$EXP/yosys_area.csv" "$EXP/area_table.tex" \
  2>&1 | tee "$LOG/070_make_yosys_area_table.log"
