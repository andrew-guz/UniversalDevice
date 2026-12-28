#include <memory>
#include <string>
#include <vector>

#include <catch2/catch_all.hpp>
#include <catch2/catch_test_macros.hpp>
#include <crow/http_request.h>
#include <crow/http_response.h>

#include "Account.hpp"
#include "AccountManager.hpp"
#include "Base64Helper.hpp"
#include "Constants.hpp"
#include "Defines.hpp"
#include "Enums.hpp"
#include "IAccountManagerInitializer.hpp"
#include "Middleware.hpp"

using namespace std::string_literals;

class MiddlewareAccountInitializer final : public IAccountManagerInitializer {
public:
    virtual ~MiddlewareAccountInitializer() = default;

    virtual void Initialize(std::vector<Account>& accounts) override {
        accounts.emplace_back(std::string(Constants::LoginService), "service-password", AccountType::Internal);
        accounts.emplace_back(std::string(Constants::LoginDevice), "device-password", AccountType::Internal);
        accounts.emplace_back("viewer", "viewer-password", AccountType::Viewer);
    }
};

bool MiddlewareAllows(crow::request& request) {
    Authorization authorization;
    Authorization::context context;
    crow::response response;
    authorization.before_handle(request, response, context);
    return !response.is_completed() && response.code != 401;
}

TEST_CASE("Authorization middleware version") {
    AccountManager::Instance()->Init(std::make_shared<MiddlewareAccountInitializer>());

    crow::request request;
    request.url = API_VERSION;
    request.upgrade = false;
    REQUIRE(MiddlewareAllows(request));
}

TEST_CASE("Authorization middleware REST") {
    AccountManager::Instance()->Init(std::make_shared<MiddlewareAccountInitializer>());

    crow::request anonymous;
    anonymous.url = API_CLIENT_DEVICES;
    anonymous.upgrade = false;
    REQUIRE_FALSE(MiddlewareAllows(anonymous));

    crow::request device;
    device.url = API_CLIENT_DEVICES;
    device.upgrade = false;
    device.add_header("Authorization", std::string{ "Basic " } + Base64Helper::ToBase64("device:device-password"));
    REQUIRE_FALSE(MiddlewareAllows(device));

    crow::request viewer;
    viewer.url = API_CLIENT_DEVICES;
    viewer.upgrade = false;
    viewer.add_header("Authorization", std::string{ "Basic " } + Base64Helper::ToBase64("viewer:viewer-password"));
    REQUIRE_FALSE(MiddlewareAllows(viewer));

    crow::request service;
    service.url = API_CLIENT_DEVICES;
    service.upgrade = false;
    service.add_header("Authorization", std::string{ "Basic " } + Base64Helper::ToBase64("service:service-password"));
    REQUIRE(MiddlewareAllows(service));
}

TEST_CASE("Authorization middleware websocket") {
    AccountManager::Instance()->Init(std::make_shared<MiddlewareAccountInitializer>());

    crow::request handshake;
    handshake.url = API_DEVICE_WEBSOCKETS;
    handshake.upgrade = true;
    REQUIRE(MiddlewareAllows(handshake));

    crow::request plainGet;
    plainGet.url = API_DEVICE_WEBSOCKETS;
    plainGet.upgrade = false;
    REQUIRE_FALSE(MiddlewareAllows(plainGet));
}
