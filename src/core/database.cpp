#include "database.h"
#include "exceptions.h"
#include <QSqlQuery>
#include <QSqlError>
#include <QSqlRecord>
#include <QVariant>
#include <QJsonDocument>
#include <QJsonArray>
#include <QJsonParseError>
#include <QMetaType>
#include <algorithm>


Database::Database() : connected(false) {
    LOG_DEBUG("Database object created");
}

Database::~Database() {
    LOG_DEBUG("Database object destroyed");
    disconnect();
}

bool Database::connect() {
    LOG_INFO("Attempting to connect to MySQL database via ODBC.. .");

    try {
        if (QSqlDatabase::contains("exhibition_connection")) {
            db = QSqlDatabase::database("exhibition_connection");
        } else {
            db = QSqlDatabase::addDatabase("QODBC", "exhibition_connection");
        }

        QString connectionString = QString(
                "DRIVER={MySQL ODBC 9.5 Unicode Driver};"
                "SERVER=%1;"
                "PORT=%2;"
                "DATABASE=%3;"
                "USER=%4;"
                "PASSWORD=%5;"
                "OPTION=3;"
                "CHARSET=utf8mb4;"
        ).arg(DB_HOST).arg(DB_PORT).arg(DB_NAME).arg(DB_USER).arg(DB_PASSWORD);

        db.setDatabaseName(connectionString);

        if (!db.open()) {
            std::string errorMsg = db.lastError().text().toStdString();
            LOG_ERROR("Failed to connect to database: {}", errorMsg);
            connected = false;
            throw DatabaseConnectionException(errorMsg);
        }

        connected = true;
        LOG_INFO("Successfully connected to MySQL database '{}' via ODBC", DB_NAME. toStdString());
        return true;
    }
    catch (const DatabaseException&) {
        throw;
    }
    catch (const std::exception& e) {
        LOG_ERROR("Exception while connecting to database: {}", e. what());
        connected = false;
        throw DatabaseConnectionException(e.what());
    }
}

void Database::disconnect() {
    if (connected && db.isOpen()) {
        LOG_INFO("Disconnecting from database...");
        db.close();
        connected = false;
        LOG_INFO("Disconnected from database");
    }
}

bool Database::isConnected() const {
    return connected && db.isOpen();
}

// ==================== DOGS ====================

std::vector<dog> Database::getAllDogs() {
    LOG_DEBUG("Fetching all dogs from database");

    if (!isConnected()) {
        throw DatabaseConnectionException();
    }

    std::vector<dog> dogs;

    {
        QSqlQuery query(db);
        QString sql = R"(
            SELECT d.dog_id, d.dog_name, d.dog_breed, d.dog_owner_id,
                   COALESCE(CONCAT(o.owner_first_name, ' ', o.owner_last_name), 'Unknown') AS owner_name
            FROM dogs d
            LEFT JOIN owners o ON d.dog_owner_id = o.owner_id
            ORDER BY d.dog_id
        )";

        if (!query.exec(sql)) {
            std::string error = query.lastError().text().toStdString();
            LOG_ERROR("Failed to fetch dogs: {}", error);
            throw DatabaseQueryException("SELECT dogs", error);
        }

        while (query.next()) {
            dog dog;
            dog.id = query.value("dog_id").toInt();
            dog.name = query.value("dog_name").toString().toStdString();
            dog.breed = query.value("dog_breed").toString().toStdString();
            dog.ownerId = query.value("dog_owner_id").toInt();
            dog.ownerName = query.value("owner_name").toString().toStdString();
            dogs.push_back(dog);
        }
        query.finish();
    }

    for (auto& dog : dogs) {
        QSqlQuery awardsQuery(db);
        awardsQuery.prepare(R"(
            SELECT a.award_id, a.award_name, a.award_date, a.award_judge_id,
                   COALESCE(CONCAT(j.judge_first_name, ' ', j. judge_last_name), 'Unknown') AS judge_name
            FROM awards a
            LEFT JOIN judges j ON a.award_judge_id = j.judge_id
            WHERE a.award_dog_id = :dog_id
            ORDER BY a.award_date DESC
        )");
        awardsQuery.bindValue(":dog_id", dog.id);

        if (awardsQuery.exec()) {
            while (awardsQuery.next()) {
                award award;
                award.id = awardsQuery.value("award_id").toInt();
                award.name = awardsQuery.value("award_name").toString().toStdString();
                award. date = awardsQuery.value("award_date").toString().toStdString();
                award.judgeId = awardsQuery.value("award_judge_id").toInt();
                award.judgeName = awardsQuery.value("judge_name").toString().toStdString();
                award.dogId = dog.id;
                dog.awards.push_back(award);
            }
        }
        awardsQuery.finish();
    }

    LOG_INFO("Retrieved {} dogs from database", dogs.size());
    return dogs;
}

dog Database::getDogById(int id) {
    LOG_DEBUG("Fetching dog by ID: {}", id);

    if (! isConnected()) {
        throw DatabaseConnectionException();
    }

    dog dog;
    bool found = false;

    {
        QSqlQuery query(db);
        query.prepare(R"(
            SELECT d.dog_id, d. dog_name, d. dog_breed, d. dog_owner_id,
                   COALESCE(CONCAT(o.owner_first_name, ' ', o.owner_last_name), 'Unknown') AS owner_name
            FROM dogs d
            LEFT JOIN owners o ON d.dog_owner_id = o.owner_id
            WHERE d.dog_id = ?
        )");
        query.addBindValue(id);

        if (! query.exec()) {
            std::string error = query.lastError().text().toStdString();
            LOG_ERROR("Failed to fetch dog by ID: {}", error);
            query.finish();
            throw DatabaseQueryException("SELECT dog by ID", error);
        }

        if (query.next()) {
            found = true;
            dog. id = query.value("dog_id").toInt();
            dog.name = query. value("dog_name").toString().toStdString();
            dog.breed = query.value("dog_breed").toString().toStdString();
            dog. ownerId = query. value("dog_owner_id").toInt();
            dog.ownerName = query. value("owner_name").toString().toStdString();
        }
        query.finish();
    }

    if (!found) {
        LOG_WARN("dog not found with ID: {}", id);
        throw RecordNotFoundException("dog", id);
    }

    {
        QSqlQuery awardsQuery(db);
        awardsQuery.prepare(R"(
            SELECT a.award_id, a. award_name, a.award_date, a.award_judge_id,
                   COALESCE(CONCAT(j.judge_first_name, ' ', j.judge_last_name), 'Unknown') AS judge_name
            FROM awards a
            LEFT JOIN judges j ON a.award_judge_id = j. judge_id
            WHERE a.award_dog_id = ?
            ORDER BY a.award_date DESC
        )");
        awardsQuery.addBindValue(id);

        if (awardsQuery.exec()) {
            while (awardsQuery. next()) {
                award award;
                award.id = awardsQuery. value("award_id").toInt();
                award.name = awardsQuery.value("award_name").toString().toStdString();
                award.date = awardsQuery.value("award_date").toString().toStdString();
                award.judgeId = awardsQuery.value("award_judge_id").toInt();
                award.judgeName = awardsQuery.value("judge_name").toString().toStdString();
                award.dogId = id;
                dog.awards.push_back(award);
            }
        }
        awardsQuery.finish();
    }

    LOG_DEBUG("Found dog: id={}, name={}", dog.id, dog. name);
    return dog;
}

