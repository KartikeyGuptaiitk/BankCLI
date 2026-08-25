#pragma once
#include "Types.h"
#include <memory>
#include <string>
class Account;

class AccountFactory {
public:
    static std::unique_ptr<Account> create(AccountType type, AccountId id, CustomerId owner, double initialDeposit, double param /* interest or overdraft */, bool approved=true);
};
