#include "judge.h"
#include "utils/logger.h"
#include <iostream>
#include <algorithm>

judge::judge(int id, std::string firstName, std::string lastName, std::string phone)
        : person(id, std::move(firstName), std::move(lastName), std::move(phone)) {
    LOG_TRACE("Judge created: id={}", id);
}

judge::judge(const judge& other)
        : person(other), specializations(other.specializations) {
    LOG_TRACE("Judge copy constructed: id={}, specializations count={}",
              get_id(), specializations.size());
}

judge::~judge() {
    LOG_TRACE("Judge destroyed: id={}", get_id());
}

void judge::add_specialization(const std::string& breed) {
    if (std::find(specializations.begin(), specializations.end(), breed) == specializations.end()) {
        specializations.push_back(breed);
        LOG_DEBUG("Judge id={}: added specialization '{}'", get_id(), breed);
    } else {
        LOG_WARN("Judge id={}: specialization '{}' already exists", get_id(), breed);
    }
}

void judge::remove_specialization(const std::string& breed) {
    auto it = std::find(specializations.begin(), specializations.end(), breed);
    if (it != specializations.end()) {
        specializations.erase(it);
        LOG_DEBUG("Judge id={}: removed specialization '{}'", get_id(), breed);
    } else {
        LOG_WARN("Judge id={}: specialization '{}' not found", get_id(), breed);
    }
}

const std::vector<std::string>& judge::get_specializations() const {
    return specializations;
}

void judge::set_specializations(const std::vector<std::string>& specs) {
    specializations = specs;
    LOG_DEBUG("Judge id={}: specializations set to {} items", get_id(), specializations.size());
}

bool judge::can_judge(const std::string& breed) const {
    bool canJudge = std::find(specializations.begin(), specializations.end(), breed)
                    != specializations.end();
    LOG_TRACE("Judge id={}: can_judge('{}') = {}", get_id(), breed, canJudge);
    return canJudge;
}

void judge::display_info() const {
    LOG_TRACE("Displaying judge info: id={}", get_id());
    std::cout << "Judge: " << getFullName() << ", Phone: " << phone << std::endl;
    std::cout << "Specializations: ";
    for (const auto& spec : specializations) {
        std::cout << spec << " ";
    }
    std::cout << std::endl;
}
