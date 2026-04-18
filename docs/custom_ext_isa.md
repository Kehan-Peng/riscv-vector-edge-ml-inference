# Custom RISC-V ISA Extension Notes

This project adds two custom instruction groups to the RV32I core in `RV.v`.
The encoding follows the standard RISC-V custom opcode allocation rule:

- `OPCODE_CUSTOM0 = 0x0B` (`0001011`)
- `OPCODE_CUSTOM1 = 0x2B` (`0101011`)
- `funct3 = 000`
- Base instruction format: standard R-type layout

Instruction format used by both custom groups:

```text
31            25 24    20 19    15 14   12 11     7 6      0
+---------------+--------+--------+--------+--------+--------+
|    funct7     |  rs2   |  rs1   | funct3 |   rd   | opcode |
+---------------+--------+--------+--------+--------+--------+
```

## 1. CUSTOM-0 lightweight value/vector extension

These instructions reuse scalar integer registers as packed vector containers.
`x[31:24] | x[23:16] | x[15:8] | x[7:0]` is treated as four signed 8-bit lanes.

### Decode names used in hardware

- `VEC_ADD8    = 0x00`
- `VEC_ABSDIFF = 0x01`
- `VEC_CMPGT   = 0x02`
- `VEC_DOT3R   = 0x03`
- `VEC_DOT3F   = 0x04`

### Assembly mnemonics

- `V rd, rs1, rs2`
  - Internal decode name: `VEC_ADD8`
  - Encoding: `opcode = CUSTOM-0`, `funct3 = 000`, `funct7 = 0x00`
  - Semantics: packed 4x int8 add, lane-wise wraparound.
- `VR rd, rs1, rs2`
  - Internal decode name: `VEC_ABSDIFF`
  - Encoding: `opcode = CUSTOM-0`, `funct3 = 000`, `funct7 = 0x01`
  - Semantics: packed 4x int8 absolute difference, lane-wise.
- `VCOM rd, rs1, rs2`
  - Internal decode name: `VEC_CMPGT`
  - Encoding: `opcode = CUSTOM-0`, `funct3 = 000`, `funct7 = 0x02`
  - Semantics: signed packed compare `rs1[i] > rs2[i]`, result lane is `0xFF` or `0x00`.
- `CONV3 rd, rs1, rs2`
  - Internal decode name: `VEC_DOT3R`
  - Encoding: `opcode = CUSTOM-0`, `funct3 = 000`, `funct7 = 0x03`
  - Semantics: 3-tap reverse-order dot product / convolution:
    `rd = rs1.b0*rs2.b2 + rs1.b1*rs2.b1 + rs1.b2*rs2.b0`
- `MUL3 rd, rs1, rs2`
  - Internal decode name: `VEC_DOT3F`
  - Encoding: `opcode = CUSTOM-0`, `funct3 = 000`, `funct7 = 0x04`
  - Semantics: 3-tap forward dot product:
    `rd = rs1.b0*rs2.b0 + rs1.b1*rs2.b1 + rs1.b2*rs2.b2`

## 2. CUSTOM-1 matrix / systolic-array extension

Opcode space: `CUSTOM-1` (`0x2B`), `funct3 = 000`.

Architectural state:
- Matrix register file: `m0..m7`
- Each matrix register holds `4x4 x 32-bit` words

Implemented instructions:
- `mzero md`
- `mld.w md, rs1, rs2`   ; base address in `rs1`, byte stride in `rs2`
- `mst.w ms, rs1, rs2`
- `mmasa.w md, ms1, ms2` ; int32 accumulate
- `mmada.h md, ms1, ms2` ; packed int16x2 accumulate
- `mmaqa.b md, ms1, ms2` ; packed int8x4 accumulate

The matrix engine uses a dedicated `SystolicArray4x4Int` block. The current lab-scale core keeps a 32-bit memory interface, so `mld.w` and `mst.w` stream one word per cycle, while the compute phase behaves as a 4x4 systolic-array style MMAC stage.

## 3. Validation status

- HDL implementation completed.
- XSIM behavioral validation completed with `test_RV_custom.v`.
- The local environment does not provide `qemu-riscv32` or a patched custom-instruction decoder, so real QEMU execution was not run here.
