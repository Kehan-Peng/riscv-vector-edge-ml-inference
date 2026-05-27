# Custom RISC-V Vector and Matrix Extension ISA Specification

## 1. Scope

This document defines the software-visible ISA for the custom packed-vector and matrix acceleration instructions implemented in this project.

The design follows the standard RISC-V custom extension rule:

- `CUSTOM-0` opcode space for lightweight packed-vector instructions
- `CUSTOM-1` opcode space for matrix / systolic-array instructions

This keeps the extension compliant with the official RISC-V custom opcode allocation model.

## 2. Opcode allocation

- `OPCODE_CUSTOM0 = 0x0B = 0001011b`
- `OPCODE_CUSTOM1 = 0x2B = 0101011b`
- `funct3 = 000`

## 3. Base instruction format

Both custom groups use the standard R-type field layout as the base encoding template.

```text
31            25 24    20 19    15 14   12 11     7 6      0
+---------------+--------+--------+--------+--------+--------+
|    funct7     |  rs2   |  rs1   | funct3 |   rd   | opcode |
+---------------+--------+--------+--------+--------+--------+
```

## 4. CUSTOM-0 packed-vector instruction set

Packed data convention:

- `rs1` and `rs2` are treated as four signed 8-bit lanes
- Lane order is:
  - lane0 = bits `[7:0]`
  - lane1 = bits `[15:8]`
  - lane2 = bits `[23:16]`
  - lane3 = bits `[31:24]`

### 4.1 vadd8

- Mnemonic: `vadd8 rd, rs1, rs2`
- Legacy alias: `V rd, rs1, rs2`
- Decode name: `VEC_ADD8`
- Encoding:
  - `opcode = 0001011`
  - `funct3 = 000`
  - `funct7 = 0000000`
- Semantics:
  - `rd[i] = rs1[i] + rs2[i]` for four packed 8-bit lanes
  - lane result wraps modulo 256

Assembly form:

```asm
.insn r 0x0B, 0, 0x00, rd, rs1, rs2
```

### 4.2 vabsdiff8

- Mnemonic: `vabsdiff8 rd, rs1, rs2`
- Legacy alias: `VR rd, rs1, rs2`
- Decode name: `VEC_ABSDIFF`
- Encoding:
  - `opcode = 0001011`
  - `funct3 = 000`
  - `funct7 = 0000001`
- Semantics:
  - `rd[i] = abs(rs1[i] - rs2[i])` for four signed 8-bit lanes

Assembly form:

```asm
.insn r 0x0B, 0, 0x01, rd, rs1, rs2
```

### 4.3 vcmpgt8

- Mnemonic: `vcmpgt8 rd, rs1, rs2`
- Legacy alias: `VCOM rd, rs1, rs2`
- Decode name: `VEC_CMPGT`
- Encoding:
  - `opcode = 0001011`
  - `funct3 = 000`
  - `funct7 = 0000010`
- Semantics:
  - if `rs1[i] > rs2[i]` then `rd[i] = 0xFF`
  - else `rd[i] = 0x00`

Assembly form:

```asm
.insn r 0x0B, 0, 0x02, rd, rs1, rs2
```

### 4.4 vdot3r

- Mnemonic: `vdot3r rd, rs1, rs2`
- Legacy alias: `CONV3 rd, rs1, rs2`
- Decode name: `VEC_DOT3R`
- Encoding:
  - `opcode = 0001011`
  - `funct3 = 000`
  - `funct7 = 0000011`
- Semantics:
  - uses the low three signed 8-bit lanes only
  - reverse-order convolution dot product:
  - `rd = rs1.b0 * rs2.b2 + rs1.b1 * rs2.b1 + rs1.b2 * rs2.b0`

Assembly form:

```asm
.insn r 0x0B, 0, 0x03, rd, rs1, rs2
```

### 4.5 vdot3f

