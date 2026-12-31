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
    int trials = 1;
    double enqueueMs = 0.0;
    double dequeueMs = 0.0;
    double cancelSearchMs = 0.0;
    double traverseMs = 0.0;
    double totalMs = 0.0;
    std::size_t structuralMemoryBytes = 0; // Inline struct/node storage only (excl. std::string heap)
    std::size_t cancelledCount = 0;
    bool allOpsSucceeded = true;
};

class Benchmark {
public:
    // Generates a deterministic synthetic dataset of PCB orders of size n.
    static std::vector<Order> generateOrders(std::size_t n);

    // Runs benchmark suite with a warm-up pass and repeated trials (reports median).
    static std::vector<BenchmarkMetrics> runSuite(
        const std::vector<std::size_t>& sizes = {1000, 5000, 10000, 50000});

    // Prints a formatted comparison table with environment metadata.
    static void printReport(const std::vector<BenchmarkMetrics>& results,
                            std::ostream& os);

    // Saves results to CSV for graphing and submission.
    static bool saveCSV(const std::vector<BenchmarkMetrics>& results,
                        const std::string& filePath,
                        std::string& errorMessage);
};

} // namespace assembly

#endif // BENCHMARK_H
