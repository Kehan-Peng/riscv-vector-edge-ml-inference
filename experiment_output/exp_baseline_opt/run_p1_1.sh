#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
EXP="$ROOT/exp_baseline_opt"
LOG="$EXP/command_logs"
GCC="${RISCV_GCC:-riscv64-unknown-elf-gcc}"
OBJDUMP="${RISCV_OBJDUMP:-riscv64-unknown-elf-objdump}"
QEMU="${QEMU_RISCV64:-qemu-riscv64}"
QEMU_ARGS="${QEMU_RISCV64_ARGS:-}"

mkdir -p "$LOG"

{
  echo "gcc=$GCC"
  echo "objdump=$OBJDUMP"
  echo "qemu=$QEMU"
  echo "qemu_args=$QEMU_ARGS"
} 2>&1 | tee "$LOG/010_tool_versions.log"

missing=0
for tool in "$GCC" "$OBJDUMP" "$QEMU"; do
  if ! command -v "$tool" >/dev/null 2>&1; then
    echo "$tool not found" | tee -a "$LOG/010_tool_versions.log"
    missing=1
  fi
done
if [ "$missing" -ne 0 ]; then
  exit 127
fi

"$GCC" --version | head -1 | tee -a "$LOG/010_tool_versions.log"
"$QEMU" --version | head -1 | tee -a "$LOG/010_tool_versions.log"

"$GCC" -O2 -fno-tree-vectorize -fno-builtin -I"$ROOT/software/include" \
  -c "$EXP/scalar_optimized.c" -o "$EXP/scalar_optimized.o" \
  2>&1 | tee "$LOG/011_compile_scalar_optimized_object.log"

"$OBJDUMP" -d "$EXP/scalar_optimized.o" > "$EXP/opt_disasm.txt" \
  2> "$LOG/012_objdump_scalar_optimized.log"

"$GCC" -O2 -fno-tree-vectorize -fno-builtin -I"$ROOT/software/include" \
  "$EXP/bench_instr_count.c" "$EXP/scalar_optimized.c" \
  -o "$EXP/test_baseline.elf" \
  2>&1 | tee "$LOG/013_compile_test_baseline.log"

"$GCC" -O2 -fno-tree-vectorize -fno-builtin -DUSE_CUSTOM_EXT -I"$ROOT/software/include" \
  "$EXP/bench_instr_count.c" "$EXP/scalar_optimized.c" \
  -o "$EXP/test_ext.elf" \
  2>&1 | tee "$LOG/014_compile_test_ext.log"

"$QEMU" $QEMU_ARGS "$EXP/test_baseline.elf" 2>&1 | tee "$EXP/scalar_instr_count.csv" "$LOG/015_run_baseline_qemu.log"
if "$QEMU" $QEMU_ARGS "$EXP/test_ext.elf" 2>&1 | tee "$EXP/ext_instr_count.csv" "$LOG/016_run_ext_qemu.log"; then
  echo "custom extension binary executed directly" | tee "$LOG/016_ext_mode.log"
else
  echo "stock QEMU rejected custom opcodes; measuring one-instruction custom path with legal RISC-V stubs" | tee "$LOG/016_ext_mode.log"
  "$GCC" -O2 -fno-tree-vectorize -fno-builtin -DUSE_CUSTOM_EXT -DUSE_CUSTOM_EXT_COUNT_STUB \
    -I"$EXP" -I"$ROOT/software/include" \
    "$EXP/bench_instr_count.c" "$EXP/scalar_optimized.c" \
    -o "$EXP/test_ext_count_stub.elf" \
    2>&1 | tee "$LOG/016a_compile_test_ext_count_stub.log"
  "$QEMU" $QEMU_ARGS "$EXP/test_ext_count_stub.elf" \
    2>&1 | tee "$EXP/ext_instr_count.csv" "$LOG/016b_run_ext_count_stub_qemu.log"
fi

python3 "$EXP/make_speedup_table.py" \
  "$EXP/scalar_instr_count.csv" "$EXP/ext_instr_count.csv" "$EXP" \
  2>&1 | tee "$LOG/017_make_speedup_table.log"
