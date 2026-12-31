# Q5 – Assembly Line Job Scheduling (PCB Manufacturing)

- **Student Name:** Abraham Albert R
- **Register Number:** 310625104601
- **Section:** C

A modular, industry-oriented **C++17** Data Structures project simulating a single sequential PCB (Printed Circuit Board) assembly workstation using **First Come, First Served (FCFS)** scheduling. The project implements and benchmarks two custom FIFO queues from scratch—without using `std::queue`—to compare their correctness, memory footprint, and runtime performance.

---

## 1. Project Title
**Assembly Line Job Scheduling — Circular Array Queue vs. Singly Linked-List Queue**

## 2. Problem Statement
PCB production orders arrive sequentially at an assembly workstation. Each order specifies an Order ID, Product Name, Quantity, Arrival Time, Processing Time per Unit, and Deadline. The system registers orders, processes them strictly in arrival order (non-preemptive FCFS), handles cancellation of pending orders without corrupting FIFO order, calculates waiting/completion times and workstation utilization, flags deadline misses, supports CSV import/export, and benchmarks array vs. linked queue implementations.

## 3. Project Objectives
- Implement two independent queue data structures from first principles: **Circular Array Queue** (`ArrayQueue`) and **Singly Linked-List Queue** (`LinkedQueue`).
- Guarantee identical scheduling behavior via a shared abstract interface (`IOrderQueue`).
- Model realistic manufacturing scheduling metrics with consistent time units (integer minutes from shift start `08:00`, displayed as `HH:MM`).
- Provide rigorous automated testing (**54 test cases**) and empirical benchmarking (`std::chrono`, warm-up + median of repeated trials).

## 4. Functional Requirements
1. Register orders with validation (unique ID, positive quantity & duration, strict 24h `HH:MM` times `08:00–23:59`, `deadline >= arrival`, 64-bit overflow protection, and chronological arrival enforcement).
2. Process orders strictly in FIFO arrival order, honoring the current simulation clock (`Start = max(arrival, max(currentTime, previousCompletion))`) with optional strict clock check preventing processing before arrival time.
3. Calculate processing duration, start time, completion time, waiting time, and turnaround time using 64-bit safe integer arithmetic.
4. Cancel pending orders (first, middle, last, single node, or across circular wraparound) while preserving FIFO ordering.
5. **Estimate completion times** for pending orders (`estimatePendingSchedule()`) without modifying queue state or completed history.
6. Flag `ON TIME` vs. `DELAYED` deadline status.
7. Calculate scheduling statistics including workstation utilization (`Total Busy Time / Observation Window × 100%`).

## 5. Data Structures Used
- **Circular Array Queue (`ArrayQueue`)**: Contiguous heap-allocated buffer `Order* buffer_` with `front_`, `rear_`, `count_`, and modulo wraparound `(idx + 1) % capacity_`. Fixed configurable capacity (default `100` in CLI).
- **Singly Linked-List Queue (`LinkedQueue`)**: Dynamically allocated `Node { Order data; Node* next; }` with `front_` and `rear_` pointers and RAII destructor freeing all nodes.
- **Supporting STL containers** (for scheduling history & ID tracking only, not the queue itself): `std::vector<Order>` for completed/cancelled logs and `std::unordered_set<std::string>` for $O(1)$ average duplicate-ID checks.

## 6. Architecture
```text
AssemblyLineScheduling/
├── include/
│   ├── Order.h          # Order struct, time HH:MM helpers, validation
│   ├── IOrderQueue.h    # Abstract queue interface
│   ├── ArrayQueue.h     # Circular array queue
│   ├── LinkedQueue.h    # Singly linked-list queue
│   ├── Scheduler.h      # FCFS scheduling engine & statistics
│   ├── CSVHandler.h     # CSV import/validation/export
│   └── Benchmark.h      # std::chrono performance benchmarking
├── src/                 # Corresponding implementations + main.cpp
├── data/
│   ├── orders.csv
│   ├── orders_malformed_test.csv
│   └── orders_quotes_test.csv
├── tests/
│   ├── test_runner.cpp
│   └── test_cases.md
├── scripts/
│   └── plot_benchmark.py
├── reports/
│   ├── benchmark_results.csv
│   ├── performance_graph.png
│   └── technical_report.md
└── Makefile
```

## 7. Scheduling Formulas
- $\text{Processing Duration} = \text{Quantity} \times \text{Processing Time per Unit}$
- $\text{Start Time} = \max(\text{Arrival Time},\ \text{CurrentTime},\ \text{Previous Order Completion Time})$
- $\text{Completion Time} = \text{Start Time} + \text{Processing Duration}$
- $\text{Waiting Time} = \text{Start Time} - \text{Arrival Time}$
- $\text{Turnaround Time} = \text{Completion Time} - \text{Arrival Time}$
- $\text{Deadline Status} = \text{ON TIME}$ if $\text{Completion} \le \text{Deadline}$, else $\text{DELAYED}$
- $\text{Workstation Utilization} = \frac{\text{Total Busy Time}}{\text{Last Completion} - \text{First Arrival}} \times 100\%$

> **Time Model:** Order arrivals and deadlines are bounded to one shift day (`08:00–23:59`, validated in both `parseTimeHHMM()` and `Order::validate()`). Completion times extending past midnight display with explicit day rollover (e.g., `01:30 (+1 day)`).

## 8. Compilation Instructions
Requires `g++` supporting C++17 and GNU `make` on Ubuntu Linux:
```bash
cd AssemblyLineScheduling
make all
```
Compiler flags: `-std=c++17 -O2 -Wall -Wextra -Wpedantic -Wshadow -Iinclude`

