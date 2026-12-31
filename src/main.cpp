#include "ArrayQueue.h"
#include "Benchmark.h"
#include "CSVHandler.h"
#include "LinkedQueue.h"
#include "Order.h"
#include "Scheduler.h"

#include <iostream>
#include <limits>
#include <memory>
#include <string>

using namespace assembly;

namespace {

int readInt(const std::string& prompt) {
    while (true) {
        std::cout << prompt;
        int val = 0;
        if (std::cin >> val) {
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            return val;
        }
        std::cout << "Invalid integer input. Please try again.\n";
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
    }
}

std::string readLine(const std::string& prompt) {
    std::cout << prompt;
    std::string line;
    std::getline(std::cin, line);
    return line;
}

int readTimeHHMM(const std::string& prompt) {
    while (true) {
        std::string raw = readLine(prompt);
        int mins = 0;
        if (Order::parseTimeHHMM(raw, mins)) {
            return mins;
        }
        std::cout << "Invalid time '" << raw << "'. Use HH:MM format at or after 08:00.\n";
    }
}

std::unique_ptr<IOrderQueue> chooseQueueImplementation() {
    std::cout << "\nSelect Queue Implementation:\n"
              << "  1. Circular Array Queue (fixed capacity)\n"
              << "  2. Singly Linked-List Queue (dynamic size)\n";
    while (true) {
        int choice = readInt("Choice (1-2): ");
        if (choice == 1) {
            int cap = readInt("Enter circular array capacity (default 10): ");
            if (cap <= 0) {
                std::cout << "Capacity must be positive. Using default 10.\n";
                cap = 10;
            }
            return std::make_unique<ArrayQueue>(static_cast<std::size_t>(cap));
        } else if (choice == 2) {
            return std::make_unique<LinkedQueue>();
        }
        std::cout << "Please enter 1 or 2.\n";
    }
}

void printMenu(const Scheduler& scheduler) {
    std::cout << "\n================ PCB Assembly Line Job Scheduling ================\n"
              << "Active Queue: " << scheduler.queueTypeName()
              << " | Pending: " << scheduler.pendingCount()
              << " | Clock: " << Order::formatTimeHHMM(scheduler.currentTime()) << "\n"
              << "------------------------------------------------------------------\n"
              << "  1. Register New Production Order\n"
              << "  2. View Pending Order Queue\n"
              << "  3. View Next Eligible Order (Peek/Front)\n"
              << "  4. Process Next Order (auto-advance clock on idle)\n"
              << "  5. Process Next Order (strict current clock check)\n"
              << "  6. Process All Pending Orders\n"
              << "  7. Cancel a Pending Order by ID\n"
              << "  8. View Completion Schedule\n"
              << "  9. View Scheduling Statistics\n"
              << " 10. Advance Simulation Clock\n"
              << " 11. Import Orders from CSV\n"
              << " 12. Export Completion Report to CSV\n"
              << " 13. Run Performance Benchmark (Array vs Linked)\n"
              << " 14. Switch Queue Implementation (resets session)\n"
              << "  0. Exit\n"
              << "==================================================================\n";
}

} // namespace

