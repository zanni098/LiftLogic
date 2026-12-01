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

## Features (Planned)

- **Building model:** 7 levels (`B=-1, G=0, 1..5`) and 2 elevators by default.
- **Request handling:** manual entry with validation (PR 2) and random generation with fixed seed (planned).
- **Traffic patterns:** random, morning peak, class changeover.
- **Dispatch strategies:** Round-robin, Distance-only, LiftLogic heuristic (helpers implemented in PR 4; menu wiring planned).
- **Metrics:** average wait, longest wait, total floors travelled, passengers served (compute/formatting helpers implemented in PR 3; simulation wiring planned).
- **Fair comparison:** same request set across all strategies (helpers implemented in PR 6; menu wiring planned).
- **What-if mode:** compare 1, 2, and 3 elevators.
- **Reports:** save/load simulation reports using file handling.
- **Console visualization:** simple shaft/status snapshot view (PR 5; wired into menu option 5).

## C++ Concepts Used

| Concept | Planned/Current Use |
|---|---|
| Structures | `Elevator`, `PassengerRequest`, `SimulationResult` model simulation entities and metrics. |
| Arrays | Store elevators, requests, queues, and per-strategy results. |
| Pointers | Pass/traverse elevators and requests; pointer-based best-elevator selection implemented in PR 4. |
| Functions | Validation, floor helpers, dispatch strategies, simulation, metrics, file I/O. |
| Loops | Menu loop, request processing, elevator evaluation, simulation/report iteration. |
| Conditionals | Input validation, strategy decisions, tie handling, direction/status checks. |
| File handling (bonus) | Save/load simulation reports with `ofstream`/`ifstream`. |

## Project Structure

```text
LiftLogic/
├── README.md
├── ABOUT.md
├── .gitignore
├── docs/
│   ├── PR_PLAN.md
│   └── CP-Project-14112026-064751pm.docx
├── include/
│   ├── Comparison.h
│   ├── Constants.h
│   ├── Dispatch.h
│   ├── Elevator.h
│   ├── FloorUtils.h
│   ├── Metrics.h
│   ├── PassengerRequest.h
│   ├── RequestInput.h
│   ├── Simulation.h
│   └── SimulationResult.h
├── src/
│   ├── Comparison.cpp
│   ├── Dispatch.cpp
│   ├── FloorUtils.cpp
│   ├── Metrics.cpp
│   ├── RequestInput.cpp
│   ├── Simulation.cpp
│   └── main.cpp
└── tests/
    ├── ComparisonTest.cpp
    ├── DispatchTest.cpp
    ├── MetricsTest.cpp
    └── SimulationTest.cpp
```

## Build and Run

### Prerequisites

- A C++17-compatible compiler (g++, clang++, or MSVC).

### Compile (g++)

From the `LiftLogic/` directory:

```bash
g++ -std=c++17 -Wall -Wextra -Iinclude src/*.cpp -o liftlogic
```

### Run

```bash
./liftlogic      # Linux/macOS
.\liftlogic.exe  # Windows
```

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

Expected: requests sort by arrival then id; three requests on two elevators
produce waits `0, 2, 6`, movement `13` (E1) and `5` (E2), and served counts `2`
and `1`; stored requests remain unchanged; zero requests reset state safely;
the shaft view prints all 7 floors, followed by `ALL SIMULATION TESTS PASSED`.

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
Round-robin          |     5.80 |       12 |       35 |      5
Distance-only        |    13.00 |       24 |       33 |      5
LiftLogic heuristic  |     2.60 |        6 |       25 |      5
```

The numbers are heuristic results for the test data, not a proof of optimality.

### Try the full menu path

Build the main program, choose `2` to enter requests, choose `4` to select a
strategy, choose `5` to run a simulation, and choose `6` to compare all three
strategies on the same request set. Use `1` to reset a session and `0` to exit.

## Current Status (PR 1 + PR 2 + PR 3 + PR 4 + PR 5 + PR 6 + PR 7)

The project foundation, request input, result reporting helpers, dispatch logic, fair comparison helpers, and menu integration are in place:

- Repository/project scaffold.
- Core domain structures: `Elevator`, `PassengerRequest`, `SimulationResult`.
- Floor constants and helpers (`floorToIndex`, `floorLabel`, `isValidFloor`, `floorsDistance`).
- Console menu skeleton; option 2 enters and stores manual passenger requests (PR 2).
- Request parsing with floor, arrival-time, and duplicate-floor validation (PR 2).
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
  plus 7-floor shaft snapshots at `t=0` and at the final clock (PR 7).
- Manual simulation smoke test under `tests/SimulationTest.cpp` (PR 5).
- Comparison helpers (PR 6): `runStrategy` and `runAllStrategies` run all three
  strategies in a fixed order; `printComparisonTable` is reused from PR 3.
- Each strategy gets a fresh working copy of the requests and freshly reset
  elevators, so the stored input is unchanged and no state leaks between runs.
- Manual comparison smoke test under `tests/ComparisonTest.cpp` (PR 6): five
  requests are served by all three strategies and the table has three rows.
- Menu integration (PR 7): dynamic request array (`new[]`/`delete[]`), session
  reset, strategy selection, selected-strategy run, comparison wiring, safe
  invalid/EOF input handling, and clean exit.
- README, ABOUT, and 9-PR delivery plan.

Random generation (option 3), what-if mode (option 7), and file handling
(options 8-9) remain planned in PRs 8-9.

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
| 7 | [#7](https://github.com/zanni098/LiftLogic/issues/7) | Implemented on `asad/pr7-integration-menu-flow` — awaiting review |
| 8 | [#8](https://github.com/zanni098/LiftLogic/issues/8) | Open — Jamaima |
| 9 | [#9](https://github.com/zanni098/LiftLogic/issues/9) | Open — Abdullah |

> GitHub issues and pull requests share one number sequence. GitHub PR `1` implemented planned project PR `2`; issue `2` is therefore the matching tracker for that work. Planned PR `1` is tracked by issue `10` because GitHub number `1` was already occupied.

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
