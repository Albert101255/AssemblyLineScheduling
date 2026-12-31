#include "ArrayQueue.h"
#include <iomanip>
#include <stdexcept>

namespace assembly {

ArrayQueue::ArrayQueue(std::size_t capacity)
    : buffer_(nullptr),
      capacity_(capacity),
      front_(0),
      rear_(0),
      count_(0) {
    if (capacity_ == 0) {
        throw std::invalid_argument("ArrayQueue capacity must be greater than zero.");
    }
    buffer_ = new Order[capacity_];
}

ArrayQueue::~ArrayQueue() {
    delete[] buffer_;
    buffer_ = nullptr;
}

ArrayQueue::ArrayQueue(ArrayQueue&& other) noexcept
    : buffer_(other.buffer_),
      capacity_(other.capacity_),
      front_(other.front_),
      rear_(other.rear_),
      count_(other.count_) {
    other.buffer_ = nullptr;
    other.capacity_ = 0;
    other.front_ = 0;
    other.rear_ = 0;
    other.count_ = 0;
}

ArrayQueue& ArrayQueue::operator=(ArrayQueue&& other) noexcept {
    if (this != &other) {
        delete[] buffer_;
        buffer_ = other.buffer_;
        capacity_ = other.capacity_;
        front_ = other.front_;
        rear_ = other.rear_;
        count_ = other.count_;

        other.buffer_ = nullptr;
        other.capacity_ = 0;
        other.front_ = 0;
        other.rear_ = 0;
        other.count_ = 0;
    }
    return *this;
}

bool ArrayQueue::enqueue(const Order& order) {
    if (isFull()) {
        return false;
    }
    // Place new element at rear_ and advance circularly.
    buffer_[rear_] = order;
    rear_ = (rear_ + 1) % capacity_;
    ++count_;
    return true;
}

bool ArrayQueue::dequeue(Order& outOrder) {
    if (isEmpty()) {
        return false;
    }
    // Read oldest element at front_ and advance circularly.
    outOrder = buffer_[front_];
    front_ = (front_ + 1) % capacity_;
    --count_;
    if (count_ == 0) {
        // Reset indices cleanly when empty (optional, keeps visualization tidy).
        front_ = 0;
        rear_ = 0;
    }
    return true;
}

bool ArrayQueue::front(Order& outOrder) const {
    if (isEmpty()) {
        return false;
    }
    outOrder = buffer_[front_];
    return true;
}

bool ArrayQueue::isEmpty() const {
    return count_ == 0;
}

bool ArrayQueue::isFull() const {
    return count_ == capacity_;
}

std::size_t ArrayQueue::size() const {
    return count_;
}

bool ArrayQueue::cancelOrder(const std::string& orderId, Order& cancelledOrder) {
    if (isEmpty()) {
        return false;
    }

    // Locate target logical position i in [0, count_)
    std::size_t foundPos = count_;
    for (std::size_t i = 0; i < count_; ++i) {
        std::size_t idx = (front_ + i) % capacity_;
        if (buffer_[idx].orderId == orderId) {
            foundPos = i;
            cancelledOrder = buffer_[idx];
            break;
        }
    }

    if (foundPos == count_) {
        return false;
    }

    // Shift subsequent elements one slot toward front_ (preserving FIFO order)
    for (std::size_t i = foundPos; i + 1 < count_; ++i) {
        std::size_t dst = (front_ + i) % capacity_;
        std::size_t src = (front_ + i + 1) % capacity_;
        buffer_[dst] = buffer_[src];
    }

    // Step rear_ backward circularly and decrement count_
    rear_ = (rear_ + capacity_ - 1) % capacity_;
    --count_;
    if (count_ == 0) {
        front_ = 0;
        rear_ = 0;
    }
    return true;
}

bool ArrayQueue::findOrder(const std::string& orderId, Order& outOrder) const {
    for (std::size_t i = 0; i < count_; ++i) {
        std::size_t idx = (front_ + i) % capacity_;
        if (buffer_[idx].orderId == orderId) {
            outOrder = buffer_[idx];
            return true;
        }
    }
    return false;
}

void ArrayQueue::display(std::ostream& os) const {
    if (isEmpty()) {
        os << "Pending queue is empty. [ArrayQueue: capacity=" << capacity_
           << ", front=" << front_ << ", rear=" << rear_ << "]\n";
        return;
    }

    os << "Pending Orders [Circular ArrayQueue | size=" << count_ << "/" << capacity_
       << " | front=" << front_ << " | rear=" << rear_ << "]:\n";
    os << std::left
       << std::setw(10) << "Slot"
       << std::setw(12) << "Order ID"
       << std::setw(24) << "Product"
       << std::setw(8)  << "Qty"
       << std::setw(10) << "Arrival"
       << std::setw(10) << "Dur(min)"
       << std::setw(10) << "Deadline"
       << "\n";
    os << std::string(84, '-') << "\n";

    for (std::size_t i = 0; i < count_; ++i) {
        std::size_t idx = (front_ + i) % capacity_;
        const Order& o = buffer_[idx];
        os << std::left
           << std::setw(10) << ("[" + std::to_string(idx) + "]")
           << std::setw(12) << o.orderId
           << std::setw(24) << o.productName.substr(0, 22)
           << std::setw(8)  << o.quantity
           << std::setw(10) << Order::formatTimeHHMM(o.arrivalTime)
           << std::setw(10) << o.calculateDuration()
           << std::setw(10) << Order::formatTimeHHMM(o.deadline)
           << "\n";
    }
}

void ArrayQueue::traverse(const std::function<void(const Order&)>& visitor) const {
    for (std::size_t i = 0; i < count_; ++i) {
        std::size_t idx = (front_ + i) % capacity_;
        visitor(buffer_[idx]);
    }
}

void ArrayQueue::clear() {
    front_ = 0;
    rear_ = 0;
    count_ = 0;
}

std::string ArrayQueue::implementationName() const {
    return "ArrayQueue (Circular Array)";
}

std::size_t ArrayQueue::memoryUsageBytes() const {
    return sizeof(ArrayQueue) + capacity_ * sizeof(Order);
}

std::size_t ArrayQueue::capacity() const {
    return capacity_;
}

std::size_t ArrayQueue::getFrontIndex() const {
    return front_;
}

std::size_t ArrayQueue::getRearIndex() const {
    return rear_;
}

} // namespace assembly
