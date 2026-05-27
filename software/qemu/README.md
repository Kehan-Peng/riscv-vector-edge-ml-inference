# QEMU Integration Package

This directory contains the software-side package for integrating the custom vector / matrix instructions into a QEMU RISC-V source tree.

## Included files

- `README_RISCV_CUSTOM.md`
  - version-specific note for the patched QEMU 6.2.0 tree
- `insn32.decode.fragment.txt`
  - generic decode fragment kept for lightweight reuse
- `customext_semantics.c`
  - pure C semantic helpers matching the software golden model
- `target/riscv/`
  - QEMU 6.2.0 patch assets for the files actually modified in the upstream tree

## Current project state

A real upstream tree is present at:

- `software/qemu-upstream/qemu-6.2.0`

That tree has already been patched and built successfully to `riscv64-softmmu`, and a bare-metal custom-instruction ELF has been executed successfully on the patched emulator.

## Package roles

- `README.md`, `insn32.decode.fragment.txt`, `customext_semantics.c`
  - generic integration aids for report writing or lightweight porting
- `README_RISCV_CUSTOM.md` and `target/riscv/*`
  - version-specific QEMU 6.2.0 patch assets

## Validation status

Verified in this repository state:

- QEMU 6.2.0 source-tree patch integration
- successful `riscv64-softmmu` build
- patched binary startup
- runtime execution of the custom vector and matrix instructions on the patched system emulator
