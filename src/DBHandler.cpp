#include "DBHandler.h"
#include "SavingsAccount.h"
#include "CurrentAccount.h"
#include "Utils.h"
#include <fstream>
#include <iostream>

#ifndef USE_MYSQL

namespace {
    const char *CUSTOMERS_FILE = "customers.txt";
    const char *ACCOUNTS_FILE = "accounts.txt";
    const char *TRANSACTIONS_FILE = "transactions.txt";
    const char *META_FILE = "meta.txt";
}

DBHandler::DBHandler(const std::string &dataDir) : dir_(dataDir) {}

bool DBHandler::load() {
    return loadMeta() & loadCustomers() & loadAccounts() & loadTransactions();
}

bool DBHandler::save() { return saveMeta() & saveCustomers() & saveAccounts() & saveTransactions(); }

CustomerId DBHandler::nextCustomerId() { return customerCounter_++; }
AccountId DBHandler::nextAccountId() { return accountCounter_++; }
TransactionId DBHandler::nextTransactionId() { return transactionCounter_++; }

bool DBHandler::addCustomer(const Customer &c) { customers_[c.getId()] = c; return true; }
std::optional<Customer> DBHandler::getCustomer(CustomerId id) const {
    auto it = customers_.find(id); if (it==customers_.end()) return std::nullopt; return it->second;
}
std::vector<Customer> DBHandler::getAllCustomers() const {
    std::vector<Customer> v; v.reserve(customers_.size()); for (auto &p: customers_) v.push_back(p.second); return v;
}

bool DBHandler::addAccount(const Account &acc) {
    accounts_[acc.getId()] = Account::deserialize(acc.serialize());
    return true;
}

std::unique_ptr<Account> DBHandler::cloneAccount(AccountId id) const {
    auto it = accounts_.find(id); if (it==accounts_.end()) return nullptr; return Account::deserialize(it->second->serialize());
}

std::vector<std::unique_ptr<Account>> DBHandler::getAccountsByCustomer(CustomerId cid) const {
    std::vector<std::unique_ptr<Account>> out; for (auto &p: accounts_) if (p.second->getOwnerId()==cid) out.push_back(Account::deserialize(p.second->serialize())); return out;
}
std::vector<std::unique_ptr<Account>> DBHandler::getAllAccounts() const {
    std::vector<std::unique_ptr<Account>> out; for (auto &p: accounts_) out.push_back(Account::deserialize(p.second->serialize())); return out;
}

bool DBHandler::updateAccount(const Account &acc) {
    accounts_[acc.getId()] = Account::deserialize(acc.serialize());
    return true;
}

bool DBHandler::removeAccount(AccountId id) {
    return accounts_.erase(id) > 0;
}

bool DBHandler::addTransaction(const Transaction &t) { transactions_.push_back(t); return true; }

std::vector<Transaction> DBHandler::getTransactionsForAccount(AccountId accId) const {
    std::vector<Transaction> v; for (auto &t: transactions_) if (t.getSource()==accId || t.getDestination()==accId) v.push_back(t); return v;
}
std::vector<Transaction> DBHandler::getAllTransactions() const { return transactions_; }

bool DBHandler::loadCustomers() {
    std::ifstream in(dir_ + "/" + CUSTOMERS_FILE); if (!in) return true; std::string line; while (std::getline(in, line)) { line = Utils::trim(line); if (line.empty()) continue; auto c = Customer::deserialize(line); if (c.getId()!=0) customers_[c.getId()] = c; }
    return true;
}
bool DBHandler::loadAccounts() {
    std::ifstream in(dir_ + "/" + ACCOUNTS_FILE); if (!in) return true; std::string line; while (std::getline(in, line)) { line = Utils::trim(line); if (line.empty()) continue; auto acc = Account::deserialize(line); if (acc) accounts_[acc->getId()] = std::move(acc); }
    return true;
}
bool DBHandler::loadTransactions() {
    std::ifstream in(dir_ + "/" + TRANSACTIONS_FILE); if (!in) return true; std::string line; while (std::getline(in, line)) { line = Utils::trim(line); if (line.empty()) continue; auto t = Transaction::deserialize(line); if (t.getId()!=0) transactions_.push_back(t); }
    return true;
}
bool DBHandler::loadMeta() {
    std::ifstream in(dir_ + "/" + META_FILE); if (!in) return true; in >> customerCounter_ >> accountCounter_ >> transactionCounter_ >> globalSavingsInterestRate_; return true;
}

bool DBHandler::saveCustomers() const {
    std::ofstream out(dir_ + "/" + CUSTOMERS_FILE); if (!out) return false; for (auto &p: customers_) out << p.second.serialize() << '\n'; return true;
}
bool DBHandler::saveAccounts() const {
    std::ofstream out(dir_ + "/" + ACCOUNTS_FILE); if (!out) return false; for (auto &p: accounts_) out << p.second->serialize() << '\n'; return true;
}
bool DBHandler::saveTransactions() const {
    std::ofstream out(dir_ + "/" + TRANSACTIONS_FILE); if (!out) return false; for (auto &t: transactions_) out << t.serialize() << '\n'; return true;
}
bool DBHandler::saveMeta() const {
    std::ofstream out(dir_ + "/" + META_FILE); if (!out) return false; out << customerCounter_ << ' ' << accountCounter_ << ' ' << transactionCounter_ << ' ' << globalSavingsInterestRate_ << '\n'; return true;
}

double DBHandler::getGlobalSavingsInterest() const { return globalSavingsInterestRate_; }
void DBHandler::setGlobalSavingsInterest(double r) { globalSavingsInterestRate_ = r; }

#endif // !USE_MYSQL
