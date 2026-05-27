/*
 * Translation routines for project-local custom vector and matrix extensions.
 */

static bool trans_vadd8(DisasContext *ctx, arg_vadd8 *a)
{
    TCGv dest = dest_gpr(ctx, a->rd);
    TCGv src1 = get_gpr(ctx, a->rs1, EXT_NONE);
    TCGv src2 = get_gpr(ctx, a->rs2, EXT_NONE);

    gen_helper_custom_vadd8(dest, src1, src2);
    gen_set_gpr(ctx, a->rd, dest);
    return true;
}

static bool trans_vabsdiff8(DisasContext *ctx, arg_vabsdiff8 *a)
{
    TCGv dest = dest_gpr(ctx, a->rd);
    TCGv src1 = get_gpr(ctx, a->rs1, EXT_NONE);
    TCGv src2 = get_gpr(ctx, a->rs2, EXT_NONE);

    gen_helper_custom_vabsdiff8(dest, src1, src2);
    gen_set_gpr(ctx, a->rd, dest);
    return true;
}

static bool trans_vcmpgt8(DisasContext *ctx, arg_vcmpgt8 *a)
{
    TCGv dest = dest_gpr(ctx, a->rd);
    TCGv src1 = get_gpr(ctx, a->rs1, EXT_NONE);
    TCGv src2 = get_gpr(ctx, a->rs2, EXT_NONE);

    gen_helper_custom_vcmpgt8(dest, src1, src2);
    gen_set_gpr(ctx, a->rd, dest);
    return true;
}

static bool trans_vdot3r(DisasContext *ctx, arg_vdot3r *a)
{
    TCGv dest = dest_gpr(ctx, a->rd);
    TCGv src1 = get_gpr(ctx, a->rs1, EXT_NONE);
    TCGv src2 = get_gpr(ctx, a->rs2, EXT_NONE);

    gen_helper_custom_vdot3r(dest, src1, src2);
    gen_set_gpr(ctx, a->rd, dest);
    return true;
}

static bool trans_vdot3f(DisasContext *ctx, arg_vdot3f *a)
{
    TCGv dest = dest_gpr(ctx, a->rd);
    TCGv src1 = get_gpr(ctx, a->rs1, EXT_NONE);
    TCGv src2 = get_gpr(ctx, a->rs2, EXT_NONE);

    gen_helper_custom_vdot3f(dest, src1, src2);
    gen_set_gpr(ctx, a->rd, dest);
    return true;
}

static bool trans_mzero(DisasContext *ctx, arg_mzero *a)
{
    gen_helper_custom_mzero(tcg_env, tcg_constant_i32(a->mreg));
    return true;
}

static bool trans_mld_w(DisasContext *ctx, arg_mld_w *a)
{
    TCGv base = get_gpr(ctx, a->rs1, EXT_NONE);
    TCGv stride = get_gpr(ctx, a->rs2, EXT_NONE);

    gen_helper_custom_mld_w(tcg_env, tcg_constant_i32(a->mreg), base, stride);
    return true;
}

static bool trans_mst_w(DisasContext *ctx, arg_mst_w *a)
{
    TCGv base = get_gpr(ctx, a->rs1, EXT_NONE);
    TCGv stride = get_gpr(ctx, a->rs2, EXT_NONE);

    gen_helper_custom_mst_w(tcg_env, tcg_constant_i32(a->mreg), base, stride);
    return true;
}

static bool trans_mmasa_w(DisasContext *ctx, arg_mmasa_w *a)
{
    gen_helper_custom_mmasa_w(tcg_env,
                              tcg_constant_i32(a->md),
                              tcg_constant_i32(a->ms1),
                              tcg_constant_i32(a->ms2));
    return true;
}

static bool trans_mmada_h(DisasContext *ctx, arg_mmada_h *a)
{
    gen_helper_custom_mmada_h(tcg_env,
                              tcg_constant_i32(a->md),
                              tcg_constant_i32(a->ms1),
                              tcg_constant_i32(a->ms2));
    return true;
}

static bool trans_mmaqa_b(DisasContext *ctx, arg_mmaqa_b *a)
{
    gen_helper_custom_mmaqa_b(tcg_env,
                              tcg_constant_i32(a->md),
                              tcg_constant_i32(a->ms1),
                              tcg_constant_i32(a->ms2));
    return true;
}
