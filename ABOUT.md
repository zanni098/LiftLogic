# About LiftLogic

## Project Overview

**LiftLogic: Elevator Dispatch and Waiting-Time Optimization Simulator** is a first-semester Computer Programming project that models elevator dispatch in a 7-level university building with two elevators. The project compares simple and heuristic dispatch strategies under the same traffic conditions to understand how assignment decisions affect passenger waiting time and elevator movement.

## Course Context

- **University:** Bahria University
- **Course:** Computer Programming (1st Semester UG)
- **Department:** Software Engineering
- **Section:** A
- **Project type:** Console-based C++ simulation

## Team

| Name | Enrollment Number | GitHub Username |
|---|---|---|
| Asad Jehan Zeb (Leader) | 09-131262-021 | [@zanni098](https://github.com/zanni098) |
| Jamaima Khan | 09-131262-033 | [@jamaima-khan77](https://github.com/jamaima-khan77) |
| Abdullah Wajid | 09-131262-007 | [@abbasiiiabdullah717-sketch](https://github.com/abbasiiiabdullah717-sketch) |

## Why This Project

In our department building, elevator delays are most noticeable during class changeovers and morning arrivals. With only two elevators serving Basement, Ground, and Floors 1–5, a poor assignment rule can create avoidable queues: one elevator may receive many nearby requests while the other remains underused.

LiftLogic explores whether a smarter but explainable dispatch rule can reduce waiting time without changing the physical elevator system.

## Who It Helps

- **Students and staff:** by modeling ways to reduce waiting during peak periods.
- **Building decision-makers:** by providing a simple what-if comparison for 1, 2, or 3 elevators.
- **The project team:** by demonstrating how programming concepts can solve an analytical real-world problem.

## Building Model

- **Floors:** `B = -1`, `G = 0`, `1`, `2`, `3`, `4`, `5`
- **Default elevators:** 2
- **Request fields:** pickup floor, destination floor, arrival time
- **Elevator state:** last planned floor, free-at time, assigned queue, total movement, passengers served

The simulation uses a simplified model for clarity and feasibility:
- Dispatch and simulation both process requests in arrival order (`arrivalTime`, then `id`), independent of entry order.
- Travel is estimated by floor distance.
- Waiting time is `pickupTime - arrivalTime`.
- No real-time concurrency, door timing, acceleration, capacity, or physical elevator control.

## Dispatch Strategies

| Strategy | How it works | Expected behavior |
|---|---|---|
| Round-robin | Alternates requests between elevators. | Simple and fair, but ignores location and workload. |
| Distance-only | Assigns request to elevator closest to pickup floor. | Can reduce travel, but may overload a nearby busy elevator. |
| LiftLogic heuristic | Assigns request to elevator with earliest estimated pickup: `max(arrival, freeAt_e) + |lastFloor_e - pickupFloor|`. | Balances proximity and busyness; heuristic, not guaranteed optimal. |

## How Results Are Measured

All strategies are evaluated on the same request set for fairness. The program reports:

- **Average waiting time** — mean pickup delay across passengers.
- **Longest waiting time** — worst observed passenger wait.
- **Total floors travelled** — movement/load per elevator and overall.
- **Passengers served** — count of completed requests.

Random scenarios use a fixed seed so runs are reproducible during testing and demos. The report records whether the request set was entered manually or generated, including the seed, traffic pattern, and generated count.

## Reports and Files

- Menu option `8` saves a readable text report to `reports/liftlogic_report.txt` by default.
- The report includes elevator count, request count, seed/session information, the three-strategy comparison table, and one row per request with pickup, destination, arrival, assigned elevator, and wait.
- The request rows use the strategy currently selected in menu option `4`; the comparison table still shows all three strategies on the same request set.
- Menu option `9` loads a saved report and prints it line by line.
- Missing or unreadable files return an error instead of crashing; empty files print a clear notice.
- `reports/.gitkeep` keeps the folder in the repository, while generated report files remain untracked.

## Testing and Documentation

- Manual smoke tests cover metrics, dispatch, simulation, comparison, seeded generation, what-if, report save/load, arrival-order independence, and strict numeric prompt parsing.
- `docs/TEST_CHECKLIST.md` records invalid-input, empty-input, maximum-traffic, reproducibility, what-if, and round-trip checks.
- `docs/MOCKUPS.md` contains real captured output from the built program, including the saved report format.
- README build/run instructions and sample output match the final implementation.

## Real-World Relevance

LiftLogic demonstrates a practical resource-allocation problem: assign limited service capacity to incoming demand. The same idea appears in delivery dispatch, call-center routing, and job scheduling. The project keeps the logic small enough for first-semester C++ while still producing measurable, explainable results.

## What This Project Does Not Do

- It does **not** control real elevators or hardware.
- It does **not** claim the LiftLogic heuristic is mathematically optimal.
- It does **not** simulate full physical elevator behavior (capacity, doors, acceleration, safety systems).
- It is **not** a CRUD/management database app; it is an analytical simulation.

## Academic Integrity / Collaboration

This repository is intended for coursework submission by the listed team. Each member should contribute through their own GitHub account with clear commit history, as required by the course GitHub policy.
