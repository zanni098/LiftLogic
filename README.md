# LiftLogic: Elevator Dispatch and Waiting-Time Optimization Simulator

LiftLogic is a console-based C++ simulation for a 7-level, 2-elevator building. It compares elevator dispatch strategies using the same passenger request set to measure waiting time and unnecessary movement.

> **Course project** — Bahria University, Computer Programming (1st Semester UG), Software Engineering Department, Section A.

## Team

| Name | Enrollment Number | GitHub Username | Role |
|---|---|---|---|
| Asad Jehan Zeb (Leader) | 09-131262-021 | [@zanni098](https://github.com/zanni098) | Core model, dispatch logic, integration |
| Jamaima Khan | 09-131262-033 | [@jamaima-khan77](https://github.com/jamaima-khan77) | Request input/generation, simulation engine, display/what-if |
| Abdullah Wajid | 09-131262-007 | [@abbasiiiabdullah717-sketch](https://github.com/abbasiiiabdullah717-sketch) | Metrics, comparison reporting, file handling, testing/docs |

## Problem Statement

Students and staff in a 7-level department building (Basement, Ground, Floors 1–5) often wait too long for elevators during peak periods. The issue is not only elevator count, but how requests are assigned. A poor dispatch rule can leave one elevator busy while another is idle, increasing wait time and unnecessary travel.

LiftLogic asks: **given the same passenger requests and two elevators, which dispatch strategy minimizes waiting time and unnecessary movement?**

## Features

- **Building model:** 7 levels (`B=-1, G=0, 1..5`), with 1–3 elevators supported.
- **Request handling:** manual entry with validation (PR 2; arrival capped at `1,000,000`) and seeded generation (PR 8).
- **Strict numeric prompts:** every menu/count/seed/floor prompt parses the whole line, so `1x`, `1 2`, and `1.5` are rejected instead of silently becoming `1` (issue #20).
- **Traffic patterns:** random, morning peak, class changeover (PR 8).
- **Dispatch strategies:** Round-robin, Distance-only, LiftLogic heuristic (PR 4; selectable in the menu from PR 7).
- **Metrics:** average wait, longest wait, total floors travelled, passengers served (PR 3; wired into simulation/comparison).
- **Fair comparison:** same request set across all strategies (PR 6; wired into menu option 6 in PR 7).
- **Arrival-order dispatch:** assignments use arrival time (then id), so out-of-order entry cannot change the comparison (issue #23).
- **What-if mode:** compare 1, 2, and 3 elevators on the same requests (PR 8).
- **Reports:** save a readable text report and load/print it again with file handling (PR 9).
- **Console visualization:** simple shaft/status snapshot view (PR 5; wired into menu option 5).

## C++ Concepts Used

| Concept | Use in LiftLogic |
|---|---|
| Structures | `Elevator`, `PassengerRequest`, `SimulationResult` model simulation entities and metrics. |
| Arrays | Store elevators, requests, queues, and per-strategy results. |
| Pointers | Pass/traverse elevators and requests; pointer-based best-elevator selection implemented in PR 4. |
| Functions | Validation, floor helpers, dispatch strategies, simulation, metrics, report I/O. |
| Loops | Menu loop, request processing, elevator evaluation, simulation/report iteration. |
| Conditionals | Input validation, strategy decisions, tie handling, direction/status checks. |
| File handling (bonus) | Save/load text reports with `ofstream`/`ifstream` in `Report.cpp`. |

## Project Structure

```text
LiftLogic/
├── README.md
├── ABOUT.md
├── .gitignore
├── docs/
│   ├── MOCKUPS.md
│   ├── PR_PLAN.md
│   ├── PROJECT_REPORT.md
│   ├── TEST_CHECKLIST.md
│   └── CP-Project-14112026-064751pm.docx
├── include/
│   ├── Comparison.h
│   ├── Constants.h
│   ├── Dispatch.h
│   ├── Elevator.h
│   ├── FloorUtils.h
│   ├── InputUtils.h
│   ├── Metrics.h
│   ├── PassengerRequest.h
│   ├── Report.h
│   ├── RequestGenerator.h
│   ├── RequestInput.h
│   ├── RequestOrder.h
│   ├── Simulation.h
│   ├── SimulationResult.h
│   └── WhatIf.h
├── reports/
│   └── .gitkeep
├── src/
│   ├── Comparison.cpp
│   ├── Dispatch.cpp
│   ├── FloorUtils.cpp
│   ├── Metrics.cpp
│   ├── Report.cpp
│   ├── RequestGenerator.cpp
│   ├── RequestInput.cpp
│   ├── Simulation.cpp
│   ├── WhatIf.cpp
│   └── main.cpp
└── tests/
    ├── ComparisonTest.cpp
    ├── DispatchTest.cpp
    ├── InputParsingTest.cpp
    ├── MetricsTest.cpp
    ├── OrderIndependenceTest.cpp
    ├── ReportTest.cpp
    ├── RequestGeneratorTest.cpp
    ├── SimulationTest.cpp
    └── WhatIfTest.cpp
```

## Build and Run

### Prerequisites

- A C++17-compatible compiler (g++, clang++, or MSVC).

### Compile (g++)

From the `LiftLogic/` directory:

```bash
g++ -std=c++17 -Wall -Wextra -Iinclude src/*.cpp -o liftlogic
```

### Compile (clang++)

```bash
clang++ -std=c++17 -Wall -Wextra -Iinclude src/*.cpp -o liftlogic
```

### Compile (MSVC)

From a Developer Command Prompt for Visual Studio, in the `LiftLogic\` directory:

```bat
cl /nologo /EHsc /std:c++17 /W4 /utf-8 /Iinclude src\*.cpp /Fe:liftlogic.exe
```

### Compiler used for captured output

The status and sample output in `docs/TEST_CHECKLIST.md` and `docs/MOCKUPS.md`
were recorded on Windows with MSVC 19.44. The g++ and clang++ commands above are
equivalent cross-platform alternatives; they were not used to produce that
capture.

### Run

```bash
./liftlogic      # Linux/macOS
.\liftlogic.exe  # Windows
```

### Full test checklist

See [docs/TEST_CHECKLIST.md](docs/TEST_CHECKLIST.md) for the complete manual
edge-case matrix and all nine automated smoke-test commands. The sections below
summarize the main expected results.

### Test the PR 3 metrics helpers

The smoke test has its own `main`, so compile it separately from `src/*.cpp`:

```bash
g++ -std=c++17 -Wall -Wextra -Iinclude src/Metrics.cpp tests/MetricsTest.cpp -o metrics_test
./metrics_test   # Linux/macOS
.\metrics_test.exe  # Windows
```

Expected: waits `2, 4, 6` produce `Avg Wait = 4.00`, `Max Wait = 6`,
`Served = 3`, followed by a comparison table and a `PASS` line.

### Test the PR 4 dispatch helpers

The dispatch smoke test also has its own `main` and must be compiled separately:

```bash
g++ -std=c++17 -Wall -Wextra -Iinclude src/Dispatch.cpp src/FloorUtils.cpp tests/DispatchTest.cpp -o dispatch_test
./dispatch_test   # Linux/macOS
.\dispatch_test.exe  # Windows
```

Expected: estimates `3` and `4`, LiftLogic/Distance-only choose Elevator 1,
round-robin gives `E1, E2, E1, E2`, ties choose the lower id, and invalid
requests are skipped, followed by a `PASS` line.

### Test the PR 5 simulation helpers

This smoke test has its own `main`, so compile it separately from `src/*.cpp`:

```bash
g++ -std=c++17 -Wall -Wextra -Iinclude src/Dispatch.cpp src/FloorUtils.cpp src/Simulation.cpp tests/SimulationTest.cpp -o simulation_test
./simulation_test   # Linux/macOS
.\simulation_test.exe  # Windows
```

Expected: requests sort by arrival then id; dispatch follows that same order;
three requests on two elevators produce waits `0, 2, 1`, movement `7` (E1) and
`7` (E2), and served counts `2` and `1`; stored requests remain unchanged; zero
requests reset state safely; the shaft view prints all 7 floors and reconstructs
positions at the requested time; the maximum accepted arrival is simulated
without overflow, ending with `ALL SIMULATION TESTS PASSED`.

### Test the PR 6 comparison helpers

This smoke test also has its own `main`, so compile it separately from `src/*.cpp`:

```bash
g++ -std=c++17 -Wall -Wextra -Iinclude src/Comparison.cpp src/Dispatch.cpp src/FloorUtils.cpp src/Metrics.cpp src/Simulation.cpp tests/ComparisonTest.cpp -o comparison_test
./comparison_test   # Linux/macOS
.\comparison_test.exe  # Windows
```

Expected: five fixed requests produce three rows in the fixed order below, all
strategies serve `5` passengers, the original requests remain unchanged, and the
test ends with `PASS: comparison helpers produced a fair three-row table.`

```text
Strategy             | Avg Wait | Max Wait | Movement | Served
---------------------+----------+----------+----------+-------
Round-robin          |     2.60 |        6 |       25 |      5
Distance-only        |     3.60 |        9 |       24 |      5
LiftLogic heuristic  |     2.60 |        6 |       25 |      5
```

The test input is deliberately out of arrival order; issue #23 makes dispatch
follow arrival time before assignment. The numbers are heuristic results for the
test data, not a proof of optimality.

### Test the PR 8 seeded generator

This smoke test has its own `main`, so compile it separately from `src/*.cpp`:

```bash
g++ -std=c++17 -Wall -Wextra -Iinclude src/RequestGenerator.cpp src/FloorUtils.cpp src/RequestInput.cpp tests/RequestGeneratorTest.cpp -o request_generator_test
./request_generator_test   # Linux/macOS
.\request_generator_test.exe  # Windows
```

Expected: seed `42` + MorningPeak + `10` requests replay exactly, all three
patterns produce valid requests, arrival steps respect each pattern's range,
generation stops at `MAX_REQUESTS`, and the test ends with
`PASS: seeded generator is reproducible and valid.`

### Test the PR 8 what-if mode

This smoke test also has its own `main`:

```bash
g++ -std=c++17 -Wall -Wextra -Iinclude src/Comparison.cpp src/Dispatch.cpp src/FloorUtils.cpp src/Metrics.cpp src/Simulation.cpp src/WhatIf.cpp tests/WhatIfTest.cpp -o whatif_test
./whatif_test   # Linux/macOS
.\whatif_test.exe  # Windows
```

Expected: one row each for 1, 2, and 3 elevators, all five sample requests
served, stored requests unchanged, and
`PASS: what-if mode compares 1, 2, and 3 elevators fairly.`

### Test the PR 9 report file handling

This smoke test has its own `main`, so compile it separately from `src/*.cpp`:

```bash
g++ -std=c++17 -Wall -Wextra -Iinclude src/Report.cpp src/FloorUtils.cpp tests/ReportTest.cpp -o report_test
./report_test   # Linux/macOS
.\report_test.exe  # Windows
```

Expected: the test saves a report to `reports/report_test.txt`, checks its
header, three strategy rows, readable floor labels, and dash placeholders,
then loads it back line by line. It also verifies that an empty file is handled
gracefully and that a missing file returns `false` with a clear error, ending
with `PASS: report save/load handles valid, empty, and missing files.`

### Test arrival-order dispatch (issue #23)

This smoke test has its own `main`, so compile it separately from `src/*.cpp`:

```bash
g++ -std=c++17 -Wall -Wextra -Iinclude src/Comparison.cpp src/Dispatch.cpp src/FloorUtils.cpp src/Metrics.cpp src/Simulation.cpp tests/OrderIndependenceTest.cpp -o order_independence_test
./order_independence_test   # Linux/macOS
.\order_independence_test.exe  # Windows
```

Expected: the same six requests entered in two different orders produce
identical comparison tables and metrics, all six requests are served, both
stored arrays remain unchanged, and the test ends with
`PASS: arrival-order dispatch is independent of entry order.`

```text
Strategy             | Avg Wait | Max Wait | Movement | Served
---------------------+----------+----------+----------+-------
Round-robin          |     5.83 |       11 |       35 |      6
Distance-only        |     4.83 |        9 |       30 |      6
LiftLogic heuristic  |     4.83 |        9 |       30 |      6
```

### Test numeric prompt parsing (issue #20)

This smoke test has its own `main`, so compile it separately from `src/*.cpp`:

```bash
g++ -std=c++17 -Wall -Wextra -Iinclude tests/InputParsingTest.cpp -o input_parsing_test
./input_parsing_test   # Linux/macOS
.\input_parsing_test.exe  # Windows
```

Expected: plain integers (including surrounding spaces, `+7`, and `-3`) are
accepted; `1x`, `1 2`, `1.5`, `12abc`, non-numeric text, and out-of-range
values are rejected; a rejected line does not consume the next line; and the
test ends with `PASS: numeric prompts reject trailing characters.`

### Try the full menu path

Build the main program, choose `3` to generate requests (pattern, count, and
seed), or `2` to enter requests manually. Choose `4` to select a strategy,
`5` to run a simulation, `6` to compare all three strategies, and `7` for the
1/2/3-elevator what-if table. Choose `8` to save a report (press Enter to accept
`reports/liftlogic_report.txt`) and `9` to load and print a saved report. Use
`1` to reset a session and `0` to exit.

## Sample Output

The values below were captured from the built program, not invented for the
README. The full transcript is in [docs/MOCKUPS.md](docs/MOCKUPS.md).

### Menu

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

### Manual request entry

```text
How many requests would you like to add? (1-100): 3

Request 1 of 3:
Pickup floor (B=-1, G=0, 1-5): 0
Destination floor (B=-1, G=0, 1-5): 4
Arrival time (0-1000000): 0
Added request #1.

Request 2 of 3:
Pickup floor (B=-1, G=0, 1-5): 1
Destination floor (B=-1, G=0, 1-5): 5
Arrival time (0-1000000): 2
Added request #2.

Request 3 of 3:
Pickup floor (B=-1, G=0, 1-5): -1
Destination floor (B=-1, G=0, 1-5): 0
Arrival time (0-1000000): 5
Added request #3.

Stored passenger requests (3):
 ID | Pickup | Destination | Arrival
----+--------+-------------+--------
 1  | G      | 4           | 0
 2  | 1      | 5           | 2
 3  | B      | G           | 5
```

### Shaft view (menu option 5)

```text
Simulation strategy: LiftLogic heuristic

Elevator status:
 E  | Last | Free at | Queue | Movement | Served
----+------+---------+-------+----------+-------
 E1 | G    |      11 |     2 |       10 |     2
 E2 | 5    |       7 |     1 |        5 |     1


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

### Comparison table (menu option 6, seed 42, Morning peak, 5 requests)

```text
Strategy comparison (same request set, 2 elevators):

Strategy             | Avg Wait | Max Wait | Movement | Served
---------------------+----------+----------+----------+-------
Round-robin          |     3.00 |        7 |       29 |      5
Distance-only        |     2.60 |        5 |       27 |      5
LiftLogic heuristic  |     2.60 |        5 |       27 |      5

LiftLogic is a heuristic, not a guaranteed optimal strategy.
```

### What-if table (menu option 7)

```text
What-if: LiftLogic heuristic on the same 5 requests (1, 2, and 3 elevators):

Elevators | Avg Wait | Max Wait | Movement | Served
-----------+----------+----------+----------+-------
1         |    11.00 |       19 |       33 |      5
2         |     2.60 |        5 |       27 |      5
3         |     1.00 |        3 |       24 |      5

Stored requests were not modified. Current elevator count is now 2.
```

### Save and load (menu options 8 and 9)

```text
Report filename [reports/liftlogic_report.txt]:
Report saved to reports/liftlogic_report.txt.
It includes the comparison table and all 5 request row(s) for the selected strategy (LiftLogic heuristic).

Report filename [reports/liftlogic_report.txt]:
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

Report loaded from reports/liftlogic_report.txt.
```

## Current Status (PR 1–PR 9 + issues #20–#23)

The project foundation, request input, seeded generation, result reporting helpers, dispatch logic, fair comparison helpers, what-if mode, menu integration, report file handling, strict numeric prompt parsing, arrival-order hardening, the standalone project report, and verified build instructions are in place:

- Repository/project scaffold.
- Core domain structures: `Elevator`, `PassengerRequest`, `SimulationResult`.
- Floor constants and helpers (`floorToIndex`, `floorLabel`, `isValidFloor`, `floorsDistance`).
- Console menu skeleton; option 2 enters and stores manual passenger requests (PR 2).
- Request parsing with floor, arrival-time, and duplicate-floor validation (PR 2).
  Arrival times are capped at `MAX_ARRIVAL_TIME` (`1,000,000`) so wait and
  movement arithmetic stays inside `int`; out-of-range requests are skipped.
- Metrics helpers (PR 3): `computeResult`, `printResult`, and `printComparisonTable`.
  Served passengers are counted from `waitingTime >= 0`; the zero-served case is guarded.
- Manual metrics smoke test with waits `2, 4, 6` under `tests/MetricsTest.cpp` (PR 3).
- Dispatch helpers (PR 4): `estimatePickupTime`, `assignRoundRobin`, `assignDistanceOnly`,
  `assignLiftLogic`, and `assignRequests`, using pointer-based elevator traversal.
- Dispatch updates `assignedElevatorId`, queues, `freeAtTime`, and `lastPlannedFloor`;
  movement and served counters are left to the simulation PR 5 to avoid double counting.
- Manual dispatch smoke test under `tests/DispatchTest.cpp` (PR 4).
- Simulation helpers (PR 5): `sortRequestsByArrival` (insertion sort),
  `runSimulation` (clock/movement/wait formulas), `printElevatorStatus`, and
  `printShaftSnapshot`.
- Simulation runs on a copy of the stored requests; the original manual input
  is never destroyed.
- Menu option 5 runs the selected strategy on working copies and prints status
  plus 7-floor shaft snapshots at `t=0` and at the final clock; snapshot markers
  are reconstructed for the requested time, so `t=0` shows the real starting
  floors instead of the final positions (PR 7, issue #18).
- Manual simulation smoke test under `tests/SimulationTest.cpp` (PR 5).
- Comparison helpers (PR 6): `runStrategy` and `runAllStrategies` run all three
  strategies in a fixed order; `printComparisonTable` is reused from PR 3.
- Each strategy gets a fresh working copy of the requests and freshly reset
  elevators, so the stored input is unchanged and no state leaks between runs.
- Arrival-order dispatch hardening (issue #23): `RequestOrder.h` defines one
  shared `arrivalTime`/`id` ordering. All three strategies assign in that order,
  and `runSimulation` uses the same rule, so entry order cannot change metrics.
- Manual comparison smoke test under `tests/ComparisonTest.cpp` (PR 6): five
  requests are served by all three strategies and the table has three rows.
- Menu integration (PR 7): dynamic request array (`new[]`/`delete[]`), session
  reset, strategy selection, selected-strategy run, comparison wiring, safe
  invalid/EOF input handling, and clean exit.
- Strict numeric prompts (issue #20): `InputUtils.h` reads one line at a time
  and requires the whole token to be an integer. The main menu, strategy
  selection, and every count/seed/pattern/elevator prompt reject trailing
  characters such as `1x`, `1 2`, and `1.5` through the existing invalid-input
  path instead of silently accepting the leading number.
- Seeded generator (PR 8): `generateRequests` and `printTrafficPatternMenu` with
  Random, MorningPeak, and ClassChangeover patterns; the same seed, pattern,
  and count replay identical valid requests without exceeding `MAX_REQUESTS`.
- What-if mode (PR 8): `runWhatIf` and `printWhatIfTable` compare 1, 2, and 3
  elevators on private request copies with fresh elevators; stored requests
  stay unchanged. Menu option 3 generates traffic and option 7 prints the table.
- Manual generator and what-if smoke tests under `tests/RequestGeneratorTest.cpp`
  and `tests/WhatIfTest.cpp` (PR 8).
- Report file handling (PR 9): `saveReport` writes a text report with the
  comparison table and request rows using `ofstream`; `loadReport` prints a
  saved file with `ifstream` and reports missing or empty files clearly.
- Menu options 8 and 9 save/load `reports/liftlogic_report.txt` by default. The
  request rows use the currently selected strategy, while the comparison table
  still shows all three strategies on the same request set.
- `reports/.gitkeep` keeps the report folder in the repository; generated
  `reports/*.txt` files stay untracked through `.gitignore`.
- Manual report round-trip smoke test under `tests/ReportTest.cpp` (PR 9).
- Standalone project report under `docs/PROJECT_REPORT.md` (issue #21): all seven
  required sections plus team roles, build/run instructions, captured output,
  and limitations/future work.
- Compiler/build documentation (issue #22): README shows g++, clang++, and MSVC
  commands, states that captured output came from MSVC 19.44, and links the full
  nine-test checklist.
- Order-independence smoke test under `tests/OrderIndependenceTest.cpp`
  (issue #23): the same requests in two entry orders produce identical metrics.
- Input-parsing smoke test under `tests/InputParsingTest.cpp` (issue #20):
  whole-line integer parsing accepts plain values and rejects trailing junk.
- Manual edge-case checklist under `docs/TEST_CHECKLIST.md` and captured output
  under `docs/MOCKUPS.md`.
- README, ABOUT, and 9-PR delivery plan.

All nine planned PRs are implemented, with follow-up issues #20–#23
hardening in place. The repository is ready for final review and the course
demo/viva.

## 9-PR Plan (3 PRs per Member)

| PR | Owner | Branch (suggested) | Scope | Main deliverables | Acceptance check |
|---:|---|---|---|---|---|
| 1 | Asad Jehan Zeb | `asad/pr1-project-scaffold` | Scaffold & core model | README, ABOUT, .gitignore, core structs, floor helpers, menu skeleton | Builds; docs/team/problem are clear |
| 2 | Jamaima Khan | `jamaima/pr2-request-input-validation` | Request input & validation | Manual request entry, parsing, range/time checks, request storage | Invalid input rejected; valid requests stored |
| 3 | Abdullah Wajid | `abdullah/pr3-results-formatting` | Metrics & output format | `SimulationResult` population, formatted metric/table helpers | Mock metrics render correctly |
| 4 | Asad Jehan Zeb | `asad/pr4-dispatch-strategies` | Dispatch strategies | Round-robin, Distance-only, LiftLogic heuristic, pickup estimate, pointer selection | Same request assigns expected elevator |
| 5 | Jamaima Khan | `jamaima/pr5-simulation-engine` | Simulation engine & display | Arrival-order simulation, state updates, wait/movement tracking, shaft/status view | End-to-end run on sample requests |
| 6 | Abdullah Wajid | `abdullah/pr6-comparison-reporting` | Strategy comparison | Same-input strategy runs, avg/max wait, movement, served, comparison table | Fair comparison displayed |
| 7 | Asad Jehan Zeb | `asad/pr7-integration-menu-flow` | Integration & menu flow | Full menu wiring, strategy selection, cleanup/lifecycle, integration fixes | Menu paths work without crashes/leaks |
| 8 | Jamaima Khan | `jamaima/pr8-random-whatif` | Random generation & what-if | Fixed-seed generator, 3 traffic patterns, 1/2/3 elevator what-if mode | Seed reproducible; what-if works |
| 9 | Abdullah Wajid | `abdullah/pr9-file-tests-docs` | File handling, tests, polish | Save/load reports, edge-case tests, mockups/output, final doc alignment | Reports persist/load; docs match behavior |

## Issue Tracker

Each planned PR has a matching GitHub issue with full requirements and steps:

| Project PR | Issue | Status |
|---:|---|---|
| 1 | [#10](https://github.com/zanni098/LiftLogic/issues/10) | Done / closed |
| 2 | [#2](https://github.com/zanni098/LiftLogic/issues/2) | Done / closed by PR [#1](https://github.com/zanni098/LiftLogic/pull/1) |
| 3 | [#3](https://github.com/zanni098/LiftLogic/issues/3) | Done / closed by PR [#11](https://github.com/zanni098/LiftLogic/pull/11) |
| 4 | [#4](https://github.com/zanni098/LiftLogic/issues/4) | Done / closed by PR [#12](https://github.com/zanni098/LiftLogic/pull/12) |
| 5 | [#5](https://github.com/zanni098/LiftLogic/issues/5) | Done / closed by PR [#13](https://github.com/zanni098/LiftLogic/pull/13) |
| 6 | [#6](https://github.com/zanni098/LiftLogic/issues/6) | Done / closed by PR [#14](https://github.com/zanni098/LiftLogic/pull/14) |
| 7 | [#7](https://github.com/zanni098/LiftLogic/issues/7) | Done / closed by PR [#15](https://github.com/zanni098/LiftLogic/pull/15) |
| 8 | [#8](https://github.com/zanni098/LiftLogic/issues/8) | Done / closed by PR [#16](https://github.com/zanni098/LiftLogic/pull/16) |
| 9 | [#9](https://github.com/zanni098/LiftLogic/issues/9) | Done / closed by PR [#17](https://github.com/zanni098/LiftLogic/pull/17) |
| Follow-up | [#20](https://github.com/zanni098/LiftLogic/issues/20) | Done / closed by PR [#27](https://github.com/zanni098/LiftLogic/pull/27) |
| Follow-up | [#21](https://github.com/zanni098/LiftLogic/issues/21) | Done / closed by PR [#28](https://github.com/zanni098/LiftLogic/pull/28) |
| Follow-up | [#22](https://github.com/zanni098/LiftLogic/issues/22) | Done / closed by PR [#29](https://github.com/zanni098/LiftLogic/pull/29) |
| Follow-up | [#23](https://github.com/zanni098/LiftLogic/issues/23) | Done / closed by PR [#26](https://github.com/zanni098/LiftLogic/pull/26) |

> GitHub issues and pull requests share one number sequence. GitHub PR `1` implemented planned project PR `2`; issue `2` is therefore the matching tracker for that work. Planned PR `1` is tracked by issue `10` because GitHub number `1` was already occupied.

## Project Report

The standalone report is [docs/PROJECT_REPORT.md](docs/PROJECT_REPORT.md). It
consolidates the title, problem statement, features, C++ concept mapping,
captured output, real-world usefulness, team roles, build/run instructions, and
limitations/future work into one document for review.

## Course Brief

The original assignment brief is included in the repository: [docs/CP-Project-14112026-064751pm.docx](docs/CP-Project-14112026-064751pm.docx).

## Collaboration Rules

- Each member uses their own GitHub account and commits their own work.
- No single final upload; commits should be small and regular.
- Use clear commit messages, e.g. `Add Elevator and PassengerRequest structures`.
- Every PR should include: summary, how to test, sample output/screenshots (when relevant), and concepts covered.
- Keep the simulation simple and explainable; do not claim guaranteed optimal dispatch.

## Limitations

- Educational simulation only; it does not control real elevators.
- Simplified model: no door timing, acceleration, capacity, or real-time concurrency.
- LiftLogic is a heuristic, **not** a guaranteed optimal dispatch algorithm.

## License / Academic Use

Created for academic coursework at Bahria University. Reuse or submission outside the team/course context should follow university academic integrity policies.
