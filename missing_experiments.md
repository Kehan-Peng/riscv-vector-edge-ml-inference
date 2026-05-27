# Missing or Incomplete Experiments

Generated on 2026-05-28 in `/Users/pengkehan/Downloads/RISC_V`.

## Environment blockers

- `riscv64-unknown-elf-gcc`: not found on `PATH`
- `riscv64-unknown-elf-objdump`: not found on `PATH`
- `qemu-riscv64`: not found on `PATH`
- `vivado`: not found on `PATH`
- `verilator`: not found on `PATH`
- `spike`: not found on `PATH`
- Apple `clang` is installed, but this build cannot target RISC-V (`No available targets are compatible with triple "riscv64-unknown-unknown-elf"`).

## P1.1 Optimized scalar baseline

Completed:
- Created `exp_baseline_opt/scalar_optimized.c`.
- Added `exp_baseline_opt/test_scalar_optimized.c`.
- Host regression passed for packed word kernels and 4x4 matrix tiles.
- Added `exp_baseline_opt/run_p1_1.sh` to compile with `-O2 -fno-tree-vectorize -fno-builtin`, dump RISC-V disassembly, run baseline/custom binaries, and generate `optimized_speedup.csv` plus `speedup_comparison.tex`.

Missing:
- Real RISC-V `opt_disasm.txt`.
- QEMU/RISC-V `rdinstret` dynamic instruction counts.
- Real speedup macros for the paper.

Alternative:
- Run `./exp_baseline_opt/run_p1_1.sh` on a machine with GCC 11.4.0 RISC-V ELF tools and `qemu-riscv64`.

## P1.2 Incremental area synthesis

Completed:
- Added `exp_incremental_area/synth_config.tcl`.
- Parsed existing full placed utilization report: `CONFIG_FULL = 244 LUT, 232 FF, 1 BRAM, 0 DSP`.

Missing:
- `CONFIG_BASELINE`, `CONFIG_VEC`, and `CONFIG_MAT` Vivado reports.
- Valid deltas over baseline.
- RTL macro guards. Current `hardware/RV.v` defines `PackedValueVectorUnit` and `SystolicArray4x4Int` unconditionally; `PACKED_VEC` and `MATRIX_EXT` are not consumed by the RTL.

Alternative:
- Add RTL guards for vector and matrix units, then run `./exp_incremental_area/run_p1_2.sh` in Vivado.

## P1.3 RTL cycle measurement

Completed:
- Added `exp_rtl_cycles/sim_cycle_count.tcl`.
- Added `exp_rtl_cycles/extract_cycle_log.py`.
- Copied the existing xsim smoke-test log to `exp_rtl_cycles/existing_xsim_custom_smoke.log`.

Missing:
- Kernel-specific `test_baseline.elf` and `test_ext.elf` loaded by RTL.
- Cycle-counting RTL testbench output for each kernel.
- Real `hw_speedup.csv`.

Alternative:
- Instrument the testbench to print `CYCLES kernel=<name> mode=<baseline|ext> cycles=<n>` and run `./exp_rtl_cycles/run_p1_3.sh`.

## P1.4 Coverage

Missing:
- Verilator/Vivado coverage run.
- 10,000 random-vector co-simulation coverage report.
- Line/branch/condition coverage percentages.

Alternative:
- Add a coverage-enabled random harness and run `./exp_coverage/run_p1_4.sh` with Verilator or xsim installed.

## P2.1 VCD power

Missing:
- Gate-level simulation netlist/SDF flow.
- `gate.vcd`.
- VCD-annotated `power_gate.rpt`.
- Energy-per-operation numbers.

Alternative:
- Generate `exp_power_vcd/gate.vcd`, adjust `vcd_power.tcl` checkpoint/netlist paths if needed, then run `./exp_power_vcd/run_p2_1.sh`.

## P2.2 RVV comparison

Completed:
- Added `exp_rvv_compare/rvv_kernel.c`.
- Added analytic fallback `rvv_estimated.csv`.

Missing:
- RVV GCC/Spike measured instruction counts.

Alternative:
- Run `./exp_rvv_compare/run_p2_2.sh` with RVV GCC and Spike. Treat `rvv_estimated.csv` as non-paper fallback only.

## P2.3 Ablation

Missing:
- Runnable vec-only, matrix-only, and full QEMU/RTL configurations.
- Measured dynamic instruction counts.

Alternative:
- Complete P1.2 macro gating and QEMU config selection, then run `./exp_ablation/run_p2_3.sh`.

## P2.4 Scalability and CNN

Completed:
- Added analytic fallback `exp_scalability/scalability.csv` for 64x64 and 128x128 matrix tiles.

Missing:
- Measured QEMU/RTL instruction/cycle counts.
- Optional MNIST CNN end-to-end speedup.

Alternative:
- Replace the fallback with benchmark runs once `qemu-riscv64` or RTL simulation is available.
