// Manual smoke test for integer prompt parsing.
// Build separately because it has its own main():
//   g++ -std=c++17 -Wall -Wextra -Iinclude tests/InputParsingTest.cpp -o input_parsing_test
#include <iostream>
#include <sstream>
#include <string>

#include "InputUtils.h"

namespace {

using namespace LiftLogic;

bool check(bool condition, const std::string& label) {
    std::cout << (condition ? "[PASS] " : "[FAIL] ") << label << "\n";
    return condition;
}

bool parsesTo(const std::string& text, int expected) {
    int value = 0;
    return parseInteger(text, value) && value == expected;
}

bool rejects(const std::string& text) {
    int value = 0;
    return !parseInteger(text, value);
}

} // namespace

int main() {
    bool ok = true;

    ok = check(parsesTo("1", 1)
               && parsesTo(" 42 ", 42)
               && parsesTo("-3", -3)
               && parsesTo("+7", 7),
               "plain integers are accepted") && ok;

    ok = check(rejects("1x")
               && rejects("1 2")
               && rejects("1.5")
               && rejects("12abc")
               && rejects("abc")
               && rejects("")
               && rejects("   "),
               "trailing or non-numeric characters are rejected") && ok;

    ok = check(rejects("99999999999999999999"),
               "out-of-range integers are rejected") && ok;

    std::istringstream stream("1x\n2\n3 4\n-9\n");
    int value = 0;
    ok = check(readIntegerLine(stream, value) == IntReadStatus::Invalid,
               "1x is rejected when read from a prompt line") && ok;
    ok = check(readIntegerLine(stream, value) == IntReadStatus::Ok && value == 2,
               "the next line still reads normally") && ok;
    ok = check(readIntegerLine(stream, value) == IntReadStatus::Invalid,
               "1 2 is rejected when read from a prompt line") && ok;
    ok = check(readIntegerLine(stream, value) == IntReadStatus::Ok && value == -9,
               "negative integers still work after a bad line") && ok;

    std::istringstream partial("42");
    ok = check(readIntegerLine(partial, value) == IntReadStatus::Ok && value == 42,
               "the last line without a newline is accepted") && ok;
    ok = check(readIntegerLine(partial, value) == IntReadStatus::Eof,
               "EOF after the last line is reported cleanly") && ok;

    std::istringstream empty("");
    ok = check(readIntegerLine(empty, value) == IntReadStatus::Eof,
               "immediate EOF is reported cleanly") && ok;

    std::cout << (ok ? "PASS: numeric prompts reject trailing characters.\n"
                     : "FAIL: numeric prompt parsing check failed.\n");
    return ok ? 0 : 1;
}
