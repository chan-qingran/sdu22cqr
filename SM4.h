#ifndef SM4_H
#define SM4_H

#include <cstdint>

class SM4 {
public:
    static constexpr int BLOCK_SIZE = 16;
    static constexpr int ROUND_COUNT = 32;

    SM4(const uint8_t key[16], bool forEncryption = true);
    void encryptBlock(const uint8_t in[16], uint8_t out[16]) const;
    void decryptBlock(const uint8_t in[16], uint8_t out[16]) const;

private:
    uint32_t roundKeys[ROUND_COUNT];

    void keyExpansion(const uint8_t key[16], bool forEncryption);

    static uint32_t tau(uint32_t A);
    static uint32_t l1(uint32_t B);
    static uint32_t l2(uint32_t B);
    static uint32_t T(uint32_t x);
    static uint32_t T_key(uint32_t x);

    static uint8_t Sbox[256];
    static uint32_t FK[4];
    static uint32_t CK[32];
};

#endif // SM4_H