int main(int argc, char* argv[]) {
    // Allow non-interactive benchmark mode: ./assembly_scheduler --benchmark
    if (argc > 1 && std::string(argv[1]) == "--benchmark") {
        auto results = Benchmark::runSuite({1000, 5000, 10000, 50000});
        Benchmark::printReport(results, std::cout);
        std::string err;
        if (Benchmark::saveCSV(results, "reports/benchmark_results.csv", err)) {
            std::cout << "Saved benchmark results to reports/benchmark_results.csv\n";
        } else {
            std::cerr << "Warning: " << err << "\n";
        }
        return 0;
    }

    std::cout << "==================================================================\n"
              << "     Q5: Assembly Line Job Scheduling (PCB Manufacturing)\n"
              << "        FCFS Single Workstation | Shift Start: 08:00\n"
              << "==================================================================\n";

    Scheduler scheduler(chooseQueueImplementation());

    bool running = true;
    while (running) {
        printMenu(scheduler);
        int choice = readInt("Select an option: ");

        switch (choice) {
            case 1: {
                Order o;
                o.orderId = readLine("Order ID (e.g., ORD-101): ");
                o.productName = readLine("Product Name: ");
                o.quantity = readInt("Quantity (units): ");
                o.arrivalTime = readTimeHHMM("Arrival Time (HH:MM >= 08:00): ");
                o.processingTimePerUnit = readInt("Processing Time per Unit (minutes): ");
                o.deadline = readTimeHHMM("Deadline (HH:MM >= Arrival): ");

                std::string err;
                if (scheduler.registerOrder(o, err, true)) {
                    std::cout << "Order '" << o.orderId << "' registered successfully "
                              << "(Duration: " << o.calculateDuration() << " min).\n";
                } else {
                    std::cout << "Registration failed: " << err << "\n";
                }
                break;
            }
            case 2:
                scheduler.displayPendingOrders(std::cout);
                break;
            case 3: {
                Order next;
                if (scheduler.peekNextOrder(next)) {
                    std::cout << "Next Order -> ID: " << next.orderId
                              << " | Product: " << next.productName
                              << " | Qty: " << next.quantity
                              << " | Arrival: " << Order::formatTimeHHMM(next.arrivalTime)
                              << " | Duration: " << next.calculateDuration() << " min"
                              << " | Deadline: " << Order::formatTimeHHMM(next.deadline) << "\n";
                } else {
                    std::cout << "Pending queue is empty.\n";
                }
                break;
            }
            case 4: {
                ProcessResult res = scheduler.processNextOrder(true);
                std::cout << res.message << "\n";
                break;
            }
            case 5: {
                ProcessResult res = scheduler.processNextOrder(false);
                std::cout << res.message << "\n";
                break;
            }
            case 6: {
                int processed = scheduler.processAllOrders();
                std::cout << "Processed " << processed << " order(s).\n";
                break;
            }
            case 7: {
                std::string id = readLine("Enter Order ID to cancel: ");
                std::string msg;
                scheduler.cancelOrder(id, msg);
                std::cout << msg << "\n";
                break;
            }
            case 8:
                scheduler.displayCompletionSchedule(std::cout);
                break;
            case 9:
                scheduler.displayStatistics(std::cout);
                break;
            case 10: {
                int t = readTimeHHMM("Enter new simulation time (HH:MM >= current): ");
                std::string msg;
                scheduler.advanceClockTo(t, msg);
                std::cout << msg << "\n";
                break;
            }
            case 11: {
                std::string path = readLine("CSV file path (blank for data/orders.csv): ");
                if (path.empty()) path = "data/orders.csv";
                CSVImportResult imp = CSVHandler::importOrders(path);
                if (!imp.fileOpened) {
                    std::cout << imp.errors.front() << "\n";
                    break;
                }
                std::size_t added = 0;
                std::size_t skipped = 0;
                for (const Order& o : imp.orders) {
                    std::string err;
                    if (scheduler.registerOrder(o, err, true)) {
                        ++added;
                    } else {
                        ++skipped;
                        std::cout << "Skipped '" << o.orderId << "': " << err << "\n";
                    }
                }
                std::cout << "Import summary: " << added << " enqueued, "
                          << imp.invalidRows << " malformed CSV rows, "
                          << skipped << " rejected by scheduler.\n";
                for (const std::string& e : imp.errors) {
                    std::cout << "  CSV error -> " << e << "\n";
                }
                break;
            }
            case 12: {
                std::string path = readLine("Output CSV path (blank for reports/completion_report.csv): ");
                if (path.empty()) path = "reports/completion_report.csv";
                std::string err;
                if (CSVHandler::exportCompletionReport(path, scheduler.completedOrders(), err)) {
                    std::cout << "Exported completion report to " << path << "\n";
                } else {
                    std::cout << "Export failed: " << err << "\n";
                }
                break;
            }
            case 13: {
                std::cout << "Running benchmark suite (1000, 5000, 10000, 50000 orders)...\n";
                auto results = Benchmark::runSuite({1000, 5000, 10000, 50000});
                Benchmark::printReport(results, std::cout);
                std::string err;
                if (Benchmark::saveCSV(results, "reports/benchmark_results.csv", err)) {
                    std::cout << "Saved to reports/benchmark_results.csv\n";
                } else {
                    std::cout << "Could not save CSV: " << err << "\n";
                }
                break;
            }
            case 14:
                scheduler.reset(chooseQueueImplementation());
                std::cout << "Session reset with " << scheduler.queueTypeName() << ".\n";
                break;
            case 0:
                running = false;
                std::cout << "Exiting Assembly Line Job Scheduling. Goodbye!\n";
                break;
            default:
                std::cout << "Invalid option. Please choose between 0 and 14.\n";
                break;
        }
    }

    return 0;
}
