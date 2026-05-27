/* QEMU 6.2.0 custom helper block appended to target/riscv/op_helper.c. */

static inline uint32_t customext_pack_add8(uint32_t lhs, uint32_t rhs)
{
    uint32_t out = 0;
    int lane;
    for (lane = 0; lane < 4; ++lane) {
        uint32_t lv = (lhs >> (lane * 8)) & 0xffu;
        uint32_t rv = (rhs >> (lane * 8)) & 0xffu;
        out |= ((lv + rv) & 0xffu) << (lane * 8);
    }
    return out;
}

static inline uint32_t customext_pack_absdiff8(uint32_t lhs, uint32_t rhs)
{
    uint32_t out = 0;
    int lane;
    for (lane = 0; lane < 4; ++lane) {
        int32_t lv = (int8_t)((lhs >> (lane * 8)) & 0xffu);
        int32_t rv = (int8_t)((rhs >> (lane * 8)) & 0xffu);
        uint32_t diff = (uint32_t)abs(lv - rv) & 0xffu;
        out |= diff << (lane * 8);
    }
    return out;
}

static inline uint32_t customext_pack_cmpgt8(uint32_t lhs, uint32_t rhs)
{
    uint32_t out = 0;
    int lane;
    for (lane = 0; lane < 4; ++lane) {
        int32_t lv = (int8_t)((lhs >> (lane * 8)) & 0xffu);
        int32_t rv = (int8_t)((rhs >> (lane * 8)) & 0xffu);
        out |= ((lv > rv) ? 0xffu : 0x00u) << (lane * 8);
    }
    return out;
}

static inline target_ulong customext_dot3f(target_ulong lhs, target_ulong rhs)
{
    int32_t a0 = (int8_t)(lhs & 0xffu);
    int32_t a1 = (int8_t)((lhs >> 8) & 0xffu);
    int32_t a2 = (int8_t)((lhs >> 16) & 0xffu);
    int32_t b0 = (int8_t)(rhs & 0xffu);
    int32_t b1 = (int8_t)((rhs >> 8) & 0xffu);
    int32_t b2 = (int8_t)((rhs >> 16) & 0xffu);
    return (target_ulong)(uint32_t)(a0 * b0 + a1 * b1 + a2 * b2);
}

static inline target_ulong customext_dot3r(target_ulong lhs, target_ulong rhs)
{
    int32_t a0 = (int8_t)(lhs & 0xffu);
    int32_t a1 = (int8_t)((lhs >> 8) & 0xffu);
    int32_t a2 = (int8_t)((lhs >> 16) & 0xffu);
    int32_t b0 = (int8_t)(rhs & 0xffu);
    int32_t b1 = (int8_t)((rhs >> 8) & 0xffu);
    int32_t b2 = (int8_t)((rhs >> 16) & 0xffu);
    return (target_ulong)(uint32_t)(a0 * b2 + a1 * b1 + a2 * b0);
}

static inline int32_t customext_dot_i16(uint32_t lhs, uint32_t rhs)
{
    int32_t a0 = (int16_t)(lhs & 0xffffu);
    int32_t a1 = (int16_t)((lhs >> 16) & 0xffffu);
    int32_t b0 = (int16_t)(rhs & 0xffffu);
    int32_t b1 = (int16_t)((rhs >> 16) & 0xffffu);
    return a0 * b0 + a1 * b1;
}

static inline int32_t customext_dot_i8(uint32_t lhs, uint32_t rhs)
{
    int32_t a0 = (int8_t)(lhs & 0xffu);
    int32_t a1 = (int8_t)((lhs >> 8) & 0xffu);
    int32_t a2 = (int8_t)((lhs >> 16) & 0xffu);
    int32_t a3 = (int8_t)((lhs >> 24) & 0xffu);
    int32_t b0 = (int8_t)(rhs & 0xffu);
    int32_t b1 = (int8_t)((rhs >> 8) & 0xffu);
    int32_t b2 = (int8_t)((rhs >> 16) & 0xffu);
    int32_t b3 = (int8_t)((rhs >> 24) & 0xffu);
    return a0 * b0 + a1 * b1 + a2 * b2 + a3 * b3;
}

