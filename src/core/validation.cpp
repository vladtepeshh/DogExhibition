#include "validation.h"
#include <QStringList>
#include <QDate>
#include <algorithm>

// ==================== NORMALIZE ====================

QString Validator::normalizeString(const QString& input) {
    if (input.isEmpty()) {
        return input;
    }

    QString result = input. normalized(QString::NormalizationForm_C);

    QString cleaned;
    for (const QChar& c : result) {
        ushort code = c.unicode();

        if (code < 32 && code != 9 && code != 10 && code != 13) continue;
        if (code == 127) continue;
        if (code == 0x200B || code == 0x200C || code == 0x200D ||
            code == 0xFEFF || code == 0x00AD) continue;
        if (code == 0) continue;

        cleaned. append(c);
    }

    return normalizeSpaces(cleaned);
}

QString Validator::normalizeSpaces(const QString& input) {
    QString result = input. trimmed();
    static QRegularExpression multiSpace("\\s+");
    result. replace(multiSpace, " ");
    return result;
}

QString Validator::capitalizeWords(const QString& input) {
    if (input.isEmpty()) return input;

    QStringList words = input. split(' ', Qt::SkipEmptyParts);
    QStringList capitalizedWords;

    for (const QString& word : words) {
        if (word.isEmpty()) continue;
        QString capitalized = capitalizeWordsWithHyphen(word);
        capitalizedWords.append(capitalized);
    }

    return capitalizedWords.join(' ');
}

QString Validator::capitalizeWordsWithHyphen(const QString& input) {
    if (input. isEmpty()) return input;

    QStringList parts = input.split('-', Qt::KeepEmptyParts);
    QStringList capitalizedParts;

    for (const QString& part : parts) {
        if (part.isEmpty()) {
            capitalizedParts.append(part);
            continue;
        }
        QString capitalized = part.at(0).toUpper() + part.mid(1).toLower();
        capitalizedParts.append(capitalized);
    }

    return capitalizedParts.join('-');
}

// ==================== CHARACTER CHECKS ====================

bool Validator::containsControlCharacters(const QString& str) {
    for (const QChar& c :  str) {
        ushort code = c.unicode();
        if ((code < 32 && code != 9 && code != 10 && code != 13) || code == 127) {
            return true;
        }
    }
    return false;
}

bool Validator::containsZeroWidthCharacters(const QString& str) {
    for (const QChar& c : str) {
        ushort code = c.unicode();
        if (code == 0x200B || code == 0x200C || code == 0x200D ||
            code == 0xFEFF || code == 0x00AD || code == 0) {
            return true;
        }
    }
    return false;
}

bool Validator::containsEmoji(const QString& str) {
    for (int i = 0; i < str.length(); ++i) {
        uint code = str. at(i).unicode();

        if (str.at(i).isHighSurrogate() && i + 1 < str.length() && str.at(i + 1).isLowSurrogate()) {
            code = QChar::surrogateToUcs4(str.at(i), str.at(i + 1));
            ++i;
        }

        if ((code >= 0x1F600 && code <= 0x1F64F) ||  // Emoticons
            (code >= 0x1F300 && code <= 0x1F5FF) ||  // Misc Symbols and Pictographs
            (code >= 0x1F680 && code <= 0x1F6FF) ||  // Transport and Map
            (code >= 0x1F900 && code <= 0x1F9FF) ||  // Supplemental Symbols and Pictographs
            (code >= 0x1FA00 && code <= 0x1FAFF) ||  // Symbols and Pictographs Extended-A
            (code >= 0x2600 && code <= 0x26FF) ||    // Misc symbols
            (code >= 0x2700 && code <= 0x27BF)) {    // Dingbats
            return true;
        }
    }
    return false;
}

bool Validator::hasRepeatingChars(const QString& str, int maxRepeat) {
    if (str.length() < maxRepeat + 1) return false;

    int count = 1;
    for (int i = 1; i < str. length(); ++i) {
        if (str[i]. toLower() == str[i-1].toLower() && str[i]. isLetter()) {
            count++;
            if (count > maxRepeat) {
                return true;
            }
        } else {
            count = 1;
        }
    }
    return false;
}

