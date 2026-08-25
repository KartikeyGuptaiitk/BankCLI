#include "BankManager.h"
#include "AccountFactory.h"
#include "Transaction.h"
#include "CurrentAccount.h"
#include "SavingsAccount.h"
#include "Utils.h"
#include <iostream>
#include <unordered_map>

BankManager & BankManager::instance() { static BankManager inst; return inst; }

void BankManager::initialize(const std::string &dataDir) {
    std::lock_guard<std::mutex> lock(mtx_);
    if (!db_) {
        db_ = std::make_unique<DBHandler>(dataDir);
        db_->load();
    }
}

bool BankManager::adminLogin(const std::string &username, const std::string &password) {
    // Hardcoded for demo; extend to a user table for real use.
    adminLogged_ = (username == "admin" && password == "admin123");
    return adminLogged_;
}

CustomerId BankManager::registerCustomer(const std::string &name, const std::string &pin) {
    std::lock_guard<std::mutex> lock(mtx_);
    CustomerId id = db_->nextCustomerId();
    Customer c(id, name, Utils::hashPin(pin));
    db_->addCustomer(c);
    return id;
}

bool BankManager::authenticateCustomer(CustomerId cid, const std::string &pin) {
    std::lock_guard<std::mutex> lock(mtx_);
    auto cust = db_->getCustomer(cid);
    if (!cust) return false;
    return cust->getPinHash() == Utils::hashPin(pin);
}

AccountId BankManager::createAccount(CustomerId cid, AccountType type, double initialDeposit, double param) {
    std::lock_guard<std::mutex> lock(mtx_);
    auto id = db_->nextAccountId();
    bool approved = true; // Could default to false for approval flow
    // Sanitize parameters
    if (type == AccountType::Current && param < 0) param = 0.0;
    auto acc = AccountFactory::create(type, id, cid, initialDeposit, param, approved);
    db_->addAccount(*acc);
    return id;
}

OperationResult BankManager::deposit(CustomerId owner, AccountId accId, double amount, const std::string &note) {
    std::lock_guard<std::mutex> lock(mtx_);
    if (amount <= 0) return OperationResult::invalid("Amount must be positive.");
    auto acc = db_->cloneAccount(accId);
    if (!acc) return OperationResult::nf("Account not found.");
    if (acc->getOwnerId() != owner) return OperationResult::notApproved("Account not owned by customer.");
    if (!acc->isApproved()) return OperationResult::notApproved("Account pending approval.");
    if (!acc->deposit(amount)) return OperationResult::invalid("Deposit failed (non-positive amount?).");
    if (!db_->updateAccount(*acc)) return OperationResult::persist("Failed to update account.");
    Transaction t(db_->nextTransactionId(), 0, accId, amount, TransactionType::Deposit, DateTime::now(), note);
    if (!db_->addTransaction(t)) return OperationResult::persist("Failed to record transaction.");
    return OperationResult::ok("Deposit successful.");
}

OperationResult BankManager::withdraw(CustomerId owner, AccountId accId, double amount, const std::string &note) {
    std::lock_guard<std::mutex> lock(mtx_);
    if (amount <= 0) return OperationResult::invalid("Amount must be positive.");
    auto acc = db_->cloneAccount(accId);
    if (!acc) return OperationResult::nf("Account not found.");
    if (acc->getOwnerId() != owner) return OperationResult::notApproved("Account not owned by customer.");
    if (!acc->isApproved()) return OperationResult::notApproved("Account pending approval.");
    // Explicit overdraft enforcement for Current accounts
    if (acc->getType() == AccountType::Current) {
        double od = 0.0;
        // Safe downcast to obtain overdraft limit
        if (auto *cur = dynamic_cast<CurrentAccount*>(acc.get())) {
            od = cur->getOverdraftLimit();
            if (od < 0) od = 0; // guard against bad data
        }
        // If requested amount exceeds balance + overdraft, reject
        if (amount > acc->getBalance() + od + 1e-9) {
            return OperationResult::funds("Insufficient funds / overdraft limit.");
        }
    }
    double before = acc->getBalance();
    if (!acc->withdraw(amount)) {
        return (before < amount) ? OperationResult::funds("Insufficient funds (or overdraft limit reached).")
                                : OperationResult::invalid("Withdraw failed.");
    }
    if (!db_->updateAccount(*acc)) return OperationResult::persist("Failed to update account.");
    Transaction t(db_->nextTransactionId(), accId, 0, amount, TransactionType::Withdrawal, DateTime::now(), note);
    if (!db_->addTransaction(t)) return OperationResult::persist("Failed to record transaction.");
    return OperationResult::ok("Withdrawal successful.");
}

