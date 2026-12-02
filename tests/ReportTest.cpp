// Manual smoke test for PR 9 report file handling.
// Build separately because it has its own main():
//   g++ -std=c++17 -Wall -Wextra -Iinclude src/Report.cpp src/FloorUtils.cpp tests/ReportTest.cpp -o report_test
#include <cstdio>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>

#include "PassengerRequest.h"
#include "Report.h"
#include "SimulationResult.h"

namespace {

using namespace LiftLogic;

bool check(bool condition, const std::string& label) {
    std::cout << (condition ? "[PASS] " : "[FAIL] ") << label << "\n";
    return condition;
}

PassengerRequest makeRequest(int id, int pickup, int destination, int arrival,
                             int assigned, int wait) {
    PassengerRequest request;
    request.id = id;
    request.pickupFloor = pickup;
    request.destinationFloor = destination;
    request.arrivalTime = arrival;
    request.assignedElevatorId = assigned;
    request.pickupTime = (wait >= 0) ? arrival + wait : -1;
    request.waitingTime = wait;
    return request;
}

std::string readFile(const std::string& filename) {
    std::ifstream in(filename);
    std::ostringstream contents;
    contents << in.rdbuf();
    return contents.str();
}

std::string captureLoad(const std::string& filename, bool& loaded) {
    std::ostringstream captured;
    std::streambuf* previous = std::cout.rdbuf(captured.rdbuf());
    loaded = loadReport(filename);
    std::cout.rdbuf(previous);
    return captured.str();
}

} // namespace

int main() {
    bool ok = true;
    const std::string reportPath = "reports/report_test.txt";
    const std::string emptyPath = "reports/report_empty_test.txt";
    const std::string missingPath = "reports/report_missing_test.txt";

    PassengerRequest requests[3] = {
        makeRequest(1, 0, 4, 0, 1, 3),
        makeRequest(2, -1, 5, 1, 2, 0),
        makeRequest(3, 1, 0, 2, -1, -1)};

    SimulationResult results[3];
    results[0].strategyName = "Round-robin";
    results[0].averageWait = 8.40;
    results[0].maxWait = 17;
    results[0].totalMovement = 74;
    results[0].passengersServed = 2;
    results[1].strategyName = "Distance-only";
    results[1].averageWait = 7.20;
    results[1].maxWait = 14;
    results[1].totalMovement = 66;
    results[1].passengersServed = 2;
    results[2].strategyName = "LiftLogic heuristic";
    results[2].averageWait = 5.60;
    results[2].maxWait = 10;
    results[2].totalMovement = 61;
    results[2].passengersServed = 2;

    std::remove(reportPath.c_str());
    const bool saved = saveReport(reportPath, results, 3, requests, 3, 2,
                                  "seed=42, Morning peak, 3 request(s)");
    ok = check(saved, "saveReport writes a report file") && ok;

    const std::string contents = readFile(reportPath);
    ok = check(!contents.empty(), "saved report is not empty") && ok;
    ok = check(contents.find("LIFTLOGIC REPORT") != std::string::npos
                   && contents.find("Elevators: 2") != std::string::npos
                   && contents.find("Requests: 3") != std::string::npos
                   && contents.find("Seed info: seed=42, Morning peak, 3 request(s)")
                          != std::string::npos,
               "saved report contains its header and session details") && ok;
    ok = check(contents.find("Round-robin") != std::string::npos
                   && contents.find("Distance-only") != std::string::npos
                   && contents.find("LiftLogic heuristic") != std::string::npos,
               "saved report contains all three strategy rows") && ok;
    ok = check(contents.find("REQUESTS") != std::string::npos
                   && contents.find(" | G ") != std::string::npos
                   && contents.find(" | B ") != std::string::npos,
               "saved report uses readable floor labels") && ok;
    ok = check(contents.find("| -") != std::string::npos,
               "unassigned and unserved values use a dash") && ok;

    bool loaded = false;
    const std::string loadedOutput = captureLoad(reportPath, loaded);
    ok = check(loaded, "loadReport opens a saved report") && ok;
    ok = check(loadedOutput == contents,
               "loaded report prints the saved file line by line") && ok;

    std::remove(emptyPath.c_str());
    {
        std::ofstream empty(emptyPath);
    }
    const std::string emptyOutput = captureLoad(emptyPath, loaded);
    ok = check(loaded, "loadReport handles an empty file as readable") && ok;
    ok = check(emptyOutput.find("(report file is empty") != std::string::npos,
               "empty report prints a clear notice") && ok;

    std::remove(missingPath.c_str());
    const std::string missingOutput = captureLoad(missingPath, loaded);
    ok = check(!loaded, "loadReport returns false for a missing file") && ok;
    ok = check(missingOutput.find("Could not open report file") != std::string::npos,
               "missing report prints a clear error") && ok;

    std::remove(reportPath.c_str());
    std::remove(emptyPath.c_str());
    std::remove(missingPath.c_str());

    std::cout << (ok ? "PASS: report save/load handles valid, empty, and missing files.\n"
                     : "FAIL: report file handling check failed.\n");
    return ok ? 0 : 1;
}
