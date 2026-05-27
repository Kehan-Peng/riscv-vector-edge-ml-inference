#include <stddef.h>
#include <stdint.h>
#include <riscv_vector.h>

void rvv_vadd8(const int8_t *a, const int8_t *b, int8_t *out, size_t n)
{
    size_t i = 0;
    while (i < n) {
        size_t vl = __riscv_vsetvl_e8m1(n - i);
        vint8m1_t va = __riscv_vle8_v_i8m1(a + i, vl);
        vint8m1_t vb = __riscv_vle8_v_i8m1(b + i, vl);
        vint8m1_t vc = __riscv_vadd_vv_i8m1(va, vb, vl);
        __riscv_vse8_v_i8m1(out + i, vc, vl);
        i += vl;
    }
}

void rvv_vabsdiff8(const int8_t *a, const int8_t *b, uint8_t *out, size_t n)
{
    size_t i = 0;
    while (i < n) {
        size_t vl = __riscv_vsetvl_e8m1(n - i);
        vint8m1_t va = __riscv_vle8_v_i8m1(a + i, vl);
        vint8m1_t vb = __riscv_vle8_v_i8m1(b + i, vl);
        vint8m1_t diff0 = __riscv_vsub_vv_i8m1(va, vb, vl);
        vint8m1_t diff1 = __riscv_vsub_vv_i8m1(vb, va, vl);
        vbool8_t gt = __riscv_vmsgt_vv_i8m1_b8(va, vb, vl);
        vint8m1_t absd = __riscv_vmerge_vvm_i8m1(diff1, diff0, gt, vl);
        __riscv_vse8_v_i8m1((int8_t *)(out + i), absd, vl);
        i += vl;
    }
}

void rvv_vcmpgt8(const int8_t *a, const int8_t *b, uint8_t *out, size_t n)
{
    size_t i = 0;
    while (i < n) {
        size_t vl = __riscv_vsetvl_e8m1(n - i);
        vint8m1_t va = __riscv_vle8_v_i8m1(a + i, vl);
        vint8m1_t vb = __riscv_vle8_v_i8m1(b + i, vl);
        vbool8_t gt = __riscv_vmsgt_vv_i8m1_b8(va, vb, vl);
        vint8m1_t mask = __riscv_vmerge_vxm_i8m1(__riscv_vmv_v_x_i8m1(0, vl), -1, gt, vl);
        __riscv_vse8_v_i8m1((int8_t *)(out + i), mask, vl);
        i += vl;
    }
}

int32_t rvv_dot3(const int8_t a[3], const int8_t b[3])
{
    size_t vl = __riscv_vsetvl_e8m1(3);
    vint8m1_t va8 = __riscv_vle8_v_i8m1(a, vl);
    vint8m1_t vb8 = __riscv_vle8_v_i8m1(b, vl);
    vint16m2_t prod = __riscv_vwmul_vv_i16m2(va8, vb8, vl);
    vint32m1_t zero = __riscv_vmv_v_x_i32m1(0, 1);
    vint32m1_t sum = __riscv_vwredsum_vs_i16m2_i32m1(prod, zero, vl);
    return __riscv_vmv_x_s_i32m1_i32(sum);
}
