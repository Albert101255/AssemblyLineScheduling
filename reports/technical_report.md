# Technical Report: Q5 – Assembly Line Job Scheduling (PCB Manufacturing)

**Student Name:** Abraham Albert R  
**Register Number:** 310625104601  
**Section:** C  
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
- `Start = max(Arrival, CurrentTime, PreviousCompletion)`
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
The automated test harness (`tests/test_runner.cpp`) executed **54 assertions** across both implementations:
- **Passed:** `54 / 54`
- **Failed:** `0`
- Verified categories: normal registration, single/multi-order processing, idle gaps, busy-station waiting, empty queue, invalid quantity/duration, duplicate IDs, cancellation (first/middle/last/single/nonexistent/completed), deadline met/missed, strict clock refusal, **simulation-clock advance regression (`10:00` with `09:00` arrival schedules at `10:00 -> 10:30`)**, **non-mutating estimated pending schedule**, circular wraparound (`TC20`) and **cancellation across wraparound (`TC20-CAN`)**, capacity overflow (`TC19`), **strict 24-hour clock validation (`25:30`, `48:00`, `99:00`, `24:00`)**, **64-bit duration math & overflow rejection (`TC-OVF`)**, `ArrayQueue == LinkedQueue` equivalence on `data/orders.csv`, malformed CSV rejection, **RFC-4180 escaped quote decoding & unmatched quote rejection (`TC-CSV-Q`)**, CSV report export, and 5,000-order stress tests on both queues.

Full test log is recorded in `tests/test_cases.md`.

---

## 8. Empirical Performance Benchmark (ArrayQueue vs. LinkedQueue)
**Environment:** `GCC 15.2.0` (`-std=c++17 -O2`) | **CPU:** `Intel(R) Core(TM) i5-7200U @ 2.50GHz` | **OS:** Linux  
**Methodology:** Measured using `std::chrono::steady_clock` with **1 warm-up pass** followed by repeated trials (**5 trials** for `N ≤ 10,000`, **3 trials** for `N = 50,000`), reporting the **median**. Every `enqueue`, `cancelOrder`, and `dequeue` return value is verified. Each trial enqueues `N` orders, traverses all `N`, cancels up to 200 evenly distributed IDs across front/middle/rear, and dequeues all remaining orders.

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

![ArrayQueue vs LinkedQueue Performance Benchmark](performance_graph.png)
*Figure 1: Empirical performance comparison of `ArrayQueue` vs. `LinkedQueue` generated from `reports/benchmark_results.csv` (1 warm-up + median of repeated trials).*

> **Memory Note:** `Est. Structural Mem (B)` measures only inline queue/node storage (`sizeof(Queue) + capacity/count × slot/node size`). It **excludes** dynamically allocated `std::string` character buffers and `malloc` heap chunk metadata.

### Key Engineering Insights
1. **Pure FIFO (`enqueue` / `dequeue`):** At `N = 50,000`, `ArrayQueue` is **1.39× faster for enqueue** (`3.541 ms` vs. `4.928 ms`) and **1.94× faster for dequeue** (`1.819 ms` vs. `3.530 ms`) due to contiguous memory, CPU cache locality, and avoiding `N` separate `new`/`delete` heap allocator calls.
2. **Traversal:** At `N = 50,000`, `ArrayQueue` scans in **0.917 ms** vs. `LinkedQueue` **2.042 ms** (**2.23× faster**) because linear memory access outperforms pointer chasing.
3. **Mid-Queue Cancellation:** `LinkedQueue` is dramatically faster (**3.71× faster** at `N = 50,000`: `103.371 ms` vs. `383.659 ms`). Both spend $O(n)$ searching for the ID, but `LinkedQueue` unlinks in **$O(1)$ pointer update**, whereas `ArrayQueue` shifts up to $n$ `Order` structs (144 bytes each after widening scheduling fields to `long long`) backward through the circular buffer.
4. **Estimated Structural Memory:** `ArrayQueue` uses **~5.3% less** inline structural memory at `N = 50,000` (7.20 MB vs. 7.60 MB) because it avoids the 8-byte `next` pointer per node. Actual heap overhead is even higher for `LinkedQueue` due to per-node allocator metadata.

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
