#include "ReportExporter.hpp"
#include "Exceptions.hpp"
#include "FileStorage.hpp"
#include <fstream>
#include <iomanip>

namespace sam {

namespace {

std::string extractParentDir(const std::string& filePath) {
    const std::size_t slashPos = filePath.find_last_of("/\\");
    if (slashPos == std::string::npos) {
        return "";
    }
    return filePath.substr(0, slashPos);
}

} // namespace

void CsvReportExporter::exportCourseReport(const CourseAttendanceReport& report,
                                           const std::string& filePath) const {
    const std::string parent = extractParentDir(filePath);
    if (!parent.empty()) {
        FileStorage::ensureDirectoryExists(parent);
    }

    std::ofstream out(filePath.c_str());
    if (!out.is_open()) {
        throw StorageException("Unable to open CSV export file '" + filePath + "' for writing.");
    }

    out << "Course Code,Course Title,Student ID,Roll Number,Student Name,Department,"
        << "Present,Late,Absent,Excused,Effective Sessions,Attendance %,Required %,Status,"
        << "Classes Needed,Safe Miss Buffer\n";

    out << std::fixed << std::setprecision(1);
    for (const auto& row : report.rows) {
        out << FileStorage::escapeCsvField(report.courseCode) << ","
            << FileStorage::escapeCsvField(report.courseTitle) << ","
            << FileStorage::escapeCsvField(row.studentId) << ","
            << FileStorage::escapeCsvField(row.rollNumber) << ","
            << FileStorage::escapeCsvField(row.studentName) << ","
            << FileStorage::escapeCsvField(row.department) << ","
            << row.metrics.presentCount << ","
            << row.metrics.lateCount << ","
            << row.metrics.absentCount << ","
            << row.metrics.excusedCount << ","
            << row.metrics.effectiveSessions << ","
            << row.metrics.percentage << ","
            << row.metrics.requiredPercentage << ","
            << eligibilityToString(row.metrics.eligibility) << ","
            << row.metrics.classesToAttendForEligibility << ","
            << row.metrics.classesCanMissSafely << "\n";
    }
}

void MarkdownReportExporter::exportCourseReport(const CourseAttendanceReport& report,
                                                const std::string& filePath) const {
    const std::string parent = extractParentDir(filePath);
    if (!parent.empty()) {
        FileStorage::ensureDirectoryExists(parent);
    }

    std::ofstream out(filePath.c_str());
    if (!out.is_open()) {
        throw StorageException("Unable to open Markdown export file '" + filePath + "' for writing.");
    }

    out << std::fixed << std::setprecision(1);
    out << "# Attendance Report: " << report.courseCode << " - " << report.courseTitle << "\n\n";
    out << "- **Instructor:** " << report.instructorName << "\n";
    out << "- **Credits:** " << report.credits << "\n";
    out << "- **Attendance Policy:** " << report.policyName << "\n";
    out << "- **Generated On:** " << report.generatedDate << "\n";
    if (report.hasDateFilter) {
        out << "- **Date Range:** " << report.fromDate << " to " << report.toDate << "\n";
    }
    out << "- **Sessions Conducted:** " << report.distinctSessionDates << "\n";
    out << "- **Class Average Attendance:** " << report.classAveragePercentage << "%\n";
    out << "- **Students Below Threshold:** " << report.shortageStudentCount
        << " / " << report.rows.size() << "\n\n";

    out << "| Roll No | Student Name | Dept | P | L | A | E | Attendance % | Status | Guidance |\n";
    out << "| :--- | :--- | :--- | :---: | :---: | :---: | :---: | :---: | :---: | :--- |\n";

    for (const auto& row : report.rows) {
        out << "| " << row.rollNumber
            << " | " << row.studentName
            << " | " << row.department
            << " | " << row.metrics.presentCount
            << " | " << row.metrics.lateCount
            << " | " << row.metrics.absentCount
            << " | " << row.metrics.excusedCount
            << " | " << row.metrics.percentage << "%"
            << " | **" << eligibilityToString(row.metrics.eligibility) << "** | ";

        if (row.metrics.eligibility == EligibilityStatus::Shortage) {
            out << "Attend next " << row.metrics.classesToAttendForEligibility << " class(es)";
        } else if (row.metrics.eligibility == EligibilityStatus::NoSessions) {
            out << "No sessions yet";
        } else {
            out << "Can miss " << row.metrics.classesCanMissSafely << " class(es)";
        }
        out << " |\n";
    }
}

} // namespace sam
