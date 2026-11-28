#pragma once

#include <memory>
#include <string>
#include <vector>

namespace clinic {

enum class TicketEventType {
    Registered,
    ReceptionStarted
};

struct TicketEvent {
    TicketEventType type{};
    int ticketId{};
};

class TicketObserver {
public:
    virtual ~TicketObserver() = default;
    virtual void onTicketEvent(const TicketEvent& event) = 0;
};

class TicketEventSubject {
public:
    void attach(const std::shared_ptr<TicketObserver>& observer);
    void detach(const std::shared_ptr<TicketObserver>& observer);
    void notify(const TicketEvent& event);

private:
    std::vector<std::weak_ptr<TicketObserver>> observers_;
};

class QueueMonitor final : public TicketObserver {
public:
    void onTicketEvent(const TicketEvent& event) override;
};

class ReceptionJournal final : public TicketObserver {
public:
    void onTicketEvent(const TicketEvent& event) override;
};

}
