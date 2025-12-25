#include <QtTest/QtTest>
#include "core/database.h"
#include "core/exceptions.h"
#include "core/validation.h"
#include "core/models/person.h"
#include "core/models/owner.h"
#include "core/models/judge.h"
#include "core/models/dog.h"
#include "core/models/award.h"
#include "utils/logger.h"

class AllTests :  public QObject {
Q_OBJECT

private slots:
    void initTestCase() {
#ifdef _WIN32
        char* logLevel = nullptr;
        size_t len = 0;
        _dupenv_s(&logLevel, &len, "LOG_LEVEL");
#else
        const char* logLevel = std::getenv("LOG_LEVEL");
#endif

        Logger::getInstance().initialize("test_log_config.ini");

        if (logLevel) {
            std::string level(logLevel);
            if (level == "off") {
                Logger::getInstance().disable();
            } else {
                Logger::getInstance().setLevel(level);
            }
#ifdef _WIN32
            free(logLevel);
#endif
        }

        LOG_INFO("=== Starting All Tests ===");
    }

    void cleanupTestCase() {
        LOG_INFO("=== All Tests Completed ===");
        Logger::getInstance().flush();
    }

    void init() {}
    void cleanup() {}

    // ==================== STRUCTURE TESTS ====================

    void testDogStructure() {
        LOG_DEBUG("Testing Dog structure");

        dog dog;
        dog.id = 1;
        dog.name = "Rex";
        dog.breed = "German Shepherd";
        dog.ownerId = 1;
        dog.ownerName = "Ivan Petrov";

        QCOMPARE(dog.id, 1);
        QCOMPARE(dog.name, std::string("Rex"));
        QCOMPARE(dog.breed, std::string("German Shepherd"));
        QCOMPARE(dog.ownerId, 1);
        QCOMPARE(dog.ownerName, std:: string("Ivan Petrov"));
    }

    void testOwnerStructure() {
        LOG_DEBUG("Testing Owner structure");

        owner owner;
        owner.id = 1;
        owner.firstName = "Ivan";
        owner.lastName = "Petrov";
        owner.phone = "+7-123-456-7890";
        owner.address = "Moscow";

        QCOMPARE(owner.id, 1);
        QCOMPARE(owner.firstName, std::string("Ivan"));
        QCOMPARE(owner.lastName, std::string("Petrov"));
        QCOMPARE(owner.getFullName(), std::string("Ivan Petrov"));
    }

    void testJudgeStructure() {
        LOG_DEBUG("Testing Judge structure");

        judge judge;
        judge.id = 1;
        judge. firstName = "Alexander";
        judge. lastName = "Ivanov";
        judge.phone = "+7-987-654-3210";
        judge. specializations = {"German Shepherd", "Labrador"};

        QCOMPARE(judge. id, 1);
        QCOMPARE(judge.getFullName(), std::string("Alexander Ivanov"));
        QCOMPARE(judge.specializations. size(), static_cast<size_t>(2));
    }

    void testAwardStructure() {
        LOG_DEBUG("Testing Award structure");

        award award;
        award.id = 1;
        award.name = "Best in Show";
        award.date = "2024-10-01";
        award. judgeId = 1;
        award.dogId = 1;

        QCOMPARE(award.id, 1);
        QCOMPARE(award. name, std::string("Best in Show"));
        QCOMPARE(award.date, std::string("2024-10-01"));
    }

    // ==================== CLASS TESTS ====================

    void testDogClass() {
        LOG_DEBUG("Testing dog class");

        dog d(1, "Buddy", "Labrador", 1);

        QCOMPARE(d.get_id(), 1);
        QCOMPARE(d.get_name(), std::string("Buddy"));
        QCOMPARE(d.get_breed(), std::string("Labrador"));
        QVERIFY(! d.has_awards());

        d.set_name("Max");
        QCOMPARE(d. get_name(), std::string("Max"));

        award a(1, "Champion", "2024-01-01", 1);
        d.add_award(a);
        QVERIFY(d.has_awards());
        QCOMPARE(d. awards_count(), static_cast<size_t>(1));
    }

    void testOwnerClass() {
        LOG_DEBUG("Testing owner class");

        owner o(1, "John", "Doe", "+1-555-1234", "123 Main St");

        QCOMPARE(o.get_id(), 1);
        QCOMPARE(o.get_firstName(), std::string("John"));
        QCOMPARE(o.get_lastName(), std::string("Doe"));
        QCOMPARE(o.getFullName(), std::string("John Doe"));
        QCOMPARE(o.get_address(), std::string("123 Main St"));

        o.set_address("456 Oak Ave");
        QCOMPARE(o.get_address(), std::string("456 Oak Ave"));
    }

