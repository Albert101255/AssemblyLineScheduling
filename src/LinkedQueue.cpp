#include "LinkedQueue.h"
#include <iomanip>

namespace assembly {

LinkedQueue::LinkedQueue()
    : front_(nullptr),
      rear_(nullptr),
      count_(0) {}

LinkedQueue::~LinkedQueue() {
    clear();
}

LinkedQueue::LinkedQueue(LinkedQueue&& other) noexcept
    : front_(other.front_),
      rear_(other.rear_),
      count_(other.count_) {
    other.front_ = nullptr;
    other.rear_ = nullptr;
    other.count_ = 0;
}

LinkedQueue& LinkedQueue::operator=(LinkedQueue&& other) noexcept {
    if (this != &other) {
        clear();
        front_ = other.front_;
        rear_ = other.rear_;
        count_ = other.count_;

        other.front_ = nullptr;
        other.rear_ = nullptr;
        other.count_ = 0;
    }
    return *this;
}

bool LinkedQueue::enqueue(const Order& order) {
    Node* newNode = new Node(order);
    if (rear_ == nullptr) {
        // Queue was empty: both front_ and rear_ point to the new node.
        front_ = newNode;
        rear_ = newNode;
    } else {
        rear_->next = newNode;
        rear_ = newNode;
    }
    ++count_;
    return true;
}

bool LinkedQueue::dequeue(Order& outOrder) {
    if (isEmpty()) {
        return false;
    }
    Node* temp = front_;
    outOrder = temp->data;
    front_ = front_->next;
    if (front_ == nullptr) {
        // Queue became empty after removing the only node.
        rear_ = nullptr;
    }
    delete temp;
    --count_;
    return true;
}

bool LinkedQueue::front(Order& outOrder) const {
    if (isEmpty()) {
        return false;
    }
    outOrder = front_->data;
    return true;
}

bool LinkedQueue::isEmpty() const {
    return front_ == nullptr;
}

bool LinkedQueue::isFull() const {
    // Singly linked list grows dynamically (bounded only by system RAM).
    return false;
}

std::size_t LinkedQueue::size() const {
    return count_;
}

bool LinkedQueue::cancelOrder(const std::string& orderId, Order& cancelledOrder) {
    Node* curr = front_;
    Node* prev = nullptr;

    while (curr != nullptr) {
        if (curr->data.orderId == orderId) {
            cancelledOrder = curr->data;

            if (prev == nullptr && curr->next == nullptr) {
                // Case 1: Only one node in the queue
                front_ = nullptr;
                rear_ = nullptr;
            } else if (prev == nullptr) {
                // Case 2: First node (front)
                front_ = curr->next;
            } else if (curr->next == nullptr) {
                // Case 3: Last node (rear)
                prev->next = nullptr;
                rear_ = prev;
            } else {
                // Case 4: Middle node
                prev->next = curr->next;
            }

            delete curr;
            --count_;
            return true;
        }
        prev = curr;
        curr = curr->next;
    }
    return false;
}

bool LinkedQueue::findOrder(const std::string& orderId, Order& outOrder) const {
    Node* curr = front_;
    while (curr != nullptr) {
        if (curr->data.orderId == orderId) {
            outOrder = curr->data;
            return true;
        }
        curr = curr->next;
    }
    return false;
}

void LinkedQueue::display(std::ostream& os) const {
    if (isEmpty()) {
        os << "Pending queue is empty. [LinkedQueue: size=0]\n";
        return;
    }

    os << "Pending Orders [Singly LinkedQueue | size=" << count_ << "]:\n";
    os << std::left
       << std::setw(8)  << "Pos"
       << std::setw(12) << "Order ID"
       << std::setw(24) << "Product"
       << std::setw(8)  << "Qty"
       << std::setw(10) << "Arrival"
       << std::setw(10) << "Dur(min)"
       << std::setw(10) << "Deadline"
       << "\n";
    os << std::string(82, '-') << "\n";

    std::size_t pos = 1;
    for (Node* curr = front_; curr != nullptr; curr = curr->next, ++pos) {
        const Order& o = curr->data;
        os << std::left
           << std::setw(8)  << pos
           << std::setw(12) << o.orderId
           << std::setw(24) << o.productName.substr(0, 22)
           << std::setw(8)  << o.quantity
           << std::setw(10) << Order::formatTimeHHMM(o.arrivalTime)
           << std::setw(10) << o.calculateDuration()
           << std::setw(10) << Order::formatTimeHHMM(o.deadline)
           << "\n";
    }
}

void LinkedQueue::traverse(const std::function<void(const Order&)>& visitor) const {
    for (Node* curr = front_; curr != nullptr; curr = curr->next) {
        visitor(curr->data);
    }
}

void LinkedQueue::clear() {
    Node* curr = front_;
    while (curr != nullptr) {
        Node* next = curr->next;
        delete curr;
        curr = next;
    }
    front_ = nullptr;
    rear_ = nullptr;
    count_ = 0;
}

std::string LinkedQueue::implementationName() const {
    return "LinkedQueue (Singly Linked List)";
}

std::size_t LinkedQueue::memoryUsageBytes() const {
    return sizeof(LinkedQueue) + count_ * sizeof(Node);
}

} // namespace assembly
