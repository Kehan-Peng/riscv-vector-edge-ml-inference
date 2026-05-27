#include <stdint.h>

#include "custom_riscv_ext.h"

#define TEST_FINISHER_BASE 0x00100000UL
#define UART0_BASE         0x10000000UL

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

static void uart_puthex32(uint32_t value)
{
    static const char hex[] = "0123456789ABCDEF";
    int shift;

    uart_puts("0x");
    for (shift = 28; shift >= 0; shift -= 4) {
        uart_putc(hex[(value >> shift) & 0xFu]);
    }
}

static int check_equal_u32(const char *label, uint32_t actual, uint32_t expect)
{
    if (actual == expect) {
        uart_puts("[PASS] ");
        uart_puts(label);
        uart_puts(" = ");
        uart_puthex32(actual);
        uart_puts("\n");
        return 0;
    }

    uart_puts("[FAIL] ");
    uart_puts(label);
    uart_puts(" actual=");
    uart_puthex32(actual);
    uart_puts(" expect=");
    uart_puthex32(expect);
    uart_puts("\n");
    return 1;
}

static int run_vector_tests(void)
{
    int fail = 0;
    uint32_t add = customext_vadd8(0x11223344u, 0x01010101u);
    uint32_t abs = customext_vabsdiff8(0x11223344u, 0x01010101u);
    uint32_t cmp = customext_vcmpgt8(0x11223344u, 0x01010101u);
    uint32_t dotr = customext_vdot3r(0x00030201u, 0x00010203u);
    uint32_t dotf = customext_vdot3f(0x00030201u, 0x00010203u);

    fail |= check_equal_u32("vadd8", add, 0x12233445u);
    fail |= check_equal_u32("vabsdiff8", abs, 0x10213243u);
    fail |= check_equal_u32("vcmpgt8", cmp, 0xFFFFFFFFu);
    fail |= check_equal_u32("vdot3r", dotr, 14u);
    fail |= check_equal_u32("vdot3f", dotf, 10u);
    return fail;
}

static void qemu_finish(int pass)
{
    *(volatile uint32_t *)TEST_FINISHER_BASE = pass ? 0x5555u : 0x3333u;
    for (;;) {
    }
}

static int run_matrix_test(void)
{
    int fail = 0;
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
    unsigned i;

    customext_mzero_m0();
    customext_matrix_load_m1(a_mem, 16);
    customext_matrix_load_m2(b_mem, 16);
    customext_matrix_mac_w_m0_m1_m2();
    customext_matrix_store_m0(c_mem, 16);

    for (i = 0; i < 16; ++i) {
        if (c_mem[i] != a_mem[i]) {
            uart_puts("[FAIL] mmasa.w c_mem[");
            uart_putc('0' + (char)(i / 10));
            uart_putc('0' + (char)(i % 10));
            uart_puts("]=");
            uart_puthex32(c_mem[i]);
            uart_puts(" expect=");
            uart_puthex32(a_mem[i]);
            uart_puts("\n");
            fail = 1;
        }
    }

    if (!fail) {
        uart_puts("[PASS] mmasa.w identity matmul\n");
    }
    return fail;
}

int main(void)
{
    int fail = 0;

    uart_puts("QEMU custom extension runtime validation\n");
    fail |= run_vector_tests();
    fail |= run_matrix_test();

    if (!fail) {
        uart_puts("PASS: patched QEMU executed custom vector and matrix instructions.\n");
    } else {
        uart_puts("FAIL: patched QEMU runtime validation failed.\n");
    }

    qemu_finish(!fail);
    return fail;
}
