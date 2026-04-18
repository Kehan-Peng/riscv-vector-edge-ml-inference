#include <stdint.h>
#include <stdio.h>
#include <string.h>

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

    printf("PASS: software-side custom extension tests completed\n");
    return 0;
}
