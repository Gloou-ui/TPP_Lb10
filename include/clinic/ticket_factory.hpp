#pragma once

#include "clinic/models.hpp"

namespace clinic {

class TicketCreator {
public:
    virtual ~TicketCreator() = default;
    virtual AppointmentTicket createRegistered(
        int doctorId,
        std::string patientName,
        std::string appointmentTime,
        int queueNumber,
        int durationMinutes,
        double urgency,
        int waitingMinutes,
        double priorityCategory) const = 0;
};

class StandardTicketCreator final : public TicketCreator {
public:
    AppointmentTicket createRegistered(
        int doctorId,
        std::string patientName,
        std::string appointmentTime,
        int queueNumber,
        int durationMinutes,
        double urgency,
        int waitingMinutes,
        double priorityCategory) const override;
};

}
