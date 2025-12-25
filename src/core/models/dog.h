#ifndef DOG_H
#define DOG_H

#include <string>
#include <vector>
#include "award.h"

class dog {
public:
    int id;
    std::string name;
    std::string breed;
    int ownerId;
    std::string ownerName;
    std::vector<award> awards;

    dog() : id(0), ownerId(0) {}
    dog(int id, std::string name, std::string breed, int ownerId);
    dog(const dog& other);
    ~dog();

    int get_id() const;
    std::string get_name() const;
    std::string get_breed() const;
    int get_ownerId() const;
    std::string get_ownerName() const;

    void set_name(const std::string& newName);
    void set_breed(const std::string& newBreed);
    void set_ownerId(int newOwnerId);
    void set_ownerName(const std::string& newOwnerName);

    void add_award(const award& a);
    const std::vector<award>& get_awards() const;
    bool has_awards() const;
    size_t awards_count() const;
    void clear_awards();

    friend void display_dog_info(const dog& d);
};

void display_dog_info(const dog& d);

#endif // DOG_H
