#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
EXP="$ROOT/exp_rtl_cycles"
LOG="$EXP/command_logs"
mkdir -p "$LOG"

if ! command -v xsim >/dev/null 2>&1 && ! command -v verilator >/dev/null 2>&1; then
  echo "neither xsim nor verilator found; cannot run RTL cycle measurement." | tee "$LOG/010_simulator_missing.log"
  exit 127
fi

if command -v xsim >/dev/null 2>&1; then
  xsim test_RV_cycle_count_sim -tclbatch "$EXP/sim_cycle_count.tcl" \
    2>&1 | tee "$LOG/020_xsim_cycle_count.log"
  python3 "$EXP/extract_cycle_log.py" "$LOG/020_xsim_cycle_count.log" "$EXP/hw_speedup.csv" \
    2>&1 | tee "$LOG/030_extract_cycles.log"
else
  echo "verilator is present, but this repository does not include a cycle-counting C++ harness yet." \
    | tee "$LOG/020_verilator_harness_missing.log"
  exit 2
fi
