#include "BankManager.h"
#include "Utils.h"
#include <iostream>

static void customerMenu(CustomerId cid);
static void adminMenu();

int main() {
    try {
        auto &mgr = BankManager::instance();
        mgr.initialize("data");

        while (true) {
            std::cout << "\n=== Banking System ===\n";
            std::cout << "1. Customer Login/Register\n2. Admin Login\n0. Exit\nChoice: ";
            auto choice = Utils::readLine();
            if (choice == "1") {
                std::cout << "Enter existing Customer ID (or 0 to register): ";
                CustomerId cid = static_cast<CustomerId>(Utils::readInt());
                if (cid == 0) {
                    std::cout << "Enter name: "; std::string name = Utils::readLine();
                    std::string pin;
                    while (true) {
                        std::cout << "Choose 4-digit PIN: "; pin = Utils::readLine();
                        if (Utils::isFourDigitPin(pin)) break;
                        std::cout << "PIN must be exactly 4 digits (0-9).\n";
                    }
                    cid = mgr.registerCustomer(name, pin);
                    std::cout << "Registered. Your Customer ID: " << cid << "\n";
                    // Newly registered user is assumed authenticated
                    customerMenu(cid);
                } else {
                    std::string pin;
                    std::cout << "Enter PIN: "; pin = Utils::readLine();
                    if (!Utils::isFourDigitPin(pin)) { std::cout << "Invalid PIN format.\n"; continue; }
                    if (mgr.authenticateCustomer(cid, pin)) {
                        customerMenu(cid);
                    } else {
                        std::cout << "Invalid Customer ID or PIN.\n";
                    }
                }
            } else if (choice == "2") {
                std::cout << "Admin username: "; std::string u = Utils::readLine();
                std::cout << "Admin password: "; std::string p = Utils::readLine();
                if (mgr.adminLogin(u, p)) adminMenu(); else std::cout << "Invalid admin credentials.\n";
            } else if (choice == "0") {
                mgr.saveAll();
                std::cout << "Goodbye!\n"; break;
            } else {
                std::cout << "Invalid choice.\n";
            }
        }
        return 0;
    } catch (const std::exception &ex) {
        std::cerr << "\n[Error] " << ex.what() << "\n";
        std::cerr << "Hint: Ensure MySQL is running, data/dbconfig.ini is correct, and schema is applied (data/schema.mysql.sql).\n";
        return 1;
    } catch (...) {
        std::cerr << "\n[Error] Unknown fatal error occurred.\n";
        return 1;
    }
}

static void listAccounts(CustomerId cid) {
    auto &mgr = BankManager::instance();
    auto accounts = mgr.getCustomerAccounts(cid);
    std::cout << "Your Accounts:\n";
    for (auto &a : accounts) {
        std::cout << "  ID " << a->getId() << " | " << a->getAccountTypeName() << " | Balance: " << a->getBalance() << (a->isApproved()?"":" (PENDING)") << "\n";
    }
}

