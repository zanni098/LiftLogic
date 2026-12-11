// ==== VIVA NOTES ====
// File:   include/InputUtils.h
// What:   Whole-line integer parsing for menu prompts.
// C++:    inline functions, std::istringstream, enum class, EOF handling.
// Links:  Used by main.cpp for menu, strategy, what-if, and filename prompts.
// ==== END VIVA NOTES ====

#ifndef LIFTLOGIC_INPUT_UTILS_H
#define LIFTLOGIC_INPUT_UTILS_H

#include <istream>
#include <sstream>
#include <string>

namespace LiftLogic {

// Removes leading and trailing whitespace (spaces, tabs, CR, LF).
inline std::string trim(const std::string& text) {
    const std::string whitespace = " \t\r\n";
    const std::string::size_type first = text.find_first_not_of(whitespace);
    if (first == std::string::npos) {
        return "";
    }
    const std::string::size_type last = text.find_last_not_of(whitespace);
    return text.substr(first, last - first + 1);
}

// Parses a whole trimmed token as one integer. Trailing characters such as
// "1x", "1 2", or "1.5" make the token invalid instead of being discarded.
inline bool parseInteger(const std::string& text, int& value) {
    const std::string token = trim(text);
    if (token.empty()) {
        return false;
    }

    std::istringstream stream(token);
    int parsed = 0;
    if (!(stream >> parsed)) {
        return false;
    }

    std::string extra;
    if (stream >> extra) {
        return false;
    }

    value = parsed;
    return true;
}

enum class IntReadStatus {
    Ok,
    Invalid,
    Eof
};

// Reads one full line and parses it as a single integer. The whole line must be
// a valid integer; nothing is left behind for the next prompt.
inline IntReadStatus readIntegerLine(std::istream& input, int& value) {
    std::string line;
    if (!std::getline(input, line)) {
        if (input.eof()) {
            return IntReadStatus::Eof;
        }
        input.clear();
        return IntReadStatus::Invalid;
    }

    return parseInteger(line, value) ? IntReadStatus::Ok
                                     : IntReadStatus::Invalid;
}

} // namespace LiftLogic

#endif // LIFTLOGIC_INPUT_UTILS_H
