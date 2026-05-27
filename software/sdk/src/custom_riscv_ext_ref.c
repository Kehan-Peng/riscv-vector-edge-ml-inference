#include "custom_riscv_ext_ref.h"

#include <stdlib.h>

uint32_t customext_ref_vadd8(uint32_t a, uint32_t b) {
    uint32_t out = 0;
    uint32_t lane;
    for (lane = 0; lane < 4; ++lane) {
        uint32_t av = (a >> (lane * 8)) & 0xFFu;
        uint32_t bv = (b >> (lane * 8)) & 0xFFu;
        uint32_t cv = (av + bv) & 0xFFu;
        out |= cv << (lane * 8);
    }
    return out;
}

uint32_t customext_ref_vabsdiff8(uint32_t a, uint32_t b) {
    uint32_t out = 0;
    uint32_t lane;
    for (lane = 0; lane < 4; ++lane) {
        int32_t av = (int8_t)((a >> (lane * 8)) & 0xFFu);
        int32_t bv = (int8_t)((b >> (lane * 8)) & 0xFFu);
        uint32_t cv = (uint32_t)abs(av - bv) & 0xFFu;
        out |= cv << (lane * 8);
    }
    return out;
}

uint32_t customext_ref_vcmpgt8(uint32_t a, uint32_t b) {
    uint32_t out = 0;
    uint32_t lane;
    for (lane = 0; lane < 4; ++lane) {
        int32_t av = (int8_t)((a >> (lane * 8)) & 0xFFu);
        int32_t bv = (int8_t)((b >> (lane * 8)) & 0xFFu);
        uint32_t cv = (av > bv) ? 0xFFu : 0x00u;
        out |= cv << (lane * 8);
    }
    return out;
}

uint32_t customext_ref_vdot3r(uint32_t a, uint32_t b) {
    int32_t a0 = (int8_t)(a & 0xFFu);
    int32_t a1 = (int8_t)((a >> 8) & 0xFFu);
    int32_t a2 = (int8_t)((a >> 16) & 0xFFu);
    int32_t b0 = (int8_t)(b & 0xFFu);
    int32_t b1 = (int8_t)((b >> 8) & 0xFFu);
    int32_t b2 = (int8_t)((b >> 16) & 0xFFu);
    return (uint32_t)(a0 * b2 + a1 * b1 + a2 * b0);
}

uint32_t customext_ref_vdot3f(uint32_t a, uint32_t b) {
    int32_t a0 = (int8_t)(a & 0xFFu);
    int32_t a1 = (int8_t)((a >> 8) & 0xFFu);
    int32_t a2 = (int8_t)((a >> 16) & 0xFFu);
    int32_t b0 = (int8_t)(b & 0xFFu);
    int32_t b1 = (int8_t)((b >> 8) & 0xFFu);
    int32_t b2 = (int8_t)((b >> 16) & 0xFFu);
    return (uint32_t)(a0 * b0 + a1 * b1 + a2 * b2);
}

void customext_ref_matrix_zero_i32(int32_t c[4][4]) {
    int32_t i;
    int32_t j;
    for (i = 0; i < 4; ++i) {
        for (j = 0; j < 4; ++j) {
            c[i][j] = 0;
        }
    }
}

void customext_ref_matrix_mac_w_t(int32_t c[4][4], const int32_t a[4][4], const int32_t b_t[4][4]) {
    int32_t i;
    int32_t j;
    int32_t k;
    for (i = 0; i < 4; ++i) {
        for (j = 0; j < 4; ++j) {
            for (k = 0; k < 4; ++k) {
                c[i][j] += a[i][k] * b_t[j][k];
            }
        }
    }
}

void customext_ref_matrix_mac_w_std(int32_t c[4][4], const int32_t a[4][4], const int32_t b[4][4]) {
    int32_t i;
    int32_t j;
    int32_t k;
    for (i = 0; i < 4; ++i) {
        for (j = 0; j < 4; ++j) {
            for (k = 0; k < 4; ++k) {
                c[i][j] += a[i][k] * b[k][j];
            }
        }
    }
}

void customext_ref_conv1d3_valid_i8(
    const int8_t *signal,
    uint32_t signal_len,
    const int8_t kernel[3],
    int32_t *out
) {
    uint32_t i;
    for (i = 0; i + 2 < signal_len; ++i) {
        out[i] =
            (int32_t)signal[i + 0] * kernel[2] +
            (int32_t)signal[i + 1] * kernel[1] +
            (int32_t)signal[i + 2] * kernel[0];
    }
}
