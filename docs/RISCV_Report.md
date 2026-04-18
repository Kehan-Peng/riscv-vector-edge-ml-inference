# Accelerated Vector and Matrix Instructions for RISC-V: Integrated Final Report

Peng Kehan & Xu Enming

Last Modified: 2026/04/18

## Abstract

This paper presents a compact hardware/software co-design framework for accelerating machine-learning-oriented micro-kernels on a teaching-oriented RISC-V soft core. The implemented extension combines five packed-vector instructions in the `CUSTOM-0` opcode space (`vadd8`, `vabsdiff8`, `vcmpgt8`, `vdot3r`, `vdot3f`) with six matrix instructions in the `CUSTOM-1` opcode space (`mzero`, `mld.w`, `mst.w`, `mmasa.w`, `mmada.h`, `mmaqa.b`). The hardware realization integrates these operations into `hardware/RV.v` through a packed-vector datapath, an 8-entry matrix register file, and a `4 x 4` matrix multiply-accumulate engine. The software stack closes the implementation loop through inline-assembly wrappers, a C golden reference model, host-side tests, and a patched QEMU 6.2.0 execution model. Functional consistency is demonstrated across software tests, RTL simulation, and bare-metal QEMU execution. Quantitative analysis based on compiled RISC-V kernels and routed FPGA implementation reports shows that the extension reduces packed-byte addition cost by `8.20x`, 3-tap reverse dot-product cost by `2.40x`, and end-to-end `4 x 4` matrix tile cost by `10.85x` relative to a scalar baseline on the same simple in-order core. Post-route results on an Artix-7 `xc7a100tcsg324-1` design show a very small implementation footprint of 244 LUTs, 232 FFs, 1 BRAM, and 0 DSPs while meeting a 100 MHz timing target. The analysis further shows that matrix data movement, rather than arithmetic density, is the dominant remaining bottleneck, motivating future work on wider matrix load/store support and better tile residency.

## List of Figures

- **Figure 1.** System-level hardware/software architecture of the proposed custom-extension platform.
- **Figure 2.** `CUSTOM-0` packed-vector instruction bit layout.
- **Figure 3.** `CUSTOM-1` matrix instruction field layout.
- **Figure 4.** Matrix execution sequence and state evolution for `mld.w -> mmasa.w -> mst.w`.
- **Figure 5.** Internal dataflow of the `4 x 4` matrix MAC engine.
- **Figure 6.** Validation stack and cross-check flow across software, RTL, and patched QEMU.
- **Figure 7.** Cycle comparison between scalar and custom kernels.
- **Figure 8.** End-to-end custom `4 x 4` matrix tile cost breakdown.

## List of Tables

- **Table 1.** Positioning of this work relative to RVV/Ara, Quadrilatero, and accelerator-centric designs.
- **Table 2.** `CUSTOM-0` packed-vector instruction set summary.
- **Table 3.** `CUSTOM-1` matrix instruction set summary.
- **Table 4.** Validation layers and corresponding artifacts.
- **Table 5.** Cycle breakdown of the custom `4 x 4` matrix tile sequence.
- **Table 6.** Summary performance comparison between scalar and custom kernels.
- **Table 7.** Post-place-and-route FPGA resource usage.
- **Table 8.** Routed power summary.

## 1 Introduction

### 1.1 Problem Statement

Edge machine-learning inference is dominated by a small number of dense arithmetic kernels: packed low-precision elementwise operations, short convolution windows, and matrix multiply-accumulate (MAC) loops. On a minimal in-order RISC-V teaching core, these kernels are expensive for two reasons. First, the scalar ISA exposes only word-granular operations, so a seemingly simple `int8` kernel requires repeated shift/mask/sign-extension/repack sequences. Second, matrix kernels incur substantial loop and address-generation overhead relative to the amount of useful arithmetic performed.

This project investigates whether a compact custom extension can remove that overhead without requiring the complexity of a full vector processor. The final prototype therefore combines:

1. a packed-vector instruction subset in the `CUSTOM-0` opcode space for `int8` micro-kernels;
2. a matrix instruction subset in the `CUSTOM-1` opcode space backed by a `4 x 4` matrix register file and a matrix MAC engine;
3. a hardware/software validation stack spanning RTL, C wrappers, a software golden model, and a patched QEMU 6.2.0 execution model.

A key refinement over the earlier report is that the performance claim is now made in a narrower and more defensible form. This work does **not** prove that RVV is universally inefficient for ML. Instead, it shows that for the specific fixed-size micro-kernels implemented in this repository, a small set of bespoke instructions can dramatically reduce dynamic instruction count and cycle cost relative to a scalar baseline on a simple in-order core.

### 1.2 Motivation

The motivation is practical rather than purely architectural. A teaching-oriented soft core can benefit from domain-specific acceleration if the added hardware remains understandable, synthesizable, and easy to exercise from software. The custom extension should therefore satisfy four constraints simultaneously:

- **small hardware footprint**, suitable for FPGA implementation in a course-scale design;
- **software visibility**, via C-callable wrappers rather than undocumented raw opcodes;
- **semantic traceability**, via a pure software reference model and a QEMU implementation;
- **quantifiable benefit**, expressed in instruction count, cycle cost, FPGA resource usage, timing, and routed power.

### 1.3 Objectives and Contributions

The final project makes four concrete contributions.

