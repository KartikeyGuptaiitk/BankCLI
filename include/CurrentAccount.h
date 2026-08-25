#pragma once
#include "Account.h"

class CurrentAccount : public Account {
public:
    CurrentAccount() = default;
    CurrentAccount(AccountId id, CustomerId owner, double balance, double overdraftLimit, bool approved=true);

    double getOverdraftLimit() const { return overdraftLimit_; }
    void setOverdraftLimit(double v) { overdraftLimit_ = v; }

    bool withdraw(double amount) override; // allow overdraft within limit
    std::string getAccountTypeName() const override;
    std::string serialize() const override;
protected:
    std::string serializeExtra() const override;
    void applyExtra(const std::vector<std::string>& parts) override;
private:
    double overdraftLimit_{0.0};
};
