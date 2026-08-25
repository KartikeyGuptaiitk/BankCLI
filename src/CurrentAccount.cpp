#include "CurrentAccount.h"
#include <sstream>

CurrentAccount::CurrentAccount(AccountId id, CustomerId owner, double balance, double overdraftLimit, bool approved)
: Account(id, owner, AccountType::Current, balance, approved), overdraftLimit_(overdraftLimit) {
    if (overdraftLimit_ < 0) overdraftLimit_ = 0; // sanitize
}

bool CurrentAccount::withdraw(double amount) {
    if (amount <= 0) return false;
    // Allowed to withdraw up to balance + overdraft
    constexpr double EPS = 1e-9;
    double allowed = getBalance() + overdraftLimit_;
    if (amount > allowed + EPS) return false;
    setBalance(getBalance() - amount);
    return true;
}

std::string CurrentAccount::getAccountTypeName() const { return "Current"; }

std::string CurrentAccount::serialize() const { return Account::serialize(); }

std::string CurrentAccount::serializeExtra() const { return std::to_string(overdraftLimit_); }

void CurrentAccount::applyExtra(const std::vector<std::string>& parts) {
    if (!parts.empty()) overdraftLimit_ = std::stod(parts[0]);
}
