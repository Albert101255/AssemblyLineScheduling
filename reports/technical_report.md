# Technical Report: Q5 – Assembly Line Job Scheduling (PCB Manufacturing)

**Course Assignment:** Data Structures (C++17)  
**Domain:** Electronics Manufacturing — Sequential PCB Production Workstation  
**Primary Implementations:** Circular Array Queue (`ArrayQueue`) vs. Singly Linked-List Queue (`LinkedQueue`)

---

## 1. Introduction
Scheduling jobs accurately on a bottleneck manufacturing workstation directly affects customer delivery dates, idle costs, and throughput. This project models a **single sequential PCB assembly workstation** operating under **First Come, First Served (FCFS)** scheduling. The core academic focus is implementing, verifying, and empirically benchmarking two fundamental FIFO queue data structures—a **circular array queue** and a **singly linked-list queue**—from scratch in C++17.

---

## 2. Industry Problem Description
In electronics manufacturing, PCB production orders arrive throughout a work shift (starting at `08:00`). Each order consists of:
1. Unique Order ID
2. Product name (e.g., *Sensor Control PCB*, *Motor Driver PCB*)
3. Quantity of boards
4. Arrival time (`HH:MM`)
5. Processing time per unit (minutes/board)
6. Target deadline (`HH:MM`)

Operational constraints:
- The workstation processes **one order at a time** (non-preemptive).
- Orders arriving while the station is busy must wait in a FIFO pending queue.
- Only **pending** orders may be cancelled; completed orders cannot be undone.
- Remaining orders must keep their original arrival order after any cancellation.

---

## 3. Requirements Analysis
The system is organized into six functional modules plus CSV I/O and benchmarking:
1. **Order Registration:** Validates uniqueness, positive quantity/duration, valid `HH:MM` format at or after `08:00`, `deadline >= arrival`, and chronological arrival stream.
2. **Pending Order Management:** View all pending orders, peek at the next order, enqueue new orders, cancel by ID, and track pending count.
3. **Order Processing:** Dequeues the front order, enforces optional strict clock check (cannot process before arrival time), computes scheduling metrics, and moves the order to completed history.
4. **Completion Schedule:** Tabular report displaying arrival, start, duration, completion, waiting time, deadline, and `ON TIME` / `DELAYED` status.
5. **Cancellation Management:** Rejects nonexistent or already-completed IDs; safely removes first, middle, last, or single-node pending orders.
6. **Scheduling Statistics:** Computes total busy time, idle time, average waiting time, average turnaround time, on-time/delayed counts, and **workstation utilization** over the explicitly defined observation window `[First Order Arrival → Last Order Completion]`.

---

## 4. Data Structure Selection & Justification
Both queues implement a shared abstract interface `IOrderQueue`, guaranteeing zero duplication in `Scheduler` or `Benchmark`.

- **Circular Array Queue (`ArrayQueue`):** Stores `Order` records in a contiguous heap array (`Order* buffer_`) of configurable capacity `C`. Indices advance using modulo arithmetic:
  - `rear_ = (rear_ + 1) % capacity_` on `enqueue`
  - `front_ = (front_ + 1) % capacity_` on `dequeue`
  - Maintaining `count_` removes the classic empty-vs-full ambiguity without wasting an array slot.
- **Singly Linked-List Queue (`LinkedQueue`):** Stores each `Order` inside a heap-allocated `Node { Order data; Node* next; }` linked from `front_` to `rear_`. It grows dynamically with no overflow limit and frees every node deterministically in its RAII destructor (`~LinkedQueue()`).

No `std::queue` is used anywhere in the implementation.

---

## 5. Algorithms & Pseudocode

### Circular Array Enqueue & Dequeue
```text
ENQUEUE(order):
    if count == capacity: return false
    buffer[rear] = order
    rear = (rear + 1) mod capacity
    count = count + 1
    return true

DEQUEUE(outOrder):
    if count == 0: return false
    outOrder = buffer[front]
    front = (front + 1) mod capacity
    count = count - 1
    if count == 0: front = 0; rear = 0
    return true
```

