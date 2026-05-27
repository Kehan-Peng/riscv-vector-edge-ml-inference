#include <stddef.h>
#include <stdint.h>

typedef union {
    uint32_t w;
    uint8_t b[4];
} pack4_u8;

static inline pack4_u8 load4_u8(const uint8_t *p)
{
    pack4_u8 v;
    v.b[0] = p[0];
    v.b[1] = p[1];
    v.b[2] = p[2];
    v.b[3] = p[3];
    return v;
}

static inline void store4_u8(uint8_t *p, pack4_u8 v)
{
    p[0] = v.b[0];
    p[1] = v.b[1];
    p[2] = v.b[2];
    p[3] = v.b[3];
}

static inline int32_t sx8(uint32_t value, unsigned shift)
{
    return (int32_t)(int8_t)((value >> shift) & 0xffu);
}

uint32_t scalar_opt_vadd8(uint32_t a, uint32_t b)
{
    uint32_t low7_sum = (a & 0x7f7f7f7fu) + (b & 0x7f7f7f7fu);
    uint32_t low7 = low7_sum & 0x7f7f7f7fu;
    uint32_t bit7 = (low7_sum ^ a ^ b) & 0x80808080u;
    return low7 | bit7;
}

uint32_t scalar_opt_vabsdiff8(uint32_t a, uint32_t b)
{
    int32_t d0 = sx8(a, 0) - sx8(b, 0);
    int32_t d1 = sx8(a, 8) - sx8(b, 8);
    int32_t d2 = sx8(a, 16) - sx8(b, 16);
    int32_t d3 = sx8(a, 24) - sx8(b, 24);
    uint32_t m0 = (uint32_t)(d0 >> 31);
    uint32_t m1 = (uint32_t)(d1 >> 31);
    uint32_t m2 = (uint32_t)(d2 >> 31);
    uint32_t m3 = (uint32_t)(d3 >> 31);

    d0 = (int32_t)(((uint32_t)d0 ^ m0) - m0);
    d1 = (int32_t)(((uint32_t)d1 ^ m1) - m1);
    d2 = (int32_t)(((uint32_t)d2 ^ m2) - m2);
    d3 = (int32_t)(((uint32_t)d3 ^ m3) - m3);

    return (((uint32_t)d0 & 0xffu) << 0) |
           (((uint32_t)d1 & 0xffu) << 8) |
           (((uint32_t)d2 & 0xffu) << 16) |
           (((uint32_t)d3 & 0xffu) << 24);
}

uint32_t scalar_opt_vcmpgt8(uint32_t a, uint32_t b)
{
    uint32_t r0 = (uint32_t)-(sx8(a, 0) > sx8(b, 0));
    uint32_t r1 = (uint32_t)-(sx8(a, 8) > sx8(b, 8));
    uint32_t r2 = (uint32_t)-(sx8(a, 16) > sx8(b, 16));
    uint32_t r3 = (uint32_t)-(sx8(a, 24) > sx8(b, 24));

    return (r0 & 0x000000ffu) |
           (r1 & 0x0000ff00u) |
           (r2 & 0x00ff0000u) |
           (r3 & 0xff000000u);
}

uint32_t scalar_opt_dot3(uint32_t a, uint32_t b)
{
    int32_t a0 = sx8(a, 0);
    int32_t a1 = sx8(a, 8);
    int32_t a2 = sx8(a, 16);
    int32_t b0 = sx8(b, 0);
    int32_t b1 = sx8(b, 8);
    int32_t b2 = sx8(b, 16);
    return (uint32_t)(a0 * b0 + a1 * b1 + a2 * b2);
}

void scalar_opt_vadd8_kernel(const uint8_t *a, const uint8_t *b, uint8_t *out, size_t n)
{
    size_t i = 0;

    for (; i + 15 < n; i += 16) {
        pack4_u8 a0 = load4_u8(a + i + 0);
        pack4_u8 b0 = load4_u8(b + i + 0);
        pack4_u8 a1 = load4_u8(a + i + 4);
        pack4_u8 b1 = load4_u8(b + i + 4);
        pack4_u8 a2 = load4_u8(a + i + 8);
        pack4_u8 b2 = load4_u8(b + i + 8);
        pack4_u8 a3 = load4_u8(a + i + 12);
        pack4_u8 b3 = load4_u8(b + i + 12);

        a0.w = scalar_opt_vadd8(a0.w, b0.w);
        a1.w = scalar_opt_vadd8(a1.w, b1.w);
        a2.w = scalar_opt_vadd8(a2.w, b2.w);
        a3.w = scalar_opt_vadd8(a3.w, b3.w);

        store4_u8(out + i + 0, a0);
        store4_u8(out + i + 4, a1);
        store4_u8(out + i + 8, a2);
        store4_u8(out + i + 12, a3);
    }

    for (; i < n; ++i) {
        out[i] = (uint8_t)(a[i] + b[i]);
    }
}

