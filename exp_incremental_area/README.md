# P1.2 Incremental Area

`incremental_area.csv` includes the only locally available placed utilization
row, `CONFIG_FULL`, parsed from the existing Vivado report:

`hardware/RISC_V.runs/impl_1/TOP_utilization_placed.rpt`

The requested four-run incremental area experiment cannot be completed in this
environment because `vivado` is not installed and the checked-in RTL does not
currently gate the vector and matrix logic with `PACKED_VEC` / `MATRIX_EXT`.

Run `./exp_incremental_area/run_p1_2.sh` on a Vivado machine after adding those
guards to regenerate all reports, `incremental_area.csv`, and `area_table.tex`.
