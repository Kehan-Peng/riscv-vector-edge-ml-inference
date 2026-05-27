# RISC-V Custom Vector/Matrix Extension Macros
#
# IMPORTANT:
# - CUSTOM-0 vector instructions use opcode 0x0B.
# - The current RTL matrix extension uses CUSTOM-1 opcode 0x2B with extra
#   matrix-specific encoding fields, so matrix macros stay on 0x2B and use
#   raw .word forms.

.macro vadd8 rd, rs1, rs2
    .insn r 0x0B, 0, 0, \rd, \rs1, \rs2
.endm

.macro vr rd, rs1, rs2
    .insn r 0x0B, 0, 1, \rd, \rs1, \rs2
.endm

.macro vcom rd, rs1, rs2
    .insn r 0x0B, 0, 2, \rd, \rs1, \rs2
.endm

.macro conv3 rd, rs1, rs2
    .insn r 0x0B, 0, 3, \rd, \rs1, \rs2
.endm

.macro mul3 rd, rs1, rs2
    .insn r 0x0B, 0, 4, \rd, \rs1, \rs2
.endm

.macro mzero mr
    .word ((31 << 27) | (0 << 25) | (0 << 20) | (0 << 15) | (0 << 12) | (0 << 10) | ((\mr) << 7) | 0x2B)
.endm

.macro mld.w mr, rs1, rs2
    .word ((0 << 27) | (0 << 25) | ((\rs2) << 20) | ((\rs1) << 15) | (0 << 12) | (2 << 10) | ((\mr) << 7) | 0x2B)
.endm

.macro mst.w mr, rs1, rs2
    .word ((1 << 27) | (2 << 25) | ((\rs2) << 20) | ((\rs1) << 15) | (0 << 12) | (2 << 10) | ((\mr) << 7) | 0x2B)
.endm

.macro mmasa.w mr, ms1, ms2
    .word ((30 << 27) | (0 << 25) | ((\ms2) << 21) | ((\ms1) << 18) | ((\mr) << 15) | (0 << 12) | (2 << 10) | 0x2B)
.endm

.macro mmada.h mr, ms1, ms2
    .word ((28 << 27) | (0 << 25) | ((\ms2) << 21) | ((\ms1) << 18) | ((\mr) << 15) | (0 << 12) | (1 << 10) | 0x2B)
.endm

.macro mmaqa.b mr, ms1, ms2
    .word ((2 << 27) | (0 << 25) | ((\ms2) << 21) | ((\ms1) << 18) | ((\mr) << 15) | (0 << 12) | (0 << 10) | 0x2B)
.endm
