#pragma once
#include "Types.h"
#include <string>
#include <vector>

class Customer {
public:
    Customer() = default;
    Customer(CustomerId id, std::string name, std::string pinHash);

    CustomerId getId() const { return id_; }
    const std::string & getName() const { return name_; }
    const std::string & getPinHash() const { return pinHash_; }

    std::string serialize() const; // id|name|pinHash
    static Customer deserialize(const std::string &line);
private:
    CustomerId id_{};
    std::string name_;
    std::string pinHash_; // simplistic auth
};
