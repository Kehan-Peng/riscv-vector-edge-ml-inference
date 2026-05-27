#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "custom_riscv_ext.h"
#include "custom_riscv_ext_ref.h"

#ifndef CUSTOMEXT_BENCH_ITERS
#define CUSTOMEXT_BENCH_ITERS 1000u
#endif

static uint64_t bench_ref_vadd8(uint32_t iters) {
    uint64_t start = customext_rdcycle();
    volatile uint32_t acc = 0;
    uint32_t i;
    for (i = 0; i < iters; ++i) {
        acc ^= customext_ref_vadd8(0x11223344u + i, 0x01010101u);
    }
    (void)acc;
    return customext_rdcycle() - start;
}

static uint64_t bench_hw_vadd8(uint32_t iters) {
    uint64_t start = customext_rdcycle();
    volatile uint32_t acc = 0;
    uint32_t i;
    for (i = 0; i < iters; ++i) {
#if defined(__riscv)
        acc ^= customext_vadd8(0x11223344u + i, 0x01010101u);
#else
        acc ^= customext_ref_vadd8(0x11223344u + i, 0x01010101u);
#endif
    }
    (void)acc;
    return customext_rdcycle() - start;
}

static uint64_t bench_ref_vdot3r(uint32_t iters) {
    uint64_t start = customext_rdcycle();
    volatile uint32_t acc = 0;
    uint32_t i;
    for (i = 0; i < iters; ++i) {
        acc ^= customext_ref_vdot3r(0x00030201u + i, 0x00FF0102u);
    }
    (void)acc;
    return customext_rdcycle() - start;
}

static uint64_t bench_hw_vdot3r(uint32_t iters) {
    uint64_t start = customext_rdcycle();
    volatile uint32_t acc = 0;
    uint32_t i;
    for (i = 0; i < iters; ++i) {
#if defined(__riscv)
        acc ^= customext_vdot3r(0x00030201u + i, 0x00FF0102u);
#else
        acc ^= customext_ref_vdot3r(0x00030201u + i, 0x00FF0102u);
#endif
    }
    (void)acc;
    return customext_rdcycle() - start;
}

static uint64_t bench_ref_matmul(uint32_t iters) {
    int32_t a[4][4];
    int32_t b[4][4];
    int32_t c[4][4];
    uint32_t i;
    memset(a, 0, sizeof(a));
    memset(b, 0, sizeof(b));
    memset(c, 0, sizeof(c));
    a[0][0] = 1;
    b[0][0] = 1;

    uint64_t start = customext_rdcycle();
    for (i = 0; i < iters; ++i) {
        customext_ref_matrix_zero_i32(c);
        customext_ref_matrix_mac_w_std(c, a, b);
    }
    return customext_rdcycle() - start;
}

static uint64_t bench_hw_matmul(uint32_t iters) {
    uint64_t start = customext_rdcycle();
    uint32_t i;
#if defined(__riscv)
    uint32_t a_mem[16] = {
        1, 2, 3, 4,
        5, 6, 7, 8,
        9, 10, 11, 12,
        13, 14, 15, 16
    };
    uint32_t b_mem[16] = {
        1, 0, 0, 0,
        0, 1, 0, 0,
        0, 0, 1, 0,
        0, 0, 0, 1
    };
    uint32_t c_mem[16];
    for (i = 0; i < iters; ++i) {
        customext_mzero_m0();
        customext_matrix_load_m1(a_mem, 16);
        customext_matrix_load_m2(b_mem, 16);
        customext_matrix_mac_w_m0_m1_m2();
        customext_matrix_store_m0(c_mem, 16);
    }
#else
    for (i = 0; i < iters; ++i) {
        (void)i;
    }
#endif
    return customext_rdcycle() - start;
}

static void print_speedup(const char *name, uint64_t ref_cycles, uint64_t hw_cycles) {
    double speedup = 0.0;
    if (hw_cycles != 0) {
        speedup = (double)ref_cycles / (double)hw_cycles;
    }
    printf("%-12s ref=%10llu hw=%10llu speedup=%8.3f\n",
           name,
           (unsigned long long)ref_cycles,
           (unsigned long long)hw_cycles,
           speedup);
}

int main(void) {
    uint64_t ref_vadd = bench_ref_vadd8(CUSTOMEXT_BENCH_ITERS);
    uint64_t hw_vadd  = bench_hw_vadd8(CUSTOMEXT_BENCH_ITERS);
    uint64_t ref_dot  = bench_ref_vdot3r(CUSTOMEXT_BENCH_ITERS);
    uint64_t hw_dot   = bench_hw_vdot3r(CUSTOMEXT_BENCH_ITERS);
    uint64_t ref_mat  = bench_ref_matmul(CUSTOMEXT_BENCH_ITERS / 10u);
    uint64_t hw_mat   = bench_hw_matmul(CUSTOMEXT_BENCH_ITERS / 10u);

    printf("Custom extension benchmark summary\n");
    print_speedup("vadd8", ref_vadd, hw_vadd);
    print_speedup("vdot3r", ref_dot, hw_dot);
    print_speedup("matmul", ref_mat, hw_mat);
    return 0;
}
