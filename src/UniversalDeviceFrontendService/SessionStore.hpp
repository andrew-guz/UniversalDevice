#pragma once

#include <chrono>
#include <mutex>
#include <optional>
#include <string>
#include <unordered_map>

#include "Enums.hpp"
#include "Singleton.hpp"

struct Session {
    std::string _login;
    AccountType _accountType = AccountType::Undefined;
};

class SessionStore final : public Singleton<SessionStore> {
public:
    SessionStore() = default;

    std::string Create(const std::string& login, AccountType accountType);

    std::optional<Session> Find(const std::string& sessionId);

    void Remove(const std::string& sessionId);

private:
    struct Record {
        std::string _login;
        AccountType _accountType = AccountType::Undefined;
        std::chrono::system_clock::time_point _expires;
    };

    std::mutex _mutex;
    std::unordered_map<std::string, Record> _sessions;
};
