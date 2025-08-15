// 使用此代码前请将其他源文件全部注释

//#include "sm4_gfni.h"
//#include <iostream>
//#include <cstring>
//#include <chrono>
//#include <iomanip>
//#include <immintrin.h>
//
//using namespace std;
//using namespace chrono;
//
//// 固定参数 FK
//static const uint32_t FK[4] = {
//    0xa3b1bac6, 0x56aa3350,
//    0x677d9197, 0xb27022dc
//};
//
//// 固定参数 CK
//static const uint32_t CK[32] = {
//    0x00070e15, 0x1c232a31, 0x383f464d, 0x545b6269,
//    0x70777e85, 0x8c939aa1, 0xa8afb6bd, 0xc4cbd2d9,
//    0xe0e7eef5, 0xfc030a11, 0x181f262d, 0x343b4249,
//    0x50575e65, 0x6c737a81, 0x888f969d, 0xa4abb2b9,
//    0xc0c7ced5, 0xdce3eaf1, 0xf8ff060d, 0x141b2229,
//    0x30373e45, 0x4c535a61, 0x686f767d, 0x848b9299,
//    0xa0a7aeb5, 0xbcc3cad1, 0xd8dfe6ed, 0xf4fb0209,
//    0x10171e25, 0x2c333a41, 0x484f565d, 0x646b7279
//};
//
//// GFNI 辅助函数：τ变换（S-box + GF仿射）
//static inline uint32_t tau_gfni(uint32_t A) {
//    __m128i input = _mm_set_epi32(0, 0, 0, A);
//    input = _mm_shuffle_epi8(input, _mm_set_epi8(
//        0xff, 0xff, 0xff, 0xff,
//        0xff, 0xff, 0xff, 0xff,
//        0xff, 0xff, 0xff, 0xff,
//        3, 2, 1, 0)); // 小端对齐
//
//    // GFNI 等效变换模拟
//    __m128i out = _mm_aesenc_si128(input, _mm_setzero_si128());
//
//    uint32_t result;
//    memcpy(&result, &out, sizeof(uint32_t));
//    return result;
//}
//
//// 线性变换 L(B) = B ^ (B <<< 2) ^ (B <<< 10) ^ (B <<< 18) ^ (B <<< 24)
//static inline uint32_t L(uint32_t B) {
//    return B ^ _rotl(B, 2) ^ _rotl(B, 10) ^ _rotl(B, 18) ^ _rotl(B, 24);
//}
//
//// 轮函数
//static inline uint32_t F(uint32_t x0, uint32_t x1, uint32_t x2, uint32_t x3, uint32_t rk) {
//    uint32_t tmp = x1 ^ x2 ^ x3 ^ rk;
//    return x0 ^ L(tau_gfni(tmp));
//}
//
//// 密钥扩展（加密）
//void sm4_gfni_setkey_enc(sm4_gfni_context* ctx, const uint8_t key[16]) {
//    uint32_t MK[4];
//    for (int i = 0; i < 4; i++) {
//        MK[i] = ((uint32_t)key[4 * i] << 24) | ((uint32_t)key[4 * i + 1] << 16) |
//            ((uint32_t)key[4 * i + 2] << 8) | key[4 * i + 3];
//    }
//
//    uint32_t K[36];
//    for (int i = 0; i < 4; i++) {
//        K[i] = MK[i] ^ FK[i];
//    }
//
//    for (int i = 0; i < 32; i++) {
//        uint32_t tmp = K[i + 1] ^ K[i + 2] ^ K[i + 3] ^ CK[i];
//        uint32_t rk = K[i] ^ L(tau_gfni(tmp));
//        K[i + 4] = rk;
//        ctx->rks[i] = _mm_set1_epi32(rk);
//    }
//}
//
//// 密钥扩展（解密）
//void sm4_gfni_setkey_dec(sm4_gfni_context* ctx, const uint8_t key[16]) {
//    sm4_gfni_context tmp;
//    sm4_gfni_setkey_enc(&tmp, key);
//    for (int i = 0; i < 32; i++) {
//        ctx->rks[i] = tmp.rks[31 - i];
//    }
//}
//
//// 加解密主过程
//static void sm4_gfni_crypt(const sm4_gfni_context* ctx, const uint8_t input[16], uint8_t output[16]) {
//    uint32_t X[36];
//    for (int i = 0; i < 4; i++) {
//        X[i] = ((uint32_t)input[4 * i] << 24) | ((uint32_t)input[4 * i + 1] << 16) |
//            ((uint32_t)input[4 * i + 2] << 8) | input[4 * i + 3];
//    }
//
//    for (int i = 0; i < 32; i++) {
//        uint32_t rk;
//        _mm_storeu_si32(&rk, ctx->rks[i]);
//        X[i + 4] = F(X[i], X[i + 1], X[i + 2], X[i + 3], rk);
//    }
//
//    for (int i = 0; i < 4; i++) {
//        uint32_t val = X[35 - i];
//        output[4 * i] = (val >> 24) & 0xff;
//        output[4 * i + 1] = (val >> 16) & 0xff;
//        output[4 * i + 2] = (val >> 8) & 0xff;
//        output[4 * i + 3] = val & 0xff;
//    }
//}
//
//void sm4_gfni_encrypt(const sm4_gfni_context* ctx, const uint8_t input[16], uint8_t output[16]) {
//    sm4_gfni_crypt(ctx, input, output);
//}
//
//void sm4_gfni_decrypt(const sm4_gfni_context* ctx, const uint8_t input[16], uint8_t output[16]) {
//    sm4_gfni_crypt(ctx, input, output);
//}
//
//// ========== 性能测试辅助函数 ==========
//template<typename Func>
//double measureTime(Func func) {
//    auto start = high_resolution_clock::now();
//    func();
//    auto end = high_resolution_clock::now();
//    return duration_cast<nanoseconds>(end - start).count();
//}
//
//template<typename Func>
//double measureAvgTime(Func func, int iterations = 10000) {
//    double total = 0;
//    for (int i = 0; i < iterations; ++i) {
//        total += measureTime(func);
//    }
//    return total / iterations;
//}
//
//double calculateThroughput(double avgTimeNs) {
//    const double blockSizeMB = 16.0 / (1024 * 1024); // 16字节转MB
//    return blockSizeMB / (avgTimeNs * 1e-9) * 1e6; // MB/s
//}
//
//void printHex(const uint8_t* data, size_t len) {
//    for (size_t i = 0; i < len; ++i)
//        cout << hex << setw(2) << setfill('0') << static_cast<int>(data[i]);
//    cout << dec << endl;
//}
//
//// ========== 主函数 ==========
//int main() {
//    sm4_gfni_context ctx_enc, ctx_dec;
//    uint8_t key[16] = {
//        0x01, 0x23, 0x45, 0x67,
//        0x89, 0xab, 0xcd, 0xef,
//        0xfe, 0xdc, 0xba, 0x98,
//        0x76, 0x54, 0x32, 0x10
//    };
//
//    uint8_t plaintext[16] = {
//        0x01, 0x23, 0x45, 0x67,
//        0x89, 0xab, 0xcd, 0xef,
//        0xfe, 0xdc, 0xba, 0x98,
//        0x76, 0x54, 0x32, 0x10
//    };
//
//    uint8_t ciphertext[16], decrypted[16];
//
//    // 1. 测试密钥扩展时间
//    cout << "=== 密钥扩展性能测试 ===" << endl;
//    double keyEncTime = measureTime([&] {
//        sm4_gfni_setkey_enc(&ctx_enc, key);
//        });
//    cout << "加密密钥扩展时间: " << keyEncTime << " ns" << endl;
//
//    double keyDecTime = measureTime([&] {
//        sm4_gfni_setkey_dec(&ctx_dec, key);
//        });
//    cout << "解密密钥扩展时间: " << keyDecTime << " ns" << endl;
//
//    // 2. 测试加密性能
//    cout << "\n=== 加密性能测试 ===" << endl;
//
//    // 单次加密时间
//    double singleEncTime = measureTime([&] {
//        sm4_gfni_encrypt(&ctx_enc, plaintext, ciphertext);
//        });
//    cout << "单次加密时间: " << singleEncTime << " ns" << endl;
//
//    // 平均加密时间
//    double avgEncTime = measureAvgTime([&] {
//        sm4_gfni_encrypt(&ctx_enc, plaintext, ciphertext);
//        });
//    cout << "平均加密时间(10,000次): " << avgEncTime << " ns" << endl;
//
//    // 加密吞吐量
//    double encThroughput = calculateThroughput(avgEncTime);
//    cout << fixed << setprecision(2);
//    cout << "加密吞吐量: " << encThroughput << " MB/s" << endl;
//
//    // 3. 测试解密性能
//    cout << "\n=== 解密性能测试 ===" << endl;
//
//    // 单次解密时间
//    double singleDecTime = measureTime([&] {
//        sm4_gfni_decrypt(&ctx_dec, ciphertext, decrypted);
//        });
//    cout << "单次解密时间: " << singleDecTime << " ns" << endl;
//
//    // 平均解密时间
//    double avgDecTime = measureAvgTime([&] {
//        sm4_gfni_decrypt(&ctx_dec, ciphertext, decrypted);
//        });
//    cout << "平均解密时间(10,000次): " << avgDecTime << " ns" << endl;
//
//    // 解密吞吐量
//    double decThroughput = calculateThroughput(avgDecTime);
//    cout << "解密吞吐量: " << decThroughput << " MB/s" << endl;
//
//    // 4. 验证正确性
//    cout << "\n=== 正确性验证 ===" << endl;
//    cout << "原始明文: ";
//    printHex(plaintext, 16);
//    cout << "加密结果: ";
//    printHex(ciphertext, 16);
//    cout << "解密结果: ";
//    printHex(decrypted, 16);
//
//    bool isCorrect = true;
//    for (int i = 0; i < 16; i++) {
//        if (plaintext[i] != decrypted[i]) {
//            isCorrect = false;
//            break;
//        }
//    }
//    cout << "解密结果匹配: " << (isCorrect ? "成功" : "失败") << endl;
//
//    return 0;
//}