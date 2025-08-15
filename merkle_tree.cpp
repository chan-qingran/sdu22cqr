

#include <iostream>
#include <vector>
#include <string>
#include <array>
#include <cstdint>
#include <cstring>
#include <sstream>
#include <iomanip>
#include <algorithm>

// ================= SM3 实现（自包含） =================
namespace sm3 {
    // 32 位循环左移
    static inline uint32_t rotl32(uint32_t x, unsigned n) {
        n &= 31u;
        return (n == 0u) ? x : ((x << n) | (x >> (32u - n)));
    }

    // 大端读 32
    static inline uint32_t load_be32(const uint8_t* p) {
        return (static_cast<uint32_t>(p[0]) << 24) |
            (static_cast<uint32_t>(p[1]) << 16) |
            (static_cast<uint32_t>(p[2]) << 8) |
            (static_cast<uint32_t>(p[3]));
    }

    // 写入大端 32
    static inline void store_be32(uint8_t* p, uint32_t v) {
        p[0] = static_cast<uint8_t>((v >> 24) & 0xFF);
        p[1] = static_cast<uint8_t>((v >> 16) & 0xFF);
        p[2] = static_cast<uint8_t>((v >> 8) & 0xFF);
        p[3] = static_cast<uint8_t>((v) & 0xFF);
    }

    // 写入大端 64
    static inline void store_be64(uint8_t* p, uint64_t v) {
        for (int i = 0; i < 8; ++i) p[7 - i] = static_cast<uint8_t>((v >> (i * 8)) & 0xFF);
    }

    static constexpr uint32_t IV[8] = {
        0x7380166Fu, 0x4914B2B9u, 0x172442D7u, 0xDA8A0600u,
        0xA96F30BCu, 0x163138AAu, 0xE38DEE4Du, 0xB0FB0E4Eu
    };

    struct Context {
        uint64_t total_bits = 0;
        uint32_t state[8];
        uint8_t buffer[64];
        size_t buffer_size = 0;

        Context() { init(); }
        void init() { total_bits = 0; buffer_size = 0; std::memcpy(state, IV, sizeof(IV)); }

        static inline uint32_t FF(uint32_t x, uint32_t y, uint32_t z, int j) {
            return (j <= 15) ? (x ^ y ^ z) : ((x & y) | (x & z) | (y & z));
        }
        static inline uint32_t GG(uint32_t x, uint32_t y, uint32_t z, int j) {
            return (j <= 15) ? (x ^ y ^ z) : ((x & y) | ((~x) & z));
        }
        static inline uint32_t P0(uint32_t x) { return x ^ rotl32(x, 9) ^ rotl32(x, 17); }
        static inline uint32_t P1(uint32_t x) { return x ^ rotl32(x, 15) ^ rotl32(x, 23); }

        void compress(uint32_t st[8], const uint8_t block[64]) {
            uint32_t W[68], Wp[64];
            for (int j = 0; j < 16; ++j) W[j] = load_be32(block + 4 * j);
            for (int j = 16; j <= 67; ++j) {
                uint32_t x = W[j - 16] ^ W[j - 9] ^ rotl32(W[j - 3], 15);
                W[j] = P1(x) ^ rotl32(W[j - 13], 7) ^ W[j - 6];
            }
            for (int j = 0; j < 64; ++j) Wp[j] = W[j] ^ W[j + 4];

            uint32_t A = st[0], B = st[1], C = st[2], D = st[3];
            uint32_t E = st[4], F = st[5], G = st[6], H = st[7];

            static constexpr uint32_t T0 = 0x79CC4519u;
            static constexpr uint32_t T1 = 0x7A879D8Au;

            for (int j = 0; j < 64; ++j) {
                uint32_t Tj = (j <= 15) ? T0 : T1;
                uint32_t SS1 = rotl32((rotl32(A, 12) + E + rotl32(Tj, static_cast<unsigned>(j))) & 0xFFFFFFFFu, 7);
                uint32_t SS2 = SS1 ^ rotl32(A, 12);
                uint32_t TT1 = (FF(A, B, C, j) + D + SS2 + Wp[j]) & 0xFFFFFFFFu;
                uint32_t TT2 = (GG(E, F, G, j) + H + SS1 + W[j]) & 0xFFFFFFFFu;
                D = C; C = rotl32(B, 9); B = A; A = TT1;
                H = G; G = rotl32(F, 19); F = E; E = P0(TT2);
            }

            st[0] ^= A; st[1] ^= B; st[2] ^= C; st[3] ^= D;
            st[4] ^= E; st[5] ^= F; st[6] ^= G; st[7] ^= H;
        }

