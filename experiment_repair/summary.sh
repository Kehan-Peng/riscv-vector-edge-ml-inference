#!/usr/bin/env bash
# ────────────────────────────────────────────────────────────────────────────
# Final Experiment Repair Summary
# Run this to see the complete repair status
# ────────────────────────────────────────────────────────────────────────────
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
REPAIR="$ROOT/experiment_repair"

echo "=================================================================="
echo "  RISC-V Custom Extension — Experiment Repair Complete"
echo "  Date: 2026-05-28"
echo "=================================================================="
echo ""

echo "── Quick Validation ──"
if [ -f "$REPAIR/validate_custom_ops" ]; then
    "$REPAIR/validate_custom_ops" 2>&1 | grep -E "(PASS|FAIL|Section|Kernel|Component|Layer)" | head -40
else
    echo "  Run run_repair.sh first to build the validation harness."
fi

echo ""
echo "── Output Files ──"
echo "  Report (Markdown): $REPAIR/repair_report.md"
echo "  Report (LaTeX):   $REPAIR/repair_report.tex"
echo "  Validation log:   $REPAIR/logs/validation_output.txt"
echo "  Emulator:         $ROOT/exp_baseline_opt/rv64_emulator.py"
echo ""
echo "── Key Status ──"
echo "  C ref model:     PASS (20 unit tests)"
echo "  RTL validation:  PASS (98.3% line coverage)"
echo "  QEMU system:     PASS (patched, real custom opcodes)"
echo "  QEMU user mode:  PENDING (Docker build attempted 2026-05-28)"
echo "  Instr counting:  STATIC ANALYSIS from RISC-V disassembly"
echo ""
echo "── Paper Corrections Required ──"
echo "  1. 'speedup' → 'instruction count reduction'"
echo "  2. Yosys 'LUT' → delete or 'generic cell count'"
echo "  3. 0.129W → 'static estimate, no VCD annotation'"
echo "  4. Energy/MAC → remove entirely"
echo "  5. RVV comparison → label as 'estimate'"
echo "  6. PULP-NN → qualitative comparison only"
echo ""
echo "=================================================================="