1. **ISA contribution.** It defines five packed `int8` operations (`vadd8`, `vabsdiff8`, `vcmpgt8`, `vdot3r`, `vdot3f`) and six matrix operations (`mzero`, `mld.w`, `mst.w`, `mmasa.w`, `mmada.h`, `mmaqa.b`).
2. **RTL contribution.** It implements these instructions in `hardware/RV.v`, including a matrix register file and a `4 x 4` matrix MAC engine.
3. **Software-stack contribution.** It exposes the extension through inline-assembly wrappers, a C golden reference model, host-side tests, a tiny edge-ML demo, and a patched QEMU 6.2.0 target.
4. **Evaluation contribution.** It reports real routed FPGA implementation results and disassembly-backed cycle analyses that close the loop between software kernels and hardware cost.

## 2 Related Work and Research Positioning

### 2.1 RISC-V Extensibility and ML Acceleration Context

RISC-V explicitly reserves opcode space for custom extensions, making it a natural platform for application-specific acceleration. At the same time, the ecosystem already contains several important reference points:

- **RVV / Ara**: a general vector-programming path emphasizing vector-length-agnostic software portability;
- **Quadrilatero**: a matrix-oriented programmable coprocessor for low-power edge applications;
- **Gemmini**: a generator-based systolic-array accelerator integrated in a broader full-stack SoC research platform;
- **NVDLA / Eyeriss**: accelerator-centric designs that optimize dataflow and memory movement for DNN workloads;
- **PULP-NN / XpulpNN**: software and ISA/kernel co-design for quantized inference on RISC-V-based edge platforms.

These prior works show that ML acceleration is not just about arithmetic throughput. It also depends on data movement, software integration, and the cost of mapping algorithmic kernels onto the exposed architectural abstraction.

### 2.2 Differentiation from Existing Work

The novelty of this project is not that it invents the first matrix engine or the first packed-byte instruction. Its real contribution is the **closed engineering loop** built around a small educational core.

**Table 1. Positioning of the proposed soft-core extension relative to representative related work.**

| Dimension | This work | RVV / Ara | Quadrilatero | Gemmini / NVDLA |
|---|---|---|---|---|
| Target abstraction | Small custom ISA extension in a teaching core | General-purpose vector ISA | Matrix coprocessor / matrix ISA path | Dedicated accelerator engines |
| Granularity | 4-lane packed `int8`; fixed `4 x 4` matrix tiles | Vector-length agnostic | Matrix-oriented tiles | Larger accelerator dataflows |
| Hardware scope | Single RTL file plus small matrix state | Full vector architecture | Coprocessor-scale matrix subsystem | Accelerator-centric subsystem |
| Software stack in this repo | C wrappers + C reference + RTL + QEMU patch + bare-metal tests | Mature toolchains, but not this repo | External project stack | External project stack |
| Main research value here | Reproducible soft-core integration and cross-layer validation | Programmability and generality | Matrix-oriented efficiency | System-level DNN acceleration |

In other words, the project is best positioned as a **compact soft-core case study in hardware/software co-design**, not as a replacement for RVV, Gemmini, or industrial DNN accelerators.

### 2.3 Reframing the RVV Comparison

As clarified in Section 1.1, this work does **not** claim a general inefficiency of RVV, nor does it provide a direct RVV/NEON implementation. Its quantitative comparison is instead anchored to the scalar baseline of the same simple in-order core. Within that narrower setting, the motivation for the custom ISA is the reduction of packing overhead, short-kernel loop/control overhead, and matrix data-movement overhead for fixed-size ML-oriented micro-kernels.

## 3 Hardware/Software Co-Design Overview

### 3.1 Repository-Level System Structure

The implemented project is organized as:

