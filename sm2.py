
import struct
import secrets
import binascii


p  = int("FFFFFFFEFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFF00000000FFFFFFFFFFFFFFFF", 16)
a  = int("FFFFFFFEFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFF00000000FFFFFFFFFFFFFFFC", 16)
b  = int("28E9FA9E9D9F5E344D5A9E4BCF6509A7F39789F515AB8F92DDBCBD414D940E93", 16)
gx = int("32C4AE2C1F1981195F9904466A39C9948FE30BBFF2660BE1715A4589334C74C7", 16)
gy = int("BC3736A2F4F6779C59BDCEE36B692153D0A9877CC62A474002DF32E52139F0A0", 16)
n  = int("FFFFFFFEFFFFFFFFFFFFFFFFFFFFFFFF7203DF6B21C6052B53BBF40939D54123", 16)


def inv_mod(x, m):
    """模逆（使用费马小定理）"""
    return pow(x, m-2, m)

def is_on_curve(P):
    """判断点是否在曲线上"""
    if P is None:
        return True
    x, y = P
    return (y*y - (x*x*x + a*x + b)) % p == 0

def point_add(P, Q):
    """曲线点加法 P + Q"""
    if P is None:
        return Q
    if Q is None:
        return P
    x1, y1 = P
    x2, y2 = Q
    # 若 x 相同且 y 相反，则和为无穷远点
    if x1 == x2 and (y1 + y2) % p == 0:
        return None
    if P != Q:
        lam = ((y2 - y1) * inv_mod(x2 - x1, p)) % p
    else:
        # 倍点运算
        lam = ((3 * x1 * x1 + a) * inv_mod(2 * y1, p)) % p
    x3 = (lam * lam - x1 - x2) % p
    y3 = (lam * (x1 - x3) - y1) % p
    return (x3, y3)

def scalar_mul(k, P):
    """标量乘法 k * P（左到右倍加法）"""
    if k % n == 0 or P is None:
        return None
    if k < 0:
        # 负标量转为正标量与负点
        return scalar_mul(-k, (P[0], (-P[1]) % p))
    R = None
    addend = P
    while k:
        if k & 1:
            R = point_add(R, addend)
        addend = point_add(addend, addend)
        k >>= 1
    return R



def _rol(x, n):
    """32 位循环左移"""
    return ((x << n) & 0xFFFFFFFF) | ((x & 0xFFFFFFFF) >> (32 - n))

def sm3_compress(V_i, B_i):
    """压缩函数：输入 8 个 32-bit 词的链值和 64 字节分组，输出新的链值"""
    W = []
    for j in range(16):
        W.append(struct.unpack(">I", B_i[4*j:4*j+4])[0])
    for j in range(16, 68):
        x = W[j-16] ^ W[j-9] ^ _rol(W[j-3], 15)
        # 按照标准 P1 的变换实现（等价写法）
        W.append(( ( (x & 0xFFFFFFFF) ^ _rol(x, 15) ^ _rol(x, 23) ) ) & 0xFFFFFFFF)
    W1 = [(W[j] ^ W[j+4]) & 0xFFFFFFFF for j in range(64)]

    A,B,C,D,E,F,G,H = V_i

    for j in range(64):
        if j <= 15:
            T = 0x79CC4519
            # FF 和 GG 在 0..15 是异或
            FF = lambda x,y,z: x ^ y ^ z
            GG = lambda x,y,z: x ^ y ^ z
        else:
            T = 0x7A879D8A
            FF = lambda x,y,z: (x & y) | (x & z) | (y & z)
            GG = lambda x,y,z: (x & y) | (~x & z)

        SS1 = _rol((_rol(A,12) + E + _rol(T, j % 32)) & 0xFFFFFFFF, 7)
        SS2 = SS1 ^ _rol(A,12)
        TT1 = (FF(A,B,C) + D + SS2 + W1[j]) & 0xFFFFFFFF
        TT2 = (GG(E,F,G) + H + SS1 + W[j]) & 0xFFFFFFFF
        D = C
        C = _rol(B,9)
        B = A
        A = TT1
        H = G
        G = _rol(F,19)
        F = E
        # P0 函数：x ^ (x <<< 9) ^ (x <<<17)
        E = ( (TT2 ^ _rol(TT2,9) ^ _rol(TT2,17)) ) & 0xFFFFFFFF

    V_j = [
        A ^ V_i[0],
        B ^ V_i[1],
        C ^ V_i[2],
        D ^ V_i[3],
        E ^ V_i[4],
        F ^ V_i[5],
        G ^ V_i[6],
        H ^ V_i[7],
    ]
    return V_j

