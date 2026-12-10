#ifndef DATE_HPP
#define DATE_HPP

#include <iostream>
#include <string>

namespace sam {

/**
 * @brief Encapsulated calendar Date value class (ISO-8601 YYYY-MM-DD).
 * Demonstrates encapsulation, invariant validation, and operator overloading.
 */
class Date {
private:
    int year_;
    int month_;
    int day_;

public:
    Date();
    Date(int year, int month, int day);

    static bool isLeapYear(int year);
    static int daysInMonth(int year, int month);
    static bool isValidDate(int year, int month, int day);

    static Date parse(const std::string& isoString);
    static Date today();

    int getYear() const { return year_; }
    int getMonth() const { return month_; }
    int getDay() const { return day_; }

    std::string toString() const;

    // Compile-time polymorphism via Operator Overloading
    bool operator==(const Date& other) const;
    bool operator!=(const Date& other) const;
    bool operator<(const Date& other) const;
    bool operator<=(const Date& other) const;
    bool operator>(const Date& other) const;
    bool operator>=(const Date& other) const;

    friend std::ostream& operator<<(std::ostream& os, const Date& date);
};

} // namespace sam

#endif // DATE_HPP
