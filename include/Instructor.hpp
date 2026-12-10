#ifndef INSTRUCTOR_HPP
#define INSTRUCTOR_HPP

#include "Person.hpp"
#include <iostream>
#include <string>

namespace sam {

/**
 * @brief Derived class representing a faculty member / course instructor.
 * Demonstrates Hierarchical Inheritance alongside Student from Person.
 */
class Instructor : public Person {
private:
    std::string department_;
    std::string designation_;

public:
    Instructor(const std::string& id,
               const std::string& name,
               const std::string& email,
               const std::string& department,
               const std::string& designation);

    const std::string& getDepartment() const { return department_; }
    const std::string& getDesignation() const { return designation_; }

    void setDepartment(const std::string& department);
    void setDesignation(const std::string& designation);

    // Polymorphic overrides from Person
    std::string getRole() const override;
    void displayProfile(std::ostream& os) const override;
    std::string summaryLine() const override;
};

} // namespace sam

#endif // INSTRUCTOR_HPP
