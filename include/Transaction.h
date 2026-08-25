#pragma once
#include "Types.h"
#include <string>

class Transaction {
public:
    Transaction() = default;
    Transaction(TransactionId id, AccountId src, AccountId dest, double amount,
                TransactionType type, const DateTime &ts, const std::string &note = "");

    TransactionId getId() const { return id_; }
    AccountId getSource() const { return sourceAccount_; }
    AccountId getDestination() const { return destinationAccount_; }
    double getAmount() const { return amount_; }
    TransactionType getType() const { return type_; }
    const DateTime & getTimestamp() const { return timestamp_; }
    const std::string & getNote() const { return note_; }

    std::string serialize() const; // to line
    static Transaction deserialize(const std::string &line);
private:
    TransactionId id_{};
    AccountId sourceAccount_{}; // 0 if not applicable (e.g. deposit)
    AccountId destinationAccount_{}; // 0 if not applicable
    double amount_{};
    TransactionType type_{};
    DateTime timestamp_{};
    std::string note_;
};
