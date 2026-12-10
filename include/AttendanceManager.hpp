#ifndef ATTENDANCE_MANAGER_HPP
#define ATTENDANCE_MANAGER_HPP

#include "AttendanceRecord.hpp"
#include "Course.hpp"
#include "FileStorage.hpp"
#include "Instructor.hpp"
#include "ReportExporter.hpp"
#include "Repository.hpp"
#include "Student.hpp"
#include <iostream>
#include <map>
#include <string>
#include <vector>

namespace sam {

struct StudentCourseTranscriptItem {
    std::string courseCode;
    std::string courseTitle;
    std::string policyName;
    AttendanceMetrics metrics;
};

struct DefaulterEntry {
    std::string courseCode;
    std::string courseTitle;
    std::string studentId;
    std::string rollNumber;
    std::string studentName;
    std::string department;
    AttendanceMetrics metrics;
};

/**
 * @brief Central Facade / Service orchestrating students, instructors, courses,
 * attendance ledgers, analytics, polymorphic reporting, and persistence.
 */
class AttendanceManager {
private:
    Repository<Student> students_;
    Repository<Instructor> instructors_;
    Repository<Course> courses_;
    std::vector<AttendanceRecord> records_;
    FileStorage storage_;

    void validateRollNumberUnique(const std::string& rollNumber,
                                  const std::string& ignoreStudentId = "") const;

public:
    explicit AttendanceManager(const std::string& dataDir = "data");

    // Student CRUD & Search
    void addStudent(const Student& student);
    void updateStudent(const Student& student);
    void removeStudent(const std::string& studentId);
    const Student& getStudent(const std::string& studentId) const;
    const Student* findStudentByRollNumber(const std::string& rollNumber) const;
    std::vector<Student> getAllStudents() const;
    std::vector<Student> searchStudents(const std::string& query) const;

    // Instructor CRUD
    void addInstructor(const Instructor& instructor);
    void updateInstructor(const Instructor& instructor);
    const Instructor& getInstructor(const std::string& instructorId) const;
    std::vector<Instructor> getAllInstructors() const;

    // Course CRUD & Enrollment
    void addCourse(const Course& course);
    void removeCourse(const std::string& courseCode);
    const Course& getCourse(const std::string& courseCode) const;
    std::vector<Course> getAllCourses() const;

    void enrollStudentInCourse(const std::string& studentId, const std::string& courseCode);
    void unenrollStudentFromCourse(const std::string& studentId, const std::string& courseCode);
    std::vector<Student> getEnrolledStudents(const std::string& courseCode) const;

    // Compile-Time Polymorphism (Function Overloading) for marking attendance
    void markAttendance(const std::string& courseCode,
                        const std::string& studentId,
                        const Date& date,
                        AttendanceStatus status,
                        const std::string& remarks = "");

    void markAttendance(const std::string& courseCode,
                        const Date& date,
                        const std::map<std::string, AttendanceStatus>& bulkStatuses,
                        const std::string& defaultRemarks = "");

    // Session & Ledger Queries
    std::vector<AttendanceRecord> getCourseSessionRecords(const std::string& courseCode,
                                                          const Date& date) const;
    std::vector<AttendanceRecord> getStudentCourseRecords(const std::string& studentId,
                                                          const std::string& courseCode) const;
    std::vector<Date> getDistinctCourseSessionDates(const std::string& courseCode) const;
    std::size_t getTotalRecordCount() const { return records_.size(); }

    // Compile-Time Polymorphism (Function Overloading) for attendance analytics
    AttendanceMetrics calculateAttendance(const std::string& studentId,
                                          const std::string& courseCode) const;

    AttendanceMetrics calculateAttendance(const std::string& studentId,
                                          const std::string& courseCode,
                                          const Date& fromDate,
                                          const Date& toDate) const;

    std::vector<StudentCourseTranscriptItem> getStudentTranscript(const std::string& studentId) const;

    CourseAttendanceReport buildCourseReport(const std::string& courseCode) const;
    CourseAttendanceReport buildCourseReport(const std::string& courseCode,
                                             const Date& fromDate,
                                             const Date& toDate) const;

    std::vector<DefaulterEntry> getDefaulters(const std::string& optionalCourseCode = "") const;

    // Run-Time Polymorphism demonstrations
    void exportCourseReport(const std::string& courseCode,
                            const IReportExporter& exporter,
                            const std::string& filePath) const;

    void displayInstitutionDirectory(std::ostream& os) const;

    // Persistence & Sample Seeding
    void saveToDisk() const;
    bool loadFromDisk();
    void clearAll();
    void seedDemoData();
};

} // namespace sam

#endif // ATTENDANCE_MANAGER_HPP
