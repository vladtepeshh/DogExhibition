#ifndef OWNER_H
#define OWNER_H

#include "person.h"
#include <string>

class owner : public person {
public:
    std::string address;

    owner() : person(0, "", "", ""), address("") {}
    owner(int id, std::string firstName, std::string lastName, std::string phone, std::string address);
    owner(const owner& other);
    ~owner() override;

    std::string get_address() const;
    void set_address(const std::string& newAddress);

    void display_info() const override;
};

#endif // OWNER_H
