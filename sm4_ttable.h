#ifndef SM4_TTABLE_H
#define SM4_TTABLE_H

#include <cstdint>

class SM4_TT {
public:
    static constexpr int BLOCK_SIZE = 16;
    static constexpr int ROUND_COUNT = 32;

    SM4_TT(const uint8_t key[16], bool forEncryption = true);
    void encryptBlock(const uint8_t in[16], uint8_t out[16]) const;
    void decryptBlock(const uint8_t in[16], uint8_t out[16]) const;

private:
    uint32_t roundKeys[ROUND_COUNT];
    static uint32_t T(uint32_t x);
    static uint32_t T_key(uint32_t x);
    static void initializeTables();

    static bool tablesInitialized;
    static uint32_t T_table[256][4];
    static uint8_t Sbox[256];
    static uint32_t FK[4];
    static uint32_t CK[32];

    void keyExpansion(const uint8_t key[16], bool forEncryption);
};

#endif // SM4_TTABLE_H