void Database::addDog(const std::string& name, const std::string& breed, int ownerId) {
    LOG_INFO("Adding new dog: {}, Breed: {}, owner ID: {}", name, breed, ownerId);

    if (!isConnected()) {
        throw DatabaseConnectionException();
    }

    if (name.empty()) {
        throw EmptyFieldException("dog name");
    }
    if (breed.empty()) {
        throw EmptyFieldException("Breed");
    }
    if (ownerId <= 0) {
        throw ValidationException("Invalid owner ID", "owner_id");
    }

    QSqlQuery query(db);
    query.prepare(R"(
        INSERT INTO dogs (dog_name, dog_breed, dog_owner_id)
        VALUES (?, ?, ?)
    )");
    query.addBindValue(QString::fromStdString(name));
    query.addBindValue(QString::fromStdString(breed));
    query.addBindValue(ownerId);

    if (!query.exec()) {
        std::string error = query.lastError().text().toStdString();
        LOG_ERROR("Failed to add dog: {}", error);
        query.finish();
        throw DatabaseQueryException("INSERT dog", error);
    }
    query.finish();

    LOG_INFO("dog '{}' successfully added to database", name);
}

void Database::updateDog(int id, const std::string& name, const std::string& breed, int ownerId) {
    LOG_INFO("Updating dog ID {}: Name: {}, Breed: {}, owner ID: {}", id, name, breed, ownerId);

    if (!isConnected()) {
        throw DatabaseConnectionException();
    }

    if (name.empty()) {
        throw EmptyFieldException("dog name");
    }
    if (breed.empty()) {
        throw EmptyFieldException("Breed");
    }

    QSqlQuery query(db);
    query.prepare(R"(
        UPDATE dogs
        SET dog_name = ?, dog_breed = ?, dog_owner_id = ?
        WHERE dog_id = ?
    )");
    query.addBindValue(QString::fromUtf8(name.c_str()));
    query.addBindValue(QString::fromUtf8(breed.c_str()));
    query.addBindValue(ownerId);
    query.addBindValue(id);

    if (!query.exec()) {
        std::string error = query.lastError().text().toStdString();
        LOG_ERROR("Failed to update dog: {}", error);
        query.finish();
        throw DatabaseQueryException("UPDATE dog", error);
    }

    if (query.numRowsAffected() == 0) {
        query.finish();
        throw RecordNotFoundException("dog", id);
    }
    query.finish();

    LOG_INFO("dog ID {} successfully updated", id);
}

void Database::deleteDog(int id) {
    LOG_WARN("Deleting dog ID:  {}", id);

    if (!isConnected()) {
        throw DatabaseConnectionException();
    }

    {
        QSqlQuery deleteAwardsQuery(db);
        deleteAwardsQuery.prepare("DELETE FROM awards WHERE award_dog_id = ? ");
        deleteAwardsQuery.addBindValue(id);
        deleteAwardsQuery.exec();
        deleteAwardsQuery.finish();
    }

    QSqlQuery query(db);
    query.prepare("DELETE FROM dogs WHERE dog_id = ?");
    query.addBindValue(id);

    if (!query.exec()) {
        std::string error = query.lastError().text().toStdString();
        LOG_ERROR("Failed to delete dog: {}", error);
        query.finish();
        throw DatabaseQueryException("DELETE dog", error);
    }

    if (query.numRowsAffected() == 0) {
        query.finish();
        throw RecordNotFoundException("dog", id);
    }
    query.finish();

    LOG_INFO("dog ID {} deleted successfully", id);
}

// ==================== OWNERS ====================

std::vector<owner> Database::getAllOwners() {
    LOG_DEBUG("Fetching all owners from database");

    if (!isConnected()) {
        throw DatabaseConnectionException();
    }

    std::vector<owner> owners;
    QSqlQuery query(db);
    QString sql = "SELECT owner_id, owner_first_name, owner_last_name, owner_phone, owner_address FROM owners ORDER BY owner_last_name, owner_first_name";

    if (!query.exec(sql)) {
        std::string error = query.lastError().text().toStdString();
        LOG_ERROR("Failed to fetch owners: {}", error);
        query.finish();
        throw DatabaseQueryException("SELECT owners", error);
    }

    while (query. next()) {
        owner owner;
        owner.id = query. value("owner_id").toInt();
        owner.firstName = query.value("owner_first_name").toString().toStdString();
        owner.lastName = query. value("owner_last_name").toString().toStdString();
        owner.phone = query.value("owner_phone").toString().toStdString();
        owner.address = query.value("owner_address").toString().toStdString();
        owners.push_back(owner);
    }
    query.finish();

    LOG_INFO("Retrieved {} owners from database", owners.size());
    return owners;
}

owner Database::getOwnerById(int id) {
    LOG_DEBUG("Fetching owner by ID: {}", id);

    if (!isConnected()) {
        throw DatabaseConnectionException();
    }

    owner owner;
    QSqlQuery query(db);
    query.prepare("SELECT owner_id, owner_first_name, owner_last_name, owner_phone, owner_address FROM owners WHERE owner_id = ? ");
    query.addBindValue(id);

    if (!query.exec()) {
        std::string error = query.lastError().text().toStdString();
        LOG_ERROR("Failed to fetch owner: {}", error);
        query.finish();
        throw DatabaseQueryException("SELECT owner by ID", error);
    }

    if (! query.next()) {
        LOG_WARN("owner not found with ID: {}", id);
        query.finish();
        throw RecordNotFoundException("owner", id);
    }

    owner.id = query.value("owner_id").toInt();
    owner.firstName = query.value("owner_first_name").toString().toStdString();
    owner.lastName = query.value("owner_last_name").toString().toStdString();
    owner.phone = query. value("owner_phone").toString().toStdString();
    owner.address = query.value("owner_address").toString().toStdString();
    query.finish();

    LOG_DEBUG("Found owner: id={}, name={} {}", owner.id, owner.firstName, owner.lastName);
    return owner;
}

