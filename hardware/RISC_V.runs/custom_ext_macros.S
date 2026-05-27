/*
 * Custom RISC-V extension assembler helpers.
 *
 * Encoding policy:
 *   - CUSTOM-0 (0x0B): lightweight value/vector extension
 *   - CUSTOM-1 (0x2B): matrix / systolic-array extension
 *   - funct3 = 000
 *   - R-type layout unless a matrix helper emits a raw .word
 *
 * Naming policy:
 *   - Canonical operation names mirror the RTL decode constants:
 *       VADD8, VABSDIFF, VCMPGT, VDOT3R, VDOT3F
 *   - Legacy mnemonics are kept as aliases for report/code compatibility:
 *       V, VR, VCOM, CONV3, MUL3
 */

.set OPCODE_CUSTOM0, 0x0B
.set OPCODE_CUSTOM1, 0x2B
.set FUNCT3_CUSTOM, 0

/* CUSTOM-0 canonical vector mnemonics */
.macro VADD8 rd, rs1, rs2
  .insn r OPCODE_CUSTOM0, FUNCT3_CUSTOM, 0x00, \rd, \rs1, \rs2
.endm

.macro VABSDIFF rd, rs1, rs2
  .insn r OPCODE_CUSTOM0, FUNCT3_CUSTOM, 0x01, \rd, \rs1, \rs2
.endm

.macro VCMPGT rd, rs1, rs2
  .insn r OPCODE_CUSTOM0, FUNCT3_CUSTOM, 0x02, \rd, \rs1, \rs2
.endm

.macro VDOT3R rd, rs1, rs2
  .insn r OPCODE_CUSTOM0, FUNCT3_CUSTOM, 0x03, \rd, \rs1, \rs2
.endm

.macro VDOT3F rd, rs1, rs2
  .insn r OPCODE_CUSTOM0, FUNCT3_CUSTOM, 0x04, \rd, \rs1, \rs2
.endm

/* Backward-compatible aliases */
.macro V rd, rs1, rs2
  VADD8 \rd, \rs1, \rs2
.endm

.macro VR rd, rs1, rs2
  VABSDIFF \rd, \rs1, \rs2
.endm

.macro VCOM rd, rs1, rs2
  VCMPGT \rd, \rs1, \rs2
.endm

.macro CONV3 rd, rs1, rs2
  VDOT3R \rd, \rs1, \rs2
.endm

.macro MUL3 rd, rs1, rs2
  VDOT3F \rd, \rs1, \rs2
.endm

/* CUSTOM-1 matrix helpers */
.macro MZERO md
  .word ((31 << 27) | (0 << 25) | (0 << 20) | (0 << 15) | (FUNCT3_CUSTOM << 12) | (0 << 10) | ((\md) << 7) | OPCODE_CUSTOM1)
.endm

.macro MLD_W md, rs1, rs2
  .word ((0 << 27) | (0 << 25) | ((\rs2) << 20) | ((\rs1) << 15) | (FUNCT3_CUSTOM << 12) | (2 << 10) | ((\md) << 7) | OPCODE_CUSTOM1)
.endm

.macro MST_W ms, rs1, rs2
  .word ((1 << 27) | (2 << 25) | ((\rs2) << 20) | ((\rs1) << 15) | (FUNCT3_CUSTOM << 12) | (2 << 10) | ((\ms) << 7) | OPCODE_CUSTOM1)
.endm

.macro MMASA_W md, ms1, ms2
  .word ((30 << 27) | (0 << 25) | ((\ms2) << 21) | ((\ms1) << 18) | ((\md) << 15) | (FUNCT3_CUSTOM << 12) | (2 << 10) | OPCODE_CUSTOM1)
.endm

.macro MMADA_H md, ms1, ms2
  .word ((28 << 27) | (0 << 25) | ((\ms2) << 21) | ((\ms1) << 18) | ((\md) << 15) | (FUNCT3_CUSTOM << 12) | (1 << 10) | OPCODE_CUSTOM1)
.endm

.macro MMAQA_B md, ms1, ms2
  .word ((2 << 27) | (0 << 25) | ((\ms2) << 21) | ((\ms1) << 18) | ((\md) << 15) | (FUNCT3_CUSTOM << 12) | (0 << 10) | OPCODE_CUSTOM1)
.endm
