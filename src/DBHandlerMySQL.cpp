#ifdef USE_MYSQL
#include "DBHandler.h"
#include "SavingsAccount.h"
#include "CurrentAccount.h"
#include "AccountFactory.h"
#include "Utils.h"

// Support both Connector/C++ 8.x and 9.x header layouts
#if __has_include(<mysql/jdbc.h>)
#  include <mysql/jdbc.h>
#endif
#if __has_include(<jdbc/mysql_driver.h>)
#  include <jdbc/mysql_driver.h>
#  include <jdbc/cppconn/driver.h>
#  include <jdbc/cppconn/connection.h>
#  include <jdbc/cppconn/statement.h>
#  include <jdbc/cppconn/prepared_statement.h>
#  include <jdbc/cppconn/resultset.h>
#endif
#include <memory>
#include <fstream>
#include <iostream>

// Minimal MySQL-backed implementation using MySQL Connector/C++ 8 (X DevAPI/JDBC API)
// Expects a config file at data/dbconfig.ini with entries:
// host=127.0.0.1
// port=3306
// user=root
// password=yourpass
// database=banker

namespace {
    struct DBConfig { std::string host; std::string user; std::string password; std::string database; int port{3306}; };

    DBConfig readConfig(const std::string &dir) {
        DBConfig cfg; cfg.host = "127.0.0.1"; cfg.user = "root"; cfg.database = "banker"; cfg.port = 3306;
        std::ifstream in(dir + "/dbconfig.ini");
        std::string line;
        while (std::getline(in, line)) {
            auto pos = line.find('='); if (pos==std::string::npos) continue;
            auto k = Utils::trim(line.substr(0,pos)); auto v = Utils::trim(line.substr(pos+1));
            if (k=="host") cfg.host=v; else if (k=="user") cfg.user=v; else if (k=="password") cfg.password=v;
            else if (k=="database") cfg.database=v; else if (k=="port") cfg.port = std::stoi(v);
        }
        return cfg;
    }
}

