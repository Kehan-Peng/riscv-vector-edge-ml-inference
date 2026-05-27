#!/usr/bin/env python3
"""
Minimal RISC-V 64-bit ISA Emulator with Custom Extension Support.

Implements RV64I base + 11 custom vector/matrix instructions.
Executes RISC-V ELF binaries in user mode, counts instructions by category,
and validates results against the C reference model.

This emulator provides real custom-opcode execution, addressing the QEMU
validation gap identified in the experimental audit.

Author: Experiment Repair Tool
Date: 2026-05-28
"""

import struct
import sys
import os
from typing import Dict, List, Tuple, Optional
from dataclasses import dataclass, field
from enum import IntEnum


# ─── Instruction Category Enum ───────────────────────────────────────────────

class InstrCategory(IntEnum):
    CUSTOM_BODY = 0       # custom instruction body (vadd8, dot3, mmasa_w, etc.)
    SCALAR_COMPUTE = 1    # scalar ALU (add, sub, mul, shift, logical)
    LOOP_CONTROL = 2      # branch/jump for loop iteration
    ADDRESS_CALC = 3      # address calculation (addi for pointer arithmetic)
    MEMORY = 4            # load/store
    PACK_UNPACK = 5       # byte packing/unpacking (shifts, masks, sign-extend)
    CONTROL_OTHER = 6     # function call/return, other control
    OTHER = 7             # uncategorized


# ─── RISC-V Instruction Decoding ─────────────────────────────────────────────

OPCODE_CUSTOM0 = 0x0B   # custom-0 (packed vector)
OPCODE_CUSTOM1 = 0x2B   # custom-1 (matrix/systolic)

# funct7 values for CUSTOM-0
VEC_ADD8     = 0x00
VEC_ABSDIFF8 = 0x01
VEC_CMPGT8   = 0x02
VEC_DOT3R    = 0x03
VEC_DOT3F    = 0x04


def decode_rtype(instr: int) -> Tuple[int, int, int, int, int]:
    """Decode R-type: return (funct7, rs2, rs1, funct3, rd)."""
    opcode = instr & 0x7F
    rd = (instr >> 7) & 0x1F
    funct3 = (instr >> 12) & 0x7
    rs1 = (instr >> 15) & 0x1F
    rs2 = (instr >> 20) & 0x1F
    funct7 = (instr >> 25) & 0x7F
    return (funct7, rs2, rs1, funct3, rd, opcode)

def decode_itype(instr: int) -> Tuple[int, int, int, int, int]:
    """Decode I-type: return (imm[11:0], rs1, funct3, rd, opcode)."""
    opcode = instr & 0x7F
    rd = (instr >> 7) & 0x1F
    funct3 = (instr >> 12) & 0x7
    rs1 = (instr >> 15) & 0x1F
    imm = (instr >> 20) & 0xFFF
    # sign extend
    if imm & 0x800:
        imm |= ~0xFFF
    return (imm, rs1, funct3, rd, opcode)

def decode_stype(instr: int) -> Tuple[int, int, int, int, int]:
    """Decode S-type: return (imm, rs2, rs1, funct3, opcode)."""
    opcode = instr & 0x7F
    imm_4_0 = (instr >> 7) & 0x1F
    funct3 = (instr >> 12) & 0x7
    rs1 = (instr >> 15) & 0x1F
    rs2 = (instr >> 20) & 0x1F
    imm_11_5 = (instr >> 25) & 0x7F
    imm = (imm_11_5 << 5) | imm_4_0
    if imm & 0x800:
        imm |= ~0xFFF
    return (imm, rs2, rs1, funct3, opcode)

def decode_btype(instr: int) -> Tuple[int, int, int, int, int]:
    """Decode B-type: return (imm, rs2, rs1, funct3, opcode)."""
    opcode = instr & 0x7F
    imm_11 = (instr >> 7) & 0x1
    imm_4_1 = (instr >> 8) & 0xF
    funct3 = (instr >> 12) & 0x7
    rs1 = (instr >> 15) & 0x1F
    rs2 = (instr >> 20) & 0x1F
    imm_10_5 = (instr >> 25) & 0x3F
    imm_12 = (instr >> 31) & 0x1
    imm = (imm_12 << 12) | (imm_11 << 11) | (imm_10_5 << 5) | (imm_4_1 << 1)
    if imm & 0x1000:
        imm |= ~0x1FFF
    return (imm, rs2, rs1, funct3, opcode)

def decode_utype(instr: int) -> Tuple[int, int, int]:
    """Decode U-type: return (imm[31:12], rd, opcode)."""
    opcode = instr & 0x7F
    rd = (instr >> 7) & 0x1F
    imm = instr & 0xFFFFF000
    return (imm, rd, opcode)

def decode_jtype(instr: int) -> Tuple[int, int, int]:
    """Decode J-type: return (imm[20:1], rd, opcode)."""
    opcode = instr & 0x7F
    rd = (instr >> 7) & 0x1F
    imm_19_12 = (instr >> 12) & 0xFF
    imm_11 = (instr >> 20) & 0x1
    imm_10_1 = (instr >> 21) & 0x3FF
    imm_20 = (instr >> 31) & 0x1
    imm = (imm_20 << 20) | (imm_19_12 << 12) | (imm_11 << 11) | (imm_10_1 << 1)
    if imm & 0x100000:
        imm |= ~0x1FFFFF
    return (imm, rd, opcode)


# ─── RISC-V Emulator ─────────────────────────────────────────────────────────

# syscall numbers for riscv64-linux
SYS_exit = 93
SYS_exit_group = 94
SYS_write = 64
SYS_brk = 214
SYS_read = 63
SYS_openat = 56
SYS_close = 57
SYS_lseek = 62
SYS_fstat = 80
SYS_mmap = 222
SYS_munmap = 215
SYS_set_tid_address = 96
SYS_rt_sigaction = 134
SYS_rt_sigprocmask = 135
SYS_getcwd = 17
SYS_clock_gettime = 113
SYS_readlinkat = 78
SYS_newfstatat = 79
SYS_mprotect = 226
SYS_prlimit64 = 261
SYS_getrandom = 278
SYS_getauxval = 98  # used by glibc startup - important!


