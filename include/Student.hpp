#ifndef STUDENT_HPP
#define STUDENT_HPP

#include "Person.hpp"
#include <iostream>
#include <string>
#include <vector>

namespace sam {

/**
 * @brief Derived class representing an enrolled university student.
 * Demonstrates Inheritance from Person, Encapsulation, and Operator Overloading.
 */
class Student : public Person {
private:
    std::string rollNumber_;
    std::string department_;
    int semester_;
    std::vector<std::string> enrolledCourses_;

    static int validateSemester(int semester);

public:
    Student(const std::string& id,
            const std::string& rollNumber,
            const std::string& name,
            const std::string& email,
            const std::string& department,
            int semester);

    const std::string& getRollNumber() const { return rollNumber_; }
    const std::string& getDepartment() const { return department_; }
    int getSemester() const { return semester_; }
    const std::vector<std::string>& getEnrolledCourses() const { return enrolledCourses_; }

    void setRollNumber(const std::string& rollNumber);
    void setDepartment(const std::string& department);
    void setSemester(int semester);

    bool enrollCourse(const std::string& courseCode);
    bool unenrollCourse(const std::string& courseCode);
    bool isEnrolledIn(const std::string& courseCode) const;

    // Polymorphic overrides from Person
    std::string getRole() const override;
    void displayProfile(std::ostream& os) const override;
    std::string summaryLine() const override;

    // Operator overloading for deterministic sorting & formatted output
    bool operator<(const Student& other) const;
    friend std::ostream& operator<<(std::ostream& os, const Student& student);
};

} // namespace sam

#endif // STUDENT_HPP
