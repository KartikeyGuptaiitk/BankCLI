#pragma once
#include "Types.h"
#include "Transaction.h"
#include "Customer.h"
#include "Account.h"
#include <vector>
#include <memory>
#include <unordered_map>
#include <optional>

// Persistence layer abstraction (default: flat files; optional: MySQL via USE_MYSQL)
class DBHandler {
public:
    DBHandler(const std::string &dataDir);

    bool load();
    bool save(); // flush all caches

    // Customer operations
    CustomerId nextCustomerId();
    AccountId nextAccountId();
    TransactionId nextTransactionId();

    bool addCustomer(const Customer &c);
    std::optional<Customer> getCustomer(CustomerId id) const;
    std::vector<Customer> getAllCustomers() const;

    bool addAccount(const Account &acc);
    std::unique_ptr<Account> cloneAccount(AccountId id) const; // deep copy via serialization
    std::vector<std::unique_ptr<Account>> getAccountsByCustomer(CustomerId cid) const;
    std::vector<std::unique_ptr<Account>> getAllAccounts() const;
    bool updateAccount(const Account &acc);
    bool removeAccount(AccountId id);

    bool addTransaction(const Transaction &t);
    std::vector<Transaction> getTransactionsForAccount(AccountId accId) const;
    std::vector<Transaction> getAllTransactions() const;

    double getGlobalSavingsInterest() const;
    void setGlobalSavingsInterest(double r);

private:
    std::string dir_;
    std::unordered_map<CustomerId, Customer> customers_;
    std::unordered_map<AccountId, std::unique_ptr<Account>> accounts_;
    std::vector<Transaction> transactions_;

    CustomerId customerCounter_{1};
    AccountId accountCounter_{1000};
    TransactionId transactionCounter_{1};

    double globalSavingsInterestRate_{0.02};

    bool loadCustomers();
    bool loadAccounts();
    bool loadTransactions();
    bool loadMeta();

    bool saveCustomers() const;
    bool saveAccounts() const;
    bool saveTransactions() const;
    bool saveMeta() const;
};
