#ifndef FILE_STORAGE_HPP
#define FILE_STORAGE_HPP

#include "AttendanceRecord.hpp"
#include "Course.hpp"
#include "Instructor.hpp"
#include "Student.hpp"
#include <string>
#include <utility>
#include <vector>

namespace sam {

struct StoredDataBundle {
    std::vector<Student> students;
    std::vector<Instructor> instructors;
    std::vector<Course> courses;
    std::vector<std::pair<std::string, std::string>> enrollments; // (courseCode, studentId)
    std::vector<AttendanceRecord> records;
};

/**
 * @brief Handles persistent CSV serialization and deserialization of all domain entities.
 * Demonstrates Single Responsibility Principle and RAII file stream management.
 */
class FileStorage {
private:
    std::string dataDir_;

public:
    explicit FileStorage(const std::string& dataDir = "data");

    const std::string& getDataDirectory() const { return dataDir_; }

    static void ensureDirectoryExists(const std::string& dirPath);
    static std::string escapeCsvField(const std::string& field);
    static std::vector<std::string> parseCsvLine(const std::string& line);

    bool hasSavedData() const;
    void saveAll(const std::vector<Student>& students,
                 const std::vector<Instructor>& instructors,
                 const std::vector<Course>& courses,
                 const std::vector<AttendanceRecord>& records) const;

    StoredDataBundle loadAll() const;
};

} // namespace sam

#endif // FILE_STORAGE_HPP
