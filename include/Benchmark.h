#ifndef BENCHMARK_H
#define BENCHMARK_H

#include "Order.h"
#include <cstddef>
#include <ostream>
#include <string>
#include <vector>

namespace assembly {

struct BenchmarkMetrics {
    std::size_t datasetSize = 0;
    std::string queueType;
    double enqueueMs = 0.0;
    double dequeueMs = 0.0;
    double cancelSearchMs = 0.0;
    double traverseMs = 0.0;
    double totalMs = 0.0;
    std::size_t memoryBytes = 0;
    std::size_t cancelledCount = 0;
};

class Benchmark {
public:
    // Generates a deterministic synthetic dataset of PCB orders of size n.
    static std::vector<Order> generateOrders(std::size_t n);

    // Runs benchmarks across all provided sizes on both ArrayQueue and LinkedQueue.
    static std::vector<BenchmarkMetrics> runSuite(
        const std::vector<std::size_t>& sizes = {1000, 5000, 10000, 50000});

    // Prints a formatted comparison table.
    static void printReport(const std::vector<BenchmarkMetrics>& results,
                            std::ostream& os);

    // Saves results to CSV for graphing and submission.
    static bool saveCSV(const std::vector<BenchmarkMetrics>& results,
                        const std::string& filePath,
                        std::string& errorMessage);
};

} // namespace assembly

#endif // BENCHMARK_H
