#include <stdint.h>

#include "custom_riscv_ext.h"

#define TEST_FINISHER_BASE 0x00100000UL
#define UART0_BASE         0x10000000UL

#define VEC_ITERS   2000u
#define MAT_ITERS     64u

static volatile uint32_t g_sink_u32;
static volatile int32_t g_sink_i32;

static inline void uart_putc(char ch)
{
    *(volatile uint8_t *)UART0_BASE = (uint8_t)ch;
}

static void uart_puts(const char *s)
{
    while (*s) {
        if (*s == '\n') {
            uart_putc('\r');
        }
        uart_putc(*s++);
    }
}

static void uart_put_u64(uint64_t value)
{
    char buf[21];
    int idx = 20;

    buf[idx] = '\0';
    do {
        uint64_t q = value / 10u;
        uint64_t r = value % 10u;
        buf[--idx] = (char)('0' + (char)r);
        value = q;
    } while (value != 0u);

    uart_puts(&buf[idx]);
}

static void uart_put_ratio_milli(uint64_t num, uint64_t den)
{
    uint64_t scaled;
    uint64_t ipart;
    uint64_t frac;

    if (den == 0u) {
        uart_puts("NA");
        return;
    }

    scaled = (num * 1000u) / den;
    ipart = scaled / 1000u;
    frac = scaled % 1000u;

    uart_put_u64(ipart);
    uart_putc('.');
    uart_putc((char)('0' + (char)(frac / 100u)));
    uart_putc((char)('0' + (char)((frac / 10u) % 10u)));
    uart_putc((char)('0' + (char)(frac % 10u)));
}

static inline uint32_t scalar_vadd8(uint32_t a, uint32_t b)
{
    uint32_t out = 0;
    uint32_t lane;
    for (lane = 0; lane < 4; ++lane) {
        uint32_t av = (a >> (lane * 8)) & 0xFFu;
        uint32_t bv = (b >> (lane * 8)) & 0xFFu;
        out |= ((av + bv) & 0xFFu) << (lane * 8);
    }
    return out;
}

static inline uint32_t scalar_vdot3r(uint32_t a, uint32_t b)
{
    int32_t a0 = (int8_t)(a & 0xFFu);
    int32_t a1 = (int8_t)((a >> 8) & 0xFFu);
    int32_t a2 = (int8_t)((a >> 16) & 0xFFu);
    int32_t b0 = (int8_t)(b & 0xFFu);
    int32_t b1 = (int8_t)((b >> 8) & 0xFFu);
    int32_t b2 = (int8_t)((b >> 16) & 0xFFu);
    return (uint32_t)(a0 * b2 + a1 * b1 + a2 * b0);
}

static void scalar_matmul_4x4(int32_t c[4][4], const int32_t a[4][4], const int32_t b[4][4])
{
    uint32_t i;
    uint32_t j;
    uint32_t k;

    for (i = 0; i < 4; ++i) {
        for (j = 0; j < 4; ++j) {
            int32_t acc = 0;
            for (k = 0; k < 4; ++k) {
                acc += a[i][k] * b[k][j];
            }
            c[i][j] = acc;
        }
    }
}

static uint64_t bench_scalar_vadd8(uint32_t iters)
{
    uint32_t i;
    uint32_t acc = 0;
    uint64_t start = customext_rdcycle();

    for (i = 0; i < iters; ++i) {
        acc ^= scalar_vadd8(0x11223344u + i, 0x01010101u);
    }

    g_sink_u32 = acc;
    return customext_rdcycle() - start;
}

static uint64_t bench_custom_vadd8(uint32_t iters)
{
    uint32_t i;
    uint32_t acc = 0;
    uint64_t start = customext_rdcycle();

    for (i = 0; i < iters; ++i) {
        acc ^= customext_vadd8(0x11223344u + i, 0x01010101u);
    }

    g_sink_u32 = acc;
    return customext_rdcycle() - start;
}

static uint64_t bench_scalar_vdot3r(uint32_t iters)
{
    uint32_t i;
    uint32_t acc = 0;
    uint64_t start = customext_rdcycle();

    for (i = 0; i < iters; ++i) {
        acc ^= scalar_vdot3r(0x00030201u + i, 0x00010203u);
    }

    g_sink_u32 = acc;
    return customext_rdcycle() - start;
}