        void update(const void* data, size_t len) {
            const uint8_t* p = static_cast<const uint8_t*>(data);
            total_bits += static_cast<uint64_t>(len) * 8ull;
            if (buffer_size) {
                size_t need = 64 - buffer_size;
                if (len < need) {
                    std::memcpy(buffer + buffer_size, p, len);
                    buffer_size += len;
                    return;
                }
                else {
                    std::memcpy(buffer + buffer_size, p, need);
                    compress(state, buffer);
                    p += need; len -= need; buffer_size = 0;
                }
            }
            while (len >= 64) {
                compress(state, p);
                p += 64; len -= 64;
            }
            if (len > 0) {
                std::memcpy(buffer, p, len);
                buffer_size = len;
            }
        }

        void final(uint8_t out[32]) {
            const uint64_t msg_bits = total_bits;
            uint8_t pad[64] = { 0 };
            pad[0] = 0x80;
            size_t pad_len = (buffer_size < 56) ? (56 - buffer_size) : (56 + 64 - buffer_size);
            update(pad, pad_len);
            uint8_t len_be[8];
            store_be64(len_be, msg_bits);
            update(len_be, 8);
            for (int i = 0; i < 8; ++i) store_be32(out + 4 * i, state[i]);
            buffer_size = 0;
            std::memset(buffer, 0, sizeof(buffer));
        }
    };

    // 一次性接口：对字符串求哈希，返回 32 字节数组
    inline std::array<uint8_t, 32> digest(const std::string& s) {
        std::array<uint8_t, 32> out{};
        Context ctx;
        ctx.update(s.data(), s.size());
        ctx.final(out.data());
        return out;
    }

    // 十六进制输出（用于打印）
    inline std::string to_hex(const std::array<uint8_t, 32>& a) {
        std::ostringstream oss;
        oss << std::hex << std::setfill('0') << std::uppercase;
        for (auto b : a) oss << std::setw(2) << static_cast<unsigned>(b);
        return oss.str();
    }
} // namespace sm3

// ================= Merkle Tree (RFC6962 风格) =================

// 证明元素，含哈希和兄弟是否在左侧的标志
struct ProofElem {
    std::array<uint8_t, 32> hash;
    bool is_left; // true 表示兄弟在左侧
};

// Merkle 树类：使用 level-by-level 存储哈希，方便构造证明
class MerkleTree {
public:
    // 构造函数，输入叶子原始数据（每个 string 表示 leaf 的字节内容）
    MerkleTree(const std::vector<std::string>& leaves_data) {
        build_levels(leaves_data);
    }

    // 返回根哈希
    std::array<uint8_t, 32> root_hash() const {
        if (levels.empty() || levels.back().empty()) return std::array<uint8_t, 32>{};
        return levels.back()[0];
    }

    // 返回叶子数量
    size_t leaf_count() const {
        if (levels.empty()) return 0;
        return levels[0].size();
    }

    // 生成存在性证明：返回 ProofElem 向量（从叶子层到根，顺序为 leaf-level first）
    std::vector<ProofElem> get_inclusion_proof(size_t leaf_index) const {
        std::vector<ProofElem> proof;
        size_t n = leaf_count();
        if (leaf_index >= n) return proof; // 越界返回空
        size_t idx = leaf_index;
        for (size_t level = 0; level + 1 < levels.size(); ++level) {
            const auto& layer = levels[level];
            size_t sibling_idx = (idx % 2 == 0) ? (idx + 1) : (idx - 1);
            if (sibling_idx < layer.size()) {
                ProofElem e;
                e.hash = layer[sibling_idx];
                e.is_left = (sibling_idx < idx);
                proof.push_back(e);
            }
            else {
                // 没有兄弟（奇数个且为最后一个），在本实现中父节点直接提升，这一层不增加证明元素
            }
            idx /= 2; // 上到父节点的索引
        }
        return proof;
    }

