#pragma once
#include "Types.h"
#include <string>
#include <vector>
#include <memory>

class Transaction;

class Account
{
public:
    Account() = default;
    Account(AccountId id, CustomerId ownerId, AccountType type, double balance, bool approved = true);
    virtual ~Account() = default;

    AccountId getId() const { return id_; }
    CustomerId getOwnerId() const { return ownerId_; }
    double getBalance() const { return balance_; }
    AccountType getType() const { return type_; }
    bool isApproved() const { return approved_; }

    void setApproved(bool v) { approved_ = v; }

    virtual bool deposit(double amount);
    virtual bool withdraw(double amount);

    virtual std::string getAccountTypeName() const;

    virtual std::string serialize() const; // id|owner|type|balance|approved|extra
    static std::unique_ptr<Account> deserialize(const std::string &line);

protected:
    virtual std::string serializeExtra() const { return ""; }
    virtual void applyExtra(const std::vector<std::string> &parts) { (void)parts; }
    void setBalance(double b) { balance_ = b; }

private:
    AccountId id_{};
    CustomerId ownerId_{};
    AccountType type_{};
    double balance_{};
    bool approved_{true};
};
