#include <iostream>
#include <string>
#include <filesystem>
#include "utils/logger.h"
#include "core/database.h"
#include "ui/mainwindow.h"
#include <QApplication>
#include <QMessageBox>
#include <csignal>

void signalHandler(int signal) {
    LOG_CRITICAL("! !! Completion signal received: {} !!!", signal);
    LOG_CRITICAL("Program termination");
    Logger::getInstance().flush();
    std::exit(signal);
}

int main(int argc, char *argv[])
{
    bool forceOff = false;
    std::string logLevelArg = "";
    std::string logDirArg = "logs";
    bool consoleOnly = false;
    bool fileOnly = false;

    for (int i = 1; i < argc; ++i) {
        std::string a(argv[i]);

        if (a == "--no-log" || a == "--log-off") {
            forceOff = true;
        }
        else if (a. rfind("--log=", 0) == 0) {
            logLevelArg = a. substr(6);
        }
        else if (a.rfind("--log-dir=", 0) == 0) {
            logDirArg = a.substr(10);
        }
        else if (a == "--console-only") {
            consoleOnly = true;
        }
        else if (a == "--file-only") {
            fileOnly = true;
        }

        else if (a. rfind("--config=", 0) == 0) {
            // игнорируем, используем директорию по умолчанию
        }
    }

    Logger& logger = Logger::getInstance();
    logger.initialize(logDirArg);

    if (forceOff) {
        logger.disable();
    }
    else {
        if (! logLevelArg.empty()) {
            logger.setLevel(logLevelArg);
        }

        if (consoleOnly) {
            logger.setOutputMode(true, false);
        }
        else if (fileOnly) {
            logger.setOutputMode(false, true);
        }
    }

    std:: signal(SIGINT, signalHandler);
    std::signal(SIGTERM, signalHandler);
    std::signal(SIGABRT, signalHandler);

    QApplication app(argc, argv);

    std::filesystem:: path logsPath = std::filesystem::absolute(logDirArg);
    std::cout << "========================================" << std:: endl;
    std::cout << "Working directory: " << std::filesystem::current_path() << std::endl;
    std::cout << "Logs path: " << logsPath << std::endl;
    std::cout << "Logs path exists:  " << (std:: filesystem::exists(logsPath) ? "YES" : "NO") << std::endl;
    std::cout << "Logs directory created/verified" << std::endl;
    std::cout << "========================================" << std::endl;

    LOG_INFO("The application has been launched.");

    std::filesystem::path currentPath = std::filesystem:: current_path();
    LOG_INFO("Working directory: {}", currentPath.string());
    LOG_INFO("Log folder: {}", std::filesystem::absolute(logDirArg).string());

    Database* database = new Database();

    if (! database->connect()) {
        LOG_ERROR("Failed to connect to database!");
        QMessageBox::critical(nullptr, "Database Error",
                              "Failed to connect to MySQL database.\n\n"
                              "Please check:\n"
                              "1. MySQL server is running\n"
                              "2. Database 'exhibition' exists\n"
                              "3. Connection credentials are correct\n\n"
                              "The application will now exit.");
        delete database;
        return 1;
    }

    LOG_INFO("Database connected successfully");

    MainWindow w(database);
    w.show();

    int result = app.exec();

    LOG_INFO("The application has been completed with the code:  {}", result);
    LOG_INFO("=== Application shutdown ===");

    database->disconnect();
    delete database;

    logger.flush();

    return result;
}