def sm3_hash(data: bytes) -> bytes:
    """计算 SM3 摘要，返回 32 字节"""
    # 初始向量
    IV = [
        0x7380166F,
        0x4914B2B9,
        0x172442D7,
        0xDA8A0600,
        0xA96F30BC,
        0x163138AA,
        0xE38DEE4D,
        0xB0FB0E4E
    ]
    # 填充
    l = len(data) * 8
    data_padded = data + b'\x80'
    while ((len(data_padded) * 8) % 512) != 448:
        data_padded += b'\x00'
    data_padded += struct.pack(">Q", l)
    V = IV
    for i in range(0, len(data_padded), 64):
        chunk = data_padded[i:i+64]
        V = sm3_compress(V, chunk)
    digest = b''.join(struct.pack(">I", x) for x in V)
    return digest

def sm3_hex(data: bytes) -> str:
    """返回摘要的十六进制表示"""
    return binascii.hexlify(sm3_hash(data)).decode()


def int_to_bytes(x: int, length=None):
    """整数转定长字节（大端）"""
    if length is None:
        length = (x.bit_length() + 7) // 8
    return x.to_bytes(length, byteorder='big')

def bytes_to_int(b: bytes):
    """字节转整数（大端）"""
    return int.from_bytes(b, byteorder='big')

def ZA_for_id_and_pubkey(ID: bytes, pubkey):
    """
    计算用户标识 ID 与公钥对应的 ZA：
    ZA = SM3(ENTL || ID || a || b || gx || gy || xA || yA)
    ENTL 是 ID 的比特长度（16 位）
    """
    entl = len(ID) * 8
    z = struct.pack(">H", entl) + ID
    z += int_to_bytes(a, 32) + int_to_bytes(b, 32) + int_to_bytes(gx, 32) + int_to_bytes(gy, 32)
    xA, yA = pubkey
    z += int_to_bytes(xA, 32) + int_to_bytes(yA, 32)
    return sm3_hash(z)

def message_digest_with_Z(ID: bytes, pubkey, message: bytes):
    """计算 e = SM3(ZA || M)，返回字节摘要"""
    ZA = ZA_for_id_and_pubkey(ID, pubkey)
    return sm3_hash(ZA + message)


def generate_keypair():
    """生成 SM2 密钥对（私钥 d，公钥 P = dG）"""
    while True:
        d = secrets.randbelow(n-1) + 1
        if 1 <= d <= n-2:
            break
    P = scalar_mul(d, (gx, gy))
    assert is_on_curve(P)
    return d, P

def sign(message: bytes, ID: bytes, dA: int):
    """
    SM2 签名（返回整数对 r, s）
    按照标准签名流程，使用随机 k
    """
    PA = scalar_mul(dA, (gx, gy))
    e = bytes_to_int(message_digest_with_Z(ID, PA, message))
    while True:
        k = secrets.randbelow(n-1) + 1
        x1y1 = scalar_mul(k, (gx, gy))
        if x1y1 is None:
            continue
        x1 = x1y1[0]
        r = (e + x1) % n
        if r == 0 or r + k == n:
            continue
        # s = ((1 + d)^-1 * (k - r*d)) mod n
        inv = inv_mod((1 + dA) % n, n)
        s = (inv * (k - r * dA)) % n
        if s == 0:
            continue
        return r, s

def verify(message: bytes, ID: bytes, P_A, signature):
    """
    验证 SM2 签名（r, s）
    返回 True 或 False
    """
    r, s = signature
    if not (1 <= r <= n-1 and 1 <= s <= n-1):
        return False
    e = bytes_to_int(message_digest_with_Z(ID, P_A, message))
    t = (r + s) % n
    if t == 0:
        return False
    # 计算 (x1', y1') = sG + tP_A
    sG = scalar_mul(s, (gx, gy))
    tPA = scalar_mul(t, P_A)
    x1y1 = point_add(sG, tPA)
    if x1y1 is None:
        return False
    x1 = x1y1[0]
    R = (e + x1) % n
    return R == r


def hex_point(P):
    """返回非压缩公钥的十六进制表示（04||x||y）"""
    if P is None:
        return "INF"
    return "04" + binascii.hexlify(int_to_bytes(P[0],32)).decode() + binascii.hexlify(int_to_bytes(P[1],32)).decode()


def demo():
    print("SM2 基础演示")
    # 示例 ID 和消息
    ID = b"ALICE123@YOURS"
    M = b"message to be signed"
    print("正在生成密钥对...")
    dA, PA = generate_keypair()
    print("私钥 dA =", hex(dA))
    print("公钥 PA（未压缩十六进制） =", hex_point(PA))
    # 显示 ZA||M 的 SM3（十六进制）
    print("SM3(ZA || M) =", sm3_hex(ZA_for_id_and_pubkey(ID, PA) + M))
    sig = sign(M, ID, dA)
    print("签名 (r, s)：")
    print("r =", hex(sig[0]))
    print("s =", hex(sig[1]))
    ok = verify(M, ID, PA, sig)
    print("验签结果：", ok)

    # 验证消息被篡改的情况
    ok_tamper = verify(M + b'X', ID, PA, sig)
    print("对被篡改消息的验签（应为 False）：", ok_tamper)

if __name__ == "__main__":
    demo()
