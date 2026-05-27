# VCD-annotated Vivado power report.
# Adjust checkpoint/netlist paths to the routed design produced by P1.2.

set root [file normalize [file join [file dirname [info script]] ..]]
set exp [file normalize [file join $root exp_power_vcd]]

open_checkpoint [file join $root hardware RISC_V.srcs utils_1 imports synth_1 TOP.dcp]
read_vcd -strip_path top [file join $exp gate.vcd]
report_power -file [file join $exp power_gate.rpt]
