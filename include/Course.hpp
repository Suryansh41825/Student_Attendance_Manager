#ifndef COURSE_HPP
#define COURSE_HPP

#include "AttendancePolicy.hpp"
#include <memory>
#include <string>
#include <vector>

namespace sam {

/**
 * @brief Represents an academic course offering with its own polymorphic attendance policy.
 * Demonstrates Composition (std::unique_ptr<IAttendancePolicy>), Aggregation (student IDs),
 * Encapsulation, and the C++ Rule of Five.
 */
class Course {
private:
    std::string courseCode_;
    std::string title_;
    int credits_;
    std::string instructorId_;
    std::unique_ptr<IAttendancePolicy> policy_;
    std::vector<std::string> enrolledStudentIds_;

    static int validateCredits(int credits);

public:
    Course(const std::string& courseCode,
           const std::string& title,
           int credits,
           const std::string& instructorId,
           std::unique_ptr<IAttendancePolicy> policy);

    // Rule of Five supporting polymorphic deep copy of policy_
    Course(const Course& other);
    Course& operator=(const Course& other);
    Course(Course&& other) noexcept = default;
    Course& operator=(Course&& other) noexcept = default;
    ~Course() = default;

    const std::string& getCourseCode() const { return courseCode_; }
    const std::string& getTitle() const { return title_; }
    int getCredits() const { return credits_; }
    const std::string& getInstructorId() const { return instructorId_; }
    const IAttendancePolicy& getPolicy() const { return *policy_; }
    const std::vector<std::string>& getEnrolledStudentIds() const { return enrolledStudentIds_; }

    void setTitle(const std::string& title);
    void setCredits(int credits);
    void setInstructorId(const std::string& instructorId);
    void setPolicy(std::unique_ptr<IAttendancePolicy> policy);

    bool addStudent(const std::string& studentId);
    bool removeStudent(const std::string& studentId);
    bool hasStudent(const std::string& studentId) const;
};

} // namespace sam

#endif // COURSE_HPP
