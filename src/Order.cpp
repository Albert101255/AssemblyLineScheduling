#include "Order.h"
#include <cctype>
#include <iomanip>
#include <sstream>

namespace assembly {

int Order::calculateDuration() const {
    return quantity * processingTimePerUnit;
}

bool Order::parseTimeHHMM(const std::string& hhmm, int& outMinutesFromShift) {
    // Trim surrounding whitespace
    std::size_t start = hhmm.find_first_not_of(" \t\r\n");
    if (start == std::string::npos) {
        return false;
    }
    std::size_t end = hhmm.find_last_not_of(" \t\r\n");
    std::string trimmed = hhmm.substr(start, end - start + 1);

    std::size_t colonPos = trimmed.find(':');
    if (colonPos == std::string::npos || colonPos == 0 || colonPos == trimmed.size() - 1) {
        return false;
    }

    std::string hourStr = trimmed.substr(0, colonPos);
    std::string minStr = trimmed.substr(colonPos + 1);
    if (minStr.size() != 2) {
        return false;
    }

    for (char c : hourStr) {
        if (!std::isdigit(static_cast<unsigned char>(c))) return false;
    }
    for (char c : minStr) {
        if (!std::isdigit(static_cast<unsigned char>(c))) return false;
    }

    int hours = 0;
    int mins = 0;
    try {
        hours = std::stoi(hourStr);
        mins = std::stoi(minStr);
    } catch (...) {
        return false;
    }

    if (hours < 0 || mins < 0 || mins >= 60) {
        return false;
    }

    int totalMinutesFromMidnight = hours * 60 + mins;
    if (totalMinutesFromMidnight < SHIFT_START_MINUTES) {
        // Before 08:00 shift start
        return false;
    }

    outMinutesFromShift = totalMinutesFromMidnight - SHIFT_START_MINUTES;
    return true;
}

std::string Order::formatTimeHHMM(int minutesFromShift) {
    if (minutesFromShift < 0) {
        return "--:--";
    }
    int total = SHIFT_START_MINUTES + minutesFromShift;
    int hours = total / 60;
    int mins = total % 60;

    std::ostringstream oss;
    oss << std::setfill('0') << std::setw(2) << hours
        << ':' << std::setfill('0') << std::setw(2) << mins;
    return oss.str();
}

std::string Order::statusToString(OrderStatus s) {
    switch (s) {
        case OrderStatus::PENDING:   return "PENDING";
        case OrderStatus::COMPLETED: return "COMPLETED";
        case OrderStatus::CANCELLED: return "CANCELLED";
    }
    return "UNKNOWN";
}

std::string Order::deadlineStatusToString(DeadlineStatus ds) {
    switch (ds) {
        case DeadlineStatus::UNSCHEDULED: return "UNSCHEDULED";
        case DeadlineStatus::ON_TIME:     return "ON TIME";
        case DeadlineStatus::DELAYED:     return "DELAYED";
    }
    return "UNKNOWN";
}

bool Order::validate(std::string& errorMessage) const {
    if (orderId.empty() || orderId.find_first_not_of(" \t\r\n") == std::string::npos) {
        errorMessage = "Order ID cannot be empty.";
        return false;
    }
    if (productName.empty() || productName.find_first_not_of(" \t\r\n") == std::string::npos) {
        errorMessage = "Product name cannot be empty.";
        return false;
    }
    if (quantity <= 0) {
        errorMessage = "Quantity must be a positive integer.";
        return false;
    }
    if (processingTimePerUnit <= 0) {
        errorMessage = "Processing time per unit must be a positive integer (minutes).";
        return false;
    }
    if (arrivalTime < 0) {
        errorMessage = "Arrival time cannot be earlier than shift start (08:00).";
        return false;
    }
    if (deadline < 0) {
        errorMessage = "Deadline cannot be earlier than shift start (08:00).";
        return false;
    }
    if (deadline < arrivalTime) {
        errorMessage = "Deadline cannot be earlier than arrival time.";
        return false;
    }
    return true;
}

} // namespace assembly
