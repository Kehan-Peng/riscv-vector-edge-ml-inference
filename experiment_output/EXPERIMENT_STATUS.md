# Experiment Status

Generated on 2026-05-28 under `/Users/pengkehan/Downloads/RISC_V`.

## P1.1 Optimized scalar baseline

Status: measured for optimized scalar and custom instruction-count path.

Tool flow:
- Docker image: `ubuntu:22.04` on amd64 emulation.
- Compiler: `riscv64-linux-gnu-gcc` 11.4.0.
- Simulator: `qemu-riscv64` 6.2.0 user mode.
- Compile flags: `-O2 -fno-tree-vectorize -fno-builtin`.

Measured dynamic instruction counts:

| Kernel | Optimized scalar | Custom path | Reduction |
| --- | ---: | ---: | ---: |
| vadd8 | 235666 | 67916 | 3.470x |
| vabsdiff8 | 298875 | 82292 | 3.632x |
| vcmpgt8 | 274000 | 63291 | 4.329x |
| dot3 | 252500 | 60167 | 4.197x |
| matmul4x4 | 364500 | 73958 | 4.928x |

Important note:
- Stock `qemu-riscv64` rejects the real custom opcodes with `Illegal instruction`.
- The custom-path counts are measured by replacing each custom intrinsic with
  one legal RISC-V instruction while preserving the same C benchmark, loop
  structure, compiler, flags, and QEMU `rdinstret` measurement. This is a
  measured software-visible instruction path length, not a semantic QEMU run of
  the custom opcodes.

Generated:
- `exp_baseline_opt/opt_disasm.txt`
- `exp_baseline_opt/scalar_instr_count.csv`
- `exp_baseline_opt/ext_instr_count.csv`
- `exp_baseline_opt/optimized_speedup.csv`
- `exp_baseline_opt/speedup_comparison.tex`
- `exp_baseline_opt/metrics.tex`

## P1.2 Incremental area

Status: measured with open-source Yosys synthesis.

Tool flow:
- Docker image: `hdlc/yosys:latest`.
- Same RTL source with `PACKED_VEC` and `MATRIX_EXT` macro guards.
- Four configurations synthesized: baseline, vector-only, matrix-only, full.

Measured Yosys coarse resource proxy:

| Config | LUT/cell proxy | Delta | FF | Delta |
| --- | ---: | ---: | ---: | ---: |
| CONFIG_BASELINE | 362 | 0 | 50 | 0 |
| CONFIG_VEC | 849 | 487 | 100 | 50 |
| CONFIG_MAT | 29543 | 29181 | 330 | 280 |
| CONFIG_FULL | 29667 | 29305 | 330 | 280 |

Generated:
- `exp_incremental_area/yosys_area.csv`
- `exp_incremental_area/incremental_area.csv`
- `exp_incremental_area/area_table.tex`

Limitation:
- ABC LUT4 mapping was attempted but was too slow under amd64 emulation on
  Apple Silicon. The reported `LUT` column should be described as a Yosys
  technology-independent cell/LUT-equivalent proxy, not Artix-7 post-route LUTs.

## P1.3 RTL cycle measurement

Status: RTL functional smoke measured; kernel-level speedup still not measured.

Measured:
- Verilator built and ran `hardware/RV.v` + `test/test_RV_custom.v`.
- Result: `PASS: custom vector instructions and systolic matrix path verified.`
- Finish time: 805 ns with 10 ns clock, approximately 80.5 cycles for the
  deterministic smoke program.

Blocked:
- No checked-in kernel program loader emits
  `CYCLES kernel=<name> mode=<baseline|ext> cycles=<n>`.
- Use P1.1 instruction-count reduction in the paper and state that
  cycle-accurate kernel speedups are pending.

## P1.4 Coverage

Status: measured and improved above the required 90% line coverage target.

Tool flow:
- Verilator 5.048 with `--coverage`.
- Top: `test_RV_directed_coverage`.
- RTL: `hardware/RV.v` with `PACKED_VEC` and `MATRIX_EXT`.

Final coverage:
- Line: 98.3% (118/120)
- Branch: 85.0% (34/40)
- Toggle: 65.6% (1517/2314)
- Expression: 73.7% (56/76)

Generated:
- `exp_coverage/coverage_summary.txt`
- `exp_coverage/coverage_statement.tex`
- `exp_coverage/coverage.info`
- `exp_coverage/coverage.dat`
- `exp_coverage/test_RV_directed_coverage.v`

## V6 Numeric precision consistency

Status: RTL versus embedded C-style reference checks measured.

Confirmed by directed Verilator assertions:
- Packed `vadd8` wraps per uint8 lane.
- Packed `vabsdiff8` uses signed int8 lanes, 9-bit temporary difference, and
  stores the low 8 bits.
- Packed `vcmpgt8` uses signed int8 comparisons.
- `dot3` uses signed int8 lanes and signed 32-bit accumulation.
- Matrix int8/int16/int32 MMAC accumulates signed products into 32-bit words.
- Overflow is modular 32-bit wraparound; no saturation or rounding is
  implemented.

Generated:
- `exp_coverage/numeric_consistency_report.txt`

Limitation:
- Stock `qemu-riscv64` cannot execute the custom opcodes, so this is not yet a
  three-way C/QEMU/RTL semantic comparison.

## P2 items

- P2.1 VCD power: skipped; no gate-level netlist/SDF/VCD flow available.
- P2.2 RVV: estimated only; no Spike/RVV container was available.
- P2.3 Ablation: not measured; custom-opcode QEMU path remains blocked.
- P2.4 Scalability/CNN: analytic estimates only, not acceptance-critical data.