void Database::addOwner(const std::string& firstName, const std::string& lastName,
                        const std::string& phone, const std::string& address) {
    LOG_INFO("Adding new owner: {} {}", firstName, lastName);

    if (!isConnected()) {
        throw DatabaseConnectionException();
    }

    if (firstName.empty()) {
        throw EmptyFieldException("First name");
    }
    if (lastName. empty()) {
        throw EmptyFieldException("Last name");
    }

    if (!phone.empty() && isPhoneExists(phone, 0, 0)) {
        LOG_WARN("Phone number already exists: {}", phone);
        throw ValidationException("This phone number is already registered", "phone");
    }

    QSqlQuery query(db);
    query.prepare(R"(
        INSERT INTO owners (owner_first_name, owner_last_name, owner_phone, owner_address)
        VALUES (?, ?, ?, ?)
    )");
    query.addBindValue(QString::fromUtf8(firstName. c_str()));
    query.addBindValue(QString::fromUtf8(lastName.c_str()));
    query.addBindValue(QString:: fromUtf8(phone.c_str()));
    query.addBindValue(QString::fromUtf8(address.c_str()));

    if (!query.exec()) {
        std:: string error = query. lastError().text().toStdString();
        LOG_ERROR("Failed to add owner: {}", error);
        query.finish();
        throw DatabaseQueryException("INSERT owner", error);
    }
    query.finish();

    LOG_INFO("owner '{} {}' successfully added", firstName, lastName);
}

void Database::updateOwner(int id, const std::string& firstName, const std::string& lastName,
                           const std::string& phone, const std::string& address) {
    LOG_INFO("Updating owner ID {}: {} {}", id, firstName, lastName);

    if (!isConnected()) {
        throw DatabaseConnectionException();
    }

    if (firstName. empty()) {
        throw EmptyFieldException("First name");
    }
    if (lastName.empty()) {
        throw EmptyFieldException("Last name");
    }

    if (!phone.empty() && isPhoneExists(phone, id, 0)) {
        LOG_WARN("Phone number already exists: {}", phone);
        throw ValidationException("This phone number is already registered", "phone");
    }

    QSqlQuery query(db);
    query.prepare(R"(
        UPDATE owners
        SET owner_first_name = ?, owner_last_name = ?, owner_phone = ?, owner_address = ?
        WHERE owner_id = ?
    )");
    query.addBindValue(QString::fromUtf8(firstName.c_str()));
    query.addBindValue(QString::fromUtf8(lastName.c_str()));
    query.addBindValue(QString::fromUtf8(phone. c_str()));
    query.addBindValue(QString::fromUtf8(address.c_str()));
    query.addBindValue(id);

    if (!query.exec()) {
        std::string error = query.lastError().text().toStdString();
        LOG_ERROR("Failed to update owner: {}", error);
        query.finish();
        throw DatabaseQueryException("UPDATE owner", error);
    }

    if (query.numRowsAffected() == 0) {
        query.finish();
        throw RecordNotFoundException("owner", id);
    }
    query. finish();

    LOG_INFO("owner ID {} successfully updated", id);
}

void Database::deleteOwner(int id) {
    LOG_WARN("Deleting owner ID: {}", id);

    if (!isConnected()) {
        throw DatabaseConnectionException();
    }

    {
        QSqlQuery checkQuery(db);
        checkQuery. prepare("SELECT COUNT(*) FROM dogs WHERE dog_owner_id = ?");
        checkQuery.addBindValue(id);
        if (checkQuery.exec() && checkQuery.next() && checkQuery.value(0).toInt() > 0) {
            int count = checkQuery.value(0).toInt();
            checkQuery.finish();
            LOG_WARN("Cannot delete owner ID {} - has {} dogs", id, count);
            throw DependencyException("dog", count);
        }
        checkQuery.finish();
    }

    QSqlQuery query(db);
    query.prepare("DELETE FROM owners WHERE owner_id = ?");
    query.addBindValue(id);

    if (!query.exec()) {
        std::string error = query.lastError().text().toStdString();
        LOG_ERROR("Failed to delete owner:  {}", error);
        query.finish();
        throw DatabaseQueryException("DELETE owner", error);
    }

    if (query.numRowsAffected() == 0) {
        query.finish();
        throw RecordNotFoundException("owner", id);
    }
    query.finish();

    LOG_INFO("owner ID {} deleted successfully", id);
}

// ==================== JUDGES ====================

std::vector<judge> Database::getAllJudges() {
    LOG_DEBUG("Fetching all judges from database");

    if (!isConnected()) {
        throw DatabaseConnectionException();
    }

    std::vector<judge> judges;
    QSqlQuery query(db);
    QString sql = "SELECT judge_id, judge_first_name, judge_last_name, judge_phone, judge_specializations FROM judges ORDER BY judge_last_name, judge_first_name";

    if (!query.exec(sql)) {
        std::string error = query.lastError().text().toStdString();
        LOG_ERROR("Failed to fetch judges: {}", error);
        query.finish();
        throw DatabaseQueryException("SELECT judges", error);
    }

    while (query. next()) {
        judge judge;
        judge.id = query. value("judge_id").toInt();
        judge.firstName = query.value("judge_first_name").toString().toStdString();
        judge.lastName = query. value("judge_last_name").toString().toStdString();
        judge.phone = query.value("judge_phone").toString().toStdString();
        judge.specializations = parseJsonArray(query.value("judge_specializations").toString());
        judges.push_back(judge);
    }
    query.finish();

    LOG_INFO("Retrieved {} judges from database", judges.size());
    return judges;
}

judge Database::getJudgeById(int id) {
    LOG_DEBUG("Fetching judge by ID: {}", id);

    if (!isConnected()) {
        throw DatabaseConnectionException();
    }

    judge judge;
    QSqlQuery query(db);
    query.prepare("SELECT judge_id, judge_first_name, judge_last_name, judge_phone, judge_specializations FROM judges WHERE judge_id = ?");
    query.addBindValue(id);

    if (!query.exec()) {
        std::string error = query.lastError().text().toStdString();
        LOG_ERROR("Failed to fetch judge: {}", error);
        query.finish();
        throw DatabaseQueryException("SELECT judge by ID", error);
    }

    if (!query.next()) {
        LOG_WARN("judge not found with ID: {}", id);
        query.finish();
        throw RecordNotFoundException("judge", id);
    }

    judge.id = query.value("judge_id").toInt();
    judge.firstName = query.value("judge_first_name").toString().toStdString();
    judge.lastName = query.value("judge_last_name").toString().toStdString();
    judge.phone = query.value("judge_phone").toString().toStdString();
    judge.specializations = parseJsonArray(query.value("judge_specializations").toString());
    query.finish();

    LOG_DEBUG("Found judge: id={}, name={} {}", judge.id, judge.firstName, judge.lastName);
    return judge;
}

