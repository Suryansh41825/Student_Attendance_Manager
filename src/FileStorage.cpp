#include "FileStorage.hpp"
#include "AttendancePolicy.hpp"
#include "AttendanceStatus.hpp"
#include "Exceptions.hpp"
#include <fstream>
#include <sstream>

#ifdef _WIN32
#include <direct.h>
#else
#include <sys/stat.h>
#include <sys/types.h>
#endif

namespace sam {

namespace {

void makeSingleDir(const std::string& path) {
    if (path.empty() || path == "." || path == "..") {
        return;
    }
#ifdef _WIN32
    _mkdir(path.c_str());
#else
    mkdir(path.c_str(), 0755);
#endif
}

std::string joinPath(const std::string& dir, const std::string& file) {
    if (dir.empty()) {
        return file;
    }
    const char last = dir[dir.size() - 1];
    if (last == '/' || last == '\\') {
        return dir + file;
    }
    return dir + "/" + file;
}

} // namespace

FileStorage::FileStorage(const std::string& dataDir)
    : dataDir_(trimCopy(dataDir).empty() ? "data" : trimCopy(dataDir)) {}

void FileStorage::ensureDirectoryExists(const std::string& dirPath) {
    if (dirPath.empty()) {
        return;
    }
    std::string current;
    for (std::size_t i = 0; i < dirPath.size(); ++i) {
        const char ch = dirPath[i];
        if (ch == '/' || ch == '\\') {
            if (!current.empty() && current.back() != ':') {
                makeSingleDir(current);
            }
        }
        current.push_back(ch);
    }
    makeSingleDir(current);
}

std::string FileStorage::escapeCsvField(const std::string& field) {
    bool needsQuotes = false;
    for (char ch : field) {
        if (ch == ',' || ch == '"' || ch == '\n' || ch == '\r') {
            needsQuotes = true;
            break;
        }
    }
    if (!needsQuotes) {
        return field;
    }
    std::string escaped = "\"";
    for (char ch : field) {
        if (ch == '"') {
            escaped += "\"\"";
        } else {
            escaped.push_back(ch);
        }
    }
    escaped.push_back('"');
    return escaped;
}

std::vector<std::string> FileStorage::parseCsvLine(const std::string& rawLine) {
    std::string line = rawLine;
    if (!line.empty() && line.back() == '\r') {
        line.pop_back();
    }

    std::vector<std::string> fields;
    std::string current;
    bool inQuotes = false;

    for (std::size_t i = 0; i < line.size(); ++i) {
        const char ch = line[i];
        if (inQuotes) {
            if (ch == '"') {
                if (i + 1 < line.size() && line[i + 1] == '"') {
                    current.push_back('"');
                    ++i;
                } else {
                    inQuotes = false;
                }
            } else {
                current.push_back(ch);
            }
        } else {
            if (ch == '"') {
                inQuotes = true;
            } else if (ch == ',') {
                fields.push_back(current);
                current.clear();
            } else {
                current.push_back(ch);
            }
        }
    }
    fields.push_back(current);
    return fields;
}

bool FileStorage::hasSavedData() const {
    std::ifstream check(joinPath(dataDir_, "students.csv").c_str());
    return check.good();
}

void FileStorage::saveAll(const std::vector<Student>& students,
                          const std::vector<Instructor>& instructors,
                          const std::vector<Course>& courses,
                          const std::vector<AttendanceRecord>& records) const {
    ensureDirectoryExists(dataDir_);

    // 1. Save Students
    {
        const std::string path = joinPath(dataDir_, "students.csv");
        std::ofstream out(path.c_str());
        if (!out.is_open()) {
            throw StorageException("Failed to write '" + path + "'.");
        }
        out << "id,roll_number,name,email,department,semester\n";
        for (const auto& s : students) {
            out << escapeCsvField(s.getId()) << ","
                << escapeCsvField(s.getRollNumber()) << ","
                << escapeCsvField(s.getName()) << ","
                << escapeCsvField(s.getEmail()) << ","
                << escapeCsvField(s.getDepartment()) << ","
                << s.getSemester() << "\n";
        }
    }

    // 2. Save Instructors
    {
        const std::string path = joinPath(dataDir_, "instructors.csv");
        std::ofstream out(path.c_str());
        if (!out.is_open()) {
            throw StorageException("Failed to write '" + path + "'.");
        }
        out << "id,name,email,department,designation\n";
        for (const auto& inst : instructors) {
            out << escapeCsvField(inst.getId()) << ","
                << escapeCsvField(inst.getName()) << ","
                << escapeCsvField(inst.getEmail()) << ","
                << escapeCsvField(inst.getDepartment()) << ","
                << escapeCsvField(inst.getDesignation()) << "\n";
        }
    }

    // 3. Save Courses
    {
        const std::string path = joinPath(dataDir_, "courses.csv");
        std::ofstream out(path.c_str());
        if (!out.is_open()) {
            throw StorageException("Failed to write '" + path + "'.");
        }
        out << "course_code,title,credits,instructor_id,policy_code\n";
        for (const auto& c : courses) {
            out << escapeCsvField(c.getCourseCode()) << ","
                << escapeCsvField(c.getTitle()) << ","
                << c.getCredits() << ","
                << escapeCsvField(c.getInstructorId()) << ","
                << escapeCsvField(c.getPolicy().getPolicyCode()) << "\n";
        }
    }

    // 4. Save Course Enrollments
    {
        const std::string path = joinPath(dataDir_, "enrollments.csv");
        std::ofstream out(path.c_str());
        if (!out.is_open()) {
            throw StorageException("Failed to write '" + path + "'.");
        }
        out << "course_code,student_id\n";
        for (const auto& c : courses) {
            for (const auto& sid : c.getEnrolledStudentIds()) {
                out << escapeCsvField(c.getCourseCode()) << ","
                    << escapeCsvField(sid) << "\n";
            }
        }
    }

    // 5. Save Attendance Records
    {
        const std::string path = joinPath(dataDir_, "attendance.csv");
        std::ofstream out(path.c_str());
        if (!out.is_open()) {
            throw StorageException("Failed to write '" + path + "'.");
        }
        out << "course_code,student_id,date,status,remarks\n";
        for (const auto& r : records) {
            out << escapeCsvField(r.getCourseCode()) << ","
                << escapeCsvField(r.getStudentId()) << ","
                << escapeCsvField(r.getDate().toString()) << ","
                << statusToCode(r.getStatus()) << ","
                << escapeCsvField(r.getRemarks()) << "\n";
        }
    }
}

StoredDataBundle FileStorage::loadAll() const {
    StoredDataBundle bundle;
    std::string line;

    // 1. Load Instructors
    {
        std::ifstream in(joinPath(dataDir_, "instructors.csv").c_str());
        if (in.is_open() && std::getline(in, line)) {
            while (std::getline(in, line)) {
                if (trimCopy(line).empty()) continue;
                const auto cols = parseCsvLine(line);
                if (cols.size() < 5) continue;
                bundle.instructors.emplace_back(cols[0], cols[1], cols[2], cols[3], cols[4]);
            }
        }
    }

    // 2. Load Students
    {
        std::ifstream in(joinPath(dataDir_, "students.csv").c_str());
        if (in.is_open() && std::getline(in, line)) {
            while (std::getline(in, line)) {
                if (trimCopy(line).empty()) continue;
                const auto cols = parseCsvLine(line);
                if (cols.size() < 6) continue;
                bundle.students.emplace_back(
                    cols[0], cols[1], cols[2], cols[3], cols[4], std::stoi(cols[5]));
            }
        }
    }

    // 3. Load Courses
    {
        std::ifstream in(joinPath(dataDir_, "courses.csv").c_str());
        if (in.is_open() && std::getline(in, line)) {
            while (std::getline(in, line)) {
                if (trimCopy(line).empty()) continue;
                const auto cols = parseCsvLine(line);
                if (cols.size() < 5) continue;
                bundle.courses.emplace_back(
                    cols[0],
                    cols[1],
                    std::stoi(cols[2]),
                    cols[3],
                    PolicyFactory::create(cols[4]));
            }
        }
    }

    // 4. Load Enrollments
    {
        std::ifstream in(joinPath(dataDir_, "enrollments.csv").c_str());
        if (in.is_open() && std::getline(in, line)) {
            while (std::getline(in, line)) {
                if (trimCopy(line).empty()) continue;
                const auto cols = parseCsvLine(line);
                if (cols.size() < 2) continue;
                bundle.enrollments.emplace_back(cols[0], cols[1]);
            }
        }
    }

    // 5. Load Attendance Records
    {
        std::ifstream in(joinPath(dataDir_, "attendance.csv").c_str());
        if (in.is_open() && std::getline(in, line)) {
            while (std::getline(in, line)) {
                if (trimCopy(line).empty()) continue;
                const auto cols = parseCsvLine(line);
                if (cols.size() < 4) continue;
                const std::string remarks = (cols.size() >= 5) ? cols[4] : "";
                bundle.records.emplace_back(
                    cols[0],
                    cols[1],
                    Date::parse(cols[2]),
                    parseAttendanceStatus(cols[3]),
                    remarks);
            }
        }
    }

    return bundle;
}

} // namespace sam
