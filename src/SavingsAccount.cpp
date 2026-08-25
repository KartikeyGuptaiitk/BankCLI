#include "SavingsAccount.h"
#include <sstream>

SavingsAccount::SavingsAccount(AccountId id, CustomerId owner, double balance, double interestRate, bool approved)
: Account(id, owner, AccountType::Savings, balance, approved), interestRate_(interestRate) {}

std::string SavingsAccount::getAccountTypeName() const { return "Savings"; }

std::string SavingsAccount::serialize() const { return Account::serialize(); }

std::string SavingsAccount::serializeExtra() const { return std::to_string(interestRate_); }

void SavingsAccount::applyExtra(const std::vector<std::string>& parts) {
    if (!parts.empty()) interestRate_ = std::stod(parts[0]);
}
