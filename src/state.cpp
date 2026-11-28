#include "clinic/state.hpp"

#include <sqlite_orm/sqlite_orm.h>

#include <chrono>
#include <iomanip>
#include <sstream>
#include <stdexcept>

namespace clinic {

TicketStateContext::TicketStateContext(std::string state) : state_(std::move(state)) {}

const std::string& TicketStateContext::state() const {
    return state_;
}

bool TicketStateContext::canTransitionTo(const std::string& nextState) const {
    if (state_ == TICKET_REGISTERED) {
        return nextState == TICKET_WAITING || nextState == TICKET_CANCELLED;
    }
    if (state_ == TICKET_WAITING) {
        return nextState == TICKET_ACCEPTED || nextState == TICKET_CANCELLED;
    }
    return false;
}

void TicketStateContext::transitionTo(const std::string& nextState) {
    if (!canTransitionTo(nextState)) {
        throw std::invalid_argument("Некоректний перехід стану талона: " +
                                    state_ + " -> " + nextState);
    }
    state_ = nextState;
}

TicketStateRepository::TicketStateRepository(ClinicStorage& storage)
    : storage_(storage) {}

void TicketStateRepository::transition(int ticketId,
                                       const std::string& nextState) {
    const bool committed = storage_.transaction([&] {
        auto ticket = storage_.get_optional<AppointmentTicket>(ticketId);
        if (!ticket) {
            throw std::invalid_argument("Талон з вказаним ID не знайдено.");
        }

        TicketStateContext context(ticket->state);
        const std::string fromState = context.state();
        context.transitionTo(nextState);

        const auto now = std::chrono::system_clock::now();
        const auto time = std::chrono::system_clock::to_time_t(now);
        std::ostringstream timestamp;
        timestamp << std::put_time(std::gmtime(&time), "%Y-%m-%d %H:%M:%S");

        ticket->state = nextState;
        storage_.update(*ticket);
        storage_.insert(TicketStateHistory{
            0, ticketId, fromState, nextState, timestamp.str()});
        return true;
    });
    if (!committed) {
        throw std::runtime_error("Не вдалося зафіксувати перехід стану талона.");
    }
}

std::vector<TicketStateHistory> TicketStateRepository::getHistory(
    int ticketId) const {
    return storage_.get_all<TicketStateHistory>(
        sqlite_orm::where(
            sqlite_orm::c(&TicketStateHistory::ticketId) == ticketId),
        sqlite_orm::order_by(&TicketStateHistory::id));
}

}
