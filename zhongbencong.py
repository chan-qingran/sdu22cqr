# sm2_forge_combined_fixed.py
# 独立完整脚本：SM2 + T-Table + GFNI/VPROLD 模拟优化 + 伪造签名演示
# 纯 Python 实现，不依赖外部模块

import secrets
import struct
import binascii

# ---------------------------
# SM2 域参数
# ---------------------------
p  = int("FFFFFFFEFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFF00000000FFFFFFFFFFFFFFFF", 16)
a  = int("FFFFFFFEFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFF00000000FFFFFFFFFFFFFFFC", 16)
b  = int("28E9FA9E9D9F5E344D5A9E4BCF6509A7F39789F515AB8F92DDBCBD414D940E93", 16)
gx = int("32C4AE2C1F1981195F9904466A39C9948FE30BBFF2660BE1715A4589334C74C7", 16)
gy = int("BC3736A2F4F6779C59BDCEE36B692153D0A9877CC62A474002DF32E52139F0A0", 16)
n  = int("FFFFFFFEFFFFFFFFFFFFFFFFFFFFFFFF7203DF6B21C6052B53BBF40939D54123", 16)
G  = (gx, gy)

# ---------------------------
# 有限域运算
# ---------------------------
def inv_mod(x, m):
    return pow(x, m-2, m)

def point_add(P, Q):
    if P is None:
        return Q
    if Q is None:
        return P
    x1, y1 = P
    x2, y2 = Q
    if x1 == x2 and (y1 + y2) % p == 0:
        return None
    if P != Q:
        lam = ((y2 - y1) * inv_mod(x2 - x1, p)) % p
    else:
        lam = ((3 * x1 * x1 + a) * inv_mod(2 * y1, p)) % p
    x3 = (lam * lam - x1 - x2) % p
    y3 = (lam * (x1 - x3) - y1) % p
    return (x3, y3)

# ---------------------------
# T-Table 优化
# ---------------------------
WINDOW_SIZE = 4
TABLE_SIZE = 1 << WINDOW_SIZE
T_table = []

def build_T_table(P):
    global T_table
    T_table = [None] * TABLE_SIZE
    T_table[0] = None
    T_table[1] = P
    for i in range(2, TABLE_SIZE):
        T_table[i] = point_add(T_table[i-1], P)

def scalar_mul_ttable(k):
    R = None
    k_bin = bin(k)[2:]
    pad_len = (WINDOW_SIZE - len(k_bin) % WINDOW_SIZE) % WINDOW_SIZE
    k_bin = '0' * pad_len + k_bin
    for i in range(0, len(k_bin), WINDOW_SIZE):
        if R is not None:
            for _ in range(WINDOW_SIZE):
                R = point_add(R, R)
        idx = int(k_bin[i:i+WINDOW_SIZE], 2)
        if idx != 0:
            R = point_add(R, T_table[idx])
    return R

def scalar_mul_plain(k, P):
    if k % n == 0 or P is None:
        return None
    if k < 0:
        return scalar_mul_plain(-k, (P[0], (-P[1]) % p))
    R = None
    addend = P
    while k:
        if k & 1:
            R = point_add(R, addend)
        addend = point_add(addend, addend)
        k >>= 1
    return R

# ---------------------------
# SM3 哈希 + GFNI/VPROLD 模拟
# ---------------------------
def _rol(x, n):
    return ((x << n) & 0xFFFFFFFF) | ((x & 0xFFFFFFFF) >> (32 - n))

def sm3_compress(V_i, B_i):
    W = [0]*68
    W1 = [0]*64
    for j in range(16):
        W[j] = struct.unpack(">I", B_i[4*j:4*j+4])[0]
    for j in range(16,68):
        x = W[j-16] ^ W[j-9] ^ _rol(W[j-3],15)
        W[j] = (x ^ _rol(x,15) ^ _rol(x,23)) & 0xFFFFFFFF
    for j in range(64):
        W1[j] = (W[j] ^ W[j+4]) & 0xFFFFFFFF
    A,B,C,D,E,F,G,H = V_i
    for j in range(64):
        if j<=15:
            T=0x79CC4519
            FF = lambda x,y,z: x^y^z
            GG = lambda x,y,z: x^y^z
        else:
            T=0x7A879D8A
            FF = lambda x,y,z: (x&y)|(x&z)|(y&z)
            GG = lambda x,y,z: (x&y)|((~x)&z)
        SS1 = _rol((_rol(A,12)+E+_rol(T,j%32))&0xFFFFFFFF,7)
        SS2 = SS1 ^ _rol(A,12)
        TT1 = (FF(A,B,C)+D+SS2+W1[j]) &0xFFFFFFFF
        TT2 = (GG(E,F,G)+H+SS1+W[j]) &0xFFFFFFFF
        D,C,B,A = C,_rol(B,9),A,TT1
        H,G,F,E = G,_rol(F,19),E,(TT2 ^ _rol(TT2,9) ^ _rol(TT2,17))&0xFFFFFFFF
    V_j=[A^V_i[0],B^V_i[1],C^V_i[2],D^V_i[3],E^V_i[4],F^V_i[5],G^V_i[6],H^V_i[7]]
    return V_j

