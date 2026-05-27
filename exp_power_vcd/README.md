# P2.1 VCD-Based Power

The existing Vivado report at
`hardware/RISC_V.runs/impl_1/TOP_power_routed.rpt` is not VCD-annotated
(`Simulation Activity File ---`), so it is not sufficient for P2.1.

Run gate-level simulation to generate `gate.vcd`, then execute:

```sh
./exp_power_vcd/run_p2_1.sh
```
