#ifndef UTILS_H
#define UTILS_H

#include <string>
#include <vector>
#include <utility>

// 哈希函数
std::string hashSHA256(const std::string& data);

// 执行协议，返回交集大小及关联值总和
std::pair<int, int> runProtocol(const std::vector<std::string>& clientData,
    const std::vector<std::pair<std::string, int>>& serverData);

#endif // UTILS_H

