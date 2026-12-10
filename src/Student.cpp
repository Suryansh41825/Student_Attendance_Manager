#include "Student.hpp"
#include "AttendanceStatus.hpp"
#include "Exceptions.hpp"
#include <algorithm>
#include <iomanip>
#include <sstream>

namespace sam {

int Student::validateSemester(int semester) {
    if (semester < 1 || semester > 12) {
        throw ValidationException("Semester must be between 1 and 12.");
    }
    return semester;
}

Student::Student(const std::string& id,
                 const std::string& rollNumber,
                 const std::string& name,
                 const std::string& email,
                 const std::string& department,
                 int semester)
    : Person(id, name, email),
      rollNumber_(toUpperCopy(validateNonEmpty(rollNumber, "Roll Number"))),
      department_(validateNonEmpty(department, "Department")),
      semester_(validateSemester(semester)) {}

void Student::setRollNumber(const std::string& rollNumber) {
    rollNumber_ = toUpperCopy(validateNonEmpty(rollNumber, "Roll Number"));
}

void Student::setDepartment(const std::string& department) {
    department_ = validateNonEmpty(department, "Department");
}

void Student::setSemester(int semester) {
    semester_ = validateSemester(semester);
}

bool Student::enrollCourse(const std::string& courseCode) {
    const std::string normalized = toUpperCopy(validateNonEmpty(courseCode, "Course Code"));
    if (isEnrolledIn(normalized)) {
        return false;
    }
    enrolledCourses_.push_back(normalized);
    std::sort(enrolledCourses_.begin(), enrolledCourses_.end());
    return true;
}

bool Student::unenrollCourse(const std::string& courseCode) {
    const std::string normalized = toUpperCopy(courseCode);
    auto it = std::find(enrolledCourses_.begin(), enrolledCourses_.end(), normalized);
    if (it == enrolledCourses_.end()) {
        return false;
    }
    enrolledCourses_.erase(it);
    return true;
}

bool Student::isEnrolledIn(const std::string& courseCode) const {
    const std::string normalized = toUpperCopy(courseCode);
    return std::find(enrolledCourses_.begin(), enrolledCourses_.end(), normalized) != enrolledCourses_.end();
}

std::string Student::getRole() const {
    return "Student";
}

void Student::displayProfile(std::ostream& os) const {
    os << "[Student] " << getId() << " | Roll: " << rollNumber_
       << " | " << getName()
       << " | Dept: " << department_ << " (Sem " << semester_ << ")"
       << " | Email: " << getEmail()
       << " | Courses: " << enrolledCourses_.size();
}

std::string Student::summaryLine() const {
    std::ostringstream oss;
    displayProfile(oss);
    return oss.str();
}

bool Student::operator<(const Student& other) const {
    if (rollNumber_ != other.rollNumber_) {
        return rollNumber_ < other.rollNumber_;
    }
    return getId() < other.getId();
}

std::ostream& operator<<(std::ostream& os, const Student& student) {
    student.displayProfile(os);
    return os;
}

} // namespace sam
