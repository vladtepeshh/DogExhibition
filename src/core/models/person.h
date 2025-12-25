#ifndef PERSON_H
#define PERSON_H

#include <string>

class person {
public:
    int id;
    std::string firstName;
    std::string lastName;
    std::string phone;

    person() : id(0) {}
    person(int id, std::string firstName, std::string lastName, std::string phone);
    person(const person& other);
    virtual ~person();

    int get_id() const;
    std::string get_firstName() const;
    std::string get_lastName() const;
    std::string get_phone() const;
    std::string getFullName() const;

    void set_firstName(const std::string& newFirstName);
    void set_lastName(const std::string& newLastName);
    void set_phone(const std::string& newPhone);

    virtual void display_info() const = 0;
};

#endif // PERSON_H
