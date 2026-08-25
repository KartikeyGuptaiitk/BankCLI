#include "Account.h"
#include "SavingsAccount.h"
#include "CurrentAccount.h"
#include "Utils.h"
#include <sstream>

Account::Account(AccountId id, CustomerId ownerId, AccountType type, double balance, bool approved)
    : id_(id), ownerId_(ownerId), type_(type), balance_(balance), approved_(approved) {}

bool Account::deposit(double amount)
{
    if (amount <= 0)
        return false;
    balance_ += amount;
    return true;
}

bool Account::withdraw(double amount)
{
    if (amount <= 0 || amount > balance_)
        return false;
    balance_ -= amount;
    return true;
}

std::string Account::getAccountTypeName() const
{
    switch (type_)
    {
    case AccountType::Savings:
        return "Savings";
    case AccountType::Current:
        return "Current";
    }
    return "Unknown";
}

std::string Account::serialize() const
{
    std::ostringstream oss;
    oss << id_ << '|' << ownerId_ << '|' << (int)type_ << '|' << balance_ << '|' << (approved_ ? 1 : 0) << '|' << serializeExtra();
    return oss.str();
}

std::unique_ptr<Account> Account::deserialize(const std::string &line)
{
    auto parts = Utils::split(line, '|');
    if (parts.size() < 5)
        return nullptr;
    AccountId id = std::stoull(parts[0]);
    CustomerId owner = std::stoull(parts[1]);
    auto t = static_cast<AccountType>(std::stoi(parts[2]));
    double bal = std::stod(parts[3]);
    bool approved = parts[4] == "1";
    std::unique_ptr<Account> acc;
    if (t == AccountType::Savings)
    {
        double rate = parts.size() > 5 ? std::stod(parts[5]) : 0.0;
        acc = std::make_unique<SavingsAccount>(id, owner, bal, rate, approved);
    }
    else if (t == AccountType::Current)
    {
        double od = parts.size() > 5 ? std::stod(parts[5]) : 0.0;
        acc = std::make_unique<CurrentAccount>(id, owner, bal, od, approved);
    }
    return acc;
}
