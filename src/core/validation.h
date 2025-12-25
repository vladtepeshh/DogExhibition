#ifndef VALIDATION_H
#define VALIDATION_H

#include <QString>
#include <QRegularExpression>
#include <vector>

struct ValidationResult {
    bool isValid;
    QString errorMessage;
    QString formattedValue;

    ValidationResult() : isValid(false) {}
    ValidationResult(bool valid, const QString& error = "", const QString& formatted = "")
            : isValid(valid), errorMessage(error), formattedValue(formatted) {}

    static ValidationResult success(const QString& formatted) {
        return ValidationResult(true, "", formatted);
    }

    static ValidationResult failure(const QString& error) {
        return ValidationResult(false, error, "");
    }
};

class Validator {
public:
    static const int MAX_DOG_NAME_LENGTH = 150;
    static const int MIN_DOG_NAME_LENGTH = 1;

    static const int MAX_BREED_LENGTH = 150;
    static const int MIN_BREED_LENGTH = 2;

    static const int MAX_NAME_LENGTH = 75;
    static const int MIN_NAME_LENGTH = 2;

    static const int MAX_SURNAME_LENGTH = 75;
    static const int MIN_SURNAME_LENGTH = 2;

    static const int MAX_PHONE_LENGTH = 40;
    static const int MIN_PHONE_DIGITS = 10;
    static const int MAX_PHONE_DIGITS = 15;

    static const int MAX_AWARD_NAME_LENGTH = 100;
    static const int MIN_AWARD_NAME_LENGTH = 2;

    static const int MAX_ADDRESS_LENGTH = 100;

    static ValidationResult validateDogName(const QString& name);
    static ValidationResult validateBreed(const QString& breed);
    static ValidationResult validatePersonName(const QString& name, const QString& fieldName = "Name");
    static ValidationResult validatePersonSurname(const QString& surname, const QString& fieldName = "Surname");
    static ValidationResult validatePhone(const QString& phone);
    static ValidationResult validateAwardName(const QString& name);
    static ValidationResult validateAddress(const QString& address);
    static ValidationResult validateDate(const QString& date);

    static bool validatePositiveId(int id);

private:
    static QString normalizeString(const QString& input);
    static QString normalizeSpaces(const QString& input);
    static QString capitalizeWords(const QString& input);
    static QString capitalizeWordsWithHyphen(const QString& input);
    static bool containsControlCharacters(const QString& str);
    static bool containsZeroWidthCharacters(const QString& str);
    static bool containsEmoji(const QString& str);
    static bool hasRepeatingChars(const QString& str, int maxRepeat);
    static bool containsSqlInjection(const QString& str);
    static bool containsHtmlTags(const QString& str);
    static bool isValidPhoneChar(QChar c);
    static QString extractDigits(const QString& str);
};

#endif // VALIDATION_H