#include "AccountFactory.h"
#include "SavingsAccount.h"
#include "CurrentAccount.h"
#include <memory>

std::unique_ptr<Account> AccountFactory::create(AccountType type, AccountId id, CustomerId owner, double initialDeposit, double param, bool approved) {
    if (type == AccountType::Savings) {
        return std::make_unique<SavingsAccount>(id, owner, initialDeposit, param, approved);
    } else {
        return std::make_unique<CurrentAccount>(id, owner, initialDeposit, param, approved);
    }
}