OperationResult BankManager::transfer(CustomerId owner, AccountId from, AccountId to, double amount, const std::string &note) {
    std::lock_guard<std::mutex> lock(mtx_);
    if (from == to) return OperationResult::same("Cannot transfer to the same account.");
    if (amount <= 0) return OperationResult::invalid("Amount must be positive.");
    auto aFrom = db_->cloneAccount(from);
    if (!aFrom) return OperationResult::nf("Source account not found.");
    if (aFrom->getOwnerId() != owner) return OperationResult::notApproved("Source account not owned by customer.");
    if (!aFrom->isApproved()) return OperationResult::notApproved("Source account not approved.");
    auto aTo = db_->cloneAccount(to);
    if (!aTo) return OperationResult::nf("Destination account not found.");
    if (!aTo->isApproved()) return OperationResult::notApproved("Destination account not approved.");
    // Guard overdraft on Current accounts before attempting withdraw
    if (aFrom->getType() == AccountType::Current) {
        if (auto *cur = dynamic_cast<CurrentAccount*>(aFrom.get())) {
            double od = cur->getOverdraftLimit(); if (od < 0) od = 0;
            if (amount > aFrom->getBalance() + od + 1e-9) {
                return OperationResult::funds("Insufficient funds / overdraft limit.");
            }
        }
    }
    if (!aFrom->withdraw(amount)) return OperationResult::funds("Insufficient funds / overdraft limit.");
    if (!aTo->deposit(amount)) return OperationResult::internal("Destination deposit failed unexpectedly.");
    if (!db_->updateAccount(*aFrom) || !db_->updateAccount(*aTo)) return OperationResult::persist("Failed to update accounts.");
    Transaction t(db_->nextTransactionId(), from, to, amount, TransactionType::Transfer, DateTime::now(), note);
    if (!db_->addTransaction(t)) return OperationResult::persist("Failed to record transaction.");
    return OperationResult::ok("Transfer successful.");
}

std::unique_ptr<Account> BankManager::getAccount(AccountId id) {
    std::lock_guard<std::mutex> lock(mtx_); return db_->cloneAccount(id);
}

std::vector<std::unique_ptr<Account>> BankManager::getCustomerAccounts(CustomerId cid) {
    std::lock_guard<std::mutex> lock(mtx_); return db_->getAccountsByCustomer(cid);
}

std::vector<Transaction> BankManager::getAccountTransactions(AccountId id) {
    std::lock_guard<std::mutex> lock(mtx_); return db_->getTransactionsForAccount(id);
}

bool BankManager::approveAccount(AccountId id, bool approve) {
    std::lock_guard<std::mutex> lock(mtx_);
    auto acc = db_->cloneAccount(id); if (!acc) return false;
    acc->setApproved(approve);
    db_->updateAccount(*acc); return true;
}

void BankManager::setSavingsInterestRate(double r) {
    std::lock_guard<std::mutex> lock(mtx_);
    db_->setGlobalSavingsInterest(r);
    // Optionally loop through savings accounts to update their rates.
}

BankManager::ReportSummary BankManager::generateReport() {
    std::lock_guard<std::mutex> lock(mtx_);
    ReportSummary rs;
    auto customers = db_->getAllCustomers();
    rs.totalCustomers = customers.size();
    auto accounts = db_->getAllAccounts();
    rs.totalAccounts = accounts.size();
    rs.pendingApprovals = 0;
    rs.aggregateBalance = 0.0;
    // Build a map from customer to report info
    std::unordered_map<CustomerId, ReportCustomerInfo> byCustomer;
    for (auto &c : customers) {
        ReportCustomerInfo info; info.id = c.getId(); info.name = c.getName();
        byCustomer.emplace(c.getId(), std::move(info));
    }
    for (auto &a : accounts) {
        rs.aggregateBalance += a->getBalance();
        if (!a->isApproved()) ++rs.pendingApprovals;
        ReportAccountInfo ai; ai.id = a->getId(); ai.type = a->getType(); ai.balance = a->getBalance(); ai.approved = a->isApproved();
        if (a->getType() == AccountType::Savings) {
            ai.limitOrRate = dynamic_cast<SavingsAccount*>(a.get()) ? dynamic_cast<SavingsAccount*>(a.get())->getInterestRate() : 0.0;
        } else if (a->getType() == AccountType::Current) {
            ai.limitOrRate = dynamic_cast<CurrentAccount*>(a.get()) ? dynamic_cast<CurrentAccount*>(a.get())->getOverdraftLimit() : 0.0;
        }
        auto it = byCustomer.find(a->getOwnerId());
        if (it != byCustomer.end()) it->second.accounts.push_back(std::move(ai));
    }
    // Move to vector in stable order of customers
    for (auto &c : customers) {
        auto it = byCustomer.find(c.getId());
        if (it != byCustomer.end()) rs.details.push_back(std::move(it->second));
    }
    return rs;
}

bool BankManager::saveAll() { std::lock_guard<std::mutex> lock(mtx_); return db_->save(); }

OperationResult BankManager::deleteAccount(CustomerId owner, AccountId accId) {
    std::lock_guard<std::mutex> lock(mtx_);
    auto acc = db_->cloneAccount(accId);
    if (!acc) return OperationResult::nf("Account not found.");
    if (acc->getOwnerId() != owner) return OperationResult::notApproved("Account not owned by customer.");
    if (!acc->isApproved()) return OperationResult::notApproved("Account pending approval.");
    // Only allow delete when balance is zero
    if (std::abs(acc->getBalance()) > 1e-9) return OperationResult::invalid("Balance must be zero before deletion.");
    if (!db_->removeAccount(accId)) return OperationResult::persist("Failed to delete account.");
    return OperationResult::ok("Account deleted.");
}
