# P2.2 RVV Comparison

`rvv_kernel.c` contains RVV intrinsic implementations for the comparable
kernels. `run_p2_2.sh` compiles and runs them under Spike when RVV tools are
available. In this environment, it falls back to `rvv_estimated.csv`, which is
explicitly analytic and not paper-ready evidence.
