/* QEMU 6.2.0 patch hunk for target/riscv/cpu.h.
 * Keep the existing vector register file and insert the custom matrix state
 * immediately before vxrm/vxsat.
 */
struct CPURISCVState {
    target_ulong gpr[32];
    uint64_t fpr[32]; /* assume both F and D extensions */
    uint64_t vreg[32 * RV_VLEN_MAX / 64];

    /* custom matrix register file: m0..m7, 4x4 x 32-bit per register */
    uint32_t mreg[8][16];
    target_ulong vxrm;
    target_ulong vxsat;
    target_ulong vl;
    target_ulong vstart;
    target_ulong vtype;