class MySQLConn {
public:
    explicit MySQLConn(const std::string &dir) {
        cfg_ = readConfig(dir);
        // Prefer classic JDBC driver getter
        #if __has_include(<jdbc/mysql_driver.h>)
        driver_ = sql::mysql::get_mysql_driver_instance();
        #else
        driver_ = get_driver_instance();
        #endif
        std::string url = std::string("tcp://") + cfg_.host + ":" + std::to_string(cfg_.port);
        try {
            conn_.reset(driver_->connect(url, cfg_.user, cfg_.password));
        } catch (const sql::SQLException &e) {
            throw std::runtime_error(std::string("MySQL connect failed: ") + e.what());
        }
        try {
            conn_->setSchema(cfg_.database);
        } catch (const sql::SQLException &e) {
            // Try to create DB then set schema
            try {
                std::unique_ptr<sql::Statement> st(conn_->createStatement());
                st->execute("CREATE DATABASE IF NOT EXISTS " + cfg_.database);
                conn_->setSchema(cfg_.database);
            } catch (const sql::SQLException &ie) {
                throw std::runtime_error(std::string("Cannot select database '") + cfg_.database + "': " + ie.what());
            }
        }

        // Ensure required tables exist (idempotent)
        try {
            std::unique_ptr<sql::Statement> st(conn_->createStatement());
            st->execute("CREATE TABLE IF NOT EXISTS customers (\n"
                       "  id BIGINT PRIMARY KEY,\n"
                       "  name VARCHAR(255) NOT NULL,\n"
                       "  pin_hash VARCHAR(64) NOT NULL\n"
                       ")");
            st->execute("CREATE TABLE IF NOT EXISTS accounts (\n"
                       "  id BIGINT PRIMARY KEY,\n"
                       "  customer_id BIGINT NOT NULL,\n"
                       "  balance DOUBLE NOT NULL,\n"
                       "  type TINYINT NOT NULL,\n"
                       "  approved TINYINT NOT NULL,\n"
                       "  param DOUBLE NOT NULL\n"
                       ")");
            st->execute("CREATE TABLE IF NOT EXISTS transactions (\n"
                       "  id BIGINT PRIMARY KEY\n"
                       ")");
            // Ensure expected columns exist (idempotent ALTERs)
            try { st->execute("ALTER TABLE transactions ADD COLUMN source_id BIGINT NOT NULL"); } catch (const sql::SQLException &) {}
            try { st->execute("ALTER TABLE transactions ADD COLUMN dest_id BIGINT NOT NULL"); } catch (const sql::SQLException &) {}
            try { st->execute("ALTER TABLE transactions ADD COLUMN amount DOUBLE NOT NULL"); } catch (const sql::SQLException &) {}
            try { st->execute("ALTER TABLE transactions ADD COLUMN type TINYINT NOT NULL"); } catch (const sql::SQLException &) {}
            try { st->execute("ALTER TABLE transactions ADD COLUMN ts BIGINT NOT NULL"); } catch (const sql::SQLException &) {}
            try { st->execute("ALTER TABLE transactions ADD COLUMN note VARCHAR(255) NOT NULL"); } catch (const sql::SQLException &) {}
            // Legacy single-account column support
            try { st->execute("ALTER TABLE transactions ADD COLUMN account_id BIGINT NULL DEFAULT NULL"); } catch (const sql::SQLException &) {}
            try { st->execute("ALTER TABLE transactions MODIFY COLUMN account_id BIGINT NULL DEFAULT NULL"); } catch (const sql::SQLException &) {}
            // Legacy column compatibility: make account_id nullable if present so our INSERT w/o it succeeds
            try { st->execute("ALTER TABLE transactions MODIFY COLUMN account_id BIGINT NULL DEFAULT NULL"); } catch (const sql::SQLException &) {}
            st->execute("CREATE TABLE IF NOT EXISTS id_counters (\n"
                       "  id BIGINT AUTO_INCREMENT PRIMARY KEY,\n"
                       "  kind VARCHAR(32) NOT NULL\n"
                       ")");
            st->execute("CREATE TABLE IF NOT EXISTS meta (\n"
                       "  id INT PRIMARY KEY,\n"
                       "  rate DOUBLE NOT NULL\n"
                       ")");
            try {
                st->execute("INSERT INTO meta(id, rate) VALUES(1, 0.02) ON DUPLICATE KEY UPDATE rate=VALUES(rate)");
            } catch (const sql::SQLException &) {
                // Fallback for legacy table: ensure columns then upsert
                try { st->execute("ALTER TABLE meta ADD COLUMN rate DOUBLE NOT NULL DEFAULT 0.02"); } catch (const sql::SQLException &) {}
                try { st->execute("ALTER TABLE meta ADD COLUMN id INT NOT NULL DEFAULT 1"); } catch (const sql::SQLException &) {}
                try { st->execute("ALTER TABLE meta ADD PRIMARY KEY (id)"); } catch (const sql::SQLException &) {}
                // Try upsert again
                try {
                    st->execute("INSERT INTO meta(id, rate) VALUES(1, 0.02) ON DUPLICATE KEY UPDATE rate=VALUES(rate)");
                } catch (const sql::SQLException &) {
                    // Final fallback: update if any row exists, else insert
                    try { st->execute("UPDATE meta SET rate=0.02"); } catch (const sql::SQLException &) {}
                    try { st->execute("INSERT INTO meta(rate) SELECT 0.02 WHERE NOT EXISTS (SELECT 1 FROM meta LIMIT 1)"); } catch (const sql::SQLException &) {}
                }
            }
        } catch (const sql::SQLException &e) {
            throw std::runtime_error(std::string("Failed to ensure schema: ") + e.what());
        }
    }
    sql::Connection* get() { return conn_.get(); }
private:
    DBConfig cfg_;
    sql::Driver *driver_{nullptr};
    std::unique_ptr<sql::Connection> conn_;
};

// Replace in-memory containers with SQL queries
DBHandler::DBHandler(const std::string &dataDir) : dir_(dataDir) {}

bool DBHandler::load() { return true; }
bool DBHandler::save() { return true; }

CustomerId DBHandler::nextCustomerId() {
    MySQLConn cx(dir_);
    std::unique_ptr<sql::Statement> st(cx.get()->createStatement());
    st->execute("INSERT INTO id_counters(kind) VALUES('customer')");
    std::unique_ptr<sql::ResultSet> rs(st->executeQuery("SELECT LAST_INSERT_ID() as id"));
    rs->next(); return static_cast<CustomerId>(rs->getUInt64("id"));
}

AccountId DBHandler::nextAccountId() {
    MySQLConn cx(dir_);
    std::unique_ptr<sql::Statement> st(cx.get()->createStatement());
    st->execute("INSERT INTO id_counters(kind) VALUES('account')");
    std::unique_ptr<sql::ResultSet> rs(st->executeQuery("SELECT LAST_INSERT_ID() as id"));
    rs->next(); return static_cast<AccountId>(rs->getUInt64("id"));
}

