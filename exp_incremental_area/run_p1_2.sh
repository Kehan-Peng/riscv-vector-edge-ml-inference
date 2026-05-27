#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
EXP="$ROOT/exp_incremental_area"
LOG="$EXP/command_logs"
mkdir -p "$LOG"

if ! command -v vivado >/dev/null 2>&1; then
  echo "vivado not found; cannot run four-configuration synthesis." | tee "$LOG/010_vivado_missing.log"
  exit 127
fi

for cfg in CONFIG_BASELINE CONFIG_VEC CONFIG_MAT CONFIG_FULL; do
  vivado -mode batch -source "$EXP/synth_config.tcl" -tclargs "$cfg" \
    2>&1 | tee "$LOG/020_${cfg}.log"
done

python3 "$EXP/parse_vivado_util.py" "$EXP/incremental_area.csv" \
  CONFIG_BASELINE "$EXP/runs/CONFIG_BASELINE/CONFIG_BASELINE_utilization.rpt" \
  CONFIG_VEC "$EXP/runs/CONFIG_VEC/CONFIG_VEC_utilization.rpt" \
  CONFIG_MAT "$EXP/runs/CONFIG_MAT/CONFIG_MAT_utilization.rpt" \
  CONFIG_FULL "$EXP/runs/CONFIG_FULL/CONFIG_FULL_utilization.rpt" \
  2>&1 | tee "$LOG/030_parse_area.log"

python3 "$EXP/make_area_table.py" "$EXP/incremental_area.csv" "$EXP/area_table.tex" \
  2>&1 | tee "$LOG/040_make_area_table.log"
