#ifndef CUSTOM_RISCV_EXT_H
#define CUSTOM_RISCV_EXT_H

#include <stddef.h>
#include <stdint.h>

#define CUSTOMEXT_OPCODE_CUSTOM0 0x0B
#define CUSTOMEXT_OPCODE_CUSTOM1 0x2B
#define CUSTOMEXT_FUNCT3_CUSTOM  0x0

#define CUSTOMEXT_FUNCT7_VADD8      0x00
#define CUSTOMEXT_FUNCT7_VABSDIFF8  0x01
#define CUSTOMEXT_FUNCT7_VCMPGT8    0x02
#define CUSTOMEXT_FUNCT7_VDOT3R     0x03
#define CUSTOMEXT_FUNCT7_VDOT3F     0x04

static inline uint32_t customext_vadd8(uint32_t a, uint32_t b) {
    uint32_t rd = 0;
#if defined(__riscv)
    asm volatile(
        ".insn r 0x0B, 0, 0x00, %0, %1, %2"
        : "=r"(rd)
        : "r"(a), "r"(b)
    );
#else
    (void)a;
    (void)b;
#endif
    return rd;
}

static inline uint32_t customext_vabsdiff8(uint32_t a, uint32_t b) {
    uint32_t rd = 0;
#if defined(__riscv)
    asm volatile(
        ".insn r 0x0B, 0, 0x01, %0, %1, %2"
        : "=r"(rd)
        : "r"(a), "r"(b)
    );
#else
    (void)a;
    (void)b;
#endif
    return rd;
}

static inline uint32_t customext_vcmpgt8(uint32_t a, uint32_t b) {
    uint32_t rd = 0;
#if defined(__riscv)
    asm volatile(
        ".insn r 0x0B, 0, 0x02, %0, %1, %2"
        : "=r"(rd)
        : "r"(a), "r"(b)
    );
#else
    (void)a;
    (void)b;
#endif
    return rd;
}

static inline uint32_t customext_vdot3r(uint32_t a, uint32_t b) {
    uint32_t rd = 0;
#if defined(__riscv)
    asm volatile(
        ".insn r 0x0B, 0, 0x03, %0, %1, %2"
        : "=r"(rd)
        : "r"(a), "r"(b)
    );
#else
    (void)a;
    (void)b;
#endif
    return rd;
}

static inline uint32_t customext_vdot3f(uint32_t a, uint32_t b) {
    uint32_t rd = 0;
#if defined(__riscv)
    asm volatile(
        ".insn r 0x0B, 0, 0x04, %0, %1, %2"
        : "=r"(rd)
        : "r"(a), "r"(b)
    );
#else
    (void)a;
    (void)b;
#endif
    return rd;
}

static inline uint32_t customext_v(uint32_t a, uint32_t b)       { return customext_vadd8(a, b); }
static inline uint32_t customext_vr(uint32_t a, uint32_t b)      { return customext_vabsdiff8(a, b); }
static inline uint32_t customext_vcom(uint32_t a, uint32_t b)    { return customext_vcmpgt8(a, b); }
static inline uint32_t customext_conv3(uint32_t a, uint32_t b)   { return customext_vdot3r(a, b); }
static inline uint32_t customext_mul3(uint32_t a, uint32_t b)    { return customext_vdot3f(a, b); }

static inline uint64_t customext_rdcycle(void) {
#if defined(__riscv) && (__riscv_xlen == 64)
    uint64_t value;
    asm volatile("rdcycle %0" : "=r"(value));
    return value;
#elif defined(__riscv) && (__riscv_xlen == 32)
    uint32_t hi0;
    uint32_t lo;
    uint32_t hi1;
    asm volatile(
        "1:\n"
        "rdcycleh %0\n"
        "rdcycle  %1\n"
        "rdcycleh %2\n"
        "bne      %0, %2, 1b\n"
        : "=&r"(hi0), "=&r"(lo), "=&r"(hi1)
    );
    return ((uint64_t)hi1 << 32) | lo;
#else
    return 0;
#endif
}

#if defined(__riscv)

static inline void customext_mzero_m0(void) { asm volatile(".word 0xF800002B" ::: "memory"); }
static inline void customext_mzero_m1(void) { asm volatile(".word 0xF80000AB" ::: "memory"); }
static inline void customext_mzero_m2(void) { asm volatile(".word 0xF800012B" ::: "memory"); }

static inline void customext_matrix_load_m1(const uint32_t *base, uint32_t stride_bytes) {
    register const uint32_t *a0_reg asm("a0") = base;
    register uint32_t a1_reg asm("a1") = stride_bytes;
    asm volatile(
        ".word ((0 << 27) | (0 << 25) | (11 << 20) | (10 << 15) | (0 << 12) | (2 << 10) | (1 << 7) | 0x2B)"
        :
        : "r"(a0_reg), "r"(a1_reg)
        : "memory"
    );
}

static inline void customext_matrix_load_m2(const uint32_t *base, uint32_t stride_bytes) {
    register const uint32_t *a0_reg asm("a0") = base;
    register uint32_t a1_reg asm("a1") = stride_bytes;
    asm volatile(
        ".word ((0 << 27) | (0 << 25) | (11 << 20) | (10 << 15) | (0 << 12) | (2 << 10) | (2 << 7) | 0x2B)"
        :
        : "r"(a0_reg), "r"(a1_reg)
        : "memory"
    );
}

static inline void customext_matrix_store_m0(uint32_t *base, uint32_t stride_bytes) {
    register uint32_t *a0_reg asm("a0") = base;
    register uint32_t a1_reg asm("a1") = stride_bytes;
    asm volatile(
        ".word ((1 << 27) | (2 << 25) | (11 << 20) | (10 << 15) | (0 << 12) | (2 << 10) | (0 << 7) | 0x2B)"
        :
        : "r"(a0_reg), "r"(a1_reg)
        : "memory"
    );
}

static inline void customext_matrix_mac_w_m0_m1_m2(void) {
    asm volatile(
        ".word ((30 << 27) | (0 << 25) | (2 << 21) | (1 << 18) | (0 << 15) | (0 << 12) | (2 << 10) | 0x2B)"
        ::: "memory"
    );
}

static inline void customext_matrix_mac_h_m0_m1_m2(void) {
    asm volatile(
        ".word ((28 << 27) | (0 << 25) | (2 << 21) | (1 << 18) | (0 << 15) | (0 << 12) | (1 << 10) | 0x2B)"
        ::: "memory"
    );
}

static inline void customext_matrix_mac_b_m0_m1_m2(void) {
    asm volatile(
        ".word ((2 << 27) | (0 << 25) | (2 << 21) | (1 << 18) | (0 << 15) | (0 << 12) | (0 << 10) | 0x2B)"
        ::: "memory"
    );
}

#endif

#endif
