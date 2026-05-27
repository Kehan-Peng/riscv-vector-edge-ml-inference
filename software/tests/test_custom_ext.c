#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "custom_ml_kernels.h"
#include "custom_riscv_ext.h"
#include "custom_riscv_ext_ref.h"

static int test_vector_ops(void) {
    uint32_t a = 0x11223344u;
    uint32_t b = 0x01010101u;

    uint32_t ref_add = customext_ref_vadd8(a, b);
    uint32_t ref_abs = customext_ref_vabsdiff8(a, b);
    uint32_t ref_cmp = customext_ref_vcmpgt8(a, b);
    uint32_t ref_dotr = customext_ref_vdot3r(a, b);
    uint32_t ref_dotf = customext_ref_vdot3f(a, b);

    printf("[vector] vadd8     = 0x%08x\n", ref_add);
    printf("[vector] vabsdiff8 = 0x%08x\n", ref_abs);
    printf("[vector] vcmpgt8   = 0x%08x\n", ref_cmp);
    printf("[vector] vdot3r    = %u\n", ref_dotr);
    printf("[vector] vdot3f    = %u\n", ref_dotf);

    if (ref_add != 0x12233445u) {
        return 1;
    }

    return 0;
}

static int test_matrix_ref(void) {
    int32_t a[4][4] = {
        { 1,  2,  3,  4},
        { 5,  6,  7,  8},
        { 9, 10, 11, 12},
        {13, 14, 15, 16}
    };
    int32_t b[4][4] = {
        {1, 0, 0, 0},
        {0, 1, 0, 0},
        {0, 0, 1, 0},
        {0, 0, 0, 1}
    };
    int32_t c[4][4];

    memset(c, 0, sizeof(c));
    customext_ref_matrix_mac_w_std(c, a, b);

    if (memcmp(a, c, sizeof(a)) != 0) {
        return 2;
    }

    printf("[matrix] 4x4 int32 MAC reference passed\n");
    return 0;
}

static int test_conv_demo_ref(void) {
    int8_t signal[6] = {1, 2, 3, 4, 5, 6};
    int8_t kernel[3] = {1, 0, -1};
    int32_t out[4] = {0, 0, 0, 0};

    customext_ref_conv1d3_valid_i8(signal, 6, kernel, out);

    printf("[demo] conv outputs = {%d, %d, %d, %d}\n", out[0], out[1], out[2], out[3]);
    return 0;
}

static uint32_t prng_next(uint32_t *state) {
    uint32_t x = *state;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    *state = x;
    return x;
}

static void fill_random_i8(int8_t *dst, size_t len, uint32_t *state) {
    size_t i;
    for (i = 0; i < len; ++i) {
        dst[i] = (int8_t)((int32_t)(prng_next(state) % 15u) - 7);
    }
}

static int test_relu_int8(void) {
    static const int8_t cases[][4] = {
        { 5, -3, 0, 12 },
        { -1, -2, -3, -4 },
        { 0, 1, 2, 3 },
        { 127, -128, 64, -64 }
    };
    size_t i;

    for (i = 0; i < sizeof(cases) / sizeof(cases[0]); ++i) {
        int32_t packed = (int32_t)customml_pack4_i8(cases[i][0], cases[i][1], cases[i][2], cases[i][3]);
        int32_t ref = relu_int8_scalar(packed);
        int32_t got = relu_int8(packed);
        if (ref != got) {
            printf("FAIL: relu_int8 case=%zu ref=0x%08x got=0x%08x\n", i, (unsigned)ref, (unsigned)got);
            return 3;
        }
    }

    printf("[ml] relu_int8 packed-lane test passed\n");
    return 0;
}

static int test_conv3x3_int8(void) {
    enum { H = 5, W = 5, C_IN = 2, C_OUT = 3 };
    int8_t input[H * W * C_IN];
    int8_t kernel[C_OUT * C_IN * 3 * 3];
    int32_t ref[(H - 2) * (W - 2) * C_OUT];
    int32_t got[(H - 2) * (W - 2) * C_OUT];
    uint32_t seed = 0x12345678u;

    fill_random_i8(input, sizeof(input) / sizeof(input[0]), &seed);
    fill_random_i8(kernel, sizeof(kernel) / sizeof(kernel[0]), &seed);

    conv3x3_int8_scalar(input, kernel, ref, H, W, C_IN, C_OUT);
    conv3x3_int8(input, kernel, got, H, W, C_IN, C_OUT);

    if (memcmp(ref, got, sizeof(ref)) != 0) {
        size_t i;
        for (i = 0; i < sizeof(ref) / sizeof(ref[0]); ++i) {
            if (ref[i] != got[i]) {
                printf("FAIL: conv3x3_int8 idx=%zu ref=%d got=%d\n", i, ref[i], got[i]);
                return 4;
            }
        }
    }

    printf("[ml] conv3x3_int8 5x5x2 -> 3x3x3 passed\n");
    return 0;
}

static int test_depthwise_conv3x3_int8(void) {
    enum { H = 5, W = 5, C = 4 };
    int8_t input[H * W * C];
    int8_t kernel[C * 3 * 3];
    int32_t ref[(H - 2) * (W - 2) * C];
    int32_t got[(H - 2) * (W - 2) * C];
    uint32_t seed = 0xCAFEBABEu;

    fill_random_i8(input, sizeof(input) / sizeof(input[0]), &seed);
    fill_random_i8(kernel, sizeof(kernel) / sizeof(kernel[0]), &seed);

    depthwise_conv3x3_int8_scalar(input, kernel, ref, H, W, C);
    depthwise_conv3x3_int8(input, kernel, got, H, W, C);

    if (memcmp(ref, got, sizeof(ref)) != 0) {
        size_t i;
        for (i = 0; i < sizeof(ref) / sizeof(ref[0]); ++i) {
            if (ref[i] != got[i]) {
                printf("FAIL: depthwise_conv3x3_int8 idx=%zu ref=%d got=%d\n", i, ref[i], got[i]);
                return 5;
            }
        }
    }

    printf("[ml] depthwise_conv3x3_int8 5x5x4 passed\n");
    return 0;
}

int main(void) {
    int rc = 0;

    rc = test_vector_ops();
    if (rc != 0) {
        printf("FAIL: vector tests rc=%d\n", rc);
        return rc;
    }

    rc = test_matrix_ref();
    if (rc != 0) {
        printf("FAIL: matrix tests rc=%d\n", rc);
        return rc;
    }

    rc = test_conv_demo_ref();
    if (rc != 0) {
        printf("FAIL: conv demo tests rc=%d\n", rc);
        return rc;
    }

    rc = test_relu_int8();
    if (rc != 0) {
        printf("FAIL: relu tests rc=%d\n", rc);
        return rc;
    }

    rc = test_conv3x3_int8();
    if (rc != 0) {
        printf("FAIL: conv3x3 tests rc=%d\n", rc);
        return rc;
    }

    rc = test_depthwise_conv3x3_int8();
    if (rc != 0) {
        printf("FAIL: depthwise tests rc=%d\n", rc);
        return rc;
    }

    printf("PASS: software-side custom extension tests completed\n");
    return 0;
}
