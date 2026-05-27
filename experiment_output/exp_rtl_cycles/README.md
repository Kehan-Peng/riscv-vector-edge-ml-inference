# P1.3 RTL Cycle Measurement

The repository contains an existing xsim smoke-test log in
`existing_xsim_custom_smoke.log`; it verifies the custom vector and matrix paths
but does not report per-kernel baseline/extension cycles.

The reproducible extraction contract is:

```text
CYCLES kernel=<name> mode=baseline cycles=<n>
CYCLES kernel=<name> mode=ext cycles=<n>
```

After adding/loading `test_baseline.elf` and `test_ext.elf` in the RTL testbench,
run:

```sh
./exp_rtl_cycles/run_p1_3.sh
```
