#ifndef SM4_GFNI_H
#define SM4_GFNI_H

#include <immintrin.h>
#include <stdint.h>

// SM4 加密上下文
typedef struct {
    __m128i rks[32];  // 轮密钥，每轮128位
} sm4_gfni_context;

void sm4_gfni_setkey_enc(sm4_gfni_context* ctx, const uint8_t key[16]);
void sm4_gfni_setkey_dec(sm4_gfni_context* ctx, const uint8_t key[16]);

void sm4_gfni_encrypt(const sm4_gfni_context* ctx, const uint8_t input[16], uint8_t output[16]);
void sm4_gfni_decrypt(const sm4_gfni_context* ctx, const uint8_t input[16], uint8_t output[16]);

#endif

