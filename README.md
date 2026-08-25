# Banking System CLI (C++)
classDiagram
    class Account {
        +AccountId id_
        +CustomerId ownerId_
        +AccountType type_
        +double balance_
        +bool approved_
        +getId()
        +getOwnerId()
        +getBalance()
        +deposit(amount)
        +withdraw(amount)
        +serialize()
    }

    class SavingsAccount {
        +double interestRate_
        +getInterestRate()
        +setInterestRate(r)
        +getAccountTypeName()
        +serialize()
    }

    class CurrentAccount {
        +double overdraftLimit_
        +getOverdraftLimit()
        +setOverdraftLimit(v)
        +withdraw(amount)
        +getAccountTypeName()
        +serialize()
    }

    class Customer {
        +CustomerId id_
        +string name_
        +string pinHash_
        +serialize()
    }

    class Transaction {
        +TransactionId id_
        +AccountId sourceAccount_
        +AccountId destinationAccount_
        +double amount_
        +TransactionType type_
        +DateTime timestamp_
        +string note_
        +serialize()
    }

    class AccountFactory {
        +create(type,id,owner,initialDeposit,param,approved)
    }

    class OperationResult {
        +OperationStatus status
        +string message
        +ok()
        +invalid()
        +nf()
    }

    class DBHandler {
        +load()
        +save()
        +addCustomer(c)
        +addAccount(acc)
        +addTransaction(t)
        +getCustomer(id)
        +getAccountsByCustomer(cid)
        +getTransactionsForAccount(accId)
        +setGlobalSavingsInterest(r)
    }

    class BankManager {
        -db_: DBHandler
        -adminLogged_: bool
        +initialize(dir)
        +adminLogin(user,pass)
        +registerCustomer(name,pin)
        +createAccount(cid,type,initialDeposit,param)
        +deposit(owner,accId,amount,note)
        +withdraw(owner,accId,amount,note)
        +transfer(owner,from,to,amount,note)
        +deleteAccount(owner,accId)
        +approveAccount(id,approve)
        +setSavingsInterestRate(r)
        +generateReport()
        +saveAll()
    }

    Account <|-- SavingsAccount
    Account <|-- CurrentAccount
    AccountFactory ..> Account
    BankManager --> DBHandler
    DBHandler o--> Account
    DBHandler o--> Customer
    DBHandler o--> Transaction
    BankManager ..> AccountFactory
    BankManager ..> OperationResult
    BankManager ..> Transaction


A simple, modular, object-oriented banking system demonstrating:

- Inheritance (`Account` -> `SavingsAccount` / `CurrentAccount`)
- Encapsulation & composition (`Customer` owns accounts, `Transaction` records)
- Singleton pattern (`BankManager`)
- (Optional) Factory pattern for account creation
- Persistence (text files by default; optional MySQL backend)

## Features

Customer:
- Create account (Savings / Current)
- Deposit, Withdraw
- Transfer between accounts
- View transaction history

Admin:
- View all accounts / customers (now with detailed per-customer report)
- Approve or reject new accounts (optional toggle logic)
- Update interest rates (Savings)
- Generate reports (totals, counts, aggregate balances, plus per-customer account details)

## Getting Started

### Clone
```bash
git clone https://github.com/<your-username>/<repo-name>.git
cd <repo-name>
```

### PIN Policy
Customer PINs must be exactly 4 numeric digits (0-9). Input is rejected until it matches. PINs are stored using `std::hash` (demo only – not secure for production; no salting, no rate limiting, no masking yet).

### Data Persistence
Flat text files under `data/` (default mode):
```
data/
	customers.txt
	accounts.txt
	transactions.txt
	meta.txt
```
They are ignored by Git (except for an empty `.gitkeep`) so fresh clones start clean. Delete them to reset state.

## Setup Guide

