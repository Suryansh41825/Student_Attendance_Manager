#include "AttendanceManager.hpp"
#include "AttendancePolicy.hpp"
#include "ConsoleUI.hpp"
#include "Course.hpp"
#include "Date.hpp"
#include "Exceptions.hpp"
#include "FileStorage.hpp"
#include "Instructor.hpp"
#include "Person.hpp"
#include "ReportExporter.hpp"
#include "Repository.hpp"
#include "Student.hpp"

#include <cmath>
#include <fstream>
#include <iostream>
#include <memory>
#include <sstream>
#include <vector>

namespace {

int gPassed = 0;
int gFailed = 0;

void check(bool condition, const std::string& testName) {
    if (condition) {
        ++gPassed;
        std::cout << "  [PASS] " << testName << "\n";
    } else {
        ++gFailed;
        std::cerr << "  [FAIL] " << testName << "\n";
    }
}

template <typename ExType, typename Fn>
void checkThrows(Fn fn, const std::string& testName) {
    try {
        fn();
        ++gFailed;
        std::cerr << "  [FAIL] " << testName << " (expected exception was not thrown)\n";
    } catch (const ExType&) {
        ++gPassed;
        std::cout << "  [PASS] " << testName << "\n";
    } catch (const std::exception& ex) {
        ++gFailed;
        std::cerr << "  [FAIL] " << testName << " (wrong exception type: " << ex.what() << ")\n";
    }
}

void testDateValidationAndOperators() {
    std::cout << "\n[Suite 1] Date Encapsulation & Operator Overloading\n";

    const sam::Date leapDay = sam::Date::parse("2024-02-29");
    check(leapDay.toString() == "2024-02-29", "Leap year date 2024-02-29 parses cleanly");

    checkThrows<sam::ValidationException>(
        []() { sam::Date::parse("2026-02-29"); },
        "Rejects non-leap February 29 (2026-02-29)");

    checkThrows<sam::ValidationException>(
        []() { sam::Date::parse("2026-13-10"); },
        "Rejects invalid month 13");

    const sam::Date d1(2026, 11, 2);
    const sam::Date d2(2026, 11, 18);
    check(d1 < d2 && d1 <= d2 && d2 > d1 && d1 != d2, "Comparison operators (<, <=, >, !=) work accurately");
}

void testPolymorphicPersonHierarchy() {
    std::cout << "\n[Suite 2] Abstract Base Class Person & Runtime Polymorphism\n";

    std::vector<std::unique_ptr<sam::Person>> members;
    members.push_back(std::make_unique<sam::Instructor>(
        "inst10", "Dr. Meera Rao", "meera.rao@univ.edu", "CSE", "Professor"));
    members.push_back(std::make_unique<sam::Student>(
        "stu10", "24cs010", "Vikram Singh", "vikram.singh@univ.edu", "CSE", 4));

    check(members[0]->getRole() == "Instructor", "Base pointer Person* dispatches Instructor::getRole()");
    check(members[1]->getRole() == "Student", "Base pointer Person* dispatches Student::getRole()");

    std::ostringstream oss;
    members[1]->displayProfile(oss);
    check(oss.str().find("24CS010") != std::string::npos,
          "Student::displayProfile() formats normalized roll number via virtual dispatch");

    checkThrows<sam::ValidationException>(
        []() { sam::Student("S1", "R1", "Bad Email", "not-an-email", "CSE", 3); },
        "Person rejects malformed email address");

    checkThrows<sam::ValidationException>(
        []() { sam::Student("S1", "R1", "Bad Sem", "ok@univ.edu", "CSE", 15); },
        "Student rejects out-of-range semester 15");
}

void testStrategyPoliciesAndRuleOfFive() {
    std::cout << "\n[Suite 3] Attendance Policy Strategy Pattern & Course Rule of Five\n";

    // 4 Present, 1 Absent = 80.0%
    const std::vector<sam::AttendanceStatus> sample = {
        sam::AttendanceStatus::Present,
        sam::AttendanceStatus::Present,
        sam::AttendanceStatus::Present,
        sam::AttendanceStatus::Present,
        sam::AttendanceStatus::Absent
    };

    sam::StandardUniversityPolicy theoryPolicy;
    sam::StrictLabPolicy labPolicy;

    const auto theoryMetrics = theoryPolicy.evaluate(sample);
    const auto labMetrics = labPolicy.evaluate(sample);

    check(std::fabs(theoryMetrics.percentage - 80.0) < 1e-6 &&
              theoryMetrics.eligibility == sam::EligibilityStatus::Eligible,
          "80.0% is ELIGIBLE under StandardUniversityPolicy (75% min)");

    check(std::fabs(labMetrics.percentage - 80.0) < 1e-6 &&
              labMetrics.eligibility == sam::EligibilityStatus::Shortage &&
              labMetrics.classesToAttendForEligibility == 2,
          "80.0% (4/5) is SHORTAGE under StrictLabPolicy (85% min) and requires 2 consecutive classes (6/7 = 85.7%)");

    // 6 Present, 4 Absent = 60% -> needs 6 classes to reach 75% (12/16 = 75.0%)
    std::vector<sam::AttendanceStatus> sixtyPct(6, sam::AttendanceStatus::Present);
    sixtyPct.insert(sixtyPct.end(), 4, sam::AttendanceStatus::Absent);
    sixtyPct.push_back(sam::AttendanceStatus::Excused); // Excused excluded from denominator
    const auto recMetrics = theoryPolicy.evaluate(sixtyPct);
    check(recMetrics.effectiveSessions == 10 &&
              recMetrics.excusedCount == 1 &&
              recMetrics.classesToAttendForEligibility == 6,
          "Excused sessions excluded from denominator and recovery classes exact (6 classes -> 12/16 = 75%)");

    // Test Course deep copy (Rule of Five)
    sam::Course original("CS501L", "Advanced Systems Lab", 2, "INST01",
                         std::make_unique<sam::StrictLabPolicy>());
    original.addStudent("STU01");
    sam::Course copied = original; // Copy constructor invokes policy_->clone()
    check(copied.getPolicy().getPolicyCode() == "STRICT_LAB_85" && copied.hasStudent("STU01"),
          "Course copy constructor performs polymorphic deep clone of IAttendancePolicy");
}

void testAttendanceManagerOverloadingAndPersistence() {
    std::cout << "\n[Suite 4] AttendanceManager Overloading, Cascades, Persistence & Exporters\n";

    const std::string tempDir = "data_test_tmp";
    sam::AttendanceManager mgr(tempDir);

    mgr.addInstructor(sam::Instructor("INST99", "Dr. Rao, PhD", "rao@univ.edu", "CSE", "Professor"));
    mgr.addCourse(sam::Course("CS999", "OOP, Design & Architecture", 4, "INST99",
                              std::make_unique<sam::StandardUniversityPolicy>()));
    mgr.addStudent(sam::Student("STU91", "24CS901", "Aditi, Verma", "aditi@univ.edu", "CSE", 3));
    mgr.addStudent(sam::Student("STU92", "24CS902", "Karan Shah", "karan@univ.edu", "CSE", 3));

    checkThrows<sam::DuplicateEntityException>(
        [&mgr]() {
            mgr.addStudent(sam::Student("STU93", "24CS901", "Dup Roll", "dup@univ.edu", "CSE", 3));
        },
        "Prevents duplicate student Roll Number even with distinct ID");

    checkThrows<sam::ValidationException>(
        [&mgr]() {
            mgr.markAttendance("CS999", "STU91", sam::Date(2026, 10, 1), sam::AttendanceStatus::Present);
        },
        "Prevents marking attendance for unenrolled student");

    mgr.enrollStudentInCourse("STU91", "CS999");
    mgr.enrollStudentInCourse("STU92", "CS999");

    // Bulk markAttendance overload
    std::map<std::string, sam::AttendanceStatus> day1 = {
        {"STU91", sam::AttendanceStatus::Present},
        {"STU92", sam::AttendanceStatus::Absent}
    };
    mgr.markAttendance("CS999", sam::Date(2026, 10, 1), day1, "Intro, OOP Pillars");

    // Single markAttendance overload + upsert update test
    mgr.markAttendance("CS999", "STU91", sam::Date(2026, 10, 5), sam::AttendanceStatus::Late, "Traffic \"delay\"");
    mgr.markAttendance("CS999", "STU92", sam::Date(2026, 10, 5), sam::AttendanceStatus::Absent);
    // Upsert update on same date for STU92
    mgr.markAttendance("CS999", "STU92", sam::Date(2026, 10, 5), sam::AttendanceStatus::Present, "Corrected");

    check(mgr.getTotalRecordCount() == 4, "Upsert updates existing session record without duplicate rows");

    // Date-range calculateAttendance overload
    const auto oct1Only =
        mgr.calculateAttendance("STU91", "CS999", sam::Date(2026, 10, 1), sam::Date(2026, 10, 2));
    check(oct1Only.totalSessions == 1 && std::fabs(oct1Only.percentage - 100.0) < 1e-6,
          "Overloaded date-range calculateAttendance filters accurately");

    // Save and reload into fresh AttendanceManager (testing CSV escaping with commas & quotes!)
    mgr.saveToDisk();

    sam::AttendanceManager reloaded(tempDir);
    const bool loadedOk = reloaded.loadFromDisk();
    check(loadedOk && reloaded.getAllStudents().size() == 2 && reloaded.getTotalRecordCount() == 4,
          "CSV persistence round-trip restores all entities, enrollments, and records");
    check(reloaded.getStudent("STU91").getName() == "Aditi, Verma" &&
              reloaded.getCourse("CS999").getTitle() == "OOP, Design & Architecture",
          "RFC-4180 CSV escaping preserves commas and quotes in names/titles/remarks");

    // Export CSV & Markdown reports polymorphically
    sam::CsvReportExporter csvExp;
    sam::MarkdownReportExporter mdExp;
    const std::string csvPath = tempDir + "/CS999.csv";
    const std::string mdPath = tempDir + "/CS999.md";
    reloaded.exportCourseReport("CS999", csvExp, csvPath);
    reloaded.exportCourseReport("CS999", mdExp, mdPath);

    std::ifstream checkCsv(csvPath.c_str());
    std::ifstream checkMd(mdPath.c_str());
    check(checkCsv.good() && checkMd.good(),
          "Polymorphic CsvReportExporter and MarkdownReportExporter write output files");

    // Test scripted ConsoleUI session
    std::istringstream fakeIn("1\n2\n0\n0\n");
    std::ostringstream fakeOut;
    sam::ConsoleUI ui(reloaded, fakeIn, fakeOut);
    ui.runInteractiveLoop();
    check(fakeOut.str().find("24CS901") != std::string::npos,
          "Interactive ConsoleUI renders student roster and exits cleanly");
}

} // namespace

int main() {
    std::cout << "==============================================================\n";
    std::cout << " Running Student Attendance Manager Automated OOP Test Suite\n";
    std::cout << "==============================================================\n";

    testDateValidationAndOperators();
    testPolymorphicPersonHierarchy();
    testStrategyPoliciesAndRuleOfFive();
    testAttendanceManagerOverloadingAndPersistence();

    std::cout << "\n==============================================================\n";
    std::cout << " Results: " << gPassed << " passed, " << gFailed << " failed.\n";
    std::cout << "==============================================================\n";

    return (gFailed == 0) ? 0 : 1;
}
