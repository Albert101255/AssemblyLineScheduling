#ifndef CSV_HANDLER_H
#define CSV_HANDLER_H

#include "Order.h"
#include <cstddef>
#include <string>
#include <vector>

namespace assembly {

struct CSVImportResult {
    bool fileOpened = false;
    std::size_t totalRows = 0;
    std::size_t validRows = 0;
    std::size_t invalidRows = 0;
    std::vector<Order> orders;
    std::vector<std::string> errors;
};

class CSVHandler {
public:
    // Reads orders from CSV, validates each field, skips malformed rows with
    // error details, and stably sorts valid orders by arrival time (FCFS).
    static CSVImportResult importOrders(const std::string& filePath,
                                        std::size_t maxOrders = 0);

    // Exports completed orders schedule to CSV.
    static bool exportCompletionReport(const std::string& filePath,
                                       const std::vector<Order>& completedOrders,
                                       std::string& errorMessage);

    // Generates a realistic synthetic PCB orders CSV dataset.
    static bool generateSampleDataset(const std::string& filePath,
                                      std::size_t numOrders,
                                      std::string& errorMessage);
};

} // namespace assembly

#endif // CSV_HANDLER_H
