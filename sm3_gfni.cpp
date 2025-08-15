//
//#include <cstdint>
//#include <cstring>
//#include <string>
//#include <array>
//#include <iostream>
//#include <sstream>
//#include <iomanip>
//
//#if defined(_MSC_VER)
//#include <emmintrin.h>
//#elif defined(__SSE2__)
//#include <emmintrin.h>
//#endif
//
//namespace sm3 {
//
//
//    static inline uint32_t rotl32(uint32_t x, unsigned n) {
//        n &= 31u;
//        return (n == 0u) ? x : ((x << n) | (x >> (32u - n)));
//    }
//
//    static inline uint32_t load_be32(const uint8_t* p) {
//        return (static_cast<uint32_t>(p[0]) << 24) |
//            (static_cast<uint32_t>(p[1]) << 16) |
//            (static_cast<uint32_t>(p[2]) << 8) |
//            (static_cast<uint32_t>(p[3]));
//    }
//
//    static inline void store_be32(uint8_t* p, uint32_t v) {
//        p[0] = static_cast<uint8_t>((v >> 24) & 0xFF);
//        p[1] = static_cast<uint8_t>((v >> 16) & 0xFF);
//        p[2] = static_cast<uint8_t>((v >> 8) & 0xFF);
//        p[3] = static_cast<uint8_t>((v) & 0xFF);
//    }
//
//    static inline void store_be64(uint8_t* p, uint64_t v) {
//        for (int i = 0; i < 8; ++i) {
//            p[7 - i] = static_cast<uint8_t>((v >> (i * 8)) & 0xFF);
//        }
//    }
//
//   
//    static constexpr uint32_t IV[8] = {
//        0x7380166Fu, 0x4914B2B9u, 0x172442D7u, 0xDA8A0600u,
//        0xA96F30BCu, 0x163138AAu, 0xE38DEE4Du, 0xB0FB0E4Eu
//    };
//
//    static inline uint32_t FF(uint32_t x, uint32_t y, uint32_t z, int j) {
//        return (j >= 0 && j <= 15) ? (x ^ y ^ z) : ((x & y) | (x & z) | (y & z));
//    }
//    static inline uint32_t GG(uint32_t x, uint32_t y, uint32_t z, int j) {
//        return (j >= 0 && j <= 15) ? (x ^ y ^ z) : ((x & y) | ((~x) & z));
//    }
//    static inline uint32_t P0(uint32_t x) { return x ^ rotl32(x, 9) ^ rotl32(x, 17); }
//    static inline uint32_t P1(uint32_t x) { return x ^ rotl32(x, 15) ^ rotl32(x, 23); }
//
//   
//    struct Context {
//        uint64_t total_bits;    // 已处理原始消息比特数
//        uint32_t state[8];      // A..H
//        uint8_t  buffer[64];    // 未满 512-bit 的部分
//        size_t   buffer_size;
//
//        Context() { init(); }
//        void init() {
//            total_bits = 0;
//            buffer_size = 0;
//            std::memcpy(state, IV, sizeof(IV));
//        }
//
//        // 512-bit 压缩函数（参考标准实现，不使用任何 T-table）
//        static void compress(uint32_t st[8], const uint8_t block[64]) {
//            uint32_t W[68];
//            uint32_t Wp[64];
//
//            // W0..W15 直接从块加载（大端）
//            for (int j = 0; j < 16; ++j) W[j] = load_be32(block + 4 * j);
//
//            // W16..W67
//            for (int j = 16; j <= 67; ++j) {
//                uint32_t x = W[j - 16] ^ W[j - 9] ^ rotl32(W[j - 3], 15);
//                W[j] = P1(x) ^ rotl32(W[j - 13], 7) ^ W[j - 6];
//            }
//
//            // W'0..W'63
//            for (int j = 0; j < 64; ++j) Wp[j] = W[j] ^ W[j + 4];
//
//            // 初始化寄存器
//            uint32_t A = st[0], B = st[1], C = st[2], D = st[3];
//            uint32_t E = st[4], F = st[5], G = st[6], H = st[7];
//
//            static constexpr uint32_t T0 = 0x79CC4519u;
//            static constexpr uint32_t T1 = 0x7A879D8Au;
//
//            for (int j = 0; j < 64; ++j) {
//                uint32_t Tj = (j <= 15) ? T0 : T1;
//                uint32_t SS1 = rotl32((rotl32(A, 12) + E + rotl32(Tj, static_cast<unsigned>(j))) & 0xFFFFFFFFu, 7);
//                uint32_t SS2 = SS1 ^ rotl32(A, 12);
//                uint32_t TT1 = (FF(A, B, C, j) + D + SS2 + Wp[j]) & 0xFFFFFFFFu;
//                uint32_t TT2 = (GG(E, F, G, j) + H + SS1 + W[j]) & 0xFFFFFFFFu;
//                D = C; C = rotl32(B, 9); B = A; A = TT1;
//                H = G; G = rotl32(F, 19); F = E; E = P0(TT2);
//            }
//
//            // 与链值异或
//            for (int i = 0; i < 8; ++i) st[i] ^= (i == 0 ? A : i == 1 ? B : i == 2 ? C : i == 3 ? D : i == 4 ? E : i == 5 ? F : i == 6 ? G : H);
//        }
//
//        // update 可多次调用
//        void update(const void* data, size_t len) {
//            const uint8_t* p = static_cast<const uint8_t*>(data);
//            total_bits += static_cast<uint64_t>(len) * 8ull;
//
//            // 如果缓冲区还有数据，先填满处理
//            if (buffer_size) {
//                size_t need = 64 - buffer_size;
//                if (len < need) {
//                    std::memcpy(buffer + buffer_size, p, len);
//                    buffer_size += len;
//                    return;
//                }
//                else {
//                    std::memcpy(buffer + buffer_size, p, need);
//                    compress(state, buffer);
//                    p += need;
//                    len -= need;
//                    buffer_size = 0;
//                }
//            }
//
//            // 处理完整块
//            while (len >= 64) {
//                compress(state, p);
//                p += 64;
//                len -= 64;
//            }
//
//            // 剩余放入缓冲区
//            if (len > 0) {
//                std::memcpy(buffer, p, len);
//                buffer_size = len;
//            }
//        }
//
//        // final：填充并输出 32 字节摘要（大端）
//        void final(uint8_t out[32]) {
//            // 保存原始消息长度（比特）
//            const uint64_t msg_bits = total_bits;
//
//            // 填充 0x80 + 0x00... 直到消息长度 ≡ 448 (mod 512)
//            uint8_t pad[64] = { 0 };
//            pad[0] = 0x80;
//            size_t pad_len = (buffer_size < 56) ? (56 - buffer_size) : (56 + 64 - buffer_size);
//            update(pad, pad_len);
//
//            // 追加 64-bit 大端长度（原始消息长度）
//            uint8_t len_be[8];
//            store_be64(len_be, msg_bits);
//            update(len_be, 8);
//
//            // 此时缓冲区应恰好对齐，输出链值
//            for (int i = 0; i < 8; ++i) store_be32(out + 4 * i, state[i]);
//
//            // 清理敏感数据（可选）
//            std::memset(buffer, 0, sizeof(buffer));
//            buffer_size = 0;
//        }
//    };
//
//    // 一次性 API
//    inline void digest(const void* data, size_t len, uint8_t out[32]) {
//        Context ctx;
//        ctx.update(data, len);
//        ctx.final(out);
//    }
//    inline std::array<uint8_t, 32> digest(const std::string& s) {
//        std::array<uint8_t, 32> out{};
//        digest(s.data(), s.size(), out.data());
//        return out;
//    }
//
//    // to_hex（使用 stringstream / iomanip）
//    inline std::string to_hex(const std::array<uint8_t, 32>& a) {
//        std::ostringstream oss;
//        oss << std::hex << std::setfill('0') << std::uppercase;
//        for (auto b : a) oss << std::setw(2) << static_cast<unsigned>(b);
//        return oss.str();
//    }
//
//} // namespace sm3
//
//
//int main() {
//    auto h = sm3::digest(std::string("abc"));
//    std::cout << "SM3_gfni(\"abc\")=" << sm3::to_hex(h) << "\n";
//    return 0;
//}
