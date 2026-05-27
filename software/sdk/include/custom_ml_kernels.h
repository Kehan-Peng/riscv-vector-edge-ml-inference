#ifndef CUSTOM_ML_KERNELS_H
#define CUSTOM_ML_KERNELS_H

#include <stddef.h>
#include <stdint.h>

#include "custom_riscv_ext.h"
#include "custom_riscv_ext_ref.h"

static inline uint32_t pack3(int8_t a, int8_t b, int8_t c) {
    return ((uint32_t)(uint8_t)a) |
           ((uint32_t)(uint8_t)b << 8) |
           ((uint32_t)(uint8_t)c << 16);
}

static inline uint32_t customml_pack4_i8(int8_t a, int8_t b, int8_t c, int8_t d) {
    return ((uint32_t)(uint8_t)a) |
           ((uint32_t)(uint8_t)b << 8) |
           ((uint32_t)(uint8_t)c << 16) |
           ((uint32_t)(uint8_t)d << 24);
}

static inline int32_t customml_vdot3r(uint32_t a, uint32_t b) {
#if defined(__riscv)
    return (int32_t)customext_vdot3r(a, b);
#else
    return (int32_t)customext_ref_vdot3r(a, b);
#endif
}

static inline uint32_t customml_vcmpgt8(uint32_t a, uint32_t b) {
#if defined(__riscv)
    return customext_vcmpgt8(a, b);
#else
    return customext_ref_vcmpgt8(a, b);
#endif
}

static inline int32_t relu_int8_scalar(int32_t packed) {
    uint32_t in = (uint32_t)packed;
    uint32_t out = 0;
    uint32_t lane;

    for (lane = 0; lane < 4; ++lane) {
        int32_t value = (int8_t)((in >> (lane * 8)) & 0xFFu);
        uint32_t clamped = (value > 0) ? (uint32_t)(uint8_t)value : 0u;
        out |= clamped << (lane * 8);
    }

    return (int32_t)out;
}

static inline int32_t relu_int8(int32_t packed) {
    uint32_t in = (uint32_t)packed;
    uint32_t mask = customml_vcmpgt8(in, 0u);
    return (int32_t)(in & mask);
}

static inline size_t customml_input_index(int h, int w, int c, int W, int C) {
    return ((size_t)h * (size_t)W + (size_t)w) * (size_t)C + (size_t)c;
}

static inline size_t customml_output_index(int h, int w, int c, int W, int C) {
    return ((size_t)h * (size_t)W + (size_t)w) * (size_t)C + (size_t)c;
}

static inline size_t customml_kernel_index(int co, int ci, int kh, int kw, int C_in) {
    return ((((size_t)co * (size_t)C_in + (size_t)ci) * 3u + (size_t)kh) * 3u) + (size_t)kw;
}

static inline size_t customml_depthwise_kernel_index(int c, int kh, int kw) {
    return (((size_t)c * 3u + (size_t)kh) * 3u) + (size_t)kw;
}

static inline void conv3x3_int8_scalar(
    const int8_t *input,
    const int8_t *kernel,
    int32_t *output,
    int H,
    int W,
    int C_in,
    int C_out
) {
    int oh;
    int ow;
    int co;
    int out_h = H - 2;
    int out_w = W - 2;

    if (H < 3 || W < 3 || C_in <= 0 || C_out <= 0) {
        return;
    }

    for (oh = 0; oh < out_h; ++oh) {
        for (ow = 0; ow < out_w; ++ow) {
            for (co = 0; co < C_out; ++co) {
                int ci;
                int32_t acc = 0;
                for (ci = 0; ci < C_in; ++ci) {
                    int kh;
                    for (kh = 0; kh < 3; ++kh) {
                        acc += (int32_t)input[customml_input_index(oh + kh, ow + 0, ci, W, C_in)] *
                               (int32_t)kernel[customml_kernel_index(co, ci, kh, 0, C_in)];
                        acc += (int32_t)input[customml_input_index(oh + kh, ow + 1, ci, W, C_in)] *
                               (int32_t)kernel[customml_kernel_index(co, ci, kh, 1, C_in)];
                        acc += (int32_t)input[customml_input_index(oh + kh, ow + 2, ci, W, C_in)] *
                               (int32_t)kernel[customml_kernel_index(co, ci, kh, 2, C_in)];
                    }
                }
                output[customml_output_index(oh, ow, co, out_w, C_out)] = acc;
            }
        }
    }
}

