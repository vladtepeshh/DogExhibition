#include "award.h"
#include "utils/logger.h"

award::award(int id, std::string name, std::string date, int judgeId)
        : id(id), name(std::move(name)), date(std::move(date)), judgeId(judgeId), dogId(0) {
    LOG_TRACE("Award created: id={}, name={}, date={}, judgeId={}",
              id, this->name, this->date, judgeId);
}

award::award(const award& other)
        : id(other.id), name(other.name), date(other.date), judgeId(other.judgeId),
          judgeName(other.judgeName), dogId(other.dogId), dogName(other.dogName), dogBreed(other.dogBreed) {
    LOG_TRACE("Award copy constructed: id={}", id);
}

award::~award() {
    LOG_TRACE("Award destroyed: id={}, name={}", id, name);
}

int award::get_id() const { return id; }
std::string award::get_name() const { return name; }
std::string award::get_date() const { return date; }
int award::get_judgeId() const { return judgeId; }
std::string award::get_judgeName() const { return judgeName; }
int award::get_dogId() const { return dogId; }
std::string award::get_dogName() const { return dogName; }
std::string award::get_dogBreed() const { return dogBreed; }

void award::set_name(const std::string& newName) {
    LOG_DEBUG("Award id={}: name changed from '{}' to '{}'", id, name, newName);
    name = newName;
}

void award::set_date(const std::string& newDate) {
    LOG_DEBUG("Award id={}: date changed from '{}' to '{}'", id, date, newDate);
    date = newDate;
}

void award::set_judgeId(int newJudgeId) {
    LOG_DEBUG("Award id={}: judgeId changed from {} to {}", id, judgeId, newJudgeId);
    judgeId = newJudgeId;
}

void award::set_judgeName(const std::string& newJudgeName) {
    judgeName = newJudgeName;
}

void award::set_dogId(int newDogId) {
    dogId = newDogId;
}

void award::set_dogName(const std::string& newDogName) {
    dogName = newDogName;
}

void award::set_dogBreed(const std::string& newDogBreed) {
    dogBreed = newDogBreed;
}
