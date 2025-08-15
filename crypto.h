#ifndef CRYPTO_H
#define CRYPTO_H

#include <string>
#include <utility>

struct KeyPair {
    std::string publicKey;
    std::string privateKey;
};

// Éú³É RSA ÃÜÔ¿¶Ô
KeyPair generateKeyPair(int keyLength = 2048);

// ¼ÓÃÜ×Ö·û´®
std::string encrypt(const std::string& data, const std::string& publicKey);

// ½âÃÜ×Ö·û´®
std::string decrypt(const std::string& cipher, const std::string& privateKey);

#endif // CRYPTO_H