void scalar_opt_vabsdiff8_kernel(const uint8_t *a, const uint8_t *b, uint8_t *out, size_t n)
{
    size_t i = 0;

    for (; i + 15 < n; i += 16) {
        pack4_u8 a0 = load4_u8(a + i + 0);
        pack4_u8 b0 = load4_u8(b + i + 0);
        pack4_u8 a1 = load4_u8(a + i + 4);
        pack4_u8 b1 = load4_u8(b + i + 4);
        pack4_u8 a2 = load4_u8(a + i + 8);
        pack4_u8 b2 = load4_u8(b + i + 8);
        pack4_u8 a3 = load4_u8(a + i + 12);
        pack4_u8 b3 = load4_u8(b + i + 12);

        a0.w = scalar_opt_vabsdiff8(a0.w, b0.w);
        a1.w = scalar_opt_vabsdiff8(a1.w, b1.w);
        a2.w = scalar_opt_vabsdiff8(a2.w, b2.w);
        a3.w = scalar_opt_vabsdiff8(a3.w, b3.w);

        store4_u8(out + i + 0, a0);
        store4_u8(out + i + 4, a1);
        store4_u8(out + i + 8, a2);
        store4_u8(out + i + 12, a3);
    }

    for (; i < n; ++i) {
        int diff = (int8_t)a[i] - (int8_t)b[i];
        out[i] = (uint8_t)(diff < 0 ? -diff : diff);
    }
}

void scalar_opt_vcmpgt8_kernel(const uint8_t *a, const uint8_t *b, uint8_t *out, size_t n)
{
    size_t i = 0;

    for (; i + 15 < n; i += 16) {
        pack4_u8 a0 = load4_u8(a + i + 0);
        pack4_u8 b0 = load4_u8(b + i + 0);
        pack4_u8 a1 = load4_u8(a + i + 4);
        pack4_u8 b1 = load4_u8(b + i + 4);
        pack4_u8 a2 = load4_u8(a + i + 8);
        pack4_u8 b2 = load4_u8(b + i + 8);
        pack4_u8 a3 = load4_u8(a + i + 12);
        pack4_u8 b3 = load4_u8(b + i + 12);

        a0.w = scalar_opt_vcmpgt8(a0.w, b0.w);
        a1.w = scalar_opt_vcmpgt8(a1.w, b1.w);
        a2.w = scalar_opt_vcmpgt8(a2.w, b2.w);
        a3.w = scalar_opt_vcmpgt8(a3.w, b3.w);

        store4_u8(out + i + 0, a0);
        store4_u8(out + i + 4, a1);
        store4_u8(out + i + 8, a2);
        store4_u8(out + i + 12, a3);
    }

    for (; i < n; ++i) {
        out[i] = ((int8_t)a[i] > (int8_t)b[i]) ? 0xffu : 0u;
    }
}