void Database::addJudge(const std::string& firstName, const std::string& lastName,
                        const std::string& phone, const std::vector<std::string>& specializations) {
    LOG_INFO("Adding new judge: {} {}", firstName, lastName);

    if (! isConnected()) {
        throw DatabaseConnectionException();
    }

    if (firstName.empty()) {
        throw EmptyFieldException("First name");
    }
    if (lastName. empty()) {
        throw EmptyFieldException("Last name");
    }

    if (!phone.empty() && isPhoneExists(phone, 0, 0)) {
        LOG_WARN("Phone number already exists: {}", phone);
        throw ValidationException("This phone number is already registered", "phone");
    }

    QString jsonSpecs = toJsonArray(specializations);
    LOG_DEBUG("Specializations JSON: {}", jsonSpecs.toStdString());

    QSqlQuery query(db);

    QString sql = QString(
            "INSERT INTO judges (judge_first_name, judge_last_name, judge_phone, judge_specializations) "
            "VALUES ('%1', '%2', '%3', '%4')"
    ).arg(QString::fromStdString(firstName).replace("'", "''"))
            .arg(QString:: fromStdString(lastName).replace("'", "''"))
            .arg(QString::fromStdString(phone).replace("'", "''"))
            .arg(jsonSpecs. replace("'", "''"));

    LOG_DEBUG("SQL:  {}", sql.toStdString());

    if (!query. exec(sql)) {
        std::string error = query.lastError().text().toStdString();
        LOG_ERROR("Failed to add judge: {}", error);
        query.finish();
        throw DatabaseQueryException("INSERT judge", error);
    }
    query.finish();

    LOG_INFO("judge '{} {}' successfully added with {} specializations",
             firstName, lastName, specializations.size());
}

void Database::updateJudge(int id, const std::string& firstName, const std::string& lastName,
                           const std::string& phone, const std::vector<std::string>& specializations) {
    LOG_INFO("Updating judge ID {}: {} {}", id, firstName, lastName);

    if (!isConnected()) {
        throw DatabaseConnectionException();
    }

    if (firstName. empty()) {
        throw EmptyFieldException("First name");
    }
    if (lastName.empty()) {
        throw EmptyFieldException("Last name");
    }

    if (!phone. empty() && isPhoneExists(phone, 0, id)) {
        LOG_WARN("Phone number already exists: {}", phone);
        throw ValidationException("This phone number is already registered", "phone");
    }

    QString jsonSpecs = toJsonArray(specializations);
    LOG_DEBUG("Specializations JSON: {}", jsonSpecs.toStdString());

    QSqlQuery query(db);

    QString sql = QString(
            "UPDATE judges SET "
            "judge_first_name = '%1', "
            "judge_last_name = '%2', "
            "judge_phone = '%3', "
            "judge_specializations = '%4' "
            "WHERE judge_id = %5"
    ).arg(QString::fromStdString(firstName).replace("'", "''"))
            .arg(QString::fromStdString(lastName).replace("'", "''"))
            .arg(QString::fromStdString(phone).replace("'", "''"))
            .arg(jsonSpecs.replace("'", "''"))
            .arg(id);

    LOG_DEBUG("SQL: {}", sql.toStdString());

    if (!query.exec(sql)) {
        std::string error = query.lastError().text().toStdString();
        LOG_ERROR("Failed to update judge: {}", error);
        query.finish();
        throw DatabaseQueryException("UPDATE judge", error);
    }

    if (query.numRowsAffected() == 0) {
        query.finish();
        throw RecordNotFoundException("judge", id);
    }
    query.finish();

    LOG_INFO("judge ID {} successfully updated", id);
}

void Database::deleteJudge(int id) {
    LOG_WARN("Deleting judge ID: {}", id);

    if (!isConnected()) {
        throw DatabaseConnectionException();
    }

    {
        QSqlQuery checkQuery(db);
        checkQuery.prepare("SELECT COUNT(*) FROM awards WHERE award_judge_id = ?");
        checkQuery.addBindValue(id);
        if (checkQuery.exec() && checkQuery.next() && checkQuery.value(0).toInt() > 0) {
            int count = checkQuery.value(0).toInt();
            checkQuery.finish();
            LOG_WARN("Cannot delete judge ID {} - has {} associated awards", id, count);
            throw DependencyException("award", count);
        }
        checkQuery.finish();
    }

    QSqlQuery query(db);
    query.prepare("DELETE FROM judges WHERE judge_id = ?");
    query.addBindValue(id);

    if (!query.exec()) {
        std::string error = query.lastError().text().toStdString();
        LOG_ERROR("Failed to delete judge: {}", error);
        query.finish();
        throw DatabaseQueryException("DELETE judge", error);
    }

    if (query.numRowsAffected() == 0) {
        query.finish();
        throw RecordNotFoundException("judge", id);
    }
    query.finish();

    LOG_INFO("judge ID {} deleted successfully", id);
}

// ==================== AWARDS ====================

std::vector<award> Database::getAllAwards() {
    LOG_DEBUG("Fetching all awards from database");

    if (!isConnected()) {
        throw DatabaseConnectionException();
    }

    std::vector<award> awards;
    QSqlQuery query(db);
    QString sql = R"(
        SELECT a.award_id, a.award_name, a.award_date, a.award_judge_id, a.award_dog_id,
               COALESCE(CONCAT(j.judge_first_name, ' ', j.judge_last_name), 'Unknown') AS judge_name,
               COALESCE(d.dog_name, 'Unknown') AS dog_name,
               COALESCE(d.dog_breed, '') AS dog_breed
        FROM awards a
        LEFT JOIN judges j ON a.award_judge_id = j.judge_id
        LEFT JOIN dogs d ON a.award_dog_id = d.dog_id
        ORDER BY a.award_date DESC, a.award_id
    )";

    if (!query.exec(sql)) {
        std::string error = query.lastError().text().toStdString();
        LOG_ERROR("Failed to fetch awards: {}", error);
        query.finish();
        throw DatabaseQueryException("SELECT awards", error);
    }

    while (query.next()) {
        award award;
        award.id = query.value("award_id").toInt();
        award.name = query.value("award_name").toString().toStdString();
        award.date = query.value("award_date").toString().toStdString();
        award.judgeId = query. value("award_judge_id").toInt();
        award.judgeName = query.value("judge_name").toString().toStdString();
        award.dogId = query.value("award_dog_id").toInt();
        award.dogName = query.value("dog_name").toString().toStdString();
        award.dogBreed = query.value("dog_breed").toString().toStdString();
        awards.push_back(award);
    }
    query.finish();

    LOG_INFO("Retrieved {} awards from database", awards.size());
    return awards;
}

