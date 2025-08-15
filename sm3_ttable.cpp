////运行前请ctrl-k-u解注释并Ctrl-k-c注释掉其他源文件 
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
//    // ---------------- 工具与常量 ----------------
//    static inline uint32_t rotl32_u32(uint32_t x, unsigned n) {
//        n &= 31u;
//        return (n == 0) ? x : ((x << n) | (x >> (32u - n)));
//    }
//
//    static inline uint32_t load_be32(const uint8_t* p) {
//        return (static_cast<uint32_t>(p[0]) << 24) |
//            (static_cast<uint32_t>(p[1]) << 16) |
//            (static_cast<uint32_t>(p[2]) << 8) |
//            (static_cast<uint32_t>(p[3]));
//    }
//    static inline void store_be32(uint8_t* p, uint32_t v) {
//        p[0] = static_cast<uint8_t>((v >> 24) & 0xff);
//        p[1] = static_cast<uint8_t>((v >> 16) & 0xff);
//        p[2] = static_cast<uint8_t>((v >> 8) & 0xff);
//        p[3] = static_cast<uint8_t>((v) & 0xff);
//    }
//    static inline void store_be64(uint8_t* p, uint64_t v) {
//        for (int i = 0; i < 8; ++i) p[7 - i] = static_cast<uint8_t>((v >> (i * 8)) & 0xff);
//    }
//
//    static constexpr uint32_t iv[8] = {
//        0x7380166fu, 0x4914b2b9u, 0x172442d7u, 0xda8a0600u,
//        0xa96f30bcu, 0x163138aau, 0xe38dee4du, 0xb0fb0e4eu
//    };
//
//    static inline uint32_t ff(uint32_t x, uint32_t y, uint32_t z, int j) {
//        return (j >= 0 && j <= 15) ? (x ^ y ^ z) : ((x & y) | (x & z) | (y & z));
//    }
//    static inline uint32_t gg(uint32_t x, uint32_t y, uint32_t z, int j) {
//        return (j >= 0 && j <= 15) ? (x ^ y ^ z) : ((x & y) | ((~x) & z));
//    }
//
//    // ---------------- t-table 相关 ----------------
//    // 我们针对常用的旋转量构建字节级查表：支持 r = {7,9,12,15,17,19,23}
//    // 表结构：tables[idx_r][pos][byte] -> contribution of that byte (placed at pos 0..3) after rotating left by r
//    // pos 定义为：pos=0 表示该字节是最高字节（<<24），pos=3 是最低字节（<<0）
//
//    static const unsigned rot_list[] = { 7u, 9u, 12u, 15u, 17u, 19u, 23u };
//    static const unsigned rot_count = sizeof(rot_list) / sizeof(rot_list[0]);
//
//    struct ttablestore {
//        uint32_t tbl[rot_count][4][256];
//        bool inited = false;
//
//        void init() {
//            if (inited) return;
//            for (unsigned ri = 0; ri < rot_count; ++ri) {
//                unsigned r = rot_list[ri];
//                for (int pos = 0; pos < 4; ++pos) {
//                    for (int b = 0; b < 256; ++b) {
//                        uint32_t word = static_cast<uint32_t>(b) << (8 * (3 - pos));
//                        tbl[ri][pos][b] = rotl32_u32(word, r);
//                    }
//                }
//            }
//            inited = true;
//        }
//
//        inline uint32_t rotl_by_table(uint32_t x, unsigned r) const {
//            // 找到 r 在 rot_list 中的索引
//            unsigned ri = 0xffffffffu;
//            for (unsigned i = 0; i < rot_count; ++i) if (rot_list[i] == r) { ri = i; break; }
//            if (ri == 0xffffffffu) return rotl32_u32(x, r); // 若未预计算该旋转，则回退到普通旋转
//            const uint8_t b0 = static_cast<uint8_t>((x >> 24) & 0xff);
//            const uint8_t b1 = static_cast<uint8_t>((x >> 16) & 0xff);
//            const uint8_t b2 = static_cast<uint8_t>((x >> 8) & 0xff);
//            const uint8_t b3 = static_cast<uint8_t>((x) & 0xff);
//            return tbl[ri][0][b0] | tbl[ri][1][b1] | tbl[ri][2][b2] | tbl[ri][3][b3];
//        }
//    } ttable;
//
//    static inline uint32_t p0_via_table(uint32_t x) {
//        // p0(x) = x ^ (x<<<9) ^ (x<<<17)
//        return x ^ ttable.rotl_by_table(x, 9) ^ ttable.rotl_by_table(x, 17);
//    }
//    static inline uint32_t p1_via_table(uint32_t x) {
//        // p1(x) = x ^ (x<<<15) ^ (x<<<23)
//        return x ^ ttable.rotl_by_table(x, 15) ^ ttable.rotl_by_table(x, 23);
//    }
//
//    // ---------------- context 与压缩函数 ----------------
//    struct context {
//        uint64_t total_bits = 0;
//        uint32_t state[8];
//        uint8_t  buffer[64];
//        size_t   buffer_size = 0;
//
//        context() { init(); }
//        void init() { total_bits = 0; buffer_size = 0; std::memcpy(state, iv, sizeof(iv)); ttable.init(); }
//
//        static void compress(uint32_t state[8], const uint8_t block[64]) {
//            uint32_t w[68];
//            uint32_t wp[64];
//            // w0..w15
//            for (int j = 0; j < 16; ++j) w[j] = load_be32(block + 4 * j);
//            // w16..67
//            for (int j = 16; j <= 67; ++j) {
//                uint32_t x = w[j - 16] ^ w[j - 9] ^ ttable.rotl_by_table(w[j - 3], 15);
//                w[j] = p1_via_table(x) ^ ttable.rotl_by_table(w[j - 13], 7) ^ w[j - 6];
//            }
//            // w'0..63
//            for (int j = 0; j < 64; ++j) wp[j] = w[j] ^ w[j + 4];
//
//            uint32_t a = state[0], b = state[1], c = state[2], d = state[3];
//            uint32_t e = state[4], f = state[5], g = state[6], h = state[7];
//            static constexpr uint32_t t0 = 0x79cc4519u;
//            static constexpr uint32_t t1 = 0x7a879d8au;
//            for (int j = 0; j < 64; ++j) {
//                uint32_t tj = (j <= 15) ? t0 : t1;
//                // rotl(tj, j) 使用普通 rotl（小常数），表查未覆盖所有 j
//                uint32_t ss1 = ttable.rotl_by_table(rotl32_u32(a, 12) + e + rotl32_u32(tj, static_cast<unsigned>(j)), 7);
//                uint32_t ss2 = ss1 ^ rotl32_u32(a, 12);
//                uint32_t tt1 = (ff(a, b, c, j) + d + ss2 + wp[j]) & 0xffffffffu;
//                uint32_t tt2 = (gg(e, f, g, j) + h + ss1 + w[j]) & 0xffffffffu;
//                d = c; c = ttable.rotl_by_table(b, 9); b = a; a = tt1;
//                h = g; g = ttable.rotl_by_table(f, 19); f = e; e = p0_via_table(tt2);
//            }
//            state[0] ^= a; state[1] ^= b; state[2] ^= c; state[3] ^= d;
//            state[4] ^= e; state[5] ^= f; state[6] ^= g; state[7] ^= h;
//        }
//
//        void update(const void* data, size_t len) {
//            const uint8_t* p = static_cast<const uint8_t*>(data);
//            total_bits += static_cast<uint64_t>(len) * 8ull;
//            if (buffer_size) {
//                size_t need = 64 - buffer_size;
//                if (len < need) { std::memcpy(buffer + buffer_size, p, len); buffer_size += len; return; }
//                std::memcpy(buffer + buffer_size, p, need); compress(state, buffer); p += need; len -= need; buffer_size = 0;
//            }
//            while (len >= 64) { compress(state, p); p += 64; len -= 64; }
//            if (len > 0) { std::memcpy(buffer, p, len); buffer_size = len; }
//        }
//
//        void final(uint8_t out[32]) {
//            const uint64_t msg_bits = total_bits;
//            uint8_t pad[64] = { 0 }; pad[0] = 0x80;
//            size_t pad_len = (buffer_size < 56) ? (56 - buffer_size) : (56 + 64 - buffer_size);
//            update(pad, pad_len);
//            uint8_t len_be[8]; store_be64(len_be, msg_bits); update(len_be, 8);
//            for (int i = 0; i < 8; ++i) store_be32(out + 4 * i, state[i]);
//            std::memset(buffer, 0, sizeof(buffer)); buffer_size = 0;
//        }
//    };
//
//    inline void digest(const void* data, size_t len, uint8_t out[32]) {
//        context ctx; ctx.update(data, len); ctx.final(out);
//    }
//    inline std::array<uint8_t, 32> digest(const std::vector<uint8_t>& v) { std::array<uint8_t, 32> out{}; digest(v.data(), v.size(), out.data()); return out; }
//    inline std::array<uint8_t, 32> digest(const std::string& s) { std::array<uint8_t, 32> out{}; digest(s.data(), s.size(), out.data()); return out; }
//    inline std::string to_hex(const uint8_t* d, size_t n, bool upper = true) { std::ostringstream oss; oss << std::hex << std::setfill('0') << (upper ? std::uppercase : std::nouppercase); for (size_t i = 0; i < n; ++i) oss << std::setw(2) << static_cast<unsigned>(d[i]); return oss.str(); }
//    inline std::string to_hex(const std::array<uint8_t, 32>& a, bool upper = true) { return to_hex(a.data(), a.size(), upper); }
//
//} // namespace sm3
//
//
//int main() {
//    const char* msg = "abc";
//    auto h = sm3::digest(std::string(msg));
//    std::string hex = sm3::to_hex(h);
//    std::cout << "sm3_ttable(\"abc\") =\n" << hex << "\n";
//    return 0;
//}