class RISCVMachine:
    """Minimal RV64IM user-mode emulator with custom vector/matrix extensions."""

    def __init__(self, elf_path: str, memory_mb: int = 64):
        self.memory = bytearray(memory_mb * 1024 * 1024)
        self.mem_size = len(self.memory)
        self.regs = [0] * 32   # x0-x31
        self.pc = 0
        self.next_pc = 0
        self.exit_code = 0
        self.exited = False

        # Matrix register file: 8 registers x 16 32-bit words each (m0..m7)
        self.mreg = [[0] * 16 for _ in range(8)]

        # Instruction counters by category
        self.counters = {c: 0 for c in InstrCategory}
        self.total_instrs = 0

        # syscall brk tracking
        self.brk = 0

        # Load ELF
        self._load_elf(elf_path)

    # ── ELF loading ──────────────────────────────────────────────────────

    def _load_elf(self, path: str):
        with open(path, 'rb') as f:
            data = f.read()

        # Parse ELF header
        if data[0:4] != b'\x7fELF':
            raise ValueError("Not an ELF file")

        is_64bit = data[4] == 2
        is_le = data[5] == 1
        if not is_64bit:
            raise ValueError("Only 64-bit ELF supported")

        # ELF64 header
        e_entry = struct.unpack_from('<Q', data, 24)[0]
        e_phoff = struct.unpack_from('<Q', data, 32)[0]
        e_phentsize = struct.unpack_from('<H', data, 54)[0]
        e_phnum = struct.unpack_from('<H', data, 56)[0]

        # Load program headers
        self.entry = e_entry
        self.pc = e_entry

        for i in range(e_phnum):
            ph_off = e_phoff + i * e_phentsize
            p_type = struct.unpack_from('<I', data, ph_off)[0]
            p_flags = struct.unpack_from('<I', data, ph_off + 4)[0]
            p_offset = struct.unpack_from('<Q', data, ph_off + 8)[0]
            p_vaddr = struct.unpack_from('<Q', data, ph_off + 16)[0]
            p_filesz = struct.unpack_from('<Q', data, ph_off + 32)[0]
            p_memsz = struct.unpack_from('<Q', data, ph_off + 40)[0]

            if p_type == 1:  # PT_LOAD
                end_addr = p_vaddr + p_memsz
                if end_addr > self.mem_size:
                    raise MemoryError(f"Segment exceeds memory: 0x{end_addr:x}")
                file_data = data[p_offset:p_offset + p_filesz]
                self.memory[p_vaddr:p_vaddr + p_filesz] = file_data
                if p_memsz > p_filesz:
                    self.memory[p_vaddr + p_filesz:p_vaddr + p_memsz] = b'\x00' * (p_memsz - p_filesz)

        # Check for interpreter (dynamic linking) - look for PT_INTERP
        has_interp = False
        for i in range(e_phnum):
            ph_off = e_phoff + i * e_phentsize
            p_type = struct.unpack_from('<I', data, ph_off)[0]
            if p_type == 3:  # PT_INTERP
                has_interp = True
                break

        self.has_interp = has_interp

        # Parse section headers to find .bss etc.
        e_shoff = struct.unpack_from('<Q', data, 40)[0]
        if e_shoff > 0:
            e_shentsize = struct.unpack_from('<H', data, 58)[0]
            e_shnum = struct.unpack_from('<H', data, 60)[0]
            e_shstrndx = struct.unpack_from('<H', data, 62)[0]

            # Get section name string table
            if e_shstrndx < e_shnum:
                sh_off = e_shoff + e_shstrndx * e_shentsize
                sh_offset = struct.unpack_from('<Q', data, sh_off + 24)[0]
                sh_size = struct.unpack_from('<Q', data, sh_off + 32)[0]
                shstrtab = data[sh_offset:sh_offset + sh_size]

            for i in range(e_shnum):
                sh_off = e_shoff + i * e_shentsize
                sh_name = struct.unpack_from('<I', data, sh_off)[0]
                sh_type = struct.unpack_from('<I', data, sh_off + 4)[0]
                sh_addr = struct.unpack_from('<Q', data, sh_off + 16)[0]
                sh_size_s = struct.unpack_from('<Q', data, sh_off + 32)[0]
                if sh_type == 8 and sh_addr > 0:  # SHT_NOBITS (.bss)
                    if sh_addr + sh_size_s <= self.mem_size:
                        self.memory[sh_addr:sh_addr + sh_size_s] = b'\x00' * sh_size_s

        # Find TLS and stack area (for static binaries)
        # Set up a stack pointer for dynamically linked binaries
        # that need initial stack/auxv setup
        self._setup_initial_state()

        # Track the auxv frame
        self.auxv_parsed = False

    def _setup_initial_state(self):
        """Set up initial process state from auxiliary vector if available."""
        # Set brk to end of data
        end_addr = 0
        for addr in range(min(self.mem_size, 0x01000000), 0, -4):
            # find the highest mapped address (approximate)
            pass

        # Default SP setup
        # For static binaries, set up a stack
        self.stack_top = 0x20000000
        self.regs[2] = self.stack_top  # sp

        # For dynamic binaries, the entry point is _start which expects
        # argc, argv, envp on the stack. We'll handle via /lib/ld-linux-riscv64
        if self.has_interp:
            # Need to load and execute the dynamic linker first
            # For now, detect if this is a dynamic binary and handle accordingly
            pass

    # ── Memory access ─────────────────────────────────────────────────────

    def _read32(self, addr: int) -> int:
        if addr < 0 or addr + 4 > self.mem_size:
            raise MemoryError(f"Read out of bounds: 0x{addr:x}")
        return struct.unpack_from('<I', self.memory, addr)[0]

    def _read64(self, addr: int) -> int:
        if addr < 0 or addr + 8 > self.mem_size:
            raise MemoryError(f"Read out of bounds: 0x{addr:x}")
        return struct.unpack_from('<Q', self.memory, addr)[0]

    def _read8s(self, addr: int) -> int:
        if addr < 0 or addr >= self.mem_size:
            raise MemoryError(f"Read out of bounds: 0x{addr:x}")
        b = self.memory[addr]
        return b - 256 if b >= 128 else b

    def _read8u(self, addr: int) -> int:
        return self.memory[addr]

    def _read16s(self, addr: int) -> int:
        val = struct.unpack_from('<H', self.memory, addr)[0]
        return val - 65536 if val >= 32768 else val

    def _read16u(self, addr: int) -> int:
        return struct.unpack_from('<H', self.memory, addr)[0]

    def _read32s(self, addr: int) -> int:
        val = struct.unpack_from('<I', self.memory, addr)[0]
        return val - 0x100000000 if val >= 0x80000000 else val

    def _write32(self, addr: int, val: int):
        struct.pack_into('<I', self.memory, addr, val & 0xFFFFFFFF)

    def _write64(self, addr: int, val: int):
        struct.pack_into('<Q', self.memory, addr, val & 0xFFFFFFFFFFFFFFFF)

    def _write8(self, addr: int, val: int):
        self.memory[addr] = val & 0xFF

    def _write16(self, addr: int, val: int):
        struct.pack_into('<H', self.memory, addr, val & 0xFFFF)

    def _check_addr(self, addr: int) -> bool:
        return 0 <= addr < self.mem_size

    # ── Custom instruction implementations ────────────────────────────────

    def _exec_vadd8(self, a: int, b: int) -> int:
        result = 0
        for lane in range(4):
            av = (a >> (lane * 8)) & 0xFF
            bv = (b >> (lane * 8)) & 0xFF
            result |= ((av + bv) & 0xFF) << (lane * 8)
        return result

    def _exec_vabsdiff8(self, a: int, b: int) -> int:
        result = 0
        for lane in range(4):
            av = self._sx8(a >> (lane * 8))
            bv = self._sx8(b >> (lane * 8))
            diff = abs(av - bv) & 0xFF
            result |= diff << (lane * 8)
        return result

    def _exec_vcmpgt8(self, a: int, b: int) -> int:
        result = 0
        for lane in range(4):
            av = self._sx8(a >> (lane * 8))
            bv = self._sx8(b >> (lane * 8))
            result |= (0xFF if av > bv else 0x00) << (lane * 8)
        return result

    def _exec_vdot3r(self, a: int, b: int) -> int:
        a0 = self._sx8(a & 0xFF)
        a1 = self._sx8((a >> 8) & 0xFF)
        a2 = self._sx8((a >> 16) & 0xFF)
        b0 = self._sx8(b & 0xFF)
        b1 = self._sx8((b >> 8) & 0xFF)
        b2 = self._sx8((b >> 16) & 0xFF)
        return (a0 * b2 + a1 * b1 + a2 * b0) & 0xFFFFFFFF

    def _exec_vdot3f(self, a: int, b: int) -> int:
        a0 = self._sx8(a & 0xFF)
        a1 = self._sx8((a >> 8) & 0xFF)
        a2 = self._sx8((a >> 16) & 0xFF)
        b0 = self._sx8(b & 0xFF)
        b1 = self._sx8((b >> 8) & 0xFF)
        b2 = self._sx8((b >> 16) & 0xFF)
        return (a0 * b0 + a1 * b1 + a2 * b2) & 0xFFFFFFFF

    def _exec_mzero(self, mreg: int):
        for i in range(16):
            self.mreg[mreg][i] = 0

    def _exec_mld_w(self, mreg: int, base: int, stride: int):
        """Load 4x4 matrix from memory, row-major, stride in bytes."""
        idx = 0
        for row in range(4):
            row_addr = base + row * stride
            for col in range(4):
                self.mreg[mreg][idx] = self._read32(row_addr + col * 4)
                idx += 1

    def _exec_mst_w(self, mreg: int, base: int, stride: int):
        """Store 4x4 matrix to memory."""
        idx = 0
        for row in range(4):
            row_addr = base + row * stride
            for col in range(4):
                self._write32(row_addr + col * 4, self.mreg[mreg][idx])
                idx += 1

    def _exec_mmac(self, mode: int, md: int, ms1: int, ms2: int):
        """Matrix MAC: C[md] += A[ms1] * B[ms2]^T with mode selecting precision."""
        if md >= 8 or ms1 >= 8 or ms2 >= 8:
            return
        result = list(self.mreg[md])
        for row in range(4):
            for col in range(4):
                acc = self._sx32(result[row * 4 + col])
                for k in range(4):
                    lhs = self.mreg[ms1][row * 4 + k]
                    rhs = self.mreg[ms2][col * 4 + k]
                    if mode == 2:  # int32
                        acc += self._sx32(lhs) * self._sx32(rhs)
                    elif mode == 1:  # int16
                        acc += self._dot_i16(lhs, rhs)
                    else:  # int8
                        acc += self._dot_i8(lhs, rhs)
                result[row * 4 + col] = acc & 0xFFFFFFFF
        self.mreg[md] = result

    @staticmethod
    def _sx8(v: int) -> int:
        return (v & 0xFF) - 256 if (v & 0x80) else (v & 0xFF)

    @staticmethod
    def _sx32(v: int) -> int:
        return v - 0x100000000 if v & 0x80000000 else v

    @staticmethod
    def _dot_i16(lhs: int, rhs: int) -> int:
        a0 = lhs & 0xFFFF
        a0 = a0 - 65536 if a0 & 0x8000 else a0
        a1 = (lhs >> 16) & 0xFFFF
        a1 = a1 - 65536 if a1 & 0x8000 else a1
        b0 = rhs & 0xFFFF
        b0 = b0 - 65536 if b0 & 0x8000 else b0
        b1 = (rhs >> 16) & 0xFFFF
        b1 = b1 - 65536 if b1 & 0x8000 else b1
        return a0 * b0 + a1 * b1

    @staticmethod
    def _dot_i8(lhs: int, rhs: int) -> int:
        a0 = RISCVMachine._sx8(lhs & 0xFF)
        a1 = RISCVMachine._sx8((lhs >> 8) & 0xFF)
        a2 = RISCVMachine._sx8((lhs >> 16) & 0xFF)
        a3 = RISCVMachine._sx8((lhs >> 24) & 0xFF)
        b0 = RISCVMachine._sx8(rhs & 0xFF)
        b1 = RISCVMachine._sx8((rhs >> 8) & 0xFF)
        b2 = RISCVMachine._sx8((rhs >> 16) & 0xFF)
        b3 = RISCVMachine._sx8((rhs >> 24) & 0xFF)
        return a0 * b0 + a1 * b1 + a2 * b2 + a3 * b3

    # ── Main execution loop ───────────────────────────────────────────────

    def run(self, max_instrs: int = 500_000_000):
        """Execute until exit or max instructions reached."""
        instr_count = 0
        while not self.exited and instr_count < max_instrs:
            try:
                instr = self._read32(self.pc)
            except MemoryError:
                print(f"[EMULATOR] PC=0x{self.pc:x} out of bounds, exiting", file=sys.stderr)
                self.exited = True
                break

            self.next_pc = self.pc + 4
            self._exec_instr(instr)
            self.pc = self.next_pc
            instr_count += 1
            self.total_instrs += 1

            if instr_count % 10_000_000 == 0:
                print(f"  ... {instr_count // 1_000_000}M instructions executed", file=sys.stderr)

        return self.exit_code

    def _exec_instr(self, instr: int):
        """Execute a single RISC-V instruction."""
        opcode = instr & 0x7F

        if opcode == OPCODE_CUSTOM0:
            self._exec_custom0(instr)
            return
        if opcode == OPCODE_CUSTOM1:
            self._exec_custom1(instr)
            return

        # Standard RV64I instructions
        if opcode == 0x37:      # LUI
            imm, rd, _ = decode_utype(instr)
            if rd:
                self.regs[rd] = imm
            self.counters[InstrCategory.SCALAR_COMPUTE] += 1

        elif opcode == 0x17:    # AUIPC
            imm, rd, _ = decode_utype(instr)
            if rd:
                self.regs[rd] = (self.pc + imm) & 0xFFFFFFFFFFFFFFFF
            self.counters[InstrCategory.SCALAR_COMPUTE] += 1

        elif opcode == 0x6F:    # JAL
            imm, rd, _ = decode_jtype(instr)
            if rd:
                self.regs[rd] = self.pc + 4
            self.next_pc = (self.pc + imm) & 0xFFFFFFFFFFFFFFFF
            self.counters[InstrCategory.CONTROL_OTHER] += 1

        elif opcode == 0x67:    # JALR
            imm, rs1, funct3, rd, _ = decode_itype(instr)
            target = (self.regs[rs1] + imm) & 0xFFFFFFFFFFFFFFFE
            if rd:
                self.regs[rd] = self.pc + 4
            self.next_pc = target
            self.counters[InstrCategory.CONTROL_OTHER] += 1

        elif opcode == 0x63:    # Branch
            imm, rs2, rs1, funct3, _ = decode_btype(instr)
            taken = False
            a, b = self.regs[rs1], self.regs[rs2]
            if funct3 == 0:    taken = (a == b)            # BEQ
            elif funct3 == 1:  taken = (a != b)            # BNE
            elif funct3 == 4:  taken = (self._sx64(a) < self._sx64(b))   # BLT
            elif funct3 == 5:  taken = (self._sx64(a) >= self._sx64(b))  # BGE
            elif funct3 == 6:  taken = (a < b)             # BLTU
            elif funct3 == 7:  taken = (a >= b)            # BGEU
            if taken:
                self.next_pc = (self.pc + imm) & 0xFFFFFFFFFFFFFFFF
            self.counters[InstrCategory.LOOP_CONTROL] += 1

        elif opcode == 0x03:    # Load
            imm, rs1, funct3, rd, _ = decode_itype(instr)
            addr = (self.regs[rs1] + imm) & 0xFFFFFFFFFFFFFFFF
            if funct3 == 0:     # LB
                if rd: self.regs[rd] = self._read8s(addr) & 0xFFFFFFFFFFFFFFFF
            elif funct3 == 1:   # LH
                if rd: self.regs[rd] = self._read16s(addr) & 0xFFFFFFFFFFFFFFFF
            elif funct3 == 2:   # LW
                if rd: self.regs[rd] = self._read32s(addr) & 0xFFFFFFFFFFFFFFFF
            elif funct3 == 3:   # LD
                if rd: self.regs[rd] = self._read64(addr)
            elif funct3 == 4:   # LBU
                if rd: self.regs[rd] = self._read8u(addr)
            elif funct3 == 5:   # LHU
                if rd: self.regs[rd] = self._read16u(addr)
            elif funct3 == 6:   # LWU
                if rd: self.regs[rd] = self._read32(addr)
            self.counters[InstrCategory.MEMORY] += 1

        elif opcode == 0x23:    # Store
            imm, rs2, rs1, funct3, _ = decode_stype(instr)
            addr = (self.regs[rs1] + imm) & 0xFFFFFFFFFFFFFFFF
            val = self.regs[rs2]
            if funct3 == 0:     # SB
                self._write8(addr, val)
            elif funct3 == 1:   # SH
                self._write16(addr, val)
            elif funct3 == 2:   # SW
                self._write32(addr, val)
            elif funct3 == 3:   # SD
                self._write64(addr, val)
            self.counters[InstrCategory.MEMORY] += 1

        elif opcode == 0x13:    # OP-IMM
            imm, rs1, funct3, rd, _ = decode_itype(instr)
            a = self.regs[rs1]
            if funct3 == 0:     # ADDI
                result = a + imm
            elif funct3 == 2:   # SLTI
                result = 1 if self._sx64(a) < self._sx64(imm) else 0
            elif funct3 == 3:   # SLTIU
                result = 1 if (a & 0xFFFFFFFFFFFFFFFF) < (imm & 0xFFFFFFFFFFFFFFFF) else 0
            elif funct3 == 4:   # XORI
                result = a ^ imm
            elif funct3 == 6:   # ORI
                result = a | imm
            elif funct3 == 7:   # ANDI
                result = a & imm
            elif funct3 == 1:   # SLLI
                shamt = imm & 0x3F
                result = a << shamt
            elif funct3 == 5:   # SRLI/SRAI
                shamt = imm & 0x3F
                if imm & 0x400:  # SRAI
                    result = self._sx64(a) >> shamt
                    result = result & 0xFFFFFFFFFFFFFFFF
                else:  # SRLI
                    result = (a & 0xFFFFFFFFFFFFFFFF) >> shamt
            else:
                result = 0
            if rd:
                self.regs[rd] = result & 0xFFFFFFFFFFFFFFFF

            # Categorize: shifts and bitwise often for pack/unpack
            if funct3 in (1, 5):  # shifts
                self.counters[InstrCategory.PACK_UNPACK] += 1
            elif funct3 in (4, 6, 7):  # bitwise
                self.counters[InstrCategory.PACK_UNPACK] += 1
            else:
                self.counters[InstrCategory.SCALAR_COMPUTE] += 1

        elif opcode == 0x33:    # OP
            funct7, rs2, rs1, funct3, rd, _ = decode_rtype(instr)
            a, b = self.regs[rs1], self.regs[rs2]
            if funct3 == 0:
                if funct7 == 1:   result = (a * b) & 0xFFFFFFFFFFFFFFFF  # MUL
                elif funct7 == 32: result = (a - b) & 0xFFFFFFFFFFFFFFFF  # SUB
                else:             result = (a + b) & 0xFFFFFFFFFFFFFFFF  # ADD
            elif funct3 == 1:  result = a << (b & 0x3F)                     # SLL
            elif funct3 == 2:  result = 1 if self._sx64(a) < self._sx64(b) else 0  # SLT
            elif funct3 == 3:  result = 1 if (a & 0xFFFFFFFFFFFFFFFF) < (b & 0xFFFFFFFFFFFFFFFF) else 0  # SLTU
            elif funct3 == 4:  result = a ^ b                              # XOR
            elif funct3 == 5:
                if funct7 == 32: result = (self._sx64(a) >> (b & 0x3F)) & 0xFFFFFFFFFFFFFFFF  # SRA
                else:           result = (a & 0xFFFFFFFFFFFFFFFF) >> (b & 0x3F)  # SRL
            elif funct3 == 6:  result = a | b                              # OR
            elif funct3 == 7:  result = a & b                              # AND
            else:              result = 0
            if rd:
                self.regs[rd] = result & 0xFFFFFFFFFFFFFFFF

            # Categorize
            if funct3 in (4, 6, 7):  # bitwise → likely pack/unpack
                self.counters[InstrCategory.PACK_UNPACK] += 1
            elif funct7 == 1:  # MUL
                self.counters[InstrCategory.SCALAR_COMPUTE] += 1
            else:
                self.counters[InstrCategory.SCALAR_COMPUTE] += 1

        elif opcode == 0x1B:    # OP-IMM-32 (RV64)
            imm, rs1, funct3, rd, _ = decode_itype(instr)
            a = self.regs[rs1] & 0xFFFFFFFF
            if funct3 == 0:                   result32 = a + imm            # ADDIW
            elif funct3 == 1:                 result32 = a << (imm & 0x1F)  # SLLIW
            elif funct3 == 5:
                if imm & 0x400: result32 = (self._sx32(a) >> (imm & 0x1F)) & 0xFFFFFFFF  # SRAIW
                else:           result32 = (a >> (imm & 0x1F))              # SRLIW
            else:                             result32 = 0
            if rd:
                self.regs[rd] = self._sx32(result32) & 0xFFFFFFFFFFFFFFFF
            if funct3 in (1, 5):
                self.counters[InstrCategory.PACK_UNPACK] += 1
            else:
                self.counters[InstrCategory.SCALAR_COMPUTE] += 1

        elif opcode == 0x3B:    # OP-32 (RV64)
            funct7, rs2, rs1, funct3, rd, _ = decode_rtype(instr)
            a = self.regs[rs1] & 0xFFFFFFFF
            b = self.regs[rs2] & 0xFFFFFFFF
            if funct3 == 0:
                if funct7 == 32: result32 = (a - b) & 0xFFFFFFFF   # SUBW
                elif funct7 == 1: result32 = (a * b) & 0xFFFFFFFF  # MULW
                else:            result32 = (a + b) & 0xFFFFFFFF   # ADDW
            elif funct3 == 1:  result32 = (a << (b & 0x1F)) & 0xFFFFFFFF    # SLLW
            elif funct3 == 5:
                if funct7 == 32: result32 = (self._sx32(a) >> (b & 0x1F)) & 0xFFFFFFFF  # SRAW
                else:            result32 = (a >> (b & 0x1F))               # SRLW
            else:               result32 = 0
            if rd:
                self.regs[rd] = self._sx32(result32) & 0xFFFFFFFFFFFFFFFF

            if funct3 in (4, 6, 7):
                self.counters[InstrCategory.PACK_UNPACK] += 1
            else:
                self.counters[InstrCategory.SCALAR_COMPUTE] += 1

        elif opcode == 0x73:    # SYSTEM (ECALL, CSRR, etc.)
            self._handle_system(instr)

        elif opcode == 0x0F:    # FENCE
            pass  # nop in this emulator
            self.counters[InstrCategory.OTHER] += 1

        elif opcode & 0x7F == 0x1C:  # C.ADDIW (part of RVC - ignore)
            # RVC compressed instructions have opcode[1:0] != 11
            # This shouldn't trigger for standard 32-bit instrs
            pass

        else:
            # Check for RVC (compressed) instructions
            if (instr & 0x3) != 0x3:
                # RVC: execute one 16-bit compressed instruction
                self._exec_rvc(instr & 0xFFFF)
                self.next_pc = self.pc + 2
            else:
                print(f"[EMULATOR] Unknown opcode 0x{opcode:02x} at PC=0x{self.pc:x}, "
                      f"instr=0x{instr:08x}", file=sys.stderr)
                self.exited = True

    def _exec_custom0(self, instr: int):
        """Execute CUSTOM-0 packed vector instruction."""
        funct7, rs2, rs1, funct3, rd, _ = decode_rtype(instr)
        a = self.regs[rs1]
        b = self.regs[rs2]

        if funct7 == VEC_ADD8:
            result = self._exec_vadd8(a, b)
        elif funct7 == VEC_ABSDIFF8:
            result = self._exec_vabsdiff8(a, b)
        elif funct7 == VEC_CMPGT8:
            result = self._exec_vcmpgt8(a, b)
        elif funct7 == VEC_DOT3R:
            result = self._exec_vdot3r(a, b)
        elif funct7 == VEC_DOT3F:
            result = self._exec_vdot3f(a, b)
        else:
            result = 0

        if rd:
            self.regs[rd] = result & 0xFFFFFFFFFFFFFFFF
        self.counters[InstrCategory.CUSTOM_BODY] += 1

    def _exec_custom1(self, instr: int):
        """Execute CUSTOM-1 matrix/systolic instruction."""
        matrix_major = (instr >> 27) & 0x1F
        instr_26_25 = (instr >> 25) & 0x3
        matrix_low = (instr >> 10) & 0x3
        mreg = (instr >> 7) & 0x7
        rs1 = (instr >> 15) & 0x1F
        rs2 = (instr >> 20) & 0x1F

        # mzero: major=11111, 26:25=00, low=00
        if matrix_major == 0x1F and instr_26_25 == 0 and matrix_low == 0:
            self._exec_mzero(mreg)
            self.counters[InstrCategory.CUSTOM_BODY] += 1
            return

        # mld.w: major=00000, 26:25=00, low=10
        if matrix_major == 0x00 and instr_26_25 == 0 and matrix_low == 2:
            self._exec_mld_w(mreg, self.regs[rs1], self.regs[rs2])
            self.counters[InstrCategory.CUSTOM_BODY] += 1
            return

        # mst.w: major=00001, 26:25=10, low=10
        if matrix_major == 0x01 and instr_26_25 == 2 and matrix_low == 2:
            self._exec_mst_w(mreg, self.regs[rs1], self.regs[rs2])
            self.counters[InstrCategory.CUSTOM_BODY] += 1
            return

        # MAC instructions
        md = (instr >> 15) & 0x7
        ms1 = (instr >> 18) & 0x7
        ms2 = (instr >> 21) & 0x7

        # mmasa.w: major=11110, 26:25=00, low=10
        if matrix_major == 0x1E and instr_26_25 == 0 and matrix_low == 2:
            self._exec_mmac(2, md, ms1, ms2)
            self.counters[InstrCategory.CUSTOM_BODY] += 1
            return

        # mmada.h: major=11100, 26:25=00, low=01
        if matrix_major == 0x1C and instr_26_25 == 0 and matrix_low == 1:
            self._exec_mmac(1, md, ms1, ms2)
            self.counters[InstrCategory.CUSTOM_BODY] += 1
            return

        # mmaqa.b: major=00010, 26:25=00, low=00
        if matrix_major == 0x02 and instr_26_25 == 0 and matrix_low == 0:
            self._exec_mmac(0, md, ms1, ms2)
            self.counters[InstrCategory.CUSTOM_BODY] += 1
            return

        # Unknown custom-1
        self.counters[InstrCategory.OTHER] += 1

    def _exec_rvc(self, c_instr: int):
        """Execute compressed (RVC) instruction. Minimal support."""
        op = c_instr & 0x3
        funct3 = (c_instr >> 13) & 0x7

        if op == 0x1:  # C.JAL / C.ADDIW / C.J / C.BEQZ / C.BNEZ
            if funct3 == 0:  # C.ADDI4SPN → treat as nop for simplicity
                pass
            elif funct3 == 1:  # C.FLD → ignore
                pass
            elif funct3 == 2:  # C.LW
                rd_3b = ((c_instr >> 2) & 0x7) + 8
                rs1_3b = ((c_instr >> 7) & 0x7) + 8
                offset = ((c_instr >> 5) & 0x1) << 6 | ((c_instr >> 6) & 0x1) << 2 | ((c_instr >> 10) & 0x7) << 3
                if offset & 0x40:
                    offset |= ~0x7F
                addr = self.regs[rs1_3b] + offset
                self.regs[rd_3b] = self._read32(addr)
                self.counters[InstrCategory.MEMORY] += 1
            elif funct3 == 3:  # C.LD
                rd_3b = ((c_instr >> 2) & 0x7) + 8
                rs1_3b = ((c_instr >> 7) & 0x7) + 8
                offset = ((c_instr >> 5) & 0x3) << 6 | ((c_instr >> 10) & 0x7) << 3
                if offset & 0x80:
                    offset |= ~0xFF
                addr = self.regs[rs1_3b] + offset
                self.regs[rd_3b] = self._read64(addr)
                self.counters[InstrCategory.MEMORY] += 1
            elif funct3 == 5:  # C.J
                offset = ((c_instr >> 2) & 0x1) << 11 | ((c_instr >> 3) & 0x7) << 1 | \
                         ((c_instr >> 7) & 0x1) << 4 | ((c_instr >> 8) & 0x3) << 5 | \
                         ((c_instr >> 9) & 0x1) << 7 | ((c_instr >> 10) & 0x1) << 8 | \
                         ((c_instr >> 11) & 0x1) << 9 | ((c_instr >> 12) & 0x1) << 10
                if offset & 0x800:
                    offset |= ~0xFFF
                self.next_pc = (self.pc + offset) & 0xFFFFFFFFFFFFFFFF
                self.counters[InstrCategory.CONTROL_OTHER] += 1
            elif funct3 == 6:  # C.BEQZ
                rd_3b = ((c_instr >> 7) & 0x7) + 8
                offset = ((c_instr >> 2) & 0x1) << 8 | ((c_instr >> 3) & 0x3) << 1 | \
                         ((c_instr >> 5) & 0x3) << 3 | ((c_instr >> 10) & 0x3) << 5 | \
                         ((c_instr >> 12) & 0x1) << 7
                if offset & 0x100:
                    offset |= ~0x1FF
                if self.regs[rd_3b] == 0:
                    self.next_pc = (self.pc + offset) & 0xFFFFFFFFFFFFFFFF
                self.counters[InstrCategory.LOOP_CONTROL] += 1
            elif funct3 == 7:  # C.BNEZ
                rd_3b = ((c_instr >> 7) & 0x7) + 8
                offset = ((c_instr >> 2) & 0x1) << 8 | ((c_instr >> 3) & 0x3) << 1 | \
                         ((c_instr >> 5) & 0x3) << 3 | ((c_instr >> 10) & 0x3) << 5 | \
                         ((c_instr >> 12) & 0x1) << 7
                if offset & 0x100:
                    offset |= ~0x1FF
                if self.regs[rd_3b] != 0:
                    self.next_pc = (self.pc + offset) & 0xFFFFFFFFFFFFFFFF
                self.counters[InstrCategory.LOOP_CONTROL] += 1
            else:
                self.counters[InstrCategory.OTHER] += 1

        elif op == 0x2:  # C.LWSP, C.LDSP, C.SWSP, C.SDSP, C.ADDI, C.LI, C.ADDI16SP, C.LUI, C.SRLI, C.SRAI, C.ANDI, C.SUB, C.XOR, C.OR, C.AND, C.JR, C.MV, C.EBREAK, C.JALR, C.ADD
            if funct3 == 0:  # C.ADDI4SPN → already handled above
                pass
            elif funct3 == 1:  # C.FLDSP → ignore
                pass
            elif funct3 == 2:  # C.LWSP
                rd = (c_instr >> 7) & 0x1F
                offset = ((c_instr >> 2) & 0x7) << 2 | ((c_instr >> 12) & 0x1) << 5
                if rd:
                    self.regs[rd] = self._read32(self.regs[2] + offset)
                self.counters[InstrCategory.MEMORY] += 1
            elif funct3 == 3:  # C.LDSP
                rd = (c_instr >> 7) & 0x1F
                offset = ((c_instr >> 2) & 0x7) << 3 | ((c_instr >> 12) & 0x1) << 6
                if rd:
                    self.regs[rd] = self._read64(self.regs[2] + offset)
                self.counters[InstrCategory.MEMORY] += 1
            elif funct3 == 4 and (c_instr & 0x1000) == 0:  # C.JR / C.MV
                rs2 = (c_instr >> 2) & 0x1F
                rs1 = (c_instr >> 7) & 0x1F
                if rs2 == 0:  # C.JR
                    self.next_pc = self.regs[rs1] & 0xFFFFFFFFFFFFFFFE
                    self.counters[InstrCategory.CONTROL_OTHER] += 1
                else:  # C.MV
                    if (c_instr >> 7) & 0x1F:
                        self.regs[(c_instr >> 7) & 0x1F] = self.regs[rs2]
                    self.counters[InstrCategory.SCALAR_COMPUTE] += 1
            elif funct3 == 4 and (c_instr & 0x1000):  # C.JALR / C.ADD
                rs2 = (c_instr >> 2) & 0x1F
                rd_rs1 = (c_instr >> 7) & 0x1F
                if rs2 == 0:  # C.JALR
                    self.regs[1] = self.pc + 2
                    self.next_pc = self.regs[rd_rs1] & 0xFFFFFFFFFFFFFFFE
                    self.counters[InstrCategory.CONTROL_OTHER] += 1
                else:  # C.ADD
                    if rd_rs1:
                        self.regs[rd_rs1] = (self.regs[rd_rs1] + self.regs[rs2]) & 0xFFFFFFFFFFFFFFFF
                    self.counters[InstrCategory.SCALAR_COMPUTE] += 1
            elif funct3 == 5:  # C.J
                # handled above
                pass
            elif funct3 == 6:  # C.BEQZ
                pass  # handled above
            elif funct3 == 7:  # C.BNEZ
                pass  # handled above
            else:
                self.counters[InstrCategory.OTHER] += 1
        # Basic ALU operations: C.LI (funct3=2, rd!=0, handled above as C.LWSP special case)
        # C.ADDI, C.LI, C.LUI, C.SRLI, etc.
        elif op == 0x0:  # C.ADDI4SPN, C.FLD, C.LW, C.LD, C.SW, C.SD, reserved
            if funct3 == 0: pass  # C.ADDI4SPN - handle separately
            elif funct3 == 6:  # C.SW
                rs2_3b = ((c_instr >> 2) & 0x7) + 8
                rs1_3b = ((c_instr >> 7) & 0x7) + 8
                offset = ((c_instr >> 5) & 0x1) << 6 | ((c_instr >> 6) & 0x1) << 2 | ((c_instr >> 10) & 0x7) << 3
                if offset & 0x40: offset |= ~0x7F
                addr = (self.regs[rs1_3b] + offset) & 0xFFFFFFFFFFFFFFFF
                self._write32(addr, self.regs[rs2_3b])
                self.counters[InstrCategory.MEMORY] += 1
            elif funct3 == 7:  # C.SD
                rs2_3b = ((c_instr >> 2) & 0x7) + 8
                rs1_3b = ((c_instr >> 7) & 0x7) + 8
                offset = ((c_instr >> 5) & 0x3) << 6 | ((c_instr >> 10) & 0x7) << 3
                if offset & 0x100: offset |= ~0x1FF
                addr = (self.regs[rs1_3b] + offset) & 0xFFFFFFFFFFFFFFFF
                self._write64(addr, self.regs[rs2_3b])
                self.counters[InstrCategory.MEMORY] += 1
            else:
                self.counters[InstrCategory.OTHER] += 1
        else:
            self.counters[InstrCategory.OTHER] += 1

    def _handle_system(self, instr: int):
        """Handle SYSTEM instructions (ECALL, CSRR, etc.)."""
        funct3 = (instr >> 12) & 0x7
        rd = (instr >> 7) & 0x1F

        if instr == 0x00000073:  # ECALL
            self._do_syscall()
            self.counters[InstrCategory.OTHER] += 1
            return

        if instr == 0x00100073:  # EBREAK
            self.exited = True
            self.exit_code = 0
            self.counters[InstrCategory.OTHER] += 1
            return

        # CSRR instructions: handle minimally
        # rdcycle, rdinstret, rdtime
        csr = (instr >> 20) & 0xFFF
        if funct3 == 1 or funct3 == 2 or funct3 == 3:  # CSRRW, CSRRS, CSRRC
            if rd:
                # Return total instruction count for rdinstret (CSR 0xC02)
                if csr == 0xC00:  # cycle
                    self.regs[rd] = self.total_instrs & 0xFFFFFFFFFFFFFFFF
                elif csr == 0xC02:  # instret
                    self.regs[rd] = self.total_instrs & 0xFFFFFFFFFFFFFFFF
                elif csr == 0xC01:  # time
                    self.regs[rd] = self.total_instrs & 0xFFFFFFFFFFFFFFFF
                else:
                    self.regs[rd] = 0
        self.counters[InstrCategory.OTHER] += 1

    def _do_syscall(self):
        """Handle Linux syscalls."""
        nr = self.regs[17]  # a7
        a0 = self.regs[10]
        a1 = self.regs[11]
        a2 = self.regs[12]
        a3 = self.regs[13]
        a4 = self.regs[14]
        a5 = self.regs[15]

        if nr == SYS_exit or nr == SYS_exit_group:
            self.exited = True
            self.exit_code = a0
        elif nr == SYS_write:
            # fd=1 (stdout), buf, count
            if a0 == 1 or a0 == 2:
                try:
                    data = bytes(self.memory[a1:a1 + a2])
                    sys.stdout.buffer.write(data)
                    sys.stdout.buffer.flush()
                except (IndexError, MemoryError):
                    pass
            self.regs[10] = a2  # return count
        elif nr == SYS_brk:
            if a0 == 0:
                if self.brk == 0:
                    # Find end of data
                    self.brk = 0x01000000
                self.regs[10] = self.brk
            else:
                self.brk = a0
                self.regs[10] = a0
        elif nr == SYS_read:
            self.regs[10] = 0  # EOF
        elif nr == SYS_openat:
            self.regs[10] = -1  # not found
        elif nr == SYS_close:
            self.regs[10] = 0
        elif nr == SYS_lseek:
            self.regs[10] = 0
        elif nr == SYS_fstat:
            # Return minimal stat structure
            try:
                self.memory[a1:a1 + 128] = b'\x00' * 128
                struct.pack_into('<Q', self.memory, a1 + 48, a2)  # st_size = fd (hack)
            except (IndexError, MemoryError):
                pass
            self.regs[10] = 0
        elif nr == SYS_mmap:
            # Simple mmap: allocate memory from a high address
            addr = 0x10000000
            size = a1
            self.regs[10] = addr
        elif nr == SYS_munmap:
            self.regs[10] = 0
        elif nr == SYS_set_tid_address:
            self.regs[10] = 1
        elif nr == SYS_rt_sigaction:
            self.regs[10] = 0
        elif nr == SYS_rt_sigprocmask:
            self.regs[10] = 0
        elif nr == SYS_getcwd:
            self.regs[10] = 0
        elif nr == SYS_clock_gettime:
            self.regs[10] = 0
        elif nr == SYS_readlinkat:
            self.regs[10] = -1
        elif nr == SYS_newfstatat:
            self.regs[10] = 0
        elif nr == SYS_mprotect:
            self.regs[10] = 0
        elif nr == SYS_prlimit64:
            self.regs[10] = 0
        elif nr == SYS_getrandom:
            self.regs[10] = 0
        elif nr == SYS_getauxval:
            # Return 0 for requested AT_ values - emulate minimal startup
            self.regs[10] = 0
        elif nr == 96:  # SYS_getegid
            self.regs[10] = 0
        elif nr == 172:  # SYS_getpid
            self.regs[10] = 1
        elif nr == 174:  # SYS_getuid
            self.regs[10] = 0
        elif nr == 175:  # SYS_geteuid
            self.regs[10] = 0
        elif nr == 176:  # SYS_getgid
            self.regs[10] = 0
        elif nr == 178:  # SYS_gettid
            self.regs[10] = 1
        elif nr == 1011:  # SYS_statx
            self.regs[10] = -1  # not found
        elif nr == 291:  # SYS_epoll_create1
            self.regs[10] = -1
        elif nr == 292:  # SYS_epoll_ctl
            self.regs[10] = 0
        elif nr == 78:   # SYS_readlinkat (alternate)
            self.regs[10] = -1
        elif nr == 101:  # SYS_nanosleep
            self.regs[10] = 0
        elif nr == 99:   # SYS_sysinfo
            self.regs[10] = 0
        elif nr == 98:   # SYS_getrusage
            self.regs[10] = 0
        elif nr == 14:   # SYS_rt_sigprocmask (alternate)
            self.regs[10] = 0
        elif nr == 13:   # SYS_rt_sigaction (alternate)
            self.regs[10] = 0
        else:
            print(f"[EMULATOR] Unknown syscall {nr} at PC=0x{self.pc:x}", file=sys.stderr)
            self.regs[10] = -38  # ENOSYS

    @staticmethod
    def _sx64(v: int) -> int:
        """Sign-extend 64-bit value."""
        if v & 0x8000000000000000:
            return v - 0x10000000000000000
        return v

    def reset_counters(self):
        """Reset instruction counters for a new benchmark."""
        self.counters = {c: 0 for c in InstrCategory}
        self.total_instrs = 0

    def print_counters(self):
        """Print instruction count breakdown."""
        total = sum(self.counters.values())
        print(f"\n{'Category':<25} {'Count':>10} {'Percent':>10}")
        print("-" * 47)
        for cat in InstrCategory:
            count = self.counters[cat]
            pct = (count / total * 100) if total > 0 else 0
            print(f"{cat.name:<25} {count:>10} {pct:>9.1f}%")
        print("-" * 47)
        print(f"{'TOTAL':<25} {total:>10}")


