#pragma once

#include <functional>
#include <map>
#include <mutex>

#include <crow.h>
#include <crow/websocket.h>

#include "Singleton.hpp"
#include "Uuid.hpp"

class WebsocketsCache final : public Singleton<WebsocketsCache> {
public:
    void AddWebSocketConnection(const Uuid& id, crow::websocket::connection& connection);

    void DoForOne(const Uuid& id, std::function<void(crow::websocket::connection*)> function, bool* found = nullptr);

    void DoForAll(std::function<void(crow::websocket::connection*)> function);

    void DeleteWebSocketConnection(crow::websocket::connection& connection);

private:
    std::mutex _webSocketConnectionsMutex;
    std::map<Uuid, crow::websocket::connection*> _webSocketConnections;
};