bool Validator::containsSqlInjection(const QString& str) {
    QString lower = str.toLower();
    static QStringList patterns = {
            "--", "/*", "*/", "';", "\";",
            "drop table", "drop database",
            "insert into", "delete from",
            "union select"
    };

    for (const QString& pattern : patterns) {
        if (lower.contains(pattern)) {
            return true;
        }
    }
    return false;
}

bool Validator::containsHtmlTags(const QString& str) {
    static QRegularExpression pattern(R"(<[a-zA-Z/][^>]*>)");
    return pattern.match(str).hasMatch();
}

bool Validator::isValidPhoneChar(QChar c) {
    return c.isDigit() || c == QLatin1Char('+') || c == QLatin1Char(' ') || c == QLatin1Char('-') ||
           c == QLatin1Char('(') || c == QLatin1Char(')') || c == QLatin1Char('.');
}

QString Validator::extractDigits(const QString& str) {
    QString digits;
    for (const QChar& c : str) {
        if (c. isDigit()) {
            digits. append(c);
        }
    }
    return digits;
}

// ==================== DOG NAME VALIDATION ====================

ValidationResult Validator::validateDogName(const QString& name) {
    QString normalized = normalizeString(name);

    if (normalized. isEmpty()) {
        return ValidationResult::failure("Dog name cannot be empty");
    }

    if (normalized.length() < MIN_DOG_NAME_LENGTH) {
        return ValidationResult::failure(
                QString("Dog name must be at least %1 character(s)").arg(MIN_DOG_NAME_LENGTH));
    }

    if (normalized.length() > MAX_DOG_NAME_LENGTH) {
        return ValidationResult:: failure(
                QString("Dog name cannot exceed %1 characters").arg(MAX_DOG_NAME_LENGTH));
    }

    if (containsControlCharacters(normalized) || containsZeroWidthCharacters(normalized)) {
        return ValidationResult::failure("Dog name contains invalid characters");
    }

    if (containsEmoji(normalized)) {
        return ValidationResult::failure("Dog name cannot contain emoji");
    }

    static QRegularExpression validChars(R"(^[\p{L}\s'\-. ]+$)");
    if (! validChars.match(normalized).hasMatch()) {
        return ValidationResult::failure("Dog name can only contain letters, spaces, apostrophe, hyphen, and period");
    }

    if (hasRepeatingChars(normalized, 2)) {
        return ValidationResult::failure("Dog name cannot have more than 2 identical letters in a row");
    }

    if (normalized.contains(QLatin1String("--")) || normalized.contains(QLatin1String("''")) ||
        normalized. contains(QLatin1String(". ."))) {
        return ValidationResult::failure("Dog name cannot have consecutive punctuation");
    }

    QChar first = normalized. at(0);
    QChar last = normalized.at(normalized.length() - 1);
    if (! first.isLetter() || !last.isLetter()) {
        return ValidationResult::failure("Dog name must start and end with a letter");
    }

    if (containsSqlInjection(normalized) || containsHtmlTags(normalized)) {
        return ValidationResult::failure("Dog name contains invalid content");
    }

    QString formatted = capitalizeWords(normalized);

    return ValidationResult::success(formatted);
}

// ==================== BREED VALIDATION ====================