award Database::getAwardById(int id) {
    LOG_DEBUG("Fetching award by ID: {}", id);

    if (!isConnected()) {
        throw DatabaseConnectionException();
    }

    award award;
    QSqlQuery query(db);
    query.prepare(R"(
        SELECT a.award_id, a.award_name, a.award_date, a.award_judge_id, a.award_dog_id,
               COALESCE(CONCAT(j.judge_first_name, ' ', j.judge_last_name), 'Unknown') AS judge_name,
               COALESCE(d.dog_name, 'Unknown') AS dog_name,
               COALESCE(d.dog_breed, '') AS dog_breed
        FROM awards a
        LEFT JOIN judges j ON a.award_judge_id = j.judge_id
        LEFT JOIN dogs d ON a. award_dog_id = d. dog_id
        WHERE a. award_id = ?
    )");
    query.addBindValue(id);

    if (!query.exec()) {
        std::string error = query.lastError().text().toStdString();
        LOG_ERROR("Failed to fetch award: {}", error);
        query.finish();
        throw DatabaseQueryException("SELECT award by ID", error);
    }

    if (!query.next()) {
        LOG_WARN("award not found with ID: {}", id);
        query.finish();
        throw RecordNotFoundException("award", id);
    }

    award.id = query.value("award_id").toInt();
    award.name = query.value("award_name").toString().toStdString();
    award.date = query.value("award_date").toString().toStdString();
    award.judgeId = query. value("award_judge_id").toInt();
    award.judgeName = query.value("judge_name").toString().toStdString();
    award.dogId = query.value("award_dog_id").toInt();
    award.dogName = query.value("dog_name").toString().toStdString();
    award.dogBreed = query.value("dog_breed").toString().toStdString();
    query.finish();

    LOG_DEBUG("Found award: id={}, name={}", award.id, award.name);
    return award;
}

void Database::addAward(const std::string& name, const std::string& date, int judgeId, int dogId) {
    LOG_INFO("Adding new award: {}, Date: {}, judge ID: {}, dog ID:  {}", name, date, judgeId, dogId);

    if (!isConnected()) {
        throw DatabaseConnectionException();
    }

    if (name.empty()) {
        throw EmptyFieldException("award name");
    }
    if (date.empty()) {
        throw EmptyFieldException("award date");
    }

    QSqlQuery query(db);
    query.prepare(R"(
        INSERT INTO awards (award_name, award_date, award_judge_id, award_dog_id)
        VALUES (?, ?, ?, ?)
    )");
    query.addBindValue(QString::fromUtf8(name. c_str()));
    query.addBindValue(QString::fromStdString(date));
    query.addBindValue(judgeId);
    query.addBindValue(dogId);

    if (!query.exec()) {
        std::string error = query.lastError().text().toStdString();
        LOG_ERROR("Failed to add award: {}", error);
        query.finish();
        throw DatabaseQueryException("INSERT award", error);
    }
    query.finish();

    LOG_INFO("award '{}' successfully added", name);
}

void Database::updateAward(int id, const std::string& name, const std:: string& date, int judgeId, int dogId) {
    LOG_INFO("Updating award ID {}", id);

    if (!isConnected()) {
        throw DatabaseConnectionException();
    }

    if (name.empty()) {
        throw EmptyFieldException("award name");
    }
    if (date.empty()) {
        throw EmptyFieldException("award date");
    }

    QSqlQuery query(db);
    query.prepare(R"(
        UPDATE awards
        SET award_name = ?, award_date = ?, award_judge_id = ?, award_dog_id = ?
        WHERE award_id = ?
    )");
    query.addBindValue(QString::fromUtf8(name.c_str()));
    query.addBindValue(QString::fromStdString(date));
    query.addBindValue(judgeId);
    query.addBindValue(dogId);
    query.addBindValue(id);

    if (!query.exec()) {
        std::string error = query.lastError().text().toStdString();
        LOG_ERROR("Failed to update award: {}", error);
        query.finish();
        throw DatabaseQueryException("UPDATE award", error);
    }

    if (query.numRowsAffected() == 0) {
        query.finish();
        throw RecordNotFoundException("award", id);
    }
    query.finish();

    LOG_INFO("award ID {} successfully updated", id);
}

void Database::deleteAward(int id) {
    LOG_WARN("Deleting award ID:  {}", id);

    if (!isConnected()) {
        throw DatabaseConnectionException();
    }

    QSqlQuery query(db);
    query.prepare("DELETE FROM awards WHERE award_id = ? ");
    query.addBindValue(id);

    if (!query.exec()) {
        std::string error = query.lastError().text().toStdString();
        LOG_ERROR("Failed to delete award: {}", error);
        query.finish();
        throw DatabaseQueryException("DELETE award", error);
    }

    if (query.numRowsAffected() == 0) {
        query.finish();
        throw RecordNotFoundException("award", id);
    }
    query.finish();

    LOG_INFO("award ID {} deleted successfully", id);
}

bool Database::isPhoneExists(const std::string& phone, int excludeOwnerId, int excludeJudgeId) {
    LOG_DEBUG("Checking if phone exists: {}, excludeOwnerId:  {}, excludeJudgeId: {}",
              phone, excludeOwnerId, excludeJudgeId);

    if (!isConnected()) {
        return false;
    }

    QString phoneDigits;
    for (char c : phone) {
        if (std::isdigit(c)) {
            phoneDigits += c;
        }
    }

    if (phoneDigits. isEmpty() || phoneDigits. length() < 10) {
        return false;
    }

    QString compareDigits = phoneDigits.right(10);

    {
        QSqlQuery query(db);
        QString sql = R"(
            SELECT COUNT(*) FROM owners
            WHERE RIGHT(REPLACE(REPLACE(REPLACE(REPLACE(REPLACE(owner_phone, '-', ''), ' ', ''), '(', ''), ')', ''), '+', ''), 10) = ?
        )";

        if (excludeOwnerId > 0) {
            sql += " AND owner_id != ? ";
        }

        query. prepare(sql);
        query.addBindValue(compareDigits);
        if (excludeOwnerId > 0) {
            query.addBindValue(excludeOwnerId);
        }

        if (query. exec() && query.next()) {
            int count = query.value(0).toInt();
            query.finish();
            if (count > 0) {
                LOG_DEBUG("Phone found in owners table: {} existing records", count);
                return true;
            }
        }
        query.finish();
    }

    {
        QSqlQuery query(db);
        QString sql = R"(
            SELECT COUNT(*) FROM judges
            WHERE RIGHT(REPLACE(REPLACE(REPLACE(REPLACE(REPLACE(judge_phone, '-', ''), ' ', ''), '(', ''), ')', ''), '+', ''), 10) = ?
        )";

        if (excludeJudgeId > 0) {
            sql += " AND judge_id != ?";
        }

        query.prepare(sql);
        query.addBindValue(compareDigits);
        if (excludeJudgeId > 0) {
            query.addBindValue(excludeJudgeId);
        }

        if (query.exec() && query.next()) {
            int count = query.value(0).toInt();
            query.finish();
            if (count > 0) {
                LOG_DEBUG("Phone found in judges table: {} existing records", count);
                return true;
            }
        }
        query.finish();
    }

    return false;
}

