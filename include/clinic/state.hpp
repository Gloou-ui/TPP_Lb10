#pragma once

#include "clinic/storage.hpp"

#include <string>
#include <vector>

namespace clinic {

inline constexpr const char* TICKET_REGISTERED = "registered";
inline constexpr const char* TICKET_WAITING = "waiting";
inline constexpr const char* TICKET_ACCEPTED = "accepted";
inline constexpr const char* TICKET_CANCELLED = "cancelled";

class TicketStateContext {
public:
    explicit TicketStateContext(std::string state);

    const std::string& state() const;
    bool canTransitionTo(const std::string& nextState) const;
    void transitionTo(const std::string& nextState);

private:
    std::string state_;
};

class TicketStateRepository {
public:
    explicit TicketStateRepository(ClinicStorage& storage);

    void transition(int ticketId, const std::string& nextState);
    std::vector<TicketStateHistory> getHistory(int ticketId) const;

private:
    ClinicStorage& storage_;
};

}
