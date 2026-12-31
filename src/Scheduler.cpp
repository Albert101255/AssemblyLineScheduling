#include "Scheduler.h"
#include <algorithm>
#include <iomanip>
#include <limits>

namespace assembly {

Scheduler::Scheduler(std::unique_ptr<IOrderQueue> queue)
    : pendingQueue_(std::move(queue)) {}

long long Scheduler::stationAvailableAt() const {
    long long prevCompletion = hasCompletedOrder_ ? lastCompletionTime_ : 0LL;
    // Never schedule earlier than the current simulation clock.
    return std::max(currentTime_, prevCompletion);
}

bool Scheduler::registerOrder(const Order& order, std::string& errorMessage,
                              bool enforceChronologicalArrival) {
    if (!order.validate(errorMessage)) {
        return false;
    }
    if (registeredIds_.find(order.orderId) != registeredIds_.end()) {
        errorMessage = "Duplicate Order ID '" + order.orderId + "'. Order IDs must be unique.";
        return false;
    }
    if (enforceChronologicalArrival && lastEnqueuedArrival_ != -1 &&
        order.arrivalTime < lastEnqueuedArrival_) {
        errorMessage = "Out-of-order arrival time (" + Order::formatTimeHHMM(order.arrivalTime) +
                       "). Strict FCFS requires arrival >= " +
                       Order::formatTimeHHMM(lastEnqueuedArrival_) + ".";
        return false;
    }
    if (pendingQueue_->isFull()) {
        errorMessage = "Pending queue is full (capacity reached). Process or cancel an order first.";
        return false;
    }

    Order toInsert = order;
    long long dur = 0;
    if (!toInsert.calculateDurationSafe(dur)) {
        errorMessage = "Processing duration overflows 64-bit integer range.";
        return false;
    }
    toInsert.processingDuration = dur;
    toInsert.status = OrderStatus::PENDING;
    toInsert.deadlineStatus = DeadlineStatus::UNSCHEDULED;

    if (!pendingQueue_->enqueue(toInsert)) {
        errorMessage = "Failed to enqueue order.";
        return false;
    }

    registeredIds_.insert(toInsert.orderId);
    if (toInsert.arrivalTime > lastEnqueuedArrival_) {
        lastEnqueuedArrival_ = toInsert.arrivalTime;
    }
    return true;
}

bool Scheduler::peekNextOrder(Order& outOrder) const {
    return pendingQueue_->front(outOrder);
}

void Scheduler::displayPendingOrders(std::ostream& os) const {
    pendingQueue_->display(os);
}

std::size_t Scheduler::pendingCount() const {
    return pendingQueue_->size();
}

bool Scheduler::isPendingFull() const {
    return pendingQueue_->isFull();
}

bool Scheduler::isPendingEmpty() const {
    return pendingQueue_->isEmpty();
}

ProcessResult Scheduler::processNextOrder(bool allowClockAdvance) {
    ProcessResult result;
    Order next;

    if (!pendingQueue_->front(next)) {
        result.success = false;
        result.message = "No pending orders to process (queue is empty).";
        return result;
    }

    if (!allowClockAdvance && currentTime_ < next.arrivalTime) {
        result.success = false;
        result.message = "Cannot process order '" + next.orderId + "' before its arrival time (" +
                         Order::formatTimeHHMM(next.arrivalTime) + "). Current clock is " +
                         Order::formatTimeHHMM(currentTime_) + ".";
        return result;
    }

    long long dur = 0;
    if (!next.calculateDurationSafe(dur)) {
        result.success = false;
        result.message = "Cannot process order '" + next.orderId + "': processing duration overflow.";
        return result;
    }

    long long stationFreeAt = stationAvailableAt();
    long long startTime = std::max(next.arrivalTime, stationFreeAt);
    constexpr long long kMax = std::numeric_limits<long long>::max();
    if (startTime > kMax - dur) {
        result.success = false;
        result.message = "Cannot process order '" + next.orderId + "': completion time overflow.";
        return result;
    }

    // Remove from pending queue (FIFO dequeue)
    pendingQueue_->dequeue(next);

    // Core FCFS scheduling calculations (64-bit safe)
    next.processingDuration = dur;
    next.startTime = startTime;
    next.completionTime = startTime + dur;
    next.waitingTime = next.startTime - next.arrivalTime;
    next.turnaroundTime = next.completionTime - next.arrivalTime;
    next.deadlineStatus = (next.completionTime <= next.deadline)
                              ? DeadlineStatus::ON_TIME
                              : DeadlineStatus::DELAYED;
    next.status = OrderStatus::COMPLETED;

    lastCompletionTime_ = next.completionTime;
    currentTime_ = next.completionTime;
    hasCompletedOrder_ = true;

    completedOrders_.push_back(next);

    result.success = true;
    result.order = next;
    result.message = "Processed order '" + next.orderId + "' (" +
                     Order::formatTimeHHMM(next.startTime) + " -> " +
                     Order::formatTimeHHMM(next.completionTime) + ", " +
                     Order::deadlineStatusToString(next.deadlineStatus) + ").";
    return result;
}

int Scheduler::processAllOrders() {
    int count = 0;
    while (!pendingQueue_->isEmpty()) {
        ProcessResult r = processNextOrder(true);
        if (!r.success) break;
        ++count;
    }
    return count;
}

std::vector<Order> Scheduler::estimatePendingSchedule() const {
    std::vector<Order> projected;
    projected.reserve(pendingQueue_->size());

    long long simFreeAt = stationAvailableAt();
    constexpr long long kMax = std::numeric_limits<long long>::max();

    pendingQueue_->traverse([&](const Order& o) {
        Order est = o;
        long long dur = 0;
        if (!est.calculateDurationSafe(dur)) {
            return;
        }
        long long start = std::max(est.arrivalTime, simFreeAt);
        if (start > kMax - dur) {
            return;
        }
        est.processingDuration = dur;
        est.startTime = start;
        est.completionTime = start + dur;
        est.waitingTime = est.startTime - est.arrivalTime;
        est.turnaroundTime = est.completionTime - est.arrivalTime;
        est.deadlineStatus = (est.completionTime <= est.deadline)
                                 ? DeadlineStatus::ON_TIME
                                 : DeadlineStatus::DELAYED;
        simFreeAt = est.completionTime;
        projected.push_back(est);
    });

    return projected;
}

void Scheduler::displayEstimatedSchedule(std::ostream& os) const {
    std::vector<Order> projected = estimatePendingSchedule();
    if (projected.empty()) {
        os << "No pending orders to estimate.\n";
        return;
    }

    os << "\nEstimated Pending Schedule (" << projected.size()
       << " pending orders, starting from clock " << Order::formatTimeHHMM(stationAvailableAt())
       << "):\n";
    os << std::left
       << std::setw(10) << "Order ID"
       << std::setw(22) << "Product"
       << std::setw(6)  << "Qty"
       << std::setw(9)  << "Arrival"
       << std::setw(11) << "Est.Start"
       << std::setw(9)  << "Dur(min)"
       << std::setw(11) << "Est.Comp"
       << std::setw(9)  << "Est.Wait"
       << std::setw(10) << "Deadline"
       << std::setw(10) << "Est.Status"
       << "\n";
    os << std::string(107, '-') << "\n";

    for (const Order& o : projected) {
        os << std::left
           << std::setw(10) << o.orderId
           << std::setw(22) << o.productName.substr(0, 20)
           << std::setw(6)  << o.quantity
           << std::setw(9)  << Order::formatTimeHHMM(o.arrivalTime)
           << std::setw(11) << Order::formatTimeHHMM(o.startTime)
           << std::setw(9)  << o.processingDuration
           << std::setw(11) << Order::formatTimeHHMM(o.completionTime)
           << std::setw(9)  << o.waitingTime
           << std::setw(10) << Order::formatTimeHHMM(o.deadline)
           << std::setw(10) << Order::deadlineStatusToString(o.deadlineStatus)
           << "\n";
    }
}

void Scheduler::displayCompletionSchedule(std::ostream& os) const {
    if (completedOrders_.empty()) {
        os << "No completed orders yet.\n";
        return;
    }

    os << "\nCompletion Schedule (" << completedOrders_.size() << " completed orders):\n";
    os << std::left
       << std::setw(10) << "Order ID"
       << std::setw(22) << "Product"
       << std::setw(6)  << "Qty"
       << std::setw(9)  << "Arrival"
       << std::setw(9)  << "Start"
       << std::setw(9)  << "Dur(min)"
       << std::setw(12) << "Completion"
       << std::setw(9)  << "Waiting"
       << std::setw(10) << "Deadline"
       << std::setw(10) << "Status"
       << "\n";
    os << std::string(106, '-') << "\n";

    for (const Order& o : completedOrders_) {
        os << std::left
           << std::setw(10) << o.orderId
           << std::setw(22) << o.productName.substr(0, 20)
           << std::setw(6)  << o.quantity
           << std::setw(9)  << Order::formatTimeHHMM(o.arrivalTime)
           << std::setw(9)  << Order::formatTimeHHMM(o.startTime)
           << std::setw(9)  << o.processingDuration
           << std::setw(12) << Order::formatTimeHHMM(o.completionTime)
           << std::setw(9)  << o.waitingTime
           << std::setw(10) << Order::formatTimeHHMM(o.deadline)
           << std::setw(10) << Order::deadlineStatusToString(o.deadlineStatus)
           << "\n";
    }
}

const std::vector<Order>& Scheduler::completedOrders() const {
    return completedOrders_;
}

const std::vector<Order>& Scheduler::cancelledOrders() const {
    return cancelledOrders_;
}

bool Scheduler::cancelOrder(const std::string& orderId, std::string& message) {
    for (const Order& o : completedOrders_) {
        if (o.orderId == orderId) {
            message = "Cannot cancel order '" + orderId + "': order is already COMPLETED.";
            return false;
        }
    }
    for (const Order& o : cancelledOrders_) {
        if (o.orderId == orderId) {
            message = "Order '" + orderId + "' is already CANCELLED.";
            return false;
        }
    }

    Order cancelled;
    if (!pendingQueue_->cancelOrder(orderId, cancelled)) {
        message = "Order ID '" + orderId + "' not found in pending queue.";
        return false;
    }

    cancelled.status = OrderStatus::CANCELLED;
    cancelledOrders_.push_back(cancelled);
    message = "Order '" + orderId + "' cancelled and removed from pending queue (FIFO order preserved).";
    return true;
}

SchedulingStats Scheduler::computeStatistics() const {
    SchedulingStats s;
    s.totalCompleted = completedOrders_.size();
    s.totalPending = pendingQueue_->size();
    s.totalCancelled = cancelledOrders_.size();
    s.totalRegistered = s.totalCompleted + s.totalPending + s.totalCancelled;

    if (completedOrders_.empty()) {
        return s;
    }

    long long totalWait = 0;
    long long totalTurnaround = 0;
    long long busy = 0;

    for (const Order& o : completedOrders_) {
        busy += o.processingDuration;
        totalWait += o.waitingTime;
        totalTurnaround += o.turnaroundTime;
        if (o.deadlineStatus == DeadlineStatus::ON_TIME) {
            ++s.onTimeOrders;
        } else if (o.deadlineStatus == DeadlineStatus::DELAYED) {
            ++s.delayedOrders;
        }
    }

    s.totalBusyTime = busy;
    s.observationStart = completedOrders_.front().arrivalTime;
    s.observationEnd = completedOrders_.back().completionTime;
    s.observationWindow = s.observationEnd - s.observationStart;
    s.totalIdleTime = (s.observationWindow > busy) ? (s.observationWindow - busy) : 0LL;

    s.avgWaitingTime = static_cast<double>(totalWait) / static_cast<double>(s.totalCompleted);
    s.avgTurnaroundTime = static_cast<double>(totalTurnaround) / static_cast<double>(s.totalCompleted);
    if (s.observationWindow > 0) {
        s.utilizationPercent = (static_cast<double>(busy) / static_cast<double>(s.observationWindow)) * 100.0;
    }
    return s;
}

void Scheduler::displayStatistics(std::ostream& os) const {
    SchedulingStats s = computeStatistics();
    os << "\n========== Scheduling Statistics ==========\n";
    os << "Active Queue               : " << pendingQueue_->implementationName() << "\n";
    os << "Simulation Clock           : " << Order::formatTimeHHMM(currentTime_) << "\n";
    os << "Total Registered           : " << s.totalRegistered << "\n";
    os << "Total Completed            : " << s.totalCompleted << "\n";
    os << "Total Pending              : " << s.totalPending << "\n";
    os << "Total Cancelled            : " << s.totalCancelled << "\n";
    os << "Total Processing Time      : " << s.totalBusyTime << " min\n";
    os << std::fixed << std::setprecision(2);
    os << "Average Waiting Time       : " << s.avgWaitingTime << " min\n";
    os << "Average Turnaround         : " << s.avgTurnaroundTime << " min\n";
    os << "On-Time Orders             : " << s.onTimeOrders << "\n";
    os << "Delayed Orders             : " << s.delayedOrders << "\n";
    if (s.totalCompleted > 0) {
        os << "Observation Window         : " << Order::formatTimeHHMM(s.observationStart)
           << " -> " << Order::formatTimeHHMM(s.observationEnd)
           << " (" << s.observationWindow << " min)\n";
        os << "Total Idle Time            : " << s.totalIdleTime << " min\n";
        os << "Workstation Util.          : " << s.utilizationPercent << "%\n";
    } else {
        os << "Workstation Util.          : N/A (no completed orders)\n";
    }
    os << "Est. Structural Mem (Queue): " << pendingQueue_->memoryUsageBytes()
       << " bytes (excl. std::string heap & allocator metadata)\n";
    os << "===========================================\n";
}

long long Scheduler::currentTime() const {
    return currentTime_;
}

bool Scheduler::advanceClockTo(long long minutesFromShift, std::string& message) {
    if (minutesFromShift < currentTime_) {
        message = "Cannot move clock backward (current time: " +
                  Order::formatTimeHHMM(currentTime_) + ").";
        return false;
    }
    currentTime_ = minutesFromShift;
    message = "Simulation clock advanced to " + Order::formatTimeHHMM(currentTime_) + ".";
    return true;
}

std::string Scheduler::queueTypeName() const {
    return pendingQueue_->implementationName();
}

std::size_t Scheduler::queueMemoryBytes() const {
    return pendingQueue_->memoryUsageBytes();
}

void Scheduler::reset(std::unique_ptr<IOrderQueue> newQueue) {
    pendingQueue_ = std::move(newQueue);
    completedOrders_.clear();
    cancelledOrders_.clear();
    registeredIds_.clear();
    currentTime_ = 0;
    lastCompletionTime_ = 0;
    hasCompletedOrder_ = false;
    lastEnqueuedArrival_ = -1;
}

} // namespace assembly