// ==================== SEARCH METHODS ====================

std::vector<dog> Database::searchDogsByBreed(const std::string& breed) {
    LOG_DEBUG("Searching dogs by breed:  '{}'", breed);

    if (!isConnected()) {
        throw DatabaseConnectionException();
    }

    std::vector<dog> dogs;
    QSqlQuery query(db);
    query.prepare(R"(
        SELECT d.dog_id, d.dog_name, d.dog_breed, d. dog_owner_id,
               COALESCE(CONCAT(o.owner_first_name, ' ', o.owner_last_name), 'Unknown') AS owner_name
        FROM dogs d
        LEFT JOIN owners o ON d.dog_owner_id = o.owner_id
        WHERE LOWER(d.dog_breed) LIKE LOWER(?)
        ORDER BY d.dog_id
    )");
    query.addBindValue(QString::fromStdString("%" + breed + "%"));

    if (!query.exec()) {
        std::string error = query.lastError().text().toStdString();
        LOG_ERROR("Failed to search dogs by breed: {}", error);
        query.finish();
        throw DatabaseQueryException("SELECT dogs by breed", error);
    }

    while (query.next()) {
        dog dog;
        dog.id = query. value("dog_id").toInt();
        dog.name = query.value("dog_name").toString().toStdString();
        dog.breed = query.value("dog_breed").toString().toStdString();
        dog.ownerId = query.value("dog_owner_id").toInt();
        dog.ownerName = query.value("owner_name").toString().toStdString();
        dogs.push_back(dog);
    }
    query.finish();

    LOG_INFO("Found {} dogs matching breed '{}'", dogs. size(), breed);
    return dogs;
}

std::vector<dog> Database::searchDogsByOwner(int ownerId) {
    LOG_DEBUG("Searching dogs by owner ID: {}", ownerId);
    return getDogsByOwnerId(ownerId);
}

std::vector<judge> Database::searchJudgesBySpecialization(const std::string& breed) {
    LOG_DEBUG("Searching judges by specialization: '{}'", breed);

    if (!isConnected()) {
        throw DatabaseConnectionException();
    }

    std::vector<judge> result;
    auto allJudges = getAllJudges();

    std::string breedLower = breed;
    std::transform(breedLower.begin(), breedLower.end(), breedLower.begin(), ::tolower);

    for (const auto& judge : allJudges) {
        for (const auto& spec : judge.specializations) {
            std::string specLower = spec;
            std::transform(specLower.begin(), specLower.end(), specLower.begin(), ::tolower);

            if (specLower.find(breedLower) != std::string::npos ||
                breedLower.find(specLower) != std::string::npos) {
                result.push_back(judge);
                break;
            }
        }
    }

    LOG_INFO("Found {} judges with specialization matching '{}'", result.size(), breed);
    return result;
}

std::vector<judge> Database::searchJudgesByName(const std::string& name) {
    LOG_DEBUG("Searching judges by name: {}", name);

    std::vector<judge> judges;

    if (! isConnected()) {
        throw DatabaseConnectionException();
    }

    if (name.empty()) {
        return judges;
    }

    QSqlQuery query(db);
    QString searchPattern = QString("%%1%").arg(QString::fromStdString(name));

        query.prepare(R"(
            SELECT judge_id, judge_first_name, judge_last_name, judge_phone, judge_specializations
            FROM judges
            WHERE judge_first_name LIKE ?
               OR judge_last_name LIKE ?
               OR CONCAT(judge_first_name, ' ', judge_last_name) LIKE ?
            ORDER BY judge_last_name, judge_first_name
        )");
    query.addBindValue(searchPattern);
    query.addBindValue(searchPattern);
    query.addBindValue(searchPattern);

    if (!query.exec()) {
        std::string error = query.lastError().text().toStdString();
        LOG_ERROR("Failed to search judges by name: {}", error);
        query.finish();
        throw DatabaseQueryException("SELECT judges by name", error);
    }

    while (query.next()) {
        judge judge;
        judge.id = query.value("judge_id").toInt();
        judge.firstName = query. value("judge_first_name").toString().toStdString();
        judge.lastName = query.value("judge_last_name").toString().toStdString();
        judge.phone = query.value("judge_phone").toString().toStdString();
        judge.specializations = parseJsonArray(query.value("judge_specializations").toString());
        judges.push_back(judge);
    }
    query.finish();

    LOG_DEBUG("Found {} judges matching name '{}'", judges.size(), name);
    return judges;
}

