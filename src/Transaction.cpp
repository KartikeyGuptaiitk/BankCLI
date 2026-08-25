#include "Transaction.h"
#include "Utils.h"
#include <sstream>

Transaction::Transaction(TransactionId id, AccountId src, AccountId dest, double amount,
                         TransactionType type, const DateTime &ts, const std::string &note)
: id_(id), sourceAccount_(src), destinationAccount_(dest), amount_(amount), type_(type), timestamp_(ts), note_(note) {}

std::string Transaction::serialize() const {
    std::ostringstream oss;
    oss << id_ << '|' << sourceAccount_ << '|' << destinationAccount_ << '|' << amount_ << '|' << static_cast<int>(type_) << '|' << timestamp_.epochSeconds << '|' << note_;
    return oss.str();
}

Transaction Transaction::deserialize(const std::string &line) {
    auto parts = Utils::split(line, '|');
    if (parts.size() < 7) return {};
    Transaction t;
    t.id_ = std::stoull(parts[0]);
    t.sourceAccount_ = std::stoull(parts[1]);
    t.destinationAccount_ = std::stoull(parts[2]);
    t.amount_ = std::stod(parts[3]);
    t.type_ = static_cast<TransactionType>(std::stoi(parts[4]));
    t.timestamp_.epochSeconds = static_cast<time_t>(std::stoll(parts[5]));
    t.note_ = parts[6];
    return t;
}
