# Test Cases & Verification Results — Q5: Assembly Line Job Scheduling

All tests were executed using the compiled C++17 automated test runner (`./test_runner` via `make test`) against **both** `ArrayQueue` (prefix `ARR`) and `LinkedQueue` (prefix `LNK`), plus structure-specific and CSV tests.

**Final Summary:** `54 passed, 0 failed`

| Test Case ID | Scenario | Input | Expected Result | Actual Result | Status |
|---|---|---|---|---|---|
| ARR-01 / LNK-01 | Normal order registration | `O1, PCB-A, qty=10, arr=08:00, proc=2, dl=08:30` | Registered; `pendingCount == 1` | Registered; `pendingCount == 1` | PASS |
| ARR-02 / LNK-02 | Processing one order | Process `O1` | `start=08:00, dur=20, comp=08:20, wait=0, ON TIME` | Exact match | PASS |
| ARR-03 / LNK-03 | Processing multiple orders + utilization | `O1(0,20,30), O2(10,30,45), O3(60,20,90)` | `busy=70, window=80, idle=10, util=87.5%, 2 on-time, 1 delayed` | Exact match | PASS |
| ARR-04 / LNK-04 | Orders arriving at different times | `O1(0->10), O2(30->40)` | `O2.start=30, O2.wait=0` (20 min idle gap) | Exact match | PASS |
| ARR-05 / LNK-05 | Order arriving while station is busy | `O1(0->30), O2(arr=10, dur=8)` | `O2.start=30, O2.wait=20, O2.comp=38` | Exact match | PASS |
| ARR-06 / LNK-06 | Empty queue handling | Peek & process on empty queue | Both return `false`; `isEmpty() == true` | Exact match | PASS |
| ARR-07 / LNK-07 | Invalid order quantity | `qty=0` and `qty=-5` | Both rejected with validation error | Both rejected | PASS |
| ARR-08 / LNK-08 | Invalid processing duration | `proc=0` and `proc=-2` | Both rejected with validation error | Both rejected | PASS |
| ARR-09 / LNK-09 | Duplicate order ID | Register `DUP-1` twice | Second registration rejected | Rejected | PASS |
| ARR-10 / LNK-10 | Cancel first pending order | Queue `[A, B, C]`, cancel `A` | `B` becomes front; `size == 2` | Exact match | PASS |
| ARR-11 / LNK-11 | Cancel middle pending order | Queue `[A, B, C]`, cancel `B` | Processed order is `[A, C]` (FIFO preserved) | Exact match | PASS |
| ARR-12 / LNK-12 | Cancel last pending order | Queue `[A, B, C]`, cancel `C` | Processed order is `[A, B]` | Exact match | PASS |
| ARR-13 / LNK-13 | Cancel nonexistent order | Cancel `GHOST` | Rejected; queue unchanged | Rejected | PASS |
| ARR-14 / LNK-14 | Attempt to cancel completed order | Process `A`, then cancel `A` | Rejected as already `COMPLETED` | Rejected | PASS |
| ARR-15 / LNK-15 | Deadline met | `comp=20, deadline=20` | `ON TIME` | `ON TIME` | PASS |
| ARR-16 / LNK-16 | Deadline missed | `comp=40, deadline=35` | `DELAYED` | `DELAYED` | PASS |
| ARR-17 / LNK-17 | No waiting time | `O1(0->10), O2(arr=15->25)` | `wait=0` for both orders | Exact match | PASS |
| ARR-18 / LNK-18 | Multiple orders with waiting time | `O1(0->20), O2(arr=5), O3(arr=10)` | `avgWaitingTime == 15.0` min | Exact match | PASS |
| TC19 | ArrayQueue capacity reached | `ArrayQueue(3)`, enqueue 4 orders | 4th enqueue returns `false`; `isFull() == true` | Exact match | PASS |
| TC20 | Circular queue wraparound | `ArrayQueue(3)`: enq 1,2,3; deq 1,2; enq 4,5 | Wraps to slots 0,1; dequeues `[3, 4, 5]` | Exact match | PASS |
| TC21 | LinkedQueue single-node cancel + reuse | Enq `SOLO`, cancel `SOLO`, enq `NEXT` | Empties cleanly; `front == NEXT, size == 1` | Exact match | PASS |
| ARR-22 / LNK-22 | Large dataset stress test | 5,000 sequential orders | All 5,000 registered & processed cleanly | Exact match | PASS |
| ARR-CLK / LNK-CLK | Strict clock arrival check | Order at `09:00`, clock at `08:00`, `allowClockAdvance=false` | Processing refused | Refused | PASS |
| TC-EQ | Implementation equivalence | `data/orders.csv` (15 orders, cancel `ORD-004`) | Identical stats on `ArrayQueue` and `LinkedQueue` | Identical | PASS |
| TC-CSV | Malformed CSV row validation | `data/orders_malformed_test.csv` (5 bad, 1 good) | 5 rows rejected, 1 valid row (`GOOD-001`) imported | Exact match | PASS |
| TC-CSV-Q | CSV escaped quotes & unmatched quotes | `data/orders_quotes_test.csv` (`""`, unmatched `"`, trailing junk) | `""` decoded to `"`; 2 malformed rows rejected | Exact match | PASS |
| TC20-CAN | Cancel after circular wraparound | `ArrayQueue(4)`: wrap `[C, D, E, F]`, cancel `D` | Remaining dequeue order is `[C, E, F]` | Exact match | PASS |
| ARR-CLK2 / LNK-CLK2 | Simulation clock regression | Order arrives `09:00` (dur 30), clock at `10:00` | Schedules `10:00 -> 10:30` (`wait = 60`) | Exact match | PASS |
| ARR-EST / LNK-EST | Estimated pending schedule | Pending `[A(0,20), B(10,30), C(20,15)]` | Projects `0->20, 20->50, 50->65`; queue untouched | Exact match | PASS |
| TC-TIME | Strict 24h clock validation | `25:30`, `48:00`, `99:00`, `24:00`, `07:59`, `12:60` | All rejected; `08:00` and `23:59` accepted | Exact match | PASS |
| TC-OVF | 64-bit arithmetic & overflow rejection | `100000*50000` (5B) & `LLONG_MAX/2 * 3` | 5B succeeds safely; overflow rejected without UB | Exact match | PASS |
| TC-EXP | CSV completion report export | Export completed schedule to CSV | File created with header & row data | Succeeded | PASS |