### Circular Array Order-Preserving Cancellation
```text
CANCEL(orderId):
    find logical offset pos in [0, count) where buffer[(front + pos) mod cap].id == orderId
    if not found: return false
    for i = pos to count - 2:
        buffer[(front + i) mod cap] = buffer[(front + i + 1) mod cap]
    rear = (rear + cap - 1) mod cap
    count = count - 1
    return true
```

### Singly Linked-List Cancellation (4 Cases)
```text
CANCEL(orderId):
    curr = front; prev = null
    while curr != null:
        if curr.data.id == orderId:
            if prev == null and curr.next == null:   // Only node
                front = rear = null
            else if prev == null:                    // First node
                front = curr.next
            else if curr.next == null:               // Last node
                prev.next = null; rear = prev
            else:                                    // Middle node
                prev.next = curr.next
            delete curr; count--; return true
        prev = curr; curr = curr.next
    return false
```

### FCFS Scheduling Equations & Manual Verification
For an order arriving at `A`, quantity `Q`, per-unit time `P`, deadline `D`, and station availability `S_prev`:
- `Duration = Q × P`
- `Start = max(A, S_prev)`
- `Completion = Start + Duration`
- `Waiting = Start − A`
- `Turnaround = Completion − A`
- `Utilization = (Total Busy Time / (Last Completion − First Arrival)) × 100%`

**Manual Example** (`08:00 = min 0`):
- `ORD-1`: `A=0, Q=10, P=2 (Dur=20), D=30` → `Start=0, Comp=20, Wait=0, ON TIME`
- `ORD-2`: `A=10, Q=15, P=2 (Dur=30), D=45` → `Start=20, Comp=50, Wait=10, DELAYED`
- `ORD-3`: `A=60, Q=5, P=4 (Dur=20), D=90` → `Start=60, Comp=80, Wait=0, ON TIME` (10 min idle gap `[50→60]`)
- `Utilization = (70 / 80) × 100% = 87.5%` (distinct from on-time rate `2/3 = 66.7%`).

---

## 6. Implementation Overview
- **Language & Compiler:** C++17 compiled with `g++ 15.2.0` (`-O2 -Wall -Wextra -Wpedantic -Wshadow`) with zero warnings.
- **Modular Structure:** Separate headers (`include/`) and sources (`src/`) for `Order`, `IOrderQueue`, `ArrayQueue`, `LinkedQueue`, `Scheduler`, `CSVHandler`, `Benchmark`, and CLI entry point `main.cpp`.
- **Resource Safety:** Both queues implement RAII destructors, deleted copy constructors/assignment operators, and `noexcept` move semantics.

---

## 7. Test Results
The automated test harness (`tests/test_runner.cpp`) executed **46 assertions** across both implementations:
- **Passed:** `46 / 46`
- **Failed:** `0`
- Verified categories: normal registration, single/multi-order processing, idle gaps, busy-station waiting, empty queue, invalid quantity/duration, duplicate IDs, cancellation (first/middle/last/single/nonexistent/completed), deadline met/missed, strict clock refusal, circular wraparound (`TC20`), capacity overflow (`TC19`), `ArrayQueue == LinkedQueue` equivalence on `data/orders.csv`, malformed CSV rejection (`5 bad, 1 valid`), CSV report export, and 5,000-order stress tests on both queues.

Full test log is recorded in `tests/test_cases.md`.

---

## 8. Empirical Performance Benchmark (ArrayQueue vs. LinkedQueue)
Measured using `std::chrono::steady_clock` on the compiled `-O2` binary across identical deterministic datasets (`N = 1,000; 5,000; 10,000; 50,000`). Each run enqueues `N` orders, traverses all `N`, cancels up to 200 evenly distributed IDs across front/middle/rear, and dequeues all remaining orders.

