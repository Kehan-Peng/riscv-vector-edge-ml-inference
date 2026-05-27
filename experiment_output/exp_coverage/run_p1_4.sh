#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
EXP="$ROOT/exp_coverage"
LOG="$EXP/command_logs"
mkdir -p "$LOG"

if command -v verilator >/dev/null 2>&1; then
  echo "Run Verilator with --coverage and the existing random/co-sim testbench here." \
    | tee "$LOG/010_verilator_coverage_todo.log"
  echo "Example: verilator --coverage --cc hardware/RV.v --exe <harness.cpp>"
  exit 2
elif command -v xsim >/dev/null 2>&1; then
  echo "Run Vivado xsim with coverage save -onexit here." \
    | tee "$LOG/010_xsim_coverage_todo.log"
  exit 2
else
  echo "neither verilator nor xsim found; cannot collect RTL coverage." \
    | tee "$LOG/010_coverage_tool_missing.log"
  exit 127
fi