### 1. Install Toolchain
| Platform | Recommended | Notes |
|----------|-------------|-------|
| Windows  | MSVC via Visual Studio Build Tools OR MSYS2 MinGW | Ensure `cl` or `g++` is on PATH. For MSVC open a "x64 Native Tools" prompt. |
| Linux    | g++ / clang + CMake from package manager | `sudo apt install build-essential cmake` (Debian/Ubuntu). |
| macOS    | Xcode Command Line Tools + Homebrew CMake | `xcode-select --install`, then `brew install cmake`. |

Verify:
```bash
cmake --version
g++ --version
```

### 2. Clone Repository
```bash
git clone https://github.com/<your-username>/<repo-name>.git
cd <repo-name>
```

### 3. (Optional) Clean Start
If `data/` contains prior runs, wipe it:
```bash
rm -f data/*.txt  # Linux/macOS
del data\*.txt    # Windows (cmd)
```

### 4. Configure & Build (CMake)
Windows (PowerShell):
```powershell
cmake -S . -B build
cmake --build build --config Release
```
Linux/macOS:
```bash
cmake -S . -B build
cmake --build build --config Release
```

Executable output locations:
```
Windows: build/Release/banking_cli.exe (or build/Debug/ if no config specified)
Linux/macOS: build/banking_cli
```

### 5. Direct Compile (Fallback)
```bash
g++ -std=c++17 src/*.cpp -I include -o banking_cli   # Linux/macOS
g++ -std=c++17 src\*.cpp -I include -o banking_cli.exe  # Windows
```

### 6. Run
```bash
./banking_cli            # Linux/macOS direct
banking_cli.exe          # Windows direct
build/Release/banking_cli.exe  # CMake Release
```

### 7. First-Time Use
1. Choose Customer Login/Register.
2. Enter 0 to register.
3. Provide name + valid 4-digit PIN.
4. Create account (Savings or Current). For Current, overdraft is enforced: you may withdraw up to balance + overdraft.
5. Perform operations (deposit, withdraw, transfer).
6. Admin mode (admin/admin123) for reporting.

### 8. Resetting Data
Delete text files in `data/` (keep the directory itself). New counters will start from their last persisted values unless `meta.txt` is removed.

### 9. MySQL Backend (optional)
You can use MySQL instead of text files. The app supports auto-creating and migrating tables on first run.
```bash
cmake -S . -B build -DBUILD_WITH_SQLITE=ON
cmake --build build --config Release
```
If CMake fails to find SQLite, install development headers (e.g., `sudo apt install libsqlite3-dev`).

### 10. Troubleshooting
| Symptom | Cause | Fix |
|---------|-------|-----|
| `cmake: command not found` | CMake not installed / not on PATH | Install CMake and reopen terminal |
| `g++: command not found` | Compiler missing | Install build tools (MSYS2, build-essential, Xcode tools) |
| Runtime shows stale customers/accounts | Old files in `data/` | Delete `data/*.txt` and rerun |
| Wrong PIN always rejected | Using non 4-digit PIN | Ensure exactly 4 numeric digits |
| Account operations fail | Using account not owned or not created | List accounts (option 6) to confirm ID |

### 11. Extending the Project
Add new account types by subclassing `Account` and updating `AccountFactory`. For a database backend, implement a new persistence class mirroring `DBHandler` API and inject it into `BankManager` (refactor toward an interface).

### 12. Security Notice
Current hashing is not secure. Before production use, add: salted password hashing (e.g., Argon2), rate limiting, masked input, audit logging, and encrypted storage.


## Build

## Use MySQL as the backend (optional)

You can switch persistence from flat files to MySQL for better concurrency and easier integrations.

1) Install MySQL Server and Connector/C++ 8
- Install MySQL Server and the "MySQL Connector/C++" 8.x package.
- Ensure the connector provides headers (mysql/jdbc.h) and a library (mysqlcppconn8 or mysqlcppconn).

2) Create the database and load schema (optional)
You can run the provided script, but the app can also auto-create/alter the schema on first run:
```sql
CREATE DATABASE IF NOT EXISTS banker;
USE banker;
SOURCE data/schema.mysql.sql;
```

