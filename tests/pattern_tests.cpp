#include "clinic/observer.hpp"
#include "clinic/priority_strategy.hpp"
#include "clinic/state.hpp"
#include "clinic/ticket_factory.hpp"
#include "clinic/ticket_repository.hpp"

#include <sqlite3.h>

#include <cmath>
#include <cstdio>
#include <functional>
#include <iostream>
#include <limits>
#include <memory>
#include <stdexcept>
#include <string>
#include <utility>

namespace {

void require(bool condition, const std::string& message) {
    if (!condition) {
        throw std::runtime_error(message);
    }
}

template <typename Callable>
void requireThrows(Callable&& callable, const std::string& message) {
    try {
        callable();
    } catch (const std::exception&) {
        return;
    }
    throw std::runtime_error(message);
}

class CountingObserver final : public clinic::TicketObserver {
public:
    explicit CountingObserver(
        std::function<void(const clinic::TicketEvent&)> callback = {})
        : callback_(std::move(callback)) {}

    void onTicketEvent(const clinic::TicketEvent& event) override {
        ++calls;
        if (callback_) {
            callback_(event);
        }
    }

    int calls{};

private:
    std::function<void(const clinic::TicketEvent&)> callback_;
};

int makeTicket(clinic::ClinicStorage& storage) {
    clinic::StandardTicketCreator creator;
    clinic::TicketRepository tickets(storage);
    return tickets.add(creator.createRegistered(
        1, "Тестовий пацієнт", "2026-11-27 09:00", 1, 20, 0.7, 30, 0.4));
}

void testStateTransitionsAndAtomicHistory() {
    constexpr const char* databasePath = "clinic_queue_patterns_test.db";
    std::remove(databasePath);
    struct DatabaseCleanup {
        const char* path;
        ~DatabaseCleanup() {
            std::remove(path);
        }
    } cleanup{databasePath};

    auto storage = clinic::createStorage(databasePath);
    storage.sync_schema();
    storage.insert(clinic::Doctor{0, "Лікар", "Терапевт", 101, "000"});
    const int ticketId = makeTicket(storage);

    clinic::TicketStateRepository states(storage);
    states.transition(ticketId, clinic::TICKET_WAITING);
    states.transition(ticketId, clinic::TICKET_ACCEPTED);

    const auto history = states.getHistory(ticketId);
    require(history.size() == 2, "State history should contain both transitions.");
    require(history[0].fromState == clinic::TICKET_REGISTERED &&
                history[0].toState == clinic::TICKET_WAITING &&
                history[1].fromState == clinic::TICKET_WAITING &&
                history[1].toState == clinic::TICKET_ACCEPTED,
            "State history should preserve transition order.");

    requireThrows(
        [&] { states.transition(ticketId, clinic::TICKET_WAITING); },
        "An accepted ticket must not transition back to waiting.");
    require(storage.get<clinic::AppointmentTicket>(ticketId).state ==
                clinic::TICKET_ACCEPTED &&
                states.getHistory(ticketId).size() == 2,
            "A rejected transition must not change the ticket or its history.");

    const int ticketWithBlockedHistory = makeTicket(storage);
    sqlite3* rawDatabase = nullptr;
    if (sqlite3_open(databasePath, &rawDatabase) != SQLITE_OK) {
        const std::string message =
            rawDatabase == nullptr ? "cannot open test database"
                                   : sqlite3_errmsg(rawDatabase);
        if (rawDatabase != nullptr) {
            sqlite3_close(rawDatabase);
        }
        throw std::runtime_error(message);
    }
    char* errorMessage = nullptr;
    const int triggerResult = sqlite3_exec(
        rawDatabase,
        "CREATE TRIGGER reject_ticket_history BEFORE INSERT ON "
        "ticket_state_history BEGIN SELECT RAISE(ABORT, 'history write "
        "blocked'); END;",
        nullptr, nullptr, &errorMessage);
    const std::string triggerError =
        errorMessage == nullptr ? std::string{} : errorMessage;
    sqlite3_free(errorMessage);
    sqlite3_close(rawDatabase);
    require(triggerResult == SQLITE_OK,
            "Could not create the history-failure trigger: " + triggerError);
    requireThrows(
        [&] { states.transition(ticketWithBlockedHistory, clinic::TICKET_WAITING); },
        "A history write failure should abort the state transition.");
    require(storage.get<clinic::AppointmentTicket>(ticketWithBlockedHistory)
                    .state == clinic::TICKET_REGISTERED &&
                states.getHistory(ticketWithBlockedHistory).empty(),
            "State update and history insertion must roll back atomically.");
}

void testPriorityStrategiesAndFactoryMethod() {
    const clinic::PriorityParameters parameters{0.8, 0.5, 0.25};
    clinic::MaximumNormalizedStrategy maximum;
    clinic::WeightedSumStrategy weighted;
    clinic::NormalizedWeightedSumStrategy normalized;
    require(std::abs(maximum.calculate(parameters) - 0.8) < 1e-9,
            "Maximum strategy should return the largest normalized input.");
    require(std::abs(weighted.calculate(parameters) - 0.65) < 1e-9,
            "Weighted sum should use urgency, waiting, and category weights.");
    require(std::abs(normalized.calculate(parameters) - (0.65 / 1.2)) < 1e-9,
            "Normalized weighted sum should normalize by total weight.");

    clinic::PriorityCalculator calculator(
        std::make_shared<clinic::MaximumNormalizedStrategy>());
    calculator.setStrategy(std::make_shared<clinic::WeightedSumStrategy>());
    require(std::abs(calculator.calculate(parameters) - 0.65) < 1e-9,
            "Priority strategy should be replaceable at runtime.");
    requireThrows(
        [&] {
            calculator.calculate(
                {std::numeric_limits<double>::quiet_NaN(), 0.5, 0.25});
        },
        "Non-finite priority inputs must be rejected.");

    clinic::StandardTicketCreator creator;
    const auto ticket = creator.createRegistered(
        1, "Пацієнт", "2026-11-27 09:00", 1, 20, 0.5, 10, 0.4);
    require(ticket.state == clinic::TICKET_REGISTERED,
            "Factory Method should create tickets in registered state.");
    requireThrows(
        [&] {
            creator.createRegistered(
                1, "Пацієнт", "2026-11-27 09:00", 1, 20,
                std::numeric_limits<double>::quiet_NaN(), 10, 0.4);
        },
        "Factory Method must reject non-finite urgency.");
}

void testObserverSubscriptionAndFanOut() {
    clinic::TicketEventSubject events;
    auto first = std::make_shared<CountingObserver>();
    auto second = std::make_shared<CountingObserver>(
        [](const clinic::TicketEvent&) {
            throw std::runtime_error("subscriber failed");
        });
    auto third = std::make_shared<CountingObserver>();
    events.attach(first);
    events.attach(first);
    events.attach(second);
    events.attach(third);

    requireThrows(
        [&] { events.notify({clinic::TicketEventType::Registered, 1}); },
        "Observer exceptions should be reported after notifying subscribers.");
    require(first->calls == 1 && second->calls == 1 && third->calls == 1,
            "Every active observer should receive the event even after an error.");

    events.detach(second);
    events.notify({clinic::TicketEventType::ReceptionStarted, 1});
    require(first->calls == 2 && second->calls == 1 && third->calls == 2,
            "Detached observers should stop receiving subsequent events.");
}

}

int main() {
    try {
        testStateTransitionsAndAtomicHistory();
        testPriorityStrategiesAndFactoryMethod();
        testObserverSubscriptionAndFanOut();
        std::cout << "All behavioral-pattern tests passed.\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "Behavioral-pattern test failed: " << error.what() << '\n';
        return 1;
    }
}
