////运行前请ctrl-k-u解注释并ctrl-k-c注释掉其他源文件
//
//#include <cstdint>
//#include <cstring>
//#include <string>
//#include <vector>
//#include <array>
//#include <iostream>
//#include <sstream>
//#include <iomanip>
//
//namespace sm3 {
//
//    // --- 工具函数 ---
//    static inline uint32_t rotl32(uint32_t x, unsigned n) {
//        n &= 31u;                       // 确保旋转量在 [0,31]
//        return (n == 0) ? x : ((x << n) | (x >> (32u - n)));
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
//        p[0] = static_cast<uint8_t>((v >> 24) & 0xff);
//        p[1] = static_cast<uint8_t>((v >> 16) & 0xff);
//        p[2] = static_cast<uint8_t>((v >> 8) & 0xff);
//        p[3] = static_cast<uint8_t>((v) & 0xff);
//    }
//
//    static inline void store_be64(uint8_t* p, uint64_t v) {
//        for (int i = 0; i < 8; ++i) {
//            p[7 - i] = static_cast<uint8_t>((v >> (i * 8)) & 0xff);
//        }
//    }
//
//    // sm3 常量与置换/布尔函数
//    static constexpr uint32_t iv[8] = {
//        0x7380166fu, 0x4914b2b9u, 0x172442d7u, 0xda8a0600u,
//        0xa96f30bcu, 0x163138aau, 0xe38dee4du, 0xb0fb0e4eu
//    };
//
//    static inline uint32_t ff(uint32_t x, uint32_t y, uint32_t z, int j) {
//        return (j >= 0 && j <= 15) ? (x ^ y ^ z) : ((x & y) | (x & z) | (y & z));
//    }
//
//    static inline uint32_t gg(uint32_t x, uint32_t y, uint32_t z, int j) {
//        return (j >= 0 && j <= 15) ? (x ^ y ^ z) : ((x & y) | ((~x) & z));
//    }
//
//    static inline uint32_t p0(uint32_t x) { return x ^ rotl32(x, 9) ^ rotl32(x, 17); }
//    static inline uint32_t p1(uint32_t x) { return x ^ rotl32(x, 15) ^ rotl32(x, 23); }
//
//    struct context {
//        uint64_t total_bits = 0;              // 已处理的原始消息长度（比特）
//        uint32_t state[8];                    // 链变量
//        uint8_t  buffer[64];                  // 缓冲区（512 位）
//        size_t   buffer_size = 0;             // 缓冲区中已有字节数
//
//        context() { init(); }
//
//        void init() {
//            total_bits = 0;
//            buffer_size = 0;
//            std::memcpy(state, iv, sizeof(iv));
//        }
//
//        // 压缩函数，处理 512-bit（64 字节）分组
//        static void compress(uint32_t state[8], const uint8_t block[64]) {
//            uint32_t w[68];
//            uint32_t wp[64]; // w'
//
//            // w0..w15
//            for (int j = 0; j < 16; ++j) w[j] = load_be32(block + 4 * j);
//            // w16..w67
//            for (int j = 16; j <= 67; ++j) {
//                uint32_t x = w[j - 16] ^ w[j - 9] ^ rotl32(w[j - 3], 15);
//                w[j] = p1(x) ^ rotl32(w[j - 13], 7) ^ w[j - 6];
//            }
//            // w'0..w'63
//            for (int j = 0; j < 64; ++j) wp[j] = w[j] ^ w[j + 4];
//
//            uint32_t a = state[0];
//            uint32_t b = state[1];
//            uint32_t c = state[2];
//            uint32_t d = state[3];
//            uint32_t e = state[4];
//            uint32_t f = state[5];
//            uint32_t g = state[6];
//            uint32_t h = state[7];
//
//            static constexpr uint32_t t0 = 0x79cc4519u; // j=0..15
//            static constexpr uint32_t t1 = 0x7a879d8au; // j=16..63
//
//            for (int j = 0; j < 64; ++j) {
//                uint32_t tj = (j <= 15) ? t0 : t1;
//                uint32_t ss1 = rotl32((rotl32(a, 12) + e + rotl32(tj, static_cast<unsigned>(j))) & 0xffffffffu, 7);
//                uint32_t ss2 = ss1 ^ rotl32(a, 12);
//                uint32_t tt1 = (ff(a, b, c, j) + d + ss2 + wp[j]) & 0xffffffffu;
//                uint32_t tt2 = (gg(e, f, g, j) + h + ss1 + w[j]) & 0xffffffffu;
//                d = c; c = rotl32(b, 9); b = a; a = tt1;
//                h = g; g = rotl32(f, 19); f = e; e = p0(tt2);
//            }
//
//            // 组合回原始状态
//            state[0] ^= a; state[1] ^= b; state[2] ^= c; state[3] ^= d;
//            state[4] ^= e; state[5] ^= f; state[6] ^= g; state[7] ^= h;
//        }
//
//        // 处理输入消息（可以多次调用）
//        void update(const void* data, size_t len) {
//            const uint8_t* p = static_cast<const uint8_t*>(data);
//            total_bits += static_cast<uint64_t>(len) * 8ull; // 注意：记录原始消息长度（包括此次数据）
//
//            // 如果缓冲区中已有数据，先填满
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
//            // 直接处理完整块
//            while (len >= 64) {
//                compress(state, p);
//                p += 64;
//                len -= 64;
//            }
//
//            // 剩余放入缓冲
//            if (len > 0) {
//                std::memcpy(buffer, p, len);
//                buffer_size = len;
//            }
//        }
//
//        // 结束，输出 32 字节摘要
//        void final(uint8_t out[32]) {
//            // 保存原消息长度（比特），长度域应写入原始消息长度而非包含填充
//            const uint64_t msg_bits = total_bits;
//
//            // 填充：0x80 + 0x00...，直到消息长度 ≡ 56 (mod 64)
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
//            // 输出摘要（大端）
//            for (int i = 0; i < 8; ++i) store_be32(out + 4 * i, state[i]);
//
//            // 为安全可重置（可选）
//            std::memset(buffer, 0, sizeof(buffer));
//            buffer_size = 0;
//        }
//    };
//
//    // 一次性 api
//    inline void digest(const void* data, size_t len, uint8_t out[32]) {
//        context ctx;
//        ctx.update(data, len);
//        ctx.final(out);
//    }
//
//    inline std::array<uint8_t, 32> digest(const std::vector<uint8_t>& v) {
//        std::array<uint8_t, 32> out{};
//        digest(v.data(), v.size(), out.data());
//        return out;
//    }
//
//    inline std::array<uint8_t, 32> digest(const std::string& s) {
//        std::array<uint8_t, 32> out{};
//        digest(s.data(), s.size(), out.data());
//        return out;
//    }
//
//    inline std::string to_hex(const uint8_t* d, size_t n, bool upper = true) {
//        std::ostringstream oss;
//        oss << std::hex << std::setfill('0') << (upper ? std::uppercase : std::nouppercase);
//        for (size_t i = 0; i < n; ++i) oss << std::setw(2) << static_cast<unsigned>(d[i]);
//        return oss.str();
//    }
//    inline std::string to_hex(const std::array<uint8_t, 32>& a, bool upper = true) {
//        return to_hex(a.data(), a.size(), upper);
//    }
//
//} // namespace sm3
//
//int main() {
//    // 测试向量："abc"
//    const char* msg = "abc";
//    auto h = sm3::digest(std::string(msg));
//    std::string hex = sm3::to_hex(h);
//
//    std::cout << "sm3(\"abc\") =" << hex << "        ";
//
//        return 0;
//}
