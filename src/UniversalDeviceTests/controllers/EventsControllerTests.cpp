#include <filesystem>
#include <limits>
#include <optional>
#include <variant>

#include <boost/hof/first_of.hpp>
#include <catch2/catch_all.hpp>
#include <catch2/catch_test_macros.hpp>

#include "DeviceDescription.hpp"
#include "Enums.hpp"
#include "Event.hpp"
#include "EventUtils.hpp"
#include "EventsController.hpp"
#include "Provider.hpp"
#include "Receiver.hpp"
#include "RelayState.hpp"
#include "Storage.hpp"
#include "ThermometerEvent.hpp"
#include "ThermostatEvent.hpp"
#include "TimerEvent.hpp"
#include "Uuid.hpp"

TEST_CASE("EventsController") {
    std::filesystem::path dbPath = std::filesystem::temp_directory_path() / "test.db";
    if (std::filesystem::exists(dbPath))
        std::filesystem::remove(dbPath);

    try {
        Storage storage{ dbPath };

        EventsController eventController{ &storage };

        REQUIRE(eventController.List().size() == 0);
        REQUIRE(eventController.GetByProvider(Uuid{}).size() == 0);
        REQUIRE(eventController.GetById(Uuid{}).has_value() == false);

        TimerEvent timerEvent{
            ._hour = 1,
            ._minute = 2,
        };
        timerEvent._provider = ClientProvider{};
        Event event = timerEvent;
        REQUIRE(eventController.Add(event) == true);

        REQUIRE(eventController.List().size() == 1);
        REQUIRE(eventController.GetById(GetEventId(event)).has_value() == true);

        std::visit(boost::hof::first_of([](TimerEvent& timerEvent) { timerEvent._hour = 3; }, [](const auto&) {}), event);

        std::optional<Event> updatedEvent = eventController.Update(event);
        REQUIRE(updatedEvent.has_value() == true);
        REQUIRE(std::visit(boost::hof::first_of([](const TimerEvent& timerEvent) -> bool { return timerEvent._hour == 3; },
                                                [](const auto&) -> bool { return false; }),
                           event) == true);

        std::optional<Event> updatedEvent2 = eventController.SetActivity(GetEventId(updatedEvent.value()), false);
        REQUIRE(updatedEvent2.has_value() == true);
        REQUIRE(GetEventActivity(updatedEvent2.value()) == false);

        std::optional<Event> updatedEvent3 = eventController.SetActivity(Uuid{}, false);
        REQUIRE(updatedEvent3.has_value() == false);

        std::optional<Event> updatedEvent4 = eventController.SetActivity(Uuid{}, true);
        REQUIRE(updatedEvent4.has_value() == false);

        REQUIRE(eventController.Delete(GetEventId(event)) == true);
        REQUIRE(eventController.Delete(Uuid{}) == false);

        REQUIRE(eventController.List().size() == 0);
        REQUIRE(eventController.GetById(GetEventId(event)).has_value() == false);
    } catch (...) {
        REQUIRE(false);
    }

    std::filesystem::remove(dbPath);
}

TEST_CASE("Thermometer event with missing temperature is not added") {
    std::filesystem::path dbPath = std::filesystem::temp_directory_path() / "test.db";
    if (std::filesystem::exists(dbPath))
        std::filesystem::remove(dbPath);

    try {
        Storage storage{ dbPath };
        EventsController eventController{ &storage };

        ThermometerEvent thermometerEvent{
            ._temperature = std::numeric_limits<float>::lowest(),
            ._lower = true,
        };
        thermometerEvent._provider = DeviceDescription{
            ._type = DeviceType::Thermometer,
            ._id = Uuid{},
        };
        thermometerEvent._receiver = Receiver{
            ._type = DeviceType::Relay,
            ._id = Uuid{},
        };
        thermometerEvent._command = RelayState{
            ._state = 1,
        };

        REQUIRE(eventController.Add(thermometerEvent) == false);
        REQUIRE(eventController.List().size() == 0);
        REQUIRE(eventController.GetById(GetEventId(thermometerEvent)).has_value() == false);

        EventsController reloadedController{ &storage };
        REQUIRE(reloadedController.List().size() == 0);
        REQUIRE(reloadedController.GetById(GetEventId(thermometerEvent)).has_value() == false);
    } catch (...) {
        REQUIRE(false);
    }

    std::filesystem::remove(dbPath);
}