static void customerMenu(CustomerId cid) {
    auto &mgr = BankManager::instance();
    while (true) {
    std::cout << "\n-- Customer Menu --\n";
    std::cout << "1. Create Account\n2. Deposit\n3. Withdraw\n4. Transfer\n5. View Transactions\n6. List Accounts\n7. Delete Account\n0. Back\nChoice: ";
        auto c = Utils::readLine();
        if (c == "1") {
            std::cout << "Type (1=Savings 2=Current): "; int t = Utils::readInt();
            std::cout << "Initial deposit: "; double dep = Utils::readDouble();
            double param=0.0;
            if (t==1) { std::cout << "Interest rate (e.g., 0.02): "; param = Utils::readDouble(); }
            else { std::cout << "Overdraft limit: "; param = Utils::readDouble(); }
            auto id = mgr.createAccount(cid, t==1?AccountType::Savings:AccountType::Current, dep, param);
            std::cout << "Account created. ID: " << id << "\n";
        } else if (c == "2") {
            listAccounts(cid);
            auto owned = mgr.getCustomerAccounts(cid);
            if (owned.empty()) { std::cout << "You have no accounts. Create one first.\n"; continue; }
            std::cout << "Account ID: "; AccountId id = Utils::readInt();
            bool match=false; for (auto &a: owned) if (a->getId()==id) { match=true; break; }
            if (!match) { std::cout << "Not your account or does not exist.\n"; continue; }
            std::cout << "Amount: "; double amt = Utils::readDouble();
            auto res = mgr.deposit(cid, id, amt);
            std::cout << (res ? res.message : ("Error: " + res.message)) << "\n";
        }
        else if (c == "3") {
            listAccounts(cid);
            auto owned = mgr.getCustomerAccounts(cid);
            if (owned.empty()) { std::cout << "You have no accounts.\n"; continue; }
            std::cout << "Account ID: "; AccountId id = Utils::readInt();
            bool match=false; for (auto &a: owned) if (a->getId()==id) { match=true; break; }
            if (!match) { std::cout << "Not your account or does not exist.\n"; continue; }
            std::cout << "Amount: "; double amt = Utils::readDouble();
            auto res = mgr.withdraw(cid, id, amt);
            std::cout << (res ? res.message : ("Error: " + res.message)) << "\n";
        }
        else if (c == "4") {
            listAccounts(cid);
            auto owned = mgr.getCustomerAccounts(cid);
            if (owned.size() < 1) { std::cout << "You need at least one account.\n"; continue; }
            std::cout << "From ID: "; AccountId f = Utils::readInt();
            bool fromOwned=false; for (auto &a: owned) if (a->getId()==f) { fromOwned=true; break; }
            if (!fromOwned) { std::cout << "Source not your account.\n"; continue; }
            std::cout << "To ID: "; AccountId t = Utils::readInt();
            std::cout << "Amount: "; double amt = Utils::readDouble();
            auto res = mgr.transfer(cid, f, t, amt);
            std::cout << (res ? res.message : ("Error: " + res.message)) << "\n";
        }
        else if (c == "5") { listAccounts(cid); std::cout << "Account ID: "; AccountId id = Utils::readInt(); auto tx = mgr.getAccountTransactions(id); for (auto &t : tx) { std::cout << t.getId() << " | Amt: " << t.getAmount() << " | Type: " << (int)t.getType() << " | Note: " << t.getNote() << " | Time: " << t.getTimestamp().toString() << "\n"; } }
        else if (c == "6") { listAccounts(cid); }
        else if (c == "7") {
            listAccounts(cid);
            auto owned = mgr.getCustomerAccounts(cid);
            if (owned.empty()) { std::cout << "You have no accounts.\n"; continue; }
            std::cout << "Account ID to delete: "; AccountId id = Utils::readInt();
            bool match=false; for (auto &a: owned) if (a->getId()==id) { match=true; break; }
            if (!match) { std::cout << "Not your account or does not exist.\n"; continue; }
            auto res = mgr.deleteAccount(cid, id);
            std::cout << (res ? res.message : ("Error: " + res.message)) << "\n";
        }
        else if (c == "0") { mgr.saveAll(); break; }
        else std::cout << "Invalid.\n";
    }
}

static void adminMenu() {
    auto &mgr = BankManager::instance();
    while (true) {
        std::cout << "\n-- Admin Menu --\n1. Report Summary\n2. Set Savings Interest Rate\n0. Back\nChoice: ";
        auto c = Utils::readLine();
        if (c == "1") {
            auto r = mgr.generateReport();
            std::cout << "Customers: " << r.totalCustomers << " Accounts: " << r.totalAccounts << " Balance: " << r.aggregateBalance << " Pending: " << r.pendingApprovals << "\n";
            for (const auto &cust : r.details) {
                std::cout << "- Customer " << cust.id << " | " << cust.name << "\n";
                if (cust.accounts.empty()) {
                    std::cout << "    (no accounts)\n";
                } else {
                    for (const auto &acc : cust.accounts) {
                        std::string typeName = (acc.type==AccountType::Savings?"Savings":"Current");
                        std::cout << "    Account " << acc.id << " | " << typeName << " | Balance: " << acc.balance;
                        if (acc.type==AccountType::Savings) std::cout << " | Rate: " << acc.limitOrRate;
                        else std::cout << " | Overdraft: " << acc.limitOrRate;
                        if (!acc.approved) std::cout << " | PENDING";
                        std::cout << "\n";
                    }
                }
            }
        }
        else if (c == "2") { std::cout << "New savings interest rate: "; double r = Utils::readDouble(); mgr.setSavingsInterestRate(r); std::cout << "Updated.\n"; }
        else if (c == "0") { mgr.saveAll(); break; }
        else std::cout << "Invalid.\n";
    }
}
