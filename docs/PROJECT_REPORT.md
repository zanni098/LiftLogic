# LiftLogic Project Report

**Course:** Computer Programming (1st Semester UG)  
**Department:** Software Engineering, Section A  
**University:** Bahria University  
**Project:** LiftLogic: Elevator Dispatch and Waiting-Time Optimization Simulator  
**Repository:** <https://github.com/zanni098/LiftLogic>  
**Report date:** December 2026

## 1. Title

**LiftLogic: Elevator Dispatch and Waiting-Time Optimization Simulator**

LiftLogic is a console-based C++ simulation of a seven-level university
building served by one to three elevators. It compares simple and heuristic
dispatch strategies on the same passenger requests to show how assignment
decisions affect waiting time and unnecessary elevator movement.

## 2. Problem Statement

Students and staff in a seven-level department building often wait too long for
elevators during morning arrivals and class changeovers. The problem is not only
the number of elevators; it is also how incoming requests are assigned. A poor
rule can leave one elevator busy while another is idle, increasing waiting time
and unnecessary travel.

The project asks:

> Given the same passenger requests and the same elevator configuration, which
> dispatch strategy produces the lowest waiting time and movement?

LiftLogic models the building as Basement (`B = -1`), Ground (`G = 0`), and
Floors `1` through `5`. The default configuration has two elevators, with
what-if support for one, two, or three elevators.

## 3. Description / Features

### Building and request model

- Seven levels: `B`, `G`, `1`, `2`, `3`, `4`, `5`.
- One to three elevators; two elevators by default.
- Passenger request fields: id, pickup floor, destination floor, arrival time.
- Arrival times are capped at `1,000,000` to keep wait and movement arithmetic
  inside the `int` range.
- Manual input validates floors, duplicate pickup/destination pairs, and arrival
  times.
- Seeded generation supports three traffic patterns:
  - **Random:** uniform floors and arrival steps of `0..3`.
  - **Morning peak:** mostly Basement/Ground pickups heading upward, with
    arrival steps of `1..4`.
  - **Class changeover:** many closely spaced requests, mostly travelling
    downward, with arrival steps of `0..2`.

### Dispatch strategies

| Strategy | Rule | Strength / limitation |
|---|---|---|
| Round-robin | Alternate requests between elevators. | Simple and fair, but ignores position and workload. |
| Distance-only | Choose the elevator closest to the pickup floor. | Reduces travel in some cases, but can overload a nearby busy elevator. |
| LiftLogic heuristic | Choose the elevator with the earliest estimated pickup: `max(arrival, freeAt) + distance(lastFloor, pickupFloor)`. | Balances proximity and busyness; heuristic, not guaranteed optimal. |

All strategies dispatch requests in arrival-time order, with request id as the
tie-breaker. This makes comparison independent of the order in which requests
were entered.

### Metrics and comparison

The program reports:

- average waiting time,
- longest waiting time,
- total floors travelled,
- passengers served.

Every strategy is run on a fresh working copy of the same requests with freshly
reset elevators. Stored requests are never modified by a simulation or a
comparison.

### What-if mode

Menu option `7` compares one, two, and three elevators on the same request set.
It prints a compact table with average wait, maximum wait, movement, and served
passengers, making the trade-off between fleet size and service quality easy to
inspect.

### Reports and console display

- Menu options `8` and `9` save and load a readable text report.
- The report contains the comparison table and request rows for the selected
  strategy.
- Menu option `5` prints elevator status and a seven-floor shaft snapshot at the
  start and at the final simulation time.
- Snapshot markers are reconstructed for the requested time, so the `t=0` view
  shows the real starting positions rather than the final positions.

## 4. C++ Concept Mapping

| Course concept | Where it is used in LiftLogic |
|---|---|
| Structures | `Elevator`, `PassengerRequest`, and `SimulationResult` model elevators, requests, and metrics. |
| Arrays | Fixed-size arrays store requests, elevator queues, and per-strategy results. |
| Pointers | Elevator and request arrays are passed and traversed with pointers; dispatch chooses the best elevator through pointer-based search. |
| Functions | Validation, floor helpers, request generation, dispatch, simulation, metrics, report I/O, and menu handlers are separate functions. |
| Loops | Menu processing, request generation, queue processing, elevator evaluation, simulation, and report iteration use loops. |
| Conditionals | Input validation, traffic-pattern rules, dispatch tie-breaking, duplicate-floor checks, and status decisions use conditionals. |
| References | Request counts and selected state are updated through references such as `int& requestCount`. |
| Dynamic memory | The main request array is allocated with `new[]` and released with `delete[]`. |
| File handling (bonus) | Reports are written with `ofstream` and read with `ifstream` in `Report.cpp`. |
| Separation of concerns | Headers declare interfaces; source files implement model, dispatch, simulation, comparison, generation, reporting, and menu logic. |

## 5. Expected Output / Mockups

The tables in this section are copied from `docs/MOCKUPS.md`, which records
captured runs of the current implementation on Windows with MSVC 19.44. The
g++ and clang++ build commands in the README are equivalent cross-platform
alternatives; they were not used for the recorded capture. The full transcript,
including missing-file and empty-file checks, is in
[`docs/MOCKUPS.md`](MOCKUPS.md).

### 5.1 Main menu

```text
==============================
 LIFTLOGIC - ELEVATOR DISPATCH
==============================
1. Start new simulation
2. Enter passenger requests
3. Generate requests (random / morning peak / class change)
4. Select dispatch strategy
5. Run simulation and view elevator status
6. Compare strategies
7. What-if: 1, 2 or 3 elevators
8. Save report
9. Load previous report
0. Exit
Choice:
```

### 5.2 Reproducible generated requests

