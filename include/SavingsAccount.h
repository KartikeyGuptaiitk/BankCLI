#pragma once
#include "Account.h"

class SavingsAccount : public Account {
public:
    SavingsAccount() = default;
    SavingsAccount(AccountId id, CustomerId owner, double balance, double interestRate, bool approved=true);

    double getInterestRate() const { return interestRate_; }
    void setInterestRate(double r) { interestRate_ = r; }

    std::string getAccountTypeName() const override;
    std::string serialize() const override;
protected:
    std::string serializeExtra() const override;
    void applyExtra(const std::vector<std::string>& parts) override;
private:
    double interestRate_{0.0};
};
