#ifndef DATABASE_H
#define DATABASE_H

#include <string>
#include <vector>
#include <memory>
#include <algorithm>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QSqlError>
#include <QString>
#include "utils/logger.h"
#include "models/owner.h"
#include "models/judge.h"
#include "models/dog.h"
#include "models/award.h"

using Dog = dog;
using Owner = owner;
using Judge = judge;
using Award = award;

class Database {
public:
    Database();
    ~Database();

    // Connection
    bool connect();
    void disconnect();
    bool isConnected() const;

    // Dogs CRUD
    std::vector<dog> getAllDogs();
    dog getDogById(int id);
    void addDog(const std::string& name, const std::string& breed, int ownerId);
    void updateDog(int id, const std::string& name, const std::string& breed, int ownerId);
    void deleteDog(int id);

    // Owners CRUD
    std::vector<owner> getAllOwners();
    owner getOwnerById(int id);
    void addOwner(const std::string& firstName, const std::string& lastName,
                  const std::string& phone, const std::string& address);
    void updateOwner(int id, const std::string& firstName, const std::string& lastName,
                     const std::string& phone, const std::string& address);
    void deleteOwner(int id);

    // Judges CRUD
    std::vector<judge> getAllJudges();
    judge getJudgeById(int id);
    void addJudge(const std::string& firstName, const std::string& lastName,
                  const std::string& phone, const std::vector<std::string>& specializations);
    void updateJudge(int id, const std::string& firstName, const std::string& lastName,
                     const std::string& phone, const std::vector<std::string>& specializations);
    void deleteJudge(int id);

    // Awards CRUD
    std::vector<award> getAllAwards();
    award getAwardById(int id);
    void addAward(const std::string& name, const std::string& date, int judgeId, int dogId);
    void updateAward(int id, const std::string& name, const std::string& date, int judgeId, int dogId);
    void deleteAward(int id);

    // Search methods
    std::vector<dog> searchDogsByBreed(const std::string& breed);
    std::vector<dog> searchDogsByOwner(int ownerId);
    std::vector<judge> searchJudgesBySpecialization(const std::string& breed);
    std::vector<judge> searchJudgesByName(const std::string& name);
    std::vector<dog> getDogsWithAwards();
    std::vector<owner> searchOwnersByDogBreed(const std::string& breed);

    // Helper methods
    std::vector<std::string> getAllBreeds();
//    std::vector<award> getAwardsByDogId(int dogId);
    std::vector<dog> getDogsByOwnerId(int ownerId);
//    bool canJudgeBreed(int judgeId, const std::string& breed);
//    std::string getOwnerFullName(int ownerId);
//    std::string getJudgeFullName(int judgeId);

    // Phone uniqueness check
    bool isPhoneExists(const std::string& phone, int excludeOwnerId = 0, int excludeJudgeId = 0);

    // Statistics methods
//    int getDogsCount();
//    int getOwnersCount();
//    int getJudgesCount();
//    int getAwardsCount();

private:
    QSqlDatabase db;
    bool connected;

    const QString DB_HOST = "localhost";
    const int DB_PORT = 3306;
    const QString DB_NAME = "exhibition";
    const QString DB_USER = "root";
    const QString DB_PASSWORD = "123456789";

    std::vector<std::string> parseJsonArray(const QString& jsonStr);
    QString toJsonArray(const std:: vector<std::string>& vec);
};

#endif // DATABASE_H