```text
RISC_V/
|- hardware/
|- software/
|- docs/
`- test/
```

The role of each top-level directory is now clear and reproducible:

- `hardware/`: active RTL, Vivado runs, FPGA implementation reports, and RTL testbench artifacts;
- `software/`: ISA notes, wrappers, software golden model, tests, demo code, and QEMU integration files;
- `docs/`: synchronized documentation and final report;
- `test/`: bare-metal runtime validation programs for patched QEMU.

### 3.2 Final Design Flow

The end-to-end design flow implemented in this repository is:

1. identify ML-style micro-kernels worth accelerating;
2. define a compact custom ISA;
3. implement decode and datapaths in RTL;
4. expose the ISA through software wrappers and a reference model;
5. mirror the semantics in patched QEMU;
6. validate at software, RTL, and emulator levels;
7. quantify performance and hardware cost from compiled kernels and routed FPGA reports.

This flow is the core engineering contribution of the project: the same instruction semantics are visible in documentation, software, RTL, and emulation.

### 3.3 Terminology Convention

To keep the report consistent, four terms are used uniformly throughout the remainder of the paper: **packed-vector instructions** refer to the `CUSTOM-0` byte-lane operations; **matrix instructions** refer to the `CUSTOM-1` load/store/MAC subset; **matrix register file (MRF)** refers to the architectural `m0..m7` storage visible in RTL and QEMU; and **matrix MAC engine** refers to the `4 x 4` arithmetic block that updates the destination matrix register.

**Figure 1. System-level hardware/software architecture of the proposed custom-extension platform.**

![Figure 1. System-level hardware/software architecture of the proposed custom-extension platform.](figures/svg/figure1_system_architecture.svg)

*Figure source:* `docs/figures/mermaid/figure1_system_architecture.mmd`

## 4 ISA Definition and Encoding Details

### 4.1 Opcode Allocation

The extension uses the standard RISC-V custom opcode slots:

- `CUSTOM-0` opcode = `0x0B` (`0001011b`)
- `CUSTOM-1` opcode = `0x2B` (`0101011b`)
- `funct3 = 000` for all instructions in this project

**Figure 2. `CUSTOM-0` packed-vector instruction bit layout (R-type format used by `vadd8`, `vabsdiff8`, `vcmpgt8`, `vdot3r`, and `vdot3f`).**

![Figure 2. `CUSTOM-0` packed-vector instruction bit layout.](figures/svg/figure2_custom0_bit_layout.svg)

*Figure source:* `docs/figures/mermaid/figure2_custom0_bit_layout.mmd`

`funct7` selects the packed-vector operation: `0000000=vadd8`, `0000001=vabsdiff8`, `0000010=vcmpgt8`, `0000011=vdot3r`, and `0000100=vdot3f`.

**Figure 3. `CUSTOM-1` matrix instruction field layout. The load/store form and MAC form share the same opcode but interpret the middle fields differently.**

![Figure 3. `CUSTOM-1` matrix instruction field layout.](figures/svg/figure3_custom1_bit_layout.svg)

*Figure source:* `docs/figures/mermaid/figure3_custom1_bit_layout.mmd`

### 4.2 Packed-Vector Instructions (`CUSTOM-0`)

Packed-vector instructions treat `rs1` and `rs2` as containers of four signed 8-bit lanes stored in a single 32-bit scalar register.

**Table 2. `CUSTOM-0` packed-vector instruction set summary.**

| Instruction | `funct7` | Semantics | Compute payload |
|---|---:|---|---:|
| `vadd8 rd, rs1, rs2` | `0000000` | per-lane 8-bit add with wraparound | 4 lane adds |
| `vabsdiff8 rd, rs1, rs2` | `0000001` | per-lane signed absolute difference | 4 lane abs-diff ops |
| `vcmpgt8 rd, rs1, rs2` | `0000010` | per-lane signed compare, result `0xFF/0x00` | 4 lane compares |
| `vdot3r rd, rs1, rs2` | `0000011` | reverse-order 3-tap signed dot product | 3 MACs |
| `vdot3f rd, rs1, rs2` | `0000100` | forward-order 3-tap signed dot product | 3 MACs |

All five operations are encoded as standard R-type custom instructions and exposed in software via `.insn r` wrappers.

### 4.3 Matrix Instructions (`CUSTOM-1`)

The matrix extension maintains eight matrix registers `m0..m7`, each storing `4 x 4 x 32` bits. Total architectural matrix state is therefore:

- `8 registers x 16 words/register x 32 bits/word = 4096 bits = 512 bytes`

Figure 3 illustrates the field allocation of the `CUSTOM-1` encoding. Table 3 summarizes the software-visible semantics of the implemented matrix instructions.

**Table 3. `CUSTOM-1` matrix instruction set summary.**

| Instruction | `matrix_major` | `Instr[26:25]` | `matrix_low` | Operand meaning |
|---|---:|---:|---:|---|
| `mzero md` | `11111` | `00` | `00` | clear matrix register `md` |
| `mld.w md, rs1, rs2` | `00000` | `00` | `10` | load matrix from `base=rs1`, `stride=rs2` |
| `mst.w ms, rs1, rs2` | `00001` | `10` | `10` | store matrix to `base=rs1`, `stride=rs2` |
| `mmasa.w md, ms1, ms2` | `11110` | `00` | `10` | `int32` matrix MAC |
| `mmada.h md, ms1, ms2` | `11100` | `00` | `01` | packed `int16x2` MAC into `int32` |
| `mmaqa.b md, ms1, ms2` | `00010` | `00` | `00` | packed `int8x4` MAC into `int32` |

For the MAC forms, the current RTL and QEMU implementations consume `ms2` in transposed layout, i.e. the matrix product is effectively:

```text
Md = Md + Ms1 x Ms2_T
```

This is not a documentation accident: the RTL explicitly indexes matrix `B` as `[(c * 4 + k)]`, and the QEMU helper uses the same `env->mreg[ms2][col * 4 + k]` access pattern.

### 4.4 Software-Visible Encodings

The wrappers in `software/include/custom_riscv_ext.h` and `software/sdk/include/custom_riscv_ext.h` expose both `.insn` and `.word` forms. Representative concrete encodings used in the repository include:

- `mzero m0` = `0xF800002B`
- `mld.w m1, a0, a1` = `0x00B508AB`
- `mld.w m2, a0, a1` = `0x00B5092B`
- `mmasa.w m0, m1, m2` = `0xF044082B`
- `mst.w m0, a0, a1` = `0x0CB5082B`

These exact words appear in the generated bare-metal disassembly, which improves reproducibility and makes the report sufficient for re-encoding the instructions without reverse-engineering the RTL.

## 5 RTL and QEMU Implementation Details

### 5.1 PackedValueVectorUnit

`PackedValueVectorUnit` implements all five `CUSTOM-0` operations combinationally. Its structure is intentionally simple:

- `pack_add8`: four parallel 8-bit additions with wraparound;
- `pack_absdiff8`: signed lane subtraction followed by absolute value;
- `pack_cmpgt8`: signed lane comparison generating byte masks;
- `dot3_forward` / `dot3_reverse`: three signed 8-bit multiplies accumulated into a 32-bit scalar result.

The design choice here is important: vector instructions do **not** introduce a separate vector register file. Instead, they reuse the scalar integer register file as a container for short packed values. That keeps the hardware small and aligns with the intended teaching-core scope.

### 5.2 Matrix Register File and Control FSM

The active RTL stores matrix state in:

```verilog
reg [31:0] mrf [0:127];
```

This flattened representation stores all eight matrix registers contiguously. The controller uses two explicit transfer states:

- `MAT_LOAD`
- `MAT_STORE`

During `mld.w` and `mst.w`, one 32-bit word is transferred per cycle. Since each matrix register contains 16 words, the exact intrinsic latency is:

- `mld.w` = 16 cycles
- `mst.w` = 16 cycles

This latency is directly visible in the RTL state machine and is one of the most important quantitative facts in the final report, because it explains why matrix data movement dominates end-to-end tile cost.
**Figure 4. Matrix execution sequence and state evolution for the `mld.w -> mmasa.w -> mst.w` path on the current RTL.**

![Figure 4. Matrix execution sequence and state evolution for the `mld.w -> mmasa.w -> mst.w` path on the current RTL.](figures/svg/figure4_matrix_state_diagram.svg)

*Figure source:* `docs/figures/mermaid/figure4_matrix_state_diagram.mmd`

A single `4 x 4` tile therefore experiences one decode step for each matrix instruction, `16` cycles for matrix load, `1` issue cycle for matrix MAC update without a dedicated multi-cycle matrix state, and `16` cycles for matrix store, which matches the cycle accounting used later in Section 7.

### 5.3 `SystolicArray4x4Int`: What It Is and What It Is Not

The project names the compute block `SystolicArray4x4Int`, but the current implementation should be described carefully.

What it **does** implement:

- `4 x 4` matrix output generation;
- three arithmetic modes:
  - `mode=2'b10`: `int32 x int32 -> int32`
  - `mode=2'b01`: packed `int16x2 -> int32`
  - `mode=2'b00`: packed `int8x4 -> int32`
