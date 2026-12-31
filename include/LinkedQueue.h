#ifndef LINKED_QUEUE_H
#define LINKED_QUEUE_H

#include "IOrderQueue.h"
#include <cstddef>
#include <string>

namespace assembly {

// Singly Linked-List Queue implementation.
// Demonstrates dynamic growth, front/rear pointer maintenance,
// leak-free RAII cleanup, and first/middle/last/single-node deletion.
class LinkedQueue : public IOrderQueue {
public:
    struct Node {
        Order data;
        Node* next;
        explicit Node(const Order& order) : data(order), next(nullptr) {}
    };

    LinkedQueue();
    ~LinkedQueue() override;

    LinkedQueue(const LinkedQueue&) = delete;
    LinkedQueue& operator=(const LinkedQueue&) = delete;
    LinkedQueue(LinkedQueue&& other) noexcept;
    LinkedQueue& operator=(LinkedQueue&& other) noexcept;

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

private:
    Node* front_;
    Node* rear_;
    std::size_t count_;
};

} // namespace assembly

#endif // LINKED_QUEUE_H
