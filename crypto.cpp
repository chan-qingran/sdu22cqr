#include "crypto.h"
#include <cryptopp/rsa.h>
#include <cryptopp/osrng.h>
#include <cryptopp/base64.h>
#include <cryptopp/filters.h>

using namespace CryptoPP;

KeyPair generateKeyPair(int keyLength) {
    AutoSeededRandomPool rng;
    RSA::PrivateKey privateKey;
    privateKey.GenerateRandomWithKeySize(rng, keyLength);
    RSA::PublicKey publicKey(privateKey);

    std::string pubStr, priStr;
    Base64Encoder pubEnc(new StringSink(pubStr));
    publicKey.DEREncode(pubEnc);
    pubEnc.MessageEnd();

    Base64Encoder priEnc(new StringSink(priStr));
    privateKey.DEREncode(priEnc);
    priEnc.MessageEnd();

    return { pubStr, priStr };
}

std::string encrypt(const std::string& data, const std::string& publicKeyStr) {
    AutoSeededRandomPool rng;
    RSA::PublicKey pub;
    StringSource ss(publicKeyStr, true, new Base64Decoder);
    pub.BERDecode(ss);

    std::string cipher;
    RSAES_OAEP_SHA_Encryptor e(pub);
    StringSource ss2(data, true,
        new PK_EncryptorFilter(rng, e, new StringSink(cipher))
    );
    return cipher;
}

std::string decrypt(const std::string& cipher, const std::string& privateKeyStr) {
    AutoSeededRandomPool rng;
    RSA::PrivateKey pri;
    StringSource ss(privateKeyStr, true, new Base64Decoder);
    pri.BERDecode(ss);

    std::string recovered;
    RSAES_OAEP_SHA_Decryptor d(pri);
    StringSource ss2(cipher, true,
        new PK_DecryptorFilter(rng, d, new StringSink(recovered))
    );
    return recovered;
}
