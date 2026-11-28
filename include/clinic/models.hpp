#pragma once

#include <string>

namespace clinic {

struct Doctor {
    int id{};
    std::string fullName;
    std::string specialty;
    int roomNumber{};
    std::string phone;
};

struct AppointmentTicket {
    int id{};
    int doctorId{};
    std::string patientName;
    std::string appointmentTime;
    int queueNumber{};
    int durationMinutes{};
    std::string state{"registered"};
    double urgency{};
    int waitingMinutes{};
    double priorityCategory{};
};

struct TicketStateHistory {
    int id{};
    int ticketId{};
    std::string fromState;
    std::string toState;
    std::string changedAt;
};

}