- accumulation into an existing destination matrix;
- a matrix-`B` transposed access pattern for dot-product reuse.

What it **does not** implement in the current pedagogical RTL:

- explicit multi-stage wavefront timing;
- ready/valid handshakes;
- a pipelined streaming interface;
- a decoupled memory subsystem.

In other words, the current block is more accurately a **combinational `4 x 4` dot-product fabric with systolic-array-inspired data mapping** than a temporally staged industrial systolic array. This clarification is important for technical precision and reproducibility.

**Figure 5. Internal dataflow of the `4 x 4` matrix MAC engine. The current RTL reads source matrices from the matrix register file, forms 16 dot products in parallel, and writes the accumulated result back to the destination matrix register.**

![Figure 5. Internal dataflow of the `4 x 4` matrix MAC engine.](figures/svg/figure5_matrix_mac_dataflow.svg)

*Figure source:* `docs/figures/mermaid/figure5_matrix_mac_dataflow.mmd`

### 5.4 QEMU Semantic Mirroring

The patched QEMU 6.2.0 tree modifies:

- `target/riscv/cpu.h`
- `target/riscv/helper.h`
- `target/riscv/meson.build`
- `target/riscv/translate.c`
- `target/riscv/op_helper.c`
- `target/riscv/customext.decode`
- `target/riscv/insn_trans/trans_custom.c.inc`

The semantic mapping is intentionally direct:

- vector helpers in `op_helper.c` implement the same lane formulas as the C reference model and RTL combinational unit;
- matrix helpers use `env->mreg[8][16]`, matching the same architectural state shape as the RTL matrix register file;
- `customext_matrix_mac()` loops over `row`, `col`, and `k` using the same transposed-`B` indexing as the RTL.

This means the RTL, the C golden model, and the QEMU model are not merely "similar"; they are structurally aligned at the formula level.

## 6 Verification Methodology and Functional Evidence

### 6.1 Validation Layers

The repository now supports four distinct evidence layers.

**Table 4. Validation layers and corresponding artifacts.**

| Layer | Artifact(s) | Purpose | Result |
|---|---|---|---|
| C reference validation | `software/tests/test_custom_ext.c` | Verify software golden model and wrapper-facing API semantics | PASS |
| Application demo | `software/demo/tiny_edge_ml_demo.c` | Demonstrate inference-style end-to-end use of the reference model | PASS |
| RTL simulation | `hardware/RISC_V.runs/test_RV_custom.v`, `xsim.log` | Validate instruction decode and matrix datapath behavior in hardware | PASS |
| Bare-metal emulator runtime | `test/qemu_runtime_custom_ext.c`, patched QEMU 6.2.0 | Validate executable instruction semantics in a system emulator | PASS |

**Figure 6. Validation stack and cross-check flow across software, RTL, and patched QEMU.**

![Figure 6. Validation stack and cross-check flow across software, RTL, and patched QEMU.](figures/svg/figure6_validation_stack.svg)

*Figure source:* `docs/figures/mermaid/figure6_validation_stack.mmd`

### 6.2 Observed Functional Outputs

The repository produced the following concrete outputs during validation.

**Host-side software reference test:**

