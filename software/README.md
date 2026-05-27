# Software Package for Custom Vector / Matrix Extensions

This directory contains the software-side support package for the custom RISC-V packed-vector and matrix instructions implemented in `hardware/RV.v`.

## Directory overview

- `docs/custom_riscv_vector_matrix_isa_spec.md`
  - Formal ISA note with 32-bit encodings and `.insn` / `.word` usage
- `include/custom_riscv_ext.h`
  - Inline assembly wrappers for the custom hardware instructions
- `include/custom_riscv_ext_ref.h`
  - Pure C reference API declarations
- `src/custom_riscv_ext_ref.c`
  - Pure software reference implementations
- `tests/test_custom_ext.c`
  - Functional regression test
- `tests/benchmark_custom_ext.c`
  - Cycle-count benchmark scaffold
- `demo/tiny_edge_ml_demo.c`
  - Small edge-ML style demonstration
- `qemu/`
  - QEMU integration package and version-specific patch assets
- `qemu-upstream/qemu-6.2.0/`
  - Real upstream QEMU 6.2.0 tree patched and built in this project

## Current validation state

- RTL behavioral verification passed in XSIM.
- Software functional test passed against the reference model.
- Tiny edge-ML demo passed against the reference model.
- QEMU 6.2.0 patched tree built successfully to `riscv64-softmmu`.
- A bare-metal custom-instruction ELF executed successfully on the patched QEMU system emulator.

## Naming conventions

- Canonical hardware decode names:
  - `VEC_ADD8`
  - `VEC_ABSDIFF`
  - `VEC_CMPGT`
  - `VEC_DOT3R`
  - `VEC_DOT3F`
- Canonical software wrapper names:
  - `customext_vadd8`
  - `customext_vabsdiff8`
  - `customext_vcmpgt8`
  - `customext_vdot3r`
  - `customext_vdot3f`
- Legacy mnemonic aliases kept for compatibility:
  - `V`, `VR`, `VCOM`, `CONV3`, `MUL3`

## Build notes

- Vector wrappers use standard RISC-V `CUSTOM-0` inline assembly via `.insn r`.
- Matrix wrappers use fixed-register helpers and raw `.word` encodings.
- On non-RISC-V hosts, use the software reference model for correctness checks.
- For the patched QEMU 6.2.0 integration, see `qemu/README.md` and `qemu/README_RISCV_CUSTOM.md`.
