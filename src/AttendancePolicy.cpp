#include "AttendancePolicy.hpp"
#include "Exceptions.hpp"
#include <cmath>

namespace sam {

AttendanceMetrics IAttendancePolicy::evaluate(const std::vector<AttendanceStatus>& statuses) const {
    AttendanceMetrics m;
    m.requiredPercentage = getMinimumPercentage();

    for (AttendanceStatus status : statuses) {
        ++m.totalSessions;
        switch (status) {
            case AttendanceStatus::Present: ++m.presentCount; break;
            case AttendanceStatus::Absent:  ++m.absentCount;  break;
            case AttendanceStatus::Late:    ++m.lateCount;    break;
            case AttendanceStatus::Excused: ++m.excusedCount; break;
        }
        if (countsInDenominator(status)) {
            ++m.effectiveSessions;
            m.earnedCredits += getStatusWeight(status);
        }
    }

    if (m.effectiveSessions == 0) {
        m.percentage = 0.0;
        m.eligibility = EligibilityStatus::NoSessions;
        m.classesToAttendForEligibility = 0;
        m.classesCanMissSafely = 0;
        return m;
    }

    m.percentage = (m.earnedCredits / static_cast<double>(m.effectiveSessions)) * 100.0;

    const double minRatio = getMinimumPercentage() / 100.0;
    const double warnRatio = getWarningBufferPercentage() / 100.0;

    if (m.earnedCredits + 1e-9 < minRatio * static_cast<double>(m.effectiveSessions)) {
        m.eligibility = EligibilityStatus::Shortage;
        if (minRatio < 1.0) {
            const double rawNeeded =
                (minRatio * static_cast<double>(m.effectiveSessions) - m.earnedCredits - 1e-9) /
                (1.0 - minRatio);
            const int needed = static_cast<int>(std::ceil(rawNeeded));
            m.classesToAttendForEligibility = (needed < 1) ? 1 : needed;
        }
        m.classesCanMissSafely = 0;
    } else {
        if (m.earnedCredits + 1e-9 < warnRatio * static_cast<double>(m.effectiveSessions)) {
            m.eligibility = EligibilityStatus::Warning;
        } else {
            m.eligibility = EligibilityStatus::Eligible;
        }
        m.classesToAttendForEligibility = 0;
        if (minRatio > 0.0) {
            const double rawBuffer =
                (m.earnedCredits - minRatio * static_cast<double>(m.effectiveSessions) + 1e-9) /
                minRatio;
            const int buffer = static_cast<int>(std::floor(rawBuffer));
            m.classesCanMissSafely = (buffer < 0) ? 0 : buffer;
        }
    }

    return m;
}

double StandardUniversityPolicy::getStatusWeight(AttendanceStatus status) const {
    switch (status) {
        case AttendanceStatus::Present: return 1.0;
        case AttendanceStatus::Late:    return 0.5;
        case AttendanceStatus::Absent:  return 0.0;
        case AttendanceStatus::Excused: return 0.0;
    }
    return 0.0;
}

bool StandardUniversityPolicy::countsInDenominator(AttendanceStatus status) const {
    return status != AttendanceStatus::Excused;
}

std::unique_ptr<IAttendancePolicy> StandardUniversityPolicy::clone() const {
    return std::make_unique<StandardUniversityPolicy>(*this);
}

double StrictLabPolicy::getStatusWeight(AttendanceStatus status) const {
    switch (status) {
        case AttendanceStatus::Present: return 1.0;
        case AttendanceStatus::Late:    return 0.25;
        case AttendanceStatus::Absent:  return 0.0;
        case AttendanceStatus::Excused: return 0.0;
    }
    return 0.0;
}

bool StrictLabPolicy::countsInDenominator(AttendanceStatus status) const {
    return status != AttendanceStatus::Excused;
}

std::unique_ptr<IAttendancePolicy> StrictLabPolicy::clone() const {
    return std::make_unique<StrictLabPolicy>(*this);
}

std::unique_ptr<IAttendancePolicy> PolicyFactory::create(const std::string& policyCode) {
    const std::string code = toUpperCopy(policyCode);
    if (code == "STANDARD_75" || code == "STANDARD" || code == "1" || code == "75") {
        return std::make_unique<StandardUniversityPolicy>();
    }
    if (code == "STRICT_LAB_85" || code == "LAB" || code == "STRICT" || code == "2" || code == "85") {
        return std::make_unique<StrictLabPolicy>();
    }
    throw ValidationException("Unknown attendance policy '" + policyCode +
                              "'. Supported policies: STANDARD_75, STRICT_LAB_85.");
}

} // namespace sam
