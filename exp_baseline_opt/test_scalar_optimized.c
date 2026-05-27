#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

uint32_t scalar_opt_vadd8(uint32_t a, uint32_t b);
uint32_t scalar_opt_vabsdiff8(uint32_t a, uint32_t b);
uint32_t scalar_opt_vcmpgt8(uint32_t a, uint32_t b);
uint32_t scalar_opt_dot3(uint32_t a, uint32_t b);
void scalar_opt_matmul4x4(const int8_t a[4][4], const int8_t b[4][4], int32_t c[4][4]);

static uint32_t ref_vadd8(uint32_t a, uint32_t b)
{
    uint32_t out = 0;
    for (unsigned lane = 0; lane < 4; ++lane) {
        uint32_t av = (a >> (lane * 8)) & 0xffu;
        uint32_t bv = (b >> (lane * 8)) & 0xffu;
        out |= ((av + bv) & 0xffu) << (lane * 8);
    }
    return out;
}

static uint32_t ref_vabsdiff8(uint32_t a, uint32_t b)
{
    uint32_t out = 0;
    for (unsigned lane = 0; lane < 4; ++lane) {
        int av = (int8_t)((a >> (lane * 8)) & 0xffu);
        int bv = (int8_t)((b >> (lane * 8)) & 0xffu);
        int diff = av - bv;
        if (diff < 0) {
            diff = -diff;
        }
        out |= ((uint32_t)diff & 0xffu) << (lane * 8);
    }
    return out;
}

static uint32_t ref_vcmpgt8(uint32_t a, uint32_t b)
{
    uint32_t out = 0;
    for (unsigned lane = 0; lane < 4; ++lane) {
        int av = (int8_t)((a >> (lane * 8)) & 0xffu);
        int bv = (int8_t)((b >> (lane * 8)) & 0xffu);
        out |= (av > bv ? 0xffu : 0u) << (lane * 8);
    }
    return out;
}

static uint32_t ref_dot3(uint32_t a, uint32_t b)
{
    int32_t a0 = (int8_t)(a & 0xffu);
    int32_t a1 = (int8_t)((a >> 8) & 0xffu);
    int32_t a2 = (int8_t)((a >> 16) & 0xffu);
    int32_t b0 = (int8_t)(b & 0xffu);
    int32_t b1 = (int8_t)((b >> 8) & 0xffu);
    int32_t b2 = (int8_t)((b >> 16) & 0xffu);
    return (uint32_t)(a0 * b0 + a1 * b1 + a2 * b2);
}

static void ref_matmul4x4(const int8_t a[4][4], const int8_t b[4][4], int32_t c[4][4])
{
    for (unsigned i = 0; i < 4; ++i) {
        for (unsigned j = 0; j < 4; ++j) {
            int32_t acc = 0;
            for (unsigned k = 0; k < 4; ++k) {
                acc += (int32_t)a[i][k] * (int32_t)b[k][j];
            }
            c[i][j] = acc;
        }
    }
}

static uint32_t xorshift32(uint32_t *state)
{
    uint32_t x = *state;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    *state = x;
    return x;
}

static void check_word(uint32_t a, uint32_t b)
{
    if (scalar_opt_vadd8(a, b) != ref_vadd8(a, b)) {
        printf("vadd8 mismatch a=%08x b=%08x got=%08x want=%08x\n",
               a, b, scalar_opt_vadd8(a, b), ref_vadd8(a, b));
        exit(1);
    }
    if (scalar_opt_vabsdiff8(a, b) != ref_vabsdiff8(a, b)) {
        printf("vabsdiff8 mismatch a=%08x b=%08x got=%08x want=%08x\n",
               a, b, scalar_opt_vabsdiff8(a, b), ref_vabsdiff8(a, b));
        exit(1);
    }
    if (scalar_opt_vcmpgt8(a, b) != ref_vcmpgt8(a, b)) {
        printf("vcmpgt8 mismatch a=%08x b=%08x got=%08x want=%08x\n",
               a, b, scalar_opt_vcmpgt8(a, b), ref_vcmpgt8(a, b));
        exit(1);
    }
    if (scalar_opt_dot3(a, b) != ref_dot3(a, b)) {
        printf("dot3 mismatch a=%08x b=%08x got=%08x want=%08x\n",
               a, b, scalar_opt_dot3(a, b), ref_dot3(a, b));
        exit(1);
    }
}

static void check_matmul(uint32_t seed)
{
    int8_t a[4][4];
    int8_t b[4][4];
    int32_t got[4][4];
    int32_t want[4][4];

    for (unsigned i = 0; i < 4; ++i) {
        for (unsigned j = 0; j < 4; ++j) {
            a[i][j] = (int8_t)xorshift32(&seed);
            b[i][j] = (int8_t)xorshift32(&seed);
        }
    }

    scalar_opt_matmul4x4(a, b, got);
    ref_matmul4x4(a, b, want);

    for (unsigned i = 0; i < 4; ++i) {
        for (unsigned j = 0; j < 4; ++j) {
            if (got[i][j] != want[i][j]) {
                printf("matmul mismatch [%u][%u] got=%d want=%d\n", i, j, got[i][j], want[i][j]);
                exit(1);
            }
        }
    }
}

int main(void)
{
    const uint32_t edge[] = {
        0x00000000u, 0xffffffffu, 0x80808080u, 0x7f7f7f7fu,
        0x01020304u, 0xfefdfcfbu, 0x00ff8001u, 0x7f0080ffu
    };
    uint32_t seed = 0xdecafbadu;

    for (unsigned i = 0; i < sizeof(edge) / sizeof(edge[0]); ++i) {
        for (unsigned j = 0; j < sizeof(edge) / sizeof(edge[0]); ++j) {
            check_word(edge[i], edge[j]);
        }
    }

    for (unsigned i = 0; i < 10000; ++i) {
        uint32_t a = xorshift32(&seed);
        uint32_t b = xorshift32(&seed);
        check_word(a, b);
    }

    for (unsigned i = 0; i < 256; ++i) {
        check_matmul(seed + i * 0x9e3779b9u);
    }

    puts("PASS scalar_optimized equivalence");
    return 0;
}