TransactionId DBHandler::nextTransactionId() {
    MySQLConn cx(dir_);
    std::unique_ptr<sql::Statement> st(cx.get()->createStatement());
    st->execute("INSERT INTO id_counters(kind) VALUES('transaction')");
    std::unique_ptr<sql::ResultSet> rs(st->executeQuery("SELECT LAST_INSERT_ID() as id"));
    rs->next(); return static_cast<TransactionId>(rs->getUInt64("id"));
}

bool DBHandler::addCustomer(const Customer &c) {
    MySQLConn cx(dir_);
    std::unique_ptr<sql::PreparedStatement> ps(cx.get()->prepareStatement(
        "INSERT INTO customers(id,name,pin_hash) VALUES(?,?,?) ON DUPLICATE KEY UPDATE name=VALUES(name), pin_hash=VALUES(pin_hash)"));
    ps->setUInt64(1, c.getId());
    ps->setString(2, c.getName());
    ps->setString(3, c.getPinHash());
    ps->execute(); return true;
}

std::optional<Customer> DBHandler::getCustomer(CustomerId id) const {
    MySQLConn cx(dir_);
    std::unique_ptr<sql::PreparedStatement> ps(cx.get()->prepareStatement("SELECT id,name,pin_hash FROM customers WHERE id=?"));
    ps->setUInt64(1, id);
    std::unique_ptr<sql::ResultSet> rs(ps->executeQuery());
    if (!rs->next()) return std::nullopt;
    Customer c(rs->getUInt64("id"), rs->getString("name"), rs->getString("pin_hash"));
    return c;
}

std::vector<Customer> DBHandler::getAllCustomers() const {
    MySQLConn cx(dir_);
    std::unique_ptr<sql::Statement> st(cx.get()->createStatement());
    std::unique_ptr<sql::ResultSet> rs(st->executeQuery("SELECT id,name,pin_hash FROM customers"));
    std::vector<Customer> v;
    while (rs->next()) {
        v.emplace_back(rs->getUInt64("id"), rs->getString("name"), rs->getString("pin_hash"));
    }
    return v;
}

bool DBHandler::addAccount(const Account &acc) {
    MySQLConn cx(dir_);
    std::unique_ptr<sql::PreparedStatement> ps(cx.get()->prepareStatement(
        "INSERT INTO accounts(id,customer_id,balance,type,approved,param) VALUES(?,?,?,?,?,?) "
        "ON DUPLICATE KEY UPDATE customer_id=VALUES(customer_id), balance=VALUES(balance), type=VALUES(type), approved=VALUES(approved), param=VALUES(param)"));
    ps->setUInt64(1, acc.getId());
    ps->setUInt64(2, acc.getOwnerId());
    ps->setDouble(3, acc.getBalance());
    ps->setInt(4, acc.getType()==AccountType::Savings ? 0 : 1);
    ps->setBoolean(5, acc.isApproved());
    double param = 0.0;
    if (acc.getType()==AccountType::Savings) param = static_cast<const SavingsAccount&>(acc).getInterestRate();
    else param = static_cast<const CurrentAccount&>(acc).getOverdraftLimit();
    ps->setDouble(6, param);
    ps->execute();
    return true;
}

std::unique_ptr<Account> DBHandler::cloneAccount(AccountId id) const {
    MySQLConn cx(dir_);
    std::unique_ptr<sql::PreparedStatement> ps(cx.get()->prepareStatement("SELECT id,customer_id,balance,type,approved,param FROM accounts WHERE id=?"));
    ps->setUInt64(1, id);
    std::unique_ptr<sql::ResultSet> rs(ps->executeQuery());
    if (!rs->next()) return nullptr;
    AccountType t = (rs->getInt("type")==0)?AccountType::Savings:AccountType::Current;
    auto acc = AccountFactory::create(t, rs->getUInt64("id"), rs->getUInt64("customer_id"), rs->getDouble("balance"), rs->getDouble("param"), rs->getBoolean("approved"));
    return acc;
}

std::vector<std::unique_ptr<Account>> DBHandler::getAccountsByCustomer(CustomerId cid) const {
    MySQLConn cx(dir_);
    std::unique_ptr<sql::PreparedStatement> ps(cx.get()->prepareStatement("SELECT id,customer_id,balance,type,approved,param FROM accounts WHERE customer_id=?"));
    ps->setUInt64(1, cid);
    std::unique_ptr<sql::ResultSet> rs(ps->executeQuery());
    std::vector<std::unique_ptr<Account>> out;
    while (rs->next()) {
        AccountType t = (rs->getInt("type")==0)?AccountType::Savings:AccountType::Current;
        out.push_back(AccountFactory::create(t, rs->getUInt64("id"), rs->getUInt64("customer_id"), rs->getDouble("balance"), rs->getDouble("param"), rs->getBoolean("approved")));
    }
    return out;
}

