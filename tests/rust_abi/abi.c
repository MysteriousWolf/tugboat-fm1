/* SPDX-License-Identifier: GPL-3.0-only */
/* C half of the pi32v2 C ABI test (tests/rust_abi.py): the twins of lib.rs's functions, and abi_check,
 * which calls each Rust function and its C twin with the same arguments. Returns 0, or the first
 * failing check's number. Built by JieLi's compiler and by the pi32v2 LLVM, linked with the Rust code. */
#include <stdint.h>

typedef struct { uint32_t phase; int32_t inc; int16_t level; uint8_t flags; } Voice;
typedef struct { int32_t w[5]; } Big;

void rs_mix(int32_t *out, const int32_t *a, const int32_t *b, uint32_t n, int32_t gain_q12);
int64_t rs_many(int32_t a, int32_t b, int32_t c, int64_t d, int32_t e, uint8_t f, int16_t g);
int32_t rs_voice_sum(Voice v, int32_t k);
Big rs_make_big(int32_t seed);
double rs_fmul(float a, float b, double c);
int32_t rs_apply(int32_t (*f)(int32_t), int32_t x);
uint32_t rs_count(uint32_t k);
int32_t rs_calls_c(int32_t seed);

int32_t c_shape(int32_t x) { return x * x - 3 * x + 7; }
int32_t c_voice_sum(Voice v, int32_t k) { return (int32_t)(v.phase >> 8) + v.inc * k + v.level * 3 + v.flags; }
Big c_make_big(int32_t seed)
{
    Big b;
    for (int32_t i = 0; i < 5; i++)
        b.w[i] = (int32_t)((uint32_t)seed * (uint32_t)(i + 1)) ^ (i * 0x1111);
    return b;
}
int64_t c_many(int32_t a, int32_t b, int32_t c, int64_t d, int32_t e, uint8_t f, int16_t g)
{
    return (int64_t)a * 3 + b - (int64_t)c * 7 + d * 5 + ((int64_t)e << 20) + (int64_t)f * 11 + g;
}

static void c_mix(int32_t *out, const int32_t *a, const int32_t *b, uint32_t n, int32_t gain_q12)
{
    for (uint32_t i = 0; i < n; i++) {
        int64_t s = ((int64_t)a[i] + b[i]) * gain_q12 >> 12;
        out[i] = (int32_t)(s < -32768 ? -32768 : s > 32767 ? 32767 : s);
    }
}

static int32_t c_calls_c(int32_t seed)        /* lib.rs rs_calls_c */
{
    Voice v = {0x12345678u, seed, -1234, 0xA5};
    Big big = c_make_big(seed);
    int64_t many = c_many(seed, -2, 3, 0x100000007LL * seed, -5, 200, -300);
    return (int32_t)((uint32_t)c_shape(seed) + (uint32_t)c_voice_sum(v, 3) + (uint32_t)(big.w[0] ^ big.w[4]) +
                     (uint32_t)(int32_t)(many ^ (many >> 32)));
}

int32_t abi_check(int32_t seed)
{
    int32_t a[37], b[37], o1[37], o2[37];
    uint32_t x = (uint32_t)seed;
    for (int i = 0; i < 37; i++) {
        x = x * 1664525u + 1013904223u;
        a[i] = (int32_t)x >> 14;
        x = x * 1664525u + 1013904223u;
        b[i] = (int32_t)x >> 13;
    }
    rs_mix(o1, a, b, 37, 3000 + seed % 4096);
    c_mix(o2, a, b, 37, 3000 + seed % 4096);
    for (int i = 0; i < 37; i++)
        if (o1[i] != o2[i])
            return 1;
    if (rs_many(seed, -seed, 99, 0x123456789ALL * seed, seed >> 3, (uint8_t)seed, (int16_t)seed) !=
        c_many(seed, -seed, 99, 0x123456789ALL * seed, seed >> 3, (uint8_t)seed, (int16_t)seed))
        return 2;
    Voice v = {0xDEADBEEFu ^ (uint32_t)seed, -seed, (int16_t)(seed * 7), (uint8_t)(seed >> 2)};
    if (rs_voice_sum(v, 5) != c_voice_sum(v, 5))
        return 3;
    Big r1 = rs_make_big(seed), r2 = c_make_big(seed);
    for (int i = 0; i < 5; i++)
        if (r1.w[i] != r2.w[i])
            return 4;
    double f = rs_fmul(1.5f + (float)(seed & 255), -0.25f, (double)seed);
    if (f != (double)((1.5f + (float)(seed & 255)) * -0.25f) + (double)seed * 0.5)
        return 5;
    if (rs_apply(c_shape, seed) != c_shape(seed) + c_shape(seed + 1))
        return 6;
    uint32_t c0 = rs_count(0);
    if (rs_count(5) != c0 + 5 || rs_count(7) != c0 + 12)
        return 7;
    if (rs_calls_c(seed) != c_calls_c(seed))
        return 8;
    return 0;
}
