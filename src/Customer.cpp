#include "Customer.h"
#include "Utils.h"
#include <sstream>

Customer::Customer(CustomerId id, std::string name, std::string pinHash)
: id_(id), name_(std::move(name)), pinHash_(std::move(pinHash)) {}

std::string Customer::serialize() const {
    std::ostringstream oss; oss << id_ << '|' << name_ << '|' << pinHash_; return oss.str();
}

Customer Customer::deserialize(const std::string &line) {
    auto parts = Utils::split(line, '|');
    if (parts.size() < 3) return {};
    return Customer(std::stoull(parts[0]), parts[1], parts[2]);
}
