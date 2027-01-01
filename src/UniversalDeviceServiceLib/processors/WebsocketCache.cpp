#include <algorithm>
#include <functional>
#include <mutex>
#include <utility>

#include <crow/websocket.h>

#include "Uuid.hpp"
#include "WebsocketsCache.hpp"

void WebsocketsCache::AddWebSocketConnection(const Uuid& id, crow::websocket::connection& connection) {
    std::lock_guard<std::mutex> lock(_webSocketConnectionsMutex);
    auto iter = std::find_if(_webSocketConnections.begin(), _webSocketConnections.end(), [&id](const auto& p) { return p.first == id; });
    if (iter != _webSocketConnections.end() && iter->second != &connection)
        _webSocketConnections.erase(iter);
    _webSocketConnections.insert(std::make_pair(id, &connection));
}

void WebsocketsCache::DoForOne(const Uuid& id, std::function<void(crow::websocket::connection*)> function, bool* found) {
    std::lock_guard<std::mutex> lock(_webSocketConnectionsMutex);
    auto iter = std::find_if(_webSocketConnections.begin(), _webSocketConnections.end(), [&id](const auto& p) { return p.first == id; });
    if (iter != _webSocketConnections.end()) {
        if (found)
            *found = true;
        function(iter->second);
    }
}

void WebsocketsCache::DoForAll(std::function<void(crow::websocket::connection*)> function) {
    std::lock_guard<std::mutex> lock(_webSocketConnectionsMutex);
    for (auto iter = _webSocketConnections.begin(); iter != _webSocketConnections.end(); ++iter) {
        function(iter->second);
    }
}

void WebsocketsCache::DeleteWebSocketConnection(crow::websocket::connection& connection) {
    std::lock_guard<std::mutex> lock(_webSocketConnectionsMutex);
    for (auto iter = _webSocketConnections.begin(); iter != _webSocketConnections.end();) {
        if (iter->second == &connection)
            iter = _webSocketConnections.erase(iter);
        else
            ++iter;
    }
}
