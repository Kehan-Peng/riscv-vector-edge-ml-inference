# Usage:
#   vivado -mode batch -source exp_incremental_area/synth_config.tcl -tclargs CONFIG_FULL
#
# The current RTL does not yet consume PACKED_VEC/MATRIX_EXT preprocessor guards.
# This script sets the macros for the intended four-run flow; the RTL must gate
# custom vector and matrix units with these macros before the deltas are valid.

set config [lindex $argv 0]
if {$config eq ""} {
    error "missing CONFIG argument"
}

set root [file normalize [file join [file dirname [info script]] ..]]
set out_dir [file normalize [file join $root exp_incremental_area runs $config]]
file mkdir $out_dir

switch -- $config {
    CONFIG_BASELINE { set defs {} }
    CONFIG_VEC      { set defs {PACKED_VEC} }
    CONFIG_MAT      { set defs {MATRIX_EXT} }
    CONFIG_FULL     { set defs {PACKED_VEC MATRIX_EXT} }
    default         { error "unknown config: $config" }
}

create_project -force $config $out_dir -part xc7a100tcsg324-1
add_files [file join $root hardware RV.v]
set_property top RV [current_fileset]
set_property verilog_define $defs [current_fileset]

create_clock -period 10.000 -name CLK [get_ports CLK]
synth_design -top RV -part xc7a100tcsg324-1
opt_design
place_design
route_design

report_utilization -file [file join $out_dir "${config}_utilization.rpt"]
report_timing_summary -file [file join $out_dir "${config}_timing.rpt"]
report_power -file [file join $out_dir "${config}_power.rpt"]
