#ifndef CONSOLE_UI_HPP
#define CONSOLE_UI_HPP

#include "AttendanceManager.hpp"
#include <iostream>
#include <string>

namespace sam {

/**
 * @brief Interactive menu-driven CLI and non-interactive demonstration presenter.
 */
class ConsoleUI {
private:
    AttendanceManager& manager_;
    std::istream& in_;
    std::ostream& out_;

    std::string promptLine(const std::string& label, bool allowEmpty = false);
    int promptInt(const std::string& label, int minVal, int maxVal);
    Date promptDate(const std::string& label, bool allowTodayDefault = true);

    void handleStudentMenu();
    void handleCourseAndFacultyMenu();
    void handleAttendanceMenu();
    void handleAnalyticsAndReportsMenu();

    void uiAddStudent();
    void uiListStudents();
    void uiSearchStudents();
    void uiViewStudentTranscript();
    void uiRemoveStudent();

    void uiAddInstructor();
    void uiListInstructors();
    void uiAddCourse();
    void uiListCourses();
    void uiEnrollStudent();
    void uiUnenrollStudent();

    void uiTakeClassRollCall();
    void uiMarkSingleAttendance();
    void uiViewDateSessionRegister();

    void uiViewCourseReport(bool useDateRange);
    void uiViewDefaulterList();
    void uiExportCourseReport();
    void uiShowPolymorphicDirectory();

public:
    ConsoleUI(AttendanceManager& manager,
              std::istream& in = std::cin,
              std::ostream& out = std::cout);

    void runInteractiveLoop();
    void runDemoShowcase();

    static std::string renderProgressBar(double percentage, int width = 10);
    static void printCourseReportTable(std::ostream& out, const CourseAttendanceReport& report);
};

} // namespace sam

#endif // CONSOLE_UI_HPP
