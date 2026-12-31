#ifndef ARRAY_QUEUE_H
#define ARRAY_QUEUE_H

#include "IOrderQueue.h"
#include <cstddef>
#include <string>

namespace assembly {

// Fixed-capacity Circular Array Queue implementation.
// Demonstrates contiguous memory storage, modulo wraparound indexing,
// overflow/underflow protection, and order-preserving cancellation.
class ArrayQueue : public IOrderQueue {
public:
    static constexpr std::size_t DEFAULT_CAPACITY = 100;

    explicit ArrayQueue(std::size_t capacity = DEFAULT_CAPACITY);
    ~ArrayQueue() override;

    // Disable copy to keep raw buffer ownership clear (RAII), allow move.
    ArrayQueue(const ArrayQueue&) = delete;
    ArrayQueue& operator=(const ArrayQueue&) = delete;
    ArrayQueue(ArrayQueue&& other) noexcept;
    ArrayQueue& operator=(ArrayQueue&& other) noexcept;

    bool enqueue(const Order& order) override;
    bool dequeue(Order& outOrder) override;
    bool front(Order& outOrder) const override;
    bool isEmpty() const override;
    bool isFull() const override;
    std::size_t size() const override;

    bool cancelOrder(const std::string& orderId, Order& cancelledOrder) override;
    bool findOrder(const std::string& orderId, Order& outOrder) const override;
    void display(std::ostream& os) const override;
    void traverse(const std::function<void(const Order&)>& visitor) const override;
    void clear() override;

    std::string implementationName() const override;
    std::size_t memoryUsageBytes() const override;

    std::size_t capacity() const;
    std::size_t getFrontIndex() const;
    std::size_t getRearIndex() const;

private:
    Order* buffer_;
    std::size_t capacity_;
    std::size_t front_;
    std::size_t rear_;
    std::size_t count_;
};

} // namespace assembly

#endif // ARRAY_QUEUE_H