target_ulong helper_custom_vadd8(target_ulong lhs, target_ulong rhs)
{
    return (target_ulong)customext_pack_add8((uint32_t)lhs, (uint32_t)rhs);
}

target_ulong helper_custom_vabsdiff8(target_ulong lhs, target_ulong rhs)
{
    return (target_ulong)customext_pack_absdiff8((uint32_t)lhs, (uint32_t)rhs);
}

target_ulong helper_custom_vcmpgt8(target_ulong lhs, target_ulong rhs)
{
    return (target_ulong)customext_pack_cmpgt8((uint32_t)lhs, (uint32_t)rhs);
}

target_ulong helper_custom_vdot3r(target_ulong lhs, target_ulong rhs)
{
    return customext_dot3r(lhs, rhs);
}

target_ulong helper_custom_vdot3f(target_ulong lhs, target_ulong rhs)
{
    return customext_dot3f(lhs, rhs);
}

void helper_custom_mzero(CPURISCVState *env, uint32_t md)
{
    if (md >= 8) {
        return;
    }
    memset(env->mreg[md], 0, sizeof(env->mreg[md]));
}

void helper_custom_mld_w(CPURISCVState *env, uint32_t md,
                         target_ulong addr, target_ulong stride)
{
    int row;
    int col;
    if (md >= 8) {
        return;
    }
    for (row = 0; row < 4; ++row) {
        target_ulong row_addr = addr + row * stride;
        for (col = 0; col < 4; ++col) {
            env->mreg[md][row * 4 + col] = cpu_ldl_data(env, row_addr + col * 4);
        }
    }
}

void helper_custom_mst_w(CPURISCVState *env, uint32_t md,
                         target_ulong addr, target_ulong stride)
{
    int row;
    int col;
    if (md >= 8) {
        return;
    }
    for (row = 0; row < 4; ++row) {
        target_ulong row_addr = addr + row * stride;
        for (col = 0; col < 4; ++col) {
            cpu_stl_data(env, row_addr + col * 4, env->mreg[md][row * 4 + col]);
        }
    }
}

static void customext_matrix_mac(CPURISCVState *env, uint32_t md,
                                 uint32_t ms1, uint32_t ms2, int mode)
{
    uint32_t result[16];
    int row;
    int col;
    int k;

    if (md >= 8 || ms1 >= 8 || ms2 >= 8) {
        return;
    }

    memcpy(result, env->mreg[md], sizeof(result));
    for (row = 0; row < 4; ++row) {
        for (col = 0; col < 4; ++col) {
            int64_t acc = (int32_t)result[row * 4 + col];
            for (k = 0; k < 4; ++k) {
                uint32_t lhs = env->mreg[ms1][row * 4 + k];
                uint32_t rhs = env->mreg[ms2][col * 4 + k];
                switch (mode) {
                case 2:
                    acc += (int32_t)lhs * (int32_t)rhs;
                    break;
                case 1:
                    acc += customext_dot_i16(lhs, rhs);
                    break;
                default:
                    acc += customext_dot_i8(lhs, rhs);
                    break;
                }
            }
            result[row * 4 + col] = (uint32_t)acc;
        }
    }
    memcpy(env->mreg[md], result, sizeof(result));
}

void helper_custom_mmasa_w(CPURISCVState *env, uint32_t md, uint32_t ms1, uint32_t ms2)
{
    customext_matrix_mac(env, md, ms1, ms2, 2);
}

void helper_custom_mmada_h(CPURISCVState *env, uint32_t md, uint32_t ms1, uint32_t ms2)
{
    customext_matrix_mac(env, md, ms1, ms2, 1);
}

void helper_custom_mmaqa_b(CPURISCVState *env, uint32_t md, uint32_t ms1, uint32_t ms2)
{
    customext_matrix_mac(env, md, ms1, ms2, 0);
}