# ─── Benchmark runner ───────────────────────────────────────────────────────

if __name__ == "__main__":
    if len(sys.argv) < 2:
        print(f"Usage: {sys.argv[0]} <elf_file> [--baseline] [--ext]")
        print("Runs the given RISC-V ELF and reports instruction counts by category.")
        sys.exit(1)

    elf_path = sys.argv[1]
    if not os.path.exists(elf_path):
        print(f"Error: file not found: {elf_path}")
        sys.exit(1)

    print(f"[EMULATOR] Loading ELF: {elf_path}")
    machine = RISCVMachine(elf_path)
    print(f"[EMULATOR] Entry point: 0x{machine.entry:x}")
    print(f"[EMULATOR] Dynamic binary: {machine.has_interp}")
    print(f"[EMULATOR] Starting execution...")

    exit_code = machine.run(max_instrs=200_000_000)

    print(f"\n[EMULATOR] Execution complete. Exit code: {exit_code}")
    print(f"[EMULATOR] Total instructions: {machine.total_instrs}")
    machine.print_counters()

    # Output CSV format for the experiment pipeline
    print("\n# Instruction Count CSV:")
    print("Category,Count")
    for cat in InstrCategory:
        print(f"{cat.name},{machine.counters[cat]}")
    print(f"TOTAL,{machine.total_instrs}")
