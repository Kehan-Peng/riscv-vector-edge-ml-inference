#include <stdint.h>
#include <stdio.h>

#include "custom_riscv_ext.h"
#include "custom_riscv_ext_ref.h"

static uint32_t pack3_i8(int8_t a0, int8_t a1, int8_t a2) {
    return ((uint32_t)(uint8_t)a0) |
           ((uint32_t)(uint8_t)a1 << 8) |
           ((uint32_t)(uint8_t)a2 << 16);
}

static void run_conv_stage(const int8_t *signal, uint32_t signal_len, const int8_t kernel[3], int32_t *conv_out) {
    uint32_t i;
    uint32_t kpack = pack3_i8(kernel[0], kernel[1], kernel[2]);
    for (i = 0; i + 2 < signal_len; ++i) {
        uint32_t spack = pack3_i8(signal[i + 0], signal[i + 1], signal[i + 2]);
#if defined(__riscv)
        conv_out[i] = (int32_t)customext_vdot3r(spack, kpack);
#else
        conv_out[i] = (int32_t)customext_ref_vdot3r(spack, kpack);
#endif
    }
}

static void run_fc_stage(const int32_t conv_out[4], const int32_t weight[4], int32_t *score) {
    int i;
    *score = 0;
    for (i = 0; i < 4; ++i) {
        *score += conv_out[i] * weight[i];
    }
}

int main(void) {
    int8_t signal[6] = {3, 1, -2, 4, 2, -1};
    int8_t kernel[3] = {1, 0, -1};
    int32_t conv_out[4] = {0, 0, 0, 0};
    int32_t fc_weight[4] = {1, 2, -1, 1};
    int32_t score = 0;
    int classification = 0;

    run_conv_stage(signal, 6, kernel, conv_out);
    run_fc_stage(conv_out, fc_weight, &score);

    classification = (score > 0) ? 1 : 0;

    printf("Tiny edge-ML demo\n");
    printf("conv = {%d, %d, %d, %d}\n", conv_out[0], conv_out[1], conv_out[2], conv_out[3]);
    printf("score = %d\n", score);
    printf("class = %d\n", classification);

    return 0;
}