    // 生成不存在性证明：返回 (left_proof, right_proof)
    // left_proof 对应左邻居 index-1，right_proof 对应右邻居 index
    std::pair<std::vector<ProofElem>, std::vector<ProofElem>> get_non_inclusion_proof(size_t index) const {
        std::vector<ProofElem> left_proof, right_proof;
        size_t n = leaf_count();
        // 右邻居为 index（如果存在）
        if (index < n) right_proof = get_inclusion_proof(index);
        // 左邻居为 index-1（如果存在）
        if (index > 0 && index - 1 < n) left_proof = get_inclusion_proof(index - 1);
        return { left_proof, right_proof };
    }

    // ============ 验证函数 ============

    // 计算叶子哈希（RFC6962: LeafHash = H(0x00 || leaf)）
    static std::array<uint8_t, 32> leaf_hash(const std::string& leaf_data) {
        std::string buf = std::string(1, 0x00) + leaf_data;
        return sm3::digest(buf);
    }

    // 计算节点哈希（RFC6962: NodeHash = H(0x01 || left || right)）
    static std::array<uint8_t, 32> node_hash(const std::array<uint8_t, 32>& left, const std::array<uint8_t, 32>& right) {
        std::string buf;
        buf.reserve(1 + 32 + 32);
        buf.push_back(0x01);
        buf.append(reinterpret_cast<const char*>(left.data()), 32);
        buf.append(reinterpret_cast<const char*>(right.data()), 32);
        return sm3::digest(buf);
    }

    // 根据 leaf_hash、proof 和 leaf_index 重建根哈希（proof 从叶子层到根）
    static std::array<uint8_t, 32> compute_root_from_proof(const std::array<uint8_t, 32>& leaf_hash_val,
        const std::vector<ProofElem>& proof,
        size_t leaf_index) {
        std::array<uint8_t, 32> h = leaf_hash_val;
        size_t idx = leaf_index;
        for (const auto& e : proof) {
            if (e.is_left) {
                // 兄弟在左：h = H(sib || h)
                h = node_hash(e.hash, h);
            }
            else {
                // 兄弟在右：h = H(h || sib)
                h = node_hash(h, e.hash);
            }
            idx /= 2;
        }
        return h;
    }

    // 验证存在性证明：给定 root、leaf 原始数据、proof、leaf_index，返回是否一致
    static bool verify_inclusion(const std::array<uint8_t, 32>& root_hash,
        const std::string& leaf_data,
        const std::vector<ProofElem>& proof,
        size_t leaf_index) {
        auto lh = leaf_hash(leaf_data);
        auto recomputed = compute_root_from_proof(lh, proof, leaf_index);
        return recomputed == root_hash;
    }

    // 验证不存在性（基于左右邻居证明的实用判定）
    // 逻辑：如果 index >= n 且验证了最后一个叶子的 proof，则 index 超出范围 -> 不存在
    //       如果 index < n：
    //         - 若右邻居存在并验证成功且 right_index == index，则说明该位置已被占用 -> 不存在性 false
    //         - 若左邻居和右邻居都存在且 left_index + 1 == right_index，则 index 被占用 -> false
    //         - 否则可以判定存在间隙 -> 返回 true（表示不存在）
    static bool verify_non_inclusion(const std::array<uint8_t, 32>& root_hash,
        size_t index,
        const std::vector<ProofElem>& left_proof, size_t left_index,
        const std::string& left_leaf_data,
        const std::vector<ProofElem>& right_proof, size_t right_index,
        const std::string& right_leaf_data,
        size_t tree_size) {
        if (tree_size == 0) return true;
        if (index >= tree_size) {
            // 验证最后一个叶子的存在性证明（任一邻居指向最后一叶）
            if (!left_proof.empty() && left_index == tree_size - 1) {
                if (verify_inclusion(root_hash, left_leaf_data, left_proof, left_index)) return true;
            }
            if (!right_proof.empty() && right_index == tree_size - 1) {
                if (verify_inclusion(root_hash, right_leaf_data, right_proof, right_index)) return true;
            }
            // 不能证明则返回 false
            return false;
        }

        // index < tree_size
        bool left_ok = false, right_ok = false;
        if (!left_proof.empty()) {
            left_ok = verify_inclusion(root_hash, left_leaf_data, left_proof, left_index);
        }
        if (!right_proof.empty()) {
            right_ok = verify_inclusion(root_hash, right_leaf_data, right_proof, right_index);
        }

        if (left_ok && right_ok) {
            // 两边邻居都存在，若索引连续则位置被占用
            if (left_index + 1 == right_index) return false; // 被占用
            else return true; // 有间隙，存在性为 false -> non-inclusion true
        }
        if (left_ok && !right_ok) {
            // 只有左邻居存在并且 left_index < index，则 index 处可能不存在
            if (left_index < index) return true;
        }
        if (!left_ok && right_ok) {
            if (right_index > index) return true;
        }
        // 其他不确定情况返回 false（无法证明不存在）
        return false;
    }

private:
    std::vector<std::vector<std::array<uint8_t, 32>>> levels; // levels[0] = leaves, levels[last] = root

