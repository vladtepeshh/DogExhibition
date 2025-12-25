#ifndef AWARD_H
#define AWARD_H

#include <string>

class award {
public:
    int id;
    std::string name;
    std::string date;
    int judgeId;
    std::string judgeName;
    int dogId;
    std::string dogName;
    std::string dogBreed;

    award() : id(0), judgeId(0), dogId(0) {}
    award(int id, std::string name, std::string date, int judgeId);
    award(const award& other);
    ~award();

    int get_id() const;
    std::string get_name() const;
    std::string get_date() const;
    int get_judgeId() const;
    std::string get_judgeName() const;
    int get_dogId() const;
    std::string get_dogName() const;
    std::string get_dogBreed() const;

    void set_name(const std::string& newName);
    void set_date(const std::string& newDate);
    void set_judgeId(int newJudgeId);
    void set_judgeName(const std::string& newJudgeName);
    void set_dogId(int newDogId);
    void set_dogName(const std::string& newDogName);
    void set_dogBreed(const std::string& newDogBreed);
};

#endif // AWARD_H