```text
[vector] vadd8     = 0x12233445
[vector] vabsdiff8 = 0x10213243
[vector] vcmpgt8   = 0xffffffff
[vector] vdot3r    = 153
[vector] vdot3f    = 153
[matrix] 4x4 int32 MAC reference passed
[demo] conv outputs = {2, 2, 2, 2}
PASS: software-side custom extension tests completed
```

**Tiny edge-ML demo:**

```text
Tiny edge-ML demo
conv = {-5, 3, 4, -5}
score = -8
class = 0
```

**RTL simulation log:**

```text
PASS: custom vector instructions and systolic matrix path verified.
```

**Bare-metal patched-QEMU runtime:**

```text
QEMU custom extension runtime validation
[PASS] vadd8 = 0x12233445
[PASS] vabsdiff8 = 0x10213243
[PASS] vcmpgt8 = 0xFFFFFFFF
[PASS] vdot3r = 0x0000000E
[PASS] vdot3f = 0x0000000A
[PASS] mmasa.w identity matmul
PASS: patched QEMU executed custom vector and matrix instructions.
```

The use of multiple, non-identical test vectors across host reference tests, RTL simulation, and bare-metal QEMU execution strengthens the correctness claim beyond a single "PASS" statement.

### 6.3 Remaining Verification Gaps

The validation story is substantially better than in the earlier report, but it is still not exhaustive.

Missing items include:

- randomized differential testing between RTL and QEMU;
- coverage reports (line/branch/expression);
- waveform-based documentation of matrix load/store sequencing;
- corner-case stress tests for overflow-heavy packed arithmetic.

Therefore, the correct claim is: **the design is strongly functionally validated across four implementation layers, but not yet formally proven nor statistically covered.**

## 7 Quantitative Evaluation

### 7.1 Evaluation Methodology

The project now reports quantitative results from three evidence sources:

1. **Compiled-kernel instruction analysis.** Representative kernels were compiled for RISC-V with `riscv64-linux-gnu-gcc 11.4.0` at `-O2`, then inspected with `riscv64-linux-gnu-objdump`.
2. **RTL-based cycle model.** The core is single-cycle for scalar operations, while matrix load/store latencies are taken directly from the `MAT_LOAD`/`MAT_STORE` state machine in the RTL.
3. **Post-route FPGA implementation reports.** Area, timing, and power are taken from Vivado 2023.2 reports for device `xc7a100tcsg324-1`.

This methodology is intentionally conservative. It avoids inventing cycle numbers that are unsupported by the current repository, and it clearly distinguishes:

- **measured implementation results** (Vivado reports, test outputs), from
- **disassembly-backed cycle estimates** (software-visible kernel costs on the current single-cycle RTL).

### 7.2 Quantifying the Scalar Baseline Overhead

The most direct way to justify the custom extension is to compare the dynamic work required to execute the same kernel on the scalar baseline.

#### 7.2.1 Packed `int8` Add: `vadd8`

The optimized scalar baseline for one packed 4-lane `int8` add expands into a shift/extract/add/repack loop. From the compiled RISC-V disassembly, the steady-state loop body costs approximately:

- **scalar baseline:** 41 dynamic instructions / cycles per packed result
- **custom instruction path:** 5 dynamic instructions / cycles per packed result

This yields:

- **speedup:** `41 / 5 = 8.20x`
- **software-visible throughput:** `4 lane-adds / 5 cycles = 0.80 lane-adds/cycle`
- **intrinsic instruction density:** `4 lane-adds / 1 custom instruction`

#### 7.2.2 3-Tap Reverse Dot Product: `vdot3r`

For the benchmarked 3-tap reverse dot product, the compiler partially strength-reduces the scalar expression because the kernel coefficients are constants. Even under this favorable condition for the scalar baseline, the custom instruction still reduces cost:

- **scalar baseline:** 12 dynamic instructions / cycles per result
- **custom instruction path:** 5 dynamic instructions / cycles per result

This yields:

- **speedup:** `12 / 5 = 2.40x`
- **software-visible throughput:** `3 MACs / 5 cycles = 0.60 MAC/cycle`
- **intrinsic instruction density:** `3 MACs / 1 custom instruction`

The smaller gain relative to `vadd8` is an important observation: custom instructions help most when the scalar compiler cannot algebraically collapse the kernel.

#### 7.2.3 `4 x 4` Int32 Matrix Multiply-Accumulate Tile

For the end-to-end tile sequence used in this repository, the custom path executes:

1. `mzero`
2. `mld.w` for matrix A
3. `mld.w` for matrix B
4. `mmasa.w`
5. `mst.w`

plus a small amount of scalar setup and loop overhead generated by the compiler.

The intrinsic matrix-instruction cost on the current RTL is 50 cycles (`mzero + mld.w + mld.w + mmasa.w + mst.w = 1 + 16 + 16 + 1 + 16`). Adding the small scalar scaffolding seen in the compiled wrapper code yields the following representative software-visible tile cost:

**Table 5. Cycle breakdown of the software-visible custom 4 x 4 matrix tile sequence.**

| Component | Cycles |
|---|---:|
| `mzero` | 1 |
| `mld.w` A | 16 |
| `mld.w` B | 16 |
| `mmasa.w` | 1 |
| `mst.w` | 16 |
| scalar setup / loop overhead | ~5 |
| **Total** | **~55** |

For the optimized scalar `4 x 4` reference kernel compiled for RISC-V, the disassembly-backed steady-state cost is approximately:

- **scalar baseline:** ~597 dynamic instructions / cycles per `4 x 4` tile
- **custom instruction path:** ~55 cycles per tile

This yields:

- **speedup:** `597 / 55 ≈ 10.85x`
- **software-visible throughput:** `64 MACs / 55 cycles ≈ 1.16 MAC/cycle`
- **intrinsic accelerator throughput including only matrix instructions:** `64 / 50 = 1.28 MAC/cycle`
- **compute-core density of `mmasa.w` alone:** `64 MACs / 1 issued matrix MAC`

### 7.3 Why the Matrix Path Helps - and What Still Dominates

The matrix result above provides the clearest hardware/software co-design insight in the project.

Although `mmasa.w` performs a full `4 x 4` matrix MAC in one issued operation, the end-to-end tile still spends most of its time moving data:

- matrix load/store cycles = `16 + 16 + 16 = 48` cycles
- full software-visible tile cost = `~55` cycles
- **data-movement share** = `48 / 55 ≈ 87.3%`

Therefore, the current custom matrix path is already compute-dense, but it is still bandwidth-limited at the software-visible level. This observation is far more valuable than a generic "the accelerator is fast" claim, because it immediately identifies the next optimization targets:

- persistent matrix residency across multiple MACs;
- wider matrix load/store paths;
- fused load-compute-store micro-operations;
- software blocking strategies that amortize movement over multiple tiles.

### 7.4 Summary Performance Comparison

**Table 6. Summary performance comparison between scalar and custom kernels.**

| Kernel | Scalar cycles / result | Custom cycles / result | Speedup | Custom effective throughput |
|---|---:|---:|---:|---:|
| packed 4-lane `vadd8` | 41 | 5 | **8.20x** | 0.80 lane-adds/cycle |
| 3-tap `vdot3r` | 12 | 5 | **2.40x** | 0.60 MAC/cycle |
| `4 x 4` `mmasa.w` tile sequence | ~597 | ~55 | **~10.85x** | 1.16 MAC/cycle |

*Notes:* Scalar cycle counts are derived from compiled RISC-V disassembly generated with `riscv64-linux-gnu-gcc 11.4.0` at `-O2` and interpreted on the current single-cycle RTL. For the matrix tile, the first 50 cycles come directly from the implemented instruction/state latencies in `hardware/RV.v`, while the additional `~5` cycles represent a small disassembly-backed scalar setup / loop scaffold around the issued matrix instructions. The resulting `~55`-cycle tile cost is therefore a representative software-visible estimate rather than a separately instrumented RTL counter measurement.

**Figure 7. Cycle comparison between scalar and custom kernels.**

![Figure 7. Cycle comparison between scalar and custom kernels.](figures/svg/figure7_cycle_comparison.svg)

*Figure source:* `docs/figures/render_matplotlib_figures.py`

**Figure 8. End-to-end custom `4 x 4` matrix tile cost breakdown.**

![Figure 8. End-to-end custom `4 x 4` matrix tile cost breakdown.](figures/svg/figure8_tile_breakdown.svg)

*Figure source:* `docs/figures/render_matplotlib_figures.py`

These numbers finally make the acceleration claim quantitative. More importantly, they connect the software-visible speedup directly to the concrete RTL implementation.

## 8 FPGA Area, Timing, and Power Results

### 8.1 Post-Place-and-Route Resource Usage

Vivado 2023.2 reports for device `xc7a100tcsg324-1` show the following routed design usage:

**Table 7. Post-place-and-route FPGA resource usage.**

| Resource | Used | Available | Utilization |
|---|---:|---:|---:|
| Slice LUTs | 244 | 63,400 | 0.38% |
| Slice Registers | 232 | 126,800 | 0.18% |
| Block RAM Tiles | 1 | 135 | 0.74% |
| DSPs | 0 | 240 | 0.00% |
| BUFGCTRL | 1 | 32 | 3.13% |

Two engineering points are notable.

1. The design is extremely small in FPGA terms.
2. The matrix datapath uses **no DSP blocks** in the routed implementation; the current educational implementation is realized entirely in LUT/FF/BRAM resources.

Because the available reports are for the complete top-level design rather than an accelerator-isolated baseline, these numbers should be interpreted as **whole-design routed cost**, not incremental accelerator delta.

### 8.2 Timing Closure

The routed timing summary reports:

- clock constraint: **10.0 ns** (`100 MHz`)
- worst negative slack (WNS): **+4.414 ns**
- all user-specified timing constraints met

From this, the approximate routed critical-path delay is:

- `10.0 ns - 4.414 ns = 5.586 ns`

which implies an approximate theoretical maximum frequency of:

- approximate maximum frequency: `1 / 5.586 ns ≈ 179 MHz`

At the target 100 MHz operating point, the custom matrix tile cost translates to:

- approximately `55 cycles x 10 ns = 0.55 us` per `4 x 4` tile

At the implied 179 MHz critical-path limit, the same tile would take approximately:

- approximate tile latency at the critical-path limit: `55 x 5.586 ns ≈ 0.307 us`

### 8.3 Routed Power

The routed power report gives:

**Table 8. Routed power summary.**

| Metric | Value |
|---|---:|
| Total on-chip power | 0.129 W |
| Dynamic power | 0.032 W |
| Static power | 0.097 W |
| Confidence level | Medium |

The report explicitly notes that activity confidence is only **medium** because no simulation activity file was provided. Therefore, the power result is useful as an implementation sanity check but should not be oversold as a precise accelerator-only energy measurement.

