#include "clinic/observer.hpp"

#include <exception>
#include <iostream>
#include <stdexcept>

namespace clinic {

void TicketEventSubject::attach(
    const std::shared_ptr<TicketObserver>& observer) {
    if (!observer) {
        throw std::invalid_argument("Підписник не може бути порожнім.");
    }
    for (auto iterator = observers_.begin(); iterator != observers_.end();) {
        if (auto activeObserver = iterator->lock()) {
            if (activeObserver == observer) {
                return;
            }
            ++iterator;
        } else {
            iterator = observers_.erase(iterator);
        }
    }
    observers_.emplace_back(observer);
}

void TicketEventSubject::detach(
    const std::shared_ptr<TicketObserver>& observer) {
    for (auto iterator = observers_.begin(); iterator != observers_.end();) {
        const auto activeObserver = iterator->lock();
        if (!activeObserver || activeObserver == observer) {
            iterator = observers_.erase(iterator);
        } else {
            ++iterator;
        }
    }
}

void TicketEventSubject::notify(const TicketEvent& event) {
    std::vector<std::shared_ptr<TicketObserver>> activeObservers;
    std::vector<std::weak_ptr<TicketObserver>> retainedObservers;
    activeObservers.reserve(observers_.size());
    retainedObservers.reserve(observers_.size());

    for (const auto& weakObserver : observers_) {
        if (auto observer = weakObserver.lock()) {
            activeObservers.push_back(observer);
            retainedObservers.emplace_back(observer);
        }
    }
    observers_.swap(retainedObservers);

    std::exception_ptr firstError;
    for (const auto& observer : activeObservers) {
        try {
            observer->onTicketEvent(event);
        } catch (...) {
            if (!firstError) {
                firstError = std::current_exception();
            }
        }
    }
    if (firstError) {
        std::rethrow_exception(firstError);
    }
}

void QueueMonitor::onTicketEvent(const TicketEvent& event) {
    if (event.type == TicketEventType::Registered) {
        std::cout << "[Монітор черги] Зареєстровано талон №" << event.ticketId
                  << '\n';
    } else if (event.type == TicketEventType::ReceptionStarted) {
        std::cout << "[Монітор черги] Почато прийом талона №" << event.ticketId
                  << '\n';
    }
}

void ReceptionJournal::onTicketEvent(const TicketEvent& event) {
    if (event.type == TicketEventType::Registered) {
        std::cout << "[Журнал прийомів] Запис реєстрації талона №"
                  << event.ticketId << '\n';
    } else if (event.type == TicketEventType::ReceptionStarted) {
        std::cout << "[Журнал прийомів] Початок прийому талона №"
                  << event.ticketId << '\n';
    }
}

}
