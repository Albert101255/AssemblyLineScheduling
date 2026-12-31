#include "Benchmark.h"
#include "ArrayQueue.h"
#include "IOrderQueue.h"
#include "LinkedQueue.h"
#include <algorithm>
#include <chrono>
#include <fstream>
#include <iomanip>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

namespace assembly {

namespace {

using Clock = std::chrono::steady_clock;

double elapsedMs(Clock::time_point start, Clock::time_point end) {
    return std::chrono::duration<double, std::milli>(end - start).count();
}

double median(std::vector<double> vals) {
    if (vals.empty()) return 0.0;
    std::sort(vals.begin(), vals.end());
    std::size_t mid = vals.size() / 2;
    if (vals.size() % 2 == 1) {
        return vals[mid];
    }
    return (vals[mid - 1] + vals[mid]) * 0.5;
}

BenchmarkMetrics runSingleTrial(IOrderQueue& queue,
                                const std::vector<Order>& orders,
                                const std::vector<std::string>& cancelIds) {
    BenchmarkMetrics m;
    m.datasetSize = orders.size();
    m.queueType = queue.implementationName();
    m.cancelledCount = cancelIds.size();
    m.allOpsSucceeded = true;

    auto totalStart = Clock::now();

    // 1. Enqueue all orders and verify every return value
    auto t0 = Clock::now();
    for (const Order& o : orders) {
        if (!queue.enqueue(o)) {
            m.allOpsSucceeded = false;
            throw std::runtime_error("Benchmark enqueue failed unexpectedly for " + o.orderId);
        }
    }
    auto t1 = Clock::now();
    m.enqueueMs = elapsedMs(t0, t1);

    // Measure estimated structural storage while queue is full
    m.structuralMemoryBytes = queue.memoryUsageBytes();

    // 2. Traverse / Display scan (no console I/O so DS cost is measured cleanly)
    volatile long long checksum = 0;
    t0 = Clock::now();
    queue.traverse([&checksum](const Order& o) {
        checksum += o.quantity + o.arrivalTime;
    });
    t1 = Clock::now();
    m.traverseMs = elapsedMs(t0, t1);
    (void)checksum;

    // 3. Search & cancel identical subset of IDs and verify every cancellation succeeds
    Order temp;
    t0 = Clock::now();
    for (const std::string& id : cancelIds) {
        if (!queue.cancelOrder(id, temp)) {
            m.allOpsSucceeded = false;
            throw std::runtime_error("Benchmark cancelOrder failed unexpectedly for " + id);
        }
    }
    t1 = Clock::now();
    m.cancelSearchMs = elapsedMs(t0, t1);

    // 4. Dequeue all remaining orders and verify count matches expected
    std::size_t dequeued = 0;
    t0 = Clock::now();
    while (queue.dequeue(temp)) {
        ++dequeued;
    }
    t1 = Clock::now();
    m.dequeueMs = elapsedMs(t0, t1);

    if (dequeued != orders.size() - cancelIds.size()) {
        m.allOpsSucceeded = false;
        throw std::runtime_error("Benchmark dequeue count mismatch.");
    }

    auto totalEnd = Clock::now();
    m.totalMs = elapsedMs(totalStart, totalEnd);
    return m;
}

template <typename QueueMaker>
BenchmarkMetrics measureWithWarmupAndMedian(QueueMaker makeQueue,
                                            const std::vector<Order>& orders,
                                            const std::vector<std::string>& cancelIds,
                                            int trials) {
    // Warm-up run (not recorded)
    {
        auto q = makeQueue();
        (void)runSingleTrial(*q, orders, cancelIds);
    }

    std::vector<double> enqTimes, travTimes, cancelTimes, deqTimes, totalTimes;
    enqTimes.reserve(static_cast<std::size_t>(trials));
    travTimes.reserve(static_cast<std::size_t>(trials));
    cancelTimes.reserve(static_cast<std::size_t>(trials));
    deqTimes.reserve(static_cast<std::size_t>(trials));
    totalTimes.reserve(static_cast<std::size_t>(trials));

    BenchmarkMetrics last;
    bool allOk = true;
    for (int t = 0; t < trials; ++t) {
        auto q = makeQueue();
        last = runSingleTrial(*q, orders, cancelIds);
        enqTimes.push_back(last.enqueueMs);
        travTimes.push_back(last.traverseMs);
        cancelTimes.push_back(last.cancelSearchMs);
        deqTimes.push_back(last.dequeueMs);
        totalTimes.push_back(last.totalMs);
        allOk = allOk && last.allOpsSucceeded;
    }

    BenchmarkMetrics result;
    result.datasetSize = last.datasetSize;
    result.queueType = last.queueType;
    result.trials = trials;
    result.enqueueMs = median(enqTimes);
    result.traverseMs = median(travTimes);
    result.cancelSearchMs = median(cancelTimes);
    result.dequeueMs = median(deqTimes);
    result.totalMs = median(totalTimes);
    result.structuralMemoryBytes = last.structuralMemoryBytes;
    result.cancelledCount = last.cancelledCount;
    result.allOpsSucceeded = allOk;
    return result;
}

std::vector<std::string> selectCancelIds(const std::vector<Order>& orders) {
    std::vector<std::string> ids;
    if (orders.empty()) return ids;

    // Cancel up to 200 evenly distributed orders across front, middle, and rear
    std::size_t k = std::min<std::size_t>(200, orders.size() / 5);
    if (k == 0) k = 1;
    std::size_t step = orders.size() / k;
    if (step == 0) step = 1;

    for (std::size_t i = 0; i < orders.size() && ids.size() < k; i += step) {
        ids.push_back(orders[i].orderId);
    }
    return ids;
}

std::string compilerInfo() {
#if defined(__clang__)
    return std::string("Clang ") + __clang_version__;
#elif defined(__GNUC__)
    return std::string("GCC ") + __VERSION__;
#else
    return "Unknown compiler";
#endif
}

std::string readFirstCpuModel() {
    std::ifstream cpu("/proc/cpuinfo");
    std::string line;
    while (std::getline(cpu, line)) {
        if (line.find("model name") != std::string::npos) {
            std::size_t pos = line.find(':');
            if (pos != std::string::npos && pos + 2 < line.size()) {
                return line.substr(pos + 2);
            }
        }
    }
    return "Unknown CPU";
}

} // namespace

std::vector<Order> Benchmark::generateOrders(std::size_t n) {
    std::vector<Order> orders;
    orders.reserve(n);
    const std::string products[] = {
        "Sensor Control PCB", "Power Supply Board",
        "Motor Driver PCB",   "IoT Gateway Board"
    };
    long long arrival = 0;
    for (std::size_t i = 0; i < n; ++i) {
        if (i % 3 == 0) arrival += 2;
        Order o;
        o.orderId = "BORD-" + std::to_string(i + 1);
        o.productName = products[i % 4];
        o.quantity = 1 + static_cast<long long>(i % 50);
        o.arrivalTime = arrival;
        o.processingTimePerUnit = 1 + static_cast<long long>(i % 5);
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
        int trials = (n <= 10000) ? 5 : 3;

        results.push_back(measureWithWarmupAndMedian(
            [n]() -> std::unique_ptr<IOrderQueue> {
                return std::make_unique<ArrayQueue>(n);
            },
            orders, cancelIds, trials));

        results.push_back(measureWithWarmupAndMedian(
            []() -> std::unique_ptr<IOrderQueue> {
                return std::make_unique<LinkedQueue>();
            },
            orders, cancelIds, trials));
    }

    return results;
}

void Benchmark::printReport(const std::vector<BenchmarkMetrics>& results,
                            std::ostream& os) {
    os << "\n==================== Performance Benchmark Report (Median) ====================\n";
    os << "Compiler : " << compilerInfo() << " | Optimization: -O2 (C++17)\n";
    os << "CPU      : " << readFirstCpuModel() << "\n";
    os << "OS       : Linux\n";
    os << std::left
       << std::setw(8)  << "N"
       << std::setw(13) << "Queue"
       << std::setw(7)  << "Runs"
       << std::setw(11) << "Enq(ms)"
       << std::setw(11) << "Trav(ms)"
       << std::setw(12) << "Cancel(ms)"
       << std::setw(11) << "Deq(ms)"
       << std::setw(11) << "Total(ms)"
       << std::setw(15) << "EstStructMem(B)"
       << "\n";
    os << std::string(99, '-') << "\n";

    os << std::fixed << std::setprecision(3);
    for (const BenchmarkMetrics& m : results) {
        std::string shortName = (m.queueType.find("Array") != std::string::npos)
                                    ? "ArrayQueue"
                                    : "LinkedQueue";
        os << std::left
           << std::setw(8)  << m.datasetSize
           << std::setw(13) << shortName
           << std::setw(7)  << m.trials
           << std::setw(11) << m.enqueueMs
           << std::setw(11) << m.traverseMs
           << std::setw(12) << m.cancelSearchMs
           << std::setw(11) << m.dequeueMs
           << std::setw(11) << m.totalMs
           << std::setw(15) << m.structuralMemoryBytes
           << "\n";
    }
    os << "================================================================================\n";
    os << "Methodology: 1 warm-up pass + repeated trials (median reported). Every enqueue,\n"
       << "cancelOrder, and dequeue return value is verified. Up to 200 evenly spaced IDs\n"
       << "are cancelled before dequeuing remaining elements.\n";
    os << "Memory note: EstStructMem(B) measures ONLY inline queue/node storage\n"
       << "(sizeof(Queue) + capacity/count * slot/node size). It EXCLUDES dynamically\n"
       << "allocated std::string character buffers and malloc heap metadata.\n";
}

bool Benchmark::saveCSV(const std::vector<BenchmarkMetrics>& results,
                        const std::string& filePath,
                        std::string& errorMessage) {
    std::ofstream file(filePath);
    if (!file.is_open()) {
        errorMessage = "Could not open benchmark CSV for writing: " + filePath;
        return false;
    }

    file << "dataset_size,queue_type,trials,enqueue_ms,traverse_ms,cancel_search_ms,"
            "dequeue_ms,total_ms,estimated_structural_memory_bytes,cancelled_count\n";
    file << std::fixed << std::setprecision(4);
    for (const BenchmarkMetrics& m : results) {
        std::string shortName = (m.queueType.find("Array") != std::string::npos)
                                    ? "ArrayQueue"
                                    : "LinkedQueue";
        file << m.datasetSize << ','
             << shortName << ','
             << m.trials << ','
             << m.enqueueMs << ','
             << m.traverseMs << ','
             << m.cancelSearchMs << ','
             << m.dequeueMs << ','
             << m.totalMs << ','
             << m.structuralMemoryBytes << ','
             << m.cancelledCount << '\n';
    }
    return true;
}

} // namespace assembly