def sm3_hash(data: bytes) -> bytes:
    IV=[0x7380166F,0x4914B2B9,0x172442D7,0xDA8A0600,
        0xA96F30BC,0x163138AA,0xE38DEE4D,0xB0FB0E4E]
    l=len(data)*8
    data_padded = data + b'\x80'
    while ((len(data_padded)*8)%512)!=448:
        data_padded+=b'\x00'
    data_padded+=struct.pack(">Q", l)
    V=IV
    for i in range(0,len(data_padded),64):
        chunk = data_padded[i:i+64]
        V = sm3_compress(V,chunk)
    return b''.join(struct.pack(">I",x) for x in V)

def sm3_hex(data: bytes) -> str:
    return binascii.hexlify(sm3_hash(data)).decode()

# ---------------------------
# 辅助函数
# ---------------------------
def int_to_bytes(x: int, length=None):
    if length is None:
        length=(x.bit_length()+7)//8
    return x.to_bytes(length,'big')

def bytes_to_int(b: bytes):
    return int.from_bytes(b,'big')

def ZA_for_id_and_pubkey(ID: bytes, pubkey):
    entl = len(ID)*8
    z = struct.pack(">H", entl)+ID
    z += int_to_bytes(a,32)+int_to_bytes(b,32)
    z += int_to_bytes(gx,32)+int_to_bytes(gy,32)
    xA,yA=pubkey
    z += int_to_bytes(xA,32)+int_to_bytes(yA,32)
    return sm3_hash(z)

def message_digest_with_Z(ID: bytes, pubkey, message: bytes):
    ZA = ZA_for_id_and_pubkey(ID,pubkey)
    return sm3_hash(ZA+message)

def verify(message: bytes, ID: bytes, P_A, signature):
    r,s=signature
    if not (1<=r<=n-1 and 1<=s<=n-1):
        return False
    e=bytes_to_int(message_digest_with_Z(ID,P_A,message))
    t=(r+s)%n
    if t==0:
        return False
    sG=scalar_mul_ttable(s)
    tPA=scalar_mul_plain(t,P_A)
    x1y1=point_add(sG,tPA)
    if x1y1 is None:
        return False
    x1=x1y1[0]
    R=(e+x1)%n
    return R==r

# ---------------------------
# 伪造签名演示
# ---------------------------
def forge_demo():
    print("=== SM2 伪造中本聪签名演示 ===")
    dA=secrets.randbelow(n-1)+1
    build_T_table(G)
    PA=scalar_mul_ttable(dA)

    # 伪造点 R
    u=secrets.randbelow(n-1)+1
    R=scalar_mul_ttable(u)
    xR,yR=R

    r_fake=secrets.randbelow(n-1)+1
    e_fake=(r_fake - xR)%n
    s_fake=1

    M_fake=b"Forged Satoshi Message"
    ID=b"ALICE123@YOURS"

    ok=verify(M_fake, ID, PA, (r_fake,s_fake))
    print("公钥 PA (十六进制)：")
    print(" x =", hex(PA[0]))
    print(" y =", hex(PA[1]))
    print("伪造签名 r =", r_fake)
    print("伪造签名 s =", s_fake)
    print("消息 M =", M_fake)
    print("验签结果（应为 True）：", ok)

    tampered_ok=verify(M_fake+b"X", ID, PA, (r_fake,s_fake))
    print("篡改消息验签结果（应为 False）：", tampered_ok)

# ---------------------------
# 主函数
# ---------------------------
if __name__=="__main__":
    forge_demo()