3) Configure connection
Copy and edit config:
```
data/dbconfig.example.ini -> data/dbconfig.ini
```

4) Build with MySQL flag (Windows PowerShell example)
```powershell
cmake -S . -B build -DBUILD_WITH_MYSQL=ON -DCMAKE_PREFIX_PATH="C:/Program Files/MySQL/Connector C++ 8.0"
cmake --build build --config Release
```
If discovery fails, pass include/library explicitly (classic API):
```powershell
cmake -S . -B build -DBUILD_WITH_MYSQL=ON -DMYSQLCPPCONN_INCLUDE_DIR="C:/path/to/include" -DMYSQLCPPCONN_LIB="C:/path/to/lib/mysqlcppconn.lib"
```

5) Run
```powershell
build\Release\banking_cli.exe
```

Notes
- With MySQL enabled, the app reads `data/dbconfig.ini`. The flat files in `data/` are not used.
- Without the flag, it defaults to the text-file storage under `data/`.
 - On Windows, ensure the MySQL Connector DLL (e.g., `mysqlcppconn-9-vs14.dll`) is in the same folder as the exe or on PATH.

### Prerequisites
- CMake >= 3.15
- A C++17 compiler (MSVC, MinGW g++, or clang++)

### Configure & Build (Preferred: CMake)

```bash
cmake -S . -B build
cmake --build build --config Release
```
On Windows if `cmake` is not on PATH yet, you can still compile directly with `g++` (MinGW / MSYS2):

```bash
g++ -std=c++17 src\*.cpp -I include -o banking_cli.exe
```

### Enable SQLite (future enhancement)
```bash
cmake -S . -B build -DBUILD_WITH_SQLITE=ON
cmake --build build --config Release
```

## Run
```bash
# With CMake (Release)
build/Release/banking_cli.exe

# Or direct compile fallback
banking_cli.exe
```

### Quick Demo Flow
1. Run the executable.
2. Customer Login/Register → enter `0` to register → provide name + 4‑digit PIN.
3. Create a Savings or Current account (enter interest rate or overdraft limit).
4. Perform deposit / withdraw / transfer.
5. Admin login: username `admin`, password `admin123` → view detailed report or set interest.

### Admin Credentials
```
admin / admin123
```

Data files (if using text mode) are stored under `data/`.

## New/Notable Features
- Detailed Admin Report: Shows per-customer accounts with type, balance, and rate/overdraft limit, along with totals.
- Overdraft Enforcement: Current accounts cannot withdraw beyond balance + overdraft.
- Delete Account: Customers can delete their account (only when balance is zero). Use Customer menu option 7.
- MySQL Auto-migrate: On first run with MySQL, tables are created/altered if missing columns are detected, and the `meta` row is initialized.

## Troubleshooting (MySQL mode)
- Access denied for user 'root'@'localhost': Check `data/dbconfig.ini` username/password.
- Missing columns (e.g., `source_id`, `rate`): App will attempt to auto-migrate. If issues persist, run `data/schema.mysql.sql` manually in Workbench.
- Incorrect datetime value for `ts`: App falls back to using `FROM_UNIXTIME()` when the column is DATETIME/TIMESTAMP.
- Missing DLLs on Windows: Place the MySQL Connector DLL next to the exe or add its folder to PATH.

## Code Layout
```
include/   # Headers
src/       # Implementations
data/      # Persisted flat files (accounts, customers, transactions, meta)
```

## Roadmap / Next Steps
- Account approval workflow (pending vs approved accounts)
- Interest accrual batch job for savings accounts
- Stronger authentication (salted hashing, masking, lockouts)
- Unit tests & CI pipeline
- SQLite backend implementation behind an interface
- JSON/CSV export for reports
- Encryption at rest for data files

## License
MIT (add a LICENSE file if you plan to publish)
