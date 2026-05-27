#include <stddef.h>
#include <stdint.h>

#include "custom_ml_kernels.h"
#include "custom_riscv_ext.h"

#define TEST_FINISHER_BASE 0x00100000UL
#define UART0_BASE         0x10000000UL

#define CONV_H          28
#define CONV_W          28
#define CONV_C_IN        1
#define CONV_C_OUT       4
#define DEPTHWISE_C      4
#define RELU_WORDS     256

#define CONV_ITERS      40u
#define DEPTHWISE_ITERS 40u
#define RELU_ITERS     400u

static volatile uint32_t g_sink_u32;
static volatile int32_t g_sink_i32;

static int8_t g_conv_input[CONV_H * CONV_W * CONV_C_IN];
static int8_t g_conv_kernel[CONV_C_OUT * CONV_C_IN * 3 * 3];
static int32_t g_conv_out_scalar[(CONV_H - 2) * (CONV_W - 2) * CONV_C_OUT];
static int32_t g_conv_out_custom[(CONV_H - 2) * (CONV_W - 2) * CONV_C_OUT];

static int8_t g_dw_input[CONV_H * CONV_W * DEPTHWISE_C];
static int8_t g_dw_kernel[DEPTHWISE_C * 3 * 3];
static int32_t g_dw_out_scalar[(CONV_H - 2) * (CONV_W - 2) * DEPTHWISE_C];
static int32_t g_dw_out_custom[(CONV_H - 2) * (CONV_W - 2) * DEPTHWISE_C];

static int32_t g_relu_in[RELU_WORDS];
static int32_t g_relu_out_scalar[RELU_WORDS];
static int32_t g_relu_out_custom[RELU_WORDS];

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

