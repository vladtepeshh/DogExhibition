#include "owner.h"
#include "utils/logger.h"
#include <iostream>

owner::owner(int id, std::string firstName, std::string lastName, std::string phone, std::string address)
        : person(id, std::move(firstName), std::move(lastName), std::move(phone)), address(std::move(address)) {
    LOG_TRACE("Owner created: id={}, address={}", id, this->address);
}

owner::owner(const owner& other)
        : person(other), address(other.address) {
    LOG_TRACE("Owner copy constructed: id={}", get_id());
}

owner::~owner() {
    LOG_TRACE("Owner destroyed: id={}", get_id());
}

std::string owner::get_address() const {
    return address;
}

void owner::set_address(const std::string& newAddress) {
    LOG_DEBUG("Owner id={}: address changed from '{}' to '{}'", get_id(), address, newAddress);
    address = newAddress;
}

void owner::display_info() const {
    LOG_TRACE("Displaying owner info: id={}", get_id());
    std::cout << "Owner: " << getFullName() << ", Phone: " << phone << ", Address: " << address << std::endl;
}
