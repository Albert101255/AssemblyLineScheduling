#ifndef ORDER_H
#define ORDER_H

#include <string>

namespace assembly {

constexpr int SHIFT_START_HOUR = 8;
constexpr int SHIFT_START_MINUTES = SHIFT_START_HOUR * 60; // 08:00 = 480 min from midnight
constexpr long long MAX_MINUTES_FROM_SHIFT = (23 * 60 + 59) - SHIFT_START_MINUTES; // 23:59 = 959 min

enum class OrderStatus {
    PENDING,
    COMPLETED,
    CANCELLED
};

enum class DeadlineStatus {
    UNSCHEDULED,
    ON_TIME,
    DELAYED
};

struct Order {
    std::string orderId;
    std::string productName;
    long long quantity = 0;
    long long arrivalTime = 0;           // Integer minutes from shift start (08:00 = 0)
    long long processingTimePerUnit = 0; // Minutes per PCB unit
    long long deadline = 0;              // Integer minutes from shift start (08:00 = 0)

    // Scheduling results (populated when processed or estimated)
    long long startTime = -1;
    long long processingDuration = 0;
    long long completionTime = -1;
    long long waitingTime = 0;
    long long turnaroundTime = 0;
    OrderStatus status = OrderStatus::PENDING;
    DeadlineStatus deadlineStatus = DeadlineStatus::UNSCHEDULED;

    // Helper functions
    bool calculateDurationSafe(long long& outDuration) const;
    long long calculateDuration() const;
    static bool parseTimeHHMM(const std::string& hhmm, long long& outMinutesFromShift);
    static std::string formatTimeHHMM(long long minutesFromShift);
    static std::string statusToString(OrderStatus s);
    static std::string deadlineStatusToString(DeadlineStatus ds);

    // Validates core order input fields; returns true if valid, else sets errorMessage.
    bool validate(std::string& errorMessage) const;
};

} // namespace assembly

#endif // ORDER_H
