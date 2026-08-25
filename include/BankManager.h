#pragma once
#include "DBHandler.h"
#include "Result.h"
#include <memory>
#include <mutex>
#include <string>
#include <vector>

// Singleton administrator / service facade
class BankManager {
public:
    static BankManager & instance();

    void initialize(const std::string &dataDir); // must be called before use
    bool isInitialized() const { return db_ != nullptr; }

    // Admin auth (simple). In real life use secure hash & roles.
    bool adminLogin(const std::string &username, const std::string &password);

    // Account / customer creation flows
    CustomerId registerCustomer(const std::string &name, const std::string &pin);
    AccountId createAccount(CustomerId cid, AccountType type, double initialDeposit, double param); // param interest or overdraft

    // Authenticate existing customer with PIN; returns true if match.
    bool authenticateCustomer(CustomerId cid, const std::string &pin);

    OperationResult deposit(CustomerId owner, AccountId accId, double amount, const std::string &note="");
    OperationResult withdraw(CustomerId owner, AccountId accId, double amount, const std::string &note="");
    OperationResult transfer(CustomerId owner, AccountId from, AccountId to, double amount, const std::string &note="");
    OperationResult deleteAccount(CustomerId owner, AccountId accId);

    std::unique_ptr<Account> getAccount(AccountId id);
    std::vector<std::unique_ptr<Account>> getCustomerAccounts(CustomerId cid);
    std::vector<Transaction> getAccountTransactions(AccountId id);

    // Admin operations
    bool approveAccount(AccountId id, bool approve=true);
    void setSavingsInterestRate(double r);

    struct ReportAccountInfo {
        AccountId id{};
        AccountType type{};
        double balance{};
        double limitOrRate{}; // overdraft for Current, interest rate for Savings
        bool approved{true};
    };
    struct ReportCustomerInfo {
        CustomerId id{};
        std::string name;
        std::vector<ReportAccountInfo> accounts;
    };
    struct ReportSummary {
        size_t totalCustomers{};
        size_t totalAccounts{};
        double aggregateBalance{};
        size_t pendingApprovals{};
        std::vector<ReportCustomerInfo> details;
    };

    ReportSummary generateReport();

    bool saveAll();
private:
    BankManager() = default;
    BankManager(const BankManager&) = delete;
    BankManager & operator=(const BankManager&) = delete;

    std::unique_ptr<DBHandler> db_;
    std::mutex mtx_;
    bool adminLogged_{false};
};
