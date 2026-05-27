# P1.1 Optimized Scalar Baseline

This directory contains the hand-optimized scalar baseline and the reproducible
instruction-count flow.

Generated locally:
- `scalar_optimized.c`: optimized scalar implementation for `vadd8`,
  `vabsdiff8`, `vcmpgt8`, `dot3`, and `matmul4x4`.
- `test_scalar_optimized.c`: host regression test against simple scalar
  references.
- `opt_disasm_host.txt`: host disassembly for inspection only.

To generate the paper artifacts on a RISC-V toolchain machine:

```sh
./exp_baseline_opt/run_p1_1.sh
```

Expected real outputs after that run:
- `scalar_optimized.o`
- `opt_disasm.txt`
- `test_baseline.elf`
- `test_ext.elf`
- `scalar_instr_count.csv`
- `ext_instr_count.csv`
- `optimized_speedup.csv`
- `speedup_comparison.tex`
