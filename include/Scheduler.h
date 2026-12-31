#ifndef SCHEDULER_H
#define SCHEDULER_H

#include "IOrderQueue.h"
#include "Order.h"
#include <cstddef>
#include <memory>
#include <ostream>
#include <string>
#include <unordered_set>
#include <vector>

namespace assembly {

struct SchedulingStats {
    std::size_t totalRegistered = 0;
    std::size_t totalCompleted = 0;
    std::size_t totalPending = 0;
    std::size_t totalCancelled = 0;
    long long totalBusyTime = 0;
    long long totalIdleTime = 0;
    long long observationStart = 0;
    long long observationEnd = 0;
    long long observationWindow = 0;
    double avgWaitingTime = 0.0;
    double avgTurnaroundTime = 0.0;
    std::size_t onTimeOrders = 0;
    std::size_t delayedOrders = 0;
    double utilizationPercent = 0.0;
};

struct ProcessResult {
    bool success = false;
    std::string message;
    Order order;
};

class Scheduler {
public:
    explicit Scheduler(std::unique_ptr<IOrderQueue> queue);

    // Module 1: Order registration
    bool registerOrder(const Order& order, std::string& errorMessage,
                       bool enforceChronologicalArrival = true);

    // Module 2: Pending order management
    bool peekNextOrder(Order& outOrder) const;
    void displayPendingOrders(std::ostream& os) const;
    std::size_t pendingCount() const;
    bool isPendingFull() const;
    bool isPendingEmpty() const;

    // Module 3: Order processing (FCFS, non-preemptive)
    // If allowClockAdvance is false, refuses to process when currentTime < order.arrivalTime.
    ProcessResult processNextOrder(bool allowClockAdvance = true);
    int processAllOrders();

    // Module 4: Completion schedule & pending estimates
    std::vector<Order> estimatePendingSchedule() const;
    void displayEstimatedSchedule(std::ostream& os) const;
    void displayCompletionSchedule(std::ostream& os) const;
    const std::vector<Order>& completedOrders() const;
    const std::vector<Order>& cancelledOrders() const;

    // Module 5: Cancellation management
    bool cancelOrder(const std::string& orderId, std::string& message);

    // Module 6: Scheduling statistics
    SchedulingStats computeStatistics() const;
    void displayStatistics(std::ostream& os) const;

    // Clock & queue controls
    long long currentTime() const;
    bool advanceClockTo(long long minutesFromShift, std::string& message);
    std::string queueTypeName() const;
    std::size_t queueMemoryBytes() const;
    void reset(std::unique_ptr<IOrderQueue> newQueue);

private:
    long long stationAvailableAt() const;

    std::unique_ptr<IOrderQueue> pendingQueue_;
    std::vector<Order> completedOrders_;
    std::vector<Order> cancelledOrders_;
    std::unordered_set<std::string> registeredIds_;
    long long currentTime_ = 0;          // Simulation clock (minutes from 08:00)
    long long lastCompletionTime_ = 0;   // When workstation becomes free from prior job
    bool hasCompletedOrder_ = false;
    long long lastEnqueuedArrival_ = -1; // For strict chronological arrival enforcement
};

} // namespace assembly

#endif // SCHEDULER_H
