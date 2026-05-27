#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
EXP="$ROOT/exp_power_vcd"
LOG="$EXP/command_logs"
mkdir -p "$LOG"

if ! command -v vivado >/dev/null 2>&1; then
  echo "vivado not found; cannot run VCD-annotated power analysis." | tee "$LOG/010_vivado_missing.log"
  exit 127
fi

if [ ! -f "$EXP/gate.vcd" ]; then
  echo "missing $EXP/gate.vcd; run gate-level simulation with VCD dumping first." \
    | tee "$LOG/020_gate_vcd_missing.log"
  exit 2
fi

vivado -mode batch -source "$EXP/vcd_power.tcl" \
  2>&1 | tee "$LOG/030_vivado_power_vcd.log"
