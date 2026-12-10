#include "Date.hpp"
#include "AttendanceStatus.hpp"
#include "Exceptions.hpp"
#include <cctype>
#include <ctime>
#include <iomanip>
#include <sstream>

namespace sam {

Date::Date() : year_(2026), month_(1), day_(1) {}

Date::Date(int year, int month, int day)
    : year_(year), month_(month), day_(day) {
    if (!isValidDate(year_, month_, day_)) {
        std::ostringstream oss;
        oss << "Invalid calendar date: "
            << std::setw(4) << std::setfill('0') << year << "-"
            << std::setw(2) << std::setfill('0') << month << "-"
            << std::setw(2) << std::setfill('0') << day;
        throw ValidationException(oss.str());
    }
}

bool Date::isLeapYear(int year) {
    return (year % 4 == 0 && year % 100 != 0) || (year % 400 == 0);
}

int Date::daysInMonth(int year, int month) {
    static const int kDays[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    if (month < 1 || month > 12) {
        return 0;
    }
    if (month == 2 && isLeapYear(year)) {
        return 29;
    }
    return kDays[month - 1];
}

bool Date::isValidDate(int year, int month, int day) {
    if (year < 1900 || year > 2100) {
        return false;
    }
    if (month < 1 || month > 12) {
        return false;
    }
    const int maxDay = daysInMonth(year, month);
    return day >= 1 && day <= maxDay;
}

Date Date::parse(const std::string& isoString) {
    const std::string s = trimCopy(isoString);
    if (s.size() != 10 || s[4] != '-' || s[7] != '-') {
        throw ValidationException("Date '" + isoString + "' must follow YYYY-MM-DD format.");
    }
    for (std::size_t i = 0; i < s.size(); ++i) {
        if (i == 4 || i == 7) {
            continue;
        }
        if (!std::isdigit(static_cast<unsigned char>(s[i]))) {
            throw ValidationException("Date '" + isoString + "' contains non-numeric digits.");
        }
    }
    const int year = std::stoi(s.substr(0, 4));
    const int month = std::stoi(s.substr(5, 2));
    const int day = std::stoi(s.substr(8, 2));
    return Date(year, month, day);
}

Date Date::today() {
    std::time_t now = std::time(nullptr);
    std::tm* local = std::localtime(&now);
    if (local == nullptr) {
        return Date(2026, 1, 1);
    }
    return Date(local->tm_year + 1900, local->tm_mon + 1, local->tm_mday);
}

std::string Date::toString() const {
    std::ostringstream oss;
    oss << std::setw(4) << std::setfill('0') << year_ << "-"
        << std::setw(2) << std::setfill('0') << month_ << "-"
        << std::setw(2) << std::setfill('0') << day_;
    return oss.str();
}

bool Date::operator==(const Date& other) const {
    return year_ == other.year_ && month_ == other.month_ && day_ == other.day_;
}

bool Date::operator!=(const Date& other) const {
    return !(*this == other);
}

bool Date::operator<(const Date& other) const {
    if (year_ != other.year_) return year_ < other.year_;
    if (month_ != other.month_) return month_ < other.month_;
    return day_ < other.day_;
}

bool Date::operator<=(const Date& other) const {
    return (*this < other) || (*this == other);
}

bool Date::operator>(const Date& other) const {
    return other < *this;
}

bool Date::operator>=(const Date& other) const {
    return !(*this < other);
}

std::ostream& operator<<(std::ostream& os, const Date& date) {
    os << date.toString();
    return os;
}

} // namespace sam