static void uart_puthex32(uint32_t value)
{
    static const char hex[] = "0123456789ABCDEF";
    int shift;

    uart_puts("0x");
    for (shift = 28; shift >= 0; shift -= 4) {
        uart_putc(hex[(value >> shift) & 0xFu]);
    }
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

static uint32_t prng_next(uint32_t *state)
{
    uint32_t x = *state;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    *state = x;
    return x;
}

static void fill_random_i8(int8_t *dst, size_t len, uint32_t *state)
{
    size_t i;
    for (i = 0; i < len; ++i) {
        dst[i] = (int8_t)((int32_t)(prng_next(state) % 15u) - 7);
    }
}

static void fill_random_relu_words(int32_t *dst, size_t len, uint32_t *state)
{
    size_t i;
    for (i = 0; i < len; ++i) {
        dst[i] = (int32_t)customml_pack4_i8(
            (int8_t)((int32_t)(prng_next(state) % 255u) - 127),
            (int8_t)((int32_t)(prng_next(state) % 255u) - 127),
            (int8_t)((int32_t)(prng_next(state) % 255u) - 127),
            (int8_t)((int32_t)(prng_next(state) % 255u) - 127)
        );
    }
}

static int compare_i32_arrays(const int32_t *a, const int32_t *b, size_t len, const char *label)
{
    size_t i;
    for (i = 0; i < len; ++i) {
        if (a[i] != b[i]) {
            uart_puts("[FAIL] ");
            uart_puts(label);
            uart_puts(" idx=");
            uart_put_u64(i);
            uart_puts(" actual=");
            uart_puthex32((uint32_t)a[i]);
            uart_puts(" expect=");
            uart_puthex32((uint32_t)b[i]);
            uart_puts("\n");
            return 1;
        }
    }

    uart_puts("[PASS] ");
    uart_puts(label);
    uart_puts("\n");
    return 0;
}

static int validate_relu(void)
{
    static const int8_t cases[][4] = {
        { 5, -3, 0, 12 },
        { -1, -2, -3, -4 },
        { 0, 1, 2, 3 },
        { 127, -128, 64, -64 }
    };
    size_t i;

    for (i = 0; i < sizeof(cases) / sizeof(cases[0]); ++i) {
        int32_t packed = (int32_t)customml_pack4_i8(cases[i][0], cases[i][1], cases[i][2], cases[i][3]);
        int32_t scalar = relu_int8_scalar(packed);
        int32_t custom = relu_int8(packed);
        if (scalar != custom) {
            uart_puts("[FAIL] relu_int8 case=");
            uart_put_u64(i);
            uart_puts(" scalar=");
            uart_puthex32((uint32_t)scalar);
            uart_puts(" custom=");
            uart_puthex32((uint32_t)custom);
            uart_puts("\n");
            return 1;
        }
    }

    uart_puts("[PASS] relu_int8 mixed-sign lanes\n");
    return 0;
}

static int validate_conv3x3(void)
{
    enum { H = 5, W = 5, C_IN = 2, C_OUT = 3 };
    int8_t input[H * W * C_IN];
    int8_t kernel[C_OUT * C_IN * 3 * 3];
    int32_t scalar[(H - 2) * (W - 2) * C_OUT];
    int32_t custom[(H - 2) * (W - 2) * C_OUT];
    uint32_t seed = 0x12345678u;

    fill_random_i8(input, sizeof(input) / sizeof(input[0]), &seed);
    fill_random_i8(kernel, sizeof(kernel) / sizeof(kernel[0]), &seed);

    conv3x3_int8_scalar(input, kernel, scalar, H, W, C_IN, C_OUT);
    conv3x3_int8(input, kernel, custom, H, W, C_IN, C_OUT);

    return compare_i32_arrays(custom, scalar, sizeof(scalar) / sizeof(scalar[0]), "conv3x3_int8 5x5x2 -> 3x3x3");
}

static int validate_depthwise(void)
{
    enum { H = 5, W = 5, C = 4 };
    int8_t input[H * W * C];
    int8_t kernel[C * 3 * 3];
    int32_t scalar[(H - 2) * (W - 2) * C];
    int32_t custom[(H - 2) * (W - 2) * C];
    uint32_t seed = 0xCAFEBABEu;

    fill_random_i8(input, sizeof(input) / sizeof(input[0]), &seed);
    fill_random_i8(kernel, sizeof(kernel) / sizeof(kernel[0]), &seed);

    depthwise_conv3x3_int8_scalar(input, kernel, scalar, H, W, C);
    depthwise_conv3x3_int8(input, kernel, custom, H, W, C);

    return compare_i32_arrays(custom, scalar, sizeof(scalar) / sizeof(scalar[0]), "depthwise_conv3x3_int8 5x5x4");
}

static void init_bench_inputs(void)
{
    uint32_t seed = 0x31415926u;

    fill_random_i8(g_conv_input, sizeof(g_conv_input) / sizeof(g_conv_input[0]), &seed);
    fill_random_i8(g_conv_kernel, sizeof(g_conv_kernel) / sizeof(g_conv_kernel[0]), &seed);
    fill_random_i8(g_dw_input, sizeof(g_dw_input) / sizeof(g_dw_input[0]), &seed);
    fill_random_i8(g_dw_kernel, sizeof(g_dw_kernel) / sizeof(g_dw_kernel[0]), &seed);
    fill_random_relu_words(g_relu_in, sizeof(g_relu_in) / sizeof(g_relu_in[0]), &seed);
}

static uint64_t bench_conv_scalar(uint32_t iters)
{
    uint32_t i;
    uint64_t start = customext_rdcycle();

    for (i = 0; i < iters; ++i) {
        conv3x3_int8_scalar(g_conv_input, g_conv_kernel, g_conv_out_scalar, CONV_H, CONV_W, CONV_C_IN, CONV_C_OUT);
        g_sink_i32 ^= g_conv_out_scalar[(i * 17u) % ((CONV_H - 2) * (CONV_W - 2) * CONV_C_OUT)];
    }

    return customext_rdcycle() - start;
}

static uint64_t bench_conv_custom(uint32_t iters)
{
    uint32_t i;
    uint64_t start = customext_rdcycle();

    for (i = 0; i < iters; ++i) {
        conv3x3_int8(g_conv_input, g_conv_kernel, g_conv_out_custom, CONV_H, CONV_W, CONV_C_IN, CONV_C_OUT);
        g_sink_i32 ^= g_conv_out_custom[(i * 17u) % ((CONV_H - 2) * (CONV_W - 2) * CONV_C_OUT)];
    }

    return customext_rdcycle() - start;
}

static uint64_t bench_depthwise_scalar(uint32_t iters)
{
    uint32_t i;
    uint64_t start = customext_rdcycle();

    for (i = 0; i < iters; ++i) {
        depthwise_conv3x3_int8_scalar(g_dw_input, g_dw_kernel, g_dw_out_scalar, CONV_H, CONV_W, DEPTHWISE_C);
        g_sink_i32 ^= g_dw_out_scalar[(i * 19u) % ((CONV_H - 2) * (CONV_W - 2) * DEPTHWISE_C)];
    }

    return customext_rdcycle() - start;
}

static uint64_t bench_depthwise_custom(uint32_t iters)
{
    uint32_t i;
    uint64_t start = customext_rdcycle();

    for (i = 0; i < iters; ++i) {
        depthwise_conv3x3_int8(g_dw_input, g_dw_kernel, g_dw_out_custom, CONV_H, CONV_W, DEPTHWISE_C);
        g_sink_i32 ^= g_dw_out_custom[(i * 19u) % ((CONV_H - 2) * (CONV_W - 2) * DEPTHWISE_C)];
    }

    return customext_rdcycle() - start;
}

static uint64_t bench_relu_scalar(uint32_t iters)
{
    uint32_t iter;
    int32_t value = (int32_t)0x807F10F0u;
    uint64_t start = customext_rdcycle();

    for (iter = 0; iter < iters; ++iter) {
        value ^= (int32_t)(0x0103FF80u + iter);
        value = relu_int8_scalar(value);
    }

    g_sink_u32 ^= (uint32_t)value;
    return customext_rdcycle() - start;
}

static uint64_t bench_relu_custom(uint32_t iters)
{
    uint32_t iter;
    int32_t value = (int32_t)0x807F10F0u;
    uint64_t start = customext_rdcycle();

    for (iter = 0; iter < iters; ++iter) {
        value ^= (int32_t)(0x0103FF80u + iter);
        value = relu_int8(value);
    }

    g_sink_u32 ^= (uint32_t)value;
    return customext_rdcycle() - start;
}

static void print_bench_line(const char *name, uint64_t scalar_cycles, uint64_t custom_cycles)
{
    uart_puts(name);
    uart_puts(": scalar=");
    uart_put_u64(scalar_cycles);
    uart_puts(" custom=");
    uart_put_u64(custom_cycles);
    uart_puts(" speedup=");
    uart_put_ratio_milli(scalar_cycles, custom_cycles);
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
    uint64_t scalar_conv;
    uint64_t custom_conv;
    uint64_t scalar_dw;
    uint64_t custom_dw;
    uint64_t scalar_relu;
    uint64_t custom_relu;
    int fail = 0;

    uart_puts("QEMU ML kernel benchmark\n");

    fail |= validate_relu();
    fail |= validate_conv3x3();
    fail |= validate_depthwise();

    if (fail) {
        uart_puts("FAIL: validation failed before benchmarking.\n");
        qemu_finish(0);
        return 1;
    }

    init_bench_inputs();

    scalar_conv = bench_conv_scalar(CONV_ITERS);
    custom_conv = bench_conv_custom(CONV_ITERS);
    fail |= compare_i32_arrays(g_conv_out_custom, g_conv_out_scalar, (CONV_H - 2) * (CONV_W - 2) * CONV_C_OUT, "conv3x3_int8 28x28x1 -> 26x26x4");

    scalar_dw = bench_depthwise_scalar(DEPTHWISE_ITERS);
    custom_dw = bench_depthwise_custom(DEPTHWISE_ITERS);
    fail |= compare_i32_arrays(g_dw_out_custom, g_dw_out_scalar, (CONV_H - 2) * (CONV_W - 2) * DEPTHWISE_C, "depthwise_conv3x3_int8 28x28x4");

    scalar_relu = bench_relu_scalar(RELU_ITERS);
    custom_relu = bench_relu_custom(RELU_ITERS);
    fail |= compare_i32_arrays(g_relu_out_custom, g_relu_out_scalar, RELU_WORDS, "relu_int8 packed words");

    if (!fail) {
        print_bench_line("conv3x3", scalar_conv, custom_conv);
        print_bench_line("depthwise3x3", scalar_dw, custom_dw);
        print_bench_line("relu4xint8", scalar_relu, custom_relu);
        uart_puts("PASS: benchmark completed.\n");
    } else {
        uart_puts("FAIL: benchmark post-check failed.\n");
    }

    qemu_finish(!fail);
    return fail;
}
