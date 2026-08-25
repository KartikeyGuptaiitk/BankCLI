#pragma once
#include <string>
#include <vector>
#include <functional>

namespace Utils {
    std::vector<std::string> split(const std::string &s, char delim);
    std::string trim(const std::string &s);
    std::string toLower(std::string s);
    std::string hashPin(const std::string &pin); // naive hash
    bool isNumber(const std::string &s);
    bool isFourDigitPin(const std::string &s);
    double readDouble();
    int readInt();
    std::string readLine();
}
