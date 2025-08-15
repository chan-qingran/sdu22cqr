#ifndef SM4_AESNI_H
#define SM4_AESNI_H

#include <cstdint>
#include <emmintrin.h>   // SSE2
#include <wmmintrin.h>   // AES-NI

void sm4_key_schedule_aesni(const uint8_t key[16], __m128i rk[32]);
void sm4_encrypt_aesni(const uint8_t plaintext[16], uint8_t ciphertext[16], const __m128i rk[32]);
void sm4_decrypt_aesni(const uint8_t ciphertext[16], uint8_t plaintext[16], const __m128i rk[32]);

#endif // SM4_AESNI_H