std::vector<dog> Database::getDogsWithAwards() {
    LOG_DEBUG("Fetching dogs with awards");

    if (!isConnected()) {
        throw DatabaseConnectionException();
    }

    std::vector<dog> dogs;
    QSqlQuery query(db);
    QString sql = R"(
        SELECT DISTINCT d.dog_id, d.dog_name, d.dog_breed, d.dog_owner_id,
               COALESCE(CONCAT(o.owner_first_name, ' ', o.owner_last_name), 'Unknown') AS owner_name
        FROM dogs d
        LEFT JOIN owners o ON d.dog_owner_id = o.owner_id
        INNER JOIN awards a ON d.dog_id = a.award_dog_id
        ORDER BY d.dog_id
    )";

    if (!query.exec(sql)) {
        std::string error = query.lastError().text().toStdString();
        LOG_ERROR("Failed to fetch dogs with awards: {}", error);
        query.finish();
        throw DatabaseQueryException("SELECT dogs with awards", error);
    }

    while (query.next()) {
        dog dog;
        dog.id = query.value("dog_id").toInt();
        dog.name = query.value("dog_name").toString().toStdString();
        dog.breed = query.value("dog_breed").toString().toStdString();
        dog.ownerId = query.value("dog_owner_id").toInt();
        dog.ownerName = query. value("owner_name").toString().toStdString();
        dogs.push_back(dog);
    }
    query.finish();

    for (auto& dog : dogs) {
        QSqlQuery awardsQuery(db);
        awardsQuery.prepare(R"(
            SELECT a.award_id, a.award_name, a.award_date, a.award_judge_id,
                   COALESCE(CONCAT(j.judge_first_name, ' ', j.judge_last_name), 'Unknown') AS judge_name
            FROM awards a
            LEFT JOIN judges j ON a.award_judge_id = j.judge_id
            WHERE a.award_dog_id = ?
        )");
        awardsQuery.addBindValue(dog.id);

        if (awardsQuery.exec()) {
            while (awardsQuery.next()) {
                award award;
                award.id = awardsQuery.value("award_id").toInt();
                award. name = awardsQuery.value("award_name").toString().toStdString();
                award.date = awardsQuery.value("award_date").toString().toStdString();
                award.judgeId = awardsQuery.value("award_judge_id").toInt();
                award.judgeName = awardsQuery.value("judge_name").toString().toStdString();
                award.dogId = dog.id;
                dog.awards.push_back(award);
            }
        }
        awardsQuery.finish();
    }

    LOG_INFO("Found {} dogs with awards", dogs.size());
    return dogs;
}

std::vector<owner> Database::searchOwnersByDogBreed(const std::string& breed) {
    LOG_DEBUG("Searching owners by dog breed: '{}'", breed);

    if (!isConnected()) {
        throw DatabaseConnectionException();
    }

    std::vector<owner> owners;
    QSqlQuery query(db);
    query.prepare(R"(
        SELECT DISTINCT o.owner_id, o.owner_first_name, o.owner_last_name,
               o.owner_phone, o.owner_address
        FROM owners o
        INNER JOIN dogs d ON o.owner_id = d.dog_owner_id
        WHERE d.dog_breed LIKE ?
        ORDER BY o.owner_last_name, o.owner_first_name
    )");
    query.addBindValue(QString:: fromStdString("%" + breed + "%"));

    if (!query.exec()) {
        std::string error = query.lastError().text().toStdString();
        LOG_ERROR("Failed to search owners by dog breed: {}", error);
        query.finish();
        throw DatabaseQueryException("SELECT owners by dog breed", error);
    }

    while (query.next()) {
        owner owner;
        owner.id = query.value("owner_id").toInt();
        owner.firstName = query.value("owner_first_name").toString().toStdString();
        owner.lastName = query.value("owner_last_name").toString().toStdString();
        owner.phone = query.value("owner_phone").toString().toStdString();
        owner.address = query.value("owner_address").toString().toStdString();
        owners.push_back(owner);
    }
    query.finish();

    LOG_INFO("Found {} owners with dogs of breed '{}'", owners.size(), breed);
    return owners;
}

// ==================== HELPER METHODS ====================

std::vector<std::string> Database::getAllBreeds() {
    LOG_DEBUG("Fetching all unique breeds from database");

    std::vector<std::string> breeds;

    if (!isConnected()) {
        return breeds;
    }

    QSqlQuery query(db);
    QString sql = "SELECT DISTINCT dog_breed FROM dogs WHERE dog_breed IS NOT NULL AND dog_breed != '' ORDER BY dog_breed";

    if (!query.exec(sql)) {
        LOG_WARN("Failed to fetch breeds:  {}", query.lastError().text().toStdString());
        query.finish();
        return breeds;
    }

    while (query.next()) {
        std::string breed = query.value(0).toString().toStdString();
        if (!breed.empty()) {
            breeds.push_back(breed);
        }
    }
    query.finish();

    LOG_DEBUG("Found {} unique breeds", breeds.size());
    return breeds;
}

//std::vector<award> Database::getAwardsByDogId(int dogId) {
//    LOG_TRACE("Fetching awards for dog ID: {}", dogId);
//
//    std::vector<award> awards;
//
//    if (!isConnected()) {
//        return awards;
//    }
//
//    QSqlQuery query(db);
//    query.prepare(R"(
//        SELECT a. award_id, a.award_name, a.award_date, a.award_judge_id,
//               COALESCE(CONCAT(j.judge_first_name, ' ', j.judge_last_name), 'Unknown') AS judge_name
//        FROM awards a
//        LEFT JOIN judges j ON a.award_judge_id = j.judge_id
//        WHERE a.award_dog_id = ?
//        ORDER BY a.award_date DESC
//    )");
//    query.addBindValue(dogId);
//
//    if (!query.exec()) {
//        LOG_WARN("Failed to fetch awards for dog {}: {}", dogId, query. lastError().text().toStdString());
//        query.finish();
//        return awards;
//    }
//
//    while (query.next()) {
//        award award;
//        award.id = query.value("award_id").toInt();
//        award.name = query.value("award_name").toString().toStdString();
//        award.date = query.value("award_date").toString().toStdString();
//        award.judgeId = query.value("award_judge_id").toInt();
//        award.judgeName = query.value("judge_name").toString().toStdString();
//        award.dogId = dogId;
//        awards.push_back(award);
//    }
//    query.finish();
//
//    LOG_TRACE("Found {} awards for dog ID {}", awards.size(), dogId);
//    return awards;
//}

std::vector<dog> Database::getDogsByOwnerId(int ownerId) {
    LOG_DEBUG("Fetching dogs for owner ID: {}", ownerId);

    if (!isConnected()) {
        throw DatabaseConnectionException();
    }

    std::vector<dog> dogs;
    QSqlQuery query(db);
    query.prepare(R"(
        SELECT d.dog_id, d.dog_name, d.dog_breed, d.dog_owner_id,
               COALESCE(CONCAT(o.owner_first_name, ' ', o.owner_last_name), 'Unknown') AS owner_name
        FROM dogs d
        LEFT JOIN owners o ON d.dog_owner_id = o.owner_id
        WHERE d.dog_owner_id = ?
        ORDER BY d.dog_name
    )");
    query.addBindValue(ownerId);

    if (!query.exec()) {
        std::string error = query.lastError().text().toStdString();
        LOG_ERROR("Failed to fetch dogs for owner {}: {}", ownerId, error);
        query.finish();
        throw DatabaseQueryException("SELECT dogs by owner", error);
    }

    while (query.next()) {
        dog dog;
        dog.id = query.value("dog_id").toInt();
        dog.name = query.value("dog_name").toString().toStdString();
        dog.breed = query.value("dog_breed").toString().toStdString();
        dog.ownerId = query.value("dog_owner_id").toInt();
        dog.ownerName = query.value("owner_name").toString().toStdString();
        dogs.push_back(dog);
    }
    query.finish();

    for (auto& dog : dogs) {
        QSqlQuery awardsQuery(db);
        awardsQuery.prepare(R"(
            SELECT a.award_id, a.award_name, a.award_date, a.award_judge_id,
                   COALESCE(CONCAT(j.judge_first_name, ' ', j.judge_last_name), 'Unknown') AS judge_name
            FROM awards a
            LEFT JOIN judges j ON a. award_judge_id = j. judge_id
            WHERE a. award_dog_id = ?
        )");
        awardsQuery.addBindValue(dog.id);

        if (awardsQuery.exec()) {
            while (awardsQuery.next()) {
                award award;
                award.id = awardsQuery. value("award_id").toInt();
                award.name = awardsQuery.value("award_name").toString().toStdString();
                award.date = awardsQuery.value("award_date").toString().toStdString();
                award.judgeId = awardsQuery.value("award_judge_id").toInt();
                award.judgeName = awardsQuery.value("judge_name").toString().toStdString();
                award.dogId = dog.id;
                dog.awards.push_back(award);
            }
        }
        awardsQuery.finish();
    }

    LOG_INFO("Found {} dogs for owner ID {}", dogs.size(), ownerId);
    return dogs;
}