std::vector<std::unique_ptr<Account>> DBHandler::getAllAccounts() const {
    MySQLConn cx(dir_);
    std::unique_ptr<sql::Statement> st(cx.get()->createStatement());
    std::unique_ptr<sql::ResultSet> rs(st->executeQuery("SELECT id,customer_id,balance,type,approved,param FROM accounts"));
    std::vector<std::unique_ptr<Account>> out;
    while (rs->next()) {
        AccountType t = (rs->getInt("type")==0)?AccountType::Savings:AccountType::Current;
        out.push_back(AccountFactory::create(t, rs->getUInt64("id"), rs->getUInt64("customer_id"), rs->getDouble("balance"), rs->getDouble("param"), rs->getBoolean("approved")));
    }
    return out;
}

bool DBHandler::updateAccount(const Account &acc) { return addAccount(acc); }

bool DBHandler::removeAccount(AccountId id) {
    MySQLConn cx(dir_);
    // Keep transactions for history; only delete the account row.
    std::unique_ptr<sql::PreparedStatement> ps(cx.get()->prepareStatement("DELETE FROM accounts WHERE id=?"));
    ps->setUInt64(1, id);
    ps->execute();
    return true;
}

bool DBHandler::addTransaction(const Transaction &t) {
    MySQLConn cx(dir_);
    try {
        std::unique_ptr<sql::PreparedStatement> ps(cx.get()->prepareStatement(
            "INSERT INTO transactions(id,source_id,dest_id,amount,type,ts,note) VALUES(?,?,?,?,?,?,?)"));
        ps->setUInt64(1, t.getId());
        ps->setUInt64(2, t.getSource());
        ps->setUInt64(3, t.getDestination());
        ps->setDouble(4, t.getAmount());
        ps->setInt(5, static_cast<int>(t.getType()));
        ps->setUInt64(6, static_cast<uint64_t>(t.getTimestamp().epochSeconds));
        ps->setString(7, t.getNote());
        ps->execute();
        return true;
    } catch (const sql::SQLException &) {
        // Try with FROM_UNIXTIME for DATETIME/TIMESTAMP
        try {
            std::unique_ptr<sql::PreparedStatement> ps2(cx.get()->prepareStatement(
                "INSERT INTO transactions(id,source_id,dest_id,amount,type,ts,note) VALUES(?,?,?,?,?,FROM_UNIXTIME(?),?)"));
            ps2->setUInt64(1, t.getId());
            ps2->setUInt64(2, t.getSource());
            ps2->setUInt64(3, t.getDestination());
            ps2->setDouble(4, t.getAmount());
            ps2->setInt(5, static_cast<int>(t.getType()));
            ps2->setUInt64(6, static_cast<uint64_t>(t.getTimestamp().epochSeconds));
            ps2->setString(7, t.getNote());
            ps2->execute();
            return true;
        } catch (const sql::SQLException &) {
            // Legacy schema with NOT NULL account_id
            uint64_t legacyAcc = t.getSource() != 0 ? t.getSource() : t.getDestination();
            try {
                std::unique_ptr<sql::PreparedStatement> ps3(cx.get()->prepareStatement(
                    "INSERT INTO transactions(id,account_id,source_id,dest_id,amount,type,ts,note) VALUES(?,?,?,?,?,?,?,?)"));
                ps3->setUInt64(1, t.getId());
                ps3->setUInt64(2, legacyAcc);
                ps3->setUInt64(3, t.getSource());
                ps3->setUInt64(4, t.getDestination());
                ps3->setDouble(5, t.getAmount());
                ps3->setInt(6, static_cast<int>(t.getType()));
                ps3->setUInt64(7, static_cast<uint64_t>(t.getTimestamp().epochSeconds));
                ps3->setString(8, t.getNote());
                ps3->execute();
                return true;
            } catch (const sql::SQLException &) {
                // Final fallback with FROM_UNIXTIME and account_id
                std::unique_ptr<sql::PreparedStatement> ps4(cx.get()->prepareStatement(
                    "INSERT INTO transactions(id,account_id,source_id,dest_id,amount,type,ts,note) VALUES(?,?,?,?,?, ?, FROM_UNIXTIME(?),?)"));
                ps4->setUInt64(1, t.getId());
                ps4->setUInt64(2, legacyAcc);
                ps4->setUInt64(3, t.getSource());
                ps4->setUInt64(4, t.getDestination());
                ps4->setDouble(5, t.getAmount());
                ps4->setInt(6, static_cast<int>(t.getType()));
                ps4->setUInt64(7, static_cast<uint64_t>(t.getTimestamp().epochSeconds));
                ps4->setString(8, t.getNote());
                ps4->execute();
                return true;
            }
        }
    }
}