static inline void conv3x3_int8(
    const int8_t *input,
    const int8_t *kernel,
    int32_t *output,
    int H,
    int W,
    int C_in,
    int C_out
) {
    int oh;
    int co;
    int ci;
    int out_h = H - 2;
    int out_w = W - 2;

    if (H < 3 || W < 3 || C_in <= 0 || C_out <= 0) {
        return;
    }

    for (oh = 0; oh < out_h; ++oh) {
        for (co = 0; co < C_out; ++co) {
            int ci;
            int ow;
            for (ow = 0; ow < out_w; ++ow) {
                output[customml_output_index(oh, ow, co, out_w, C_out)] = 0;
            }

            for (ci = 0; ci < C_in; ++ci) {
                uint32_t k_pack0 = pack3(
                    kernel[customml_kernel_index(co, ci, 0, 2, C_in)],
                    kernel[customml_kernel_index(co, ci, 0, 1, C_in)],
                    kernel[customml_kernel_index(co, ci, 0, 0, C_in)]
                );
                uint32_t k_pack1 = pack3(
                    kernel[customml_kernel_index(co, ci, 1, 2, C_in)],
                    kernel[customml_kernel_index(co, ci, 1, 1, C_in)],
                    kernel[customml_kernel_index(co, ci, 1, 0, C_in)]
                );
                uint32_t k_pack2 = pack3(
                    kernel[customml_kernel_index(co, ci, 2, 2, C_in)],
                    kernel[customml_kernel_index(co, ci, 2, 1, C_in)],
                    kernel[customml_kernel_index(co, ci, 2, 0, C_in)]
                );
                uint32_t in_pack0 = pack3(
                    input[customml_input_index(oh + 0, 0, ci, W, C_in)],
                    input[customml_input_index(oh + 0, 1, ci, W, C_in)],
                    input[customml_input_index(oh + 0, 2, ci, W, C_in)]
                );
                uint32_t in_pack1 = pack3(
                    input[customml_input_index(oh + 1, 0, ci, W, C_in)],
                    input[customml_input_index(oh + 1, 1, ci, W, C_in)],
                    input[customml_input_index(oh + 1, 2, ci, W, C_in)]
                );
                uint32_t in_pack2 = pack3(
                    input[customml_input_index(oh + 2, 0, ci, W, C_in)],
                    input[customml_input_index(oh + 2, 1, ci, W, C_in)],
                    input[customml_input_index(oh + 2, 2, ci, W, C_in)]
                );

                for (ow = 0; ow < out_w; ++ow) {
                    int32_t acc =
                        customml_vdot3r(in_pack0, k_pack0) +
                        customml_vdot3r(in_pack1, k_pack1) +
                        customml_vdot3r(in_pack2, k_pack2);
                    output[customml_output_index(oh, ow, co, out_w, C_out)] += acc;

                    if (ow + 1 < out_w) {
                        in_pack0 = (in_pack0 >> 8) |
                                   ((uint32_t)(uint8_t)input[customml_input_index(oh + 0, ow + 3, ci, W, C_in)] << 16);
                        in_pack1 = (in_pack1 >> 8) |
                                   ((uint32_t)(uint8_t)input[customml_input_index(oh + 1, ow + 3, ci, W, C_in)] << 16);
                        in_pack2 = (in_pack2 >> 8) |
                                   ((uint32_t)(uint8_t)input[customml_input_index(oh + 2, ow + 3, ci, W, C_in)] << 16);
                    }
                }
            }
        }
    }
}

