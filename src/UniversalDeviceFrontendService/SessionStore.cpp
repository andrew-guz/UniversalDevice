#include "SessionStore.hpp"

#include <chrono>
#include <mutex>
#include <optional>
#include <string>

#include "Enums.hpp"
#include "Uuid.hpp"

std::string SessionStore::Create(const std::string& login, const AccountType accountType) {
    const std::string sessionId = Uuid().data();
    const std::lock_guard<std::mutex> lockGuard{ _mutex };
    _sessions[sessionId] = Record{
        ._login = login,
        ._accountType = accountType,
        ._expires = std::chrono::system_clock::now() + std::chrono::seconds(10 * 24 * 60 * 60),
    };

    return sessionId;
}

std::optional<Session> SessionStore::Find(const std::string& sessionId) {
    const std::lock_guard<std::mutex> lockGuard{ _mutex };
    const auto iter = _sessions.find(sessionId);
    if (iter == _sessions.end())
        return std::nullopt;

    if (iter->second._expires <= std::chrono::system_clock::now()) {
        _sessions.erase(iter);
        return std::nullopt;
    }

    return Session{
        ._login = iter->second._login,
        ._accountType = iter->second._accountType,
    };
}

void SessionStore::Remove(const std::string& sessionId) {
    if (sessionId.empty())
        return;

    const std::lock_guard<std::mutex> lockGuard{ _mutex };
    _sessions.erase(sessionId);
}