std::vector<Transaction> DBHandler::getTransactionsForAccount(AccountId accId) const {
    MySQLConn cx(dir_);
    std::unique_ptr<sql::PreparedStatement> ps(cx.get()->prepareStatement(
        "SELECT id,source_id,dest_id,amount,type,IFNULL(UNIX_TIMESTAMP(ts), ts) AS ts_sec,note FROM transactions WHERE source_id=? OR dest_id=? ORDER BY id"));
    ps->setUInt64(1, accId); ps->setUInt64(2, accId);
    std::unique_ptr<sql::ResultSet> rs(ps->executeQuery());
    std::vector<Transaction> v;
    while (rs->next()) {
        Transaction tr(
            rs->getUInt64("id"),
            rs->getUInt64("source_id"),
            rs->getUInt64("dest_id"),
            rs->getDouble("amount"),
            static_cast<TransactionType>(rs->getInt("type")),
            DateTime{ static_cast<std::time_t>(rs->getUInt64("ts_sec")) },
            rs->getString("note")
        );
        v.push_back(tr);
    }
    return v;
}

std::vector<Transaction> DBHandler::getAllTransactions() const {
    MySQLConn cx(dir_);
    std::unique_ptr<sql::Statement> st(cx.get()->createStatement());
    std::unique_ptr<sql::ResultSet> rs(st->executeQuery("SELECT id,source_id,dest_id,amount,type,IFNULL(UNIX_TIMESTAMP(ts), ts) AS ts_sec,note FROM transactions ORDER BY id"));
    std::vector<Transaction> v;
    while (rs->next()) {
        v.emplace_back(
            rs->getUInt64("id"),
            rs->getUInt64("source_id"),
            rs->getUInt64("dest_id"),
            rs->getDouble("amount"),
            static_cast<TransactionType>(rs->getInt("type")),
            DateTime{ static_cast<std::time_t>(rs->getUInt64("ts_sec")) },
            rs->getString("note")
        );
    }
    return v;
}

double DBHandler::getGlobalSavingsInterest() const {
    try {
        MySQLConn cx(dir_);
        std::unique_ptr<sql::Statement> st(cx.get()->createStatement());
        std::unique_ptr<sql::ResultSet> rs(st->executeQuery("SELECT rate FROM meta LIMIT 1"));
        if (rs->next()) return rs->getDouble("rate");
    } catch (const std::exception &) {
        // ignore and return default
    }
    return 0.02;
}

void DBHandler::setGlobalSavingsInterest(double r) {
    MySQLConn cx(dir_);
    try {
        std::unique_ptr<sql::PreparedStatement> ps(cx.get()->prepareStatement(
            "INSERT INTO meta(id,rate) VALUES(1, ?) ON DUPLICATE KEY UPDATE rate=VALUES(rate)"));
        ps->setDouble(1, r);
        ps->execute();
    } catch (const sql::SQLException &) {
        std::unique_ptr<sql::Statement> st(cx.get()->createStatement());
        try { st->execute("ALTER TABLE meta ADD COLUMN rate DOUBLE NOT NULL DEFAULT 0.02"); } catch (const sql::SQLException &) {}
        try { st->execute("ALTER TABLE meta ADD COLUMN id INT NOT NULL DEFAULT 1"); } catch (const sql::SQLException &) {}
        try { st->execute("ALTER TABLE meta ADD PRIMARY KEY (id)"); } catch (const sql::SQLException &) {}
        try {
            std::unique_ptr<sql::PreparedStatement> ps2(cx.get()->prepareStatement(
                "INSERT INTO meta(id,rate) VALUES(1, ?) ON DUPLICATE KEY UPDATE rate=VALUES(rate)"));
            ps2->setDouble(1, r);
            ps2->execute();
        } catch (const sql::SQLException &) {
            // Final fallback
            try { st->execute("UPDATE meta SET rate=" + std::to_string(r)); } catch (const sql::SQLException &) {}
            try { st->execute("INSERT INTO meta(rate) SELECT " + std::to_string(r) + " WHERE NOT EXISTS (SELECT 1 FROM meta LIMIT 1)"); } catch (const sql::SQLException &) {}
        }
    }
}

#endif // USE_MYSQL