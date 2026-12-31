# Q5 – Assembly Line Job Scheduling (PCB Manufacturing)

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
- Provide rigorous automated testing (46 test cases) and empirical benchmarking (`std::chrono`).

## 4. Functional Requirements
1. Register orders with validation (unique ID, positive quantity & duration, valid `HH:MM` times, `deadline >= arrival`, chronological arrival enforcement).
2. Process orders strictly in FIFO arrival order (with optional strict clock check preventing processing before arrival time).
3. Calculate processing duration, start time, completion time, waiting time, and turnaround time.
4. Cancel pending orders (first, middle, last, or single node) while preserving FIFO ordering.
5. Estimate and display full completion schedule table.
6. Flag `ON TIME` vs. `DELAYED` deadline status.
7. Calculate scheduling statistics including workstation utilization (`Total Busy Time / Observation Window × 100%`).

## 5. Data Structures Used
- **Circular Array Queue (`ArrayQueue`)**: Contiguous heap-allocated buffer `Order* buffer_` with `front_`, `rear_`, `count_`, and modulo wraparound `(idx + 1) % capacity_`. Fixed configurable capacity (default `10` in CLI).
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
│   └── orders_malformed_test.csv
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
- $\text{Start Time} = \max(\text{Arrival Time},\ \text{Previous Order Completion Time})$
- $\text{Completion Time} = \text{Start Time} + \text{Processing Duration}$
- $\text{Waiting Time} = \text{Start Time} - \text{Arrival Time}$
- $\text{Turnaround Time} = \text{Completion Time} - \text{Arrival Time}$
- $\text{Deadline Status} = \text{ON TIME}$ if $\text{Completion} \le \text{Deadline}$, else $\text{DELAYED}$
- $\text{Workstation Utilization} = \frac{\text{Total Busy Time}}{\text{Last Completion} - \text{First Arrival}} \times 100\%$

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
Choose `1` for Circular Array Queue (configurable capacity) or `2` for Singly Linked-List Queue, then use the interactive menu (options `1–14`).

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
Runs 46 automated assertions covering all 22+ required scenarios across both `ArrayQueue` and `LinkedQueue`. See [tests/test_cases.md](tests/test_cases.md) for the full table.

## 13. Benchmark Instructions
```bash
make benchmark   # Runs 1k, 5k, 10k, 50k orders -> reports/benchmark_results.csv
make plot        # Generates reports/performance_graph.png (requires matplotlib)
```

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
