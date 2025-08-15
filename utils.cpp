#include "utils.h"
#include "crypto.h"
#include <cryptopp/sha.h>
#include <cryptopp/hex.h>
#include <cryptopp/filters.h>
#include <unordered_map>
#include <iostream>

using namespace CryptoPP;

std::string hashSHA256(const std::string& data) {
    std::string digest;
    SHA256 hash;
    StringSource ss(data, true,
        new HashFilter(hash,
            new HexEncoder(new StringSink(digest), false)
        )
    );
    return digest;
}

std::pair<int, int> runProtocol(const std::vector<std::string>& clientData,
    const std::vector<std::pair<std::string, int>>& serverData) {
    // 哈希客户端密码
    std::vector<std::string> clientHashes;
    for (auto& pwd : clientData) {
        clientHashes.push_back(hashSHA256(pwd));
    }

    // 哈希服务器密码并建立映射
    std::unordered_map<std::string, int> serverMap;
    for (auto& kv : serverData) {
        serverMap[hashSHA256(kv.first)] = kv.second;
    }

    int intersection = 0;
    int sum = 0;
    for (auto& h : clientHashes) {
        if (serverMap.find(h) != serverMap.end()) {
            intersection++;
            sum += serverMap[h];
        }
    }
    return { intersection, sum };
}
