/* Append to the end of target/riscv/helper.h in QEMU 6.2.0. */

/* Custom packed-vector and matrix extension helpers */
DEF_HELPER_FLAGS_2(custom_vadd8, TCG_CALL_NO_RWG_SE, tl, tl, tl)
DEF_HELPER_FLAGS_2(custom_vabsdiff8, TCG_CALL_NO_RWG_SE, tl, tl, tl)
DEF_HELPER_FLAGS_2(custom_vcmpgt8, TCG_CALL_NO_RWG_SE, tl, tl, tl)
DEF_HELPER_FLAGS_2(custom_vdot3r, TCG_CALL_NO_RWG_SE, tl, tl, tl)
DEF_HELPER_FLAGS_2(custom_vdot3f, TCG_CALL_NO_RWG_SE, tl, tl, tl)

DEF_HELPER_2(custom_mzero, void, env, i32)
DEF_HELPER_4(custom_mld_w, void, env, i32, tl, tl)
DEF_HELPER_4(custom_mst_w, void, env, i32, tl, tl)
DEF_HELPER_4(custom_mmasa_w, void, env, i32, i32, i32)
DEF_HELPER_4(custom_mmada_h, void, env, i32, i32, i32)
DEF_HELPER_4(custom_mmaqa_b, void, env, i32, i32, i32)
