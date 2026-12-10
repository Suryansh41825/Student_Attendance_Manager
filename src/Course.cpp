#include "Course.hpp"
#include "AttendanceStatus.hpp"
#include "Exceptions.hpp"
#include <algorithm>

namespace sam {

int Course::validateCredits(int credits) {
    if (credits < 1 || credits > 10) {
        throw ValidationException("Course credits must be between 1 and 10.");
    }
    return credits;
}

Course::Course(const std::string& courseCode,
               const std::string& title,
               int credits,
               const std::string& instructorId,
               std::unique_ptr<IAttendancePolicy> policy)
    : courseCode_(toUpperCopy(courseCode)),
      title_(trimCopy(title)),
      credits_(validateCredits(credits)),
      instructorId_(toUpperCopy(instructorId)),
      policy_(std::move(policy)) {
    if (courseCode_.empty()) {
        throw ValidationException("Course code cannot be empty.");
    }
    if (title_.empty()) {
        throw ValidationException("Course title cannot be empty.");
    }
    if (instructorId_.empty()) {
        throw ValidationException("Instructor ID cannot be empty.");
    }
    if (!policy_) {
        policy_ = std::make_unique<StandardUniversityPolicy>();
    }
}

Course::Course(const Course& other)
    : courseCode_(other.courseCode_),
      title_(other.title_),
      credits_(other.credits_),
      instructorId_(other.instructorId_),
      policy_(other.policy_ ? other.policy_->clone() : std::make_unique<StandardUniversityPolicy>()),
      enrolledStudentIds_(other.enrolledStudentIds_) {}

Course& Course::operator=(const Course& other) {
    if (this != &other) {
        courseCode_ = other.courseCode_;
        title_ = other.title_;
        credits_ = other.credits_;
        instructorId_ = other.instructorId_;
        policy_ = other.policy_ ? other.policy_->clone() : std::make_unique<StandardUniversityPolicy>();
        enrolledStudentIds_ = other.enrolledStudentIds_;
    }
    return *this;
}

void Course::setTitle(const std::string& title) {
    const std::string cleaned = trimCopy(title);
    if (cleaned.empty()) {
        throw ValidationException("Course title cannot be empty.");
    }
    title_ = cleaned;
}

void Course::setCredits(int credits) {
    credits_ = validateCredits(credits);
}

void Course::setInstructorId(const std::string& instructorId) {
    const std::string cleaned = toUpperCopy(instructorId);
    if (cleaned.empty()) {
        throw ValidationException("Instructor ID cannot be empty.");
    }
    instructorId_ = cleaned;
}

void Course::setPolicy(std::unique_ptr<IAttendancePolicy> policy) {
    if (!policy) {
        throw ValidationException("Course attendance policy cannot be null.");
    }
    policy_ = std::move(policy);
}

bool Course::addStudent(const std::string& studentId) {
    const std::string normalized = toUpperCopy(studentId);
    if (normalized.empty() || hasStudent(normalized)) {
        return false;
    }
    enrolledStudentIds_.push_back(normalized);
    std::sort(enrolledStudentIds_.begin(), enrolledStudentIds_.end());
    return true;
}

bool Course::removeStudent(const std::string& studentId) {
    const std::string normalized = toUpperCopy(studentId);
    auto it = std::find(enrolledStudentIds_.begin(), enrolledStudentIds_.end(), normalized);
    if (it == enrolledStudentIds_.end()) {
        return false;
    }
    enrolledStudentIds_.erase(it);
    return true;
}

bool Course::hasStudent(const std::string& studentId) const {
    const std::string normalized = toUpperCopy(studentId);
    return std::find(enrolledStudentIds_.begin(), enrolledStudentIds_.end(), normalized) !=
           enrolledStudentIds_.end();
}

} // namespace sam
