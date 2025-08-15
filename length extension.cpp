//
//#include <cstdint>
//#include <cstring>
//#include <string>
//#include <array>
//#include <vector>
//#include <iostream>
//#include <iomanip>
//
//namespace sm3_impl {
//
//    static inline uint32_t rotl32(uint32_t x, unsigned n) {
//        n &= 31u;
//        return (n == 0u) ? x : ((x << n) | (x >> (32u - n)));
//    }
//    static inline uint32_t load_be32(const uint8_t* p) {
//        return (static_cast<uint32_t>(p[0]) << 24) |
//            (static_cast<uint32_t>(p[1]) << 16) |
//            (static_cast<uint32_t>(p[2]) << 8) |
//            (static_cast<uint32_t>(p[3]));
//    }
//    static inline void store_be32(uint8_t* p, uint32_t v) {
//        p[0] = static_cast<uint8_t>((v >> 24) & 0xFF);
//        p[1] = static_cast<uint8_t>((v >> 16) & 0xFF);
//        p[2] = static_cast<uint8_t>((v >> 8) & 0xFF);
//        p[3] = static_cast<uint8_t>((v) & 0xFF);
//    }
//    static inline void store_be64(uint8_t* p, uint64_t v) {
//        for (int i = 0; i < 8; ++i) p[7 - i] = static_cast<uint8_t>((v >> (i * 8)) & 0xFF);
//    }
//
//    static constexpr uint32_t IV[8] = {
//        0x7380166Fu, 0x4914B2B9u, 0x172442D7u, 0xDA8A0600u,
//        0xA96F30BCu, 0x163138AAu, 0xE38DEE4Du, 0xB0FB0E4Eu
//    };
//
//    // 布尔函数 FF
//    static inline uint32_t FF(uint32_t x, uint32_t y, uint32_t z, int j) {
//        return (j >= 0 && j <= 15) ? (x ^ y ^ z) : ((x & y) | (x & z) | (y & z));
//    }
//    // 布尔函数 GG
//    static inline uint32_t GG(uint32_t x, uint32_t y, uint32_t z, int j) {
//        return (j >= 0 && j <= 15) ? (x ^ y ^ z) : ((x & y) | ((~x) & z));
//    }
//    // 置换函数 P0
//    static inline uint32_t P0(uint32_t x) { return x ^ rotl32(x, 9) ^ rotl32(x, 17); }
//    // 置换函数 P1
//    static inline uint32_t P1(uint32_t x) { return x ^ rotl32(x, 15) ^ rotl32(x, 23); }
//
//    struct Context {
//        uint64_t total_bits;    // 已处理的消息位数（不包括填充）
//        uint32_t state[8];      // 内部状态寄存器
//        uint8_t buffer[64];     // 缓冲区，用于存储未满 64 字节的数据
//        size_t buffer_size;     // 当前缓冲区有效字节数
//
//        Context() { init(); }
//        void init() {
//            total_bits = 0;
//            buffer_size = 0;
//            std::memcpy(state, IV, sizeof(IV));
//        }
//
//        // 压缩函数 compress，处理单个 64 字节数据块
//        static void compress(uint32_t st[8], const uint8_t block[64]) {
//            uint32_t W[68];
//            uint32_t Wp[64];
//            for (int j = 0; j < 16; ++j) W[j] = load_be32(block + 4 * j);
//            for (int j = 16; j <= 67; ++j) {
//                uint32_t x = W[j - 16] ^ W[j - 9] ^ rotl32(W[j - 3], 15);
//                W[j] = P1(x) ^ rotl32(W[j - 13], 7) ^ W[j - 6];
//            }
//            for (int j = 0; j < 64; ++j) Wp[j] = W[j] ^ W[j + 4];
//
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
//            for (int i = 0; i < 8; ++i) st[i] ^= (i == 0 ? A : i == 1 ? B : i == 2 ? C : i == 3 ? D : i == 4 ? E : i == 5 ? F : i == 6 ? G : H);
//        }
//
//        // 更新消息，处理任意长度数据
//        void update(const void* data, size_t len) {
//            const uint8_t* p = static_cast<const uint8_t*>(data);
//            total_bits += static_cast<uint64_t>(len) * 8ull;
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
//                    p += need; len -= need; buffer_size = 0;
//                }
//            }
//            while (len >= 64) {
//                compress(state, p);
//                p += 64; len -= 64;
//            }
//            if (len > 0) {
//                std::memcpy(buffer, p, len);
//                buffer_size = len;
//            }
//        }
//
//        // 计算最终摘要，添加填充和消息长度
//        void final(uint8_t out[32]) {
//            const uint64_t msg_bits = total_bits;
//            uint8_t pad[64] = { 0 };
//            pad[0] = 0x80;
//            size_t pad_len = (buffer_size < 56) ? (56 - buffer_size) : (56 + 64 - buffer_size);
//            update(pad, pad_len);
//            uint8_t len_be[8]; store_be64(len_be, msg_bits);
//            update(len_be, 8);
//            for (int i = 0; i < 8; ++i) store_be32(out + 4 * i, state[i]);
//            std::memset(buffer, 0, sizeof(buffer));
//            buffer_size = 0;
//        }
//    };
//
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
//} // namespace sm3_impl
//
//// 将摘要 32 字节转换为 8 个 uint32_t 内部状态
//static void digest_to_state(const uint8_t digest[32], uint32_t state_out[8]) {
//    for (int i = 0; i < 8; ++i) {
//        state_out[i] = (static_cast<uint32_t>(digest[4 * i + 0]) << 24) |
//            (static_cast<uint32_t>(digest[4 * i + 1]) << 16) |
//            (static_cast<uint32_t>(digest[4 * i + 2]) << 8) |
//            (static_cast<uint32_t>(digest[4 * i + 3]));
//    }
//}
//
//// 生成给定消息长度 msg_len_bytes 的填充 bytes（0x80 + 0..0 + 64-bit BE 长度）
//static std::vector<uint8_t> sm3_padding_for_len(size_t msg_len_bytes) {
//    uint64_t msg_bits = static_cast<uint64_t>(msg_len_bytes) * 8ull;
//    size_t mod = msg_len_bytes % 64;
//    size_t pad_len = (mod < 56) ? (56 - mod) : (56 + 64 - mod);
//    std::vector<uint8_t> pad;
//    pad.reserve(pad_len + 8);
//    pad.push_back(0x80);
//    for (size_t i = 1; i < pad_len; ++i) pad.push_back(0x00);
//    uint8_t len_be[8];
//    for (int i = 0; i < 8; ++i) len_be[7 - i] = static_cast<uint8_t>((msg_bits >> (i * 8)) & 0xFF);
//    for (int i = 0; i < 8; ++i) pad.push_back(len_be[i]);
//    return pad;
//}
//
//// 二进制数组转十六进制字符串
//static std::string to_hexstr(const uint8_t* d, size_t n) {
//    static const char* hex = "0123456789ABCDEF";
//    std::string s; s.reserve(n * 2);
//    for (size_t i = 0;i < n;++i) {
//        s.push_back(hex[(d[i] >> 4) & 0xF]);
//        s.push_back(hex[d[i] & 0xF]);
//    }
//    return s;
//}
//
//// 十六进制字符串转字节数组
//static std::vector<uint8_t> hexstr_to_bytes(const std::string& hex) {
//    std::vector<uint8_t> out;
//    if (hex.size() % 2) return out;
//    out.reserve(hex.size() / 2);
//    for (size_t i = 0;i < hex.size(); i += 2) {
//        auto hi = hex[i], lo = hex[i + 1];
//        auto val = (uint8_t)((std::isdigit(hi) ? hi - '0' : std::toupper(hi) - 'A' + 10) << 4 |
//            (std::isdigit(lo) ? lo - '0' : std::toupper(lo) - 'A' + 10));
//        out.push_back(val);
//    }
//    return out;
//}
//
//// 核心函数：长度延展攻击
//static std::array<uint8_t, 32> sm3_length_extension_from_digest(const uint8_t orig_digest[32],
//    size_t orig_msg_len_bytes,
//    const std::vector<uint8_t>& extra) {
//    uint32_t state[8];
//    digest_to_state(orig_digest, state);
//
//    std::vector<uint8_t> pad = sm3_padding_for_len(orig_msg_len_bytes);
//    size_t total_processed_bytes = orig_msg_len_bytes + pad.size();
//    uint64_t total_bits_after_pad = static_cast<uint64_t>(total_processed_bytes) * 8ull;
//
//    sm3_impl::Context ctx;
//    for (int i = 0;i < 8;++i) ctx.state[i] = state[i];
//    ctx.buffer_size = 0;
//    ctx.total_bits = total_bits_after_pad;
//
//    if (!extra.empty()) ctx.update(extra.data(), extra.size());
//
//    std::array<uint8_t, 32> out{};
//    ctx.final(out.data());
//    return out;
//}
//
//// 用已知原始消息验证长度延展攻击
//static std::array<uint8_t, 32> sm3_hash_of_message_with_extra(const std::vector<uint8_t>& original,
//    const std::vector<uint8_t>& extra) {
//    std::vector<uint8_t> forged;
//    forged.reserve(original.size() + 128 + extra.size());
//    forged.insert(forged.end(), original.begin(), original.end());
//    auto pad = sm3_padding_for_len(original.size());
//    forged.insert(forged.end(), pad.begin(), pad.end());
//    forged.insert(forged.end(), extra.begin(), extra.end());
//    std::array<uint8_t, 32> out{};
//    sm3_impl::digest(forged.data(), forged.size(), out.data());
//    return out;
//}
//
//
//int main() {
//    // 原始消息（攻击者在真实场景下不知道）
//    std::string original_str = "comment1=cooking%20MCs;userdata=foo;comment2=%20like%20a%20pound%20of%20bacon";
//    std::vector<uint8_t> original(original_str.begin(), original_str.end());
//
//    // 攻击者选择的要追加数据
//    std::string extra_str = ";admin=true";
//    std::vector<uint8_t> extra(extra_str.begin(), extra_str.end());
//
//    // 计算原始摘要（受害者可能会公开）
//    std::array<uint8_t, 32> orig_digest = sm3_impl::digest(original_str);
//
//    std::cout << "原始消息长度（字节）: " << original.size() << "\n";
//    std::cout << "原始摘要: " << to_hexstr(orig_digest.data(), 32) << "\n\n";
//
//    // ---- 攻击场景：攻击者知道 orig_digest 并猜测原始长度 ----
//    size_t guessed_len = original.size(); // 这里直接使用正确长度
//    auto forged_digest = sm3_length_extension_from_digest(orig_digest.data(), guessed_len, extra);
//
//    // 构造伪造消息 original || padding || extra（攻击者实际不需要原始内容）
//    auto pad = sm3_padding_for_len(guessed_len);
//    std::vector<uint8_t> forged_message;
//    forged_message.insert(forged_message.end(), original.begin(), original.end());
//    forged_message.insert(forged_message.end(), pad.begin(), pad.end());
//    forged_message.insert(forged_message.end(), extra.begin(), extra.end());
//
//    // 验证：直接计算完整消息的哈希
//    auto verify_digest = sm3_impl::digest(std::string((char*)forged_message.data(), forged_message.size()));
//
//    std::cout << "攻击者伪造摘要:\n  " << to_hexstr(forged_digest.data(), 32) << "\n\n";
//    std::cout << "直接计算原始||填充||追加数据摘要:\n  " << to_hexstr(verify_digest.data(), 32) << "\n\n";
//
//    if (forged_digest == verify_digest) {
//        std::cout << "成功：长度延展伪造摘要与直接哈希匹配。\n";
//    }
//    else {
//        std::cout << "失败：摘要不匹配。\n";
//    }
//
//   
//    std::cout << "\n--- 尝试错误的猜测长度 ---\n";
//    for (int delta = -2; delta <= 2; ++delta) {
//        size_t guess = (delta < 0 && static_cast<int>(original.size()) + delta < 0) ? 0 : original.size() + delta;
//        auto forged_digest2 = sm3_length_extension_from_digest(orig_digest.data(), guess, extra);
//        auto pad2 = sm3_padding_for_len(guess);
//        std::vector<uint8_t> forged2;
//        forged2.insert(forged2.end(), original.begin(), original.end());
//        forged2.insert(forged2.end(), pad2.begin(), pad2.end());
//        forged2.insert(forged2.end(), extra.begin(), extra.end());
//        auto verify2 = sm3_impl::digest(std::string((char*)forged2.data(), forged2.size()));
//        bool ok = (forged_digest2 == verify2);
//        std::cout << "guess_len=" << guess << " -> 匹配? " << (ok ? "是" : "否") << "\n";
//    }
//
//    return 0;
//}