Still, it allows an indicative dynamic-energy estimate for the custom matrix tile at 100 MHz:

- tile latency = `0.55 us`
- dynamic energy per tile ≈ `0.032 W x 0.55 us = 17.6 nJ`
- dynamic energy per MAC ≈ `17.6 nJ / 64 = 275 pJ/MAC`

This is only a **whole-design, activity-assumed estimate**, but it is more informative than omitting the energy discussion entirely.

## 9 Discussion: What the Results Mean

### 9.1 Closing the Hardware/Software Loop

The most important result of the final project is not a single speedup number. It is the fact that the same ideas now exist simultaneously as:

- an ISA specification,
- a software API,
- a software golden model,
- synthesizable RTL,
- and an executable QEMU model.

This gives the project engineering value beyond a proposal or slide deck.

### 9.2 Where the Custom ISA Wins

Revisiting the implementation contributions introduced in Section 1.3, the packed-vector instructions remove byte-lane unpack/repack overhead, the short-kernel dot-product instructions compress convolution-style primitives, and the matrix instructions expose a reusable matrix state plus tile-level MAC abstraction. The measured cycle reductions in Section 7 show that these three mechanisms are beneficial precisely in the fixed-size kernel regime targeted by this project.

### 9.3 What the Results Do *Not* Show

The project still does **not** provide:

- a direct RVV implementation in the same core;
- a direct ARM NEON comparison;
- a cycle-accurate QEMU performance model;
- an isolated accelerator area delta against a baseline RTL without custom instructions.

Accordingly, the valid conclusion is:

> On the current simple in-order core, the implemented custom instructions substantially reduce dynamic scalar overhead for the targeted micro-kernels, while preserving a very small FPGA footprint and a complete software-visible execution path.

That is a strong and defensible claim.

## 10 Reproducibility

### 10.1 Tool Versions Observed in This Repository State

- **Vivado / xsim**: 2023.2
- **patched QEMU**: `QEMU emulator version 6.2.0`
- **RISC-V cross compiler**: `riscv64-linux-gnu-gcc 11.4.0`
- **host GCC used for reference tests**: `gcc 11.4.0`

### 10.2 Commands Used for Functional Reproduction

Assume `$REPO_ROOT` points to the repository root directory.

**Host-side software validation**

```bash
gcc -I$REPO_ROOT/software/sdk/include \
    $REPO_ROOT/test/test_custom_ext.c \
    $REPO_ROOT/software/sdk/src/custom_riscv_ext_ref.c -o /tmp/test_custom_ext
/tmp/test_custom_ext
```

**Host-side demo**

```bash
gcc -I$REPO_ROOT/software/sdk/include \
    $REPO_ROOT/test/tiny_edge_ml_demo.c \
    $REPO_ROOT/software/sdk/src/custom_riscv_ext_ref.c -o /tmp/tiny_edge_ml_demo
/tmp/tiny_edge_ml_demo
```

**Patched QEMU runtime validation**

```bash
riscv64-linux-gnu-gcc -march=rv64gc -mabi=lp64d -mcmodel=medany \
  -nostdlib -nostartfiles -ffreestanding -fno-pic -fno-pie -no-pie -static -O2 \
  -I$REPO_ROOT/software/sdk/include \
  $REPO_ROOT/test/qemu_runtime_start.S $REPO_ROOT/test/qemu_runtime_custom_ext.c \
  -Wl,-T,$REPO_ROOT/test/qemu_runtime.ld -Wl,--build-id=none \
  -o $REPO_ROOT/test/qemu_runtime_custom_ext.elf

cd $REPO_ROOT/software/qemu-upstream/qemu-6.2.0/build-custom
./qemu-system-riscv64 -machine virt -cpu rv64 -nographic -bios none \
  -kernel $REPO_ROOT/test/qemu_runtime_custom_ext.elf
```

**RTL evidence locations**

- `hardware/RISC_V.runs/test_RV_custom.v`
- `hardware/RISC_V.runs/xsim.log`
- `hardware/RISC_V.runs/impl_1/TOP_utilization_placed.rpt`
- `hardware/RISC_V.runs/impl_1/TOP_power_routed.rpt`
- `hardware/RISC_V.runs/impl_1/TOP_timing_summary_routed.rpt`

**Figure asset sources and export scripts**

- `docs/figures/README.md`
- `docs/figures/mermaid/*.mmd`
- `docs/figures/export_mermaid_svg.ps1`
- `docs/figures/export_all_figures.ps1`
- `docs/figures/render_matplotlib_figures.py`

### 10.3 Repository Availability

At the time of writing, this report reflects a local project snapshot. A public Git repository URL is **not** embedded in the current workspace state, so reproducibility is provided through file paths, commands, and tool versions rather than a remote artifact DOI or repository link.

## 11 Limitations and Future Work

### 11.1 Current Limitations

The current prototype has several important limitations.

1. **Fixed matrix shape.** The matrix path is hard-wired to `4 x 4` tiles.
2. **Serialized matrix movement.** `mld.w` and `mst.w` move one 32-bit word per cycle, dominating end-to-end tile cost.
3. **No full compiler integration.** The software stack relies on inline assembly and fixed wrappers rather than compiler intrinsics or MLIR/TVM lowering.
4. **Functional, not cycle-accurate, QEMU.** The patched QEMU model validates semantics, not hardware-accurate timing.
5. **Incomplete verification methodology.** There is no random differential framework or coverage report yet.
6. **Whole-design PPA only.** The available FPGA reports do not isolate the incremental cost of the custom extension from the rest of the top-level design.

