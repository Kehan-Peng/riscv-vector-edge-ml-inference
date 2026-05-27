# Vivado xsim entry point for P1.3.
#
# Expected testbench behavior:
#   $display("CYCLES kernel=vadd8 mode=baseline cycles=%0d", cycles);
#   $display("CYCLES kernel=vadd8 mode=ext cycles=%0d", cycles);
#
# Usage after compiling the cycle-counting testbench:
#   xsim test_RV_cycle_count_sim -tclbatch exp_rtl_cycles/sim_cycle_count.tcl

log_wave -recursive /*
run all
quit
