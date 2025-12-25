#include "person.h"
#include "utils/logger.h"
#include <iostream>

person::person(int id, std::string firstName, std::string lastName, std::string phone)
        : id(id), firstName(std::move(firstName)), lastName(std::move(lastName)), phone(std::move(phone)) {
    LOG_TRACE("Person created: id={}, name={} {}", id, this->firstName, this->lastName);
}

person::person(const person& other)
        : id(other.id), firstName(other.firstName), lastName(other.lastName), phone(other.phone) {
    LOG_TRACE("Person copy constructed: id={}", id);
}

person::~person() {
    LOG_TRACE("Person destroyed: id={}, name={} {}", id, firstName, lastName);
}

int person::get_id() const {
    return id;
}

std::string person::get_firstName() const {
    return firstName;
}

std::string person::get_lastName() const {
    return lastName;
}

std::string person::get_phone() const {
    return phone;
}

std::string person::getFullName() const {
    return firstName + " " + lastName;
}

void person::set_firstName(const std::string& newFirstName) {
    LOG_DEBUG("Person id={}: firstName changed from '{}' to '{}'", id, firstName, newFirstName);
    firstName = newFirstName;
}

void person::set_lastName(const std::string& newLastName) {
    LOG_DEBUG("Person id={}: lastName changed from '{}' to '{}'", id, lastName, newLastName);
    lastName = newLastName;
}

void person::set_phone(const std::string& newPhone) {
    LOG_DEBUG("Person id={}: phone changed from '{}' to '{}'", id, phone, newPhone);
    phone = newPhone;
}
