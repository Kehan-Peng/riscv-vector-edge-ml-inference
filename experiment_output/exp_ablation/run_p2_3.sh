#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
EXP="$ROOT/exp_ablation"
LOG="$EXP/command_logs"
mkdir -p "$LOG"

if ! command -v qemu-riscv64 >/dev/null 2>&1; then
  echo "qemu-riscv64 not found; cannot run vec-only/matrix-only/full ablation." \
    | tee "$LOG/010_qemu_missing.log"
  exit 127
fi

echo "Build and run CONFIG_VEC, CONFIG_MAT, CONFIG_FULL binaries here." \
  | tee "$LOG/020_ablation_todo.log"
