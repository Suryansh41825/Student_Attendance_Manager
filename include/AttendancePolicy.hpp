#ifndef ATTENDANCE_POLICY_HPP
#define ATTENDANCE_POLICY_HPP

#include "AttendanceStatus.hpp"
#include <memory>
#include <string>
#include <vector>

namespace sam {

/**
 * @brief Computed statistical summary and recovery/buffer guidance for a student's attendance.
 */
struct AttendanceMetrics {
    int totalSessions;
    int effectiveSessions;
    int presentCount;
    int absentCount;
    int lateCount;
    int excusedCount;
    double earnedCredits;
    double percentage;
    double requiredPercentage;
    EligibilityStatus eligibility;
    int classesToAttendForEligibility;
    int classesCanMissSafely;

    AttendanceMetrics()
        : totalSessions(0),
          effectiveSessions(0),
          presentCount(0),
          absentCount(0),
          lateCount(0),
          excusedCount(0),
          earnedCredits(0.0),
          percentage(0.0),
          requiredPercentage(75.0),
          eligibility(EligibilityStatus::NoSessions),
          classesToAttendForEligibility(0),
          classesCanMissSafely(0) {}
};

/**
 * @brief Abstract Strategy interface defining institutional attendance evaluation rules.
 * Demonstrates Strategy Pattern, Prototype Pattern (clone), and Run-Time Polymorphism.
 */
class IAttendancePolicy {
public:
    virtual ~IAttendancePolicy() = default;

    virtual std::string getPolicyCode() const = 0;
    virtual std::string getPolicyName() const = 0;
    virtual double getMinimumPercentage() const = 0;
    virtual double getWarningBufferPercentage() const = 0;
    virtual double getStatusWeight(AttendanceStatus status) const = 0;
    virtual bool countsInDenominator(AttendanceStatus status) const = 0;
    virtual std::unique_ptr<IAttendancePolicy> clone() const = 0;

    AttendanceMetrics evaluate(const std::vector<AttendanceStatus>& statuses) const;
};

/**
 * @brief Standard university theory course policy:
 * Minimum 75% required, Warning below 80%, Present = 1.0, Late = 0.5, Excused excluded.
 */
class StandardUniversityPolicy : public IAttendancePolicy {
public:
    std::string getPolicyCode() const override { return "STANDARD_75"; }
    std::string getPolicyName() const override { return "Standard Theory (75% Min)"; }
    double getMinimumPercentage() const override { return 75.0; }
    double getWarningBufferPercentage() const override { return 80.0; }
    double getStatusWeight(AttendanceStatus status) const override;
    bool countsInDenominator(AttendanceStatus status) const override;
    std::unique_ptr<IAttendancePolicy> clone() const override;
};

/**
 * @brief Strict laboratory/practical course policy:
 * Minimum 85% required, Warning below 90%, Present = 1.0, Late = 0.25, Excused excluded.
 */
class StrictLabPolicy : public IAttendancePolicy {
public:
    std::string getPolicyCode() const override { return "STRICT_LAB_85"; }
    std::string getPolicyName() const override { return "Strict Laboratory (85% Min)"; }
    double getMinimumPercentage() const override { return 85.0; }
    double getWarningBufferPercentage() const override { return 90.0; }
    double getStatusWeight(AttendanceStatus status) const override;
    bool countsInDenominator(AttendanceStatus status) const override;
    std::unique_ptr<IAttendancePolicy> clone() const override;
};

/**
 * @brief Factory class creating polymorphic IAttendancePolicy instances from codes.
 */
class PolicyFactory {
public:
    static std::unique_ptr<IAttendancePolicy> create(const std::string& policyCode);
};

} // namespace sam

#endif // ATTENDANCE_POLICY_HPP
