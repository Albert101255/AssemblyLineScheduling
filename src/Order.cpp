#include "Order.h"
#include <cctype>
#include <iomanip>
#include <limits>
#include <sstream>

namespace assembly {

bool Order::calculateDurationSafe(long long& outDuration) const {
    if (quantity <= 0 || processingTimePerUnit <= 0) {
        return false;
    }
    constexpr long long kMax = std::numeric_limits<long long>::max();
    if (quantity > kMax / processingTimePerUnit) {
        return false;
    }
    outDuration = quantity * processingTimePerUnit;
    return true;
}

long long Order::calculateDuration() const {
    long long dur = 0;
    if (!calculateDurationSafe(dur)) {
        return 0;
    }
    return dur;
}

bool Order::parseTimeHHMM(const std::string& hhmm, long long& outMinutesFromShift) {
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
    if (minStr.size() != 2 || hourStr.size() > 2) {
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

    // Strict 24-hour clock validation (00:00 through 23:59)
    if (hours < 0 || hours > 23 || mins < 0 || mins >= 60) {
        return false;
    }

    long long totalMinutesFromMidnight = static_cast<long long>(hours) * 60 + mins;
    if (totalMinutesFromMidnight < SHIFT_START_MINUTES) {
        // Before 08:00 shift start
        return false;
    }

    outMinutesFromShift = totalMinutesFromMidnight - SHIFT_START_MINUTES;
    return true;
}

std::string Order::formatTimeHHMM(long long minutesFromShift) {
    if (minutesFromShift < 0) {
        return "--:--";
    }
    constexpr long long kMinutesPerDay = 24LL * 60LL;
    long long dayOffset = minutesFromShift / kMinutesPerDay;
    long long timeOfDay = minutesFromShift % kMinutesPerDay + SHIFT_START_MINUTES;
    dayOffset += timeOfDay / kMinutesPerDay;
    timeOfDay %= kMinutesPerDay;
    long long hours = timeOfDay / 60;
    long long mins = timeOfDay % 60;

    std::ostringstream oss;
    oss << std::setfill('0') << std::setw(2) << hours
        << ':' << std::setfill('0') << std::setw(2) << mins;
    if (dayOffset == 1) {
        oss << " (+1 day)";
    } else if (dayOffset > 1) {
        oss << " (+" << dayOffset << " days)";
    }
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
    long long dur = 0;
    if (!calculateDurationSafe(dur)) {
        errorMessage = "Processing duration overflows 64-bit integer range.";
        return false;
    }
    if (arrivalTime < 0 || arrivalTime > MAX_MINUTES_FROM_SHIFT) {
        errorMessage = "Arrival time must be within shift day (08:00 to 23:59).";
        return false;
    }
    if (deadline < 0 || deadline > MAX_MINUTES_FROM_SHIFT) {
        errorMessage = "Deadline must be within shift day (08:00 to 23:59).";
        return false;
    }
    if (deadline < arrivalTime) {
        errorMessage = "Deadline cannot be earlier than arrival time.";
        return false;
    }
    constexpr long long kMax = std::numeric_limits<long long>::max();
    if (arrivalTime > kMax - dur) {
        errorMessage = "Completion time would overflow 64-bit integer range.";
        return false;
    }
    return true;
}

} // namespace assembly