static inline void depthwise_conv3x3_int8_scalar(
    const int8_t *input,
    const int8_t *kernel,
    int32_t *output,
    int H,
    int W,
    int C
) {
    int oh;
    int c;
    int ow;
    int out_h = H - 2;
    int out_w = W - 2;

    if (H < 3 || W < 3 || C <= 0) {
        return;
    }

    for (oh = 0; oh < out_h; ++oh) {
        for (ow = 0; ow < out_w; ++ow) {
            for (c = 0; c < C; ++c) {
                int kh;
                int32_t acc = 0;
                for (kh = 0; kh < 3; ++kh) {
                    acc += (int32_t)input[customml_input_index(oh + kh, ow + 0, c, W, C)] *
                           (int32_t)kernel[customml_depthwise_kernel_index(c, kh, 0)];
                    acc += (int32_t)input[customml_input_index(oh + kh, ow + 1, c, W, C)] *
                           (int32_t)kernel[customml_depthwise_kernel_index(c, kh, 1)];
                    acc += (int32_t)input[customml_input_index(oh + kh, ow + 2, c, W, C)] *
                           (int32_t)kernel[customml_depthwise_kernel_index(c, kh, 2)];
                }
                output[customml_output_index(oh, ow, c, out_w, C)] = acc;
            }
        }
    }
}

static inline void depthwise_conv3x3_int8(
    const int8_t *input,
    const int8_t *kernel,
    int32_t *output,
    int H,
    int W,
    int C
) {
    int oh;
    int ow;
    int c;
    int out_h = H - 2;
    int out_w = W - 2;

    if (H < 3 || W < 3 || C <= 0) {
        return;
    }

    for (oh = 0; oh < out_h; ++oh) {
        for (c = 0; c < C; ++c) {
            uint32_t k_pack0 = pack3(
                kernel[customml_depthwise_kernel_index(c, 0, 2)],
                kernel[customml_depthwise_kernel_index(c, 0, 1)],
                kernel[customml_depthwise_kernel_index(c, 0, 0)]
            );
            uint32_t k_pack1 = pack3(
                kernel[customml_depthwise_kernel_index(c, 1, 2)],
                kernel[customml_depthwise_kernel_index(c, 1, 1)],
                kernel[customml_depthwise_kernel_index(c, 1, 0)]
            );
            uint32_t k_pack2 = pack3(
                kernel[customml_depthwise_kernel_index(c, 2, 2)],
                kernel[customml_depthwise_kernel_index(c, 2, 1)],
                kernel[customml_depthwise_kernel_index(c, 2, 0)]
            );
            uint32_t in_pack0 = pack3(
                input[customml_input_index(oh + 0, 0, c, W, C)],
                input[customml_input_index(oh + 0, 1, c, W, C)],
                input[customml_input_index(oh + 0, 2, c, W, C)]
            );
            uint32_t in_pack1 = pack3(
                input[customml_input_index(oh + 1, 0, c, W, C)],
                input[customml_input_index(oh + 1, 1, c, W, C)],
                input[customml_input_index(oh + 1, 2, c, W, C)]
            );
            uint32_t in_pack2 = pack3(
                input[customml_input_index(oh + 2, 0, c, W, C)],
                input[customml_input_index(oh + 2, 1, c, W, C)],
                input[customml_input_index(oh + 2, 2, c, W, C)]
            );
            int ow;

            for (ow = 0; ow < out_w; ++ow) {
                int32_t acc =
                    customml_vdot3r(in_pack0, k_pack0) +
                    customml_vdot3r(in_pack1, k_pack1) +
                    customml_vdot3r(in_pack2, k_pack2);
                output[customml_output_index(oh, ow, c, out_w, C)] = acc;

                if (ow + 1 < out_w) {
                    in_pack0 = (in_pack0 >> 8) |
                               ((uint32_t)(uint8_t)input[customml_input_index(oh + 0, ow + 3, c, W, C)] << 16);
                    in_pack1 = (in_pack1 >> 8) |
                               ((uint32_t)(uint8_t)input[customml_input_index(oh + 1, ow + 3, c, W, C)] << 16);
                    in_pack2 = (in_pack2 >> 8) |
                               ((uint32_t)(uint8_t)input[customml_input_index(oh + 2, ow + 3, c, W, C)] << 16);
                }
            }
        }
    }
}

#endif