ValidationResult Validator::validateBreed(const QString& breed) {
    QString normalized = normalizeString(breed);

    if (normalized. isEmpty()) {
        return ValidationResult::failure("Breed cannot be empty");
    }

    if (normalized.length() < MIN_BREED_LENGTH) {
        return ValidationResult::failure(
                QString("Breed must be at least %1 characters").arg(MIN_BREED_LENGTH));
    }

    if (normalized.length() > MAX_BREED_LENGTH) {
        return ValidationResult:: failure(
                QString("Breed cannot exceed %1 characters").arg(MAX_BREED_LENGTH));
    }

    if (containsControlCharacters(normalized) || containsZeroWidthCharacters(normalized)) {
        return ValidationResult::failure("Breed contains invalid characters");
    }

    if (containsEmoji(normalized)) {
        return ValidationResult::failure("Breed cannot contain emoji");
    }

    static QRegularExpression validChars(R"(^[\p{L}\s'\-.()]+$)");
    if (!validChars.match(normalized).hasMatch()) {
        return ValidationResult:: failure("Breed can only contain letters, spaces, apostrophe, hyphen, period, and parentheses");
    }

    QChar first = normalized.at(0);
    QChar last = normalized.at(normalized.length() - 1);
    if (!(first.isLetter() || first == QLatin1Char('(')) || !(last.isLetter() || last == QLatin1Char(')'))) {
        return ValidationResult::failure("Breed must start and end with a letter");
    }

    if (containsSqlInjection(normalized) || containsHtmlTags(normalized)) {
        return ValidationResult::failure("Breed contains invalid content");
    }

    QString formatted = capitalizeWords(normalized);

    return ValidationResult:: success(formatted);
}

// ==================== HUMAN NAME VALIDATION ====================

ValidationResult Validator::validatePersonName(const QString& name, const QString& fieldName) {
    QString normalized = normalizeString(name);

    if (normalized. isEmpty()) {
        return ValidationResult::failure(QString("%1 cannot be empty").arg(fieldName));
    }

    if (normalized. length() < MIN_NAME_LENGTH) {
        return ValidationResult:: failure(
                QString("%1 must be at least %2 characters").arg(fieldName).arg(MIN_NAME_LENGTH));
    }

    if (normalized.length() > MAX_NAME_LENGTH) {
        return ValidationResult::failure(
                QString("%1 cannot exceed %2 characters").arg(fieldName).arg(MAX_NAME_LENGTH));
    }

    if (containsControlCharacters(normalized) || containsZeroWidthCharacters(normalized)) {
        return ValidationResult:: failure(QString("%1 contains invalid characters").arg(fieldName));
    }

    if (containsEmoji(normalized)) {
        return ValidationResult::failure(QString("%1 cannot contain emoji").arg(fieldName));
    }

    static QRegularExpression validChars(R"(^[\p{L}\s'\-]+$)");
    if (!validChars.match(normalized).hasMatch()) {
        return ValidationResult:: failure(
                QString("%1 can only contain letters, spaces, hyphens, and apostrophes").arg(fieldName));
    }

    static QRegularExpression digits("\\d");
    if (digits.match(normalized).hasMatch()) {
        return ValidationResult::failure(QString("%1 cannot contain numbers").arg(fieldName));
    }

    if (hasRepeatingChars(normalized, 2)) {
        return ValidationResult::failure(
                QString("%1 cannot have more than 2 identical letters in a row").arg(fieldName));
    }

    if (normalized.contains(QLatin1String("--")) || normalized.contains(QLatin1String("''"))) {
        return ValidationResult::failure(QString("%1 cannot have consecutive punctuation").arg(fieldName));
    }

    QChar first = normalized. at(0);
    QChar last = normalized.at(normalized.length() - 1);
    if (!first.isLetter() || !last.isLetter()) {
        return ValidationResult::failure(QString("%1 must start and end with a letter").arg(fieldName));
    }

    if (containsSqlInjection(normalized) || containsHtmlTags(normalized)) {
        return ValidationResult::failure(QString("%1 contains invalid content").arg(fieldName));
    }

    QString formatted = capitalizeWords(normalized);

    return ValidationResult::success(formatted);
}

// ==================== SURNAME VALIDATION ====================

