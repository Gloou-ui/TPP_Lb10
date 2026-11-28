#include "clinic/ticket_factory.hpp"

#include "clinic/state.hpp"

#include <cmath>
#include <stdexcept>

namespace clinic {

AppointmentTicket StandardTicketCreator::createRegistered(
    int doctorId,
    std::string patientName,
    std::string appointmentTime,
    int queueNumber,
    int durationMinutes,
    double urgency,
    int waitingMinutes,
    double priorityCategory) const {
    if (doctorId <= 0 || patientName.empty() ||
        appointmentTime.empty() || queueNumber <= 0 ||
        durationMinutes <= 0 || waitingMinutes < 0 ||
        !std::isfinite(urgency) || !std::isfinite(priorityCategory) ||
        urgency < 0.0 || urgency > 1.0 ||
        priorityCategory < 0.0 || priorityCategory > 1.0) {
        throw std::invalid_argument("Некоректні дані для реєстрації талона.");
    }

    AppointmentTicket ticket;
    ticket.doctorId = doctorId;
    ticket.patientName = std::move(patientName);
    ticket.appointmentTime = std::move(appointmentTime);
    ticket.queueNumber = queueNumber;
    ticket.durationMinutes = durationMinutes;
    ticket.state = TICKET_REGISTERED;
    ticket.urgency = urgency;
    ticket.waitingMinutes = waitingMinutes;
    ticket.priorityCategory = priorityCategory;
    return ticket;
}

}
