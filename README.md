# Student Attendance Manager (C++ OOP)

A modular, menu-driven **Student Attendance Manager** built in **Modern C++ (C++14)** demonstrating core **Object-Oriented Programming (OOPS)** principles, SOLID design patterns, persistent CSV storage, smart attendance shortage/recovery analytics, and polymorphic report generation.

---

## Key Features

- **Student & Faculty Directory**: Register, search, update, and manage `Student` and `Instructor` profiles derived from an abstract `Person` base class.
- **Course & Policy Management**: Configure courses with pluggable attendance policies—**Standard University Theory (`75%` minimum)** and **Strict Laboratory (`85%` minimum)**—with weighted credits for `Present`, `Late`, `Absent`, and `Excused` sessions.
- **Class Roll-Call & Individual Upserts**: Conduct interactive full-class roll calls for any date (defaults to today) or update individual student records without creating duplicate entries.
- **Smart Shortage & Buffer Calculator**:
  - Calculates **exact consecutive classes a student must attend** to recover from an attendance shortage (`SHORTAGE` -> `ELIGIBLE`).
  - Calculates **how many classes an eligible student can safely miss** while staying above the threshold.
- **Date-Range Filtering & Transcripts**: Generate full-semester or date-filtered course attendance registers, individual student transcripts, and institution-wide defaulter lists.
- **Persistent CSV Storage & Report Exports**: Automatically persists normalized relational CSV tables under `data/` and exports course attendance sheets to **CSV (`.csv`)** and **GitHub-flavored Markdown (`.md`)** under `reports/`.

---

## OOPS Concepts Implemented

| OOP Concept | Implementation in Codebase |
| :--- | :--- |
| **Abstraction** | Abstract base classes with pure virtual methods: `Person` (`include/Person.hpp`), `IAttendancePolicy` (`include/AttendancePolicy.hpp`), and `IReportExporter` (`include/ReportExporter.hpp`). |
| **Encapsulation & Data Hiding** | Private attributes across `Date`, `Person`, `Student`, `Instructor`, `Course`, and `AttendanceRecord` with strict invariant validation (leap-year calendar checks, email format, semester/credit bounds). |
| **Inheritance** | Hierarchical inheritance (`Student` and `Instructor` extend `Person`; `StandardUniversityPolicy` and `StrictLabPolicy` implement `IAttendancePolicy`; `CsvReportExporter` and `MarkdownReportExporter` implement `IReportExporter`; custom exception hierarchy rooted at `AttendanceException : public std::runtime_error`). |
| **Run-Time Polymorphism** | Dynamic dispatch via virtual method tables (`Person::displayProfile`, `IAttendancePolicy::evaluate`, `IReportExporter::exportCourseReport`) and Strategy + Prototype (`clone()`) + Factory (`PolicyFactory`) patterns. |
| **Compile-Time Polymorphism** | **Operator Overloading** on `Date` (`==`, `!=`, `<`, `<=`, `>`, `>=`, `<<`) and `Student` (`<`, `<<`); **Function Overloading** on `AttendanceManager::markAttendance` (single vs. bulk session) and `calculateAttendance` / `buildCourseReport` (full term vs. date range). |
| **Templates (Generic OOP)** | Generic type-safe `Repository<T>` class template (`include/Repository.hpp`) managing `Student`, `Instructor`, and `Course` collections. |
| **Composition, RAII & Rule of Five** | `Course` owns a polymorphic `std::unique_ptr<IAttendancePolicy>` and implements the **Rule of Five** via `policy_->clone()`; `AttendanceManager` composes repositories, ledger records, and `FileStorage`. |

---

## Class Architecture

```mermaid
classDiagram
    class Person {
        <<abstract>>
        -string id_
        -string name_
        -string email_
        +getRole()* string
        +displayProfile(ostream)* void
    }

    class Student {
        -string rollNumber_
        -string department_
        -int semester_
        -vector~string~ enrolledCourses_
        +enrollCourse(code) bool
        +getRole() string
    }

    class Instructor {
        -string department_
        -string designation_
        +getRole() string
    }

    class IAttendancePolicy {
        <<interface>>
        +getMinimumPercentage()* double
        +getStatusWeight(status)* double
        +clone()* unique_ptr~IAttendancePolicy~
        +evaluate(statuses) AttendanceMetrics
    }

    class StandardUniversityPolicy {
        +getMinimumPercentage() double
    }

    class StrictLabPolicy {
        +getMinimumPercentage() double
    }

    class Course {
        -string courseCode_
        -string title_
        -int credits_
        -unique_ptr~IAttendancePolicy~ policy_
        -vector~string~ enrolledStudentIds_
    }

    class IReportExporter {
        <<interface>>
        +exportCourseReport(report, path)* void
    }

    class CsvReportExporter
    class MarkdownReportExporter
    class AttendanceManager

    Person <|-- Student
    Person <|-- Instructor
    IAttendancePolicy <|.. StandardUniversityPolicy
    IAttendancePolicy <|.. StrictLabPolicy
    Course *-- IAttendancePolicy
    IReportExporter <|.. CsvReportExporter
    IReportExporter <|.. MarkdownReportExporter
    AttendanceManager *-- Course
    AttendanceManager *-- Student
    AttendanceManager *-- Instructor
    AttendanceManager ..> IReportExporter
```

