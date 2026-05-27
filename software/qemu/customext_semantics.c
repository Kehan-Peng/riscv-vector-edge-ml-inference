#include <stdint.h>
#include <stdlib.h>

uint32_t customext_qemu_vadd8(uint32_t a, uint32_t b) {
    uint32_t out = 0;
    uint32_t lane;
    for (lane = 0; lane < 4; ++lane) {
        uint32_t av = (a >> (lane * 8)) & 0xFFu;
        uint32_t bv = (b >> (lane * 8)) & 0xFFu;
        out |= ((av + bv) & 0xFFu) << (lane * 8);
    }
    return out;
}

uint32_t customext_qemu_vabsdiff8(uint32_t a, uint32_t b) {
    uint32_t out = 0;
    uint32_t lane;
    for (lane = 0; lane < 4; ++lane) {
        int32_t av = (int8_t)((a >> (lane * 8)) & 0xFFu);
        int32_t bv = (int8_t)((b >> (lane * 8)) & 0xFFu);
        out |= ((uint32_t)abs(av - bv) & 0xFFu) << (lane * 8);
    }
    return out;
}

uint32_t customext_qemu_vcmpgt8(uint32_t a, uint32_t b) {
    uint32_t out = 0;
    uint32_t lane;
    for (lane = 0; lane < 4; ++lane) {
        int32_t av = (int8_t)((a >> (lane * 8)) & 0xFFu);
        int32_t bv = (int8_t)((b >> (lane * 8)) & 0xFFu);
        out |= ((av > bv) ? 0xFFu : 0x00u) << (lane * 8);
    }
    return out;
}

uint32_t customext_qemu_vdot3r(uint32_t a, uint32_t b) {
    int32_t a0 = (int8_t)(a & 0xFFu);
    int32_t a1 = (int8_t)((a >> 8) & 0xFFu);
    int32_t a2 = (int8_t)((a >> 16) & 0xFFu);
    int32_t b0 = (int8_t)(b & 0xFFu);
    int32_t b1 = (int8_t)((b >> 8) & 0xFFu);
    int32_t b2 = (int8_t)((b >> 16) & 0xFFu);
    return (uint32_t)(a0 * b2 + a1 * b1 + a2 * b0);
}

uint32_t customext_qemu_vdot3f(uint32_t a, uint32_t b) {
    int32_t a0 = (int8_t)(a & 0xFFu);
    int32_t a1 = (int8_t)((a >> 8) & 0xFFu);
    int32_t a2 = (int8_t)((a >> 16) & 0xFFu);
    int32_t b0 = (int8_t)(b & 0xFFu);
    int32_t b1 = (int8_t)((b >> 8) & 0xFFu);
    int32_t b2 = (int8_t)((b >> 16) & 0xFFu);
    return (uint32_t)(a0 * b0 + a1 * b1 + a2 * b2);
}

/*
 * Example QEMU translation helper usage:
 *
 * static bool trans_vadd8(DisasContext *ctx, arg_vadd8 *a)
 * {
 *     ...
 *     return true;
 * }
 *
 * The exact TCG glue depends on the local QEMU version. Keep the arithmetic
 * semantics centralized in these helper functions and use the same logic as
 * the pure software golden model.
 */
