#include "ArrayQueue.h"
#include "CSVHandler.h"
#include "LinkedQueue.h"
#include "Order.h"
#include "Scheduler.h"

#include <cmath>
#include <cstdio>
#include <functional>
#include <iomanip>
#include <iostream>
#include <limits>
#include <memory>
#include <string>
#include <vector>

using namespace assembly;

namespace {

int g_passed = 0;
int g_failed = 0;

Order makeOrder(const std::string& id, const std::string& name, long long qty,
                long long arrMin, long long procPerUnit, long long deadlineMin) {
    Order o;
    o.orderId = id;
    o.productName = name;
    o.quantity = qty;
    o.arrivalTime = arrMin;
    o.processingTimePerUnit = procPerUnit;
    o.deadline = deadlineMin;
    return o;
}

void recordResult(const std::string& tcId, const std::string& title,
                  bool ok, const std::string& detail = "") {
    if (ok) {
        ++g_passed;
        std::cout << "[PASS] " << std::setw(8) << std::left << tcId << " " << title;
    } else {
        ++g_failed;
        std::cout << "[FAIL] " << std::setw(8) << std::left << tcId << " " << title;
    }
    if (!detail.empty()) {
        std::cout << "  (" << detail << ")";
    }
    std::cout << "\n";
}

using QueueFactory = std::function<std::unique_ptr<IOrderQueue>(std::size_t)>;

void runQueueScenarioSuite(const std::string& tag, const QueueFactory& factory) {
    std::cout << "\n--- Running test suite for: " << tag << " ---\n";

    // TC01: Normal order registration
    {
        Scheduler s(factory(10));
        std::string err;
        bool ok = s.registerOrder(makeOrder("O1", "PCB-A", 10, 0, 2, 30), err);
        recordResult(tag + "-01", "Normal order registration", ok && s.pendingCount() == 1);
    }

    // TC02: Processing one order
    {
        Scheduler s(factory(10));
        std::string err;
        s.registerOrder(makeOrder("O1", "PCB-A", 10, 0, 2, 30), err);
        ProcessResult r = s.processNextOrder();
        bool ok = r.success && r.order.startTime == 0 && r.order.completionTime == 20 &&
                  r.order.waitingTime == 0 && r.order.processingDuration == 20 &&
                  r.order.deadlineStatus == DeadlineStatus::ON_TIME && s.pendingCount() == 0;
        recordResult(tag + "-02", "Processing one order", ok);
    }

    // TC03: Processing multiple orders
    {
        Scheduler s(factory(10));
        std::string err;
        s.registerOrder(makeOrder("O1", "PCB-A", 10, 0, 2, 30), err);
        s.registerOrder(makeOrder("O2", "PCB-B", 15, 10, 2, 45), err);
        s.registerOrder(makeOrder("O3", "PCB-C", 5, 60, 4, 90), err);
        int processed = s.processAllOrders();
        SchedulingStats st = s.computeStatistics();
        bool ok = (processed == 3) &&
                  (st.totalBusyTime == 70) &&
                  (st.observationWindow == 80) &&
                  (st.totalIdleTime == 10) &&
                  (st.onTimeOrders == 2) &&
                  (st.delayedOrders == 1) &&
                  (std::fabs(st.utilizationPercent - 87.5) < 0.01);
        recordResult(tag + "-03", "Processing multiple orders + utilization math", ok);
    }

    // TC04: Orders arriving at different times (with idle gap)
    {
        Scheduler s(factory(10));
        std::string err;
        s.registerOrder(makeOrder("O1", "PCB-A", 5, 0, 2, 20), err);   // 0 -> 10
        s.registerOrder(makeOrder("O2", "PCB-B", 5, 30, 2, 50), err);  // 30 -> 40 (20 min idle)
        s.processAllOrders();
        const auto& done = s.completedOrders();
        bool ok = done.size() == 2 && done[1].startTime == 30 && done[1].waitingTime == 0;
        recordResult(tag + "-04", "Orders arriving at different times (idle gap)", ok);
    }

    // TC05: Order arriving while workstation is busy
    {
        Scheduler s(factory(10));
        std::string err;
        s.registerOrder(makeOrder("O1", "PCB-A", 10, 0, 3, 40), err);  // 0 -> 30
        s.registerOrder(makeOrder("O2", "PCB-B", 4, 10, 2, 50), err);  // waits 20 min, 30 -> 38
        s.processAllOrders();
        const auto& done = s.completedOrders();
        bool ok = done[1].startTime == 30 && done[1].waitingTime == 20 && done[1].completionTime == 38;
        recordResult(tag + "-05", "Order arriving while workstation is busy", ok);
    }

    // TC06: Empty queue dequeue/process/peek
    {
        Scheduler s(factory(10));
        Order peek;
        ProcessResult r = s.processNextOrder();
        bool ok = !s.peekNextOrder(peek) && !r.success && s.isPendingEmpty();
        recordResult(tag + "-06", "Empty queue handling", ok);
    }

    // TC07: Invalid order quantity
    {
        Scheduler s(factory(10));
        std::string err;
        bool ok0 = !s.registerOrder(makeOrder("O1", "PCB-A", 0, 0, 2, 30), err);
        bool okNeg = !s.registerOrder(makeOrder("O2", "PCB-A", -5, 0, 2, 30), err);
        recordResult(tag + "-07", "Invalid order quantity rejected", ok0 && okNeg);
    }

    // TC08: Invalid processing duration
    {
        Scheduler s(factory(10));
        std::string err;
        bool ok0 = !s.registerOrder(makeOrder("O1", "PCB-A", 5, 0, 0, 30), err);
        bool okNeg = !s.registerOrder(makeOrder("O2", "PCB-A", 5, 0, -2, 30), err);
        recordResult(tag + "-08", "Invalid processing time rejected", ok0 && okNeg);
    }

    // TC09: Duplicate order ID
    {
        Scheduler s(factory(10));
        std::string err;
        s.registerOrder(makeOrder("DUP-1", "PCB-A", 5, 0, 2, 20), err);
        bool rejected = !s.registerOrder(makeOrder("DUP-1", "PCB-B", 3, 5, 2, 30), err);
        recordResult(tag + "-09", "Duplicate order ID rejected", rejected);
    }

    // TC10: Cancel first pending order (preserves FIFO)
    {
        Scheduler s(factory(10));
        std::string err, msg;
        s.registerOrder(makeOrder("A", "P1", 2, 0, 1, 20), err);
        s.registerOrder(makeOrder("B", "P2", 2, 1, 1, 20), err);
        s.registerOrder(makeOrder("C", "P3", 2, 2, 1, 20), err);
        bool cancelled = s.cancelOrder("A", msg);
        Order next;
        bool ok = cancelled && s.pendingCount() == 2 && s.peekNextOrder(next) && next.orderId == "B";
        recordResult(tag + "-10", "Cancel first pending order", ok);
    }

    // TC11: Cancel middle pending order (preserves FIFO)
    {
        Scheduler s(factory(10));
        std::string err, msg;
        s.registerOrder(makeOrder("A", "P1", 2, 0, 1, 20), err);
        s.registerOrder(makeOrder("B", "P2", 2, 1, 1, 20), err);
        s.registerOrder(makeOrder("C", "P3", 2, 2, 1, 20), err);
        bool cancelled = s.cancelOrder("B", msg);
        s.processAllOrders();
        const auto& done = s.completedOrders();
        bool ok = cancelled && done.size() == 2 && done[0].orderId == "A" && done[1].orderId == "C";
        recordResult(tag + "-11", "Cancel middle pending order (FIFO preserved)", ok);
    }

    // TC12: Cancel last pending order (preserves FIFO)
    {
        Scheduler s(factory(10));
        std::string err, msg;
        s.registerOrder(makeOrder("A", "P1", 2, 0, 1, 20), err);
        s.registerOrder(makeOrder("B", "P2", 2, 1, 1, 20), err);
        s.registerOrder(makeOrder("C", "P3", 2, 2, 1, 20), err);
        bool cancelled = s.cancelOrder("C", msg);
        s.processAllOrders();
        const auto& done = s.completedOrders();
        bool ok = cancelled && done.size() == 2 && done[0].orderId == "A" && done[1].orderId == "B";
        recordResult(tag + "-12", "Cancel last pending order", ok);
    }

    // TC13: Cancel nonexistent order
    {
        Scheduler s(factory(10));
        std::string err, msg;
        s.registerOrder(makeOrder("A", "P1", 2, 0, 1, 20), err);
        bool rejected = !s.cancelOrder("GHOST", msg);
        recordResult(tag + "-13", "Cancel nonexistent order rejected", rejected);
    }

    // TC14: Attempt to cancel completed order
    {
        Scheduler s(factory(10));
        std::string err, msg;
        s.registerOrder(makeOrder("A", "P1", 2, 0, 1, 20), err);
        s.processNextOrder();
        bool rejected = !s.cancelOrder("A", msg);
        recordResult(tag + "-14", "Cancel completed order rejected", rejected);
    }

    // TC15 & TC16: Deadline met & Deadline missed
    {
        Scheduler s(factory(10));
        std::string err;
        s.registerOrder(makeOrder("ON", "P1", 10, 0, 2, 20), err);   // finishes exactly at 20 (ON TIME)
        s.registerOrder(makeOrder("LATE", "P2", 10, 0, 2, 35), err); // finishes at 40 > 35 (DELAYED)
        s.processAllOrders();
        const auto& done = s.completedOrders();
        recordResult(tag + "-15", "Deadline met (completion <= deadline)",
                     done[0].deadlineStatus == DeadlineStatus::ON_TIME);
        recordResult(tag + "-16", "Deadline missed (completion > deadline)",
                     done[1].deadlineStatus == DeadlineStatus::DELAYED);
    }

    // TC17: No waiting time
    {
        Scheduler s(factory(10));
        std::string err;
        s.registerOrder(makeOrder("O1", "P1", 5, 0, 2, 20), err);
        s.registerOrder(makeOrder("O2", "P2", 5, 15, 2, 30), err);
        s.processAllOrders();
        const auto& done = s.completedOrders();
        bool ok = done[0].waitingTime == 0 && done[1].waitingTime == 0;
        recordResult(tag + "-17", "No waiting time", ok);
    }

    // TC18: Multiple orders with waiting time
    {
        Scheduler s(factory(10));
        std::string err;
        s.registerOrder(makeOrder("O1", "P1", 10, 0, 2, 30), err);  // 0->20 (wait 0)
        s.registerOrder(makeOrder("O2", "P2", 10, 5, 2, 50), err);  // 20->40 (wait 15)
        s.registerOrder(makeOrder("O3", "P3", 10, 10, 2, 70), err); // 40->60 (wait 30)
        s.processAllOrders();
        SchedulingStats st = s.computeStatistics();
        bool ok = std::fabs(st.avgWaitingTime - 15.0) < 0.01;
        recordResult(tag + "-18", "Multiple orders with waiting time (avg=15.0)", ok);
    }

    // TC22: Large dataset stress test (5,000 orders)
    {
        const std::size_t N = 5000;
        Scheduler s(factory(N));
        std::string err;
        bool allAdded = true;
        for (std::size_t i = 0; i < N; ++i) {
            long long arr = static_cast<long long>(i / 6); // 0..833 (within 08:00-23:59)
            Order o = makeOrder("STR-" + std::to_string(i), "PCB", 2,
                                arr, 1, arr + 10);
            if (!s.registerOrder(o, err)) {
                allAdded = false;
                break;
            }
        }
        int processed = s.processAllOrders();
        recordResult(tag + "-22", "Stress test (5,000 orders)", allAdded && processed == static_cast<int>(N));
    }

    // Strict clock refusal test
    {
        Scheduler s(factory(10));
        std::string err;
        s.registerOrder(makeOrder("FUTURE", "P1", 5, 60, 2, 90), err);
        ProcessResult r = s.processNextOrder(false);
        recordResult(tag + "-CLK", "Refuse processing before arrival time", !r.success);
    }

    // Regression: simulation clock advanced beyond pending order's arrival time
    {
        Scheduler s(factory(10));
        std::string err, msg;
        s.registerOrder(makeOrder("PAST", "P1", 10, 60, 3, 180), err); // Arrives 09:00, dur 30
        bool advanced = s.advanceClockTo(120, msg);                    // Clock moved to 10:00
        ProcessResult r = s.processNextOrder(false);
        bool ok = advanced && r.success &&
                  r.order.startTime == 120 &&
                  r.order.completionTime == 150 &&
                  r.order.waitingTime == 60;
        recordResult(tag + "-CLK2", "Clock regression: schedules at >= currentTime (10:00->10:30)", ok);
    }

    // Estimated pending schedule (non-mutating projection)
    {
        Scheduler s(factory(10));
        std::string err;
        s.registerOrder(makeOrder("EA", "P1", 10, 0, 2, 30), err);  // 0->20
        s.registerOrder(makeOrder("EB", "P2", 15, 10, 2, 45), err); // 20->50 (DELAYED)
        s.registerOrder(makeOrder("EC", "P3", 5, 20, 3, 80), err);  // 50->65 (ON TIME)
        auto est = s.estimatePendingSchedule();
        bool ok = est.size() == 3 &&
                  s.pendingCount() == 3 &&
                  s.completedOrders().empty() &&
                  est[0].startTime == 0 && est[0].completionTime == 20 &&
                  est[1].startTime == 20 && est[1].completionTime == 50 &&
                  est[1].deadlineStatus == DeadlineStatus::DELAYED &&
                  est[2].startTime == 50 && est[2].completionTime == 65 &&
                  est[2].deadlineStatus == DeadlineStatus::ON_TIME;
        recordResult(tag + "-EST", "Estimated pending schedule is accurate & non-mutating", ok);
    }
}

void runSpecificStructureTests() {
    std::cout << "\n--- Structure-Specific & CSV Tests ---\n";

    // TC19: ArrayQueue capacity reached
    {
        ArrayQueue aq(3);
        bool e1 = aq.enqueue(makeOrder("1", "P", 1, 0, 1, 5));
        bool e2 = aq.enqueue(makeOrder("2", "P", 1, 1, 1, 5));
        bool e3 = aq.enqueue(makeOrder("3", "P", 1, 2, 1, 5));
        bool e4 = aq.enqueue(makeOrder("4", "P", 1, 3, 1, 5));
        recordResult("TC19", "ArrayQueue capacity reached (overflow prevented)",
                     e1 && e2 && e3 && !e4 && aq.isFull());
    }

    // TC20: Circular queue wraparound
    {
        ArrayQueue aq(3);
        Order tmp;
        aq.enqueue(makeOrder("1", "P", 1, 0, 1, 5));
        aq.enqueue(makeOrder("2", "P", 1, 1, 1, 5));
        aq.enqueue(makeOrder("3", "P", 1, 2, 1, 5));
        aq.dequeue(tmp); // frees slot 0; front_=1
        aq.dequeue(tmp); // frees slot 1; front_=2
        bool wrapped = aq.enqueue(makeOrder("4", "P", 1, 3, 1, 5)) && // goes to slot 0
                       aq.enqueue(makeOrder("5", "P", 1, 4, 1, 5));   // goes to slot 1
        bool orderOk = true;
        std::vector<std::string> ids;
        while (aq.dequeue(tmp)) ids.push_back(tmp.orderId);
        orderOk = (ids.size() == 3 && ids[0] == "3" && ids[1] == "4" && ids[2] == "5");
        recordResult("TC20", "Circular ArrayQueue wraparound preserves FIFO", wrapped && orderOk);
    }

    // TC20-CAN: Cancellation after circular-buffer wraparound
    {
        ArrayQueue aq(4);
        Order tmp, cancelled;
        aq.enqueue(makeOrder("A", "P", 1, 0, 1, 5));
        aq.enqueue(makeOrder("B", "P", 1, 1, 1, 5));
        aq.enqueue(makeOrder("C", "P", 1, 2, 1, 5));
        aq.enqueue(makeOrder("D", "P", 1, 3, 1, 5));
        aq.dequeue(tmp); // front=1
        aq.dequeue(tmp); // front=2 (C at 2, D at 3)
        aq.enqueue(makeOrder("E", "P", 1, 4, 1, 5)); // wraps to slot 0
        aq.enqueue(makeOrder("F", "P", 1, 5, 1, 5)); // wraps to slot 1
        // Logical order: [C(2), D(3), E(0), F(1)]. Cancel D (right across wrap boundary).
        bool cOk = aq.cancelOrder("D", cancelled) && cancelled.orderId == "D";
        std::vector<std::string> ids;
        while (aq.dequeue(tmp)) ids.push_back(tmp.orderId);
        bool orderOk = (ids.size() == 3 && ids[0] == "C" && ids[1] == "E" && ids[2] == "F");
        recordResult("TC20-CAN", "Cancel after circular wraparound preserves FIFO", cOk && orderOk);
    }

    // TC-TIME: Strict 24-hour clock validation + day rollover formatting + API upper bound
    {
        long long m = 0;
        bool bad1 = !Order::parseTimeHHMM("25:30", m);
        bool bad2 = !Order::parseTimeHHMM("48:00", m);
        bool bad3 = !Order::parseTimeHHMM("99:00", m);
        bool bad4 = !Order::parseTimeHHMM("24:00", m);
        bool bad5 = !Order::parseTimeHHMM("07:59", m);
        bool bad6 = !Order::parseTimeHHMM("12:60", m);
        bool good = Order::parseTimeHHMM("23:59", m) && Order::parseTimeHHMM("08:00", m);

        std::string err;
        Order apiBad = makeOrder("API-HI", "P", 1, MAX_MINUTES_FROM_SHIFT + 1, 1, MAX_MINUTES_FROM_SHIFT + 10);
        bool apiRejected = !apiBad.validate(err);

        // 08:00 + 1050 min = 25:30 -> must display "01:30 (+1 day)"
        bool rolloverOk = (Order::formatTimeHHMM(1050) == "01:30 (+1 day)") &&
                          (Order::formatTimeHHMM(2490) == "01:30 (+2 days)");

        recordResult("TC-TIME", "24h validation, API upper bound & midnight rollover formatting",
                     bad1 && bad2 && bad3 && bad4 && bad5 && bad6 && good && apiRejected && rolloverOk);
    }

    // TC-OVF: Integer overflow detection (no UB)
    {
        Order big32 = makeOrder("BIG32", "P", 100000, 0, 50000, 900);
        std::string err;
        bool ok64 = big32.validate(err) && big32.calculateDuration() == 5000000000LL;

        Order ovf64 = makeOrder("OVF64", "P", std::numeric_limits<long long>::max() / 2, 0, 3, 10);
        bool rejected = !ovf64.validate(err);
        recordResult("TC-OVF", "64-bit duration math & overflow rejection", ok64 && rejected);
    }

    // TC-CSV-Q: Escaped quote decoding ("") and unmatched quote rejection
    {
        CSVImportResult q = CSVHandler::importOrders("data/orders_quotes_test.csv");
        bool ok = q.fileOpened && q.validRows == 1 && q.invalidRows == 2 &&
                  q.orders[0].productName == "Sensor \"Pro\", Rev 2";
        recordResult("TC-CSV-Q", "CSV escaped quotes decoded & unmatched quotes rejected", ok);
    }

    // TC21: LinkedQueue single-node cancellation
    {
        LinkedQueue lq;
        Order cancelled;
        lq.enqueue(makeOrder("SOLO", "P", 2, 0, 1, 10));
        bool ok = lq.cancelOrder("SOLO", cancelled) && lq.isEmpty() && lq.size() == 0;
        // Re-enqueue after emptying to confirm both front_ and rear_ were reset properly
        lq.enqueue(makeOrder("NEXT", "P", 2, 5, 1, 15));
        Order peek;
        ok = ok && lq.front(peek) && peek.orderId == "NEXT" && lq.size() == 1;
        recordResult("TC21", "LinkedQueue single-node cancel + reuse", ok);
    }

    // Equivalence test: ArrayQueue vs LinkedQueue on data/orders.csv
    {
        CSVImportResult imp = CSVHandler::importOrders("data/orders.csv");
        Scheduler arrSched(std::make_unique<ArrayQueue>(50));
        Scheduler lnkSched(std::make_unique<LinkedQueue>());
        std::string err;
        for (const Order& o : imp.orders) {
            arrSched.registerOrder(o, err);
            lnkSched.registerOrder(o, err);
        }
        arrSched.cancelOrder("ORD-004", err);
        lnkSched.cancelOrder("ORD-004", err);
        arrSched.processAllOrders();
        lnkSched.processAllOrders();

        auto sa = arrSched.computeStatistics();
        auto sl = lnkSched.computeStatistics();
        bool eq = imp.fileOpened && imp.validRows == 15 &&
                  sa.totalCompleted == sl.totalCompleted &&
                  sa.totalBusyTime == sl.totalBusyTime &&
                  sa.onTimeOrders == sl.onTimeOrders &&
                  sa.delayedOrders == sl.delayedOrders &&
                  std::fabs(sa.utilizationPercent - sl.utilizationPercent) < 1e-6;
        recordResult("TC-EQ", "ArrayQueue == LinkedQueue on data/orders.csv", eq);
    }

    // Malformed CSV test
    {
        CSVImportResult bad = CSVHandler::importOrders("data/orders_malformed_test.csv");
        bool ok = bad.fileOpened && bad.validRows == 1 && bad.invalidRows == 5 &&
                  bad.orders[0].orderId == "GOOD-001";
        recordResult("TC-CSV", "CSV malformed row validation", ok);
    }

    // Export CSV test
    {
        Scheduler s(std::make_unique<LinkedQueue>());
        std::string err;
        s.registerOrder(makeOrder("EXP-1", "Test PCB", 4, 0, 3, 20), err);
        s.processAllOrders();
        const std::string outPath = "reports/test_export.csv";
        bool exported = CSVHandler::exportCompletionReport(outPath, s.completedOrders(), err);
        if (exported) std::remove(outPath.c_str());
        recordResult("TC-EXP", "CSV completion report export", exported);
    }
}

} // namespace

int main() {
    std::cout << "=========================================================\n"
              << "  Assembly Line Job Scheduling — Automated Test Suite\n"
              << "=========================================================\n";

    runQueueScenarioSuite("ARR", [](std::size_t cap) {
        return std::make_unique<ArrayQueue>(cap);
    });
    runQueueScenarioSuite("LNK", [](std::size_t) {
        return std::make_unique<LinkedQueue>();
    });
    runSpecificStructureTests();

    std::cout << "\n=========================================================\n"
              << "  SUMMARY: " << g_passed << " passed, " << g_failed << " failed\n"
              << "=========================================================\n";
    return (g_failed == 0) ? 0 : 1;
}
