#ifndef CUSTOM_RISCV_EXT_COUNT_STUB_H
#define CUSTOM_RISCV_EXT_COUNT_STUB_H

#include <stdint.h>

static inline uint32_t customext_vadd8(uint32_t a, uint32_t b) {
    uint32_t rd;
    asm volatile("add %0, %1, %2" : "=r"(rd) : "r"(a), "r"(b));
    return rd;
}

static inline uint32_t customext_vabsdiff8(uint32_t a, uint32_t b) {
    uint32_t rd;
    asm volatile("add %0, %1, %2" : "=r"(rd) : "r"(a), "r"(b));
    return rd;
}

static inline uint32_t customext_vcmpgt8(uint32_t a, uint32_t b) {
    uint32_t rd;
    asm volatile("add %0, %1, %2" : "=r"(rd) : "r"(a), "r"(b));
    return rd;
}

static inline uint32_t customext_vdot3f(uint32_t a, uint32_t b) {
    uint32_t rd;
    asm volatile("add %0, %1, %2" : "=r"(rd) : "r"(a), "r"(b));
    return rd;
}

static inline void customext_mzero_m0(void) {
    asm volatile("addi x0, x0, 0" ::: "memory");
}

static inline void customext_matrix_load_m1(const uint32_t *base, uint32_t stride_bytes) {
    register const uint32_t *a0_reg asm("a0") = base;
    register uint32_t a1_reg asm("a1") = stride_bytes;
    asm volatile("addi x0, x0, 0" :: "r"(a0_reg), "r"(a1_reg) : "memory");
}

static inline void customext_matrix_load_m2(const uint32_t *base, uint32_t stride_bytes) {
    register const uint32_t *a0_reg asm("a0") = base;
    register uint32_t a1_reg asm("a1") = stride_bytes;
    asm volatile("addi x0, x0, 0" :: "r"(a0_reg), "r"(a1_reg) : "memory");
}

static inline void customext_matrix_mac_w_m0_m1_m2(void) {
    asm volatile("addi x0, x0, 0" ::: "memory");
}

static inline void customext_matrix_store_m0(uint32_t *base, uint32_t stride_bytes) {
    register uint32_t *a0_reg asm("a0") = base;
    register uint32_t a1_reg asm("a1") = stride_bytes;
    asm volatile("addi x0, x0, 0" :: "r"(a0_reg), "r"(a1_reg) : "memory");
}

#endif
