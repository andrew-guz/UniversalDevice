#include "CommandsService.hpp"

#include <limits>
#include <optional>
#include <string>
#include <variant>

#include <boost/hof.hpp>
#include <boost/hof/match.hpp>
#include <crow.h>
#include <crow/app.h>
#include <crow/common.h>
#include <crow/http_request.h>
#include <crow/http_response.h>
#include <crow/websocket.h>
#include <nlohmann/json.hpp>
#include <nlohmann/json_fwd.hpp>

#include "BaseService.hpp"
#include "Command.hpp"
#include "CommandsController.hpp"
#include "Defines.hpp"
#include "Logger.hpp"
#include "Marshaling.hpp"
#include "Middleware.hpp"
#include "WebsocketsCache.hpp"

CommandsService::CommandsService(CrowApp& app, CommandsController& controller) :
    _controller(controller) //
{
    CROW_ROUTE(app, API_DEVICE_COMMANDS).methods(crow::HTTPMethod::GET)(ServiceExtension::bind(this, &CommandsService::GetCommands));
    CROW_ROUTE(app, API_DEVICE_COMMANDS).methods(crow::HTTPMethod::POST)(ServiceExtension::bind(this, &CommandsService::SetCommands));
}

crow::response CommandsService::GetCommands(const std::string& idString) const {
    try {
        const Uuid id = Uuid{ idString };
        const std::optional<Command> command = _controller.Get(id);
        if (command.has_value())
            return crow::response(crow::OK, static_cast<nlohmann::json>(command.value()).dump());
    } catch (...) {
        LOG_ERROR_MSG("Something went wrong in DeviceService::GetCommands");
        return crow::response(crow::BAD_REQUEST);
    }

    return crow::response(crow::OK, std::string());
}

crow::response CommandsService::SetCommands(const crow::request& request, const std::string& idString) {
    try {
        const Uuid id = Uuid{ idString };
        const Command command = nlohmann::json::parse(request.body).get<Command>();
        const bool missingRelayState =
            std::visit(boost::hof::match([](const RelayState& relayState) { return relayState._state == std::numeric_limits<int>::min(); },
                                         [](const ThermometerLedBrightness&) { return false; }),
                       command);
        if (missingRelayState)
            return crow::response(crow::BAD_REQUEST);
        if (_controller.AddOrUpdate(id, command)) {
            WebsocketsCache::Instance()->DoForOne(
                id, [&](crow::websocket::connection* connection) { connection->send_text(static_cast<nlohmann::json>(command).dump()); });
            return crow::response(crow::OK);
        }
    } catch (...) {
        LOG_ERROR_MSG("Something went wrong in DeviceService::SetCommands");
    }

    return crow::response(crow::BAD_REQUEST);
}
