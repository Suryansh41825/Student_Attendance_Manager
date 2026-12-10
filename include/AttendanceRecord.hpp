#ifndef ATTENDANCE_RECORD_HPP
#define ATTENDANCE_RECORD_HPP

#include "AttendanceStatus.hpp"
#include "Date.hpp"
#include <iostream>
#include <string>

namespace sam {

/**
 * @brief Encapsulated ledger record capturing one student's attendance for a course on a Date.
 * Demonstrates Composition (has-a Date & AttendanceStatus) and Operator Overloading.
 */
class AttendanceRecord {
private:
    std::string courseCode_;
    std::string studentId_;
    Date date_;
    AttendanceStatus status_;
    std::string remarks_;

public:
    AttendanceRecord(const std::string& courseCode,
                     const std::string& studentId,
                     const Date& date,
                     AttendanceStatus status,
                     const std::string& remarks = "");

    const std::string& getCourseCode() const { return courseCode_; }
    const std::string& getStudentId() const { return studentId_; }
    const Date& getDate() const { return date_; }
    AttendanceStatus getStatus() const { return status_; }
    const std::string& getRemarks() const { return remarks_; }

    void setStatus(AttendanceStatus status) { status_ = status; }
    void setRemarks(const std::string& remarks);

    bool matchesSession(const std::string& courseCode,
                        const std::string& studentId,
                        const Date& date) const;

    bool operator<(const AttendanceRecord& other) const;
    friend std::ostream& operator<<(std::ostream& os, const AttendanceRecord& record);
};

} // namespace sam

#endif // ATTENDANCE_RECORD_HPP
