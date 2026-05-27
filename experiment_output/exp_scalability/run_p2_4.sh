#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
EXP="$ROOT/exp_scalability"
LOG="$EXP/command_logs"
mkdir -p "$LOG"

if ! command -v qemu-riscv64 >/dev/null 2>&1; then
  echo "qemu-riscv64 not found; generating analytic scalability fallback." \
    | tee "$LOG/010_qemu_missing.log"
  python3 "$EXP/estimate_scalability.py" 2>&1 | tee "$LOG/020_generate_scalability_estimate.log"
  exit 0
fi

echo "Build 64x64/128x128 benchmark binaries and collect instruction/cycle counts here." \
  | tee "$LOG/030_scalability_todo.log"
