#include "Utils.h"
#include <algorithm>
#include <cctype>
#include <iostream>
#include <sstream>

namespace Utils {
    std::vector<std::string> split(const std::string &s, char delim) {
        std::vector<std::string> parts; std::string item; std::stringstream ss(s);
        while (std::getline(ss, item, delim)) parts.push_back(item);
        return parts;
    }
    std::string trim(const std::string &s) {
        size_t b = s.find_first_not_of(" \t\r\n"); if (b==std::string::npos) return ""; size_t e = s.find_last_not_of(" \t\r\n"); return s.substr(b, e-b+1);
    }
    std::string toLower(std::string s) { std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c){ return std::tolower(c); }); return s; }
    std::string hashPin(const std::string &pin) {
        // naive reversible-ish hash for demo only
        std::hash<std::string> h; return std::to_string(h(pin));
    }
    bool isNumber(const std::string &s) {
        if (s.empty()) return false; char *end=nullptr; std::strtod(s.c_str(), &end); return *end==0; }
    bool isFourDigitPin(const std::string &s) {
        if (s.size() != 4) return false;
        return std::all_of(s.begin(), s.end(), [](unsigned char c){ return std::isdigit(c); });
    }
    double readDouble() {
        while (true) { std::string ln = readLine(); if (isNumber(ln)) return std::stod(ln); std::cout << "Invalid number. Try again: "; }
    }
    int readInt() { return static_cast<int>(readDouble()); }
    std::string readLine() { std::string ln; std::getline(std::cin, ln); return ln; }
}