Seed `42`, Morning peak, five requests:

```text
Stored passenger requests (5):
 ID | Pickup | Destination | Arrival
----+--------+-------------+--------
 1  | G      | 4           | 4
 2  | B      | 5           | 8
 3  | G      | 4           | 10
 4  | 5      | 2           | 12
 5  | B      | 1           | 16
```

The same pattern, count, and seed always replay the same requests.

### 5.3 Strategy comparison

```text
Strategy comparison (same request set, 2 elevators):

Strategy             | Avg Wait | Max Wait | Movement | Served
---------------------+----------+----------+----------+-------
Round-robin          |     3.00 |        7 |       29 |      5
Distance-only        |     2.60 |        5 |       27 |      5
LiftLogic heuristic  |     2.60 |        5 |       27 |      5

LiftLogic is a heuristic, not a guaranteed optimal strategy.
```

### 5.4 What-if comparison

```text
What-if: LiftLogic heuristic on the same 5 requests (1, 2, and 3 elevators):

Elevators | Avg Wait | Max Wait | Movement | Served
-----------+----------+----------+----------+-------
1         |    11.00 |       19 |       33 |      5
2         |     2.60 |        5 |       27 |      5
3         |     1.00 |        3 |       24 |      5

Stored requests were not modified. Current elevator count is now 2.
```

### 5.5 Shaft snapshots

The same three manual requests (`G -> 4` at `t=0`, `1 -> 5` at `t=2`,
`B -> G` at `t=5`) produce distinct start and end views:

```text
Shaft snapshot at t=0
Floor | E1 | E2 | Waiting
------+------+------+----------
 5 |    |    |
 4 |    |    |
 3 |    |    |
 2 |    |    |
 1 |    |    |
 G |E1  |E2  |
 B |    |    |

Shaft snapshot at t=11
Floor | E1 | E2 | Waiting
------+------+------+----------
 5 |    |E2  |
 4 |    |    |
 3 |    |    |
 2 |    |    |
 1 |    |    |
 G |E1  |    |
 B |    |    |
```

### 5.6 Saved report

```text
LIFTLOGIC REPORT
================
Generated by: LiftLogic
Elevators: 2
Requests: 5
Seed info: seed=42, Morning peak, 5 request(s)

Strategy           AvgWait  MaxWait  Movement  Served
Round-robin           3.00        7        29       5
Distance-only         2.60        5        27       5
LiftLogic heuristic    2.60        5        27       5

REQUESTS
ID  | Pickup | Destination | Arrival | Assigned | Wait
---+--------+-------------+---------+----------+-----
1   | G      | 4           | 4       | 1        | 0
2   | B      | 5           | 8       | 2        | 1
3   | G      | 4           | 10      | 1        | 4
4   | 5      | 2           | 12      | 2        | 3
5   | B      | 1           | 16      | 2        | 5

End of report
```

## 6. Real-World Usefulness

LiftLogic demonstrates a practical resource-allocation problem: matching
limited service capacity to incoming demand. The same idea appears in delivery
dispatching, call-centre routing, job scheduling, and any system where work must
be assigned to a small pool of servers.

The project is intentionally explainable:

- each strategy has a short, testable rule;
- every strategy sees the same requests;
- results are reported with more than one metric, so a lower average wait cannot
  hide a very long worst-case wait;
- what-if mode shows how service changes when capacity is added.

It does not control real elevators and does not claim that the LiftLogic rule is
mathematically optimal. Its value is as an analytical model and as a
demonstration of applying first-semester C++ concepts to a realistic problem.

## 7. Team Roles

| Name | Enrollment Number | GitHub Username | Role |
|---|---|---|---|
| Asad Jehan Zeb (Leader) | 09-131262-021 | [@zanni098](https://github.com/zanni098) | Core model, dispatch logic, integration |
| Jamaima Khan | 09-131262-033 | [@jamaima-khan77](https://github.com/jamaima-khan77) | Request input/generation, simulation engine, display/what-if |
| Abdullah Wajid | 09-131262-007 | [@abbasiiiabdullah717-sketch](https://github.com/abbasiiiabdullah717-sketch) | Metrics, comparison reporting, file handling, testing/docs |

## Build and Run

From the repository root, build the main program with a C++17 compiler:

```bash
g++ -std=c++17 -Wall -Wextra -Iinclude src/*.cpp -o liftlogic
```

Run it with:

```bash
./liftlogic      # Linux/macOS
.\liftlogic.exe  # Windows
```

For MSVC, use a Developer Command Prompt:

```bat
cl /nologo /EHsc /std:c++17 /W4 /utf-8 /Iinclude src\*.cpp /Fe:liftlogic.exe
```

The full manual and automated test checklist is in
[`docs/TEST_CHECKLIST.md`](TEST_CHECKLIST.md).

## Limitations and Future Work

### Limitations

- Educational simulation only; it does not control real elevator hardware.
- No door timing, acceleration, passenger capacity, or real-time concurrency.
- Requests are served on a simplified floor-distance model.
- The LiftLogic heuristic is not guaranteed to be optimal.
- Reports are plain text rather than a graphical dashboard.

### Possible future work

- Add elevator capacity and door dwell time.
- Model direction-aware queueing and multi-stop trips.
- Add more traffic patterns and configurable building sizes.
- Export results to CSV or a simple chart.
- Add automated CI builds for g++, clang++, and MSVC.
- Add a graphical front end while keeping the console simulation as the core.

## Conclusion

LiftLogic meets the course goal of building a complete, understandable C++
application with arrays, structures, functions, pointers, loops, conditionals,
validation, and file handling. It turns a familiar campus problem into a
reproducible experiment: the same requests are generated or entered, all three
strategies are compared, and the effect of elevator count is shown directly.
