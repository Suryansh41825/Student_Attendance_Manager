#include "AttendanceRecord.hpp"
#include "Exceptions.hpp"

namespace sam {

AttendanceRecord::AttendanceRecord(const std::string& courseCode,
                                   const std::string& studentId,
                                   const Date& date,
                                   AttendanceStatus status,
                                   const std::string& remarks)
    : courseCode_(toUpperCopy(courseCode)),
      studentId_(toUpperCopy(studentId)),
      date_(date),
      status_(status),
      remarks_(trimCopy(remarks)) {
    if (courseCode_.empty()) {
        throw ValidationException("Attendance record course code cannot be empty.");
    }
    if (studentId_.empty()) {
        throw ValidationException("Attendance record student ID cannot be empty.");
    }
}

void AttendanceRecord::setRemarks(const std::string& remarks) {
    remarks_ = trimCopy(remarks);
}

bool AttendanceRecord::matchesSession(const std::string& courseCode,
                                      const std::string& studentId,
                                      const Date& date) const {
    return courseCode_ == toUpperCopy(courseCode) &&
           studentId_ == toUpperCopy(studentId) &&
           date_ == date;
}

bool AttendanceRecord::operator<(const AttendanceRecord& other) const {
    if (date_ != other.date_) return date_ < other.date_;
    if (courseCode_ != other.courseCode_) return courseCode_ < other.courseCode_;
    return studentId_ < other.studentId_;
}

std::ostream& operator<<(std::ostream& os, const AttendanceRecord& record) {
    os << record.date_ << " | " << record.courseCode_
       << " | " << record.studentId_
       << " | " << statusToString(record.status_);
    if (!record.remarks_.empty()) {
        os << " (" << record.remarks_ << ")";
    }
    return os;
}

} // namespace sam
