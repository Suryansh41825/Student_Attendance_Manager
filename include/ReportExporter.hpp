#ifndef REPORT_EXPORTER_HPP
#define REPORT_EXPORTER_HPP

#include "AttendancePolicy.hpp"
#include "Date.hpp"
#include <memory>
#include <string>
#include <vector>

namespace sam {

struct CourseReportRow {
    std::string studentId;
    std::string rollNumber;
    std::string studentName;
    std::string department;
    AttendanceMetrics metrics;
};

struct CourseAttendanceReport {
    std::string courseCode;
    std::string courseTitle;
    int credits;
    std::string instructorName;
    std::string policyName;
    double minimumPercentage;
    Date generatedDate;
    bool hasDateFilter;
    Date fromDate;
    Date toDate;
    int distinctSessionDates;
    double classAveragePercentage;
    int shortageStudentCount;
    std::vector<CourseReportRow> rows;
};

/**
 * @brief Abstract interface for exporting course attendance reports to external formats.
 * Demonstrates Abstraction & Open/Closed Principle via polymorphic exporters.
 */
class IReportExporter {
public:
    virtual ~IReportExporter() = default;

    virtual std::string getFormatName() const = 0;
    virtual std::string getFileExtension() const = 0;
    virtual void exportCourseReport(const CourseAttendanceReport& report,
                                    const std::string& filePath) const = 0;
};

class CsvReportExporter : public IReportExporter {
public:
    std::string getFormatName() const override { return "CSV Spreadsheet"; }
    std::string getFileExtension() const override { return ".csv"; }
    void exportCourseReport(const CourseAttendanceReport& report,
                            const std::string& filePath) const override;
};

class MarkdownReportExporter : public IReportExporter {
public:
    std::string getFormatName() const override { return "Markdown Document"; }
    std::string getFileExtension() const override { return ".md"; }
    void exportCourseReport(const CourseAttendanceReport& report,
                            const std::string& filePath) const override;
};

} // namespace sam

#endif // REPORT_EXPORTER_HPP
