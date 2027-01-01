#include <limits>

#include <catch2/catch_all.hpp>
#include <catch2/catch_test_macros.hpp>
#include <nlohmann/json.hpp>
#include <nlohmann/json_fwd.hpp>

#include "Marshaling.hpp"
#include "MotionRelayValue.hpp"
#include "RelayState.hpp"
#include "RelayValue.hpp"
#include "ThermometerEvent.hpp"
#include "ThermometerValue.hpp"
#include "ThermostatEvent.hpp"

TEST_CASE("Thermometer value is missing when JSON has no value") {
    const ThermometerValue missing = nlohmann::json::object().get<ThermometerValue>();
    REQUIRE(missing._value == std::numeric_limits<float>::lowest());
}

TEST_CASE("Thermometer value is read from JSON and written back as a number") {
    const ThermometerValue present = nlohmann::json{ { "value", 21.5 } }.get<ThermometerValue>();
    REQUIRE(present._value != std::numeric_limits<float>::lowest());
    REQUIRE(present._value == 21.5f);

    const nlohmann::json stored = ThermometerValue{ ._value = 21.5f };
    REQUIRE(stored.at("value").is_number());
    REQUIRE(stored.at("value").get<float>() == 21.5f);
}

TEST_CASE("Relay state is missing when JSON has no state") {
    const RelayValue missing = nlohmann::json::object().get<RelayValue>();
    REQUIRE(missing._state == std::numeric_limits<int>::min());
}

TEST_CASE("Relay state off is read as zero") {
    const RelayValue off = nlohmann::json{ { "state", 0 } }.get<RelayValue>();
    REQUIRE(off._state != std::numeric_limits<int>::min());
    REQUIRE(off._state == 0);
}

TEST_CASE("Relay command state is read from JSON") {
    const RelayState command = nlohmann::json{ { "state", 1 } }.get<RelayState>();
    REQUIRE(command._state == 1);
}

TEST_CASE("Relay command state is missing when JSON has no state") {
    const RelayState missingCommand = nlohmann::json::object().get<RelayState>();
    REQUIRE(missingCommand._state == std::numeric_limits<int>::min());
}

TEST_CASE("Motion relay state is missing when JSON has no state") {
    const MotionRelayValue missing = nlohmann::json{ { "motion", true } }.get<MotionRelayValue>();
    REQUIRE(missing._motion);
    REQUIRE(missing._state == std::numeric_limits<int>::min());
}

TEST_CASE("Motion relay state is read from JSON") {
    const MotionRelayValue present = nlohmann::json{ { "motion", false }, { "state", 1 } }.get<MotionRelayValue>();
    REQUIRE(present._state == 1);
}

TEST_CASE("Thermometer event temperature is kept as a number") {
    const nlohmann::json thermometerJson = {
        { "id", "00000000-0000-0000-0000-000000000001" },
        { "name", "cold" },
        { "active", true },
        { "provider", { { "type", "thermometer" }, { "id", "00000000-0000-0000-0000-000000000002" } } },
        { "receiver", { { "type", "relay" }, { "id", "00000000-0000-0000-0000-000000000003" } } },
        { "type", "thermometer_event" },
        { "temperature", 5.0 },
        { "lower", true },
        { "command", { { "state", 1 } } },
    };
    const ThermometerEvent thermometerEvent = thermometerJson.get<ThermometerEvent>();
    REQUIRE(thermometerEvent._temperature != std::numeric_limits<float>::lowest());
    REQUIRE(thermometerEvent._temperature == 5.0f);

    const nlohmann::json saved = thermometerEvent;
    REQUIRE(saved.at("temperature").is_number());
    REQUIRE(saved.at("temperature").get<float>() == 5.0f);
}

TEST_CASE("Thermometer event temperature is missing when JSON has no temperature") {
    const nlohmann::json thermometerJson = {
        { "id", "00000000-0000-0000-0000-000000000001" },
        { "name", "cold" },
        { "active", true },
        { "provider", { { "type", "thermometer" }, { "id", "00000000-0000-0000-0000-000000000002" } } },
        { "receiver", { { "type", "relay" }, { "id", "00000000-0000-0000-0000-000000000003" } } },
        { "type", "thermometer_event" },
        { "lower", true },
        { "command", { { "state", 1 } } },
    };
    const ThermometerEvent missingTemperature = thermometerJson.get<ThermometerEvent>();
    REQUIRE(missingTemperature._temperature == std::numeric_limits<float>::lowest());
}

TEST_CASE("Thermostat event temperature is read from JSON") {
    const nlohmann::json thermostatJson = {
        { "id", "00000000-0000-0000-0000-000000000004" },
        { "name", "hold" },
        { "active", true },
        { "provider", { { "type", "thermometer" }, { "id", "00000000-0000-0000-0000-000000000002" } } },
        { "receiver", { { "type", "relay" }, { "id", "00000000-0000-0000-0000-000000000003" } } },
        { "type", "thermostat_event" },
        { "temperature", 22.0 },
        { "delta", 0.5 },
    };
    const ThermostatEvent thermostatEvent = thermostatJson.get<ThermostatEvent>();
    REQUIRE(thermostatEvent._temperature == 22.0f);
}