void scalar_opt_dot3_kernel(const int8_t *a, const int8_t *b, int32_t *out, size_t triples)
{
    size_t i = 0;

    for (; i + 3 < triples; i += 4) {
        uint32_t a0 = ((uint32_t)(uint8_t)a[(i + 0) * 3 + 0]) |
                      ((uint32_t)(uint8_t)a[(i + 0) * 3 + 1] << 8) |
                      ((uint32_t)(uint8_t)a[(i + 0) * 3 + 2] << 16);
        uint32_t b0 = ((uint32_t)(uint8_t)b[(i + 0) * 3 + 0]) |
                      ((uint32_t)(uint8_t)b[(i + 0) * 3 + 1] << 8) |
                      ((uint32_t)(uint8_t)b[(i + 0) * 3 + 2] << 16);
        uint32_t a1 = ((uint32_t)(uint8_t)a[(i + 1) * 3 + 0]) |
                      ((uint32_t)(uint8_t)a[(i + 1) * 3 + 1] << 8) |
                      ((uint32_t)(uint8_t)a[(i + 1) * 3 + 2] << 16);
        uint32_t b1 = ((uint32_t)(uint8_t)b[(i + 1) * 3 + 0]) |
                      ((uint32_t)(uint8_t)b[(i + 1) * 3 + 1] << 8) |
                      ((uint32_t)(uint8_t)b[(i + 1) * 3 + 2] << 16);
        uint32_t a2 = ((uint32_t)(uint8_t)a[(i + 2) * 3 + 0]) |
                      ((uint32_t)(uint8_t)a[(i + 2) * 3 + 1] << 8) |
                      ((uint32_t)(uint8_t)a[(i + 2) * 3 + 2] << 16);
        uint32_t b2 = ((uint32_t)(uint8_t)b[(i + 2) * 3 + 0]) |
                      ((uint32_t)(uint8_t)b[(i + 2) * 3 + 1] << 8) |
                      ((uint32_t)(uint8_t)b[(i + 2) * 3 + 2] << 16);
        uint32_t a3 = ((uint32_t)(uint8_t)a[(i + 3) * 3 + 0]) |
                      ((uint32_t)(uint8_t)a[(i + 3) * 3 + 1] << 8) |
                      ((uint32_t)(uint8_t)a[(i + 3) * 3 + 2] << 16);
        uint32_t b3 = ((uint32_t)(uint8_t)b[(i + 3) * 3 + 0]) |
                      ((uint32_t)(uint8_t)b[(i + 3) * 3 + 1] << 8) |
                      ((uint32_t)(uint8_t)b[(i + 3) * 3 + 2] << 16);

        out[i + 0] = (int32_t)scalar_opt_dot3(a0, b0);
        out[i + 1] = (int32_t)scalar_opt_dot3(a1, b1);
        out[i + 2] = (int32_t)scalar_opt_dot3(a2, b2);
        out[i + 3] = (int32_t)scalar_opt_dot3(a3, b3);
    }

    for (; i < triples; ++i) {
        uint32_t aw = ((uint32_t)(uint8_t)a[i * 3 + 0]) |
                      ((uint32_t)(uint8_t)a[i * 3 + 1] << 8) |
                      ((uint32_t)(uint8_t)a[i * 3 + 2] << 16);
        uint32_t bw = ((uint32_t)(uint8_t)b[i * 3 + 0]) |
                      ((uint32_t)(uint8_t)b[i * 3 + 1] << 8) |
                      ((uint32_t)(uint8_t)b[i * 3 + 2] << 16);
        out[i] = (int32_t)scalar_opt_dot3(aw, bw);
    }
}

void scalar_opt_matmul4x4(const int8_t a[4][4], const int8_t b[4][4], int32_t c[4][4])
{
    pack4_u8 br0 = load4_u8((const uint8_t *)b[0]);
    pack4_u8 br1 = load4_u8((const uint8_t *)b[1]);
    pack4_u8 br2 = load4_u8((const uint8_t *)b[2]);
    pack4_u8 br3 = load4_u8((const uint8_t *)b[3]);

    for (unsigned i = 0; i < 4; ++i) {
        pack4_u8 ar = load4_u8((const uint8_t *)a[i]);
        int32_t a0 = (int8_t)ar.b[0];
        int32_t a1 = (int8_t)ar.b[1];
        int32_t a2 = (int8_t)ar.b[2];
        int32_t a3 = (int8_t)ar.b[3];

        c[i][0] = a0 * (int8_t)br0.b[0] + a1 * (int8_t)br1.b[0] +
                  a2 * (int8_t)br2.b[0] + a3 * (int8_t)br3.b[0];
        c[i][1] = a0 * (int8_t)br0.b[1] + a1 * (int8_t)br1.b[1] +
                  a2 * (int8_t)br2.b[1] + a3 * (int8_t)br3.b[1];
        c[i][2] = a0 * (int8_t)br0.b[2] + a1 * (int8_t)br1.b[2] +
                  a2 * (int8_t)br2.b[2] + a3 * (int8_t)br3.b[2];
        c[i][3] = a0 * (int8_t)br0.b[3] + a1 * (int8_t)br1.b[3] +
                  a2 * (int8_t)br2.b[3] + a3 * (int8_t)br3.b[3];
    }
}
