# LiftLogic Test Checklist (PR 9 + issues #20 and #23)

Use this checklist before the demo/viva. Build first with a C++17 compiler. The
g++ command is shown here; the MSVC command is in the README.

```bash
g++ -std=c++17 -Wall -Wextra -Iinclude src/*.cpp -o liftlogic
```

Status below reflects a run on **2026-12-03** with MSVC 19.44 on Windows. The
g++ commands below are the documented cross-platform equivalent; they were not
used to produce that capture. For the MSVC build command, see the README.
Re-run the checks after any code change.

## Manual edge-case tests

| # | Area | Steps | Expected result | Status |
|---:|---|---|---|---|
| 1 | Invalid floor `9` | Menu `2`, add 1 request, enter pickup `9` | `Invalid floor. Use B=-1, G=0, or 1-5.` and a reprompt | ✅ Pass |
| 2 | Invalid floor `-2` | At the same prompt enter `-2` | Same invalid-floor message and a reprompt | ✅ Pass |
| 3 | Text floor `B-word` | At the same prompt enter `B-word` | Invalid floor is rejected; the program does not crash or store it | ✅ Pass |
| 4 | Same pickup/destination | Enter pickup `0`, destination `0`, arrival `0` | `Rejected: pickup and destination floors must be different.` and the request is re-entered | ✅ Pass |
| 5 | Negative arrival | Add a valid floor pair, enter arrival `-3` | `Please enter a value from 0 to 1000000.` and a reprompt | ✅ Pass |
| 6 | Zero requests | Start with no requests and choose `5`, `6`, `7`, then `8` | Each option prints a "No requests stored" message and returns to the menu | ✅ Pass |
| 7 | 100 requests | Menu `3`, Random, count `100`, seed `7`, then `6` | All 100 requests are generated, compared, and served; no crash | ✅ Pass |
| 8 | Same seed twice | Generate the same pattern/count/seed in two sessions | Identical request rows and identical comparison numbers | ✅ Pass (automated) |
| 9 | Save then load | Generate requests, choose `8`, accept the default path, then choose `9` and accept the default | Saved file exists; loaded output matches the saved file line by line | ✅ Pass |
| 10 | Missing report | Choose `9` and enter `reports/no_such_report.txt` | `Could not open report file: ...` and a clear "Report not loaded" message | ✅ Pass |
| 11 | Empty report | Create an empty `reports/empty.txt`, then load it with `9` | File is opened, `(report file is empty: ...)` is printed, and the menu continues | ✅ Pass (automated) |
| 12 | What-if 1/2/3 elevators | Generate 5 requests, choose `7`, set count `2` | Exactly three rows labelled `1`, `2`, and `3`; all serve the same requests | ✅ Pass |
| 13 | Invalid save path | Choose `8` and enter a path inside a missing folder | `Could not save the report ...` with a writable-path hint; no crash | ✅ Pass |
| 14 | Snapshot time accuracy | Enter `G -> 4` @0, `1 -> 5` @2, `B -> G` @5, then choose `5` | `t=0` shows every elevator at Ground; the final snapshot shows the real end floors; the two views differ | ✅ Pass |
| 15 | Maximum accepted arrival | Add `G -> 5` with arrival `1000000`, then choose `6` | All strategies serve it with finite waits and movement; no overflow or negative values | ✅ Pass |
| 16 | Arrival above limit | At the arrival prompt enter `2147483647` | `Please enter a value from 0 to 1000000.` and a reprompt | ✅ Pass |
| 17 | Out-of-order entry | Enter the same six requests in two different orders and choose `6` in each session | Identical three-row comparison tables and metrics; stored request rows are unchanged | ✅ Pass (automated) |
| 18 | Same-arrival tie | Include two requests with the same arrival time but different ids | Dispatch processes the lower id first; order-independent metrics | ✅ Pass (automated) |
| 19 | Trailing junk in prompts | Enter `1x`, `1 2`, and `1.5` at the main menu, strategy choice, and generated-count/seed prompts | Each is rejected with the existing `Invalid input` path; the leading digit alone is never accepted | ✅ Pass |

## Automated smoke tests

Each test has its own `main`, so compile them separately from `src/*.cpp`.

```bash
# PR 3 metrics
g++ -std=c++17 -Wall -Wextra -Iinclude src/Metrics.cpp tests/MetricsTest.cpp -o metrics_test
./metrics_test

# PR 4 dispatch
g++ -std=c++17 -Wall -Wextra -Iinclude src/Dispatch.cpp src/FloorUtils.cpp tests/DispatchTest.cpp -o dispatch_test
./dispatch_test

# PR 5 simulation
g++ -std=c++17 -Wall -Wextra -Iinclude src/Dispatch.cpp src/FloorUtils.cpp src/Simulation.cpp tests/SimulationTest.cpp -o simulation_test
./simulation_test

# PR 6 comparison
g++ -std=c++17 -Wall -Wextra -Iinclude src/Comparison.cpp src/Dispatch.cpp src/FloorUtils.cpp src/Metrics.cpp src/Simulation.cpp tests/ComparisonTest.cpp -o comparison_test
./comparison_test

# PR 8 seeded generator
g++ -std=c++17 -Wall -Wextra -Iinclude src/RequestGenerator.cpp src/FloorUtils.cpp src/RequestInput.cpp tests/RequestGeneratorTest.cpp -o request_generator_test
./request_generator_test

# PR 8 what-if
g++ -std=c++17 -Wall -Wextra -Iinclude src/Comparison.cpp src/Dispatch.cpp src/FloorUtils.cpp src/Metrics.cpp src/Simulation.cpp src/WhatIf.cpp tests/WhatIfTest.cpp -o whatif_test
./whatif_test

# PR 9 report save/load
g++ -std=c++17 -Wall -Wextra -Iinclude src/Report.cpp src/FloorUtils.cpp tests/ReportTest.cpp -o report_test
./report_test

# Issue #23 arrival-order dispatch
g++ -std=c++17 -Wall -Wextra -Iinclude src/Comparison.cpp src/Dispatch.cpp src/FloorUtils.cpp src/Metrics.cpp src/Simulation.cpp tests/OrderIndependenceTest.cpp -o order_independence_test
./order_independence_test

# Issue #20 strict numeric prompt parsing
g++ -std=c++17 -Wall -Wextra -Iinclude tests/InputParsingTest.cpp -o input_parsing_test
./input_parsing_test
```

Expected report-test output ends with:

```text
PASS: report save/load handles valid, empty, and missing files.
```

Expected order-independence output ends with:

```text
PASS: arrival-order dispatch is independent of entry order.
```

Expected input-parsing output ends with:

```text
PASS: numeric prompts reject trailing characters.
```

## Build-quality checks

- [x] Builds with `-Wall -Wextra` and no warnings.
- [x] No debug prints or throwaway binaries are committed.
- [x] `reports/.gitkeep` is present; generated `reports/*.txt` files are ignored.
- [x] README and ABOUT describe the final menu and report behavior.
- [x] Captured output in `docs/MOCKUPS.md` matches the implemented program.
