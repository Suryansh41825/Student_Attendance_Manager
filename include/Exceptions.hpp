#ifndef EXCEPTIONS_HPP
#define EXCEPTIONS_HPP

#include <stdexcept>
#include <string>

namespace sam {

/**
 * @brief Base exception class for the Student Attendance Manager domain.
 * Demonstrates hierarchical inheritance extending std::runtime_error.
 */
class AttendanceException : public std::runtime_error {
public:
    explicit AttendanceException(const std::string& message)
        : std::runtime_error(message) {}
};

/**
 * @brief Thrown when domain validation rules fail (e.g., invalid date, empty ID, invalid semester).
 */
class ValidationException : public AttendanceException {
public:
    explicit ValidationException(const std::string& message)
        : AttendanceException("Validation Error: " + message) {}
};

/**
 * @brief Thrown when a requested Student, Instructor, or Course cannot be found.
 */
class EntityNotFoundException : public AttendanceException {
public:
    explicit EntityNotFoundException(const std::string& message)
        : AttendanceException("Not Found: " + message) {}
};

/**
 * @brief Thrown when attempting to register a duplicate ID, roll number, or course code.
 */
class DuplicateEntityException : public AttendanceException {
public:
    explicit DuplicateEntityException(const std::string& message)
        : AttendanceException("Duplicate Entry: " + message) {}
};

/**
 * @brief Thrown when file persistence or report export encounters an I/O failure.
 */
class StorageException : public AttendanceException {
public:
    explicit StorageException(const std::string& message)
        : AttendanceException("Storage Error: " + message) {}
};

} // namespace sam

#endif // EXCEPTIONS_HPP
