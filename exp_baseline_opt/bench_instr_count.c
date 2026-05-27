#include <stdint.h>
#include <stdio.h>

#if defined(USE_CUSTOM_EXT_COUNT_STUB)
#include "custom_riscv_ext_count_stub.h"
#else
#include "custom_riscv_ext.h"
#endif

uint32_t scalar_opt_vadd8(uint32_t a, uint32_t b);
uint32_t scalar_opt_vabsdiff8(uint32_t a, uint32_t b);
uint32_t scalar_opt_vcmpgt8(uint32_t a, uint32_t b);
uint32_t scalar_opt_dot3(uint32_t a, uint32_t b);
void scalar_opt_matmul4x4(const int8_t a[4][4], const int8_t b[4][4], int32_t c[4][4]);

#ifndef ITERS
#define ITERS 10000u
#endif

static volatile uint32_t sink_u32;
static volatile int32_t sink_i32;

static inline uint64_t rdinstret64(void)
{
#if defined(__riscv) && (__riscv_xlen == 64)
    uint64_t value;
    asm volatile("rdinstret %0" : "=r"(value));
    return value;
#elif defined(__riscv) && (__riscv_xlen == 32)
    uint32_t hi0;
    uint32_t lo;
    uint32_t hi1;
    asm volatile(
        "1:\n"
        "rdinstreth %0\n"
        "rdinstret  %1\n"
        "rdinstreth %2\n"
        "bne        %0, %2, 1b\n"
        : "=&r"(hi0), "=&r"(lo), "=&r"(hi1)
    );
    return ((uint64_t)hi1 << 32) | lo;
#else
    return 0;
#endif
}

static uint64_t bench_vadd8(void)
{
    uint32_t acc = 0x13572468u;
    uint64_t start = rdinstret64();
    for (uint32_t i = 0; i < ITERS; ++i) {
#if defined(USE_CUSTOM_EXT)
        acc ^= customext_vadd8(0x11223344u + i, 0x01010101u);
#else
        acc ^= scalar_opt_vadd8(0x11223344u + i, 0x01010101u);
#endif
    }
    sink_u32 ^= acc;
    return rdinstret64() - start;
}

static uint64_t bench_vabsdiff8(void)
{
    uint32_t acc = 0x24681357u;
    uint64_t start = rdinstret64();
    for (uint32_t i = 0; i < ITERS; ++i) {
#if defined(USE_CUSTOM_EXT)
        acc ^= customext_vabsdiff8(0x807f00ffu + i, 0x7f008001u);
#else
        acc ^= scalar_opt_vabsdiff8(0x807f00ffu + i, 0x7f008001u);
#endif
    }
    sink_u32 ^= acc;
    return rdinstret64() - start;
}

static uint64_t bench_vcmpgt8(void)
{
    uint32_t acc = 0x89abcdefu;
    uint64_t start = rdinstret64();
    for (uint32_t i = 0; i < ITERS; ++i) {
#if defined(USE_CUSTOM_EXT)
        acc ^= customext_vcmpgt8(0x807f00ffu + i, 0x7f008001u);
#else
        acc ^= scalar_opt_vcmpgt8(0x807f00ffu + i, 0x7f008001u);
#endif
    }
    sink_u32 ^= acc;
    return rdinstret64() - start;
}

static uint64_t bench_dot3(void)
{
    uint32_t acc = 0;
    uint64_t start = rdinstret64();
    for (uint32_t i = 0; i < ITERS; ++i) {
#if defined(USE_CUSTOM_EXT)
        acc ^= customext_vdot3f(0x00030201u + i, 0x00ff0102u);
#else
        acc ^= scalar_opt_dot3(0x00030201u + i, 0x00ff0102u);
#endif
    }
    sink_u32 ^= acc;
    return rdinstret64() - start;
}

static uint64_t bench_matmul4x4(void)
{
    int8_t a[4][4] = {
        { 1, -2, 3, -4 },
        { 5, 6, -7, 8 },
        { -9, 10, 11, -12 },
        { 13, -14, 15, 16 }
    };
    int8_t b[4][4] = {
        { -1, 2, -3, 4 },
        { 5, -6, 7, -8 },
        { 9, 10, -11, -12 },
        { -13, 14, 15, -16 }
    };
    int32_t c[4][4];
    uint64_t start = rdinstret64();

    for (uint32_t i = 0; i < (ITERS / 100u); ++i) {
#if defined(USE_CUSTOM_EXT) && defined(__riscv)
        customext_mzero_m0();
        customext_matrix_load_m1((const uint32_t *)a, 16u);
        customext_matrix_load_m2((const uint32_t *)b, 16u);
        customext_matrix_mac_w_m0_m1_m2();
        customext_matrix_store_m0((uint32_t *)c, 16u);
#else
        scalar_opt_matmul4x4(a, b, c);
#endif
        sink_i32 ^= c[i & 3u][(i >> 2) & 3u];
    }

    return rdinstret64() - start;
}

static void print_count(const char *name, uint64_t count)
{
    printf("%s,%llu\n", name, (unsigned long long)count);
}

int main(void)
{
    puts("Kernel,Instrs");
    print_count("vadd8", bench_vadd8());
    print_count("vabsdiff8", bench_vabsdiff8());
    print_count("vcmpgt8", bench_vcmpgt8());
    print_count("dot3", bench_dot3());
    print_count("matmul4x4", bench_matmul4x4());
    return (sink_u32 == 0xffffffffu && sink_i32 == -1) ? 1 : 0;
}