    // 根据输入叶子构建 levels
    void build_levels(const std::vector<std::string>& leaves_data) {
        levels.clear();
        // 生成叶子层（LeafHash = H(0x00 || leaf)）
        std::vector<std::array<uint8_t, 32>> layer;
        layer.reserve(leaves_data.size());
        for (const auto& s : leaves_data) {
            layer.push_back(leaf_hash(s));
        }
        if (layer.empty()) {
            levels.push_back(layer);
            return;
        }
        levels.push_back(layer);
        // 逐层构造父层
        while (levels.back().size() > 1) {
            const auto& cur = levels.back();
            std::vector<std::array<uint8_t, 32>> next;
            next.reserve((cur.size() + 1) / 2);
            for (size_t i = 0; i < cur.size(); i += 2) {
                if (i + 1 < cur.size()) {
                    next.push_back(node_hash(cur[i], cur[i + 1]));
                }
                else {
                    // 奇数个时，直接提升（与之前实现行为一致）
                    next.push_back(cur[i]);
                }
            }
            levels.push_back(std::move(next));
        }
    }
};

// 辅助：十六进制输出
static std::string to_hexstr(const std::array<uint8_t, 32>& a) {
    std::ostringstream oss;
    oss << std::hex << std::setfill('0') << std::uppercase;
    for (auto b : a) oss << std::setw(2) << static_cast<unsigned>(b);
    return oss.str();
}

// ================ 主函数（演示） ================
int main() {
    // 生成 100000 个叶子数据（示例）
    std::vector<std::string> leaves;
    leaves.reserve(100000);
    for (int i = 0; i < 100000; ++i) leaves.push_back("leaf" + std::to_string(i));

    // 构建 Merkle 树
    MerkleTree tree(leaves);

    // 打印根哈希
    auto root = tree.root_hash();
    std::cout << "Merkle 根哈希: " << to_hexstr(root) << "\n";

    // 测试存在性证明
    size_t idx = 12345;
    auto proof = tree.get_inclusion_proof(idx);
    std::cout << "叶子 " << idx << " 的存在性证明长度 = " << proof.size() << "\n";

    bool ok = MerkleTree::verify_inclusion(root, "leaf" + std::to_string(idx), proof, idx);
    std::cout << "存在性验证结果: " << (ok ? "正确" : "错误") << "\n";

    // 测试不存在性证明（越界）
    size_t non_idx = 200000;
    auto non_proofs = tree.get_non_inclusion_proof(non_idx);
    auto& left_proof = non_proofs.first;
    auto& right_proof = non_proofs.second;
    std::cout << "不存在叶子 " << non_idx << " 左右证明长度 = " << left_proof.size() << " / " << right_proof.size() << "\n";

    bool non_ok = false;
    size_t n = tree.leaf_count();
    if (!left_proof.empty()) {
        size_t left_index = (non_idx == 0) ? 0 : (non_idx - 1);
        std::string left_data = "leaf" + std::to_string(left_index);
        bool left_valid = MerkleTree::verify_inclusion(root, left_data, left_proof, left_index);
        std::cout << "左邻居验证: index=" << left_index << " 结果=" << (left_valid ? "正确" : "错误") << "\n";
        if (left_valid && non_idx > left_index) non_ok = true;
    }
    if (!right_proof.empty()) {
        size_t right_index = non_idx;
        std::string right_data = "leaf" + std::to_string(right_index);
        bool right_valid = MerkleTree::verify_inclusion(root, right_data, right_proof, right_index);
        std::cout << "右邻居验证: index=" << right_index << " 结果=" << (right_valid ? "正确" : "错误") << "\n";
        if (right_valid && right_index > non_idx) non_ok = true;
    }
    if (left_proof.empty() && right_proof.empty()) {
        if (n > 0 && non_idx > n - 1) non_ok = true;
    }
    std::cout << "不存在性简单判定结果 (基于邻居或越界规则): " << (non_ok ? "成立" : "无法证明/不成立") << "\n";

    return 0;
}