- Mnemonic: `vdot3f rd, rs1, rs2`
- Legacy alias: `MUL3 rd, rs1, rs2`
- Decode name: `VEC_DOT3F`
- Encoding:
  - `opcode = 0001011`
  - `funct3 = 000`
  - `funct7 = 0000100`
- Semantics:
  - uses the low three signed 8-bit lanes only
  - forward-order dot product:
  - `rd = rs1.b0 * rs2.b0 + rs1.b1 * rs2.b1 + rs1.b2 * rs2.b2`

Assembly form:

```asm
.insn r 0x0B, 0, 0x04, rd, rs1, rs2
```

## 5. CUSTOM-1 matrix instruction set

Architectural state:

- matrix registers: `m0` to `m7`
- each matrix register holds `4 x 4` words
- each word is 32 bits

The current hardware implementation provides a 32-bit memory interface, so matrix load/store stream one word per cycle.

### 5.1 mzero

- Mnemonic: `mzero md`
- Function: clear matrix register `md`

Encoding fields:

- `matrix_major = 11111`
- `Instr[26:25] = 00`
- `matrix_low = 00`
- `opcode = CUSTOM-1`

### 5.2 mld.w

- Mnemonic: `mld.w md, rs1, rs2`
- Function: load a `4 x 4` word matrix from memory into matrix register `md`
- Operands:
  - `rs1` = base address
  - `rs2` = row stride in bytes

Encoding fields:

- `matrix_major = 00000`
- `Instr[26:25] = 00`
- `matrix_low = 10`
- `opcode = CUSTOM-1`

### 5.3 mst.w

- Mnemonic: `mst.w ms, rs1, rs2`
- Function: store matrix register `ms` back to memory
- Operands:
  - `rs1` = base address
  - `rs2` = row stride in bytes

Encoding fields:

- `matrix_major = 00001`
- `Instr[26:25] = 10`
- `matrix_low = 10`
- `opcode = CUSTOM-1`

### 5.4 mmasa.w

- Mnemonic: `mmasa.w md, ms1, ms2`
- Function: 4x4 int32 matrix multiply-accumulate
- Semantics:
  - `Md = Md + Ms1 x Ms2_T`
  - note the current hardware datapath consumes `Ms2` in transposed layout

Encoding fields:

- `matrix_major = 11110`
- `Instr[26:25] = 00`
- `matrix_low = 10`
- `opcode = CUSTOM-1`

### 5.5 mmada.h

- Mnemonic: `mmada.h md, ms1, ms2`
- Function: 4x4 int16x2 packed multiply-accumulate into int32

Encoding fields:

- `matrix_major = 11100`
- `Instr[26:25] = 00`
- `matrix_low = 01`
- `opcode = CUSTOM-1`

### 5.6 mmaqa.b

- Mnemonic: `mmaqa.b md, ms1, ms2`
- Function: 4x4 int8x4 packed multiply-accumulate into int32

Encoding fields:

- `matrix_major = 00010`
- `Instr[26:25] = 00`
- `matrix_low = 00`
- `opcode = CUSTOM-1`

## 6. C inline-assembly interface rule

Recommended software wrapper style:

```c
static inline uint32_t customext_vadd8(uint32_t a, uint32_t b) {
    uint32_t rd;
    asm volatile(
        ".insn r 0x0B, 0, 0x00, %0, %1, %2"
        : "=r"(rd)
        : "r"(a), "r"(b)
    );
    return rd;
}
```

Matrix instructions are exposed through helper wrappers that bind base and stride to fixed scalar registers and emit raw `.word` encodings.

## 7. Reference software model

The pure C golden reference implementation is located in:

- `software/include/custom_riscv_ext_ref.h`
- `software/src/custom_riscv_ext_ref.c`

It should be used for:

- function verification
- QEMU semantic cross-checking
- hardware-vs-software benchmark comparison

## 8. Validation files

- functional tests: `software/tests/test_custom_ext.c`
- performance benchmark: `software/tests/benchmark_custom_ext.c`
- demo program: `software/demo/tiny_edge_ml_demo.c`
- QEMU integration package: `software/qemu/`
