#ifndef PERSON_HPP
#define PERSON_HPP

#include <iostream>
#include <string>

namespace sam {

/**
 * @brief Abstract base class representing an academic institution member.
 * Demonstrates Abstraction, Encapsulation, and Run-Time Polymorphism.
 */
class Person {
private:
    std::string id_;
    std::string name_;
    std::string email_;

protected:
    static std::string validateNonEmpty(const std::string& value, const std::string& fieldName);
    static std::string validateEmail(const std::string& email);

public:
    Person(const std::string& id, const std::string& name, const std::string& email);
    virtual ~Person() = default;

    const std::string& getId() const { return id_; }
    const std::string& getName() const { return name_; }
    const std::string& getEmail() const { return email_; }

    void setName(const std::string& name);
    void setEmail(const std::string& email);

    // Pure virtual functions establishing Person as an Abstract Class
    virtual std::string getRole() const = 0;
    virtual void displayProfile(std::ostream& os) const = 0;
    virtual std::string summaryLine() const = 0;
};

} // namespace sam

#endif // PERSON_HPP
