#include "AttendanceManager.hpp"
#include "AttendanceStatus.hpp"
#include "Exceptions.hpp"
#include <algorithm>
#include <set>

namespace sam {

AttendanceManager::AttendanceManager(const std::string& dataDir)
    : students_("Student", [](const Student& s) { return s.getId(); }),
      instructors_("Instructor", [](const Instructor& i) { return i.getId(); }),
      courses_("Course", [](const Course& c) { return c.getCourseCode(); }),
      storage_(dataDir) {}

void AttendanceManager::validateRollNumberUnique(const std::string& rollNumber,
                                                 const std::string& ignoreStudentId) const {
    const std::string normalizedRoll = toUpperCopy(rollNumber);
    const std::string normalizedIgnore = toUpperCopy(ignoreStudentId);
    for (const auto& existing : students_.getAll()) {
        if (existing.getId() != normalizedIgnore && existing.getRollNumber() == normalizedRoll) {
            throw DuplicateEntityException("Student with Roll Number '" + normalizedRoll +
                                           "' is already registered under ID '" + existing.getId() + "'.");
        }
    }
}

void AttendanceManager::addStudent(const Student& student) {
    validateRollNumberUnique(student.getRollNumber());
    students_.add(student);
}

void AttendanceManager::updateStudent(const Student& student) {
    validateRollNumberUnique(student.getRollNumber(), student.getId());
    students_.update(student);
}

void AttendanceManager::removeStudent(const std::string& studentId) {
    const std::string sid = toUpperCopy(studentId);
    const Student existing = students_.getById(sid);

    for (const auto& courseCode : existing.getEnrolledCourses()) {
        if (courses_.exists(courseCode)) {
            courses_.getByIdMutable(courseCode).removeStudent(sid);
        }
    }

    records_.erase(
        std::remove_if(records_.begin(), records_.end(),
                       [&sid](const AttendanceRecord& r) { return r.getStudentId() == sid; }),
        records_.end());

    students_.remove(sid);
}

const Student& AttendanceManager::getStudent(const std::string& studentId) const {
    return students_.getById(toUpperCopy(studentId));
}

const Student* AttendanceManager::findStudentByRollNumber(const std::string& rollNumber) const {
    const std::string target = toUpperCopy(rollNumber);
    const auto all = students_.getAll();
    for (const auto& s : all) {
        if (s.getRollNumber() == target) {
            return &students_.getById(s.getId());
        }
    }
    return nullptr;
}

std::vector<Student> AttendanceManager::getAllStudents() const {
    auto list = students_.getAll();
    std::sort(list.begin(), list.end());
    return list;
}

std::vector<Student> AttendanceManager::searchStudents(const std::string& query) const {
    const std::string q = toLowerCopy(query);
    auto matches = students_.findWhere([&q](const Student& s) {
        return toLowerCopy(s.getId()).find(q) != std::string::npos ||
               toLowerCopy(s.getRollNumber()).find(q) != std::string::npos ||
               toLowerCopy(s.getName()).find(q) != std::string::npos ||
               toLowerCopy(s.getDepartment()).find(q) != std::string::npos ||
               toLowerCopy(s.getEmail()).find(q) != std::string::npos;
    });
    std::sort(matches.begin(), matches.end());
    return matches;
}

void AttendanceManager::addInstructor(const Instructor& instructor) {
    instructors_.add(instructor);
}

void AttendanceManager::updateInstructor(const Instructor& instructor) {
    instructors_.update(instructor);
}

const Instructor& AttendanceManager::getInstructor(const std::string& instructorId) const {
    return instructors_.getById(toUpperCopy(instructorId));
}

std::vector<Instructor> AttendanceManager::getAllInstructors() const {
    return instructors_.getAll();
}

void AttendanceManager::addCourse(const Course& course) {
    if (!instructors_.exists(course.getInstructorId())) {
        throw EntityNotFoundException("Assigned Instructor '" + course.getInstructorId() +
                                      "' must be registered before creating course '" +
                                      course.getCourseCode() + "'.");
    }
    courses_.add(course);
}

void AttendanceManager::removeCourse(const std::string& courseCode) {
    const std::string code = toUpperCopy(courseCode);
    const Course existing = courses_.getById(code);

    for (const auto& sid : existing.getEnrolledStudentIds()) {
        if (students_.exists(sid)) {
            students_.getByIdMutable(sid).unenrollCourse(code);
        }
    }

    records_.erase(
        std::remove_if(records_.begin(), records_.end(),
                       [&code](const AttendanceRecord& r) { return r.getCourseCode() == code; }),
        records_.end());

    courses_.remove(code);
}

const Course& AttendanceManager::getCourse(const std::string& courseCode) const {
    return courses_.getById(toUpperCopy(courseCode));
}

std::vector<Course> AttendanceManager::getAllCourses() const {
    return courses_.getAll();
}

void AttendanceManager::enrollStudentInCourse(const std::string& studentId,
                                              const std::string& courseCode) {
    const std::string sid = toUpperCopy(studentId);
    const std::string code = toUpperCopy(courseCode);

    Student& student = students_.getByIdMutable(sid);
    Course& course = courses_.getByIdMutable(code);

    if (course.hasStudent(sid)) {
        throw DuplicateEntityException("Student '" + sid + "' is already enrolled in '" + code + "'.");
    }

    student.enrollCourse(code);
    course.addStudent(sid);
}

void AttendanceManager::unenrollStudentFromCourse(const std::string& studentId,
                                                  const std::string& courseCode) {
    const std::string sid = toUpperCopy(studentId);
    const std::string code = toUpperCopy(courseCode);

    Student& student = students_.getByIdMutable(sid);
    Course& course = courses_.getByIdMutable(code);

    if (!course.hasStudent(sid)) {
        throw EntityNotFoundException("Student '" + sid + "' is not enrolled in '" + code + "'.");
    }

    student.unenrollCourse(code);
    course.removeStudent(sid);
}

std::vector<Student> AttendanceManager::getEnrolledStudents(const std::string& courseCode) const {
    const Course& course = getCourse(courseCode);
    std::vector<Student> enrolled;
    enrolled.reserve(course.getEnrolledStudentIds().size());
    for (const auto& sid : course.getEnrolledStudentIds()) {
        if (students_.exists(sid)) {
            enrolled.push_back(students_.getById(sid));
        }
    }
    std::sort(enrolled.begin(), enrolled.end());
    return enrolled;
}

void AttendanceManager::markAttendance(const std::string& courseCode,
                                       const std::string& studentId,
                                       const Date& date,
                                       AttendanceStatus status,
                                       const std::string& remarks) {
    const std::string code = toUpperCopy(courseCode);
    const std::string sid = toUpperCopy(studentId);

    const Course& course = courses_.getById(code);
    students_.getById(sid); // ensure student exists

    if (!course.hasStudent(sid)) {
        throw ValidationException("Student '" + sid + "' is not enrolled in course '" + code + "'.");
    }

    for (auto& existing : records_) {
        if (existing.matchesSession(code, sid, date)) {
            existing.setStatus(status);
            existing.setRemarks(remarks);
            return;
        }
    }

    records_.emplace_back(code, sid, date, status, remarks);
}

void AttendanceManager::markAttendance(const std::string& courseCode,
                                       const Date& date,
                                       const std::map<std::string, AttendanceStatus>& bulkStatuses,
                                       const std::string& defaultRemarks) {
    for (const auto& entry : bulkStatuses) {
        markAttendance(courseCode, entry.first, date, entry.second, defaultRemarks);
    }
}

std::vector<AttendanceRecord> AttendanceManager::getCourseSessionRecords(
    const std::string& courseCode,
    const Date& date) const {
    const std::string code = toUpperCopy(courseCode);
    courses_.getById(code);

    std::vector<AttendanceRecord> result;
    for (const auto& r : records_) {
        if (r.getCourseCode() == code && r.getDate() == date) {
            result.push_back(r);
        }
    }
    std::sort(result.begin(), result.end());
    return result;
}

std::vector<AttendanceRecord> AttendanceManager::getStudentCourseRecords(
    const std::string& studentId,
    const std::string& courseCode) const {
    const std::string sid = toUpperCopy(studentId);
    const std::string code = toUpperCopy(courseCode);

    students_.getById(sid);
    courses_.getById(code);

    std::vector<AttendanceRecord> result;
    for (const auto& r : records_) {
        if (r.getStudentId() == sid && r.getCourseCode() == code) {
            result.push_back(r);
        }
    }
    std::sort(result.begin(), result.end());
    return result;
}

std::vector<Date> AttendanceManager::getDistinctCourseSessionDates(
    const std::string& courseCode) const {
    const std::string code = toUpperCopy(courseCode);
    std::set<Date> dates;
    for (const auto& r : records_) {
        if (r.getCourseCode() == code) {
            dates.insert(r.getDate());
        }
    }
    return std::vector<Date>(dates.begin(), dates.end());
}

AttendanceMetrics AttendanceManager::calculateAttendance(const std::string& studentId,
                                                         const std::string& courseCode) const {
    const std::string sid = toUpperCopy(studentId);
    const std::string code = toUpperCopy(courseCode);

    students_.getById(sid);
    const Course& course = courses_.getById(code);

    std::vector<AttendanceStatus> statuses;
    for (const auto& r : records_) {
        if (r.getStudentId() == sid && r.getCourseCode() == code) {
            statuses.push_back(r.getStatus());
        }
    }
    return course.getPolicy().evaluate(statuses);
}

AttendanceMetrics AttendanceManager::calculateAttendance(const std::string& studentId,
                                                         const std::string& courseCode,
                                                         const Date& fromDate,
                                                         const Date& toDate) const {
    if (toDate < fromDate) {
        throw ValidationException("End date (" + toDate.toString() +
                                  ") cannot be earlier than start date (" + fromDate.toString() + ").");
    }

    const std::string sid = toUpperCopy(studentId);
    const std::string code = toUpperCopy(courseCode);

    students_.getById(sid);
    const Course& course = courses_.getById(code);

    std::vector<AttendanceStatus> statuses;
    for (const auto& r : records_) {
        if (r.getStudentId() == sid &&
            r.getCourseCode() == code &&
            r.getDate() >= fromDate &&
            r.getDate() <= toDate) {
            statuses.push_back(r.getStatus());
        }
    }
    return course.getPolicy().evaluate(statuses);
}

std::vector<StudentCourseTranscriptItem> AttendanceManager::getStudentTranscript(
    const std::string& studentId) const {
    const Student& student = getStudent(studentId);
    std::vector<StudentCourseTranscriptItem> transcript;

    for (const auto& code : student.getEnrolledCourses()) {
        if (!courses_.exists(code)) continue;
        const Course& course = courses_.getById(code);
        StudentCourseTranscriptItem item;
        item.courseCode = course.getCourseCode();
        item.courseTitle = course.getTitle();
        item.policyName = course.getPolicy().getPolicyName();
        item.metrics = calculateAttendance(student.getId(), code);
        transcript.push_back(item);
    }
    return transcript;
}

CourseAttendanceReport AttendanceManager::buildCourseReport(const std::string& courseCode) const {
    const Course& course = getCourse(courseCode);

    CourseAttendanceReport report;
    report.courseCode = course.getCourseCode();
    report.courseTitle = course.getTitle();
    report.credits = course.getCredits();
    report.instructorName = instructors_.exists(course.getInstructorId())
                                ? instructors_.getById(course.getInstructorId()).getName()
                                : course.getInstructorId();
    report.policyName = course.getPolicy().getPolicyName();
    report.minimumPercentage = course.getPolicy().getMinimumPercentage();
    report.generatedDate = Date::today();
    report.hasDateFilter = false;
    report.distinctSessionDates =
        static_cast<int>(getDistinctCourseSessionDates(course.getCourseCode()).size());
    report.classAveragePercentage = 0.0;
    report.shortageStudentCount = 0;

    const auto enrolled = getEnrolledStudents(course.getCourseCode());
    double percentageSum = 0.0;
    int activeStudentCount = 0;

    for (const auto& student : enrolled) {
        CourseReportRow row;
        row.studentId = student.getId();
        row.rollNumber = student.getRollNumber();
        row.studentName = student.getName();
        row.department = student.getDepartment();
        row.metrics = calculateAttendance(student.getId(), course.getCourseCode());

        if (row.metrics.eligibility != EligibilityStatus::NoSessions) {
            percentageSum += row.metrics.percentage;
            ++activeStudentCount;
        }
        if (row.metrics.eligibility == EligibilityStatus::Shortage) {
            ++report.shortageStudentCount;
        }
        report.rows.push_back(row);
    }

    if (activeStudentCount > 0) {
        report.classAveragePercentage = percentageSum / static_cast<double>(activeStudentCount);
    }
    return report;
}

CourseAttendanceReport AttendanceManager::buildCourseReport(const std::string& courseCode,
                                                            const Date& fromDate,
                                                            const Date& toDate) const {
    if (toDate < fromDate) {
        throw ValidationException("End date cannot be earlier than start date.");
    }

    const Course& course = getCourse(courseCode);

    CourseAttendanceReport report;
    report.courseCode = course.getCourseCode();
    report.courseTitle = course.getTitle();
    report.credits = course.getCredits();
    report.instructorName = instructors_.exists(course.getInstructorId())
                                ? instructors_.getById(course.getInstructorId()).getName()
                                : course.getInstructorId();
    report.policyName = course.getPolicy().getPolicyName();
    report.minimumPercentage = course.getPolicy().getMinimumPercentage();
    report.generatedDate = Date::today();
    report.hasDateFilter = true;
    report.fromDate = fromDate;
    report.toDate = toDate;

    std::set<Date> filteredDates;
    for (const auto& r : records_) {
        if (r.getCourseCode() == course.getCourseCode() &&
            r.getDate() >= fromDate &&
            r.getDate() <= toDate) {
            filteredDates.insert(r.getDate());
        }
    }
    report.distinctSessionDates = static_cast<int>(filteredDates.size());
    report.classAveragePercentage = 0.0;
    report.shortageStudentCount = 0;

    const auto enrolled = getEnrolledStudents(course.getCourseCode());
    double percentageSum = 0.0;
    int activeStudentCount = 0;

    for (const auto& student : enrolled) {
        CourseReportRow row;
        row.studentId = student.getId();
        row.rollNumber = student.getRollNumber();
        row.studentName = student.getName();
        row.department = student.getDepartment();
        row.metrics = calculateAttendance(student.getId(), course.getCourseCode(), fromDate, toDate);

        if (row.metrics.eligibility != EligibilityStatus::NoSessions) {
            percentageSum += row.metrics.percentage;
            ++activeStudentCount;
        }
        if (row.metrics.eligibility == EligibilityStatus::Shortage) {
            ++report.shortageStudentCount;
        }
        report.rows.push_back(row);
    }

    if (activeStudentCount > 0) {
        report.classAveragePercentage = percentageSum / static_cast<double>(activeStudentCount);
    }
    return report;
}

std::vector<DefaulterEntry> AttendanceManager::getDefaulters(
    const std::string& optionalCourseCode) const {
    std::vector<DefaulterEntry> defaulters;
    const std::string filterCode = toUpperCopy(optionalCourseCode);

    std::vector<Course> targetCourses;
    if (!filterCode.empty()) {
        targetCourses.push_back(getCourse(filterCode));
    } else {
        targetCourses = courses_.getAll();
    }

    for (const auto& course : targetCourses) {
        for (const auto& student : getEnrolledStudents(course.getCourseCode())) {
            const AttendanceMetrics m = calculateAttendance(student.getId(), course.getCourseCode());
            if (m.eligibility == EligibilityStatus::Shortage) {
                DefaulterEntry d;
                d.courseCode = course.getCourseCode();
                d.courseTitle = course.getTitle();
                d.studentId = student.getId();
                d.rollNumber = student.getRollNumber();
                d.studentName = student.getName();
                d.department = student.getDepartment();
                d.metrics = m;
                defaulters.push_back(d);
            }
        }
    }

    std::sort(defaulters.begin(), defaulters.end(),
              [](const DefaulterEntry& a, const DefaulterEntry& b) {
                  if (a.metrics.percentage != b.metrics.percentage) {
                      return a.metrics.percentage < b.metrics.percentage;
                  }
                  if (a.courseCode != b.courseCode) {
                      return a.courseCode < b.courseCode;
                  }
                  return a.rollNumber < b.rollNumber;
              });
    return defaulters;
}

void AttendanceManager::exportCourseReport(const std::string& courseCode,
                                           const IReportExporter& exporter,
                                           const std::string& filePath) const {
    const CourseAttendanceReport report = buildCourseReport(courseCode);
    exporter.exportCourseReport(report, filePath);
}

void AttendanceManager::displayInstitutionDirectory(std::ostream& os) const {
    const auto allInstructors = getAllInstructors();
    const auto allStudents = getAllStudents();

    std::vector<const Person*> people;
    people.reserve(allInstructors.size() + allStudents.size());
    for (const auto& inst : allInstructors) {
        people.push_back(&inst);
    }
    for (const auto& stu : allStudents) {
        people.push_back(&stu);
    }

    os << "Institution Directory (" << people.size() << " total members via polymorphic Person*):\n";
    for (const Person* person : people) {
        os << "  ";
        person->displayProfile(os); // Dynamic dispatch via virtual vtable!
        os << "\n";
    }
}

void AttendanceManager::saveToDisk() const {
    std::vector<AttendanceRecord> sortedRecords = records_;
    std::sort(sortedRecords.begin(), sortedRecords.end());
    storage_.saveAll(getAllStudents(), getAllInstructors(), getAllCourses(), sortedRecords);
}

bool AttendanceManager::loadFromDisk() {
    if (!storage_.hasSavedData()) {
        return false;
    }

    const StoredDataBundle bundle = storage_.loadAll();
    clearAll();

    for (const auto& inst : bundle.instructors) {
        addInstructor(inst);
    }
    for (const auto& stu : bundle.students) {
        addStudent(stu);
    }
    for (const auto& course : bundle.courses) {
        addCourse(course);
    }
    for (const auto& enrollment : bundle.enrollments) {
        if (courses_.exists(toUpperCopy(enrollment.first)) &&
            students_.exists(toUpperCopy(enrollment.second))) {
            enrollStudentInCourse(enrollment.second, enrollment.first);
        }
    }
    for (const auto& rec : bundle.records) {
        if (courses_.exists(rec.getCourseCode()) &&
            students_.exists(rec.getStudentId()) &&
            courses_.getById(rec.getCourseCode()).hasStudent(rec.getStudentId())) {
            markAttendance(
                rec.getCourseCode(), rec.getStudentId(), rec.getDate(), rec.getStatus(), rec.getRemarks());
        }
    }
    return true;
}

void AttendanceManager::clearAll() {
    records_.clear();
    courses_.clear();
    students_.clear();
    instructors_.clear();
}

void AttendanceManager::seedDemoData() {
    clearAll();

    // 1. Seed Faculty / Instructors
    addInstructor(Instructor("INST01", "Dr. Ananya Sharma", "ananya.sharma@univ.edu",
                             "Computer Science", "Associate Professor"));
    addInstructor(Instructor("INST02", "Prof. Rajesh Verma", "rajesh.verma@univ.edu",
                             "Computer Science", "Assistant Professor"));

    // 2. Seed Courses with Polymorphic Attendance Policies (75% Theory vs 85% Lab)
    addCourse(Course("CS201", "Object Oriented Programming in C++", 4, "INST01",
                     std::make_unique<StandardUniversityPolicy>()));
    addCourse(Course("CS201L", "OOP Systems Laboratory", 2, "INST01",
                     std::make_unique<StrictLabPolicy>()));
    addCourse(Course("CS204", "Data Structures and Algorithms", 4, "INST02",
                     std::make_unique<StandardUniversityPolicy>()));

    // 3. Seed Students
    addStudent(Student("STU01", "24CS001", "Aarav Mehta", "aarav.mehta@univ.edu", "CSE", 3));
    addStudent(Student("STU02", "24CS002", "Diya Nair", "diya.nair@univ.edu", "CSE", 3));
    addStudent(Student("STU03", "24CS003", "Rohan Kulkarni", "rohan.kulkarni@univ.edu", "CSE", 3));
    addStudent(Student("STU04", "24CS004", "Sneha Iyer", "sneha.iyer@univ.edu", "CSE", 3));
    addStudent(Student("STU05", "24CS005", "Kabir Malhotra", "kabir.malhotra@univ.edu", "IT", 3));
    addStudent(Student("STU06", "24CS006", "Priya Deshmukh", "priya.deshmukh@univ.edu", "ECE", 3));

    // 4. Enroll Students
    const std::vector<std::string> allSids = {"STU01", "STU02", "STU03", "STU04", "STU05", "STU06"};
    for (const auto& sid : allSids) {
        enrollStudentInCourse(sid, "CS201");
        enrollStudentInCourse(sid, "CS201L");
    }
    for (std::size_t i = 0; i < 5; ++i) {
        enrollStudentInCourse(allSids[i], "CS204");
    }

    // 5. Record realistic multi-session attendance history
    const std::vector<Date> cs201Dates = {
        Date(2026, 11, 2), Date(2026, 11, 4), Date(2026, 11, 6), Date(2026, 11, 9),
        Date(2026, 11, 11), Date(2026, 11, 13), Date(2026, 11, 16), Date(2026, 11, 18)
    };

    // STU01 Aarav: 8/8 Present -> 100.0% (ELIGIBLE)
    // STU02 Diya: 7 Present, 1 Excused -> 100.0% (ELIGIBLE)
    // STU03 Rohan: 6 Present, 2 Absent -> 75.0% (WARNING)
    // STU04 Sneha: 6 Present, 1 Late, 1 Absent -> 81.25% (ELIGIBLE)
    // STU05 Kabir: 4 Present, 4 Absent -> 50.0% (SHORTAGE - needs 8 classes)
    // STU06 Priya: 5 Present, 3 Absent -> 62.5% (SHORTAGE - needs 4 classes)
    const AttendanceStatus cs201Matrix[6][8] = {
        {AttendanceStatus::Present, AttendanceStatus::Present, AttendanceStatus::Present, AttendanceStatus::Present,
         AttendanceStatus::Present, AttendanceStatus::Present, AttendanceStatus::Present, AttendanceStatus::Present},
        {AttendanceStatus::Present, AttendanceStatus::Present, AttendanceStatus::Excused, AttendanceStatus::Present,
         AttendanceStatus::Present, AttendanceStatus::Present, AttendanceStatus::Present, AttendanceStatus::Present},
        {AttendanceStatus::Present, AttendanceStatus::Absent,  AttendanceStatus::Present, AttendanceStatus::Present,
         AttendanceStatus::Absent,  AttendanceStatus::Present, AttendanceStatus::Present, AttendanceStatus::Present},
        {AttendanceStatus::Present, AttendanceStatus::Present, AttendanceStatus::Late,    AttendanceStatus::Present,
         AttendanceStatus::Present, AttendanceStatus::Absent,  AttendanceStatus::Present, AttendanceStatus::Present},
        {AttendanceStatus::Present, AttendanceStatus::Absent,  AttendanceStatus::Absent,  AttendanceStatus::Present,
         AttendanceStatus::Absent,  AttendanceStatus::Present, AttendanceStatus::Absent,  AttendanceStatus::Present},
        {AttendanceStatus::Present, AttendanceStatus::Present, AttendanceStatus::Absent,  AttendanceStatus::Present,
         AttendanceStatus::Absent,  AttendanceStatus::Absent,  AttendanceStatus::Present, AttendanceStatus::Present}
    };

    for (std::size_t d = 0; d < cs201Dates.size(); ++d) {
        for (std::size_t s = 0; s < allSids.size(); ++s) {
            const std::string note =
                (cs201Matrix[s][d] == AttendanceStatus::Excused) ? "Medical certificate approved" : "";
            markAttendance("CS201", allSids[s], cs201Dates[d], cs201Matrix[s][d], note);
        }
    }

    // CS201L Strict Lab (85% required): 5 lab sessions
    const std::vector<Date> labDates = {
        Date(2026, 11, 3), Date(2026, 11, 10), Date(2026, 11, 17), Date(2026, 11, 24), Date(2026, 12, 1)
    };
    // Note: 4/5 = 80.0% which is ELIGIBLE in 75% theory, but SHORTAGE in 85% StrictLabPolicy!
    // Great demonstration of polymorphic policy behavior!
    const AttendanceStatus labMatrix[6][5] = {
        {AttendanceStatus::Present, AttendanceStatus::Present, AttendanceStatus::Present, AttendanceStatus::Present, AttendanceStatus::Present}, // 100%
        {AttendanceStatus::Present, AttendanceStatus::Present, AttendanceStatus::Present, AttendanceStatus::Present, AttendanceStatus::Present}, // 100%
        {AttendanceStatus::Present, AttendanceStatus::Present, AttendanceStatus::Present, AttendanceStatus::Present, AttendanceStatus::Absent},  // 80% -> SHORTAGE in 85% Lab!
        {AttendanceStatus::Present, AttendanceStatus::Present, AttendanceStatus::Present, AttendanceStatus::Present, AttendanceStatus::Present}, // 100%
        {AttendanceStatus::Present, AttendanceStatus::Absent,  AttendanceStatus::Present, AttendanceStatus::Absent,  AttendanceStatus::Present}, // 60% -> SHORTAGE
        {AttendanceStatus::Present, AttendanceStatus::Present, AttendanceStatus::Present, AttendanceStatus::Present, AttendanceStatus::Late}     // 85% -> WARNING
    };

    for (std::size_t d = 0; d < labDates.size(); ++d) {
        for (std::size_t s = 0; s < allSids.size(); ++s) {
            markAttendance("CS201L", allSids[s], labDates[d], labMatrix[s][d]);
        }
    }

    // CS204 Data Structures: 4 sessions
    const std::vector<Date> dsDates = {
        Date(2026, 11, 5), Date(2026, 11, 12), Date(2026, 11, 19), Date(2026, 11, 26)
    };
    const AttendanceStatus dsMatrix[5][4] = {
        {AttendanceStatus::Present, AttendanceStatus::Present, AttendanceStatus::Present, AttendanceStatus::Present},
        {AttendanceStatus::Present, AttendanceStatus::Present, AttendanceStatus::Present, AttendanceStatus::Absent},
        {AttendanceStatus::Present, AttendanceStatus::Present, AttendanceStatus::Present, AttendanceStatus::Present},
        {AttendanceStatus::Present, AttendanceStatus::Absent,  AttendanceStatus::Absent,  AttendanceStatus::Present},
        {AttendanceStatus::Present, AttendanceStatus::Present, AttendanceStatus::Late,    AttendanceStatus::Present}
    };
    for (std::size_t d = 0; d < dsDates.size(); ++d) {
        for (std::size_t s = 0; s < 5; ++s) {
            markAttendance("CS204", allSids[s], dsDates[d], dsMatrix[s][d]);
        }
    }
}

} // namespace sam
