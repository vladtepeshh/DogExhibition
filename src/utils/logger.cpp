#include "logger.h"
#include <filesystem>
#include <iostream>
#include <chrono>

Logger& Logger::getInstance() {
    static Logger instance;
    return instance;
}

Logger::Logger() {
    // инициализация в initialize()
}

Logger:: ~Logger() {
    if (logger_) {
        logger_->flush();
    }
    spdlog::shutdown();
}

void Logger::initialize(const std::string& logDir) {
    try {
        logDir_ = logDir;

        std::filesystem::create_directories(logDir);

        cleanOldLogs(DEFAULT_KEEP_DAYS);

        setupSinks();

        LOG_INFO("Logger initialized.  Log directory: {}", logDir);
        LOG_INFO("Max file size: {} MB, keeping {} backup files", maxFileSizeMB_, MAX_LOG_FILES);

    } catch (const std:: exception& e) {
        std::cerr << "Failed to initialize logger: " << e.what() << std::endl;
    }
}

void Logger::setupSinks() {
    try {
        std::vector<spdlog::sink_ptr> sinks;

        std::string logFile = logDir_ + "/dog_exhibition.log";
        fileSink_ = std::make_shared<spdlog::sinks::rotating_file_sink_mt>(
                logFile,
                1024 * 1024 * 5,
                3,
                true
        );
        fileSink_->set_level(spdlog::level::debug);
        fileSink_->set_pattern("[%Y-%m-%d %H:%M:%S. %e] [%^%l%$] [%t] - %v");
        sinks.push_back(fileSink_);

        consoleSink_ = std::make_shared<spdlog:: sinks::stdout_color_sink_mt>();
        consoleSink_->set_level(consoleEnabled_ ? spdlog::level:: info : spdlog:: level::off);
        consoleSink_->set_pattern("[%Y-%m-%d %H:%M:%S] [%^%l%$] - %v");
        sinks.push_back(consoleSink_);

        logger_ = std::make_shared<spdlog::logger>("main", sinks.begin(), sinks.end());
        logger_->set_level(spdlog:: level::debug);

        spdlog::set_default_logger(logger_);
        spdlog::flush_every(std::chrono::seconds(3));

    } catch (const std::exception& e) {
        std:: cerr << "Failed to setup logger sinks: " << e.what() << std::endl;
    }
}

void Logger::updateSinks() {
    if (consoleSink_) {
        consoleSink_->set_level(consoleEnabled_ ? currentLevel_ : spdlog::level::off);
    }
    if (fileSink_) {
        fileSink_->set_level(fileEnabled_ ? spdlog::level:: debug : spdlog::level::off);
    }
}

void Logger::setLevel(const std::string& level) {
    currentLevel_ = stringToLevel(level);
    if (logger_) {
        logger_->set_level(currentLevel_);
    }
    updateSinks();
}

spdlog::level:: level_enum Logger:: stringToLevel(const std::string& level) {
    if (level == "trace") return spdlog::level::trace;
    if (level == "debug") return spdlog::level::debug;
    if (level == "info") return spdlog::level::info;
    if (level == "warn" || level == "warning") return spdlog::level::warn;
    if (level == "error") return spdlog::level::err;
    if (level == "critical") return spdlog:: level::critical;
    if (level == "off") return spdlog::level::off;
    return spdlog::level::info;
}

void Logger::disable() {
    if (enabled_) {
        prevLevel_ = currentLevel_;
        enabled_ = false;
        if (logger_) {
            logger_->set_level(spdlog::level:: off);
        }
    }
}

void Logger::enable() {
    if (!enabled_) {
        enabled_ = true;
        if (logger_) {
            logger_->set_level(prevLevel_);
        }
    }
}

//bool Logger:: isEnabled() const noexcept {
//    return enabled_;
//}

void Logger:: setOutputMode(bool toConsole, bool toFile) {
    consoleEnabled_ = toConsole;
    fileEnabled_ = toFile;
    updateSinks();
}

void Logger::enableConsoleOutput(bool enable) {
    consoleEnabled_ = enable;
    updateSinks();
    if (enable) {
        LOG_INFO("Console logging enabled");
    }
}

//void Logger::enableFileOutput(bool enable) {
//    fileEnabled_ = enable;
//    updateSinks();
//}

//void Logger::setMaxFileSize(size_t maxSizeMB) {
//    maxFileSizeMB_ = maxSizeMB;
//    if (logger_) {
//        setupSinks();
//    }
//}

void Logger::cleanOldLogs(int keepDays) {
    try {
        if (logDir_.empty()) {
            return;
        }

        auto now = std::chrono::system_clock::now();
        auto cutoffTime = now - std::chrono::hours(24 * keepDays);

        int removedCount = 0;

        for (const auto& entry : std::filesystem:: directory_iterator(logDir_)) {
            if (entry. is_regular_file()) {
                auto fileTime = std::filesystem::last_write_time(entry);

                auto sctp = std::chrono::time_point_cast<std::chrono:: system_clock::duration>(
                        fileTime - std::filesystem::file_time_type:: clock:: now() + now
                );

                if (sctp < cutoffTime) {
                    std::filesystem::remove(entry. path());
                    removedCount++;
                }
            }
        }

        if (removedCount > 0 && logger_) {
            LOG_INFO("Cleaned {} old log file(s)", removedCount);
        }

    } catch (const std:: exception& e) {
        std::cerr << "Failed to clean old logs: " << e. what() << std::endl;
    }
}

void Logger::flush() {
    if (logger_) {
        logger_->flush();
    }
}