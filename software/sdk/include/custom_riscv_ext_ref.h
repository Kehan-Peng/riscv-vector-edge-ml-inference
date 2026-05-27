#ifndef CUSTOM_RISCV_EXT_REF_H
#define CUSTOM_RISCV_EXT_REF_H

#include <stdint.h>

uint32_t customext_ref_vadd8(uint32_t a, uint32_t b);
uint32_t customext_ref_vabsdiff8(uint32_t a, uint32_t b);
uint32_t customext_ref_vcmpgt8(uint32_t a, uint32_t b);
uint32_t customext_ref_vdot3r(uint32_t a, uint32_t b);
uint32_t customext_ref_vdot3f(uint32_t a, uint32_t b);

void customext_ref_matrix_zero_i32(int32_t c[4][4]);
void customext_ref_matrix_mac_w_t(int32_t c[4][4], const int32_t a[4][4], const int32_t b_t[4][4]);
void customext_ref_matrix_mac_w_std(int32_t c[4][4], const int32_t a[4][4], const int32_t b[4][4]);

void customext_ref_conv1d3_valid_i8(
    const int8_t *signal,
    uint32_t signal_len,
    const int8_t kernel[3],
    int32_t *out
);

#endif