static uint64_t bench_custom_vdot3r(uint32_t iters)
{
    uint32_t i;
    uint32_t acc = 0;
    uint64_t start = customext_rdcycle();

    for (i = 0; i < iters; ++i) {
        acc ^= customext_vdot3r(0x00030201u + i, 0x00010203u);
    }

    g_sink_u32 = acc;
    return customext_rdcycle() - start;
}

static uint64_t bench_scalar_matmul(uint32_t iters)
{
    static const int32_t a[4][4] = {
        { 1,  2,  3,  4},
        { 5,  6,  7,  8},
        { 9, 10, 11, 12},
        {13, 14, 15, 16}
    };
    static const int32_t b[4][4] = {
        { 1,  0,  0,  0},
        { 0,  1,  0,  0},
        { 0,  0,  1,  0},
        { 0,  0,  0,  1}
    };
    int32_t c[4][4];
    uint32_t i;
    uint64_t start = customext_rdcycle();

    for (i = 0; i < iters; ++i) {
        scalar_matmul_4x4(c, a, b);
    }

    g_sink_i32 = c[0][0];
    return customext_rdcycle() - start;
}

static uint64_t bench_custom_matmul(uint32_t iters)
{
    static uint32_t a_mem[16] = {
        1, 2, 3, 4,
        5, 6, 7, 8,
        9, 10, 11, 12,
        13, 14, 15, 16
    };
    static uint32_t b_mem[16] = {
        1, 0, 0, 0,
        0, 1, 0, 0,
        0, 0, 1, 0,
        0, 0, 0, 1
    };
    static uint32_t c_mem[16];
    uint32_t i;
    uint64_t start = customext_rdcycle();

    for (i = 0; i < iters; ++i) {
        customext_mzero_m0();
        customext_matrix_load_m1(a_mem, 16u);
        customext_matrix_load_m2(b_mem, 16u);
        customext_matrix_mac_w_m0_m1_m2();
        customext_matrix_store_m0(c_mem, 16u);
    }

    g_sink_u32 = c_mem[0];
    return customext_rdcycle() - start;
}

static void print_bench_line(const char *name, uint64_t scalar_cycles, uint64_t custom_cycles, uint64_t ops_per_iter)
{
    uart_puts(name);
    uart_puts(": scalar=");
    uart_put_u64(scalar_cycles);
    uart_puts(" custom=");
    uart_put_u64(custom_cycles);
    uart_puts(" speedup=");
    uart_put_ratio_milli(scalar_cycles, custom_cycles);
    uart_puts(" ops/cycle=");
    uart_put_ratio_milli((uint64_t)VEC_ITERS * ops_per_iter, custom_cycles);
    uart_puts("\n");
}

static void print_matmul_line(uint64_t scalar_cycles, uint64_t custom_cycles)
{
    uart_puts("matmul4x4: scalar=");
    uart_put_u64(scalar_cycles);
    uart_puts(" custom=");
    uart_put_u64(custom_cycles);
    uart_puts(" speedup=");
    uart_put_ratio_milli(scalar_cycles, custom_cycles);
    uart_puts(" MAC/cycle=");
    uart_put_ratio_milli((uint64_t)MAT_ITERS * 64u, custom_cycles);
    uart_puts("\n");
}

static void qemu_finish(int pass)
{
    *(volatile uint32_t *)TEST_FINISHER_BASE = pass ? 0x5555u : 0x3333u;
    for (;;) {
    }
}

int main(void)
{
    uint64_t scalar_vadd;
    uint64_t custom_vadd;
    uint64_t scalar_dot;
    uint64_t custom_dot;
    uint64_t scalar_mat;
    uint64_t custom_mat;

    uart_puts("QEMU custom extension benchmark\n");

    scalar_vadd = bench_scalar_vadd8(VEC_ITERS);
    custom_vadd = bench_custom_vadd8(VEC_ITERS);
    scalar_dot  = bench_scalar_vdot3r(VEC_ITERS);
    custom_dot  = bench_custom_vdot3r(VEC_ITERS);
    scalar_mat  = bench_scalar_matmul(MAT_ITERS);
    custom_mat  = bench_custom_matmul(MAT_ITERS);

    print_bench_line("vadd8", scalar_vadd, custom_vadd, 4u);
    print_bench_line("vdot3r", scalar_dot, custom_dot, 3u);
    print_matmul_line(scalar_mat, custom_mat);

    qemu_finish(1);
    return 0;
}
