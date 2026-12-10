#include "ConsoleUI.hpp"
#include "AttendancePolicy.hpp"
#include "AttendanceStatus.hpp"
#include "Exceptions.hpp"
#include "ReportExporter.hpp"
#include <cmath>
#include <iomanip>
#include <sstream>

namespace sam {

namespace {

std::string truncateText(const std::string& text, std::size_t maxLen) {
    if (text.size() <= maxLen) {
        return text;
    }
    if (maxLen <= 3) {
        return text.substr(0, maxLen);
    }
    return text.substr(0, maxLen - 3) + "...";
}

void printDivider(std::ostream& out, char ch = '-', int width = 98) {
    out << std::string(static_cast<std::size_t>(width), ch) << "\n";
}

} // namespace

ConsoleUI::ConsoleUI(AttendanceManager& manager, std::istream& in, std::ostream& out)
    : manager_(manager), in_(in), out_(out) {}

std::string ConsoleUI::renderProgressBar(double percentage, int width) {
    if (percentage < 0.0) percentage = 0.0;
    if (percentage > 100.0) percentage = 100.0;
    const int filled = static_cast<int>(std::round((percentage / 100.0) * width));
    std::string bar = "[";
    for (int i = 0; i < width; ++i) {
        bar.push_back(i < filled ? '#' : '-');
    }
    bar.push_back(']');
    return bar;
}

void ConsoleUI::printCourseReportTable(std::ostream& out, const CourseAttendanceReport& report) {
    out << "\n";
    printDivider(out, '=', 104);
    out << " COURSE REPORT: " << report.courseCode << " - " << report.courseTitle
        << " (" << report.credits << " Credits)\n";
    out << " Instructor   : " << report.instructorName
        << " | Policy: " << report.policyName << "\n";
    if (report.hasDateFilter) {
        out << " Date Filter  : " << report.fromDate << " to " << report.toDate << " | ";
    } else {
        out << " Scope        : All Recorded Sessions | ";
    }
    out << std::fixed << std::setprecision(1)
        << "Sessions Held: " << report.distinctSessionDates
        << " | Class Avg: " << report.classAveragePercentage << "%"
        << " | Shortage: " << report.shortageStudentCount << "/" << report.rows.size() << "\n";
    printDivider(out, '=', 104);

    if (report.rows.empty()) {
        out << " (No students currently enrolled in this course.)\n";
        printDivider(out, '-', 104);
        return;
    }

    out << std::left
        << std::setw(8)  << "ID"
        << std::setw(10) << "Roll No"
        << std::setw(20) << "Student Name"
        << std::setw(4)  << "P"
        << std::setw(4)  << "L"
        << std::setw(4)  << "A"
        << std::setw(4)  << "E"
        << std::setw(21) << "Attendance %"
        << std::setw(11) << "Status"
        << "Smart Guidance\n";
    printDivider(out, '-', 104);

    for (const auto& row : report.rows) {
        std::ostringstream pctCell;
        pctCell << renderProgressBar(row.metrics.percentage, 8) << " "
                << std::fixed << std::setprecision(1) << std::setw(5) << std::right
                << row.metrics.percentage << "%";

        std::ostringstream guidance;
        if (row.metrics.eligibility == EligibilityStatus::Shortage) {
            guidance << "Attend next " << row.metrics.classesToAttendForEligibility << " class(es)";
        } else if (row.metrics.eligibility == EligibilityStatus::NoSessions) {
            guidance << "No sessions recorded";
        } else {
            guidance << "Can miss " << row.metrics.classesCanMissSafely << " class(es)";
        }

        out << std::left
            << std::setw(8)  << row.studentId
            << std::setw(10) << row.rollNumber
            << std::setw(20) << truncateText(row.studentName, 18)
            << std::setw(4)  << row.metrics.presentCount
            << std::setw(4)  << row.metrics.lateCount
            << std::setw(4)  << row.metrics.absentCount
            << std::setw(4)  << row.metrics.excusedCount
            << std::setw(21) << pctCell.str()
            << std::setw(11) << eligibilityToString(row.metrics.eligibility)
            << guidance.str() << "\n";
    }
    printDivider(out, '-', 104);
}

std::string ConsoleUI::promptLine(const std::string& label, bool allowEmpty) {
    while (true) {
        out_ << label;
        out_.flush();
        std::string line;
        if (!std::getline(in_, line)) {
            throw AttendanceException("Input stream closed.");
        }
        const std::string cleaned = trimCopy(line);
        if (!cleaned.empty() || allowEmpty) {
            return cleaned;
        }
        out_ << "  [!] Input cannot be empty. Please try again.\n";
    }
}

int ConsoleUI::promptInt(const std::string& label, int minVal, int maxVal) {
    while (true) {
        const std::string raw = promptLine(label, false);
        try {
            std::size_t pos = 0;
            const int value = std::stoi(raw, &pos);
            if (pos == raw.size() && value >= minVal && value <= maxVal) {
                return value;
            }
        } catch (...) {
        }
        out_ << "  [!] Please enter a whole number between " << minVal << " and " << maxVal << ".\n";
    }
}

Date ConsoleUI::promptDate(const std::string& label, bool allowTodayDefault) {
    while (true) {
        const std::string raw = promptLine(label, allowTodayDefault);
        if (raw.empty() && allowTodayDefault) {
            return Date::today();
        }
        try {
            return Date::parse(raw);
        } catch (const AttendanceException& ex) {
            out_ << "  [!] " << ex.what() << "\n";
        }
    }
}

void ConsoleUI::runInteractiveLoop() {
    while (true) {
        out_ << "\n";
        printDivider(out_, '=', 72);
        out_ << "   STUDENT ATTENDANCE MANAGER (C++ OOP Architecture)\n";
        out_ << "   Students: " << manager_.getAllStudents().size()
             << " | Faculty: " << manager_.getAllInstructors().size()
             << " | Courses: " << manager_.getAllCourses().size()
             << " | Records: " << manager_.getTotalRecordCount() << "\n";
        printDivider(out_, '=', 72);
        out_ << "  1. Student Management          (Add, List, Search, Transcript, Remove)\n";
        out_ << "  2. Faculty & Course Management (Instructors, Courses, Enrollments)\n";
        out_ << "  3. Attendance Operations       (Class Roll-Call, Single Mark, Session View)\n";
        out_ << "  4. Analytics & Reports         (Course Register, Defaulters, CSV/MD Export)\n";
        out_ << "  5. Reset & Load Demo Dataset   (Populate realistic CS department data)\n";
        out_ << "  6. Save Data to Disk           (Persist CSV tables in data/)\n";
        out_ << "  0. Save & Exit\n";
        printDivider(out_, '-', 72);

        int choice = 0;
        try {
            choice = promptInt("Select option [0-6]: ", 0, 6);
        } catch (const AttendanceException&) {
            break;
        }

        try {
            switch (choice) {
                case 1: handleStudentMenu(); break;
                case 2: handleCourseAndFacultyMenu(); break;
                case 3: handleAttendanceMenu(); break;
                case 4: handleAnalyticsAndReportsMenu(); break;
                case 5:
                    manager_.seedDemoData();
                    manager_.saveToDisk();
                    out_ << "  [OK] Sample dataset loaded and saved to disk.\n";
                    break;
                case 6:
                    manager_.saveToDisk();
                    out_ << "  [OK] All data saved successfully.\n";
                    break;
                case 0:
                    manager_.saveToDisk();
                    out_ << "  [OK] Data saved. Goodbye!\n";
                    return;
            }
        } catch (const AttendanceException& ex) {
            if (std::string(ex.what()) == "Input stream closed.") {
                return;
            }
            out_ << "  [Error] " << ex.what() << "\n";
        }
    }
}

void ConsoleUI::handleStudentMenu() {
    while (true) {
        out_ << "\n--- Student Management ---\n"
             << "  1. Register New Student\n"
             << "  2. List All Students\n"
             << "  3. Search Students (by ID / Roll / Name / Dept)\n"
             << "  4. View Student Attendance Transcript\n"
             << "  5. Remove Student\n"
             << "  0. Back to Main Menu\n";
        const int choice = promptInt("Choice [0-5]: ", 0, 5);
        if (choice == 0) return;

        try {
            switch (choice) {
                case 1: uiAddStudent(); break;
                case 2: uiListStudents(); break;
                case 3: uiSearchStudents(); break;
                case 4: uiViewStudentTranscript(); break;
                case 5: uiRemoveStudent(); break;
            }
        } catch (const AttendanceException& ex) {
            if (std::string(ex.what()) == "Input stream closed.") throw;
            out_ << "  [Error] " << ex.what() << "\n";
        }
    }
}

void ConsoleUI::handleCourseAndFacultyMenu() {
    while (true) {
        out_ << "\n--- Faculty & Course Management ---\n"
             << "  1. Add Instructor\n"
             << "  2. List All Instructors\n"
             << "  3. Create Course (with Attendance Policy)\n"
             << "  4. List All Courses\n"
             << "  5. Enroll Student in Course\n"
             << "  6. Unenroll Student from Course\n"
             << "  0. Back to Main Menu\n";
        const int choice = promptInt("Choice [0-6]: ", 0, 6);
        if (choice == 0) return;

        try {
            switch (choice) {
                case 1: uiAddInstructor(); break;
                case 2: uiListInstructors(); break;
                case 3: uiAddCourse(); break;
                case 4: uiListCourses(); break;
                case 5: uiEnrollStudent(); break;
                case 6: uiUnenrollStudent(); break;
            }
        } catch (const AttendanceException& ex) {
            if (std::string(ex.what()) == "Input stream closed.") throw;
            out_ << "  [Error] " << ex.what() << "\n";
        }
    }
}

void ConsoleUI::handleAttendanceMenu() {
    while (true) {
        out_ << "\n--- Attendance Operations ---\n"
             << "  1. Take Full Class Roll-Call Session\n"
             << "  2. Mark / Update Single Student Attendance\n"
             << "  3. View Class Session Register by Date\n"
             << "  0. Back to Main Menu\n";
        const int choice = promptInt("Choice [0-3]: ", 0, 3);
        if (choice == 0) return;

        try {
            switch (choice) {
                case 1: uiTakeClassRollCall(); break;
                case 2: uiMarkSingleAttendance(); break;
                case 3: uiViewDateSessionRegister(); break;
            }
        } catch (const AttendanceException& ex) {
            if (std::string(ex.what()) == "Input stream closed.") throw;
            out_ << "  [Error] " << ex.what() << "\n";
        }
    }
}

void ConsoleUI::handleAnalyticsAndReportsMenu() {
    while (true) {
        out_ << "\n--- Analytics, Defaulters & Exports ---\n"
             << "  1. Course Attendance Register & Analytics (All Dates)\n"
             << "  2. Course Attendance Register (Filtered by Date Range)\n"
             << "  3. Defaulter / Shortage List (Below Policy Threshold)\n"
             << "  4. Export Course Report (CSV or Markdown)\n"
             << "  5. View Institution Directory (Polymorphic Person* Dispatch)\n"
             << "  0. Back to Main Menu\n";
        const int choice = promptInt("Choice [0-5]: ", 0, 5);
        if (choice == 0) return;

        try {
            switch (choice) {
                case 1: uiViewCourseReport(false); break;
                case 2: uiViewCourseReport(true); break;
                case 3: uiViewDefaulterList(); break;
                case 4: uiExportCourseReport(); break;
                case 5: uiShowPolymorphicDirectory(); break;
            }
        } catch (const AttendanceException& ex) {
            if (std::string(ex.what()) == "Input stream closed.") throw;
            out_ << "  [Error] " << ex.what() << "\n";
        }
    }
}

void ConsoleUI::uiAddStudent() {
    const std::string id = promptLine("  Student ID (e.g. STU07): ");
    const std::string roll = promptLine("  Roll Number (e.g. 24CS007): ");
    const std::string name = promptLine("  Full Name: ");
    const std::string email = promptLine("  Email Address: ");
    const std::string dept = promptLine("  Department (e.g. CSE): ");
    const int sem = promptInt("  Semester [1-12]: ", 1, 12);

    manager_.addStudent(Student(id, roll, name, email, dept, sem));
    manager_.saveToDisk();
    out_ << "  [OK] Registered student " << toUpperCopy(id) << " (" << name << ").\n";
}

void ConsoleUI::uiListStudents() {
    const auto students = manager_.getAllStudents();
    out_ << "\n";
    printDivider(out_, '-', 96);
    out_ << std::left
         << std::setw(9)  << "ID"
         << std::setw(11) << "Roll No"
         << std::setw(22) << "Full Name"
         << std::setw(8)  << "Dept"
         << std::setw(6)  << "Sem"
         << std::setw(26) << "Email"
         << "Enrolled Courses\n";
    printDivider(out_, '-', 96);

    if (students.empty()) {
        out_ << "  (No students registered.)\n";
    }
    for (const auto& s : students) {
        std::string coursesStr;
        for (std::size_t i = 0; i < s.getEnrolledCourses().size(); ++i) {
            if (i > 0) coursesStr += ", ";
            coursesStr += s.getEnrolledCourses()[i];
        }
        if (coursesStr.empty()) coursesStr = "-";

        out_ << std::left
             << std::setw(9)  << s.getId()
             << std::setw(11) << s.getRollNumber()
             << std::setw(22) << truncateText(s.getName(), 20)
             << std::setw(8)  << truncateText(s.getDepartment(), 6)
             << std::setw(6)  << s.getSemester()
             << std::setw(26) << truncateText(s.getEmail(), 24)
             << coursesStr << "\n";
    }
    printDivider(out_, '-', 96);
}

void ConsoleUI::uiSearchStudents() {
    const std::string query = promptLine("  Search keyword (ID, Roll, Name, Dept): ");
    const auto results = manager_.searchStudents(query);
    out_ << "  Found " << results.size() << " matching student(s):\n";
    for (const auto& s : results) {
        out_ << "    " << s << "\n";
    }
}

void ConsoleUI::uiViewStudentTranscript() {
    const std::string key = promptLine("  Enter Student ID or Roll Number: ");
    std::string studentId = toUpperCopy(key);
    if (const Student* byRoll = manager_.findStudentByRollNumber(key)) {
        studentId = byRoll->getId();
    }

    const Student& student = manager_.getStudent(studentId);
    const auto items = manager_.getStudentTranscript(student.getId());

    out_ << "\n";
    printDivider(out_, '=', 98);
    out_ << " STUDENT ATTENDANCE TRANSCRIPT\n";
    out_ << " ";
    student.displayProfile(out_);
    out_ << "\n";
    printDivider(out_, '=', 98);

    if (items.empty()) {
        out_ << " (Not enrolled in any courses yet.)\n";
        return;
    }

    out_ << std::left
         << std::setw(9)  << "Course"
         << std::setw(30) << "Title"
         << std::setw(5)  << "P"
         << std::setw(5)  << "L"
         << std::setw(5)  << "A"
         << std::setw(5)  << "E"
         << std::setw(10) << "Attnd %"
         << std::setw(11) << "Status"
         << "Action Plan\n";
    printDivider(out_, '-', 98);

    for (const auto& item : items) {
        std::ostringstream pct;
        pct << std::fixed << std::setprecision(1) << item.metrics.percentage << "%";

        std::ostringstream plan;
        if (item.metrics.eligibility == EligibilityStatus::Shortage) {
            plan << "Attend next " << item.metrics.classesToAttendForEligibility
                 << " class(es) for " << std::fixed << std::setprecision(0)
                 << item.metrics.requiredPercentage << "%";
        } else if (item.metrics.eligibility == EligibilityStatus::NoSessions) {
            plan << "No sessions held";
        } else {
            plan << "Safe buffer: " << item.metrics.classesCanMissSafely << " class(es)";
        }

        out_ << std::left
             << std::setw(9)  << item.courseCode
             << std::setw(30) << truncateText(item.courseTitle, 28)
             << std::setw(5)  << item.metrics.presentCount
             << std::setw(5)  << item.metrics.lateCount
             << std::setw(5)  << item.metrics.absentCount
             << std::setw(5)  << item.metrics.excusedCount
             << std::setw(10) << pct.str()
             << std::setw(11) << eligibilityToString(item.metrics.eligibility)
             << plan.str() << "\n";
    }
    printDivider(out_, '-', 98);
}

void ConsoleUI::uiRemoveStudent() {
    const std::string sid = promptLine("  Student ID to remove: ");
    const Student& s = manager_.getStudent(sid);
    const std::string confirm = promptLine(
        "  Confirm deleting " + s.getName() + " (" + s.getId() + ") and all records? [y/N]: ", true);
    if (toUpperCopy(confirm) == "Y" || toUpperCopy(confirm) == "YES") {
        manager_.removeStudent(sid);
        manager_.saveToDisk();
        out_ << "  [OK] Student removed.\n";
    } else {
        out_ << "  Cancelled.\n";
    }
}

void ConsoleUI::uiAddInstructor() {
    const std::string id = promptLine("  Instructor ID (e.g. INST03): ");
    const std::string name = promptLine("  Full Name: ");
    const std::string email = promptLine("  Email Address: ");
    const std::string dept = promptLine("  Department: ");
    const std::string desig = promptLine("  Designation (e.g. Assistant Professor): ");

    manager_.addInstructor(Instructor(id, name, email, dept, desig));
    manager_.saveToDisk();
    out_ << "  [OK] Registered instructor " << toUpperCopy(id) << ".\n";
}

void ConsoleUI::uiListInstructors() {
    const auto list = manager_.getAllInstructors();
    out_ << "\n";
    printDivider(out_, '-', 88);
    for (const auto& inst : list) {
        out_ << "  ";
        inst.displayProfile(out_);
        out_ << "\n";
    }
    if (list.empty()) {
        out_ << "  (No instructors registered.)\n";
    }
    printDivider(out_, '-', 88);
}

void ConsoleUI::uiAddCourse() {
    const std::string code = promptLine("  Course Code (e.g. CS301): ");
    const std::string title = promptLine("  Course Title: ");
    const int credits = promptInt("  Credits [1-10]: ", 1, 10);
    const std::string instId = promptLine("  Assigned Instructor ID (e.g. INST01): ");
    out_ << "  Select Attendance Policy:\n"
         << "    1. Standard University Theory Policy (75% minimum, Late = 0.5 credit)\n"
         << "    2. Strict Laboratory Policy          (85% minimum, Late = 0.25 credit)\n";
    const int policyChoice = promptInt("  Policy [1-2]: ", 1, 2);

    auto policy = (policyChoice == 2) ? PolicyFactory::create("STRICT_LAB_85")
                                      : PolicyFactory::create("STANDARD_75");

    manager_.addCourse(Course(code, title, credits, instId, std::move(policy)));
    manager_.saveToDisk();
    out_ << "  [OK] Created course " << toUpperCopy(code) << ".\n";
}

void ConsoleUI::uiListCourses() {
    const auto courses = manager_.getAllCourses();
    out_ << "\n";
    printDivider(out_, '-', 98);
    out_ << std::left
         << std::setw(9)  << "Code"
         << std::setw(34) << "Course Title"
         << std::setw(5)  << "Cr"
         << std::setw(10) << "Faculty"
         << std::setw(28) << "Attendance Policy"
         << std::setw(6)  << "Stds"
         << "Sessions\n";
    printDivider(out_, '-', 98);

    for (const auto& c : courses) {
        out_ << std::left
             << std::setw(9)  << c.getCourseCode()
             << std::setw(34) << truncateText(c.getTitle(), 32)
             << std::setw(5)  << c.getCredits()
             << std::setw(10) << c.getInstructorId()
             << std::setw(28) << c.getPolicy().getPolicyName()
             << std::setw(6)  << c.getEnrolledStudentIds().size()
             << manager_.getDistinctCourseSessionDates(c.getCourseCode()).size() << "\n";
    }
    if (courses.empty()) {
        out_ << "  (No courses created yet.)\n";
    }
    printDivider(out_, '-', 98);
}

void ConsoleUI::uiEnrollStudent() {
    const std::string sid = promptLine("  Student ID: ");
    const std::string code = promptLine("  Course Code: ");
    manager_.enrollStudentInCourse(sid, code);
    manager_.saveToDisk();
    out_ << "  [OK] Enrolled " << toUpperCopy(sid) << " in " << toUpperCopy(code) << ".\n";
}

void ConsoleUI::uiUnenrollStudent() {
    const std::string sid = promptLine("  Student ID: ");
    const std::string code = promptLine("  Course Code: ");
    manager_.unenrollStudentFromCourse(sid, code);
    manager_.saveToDisk();
    out_ << "  [OK] Unenrolled " << toUpperCopy(sid) << " from " << toUpperCopy(code) << ".\n";
}

void ConsoleUI::uiTakeClassRollCall() {
    const std::string code = promptLine("  Course Code: ");
    const Course& course = manager_.getCourse(code);
    const auto enrolled = manager_.getEnrolledStudents(course.getCourseCode());

    if (enrolled.empty()) {
        out_ << "  [!] No students are enrolled in " << course.getCourseCode() << ".\n";
        return;
    }

    const Date sessionDate =
        promptDate("  Session Date YYYY-MM-DD [Press Enter for Today " + Date::today().toString() + "]: ", true);
    const std::string topic = promptLine("  Session Topic / Remarks (optional): ", true);

    out_ << "\n  Taking Roll-Call for " << course.getCourseCode() << " on " << sessionDate
         << " (Enter P=Present [default], A=Absent, L=Late, E=Excused):\n";

    std::map<std::string, AttendanceStatus> statuses;
    for (const auto& student : enrolled) {
        while (true) {
            const std::string prompt = "    [" + student.getRollNumber() + "] " +
                                       student.getName() + " [P/A/L/E]: ";
            const std::string token = promptLine(prompt, true);
            try {
                const AttendanceStatus st =
                    token.empty() ? AttendanceStatus::Present : parseAttendanceStatus(token);
                statuses[student.getId()] = st;
                break;
            } catch (const ValidationException& ex) {
                out_ << "      [!] " << ex.what() << "\n";
            }
        }
    }

    manager_.markAttendance(course.getCourseCode(), sessionDate, statuses, topic);
    manager_.saveToDisk();
    out_ << "  [OK] Recorded attendance for " << statuses.size() << " students on " << sessionDate << ".\n";
}

void ConsoleUI::uiMarkSingleAttendance() {
    const std::string code = promptLine("  Course Code: ");
    const std::string sid = promptLine("  Student ID: ");
    const Date date =
        promptDate("  Date YYYY-MM-DD [Press Enter for Today " + Date::today().toString() + "]: ", true);
    const std::string statusToken = promptLine("  Status (P=Present, A=Absent, L=Late, E=Excused): ");
    const AttendanceStatus status = parseAttendanceStatus(statusToken);
    const std::string remarks = promptLine("  Remarks (optional): ", true);

    manager_.markAttendance(code, sid, date, status, remarks);
    manager_.saveToDisk();
    out_ << "  [OK] Attendance saved: " << toUpperCopy(sid) << " -> " << statusToString(status)
         << " in " << toUpperCopy(code) << " on " << date << ".\n";
}

void ConsoleUI::uiViewDateSessionRegister() {
    const std::string code = promptLine("  Course Code: ");
    const auto dates = manager_.getDistinctCourseSessionDates(code);
    if (!dates.empty()) {
        out_ << "  Recorded session dates: ";
        for (std::size_t i = 0; i < dates.size(); ++i) {
            if (i > 0) out_ << ", ";
            out_ << dates[i];
        }
        out_ << "\n";
    }
    const Date date = promptDate("  Date YYYY-MM-DD: ", false);
    const auto records = manager_.getCourseSessionRecords(code, date);

    out_ << "\n";
    printDivider(out_, '-', 84);
    out_ << " SESSION REGISTER: " << toUpperCopy(code) << " on " << date << "\n";
    printDivider(out_, '-', 84);
    if (records.empty()) {
        out_ << " (No attendance records found for this date.)\n";
    } else {
        out_ << std::left
             << std::setw(10) << "ID"
             << std::setw(12) << "Roll No"
             << std::setw(24) << "Student Name"
             << std::setw(12) << "Status"
             << "Remarks\n";
        printDivider(out_, '-', 84);
        for (const auto& rec : records) {
            const Student& stu = manager_.getStudent(rec.getStudentId());
            out_ << std::left
                 << std::setw(10) << stu.getId()
                 << std::setw(12) << stu.getRollNumber()
                 << std::setw(24) << truncateText(stu.getName(), 22)
                 << std::setw(12) << statusToString(rec.getStatus())
                 << rec.getRemarks() << "\n";
        }
    }
    printDivider(out_, '-', 84);
}

void ConsoleUI::uiViewCourseReport(bool useDateRange) {
    const std::string code = promptLine("  Course Code: ");
    if (useDateRange) {
        const Date fromDate = promptDate("  Start Date (YYYY-MM-DD): ", false);
        const Date toDate = promptDate("  End Date   (YYYY-MM-DD): ", false);
        const auto report = manager_.buildCourseReport(code, fromDate, toDate);
        printCourseReportTable(out_, report);
    } else {
        const auto report = manager_.buildCourseReport(code);
        printCourseReportTable(out_, report);
    }
}

void ConsoleUI::uiViewDefaulterList() {
    const std::string filter = promptLine("  Filter by Course Code [Press Enter for ALL courses]: ", true);
    const auto defaulters = manager_.getDefaulters(filter);

    out_ << "\n";
    printDivider(out_, '=', 98);
    out_ << " ATTENDANCE SHORTAGE / DEFAULTER REPORT (" << defaulters.size() << " entries below threshold)\n";
    printDivider(out_, '=', 98);

    if (defaulters.empty()) {
        out_ << " [OK] Zero students have an attendance shortage!\n";
        printDivider(out_, '-', 98);
        return;
    }

    out_ << std::left
         << std::setw(9)  << "Course"
         << std::setw(10) << "Roll No"
         << std::setw(22) << "Student Name"
         << std::setw(7)  << "Dept"
         << std::setw(11) << "Current %"
         << std::setw(11) << "Required"
         << "Recovery Requirement\n";
    printDivider(out_, '-', 98);

    for (const auto& d : defaulters) {
        std::ostringstream cur, req;
        cur << std::fixed << std::setprecision(1) << d.metrics.percentage << "%";
        req << std::fixed << std::setprecision(1) << d.metrics.requiredPercentage << "%";

        out_ << std::left
             << std::setw(9)  << d.courseCode
             << std::setw(10) << d.rollNumber
             << std::setw(22) << truncateText(d.studentName, 20)
             << std::setw(7)  << d.department
             << std::setw(11) << cur.str()
             << std::setw(11) << req.str()
             << "Must attend next " << d.metrics.classesToAttendForEligibility << " consecutive class(es)\n";
    }
    printDivider(out_, '-', 98);
}

void ConsoleUI::uiExportCourseReport() {
    const std::string code = toUpperCopy(promptLine("  Course Code to export: "));
    out_ << "  Export Format:\n"
         << "    1. CSV Spreadsheet   (.csv)\n"
         << "    2. Markdown Document (.md)\n";
    const int fmt = promptInt("  Format [1-2]: ", 1, 2);

    std::unique_ptr<IReportExporter> exporter;
    if (fmt == 2) {
        exporter = std::make_unique<MarkdownReportExporter>();
    } else {
        exporter = std::make_unique<CsvReportExporter>();
    }

    const std::string defaultPath = "reports/" + code + "_attendance" + exporter->getFileExtension();
    const std::string customPath =
        promptLine("  Output Path [Press Enter for " + defaultPath + "]: ", true);
    const std::string finalPath = customPath.empty() ? defaultPath : customPath;

    manager_.exportCourseReport(code, *exporter, finalPath);
    out_ << "  [OK] Exported " << exporter->getFormatName() << " to '" << finalPath << "'.\n";
}

void ConsoleUI::uiShowPolymorphicDirectory() {
    out_ << "\n";
    printDivider(out_, '-', 96);
    manager_.displayInstitutionDirectory(out_);
    printDivider(out_, '-', 96);
}

void ConsoleUI::runDemoShowcase() {
    out_ << "====================================================================================================\n";
    out_ << "  STUDENT ATTENDANCE MANAGER - C++ OOP ARCHITECTURE SHOWCASE\n";
    out_ << "====================================================================================================\n\n";

    manager_.seedDemoData();
    manager_.saveToDisk();

    // 1. Polymorphic Person* directory (Instructor + Student derived classes)
    out_ << "[1] Runtime Polymorphism via Abstract Base Class (Person* -> Instructor & Student):\n";
    printDivider(out_, '-', 100);
    manager_.displayInstitutionDirectory(out_);

    // 2. Polymorphic IAttendancePolicy across Theory (75%) vs Lab (85%) courses
    out_ << "\n[2] Strategy Pattern Polymorphism (Standard 75% Theory Policy vs Strict 85% Lab Policy):";
    printCourseReportTable(out_, manager_.buildCourseReport("CS201"));
    printCourseReportTable(out_, manager_.buildCourseReport("CS201L"));

    // 3. Defaulter Detection & Smart Recovery Planner
    out_ << "\n[3] Institution-Wide Defaulter / Shortage Detection:\n";
    printDivider(out_, '-', 100);
    for (const auto& d : manager_.getDefaulters()) {
        out_ << "  * [" << d.courseCode << "] " << d.rollNumber << " - " << std::left
             << std::setw(18) << d.studentName
             << " | Current: " << std::fixed << std::setprecision(1) << std::setw(5) << std::right
             << d.metrics.percentage << "% (Min " << d.metrics.requiredPercentage << "%)"
             << " -> Attend next " << d.metrics.classesToAttendForEligibility << " class(es)\n";
    }

    // 4. Polymorphic IReportExporter (CSV + Markdown)
    CsvReportExporter csvExporter;
    MarkdownReportExporter mdExporter;
    manager_.exportCourseReport("CS201", csvExporter, "reports/CS201_attendance.csv");
    manager_.exportCourseReport("CS201", mdExporter, "reports/CS201_attendance.md");

    out_ << "\n[4] Polymorphic Report Exporters (IReportExporter):\n";
    out_ << "  [OK] Generated reports/CS201_attendance.csv (" << csvExporter.getFormatName() << ")\n";
    out_ << "  [OK] Generated reports/CS201_attendance.md  (" << mdExporter.getFormatName() << ")\n";
    out_ << "  [OK] Persisted normalized CSV tables under data/\n";
    out_ << "====================================================================================================\n";
}

} // namespace sam