TEST_CASE("Thermostat event with missing temperature is not added") {
    std::filesystem::path dbPath = std::filesystem::temp_directory_path() / "test.db";
    if (std::filesystem::exists(dbPath))
        std::filesystem::remove(dbPath);

    try {
        Storage storage{ dbPath };
        EventsController eventController{ &storage };

        ThermostatEvent thermostatEvent{
            ._temperature = std::numeric_limits<float>::lowest(),
        };
        thermostatEvent._provider = DeviceDescription{
            ._type = DeviceType::Thermometer,
            ._id = Uuid{},
        };
        thermostatEvent._receiver = Receiver{
            ._type = DeviceType::Relay,
            ._id = Uuid{},
        };

        REQUIRE(eventController.Add(thermostatEvent) == false);
        REQUIRE(eventController.List().size() == 0);
        REQUIRE(eventController.GetById(GetEventId(thermostatEvent)).has_value() == false);

        EventsController reloadedController{ &storage };
        REQUIRE(reloadedController.List().size() == 0);
        REQUIRE(reloadedController.GetById(GetEventId(thermostatEvent)).has_value() == false);
    } catch (...) {
        REQUIRE(false);
    }

    std::filesystem::remove(dbPath);
}

TEST_CASE("Thermometer event with missing temperature is not updated") {
    std::filesystem::path dbPath = std::filesystem::temp_directory_path() / "test.db";
    if (std::filesystem::exists(dbPath))
        std::filesystem::remove(dbPath);

    try {
        Storage storage{ dbPath };
        EventsController eventController{ &storage };

        ThermometerEvent thermometerEvent{
            ._temperature = 5.0f,
            ._lower = true,
        };
        thermometerEvent._provider = DeviceDescription{
            ._type = DeviceType::Thermometer,
            ._id = Uuid{},
        };
        thermometerEvent._receiver = Receiver{
            ._type = DeviceType::Relay,
            ._id = Uuid{},
        };
        thermometerEvent._command = RelayState{
            ._state = 1,
        };
        Event event = thermometerEvent;
        REQUIRE(eventController.Add(event) == true);

        std::get<ThermometerEvent>(event)._temperature = std::numeric_limits<float>::lowest();
        REQUIRE(eventController.Update(event).has_value() == false);

        const std::optional<Event> storedEvent = eventController.GetById(GetEventId(event));
        REQUIRE(storedEvent.has_value() == true);
        REQUIRE(std::holds_alternative<ThermometerEvent>(storedEvent.value()) == true);
        REQUIRE(std::get<ThermometerEvent>(storedEvent.value())._temperature == 5.0f);

        EventsController reloadedController{ &storage };
        const std::optional<Event> reloadedEvent = reloadedController.GetById(GetEventId(event));
        REQUIRE(reloadedEvent.has_value() == true);
        REQUIRE(std::get<ThermometerEvent>(reloadedEvent.value())._temperature == 5.0f);
    } catch (...) {
        REQUIRE(false);
    }

    std::filesystem::remove(dbPath);
}

TEST_CASE("Thermostat event with missing temperature is not updated") {
    std::filesystem::path dbPath = std::filesystem::temp_directory_path() / "test.db";
    if (std::filesystem::exists(dbPath))
        std::filesystem::remove(dbPath);

    try {
        Storage storage{ dbPath };
        EventsController eventController{ &storage };

        ThermostatEvent thermostatEvent{
            ._temperature = 22.0f,
        };
        thermostatEvent._provider = DeviceDescription{
            ._type = DeviceType::Thermometer,
            ._id = Uuid{},
        };
        thermostatEvent._receiver = Receiver{
            ._type = DeviceType::Relay,
            ._id = Uuid{},
        };
        Event event = thermostatEvent;
        REQUIRE(eventController.Add(event) == true);

        std::get<ThermostatEvent>(event)._temperature = std::numeric_limits<float>::lowest();
        REQUIRE(eventController.Update(event).has_value() == false);

        const std::optional<Event> storedEvent = eventController.GetById(GetEventId(event));
        REQUIRE(storedEvent.has_value() == true);
        REQUIRE(std::holds_alternative<ThermostatEvent>(storedEvent.value()) == true);
        REQUIRE(std::get<ThermostatEvent>(storedEvent.value())._temperature == 22.0f);

        EventsController reloadedController{ &storage };
        const std::optional<Event> reloadedEvent = reloadedController.GetById(GetEventId(event));
        REQUIRE(reloadedEvent.has_value() == true);
        REQUIRE(std::get<ThermostatEvent>(reloadedEvent.value())._temperature == 22.0f);
    } catch (...) {
        REQUIRE(false);
    }

    std::filesystem::remove(dbPath);
}
