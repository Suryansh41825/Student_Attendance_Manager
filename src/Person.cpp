#include "Person.hpp"
#include "AttendanceStatus.hpp"
#include "Exceptions.hpp"

namespace sam {

std::string Person::validateNonEmpty(const std::string& value, const std::string& fieldName) {
    const std::string cleaned = trimCopy(value);
    if (cleaned.empty()) {
        throw ValidationException(fieldName + " cannot be empty.");
    }
    return cleaned;
}

std::string Person::validateEmail(const std::string& email) {
    const std::string cleaned = trimCopy(email);
    const std::size_t atPos = cleaned.find('@');
    if (cleaned.empty() || atPos == std::string::npos || atPos == 0 || atPos + 1 >= cleaned.size()) {
        throw ValidationException("Invalid email address '" + email + "'.");
    }
    const std::size_t dotPos = cleaned.find('.', atPos + 1);
    if (dotPos == std::string::npos || dotPos == atPos + 1 || dotPos + 1 >= cleaned.size()) {
        throw ValidationException("Invalid email domain in '" + email + "'.");
    }
    return cleaned;
}

Person::Person(const std::string& id, const std::string& name, const std::string& email)
    : id_(toUpperCopy(validateNonEmpty(id, "Person ID"))),
      name_(validateNonEmpty(name, "Name")),
      email_(validateEmail(email)) {}

void Person::setName(const std::string& name) {
    name_ = validateNonEmpty(name, "Name");
}

void Person::setEmail(const std::string& email) {
    email_ = validateEmail(email);
}

} // namespace sam
