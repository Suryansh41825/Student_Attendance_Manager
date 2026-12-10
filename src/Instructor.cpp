#include "Instructor.hpp"
#include "Exceptions.hpp"
#include <sstream>

namespace sam {

Instructor::Instructor(const std::string& id,
                       const std::string& name,
                       const std::string& email,
                       const std::string& department,
                       const std::string& designation)
    : Person(id, name, email),
      department_(validateNonEmpty(department, "Department")),
      designation_(validateNonEmpty(designation, "Designation")) {}

void Instructor::setDepartment(const std::string& department) {
    department_ = validateNonEmpty(department, "Department");
}

void Instructor::setDesignation(const std::string& designation) {
    designation_ = validateNonEmpty(designation, "Designation");
}

std::string Instructor::getRole() const {
    return "Instructor";
}

void Instructor::displayProfile(std::ostream& os) const {
    os << "[Instructor] " << getId() << " | " << getName()
       << " (" << designation_ << ", " << department_ << ")"
       << " | Email: " << getEmail();
}

std::string Instructor::summaryLine() const {
    std::ostringstream oss;
    displayProfile(oss);
    return oss.str();
}

} // namespace sam
