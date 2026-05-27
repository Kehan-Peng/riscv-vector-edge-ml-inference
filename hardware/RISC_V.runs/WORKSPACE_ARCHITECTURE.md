# Canonical Workspace Architecture

The repository is organized as follows:

```text
RISC_V/
|- hardware/                  # Verilog hardware sources and Vivado outputs
|- software/                  # software package, toolchain assets, QEMU assets, upstream QEMU trees
|- docs/                      # ISA documents and final report
`- test/                      # Verilog and QEMU runtime validation programs
```

## Directory roles

- `hardware/`
  - `RV.v`: primary RTL file used for the custom extension implementation
  - `RISC_V.srcs/RV.v`: Vivado source-tree copy of the same RTL
  - `RISC_V.runs/test_RV_custom.v`: RTL behavioral testbench
  - `RISC_V.runs/xsim.log`: latest behavioral simulation log
- `software/`
  - `README.md`: software package entry
  - `docs/custom_riscv_vector_matrix_isa_spec.md`: software-local ISA spec copy
  - `include/`: inline wrappers and reference API
  - `src/`: pure software reference implementation
  - `tests/`: software tests and benchmark scaffold
  - `demo/`: edge-ML demo
  - `qemu/`: integration package plus QEMU 6.2.0 patch assets
  - `qemu-upstream/qemu-6.2.0/`: real upstream tree patched and built in this project
- `docs/`
  - `CA1Report.md`
  - `custom_ext_isa.md`
  - `custom_riscv_vector_matrix_isa_spec.md`
- `test/`
  - `test_RV_custom.v`
  - `qemu_runtime_start.S`
  - `qemu_runtime.ld`
  - `qemu_runtime_custom_ext.c`
  - `qemu_runtime_custom_ext.elf`

## Encoding note

- Vector extension uses `CUSTOM-0` opcode `0x0B`
- Matrix extension uses `CUSTOM-1` opcode `0x2B`

## Validation note

The current repository state includes:

- RTL behavioral verification in XSIM
- software reference-model verification on the host
- successful build of the patched QEMU 6.2.0 `riscv64-softmmu`
- successful runtime execution of a bare-metal custom-instruction ELF on patched QEMU
