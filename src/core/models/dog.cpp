#include "dog.h"
#include "utils/logger.h"
#include <iostream>

dog::dog(int id, std::string name, std::string breed, int ownerId)
        : id(id), name(std::move(name)), breed(std::move(breed)), ownerId(ownerId) {
    LOG_TRACE("Dog created: id={}, name={}, breed={}, ownerId={}",
              id, this->name, this->breed, ownerId);
}

dog::dog(const dog& other)
        : id(other.id), name(other.name), breed(other.breed),
          ownerId(other.ownerId), ownerName(other.ownerName), awards(other.awards) {
    LOG_TRACE("Dog copy constructed: id={}, awards count={}", id, awards.size());
}

dog::~dog() {
    LOG_TRACE("Dog destroyed: id={}, name={}", id, name);
}

int dog::get_id() const { return id; }
std::string dog::get_name() const { return name; }
std::string dog::get_breed() const { return breed; }
int dog::get_ownerId() const { return ownerId; }
std::string dog::get_ownerName() const { return ownerName; }

void dog::set_name(const std::string& newName) {
    LOG_DEBUG("Dog id={}: name changed from '{}' to '{}'", id, name, newName);
    name = newName;
}

void dog::set_breed(const std::string& newBreed) {
    LOG_DEBUG("Dog id={}: breed changed from '{}' to '{}'", id, breed, newBreed);
    breed = newBreed;
}

void dog::set_ownerId(int newOwnerId) {
    LOG_DEBUG("Dog id={}: ownerId changed from {} to {}", id, ownerId, newOwnerId);
    ownerId = newOwnerId;
}

void dog::set_ownerName(const std::string& newOwnerName) {
    ownerName = newOwnerName;
}

void dog::add_award(const award& a) {
    awards.push_back(a);
    LOG_INFO("Dog id={} '{}': added award '{}' (total awards: {})",
             id, name, a.get_name(), awards.size());
}

const std::vector<award>& dog::get_awards() const {
    return awards;
}

bool dog::has_awards() const {
    return !awards.empty();
}

size_t dog::awards_count() const {
    return awards.size();
}

void dog::clear_awards() {
    size_t count = awards.size();
    awards.clear();
    LOG_DEBUG("Dog id={} '{}': cleared {} awards", id, name, count);
}

void display_dog_info(const dog& d) {
    LOG_TRACE("Displaying dog info: id={}", d.id);
    std::cout << "Dog: " << d.name << ", Breed: " << d.breed << std::endl;
    if (d.has_awards()) {
        std::cout << "Awards: " << std::endl;
        for (const auto& a : d.awards) {
            std::cout << "  - " << a.get_name() << std::endl;
        }
    }
}