## 9. Execution Instructions
```bash
./assembly_scheduler
```
Choose `1` for Circular Array Queue (configurable capacity) or `2` for Singly Linked-List Queue, then use the interactive menu (options `1–15`), including:
- **Option 3:** Peek Front Pending Order (FIFO) with `[ELIGIBLE NOW]` / `[WAITING]` indicator
- **Option 4:** View Estimated Pending Schedule (non-mutating projection)
- **Option 9:** View Completion Schedule (processed orders only)
- **Option 12:** Import Orders from CSV (RFC-4180 escaped quotes `""` decoded, unmatched quotes & malformed rows rejected)

## 10. Sample Input (`data/orders.csv`)
```csv
order_id,product_name,quantity,arrival_time,processing_time_per_unit,deadline
ORD-001,Sensor Control PCB,10,08:00,2,08:30
ORD-002,Power Supply Board,15,08:10,2,08:45
ORD-003,Motor Driver PCB,8,08:25,3,09:20
```

## 11. Sample Output
```text
Completion Schedule (3 orders):
Order ID  Product               Qty   Arrival  Start    Dur(min) Completion  Waiting  Deadline  Status
----------------------------------------------------------------------------------------------------------
ORD-001   Sensor Control PCB    10    08:00    08:00    20       08:20       0        08:30     ON TIME
ORD-002   Power Supply Board    15    08:10    08:20    30       08:50       10       08:45     DELAYED
ORD-003   Motor Driver PCB      8     08:25    08:50    24       09:14       25       09:20     ON TIME
```

## 12. Test Instructions
```bash
make test
```
Runs **54 automated assertions** covering all 22+ required scenarios across both `ArrayQueue` and `LinkedQueue` (including simulation-clock regression, pending schedule estimates, circular wraparound cancellation, strict 24h clock validation, 64-bit overflow rejection, and CSV quote parsing). See [tests/test_cases.md](tests/test_cases.md) for the full table.

## 13. Benchmark Instructions
```bash
make benchmark   # 1 warm-up + repeated trials (median) -> reports/benchmark_results.csv
make plot        # Generates reports/performance_graph.png (requires matplotlib)
```
Every `enqueue`, `cancelOrder`, and `dequeue` return value is verified during benchmarking. Latest median results (`GCC 15.2.0 -O2`, `Intel(R) Core(TM) i5-7200U @ 2.50GHz`, Linux):

| N | Queue | Runs | Enqueue (ms) | Traverse (ms) | Cancel ≤200 (ms) | Dequeue (ms) | Total (ms) | Est. Structural Mem (B) |
|---:|---|---:|---:|---:|---:|---:|---:|---:|
| 1,000 | ArrayQueue | 5 | 0.052 | 0.010 | 4.037 | 0.021 | 4.122 | 144,048 |
| 1,000 | LinkedQueue | 5 | 0.054 | 0.005 | 0.393 | 0.051 | 0.503 | 152,032 |
| 5,000 | ArrayQueue | 5 | 0.263 | 0.056 | 23.875 | 0.126 | 24.521 | 720,048 |
| 5,000 | LinkedQueue | 5 | 0.301 | 0.039 | 3.249 | 0.347 | 4.149 | 760,032 |
| 10,000 | ArrayQueue | 5 | 0.657 | 0.113 | 52.609 | 0.296 | 53.653 | 1,440,048 |
| 10,000 | LinkedQueue | 5 | 0.607 | 0.096 | 7.761 | 0.611 | 9.356 | 1,520,032 |
| 50,000 | ArrayQueue | 3 | 3.541 | 0.917 | 383.659 | 1.819 | 390.760 | 7,200,048 |
| 50,000 | LinkedQueue | 3 | 4.928 | 2.042 | 103.371 | 3.530 | 113.974 | 7,600,032 |

> **Memory Note:** `Est. Structural Mem (B)` reports inline queue/node storage only (`sizeof(Queue) + capacity/count × slot/node size`). It excludes dynamically allocated `std::string` character buffers and allocator (`malloc`) metadata.

## 14. Time and Space Complexity
| Operation | ArrayQueue (Circular) | LinkedQueue (Singly Linked) | Notes |
|---|---|---|---|
| `enqueue()` | $O(1)$ | $O(1)$ | Linked calls `new Node` each time |
| `dequeue()` | $O(1)$ | $O(1)$ | Linked calls `delete` each time |
| `front()` / peek | $O(1)$ | $O(1)$ | Direct index / pointer read |
| `findOrder()` | $O(n)$ worst, $O(n)$ avg | $O(n)$ worst, $O(n)$ avg | Linear scan |
| `cancelOrder()` | $O(n)$ worst (search + shift) | $O(n)$ worst (search + $O(1)$ unlink) | Linked avoids copying structs |
| `display()` / traverse | $O(n)$ | $O(n)$ | Array has better cache locality |
| Scheduling calculations | $O(1)$ per order | $O(1)$ per order | Pure arithmetic |
| Space complexity | $O(C)$ fixed capacity | $O(n)$ dynamic | Linked adds 8B pointer/node |

## 15. Limitations and Future Improvements
- **Single workstation & non-preemptive FCFS**: Could be extended with multi-station parallel lines or priority/EDF scheduling as optional modules.
- **Linear cancellation**: Adding a hash map of node pointers (e.g., doubly linked list + `unordered_map`) would reduce cancellation to $O(1)$ at the cost of extra memory.
- **Fixed array capacity**: `ArrayQueue` intentionally rejects overflow to demonstrate bounded circular buffers; dynamic resizing (amortized $O(1)$ enqueue) is a natural extension.
