#ifndef JUDGE_H
#define JUDGE_H

#include "person.h"
#include <vector>
#include <string>

class judge : public person {
public:
    std::vector<std::string> specializations;

    judge() : person(0, "", "", "") {}
    judge(int id, std::string firstName, std::string lastName, std::string phone);
    judge(const judge& other);
    ~judge() override;

    void add_specialization(const std::string& breed);
    void remove_specialization(const std::string& breed);
    const std::vector<std::string>& get_specializations() const;
    void set_specializations(const std::vector<std::string>& specs);

    bool can_judge(const std::string& breed) const;

    void display_info() const override;
};

#endif // JUDGE_H