//bool Database::canJudgeBreed(int judgeId, const std::string& breed) {
//    LOG_TRACE("Checking if judge {} can judge breed '{}'", judgeId, breed);
//
//    try {
//        judge judge = getJudgeById(judgeId);
//
//        std::string breedLower = breed;
//        std::transform(breedLower.begin(), breedLower.end(), breedLower.begin(), ::tolower);
//
//        for (const auto& spec : judge. specializations) {
//            std:: string specLower = spec;
//            std::transform(specLower.begin(), specLower.end(), specLower.begin(), ::tolower);
//
//            if (specLower == breedLower ||
//                breedLower.find(specLower) != std::string::npos ||
//                specLower.find(breedLower) != std::string::npos) {
//                return true;
//            }
//        }
//
//        return false;
//
//    } catch (...) {
//        return false;
//    }
//}
//
//std::string Database::getOwnerFullName(int ownerId) {
//    try {
//        owner owner = getOwnerById(ownerId);
//        return owner.getFullName();
//    } catch (...) {
//        return "Unknown";
//    }
//}
//
//std:: string Database::getJudgeFullName(int judgeId) {
//    try {
//        judge judge = getJudgeById(judgeId);
//        return judge.getFullName();
//    } catch (...) {
//        return "Unknown";
//    }
//}

// ==================== JSON HELPERS ====================

std::vector<std:: string> Database::parseJsonArray(const QString& jsonStr) {
    std::vector<std:: string> result;

    if (jsonStr.isEmpty() || jsonStr == "null" || jsonStr == "[]") {
        return result;
    }

    QString jsonData = jsonStr;

    if (jsonData.startsWith(QLatin1Char('"')) && jsonData.endsWith(QLatin1Char('"'))) {
        jsonData = jsonData. mid(1, jsonData.length() - 2);
    }

    jsonData. replace(QLatin1String("\\n"), QLatin1String(""));
    jsonData.replace(QLatin1String("\\r"), QLatin1String(""));
    jsonData.replace(QLatin1String("\\\""), QLatin1String("\""));

    if (jsonData.startsWith(QLatin1String("base64:"))) {
        int firstColon = jsonData. indexOf(QLatin1Char(':'));
        if (firstColon > 0) {
            int secondColon = jsonData.indexOf(QLatin1Char(': '), firstColon + 1);
            if (secondColon > 0) {
                QString base64Part = jsonData.mid(secondColon + 1);

                base64Part = base64Part.trimmed();
                base64Part.remove(QRegularExpression("[\\s\\n\\r]"));

                QByteArray decoded = QByteArray::fromBase64(base64Part.toLatin1());
                jsonData = QString::fromUtf8(decoded);

                LOG_DEBUG("Decoded from base64: {}", jsonData. toStdString());
            }
        }
    }

    QJsonParseError parseError;
    QJsonDocument doc = QJsonDocument::fromJson(jsonData.toUtf8(), &parseError);

    if (parseError.error != QJsonParseError:: NoError) {
        LOG_WARN("JSON parse error:  {} (offset: {})",
                 parseError.errorString().toStdString(),
                 parseError.offset);
        LOG_DEBUG("Problematic JSON: {}", jsonData.toStdString());
        return result;
    }

    if (doc.isArray()) {
        QJsonArray arr = doc.array();
        for (const QJsonValue& val : arr) {
            if (val. isString()) {
                result.push_back(val.toString().toStdString());
            }
        }
    }

    return result;
}

QString Database::toJsonArray(const std::vector<std::string>& vec) {
    if (vec.empty()) {
        return QStringLiteral("[]");
    }

    QJsonArray arr;
    for (const std::string& s : vec) {
        arr.append(QString::fromStdString(s));
    }

    QJsonDocument doc(arr);
    QByteArray jsonBytes = doc.toJson(QJsonDocument:: Compact);
    QString result = QString::fromUtf8(jsonBytes);

    LOG_DEBUG("Created JSON array: {}", result.toStdString());

    return result;
}

// ==================== STATISTICS METHODS ====================

//int Database:: getDogsCount() {
//    if (!isConnected()) return 0;
//
//    QSqlQuery query(db);
//    if (query.exec("SELECT COUNT(*) FROM dogs") && query.next()) {
//        int count = query.value(0).toInt();
//        query.finish();
//        return count;
//    }
//    query.finish();
//    return 0;
//}
//
//int Database::getOwnersCount() {
//    if (!isConnected()) return 0;
//
//    QSqlQuery query(db);
//    if (query.exec("SELECT COUNT(*) FROM owners") && query.next()) {
//        int count = query.value(0).toInt();
//        query.finish();
//        return count;
//    }
//    query. finish();
//    return 0;
//}
//
//int Database::getJudgesCount() {
//    if (!isConnected()) return 0;
//
//    QSqlQuery query(db);
//    if (query.exec("SELECT COUNT(*) FROM judges") && query.next()) {
//        int count = query.value(0).toInt();
//        query.finish();
//        return count;
//    }
//    query. finish();
//    return 0;
//}
//
//int Database::getAwardsCount() {
//    if (!isConnected()) return 0;
//
//    QSqlQuery query(db);
//    if (query.exec("SELECT COUNT(*) FROM awards") && query.next()) {
//        int count = query.value(0).toInt();
//        query.finish();
//        return count;
//    }
//    query. finish();
//    return 0;
//}