    void testJudgeClass() {
        LOG_DEBUG("Testing judge class");

        judge j(1, "Jane", "Smith", "+1-555-5678");

        QVERIFY(j.get_specializations().empty());

        j.add_specialization("Labrador");
        j.add_specialization("Poodle");
        QCOMPARE(j.get_specializations().size(), static_cast<size_t>(2));
        QVERIFY(j.can_judge("Labrador"));
        QVERIFY(!j.can_judge("Bulldog"));

        j.remove_specialization("Poodle");
        QVERIFY(!j.can_judge("Poodle"));
    }

    void testAwardClass() {
        LOG_DEBUG("Testing award class");

        award a(1, "Best in Show", "2024-01-15", 1);

        QCOMPARE(a.get_id(), 1);
        QCOMPARE(a.get_name(), std::string("Best in Show"));

        a.set_name("Champion");
        QCOMPARE(a. get_name(), std::string("Champion"));
    }

    // ==================== VALIDATION TESTS ====================

    void testValidateDogName_Valid() {
        LOG_DEBUG("Testing valid dog names");

        auto result = Validator::validateDogName("Rex");
        QVERIFY(result. isValid);

        result = Validator::validateDogName("Lady Di");
        QVERIFY(result. isValid);

        result = Validator:: validateDogName("K9");
        QVERIFY(result.isValid);
    }

    void testValidateDogName_Invalid() {
        LOG_DEBUG("Testing invalid dog names");

        auto result = Validator::validateDogName("");
        QVERIFY(!result.isValid);

        result = Validator::validateDogName(QString(100, 'A'));
        QVERIFY(!result. isValid);
    }

    void testValidateBreed_Valid() {
        LOG_DEBUG("Testing valid breeds");

        auto result = Validator::validateBreed("Labrador");
        QVERIFY(result.isValid);

        result = Validator::validateBreed("German Shepherd");
        QVERIFY(result.isValid);
    }

    void testValidateBreed_Invalid() {
        LOG_DEBUG("Testing invalid breeds");

        auto result = Validator::validateBreed("");
        QVERIFY(!result. isValid);

        result = Validator:: validateBreed("A");
        QVERIFY(!result. isValid);
    }

    void testValidatePhone_Valid() {
        LOG_DEBUG("Testing valid phone numbers");

        auto result = Validator::validatePhone("89001234567");
        QVERIFY(result.isValid);

        result = Validator::validatePhone("+79001234567");
        QVERIFY(result.isValid);

        result = Validator::validatePhone("8 900 123 45 67");
        QVERIFY(result.isValid);
    }

    void testValidatePhone_Invalid() {
        LOG_DEBUG("Testing invalid phone numbers");

        auto result = Validator::validatePhone("");
        QVERIFY(!result. isValid);

        result = Validator:: validatePhone("123");
        QVERIFY(!result. isValid);
    }

    void testValidateDate_Valid() {
        LOG_DEBUG("Testing valid dates");

        auto result = Validator::validateDate("2024-01-15");
        QVERIFY(result. isValid);

        result = Validator:: validateDate("2000-12-31");
        QVERIFY(result.isValid);
    }

    void testValidateDate_Invalid() {
        LOG_DEBUG("Testing invalid dates");

        auto result = Validator::validateDate("");
        QVERIFY(!result.isValid);

        result = Validator::validateDate("15-01-2024");
        QVERIFY(!result.isValid);

        result = Validator::validateDate("2024-13-01");
        QVERIFY(!result. isValid);
    }

    void testValidatePositiveId() {
        LOG_DEBUG("Testing positive ID validation");

        QVERIFY(Validator::validatePositiveId(1));
        QVERIFY(Validator::validatePositiveId(100));

        QVERIFY(!Validator::validatePositiveId(0));
        QVERIFY(!Validator::validatePositiveId(-1));
    }

    // ==================== EXCEPTION TESTS ====================

    void testExceptions() {
        LOG_DEBUG("Testing exceptions");

        try {
            throw EmptyFieldException("Name");
            QFAIL("Exception not thrown");
        } catch (const ValidationException& e) {
            QVERIFY(QString(e.what()).contains("Name"));
        }

        try {
            throw RecordNotFoundException("Dog", 123);
            QFAIL("Exception not thrown");
        } catch (const RecordNotFoundException& e) {
            QVERIFY(QString(e.what()).contains("123"));
            QCOMPARE(e.getId(), 123);
        }

        try {
            throw DependencyException("dog", 5);
            QFAIL("Exception not thrown");
        } catch (const DependencyException& e) {
            QCOMPARE(e.getCount(), 5);
        }
    }

    void testCopyConstructors() {
        LOG_DEBUG("Testing copy constructors");

        dog original(1, "Rex", "Shepherd", 1);
        original.add_award(award(1, "Champion", "2024-01-01", 1));

        dog copy(original);
        QCOMPARE(copy.get_id(), original.get_id());
        QCOMPARE(copy.get_name(), original.get_name());
        QCOMPARE(copy.awards_count(), original.awards_count());
    }
};

QTEST_MAIN(AllTests)
#include "all_tests.moc"