---

## Project Structure

```text
student_attendance_manager/
├── include/
│   ├── AttendanceManager.hpp   # Central facade & overloaded analytics queries
│   ├── AttendancePolicy.hpp    # Strategy interface + 75% Theory & 85% Lab policies
│   ├── AttendanceRecord.hpp    # Session attendance ledger record
│   ├── AttendanceStatus.hpp    # AttendanceStatus & EligibilityStatus enums
│   ├── ConsoleUI.hpp           # Interactive CLI menu & demo showcase presenter
│   ├── Course.hpp              # Course entity (Rule of Five + polymorphic policy)
│   ├── Date.hpp                # Validated ISO Date class with operator overloading
│   ├── Exceptions.hpp          # Domain exception hierarchy
│   ├── FileStorage.hpp         # RFC-4180 CSV persistence & directory helpers
│   ├── Instructor.hpp          # Derived Instructor entity
│   ├── Person.hpp              # Abstract Person base class
│   ├── ReportExporter.hpp      # Polymorphic CSV & Markdown report exporters
│   ├── Repository.hpp          # Generic Repository<T> template
│   └── Student.hpp             # Derived Student entity
├── src/                        # Implementation (.cpp) files & main.cpp entry point
├── tests/
│   └── test_attendance.cpp     # 21 automated unit & integration tests
├── data/                       # Persistent CSV tables (students, courses, attendance, ...)
├── reports/                    # Exported .csv and .md attendance reports
├── Makefile                    # Cross-platform build & test targets
└── build_and_run.bat           # One-click Windows build & launch script
```

---

## Build & Run

Requires any C++14-compatible compiler (`g++`, `clang++`, or MSVC). Zero external dependencies.

### Option 1: Windows One-Click Script

```bat
build_and_run.bat
```

### Option 2: Using `make` / `mingw32-make`

```bash
# Build executable
mingw32-make          # (use `make` on Linux / macOS)

# Launch interactive console menu
mingw32-make run

# Run non-interactive OOP & analytics showcase
mingw32-make demo

# Run automated 21-check test suite
mingw32-make test
```

### Option 3: Direct `g++` Command

```bash
g++ -std=c++14 -Wall -Wextra -pedantic -O2 -Iinclude \
    src/Date.cpp src/Person.cpp src/Student.cpp src/Instructor.cpp \
    src/AttendancePolicy.cpp src/Course.cpp src/AttendanceRecord.cpp \
    src/ReportExporter.cpp src/FileStorage.cpp src/AttendanceManager.cpp \
    src/ConsoleUI.cpp src/main.cpp -o attendance_manager

./attendance_manager
```

---

## Sample Output (`./attendance_manager --demo`)

```text
========================================================================================================
 COURSE REPORT: CS201 - Object Oriented Programming in C++ (4 Credits)
 Instructor   : Dr. Ananya Sharma | Policy: Standard Theory (75% Min)
 Scope        : All Recorded Sessions | Sessions Held: 8 | Class Avg: 78.1% | Shortage: 2/6
========================================================================================================
ID      Roll No   Student Name        P   L   A   E   Attendance %         Status     Smart Guidance
--------------------------------------------------------------------------------------------------------
STU01   24CS001   Aarav Mehta         8   0   0   0   [########] 100.0%    ELIGIBLE   Can miss 2 class(es)
STU02   24CS002   Diya Nair           7   0   0   1   [########] 100.0%    ELIGIBLE   Can miss 2 class(es)
STU03   24CS003   Rohan Kulkarni      6   0   2   0   [######--]  75.0%    WARNING    Can miss 0 class(es)
STU04   24CS004   Sneha Iyer          6   1   1   0   [#######-]  81.2%    ELIGIBLE   Can miss 0 class(es)
STU05   24CS005   Kabir Malhotra      4   0   4   0   [####----]  50.0%    SHORTAGE   Attend next 8 class(es)
STU06   24CS006   Priya Deshmukh      5   0   3   0   [#####---]  62.5%    SHORTAGE   Attend next 4 class(es)
--------------------------------------------------------------------------------------------------------
```
