#include "Benchmark.h"
#include "ArrayQueue.h"
#include "IOrderQueue.h"
#include "LinkedQueue.h"
#include <algorithm>
#include <chrono>
#include <fstream>
#include <iomanip>
#include <sstream>

namespace assembly {

namespace {

using Clock = std::chrono::steady_clock;

double elapsedMs(Clock::time_point start, Clock::time_point end) {
    return std::chrono::duration<double, std::milli>(end - start).count();
}

BenchmarkMetrics measureQueue(IOrderQueue& queue,
                              const std::vector<Order>& orders,
                              const std::vector<std::string>& cancelIds) {
    BenchmarkMetrics m;
    m.datasetSize = orders.size();
    m.queueType = queue.implementationName();
    m.cancelledCount = cancelIds.size();

    auto totalStart = Clock::now();

    // 1. Enqueue all orders
    auto t0 = Clock::now();
    for (const Order& o : orders) {
        queue.enqueue(o);
    }
    auto t1 = Clock::now();
    m.enqueueMs = elapsedMs(t0, t1);

    // Measure peak resident structure memory while queue is full
    m.memoryBytes = queue.memoryUsageBytes();

    // 2. Traverse / Display scan (no console I/O so DS cost is measured cleanly)
    volatile long long checksum = 0;
    t0 = Clock::now();
    queue.traverse([&checksum](const Order& o) {
        checksum += o.quantity + o.arrivalTime;
    });
    t1 = Clock::now();
    m.traverseMs = elapsedMs(t0, t1);
    (void)checksum;

    // 3. Search & cancel identical subset of IDs (front, middle, rear spread)
    Order temp;
    t0 = Clock::now();
    for (const std::string& id : cancelIds) {
        queue.cancelOrder(id, temp);
    }
    t1 = Clock::now();
    m.cancelSearchMs = elapsedMs(t0, t1);

    // 4. Dequeue all remaining orders
    t0 = Clock::now();
    while (queue.dequeue(temp)) {
        // simulate consuming order
    }
    t1 = Clock::now();
    m.dequeueMs = elapsedMs(t0, t1);

    auto totalEnd = Clock::now();
    m.totalMs = elapsedMs(totalStart, totalEnd);
    return m;
}

std::vector<std::string> selectCancelIds(const std::vector<Order>& orders) {
    std::vector<std::string> ids;
    if (orders.empty()) return ids;

    // Cancel up to 200 evenly distributed orders across front, middle, and rear
    // so both queues do identical O(n) search/removal work without taking minutes at 50k.
    std::size_t k = std::min<std::size_t>(200, orders.size() / 5);
    if (k == 0) k = 1;
    std::size_t step = orders.size() / k;
    if (step == 0) step = 1;

    for (std::size_t i = 0; i < orders.size() && ids.size() < k; i += step) {
        ids.push_back(orders[i].orderId);
    }
    return ids;
}

} // namespace

std::vector<Order> Benchmark::generateOrders(std::size_t n) {
    std::vector<Order> orders;
    orders.reserve(n);
    const std::string products[] = {
        "Sensor Control PCB", "Power Supply Board",
        "Motor Driver PCB",   "IoT Gateway Board"
    };
    int arrival = 0;
    for (std::size_t i = 0; i < n; ++i) {
        if (i % 3 == 0) arrival += 2;
        Order o;
        o.orderId = "BORD-" + std::to_string(i + 1);
        o.productName = products[i % 4];
        o.quantity = 1 + static_cast<int>(i % 50);
        o.arrivalTime = arrival;
        o.processingTimePerUnit = 1 + static_cast<int>(i % 5);
        o.deadline = arrival + o.quantity * o.processingTimePerUnit + 15;
        o.processingDuration = o.calculateDuration();
        orders.push_back(o);
    }
    return orders;
}

std::vector<BenchmarkMetrics> Benchmark::runSuite(
    const std::vector<std::size_t>& sizes) {
    std::vector<BenchmarkMetrics> results;

    for (std::size_t n : sizes) {
        std::vector<Order> orders = generateOrders(n);
        std::vector<std::string> cancelIds = selectCancelIds(orders);

        ArrayQueue arrayQueue(n);
        LinkedQueue linkedQueue;

        results.push_back(measureQueue(arrayQueue, orders, cancelIds));
        results.push_back(measureQueue(linkedQueue, orders, cancelIds));
    }

    return results;
}

void Benchmark::printReport(const std::vector<BenchmarkMetrics>& results,
                            std::ostream& os) {
    os << "\n==================== Performance Benchmark Report ====================\n";
    os << std::left
       << std::setw(8)  << "N"
       << std::setw(14) << "Queue"
       << std::setw(12) << "Enq(ms)"
       << std::setw(12) << "Trav(ms)"
       << std::setw(12) << "Cancel(ms)"
       << std::setw(12) << "Deq(ms)"
       << std::setw(12) << "Total(ms)"
       << std::setw(14) << "Mem(bytes)"
       << "\n";
    os << std::string(96, '-') << "\n";

    os << std::fixed << std::setprecision(3);
    for (const BenchmarkMetrics& m : results) {
        std::string shortName = (m.queueType.find("Array") != std::string::npos)
                                    ? "ArrayQueue"
                                    : "LinkedQueue";
        os << std::left
           << std::setw(8)  << m.datasetSize
           << std::setw(14) << shortName
           << std::setw(12) << m.enqueueMs
           << std::setw(12) << m.traverseMs
           << std::setw(12) << m.cancelSearchMs
           << std::setw(12) << m.dequeueMs
           << std::setw(12) << m.totalMs
           << std::setw(14) << m.memoryBytes
           << "\n";
    }
    os << "======================================================================\n";
    os << "Note: Each run cancels up to 200 evenly distributed orders across\n"
       << "front, middle, and rear before dequeuing remaining elements.\n";
    os << "Memory reports exact structural bytes (sizeof(Queue) + capacity/count\n"
       << "slot/node size); actual heap overhead for malloc headers is higher\n"
       << "for LinkedQueue due to one allocation per node.\n";
}

bool Benchmark::saveCSV(const std::vector<BenchmarkMetrics>& results,
                        const std::string& filePath,
                        std::string& errorMessage) {
    std::ofstream file(filePath);
    if (!file.is_open()) {
        errorMessage = "Could not open benchmark CSV for writing: " + filePath;
        return false;
    }

    file << "dataset_size,queue_type,enqueue_ms,traverse_ms,cancel_search_ms,"
            "dequeue_ms,total_ms,memory_bytes,cancelled_count\n";
    file << std::fixed << std::setprecision(4);
    for (const BenchmarkMetrics& m : results) {
        std::string shortName = (m.queueType.find("Array") != std::string::npos)
                                    ? "ArrayQueue"
                                    : "LinkedQueue";
        file << m.datasetSize << ','
             << shortName << ','
             << m.enqueueMs << ','
             << m.traverseMs << ','
             << m.cancelSearchMs << ','
             << m.dequeueMs << ','
             << m.totalMs << ','
             << m.memoryBytes << ','
             << m.cancelledCount << '\n';
    }
    return true;
}

} // namespace assembly