| N | Queue | Enqueue (ms) | Traverse (ms) | Cancel ≤200 (ms) | Dequeue (ms) | Total (ms) | Structural Memory (bytes) |
|---:|---|---:|---:|---:|---:|---:|---:|
| 1,000 | ArrayQueue | 0.123 | 0.015 | 5.931 | 0.021 | 6.091 | 112,048 |
| 1,000 | LinkedQueue | 0.142 | 0.006 | 0.478 | 0.051 | 0.677 | 120,032 |
| 5,000 | ArrayQueue | 0.295 | 0.048 | 22.717 | 0.194 | 23.254 | 560,048 |
| 5,000 | LinkedQueue | 1.161 | 0.324 | 5.546 | 0.289 | 7.322 | 600,032 |
| 10,000 | ArrayQueue | 0.520 | 0.119 | 51.735 | 0.248 | 52.623 | 1,120,048 |
| 10,000 | LinkedQueue | 1.138 | 0.113 | 8.883 | 0.706 | 10.841 | 1,200,032 |
| 50,000 | ArrayQueue | 4.172 | 0.584 | 292.609 | 1.488 | 298.854 | 5,600,048 |
| 50,000 | LinkedQueue | 7.398 | 0.758 | 66.666 | 3.367 | 78.190 | 6,000,032 |

*(Visual chart saved at `reports/performance_graph.png`, generated from `reports/benchmark_results.csv`.)*

### Key Engineering Insights
1. **Pure FIFO (`enqueue` / `dequeue`):** `ArrayQueue` is consistently faster (**1.77× faster enqueue** and **2.26× faster dequeue** at `N = 50,000`) due to contiguous memory, strong CPU cache locality, and avoiding `N` separate `new`/`delete` heap allocator calls.
2. **Traversal:** At `N = 50,000`, `ArrayQueue` scans in **0.584 ms** vs. `LinkedQueue` **0.758 ms** because linear memory access outperforms pointer chasing.
3. **Mid-Queue Cancellation:** `LinkedQueue` is dramatically faster (**4.39× faster** at `N = 50,000`: `66.666 ms` vs. `292.609 ms`). While both structures spend $O(n)$ searching for the target ID, `LinkedQueue` deletes it in **$O(1)$ pointer relinking**, whereas `ArrayQueue` must shift up to $n$ `Order` structs (112 bytes each, containing two `std::string` fields) backward through the circular buffer.
4. **Memory Usage:** `ArrayQueue` uses **~7.1% less structural memory** at `N = 50,000` (5.60 MB vs. 6.00 MB) because it has no per-node `next` pointer (8 bytes on 64-bit Linux). Actual allocator overhead is even higher for `LinkedQueue` due to per-allocation `malloc` chunk metadata.

---

## 9. Time and Space Complexity Analysis

| Operation | ArrayQueue | LinkedQueue | Analysis |
|---|---|---|---|
| `enqueue()` | $O(1)$ | $O(1)$ | Bounded capacity vs. dynamic allocation |
| `dequeue()` | $O(1)$ | $O(1)$ | Single index update vs. `delete` |
| `front()` | $O(1)$ | $O(1)$ | Constant-time access |
| `findOrder()` | Avg/Worst $O(n)$ | Avg/Worst $O(n)$ | Unsorted IDs require linear scan |
| `cancelOrder()` | Avg/Worst $O(n)$ | Avg/Worst $O(n)$ | Array shifts elements; Linked relinks in $O(1)$ after find |
| `display()` / traverse | $O(n)$ | $O(n)$ | Array enjoys sequential cache prefetching |
| Scheduling metrics | $O(1)$ / order | $O(1)$ / order | Arithmetic formulas |
| Space | $O(C)$ | $O(n)$ | Fixed buffer $C$ vs. dynamic nodes with pointer overhead |

---

## 10. Conclusion
Both `ArrayQueue` and `LinkedQueue` correctly implement non-preemptive FCFS assembly line scheduling and produce identical scheduling results across all tests and datasets. Benchmark measurements confirm the classic systems trade-off:
- Choose **Circular `ArrayQueue`** when maximum queue depth is known, memory efficiency matters, and workloads are dominated by pure FIFO `enqueue`/`dequeue` operations.
- Choose **Singly `LinkedQueue`** when queue length is unpredictable or frequent mid-queue cancellations of large order structs occur.

Future extensions include pairing a doubly linked list with a hash map for $O(1)$ cancellation, supporting dynamic circular-array resizing, and adding multi-station parallel scheduling or priority/EDF dispatching.