ValidationResult Validator:: validatePersonSurname(const QString& surname, const QString& fieldName) {
    QString normalized = normalizeString(surname);

    if (normalized.isEmpty()) {
        return ValidationResult::failure(QString("%1 cannot be empty").arg(fieldName));
    }

    if (normalized.length() < MIN_SURNAME_LENGTH) {
        return ValidationResult::failure(
                QString("%1 must be at least %2 characters").arg(fieldName).arg(MIN_SURNAME_LENGTH));
    }

    if (normalized.length() > MAX_SURNAME_LENGTH) {
        return ValidationResult::failure(
                QString("%1 cannot exceed %2 characters").arg(fieldName).arg(MAX_SURNAME_LENGTH));
    }

    if (containsControlCharacters(normalized) || containsZeroWidthCharacters(normalized)) {
        return ValidationResult::failure(QString("%1 contains invalid characters").arg(fieldName));
    }

    if (containsEmoji(normalized)) {
        return ValidationResult:: failure(QString("%1 cannot contain emoji").arg(fieldName));
    }

    static QRegularExpression validChars(R"(^[\p{L}\s'\-]+$)");
    if (!validChars.match(normalized).hasMatch()) {
        return ValidationResult:: failure(
                QString("%1 can only contain letters, spaces, hyphens, and apostrophes").arg(fieldName));
    }

    static QRegularExpression digits("\\d");
    if (digits.match(normalized).hasMatch()) {
        return ValidationResult:: failure(QString("%1 cannot contain numbers").arg(fieldName));
    }

    if (hasRepeatingChars(normalized, 2)) {
        return ValidationResult::failure(
                QString("%1 cannot have more than 2 identical letters in a row").arg(fieldName));
    }

    if (normalized.contains(QLatin1String("--")) || normalized.contains(QLatin1String("''"))) {
        return ValidationResult::failure(QString("%1 cannot have consecutive punctuation").arg(fieldName));
    }

    QChar first = normalized. at(0);
    QChar last = normalized.at(normalized.length() - 1);
    if (!first.isLetter() || !last.isLetter()) {
        return ValidationResult::failure(QString("%1 must start and end with a letter").arg(fieldName));
    }

    if (containsSqlInjection(normalized) || containsHtmlTags(normalized)) {
        return ValidationResult::failure(QString("%1 contains invalid content").arg(fieldName));
    }

    QString formatted = capitalizeWords(normalized);

    return ValidationResult::success(formatted);
}

// ====================PHONE VALIDATION ====================

ValidationResult Validator:: validatePhone(const QString& phone) {
    QString normalized = normalizeString(phone);

    if (normalized.isEmpty()) {
        return ValidationResult::failure("Phone number cannot be empty");
    }

    for (const QChar& c : normalized) {
        if (! isValidPhoneChar(c)) {
            return ValidationResult:: failure(
                    QString("Phone number contains invalid character: '%1'").arg(c));
        }
    }

    int plusCount = normalized.count(QLatin1Char('+'));
    if (plusCount > 1) {
        return ValidationResult:: failure("Phone number can only have one '+' symbol");
    }
    if (plusCount == 1 && normalized.at(0) != QLatin1Char('+')) {
        return ValidationResult::failure("'+' symbol must be at the beginning of phone number");
    }

    QString digits = extractDigits(normalized);

    if (digits. length() < MIN_PHONE_DIGITS) {
        return ValidationResult::failure(
                QString("Phone number must have at least %1 digits").arg(MIN_PHONE_DIGITS));
    }

    if (digits.length() > MAX_PHONE_DIGITS) {
        return ValidationResult::failure(
                QString("Phone number cannot have more than %1 digits").arg(MAX_PHONE_DIGITS));
    }

    if (plusCount == 1 && ! digits.isEmpty() && digits.at(0) == QLatin1Char('0')) {
        return ValidationResult::failure("Country code cannot start with 0");
    }

    QString formatted;
    if (digits.length() == 11 && (digits.startsWith(QLatin1String("8")) || digits.startsWith(QLatin1String("7")))) {
        formatted = QString("+7-%1-%2-%3")
                . arg(digits.mid(1, 3))
                .arg(digits.mid(4, 3))
                .arg(digits.mid(7, 4));
    } else if (digits.length() == 10) {
        formatted = QString("+7-%1-%2-%3")
                .arg(digits.mid(0, 3))
                .arg(digits.mid(3, 3))
                .arg(digits. mid(6, 4));
    } else {
        formatted = QLatin1String("+") + digits;
    }

    return ValidationResult::success(formatted);
}

// ==================== AWARD NAME VALIDATION ====================