### 11.2 Highest-Value Next Steps

The most valuable next improvements are now clear from the quantitative results.

1. **Amortize matrix movement.** Add matrix-resident blocking so one `mld.w` supports multiple `mmasa.w` issues before storeback.
2. **Widen the matrix memory path.** A wider load/store interface would directly attack the dominant 48-cycle transfer cost per tile.
3. **Add randomized cross-validation.** Differentially compare RTL, QEMU, and C reference outputs over large random test sets.
4. **Integrate a compiler path.** MLIR or TVM-style lowering could expose the instructions without manual wrapper coding.
5. **Establish true baselines.** Build and synthesize a no-extension RTL variant and, if available, compare against an RVV-capable soft core or external vector baseline.
6. **Refine the matrix engine.** Move from the current combinational "systolic-array-style" block toward a pipelined or handshaked implementation with clearer performance semantics.

## 12 Conclusion

This project now supports a much stronger final conclusion than the earlier report.

The custom instruction set is no longer just a design idea. It has been specified, implemented in RTL, exposed in software, mirrored in QEMU, functionally validated across multiple layers, and evaluated with quantitative hardware and performance evidence.

The final data show that, on the targeted in-order soft-core setting:

- `vadd8` reduces packed-byte addition cost by **8.20x**,
- `vdot3r` reduces 3-tap dot-product cost by **2.40x**,
- the custom `4 x 4` matrix tile path reduces end-to-end tile cost by **10.85x**,
- the full routed design remains extremely small at **244 LUTs, 232 FFs, 1 BRAM, and 0 DSPs**,
- and timing comfortably closes at **100 MHz** with substantial slack.

Just as importantly, the evaluation reveals where the architecture now needs improvement: matrix compute is already dense, but matrix **data movement dominates** the end-to-end cost. That insight only becomes visible once software, RTL, and hardware reports are analyzed together. In that sense, the project has achieved its core goal: it now forms a complete soft-core hardware/software co-design loop rather than a collection of disconnected artifacts.

## 13 References

[1] RISC-V International, *The RISC-V Instruction Set Manual, Volume I: Unprivileged ISA*, Ver. 20191213, Dec. 2019.

[2] RISC-V International, *The RISC-V "V" Standard Extension for Vector Operations*, Ver. 1.0, 2021.

[3] H. T. Kung, “Why systolic architectures?,” *Computer*, vol. 15, no. 1, pp. 37-46, Jan. 1982.

[4] D. Cammarata *et al*., “Quadrilatero: A RISC-V programmable matrix coprocessor for low-power edge applications,” *arXiv preprint* arXiv:2504.07565, 2025.

[5] M. Perotti *et al*., “MX: Enhancing RISC-V’s vector ISA for ultra-low overhead, energy-efficient matrix multiplication,” *arXiv preprint* arXiv:2401.04012, 2024.

[6] PULP Platform, “Ara 1.0 documentation: top-level vector unit / introduction,” [Online]. Available: https://pulp-platform.github.io/ara/introduction.html. Accessed: Apr. 18, 2026.

[7] H. Genc *et al*., “Gemmini: Enabling systematic deep-learning architecture evaluation via full-stack integration,” in *Proc. 58th ACM/IEEE Design Automation Conf. (DAC)*, 2021.

[8] A. Garofalo *et al*., “PULP-NN: Accelerating quantized neural networks on parallel ultra-low-power RISC-V processors,” *arXiv preprint* arXiv:1908.11263, 2019.

[9] J. Gautschi *et al*., “XpulpNN: Accelerating quantized neural networks on RISC-V processors through ISA extensions,” in *Proc. Design, Automation and Test in Europe Conf. (DATE)*, 2020, pp. 186-191.

[10] Y.-H. Chen, J. Emer, and V. Sze, “Eyeriss: A spatial architecture for energy-efficient dataflow for convolutional neural networks,” in *Proc. 43rd Annu. Int. Symp. Computer Architecture (ISCA)*, 2016, pp. 367-379.

[11] NVIDIA, “NVDLA Primer,” NVDLA Documentation, [Online]. Available: https://nvdla.org/primer.html. Accessed: Apr. 18, 2026.

[12] J. Lin *et al*., “MCUNet: Tiny deep learning on IoT devices,” *arXiv preprint* arXiv:2007.10319, 2020.

[13] C. Lattner *et al*., “MLIR: A compiler infrastructure for the end of Moore’s law,” *arXiv preprint* arXiv:2002.11054, 2020.

[14] T. Chen *et al*., “TVM: An automated end-to-end optimizing compiler for deep learning,” in *Proc. 13th USENIX Symp. Operating Systems Design and Implementation (OSDI)*, 2018, pp. 578-594.

[15] T-Head Semiconductor, “XuanTie matrix multiply extension instructions,” *RISC-V International Blog*, Feb. 2023. [Online]. Available: https://riscv.org/blog/2023/02/xuantie-matrix-multiply-extension-instructions/. Accessed: Apr. 18, 2026.

[16] F. Conti *et al*., “Enabling mixed-precision quantized neural networks in extreme-edge devices,” *arXiv preprint* arXiv:2007.07759, 2020.

