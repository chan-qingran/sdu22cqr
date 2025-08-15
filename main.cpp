#include "crypto.h"
#include "utils.h"
#include <iostream>
#include <vector>

int main() {
    std::vector<std::string> clientData = { "password1", "123456", "qwerty" };
    std::vector<std::pair<std::string, int>> serverData = {
        {"123456", 1}, {"qwerty", 2}, {"abc123", 3}
    };

    auto result = runProtocol(clientData, serverData);
    std::cout << "Intersection Size: " << result.first << std::endl;
    std::cout << "Sum of Associated Values: " << result.second << std::endl;

    return 0;
}