ValidationResult Validator::validateAwardName(const QString& name) {
    QString normalized = normalizeString(name);

    if (normalized.isEmpty()) {
        return ValidationResult:: failure("Award name cannot be empty");
    }

    if (normalized.length() < MIN_AWARD_NAME_LENGTH) {
        return ValidationResult::failure(
                QString("Award name must be at least %1 characters").arg(MIN_AWARD_NAME_LENGTH));
    }

    if (normalized.length() > MAX_AWARD_NAME_LENGTH) {
        return ValidationResult::failure(
                QString("Award name cannot exceed %1 characters").arg(MAX_AWARD_NAME_LENGTH));
    }

    if (containsControlCharacters(normalized) || containsZeroWidthCharacters(normalized)) {
        return ValidationResult::failure("Award name contains invalid characters");
    }

    if (containsEmoji(normalized)) {
        return ValidationResult::failure("Award name cannot contain emoji");
    }

    if (containsSqlInjection(normalized) || containsHtmlTags(normalized)) {
        return ValidationResult:: failure("Award name contains invalid content");
    }

    QString formatted = normalized;
    if (! formatted.isEmpty()) {
        formatted[0] = formatted[0].toUpper();
    }

    return ValidationResult:: success(formatted);
}

// ==================== ADDRESS VALIDATION ====================

ValidationResult Validator::validateAddress(const QString& address) {
    ValidationResult result;

    QString trimmed = address.trimmed();

    if (trimmed.isEmpty()) {
        result.isValid = true;
        result. formattedValue = "";
        return result;
    }

    if (trimmed.length() < 5) {
        result.isValid = false;
        result. errorMessage = "Address must be at least 5 characters";
        return result;
    }

    if (trimmed. length() > MAX_ADDRESS_LENGTH) {
        result. isValid = false;
        result.errorMessage = QString("Address must not exceed %1 characters").arg(MAX_ADDRESS_LENGTH);
        return result;
    }

    QRegularExpression validChars("^[а-яА-ЯёЁa-zA-Z0-9\\s\\.,\\-\\/\\\\№()\"']+$");
    if (!validChars. match(trimmed).hasMatch()) {
        result.isValid = false;
        result.errorMessage = "Address contains invalid characters";
        return result;
    }

    QString testAddress = trimmed;

    QRegularExpression validNumPatterns(
            "(д|дом|кв|квартира|корп|корпус|стр|строение|оф|офис|пом|помещение|этаж|эт|под|подъезд)\\.? \\s*\\d+",
            QRegularExpression::CaseInsensitiveOption);
    testAddress.remove(validNumPatterns);

    QRegularExpression houseNumbers("\\b\\d+[а-яА-Яa-zA-Z]? (/\\d+)?\\b");
    testAddress. remove(houseNumbers);

    QRegularExpression postalCode("\\b\\d{6}\\b");
    testAddress.remove(postalCode);

    QRegularExpression invalidPattern("[а-яА-Яa-zA-Z]\\d|\\d[а-яА-Яa-zA-Z]");
    if (invalidPattern.match(testAddress).hasMatch()) {
        result.isValid = false;
        result. errorMessage = "Invalid format:  digits should not be mixed with letters inside words";
        return result;
    }

    result.isValid = true;
    result. formattedValue = trimmed;
    return result;
}

// ==================== DATE VALIDATION ====================

ValidationResult Validator::validateDate(const QString& date) {
    if (date.isEmpty()) {
        return ValidationResult::failure("Date cannot be empty");
    }

    QDate parsedDate = QDate::fromString(date, "yyyy-MM-dd");
    if (!parsedDate.isValid()) {
        return ValidationResult::failure("Invalid date format.  Use YYYY-MM-DD");
    }

    if (parsedDate > QDate::currentDate()) {
        return ValidationResult::failure("Date cannot be in the future");
    }

    if (parsedDate. year() < 1900) {
        return ValidationResult::failure("Date is too far in the past");
    }

    return ValidationResult::success(date);
}

// ==================== OTHER METHODS ====================

bool Validator::validatePositiveId(int id) {
    return id > 0;
}