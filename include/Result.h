#pragma once
#include <string>

enum class OperationStatus {
    Success,
    InvalidInput,
    NotFound,
    NotOwned,
    NotApproved,
    InsufficientFunds,
    SameAccount,
    PersistenceError,
    InternalError
};

struct OperationResult {
    OperationStatus status{OperationStatus::InternalError};
    std::string message;

    explicit operator bool() const { return status == OperationStatus::Success; }

    static OperationResult ok(const std::string &msg="OK") { return {OperationStatus::Success, msg}; }
    static OperationResult invalid(const std::string &msg) { return {OperationStatus::InvalidInput, msg}; }
    static OperationResult nf(const std::string &msg) { return {OperationStatus::NotFound, msg}; }
    static OperationResult notOwned(const std::string &msg) { return {OperationStatus::NotOwned, msg}; }
    static OperationResult notApproved(const std::string &msg) { return {OperationStatus::NotApproved, msg}; }
    static OperationResult funds(const std::string &msg) { return {OperationStatus::InsufficientFunds, msg}; }
    static OperationResult same(const std::string &msg) { return {OperationStatus::SameAccount, msg}; }
    static OperationResult persist(const std::string &msg) { return {OperationStatus::PersistenceError, msg}; }
    static OperationResult internal(const std::string &msg) { return {OperationStatus::InternalError, msg}; }
};
