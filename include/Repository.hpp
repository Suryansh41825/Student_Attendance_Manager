#ifndef REPOSITORY_HPP
#define REPOSITORY_HPP

#include "Exceptions.hpp"
#include <functional>
#include <map>
#include <string>
#include <vector>

namespace sam {

/**
 * @brief Generic type-safe in-memory repository template for domain entities.
 * Demonstrates C++ Generic Programming (Class Templates) combined with OOP exception safety.
 */
template <typename T>
class Repository {
private:
    std::string entityLabel_;
    std::function<std::string(const T&)> keyExtractor_;
    std::map<std::string, T> items_;

public:
    Repository(const std::string& entityLabel,
               std::function<std::string(const T&)> keyExtractor)
        : entityLabel_(entityLabel), keyExtractor_(keyExtractor) {}

    void add(const T& entity) {
        const std::string key = keyExtractor_(entity);
        if (items_.find(key) != items_.end()) {
            throw DuplicateEntityException(entityLabel_ + " with ID '" + key + "' already exists.");
        }
        items_.emplace(key, entity);
    }

    void update(const T& entity) {
        const std::string key = keyExtractor_(entity);
        auto it = items_.find(key);
        if (it == items_.end()) {
            throw EntityNotFoundException(entityLabel_ + " with ID '" + key + "' does not exist.");
        }
        it->second = entity;
    }

    void remove(const std::string& key) {
        auto it = items_.find(key);
        if (it == items_.end()) {
            throw EntityNotFoundException(entityLabel_ + " with ID '" + key + "' does not exist.");
        }
        items_.erase(it);
    }

    bool exists(const std::string& key) const {
        return items_.find(key) != items_.end();
    }

    const T& getById(const std::string& key) const {
        auto it = items_.find(key);
        if (it == items_.end()) {
            throw EntityNotFoundException(entityLabel_ + " with ID '" + key + "' was not found.");
        }
        return it->second;
    }

    T& getByIdMutable(const std::string& key) {
        auto it = items_.find(key);
        if (it == items_.end()) {
            throw EntityNotFoundException(entityLabel_ + " with ID '" + key + "' was not found.");
        }
        return it->second;
    }

    std::vector<T> getAll() const {
        std::vector<T> result;
        result.reserve(items_.size());
        for (const auto& pair : items_) {
            result.push_back(pair.second);
        }
        return result;
    }

    std::vector<T> findWhere(std::function<bool(const T&)> predicate) const {
        std::vector<T> result;
        for (const auto& pair : items_) {
            if (predicate(pair.second)) {
                result.push_back(pair.second);
            }
        }
        return result;
    }

    std::size_t count() const {
        return items_.size();
    }

    void clear() {
        items_.clear();
    }
};

} // namespace sam

#endif // REPOSITORY_HPP
