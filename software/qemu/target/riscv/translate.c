/* QEMU 6.2.0 patch hunk for target/riscv/translate.c. */

#include "insn_trans/trans_rvb.c.inc"
#include "insn_trans/trans_privileged.c.inc"
#include "decode-customext.c.inc"
#include "insn_trans/trans_custom.c.inc"

/* Include the auto-generated decoder for 16 bit insn */
#include "decode-insn16.c.inc"

static void decode_opc(CPURISCVState *env, DisasContext *ctx, uint16_t opcode)
{
    /* ... compressed path unchanged ... */
    if (!decode_insn32(ctx, opcode32) &&
        !decode_customext(ctx, opcode32)) {
        gen_exception_illegal(ctx);
    }
}
