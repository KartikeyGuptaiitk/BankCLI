#pragma once
#include <string>
#include <cstdint>
#include <chrono>

using AccountId = uint64_t;
using CustomerId = uint64_t;
using TransactionId = uint64_t;

enum class AccountType { Savings, Current };

enum class TransactionType { Deposit, Withdrawal, Transfer };

struct DateTime {
    std::time_t epochSeconds{}; // simple representation
    static DateTime now();
    std::string toString() const; // formatted
};
