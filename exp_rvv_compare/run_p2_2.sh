#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
EXP="$ROOT/exp_rvv_compare"
LOG="$EXP/command_logs"
mkdir -p "$LOG"

if ! command -v riscv64-unknown-elf-gcc >/dev/null 2>&1 || ! command -v spike >/dev/null 2>&1; then
  echo "RVV GCC and/or Spike not found; generating analytic fallback estimates." \
    | tee "$LOG/010_rvv_tools_missing.log"
  python3 "$EXP/estimate_rvv_instrs.py" 2>&1 | tee "$LOG/020_generate_rvv_estimated.log"
  exit 0
fi

riscv64-unknown-elf-gcc -O2 -march=rv64gcv -mabi=lp64d "$EXP/rvv_kernel.c" \
  -o "$EXP/rvv_kernel.elf" 2>&1 | tee "$LOG/030_compile_rvv.log"

spike --isa=RV64IMAFDCV -l --log-commits pk "$EXP/rvv_kernel.elf" \
  2> "$EXP/rvv_commits.log" | tee "$LOG/040_run_spike_stdout.log"

echo "Parse rvv_commits.log for user-mode commits and write rvv_instr_count.csv here." \
  | tee "$LOG/050_parse_todo.log"
