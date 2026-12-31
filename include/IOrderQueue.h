#ifndef IORDER_QUEUE_H
#define IORDER_QUEUE_H

#include "Order.h"
#include <cstddef>
#include <functional>
#include <ostream>
#include <string>

namespace assembly {

// Abstract interface ensuring ArrayQueue and LinkedQueue expose identical
// logical operations so Scheduler and Benchmark never duplicate logic.
class IOrderQueue {
public:
    virtual ~IOrderQueue() = default;

    // Core FIFO queue operations
    virtual bool enqueue(const Order& order) = 0;
    virtual bool dequeue(Order& outOrder) = 0;
    virtual bool front(Order& outOrder) const = 0;
    virtual bool isEmpty() const = 0;
    virtual bool isFull() const = 0;
    virtual std::size_t size() const = 0;

    // Extended operations required by assembly line management
    virtual bool cancelOrder(const std::string& orderId, Order& cancelledOrder) = 0;
    virtual bool findOrder(const std::string& orderId, Order& outOrder) const = 0;
    virtual void display(std::ostream& os) const = 0;
    virtual void traverse(const std::function<void(const Order&)>& visitor) const = 0;
    virtual void clear() = 0;

    // Introspection helpers for reporting and benchmarking
    virtual std::string implementationName() const = 0;
    virtual std::size_t memoryUsageBytes() const = 0;
};

} // namespace assembly

#endif // IORDER_QUEUE_H
