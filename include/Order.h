#ifndef ORDER_H
#define ORDER_H

#include <string>

namespace assembly {

constexpr int SHIFT_START_HOUR = 8;
constexpr int SHIFT_START_MINUTES = SHIFT_START_HOUR * 60; // 08:00 = 480 min from midnight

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
    int quantity = 0;
    int arrivalTime = 0;           // Integer minutes from shift start (08:00 = 0)
    int processingTimePerUnit = 0; // Minutes per PCB unit
    int deadline = 0;              // Integer minutes from shift start (08:00 = 0)

    // Scheduling results (populated when processed)
    int startTime = -1;
    int processingDuration = 0;
    int completionTime = -1;
    int waitingTime = 0;
    int turnaroundTime = 0;
    OrderStatus status = OrderStatus::PENDING;
    DeadlineStatus deadlineStatus = DeadlineStatus::UNSCHEDULED;

    // Helper functions
    int calculateDuration() const;
    static bool parseTimeHHMM(const std::string& hhmm, int& outMinutesFromShift);
    static std::string formatTimeHHMM(int minutesFromShift);
    static std::string statusToString(OrderStatus s);
    static std::string deadlineStatusToString(DeadlineStatus ds);

    // Validates core order input fields; returns true if valid, else sets errorMessage.
    bool validate(std::string& errorMessage) const;
};

} // namespace assembly

#endif // ORDER_H
