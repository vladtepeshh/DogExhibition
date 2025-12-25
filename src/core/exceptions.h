#ifndef EXCEPTIONS_H
#define EXCEPTIONS_H

#include <stdexcept>
#include <string>

/**
 * @brief Базовый класс исключений приложения
 */
class AppException : public std::runtime_error {
public:
    explicit AppException(const std::string& message)
            : std::runtime_error(message) {}
};

// ==================== DATABASE EXCEPTIONS ====================

/**
 * @brief Базовый класс исключений базы данных
 */
class DatabaseException : public AppException {
public:
    explicit DatabaseException(const std::string& message)
            : AppException(message) {}
};

/**
 * @brief Исключение при ошибке подключения к БД
 */
class DatabaseConnectionException : public DatabaseException {
public:
    DatabaseConnectionException()
            : DatabaseException("Database connection failed") {}

    explicit DatabaseConnectionException(const std::string& details)
            : DatabaseException("Database connection failed: " + details) {}
};

/**
 * @brief Исключение при ошибке SQL запроса
 */
class DatabaseQueryException : public DatabaseException {
public:
    DatabaseQueryException(const std::string& operation, const std::string& error)
            : DatabaseException("Query failed [" + operation + "]: " + error),
              operation_(operation), error_(error) {}

    const std::string& getOperation() const { return operation_; }
    const std::string& getError() const { return error_; }

private:
    std::string operation_;
    std::string error_;
};

// ==================== VALIDATION EXCEPTIONS ====================

/**
 * @brief Исключение валидации данных
 */
class ValidationException : public AppException {
public:
    ValidationException(const std::string& message, const std::string& field)
            : AppException(message), field_(field) {}

    const std::string& getField() const { return field_; }

private:
    std::string field_;
};

/**
 * @brief Исключение при пустом обязательном поле
 */
class EmptyFieldException : public ValidationException {
public:
    explicit EmptyFieldException(const std:: string& fieldName)
            : ValidationException(fieldName + " cannot be empty", fieldName) {}
};

/**
 * @brief Исключение при неверном формате данных
 */
class InvalidFormatException : public ValidationException {
public:
    InvalidFormatException(const std::string& fieldName, const std::string& expectedFormat)
            : ValidationException(fieldName + " has invalid format.  Expected: " + expectedFormat, fieldName),
              expectedFormat_(expectedFormat) {}

    const std:: string& getExpectedFormat() const { return expectedFormat_; }

private:
    std::string expectedFormat_;
};

/**
 * @brief Исключение при наличии цифр в имени
 */
class NameContainsDigitsException :  public ValidationException {
public:
    explicit NameContainsDigitsException(const std::string& fieldName)
            : ValidationException(fieldName + " should not contain digits", fieldName) {}
};

// ==================== RECORD EXCEPTIONS ====================

/**
 * @brief Исключение когда запись не найдена
 */
class RecordNotFoundException : public AppException {
public:
    RecordNotFoundException(const std::string& entityType, int id)
            : AppException(entityType + " with ID " + std::to_string(id) + " not found"),
              entityType_(entityType), id_(id) {}

    const std::string& getEntityType() const { return entityType_; }
    int getId() const { return id_; }

private:
    std::string entityType_;
    int id_;
};

/**
 * @brief Исключение при наличии зависимых записей
 */
class DependencyException : public AppException {
public:
    DependencyException(const std::string& dependentType, int count)
            : AppException("Cannot delete:  has " + std::to_string(count) + " dependent " + dependentType + "(s)"),
              dependentType_(dependentType), count_(count) {}

    const std::string& getDependentType() const { return dependentType_; }
    int getCount() const { return count_; }

private:
    std::string dependentType_;
    int count_;
};

// ==================== BUSINESS LOGIC EXCEPTIONS ====================

/**
 * @brief Исключение когда судья не может судить породу
 */
class JudgeSpecializationException : public AppException {
public:
    JudgeSpecializationException(const std::string& judgeName, const std::string& breed)
            : AppException("Judge '" + judgeName + "' cannot evaluate breed '" + breed + "'"),
              judgeName_(judgeName), breed_(breed) {}

    const std::string& getJudgeName() const { return judgeName_; }
    const std::string& getBreed() const { return breed_; }

private:
    std::string judgeName_;
    std::string breed_;
};

// ==================== FILE EXCEPTIONS ====================

/**
 * @brief Базовый класс исключений работы с файлами
 */
class FileException : public AppException {
public:
    FileException(const std::string& message, const std::string& fileName)
            : AppException(message + ": " + fileName), fileName_(fileName) {}

    const std::string& getFileName() const { return fileName_; }

private:
    std::string fileName_;
};

/**
 * @brief Исключение когда файл не найден
 */
class FileNotFoundException : public FileException {
public:
    explicit FileNotFoundException(const std::string& fileName)
            : FileException("File not found", fileName) {}
};

/**
 * @brief Исключение при ошибке записи в файл
 */
class FileWriteException : public FileException {
public:
    explicit FileWriteException(const std:: string& fileName)
            : FileException("Failed to write to file", fileName) {}
};

/**
 * @brief Исключение при ошибке чтения файла
 */
class FileReadException : public FileException {
public:
    explicit FileReadException(const std::string& fileName)
            : FileException("Failed to read from file", fileName) {}
};

// ==================== XML EXCEPTIONS ====================

/**
 * @brief Базовый класс исключений XML
 */
class XmlException :  public AppException {
public:
    explicit XmlException(const std::string& message)
            : AppException(message) {}
};

/**
 * @brief Исключение при ошибке парсинга XML
 */
class XmlParseException : public XmlException {
public:
    explicit XmlParseException(const std::string& details)
            : XmlException("XML parsing error: " + details) {}
};

/**
 * @brief Исключение при невалидной структуре XML
 */
class XmlValidationException : public XmlException {
public:
    explicit XmlValidationException(const std::string& details)
            : XmlException("XML validation error: " + details) {}
};

#endif // EXCEPTIONS_H