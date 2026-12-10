#ifndef ATTENDANCE_STATUS_HPP
#define ATTENDANCE_STATUS_HPP

#include "Exceptions.hpp"
#include <algorithm>
#include <cctype>
#include <string>

namespace sam {

/**
 * @brief Represents a student's attendance mark for a single class session.
 */
enum class AttendanceStatus {
    Present,
    Absent,
    Late,
    Excused
};

/**
 * @brief Represents academic exam eligibility evaluated by an attendance policy.
 */
enum class EligibilityStatus {
    Eligible,
    Warning,
    Shortage,
    NoSessions
};

inline std::string trimCopy(const std::string& input) {
    std::size_t first = 0;
    while (first < input.size() && std::isspace(static_cast<unsigned char>(input[first]))) {
        ++first;
    }
    std::size_t last = input.size();
    while (last > first && std::isspace(static_cast<unsigned char>(input[last - 1]))) {
        --last;
    }
    return input.substr(first, last - first);
}

inline std::string toUpperCopy(const std::string& input) {
    std::string result = trimCopy(input);
    std::transform(result.begin(), result.end(), result.begin(), [](unsigned char c) {
        return static_cast<char>(std::toupper(c));
    });
    return result;
}

inline std::string toLowerCopy(const std::string& input) {
    std::string result = trimCopy(input);
    std::transform(result.begin(), result.end(), result.begin(), [](unsigned char c) {
        return static_cast<char>(std::tolower(c));
    });
    return result;
}

inline std::string statusToString(AttendanceStatus status) {
    switch (status) {
        case AttendanceStatus::Present: return "Present";
        case AttendanceStatus::Absent:  return "Absent";
        case AttendanceStatus::Late:    return "Late";
        case AttendanceStatus::Excused: return "Excused";
    }
    return "Unknown";
}

inline char statusToCode(AttendanceStatus status) {
    switch (status) {
        case AttendanceStatus::Present: return 'P';
        case AttendanceStatus::Absent:  return 'A';
        case AttendanceStatus::Late:    return 'L';
        case AttendanceStatus::Excused: return 'E';
    }
    return '?';
}

inline AttendanceStatus parseAttendanceStatus(const std::string& rawToken) {
    const std::string token = toUpperCopy(rawToken);
    if (token == "P" || token == "PRESENT" || token == "1") {
        return AttendanceStatus::Present;
    }
    if (token == "A" || token == "ABSENT" || token == "0") {
        return AttendanceStatus::Absent;
    }
    if (token == "L" || token == "LATE") {
        return AttendanceStatus::Late;
    }
    if (token == "E" || token == "EXCUSED") {
        return AttendanceStatus::Excused;
    }
    throw ValidationException("Invalid attendance status '" + rawToken +
                              "'. Expected P (Present), A (Absent), L (Late), or E (Excused).");
}

inline std::string eligibilityToString(EligibilityStatus status) {
    switch (status) {
        case EligibilityStatus::Eligible:   return "ELIGIBLE";
        case EligibilityStatus::Warning:    return "WARNING";
        case EligibilityStatus::Shortage:   return "SHORTAGE";
        case EligibilityStatus::NoSessions: return "NO DATA";
    }
    return "UNKNOWN";
}

} // namespace sam

#endif // ATTENDANCE_STATUS_HPP
